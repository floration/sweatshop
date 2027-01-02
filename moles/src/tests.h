#pragma once
// Developer self-test (moles.exe --test): no window, no sound. Returns the number of failures.
#define g_me (g_pl[g_self].m)   // whoever plays at this PC
#define g_body (g_pl[g_self].body)
static void tickGame(const Input& in) { tickIsles(in); }
static void newGame(uint32_t seed) { newIsles(seed); Pl& p = g_pl[0]; if (p.drop > 0) { p.m.y = p.fy = p.ty = p.drop; p.m.vy = 0; p.drop = 0; p.safe = SAFE; layBody(p.body, p.m.x, p.m.y, 1); } }   // without falling in
static int g_fails, g_offB;   // g_offB: pixels in colors that are in none of the palettes
static void expect(bool ok, const char* what) { LOG("%s  %s", ok ? "ok  " : "FAIL", what); if (!ok) g_fails++; }
static void snapCam(float x, float y) { g_camX = tclamp(x - W / 2, 0.f, (float)WW - W); g_camY = tclamp(y - H / 2, -200.f, (float)WH - H); }
static double nowUs() { LARGE_INTEGER f, t; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return t.QuadPart * 1e6 / f.QuadPart; }
static Input aimAt(float x, float y) { Input in; in.tx = x; in.ty = y; return in; }
static int count(const Mask& m) { int n = 0; for (int y = 0; y < WH; y++) for (int w = 1; w <= WW / 64; w++) n += popc(m.r[y][w]); return n; }
// A picture. Every pixel of the world must come from the palette of the soil or the sky, or be bone, blood or a player's color
static void shotB(const char* name, bool hud = true, int scale = 2) {
    g_shake = 0; drawWorld(g_tick / 60.f); auto in = [](u32 c) { if (!c || g_styleHas.count(c)) return true; for (auto& p : METAL) for (u32 s : p) if (s == c) return true; for (u32 p : PAL8[g_isleSoil]) if ((p & 0xFFFFFF) == c) return c != 0; for (u32 s : SPIDER_PAL) if (s == c) return true; for (int i = 0; i < 10; i++) if (SKYCOL[g_isleTint][i] == c) return true; for (auto& p : HUE_PAL) for (u32 s : p) if (s == c) return true; return false; };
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
    makeDirt(); double a = nowUs(); drawSkyC(300, -140, 0, 0, true); LOG("sky made in %.0f ms", (nowUs() - a) / 1000); const Strip* S[4] = { &g_streaks, &g_bankA, &g_bankB, &g_shelf };
    for (int n = 0; n < 4; n++) for (int part = 0; part < 2; part++) { for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int v = S[n]->get(x + part * W, y); FB[y * W + x] = v == 255 ? SKY_PAL[y < 130 ? 2 : 5] : SKY_PAL[v]; } writePNG(fmt("test_results/84_strip%d_%d.png", n, part).c_str(), 0, 0, W, S[n]->h, 2); }
    for (int k = 0; k < 6; k++) { drawSkyC(k * 430, (int)lerpf(-200, 56, (k / 2) * .4f), 8 + k * 5.5f, k & 1, true); int bad = 0; for (u32 c : FB) { bool in = false; for (int i = 0; i < 10; i++) in |= SKYCOL[k & 1][i] == c; bad += !in; } g_offB += bad; writePNG(fmt("test_results/85_sky%d.png", k).c_str(), 0, 0, W, H, 2); }
    // the monoliths: room between them, rock under every one, and pictures of a walk past them
    { int close = 0, loose = 0, n = 0; for (int l = 0; l < 2; l++) { for (int y = 0; y < RH; y++) { int last = -999, was = 0, first = -1, one = 0; for (int x = 0; x < SKP; x++) { int k = g_stoneOf[l][y * SKP + x]; if (!k) continue; if (first < 0) { first = x; one = k; } if (was && k != was && x - last < 9) close++; last = x; was = k; } if (first >= 0 && one != was && first + SKP - last < 9) close++; } for (auto& b : g_slab2[l]) { n++; for (int i = -b.w / 2; i <= b.w / 2; i++) { int x = (b.x + i + SKP) % SKP; loose += g_stones[l].get(x, (int)b.y + 50) == 255 || g_stoneOf[l][((int)b.y + 50) * SKP + x]; } } } LOG("%d monoliths, %d places where two are closer than 8 pixels, %d where one isn't in the rock", n, close, loose); expect(!close && !loose, "the monoliths stand in rock, with gaps between them"); }
    for (int k = 0; k < 6; k++) { drawSkyC(k * 620 + 150, k < 3 ? -60 : 30, 8 + k * 5.5f, 1, true); writePNG(fmt("test_results/87_stones%d.png", k).c_str(), 0, 0, W, H, 2); }
    // every color, four to a picture
    for (int p = 0; p * 4 < TINTS; p++) { static u32 four[H * W]; for (int q = 0; q < 4; q++) { const int t = tmin(p * 4 + q, TINTS - 1); drawSkyC(300 + t * 210, -40, 30, (t + p) % SKIES, true, t); for (int y = 0; y < H / 2; y++) for (int x = 0; x < W / 2; x++) four[(y + q / 2 * (H / 2)) * W + x + q % 2 * (W / 2)] = FB[(y + 90) * W + x + 200]; } memcpy(FB, four, sizeof four); writePNG(fmt("test_results/88_tints%d.png", p).c_str(), 0, 0, W, H, 2); }
    for (auto s : SKYCOL) { int was = -1; bool up = true; for (int i = 0; i < 10; i++) { int v = (s[i] & 255) + (s[i] >> 8 & 255) + (s[i] >> 16 & 255); up &= v > was; was = v; } expect(up, "a sky color goes from dark to light"); }
    // the three inside ones: pictures from the top, the middle and the bottom of a map, and no color that isn't the sky's
    for (int s = 3; s < SKIES; s++) { a = nowUs(); drawSkyC(0, 0, 0, s, true); LOG("%s made in %.0f ms, its light has %d white pixels", SKY_NAME[s], (nowUs() - a) / 1000, g_skyFull); for (int k = 0; k < 4; k++) { drawSkyC(k * 410 + s * 90, (int)lerpf(-200, 56, k / 3.f), 9 + k * 6.5f, s, true); int bad = 0; for (u32 c : FB) { bool in = false; for (int i = 0; i < 10; i++) in |= SKYCOL[SKY_TINT[s]][i] == c; bad += !in; } g_offB += bad; writePNG(fmt("test_results/89_%s%d.png", s == 3 ? "cathedral" : s == 4 ? "gut" : "city", k).c_str(), 0, 0, W, H, 2); } a = nowUs(); for (int i = 0; i < 50; i++) drawSkyC(i * 20, 0, i * .1f, s, true); LOG("drawing it: %.2f ms", (nowUs() - a) / 50000); }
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
#include "hudtest.h"
#include "styletest.h"
#include "styleideas.h"
#include "logos.h"
#include "forgelogo.h"
#include "forgefonts.h"

// Fingerprints of the world from many places, and how long each step of a frame takes ("pix" in obj\autotest). Run it before and after work
// on the way the ground is kept or drawn: the numbers have to stay the same
static u32 picHash() { u32 h = 2166136261u; for (u32 c : FB) h = (h ^ c) * 16777619u; return h; }
static void pixTests() {
    LOG("---- fingerprints ----"); double part[7] = {}; int n = 0;
    for (int m = 0; m < ISLEMAPS; m++) for (int k = 0; k < 2; k++) {
        g_madeMap = -1; emptyIsles(m); g_tick = 100; if (k) { uint32_t s = 5; for (int i = 0; i < 900; i++) { float x = frange(s, 0, (float)WW), y = frange(s, 100, (float)LAKE), r = frange(s, 5, 40); carveDisc(x, y, r); if (i & 1) burnDisc(x, y, r + 6); } setSoil((g_isleSoil + 3) % ZONES); }
        std::string l; for (int i = 0; i < 12; i++) { g_shake = 0; g_camX = (float)(i * 1371 % WW - 300); g_camY = (float)(i * 733 % (WH - H)); drawWorld(i * .7f); l += fmt(" %08x", picHash()); } LOG("%s %d:%s", ISLEMAP[m].name, k, l.c_str()); if (!k) { size_t n = 0; for (auto& c : g_soil.c) n += c.runs.size(); LOG("   the soil is %d ranges, %.1f MB, things %.1f MB; a byte for every pixel of the map would be %.1f MB", (int)n, g_soil.bytes() / 1048576., g_things.bytes() / 1048576., WW * (double)WH / 1048576); }
        for (int i = 0; i < 40; i++) { int sx = i * 97, sy = i * 55; float time = i * .1f; g_scrX = sx; g_scrY = sy; double t[8]; t[0] = nowUs(); isleSky(sx, sy, time); t[1] = nowUs(); readSky(); t[2] = nowUs(); lookAt(sx, sy); t[3] = nowUs(); par(H / 30, [&](int p) { drawGround(sx, sy, p * 30, p * 30 + 30); moonlight(sx, sy, p * 30, p * 30 + 30); }); t[4] = nowUs(); drawHeart(sx, sy, time); drawLake(sx, sy, time); t[5] = nowUs(); paintWorld(); t[6] = nowUs(); isleHud(); paintRest(); t[7] = nowUs(); for (int q = 0; q < 7; q++) part[q] += t[q + 1] - t[q]; n++; }
    }
    LOG("a frame in microseconds: sky %.0f, reading the sky %.0f, unrolling the ground %.0f, ground and moonlight %.0f, heart and lake %.0f, colors %.0f, HUD %.0f", part[0] / n, part[1] / n, part[2] / n, part[3] / n, part[4] / n, part[5] / n, part[6] / n);
    Level a = testLevel(1536, 1280, 3, 2, 5); std::string l; for (int z = 1; z < 9; z *= 2) { g_edZoom = z; edCenter(); edClamp(); if (z == 1) { g_camX = floorf(g_edVX); g_camY = floorf(g_edVY); drawWorld(3); } else edFar(3); l += fmt(" %08x", picHash()); } LOG("painted level:%s", l.c_str()); toTitle();
}

// The crosshair as the graphics card draws it, against the one in the pixels of the picture, and how long a frame takes from reading the
// mouse to handing it over. The window for it is never shown ("gpu" in obj\autotest)
static void gpuTests() {
    LOG("---- graphics card ----"); WNDCLASSA wc = {}; wc.lpfnWndProc = DefWindowProcA; wc.hInstance = GetModuleHandleA(0); wc.lpszClassName = "molestest"; RegisterClassA(&wc); g_wnd = CreateWindowA("molestest", "", WS_POPUP, 0, 0, 1920, 1080, 0, 0, wc.hInstance, 0);
    if (!vkInit(wc.hInstance, g_wnd)) { LOG("no Vulkan here, nothing tested: %s", g_vkErr); return; } g_madeMap = -1; emptyIsles(0); g_camX = 1500; g_camY = 900; static u32 bare[W * H], with[W * H]; drawWorld(1); paintRest(); memcpy(bare, FB, sizeof FB); std::vector<u32> pic;
    for (int k = 0; k < 4; k++) {
        static const int SIZE[4][2] = { { 1920, 1080 }, { 2560, 1440 }, { 1400, 900 }, { 640, 360 } }; const int w = SIZE[k][0], h = SIZE[k][1], s = tmin(w / W, h / H), ox = (w - W * s) / 2, oy = (h - H * s) / 2, x = 200 + k * 31, y = 120 + k * 17; int bad = 0;
        drawCursor(x, y); paintRest(); memcpy(with, FB, sizeof FB); memcpy(FB, bare, sizeof FB); if (!vkPicture(w, h, ox + x * s + s / 2, oy + y * s + s / 2, pic)) { expect(false, "a picture from the graphics card"); return; }
        for (int j = 0; j < H * s; j++) for (int i = 0; i < W * s; i++) bad += pic[(size_t)(oy + j) * w + ox + i] != (with[j / s * W + i / s] & 0xFFFFFF); LOG("%d x %d: %d pixels differ", w, h, bad); expect(!bad, "the crosshair looks the same as in the low resolution picture"); }
    if (vkPicture(1920, 1080, 701, 400, pic)) writePNG("test_results/10_cross.png", 640, 340, 160, 120, 6, pic.data(), 1920); { V.ext = { 1920, 1080 }; vkComputeViewport(); bool ok = true; for (int x : { 0, 701, 1919 }) { mouseAt(x, 400); ok &= g_crossX == x && fabsf(g_mouseX - (x + .5f) / 3) < .01f && g_curX == x / 3; } mouseAt(5000, -50); ok &= g_crossX == 1919 && g_crossY == 0 && g_curX == W - 1; expect(ok, "every real pixel counts for the mouse, and it stays in the picture"); }
    int n = 0; double waits = 0, now = 0; for (int i = 0; i < 90; i++) { double a = nowUs(); if (!vkBegin()) continue; double b = nowUs(); if (i % 3 == 0) { drawWorld(i * .1f); paintRest(); } vkShow(i % 3 == 0, i, i); double c = nowUs(); n++; waits += b - a; now += c - b; } vkDeviceWaitIdle(V.dev);
    LOG("%s, %d images: waiting for an image %.2f ms, which used to come after the mouse was read, and then %.2f ms from the mouse to the end of the frame", V.mailbox ? "the newest picture wins" : "one picture after the other", (int)V.imgs.size(), waits / tmax(1, n) / 1000, now / tmax(1, n) / 1000); expect(n > 60, "frames go out");
    V.queue = true; vkRecreate(); n = 0; waits = 0; for (int i = 0; i < 60; i++) { double a = nowUs(); bool ok = vkBegin(); waits += nowUs() - a; if (ok) { vkShow(i % 2 == 0, i, i); n++; } } LOG("on PCs that can't do that: %d of 60 frames with %d images, %.2f ms of waiting for each, all of it before the mouse is read", n, (int)V.imgs.size(), waits / 60000); expect(n > 30 && !V.mailbox, "it works there too"); V.queue = false; vkRecreate();
    // the whole loop of the game for three seconds, with a click in the middle that is pressed and released at once
    isleNew(0); g_mode = M_PLAY; g_bots = 7; timeBeginPeriod(1); static int timer; static bool shot; timer = 0; shot = g_lmb = false; SetWindowLongPtrA(g_wnd, GWLP_WNDPROC, (LONG_PTR)wndProc);
    SetTimer(g_wnd, 7, 500, [](HWND h, UINT, UINT_PTR, DWORD) { Pl& me = g_pl[g_self]; timer++; if (timer == 3) { for (int& c : me.cool) c = 0; me.draw = 0; LPARAM at = MAKELPARAM(1400, 200); SendMessageA(h, WM_LBUTTONDOWN, 1, at); SendMessageA(h, WM_LBUTTONUP, 0, at); } if (timer == 4) { shot = me.m.dead; for (int c : me.cool) shot |= c > 0; } if (timer == 6) g_quit = true; });
    V.shows = V.uploads = 0; const int t0 = g_tick; double a = nowUs(), c = cpuTime(); g_acc = 0; runGame(); a = (nowUs() - a) / 1e6; c = cpuTime() - c; g_quit = false; KillTimer(g_wnd, 7); ReleaseCapture(); timeEndPeriod(1); const int ticks = g_tick - t0;
    LOG("the game for %.1f s on a monitor with %.0f pictures a second: %d ticks, %d frames, %d of them with a new picture, %.0f%% of a core", a, refreshRate(), ticks, V.shows, V.uploads, c / a * 100); expect(fabs(ticks - a * 60) < 12 && V.uploads <= ticks + 3 && V.uploads > ticks * .8, "60 ticks a second, each of them drawn once"); expect(V.shows > a * refreshRate() * .9 || !V.mailbox, "the crosshair moves as often as the monitor shows something");
    expect(shot, "a click that is shorter than a tick shoots"); g_mode = M_TITLE; leaveGame("");
}
static int runTests() {
    strcpy(g_logPath, "test_results/log.txt"); SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS);
    // a word in obj\autotest runs only a part of it, which takes seconds instead of minutes
    char s[80] = {}; if (FILE* f = fopen("obj/autotest", "rb")) { fread(s, 1, sizeof s - 1, f); fclose(f); s[strcspn(s, "\r\n")] = 0; }
    styleStart(); auto is = [&](const char* w) { return !strncmp(s, w, strlen(w)); }; bool one = true;
    if (is("join ")) joinTest(s + 5); else if (is("serve")) serverTest(); else if (is("pix")) pixTests(); else if (is("hud")) hudTests(); else if (is("music")) musicTests(); else if (is("styles")) styleTests(); else if (is("ideas")) ideaTests(); else if (is("logos")) logoTests(); else if (is("forged")) forgedTests(); else if (is("fonts")) fontTests(); else if (is("gpu")) { pixTests(); gpuTests(); } else if (is("edit")) editTests(); else if (is("ice")) iceTests(); else if (is("sky")) skyTests(); else if (is("look")) { lookTests(); if (strstr(s, "fight")) fightTests(); if (strstr(s, "menu")) menuTests(); } else if (is("fight")) fightTests(); else if (is("menu")) menuTests(); else if (is("flesh")) fleshTests(); else if (is("isles")) islesTests(); else one = false;
    if (!one) { basicTests(); forgedTests(); skyTests(); styleTests(); hudTests(); lookTests(); fightTests(); menuTests(); islesTests(); fleshTests(); editTests(); pixTests(); gpuTests(); }
    expect(!g_offB, "no color that isn't in the palettes"); LOG("%d failures%s", g_fails, one ? fmt(" (only a part was tested: %s)", s).c_str() : ""); return g_fails;
}

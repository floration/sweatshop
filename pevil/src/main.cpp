// PEVIL - build an abomination out of meat and bone, send it out to take human skulls, and let the flesh spread.
// Win32 + Vulkan + waveOut. No third-party code beyond the Khronos headers that declare the Vulkan API.
#include "draw.h"
#include <windowsx.h>

static FILE* g_log; static HWND g_wnd; static bool g_quiet;
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "PEVIL", MB_ICONERROR | MB_OK); ExitProcess(1); }

static bool g_running = true, g_fullscreen = false; static WINDOWPLACEMENT g_wp = { sizeof g_wp };
static void setCapture(bool on) {
    if (on == G.captured || g_quiet) return; G.captured = on;   // the self test never takes the mouse
    if (on) { RECT r; GetClientRect(g_wnd, &r); POINT a = { r.left, r.top }, b = { r.right, r.bottom }; ClientToScreen(g_wnd, &a); ClientToScreen(g_wnd, &b); RECT c = { a.x, a.y, b.x, b.y }; ClipCursor(&c); while (ShowCursor(FALSE) >= 0) {} }
    else { ClipCursor(0); while (ShowCursor(TRUE) < 0) {} }
}
// While the pointer is hidden it stays inside the window. Checked every frame: Windows drops the lock whenever another window pops up.
static void keepPointer(HWND w, bool hidden) {
    static bool on = false; if (GetForegroundWindow() != w || IsIconic(w)) hidden = false; if (!hidden) { if (on) ClipCursor(0); on = false; return; }
    RECT r, c; GetClientRect(w, &r); MapWindowPoints(w, 0, (POINT*)&r, 2); if (!on || !GetClipCursor(&c) || !EqualRect(&c, &r)) ClipCursor(&r); on = true;
}
static void setFullscreen(bool on) {
    g_fullscreen = on; DWORD st = GetWindowLong(g_wnd, GWL_STYLE);
    if (on) { MONITORINFO mi = { sizeof mi }; GetWindowPlacement(g_wnd, &g_wp); GetMonitorInfo(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi); SetWindowLong(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW);
        SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    else { SetWindowLong(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    G.rr.dirty = true; if (G.captured) { G.captured = false; setCapture(true); }
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CLOSE: g_running = false; return 0;
    case WM_SIZE: G.rr.dirty = true; return 0;
    case WM_KILLFOCUS: memset(G.key, 0, sizeof G.key); G.lmb = G.rmb = false; setCapture(false); if (G.mode == MD_RAID) G.paused = true; return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: if (w < 256) { if (!(l & (1 << 30))) G.keyHit[w] = true; G.key[w] = true; } if (w == VK_F4 && (GetKeyState(VK_MENU) & 0x8000)) g_running = false; return 0;
    case WM_KEYUP: case WM_SYSKEYUP: if (w < 256) G.key[w] = false; return 0;
    case WM_MOUSEMOVE: { float s = (float)tmax(1, G.rr.scale); float nx = GET_X_LPARAM(l) / s, ny = GET_Y_LPARAM(l) / s; if (!G.captured) { if (G.rmb) G.rmbDrag += fabsf(nx - G.mx) + fabsf(ny - G.my); if (G.rmb) { G.mdx += (nx - G.mx) * s; G.mdy += (ny - G.my) * s; } } G.mx = nx; G.my = ny; } return 0;
    case WM_LBUTTONDOWN: G.lmb = G.lmbHit = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: G.lmb = false; G.lmbUp = true; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: G.rmb = G.rmbHit = true; G.rmbDrag = 0; SetCapture(h); return 0;
    case WM_RBUTTONUP: G.rmb = false; G.rmbUp = true; ReleaseCapture(); return 0;
    case WM_MOUSEWHEEL: G.wheel += GET_WHEEL_DELTA_WPARAM(w) / 120.0f; return 0;
    case WM_INPUT: { if (!G.captured) break; RAWINPUT ri; UINT sz = sizeof ri; if (GetRawInputData((HRAWINPUT)l, RID_INPUT, &ri, &sz, sizeof(RAWINPUTHEADER)) != (UINT)-1 && ri.header.dwType == RIM_TYPEMOUSE && !(ri.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) { G.mdx += ri.data.mouse.lLastX; G.mdy += ri.data.mouse.lLastY; } } break;
    }
    return DefWindowProcA(h, m, w, l);
}

// ---------------------------------------------------------------- game flow
static vec3 pitSpot() { return G.nodes[0].p; }
static void enterBuild() {
    G.mode = MD_BUILD; G.modeT = 0; setCapture(false); spawnBeast(pitSpot(), 0); G.b.pitch = G.b.roll = 0; G.buildYaw = .7f; G.buildPitch = .45f; G.buildDist = 6 + G.b.radius * 2.2f; G.au.drone = 1; G.tipT = 0;
}
static void enterRaid() {
    G.mode = MD_RAID; G.modeT = 0; G.paused = false; setCapture(true); spawnBeast(pitSpot(), G.b.yaw); G.camYaw = G.b.yaw; G.camPitch = .32f; G.au.drone = 0; G.au.ui(S_ROAR, 1.0f, .9f);
    msg(V(1, .8f, .6f), "UNLEASHED. KILL THEM. TAKE THEIR SKULLS. BRING THEM HOME.");
}
static void newGame(u32 seed) {
    genWorld(seed); std::vector<TerrV> tv; std::vector<u32> ix; terrainMesh(tv, ix); G.rr.setTerrain(tv, ix); terrainColours();
    defaultBlueprint(G.b.bp); G.b.skulls = 0; spawnBeast(pitSpot(), 0); G.playT = 0; G.time = 0;
    LOG("new world %u: %d trees, %d huts, %d people", seed, (int)G.trees.size(), (int)G.huts.size(), (int)G.men.size());
}

// ---------------------------------------------------------------- build mode
static bool rayBox(vec3 o, vec3 d, vec3 lo, vec3 hi, float& t, int& face) {
    float tn = -1e9f, tf = 1e9f; int fn = -1; const float* O = &o.x; const float* D = &d.x; const float* L = &lo.x; const float* Hh = &hi.x;
    for (int a = 0; a < 3; a++) { if (fabsf(D[a]) < 1e-8f) { if (O[a] < L[a] || O[a] > Hh[a]) return false; continue; }
        float t1 = (L[a] - O[a]) / D[a], t2 = (Hh[a] - O[a]) / D[a]; int f1 = a * 2 + 1, f2 = a * 2; if (t1 > t2) { float s = t1; t1 = t2; t2 = s; int q = f1; f1 = f2; f2 = q; }
        if (t1 > tn) { tn = t1; fn = f1; } tf = tmin(tf, t2); }
    if (tn > tf || tf < 0 || fn < 0) return false; t = tn; face = fn; return true;   // face: the outward normal hit (0 +x, 1 -x, 2 +y, 3 -y, 4 +z, 5 -z)
}
static vec3 mouseRay() { float u = (G.mx + .5f) / G.rr.W * 2 - 1, v = (G.my + .5f) / G.rr.H * 2 - 1; return norm(G.camF + G.camR * (u * G.tx) - G.camU * (v * G.ty)); }
static bool canPlace(int t, int x, int y, int z, int dir, int parent) {
    if (abs(x) > BX || abs(z) > BX || y < BYLO || y > BYHI) return false; if (findPart(G.b.bp, x, y, z) >= 0) return false; if (parent < 0 || !isBlock(G.b.bp[parent].t)) return false; (void)t; (void)dir; return true;
}
static void tip(const char* s) { snprintf(G.tip, sizeof G.tip, "%s", s); G.tipT = 2.5f; }
static void afterEdit() { vec3 p = G.b.pos; float y = G.b.yaw; spawnBeast(p, y); G.b.pitch = G.b.roll = 0; }
static void removePart(int i) {
    std::vector<BPart>& bp = G.b.bp; if (i < 0 || bp[i].t == P_CORE) return; G.bank += PI_[bp[i].t].cost; bp.erase(bp.begin() + i);
    std::vector<bool> alive(bp.size(), true); std::vector<bool> got = connected(bp, alive); int lost = 0;
    for (int k = (int)bp.size() - 1; k >= 0; k--) if (!got[k]) { G.bank += PI_[bp[k].t].cost; bp.erase(bp.begin() + k); lost++; }
    if (lost) tip(fmt("%d PART%s FELL OFF WITH IT (REFUNDED)", lost, lost > 1 ? "S" : ""));
}
struct UiRow { float x, y, w, h; };
static UiRow partRow(int t) { UiRow r = { 6, 34.0f + (t - 1) * 13, 118, 12 }; return r; }
static UiRow swatch(int i) { UiRow r = { 6.0f + i * 13, 34.0f + (P_COUNT - 1) * 13 + 22, 12, 12 }; return r; }
static UiRow unleashBtn() { UiRow r = { (float)G.rr.W - 116, (float)G.rr.H - 30, 110, 22 }; return r; }
static bool inRow(UiRow r) { return G.mx >= r.x && G.mx < r.x + r.w && G.my >= r.y && G.my < r.y + r.h; }
static bool overPanel() { return G.mx < 132 && G.my < 34 + (P_COUNT - 1) * 13 + 40; }

static void updateBuild(float dt) {
    Beast& b = G.b; G.tipT -= dt;
    // camera: right-drag orbits, wheel zooms
    G.buildYaw += G.mdx * .006f; G.buildPitch = clampf(G.buildPitch + G.mdy * .005f, -.2f, 1.3f); G.buildDist = clampf(G.buildDist - G.wheel * 1.2f, 4, 30);
    for (int k = 1; k <= 9; k++) if (G.keyHit['0' + k]) { G.tool = k; G.painting = false; G.au.ui(S_UI, .4f); }
    if (G.keyHit['0']) { G.tool = 10; G.painting = false; } if (G.keyHit[VK_OEM_MINUS]) { G.tool = 11; G.painting = false; }
    if (G.keyHit['P']) G.painting = !G.painting; if (G.keyHit[VK_OEM_4]) { G.paintSel = (G.paintSel + NPAINT - 1) % NPAINT; G.painting = true; } if (G.keyHit[VK_OEM_6]) { G.paintSel = (G.paintSel + 1) % NPAINT; G.painting = true; }
    if (G.keyHit['X']) { G.mirror = !G.mirror; tip(G.mirror ? "MIRROR ON" : "MIRROR OFF"); }
    if (G.keyHit['C']) { for (int i = (int)b.bp.size() - 1; i >= 0; i--) if (b.bp[i].t != P_CORE) { G.bank += PI_[b.bp[i].t].cost; b.bp.erase(b.bp.begin() + i); } afterEdit(); tip("STRIPPED TO THE HEART. EVERYTHING REFUNDED."); G.au.ui(S_REMOVE, .8f); }
    if (G.keyHit[VK_RETURN] || G.keyHit[VK_SPACE] || (G.lmbHit && inRow(unleashBtn()))) { enterRaid(); return; }
    // the palette
    if (G.lmbHit) { for (int t = 1; t < P_COUNT; t++) if (inRow(partRow(t))) { G.tool = t; G.painting = false; G.au.ui(S_UI, .4f); G.lmbHit = false; }
        for (int i = 0; i < NPAINT; i++) if (inRow(swatch(i))) { G.paintSel = i; G.painting = true; G.au.ui(S_UI, .4f); G.lmbHit = false; } }
    // what's under the mouse
    Xf B = b.B; vec3 o = G.camPos, d = mouseRay(); vec3 ax[3] = { norm(B.x), norm(B.y), norm(B.z) }; vec3 lo_ = o - B.t; vec3 lo = V(dot(lo_, ax[0]), dot(lo_, ax[1]), dot(lo_, ax[2])), ld = V(dot(d, ax[0]), dot(d, ax[1]), dot(d, ax[2]));
    G.hovPart = -1; G.hovValid = false; float bt = 1e9f; int bf = -1;
    if (!overPanel()) for (size_t i = 0; i < b.bp.size(); i++) { vec3 c = cellL(b.bp[i]); float t; int f; if (rayBox(lo, ld, c - V(CELL * .5f, CELL * .5f, CELL * .5f), c + V(CELL * .5f, CELL * .5f, CELL * .5f), t, f) && t < bt) { bt = t; bf = f; G.hovPart = (int)i; } }
    if (G.hovPart >= 0) { const BPart& p = b.bp[G.hovPart]; G.hovDir = bf; G.hovCell[0] = p.x + DIRS[bf][0]; G.hovCell[1] = p.y + DIRS[bf][1]; G.hovCell[2] = p.z + DIRS[bf][2];
        G.hovValid = !G.painting && canPlace(G.tool, G.hovCell[0], G.hovCell[1], G.hovCell[2], bf, G.hovPart); }
    if (G.lmbHit && G.hovPart >= 0) {
        if (G.painting) { int hp = G.hovPart; BPart& p = b.bp[hp]; p.paint = G.paintSel; if (G.mirror) { int m = findPart(b.bp, -p.x, p.y, p.z); if (m >= 0) b.bp[m].paint = G.paintSel; } G.au.ui(S_SQUELCH, .5f, 1.4f); }
        else if (!isBlock(b.bp[G.hovPart].t)) { tip("PARTS ONLY GROW FROM HEART, BONE, MUSCLE, LIGAMENT OR GUT."); G.au.ui(S_UI, .4f, .6f); }
        else if (!G.hovValid) { tip("NO ROOM THERE."); G.au.ui(S_UI, .4f, .6f); }
        else { int cost = PI_[G.tool].cost; int x = G.hovCell[0], y = G.hovCell[1], z = G.hovCell[2], dir = G.hovDir;
            bool mir = G.mirror && x != 0; int mdir = dir == 0 ? 1 : dir == 1 ? 0 : dir; int mpar = mir ? findPart(b.bp, -(x - DIRS[dir][0]), y - DIRS[dir][1], z - DIRS[dir][2]) : -1;
            bool mok = mir && canPlace(G.tool, -x, y, z, mdir, mpar);
            int total = cost * (mok ? 2 : 1);
            if (G.bank < cost) { tip(fmt("NEED %d SKULLS. GO AND GET SOME.", cost)); G.au.ui(S_UI, .4f, .6f); }
            else { BPart np = { G.tool, x, y, z, dir, G.paintSel != 0 && G.painting ? G.paintSel : 0 }; b.bp.push_back(np); G.bank -= cost;
                if (mok && G.bank >= cost) { BPart mp = np; mp.x = -x; mp.dir = mdir; b.bp.push_back(mp); G.bank -= cost; } (void)total;
                afterEdit(); G.au.ui(S_PLACE, .8f, rnd(.9f, 1.1f)); G.au.ui(G.tool == P_BONE ? S_CRUNCH : S_SQUELCH, .5f); } }
    }
    if (G.rmbUp && G.rmbDrag < 4 && G.hovPart >= 0) {
        int hp = G.hovPart; const BPart p = b.bp[hp]; if (p.t == P_CORE) tip("THE HEART STAYS.");
        else { removePart(hp); if (G.mirror && p.x != 0) { int m = findPart(b.bp, -p.x, p.y, p.z); if (m >= 0 && b.bp[m].t == p.t) removePart(m); } afterEdit(); G.au.ui(S_REMOVE, .8f); }
    }
    updateBeast(dt, V(0, 0, 0), false, false); b.pitch = b.roll = 0; b.B = bodyXf(b);
}

// ---------------------------------------------------------------- HUD
static void minimap(Ui& u, float x0, float y0, float sz, bool big) {
    u.rect(x0 - 2, y0 - 2, sz + 4, sz + 4, 0, 0, 0, .75f); u.rect(x0, y0, sz, sz, .22f, .3f, .15f, .9f);
    int step = big ? 1 : 2; float cs = sz / CN * step;
    for (int z = 0; z < CN; z += step) for (int x = 0; x < CN; x += step) { float k = G.corr[z * CN + x]; if (k < .08f) continue; u.rect(x0 + x * sz / CN, y0 + z * sz / CN, cs + .5f, cs + .5f, .55f, .05f, .08f, .25f + .7f * k); }
    auto M = [&](vec3 p, float& mx, float& my) { mx = x0 + (p.x + HALF) / (2 * HALF) * sz; my = y0 + (p.z + HALF) / (2 * HALF) * sz; };
    float mx, my;
    for (auto& v : G.vil) { M(v.c, mx, my); if (v.razed) u.rect(mx - 2, my - 2, 4, 4, 1, .2f, .2f); else { u.rect(mx - 2, my - 2, 4, 4, .95f, .9f, .8f); if (big) u.text(mx + 4, my - 3, v.name, 1, V(.95f, .9f, .8f)); } }
    for (auto& m : G.men) if (m.alive && m.band >= 0) { M(m.p, mx, my); u.rect(mx - .5f, my - .5f, 1.5f, 1.5f, 1, .6f, .1f); }
    if (!G.nodes.empty()) { M(G.nodes[0].p, mx, my); u.rect(mx - 3, my - 3, 6, 6, .9f, .2f, .5f); if (big) u.text(mx + 5, my - 3, "THE PIT", 1, V(1, .5f, .7f)); }
    if (!G.b.dead) { M(G.b.pos, mx, my); vec3 f = dirFrom(G.b.yaw, 0); u.rect(mx - 1.5f, my - 1.5f, 3, 3, 1, 1, .2f); u.rect(mx + f.x * 3 - .5f, my + f.z * 3 - .5f, 2, 2, 1, 1, .2f); }
}
static void hud(float dt) {
    Ui& u = G.ui; float W = (float)G.rr.W, H = (float)G.rr.H; Beast& b = G.b;
    if (G.mode == MD_TITLE) {
        u.rect(0, 0, W, H, 0, 0, 0, .25f);
        float t = G.time; u.textC(W / 2 + 3, H * .22f + 3, "PEVIL", 8, V(.3f, 0, 0)); u.textC(W / 2, H * .22f, "PEVIL", 8, V(.85f + .1f * sinf(t * 3), .1f, .1f));
        u.textC(W / 2, H * .22f + 72, "BUILD AN ABOMINATION. TAKE THEIR SKULLS. MAKE THE LAND FLESH.", 1, V(1, .85f, .75f));
        if (fmodf(t, 1.2f) < .8f) u.textC(W / 2, H * .7f, "CLICK TO BEGIN", 2, V(1, 1, 1));
        u.textC(W / 2, H - 14, "F11 FULLSCREEN   ESC QUIT", 1, V(.7f, .7f, .7f));
        return;
    }
    // messages
    for (int i = 0; i < G.nmsg; i++) { Msg& m = G.msgs[i]; float a = clampf(6 - m.t, 0, 1); u.textC(W / 2, 22.0f + i * 10, m.s, 1, m.col, a); }
    if (G.mode == MD_BUILD) {
        u.textC(W / 2, 6, "THE PIT", 1, V(1, .5f, .5f));
        u.rect(2, 2, 130, 30, 0, 0, 0, .6f); u.text(8, 7, fmt("SKULLS %d", G.bank), 2, V(1, .9f, .7f));
        u.rect(2, 32, 130, (P_COUNT - 1) * 13 + 40, 0, 0, 0, .55f);
        const char* keys[12] = { "", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "-" };
        for (int t = 1; t < P_COUNT; t++) { UiRow r = partRow(t); bool sel = G.tool == t && !G.painting, hov = inRow(r); if (sel) u.rect(r.x - 2, r.y - 1, r.w + 4, r.h + 1, .5f, .08f, .08f, .9f); else if (hov) u.rect(r.x - 2, r.y - 1, r.w + 4, r.h + 1, .3f, .1f, .1f, .6f);
            u.rectC(r.x, r.y + 2, 7, 7, PI_[t].col); bool afford = G.bank >= PI_[t].cost; u.text(r.x + 10, r.y + 2, keys[t], 1, V(.6f, .6f, .6f)); u.text(r.x + 22, r.y + 2, PI_[t].name, 1, afford ? V(1, 1, 1) : V(.5f, .45f, .45f)); u.textR(r.x + r.w, r.y + 2, fmt("%d", PI_[t].cost), 1, afford ? V(1, .85f, .6f) : V(.6f, .3f, .3f)); }
        u.text(8, swatch(0).y - 11, G.painting ? fmt("PAINT: %s", PAINTN[G.paintSel]) : "PAINT (P)", 1, G.painting ? V(1, .9f, .6f) : V(.7f, .7f, .7f));
        for (int i = 0; i < NPAINT; i++) { UiRow r = swatch(i); if (G.painting && G.paintSel == i) u.rect(r.x - 1, r.y - 1, r.w + 2, r.h + 2, 1, 1, 1); u.rectC(r.x, r.y, r.w, r.h, i ? PAINT[i] : V(.4f, .4f, .4f)); if (!i) u.text(r.x + 3, r.y + 3, "N", 1, V(1, 1, 1)); }
        // stats
        float sx = W - 128; u.rect(sx - 4, 2, 130, 112, 0, 0, 0, .55f); u.text(sx, 7, "ABOMINATION", 1, V(1, .5f, .5f));
        const char* L[9] = { "PARTS", "FLESH", "WEIGHT", "SPEED", "LEGS", "DAMAGE", "STRIKES", "CARRIES", "VALUE" };
        int weapons = 0; for (auto& p : b.bp) if (p.t == P_CLAW || p.t == P_JAW || p.t == P_TENTACLE || p.t == P_HORN || p.t == P_SPINE) weapons++;
        const char* Vv[9] = { fmt("%d", (int)b.bp.size()), fmt("%d", (int)b.hpMax), fmt("%.1f", b.mass), fmt("%.1f M/S", b.speed), b.legs ? fmt("%d", b.legs) : "NONE - IT CRAWLS", fmt("X%.1f", b.damageMul), fmt("%d WEAPON%s", weapons, weapons == 1 ? "" : "S"), fmt("%d SKULLS", b.carry), fmt("%d", blueprintCost(b.bp)) };
        for (int i = 0; i < 9; i++) { u.text(sx, 19.0f + i * 10, L[i], 1, V(.7f, .7f, .7f)); u.textR(sx + 122, 19.0f + i * 10, Vv[i], 1, i == 4 && !b.legs ? V(1, .4f, .3f) : V(1, 1, 1)); }
        // the selected part
        const char* desc = G.painting ? "CLICK A PART TO PAINT IT. [ ] CHANGE COLOUR." : PI_[G.tool].desc; u.rect(2, H - 44, W * .62f, 22, 0, 0, 0, .55f);
        u.text(8, H - 40, G.painting ? "PAINT" : PI_[G.tool].name, 1, V(1, .6f, .5f)); u.text(8, H - 30, desc, 1, V(1, 1, 1));
        u.text(8, H - 12, fmt("LMB GROW   RMB CUT   RMB-DRAG TURN   WHEEL ZOOM   X MIRROR %s   C STRIP", G.mirror ? "ON" : "OFF"), 1, V(.75f, .75f, .75f));
        UiRow ub = unleashBtn(); bool h = inRow(ub); u.rect(ub.x, ub.y, ub.w, ub.h, h ? .7f : .5f, .05f, .05f, .95f); u.frame(ub.x, ub.y, ub.w, ub.h, V(1, .4f, .4f)); u.textC(ub.x + ub.w / 2, ub.y + 4, "UNLEASH", 1, V(1, 1, 1)); u.textC(ub.x + ub.w / 2, ub.y + 13, "ENTER", 1, V(1, .7f, .7f));
        if (G.tipT > 0) u.textC(W / 2, H * .62f, G.tip, 1, V(1, .9f, .5f), clampf(G.tipT, 0, 1));
        return;
    }
    // raid
    u.rect(2, 2, 150, 58, 0, 0, 0, .5f);
    if (!b.dead) { u.text(6, 6, "FLESH", 1, V(1, .6f, .6f)); u.bar(44, 6, 102, 6, b.hpNow / tmax(1.0f, b.hpMax), V(.8f, .1f, .12f)); int al = 0; for (auto& l : b.lp) if (l.alive) al++; u.text(6, 16, fmt("PARTS %d/%d", al, (int)b.bp.size()), 1, al < (int)b.bp.size() ? V(1, .6f, .4f) : V(.85f, .85f, .85f)); }
    u.text(6, 27, fmt("SKULLS %d/%d", b.skulls, b.carry), 1, b.skulls >= b.carry ? V(1, .5f, .3f) : V(1, .92f, .75f)); u.text(90, 27, fmt("PIT %d", G.bank), 1, V(1, .7f, .6f));
    u.text(6, 38, "LUNGE", 1, V(.8f, .8f, .8f)); u.bar(44, 39, 40, 4, 1 - b.lungeCd / 2.6f, V(.9f, .7f, .3f)); u.text(90, 38, "ROAR", 1, V(.8f, .8f, .8f)); u.bar(118, 39, 28, 4, 1 - b.roarCd / 10, V(.9f, .3f, .3f));
    u.text(6, 49, fmt("RAZED %d/%d   KILLS %d", G.razedCount, NV, G.kills), 1, V(.85f, .8f, .8f));
    float ms = 92; minimap(u, W - ms - 6, 6, ms, false);
    for (size_t i = 0; i < G.nodes.size(); i++) { Node& n = G.nodes[i]; if (!n.alive || n.hurtT <= 0) continue; const char* nm = i == 0 ? "THE PIT" : G.vil[n.village].name;
        float y = H * .2f + 40; if (fmodf(G.time, .8f) < .55f) u.textC(W / 2, y, fmt("%s IS UNDER ATTACK!", nm), 1, V(1, .4f, .2f)); u.bar(W / 2 - 50, y + 10, 100, 4, n.hp / n.maxHp, V(.8f, .1f, .3f)); break; }
    if (!b.dead && nodeUnder(b.pos) == 0) u.textC(W / 2, H - 34, "B - RESHAPE YOUR ABOMINATION", 1, V(1, .8f, .5f));
    if (G.hurtFlash > 0) { float a = G.hurtFlash * .35f; u.rect(0, 0, W, 6, .8f, 0, 0, a); u.rect(0, H - 6, W, 6, .8f, 0, 0, a); u.rect(0, 0, 6, H, .8f, 0, 0, a); u.rect(W - 6, 0, 6, H, .8f, 0, 0, a); }
    if (b.dead) { u.rect(0, 0, W, H, .25f, 0, 0, clampf(b.deadT * .3f, 0, .6f)); u.textC(W / 2, H * .4f, "BUTCHERED", 3, V(1, .2f, .2f)); }
    u.textC(W / 2, H - 12, "WASD MOVE   MOUSE LOOK   LMB LUNGE   RMB ROAR   M MAP   ESC PAUSE", 1, V(.7f, .7f, .7f), .8f);
    if (G.bigMap) { float s = tmin(W, H) - 40; minimap(u, (W - s) / 2, (H - s) / 2, s, true); }
    if (G.mode == MD_WIN || G.mode == MD_LOSE) { u.rect(0, 0, W, H, 0, 0, 0, clampf(G.modeT * .4f, 0, .7f));
        bool win = G.mode == MD_WIN; u.textC(W / 2, H * .3f, win ? "THE LAND IS FLESH" : "THE PIT IS BURNED OUT", 3, win ? V(1, .25f, .25f) : V(.8f, .8f, .9f));
        u.textC(W / 2, H * .3f + 34, win ? "EVERY VILLAGE IS RAZED. NOTHING HUMAN IS LEFT TO SCREAM." : "THE HUMANS PUT FIRE TO YOUR HEART.", 1, V(1, .9f, .8f));
        u.textC(W / 2, H * .3f + 50, fmt("%d KILLS   %d SKULLS FED TO THE PIT   %d PARTS LOST   %d:%02d", G.kills, G.deposited, G.partsLost, (int)G.playT / 60, (int)G.playT % 60), 1, V(.9f, .9f, .9f));
        if (G.modeT > 2) u.textC(W / 2, H * .7f, "ENTER - A NEW WORLD", 2, V(1, 1, 1)); }
    else if (G.paused) { u.rect(0, 0, W, H, 0, 0, 0, .55f); u.textC(W / 2, H * .38f, "PAUSED", 3, V(1, .5f, .5f)); u.textC(W / 2, H * .38f + 30, "CLICK TO RESUME     Q TO QUIT", 1, V(1, 1, 1)); }
    (void)dt;
}

// ---------------------------------------------------------------- frame
static void setCamera(vec3 eye, vec3 target) {
    G.camPos = eye; G.camF = norm(target - eye); G.camR = norm(cross(G.camF, V(0, 1, 0))); G.camU = cross(G.camR, G.camF);
    float fov = 62 * PI / 180; G.ty = tanf(fov / 2); G.tx = G.ty * G.rr.W / (float)tmax(1, G.rr.H);
}
static void frame(float dt, float t) {
    Beast& b = G.b;
    // camera
    if (G.mode == MD_TITLE) { float a = t * .07f; vec3 c = pitSpot(); vec3 eye = c + V(sinf(a) * 34, 15, cosf(a) * 34); eye.y = tmax(eye.y, groundY(eye.x, eye.z) + 4); setCamera(eye, c + V(0, 3, 0)); }
    else if (G.mode == MD_BUILD) { vec3 c = b.pos + V(0, .4f, 0); vec3 d = dirFrom(G.buildYaw, -G.buildPitch); vec3 eye = c - d * G.buildDist; eye.y = tmax(eye.y, groundY(eye.x, eye.z) + .5f); setCamera(eye, c); }
    else { vec3 c = b.pos + V(0, 1.0f + b.radius * .3f, 0); float dist = (6.5f + b.radius * 2.0f) * G.camDist; vec3 d = dirFrom(G.camYaw, -G.camPitch); vec3 eye = c - d * dist; float gy = groundY(eye.x, eye.z) + .8f; if (eye.y < gy) eye.y = gy;
        if (G.shake > 0) eye = eye + rndDir() * (G.shake * .25f); setCamera(eye, c); }
    // world tint: the deeper in the flesh, the redder the sky
    float k = G.mode == MD_TITLE ? .5f : corrAt(G.camPos.x, G.camPos.z); FrameDesc& f = G.fd; f.clear();
    f.cam = G.camPos; f.right = G.camR; f.up = G.camU; f.fwd = G.camF; f.tx = G.tx; f.ty = G.ty; f.zn = .1f; f.zf = 900; f.time = t;
    f.sun = norm(V(.45f, .55f, .3f)); f.fog = mix(V(.7f, .74f, .78f), V(.5f, .16f, .14f), k); f.sky = mix(V(.36f, .52f, .82f), V(.3f, .06f, .08f), k); f.fogDensity = .0065f + .004f * k; f.corrupt = k;
    float hb = fmodf(t * 1.1f, 1.0f); f.pulse = hb < .12f ? sinf(PI * hb / .12f) : (hb > .2f && hb < .3f ? sinf(PI * (hb - .2f) / .1f) * .7f : 0);
    drawWorld(t, G.mode == MD_BUILD);
    if (G.mode == MD_BUILD) {
        // ghost of what would grow
        if (G.hovPart >= 0 && !G.painting) { BPart gp = { G.tool, G.hovCell[0], G.hovCell[1], G.hovCell[2], G.hovDir, 0 }; float pul = .5f + .5f * sinf(t * 8);
            if (G.hovValid) { bool afford = G.bank >= PI_[G.tool].cost; size_t before[M_COUNT]; for (int m = 0; m < M_COUNT; m++) before[m] = f.inst[m].size(); drawPart(b.B, gp, 0, .3f + .3f * pul, t);
                for (int m = 0; m < M_COUNT; m++) for (size_t i = before[m]; i < f.inst[m].size(); i++) { Inst& in = f.inst[m][i]; in.tint[0] = afford ? .3f : 1; in.tint[1] = afford ? 1 : .2f; in.tint[2] = afford ? .4f : .2f; in.misc[0] = .6f + .4f * pul; } } }
        for (size_t i = 0; i < b.bp.size(); i++) drawPart(b.B, b.bp[i], &b.lp[i], (int)i == G.hovPart ? .25f + .15f * sinf(t * 8) : 0, t);
        vec3 fw = rot(b.B, V(0, 0, -1)); vec3 a0 = onGround(b.pos + fw * (b.radius + 2.2f)) + V(0, .15f, 0); add(M_CONE, xfSeg(a0, a0 + fw * 1.2f, .45f), V(1, .3f, .2f), .5f + .3f * sinf(t * 4));
        groundDisc(onGround(b.pos), b.radius * 1.3f + .8f, V(0, 0, 0), .45f);
    } else if (G.mode != MD_TITLE) drawBeast(t);
    else drawBeast(t);
    G.ui.out = &f.ui; G.ui.W = G.rr.W; G.ui.H = G.rr.H; hud(dt);
    G.rr.draw(f, G.tcol, G.tver);
}

static void simulate(float dt) {
    Beast& b = G.b; G.time += dt; G.modeT += dt; for (int i = 0; i < G.nmsg; i++) G.msgs[i].t += dt;
    G.shake = tmax(0.0f, G.shake - dt * 2); G.hurtFlash = tmax(0.0f, G.hurtFlash - dt * 1.5f);
    if (G.mode == MD_TITLE) { tickWorld(dt); updateEffects(dt); updatePeople(dt); updateBeast(dt, V(0, 0, 0), false, false); return; }
    if (G.mode == MD_BUILD) { tickWorld(dt); updateEffects(dt); updateBuild(dt); return; }
    if (G.paused || G.mode == MD_WIN || G.mode == MD_LOSE) { updateEffects(dt * (G.paused ? 0 : 1)); return; }
    G.playT += dt;
    // input -> the beast
    G.camYaw = wrapAngle(G.camYaw + G.mdx * .0025f); G.camPitch = clampf(G.camPitch + G.mdy * .0022f, -.25f, 1.2f); G.camDist = clampf(G.camDist - G.wheel * .1f, .55f, 2.2f);
    vec3 cf = dirFrom(G.camYaw, 0), cr = V(cosf(G.camYaw), 0, sinf(G.camYaw)); vec3 mv = V(0, 0, 0);
    if (G.key['W'] || G.key[VK_UP]) mv += cf; if (G.key['S'] || G.key[VK_DOWN]) mv -= cf; if (G.key['D'] || G.key[VK_RIGHT]) mv += cr; if (G.key['A'] || G.key[VK_LEFT]) mv -= cr;
    if (len(mv) > 1) mv = norm(mv);
    bool lunge = G.lmbHit || G.keyHit[VK_SPACE], roar = G.rmbHit || G.keyHit['E'] || G.keyHit['R'];
    tickWorld(dt); updateBeast(dt, mv, lunge, roar); nodeService(dt); updatePeople(dt); updateEffects(dt);
    G.au.heart = b.dead ? 0 : corrAt(b.pos.x, b.pos.z); G.au.heartRate = 1.0f + (b.hpMax > 0 ? (1 - b.hpNow / b.hpMax) : 0) * 1.4f;
    if (b.dead && b.deadT > 4) { enterBuild(); msg(V(1, .6f, .5f), "IT GREW BACK FROM THE PIT. RESHAPE IT, THEN UNLEASH IT AGAIN."); }
    if (!b.dead && G.keyHit['B'] && nodeUnder(b.pos) == 0) enterBuild();
    if (G.razedCount >= NV && G.mode == MD_RAID) { G.mode = MD_WIN; G.modeT = 0; G.au.ui(S_WIN, 1.2f); setCapture(false); }
    if (G.mode == MD_LOSE) setCapture(false);
}

static void handleGlobalKeys() {
    if (G.keyHit[VK_F11]) setFullscreen(!g_fullscreen);
    if (G.keyHit['M'] && G.mode == MD_RAID) G.bigMap = !G.bigMap;
    if (G.mode == MD_TITLE) { if (G.lmbHit || G.keyHit[VK_RETURN] || G.keyHit[VK_SPACE]) { G.lmbHit = false; G.keyHit[VK_RETURN] = G.keyHit[VK_SPACE] = false; enterBuild(); G.au.ui(S_ROAR, .8f, .8f); } if (G.keyHit[VK_ESCAPE]) g_running = false; return; }
    if (G.mode == MD_WIN || G.mode == MD_LOSE) { if (G.modeT > 2 && G.keyHit[VK_RETURN]) { newGame((u32)GetTickCount() | 1); enterBuild(); } if (G.keyHit[VK_ESCAPE]) g_running = false; return; }
    if (G.mode == MD_RAID) {
        if (G.keyHit[VK_ESCAPE]) { G.paused = !G.paused; setCapture(!G.paused); }
        if (G.paused) { if (G.keyHit['Q']) g_running = false; if (G.lmbHit) { G.paused = false; setCapture(true); G.lmbHit = false; } }
        else if (!G.captured && G.lmbHit) { setCapture(true); G.lmbHit = false; }
    }
    if (G.mode == MD_BUILD && G.keyHit[VK_ESCAPE]) { G.mode = MD_TITLE; G.modeT = 0; }
}
static void clearInputEdges() { memset(G.keyHit, 0, sizeof G.keyHit); G.lmbHit = G.rmbHit = G.lmbUp = G.rmbUp = false; G.mdx = G.mdy = 0; G.wheel = 0; }

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    bool selftest = strstr(cmd, "-selftest") != 0, validate = strstr(cmd, "-validate") != 0 || selftest; g_quiet = selftest;
    char exe[MAX_PATH]; GetModuleFileNameA(0, exe, MAX_PATH); char* sl = strrchr(exe, '\\'); if (sl) sl[1] = 0; SetCurrentDirectoryA(exe);
    g_log = fopen(selftest ? "test_results/selftest.log" : "pevil.log", "w"); if (!g_log && selftest) { CreateDirectoryA("test_results", 0); g_log = fopen("test_results/selftest.log", "w"); }
    if (selftest) CreateDirectoryA("test_results", 0);
    SetProcessDPIAware(); timeBeginPeriod(1);
    int ww = 1280, wh = 720; WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "pevil"; RegisterClassExA(&wc);
    RECT r = { 0, 0, ww, wh }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowExA(0, "pevil", "PEVIL", WS_OVERLAPPEDWINDOW, 80, 60, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window");
    RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rd, 1, sizeof rd); ShowWindow(g_wnd, SW_SHOW);
    G.rr.init(g_wnd, hi, validate, true, 360); G.au.init(selftest ? 0.0f : 0.8f);
    G.tool = P_BONE; G.paintSel = 0; G.camDist = 1; G.mode = MD_TITLE; G.buildYaw = .7f; G.buildPitch = .45f; G.buildDist = 12;
    newGame(selftest ? 12345u : ((u32)GetTickCount() | 1));
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); double acc = 0; int frameNo = 0; float t = 0;
    while (g_running) {
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); }
        if (!g_running) break;
        QueryPerformanceCounter(&t1); float dt = (float)((t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart); t0 = t1; dt = clampf(dt, 0, 1 / 20.0f); acc += dt;
        if (selftest) {   // a scripted run with screenshots, then exit
            dt = 1 / 60.0f; int f = frameNo;
            if (f == 20) strcpy(G.rr.shotPath, "test_results/title.png");
            if (f == 25) { enterBuild(); G.tool = P_TENTACLE; G.mx = G.rr.W * .5f + 8; G.my = G.rr.H * .5f - 4; }
            if (f == 30) { G.lmbHit = true; }
            if (f == 33) { G.tool = P_CLAW; G.mx = G.rr.W * .5f - 30; G.my = G.rr.H * .5f; G.lmbHit = true; }
            if (f == 40) { BPart add_[] = { {P_MUSCLE,0,1,0,2,0}, {P_GUT,0,1,1,2,0}, {P_SPINE,0,2,1,2,5}, {P_TENTACLE,0,2,0,2,3}, {P_CLAW,2,0,0,0,0}, {P_CLAW,-2,0,0,1,0}, {P_HORN,1,0,-2,5,0}, {P_HORN,-1,0,-2,5,0}, {P_LEG,0,0,2,4,0} };
                for (auto& p : add_) if (findPart(G.b.bp, p.x, p.y, p.z) < 0) G.b.bp.push_back(p); afterEdit(); G.mx = -100; }
            if (f == 70) strcpy(G.rr.shotPath, "test_results/build.png");
            if (f == 75) { enterRaid(); G.camYaw = 0; Village& v = G.vil[0]; G.b.pos = onGround(v.c + V(0, 0, 30)); G.b.yaw = 0; resetLegs(); G.camYaw = yawOf(v.c - G.b.pos); }
            if (f > 75 && f < 400) { G.key['W'] = true; if (f % 90 == 0) G.lmbHit = true; }
            if (f == 400) G.key['W'] = false;
            if (f == 160) strcpy(G.rr.shotPath, "test_results/raid1.png");
            if (f == 300) strcpy(G.rr.shotPath, "test_results/raid2.png");
            if (f == 420) { G.bigMap = true; strcpy(G.rr.shotPath, "test_results/map.png"); }
            if (f == 425) { LOG("selftest: kills %d, skulls %d, parts alive %d/%d, men %d, validation errors %d", G.kills, G.b.skulls, (int)G.b.hpNow, (int)G.b.hpMax, (int)G.men.size(), g_validationErrors); g_running = false; }
        }
        handleGlobalKeys(); simulate(dt); t += dt; frame(dt, t); clearInputEdges(); frameNo++;
        keepPointer(g_wnd, G.captured);
        if (G.mode == MD_RAID && !G.paused && G.captured) { RECT cr; GetClientRect(g_wnd, &cr); POINT c = { cr.right / 2, cr.bottom / 2 }; ClientToScreen(g_wnd, &c); SetCursorPos(c.x, c.y); }
    }
    setCapture(false); G.au.shutdown(); G.rr.shutdown(); if (g_log) fclose(g_log); timeEndPeriod(1); (void)acc;
    return 0;
}

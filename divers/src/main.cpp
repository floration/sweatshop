// DIVERS - a 32-bit era skydiving game. Raw C++17 + Vulkan + Win32, no libraries.
#include "game.h"
#include "aerotests.h"
#include <xinput.h>

static const int BASE = 5, SHELF = 6;      // two of the three long ones
static FILE* g_log; static bool g_quiet; static HWND g_wnd; static bool g_keys[256], g_prev[256]; static bool g_focus = true, g_fullscreen = false; static WINDOWPLACEMENT g_wp = { sizeof(WINDOWPLACEMENT) };
static char g_dir[MAX_PATH]; static bool g_drag, g_click, g_rmb, g_mmb; static int g_side; static int g_mx, g_my; static float g_mdx, g_mdy, g_wheel;
static bool g_captured; static float g_rawx, g_rawy;   // the jump: cursor hidden and locked to the window, raw movement

void logf_(const char* fmt, ...) { if (!g_log) return; va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fputc('\n', g_log); fflush(g_log); }
void fatal(const char* fmt, ...) {
    char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b);
    if (!g_quiet) MessageBoxA(g_wnd, b, "DIVERS", MB_OK | MB_ICONERROR); ExitProcess(1);
}

// XInput, loaded at runtime so nothing is linked
typedef DWORD(WINAPI* PFN_XInputGetState)(DWORD, XINPUT_STATE*);
static PFN_XInputGetState g_xget; static WORD g_padPrev;
static void loadXInput() { const char* n[3] = { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll" }; for (int i = 0; i < 3 && !g_xget; i++) { HMODULE m = LoadLibraryA(n[i]); if (m) g_xget = (PFN_XInputGetState)(void*)GetProcAddress(m, "XInputGetState"); } }

static void setFullscreen(bool on) {
    if (on == g_fullscreen) return; g_fullscreen = on; DWORD st = GetWindowLongA(g_wnd, GWL_STYLE);
    if (on) { MONITORINFO mi = { sizeof mi }; GetWindowPlacement(g_wnd, &g_wp); GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi);
        SetWindowLongA(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    else { SetWindowLongA(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
}

// hidden and kept inside the window while he flies, free everywhere else. Called every frame, because Windows drops the clip now and then
static void capture(bool on) {
    if (on) { RECT r; GetClientRect(g_wnd, &r); MapWindowPoints(g_wnd, 0, (POINT*)&r, 2); ClipCursor(&r); if (!g_captured) { g_captured = true; SetCursor(0); g_rawx = g_rawy = 0; } }
    else if (g_captured) { g_captured = false; ClipCursor(0); SetCursor(LoadCursor(0, IDC_ARROW)); }
}

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_SETCURSOR: if (g_captured && LOWORD(lp) == HTCLIENT) { SetCursor(0); return TRUE; } break;
    case WM_INPUT: { RAWINPUT ri; UINT n = sizeof ri; if (g_captured && GetRawInputData((HRAWINPUT)lp, RID_INPUT, &ri, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && ri.header.dwType == RIM_TYPEMOUSE && !(ri.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) { g_rawx += ri.data.mouse.lLastX; g_rawy += ri.data.mouse.lLastY; } break; }
    case WM_CLOSE: PostQuitMessage(0); return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN:
        if (wp == VK_RETURN && (lp & (1 << 29))) { setFullscreen(!g_fullscreen); return 0; }
        if (wp < 256) g_keys[wp] = true; if (m == WM_SYSKEYDOWN && wp != VK_F4) return 0; break;
    case WM_KEYUP: case WM_SYSKEYUP: if (wp < 256) g_keys[wp] = false; if (m == WM_SYSKEYUP) return 0; break;
    case WM_SETFOCUS: g_focus = true; break;
    case WM_KILLFOCUS: g_focus = false; g_drag = g_rmb = false; capture(false); memset(g_keys, 0, sizeof g_keys); break;
    // left button: the exit, then box or track. Dragging is for the sprite viewer
    case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: g_drag = true; if (m == WM_LBUTTONDOWN) g_click = true; else g_rmb = true; g_mx = (short)LOWORD(lp); g_my = (short)HIWORD(lp); SetCapture(h); return 0;
    case WM_MBUTTONDOWN: g_mmb = true; return 0;
    case WM_XBUTTONDOWN: g_side = HIWORD(wp) == XBUTTON1 ? -1 : 1; return TRUE;
    case WM_LBUTTONUP: case WM_RBUTTONUP: if (m == WM_RBUTTONUP) g_rmb = false; g_drag = false; ReleaseCapture(); return 0;
    case WM_MOUSEMOVE: if (g_drag) { int x = (short)LOWORD(lp), y = (short)HIWORD(lp); g_mdx += x - g_mx; g_mdy += y - g_my; g_mx = x; g_my = y; } return 0;
    case WM_MOUSEWHEEL: g_wheel += (short)HIWORD(wp) / 120.0f; return 0;
    }
    return DefWindowProcA(h, m, wp, lp);
}

static bool down(int k) { return g_keys[k]; }
static bool edge(int k) { return g_keys[k] && !g_prev[k]; }

static Input readInput() {
    Input in; memset(&in, 0, sizeof in);
    in.steer = (down('D') || down(VK_RIGHT) ? 1.0f : 0.0f) - (down('A') || down(VK_LEFT) ? 1.0f : 0.0f);
    in.pitch = (down('W') || down(VK_UP) ? 1.0f : 0.0f) - (down('S') || down(VK_DOWN) ? 1.0f : 0.0f);
    in.roll = (down('E') ? 1.0f : 0.0f) - (down('Q') ? 1.0f : 0.0f); in.actHeld = down(VK_SPACE);
    in.act = edge(VK_SPACE); in.confirm = edge(VK_RETURN); in.back = edge(VK_ESCAPE); in.pause = edge(VK_ESCAPE) || edge('P');
    in.up = edge(VK_UP) || edge('W'); in.down = edge(VK_DOWN) || edge('S'); in.left = edge(VK_LEFT) || edge('A'); in.right = edge(VK_RIGHT) || edge('D'); in.retry = edge('R'); in.wear = edge('1') || edge(VK_NUMPAD1) ? 1 : edge('2') || edge(VK_NUMPAD2) ? 2 : 0;
    in.tuck = down(VK_SHIFT) || g_rmb; in.flyBack = edge('F') || g_mmb; in.dodge = edge('Z') ? -1 : edge('C') ? 1 : g_side; g_mmb = false; g_side = 0;      // aerials: right button, wheel button and side buttons on the mouse
    if (g_xget) { XINPUT_STATE s; if (g_xget(0, &s) == ERROR_SUCCESS) { const XINPUT_GAMEPAD& p = s.Gamepad; WORD b = p.wButtons, e = b & ~g_padPrev; g_padPrev = b;
        float lx = p.sThumbLX / 32767.0f, ly = p.sThumbLY / 32767.0f; if (fabsf(lx) > 0.2f) in.steer = clampf(in.steer + lx, -1, 1); if (fabsf(ly) > 0.2f) in.pitch = clampf(in.pitch + ly, -1, 1);
        if (b & XINPUT_GAMEPAD_DPAD_LEFT) in.steer = -1; if (b & XINPUT_GAMEPAD_DPAD_RIGHT) in.steer = 1;
        static bool rt; bool now = p.bRightTrigger > 60; in.click = now && !rt; rt = now; if (p.bLeftTrigger > 60) in.pitch = -1;
        if (e & XINPUT_GAMEPAD_LEFT_SHOULDER) in.size = -1; if (e & XINPUT_GAMEPAD_RIGHT_SHOULDER) in.size = 1; if (b & XINPUT_GAMEPAD_LEFT_SHOULDER) in.roll = -1; if (b & XINPUT_GAMEPAD_RIGHT_SHOULDER) in.roll = 1;
        float rx = p.sThumbRX / 32767.0f, ry = p.sThumbRY / 32767.0f; if (fabsf(rx) > 0.2f) in.mx = rx; if (fabsf(ry) > 0.2f) in.my = ry;     // -1..1 here, the loop makes it a turn per second
        in.tuck |= (b & XINPUT_GAMEPAD_X) != 0; in.flyBack |= (e & XINPUT_GAMEPAD_Y) != 0; if (e & XINPUT_GAMEPAD_LEFT_THUMB) in.dodge = -1; if (e & XINPUT_GAMEPAD_RIGHT_THUMB) in.dodge = 1;
        in.actHeld |= (b & XINPUT_GAMEPAD_A) != 0; in.act |= (e & XINPUT_GAMEPAD_A) != 0; in.back |= (e & XINPUT_GAMEPAD_B) != 0; in.pause |= (e & XINPUT_GAMEPAD_START) != 0; in.retry |= (e & XINPUT_GAMEPAD_Y) != 0;
        if (e & XINPUT_GAMEPAD_DPAD_UP) in.wear = 1; if (e & XINPUT_GAMEPAD_DPAD_DOWN) in.wear = 2; in.up |= (e & XINPUT_GAMEPAD_DPAD_UP) != 0; in.down |= (e & XINPUT_GAMEPAD_DPAD_DOWN) != 0; in.left |= (e & XINPUT_GAMEPAD_DPAD_LEFT) != 0; in.right |= (e & XINPUT_GAMEPAD_DPAD_RIGHT) != 0; } }
    if (edge('E')) in.size++; if (edge('Q')) in.size--;
    memcpy(g_prev, g_keys, sizeof g_keys);
    return in;
}

static bool pump() { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) return false; TranslateMessage(&m); DispatchMessageA(&m); } return true; }

// ------------------------------------------------------------------ build-time self test (--shots)
static void shot(Renderer& R, Game& G, FrameDesc& fd, const char* name) {
    char p[MAX_PATH]; snprintf(p, sizeof p, "%stest_results\\%s.png", g_dir, name); snprintf(R.shotPath, sizeof R.shotPath, "%s", p);
    G.render(fd, 0); R.draw(fd);
}
static void runShots(Renderer& R, Game& G) {
    FrameDesc fd; const float dt = 1.0f / 60.0f; G.botOn = true;
    // the title
    for (int i = 0; i < 60; i++) { Input in; memset(&in, 0, sizeof in); G.update(dt, in); G.render(fd, dt); R.draw(fd); pump(); }
    shot(R, G, fd, "00_title");
    G.menu = MN_SETTINGS; shot(R, G, fd, "00_settings"); G.menu = MN_MAIN;
    {   // the sprite viewer: a few sides, zooms, and every view picked by its own direction
        G.set.viewH = SPR_AROUND; G.set.viewV = SPR_ROWS; G.openViewer(); const float S[8][3] = { { 0, 0, 1 }, { 90, 0, 1 }, { 180, 0, 1 }, { 180, 90, 1 }, { 0, -90, 1 }, { 38, 24, 1 }, { 215, 52, 2 }, { 300, -35, 0.4f } };
        for (int i = 0; i < 8; i++) { char nm[32]; snprintf(nm, sizeof nm, "v%d_viewer", i); G.vAz = S[i][0] * PI / 180; G.vEl = S[i][1] * PI / 180; G.vZoom = S[i][2]; shot(R, G, fd, nm); }
        int bad = 0; float worst = 0; for (int i = 0; i < SPR_N; i++) if (sprPick(sprDir(i)) != i) bad++;
        for (int i = 0; i < 20000; i++) { float z = 1 - 2 * (i + 0.5f) / 20000, a = i * 2.3999632f, r = sqrtf(1 - z * z); vec3 d = V(r * cosf(a), z, r * sinf(a)); worst = tmax(worst, acosf(clampf(dot(d, sprDir(sprPick(d))), -1, 1)) * 180 / PI); }
        Game::ViewIn vi; memset(&vi, 0, sizeof vi); vi.next = true; int seen = 0, last = -1; for (int i = 0; i < SPR_N; i++) { G.viewerTick(dt, vi); G.render(fd, 0); if (G.vIdx != last) seen++; last = G.vIdx; }
        LOG("sprites: %d views, %d not found by their own direction, stepping saw %d, farthest the camera can be from one: %.1f degrees", SPR_N, bad, seen, worst);
        // fewer angles: every setting must leave as many different views as it says, and the sliders must reach both ends
        int wrong = 0; bool use[SPR_N]; for (int h = 1; h <= SPR_AROUND; h++) for (int v = 1; v <= SPR_ROWS; v++) { int t = sprThin(h, v, use), c = 0; for (bool b : use) c += b; if (c != t || t < v) wrong++; }
        // front, left, back, right, top and bottom must each be a sprite taken from exactly there
        const vec3 side[6] = { V(0, 0, 1), V(1, 0, 0), V(0, 0, -1), V(-1, 0, 0), V(0, 1, 0), V(0, -1, 0) }; for (const vec3& d : side) { int i = sprPick(d); LOG("  side %.0f %.0f %.0f: sprite %d, off %.2f", d.x, d.y, d.z, i + 1, acosf(clampf(dot(d, sprDir(i)), -1, 1)) * 180 / PI); }
        static const int HV[6][2] = { { 12, 7 }, { 8, 7 }, { 6, 7 }, { 4, 5 }, { 4, 3 }, { 1, 1 } }; for (const int* p : HV) { G.thin(p[0], p[1]); LOG("  h %d v %d: %d sprites, worst off %.1f", p[0], p[1], G.vCount, G.vWorst); }
        memset(&vi, 0, sizeof vi); vi.click = vi.held = true; vi.mx = 0; vi.mx = G.SLX - 3; vi.my = G.SLY[0] + 1; G.viewerTick(dt, vi); int h0 = G.set.viewH; vi.click = false; vi.mx = 400; vi.dx = 50; float az = G.vAz; G.viewerTick(dt, vi); int h1 = G.set.viewH; bool still = G.vAz == az;
        vi.click = true; vi.mx = G.SLX + G.SLW; vi.my = G.SLY[1] + 1; G.viewerTick(dt, vi); int v1 = G.set.viewV; vi.held = vi.click = false; vi.dx = 0; G.viewerTick(dt, vi);
        LOG("fewer angles: %d settings wrong, slider H %d to %d, V to %d, camera %s while sliding", wrong, h0, h1, v1, still ? "still" : "MOVED");
        G.vAz = 38 * PI / 180; G.vEl = 24 * PI / 180; G.vZoom = 1; G.thin(4, 5); shot(R, G, fd, "v8_viewer_4x5"); G.thin(SPR_AROUND, SPR_ROWS);
        memset(&vi, 0, sizeof vi); G.vPose = G.vPoseT = 0; vi.play = true; G.viewerTick(dt, vi); vi.play = false; int steps = 0, was = 0; for (int i = 0; i < SPR_FRAMES * 8; i++) { G.viewerTick(dt, vi); int f = G.vSlot(); if (f == was + 1) steps++; was = f; } LOG("viewer: T went through %d of %d changes, ends at pose %d", steps, SPR_FRAMES - 1, was + 1); shot(R, G, fd, "v9_viewer_track");
        memset(&vi, 0, sizeof vi); vi.back = true; G.viewerTick(dt, vi); if (G.viewOn) LOG("viewer did not close");
    }
    int grand = 0;
    for (int lvi = 0; lvi < NLEVELS; lvi++) {
        G.buildLevel(lvi); G.sel = lvi; G.wantLv = lvi; G.botLine = lvi % LINES; G.startJump();
        int deep = 0; bool sPlane = false, sLow = false, sFree = false, sRing = false, sCanopy = false, sGate = false, sFlare = false, sLand = false, sRes = false; int frames = 0;
        while (frames < 60 * 400) {
            Input in = G.botInput(); Phase before = G.ph; G.update(dt, in); frames++;
            bool doShot = false; char nm[64] = "";
            if (G.ph == P_LEDGE && G.phT > 1.5f && !sPlane) { sPlane = true; doShot = true; snprintf(nm, sizeof nm, "%d_1_ledge", lvi + 1); }
            else if (G.ph == P_FREE && G.jumpT > 4 && !sFree) { sFree = true; doShot = true; snprintf(nm, sizeof nm, "%d_2_freefall", lvi + 1); }
            else if (G.world.tall && G.ph == P_FREE && G.world.topY - G.pos.y > 700 + deep * 900) { deep++; doShot = true; snprintf(nm, sizeof nm, "%d_2%c_down", lvi + 1, 'a' + deep); }
            else if (G.ph == P_FREE && !sRing && G.alt() < 1150) { sRing = true; doShot = true; snprintf(nm, sizeof nm, "%d_3_rings", lvi + 1); }
            else if (G.ph == P_FREE && !sLow && G.alt() < 780) { sLow = true; doShot = true; snprintf(nm, sizeof nm, "%d_3b_low", lvi + 1); }
            else if (G.ph == P_CANOPY && G.phT > 4 && !sCanopy) { sCanopy = true; doShot = true; snprintf(nm, sizeof nm, "%d_4_canopy", lvi + 1); }
            else if (G.ph == P_CANOPY && G.alt() < 130 && !sGate) { sGate = true; doShot = true; snprintf(nm, sizeof nm, "%d_5_approach", lvi + 1); }
            else if (G.ph == P_CANOPY && G.agl() < 12 && !sFlare) { sFlare = true; doShot = true; snprintf(nm, sizeof nm, "%d_6_flare", lvi + 1); }
            else if (G.ph == P_LANDED && G.phT > 1.0f && !sLand) { sLand = true; doShot = true; snprintf(nm, sizeof nm, "%d_7_landed", lvi + 1); }
            else if (G.ph == P_RESULTS && G.resT > 4.0f && !sRes) { sRes = true; doShot = true; snprintf(nm, sizeof nm, "%d_8_results", lvi + 1); }
            if (doShot) shot(R, G, fd, nm); else if (frames % 3 == 0) { G.render(fd, dt * 3); R.draw(fd); }
            if (!pump()) return;
            if (before == P_FREE && G.ph == P_CANOPY) LOG("  level %d: pulled %.0f m over the ground, %.1f m/s, rings %d/%d, t %.1f", lvi + 1, G.pullAlt, G.openSpeed, G.ringsHit, G.nFree, G.jumpT);
            if (sRes) break;
        }
        if (!sRes) LOG("  level %d: did not reach the results (phase %d)", lvi + 1, (int)G.ph);
        grand += G.total;
    }
    LOG("bot grand total %d", grand);
    // timing: world build, and per frame update / scene build / draw, with vsync off
    {
        LARGE_INTEGER fq, a, b, c, d; QueryPerformanceFrequency(&fq); auto ms = [&](LARGE_INTEGER x, LARGE_INTEGER y) { return (float)((y.QuadPart - x.QuadPart) * 1000.0 / fq.QuadPart); };
        for (int lvi = 0; lvi < NLEVELS; lvi++) {
            QueryPerformanceCounter(&a); G.buildLevel(lvi); QueryPerformanceCounter(&b); float build = ms(a, b);
            G.startJump(); float su = 0, sr = 0, sd = 0, mu = 0, mr = 0, md = 0; int n = 0;
            for (int f = 0; f < 60 * 60; f++) { Input in = G.botInput(); QueryPerformanceCounter(&a); G.update(dt, in); QueryPerformanceCounter(&b); G.render(fd, dt); QueryPerformanceCounter(&c); R.draw(fd); QueryPerformanceCounter(&d); pump();
                if (G.ph != P_FREE && G.ph != P_CANOPY) continue; float u = ms(a, b), r = ms(b, c), dd = ms(c, d); su += u; sr += r; sd += dd; mu = tmax(mu, u); mr = tmax(mr, r); md = tmax(md, dd); n++; }
            n = tmax(n, 1); LOG("timing %s: build %.0f ms | update %.3f (max %.2f) | scene %.3f (max %.2f) | draw %.3f (max %.2f) ms over %d frames, %d dyn verts, %d ui verts",
                g_levels[lvi].name, build, su / n, mu, sr / n, mr, sd / n, md, n, (int)fd.dyn.size(), (int)fd.ui.size());
        }
    }
}

// the flight model on its own, one check per behavior in uploads/tracking.txt
static void physTests(bool suit = false) {
    Phys P; if (suit) wearSuit(P); Body b; Fly f; const float D = 180 / PI; vec3 calm = V(0, 0, 0); float dt = 1.0f / 120; auto rest = [&]() { memset(&f, 0, sizeof f); }; auto fly = [&](float sec, vec3 wind) { int n = (int)(sec / dt + 0.5f); float jump = 0; for (int i = 0; i < n; i++) { vec3 v = b.vel; b.step(P, f, wind, dt); jump = tmax(jump, len(b.vel - v) / dt); } return jump; };
    auto say = [&](const char* n) { LOG("  %-34s across %5.1f  down %5.1f m/s  heading of travel %6.1f, body %6.1f  pitch %6.1f roll %6.1f", n, len2d(b.vel), -b.vel.y, len2d(b.vel) > 0.1f ? yawOf(b.vel) * D : 0, b.yaw * D, b.pitch * D, b.roll * D); };
    LOG(suit ? "physics, tracking suit" : "physics"); rest(); b.reset(calm, calm, 0); fly(3, calm); say("1 neutral, 3 s"); fly(27, calm); say("1 neutral, 30 s");
    f.track = true; for (int i = 0; i < 6; i++) { float j = fly(i ? 2.0f : 1.0f, calm); char n[40]; snprintf(n, sizeof n, "2 tracking, %d s (max %.1f m/s2)", i * 2 + 1, j); say(n); } fly(15, calm); say("2 tracking, settled");
    LOG("    the same with 60 and 240 steps a second:"); Body keep = b; for (float h : { 1 / 60.0f, 1 / 240.0f }) { dt = h; b.reset(calm, V(0, -50, 0), 0); fly(8, calm); say(""); } dt = 1.0f / 120; b = keep;
    f.track = false; for (int i = 0; i < 4; i++) { fly(1.5f, calm); char n[40]; snprintf(n, sizeof n, "3 let go, %.1f s", (i + 1) * 1.5f); say(n); }
    b = keep; b.face(b.yaw + PI); f.track = true; for (int i = 0; i < 5; i++) { fly(2, calm); char n[40]; snprintf(n, sizeof n, "4 tracking back, %d s", (i + 1) * 2); say(n); }
    b = keep; f.mx = PI / 2; fly(dt, calm); f.mx = 0.7f; fly(dt, calm); f.mx = 0; for (int i = 0; i < 4; i++) { fly(0.75f, calm); char n[40]; snprintf(n, sizeof n, "5 mouse to the right, %.2f s", (i + 1) * 0.75f); say(n); }
    rest(); b.reset(calm, V(0, -50, 0), 0); fly(15, V(10, 0, 0)); say("6 neutral, 10 m/s wind from the left"); LOG("    drifted %.0f m", b.pos.x);
    rest(); f.brake = 1; fly(15, calm); say("7 slowing down"); rest(); f.dive = 1; fly(15, calm); say("7 dive"); f.my = -1; fly(dt, calm); f.my = 0; fly(10, calm); say("7 dive, mouse all the way down"); f.track = true; fly(15, calm); say("7 dive and track");
    LOG("  tracks by how far the nose is down:"); for (int d = 20; d >= -80; d -= 10) { rest(); b.reset(calm, V(0, -50, 0), 0); f.track = true; f.my = d / D - P.track_pitch / D; fly(dt, calm); f.my = 0; fly(30, calm); say(""); }
    // going into the track early and late after stepping off, with the mouse still, with it pushed down, and with a turn
    for (int kind = 0; kind < 4; kind++) for (float when : { 0.2f, 1.0f, 2.0f, 3.5f, 6.0f, 14.0f }) {
        rest(); b.reset(calm, V(0, 1, -3.2f), 0); fly(when, calm); float s0 = len(b.vel); if (kind == 3) f.dive = 1; else f.track = true; if (kind == 1) f.my = -40 / D; if (kind == 2) { f.my = -20 / D; f.mx = 0.6f; }
        float ready = -1, low = 0, fast = 0, side = 0, wild = 0, swing = 0; for (int i = 0; i < 120 * 8; i++) { b.step(P, f, calm, dt); f.mx = f.my = 0; if (ready < 0 && b.pose > 0.99f) ready = i * dt; low = tmin(low, b.pitch); fast = tmax(fast, len(b.w)); side = tmax(side, fabsf(b.roll)); wild = tmax(wild, b.wild); if (i > 120 * 5) swing = tmax(swing, fabsf(wrapAngle(b.yaw - b.course))); }
        LOG("  entry %s after %4.1f s at %2.0f m/s: in the track after %.1f s, nose down to %3.0f and ends at %3.0f, fastest %.1f rad/s, roll %2.0f, wild %.2f, swings %.0f off its heading later", kind == 0 ? "still    " : kind == 1 ? "nose down" : kind == 2 ? "turning  " : "dive     ", when, s0, ready, low * D, b.pitch * D, fast, side * D, wild, swing * D); }
    // rolling: how the air takes over. For a tap, a half roll and a held key, in the box, in a young and in a settled track, and diving
    for (int kind = 0; kind < 4; kind++) for (float hold : { 0.25f, 0.6f, 2.0f }) for (int way = -1; way <= 1; way += 2) {
        rest(); b.reset(calm, V(0, -52, 0), 0); f.track = kind == 1 || kind == 2; f.dive = kind == 3 ? 1.0f : 0.0f; fly(kind == 2 ? 20.0f : kind == 0 ? 1.0f : 2.5f, calm); float y0 = b.yaw, v0 = yawOf(b.vel), low = 1, worstP = 0, fastest = 0, back = -1; vec3 was = b.vel;
        auto part = [&](float sec) { for (int i = 0; i < (int)(sec / dt); i++) { b.step(P, f, calm, dt); low = tmin(low, b.U.y); worstP = tmax(worstP, fabsf(b.pitch)); fastest = tmax(fastest, len(b.w)); if (f.roll == 0) { if (b.wild > 0.25f || b.U.y < 0.1f) back = -1; else if (back < 0) back = i * dt; } } };
        f.roll = (float)way; part(hold); float at = b.roll * D; f.roll = 0; part(9);
        LOG("  %s, %s %.2f s: let go at %4.0f, back lowest %5.2f, pitch up to %2.0f, fastest %4.1f rad/s, steady after %4.1f s, heading %+4.0f, travel %+4.0f, speed changed %4.1f m/s", kind == 0 ? "box  " : kind == 1 ? "track" : kind == 2 ? "track, settled" : "dive ", way < 0 ? "Q" : "E", hold, at, low, worstP * D, fastest, back, wrapAngle(b.yaw - y0) * D, wrapAngle(yawOf(b.vel) - v0) * D, len(b.vel - was)); }
    rest(); b.reset(calm, V(0, -50, 0), 0); f.roll = 1; for (int i = 0; i < 16; i++) { if (i == 5) f.roll = 0; fly(0.2f, calm); LOG("    E 1 s then let go, %.1f s: yaw %4.0f pitch %4.0f roll %4.0f  turning %.1f  control %.2f  wild %.2f", (i + 1) * 0.2f, b.yaw * D, b.pitch * D, b.roll * D, len(b.w), b.control, b.wild); }
    rest(); b.reset(calm, V(0, -50, 0), 0); f.spin = 1; fly(1, calm); LOG("  D in the box: %.2f rad/s", -b.w.y); f.track = true; fly(2, calm); LOG("  D in a track: %.2f rad/s, leaning %.0f", -b.w.y, b.roll * D);
    u32 s = 7; rest(); b.reset(calm, V(0, -50, 0), 0); bool bad = false; for (int i = 0; i < 200000; i++) { if (i % 40 == 0) { f.spin = rnd01(s) * 2 - 1; f.roll = (float)(int)(rnd01(s) * 3 - 1); f.dive = rnd01(s) < 0.4f ? 1.0f : 0.0f; f.brake = rnd01(s) < 0.3f ? 1.0f : 0.0f; f.track = rnd01(s) < 0.5f; } f.mx = rnd01(s) - 0.5f; f.my = rnd01(s) - 0.5f; b.step(P, f, V(10, 3, -8), dt); if (!(len(b.vel) < 160) || !(fabsf(b.pitch) < 2)) bad = true; }
    LOG("  28 minutes of random input: %s", bad ? "BROKE" : "fine");
}
// the clay diver in the air: the change to a track pose by pose, a turn, a roll, a dive, the debug display
static void flightShots(Renderer& R, Game& G) {
    FrameDesc fd; const float dt = 1.0f / 60; G.buildLevel(0); G.startJump(); G.botOn = true; Input in; memset(&in, 0, sizeof in); G.launch(0, 0); auto lift = [&]() { G.pos = G.pos + G.world.out * 500 + V(0, 1500, 0); }; lift(); if (G.ph != P_FREE) { LOG("flight shots: he never jumped"); return; }
    auto go = [&](float sec) { for (int i = 0; i < (int)(sec / dt + 0.5f); i++) { G.update(dt, in); in.mx = in.my = 0; G.render(fd, dt); if (i % 4 == 0) R.draw(fd); pump(); } };
    go(11); shot(R, G, fd, "f0_box"); in.track = true; for (int i = 1; i < 6; i++) { go(0.1f); char n[24]; snprintf(n, sizeof n, "f%d_change", i); shot(R, G, fd, n); } go(4); shot(R, G, fd, "f6_track");
    { float most = 0, sum = 0, lx = 0, ly = 0, dm = 0, x, y; vec3 way = G.cF * 5000 + G.camPos; const int N = 120; for (int i = 0; i < N; i++) { vec3 off = way - G.pos; G.update(dt, in); G.render(fd, dt); if (!G.project(G.pos + off, x, y)) continue; float ax, ay; G.project(G.pos, ax, ay); if (i) { float d = sqrtf((x - lx) * (x - lx) + (y - ly) * (y - ly)); sum += d; most = tmax(most, d); } lx = x; ly = y; static float px, py; if (i) dm = tmax(dm, sqrtf((ax - px) * (ax - px) + (ay - py) * (ay - py))); px = ax; py = ay; way = G.pos + off; }
      LOG("camera shake in a steady track: the distance moves %.2f pixels a frame, %.2f at most, he moves %.2f at most", sum / N, most, dm); }
    in.mx = 0.7f; go(0.6f); shot(R, G, fd, "f7_turn"); in.roll = 1; go(0.45f); shot(R, G, fd, "f8_roll"); in.roll = 0; G.physShow = true; go(1.5f); shot(R, G, fd, "f9_debug"); G.physShow = false; in.track = false; in.pitch = 1; go(2.5f); shot(R, G, fd, "fa_dive"); in.pitch = 0; go(1.5f); shot(R, G, fd, "fb_let_go");
    // the long cliff from the outside, from top to bottom
    { G.buildLevel(BASE); G.lv = BASE; G.startJump(); G.spyOn = true; const World& w = G.world;
      for (int i = 0; i < 6; i++) { float a = 500 + i * (w.aLow - 700) / 5; vec3 t = w.at(a, 0); G.spyAt = t; G.spyC = t + w.out * 520 + w.side * (i & 1 ? 420.0f : -420.0f) + V(0, 130, 0); float g = w.ground(G.spyC.x, G.spyC.z) + 60; if (G.spyC.y < g) G.spyC.y = g; char nm[24]; snprintf(nm, sizeof nm, "s%d_range", i); G.render(fd, dt); shot(R, G, fd, nm); }
      G.spyOn = false; }
    // the drone: the whole of the long cliff, with a picture of every place it flies to
    { G.buildLevel(BASE); G.lv = BASE; G.botLine = 0; G.startJump(); int seen = 0, n = 0, out = 0, in_rock = 0, hid = 0, lastS = -1; float nearest = 1e9f, farest = 0, jumpy = 0, whip = 0; vec3 lr = V(0, 0, 0), lf = lr; Phase lp = P_LEDGE; const float when[4] = { 1.2f, 2.0f, 2.5f, 3.2f }; int w = 0; bool first = true, circ = false;
      for (int i = 0; i < 60 * 240 && G.ph != P_RESULTS; i++) { Input b = G.botInput(); G.update(dt, b); G.render(fd, dt); if (i % 6 == 0) R.draw(fd); if (i % 30 == 0) pump(); Drone& d = G.drone; char nm[32]; if (!fd.pip) continue;
          if (G.ph == P_LEDGE && G.phT > 1.2f && !circ) { circ = true; shot(R, G, fd, "da_circle"); } if (G.ph == P_FREE && w < 4 && G.jumpT > when[w]) { snprintf(nm, sizeof nm, "db%d_dive", w++); shot(R, G, fd, nm); }
          int key = d.shot + (G.ph == P_CANOPY ? 100 : G.ph == P_LANDED ? 200 : 0); if (d.st == Drone::FOLLOW && key != lastS && d.t > (G.ph == P_LANDED ? 3.2f : Drone::spotFor(d.under, d.shot).sec - 0.5f) && seen < (G.ph == P_FREE ? 13 : 20)) { lastS = key; snprintf(nm, sizeof nm, "dc%02d_%s", seen++, G.ph == P_FREE ? "free" : G.ph == P_CANOPY ? "canopy" : "landed"); shot(R, G, fd, nm); LOG("  drone %s: shot %d, %.1f m away, pulled in %.2f, he is %.0f pixels tall", nm, d.shot, d.close, d.pull, 1.8f / (d.close * d.fov) * fd.ph / 2); }
          vec3 r = d.eye - G.pos, q = G.pos - d.eye; float z = dot(q, d.F); n++; if (z < 0.5f || fabsf(dot(q, d.R)) > z * fd.ptx || fabsf(dot(q, d.U)) > z * fd.pty) { if (out++ % 20 == 0) LOG("    out of picture: stage %d shot %d, phase %d, %.1f s in, %.1f m away", (int)d.st, d.shot, (int)G.ph, d.t, d.close); } if (Drone::blocked(G.world, d.eye)) in_rock++; if (G.ph == P_FREE && d.st == Drone::FOLLOW && Drone::hidden(G.world, d.eye, G.pos)) hid++;
          if (!first && lp == G.ph && d.st == Drone::FOLLOW) { jumpy = tmax(jumpy, len(r - lr)); whip = tmax(whip, acosf(clampf(dot(d.F, lf), -1, 1)) * 180 / PI); } lr = r; lf = d.F; lp = G.ph; first = false; if (G.ph == P_FREE) { nearest = tmin(nearest, d.close); farest = tmax(farest, d.close); if (i % 15 == 0 && G.jumpT < 6) LOG("    drone %.1f s after the jump: stage %d, %.1f m away, closing at %.0f m/s", G.jumpT, (int)d.st, d.close, len(d.v)); } }
      LOG("drone: he is behind something in %d frames", hid); LOG("drone: %d frames, he is out of its picture in %d, in rock or trees %d, %.1f to %.1f m away in freefall, moves at most %.2f m and turns %.1f degrees a frame while following", n, out, in_rock, nearest, farest, jumpy, whip); G.buildLevel(0); G.lv = 0; }
    // the guide: off to the side and too flat, then on it
    G.botLine = 0; G.startJump(); Input bi; for (int i = 0; i < 60 * 40 && !(G.ph == P_FREE && G.jumpT > 13); i++) { bi = G.botInput(); G.update(dt, bi); G.render(fd, dt); } shot(R, G, fd, "h0_guide_on");
    for (int i = 0; i < 50; i++) { memset(&bi, 0, sizeof bi); bi.track = true; if (i == 0) { bi.mx = 0.45f; bi.my = 0.3f; } G.plan(G.guideLine, dt); G.update(dt, bi); G.render(fd, dt); } shot(R, G, fd, "h1_guide_off");
    { LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); for (int i = 0; i < 20; i++) { G.guideWait = 0; G.plan(0, dt); } QueryPerformanceCounter(&t1); LOG("guide: %.2f ms each time, ten times a second", (t1.QuadPart - t0.QuadPart) * 50.0 / fq.QuadPart); }
    memset(&in, 0, sizeof in); G.startJump(); G.launch(0, 0); lift(); go(9); in.track = true; go(3); in.roll = 1; for (int i = 0; i < 8; i++) { if (i == 5) in.roll = 0, in.track = false; go(0.25f); char n[24]; snprintf(n, sizeof n, "g%d_tumble", i); shot(R, G, fd, n); }
    go(2.5f); shot(R, G, fd, "g8_steady"); in.roll = 1; go(1.2f); in.roll = 0; in.act = true; go(0.1f); in.act = false; go(0.6f); shot(R, G, fd, "g9_pulled_tumbling"); LOG("  pulled while tumbling: twist %.1f, points %d", G.twist, G.openPts);
}

// the mountains: how the slope runs out next to a full track, and the bot down every path of every zone
static void cliffTests(Game& G) {
    LOG("cliffs"); G.botOn = true; const float dt = 1.0f / 60;
    for (int l = 0; l < NLEVELS; l++) {
        G.buildLevel(l); const World& w = G.world; if (l == 0) for (float d = 0; d <= w.D_FOOT; d += 100) LOG("  %4.0f m down: %4.0f m out, slope glides %.2f, a full track %.2f", d, w.outAt(d), d < WALL ? 0.01f : w.glideAt(d), trackGlide(d));
        for (int k = 0; k < LINES; k++) { G.botLine = k; G.startJump(); int n = 0, wrong = 0; float low = 1e9f; while (n++ < 60 * 200 && (G.ph == P_LEDGE || G.ph == P_FREE)) { Input in = G.botInput(); G.update(dt, in); if (G.ph == P_FREE && G.jumpT > 6) low = tmin(low, G.agl()); if (G.ph == P_FREE && G.guideLine != k) wrong++; } float t = G.jumpT, pull = G.pullAlt; bool dead = G.neverPulled; while (n++ < 60 * 300 && G.ph == P_CANOPY) { Input in = G.botInput(); G.update(dt, in); }
            if (wrong) LOG("    the guide showed another path for %d frames", wrong); LOG("  zone %d path %d: rings %d/%d, close %.1f s, lowest %.0f m, %s at %.1f s, %.0f m up; landed %.0f m off, gates %d/%d, sink %.1f%s", l + 1, k, G.ringsHit, G.nFree, G.closeT, low, dead ? "CRASHED" : "pulled", t, pull, G.landDist, G.gatesHit, G.L().gates, G.landSink, !dead && G.crashed ? " CRASHED" : ""); }
        // a player who only follows the guide, sees it a third of a second late and moves the mouse no faster than a hand would
        for (int q = 0; q < LINES * 2; q++) { int k = q / 2; float quick = q % 2 ? 2.5f : 1.5f; G.botLine = k; G.startJump(); int n = 0, h = 0; float ys[24] = {}, ps[24] = {}, low = 1e9f, off = 0; int cnt = 0; while (n++ < 60 * 200 && (G.ph == P_LEDGE || G.ph == P_FREE)) { Input in = G.botInput();
                if (G.ph == P_FREE) { float sy = ys[h], sp = ps[h]; ys[h] = G.showYaw * G.guideOn; ps[h] = G.showPitch * G.guideOn; h = (h + 1) % 20; in.mx = clampf(sy * quick, -1.2f, 1.2f) * dt; in.my = clampf(sp * quick, -1.2f, 1.2f) * dt; if (G.jumpT > 8) { off += fabsf(G.showYaw) + fabsf(G.showPitch); cnt++; low = tmin(low, G.agl()); } }
                G.update(dt, in); if (l == BASE && q == 0 && G.ph == P_FREE && n % 240 == 0) { float a, b; G.world.toAB(G.pos.x, G.pos.z, a, b); LOG("   t %.1f out %.0f side %.0f high %.0f agl %.0f v %.0f best %.0f/%.0f body %.0f/%.0f asked %.0f/%.0f show %.0f/%.0f on %.1f wild %.2f line %d", G.jumpT, a, b - G.world.pathB(G.guideLine, a), G.pos.y - G.lineAt(G.guideLine, tmax(a, 20.0f)).y, G.agl(), len(G.vel), G.bestYaw * 57.3f, G.bestPitch, G.body.yaw * 57.3f, G.body.pitch * 57.3f, G.body.aimYaw * 57.3f, G.body.aimPitch * 57.3f, G.showYaw * 57.3f, G.showPitch * 57.3f, G.guideOn, G.body.wild, G.guideLine); } }
            LOG("  zone %d path %d by the guide, hands %.1f: rings %d/%d, lowest %.0f m, %.0f degrees off on average, %s", l + 1, k, quick, G.ringsHit, G.nFree, low, off / tmax(cnt, 1) * 180 / PI, G.neverPulled ? "CRASHED" : "pulled"); }
        // doing nothing, only falling, and a track with no steering
        for (int k = 0; k < 2; k++) { G.startJump(); int n = 0; while (n++ < 60 * 100 && (G.ph == P_LEDGE || G.ph == P_FREE)) { Input in; memset(&in, 0, sizeof in); if (G.ph == P_LEDGE) G.launch(0, 0); in.track = k == 1; G.update(dt, in); } LOG("  zone %d, %s: %.1f s", l + 1, k ? "a full track straight out" : "just falling", G.jumpT); }
    }
}

// the guide the way a player sees it: aggressive, and somebody who keeps turning to the ways it shows on the sides
static void whyShort(Game& G) {
    const World& w = G.world; float a, b; w.toAB(G.pos.x, G.pos.z, a, b); for (float o : { -60.0f, 60.0f }) { Route r; float lack; G.routes.from(r, G.pos, G.vel, a, b, -1, o, G.set.low, 0, &lack); if (lack > 1e8f) continue; int n = (int)r.b.size(), last = 0;
        for (int i = 1; i < n - 1; i++) { int jj = (int)floorf(r.b[i] / ROUTE_ST + Routes::HALF + 0.5f), q = (int)(r.a0 / ROUTE_ST) + i; float t = -1e9f; for (int p = -1; p <= 1; p++) for (int s = -2; s <= 2; s++) t = tmax(t, G.routes.T(q + p, jj + s)); last = i; if (r.y[i] - t < 14) break; }      // the place the height is for: there the line is down on what stands in the way
        int j = (int)floorf(r.b[last] / ROUTE_ST + Routes::HALF + 0.5f), ii = (int)(r.a0 / ROUTE_ST) + last; float st = G.lineAt(G.guideLine, r.a0 + last * ROUTE_ST).y;
        LOG("    t %.0f out %.0f, %+.0f: short by %.0f m because of a spot %.0f m on, %.0f m beside the path, line %.0f over the ground, trees %.0f, the path's own line there is %.0f m lower, its ground %.0f lower", G.jumpT, a, o, lack, last * ROUTE_ST, r.b[last] - w.pathB(G.guideLine, r.a0 + last * ROUTE_ST), r.y[last] - G.routes.G(ii, j), G.routes.T(ii, j) - G.routes.G(ii, j), r.y[last] - st, G.routes.G(ii, j) - w.heightAB(r.a0 + last * ROUTE_ST, w.pathB(G.guideLine, r.a0 + last * ROUTE_ST))); }
}
static int g_onlyZone = -1;      // "guide7": only that one
static void guideTests(Game& G) {
    LOG("guide"); G.botOn = true; const float dt = 1.0f / 60; Settings keep = G.set; G.set.guide = true; G.set.paths = 3;
    for (int l = 0; l < NLEVELS; l++) { if (g_onlyZone >= 0 && l != g_onlyZone) continue; G.buildLevel(l); G.lv = l;
        for (int k = 0; k < LINES; k++) { G.set.low = true; G.botLine = k; G.startJump(); int n = 0, wall = 0, c = 0; float low = 1e9f, sum = 0;
            while (n++ < 60 * 220 && (G.ph == P_LEDGE || G.ph == P_FREE)) { Input in = G.botInput(); G.update(dt, in); if (G.ph == P_FREE && G.jumpT > 12 && G.onCourse()) { float g = G.agl(), a, b; low = tmin(low, g); sum += g; c++; G.world.toAB(G.pos.x, G.pos.z, a, b); wall += G.routes.wallBy((int)(a / ROUTE_ST), (int)(b / ROUTE_ST) + Routes::HALF); } }
            LOG("  zone %d path %d aggressive: rings %d/%d, lowest %.0f m, %.0f on average, a wall beside him %d%%, close %.1f s, %s after %.1f s", l + 1, k, G.ringsHit, G.nFree, low, sum / tmax(c, 1), wall * 100 / tmax(c, 1), G.closeT, G.neverPulled ? "CRASHED" : "pulled", G.jumpT); }
        // a player with hands and a third of a second to react. wish: only the main one, or every few seconds the way on the left, on the right, or both in turn
        for (int m = 0; m < 2; m++) for (int wish = 0; wish < 4; wish++) { G.set.low = m == 1; G.guideRun = true; G.botLine = 0; G.startJump(); int n = 0, h = 0, took = 0, c = 0, one = 0, two = 0, go = -1, sure = 0; float ys[24] = {}, ps[24] = {}, low = 1e9f, next = 14, until = 0, tr[8][8] = {};
            while (n++ < 60 * 220 && (G.ph == P_LEDGE || G.ph == P_FREE)) { Input in; memset(&in, 0, sizeof in); if (G.ph == P_LEDGE || G.exS == 2) in = G.botInput();
                if (G.ph == P_FREE) { in.track = true; in.act = G.pullNow(); if (go < 0 && wish && G.jumpT > next) { int s = wish < 3 ? wish - 1 : took & 1; if (G.sides[s].show > 0.7f && G.sides[s].sure) { go = s; until = G.jumpT + 5; } }
                    float wy = G.showYaw, wp = G.showPitch; if (go >= 0) { const Game::Side& d = G.sides[go]; if (d.show < 0.01f || G.jumpT > until) { took += d.show < 0.01f; go = -1; next = G.jumpT + 7; } else { wy = wrapAngle(d.softYaw - G.body.yaw - G.body.aimYaw); wp = d.softPitch - G.phys.track_pitch * PI / 180 - G.body.aimPitch; } }
                    float sy = ys[h], sp = ps[h]; ys[h] = wy * G.guideOn; ps[h] = wp * G.guideOn; h = (h + 1) % 20; in.mx = clampf(sy * 2.2f, -1.2f, 1.2f) * dt; in.my = clampf(sp * 2.2f, -1.2f, 1.2f) * dt; if (G.jumpT > 12 && G.onCourse()) { low = tmin(low, G.agl()); c++; int s = (G.sides[0].show > 0.5f) + (G.sides[1].show > 0.5f); sure += (G.sides[0].show > 0.5f && G.sides[0].sure) || (G.sides[1].show > 0.5f && G.sides[1].sure); one += s == 1; two += s == 2; } }
                float a, b; G.world.toAB(G.pos.x, G.pos.z, a, b); Route cur; cur.line = G.guideLine; if (G.ph == P_FREE) { const Route& M = G.freeOn ? G.mainR : cur; int f = n / 60 % 8; tr[f][0] = a; tr[f][1] = b - G.routeB(M, a); tr[f][2] = G.pos.y - G.routeAt(M, tmax(a, 20.0f)).y; tr[f][3] = G.agl(); tr[f][4] = (float)G.freeOn; tr[f][5] = len(G.vel); tr[f][6] = G.bestPitch; tr[f][7] = G.body.pitch * 57.3f; }
                if (l == SHELF && wish == 0 && G.ph == P_FREE && n % 300 == 0 && G.jumpT > 12) whyShort(G);
                G.update(dt, in); }
            if (G.neverPulled) for (int f = 1; f <= 8; f++) { float* t = tr[(n / 60 + f) % 8]; LOG("      out %.0f, beside the line %.0f, over it %.0f, over the ground %.0f, own line %.0f, %.0f m/s, best nose %.0f, nose %.0f", t[0], t[1], t[2], t[3], t[4], t[5], t[6], t[7]); }
            LOG("  zone %d %s, %s: lowest %.0f m, one more way shown %d%%, two %d%%, a sure one %d%%, took %d, close %.1f s, %s after %.1f s", l + 1, m ? "aggressive" : "normal", wish == 0 ? "stays on the main one" : wish == 1 ? "goes left" : wish == 2 ? "goes right" : "left and right", low, one * 100 / tmax(c, 1), two * 100 / tmax(c, 1), sure * 100 / tmax(c, 1), took, G.closeT, G.neverPulled ? "CRASHED" : "pulled", G.jumpT); G.guideRun = false; LOG("      ways tried %d, out of reach %d%%, too close to the main one %d%%, short by %.0f m on average", G.dbgN, G.dbgNo * 100 / tmax(G.dbgN, 1), G.dbgGap * 100 / tmax(G.dbgN, 1), G.dbgLack / tmax(G.dbgN, 1)); G.dbgN = G.dbgNo = G.dbgGap = 0; G.dbgLack = 0; } }
    G.set = keep;
}
// the aerials the way they look while flying: every trick, back flying, the dodge, the swoop and both trick exits
static void aeroShots(Renderer& R, Game& G) {
    FrameDesc fd; const float dt = 1.0f / 60; G.botOn = true; Input in; memset(&in, 0, sizeof in); char nm[32]; G.buildLevel(5); G.lv = 5;
    auto go = [&](float s) { for (int i = 0; i < (int)(s * 60 + 0.5f); i++) { G.update(dt, in); G.render(fd, dt); in.flyBack = false; in.dodge = 0; in.mx = in.my = 0; } };
    auto air = [&](float up) { memset(&in, 0, sizeof in); G.startJump(); G.launch(0, 0); G.pos = G.world.at(1500, 0) + V(0, 900, 0); in.track = true; go(8); G.pos = G.world.at(1500, 0) + V(0, up, 0); G.camOff = G.camOff; go(1.2f); };
    static const char* T[4] = { "front", "back", "roll", "twist" };
    for (int k = 0; k < 4; k++) { air(230); if (k < 3) { in.tuck = true; in.pitch = k == 0 ? 1.0f : k == 1 ? -1.0f : 0; in.roll = k == 2 ? 1.0f : 0; } else in.flyBack = true; for (int i = 0; i < 9; i++) { if (i == (k == 2 ? 6 : 5) && k < 3) { in.tuck = false; in.pitch = in.roll = 0; } go(k < 3 ? 0.16f : 0.2f); snprintf(nm, sizeof nm, "a%d%c_%s", k, 'a' + i, T[k]); shot(R, G, fd, nm); } }
    air(230); in.flyBack = true; go(3); shot(R, G, fd, "a4_back_flying"); in.mx = 0.5f; go(0.7f); shot(R, G, fd, "a4b_back_turn"); in.track = false; air(700); in.flyBack = true; go(2); in.act = true; go(0.1f); in.act = false; for (int i = 0; i < 6; i++) { go(0.2f); snprintf(nm, sizeof nm, "a5%c_pull", 'a' + i); shot(R, G, fd, nm); }
    for (int s = 0; s < 2; s++) { air(230); in.dodge = s ? 1 : -1; for (int i = 0; i < 5; i++) { go(0.13f); snprintf(nm, sizeof nm, "a6%c%c_dodge", s ? 'r' : 'l', 'a' + i); shot(R, G, fd, nm); } }
    air(330); in.my = -0.7f; in.pitch = 1; go(2.6f); shot(R, G, fd, "a7a_dive"); in.pitch = 0; in.my = 0.9f; for (int i = 0; i < 4; i++) { go(0.3f); snprintf(nm, sizeof nm, "a7%c_swoop", 'b' + i); shot(R, G, fd, nm); }
    for (int s = 0; s < 2; s++) { memset(&in, 0, sizeof in); G.startJump(); G.phT = 1; go(0.5f); in.pitch = s ? -1.0f : 1.0f; G.launch(0, 0, s ? -1 : 1); for (int i = 0; i < 9; i++) { if (i == 7) in.pitch = 0; go(0.17f); snprintf(nm, sizeof nm, "a%d%c_%s", 8 + s, 'a' + i, s ? "backflip" : "flip_exit"); shot(R, G, fd, nm); } }
    for (int z = 0; z < 2; z++) { if (z) { G.buildLevel(0); G.lv = 0; } for (int s = 0; s < 2; s++) { memset(&in, 0, sizeof in); G.startJump(); G.phT = 1; go(0.5f); in.tuck = true; in.pitch = s ? 1.0f : -1.0f; G.launch(0, 0, 0, s ? 2 : 1); for (int i = 0; i < 14; i++) { if (i == 7) { in.pitch = 0; in.tuck = false; } go(i ? 0.15f : 0.08f); snprintf(nm, sizeof nm, "e%d%d%c_%s", z, s, 'a' + i, s ? "twist" : "gainer"); shot(R, G, fd, nm); } } }
}
static void guideShots(Renderer& R, Game& G) {
    FrameDesc fd; const float dt = 1.0f / 60; char nm[32]; G.botOn = true; Settings keep = G.set; G.set.guide = true; G.set.paths = 3; LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); float worst = 0;
    for (int m = 0; m < 2; m++) { G.set.low = m == 1; G.guideRun = true; G.buildLevel(SHELF); G.lv = SHELF; G.botLine = 0; G.startJump(); int k = 0; float next = 14;
        for (int i = 0; i < 60 * 200 && G.ph != P_CANOPY && G.ph != P_LANDED; i++) { Input in = G.botInput(); QueryPerformanceCounter(&t0); G.update(dt, in); QueryPerformanceCounter(&t1); worst = tmax(worst, (float)((t1.QuadPart - t0.QuadPart) * 1000.0 / fq.QuadPart)); G.render(fd, dt); if (i % 6 == 0) R.draw(fd); if (i % 30 == 0) pump();
            if (G.ph == P_FREE && G.jumpT > next && k < 9 && G.agl() < (m ? 24 : 40)) { snprintf(nm, sizeof nm, "z%d%c_shelf", m, 'a' + k++); shot(R, G, fd, nm); next = G.jumpT + 9; } } G.guideRun = false; }
    LOG("guide with its sides: %.1f ms in the slowest step", worst); G.startJump(); G.set = keep; for (int i = 0; i < 20; i++) { Input q; memset(&q, 0, sizeof q); G.update(dt, q); G.render(fd, dt); }
    G.toggleOptions(); G.render(fd, dt); shot(R, G, fd, "z2_options"); G.set.low = true; G.optSel = 1; shot(R, G, fd, "z3_options"); G.set = keep; G.toggleOptions(); LOG("  F1 twice: menu %d, still on the edge %d", (int)G.menu, G.ph == P_LEDGE);
    G.spyOn = true; const World& w = G.world; for (int i = 0; i < 6; i++) { float a = 700 + i * (w.aLow - 900) / 5; vec3 t = w.at(a, 0); G.spyAt = t; G.spyC = t + w.side * (i & 1 ? 560.0f : -560.0f) + V(0, 260, 0); float g = w.ground(G.spyC.x, G.spyC.z) + 60; if (G.spyC.y < g) G.spyC.y = g; snprintf(nm, sizeof nm, "z4%c_side", 'a' + i); G.render(fd, dt); shot(R, G, fd, nm); } G.spyOn = false;
}

// the exit: misses to every side, then a player who does nothing for a second and a half and flies the guide after that
static void exitTests(Game& G) {
    LOG("exits"); G.botOn = true; const float dt = 1.0f / 60, D = 180 / PI; static const char* W[8] = { "right", "right high", "high", "left high", "left", "left low", "low", "right low" };
    for (int l : { 0, BASE }) { G.buildLevel(l); G.lv = l; for (float miss : { 0.0f, 0.25f, 0.5f, 0.8f, 1.2f }) for (int k = 0; k < (miss > 0 ? 8 : 1); k++) {
        G.botLine = 1; G.startJump(); float a = k * PI / 4, turned = 0, low = 1, fast = 0, steady = -1, y0 = G.yaw, last = G.yaw, sum = 0; G.launch(cosf(a) * miss, sinf(a) * miss); int n = 0;
        while (G.ph == P_FREE && n++ < 60 * 200) { Input in = G.botInput(); if (G.jumpT < 1.5f) { memset(&in, 0, sizeof in); } G.update(dt, in); if (G.ph != P_FREE) break; sum += wrapAngle(G.body.yaw - last); last = G.body.yaw; if (G.jumpT < 1.5f) { if (fabsf(sum) > fabsf(turned)) turned = sum; low = tmin(low, G.body.U.y); fast = tmax(fast, len(G.body.w)); } if (steady < 0 && G.body.wild < 0.2f && fabsf(wrapAngle(G.body.yaw - y0)) < 0.5f && G.body.U.y > 0.7f && G.body.daze <= 0) steady = G.jumpT; }
        LOG("  zone %d %-6s miss %.2f %-10s: turned %4.0f, back lowest %5.2f, %.1f rad/s, back on heading at %.1f s, %s after %.1f s", l + 1, G.exitName(), miss, miss > 0 ? W[k] : "", turned * D, low, fast, steady, G.neverPulled ? "CRASHED" : "pulled", G.jumpT); } }
    // with the clicks a player makes: one to jump, one for each line, then one to track, one for the box. And someone who only ever clicks once
    G.buildLevel(0); G.lv = 0; G.startJump(); int clicks = 0, n = 0; while ((G.ph == P_LEDGE || G.exS == 2) && n++ < 1200) { Input in = G.botInput(); in.track = false; clicks += in.click; G.update(dt, in); } Input in; memset(&in, 0, sizeof in); auto wait = [&](float s) { for (int i = 0; i < (int)(s * 60); i++) G.update(dt, in); };
    wait(1); float p0 = G.body.pose; in.click = true; G.update(dt, in); in.click = false; wait(3); float p1 = G.body.pose; in.click = true; G.update(dt, in); in.click = false; wait(1.5f); LOG("  %d clicks to jump, %s, pose %.2f, after a click %.2f, after another %.2f", clicks, G.exitName(), p0, p1, G.body.pose);
    G.startJump(); G.phT = 1; in.click = true; G.update(dt, in); in.click = false; int air = 0; float t0 = G.now; while (G.exS < 3) { G.update(dt, in); if (!air && G.ph == P_FREE) air = (int)((G.now - t0) * 1000 + 0.5f); } LOG("  one click: off the edge after %d ms, all over after %d ms, %s, off by %.2f", air, (int)((G.now - t0) * 1000 + 0.5f), G.exitName(), G.exMiss);
}
// where his shadow falls: how much of a jump it can be seen, and pictures of it at different distances
static void shadowShots(Renderer& R, Game& G) {
    FrameDesc fd; const float dt = 1.0f / 60; G.botOn = true; int pic = 0;
    for (int l : { BASE, 0, 1 }) { G.buildLevel(l); G.lv = l; G.botLine = 1; G.startJump(); int seen[2] = {}, all[2] = {}, close = 0, got = 0; float next = 0, turn = 0; vec3 was = G.shLight; char nm[32];
        for (int i = 0; i < 60 * 260 && G.ph != P_LANDED; i++) { Input in = G.botInput(); G.update(dt, in); G.render(fd, dt); if (i % 6 == 0) R.draw(fd); if (i % 30 == 0) pump(); turn = tmax(turn, acosf(clampf(dot(G.shLight, was), -1, 1)) * 180 / PI); was = G.shLight;
            if (G.ph != P_FREE && G.ph != P_CANOPY) continue; int k = G.ph == P_CANOPY; float x, y; bool on = G.project(G.shSpot, x, y) && x > 0 && x < G.W && y > 0 && y < G.H; all[k]++; seen[k] += on; if (k == 0 && G.shFar < 60) close++;
            if (on && G.now > next && got < (l == BASE ? 10 : 4) && (k ? G.shFar < 45 && G.shFar > 4 : G.jumpT > 3 && G.shFar < 45)) { got++; next = G.now + (k ? 1.2f : 7); snprintf(nm, sizeof nm, "y%02d_%s", pic++, k ? "canopy" : "free"); shot(R, G, fd, nm); LOG("  %s: the shadow is %.0f m away, %.0f m up, at %.0f %.0f", nm, G.shFar, G.agl(), x, y); } }
        LOG("shadow, zone %d: on screen in %d%% of freefall and %d%% under the canopy, closer than 60 m in %d%% of freefall, the light turns %.2f degrees a frame at most", l + 1, seen[0] * 100 / tmax(all[0], 1), seen[1] * 100 / tmax(all[1], 1), close * 100 / tmax(all[0], 1), turn); }
}
// him on the edge and the push, from the side, and the circle
static void exitShots(Renderer& R, Game& G) {
    FrameDesc fd; const float dt = 1.0f / 60; G.botOn = true; char nm[32]; Input in; memset(&in, 0, sizeof in); G.buildLevel(BASE); G.lv = BASE; G.startJump(); G.phT = 1; for (int i = 0; i < 25; i++) { G.update(dt, in); G.render(fd, dt); } shot(R, G, fd, "x0_line_across");
    auto run = [&](bool spy, const char* pre) { G.startJump(); G.phT = 3; if (spy) { G.spyOn = G.spyMan = true; vec3 t = G.toes(); G.spyAt = t + V(0, 0.9f, 0) + G.world.out * 0.6f; G.spyC = G.spyAt + G.world.side * 4.4f + G.world.out * 1.6f + V(0, 0.6f, 0); }
        for (int i = 0, k = 0; i < 80; i++) { Input b = G.botInput(); b.steer = 0; b.track = false; G.update(dt, b); G.render(fd, dt); if (i % 8 == 4) { snprintf(nm, sizeof nm, "%s%c_push", pre, 'a' + k++); shot(R, G, fd, nm); } } LOG("  the bot's exit: %s, off by %.2f", G.exitName(), G.exMiss); };
    run(false, "x1"); run(true, "x2"); G.spyOn = G.spyMan = false;
    for (int l : { BASE, 0 }) {   // the mouse on the edge: all the way around at every height, then a jump with the camera in front of his face
        G.buildLevel(l); G.lv = l; G.startJump(); G.phT = 1; const float Y[6] = { 0, 1.57f, 3.14f, -1.57f, 3.14f, 0.6f }, P[6] = { -0.3f, -0.2f, -0.1f, -1.4f, 1.2f, 1.4f }; float yaw0 = G.yaw; Input q; memset(&q, 0, sizeof q);
        for (int i = 0; i < 6; i++) { G.edYaw = yaw0 + Y[i]; G.edPitch = P[i]; for (int f = 0; f < 60; f++) { G.update(dt, q); G.render(fd, dt); } snprintf(nm, sizeof nm, "u%d%c_look", l, 'a' + i); shot(R, G, fd, nm); }
        int in_rock = 0, n = 0; float closest = 9, jump = 0; vec3 was = G.camPos; G.edPitch = -1.5f; for (int p = 0; p < 30; p++) for (int a = 0; a < 90; a++) { q.mx = 2 * PI / 90; q.my = a ? 0 : 0.1f; G.update(dt, q); G.render(fd, dt); n++; in_rock += G.camPos.y < G.world.ground(G.camPos.x, G.camPos.z) + 0.05f; closest = tmin(closest, len(G.camPos - G.edgeMid())); if (n > 1) jump = tmax(jump, len(G.camPos - was)); was = G.camPos; }
        LOG("  looking around on zone %d: he turned %.3f, camera in rock %d of %d, closest %.1f m, moves at most %.2f m a frame", l + 1, wrapAngle(G.yaw - yaw0), in_rock, n, closest, jump);
        for (int m = 0; m < 2; m++) { G.startJump(); G.phT = 1; memset(&q, 0, sizeof q); G.edYaw = G.yaw + (m ? 1.6f : 3.0f); G.edPitch = m ? 0.9f : -0.1f; for (int f = 0; f < 60; f++) { G.update(dt, q); G.render(fd, dt); } q.click = true; closest = 9; jump = 0; int k = 0; float at = 0; vec3 rel = G.camPos - G.pos; Phase before = G.ph; for (int f = 0; f < 110; f++) { G.update(dt, q); G.render(fd, dt); q.click = false; if (G.ph != P_FREE) continue; vec3 r = G.camPos - G.pos; closest = tmin(closest, len(r)); if (before == P_FREE) jump = tmax(jump, len(r - rel)); rel = r; before = G.ph; if (G.jumpT > at && k < 5) { at += 0.24f; if (!m) { snprintf(nm, sizeof nm, "u%ds%d_swing", l, k); shot(R, G, fd, nm); } k++; } }
            LOG("  jump on zone %d with the camera %s: it comes no closer than %.1f m and moves at most %.2f m a frame around him", l + 1, m ? "below him" : "in front", closest, jump); } }
    G.buildLevel(BASE); G.lv = BASE;
    for (int j = 0; j < 3; j++) {   // how far the target wanders while the second line runs, after a good first one, a bad one and none at all
        G.startJump(); G.phT = 1; Input q; memset(&q, 0, sizeof q); q.click = true; G.update(dt, q); q.click = false; float x0 = 9, x1 = -9, y0 = 9, y1 = -9, path = 0; bool done = false; while (G.exS < 3) { if (G.exS == 1 && j < 2 && !done && G.exLine > G.tgX + (j ? 0.45f : -0.03f)) { q.click = done = true; } float ox = G.tgX, oy = G.tgY; G.update(dt, q); G.render(fd, dt); q.click = false; if (G.exS == 2) { x0 = tmin(x0, G.tgX); x1 = tmax(x1, G.tgX); y0 = tmin(y0, G.tgY); y1 = tmax(y1, G.tgY); path += sqrtf((G.tgX - ox) * (G.tgX - ox) + (G.tgY - oy) * (G.tgY - oy)); if (G.exT > 0.3f && G.exT < 0.32f) { snprintf(nm, sizeof nm, "v%d_target", j); shot(R, G, fd, nm); } } }
        LOG("  first line off by %.2f: the target wanders %.2f across and %.2f up and down, %.2f in all", G.exX, x1 - x0, y1 - y0, path); }
    G.menu = MN_PAUSE; G.render(fd, dt); shot(R, G, fd, "v3_pause"); G.menu = MN_SETTINGS; G.render(fd, dt); shot(R, G, fd, "v4_settings"); G.menu = MN_NONE;
    for (int j = 0; j < 3; j++) {   // the camera against speed: a flat track, a steep one, the box
        G.startJump(); G.launch(0, 0); G.pos.y += 3000; G.phT = 1; const float when[4] = { 1.5f, 5, 9, 14 }; int k = 0; Input q; memset(&q, 0, sizeof q); while (k < 4) { q.track = j < 2; q.my = j == 1 && G.jumpT > 1 && G.jumpT < 3 ? -0.012f : 0; G.update(dt, q); G.render(fd, dt);
            if (G.jumpT > when[k]) { snprintf(nm, sizeof nm, "w%d%c_speed", j, 'a' + k); k++; shot(R, G, fd, nm); LOG("  %s: %.0f km/h, lens %.2f, he is %.2f m off, his feet at %.2f, his nose at %.0f and the camera at %.0f degrees", nm, len(G.vel) * 3.6f, G.ty, len(G.camPos - G.pos), G.feetAt(dot(G.camPos - G.pos, G.cU), -dot(G.camPos - G.pos, G.cF), G.rideDown, G.ty), asinf(G.body.F.y) * 57.3f, asinf(G.cF.y) * 57.3f); } } }
    G.spyOn = G.spyMan = false; const float M[3][2] = { { 0, 0 }, { 0.9f, 0.3f }, { -0.3f, -0.9f } };
    for (int j = 0; j < 3; j++) { G.startJump(); G.phT = 1; for (int i = 0; i < 30; i++) { G.update(dt, in); G.render(fd, dt); } G.exX = M[j][0]; G.exY = M[j][1]; G.launch(M[j][0], M[j][1]); for (int i = 0; i <= 80; i++) { G.update(dt, in); G.render(fd, dt); if (i == 12 || i == 40 || i == 80) { snprintf(nm, sizeof nm, "x%d_after_%02d", 3 + j, i); shot(R, G, fd, nm); } } }
}

// does he hit what is drawn, and only that: triangles taken from the world mesh, asked about at the collision side
static void hitTests(Game& G) {
    for (int l = 0; l < NLEVELS; l++) { G.buildLevel(l); World& w = G.world; std::vector<Vtx> v; w.build(v); auto P = [&](int i) { return V(v[i].x, v[i].y, v[i].z); };
        float worst = 0, was = 0; int n = 0, air = 0, thin = 0;
        for (int i = 0; i + 2 < w.nGround; i += 3 * 7) { vec3 c = (P(i) + P(i + 1) + P(i + 2)) * (1 / 3.0f); float a, b; w.toAB(c.x, c.z, a, b); float q = a - w.rim(b); if (q < 8 || q > w.aFoot || fabsf(b) > 700) continue; n++; worst = tmax(worst, fabsf(w.terrain(c.x, c.z) - c.y)); float o = w.shapeAB(a, b) - c.y; if (o > 3) air++; if (o < -3) thin++; was = tmax(was, fabsf(o)); }
        LOG("hits, zone %d: ground off by %.2f m at most in %d places; before, %.1f m, over 3 m of solid air in %d and over 3 m of soft rock in %d", l + 1, worst, n, was, air, thin);
        int in = 0, clear = 0, far1 = 0, m = 0; for (int i = w.nGround; i + 2 < w.nGround + w.nForest; i += 3 * 31) { if (v[i].m != M_LEAVES) continue; vec3 a = P(i), b = P(i + 1), d = P(i + 2), c = (a + b + d) * (1 / 3.0f), e = norm(cross(b - a, d - a)); vec3 k = V(v[i].nx, v[i].ny, v[i].nz); if (dot(e, k) < 0) e = -e; float x, y; w.toAB(c.x, c.z, x, y); if (x < 40 || x > w.aFoot || fabsf(y) > 600) continue; m++; in += w.hitTree(c - e * 0.6f, 0); clear += !w.hitTree(c + e * 0.6f, 0); far1 += !w.hitTree(c + e * 1.2f, 0) || w.hitTree(c + e * 6, 0); }
        int hn = 0, hb = 0; for (const Building& h : w.blds) if (h.gable > 0) for (int i = 0; i < 4; i++) { float u = (i & 1 ? 1.1f : -1.1f) * h.hw, s = (i & 2 ? 1.1f : -1.1f) * h.hd; bool roof; hn++; w.ground(h.cx + h.ux * u - h.uz * s, h.cz + h.uz * u + h.ux * s, 0, &roof); if (roof) hb++; }
        LOG("   trees: %d places, solid just inside the leaves in %.0f%%, free 0.6 m outside in %.0f%%, 1.2 m outside in %.0f%% (or it is the next tree); houses: solid air at %d of %d corners", m, in * 100.0f / tmax(m, 1), clear * 100.0f / tmax(m, 1), far1 * 100.0f / tmax(m, 1), hb, hn); }
}

#include "suittests.h"
#include "camtests.h"
#include "splattests.h"
#include "turntests.h"
#include "axistests.h"
#include "tumbletests.h"
#include "dronetests.h"
#include "ringtests.h"
#include "sheertests.h"
#include "canopytests.h"
#include "fonttests.h"
#include "careertests.h"
#include "stunttests.h"

// where it fell over, as offsets into the exe: look them up in obj\\divers.map
static LONG WINAPI fellOver(EXCEPTION_POINTERS* e) {
    char* base = (char*)GetModuleHandleA(0); LOG("CRASH: code %08lx at +%llx", e->ExceptionRecord->ExceptionCode, (unsigned long long)((char*)e->ExceptionRecord->ExceptionAddress - base)); void* s[24]; int n = RtlCaptureStackBackTrace(0, 24, s, 0); for (int i = 0; i < n; i++) LOG("  +%llx", (unsigned long long)((char*)s[i] - base)); return EXCEPTION_EXECUTE_HANDLER; }

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) s[1] = 0; else g_dir[0] = 0; }
    bool shots = strstr(cmd, "--shots") != 0;
    char lp[MAX_PATH]; if (shots) { CreateDirectoryA((std::string(g_dir) + "test_results").c_str(), 0); snprintf(lp, MAX_PATH, "%stest_results\\log.txt", g_dir); } else snprintf(lp, MAX_PATH, "%sdivers.log", g_dir);
    g_log = fopen(lp, "w"); g_quiet = shots; SetUnhandledExceptionFilter(fellOver);
    SetProcessDPIAware(); loadXInput(); timeBeginPeriod(1);
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "divers"; wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc);
    RECT rc = { 0, 0, 1280, 720 }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowA("divers", "DIVERS", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 60, 60, rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0);
    if (!shots) { RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rd, 1, sizeof rd); }
    static Renderer R; static Audio A; static Game G;
    snprintf(G.dataDir, sizeof G.dataDir, "%s", g_dir);
    R.init(g_wnd, hi, !shots, 240);
    A.init(0.8f); if (shots) { A.volume = 0; }
    G.syncLoad = shots; G.init(&A, &R); if (shots) { A.volume = 0; }
    if (!shots && G.set.fullscreen) setFullscreen(true);
    if (shots) { G.autoPull = true; { Settings s; s.viewH = G.set.viewH; s.viewV = G.set.viewV; G.set = s; } { char p[MAX_PATH], what[32] = ""; snprintf(p, sizeof p, "%sobj\\autotest", g_dir); FILE* f = fopen(p, "r"); if (f) { fgets(what, 32, f); fclose(f); } if (!strncmp(what, "stunt", 5)) { if (what[5] == 'k') stuntPick(G); else { if (what[5] != 'p') { stuntGoals(G); badExits(G); pullTests(G); } if (what[5] != 'n') stuntShots(R, G); } LOG("only the stunts"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "tumble", 6)) { tumbleTests(G); tumbleShots(R, G); LOG("only the tumbling"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "drone", 5)) { droneTests(R, G, what[5] != 'n'); LOG("only the drone"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "guide", 5) && what[5] >= '1' && what[5] <= '9') { g_onlyZone = what[5] - '1'; guideTests(G); LOG("only the guide"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "run", 3)) { G.buildLevel(NLEVELS - 1); G.lv = G.sel = G.wantLv = NLEVELS - 1; for (int i = 0; i < NLEVELS; i++) G.foundMask[i] = i * 5 & 255; G.goTitle(); FrameDesc fd; for (int i = 0; i < 30; i++) G.render(fd, 1 / 60.0f); shot(R, G, fd, "0_title_winter"); cliffTests(G); runShots(R, G); LOG("only the runs"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "canopyb", 7)) { canopyBench(); LOG("only the bench"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "canopy", 6)) { if (what[6] != 'p') canopyFlights(G); if (what[6] != 'n') canopyShots(R, G); LOG("only the canopy"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "sheer", 5) || !strncmp(what, "night", 5)) { if (what[0] == 's') sheerTests(R, G); else nightShots(R, G); LOG("only the sheer cliff and the nights"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "career", 6)) { careerTests(R, G, A); LOG("only the career"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "font", 4)) { fontTests(R, G); LOG("only the fonts"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "gate", 4)) { gateTests(G); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "ringseed", 8)) { ringSeeds(atoi(what + 8) - 1); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "fish", 4)) { fishTests(R, G); LOG("only the helmet"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "load", 4)) { loadTests(R, G); LOG("only the loading"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "ringpick", 8)) { ringPick(G, atoi(what + 8)); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "ring", 4)) { bool n = what[4] == 'n'; char c = what[n ? 5 : 4]; ringTests(R, G, !n, c >= '1' && c <= '9' ? c - '1' : -1); LOG("only the rings"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "back", 4)) { backTests(R, G); LOG("only his back"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "hold", 4)) { holdTests(G); LOG("only the views"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "turn", 4)) { turnShots(R, G); turnTests(G); LOG("only the turn"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "axis", 4)) { axisTests(R, G, what[4] != 'n'); LOG("only the axis"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "splat", 5)) { splatChecks(G); splatShots(R, G); LOG("only the splats"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "cam", 3)) { camShots(R, G); LOG("only the camera"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "suit", 4)) { if (what[4] != 'p') { physTests(); suitPhys(); if (what[4] != 'n') suitGame(G); } if (what[4] != 'n') suitShots(R, G); LOG("only the suit"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } if (!strncmp(what, "aero", 4)) { if (what[4] != 'p') { physTests(); aeroPhys(); aeroGame(G); } aeroShots(R, G); LOG("only the aerials"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } }
        guideTests(G); guideShots(R, G); { char p[MAX_PATH], what[32] = ""; snprintf(p, sizeof p, "%sobj\\autotest", g_dir); FILE* f = fopen(p, "r"); if (f) { fgets(what, 32, f); fclose(f); } if (!strncmp(what, "guide", 5)) { LOG("only the guide"); R.shutdown(); A.shutdown(); fclose(g_log); return 0; } } physTests(); aeroPhys(); aeroGame(G); aeroShots(R, G); hitTests(G); exitTests(G); cliffTests(G); G.buildLevel(0); G.lv = 0; G.goTitle(); runShots(R, G); flightShots(R, G); exitShots(R, G); shadowShots(R, G); suitPhys(); suitGame(G); suitShots(R, G); splatChecks(G); splatShots(R, G); tumbleTests(G); tumbleShots(R, G); LOG("shots done"); R.shutdown(); A.shutdown(); if (g_log) fclose(g_log); return 0; }
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); FrameDesc fd; float acc = 0; const float STEP = 1.0f / 120.0f;
    while (pump()) {
        QueryPerformanceCounter(&t1); float dt = (float)((t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart); t0 = t1; dt = clampf(dt, 0, 0.1f);
        if (edge(VK_F11)) setFullscreen(!g_fullscreen);
        if (g_focus && edge(VK_F2) && G.ph == P_TITLE && !G.viewOn) G.openViewer();
        Game::ViewIn vi; memset(&vi, 0, sizeof vi);
        if (G.viewOn && g_focus) { vi.dx = g_mdx; vi.dy = g_mdy; vi.wheel = g_wheel + (edge(VK_OEM_PLUS) || edge(VK_ADD) ? 1.0f : 0.0f) - (edge(VK_OEM_MINUS) || edge(VK_SUBTRACT) ? 1.0f : 0.0f); vi.reset = edge('R'); vi.map = edge('M'); vi.prev = edge('Q'); vi.next = edge('E'); vi.play = edge('T'); vi.dp = (edge('N') ? 1 : 0) - (edge('B') ? 1 : 0); for (int k = 1; k <= 6; k++) if (edge('0' + k)) vi.preset = k;
            vi.dh = (edge('X') ? 1 : 0) - (edge('Z') ? 1 : 0); vi.dv = (edge('V') ? 1 : 0) - (edge('C') ? 1 : 0); vi.mx = g_mx / (float)R.scale; vi.my = g_my / (float)R.scale; vi.click = g_click; vi.held = g_drag; }
        if (g_focus && edge(VK_F1)) G.toggleOptions();
        bool clicked = g_click; g_click = false; const float wheel = g_wheel; g_mdx = g_mdy = g_wheel = 0; if (g_focus && edge(VK_F3)) G.physShow = !G.physShow;
        Input in = g_focus ? readInput() : Input(); if (!g_focus) { memset(&in, 0, sizeof in); memcpy(g_prev, g_keys, sizeof g_keys); } else { in.click |= clicked; if (wheel) in.size = wheel > 0 ? 1 : -1; }
        if (!g_focus && G.menu == MN_NONE && G.ph != P_TITLE && G.ph != P_RESULTS) { G.menu = MN_PAUSE; G.pauseSel = 0; }
        capture(g_focus && !G.viewOn && G.menu == MN_NONE && (G.ph == P_LEDGE || G.ph == P_FREE || G.ph == P_TUMBLE || G.ph == P_CANOPY));
        float sens = 0.0007f * G.set.mouse, flip = G.set.flipY ? -1.0f : 1.0f; in.mx = g_rawx * sens + in.mx * 1.2f * dt; in.my = (-g_rawy * sens + in.my * 1.2f * dt) * flip; g_rawx = g_rawy = 0;
        if (G.viewOn) { vi.steer = in.steer; vi.pitch = in.pitch; vi.spin = in.act; vi.back = in.back; G.viewerTick(dt, vi); G.render(fd, dt); R.draw(fd); acc = 0; Sleep(1); continue; }
        // fixed-step simulation; the edge-triggered inputs only go to the first step
        static Input pend; pend.mx += in.mx; pend.my += in.my; pend.flyBack |= in.flyBack; if (in.dodge) pend.dodge = in.dodge; if (in.wear) pend.wear = in.wear; if (in.size) pend.size = in.size; pend.act |= in.act; pend.click |= in.click; pend.back |= in.back; pend.up |= in.up; pend.down |= in.down; pend.left |= in.left; pend.right |= in.right; pend.confirm |= in.confirm; pend.retry |= in.retry; pend.pause |= in.pause;
        acc += dt; while (acc >= STEP) { Input use = in; use.mx = pend.mx; use.my = pend.my; use.flyBack = pend.flyBack; use.dodge = pend.dodge; use.wear = pend.wear; use.size = pend.size; use.act = pend.act; use.click = pend.click; use.back = pend.back; use.up = pend.up; use.down = pend.down; use.left = pend.left; use.right = pend.right; use.confirm = pend.confirm; use.retry = pend.retry; use.pause = pend.pause;
            memset(&pend, 0, sizeof pend); G.update(STEP, use); acc -= STEP; }
        if (G.settingsDirty) { G.settingsDirty = false; setFullscreen(G.set.fullscreen); }
        if (G.quitReq) break;
        G.render(fd, dt); R.draw(fd);
        { LARGE_INTEGER t2; QueryPerformanceCounter(&t2); double spent = (t2.QuadPart - t1.QuadPart) / (double)fq.QuadPart; if (spent < 1.0 / 300) Sleep(1); }   // ~300 fps cap
    }
    capture(false); G.writeCfg(); G.stopLoad(); R.shutdown(); A.shutdown(); if (g_log) fclose(g_log); return 0;
}

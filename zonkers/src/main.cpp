// main.cpp - the window, the keys, the save file and the loop.
#include "base.h"
static FILE* g_log = 0;
void logf_(const char* fmt, ...) {
    if (!g_log) return;
    char b[2048];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    fprintf(g_log, "%s\n", b);
    fflush(g_log);
}
#include "app.h"
#include "audio.h"

static HWND g_wnd;
static bool g_testing;
void fatal(const char* fmt, ...) {
    char b[2048];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    LOG("FATAL: %s", b);
    if (!g_testing) MessageBoxA(g_wnd, b, "ZONKERS", MB_ICONERROR);
    ExitProcess(3);
}
#include "tests.h"

static Audio A;
static char g_dir[MAX_PATH];

// ---------------------------------------------------------------- the save file: words and numbers, so a later version can still read it
struct Field {
    const char* name;
    int* v;
    int n;
};
template <class F> static void fields(F f) {
    Cfg& c = P.cfg;
    f("volume", &c.volume, 1), f("music", &c.music, 1), f("sens", &c.sens, 1), f("fov", &c.fov, 1), f("fullscreen", &c.fullscreen, 1), f("vsync", &c.vsync, 1);
    f("lines", &c.lines, 1), f("shake", &c.shake, 1), f("numbers", &c.numbers, 1), f("coins", &P.m.coins, 1), f("kills", &P.m.kills, 1), f("nights", &P.m.nights, 1);
    f("perk", P.m.perk, (int)K_COUNT), f("met", P.m.seen, (int)E_COUNT), f("wave", P.m.wave, STAGES);
}
template <class F> static void flags(F f) {
    f("chore", P.m.chore, (int)H_COUNT), f("dawn", P.m.dawn, STAGES), f("person", P.m.person, CHARS), f("place", P.m.place, STAGES);
}
static void savePath(char* p) { snprintf(p, MAX_PATH + 32, "%szonkers.sav", g_dir); }
static void save() {
    char p[MAX_PATH + 32], q[MAX_PATH + 40];
    savePath(p);
    snprintf(q, sizeof q, "%s.new", p);
    FILE* f = fopen(q, "w");
    if (!f) {
        LOG("could not save %s", p);
        return;
    }
    fields([&](const char* n, int* v, int k) {
        for (int i = 0; i < k; i++) fprintf(f, "%s %d %d\n", n, i, v[i]);
    });
    flags([&](const char* n, bool* v, int k) {
        for (int i = 0; i < k; i++) fprintf(f, "%s %d %d\n", n, i, (int)v[i]);
    });
    for (int i = 0; i < STAGES; i++) fprintf(f, "best %d %d\n", i, (int)P.m.best[i]);
    bool ok = !ferror(f);
    if (fclose(f)) ok = false;
    if (ok)
        MoveFileExA(q, p, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    else
        remove(q);
}
static void load() {
    char p[MAX_PATH + 32], w[64];
    savePath(p);
    FILE* f = fopen(p, "r");
    if (!f) return;
    int i, x;
    while (fscanf(f, "%63s %d %d", w, &i, &x) == 3) {
        fields([&](const char* n, int* v, int k) {
            if (!strcmp(n, w) && i >= 0 && i < k) v[i] = x;
        });
        flags([&](const char* n, bool* v, int k) {
            if (!strcmp(n, w) && i >= 0 && i < k) v[i] = x != 0;
        });
        if (!strcmp(w, "seen") && i >= 0 && i < 17) P.m.seen[i < 13 ? i : BOSS0 + i - 13] = x; // from before the second batch moved in
        if (!strcmp(w, "best") && i >= 0 && i < STAGES) P.m.best[i] = (float)x;
    }
    fclose(f);
    Cfg& c = P.cfg;
    auto in = [](int& v, int a, int b) { v = tmin(b, tmax(a, v)); };
    in(c.volume, 0, 100), in(c.music, 0, 100), in(c.sens, 5, 200), in(c.fov, 70, 120), in(c.lines, 540, 1080), in(c.shake, 0, 100);
    in(P.m.coins, 0, 1 << 30);
    for (int k = 0; k < K_COUNT; k++) in(P.m.perk[k], 0, PERKS[k].max);
    P.m.person[0] = P.m.place[0] = true;
}

// ---------------------------------------------------------------- keys and mouse
static bool g_key[256], g_hit[256], g_mb[2], g_mbHit[2], g_focus = true, g_captured, g_quit, g_resized, g_moved, g_mid;
static float g_mx, g_my;
static int g_wheel;
static POINT g_cursor;
static void clearInput() {
    memset(g_key, 0, sizeof g_key);
    g_mb[0] = g_mb[1] = g_mid = false;
    g_mx = g_my = 0;
}
static void capture(bool on) {
    if (on && GetForegroundWindow() != g_wnd) on = false;
    RECT r;
    GetClientRect(g_wnd, &r);
    POINT c = { (r.left + r.right) / 2, (r.top + r.bottom) / 2 };
    ClientToScreen(g_wnd, &c);
    RECT pin = { c.x, c.y, c.x + 1, c.y + 1 };
    if (on != g_captured) {
        g_captured = on;
        g_mx = g_my = 0;
        if (on) {
            while (ShowCursor(FALSE) >= 0) {}
        } else {
            ClipCursor(0);
            while (ShowCursor(TRUE) < 0) {}
        }
    }
    if (!on) return;
    ClipCursor(&pin);
    SetCursor(0);
}
static LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_resized = true; return 0;
    case WM_SETFOCUS: g_focus = true; return 0;
    case WM_KILLFOCUS:
        g_focus = false;
        clearInput();
        return 0;
    case WM_ACTIVATE:
        g_focus = LOWORD(wp) != WA_INACTIVE;
        if (!g_focus) clearInput();
        break;
    case WM_SETCURSOR:
        if (g_captured && LOWORD(lp) == HTCLIENT) {
            SetCursor(0);
            return TRUE;
        }
        break;
    case WM_ERASEBKGND: return 1;
    case WM_SYSCOMMAND:
        if ((wp & 0xfff0) == SC_KEYMENU || (wp & 0xfff0) == SC_SCREENSAVE) return 0;
        break;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN: {
        if (m == WM_SYSKEYDOWN && wp == VK_F4) {
            g_quit = true;
            return 0;
        }
        int k = (int)wp & 255;
        if (!(lp & (1 << 30))) g_hit[k] = true;
        g_key[k] = true;
        if (m == WM_SYSKEYDOWN && wp == VK_RETURN) {
            g_hit[VK_RETURN] = false;
            g_hit[VK_F11] = true;
        }
        return 0;
    }
    case WM_KEYUP:
    case WM_SYSKEYUP: g_key[wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: g_mb[0] = g_mbHit[0] = true; return 0;
    case WM_LBUTTONUP: g_mb[0] = false; return 0;
    case WM_RBUTTONDOWN: g_mb[1] = g_mbHit[1] = true; return 0;
    case WM_RBUTTONUP: g_mb[1] = false; return 0;
    case WM_MBUTTONDOWN: g_mid = true; return 0;
    case WM_MBUTTONUP: g_mid = false; return 0;
    case WM_MOUSEWHEEL: g_wheel += GET_WHEEL_DELTA_WPARAM(wp); return 0;
    case WM_MOUSEMOVE: {
        POINT c = { (short)LOWORD(lp), (short)HIWORD(lp) };
        if (c.x != g_cursor.x || c.y != g_cursor.y) g_moved = true;
        g_cursor = c;
        return 0;
    }
    case WM_INPUT: {
        RAWINPUT r;
        UINT n = sizeof r;
        if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE && g_captured && g_focus) {
            if (r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) {
                static int lx = -1, ly;
                float sx = GetSystemMetrics(SM_CXSCREEN) / 65535.0f, sy = GetSystemMetrics(SM_CYSCREEN) / 65535.0f;
                if (lx >= 0) {
                    g_mx += (r.data.mouse.lLastX - lx) * sx;
                    g_my += (r.data.mouse.lLastY - ly) * sy;
                }
                lx = r.data.mouse.lLastX;
                ly = r.data.mouse.lLastY;
            } else {
                g_mx += r.data.mouse.lLastX;
                g_my += r.data.mouse.lLastY;
            }
        }
        break;
    }
    }
    return DefWindowProcA(w, m, wp, lp);
}
static void setFullscreen(bool on) {
    static RECT old = { 80, 80, 80 + 1296, 80 + 759 };
    static bool cur = false;
    if (on == cur) return;
    if (on) GetWindowRect(g_wnd, &old);
    cur = on;
    if (on) {
        MONITORINFO mi = { sizeof mi };
        GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST), &mi);
        RECT r = mi.rcMonitor;
        SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowPos(g_wnd, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_FRAMECHANGED);
    } else {
        SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
        SetWindowPos(g_wnd, HWND_NOTOPMOST, old.left, old.top, old.right - old.left, old.bottom - old.top, SWP_FRAMECHANGED);
    }
}

static void hear(float dt) { // what this frame sounded like
    Game& g = P.g;
    vec3 right = P.f.view.r;
    static const float LOUD[S_COUNT] = { .5f, .5f, .6f, .6f, .8f, .7f, .6f, 1, .5f, .6f, .8f, .7f, .35f, .5f, .6f, .5f, .6f, .8f, .8f, .7f, .5f, .8f, .8f, .5f, .7f, .8f, .5f, 1, .7f, .9f, .9f, .6f, .6f, .8f, 1, .7f, .8f, .9f, .5f, .7f, .5f, .8f, .6f, .8f, .35f, .7f, .85f, 1, .55f, .5f, .6f, .6f, .35f, .4f, .5f, .7f, .7f, .55f, .8f, .5f, .8f, .8f, .6f, .6f, .6f };
    for (const Cue& c : g.cues) {
        if (c.here)
            A.ui(c.snd, c.gain * LOUD[c.snd] * .7f, c.rate);
        else
            A.at(c.snd, delta(c.p, P.f.view.cam), right, c.gain * LOUD[c.snd], c.rate);
    }
    g.cues.clear();
    for (int i = 0; i < P.nSounds; i++) A.ui(P.sounds[i], .5f * LOUD[P.sounds[i]]);
    static float ringT = 0;
    ringT -= dt;
    if (P.page == PG_PLAY && g.mode == MD_PLAY && ringT <= 0) {
        ringT = 3;
        for (const Spot& s : g.spots)
            if (s.kind == SP_PHONE && !s.state && len(delta(s.p, g.me.pos)) < 40) A.at(S_RING, delta(s.p, P.f.view.cam), right, .30f, .8f);
        for (const Mob& e : g.mobs)
            if (e.kind == E_VAN && !e.dead && e.st == 0) A.at(S_JINGLE, delta(e.p, P.f.view.cam), right, .7f);
    }
    bool night = P.page == PG_PLAY;
    A.volume = P.cfg.volume / 100.0f;
    A.musicVol = P.cfg.music / 100.0f;
    A.speed = night ? P.s.fovK : 0;
    A.rain = night ? g.rain : 0;
    A.night = night ? P.f.air.night : .6f;
    A.band.boss = night && !g.bosses.empty();
    A.band.want = !night ? .22f : clampf(.18f + g.mobs.size() / 170.0f + g.now / NIGHT * .35f, 0, 1);
    if (night && g.hand.frenzy > 0 && g.mode == MD_PLAY) A.band.want = 1;
    A.band.muffle = night && g.mode == MD_PLAY ? 0 : P.page == PG_TITLE ? .15f : .75f;
    if (g.mode == MD_DEAD) A.band.muffle = 1;
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    if (strstr(cmd, "--shots") || strstr(cmd, "--bots") || strstr(cmd, "--sound")) {
        g_testing = true;
        return runTests(cmd);
    }
    GetModuleFileNameA(0, g_dir, MAX_PATH);
    char* sl = strrchr(g_dir, '\\');
    if (sl) sl[1] = 0;
    char lp[MAX_PATH + 32];
    snprintf(lp, sizeof lp, "%szonkers.log", g_dir);
    g_log = fopen(lp, "w");
    typedef BOOL(WINAPI * DpiFn)(HANDLE);
    DpiFn dpi = (DpiFn)(void*)GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDpiAwarenessContext");
    if (dpi) dpi((HANDLE)-4);
    timeBeginPeriod(1);
    P.init((u32)GetTickCount() | 1);
    load();
    WNDCLASSEXA wc = { sizeof wc };
    wc.lpfnWndProc = wndProc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursor(0, IDC_ARROW);
    wc.hIcon = LoadIcon(0, IDI_APPLICATION);
    wc.lpszClassName = "zonkers";
    RegisterClassExA(&wc);
    RECT r = { 0, 0, 1280, 720 };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowExA(0, "zonkers", "ZONKERS", WS_OVERLAPPEDWINDOW, 80, 60, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
    if (!g_wnd) fatal("Could not create a window");
    RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd };
    RegisterRawInputDevices(&rd, 1, sizeof rd);
    ShowWindow(g_wnd, SW_SHOW);
    SetForegroundWindow(g_wnd);
    SetFocus(g_wnd);
    if (P.cfg.fullscreen) setFullscreen(true);
    R.init(g_wnd, hi, strstr(cmd, "--validate") != 0, P.cfg.vsync != 0, P.cfg.lines);
    A.init();
    LARGE_INTEGER fq, t0, t1;
    QueryPerformanceFrequency(&fq);
    QueryPerformanceCounter(&t0);
    bool stats = false;
    float fps = 60;
    while (!g_quit && !P.wantQuit) {
        memset(g_hit, 0, sizeof g_hit);
        g_mbHit[0] = g_mbHit[1] = g_moved = false;
        g_mx = g_my = 0;
        MSG m;
        while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) {
            if (m.message == WM_QUIT) g_quit = true;
            TranslateMessage(&m);
            DispatchMessageA(&m);
        }
        if (g_focus && GetForegroundWindow() != g_wnd) {
            g_focus = false;
            clearInput();
        }
        if (g_resized) {
            g_resized = false;
            R.dirty = true;
        }
        QueryPerformanceCounter(&t1);
        float el = (float)((double)(t1.QuadPart - t0.QuadPart) / fq.QuadPart), dt = clampf(el, .0001f, .05f);
        t0 = t1;
        fps = lerpf(fps, 1 / tmax(el, 1e-4f), .05f);
        if (g_hit[VK_F11]) {
            P.cfg.fullscreen ^= 1;
            P.freshCfg = P.wantSave = true;
        }
        if (g_hit[VK_F3]) stats = !stats;
        if (P.freshCfg) {
            P.freshCfg = false;
            setFullscreen(P.cfg.fullscreen != 0);
            R.vsync = P.cfg.vsync != 0;
            if (R.targetLines != P.cfg.lines) R.targetLines = P.cfg.lines, R.dirty = true;
        }
        bool playing = P.page == PG_PLAY && P.g.mode == MD_PLAY;
        if (g_hit[VK_ESCAPE] || (playing && !g_focus)) P.escape();
        playing = P.page == PG_PLAY && P.g.mode == MD_PLAY;
        capture(playing && g_focus);
        Input in = {};
        if (playing) {
            float k = .00004f * P.cfg.sens * lerpf(1, ARMS[P.g.hand.at].zoom, P.g.hand.zoom);
            P.mouseYaw = wrapAngle(P.mouseYaw + g_mx * k);
            P.mousePitch = clampf(P.mousePitch - g_my * k, -1.54f, 1.54f);
            in.mx = (float)(g_key['D'] - g_key['A']);
            in.my = (float)(g_key['W'] - g_key['S']);
            in.jump = g_hit[VK_SPACE];
            in.dash = g_hit[VK_SHIFT];
            in.slide = g_key[VK_CONTROL] || g_key['C'];
            in.hook = g_mb[1] || g_key['Q'];
            in.use = g_hit['E'];
            in.fire = g_mb[0];
            in.trigger = g_mbHit[0];
            in.load = g_hit['R'];
            in.aim = g_key['F'] || g_mid;
            for (int i = 0; i < AR_COUNT; i++)
                if (g_hit['1' + i]) in.pick = i + 1;
            if (abs(g_wheel) >= WHEEL_DELTA) in.wheel = g_wheel > 0 ? -1 : 1, g_wheel = 0;
        } else
            g_wheel = 0;
        in.yaw = P.mouseYaw;
        in.pitch = P.mousePitch;
        int us = R.uiScale();
        float uw = (float)R.W / us, uh = (float)R.H / us;
        Ui& u = P.u;
        if (!playing) {
            u.mx = g_cursor.x / (float)(R.scale * us);
            u.my = g_cursor.y / (float)(R.scale * us);
            u.click = g_mbHit[0];
            u.rclick = g_mbHit[1];
            u.moved = g_moved;
            u.enter = g_hit[VK_RETURN] || (g_hit[VK_SPACE] && P.page != PG_PLAY);
            u.dx = g_hit[VK_RIGHT] - g_hit[VK_LEFT];
            u.dy = g_hit[VK_DOWN] - g_hit[VK_UP];
        }
        P.keyN = -1;
        for (int i = 0; i < 4; i++)
            if (g_hit['1' + i]) P.keyN = i;
        P.keyR = g_hit['R'];
        P.keyF = g_hit['F'];
        P.frame(dt, in, R.W, R.H, uw, uh);
        if (P.landDirty) {
            P.landDirty = false;
            P.g.land.pack(P.packed);
            R.setLand(P.packed.data());
            QueryPerformanceCounter(&t0);
        }
        hear(dt);
        if (P.wantSave) P.wantSave = false, save();
        if (stats) u.textf(10, uh - 90, WHITE, 1, 0, 1, "%.0f fps  gpu %.1f ms  %u about", fps, R.gpuMs, (u32)P.g.mobs.size());
        if (g_hit[VK_F12]) {
            static int sn;
            snprintf(R.shotPath, sizeof R.shotPath, "%sscreenshot_%u_%d.png", g_dir, (u32)GetTickCount(), sn++);
        }
        R.draw(P.f);
        if (IsIconic(g_wnd)) Sleep(15);
    }
    if (P.page == PG_PLAY || P.page == PG_PAUSE) P.g.settle(); // what is in your pockets is still yours
    save();
    capture(false);
    A.shutdown();
    R.shutdown();
    DestroyWindow(g_wnd);
    timeEndPeriod(1);
    LOG("clean exit");
    return 0;
}

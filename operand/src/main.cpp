// main.cpp - the window, the keys, the gamepad, the settings file and the loop.
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include "base.h"
static FILE* g_log = 0;
void logf_(const char* fmt, ...) {
    if (!g_log) return;
    char b[4096];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    fprintf(g_log, "%s\n", b);
    fflush(g_log);
}
static HWND g_wnd;
static bool g_testing;
void fatal(const char* fmt, ...) {
    char b[2048];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    LOG("FATAL: %s", b);
    if (!g_testing) MessageBoxA(g_wnd, b, "OPERAND", MB_ICONERROR);
    ExitProcess(3);
}
#include "menu.h"
#include "tests.h"

static Audio A;
static App P;
static Renderer R;
static char g_dir[MAX_PATH];

// ---------------------------------------------------------------- settings: words and numbers, so a later version can still read them
template <class F> static void fields(F f) {
    Cfg& c = P.cfg;
    f("volume", c.volume, 0, 100), f("music", c.music, 0, 100), f("sens", c.sens, 10, 300), f("padsens", c.padSens, 20, 250), f("fov", c.fov, 45, 80), f("invert", c.invert, 0, 1);
    f("fullscreen", c.fullscreen, 0, 1), f("vsync", c.vsync, 0, 1), f("hints", c.hints, 0, 1), f("edge", c.edge, 0, 1);
    f("world", c.theme, 0, NTHEME - 1);
    for (int i = 0; i < PLAYERS; i++) {
        char n[16];
        snprintf(n, sizeof n, "seat%d", i), f(n, c.kind[i], -1, SL_BOT);
        snprintf(n, sizeof n, "team%d", i), f(n, c.team[i], 0, PLAYERS - 1);
        snprintf(n, sizeof n, "skill%d", i), f(n, c.skill[i], 0, SKILLS - 1);
        snprintf(n, sizeof n, "apm%d", i), f(n, c.apm[i], APM_MIN, APM_MAX);
        snprintf(n, sizeof n, "wit%d", i), f(n, c.wit[i], 0, 100);
        snprintf(n, sizeof n, "craft%d", i), f(n, c.craft[i], 0, 100);
    }
    f("labform", c.form, 0, 3), f("labworld", c.labTheme, 0, NTHEME - 1);
}
static void save() {
    char p[MAX_PATH + 32], q[MAX_PATH + 40];
    snprintf(p, sizeof p, "%soperand.cfg", g_dir);
    snprintf(q, sizeof q, "%s.new", p);
    FILE* f = fopen(q, "w");
    if (!f) return;
    fields([&](const char* n, int& v, int, int) { fprintf(f, "%s %d\n", n, v); });
    fprintf(f, "name %s\nip %s\n", P.cfg.name, P.cfg.ip);
    bool ok = !ferror(f);
    if (fclose(f)) ok = false;
    if (ok) MoveFileExA(q, p, MOVEFILE_REPLACE_EXISTING);
    else remove(q);
}
static void load() {
    char p[MAX_PATH + 32], l[200];
    snprintf(p, sizeof p, "%soperand.cfg", g_dir);
    FILE* f = fopen(p, "r");
    if (!f) return;
    while (fgets(l, sizeof l, f)) {
        l[strcspn(l, "\r\n")] = 0;
        char* v = strchr(l, ' ');
        if (!v) continue;
        *v++ = 0;
        fields([&](const char* n, int& x, int lo, int hi) {
            if (!strcmp(n, l)) x = tmin(hi, tmax(lo, atoi(v)));
        });
        if (!strcmp(l, "name") && *v) snprintf(P.cfg.name, sizeof P.cfg.name, "%s", v);
        if (!strcmp(l, "ip")) snprintf(P.cfg.ip, sizeof P.cfg.ip, "%s", v);
    }
    fclose(f);
}

// ---------------------------------------------------------------- keys, mouse, gamepad
static Keys K;
static bool g_focus = true, g_captured, g_clipped, g_quit, g_resized;
static void clearInput() {
    memset(K.down, 0, sizeof K.down);
    memset(K.mb, 0, sizeof K.mb);
    K.mx = K.my = 0, K.nev = 0;
}
static void capture(bool hide, bool keep) { // hide: the mouse turns the view. keep: it is shown, but may not leave the window
    if (GetForegroundWindow() != g_wnd) hide = keep = false;
    RECT r;
    GetClientRect(g_wnd, &r);
    POINT a = { 0, 0 };
    ClientToScreen(g_wnd, &a);
    const int cx = a.x + r.right / 2, cy = a.y + r.bottom / 2;
    if (hide != g_captured) {
        g_captured = hide;
        K.mx = K.my = 0;
        if (hide) {
            while (ShowCursor(FALSE) >= 0) {}
        } else {
            ClipCursor(0);
            SetCursorPos(cx, cy);
            K.cx = r.right * .5f, K.cy = r.bottom * .5f;
            while (ShowCursor(TRUE) < 0) {}
        }
    }
    RECT pin = { cx, cy, cx + 1, cy + 1 }, all = { a.x, a.y, a.x + r.right, a.y + r.bottom };
    if (hide) ClipCursor(&pin), SetCursor(0);
    else if (keep) ClipCursor(&all);
    else if (g_clipped) ClipCursor(0);
    g_clipped = keep;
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
    case WM_SYSCHAR: return 0; // or Alt+Q beeps
    case WM_CHAR: {
        size_t n = strlen(K.typed);
        if (n + 1 < sizeof K.typed && wp < 256) K.typed[n] = (char)wp, K.typed[n + 1] = 0;
        return 0;
    }
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN: {
        if (m == WM_SYSKEYDOWN && wp == VK_F4) {
            g_quit = true;
            return 0;
        }
        int k = (int)wp & 255;
        if (!(lp & (1 << 30))) K.keyDown(k);
        K.down[k] = true;
        if (m == WM_SYSKEYDOWN && wp == VK_RETURN) K.hit[VK_RETURN] = false, K.hit[VK_F11] = true;
        return 0;
    }
    case WM_KEYUP:
    case WM_SYSKEYUP: K.keyUp((int)wp & 255); return 0;
    case WM_LBUTTONDOWN: K.btnDown(0); return 0;
    case WM_LBUTTONUP: K.btnUp(0); return 0;
    case WM_RBUTTONDOWN: K.btnDown(1); return 0;
    case WM_RBUTTONUP: K.btnUp(1); return 0;
    case WM_MBUTTONDOWN: K.btnDown(2); return 0;
    case WM_MBUTTONUP: K.btnUp(2); return 0;
    case WM_MOUSEWHEEL: K.wheel += GET_WHEEL_DELTA_WPARAM(wp); return 0;
    case WM_MOUSEMOVE: {
        const float x = (float)(short)LOWORD(lp), y = (float)(short)HIWORD(lp);
        if (x != K.cx || y != K.cy) K.moved = true;
        if (!g_captured) K.cx = x, K.cy = y;
        return 0;
    }
    case WM_INPUT: {
        RAWINPUT r;
        UINT n = sizeof r;
        if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE && g_focus) {
            if (r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) {
                static int lx = -1, ly;
                float sx = GetSystemMetrics(SM_CXSCREEN) / 65535.0f, sy = GetSystemMetrics(SM_CYSCREEN) / 65535.0f;
                if (lx >= 0) K.mx += (r.data.mouse.lLastX - lx) * sx, K.my += (r.data.mouse.lLastY - ly) * sy;
                lx = r.data.mouse.lLastX, ly = r.data.mouse.lLastY;
            } else
                K.mx += r.data.mouse.lLastX, K.my += r.data.mouse.lLastY;
        }
        break;
    }
    }
    return DefWindowProcA(w, m, wp, lp);
}
struct XPad { // XINPUT_STATE
    DWORD n;
    WORD b;
    BYTE lt, rt;
    SHORT lx, ly, rx, ry;
};
static void readPad() {
    typedef DWORD(WINAPI * Fn)(DWORD, XPad*);
    static Fn get = 0;
    static bool tried = false;
    static int at = 0, wait = 0;
    if (!tried) {
        tried = true;
        for (const char* n : { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll" })
            if (HMODULE h = LoadLibraryA(n))
                if ((get = (Fn)(void*)GetProcAddress(h, "XInputGetState"))) break;
    }
    Pad& p = K.pad;
    const u32 was = p.down;
    if (!p.on && wait-- > 0) return; // asking for one that is not there is slow
    XPad s = {};
    bool ok = false;
    if (get)
        for (int i = 0; i < 4 && !ok; i++)
            if (get((at + i) & 3, &s) == 0) at = (at + i) & 3, ok = true;
    p = Pad();
    wait = 90;
    if (!ok) return;
    p.on = true;
    if (!g_focus) return;
    auto st = [](SHORT a, SHORT b, float& x, float& y) {
        float q = sqrtf((float)a * a + (float)b * b) / 32767, k = q < .2f ? 0 : tmin(1.0f, (q - .2f) / .75f) / tmax(q, .01f);
        x = a / 32767.0f * k, y = b / 32767.0f * k;
    };
    st(s.lx, s.ly, p.lx, p.ly), st(s.rx, s.ry, p.rx, p.ry);
    p.lt = tmax(0.0f, s.lt / 255.0f - .1f) / .9f, p.rt = tmax(0.0f, s.rt / 255.0f - .1f) / .9f;
    p.down = s.b, p.hit = p.down & ~was;
}
static void setFullscreen(bool on) {
    static RECT old = { 80, 60, 80 + 1296, 60 + 759 };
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
static void hear() {
    const bool quiet = P.attract;
    for (const Cue& c : P.cues) {
        if (c.here) {
            A.ui(c.id, c.gain, c.rate);
            continue;
        }
        int k = P.seats > 1 && len(c.p - P.f.view[1].cam) < len(c.p - P.f.view[0].cam);
        A.at(c.id, c.p - P.f.view[k].cam, P.f.view[k].r, c.gain * (quiet ? .25f : 1), c.rate);
    }
    A.volume = P.cfg.volume / 100.0f, A.musicVol = P.cfg.music / 100.0f * .8f;
    A.wind = P.page == PG_PLAY && P.m ? .3f + P.seat[0].high * .02f : .25f;
    A.band.want = quiet ? .05f : P.m && P.page == PG_PLAY ? clampf(P.war * 1.2f, 0, 1) : .1f;
    A.band.muffle = P.paused ? .8f : 0;
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    _set_FMA3_enable(0); // the same sines on every processor, or an online match drifts apart
    if (strstr(cmd, "--") && !strstr(cmd, "--validate")) {
        g_testing = true;
        char l[256];
        snprintf(l, sizeof l, "obj\\test_%s.log", cmd);
        for (char* p = l + 9; *p; p++)
            if (*p == ' ' || *p == '"') *p = '_';
        g_log = fopen(l, "w");
        return runTests(cmd);
    }
    GetModuleFileNameA(0, g_dir, MAX_PATH);
    char* sl = strrchr(g_dir, '\\');
    if (sl) sl[1] = 0;
    char lp[MAX_PATH + 32];
    snprintf(lp, sizeof lp, "%soperand.log", g_dir);
    g_log = fopen(lp, "w");
    typedef BOOL(WINAPI * DpiFn)(HANDLE);
    DpiFn dpi = (DpiFn)(void*)GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDpiAwarenessContext");
    if (dpi) dpi((HANDLE)-4);
    timeBeginPeriod(1);
    load();
    WNDCLASSEXA wc = { sizeof wc };
    wc.lpfnWndProc = wndProc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursor(0, IDC_ARROW);
    wc.hIcon = LoadIcon(0, IDI_APPLICATION);
    wc.lpszClassName = "operand";
    RegisterClassExA(&wc);
    RECT r = { 0, 0, 1280, 720 };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowExA(0, "operand", "OPERAND", WS_OVERLAPPEDWINDOW, 80, 60, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
    if (!g_wnd) fatal("Could not create a window");
    RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd };
    RegisterRawInputDevices(&rd, 1, sizeof rd);
    ShowWindow(g_wnd, SW_SHOW);
    SetForegroundWindow(g_wnd);
    SetFocus(g_wnd);
    if (P.cfg.fullscreen) setFullscreen(true);
    R.init(g_wnd, hi, strstr(cmd, "--validate") != 0, P.cfg.vsync != 0);
    A.init();
    P.init(&R, (u32)GetTickCount() | 1);
    P.recall();
    P.title();
    LARGE_INTEGER fq, t0, t1;
    QueryPerformanceFrequency(&fq);
    QueryPerformanceCounter(&t0);
    while (!g_quit && !P.quit) {
        K.next();
        MSG m;
        while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) {
            if (m.message == WM_QUIT) g_quit = true;
            TranslateMessage(&m);
            DispatchMessageA(&m);
        }
        if (g_focus && GetForegroundWindow() != g_wnd) g_focus = false, clearInput();
        if (g_resized) g_resized = false, R.dirty = true;
        readPad();
        QueryPerformanceCounter(&t1);
        const float el = (float)((double)(t1.QuadPart - t0.QuadPart) / fq.QuadPart);
        t0 = t1;
        if (K.hit[VK_F11]) P.cfg.fullscreen ^= 1, P.cfgDirty = P.save = true;
        if (P.cfgDirty) P.cfgDirty = false, setFullscreen(P.cfg.fullscreen != 0), R.vsync = P.cfg.vsync != 0;
        capture(P.captured() && g_focus, P.confined() && g_focus);
        P.frame(clampf(el, .0001f, P.online ? .25f : .06f), K, R.W, R.H);
        hear();
        if (P.save) P.save = false, save();
        if (K.hit[VK_F12]) {
            static int sn;
            snprintf(R.shotPath, sizeof R.shotPath, "%sscreenshot_%u_%d.png", g_dir, (u32)GetTickCount(), sn++);
        }
        R.draw(P.f);
        if (IsIconic(g_wnd)) Sleep(15);
    }
    save();
    capture(false, false);
    P.end();
    A.shutdown();
    R.shutdown();
    DestroyWindow(g_wnd);
    timeEndPeriod(1);
    LOG("clean exit");
    return 0;
}

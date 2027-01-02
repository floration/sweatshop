// main.cpp - LAST ASCENT. The window, the keys, the settings file and the loop.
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
    if (!g_testing) MessageBoxA(g_wnd, b, "LAST ASCENT", MB_ICONERROR);
    ExitProcess(3);
}
#include "tests.h"
#include "audio.h"

static Audio A;
static App P;
static Renderer R;
static World W;
static models::Builder B;
static char g_dir[MAX_PATH];

template <class F> static void fields(F f) {
    Cfg& c = P.cfg;
    f("volume", c.volume, 0, 100), f("music", c.music, 0, 100), f("sens", c.sens, 10, 300), f("fov", c.fov, 65, 115), f("invert", c.invert, 0, 1), f("fullscreen", c.fullscreen, 0, 1), f("vsync", c.vsync, 0, 1);
    f("army", c.army, ARMY_LO, ARMY_HI), f("crew", c.crew, 0, CREWS - 1), f("marks", c.credits, 0, 9999999), f("upgrades", c.ups, 0, (1 << UPS) - 1); // "marks" is what credits were called at first
    f("xp", c.xp, 0, 99999999), f("parts", c.parts, 0, (1 << (PARTS + AMMOS - 1)) - 1), f("piercing", c.ammo, 0, AMMOS - 1), f("sight", c.sight, 0, 1), f("barrel", c.barrel, 0, PARTS), f("streak", c.best, 0, 999999), f("minutes", c.minutes, 0, 99999999), f("lessons", c.taught, 0, 5);
    f("aimsens", c.aimSens, 10, 300), f("holdaim", c.holdAim, 0, 1), f("holdrun", c.holdRun, 0, 1), f("holdcrouch", c.holdCrouch, 0, 1), f("fps", c.fps, 0, 1);
    char n[16];
    for (int i = 0; i < KB_COUNT; i++) snprintf(n, sizeof n, "key%d", i), f(n, c.key[i], 4, 254);
    for (int i = 0; i < 8; i++) snprintf(n, sizeof n, "total%d", i), f(n, c.all[i], 0, 99999999);
    for (int i = 0; i < 3; i++) snprintf(n, sizeof n, "order%d", i), f(n, c.todo[i], 0, 999999);
    const int SKIN = (1 << 27) - 1, MANY = 99999999;
    auto row = [&](const char* name, int* v, int count, int lo, int hi) {
        for (int i = 0; i < count; i++) snprintf(n, sizeof n, "%s%d", name, i), f(n, v[i], lo, hi);
    };
    row("with", &c.with[0][0], JOBS * 3, 0, KINDS - 1), row("belt", &c.gad[0][0], JOBS * 2, -1, GADGETS - 1), f("job", c.job, 0, JOBS - 1);
    for (int i = 0; i < KITS; i++) snprintf(n, sizeof n, "arms%d", i), f(n, c.arms[i], 0, 7775), snprintf(n, sizeof n, "looks%d", i), f(n, c.looks[i], 0, SKIN);
    f("gadget0", c.gad0, 0, GADGETS - 1), f("gadget1", c.gad1, 0, GADGETS - 1), f("support0", c.call0, 0, CALLS - 1), f("support1", c.call1, 0, CALLS - 1),f("secondjob", c.second, 0, JOBS - 1), f("prestige", c.prestige, 0, 10), f("goldleft", c.goldLeft, 0, 99), f("gore", c.gore, 0, 1), f("work", c.work, 0, WORKS - 1), f("started", c.started, 0, 1);
    row("jobarmy", c.jobArmy, JOBS, 0, 7), row("craftarmy", c.craftArmy, MACHINES, 0, 7), row("joblook", c.jobLook, JOBS, 0, SKIN), row("craftlook", c.craftLook, CREWS * MACHINES, 0, SKIN);
    row("vparts", c.vparts, MACHINES, 0, MANY), row("perk", c.perk, PICKS, 0, 10), row("count", c.counts, COUNTS, 0, MANY), row("mate", c.mates, MATES, 0, JOBS - 1);
    f("finals", c.finals, 0, MANY), f("finalon", c.finalOn, 0, MANY), row("wreck", c.wrecks, 9, 0, MANY), f("tagcount", c.tagCount, 0, MANY), row("tagn", c.tagN, 24, 0, MANY), row("tagt", c.tagT, 24, 0, MANY);
    f("warmap", c.warMap, 0, MAPS - 1), row("hold", c.warHold, MAPS, 0, 0x7fffffff), f("warno", c.warNo, 1, MANY), f("warclock", c.warClock, 0, MANY), f("warsteps", c.warScore, 0, MANY), f("warbattles", c.warBattles, 0, MANY), f("warminutes", c.warMinutes, 0, MANY), f("warkills", c.warKills, 0, MANY), f("wardeaths", c.warDeaths, 0, MANY), f("warfell", c.warFell, 0, 15);
    row("warlog", c.warLog, 48, 0, 0x7fffffff), f("warlogn", c.warLogN, 0, 12), f("score", c.score, 0, MANY), f("scoren", c.scoreN, 0, 50);
    // how the guns feel, in thousandths. "feel." was before STANDARD existed: a new name, so everyone begins with it once
    for (int i = 0; i < FEELS; i++) {
        int v = (int)floorf(c.feel[i] * 1000 + .5f);
        const int was = v;
        snprintf(n, sizeof n, "feel2.%s", KNOB[i].key), f(n, v, (int)(KNOB[i].lo * 1000 + .5f), (int)(KNOB[i].hi * 1000 + .5f));
        if (v != was) c.feel[i] = v / 1000.0f;
    }
}
static void save() {
    char p[MAX_PATH + 32], q[MAX_PATH + 40];
    snprintf(p, sizeof p, "%slastascent.cfg", g_dir), snprintf(q, sizeof q, "%s.new", p);
    FILE* f = fopen(q, "w");
    if (!f) return;
    fields([&](const char* n, int& v, int, int) { fprintf(f, "%s %d\n", n, v); });
    bool ok = !ferror(f);
    if (fclose(f)) ok = false;
    if (ok) MoveFileExA(q, p, MOVEFILE_REPLACE_EXISTING);
    else remove(q);
}
static void load() {
    char p[MAX_PATH + 32], l[200];
    snprintf(p, sizeof p, "%slastascent.cfg", g_dir);
    FILE* f = fopen(p, "r");
    if (!f) return;
    while (fgets(l, sizeof l, f)) {
        char* v = strchr(l, ' ');
        if (!v) continue;
        *v++ = 0;
        static const int OLD[5] = { 100, 500, 1000, 2000, 3000 }; // the war used to come in five sizes
        if (!strcmp(l, "warsize")) P.cfg.army = OLD[tmin(4, tmax(0, atoi(v)))];
        fields([&](const char* n, int& x, int lo, int hi) {
            if (!strcmp(n, l)) x = tmin(hi, tmax(lo, atoi(v)));
        });
    }
    fclose(f);
}

static Keys K;
static bool g_focus = true, g_captured, g_quit, g_resized;
static void clearInput() {
    memset(K.down, 0, sizeof K.down), memset(K.mb, 0, sizeof K.mb);
    K.mx = K.my = 0;
}
static void capture(bool hide) { // checked every frame: Windows drops the lock whenever another window pops up
    if (GetForegroundWindow() != g_wnd) hide = false;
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
            if (GetForegroundWindow() == g_wnd) SetCursorPos(cx, cy), K.cx = r.right * .5f, K.cy = r.bottom * .5f;
            while (ShowCursor(TRUE) < 0) {}
        }
    }
    if (hide) {
        RECT pin = { cx, cy, cx + 1, cy + 1 };
        ClipCursor(&pin), SetCursor(0);
    }
}
static LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    auto btn = [&](int i, bool d) {
        if (d) K.mbHit[i] = true, SetCapture(w);
        K.mb[i] = d;
        if (!K.mb[0] && !K.mb[1]) ReleaseCapture();
        return (LRESULT)0;
    };
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO*)lp)->ptMinTrackSize = { 800, 500 }; return 0; // smaller and nothing can be read
    case WM_SIZE: g_resized = true; return 0;
    case WM_SETFOCUS: g_focus = true; return 0;
    case WM_KILLFOCUS: g_focus = false, clearInput(); return 0;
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
    case WM_SYSCHAR: return 0;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN: {
        if (m == WM_SYSKEYDOWN && wp == VK_F4) {
            g_quit = true;
            return 0;
        }
        int k = (int)wp & 255;
        if (m == WM_SYSKEYDOWN && k == VK_RETURN) k = VK_F11;
        if (!(lp & (1 << 30))) K.hit[k] = true;
        K.down[k] = true;
        return 0;
    }
    case WM_KEYUP:
    case WM_SYSKEYUP: K.down[wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: return btn(0, true);
    case WM_LBUTTONUP: return btn(0, false);
    case WM_RBUTTONDOWN: return btn(1, true);
    case WM_RBUTTONUP: return btn(1, false);
    case WM_MBUTTONDOWN: K.hit[VK_MBUTTON] = K.down[VK_MBUTTON] = true; return 0; // the other mouse buttons are keys like any other
    case WM_MBUTTONUP: K.down[VK_MBUTTON] = false; return 0;
    case WM_XBUTTONDOWN:
    case WM_XBUTTONUP: {
        const int b = HIWORD(wp) == XBUTTON1 ? VK_XBUTTON1 : VK_XBUTTON2;
        K.down[b] = m == WM_XBUTTONDOWN;
        if (m == WM_XBUTTONDOWN) K.hit[b] = true;
        return TRUE;
    }
    case WM_MOUSEWHEEL: K.wheel += GET_WHEEL_DELTA_WPARAM(wp); return 0;
    case WM_MOUSEMOVE:
        if (!g_captured) K.cx = (float)(short)LOWORD(lp), K.cy = (float)(short)HIWORD(lp);
        return 0;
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
static void hear(float dt) {
    static float war = 0;
    const bool far_ = P.page == PG_TITLE || !P.playing;
    float near_ = 0;
    std::vector<Cue>& all = P.g.cue; // thousands are making noise: only the loudest few reach the ear
    auto loud = [](const Cue& c) { return c.here ? 1e9f : c.gain * 13 / (13 + len(c.p - P.g.ear)); };
    const size_t keep = 90;
    const size_t n = tmin(keep, all.size()); // always in order: the loud ones must not stand behind the others
    std::partial_sort(all.begin(), all.begin() + n, all.end(), [&](const Cue& a, const Cue& b) { return loud(a) > loud(b); });
    all.resize(n, Cue());
    A.listen(P.g.ear, P.f.view.r, P.f.view.u, P.f.view.f, dt, W);
    for (const Cue& c : all) {
        if (c.here) A.ui(c.id, c.gain, c.rate, c.wait);
        else {
            A.at(c.id, c.p, c.gain * (far_ ? .25f : 1), c.rate, c.v, &W);
            if ((c.id <= S_BIGBOOM || c.id >= S_KIT0) &&len(c.p - P.g.ear) < 110) near_ += .05f;
        }
    }
    P.g.cue.clear();
    war = clampf(war + near_ - dt * .12f, 0, 1.2f);
    A.volume = P.cfg.volume / 100.0f, A.musicVol = P.cfg.music / 100.0f * .8f, A.wind = .35f * P.g.sky.wind * (P.g.range ? .6f : 1) + .25f * (P.g.sky.what == FALL_DUST || P.g.sky.what == FALL_SNOW ? P.g.sky.fall : 0), A.rain = (P.g.sky.what == FALL_RAIN ? P.g.sky.fall : 0) * (P.paused ? .3f : 1);
    static float flashed = 0, roll = 0; // thunder comes a while after the lightning
    if (P.g.sky.flash > .5f && flashed <= .5f) roll = .6f + 2.4f * (float)(rand() & 255) / 255;
    flashed = P.g.sky.flash;
    if (roll > 0 && (roll -= dt) <= 0) A.ui(S_BIGBOOM, .34f, .42f), A.ui(S_BIGBOOM, .22f, .30f, .35f);
    A.band.want = far_ ? .05f : clampf(war, .1f, 1);
    A.band.muffle = P.paused ? .8f : 0;
}

#include "eartest.inl"
static int testSound() { // nothing is played: every sound is worked out and measured, then the music at peace and at war
    InitializeCriticalSection(&A.cs);
    const double t0 = clockMs();
    A.synth(), A.tune();
    int bad = testEars();
    LOG("sounds made in %.0f ms", clockMs() - t0);
    for (int i = 0; i < S_COUNT; i++)
        for (int k = 0; k < tmax(1, A.takes[i]); k++) {
            float pk = 0, sum = 0, late = 0, bands[4] = {}; // how much of it is below 150 Hz, up to 800, up to 4000 and above
            const std::vector<float>& s = A.snd[i][k];
            Filter f[3];
            for (size_t n = 0; n < s.size(); n++) {
                const float x = s[n];
                pk = tmax(pk, fabsf(x)), sum += x * x, late += n > 4410 ? x * x : 0;
                f[0].go(x, 150), f[1].go(x, 800), f[2].go(x, 4000);
                bands[0] += f[0].lo * f[0].lo, bands[1] += (f[1].lo - f[0].lo) * (f[1].lo - f[0].lo), bands[2] += (f[2].lo - f[1].lo) * (f[2].lo - f[1].lo), bands[3] += f[2].hi * f[2].hi;
            }
            if (s.empty() || !(pk > .5f && pk < 1.01f) || !(sum > 0)) LOG("SOUND %d is wrong: %d samples, peak %.3f", i, (int)s.size(), pk), bad++;
            if (!k) LOG("  %2d: %.2f s, loudness %.3f, after a tenth %.0f%%, low %.0f%% mid %.0f%% high %.0f%% hiss %.0f%%", i, s.size() / 44100.0f, sqrtf(sum / tmax((size_t)1, s.size())), 100 * late / sum, 100 * bands[0] / sum, 100 * bands[1] / sum, 100 * bands[2] / sum, 100 * bands[3] / sum);
        }
    { // a firefight, written to a file to look at and to listen to
        FILE* w = fopen("obj\\firefight.wav", "wb");
        const int SECS = 14, bytes = SECS * 44100 * 4;
        struct { char a[4]; int b; char c[8]; int d; short e, f; int g, h; short i, j; char k[4]; int l; } head = { { 'R', 'I', 'F', 'F' }, bytes + 36, { 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ' }, 16, 1, 2, 44100, 44100 * 4, 4, 16, { 'd', 'a', 't', 'a' }, bytes };
        if (w) fwrite(&head, sizeof head, 1, w);
        static short b[Audio::N * 2];
        A.ok = true, A.volume = .8f, A.musicVol = 0;
        static const int GUNS_[9] = { S_R0, S_R1, S_R2, S_SMG, S_DMR, S_LONG, S_HEAVY, S_SCATTER, S_PISTOL };
        float top = 0;
        int flat_ = 0;
        for (int k = 0; k < SECS * 100; k++) { // one and a half seconds of each gun, with the war around it for the second half
            const int g = k / 155, in = k % 155, every = g == 5 ? 90 : g == 7 ? 50 : g == 4 ? 24 : g == 8 ? 20 : 9;
            if (g < 9 && in < 100 && in % every == 0) A.ui(GUNS_[g], .95f), A.ui(S_TAIL, .4f);
            if (k > 700 && k % 7 == 0) A.at(S_R0 + k % 3, V((float)(k * 37 % 200) - 100, 0, (float)(k * 53 % 200) - 100), .8f, 1, V(0, 0, 0), 0);
            if (k % 400 == 250) A.at(S_BOOM, V(20, 0, 10), 1, 1, V(0, 0, 0), 0);
            A.mixInto(b);
            for (short x : b) top = tmax(top, fabsf(x / 31500.0f)), flat_ += abs(x) >= 31500;
            if (w) fwrite(b, sizeof b, 1, w);
        }
        if (w) fclose(w);
        LOG("firefight: peak %.2f, %d clipped", top, flat_);
        bad += flat_ > 0;
        A.voices.clear(), A.ok = false;
    }
    for (int war = 0; war < 2; war++) {
        A.band.want = (float)war, A.musicVol = .4f, A.volume = .8f;
        float pk = 0, sum = 0;
        int n = 0, flat_ = 0;
        static short b[Audio::N * 2];
        for (int k = 0; k < 4000; k++) {
            A.mixInto(b);
            if (k < 1500) continue;
            for (short x : b) pk = tmax(pk, fabsf(x / 32000.0f)), sum += x / 32000.0f * (x / 32000.0f), n++, flat_ += abs(x) >= 32000;
        }
        LOG("music %s: peak %.2f, loudness %.3f, %d clipped", war ? "at war" : "at peace", pk, sqrtf(sum / n), flat_);
        if (!(sum > 0) || flat_) bad++;
    }
    return bad ? 6 : 0;
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    const bool hidden = strstr(cmd, "--window") != 0; // the real program with an invisible window and no sound: starts a war, resizes, leaves
    if (hidden) g_testing = true;
    if (strstr(cmd, "--") && !strstr(cmd, "--validate") && !hidden) {
        g_testing = true;
        char l[256];
        snprintf(l, sizeof l, "obj\\test_%s.log", cmd);
        for (char* p = l + 9; *p; p++)
            if (*p == ' ' || *p == '"') *p = '_';
        g_log = fopen(l, "w");
        return strstr(cmd, "--sound") ? testSound() : runTests(cmd);
    }
    GetModuleFileNameA(0, g_dir, MAX_PATH);
    char* sl = strrchr(g_dir, '\\');
    if (sl) sl[1] = 0;
    char lp[MAX_PATH + 32];
    snprintf(lp, sizeof lp, "%slastascent.log", g_dir);
    g_log = fopen(hidden ? "obj\\test_window.log" : lp, "w");
    typedef BOOL(WINAPI * DpiFn)(HANDLE);
    DpiFn dpi = (DpiFn)(void*)GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDpiAwarenessContext");
    if (dpi) dpi((HANDLE)-4);
    timeBeginPeriod(1);
    if (!hidden) load();
    else P.cfg.volume = P.cfg.music = 0;
    WNDCLASSEXA wc = { sizeof wc };
    wc.lpfnWndProc = wndProc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursor(0, IDC_ARROW);
    wc.hIcon = LoadIcon(0, IDI_APPLICATION);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = "lastascent";
    RegisterClassExA(&wc);
    RECT r = { 0, 0, 1600, 900 };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowExA(0, "lastascent", "LAST ASCENT", WS_OVERLAPPEDWINDOW, 60, 40, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
    if (!g_wnd) fatal("Could not create a window");
    RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd };
    RegisterRawInputDevices(&rd, 1, sizeof rd);
    if (!hidden) ShowWindow(g_wnd, SW_SHOW), SetForegroundWindow(g_wnd), SetFocus(g_wnd);
    if (P.cfg.fullscreen) setFullscreen(true);
    W.make(P.cfg.warMap);
    models::all(B);
    R.init(g_wnd, hi, hidden || strstr(cmd, "--validate") != 0, P.cfg.vsync != 0);
    A.init();
    P.init(&R, &W, &B);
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
        if (hidden) {
            static int fr;
            fr++;
            if (fr == 60) P.play(2);
            if (fr == 90) P.deploy();
            if (fr == 200) SetWindowPos(g_wnd, 0, 0, 0, 1100, 700, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
            if (fr == 260) P.cfg.vsync = 0, P.cfgDirty = true;
            if (fr == 340) P.paused = false, P.title();
            if (fr == 420) g_quit = true, LOG("window test: %d x %d, %d validation errors", R.W, R.H, g_validationErrors);
        } else if (!g_focus && P.page == PG_PLAY && (P.alive() || P.dying())) P.paused = true; // tabbed away: the war waits, also while you look at the map
        if (g_resized) g_resized = false, R.dirty = true;
        QueryPerformanceCounter(&t1);
        const float el = (float)((double)(t1.QuadPart - t0.QuadPart) / fq.QuadPart);
        t0 = t1;
        if (K.hit[VK_F11]) P.cfg.fullscreen ^= 1, P.cfgDirty = P.save = true;
        if (P.cfgDirty) P.cfgDirty = false, setFullscreen(P.cfg.fullscreen != 0), R.vsync = P.cfg.vsync != 0;
        capture(P.captured() && g_focus);
        if (IsIconic(g_wnd)) {
            Sleep(30);
            continue;
        }
        P.frame(clampf(el, .0001f, .1f), K, R.W, R.H);
        hear(el);
        if (P.save) P.save = false, hidden ? (void)0 : save();
        if (K.hit[VK_F12]) {
            static int sn;
            snprintf(R.shotPath, sizeof R.shotPath, "%sscreenshot_%u_%d.png", g_dir, (u32)GetTickCount(), sn++);
        }
        P.draw();
    }
    if (!hidden) save();
    capture(false);
    A.shutdown();
    R.shutdown();
    DestroyWindow(g_wnd);
    timeEndPeriod(1);
    LOG("clean exit");
    return 0;
}

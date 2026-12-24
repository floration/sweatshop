// link: a small top-down adventure at 256x144 with its own editor. See README.txt.
#include "base.h"
static const unsigned char ART[] = {
#include "art.inc"
};
static const unsigned char WORLD[] = {
#include "world.inc"
};
#include "gfx.h"
#include "beauty.h"
#include "audio.h"
#include "vk.h"
#include "pace.h"
#include "game.h"
#include "devmap.h"
#include "packs.h"
#include "ui.h"
#include "editor.h"
#include "tune.h"
#include "tests.h"

static HWND g_hwnd; static bool g_full = false, g_run = true; static WINDOWPLACEMENT g_wp = { sizeof g_wp };
static bool g_padAp = false, g_padBp = false, g_padInv = false, g_padSp[3] = {};   // presses since the last game step

static void fullscreen() {
    DWORD st = (DWORD)GetWindowLongPtrA(g_hwnd, GWL_STYLE); g_full = !g_full;
    if (g_full) { MONITORINFO mi = { sizeof mi }; GetWindowPlacement(g_hwnd, &g_wp); GetMonitorInfoA(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTONEAREST), &mi); SetWindowLongPtrA(g_hwnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    else { SetWindowLongPtrA(g_hwnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_hwnd, &g_wp); SetWindowPos(g_hwnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
}
static void letGo() { memset(U.held, 0, sizeof U.held); U.l = U.r = U.m = U.shift = U.ctrl = false; }
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CLOSE:
        if (g_unsaved) { int a = MessageBoxA(h, "Save your editor changes to link_world.txt first?", "Link", MB_YESNOCANCEL | MB_ICONQUESTION); if (a == IDCANCEL || (a == IDYES && !saveWorld())) return 0; }
        g_run = false; return 0;
    case WM_DESTROY: g_run = false; return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SIZE: if (V.ok && w != SIZE_MINIMIZED) vkRecreate(); return 0;
    case WM_KILLFOCUS: letGo(); return 0;
    case WM_MOUSEMOVE: U.mx = (int)floorf(((short)LOWORD(l) - V.vpx) / tmax(.01f, V.vps)); U.my = (int)floorf(((short)HIWORD(l) - V.vpy) / tmax(.01f, V.vps)); return 0;
    case WM_LBUTTONDOWN: U.l = U.lp = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: U.l = false; if (!U.r && !U.m) ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: U.r = U.rp = true; SetCapture(h); return 0;
    case WM_RBUTTONUP: U.r = false; if (!U.l && !U.m) ReleaseCapture(); return 0;
    case WM_MBUTTONDOWN: U.m = U.mp = true; SetCapture(h); return 0;
    case WM_MBUTTONUP: U.m = false; if (!U.l && !U.r) ReleaseCapture(); return 0;
    case WM_MOUSEWHEEL: U.wheel += (short)HIWORD(w) > 0 ? 1 : -1; return 0;
    case WM_CHAR: if (w == 13 && U.shift && !(l >> 30 & 1)) U.chars += '\n'; if (w >= 32 && w < 127 && !U.ctrl) U.chars += (char)w; return 0;
    case WM_SYSCHAR: if (w == VK_RETURN) return 0; break;
    case WM_SYSKEYDOWN: if (w == VK_RETURN) { if (!(l >> 30 & 1)) fullscreen(); return 0; } if (w == VK_F10) return 0; break;
    case WM_KEYDOWN: {
        bool rep = l >> 30 & 1; int k = (int)w & 255; if (!rep || k == VK_BACK || (k == VK_DELETE && U.focus) || (k >= VK_LEFT && k <= VK_DOWN)) U.keys.push_back(k); if (k == VK_SHIFT) U.shift = true; if (k == VK_CONTROL) U.ctrl = true; U.held[k] = true; if (rep) return 0;
        if (k == VK_F11) fullscreen(); if (k == VK_ESCAPE && !g_edOn) { if (g_tune) { g_tune = false; setView(); vkComputeViewport(); } else if (g_full) fullscreen(); }
        if (k == VK_F2) { if (g_edOn) { g_tune = true; edPlay(); } else g_tune = !g_tune; U.hot = 0; setView(); vkComputeViewport(); U.keys.clear(); U.lp = U.rp = false; return 0; }
        if (k == VK_F1) { if (g_edOn) edPlay(); else edOpen(); vkComputeViewport(); U.keys.clear(); U.lp = U.rp = false; return 0; }
        if (!g_edOn) { if (k == 'Z' || k == 'J' || k == VK_SPACE || k == VK_RETURN) g_padAp = true; if (k == 'X' || k == 'K' || k == VK_SHIFT) g_padBp = true; if (k == 'M') g_mute = !g_mute; if (k == 'O') { g_beauty = !g_beauty; sfx(SFX_CLICK); } if (k == 'P') { setSwap(g_swap + 1); sfx(SFX_CLICK); }
            for (int i = 0; i < SLOT_N; i++) if (k == "CVB"[i] || k == '1' + i) g_padSp[i] = true; if (k == VK_TAB || k == 'I') g_padInv = true; }
        return 0; }
    case WM_KEYUP: { int k = (int)w & 255; U.held[k] = false; if (k == VK_SHIFT) U.shift = false; if (k == VK_CONTROL) U.ctrl = false; return 0; }
    }
    return DefWindowProcA(h, m, w, l);
}

// ---- gamepad, if Windows has XInput ----
struct XPad { DWORD n; WORD b; BYTE lt, rt; SHORT lx, ly, rx, ry; };
static DWORD(WINAPI* xiGet)(DWORD, XPad*) = 0;
static void readPad() {
    static unsigned last = 0, next = 0; static bool there = false; XPad x = {}; unsigned b = 0;
    if (xiGet && (there || g_tick >= next)) { there = xiGet(0, &x) == 0; next = g_tick + 120; if (there) { b = x.b; if (x.lx > 12000) b |= 8; if (x.lx < -12000) b |= 4; if (x.ly > 12000) b |= 1; if (x.ly < -12000) b |= 2; } }
    auto K = [](int a, int c) { return U.held[a] || U.held[c]; };
    // with the ball in hand the arrows (and the right stick) aim and shoot; in the bag they are for getting around again
    bool ball = g_inv.weapon == WP_BALL && G.mode != M_INV, rs = abs(x.rx) > 14000 || abs(x.ry) > 14000, wide = abs(x.rx) > abs(x.ry);
    bool aim[4] = { U.held[VK_DOWN] || (rs && !wide && x.ry < 0), U.held[VK_UP] || (rs && !wide && x.ry > 0), U.held[VK_RIGHT] || (rs && wide && x.rx > 0), U.held[VK_LEFT] || (rs && wide && x.rx < 0) }; int way = aimFrom(aim); g_pad.aim = ball ? way : -1;
    auto go = [&](int a, int c) { return (U.held[a] && !ball) || U.held[c]; };
    g_pad.up = go(VK_UP, 'W') || (b & 1); g_pad.down = go(VK_DOWN, 'S') || (b & 2); g_pad.left = go(VK_LEFT, 'A') || (b & 4); g_pad.right = go(VK_RIGHT, 'D') || (b & 8);
    if (g_pad.up && g_pad.down) g_pad.up = g_pad.down = false; if (g_pad.left && g_pad.right) g_pad.left = g_pad.right = false;
    g_pad.a = K('Z', 'J') || U.held[VK_SPACE] || (b & 0x1000); g_pad.b = K('X', 'K') || U.held[VK_SHIFT] || (b & 0x2000);
    unsigned hit = b & ~last; last = b; if (hit & 0x1000) g_padAp = true; if (hit & 0x2000) g_padBp = true; if (hit & 0x10) g_padInv = true; if (hit & 0x20) setSwap(g_swap + 1);    static const unsigned SB[3] = { 0x4000, 0x8000, 0x200 }; for (int i = 0; i < SLOT_N; i++) if (hit & SB[i]) g_padSp[i] = true;   // X, Y, right shoulder
}

static bool readFile(const std::string& p, std::string& o) { FILE* f = fopen(p.c_str(), "rb"); if (!f) return false; char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) o.append(b, n); fclose(f); return true; }
// the real presenter on a window that is never shown: game, editor, resizes
static void testWindow(HINSTANCE hi) {
    HWND h = CreateWindowA("STATIC", "", WS_POPUP, 0, 0, 1280, 720, 0, 0, hi, 0); bool ok = h && vkInit(hi, h); LOG("%s vulkan starts %s", ok ? "ok  " : "FAIL", g_vkErr); if (!ok) return;
    newGame(); drawGame(); for (int i = 0; i < 10; i++) vkPresentFrame(); LOG("%s game is shown at %gx, %d,%d in 1280x720", V.vps == 5 && V.vpx == 0 && V.vpy == 0 ? "ok  " : "FAIL", V.vps, (int)V.vpx, (int)V.vpy);
    edOpen(); vkComputeViewport(); edFrame(); for (int i = 0; i < 10; i++) vkPresentFrame(); LOG("%s editor is shown at %gx", V.vps == 2 ? "ok  " : "FAIL", V.vps);
    for (int k = 0; k < 6; k++) { SetWindowPos(h, 0, 0, 0, 300 + k * 330, 200 + k * 170, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); vkRecreate(); vkPresentFrame(); vkPresentFrame(); } LOG("%s resizing, now %ux%u at %gx", V.ext.width ? "ok  " : "FAIL", V.ext.width, V.ext.height, V.vps);
    // the frame limit: the real loop's wait for three seconds, then worked out for a minute on monitors of all kinds
    { timeBeginPeriod(1); Pace p; int st = 0, n = 0; double t0 = clockNow(), t = t0; for (; t - t0 < 3; n++) { paceWait(p); st += p.steps(clockNow()); drawGame(); vkPresentFrame(); t = clockNow(); } timeEndPeriod(1); LOG("note   %.2f pictures and %.2f steps a second here", n / (t - t0), st / (t - t0)); LOG("%s never more than 60 pictures a second", n / (t - t0) < 60.8 ? "ok  " : "FAIL"); }
    for (double hz : { 30., 50., 59.94, 60., 75., 120., 144., 240. }) {
        Pace p; double t = 0, slot = 0; int st = 0, n = 0, twice = 0; while (t < 60) { t = tmax(t, p.next) + .0002; int k = p.steps(t); st += k; twice += k > 1; n++; slot = tmax(ceil(t * hz), slot + 1); t = tmax(t, (slot - 1) / hz); }
        bool ok = fabs(st / t - 60) < .2 && n / t < 60.1 && (hz < 59 || !twice); LOG("%s on %g Hz: %.2f steps, %.2f pictures a second, %d double steps", ok ? "ok  " : "FAIL", hz, st / t, n / t, twice);
    }
    vkDeviceWaitIdle(V.dev);
}
static LONG WINAPI crashed(EXCEPTION_POINTERS* e) {
    LOG("CRASH %08lX at +%llX", e->ExceptionRecord->ExceptionCode, (unsigned long long)((char*)e->ExceptionRecord->ExceptionAddress - (char*)GetModuleHandleA(0)));
    void* st[24]; int n = CaptureStackBackTrace(0, 24, st, 0); for (int i = 0; i < n; i++) LOG("  +%llX", (unsigned long long)((char*)st[i] - (char*)GetModuleHandleA(0))); return EXCEPTION_EXECUTE_HANDLER;
}
int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    char ex[MAX_PATH]; GetModuleFileNameA(0, ex, MAX_PATH); std::string dir = ex; dir = dir.substr(0, dir.find_last_of("\\/") + 1); g_savePath = dir + "link_world.txt";
    bool shots = strstr(cmd, "--shots") != 0; g_seed = shots ? 12345 : GetTickCount() | 1;
    std::string part = shots ? strstr(cmd, "--shots") + 7 : ""; while (!part.empty() && part[0] == ' ') part.erase(0, 1); while (!part.empty() && part.back() == ' ') part.pop_back();
    if (shots) { CreateDirectoryA((dir + "test_results").c_str(), 0); g_logf = fopen((dir + "test_results\\log_" + part + ".txt").c_str(), "w"); SetUnhandledExceptionFilter(crashed); std::set_terminate([] { RaiseException(0xE0000001, 0, 0, 0); }); }
    unpackArt(P, g_font, ART, sizeof ART); initFont(); Project art = P; std::string built((const char*)WORLD, sizeof WORLD);
    if (shots) { loadText(P, built); buildAnims(); startItems(); addPacks(); if (part == "window") testWindow(hi); else runTests(part, dir + "test_results\\", art); if (g_logf) fclose(g_logf); return 0; }
    g_logf = fopen((dir + "link.log").c_str(), "w"); std::string mine;
    if (readFile(g_savePath, mine)) { if (!loadText(P, mine)) { P = art; MessageBoxA(0, "link_world.txt could not be read, so the built-in world is used instead.\nThe file is left alone unless you save in the editor.", "Link", MB_OK | MB_ICONWARNING); loadText(P, built); } else say("Loaded link_world.txt"); }
    else loadText(P, built);
    buildAnims(); startItems(); addPacks(); loadSwaps(dir);
    if (HMODULE u = GetModuleHandleA("user32.dll")) if (auto f = (BOOL(WINAPI*)())(void*)GetProcAddress(u, "SetProcessDPIAware")) f();
    for (const char* n : { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll" }) if (HMODULE x = LoadLibraryA(n)) { xiGet = (DWORD(WINAPI*)(DWORD, XPad*))(void*)GetProcAddress(x, "XInputGetState"); if (xiGet) break; }
    // 1280x720 is a whole multiple of both the game (5x) and the editor (2x)
    RECT wa; SystemParametersInfoA(SPI_GETWORKAREA, 0, &wa, 0); int ww = wa.right - wa.left, wh = wa.bottom - wa.top, cw = 1280, ch = 720; if (ww >= 2600 && wh >= 1500) { cw = 2560; ch = 1440; } if (ww < 1300 || wh < 770) { cw = 1024; ch = 576; }
    WNDCLASSA wc = {}; wc.lpfnWndProc = proc; wc.hInstance = hi; wc.lpszClassName = "link_game"; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); RegisterClassA(&wc);
    RECT r = { 0, 0, cw, ch }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE); int w = r.right - r.left, h = r.bottom - r.top;
    g_hwnd = CreateWindowA("link_game", "Link", WS_OVERLAPPEDWINDOW, wa.left + tmax(0, (ww - w) / 2), wa.top + tmax(0, (wh - h) / 2), w, h, 0, 0, hi, 0);
    if (!g_hwnd || !vkInit(hi, g_hwnd)) { MessageBoxA(0, g_vkErr[0] ? g_vkErr : "Could not open a window.", "Link needs Vulkan", MB_OK | MB_ICONERROR); return 1; }
    ShowWindow(g_hwnd, SW_SHOW); timeBeginPeriod(1); initAudio(); newGame();
    Pace pace;
    while (g_run) {
        paceWait(pace); MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } if (!g_run) break;
        bool was = g_edOn, tuned = g_tune;
        for (int n = pace.steps(clockNow()); n > 0; n--) { g_tick++; if (!g_edOn) { readPad(); g_pad.ap = g_padAp; g_pad.bp = g_padBp; g_padAp = g_padBp = false; g_pad.inv = g_padInv; g_padInv = false; for (int i = 0; i < SLOT_N; i++) { g_pad.sp[i] = g_padSp[i]; g_padSp[i] = false; } gameTick(); } }
        if (g_edOn) { edFrame(); U.keys.clear(); U.chars.clear(); U.lp = U.rp = U.mp = false; U.wheel = 0; U.pmx = U.mx; U.pmy = U.my; }
        else { showGame(); U.keys.clear(); U.chars.clear(); U.lp = U.rp = U.mp = false; U.wheel = 0; }
        if (was != g_edOn) { vkComputeViewport(); g_padAp = g_padBp = g_padInv = false; memset(g_padSp, 0, sizeof g_padSp); showGame(); }
        if (tuned && !g_tune) { vkComputeViewport(); showGame(); }   // its CLOSE button
        if (!IsIconic(g_hwnd)) vkPresentFrame();
    }
    vkDeviceWaitIdle(V.dev); timeEndPeriod(1); return 0;
}

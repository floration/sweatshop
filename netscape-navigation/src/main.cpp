// NETSCAPE NAVIGATION - a 1997 computer with the whole internet behind it
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <atomic>
#include <cstdarg>
#include <condition_variable>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
#include "clock.h"
#include "gfx.h"
#include "vk.h"
#include "test.h"

static HWND g_hwnd; static int g_mx = -1, g_my = -1; static bool g_full = false; static RECT g_rc; static bool g_min = false;
static void fullscreen() { static LONG st = 0; g_full = !g_full; if (g_full) { GetWindowRect(g_hwnd, &g_rc); st = GetWindowLongW(g_hwnd, GWL_STYLE); MONITORINFO mi = { sizeof mi }; GetMonitorInfoW(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTONEAREST), &mi); SetWindowLongW(g_hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE); SetWindowPos(g_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_FRAMECHANGED); } else { SetWindowLongW(g_hwnd, GWL_STYLE, st); SetWindowPos(g_hwnd, 0, g_rc.left, g_rc.top, g_rc.right - g_rc.left, g_rc.bottom - g_rc.top, SWP_FRAMECHANGED | SWP_NOZORDER); } }

// The pointer belongs to the 1997 computer, so it lives on the glass: while it is held it can not leave the picture. Ctrl + Alt or
// another program lets it go, a click on the picture takes it back. A pointer that is hidden, at the start or by a screen saver, never leaves the window.
// While the television is off (F12) nothing is held.
static struct { bool held = false, let = false, clip = false; RECT set = {}, got = {}; } GRAB;
static bool mouseAt(RECT& c, POINT& p) { return GetClientRect(g_hwnd, &c) && c.right > 0 && c.bottom > 0 && GetCursorPos(&p) && ScreenToClient(g_hwnd, &p); }
static void clipTo(const RECT* r) {   // only when it changes: every call wakes the window up
    if (!r) { if (GRAB.clip) ClipCursor(0); GRAB.clip = false; return; } RECT now; GetClipCursor(&now); if (GRAB.clip && EqualRect(r, &GRAB.set) && EqualRect(&now, &GRAB.got)) return; GRAB.clip = ClipCursor(r) != 0; GRAB.set = *r; GetClipCursor(&GRAB.got);
}
static bool unseen() { return SV.on || (g_cursor == CU_NONE && !GRAB.let); }   // the computer starts, or a screen saver runs
static void letGo() { GRAB.held = false; clipTo(nullptr); }
static void hold() {
    RECT c; POINT p; static int was = 0; if (GetForegroundWindow() != g_hwnd || g_min || tvOff() || !mouseAt(c, p)) { letGo(); GRAB.let = false; } else {
        const float w = (float)c.right, h = (float)c.bottom; const bool ours = PtInRect(&c, p) != 0; if (!GS.keepIn || GRAB.let) GRAB.held = false; else if (!GRAB.held && ours && inPic(w, h, p.x, p.y)) GRAB.held = true;
        if (GRAB.held) { float ox, oy, sw, sh; fitPicture(w, h, ox, oy, sw, sh); RECT r = { (LONG)ox, (LONG)oy, (LONG)(ox + sw), (LONG)(oy + sh) }; MapWindowPoints(g_hwnd, 0, (POINT*)&r, 2); clipTo(&r); int x = p.x, y = p.y; if (!inPic(w, h, x, y)) { intoPic(w, h, x, y); POINT q = { x, y }; ClientToScreen(g_hwnd, &q); SetCursorPos(q.x, q.y); g_mx = x; g_my = y; } }   // the rectangle does most of it, this does the round corners
        else if (unseen() && (ours || GRAB.clip)) { RECT r = c; MapWindowPoints(g_hwnd, 0, (POINT*)&r, 2); clipTo(&r); } else clipTo(nullptr); }
    const int title = tvOff() ? 2 : GRAB.held ? 1 : 0;
    static const wchar_t* const TITLES[] = { L"NETSCAPE NAVIGATION", L"NETSCAPE NAVIGATION - Ctrl + Alt lets the mouse go, F12 is the power button", L"NETSCAPE NAVIGATION - F12 turns the monitor on" };
    if (was != title) { was = title; SetWindowTextW(g_hwnd, TITLES[title]); }
}
static HCURSOR pointer() {
    RECT c; POINT p; if (!mouseAt(c, p)) return LoadCursor(0, IDC_ARROW); const float w = (float)c.right, h = (float)c.bottom;
    if (!unseen() && !IN_.down && onPower(w, h, p.x, p.y)) return LoadCursor(0, IDC_HAND);
    if (tvOff()) return LoadCursor(0, IDC_ARROW);
    if (!unseen() && !GRAB.held && !inPic(w, h, p.x, p.y)) return LoadCursor(0, IDC_ARROW);   // over the cabinet it is the pointer of Windows
    if (g_crt) return nullptr;                             // on the tube it is in the picture: onTube()
    float ox, oy, sw, sh; fitPicture(w, h, ox, oy, sw, sh); return osCursor(g_cursor, GS.mouse, curFrame(g_cursor, GS.mouse, g_now), VIR.kind == 1, sh / SH);
}
// Where the pointer is on the desktop at this very moment. False: it is not on the tube, or Windows draws it
static bool onTube(int& x, int& y) {
    RECT c; POINT p, s;
    if (!g_crt || tvOff() || !mouseAt(c, p)) return false;
    const float w = (float)c.right, h = (float)c.bottom;
    x = p.x; y = p.y;
    if (GRAB.held) intoPic(w, h, x, y);
    else if (!inPic(w, h, x, y) || !GetCursorPos(&s) || WindowFromPoint(s) != g_hwnd) return false;
    toPic(w, h, x, y);
    return true;
}
static void power() {
    if (!g_crt || TV.show_cabinet < .5f || wentOff()) return;   // the flat monitor has no button, and after "Turn off the computer" it stays dark
    powerPress(crtClock()); g_speakers = POWER.on; sPower(POWER.on);
}
static bool pressedPower(LPARAM l) {
    RECT c; GetClientRect(g_hwnd, &c);
    if (c.right <= 0 || c.bottom <= 0 || !onPower((float)c.right, (float)c.bottom, GET_X_LPARAM(l), GET_Y_LPARAM(l))) return false;
    power();
    return true;
}
static bool clicked(LPARAM l) {   // false: that was the cabinet, or a screen that is off, and nobody is home there
    g_mx = GET_X_LPARAM(l); g_my = GET_Y_LPARAM(l); RECT c; GetClientRect(g_hwnd, &c); if (tvOff() || c.right <= 0 || c.bottom <= 0 || !inPic((float)c.right, (float)c.bottom, g_mx, g_my)) return false; GRAB.let = false; return true;
}
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_DESTROY: g_exit = true; return 0; case WM_CLOSE: g_exit = true; return 0; case WM_SIZE: V.dirty = true; g_min = w == SIZE_MINIMIZED; return 0; case WM_ERASEBKGND: return 1; case WM_DISPLAYCHANGE: V.look = V.dirty = true; return 0;
    case WM_MOUSEMOVE: g_mx = GET_X_LPARAM(l); g_my = GET_Y_LPARAM(l); return 0; case WM_LBUTTONDBLCLK: case WM_LBUTTONDOWN: if (pressedPower(l) || !clicked(l)) return 0; if (m == WM_LBUTTONDBLCLK) IN_.dbl = true; IN_.press = IN_.down = true; SetCapture(h); return 0; case WM_LBUTTONUP: IN_.down = false; IN_.rel = true; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: if (clicked(l)) IN_.rpress = true; return 0; case WM_MOUSEWHEEL: { static int acc = 0; acc += GET_WHEEL_DELTA_WPARAM(w); IN_.wheel += acc / WHEEL_DELTA; acc %= WHEEL_DELTA; return 0; }
    case WM_ENTERMENULOOP: case WM_ENTERSIZEMOVE: letGo(); return 0; case WM_SYSCOMMAND: if ((w & 0xFFF0) == SC_KEYMENU && !l) return 0; break;   // Alt alone would stop everything and wait for a menu that does not exist
    case WM_KEYDOWN: if (w == VK_F11) { if (!(l & (1 << 30))) fullscreen(); return 0; } if (w == VK_F12) { if (!(l & (1 << 30))) power(); return 0; } if (w == VK_CONTROL && GetKeyState(VK_LMENU) < 0) { GRAB.let = true; letGo(); } if (w < 256) { bool rep = (l & (1 << 30)) != 0; HELD[w] = true; if (!(rep && w == VK_SPACE)) IN_.keys.push_back((int)w); } return 0; case WM_SYSKEYDOWN: if (w == VK_F10) { IN_.keys.push_back(VK_F10); return 0; } if (w == VK_RETURN) { fullscreen(); return 0; } if (w == VK_CONTROL || (w == VK_MENU && GetKeyState(VK_CONTROL) < 0)) { if (GetKeyState(VK_LMENU) < 0) { GRAB.let = true; letGo(); } } break;   // the left Alt: AltGr is Ctrl + the right one, and types an @
    case WM_KEYUP: if (w < 256) HELD[w] = false; return 0; case WM_CHAR: if ((w >= 32 && w < 127) || w == 8) IN_.ch += (char)w; return 0;
    case WM_KILLFOCUS: letGo(); memset(HELD, 0, sizeof HELD); IN_.down = false; return 0; case WM_CAPTURECHANGED: return 0;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(pointer()); return TRUE; } break;
    } return DefWindowProcW(h, m, w, l);
}
int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2); wchar_t ex[1024]; GetModuleFileNameW(0, ex, 1024); g_dir = ex; g_dir = g_dir.substr(0, g_dir.find_last_of(L'\\')); bool test = strstr(cmd, "--test") != nullptr; g_quiet = test; loadFonts(test ? L"obj\\nofonts" : g_dir + L"\\fonts"); packedFonts(); initTrends(); bootPaint(); bnStart(); audioInit(); if (test) { int r = runTest(hi); ExitProcess(r); }
    loadState(); if (!achieveStart(g_dir)) ExitProcess(0); setMode(GS.res); tvOpen(g_dir + L"\\tv.txt"); LARGE_INTEGER q; QueryPerformanceCounter(&q); DR = Rng((u64)q.QuadPart ^ (u64)time(0) << 20); POOL.start(clampv((int)std::thread::hardware_concurrency() / 2, 2, 8));
    WNDCLASSW wc = {}; wc.style = CS_DBLCLKS; wc.lpfnWndProc = proc; wc.hInstance = hi; wc.hCursor = 0; wc.lpszClassName = L"netnav"; RegisterClassW(&wc); RECT wa; SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0); int cw, ch; startSize(wa.right - wa.left, wa.bottom - wa.top, GS.crt, cw, ch);
    RECT r = { 0, 0, cw, ch }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE); int ww = r.right - r.left, wh = r.bottom - r.top;
    g_cursor = CU_NONE;
    g_hwnd = CreateWindowW(L"netnav", L"NETSCAPE NAVIGATION", WS_OVERLAPPEDWINDOW, wa.left + (wa.right - wa.left - ww) / 2, wa.top + std::max(0, (int)(wa.bottom - wa.top - wh) / 2), ww, wh, 0, 0, hi, 0); vkrInit(hi, g_hwnd); ShowWindow(g_hwnd, SW_SHOW); g_boot = g_now = nowMs(); double t0 = nowMs(); helperEvent("start", "");
    // Order matters for lag: sleep, wait for the graphics card, and only then read the mouse, paint and show.
    // A quiet desktop is painted once per refresh of the monitor. Input wakes it up at once, up to 250 times a second.
    timeBeginPeriod(1); double last = 0, hzAt = -1e9, every = 1000 / 60.;
    while (!g_exit) {
        double now = nowMs(); tvWatch(now); if (now - hzAt > 2000) { hzAt = now; MONITORINFOEXW mi; mi.cbSize = sizeof mi; DEVMODEW dm = {}; dm.dmSize = sizeof dm; const HMONITOR mon = MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTONEAREST); static HMONITOR was = mon; if (was != mon) { was = mon; V.look = V.dirty = true; } if (GetMonitorInfoW(mon, &mi) && EnumDisplaySettingsW(mi.szDevice, ENUM_CURRENT_SETTINGS, &dm) && dm.dmDisplayFrequency > 1) every = 1000. / clampv((int)dm.dmDisplayFrequency, 60, 250); }
        for (double due = last + (g_min ? 30 : every); due - now > .3; now = nowMs()) { if (MsgWaitForMultipleObjectsEx(0, 0, (DWORD)std::max(1., due - now), QS_ALLINPUT, MWMO_INPUTAVAILABLE) == WAIT_OBJECT_0) { due = std::min(due, last + 4); if (due - nowMs() > .3) Sleep(1); } }
        bool show = !g_min && vkrReady(); last = nowMs();
        g_away = g_min || tvOff() || GetForegroundWindow() != g_hwnd; g_speakers = !tvOff(); hold();
        for (int part = 0; part < 16 && !g_exit; part++) {   // every press and release is handled where it happened, even when several arrive at once
        const int hereX = IN_.mx, hereY = IN_.my;
        bool more = false; MSG m; while (!more && PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); more = m.message == WM_LBUTTONDOWN || m.message == WM_LBUTTONDBLCLK || m.message == WM_LBUTTONUP || m.message == WM_RBUTTONDOWN; } if (g_exit) break; RECT c; GetClientRect(g_hwnd, &c); int x = g_mx, y = g_my; if (c.right > 0 && c.bottom > 0) toPic((float)c.right, (float)c.bottom, x, y); IN_.mx = clampv(x, 0, SW - 1); IN_.my = clampv(y, 0, SH - 1);
        if (tvOff()) { IN_ = Inp(); IN_.mx = hereX; IN_.my = hereY; memset(HELD, 0, sizeof HELD); }   // nobody works on a screen that is off. The computer stays on
        static HCURSOR oc = (HCURSOR)INVALID_HANDLE_VALUE; desktop(nowMs()); HCURSOR nc = pointer(); if (oc != nc) { oc = nc; POINT p; GetCursorPos(&p); if (WindowFromPoint(p) == g_hwnd) SendMessageW(g_hwnd, WM_SETCURSOR, (WPARAM)g_hwnd, HTCLIENT); }
        if (!more) break; }
        g_time = (float)((nowMs() - t0) / 1000); g_on = std::min({ 1.f, g_time / .8f, (float)((g_now - g_modeAt) / 350) }); 
        // painting took a moment, so the mouse is read once more
        if (int x, y; show && onTube(x, y)) curShow(x, y, VIR.kind == 1);
        if (show) vkrFrame(g_scr.data());
    }
    ClipCursor(0); g_saveNow = true; saveState(); ACH.next = 0; achieveSync(nowMs()); STEAM.stop(); vkDeviceWaitIdle(V.dev); ExitProcess(0);
}

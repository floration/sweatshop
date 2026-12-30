// ggeocities - rolls walls of random 90s web page gifs. Windows, no libraries.
#include <cstdarg>
#include "test.h"

static int g_k = 1;   // whole-number interface scale for tall screens
static void present(HWND w) { PAINTSTRUCT ps; HDC dc = BeginPaint(w, &ps); if (!A.px.empty()) { BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = A.W; bi.bmiHeader.biHeight = -A.H; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; SetStretchBltMode(dc, COLORONCOLOR); StretchDIBits(dc, 0, 0, A.W * g_k, A.H * g_k, 0, 0, A.W, A.H, A.px.data(), &bi, DIB_RGB_COLORS, SRCCOPY); } EndPaint(w, &ps); }
static bool g_full = false;   // a screensaver has the screen; the main window waits
static bool g_tried = false;
static void pages(HWND w, const RECT& r) {   // the shader editor starts when somebody first needs it
    if (A.page && !g_tried) { g_tried = true; SetCursor(LoadCursorW(0, (LPCWSTR)IDC_WAIT)); shadertab::open(w, GetModuleHandleW(0), g_dir, shaderLetters()); }
    const bool on = A.page == 1 && shadertab::ready(); if (on) shadertab::place(0, A.TB * g_k, r.right, std::max(16, (int)r.bottom - A.TB * g_k), g_k); shadertab::show(on);
}
static void showDemo(HWND w) { A.wantShow = false; if (A.dm.part.empty()) return; A.demoStop(); g_full = true; ReleaseCapture(); A.dSec = runShow(A.dm, A.dSec, A.dMute || A.mute, w); g_full = false; A.press = A.rpress = false; A.keys.clear(); SetForegroundWindow(w); }
static void pickPicture(HWND w) {   // the open window of Windows runs its own messages, so the wall waits meanwhile
    A.wantPick = false; wchar_t f[2048] = L""; OPENFILENAMEW o = {}; o.lStructSize = sizeof o; o.hwndOwner = w; o.lpstrFile = f; o.nMaxFile = 2048; o.lpstrFilter = L"Pictures\0*.png;*.jpg;*.jpeg;*.gif;*.bmp;*.tif;*.tiff;*.ico;*.webp\0Everything\0*.*\0"; o.lpstrTitle = L"A picture for the old machines"; o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
    g_full = true; ReleaseCapture(); const bool ok = GetOpenFileNameW(&o) != 0; g_full = false; A.press = A.rpress = A.drag = false; A.keys.clear(); if (ok) A.openFile(f);
}
static void step(HWND w) { if (g_full) return; RECT r; GetClientRect(w, &r); if (r.right < 1 || r.bottom < 1 || IsIconic(w)) return; g_k = r.bottom >= 1900 ? 2 : 1; A.ctrl = GetKeyState(VK_CONTROL) < 0; A.draw(r.right / g_k, r.bottom / g_k, nowMs()); InvalidateRect(w, 0, FALSE); UpdateWindow(w); pages(w, r); if (A.wantShow) showDemo(w); if (A.wantPick) pickPicture(w); if (A.wantFull) { A.wantFull = false; if (A.sel && svKind(A.sel->r[R_KIND])) { Recipe q = A.sel->r; g_full = true; ReleaseCapture(); runSaver(q, 0, w); g_full = false; A.press = A.rpress = false; A.keys.clear(); SetForegroundWindow(w); } } }
// as a .scr: /s runs it, /p <window> draws in the little monitor of the settings, anything else (/c) says what it is
static int runScr(const Recipe& r, const char* cmd) {
    const char* p = cmd; while (*p == ' ' || *p == '"') p++; char c = 0; if (*p == '/' || *p == '-') { c = (char)tolower((u8)p[1]); p += 2; } while (*p && !isdigit((u8)*p)) p++; if (c == 's') { runSaver(r); return 0; } if (c == 'p') { HWND w = (HWND)(uintptr_t)_strtoui64(p, 0, 10); if (IsWindow(w)) runSaver(r, w); return 0; }
    std::string s = std::string("This is a ") + KD_NAMES[r[R_KIND]] + " screensaver in the style \"" + TR[r[R_TREND]].name + "\", rolled with ggeocities.\n\nIts knobs are in ggeocities. This file always looks the same."; MessageBoxW(GetForegroundWindow(), widen(s).c_str(), L"ggeocities screensaver", MB_OK); return 0;
}
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM l) {
    switch (m) {
    case WM_SETFOCUS: if (A.page == 1 && shadertab::ready()) if (HWND c = GetWindow(w, GW_CHILD)) SetFocus(c); return 0;
    case WM_SETCURSOR: if ((HWND)a == w && LOWORD(l) == HTCLIENT) if (HCURSOR c = A.cursorNow()) { SetCursor(c); return TRUE; } break;
    case WM_DESTROY: PostQuitMessage(0); return 0; case WM_ERASEBKGND: return 1; case WM_PAINT: present(w); return 0; case WM_TIMER: case WM_SIZE: step(w); return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO*)l)->ptMinTrackSize = { 1120, 760 }; return 0;
    case WM_MOUSEMOVE: A.mx = GET_X_LPARAM(l) / g_k; A.my = GET_Y_LPARAM(l) / g_k; { TRACKMOUSEEVENT t = { sizeof t, TME_LEAVE, w, 0 }; TrackMouseEvent(&t); } return 0; case WM_MOUSELEAVE: if (!A.drag) A.mx = A.my = -1; return 0;
    case WM_LBUTTONDOWN: A.mx = GET_X_LPARAM(l) / g_k; A.my = GET_Y_LPARAM(l) / g_k; A.press = true; { static DWORD t0 = 0; static int x0 = 0, y0 = 0; const DWORD t = GetMessageTime(); A.dbl = t - t0 < GetDoubleClickTime() && abs(A.mx - x0) < 5 && abs(A.my - y0) < 5; t0 = A.dbl ? 0 : t; x0 = A.mx; y0 = A.my; } SetCapture(w); step(w); return 0; case WM_LBUTTONUP: A.drag = false; ReleaseCapture(); return 0; case WM_CAPTURECHANGED: A.drag = false; return 0;
    case WM_RBUTTONDOWN: A.mx = GET_X_LPARAM(l) / g_k; A.my = GET_Y_LPARAM(l) / g_k; A.rpress = true; step(w); return 0; case WM_MOUSEWHEEL: { static int acc = 0; acc += GET_WHEEL_DELTA_WPARAM(a); int n = acc / WHEEL_DELTA; acc -= n * WHEEL_DELTA; A.wheel += n; if (n) step(w); return 0; }
    case WM_DROPFILES: { const std::vector<std::wstring> f = App::dropped((HDROP)a); DragFinish((HDROP)a); if (!g_full && !f.empty()) { SetForegroundWindow(w); A.openFile(f[0]); } return 0; }
    case WM_KEYDOWN: if (!g_full) A.keys.push_back((int)a); return 0; case WM_CHAR: if (a < 128) A.chars.push_back((char)a); return 0;
    }
    return DefWindowProcW(w, m, a, l);
}
int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR cmd, int) {
    wchar_t ex[1024]; GetModuleFileNameW(0, ex, 1024); g_dir = ex; g_dir = g_dir.substr(0, g_dir.find_last_of(L'\\')); bool test = strstr(cmd, "--test") != nullptr; g_picDir = test ? L"test_results\\pictures" : g_dir + L"\\pictures"; loadFonts(test ? L"obj\\nofonts" : g_dir + L"\\fonts"); if (isScr(ex)) userFonts(g_dir + L"\\..\\fonts"); initTrends(); loadPixFont(); if (test) return runTest();
    typedef BOOL(WINAPI * DpiFn)(HANDLE); if (DpiFn f = (DpiFn)(void*)GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDpiAwarenessContext")) f((HANDLE)-4); { Recipe r; if (scrRecipe(ex, r)) return runScr(r, cmd); }
    if (demo::isExe(ex)) { demo::Demo d; if (demo::readExe(ex, d)) { for (auto& p : d.part) if (p[demo::F_BG] == demo::G_SHADER) { shadertab::open(0, inst, g_dir, shaderLetters()); break; } runShow(d, 0, false, 0); shadertab::close(); return 0; } }   // a program that is only this demo
    LARGE_INTEGER q; QueryPerformanceCounter(&q); A.rng = Rng((u64)q.QuadPart ^ ((u64)GetTickCount64() << 20)); A.makeStars(); int hw = (int)std::thread::hardware_concurrency(); A.start(clampv(hw / 2, 2, 10)); A.roll();
    WNDCLASSW wc = {}; wc.lpfnWndProc = proc; wc.hInstance = inst; wc.hCursor = LoadCursorW(0, (LPCWSTR)IDC_ARROW); wc.hIcon = LoadIconW(0, (LPCWSTR)IDI_APPLICATION); wc.lpszClassName = L"ggeocities"; RegisterClassW(&wc); RECT wa; SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0); int w = std::min(1640, (int)(wa.right - wa.left)), h = std::min(1000, (int)(wa.bottom - wa.top));
    HWND win = CreateWindowW(L"ggeocities", L"ggeocities", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, wa.left + (wa.right - wa.left - w) / 2, wa.top + (wa.bottom - wa.top - h) / 2, w, h, 0, 0, inst, 0); DragAcceptFiles(win, TRUE); ShowWindow(win, SW_SHOW); SetTimer(win, 1, 40, 0); MSG msg = {}; bool done = false;
    while (!done) {   // walls live on the timer; the shader editor and a running demo want every frame
        const bool ed = A.page == 1 && shadertab::ready(); if (IsIconic(win) || (!ed && !A.demoLive())) { if (GetMessageW(&msg, 0, 0, 0) <= 0) break; TranslateMessage(&msg); DispatchMessageW(&msg); continue; }
        const double t0 = nowMs(); while (PeekMessageW(&msg, 0, 0, 0, PM_REMOVE)) { if (msg.message == WM_QUIT) { done = true; break; } TranslateMessage(&msg); DispatchMessageW(&msg); } if (done || !IsWindow(win)) continue;
        if (ed && A.page == 1) { shadertab::frame(); if (shadertab::wantsTab()) { A.nextTab(); step(win); } } else if (A.demoLive()) step(win); const double el = nowMs() - t0; if (el < 15) Sleep((DWORD)(15.5 - el));
    }
    A.demoStop(); shadertab::close(); A.stop(); return 0;
}

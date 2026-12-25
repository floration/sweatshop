// ggeocities - rolls walls of random 90s web page gifs. Windows, no libraries.
#include <cstdarg>
#include "test.h"

static int g_k = 1;   // whole-number interface scale for tall screens
static void present(HWND w) { PAINTSTRUCT ps; HDC dc = BeginPaint(w, &ps); if (!A.px.empty()) { BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = A.W; bi.bmiHeader.biHeight = -A.H; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; SetStretchBltMode(dc, COLORONCOLOR); StretchDIBits(dc, 0, 0, A.W * g_k, A.H * g_k, 0, 0, A.W, A.H, A.px.data(), &bi, DIB_RGB_COLORS, SRCCOPY); } EndPaint(w, &ps); }
static void step(HWND w) { RECT r; GetClientRect(w, &r); if (r.right < 1 || r.bottom < 1 || IsIconic(w)) return; g_k = r.bottom >= 1900 ? 2 : 1; A.ctrl = GetKeyState(VK_CONTROL) < 0; A.draw(r.right / g_k, r.bottom / g_k, nowMs()); InvalidateRect(w, 0, FALSE); UpdateWindow(w); }
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM l) {
    switch (m) {
    case WM_DESTROY: PostQuitMessage(0); return 0; case WM_ERASEBKGND: return 1; case WM_PAINT: present(w); return 0; case WM_TIMER: case WM_SIZE: step(w); return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO*)l)->ptMinTrackSize = { 1120, 760 }; return 0;
    case WM_MOUSEMOVE: A.mx = GET_X_LPARAM(l) / g_k; A.my = GET_Y_LPARAM(l) / g_k; { TRACKMOUSEEVENT t = { sizeof t, TME_LEAVE, w, 0 }; TrackMouseEvent(&t); } return 0; case WM_MOUSELEAVE: if (!A.drag) A.mx = A.my = -1; return 0;
    case WM_LBUTTONDOWN: A.mx = GET_X_LPARAM(l) / g_k; A.my = GET_Y_LPARAM(l) / g_k; A.press = true; SetCapture(w); step(w); return 0; case WM_LBUTTONUP: A.drag = false; ReleaseCapture(); return 0; case WM_CAPTURECHANGED: A.drag = false; return 0;
    case WM_RBUTTONDOWN: A.mx = GET_X_LPARAM(l) / g_k; A.my = GET_Y_LPARAM(l) / g_k; A.rpress = true; step(w); return 0; case WM_MOUSEWHEEL: { static int acc = 0; acc += GET_WHEEL_DELTA_WPARAM(a); int n = acc / WHEEL_DELTA; acc -= n * WHEEL_DELTA; A.wheel += n; if (n) step(w); return 0; }
    case WM_KEYDOWN: A.keys.push_back((int)a); return 0; case WM_CHAR: if (a < 128) A.chars.push_back((char)a); return 0;
    }
    return DefWindowProcW(w, m, a, l);
}
int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR cmd, int) {
    wchar_t ex[1024]; GetModuleFileNameW(0, ex, 1024); g_dir = ex; g_dir = g_dir.substr(0, g_dir.find_last_of(L'\\')); bool test = strstr(cmd, "--test") != nullptr; loadFonts(test ? L"obj\\nofonts" : g_dir + L"\\fonts"); initTrends(); loadPixFont(); if (test) return runTest();
    typedef BOOL(WINAPI * DpiFn)(HANDLE); if (DpiFn f = (DpiFn)(void*)GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDpiAwarenessContext")) f((HANDLE)-4);
    LARGE_INTEGER q; QueryPerformanceCounter(&q); A.rng = Rng((u64)q.QuadPart ^ ((u64)GetTickCount64() << 20)); A.makeStars(); int hw = (int)std::thread::hardware_concurrency(); A.start(clampv(hw / 2, 2, 10)); A.roll();
    WNDCLASSW wc = {}; wc.lpfnWndProc = proc; wc.hInstance = inst; wc.hCursor = LoadCursorW(0, (LPCWSTR)IDC_ARROW); wc.hIcon = LoadIconW(0, (LPCWSTR)IDI_APPLICATION); wc.lpszClassName = L"ggeocities"; RegisterClassW(&wc); RECT wa; SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0); int w = std::min(1640, (int)(wa.right - wa.left)), h = std::min(1000, (int)(wa.bottom - wa.top));
    HWND win = CreateWindowW(L"ggeocities", L"ggeocities", WS_OVERLAPPEDWINDOW, wa.left + (wa.right - wa.left - w) / 2, wa.top + (wa.bottom - wa.top - h) / 2, w, h, 0, 0, inst, 0); ShowWindow(win, SW_SHOW); SetTimer(win, 1, 40, 0); MSG msg; while (GetMessageW(&msg, 0, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); } A.stop(); return 0;
}

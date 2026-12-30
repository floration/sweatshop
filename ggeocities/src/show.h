// show.h - a demo over the whole screen, from the Demos tab or as a program of its own
#pragma once
#include "demofx.h"

static std::vector<int> g_shKeys; static bool g_shGone = false;
static LRESULT CALLBACK shProc(HWND w, UINT m, WPARAM a, LPARAM l) {
    switch (m) { case WM_KEYDOWN: g_shKeys.push_back((int)a); return 0; case WM_ACTIVATE: if (LOWORD(a) == WA_INACTIVE) g_shGone = true; return 0; case WM_CLOSE: g_shGone = true; return 0; case WM_SETCURSOR: SetCursor(0); return TRUE; case WM_ERASEBKGND: return 1; case WM_PAINT: ValidateRect(w, 0); return 0; case WM_SYSCOMMAND: if ((a & 0xFFF0) == SC_SCREENSAVE || (a & 0xFFF0) == SC_MONITORPOWER) return 0; break; }
    return DefWindowProcW(w, m, a, l);
}
// Esc ends it, Space holds it, the arrows jump between the parts. The hidden pointer stays on this screen until it is over.
static double runShow(const demo::Demo& d, double from, bool mute, HWND owner) {
    if (d.part.empty()) return from; HINSTANCE inst = GetModuleHandleW(0); static bool reg = false; if (!reg) { WNDCLASSW wc = {}; wc.lpfnWndProc = shProc; wc.hInstance = inst; wc.lpszClassName = L"ggeoshow"; wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); RegisterClassW(&wc); reg = true; }
    MONITORINFO mi = { sizeof mi }; POINT at_; GetCursorPos(&at_); GetMonitorInfoW(owner ? MonitorFromWindow(owner, MONITOR_DEFAULTTONEAREST) : MonitorFromPoint(at_, MONITOR_DEFAULTTONEAREST), &mi); const RECT r = mi.rcMonitor; const int sw = r.right - r.left, sh = r.bottom - r.top; g_shKeys.clear(); g_shGone = false;
    HWND w = CreateWindowExW(WS_EX_TOPMOST, L"ggeoshow", widen(d.name).c_str(), WS_POPUP | WS_VISIBLE, r.left, r.top, sw, sh, owner, 0, inst, 0); if (!w) return from; SetForegroundWindow(w); SetFocus(w); ShowCursor(FALSE); ClipCursor(&r);
    auto song = std::make_unique<demo::Song>(); song->make(d); auto art = std::make_unique<demo::Art>(); demo::Player pl; const double end = song->seconds() > 0 ? song->seconds() : d.beats() * 60.0 / song->bpm, spb = 60.0 / song->bpm; double sec = from >= end - .1 ? 0 : from; pl.play(*song, sec, mute); g_shGone = false; bool over = false, black = true;
    while (!g_shGone && !over) {
        MSG m; while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) { PostQuitMessage((int)m.wParam); over = true; break; } TranslateMessage(&m); DispatchMessageW(&m); } const double t0 = nowMs();
        for (int k : g_shKeys) { if (k == VK_ESCAPE) over = true; else if (k == VK_SPACE) { if (pl.on) { sec = pl.now(); pl.stop(); } else pl.play(*song, sec, mute); } else if (k == VK_LEFT || k == VK_RIGHT || k == VK_HOME) { int p = d.at(sec / spb); p = k == VK_HOME ? 0 : clampv(p + (k == VK_LEFT ? -1 : 1), 0, (int)d.part.size() - 1); sec = d.from(p) * spb; if (pl.on) pl.play(*song, sec, mute); } } g_shKeys.clear(); if (pl.on) sec = pl.now(); if (sec >= end) { if (!owner) break; sec = 0; pl.play(*song, 0, mute); }
        art->song = song.get(); art->songAt = sec; demo::Art::listen(*song, sec); art->frame(d, sec, song->bpm); const int k = std::max(1, std::min(sw / art->W, sh / art->H)), dw = art->W * k, dh = art->H * k; HDC dc = GetDC(w); if (black) { RECT a = { 0, 0, sw, sh }; FillRect(dc, &a, (HBRUSH)GetStockObject(BLACK_BRUSH)); black = false; } BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = art->W; bi.bmiHeader.biHeight = -art->H; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; SetStretchBltMode(dc, COLORONCOLOR); StretchDIBits(dc, (sw - dw) / 2, (sh - dh) / 2, dw, dh, 0, 0, art->W, art->H, art->p.p.data(), &bi, DIB_RGB_COLORS, SRCCOPY); ReleaseDC(w, dc); const double el = nowMs() - t0; if (el < 15) Sleep((DWORD)(15.5 - el));
    }
    pl.stop(); ClipCursor(0); ShowCursor(TRUE); DestroyWindow(w); return sec >= end ? 0 : sec;
}

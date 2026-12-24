// AREA 69: DATES - the date as a card puzzle, on a clay table in a dark room. Its own little program; it borrows the painting,
// the sound and the Vulkan code of the app next door.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <algorithm>
#include <map>
#include <string>
#include <vector>
#include <objidl.h>
#define A69_BIG
static bool g_quiet = false;
#include "../layout.h"
#include "../canvas.h"
#include "../vk.h"
#include "../audio.h"
#include "rules.h"
#include "puzzles.h"
#include "board.h"
#include "pics.h"
#include "felt.h"
#include "table.h"

static HWND W_; static bool running = true, full = false; static WINDOWPLACEMENT was_ = {sizeof was_};
static void toPicture(int& x, int& y) { RECT r; GetClientRect(W_, &r); float ox, oy, sw, sh; fitPicture((float)r.right, (float)r.bottom, ox, oy, sw, sh); x = (int)floorf((x - ox) * WW / sw); y = (int)floorf((y - oy) * HH / sh); }
static void toggleFull() {
  DWORD st = GetWindowLongA(W_, GWL_STYLE); full = !full; if (full) { GetWindowPlacement(W_, &was_); MONITORINFO mi = {sizeof mi}; GetMonitorInfoA(MonitorFromWindow(W_, MONITOR_DEFAULTTONEAREST), &mi); SetWindowLongA(W_, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(W_, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_FRAMECHANGED); }
  else { SetWindowLongA(W_, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(W_, &was_); SetWindowPos(W_, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED); } R.dirty = true;
}
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  int x = (short)LOWORD(l), y = (short)HIWORD(l);
  switch (m) {
    case WM_CLOSE: running = false; return 0;
    case WM_SIZE: R.dirty = true; return 0;
    case WM_ERASEBKGND: return 1;
    case WM_LBUTTONDOWN: toPicture(x, y); IN_.x = x; IN_.y = y; IN_.down = IN_.press = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: toPicture(x, y); IN_.x = x; IN_.y = y; IN_.down = false; IN_.rel = true; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: drop(); return 0;
    case WM_MOUSEMOVE: toPicture(x, y); IN_.x = x; IN_.y = y; return 0;
    case WM_SYSKEYDOWN: if (w == VK_RETURN) { toggleFull(); return 0; } break;
    case WM_KEYDOWN: if (l & 1 << 30) return 0; if (w == VK_F11) toggleFull(); else if (w == VK_ESCAPE && full && sel < 0) toggleFull(); else if (w == 'M') volMusic = volMusic > 0 ? 0.f : .35f; else IN_.key = (int)w; return 0;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(LoadCursor(0, anyHot ? IDC_HAND : IDC_ARROW)); return TRUE; } break;
  }
  return DefWindowProcA(h, m, w, l);
}
#include "tests.h"
#include "check.h"

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
  g_quiet = strstr(cmd, "--test") != 0; SetProcessDPIAware(); timeBeginPeriod(1);
  WNDCLASSA wc = {}; wc.lpfnWndProc = proc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIconA(hi, MAKEINTRESOURCEA(1)); wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); wc.lpszClassName = "area69dates"; RegisterClassA(&wc);
  RECT wa; SystemParametersInfoA(SPI_GETWORKAREA, 0, &wa, 0); static const float K[] = {.4f, .5f, .6f, .667f, .75f, .8f, .85f, .9f, .95f, 1, 1.333f, 1.5f, 2}; RECT r = {0, 0, WW, HH}; for (float k : K) { RECT t = {0, 0, (LONG)(WW * k), (LONG)(HH * k)}; AdjustWindowRect(&t, WS_OVERLAPPEDWINDOW, FALSE); if (t.right - t.left <= wa.right - wa.left && t.bottom - t.top <= wa.bottom - wa.top) r = t; } int w = r.right - r.left, h = r.bottom - r.top;
  W_ = CreateWindowA("area69dates", "AREA 69: Dates", WS_OVERLAPPEDWINDOW, wa.left + (wa.right - wa.left - w) / 2, wa.top + (wa.bottom - wa.top - h) / 2, w, h, 0, 0, hi, 0);
  loadFont(); if (g_quiet && tuning()) return 0; haveArt = loadPics(); if (haveArt) makeTextures(); rendererInit(hi, W_); volMusic = .35f; musicMood = 1; audioInit(); if (g_quiet) return selfTest();
  int l = 0; { char p[MAX_PATH + 32]; savePath(p); if (FILE* f = fopen(p, "rb")) { u32 d[2] = {}; if (fread(d, 4, 2, f) == 2) { solved = d[0]; if (d[1] < PUZZLES.size()) l = (int)d[1]; } fclose(f); } } start(l); ShowWindow(W_, SW_SHOW); SetForegroundWindow(W_);
  LARGE_INTEGER f, a, b; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&a);
  while (running) {
    MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); } if (!running) break;
    if (IsIconic(W_)) { Sleep(20); QueryPerformanceCounter(&a); continue; } QueryPerformanceCounter(&b); float dt = std::min(.05f, (float)(b.QuadPart - a.QuadPart) / f.QuadPart); a = b; if (dt < .004f) Sleep(2);
    frameDates(dt); renderFrame(PX);
  }
  saveIt(); vkDeviceWaitIdle(R.dev); return 0;
}

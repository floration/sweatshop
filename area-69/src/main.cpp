// AREA 69 - a dating app for aliens, monsters and everybody else. Win32 window, input and sound, Vulkan picture, no libraries.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#undef small
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <algorithm>
#include <map>
#include <string>
#include <vector>
static bool g_quiet = false;      // the self test: no sound, no save file, no message boxes
#include "layout.h"
#include "canvas.h"
#include "vk.h"
#include "audio.h"
#include "cast.h"
#include "game.h"
#include "app.h"

static HWND W_; static bool running = true, full = false; static RECT was_;
static void place(int step) {      // 0: the biggest comfortable size, 1: the next one (after the last comes full screen, then the smallest)
  MONITORINFO mi = {sizeof mi}; GetMonitorInfoA(MonitorFromWindow(W_, MONITOR_DEFAULTTONEAREST), &mi); int aw = mi.rcWork.right - mi.rcWork.left, ah = mi.rcWork.bottom - mi.rcWork.top; static const float K[] = {1, 1.5f, 2, 3, 4}; static int at = -1; int best = 0; for (int i = 0; i < 5; i++) if (WW * K[i] <= aw && HH * K[i] <= ah) best = i;
  if (step == 0) at = best; else if (full) { full = false; at = 0; } else if (at >= best) { full = true; GetWindowRect(W_, &was_); } else at++;
  if (full) { SetWindowPos(W_, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_FRAMECHANGED); R.dirty = true; return; }
  int w = (int)(WW * K[at]), h = (int)(HH * K[at]); SetWindowPos(W_, 0, mi.rcWork.left + (aw - w) / 2, mi.rcWork.top + (ah - h) / 2, w, h, SWP_NOZORDER | SWP_FRAMECHANGED); R.dirty = true;
}
static void toPicture(int& x, int& y) { RECT r; GetClientRect(W_, &r); float ox, oy, sw, sh; fitPicture((float)r.right, (float)r.bottom, ox, oy, sw, sh); x = (int)floorf((x - ox) * WW / sw); y = (int)floorf((y - oy) * HH / sh); }
static void toggleFull() { if (full) { full = false; SetWindowPos(W_, 0, was_.left, was_.top, was_.right - was_.left, was_.bottom - was_.top, SWP_NOZORDER | SWP_FRAMECHANGED); } else { GetWindowRect(W_, &was_); full = true; MONITORINFO mi = {sizeof mi}; GetMonitorInfoA(MonitorFromWindow(W_, MONITOR_DEFAULTTONEAREST), &mi); SetWindowPos(W_, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_FRAMECHANGED); } R.dirty = true; }
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  int x = (short)LOWORD(l), y = (short)HIWORD(l);
  switch (m) {
    case WM_CLOSE: running = false; return 0;
    case WM_SIZE: R.dirty = true; return 0;
    case WM_ERASEBKGND: return 1;
    case WM_NCHITTEST: { POINT p = {x, y}; ScreenToClient(h, &p); int a = p.x, b = p.y; toPicture(a, b); return !full && b >= 0 && b < 26 && a < BTN[B_MINI].x - 4 ? HTCAPTION : HTCLIENT; }      // the head plate drags the window
    case WM_NCLBUTTONDBLCLK: return 0;
    case WM_LBUTTONDOWN: toPicture(x, y); IN_.x = x; IN_.y = y; IN_.down = IN_.press = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: toPicture(x, y); IN_.x = x; IN_.y = y; IN_.down = false; IN_.rel = true; ReleaseCapture(); return 0;
    case WM_CAPTURECHANGED: IN_.down = false; return 0;
    case WM_MOUSEMOVE: toPicture(x, y); IN_.x = x; IN_.y = y; return 0;
    case WM_MOUSEWHEEL: IN_.wheel += (short)HIWORD(w) / 120; return 0;
    case WM_CHAR: IN_.ch = w < 127 ? (char)w : 0; return 0;
    case WM_SYSKEYDOWN: if (w == VK_RETURN) { toggleFull(); return 0; } break;
    case WM_KEYDOWN: if (w == VK_F11) toggleFull(); else if (w == VK_ESCAPE) { if (full) toggleFull(); } else if (w >= VK_NUMPAD1 && w <= VK_NUMPAD9) IN_.key = '1' + (int)w - VK_NUMPAD1; else IN_.key = (int)w; return 0;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(LoadCursor(0, anyHot ? IDC_HAND : IDC_ARROW)); return TRUE; } break;
  }
  return DefWindowProcA(h, m, w, l);
}
#include "tests.h"

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
  g_quiet = strstr(cmd, "--test") != 0; SetProcessDPIAware(); timeBeginPeriod(1);
  WNDCLASSA wc = {}; wc.lpfnWndProc = proc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIconA(hi, MAKEINTRESOURCEA(1)); wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); wc.lpszClassName = "area69"; RegisterClassA(&wc);
  W_ = CreateWindowA("area69", "AREA 69", WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU, 100, 100, WW, HH, 0, 0, hi, 0);
  if (!loadArt()) fatal("The art inside this exe is damaged."); loadFont(); loadFont(TV); TYPE = TV; rendererInit(hi, W_); audioInit(); if (g_quiet) return selfTest();
  float v = .7f, m = .6f; if (loadGame(GM, v, m)) { volMaster = v; volMusic = m; } srand(GetTickCount()); go(GM.over ? T_GALA : GM.started ? T_SCAN : T_ME); place(0); ShowWindow(W_, SW_SHOW); SetForegroundWindow(W_); if (GM.started) sModem();
  LARGE_INTEGER f, a, b; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&a);
  while (running) {
    MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); } if (!running) break;
    if (IsIconic(W_)) { Sleep(20); QueryPerformanceCounter(&a); continue; } QueryPerformanceCounter(&b); float dt = std::min(.05f, (float)(b.QuadPart - a.QuadPart) / f.QuadPart); a = b; if (dt < .004f) Sleep(2);
    frameApp(dt); renderFrame(PX); if (wantMini) { wantMini = false; ShowWindow(W_, SW_MINIMIZE); } if (wantSize) { wantSize = false; place(1); } if (wantClose) running = false;
  }
  flush(); keep(); vkDeviceWaitIdle(R.dev); return 0;
}

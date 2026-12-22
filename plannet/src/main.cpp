// PLANNET: you oversee a new universe. Win32 window and input, Vulkan drawing, no libraries.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "ui.h"
#include "tests.h"

static bool g_full = false;
static WINDOWPLACEMENT g_wp = {sizeof(WINDOWPLACEMENT)};

static void toggleFull(HWND h) {
  DWORD style = GetWindowLongA(h, GWL_STYLE);
  if (!g_full) {
    MONITORINFO mi = {sizeof mi};
    if (GetWindowPlacement(h, &g_wp) && GetMonitorInfoA(MonitorFromWindow(h, MONITOR_DEFAULTTOPRIMARY), &mi)) {
      SetWindowLongA(h, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
      SetWindowPos(h, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
      g_full = true;
    }
  } else {
    SetWindowLongA(h, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
    SetWindowPlacement(h, &g_wp);
    SetWindowPos(h, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    g_full = false;
  }
  R.dirty = true;
}

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_CLOSE: A.quit = true; return 0;
    case WM_SIZE: R.dirty = true; return 0;
    case WM_ERASEBKGND: return 1;
    case WM_MOUSEMOVE: case WM_LBUTTONDOWN: {
      float x = ((short)LOWORD(l) - gOx) / gU, y = ((short)HIWORD(l) - gOy) / gU;
      if (m == WM_LBUTTONDOWN) { I.click = true; A.keys = false; }
      if (fabsf(x - I.x) > 0.5f || fabsf(y - I.y) > 0.5f) I.moved = true;
      I.x = x; I.y = y;
      return 0;
    }
    case WM_SYSKEYDOWN: if (w == VK_RETURN) { if (!(l & (1 << 30))) toggleFull(h); return 0; } break;
    case WM_SYSCHAR: if (w == '\r') return 0; break;
    case WM_SYSCOMMAND: if ((w & 0xFFF0) == SC_KEYMENU) return 0; break;
    case WM_KEYDOWN:
      if (l & (1 << 30)) return 0;
      if (w == VK_F11) toggleFull(h);
      else if (w == VK_ESCAPE) I.esc = true;
      else if (w == VK_RETURN || w == VK_SPACE) I.enter = true;
      else if (w == VK_LEFT || w == 'A') I.dx = -1;
      else if (w == VK_RIGHT || w == 'D') I.dx = 1;
      else if (w == VK_UP || w == 'W') I.dy = -1;
      else if (w == VK_DOWN || w == 'S') I.dy = 1;
      else if (w >= '1' && w <= '5') I.num = (int)(w - '0');
      else if (w == 'L') I.look = true;
      else if (w == 'M') { g_mute = !g_mute; save(); }
      return 0;
  }
  return DefWindowProcA(h, m, w, l);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
  SetProcessDPIAware();
  bool test = cmd && !strncmp(cmd, "--test", 6);
  char exe[MAX_PATH]; DWORD n = GetModuleFileNameA(0, exe, MAX_PATH);
  if (n > 0 && n < MAX_PATH) { char* s = strrchr(exe, '\\'); if (s) { s[1] = 0; snprintf(g_savePath, MAX_PATH, "%splannet.sav", exe); } }
  WNDCLASSA wc = {};
  wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION);
  wc.lpszClassName = "plannet";
  RegisterClassA(&wc);
  // as big as fits comfortably on the monitor, at 16:9
  int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
  int ww = std::min(1920, sw * 85 / 100), wh = ww * 9 / 16;
  if (wh > sh * 85 / 100) { wh = sh * 85 / 100; ww = wh * 16 / 9; }
  RECT rc = {0, 0, ww, wh};
  AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
  int fw = rc.right - rc.left, fh = rc.bottom - rc.top;
  // the self test uses a window that's never shown
  HWND hwnd = CreateWindowA("plannet", "PLANNET", WS_OVERLAPPEDWINDOW, (sw - fw) / 2, std::max(0, (sh - fh) / 2 - 10), fw, fh, 0, 0, hi, 0);
  fontInit();
  rendererInit(hi, hwnd, test);
  if (test) { g_saveOn = false; return runTests(cmd + 6); }
  load();
  audioInit();
  ShowWindow(hwnd, SW_SHOW);

  LARGE_INTEGER fq, last, now;
  QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&last);
  while (!A.quit) {
    MSG msg;
    while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
    QueryPerformanceCounter(&now);
    float dt = clampf((float)(now.QuadPart - last.QuadPart) / fq.QuadPart, 0, 0.05f);
    last = now;
    RECT cr; GetClientRect(hwnd, &cr);
    float W = (float)cr.right, H = (float)cr.bottom;
    if (W < 1 || H < 1 || IsIconic(hwnd)) { Sleep(20); continue; }
    CosmosPC pc;
    frame(dt, W, H, pc);
    if (A.wantFull) { A.wantFull = false; toggleFull(hwnd); }
    renderFrame(pc);
  }
  save();
  vkDeviceWaitIdle(R.dev);
  return 0;
}

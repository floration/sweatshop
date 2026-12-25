// zeggle - endless peg drop. Win32 window/input/audio, Vulkan rendering, no external libraries.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <math.h>
#include <stdint.h>
#include <vector>
#include "vk.h"
#include "game.h"

static bool g_down = false, g_rdown = false, g_running = true, g_full = false;
static int g_mx = 0, g_my = 0;
static WINDOWPLACEMENT g_wp = {sizeof(WINDOWPLACEMENT)};

// While the pointer is hidden it stays inside the window. Checked every frame: Windows drops the lock whenever another
// window pops up.
static void keepPointer(HWND w, bool hidden) {
  static bool on = false;
  if (GetForegroundWindow() != w || IsIconic(w)) hidden = false;
  if (!hidden) { if (on) ClipCursor(0); on = false; return; }
  RECT r, c; GetClientRect(w, &r); MapWindowPoints(w, 0, (POINT*)&r, 2);
  if (!on || !GetClipCursor(&c) || !EqualRect(&c, &r)) ClipCursor(&r);
  on = true;
}

static void toggleFullscreen(HWND h) {
  DWORD style = GetWindowLongA(h, GWL_STYLE);
  if (!g_full) {
    MONITORINFO mi = {sizeof mi};
    if (GetWindowPlacement(h, &g_wp) && GetMonitorInfoA(MonitorFromWindow(h, MONITOR_DEFAULTTOPRIMARY), &mi)) {
      SetWindowLongA(h, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
      SetWindowPos(h, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left,
                   mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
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
    case WM_CLOSE: g_running = false; return 0;
    case WM_SIZE: R.dirty = true; return 0;
    case WM_LBUTTONDOWN: g_down = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: g_down = false; if (!g_rdown) ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_rdown = true; SetCapture(h); return 0;
    case WM_RBUTTONUP: g_rdown = false; if (!g_down) ReleaseCapture(); return 0;
    case WM_MOUSEMOVE: g_mx = (short)LOWORD(l); g_my = (short)HIWORD(l); return 0;
    case WM_KILLFOCUS: g_down = false; g_rdown = false; return 0;
    case WM_CONTEXTMENU: return 0;
    case WM_SETCURSOR:  // hide the OS cursor over the game; it draws its own yellow ring crosshair
      if (LOWORD(l) == HTCLIENT) { SetCursor(0); return TRUE; }
      break;
    case WM_SYSKEYDOWN:
      if (w == VK_RETURN) { toggleFullscreen(h); return 0; }
      break;
    case WM_KEYDOWN:
      if (w == VK_ESCAPE) { if (g_full) toggleFullscreen(h); else g_running = false; }
      if (w == VK_F11) toggleFullscreen(h);
      if (w == 'R' && !(l & (1 << 30))) reset();
      if (w >= '1' && w <= '3') g_keyPick = (int)(w - '0');
      return 0;
  }
  return DefWindowProcA(h, m, w, l);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
  SetProcessDPIAware();
  timeBeginPeriod(1);
  WNDCLASSA wc = {};
  wc.style = CS_HREDRAW | CS_VREDRAW; wc.lpfnWndProc = wndProc; wc.hInstance = hi;
  wc.hCursor = LoadCursor(0, IDC_CROSS); wc.hIcon = LoadIcon(0, IDI_APPLICATION);
  wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); wc.lpszClassName = "zeggle";
  RegisterClassA(&wc);
  RECT rc = {0, 0, 1280, 720};
  AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
  HWND hwnd = CreateWindowA("zeggle", "zeggle", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                            rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0);
  rendererInit(hi, hwnd);
  audioInit();
  fontInit();
  g_rng ^= GetTickCount() * 2654435761u; if (!g_rng) g_rng = 1;
  reset();

  LARGE_INTEGER freq, last, now;
  QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&last);
  while (g_running) {
    MSG msg;
    while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
    if (!g_running) break;
    QueryPerformanceCounter(&now);
    float dt = (float)(now.QuadPart - last.QuadPart) / freq.QuadPart;
    last = now;
    if (dt > 0.05f) dt = 0.05f;

    RECT cr; GetClientRect(hwnd, &cr);
    float W = (float)(cr.right - cr.left), H = (float)(cr.bottom - cr.top);
    if (W < 1 || H < 1 || IsIconic(hwnd)) { Sleep(16); continue; }
    keepPointer(hwnd, true);   // no menu to let go in: alt-tab frees it, Esc quits
    float ox, oy, s; viewRect(W, H, ox, oy, s);
    float mx = (g_mx - ox) / s, my = (g_my - oy) / s;

    update(dt, g_down, g_rdown, mx, my);
    V.clear();
    drawWorld();
    drawHud();
    drawCrosshair();
    renderFrame();
  }
  vkDeviceWaitIdle(R.dev);
  return 0;
}

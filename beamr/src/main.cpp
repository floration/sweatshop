// beamr - an endless dot-to-dot with something rotten crawling up the line behind you.
// Win32 window/input/audio, Vulkan rendering, no external libraries.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <math.h>
#include <stdint.h>
#include <vector>
#include "vk.h"
#include "game.h"

static bool g_running = true, g_full = false, g_click = false, g_dash = false, g_erase = false, g_useMouse = true;
static int g_mx = 0, g_my = 0, g_lastMx = -1, g_lastMy = -1;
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
    case WM_LBUTTONDOWN: g_click = true; g_dash = true; g_useMouse = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_erase = true; return 0;
    case WM_MOUSEMOVE: g_mx = (short)LOWORD(l); g_my = (short)HIWORD(l); return 0;
    case WM_MOUSEWHEEL: {
      float d = (short)HIWORD(w) / 120.0f;
      g.userZoom = clampf(g.userZoom * powf(1.1f, d), 0.6f, 1.35f);
      return 0;
    }
    case WM_SETCURSOR:
      if (LOWORD(l) == HTCLIENT) { SetCursor(0); return TRUE; }
      break;
    case WM_SYSKEYDOWN:
      if (w == VK_RETURN) { toggleFullscreen(h); return 0; }
      break;
    case WM_KEYDOWN:
      if (l & (1 << 30)) return 0;
      if (w == VK_ESCAPE) {
        if (g_full) toggleFullscreen(h);
        else if (g.state == ST_TITLE) g_running = false;
        else { newRun(); g.state = ST_TITLE; g.stateT = 0; }
      }
      if (w == VK_F11) toggleFullscreen(h);
      if (w == VK_SPACE || w == VK_SHIFT) g_dash = true;
      if (w == VK_RETURN) g_click = true;
      if (w == 'E' || w == 'Q') g_erase = true;
      if (w >= '1' && w <= '3') g_pickKey = (int)(w - '1');
      if (w == 'R' && g.state != ST_TITLE) { g.state = ST_DEAD; g.stateT = 9; g_click = true; }
      return 0;
  }
  return DefWindowProcA(h, m, w, l);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
  SetProcessDPIAware();
  timeBeginPeriod(1);
  WNDCLASSA wc = {};
  wc.style = CS_HREDRAW | CS_VREDRAW; wc.lpfnWndProc = wndProc; wc.hInstance = hi;
  wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION);
  wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); wc.lpszClassName = "beamr";
  RegisterClassA(&wc);
  RECT rc = {0, 0, 1600, 900};
  AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
  HWND hwnd = CreateWindowA("beamr", "beamr", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                            rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0);
  fontInit();
  rendererInit(hi, hwnd);
  audioInit();
  g_rng ^= GetTickCount() * 2654435761u; if (!g_rng) g_rng = 1;
  loadBest();
  newRun();
  g.state = ST_TITLE;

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
    g_W = W; g_H = H;
    keepPointer(hwnd, g.state != ST_TITLE);

    V2 key = {0, 0};
    bool fg = GetForegroundWindow() == hwnd;
    if (fg) {
      if (GetAsyncKeyState('A') & 0x8000 || GetAsyncKeyState(VK_LEFT) & 0x8000) key.x -= 1;
      if (GetAsyncKeyState('D') & 0x8000 || GetAsyncKeyState(VK_RIGHT) & 0x8000) key.x += 1;
      if (GetAsyncKeyState('W') & 0x8000 || GetAsyncKeyState(VK_UP) & 0x8000) key.y -= 1;
      if (GetAsyncKeyState('S') & 0x8000 || GetAsyncKeyState(VK_DOWN) & 0x8000) key.y += 1;
    }
    if (key.x != 0 || key.y != 0) g_useMouse = false;
    if (g_lastMx >= 0 && (abs(g_mx - g_lastMx) + abs(g_my - g_lastMy)) > 6) g_useMouse = true;
    if (g_lastMx < 0 || g_useMouse) { g_lastMx = g_mx; g_lastMy = g_my; }

    V2 ms = {(float)g_mx, (float)g_my};
    bool click = g_click, dash = g_dash, erase = g_erase;
    g_click = g_dash = g_erase = false;
    bool live = g.state == ST_PLAY && g.stateT > 0.2f;
    update(dt, ms, g_useMouse, key, dash && live, click, erase && live);

    g_shakeOff = {frange(-1, 1) * g.shake * g.ppu, frange(-1, 1) * g.shake * g.ppu};
    VW.clear(); VO.clear();
    drawWorld();
    drawOverlay();
    drawHud();
    drawCursor(ms, g_useMouse);
    PostPC pc; buildPost(pc);
    renderFrame(g_fieldTex, pc);
  }
  vkDeviceWaitIdle(R.dev);
  return 0;
}

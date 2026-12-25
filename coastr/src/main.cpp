// COASTR - an endless procedural rollercoaster. Win32 window/input/audio, Vulkan rendering, no external libraries.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "base.h"
#include "vk.h"
#include "game.h"

static bool g_running = true, g_full = false;
static int g_mx = 0, g_my = 0, g_pmx = -1, g_pmy = -1;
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

static uint32_t freshSeed() { return (GetTickCount() * 2654435761u) % 1000000u + 1; }

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_CLOSE: g_running = false; return 0;
    case WM_SIZE: R.dirty = true; return 0;
    case WM_MOUSEMOVE: g_mx = (short)LOWORD(l); g_my = (short)HIWORD(l); return 0;
    case WM_SETCURSOR:
      if (LOWORD(l) == HTCLIENT) { SetCursor(0); return TRUE; }
      break;
    case WM_SYSKEYDOWN:
      if (w == VK_RETURN) { toggleFullscreen(h); return 0; }
      break;
    case WM_KEYDOWN:
      if (l & (1 << 30)) return 0;
      if (w == VK_F11) toggleFullscreen(h);
      if (w == VK_ESCAPE) {
        if (g_full) toggleFullscreen(h);
        else if (g.state == ST_TITLE) g_running = false;
        else newRun(freshSeed(), true);
      }
      if (w == VK_SPACE || w == VK_RETURN) {
        if (g.state == ST_TITLE) newRun(freshSeed(), false);
        else if (g.state == ST_CRASH && g.stateT > 1.2f) newRun(freshSeed(), false);
      }
      if (w == 'R' && (g.state == ST_CRASH || g.state == ST_RIDE)) newRun(g.seed, false);
      if (w == 'C') g.camMode = (g.camMode + 1) % 3;
      if (w == 'M') g_aMusic = g_aMusic > 0.5f ? 0.0f : 1.0f;
      if ((w == 'A' || w == VK_LEFT) && g_forkPending && g.state == ST_RIDE) g_forkChoice = 0;
      if ((w == 'D' || w == VK_RIGHT) && g_forkPending && g.state == ST_RIDE) g_forkChoice = 1;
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
  wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); wc.lpszClassName = "coastr";
  RegisterClassA(&wc);
  RECT rc = {0, 0, 1600, 900};
  AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
  HWND hwnd = CreateWindowA("coastr", "COASTR", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                            rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0);
  initBiomes();
  fontInit();
  rendererInit(hi, hwnd);
  audioInit();
  g_fx.s = GetTickCount() | 1;
  loadBest();
  newRun(freshSeed(), true);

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

    bool fg = GetForegroundWindow() == hwnd;
    auto down = [&](int k) { return fg && (GetAsyncKeyState(k) & 0x8000) != 0; };
    bool boost = down('W') || down(VK_UP);
    bool brake = down('S') || down(VK_DOWN);
    int lean = 0;
    if (down('A') || down(VK_LEFT)) lean -= 1;
    if (down('D') || down(VK_RIGHT)) lean += 1;
    bool moved = g_pmx >= 0 && (abs(g_mx - g_pmx) + abs(g_my - g_pmy)) > 2;
    g_pmx = g_mx; g_pmy = g_my;
    float mx = (g_mx - W * 0.5f) / (W * 0.5f), my = (g_my - H * 0.5f) / (H * 0.5f);

    update(dt, boost, brake, lean, mx, my, moved && fg);
    drawWorld();
    drawHud();
    PC sky, p3, ui;
    buildPCs(sky, p3, ui);
    renderFrame(sky, p3, ui);
  }
  vkDeviceWaitIdle(R.dev);
  return 0;
}

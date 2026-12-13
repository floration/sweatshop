// slickerz - police tower defense / incremental roguelite in an endless procedural downtown.
// Win32 window/input/audio, Vulkan rendering, no external libraries.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <math.h>
#include <stdint.h>
#include <vector>
#include "vk.h"
#include "audio.h"
#include "game.h"
#include "bot.h"

static bool g_down = false, g_rdown = false, g_running = true, g_full = false;
static int g_wmx = 0, g_wmy = 0;
static WINDOWPLACEMENT g_wp = {sizeof(WINDOWPLACEMENT)};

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
    case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: g_rdown = true; SetCapture(h); return 0;
    case WM_RBUTTONUP: case WM_MBUTTONUP: g_rdown = false; if (!g_down) ReleaseCapture(); return 0;
    case WM_MOUSEMOVE: g_wmx = (short)LOWORD(l); g_wmy = (short)HIWORD(l); return 0;
    case WM_KILLFOCUS: g_down = false; g_rdown = false; memset(g_keys, 0, sizeof g_keys); return 0;
    case WM_CONTEXTMENU: return 0;
    case WM_MOUSEWHEEL: gameWheel(GET_WHEEL_DELTA_WPARAM(w)); return 0;
    case WM_SYSKEYDOWN:
      if (w == VK_RETURN) { toggleFullscreen(h); return 0; }
      break;
    case WM_KEYUP: if (w < 256) g_keys[w] = false; return 0;
    case WM_KEYDOWN:
      if (w < 256) g_keys[w] = true;
      if (l & (1 << 30)) return 0;  // auto-repeat
      if (w == VK_F11) { toggleFullscreen(h); return 0; }
      if (w == VK_ESCAPE) {
        if (g_full) { toggleFullscreen(h); return 0; }
        if (g_state == ST_TITLE) { g_running = false; return 0; }
        if (g_state == ST_OVER) { g_state = ST_TITLE; return 0; }
      }
      gameKey((int)w);
      return 0;
  }
  return DefWindowProcA(h, m, w, l);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
  // balance testing: slickerz.exe --autoplay report.txt (no window, no sound)
  if (cmd && strstr(cmd, "--autoplay")) {
    InitializeCriticalSection(&g_acs);
    setLayout(640, 360);
    const char* p = strstr(cmd, "--autoplay") + 10;
    while (*p == ' ') p++;
    runAutoplay(*p ? p : "autoplay.txt");
    return 0;
  }
  SetProcessDPIAware();
  timeBeginPeriod(1);
  WNDCLASSA wc = {};
  wc.style = CS_HREDRAW | CS_VREDRAW; wc.lpfnWndProc = wndProc; wc.hInstance = hi;
  wc.hCursor = LoadCursor(0, IDC_CROSS); wc.hIcon = LoadIcon(0, IDI_APPLICATION);
  wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); wc.lpszClassName = "slickerz";
  RegisterClassA(&wc);
  RECT rc = {0, 0, 1280, 720};
  AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
  HWND hwnd = CreateWindowA("slickerz", "SLICKERZ", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                            rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0);
  rendererInit(hi, hwnd);
  audioInit();
  g_rng ^= GetTickCount() * 2654435761u; if (!g_rng) g_rng = 1;
  resetGame();

  bool zoomSet = false;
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
    if (W < 2 || H < 2 || IsIconic(hwnd)) { Sleep(16); continue; }
    if (!rendererPrepare()) { Sleep(16); continue; }
    setLayout((float)g_offW, (float)g_offH);
    static float lastHs = 0;
    if (!zoomSet || g_hs != lastHs) { setZoom(homeZoom()); zoomSet = true; lastHs = g_hs; }
    float mx = g_wmx * 0.5f, my = g_wmy * 0.5f;  // every rendered pixel is 2x2 on screen

    gameUpdate(dt, mx, my, g_down, g_rdown);
    V.clear();
    gameDraw();
    renderFrame();
  }
  vkDeviceWaitIdle(R.dev);
  return 0;
}

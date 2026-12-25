// REALN - a top-down bullet-hell loot game made for one player, with optional co-op over UDP.
// Win32 window/input/audio, Winsock networking, Vulkan rendering, no external libraries.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <math.h>
#include <stdint.h>
#include <string>
#include <vector>
#include "vk.h"
#include "menus.h"

static bool g_full = false;
static WINDOWPLACEMENT g_wp = {sizeof(WINDOWPLACEMENT)};
static Input g_in;  // edge events collected by the window procedure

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
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: R.dirty = true; return 0;
    case WM_LBUTTONDOWN: g_in.lClick = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_in.rClick = true; return 0;
    case WM_MOUSEWHEEL: g_in.wheel += (short)HIWORD(w) > 0 ? 1 : -1; return 0;
    case WM_SETCURSOR:
      if (LOWORD(l) == HTCLIENT) { SetCursor(0); return TRUE; }
      break;
    case WM_CHAR:
      if (w >= 32 && w < 127 && g_in.ntyped < 31) g_in.typed[g_in.ntyped++] = (char)w;
      return 0;
    case WM_SYSKEYDOWN:
      if (w == VK_RETURN) { toggleFullscreen(h); return 0; }
      break;
    case WM_KEYDOWN:
      if (w == VK_BACK) g_in.back = true;
      if (l & (1 << 30)) return 0;
      if (w == VK_ESCAPE) g_in.esc = true;
      if (w == VK_F11) toggleFullscreen(h);
      if (w == VK_SPACE) g_in.ability = true;
      if (w == VK_RETURN) g_in.enter = true;
      if (w == 'F') g_in.hpPot = true;
      if (w == 'V') g_in.mpPot = true;
      if (w == 'G' || w == VK_RETURN) g_in.interact = true;
      if (w == 'Z') g_in.rotReset = true;
      if (w == 'X') g_in.takeAll = true;
      if (w == 'C') g_in.petSkill = true;
      if (w == 'R') g_in.haven = true;
      if (w == 'M') g_in.mapToggle = true;
      if (w == 'I' || w == 'T') g_in.autoToggle = true;
      if (w == VK_TAB) g_in.tab = true;
      if (w >= '1' && w <= '8') g_in.num = (int)(w - '0');
      return 0;
  }
  return DefWindowProcA(h, m, w, l);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
  SetProcessDPIAware();
  timeBeginPeriod(1);
  // keep the save next to the exe
  char exe[MAX_PATH]; GetModuleFileNameA(0, exe, MAX_PATH);
  char* slash = strrchr(exe, '\\'); if (slash) { *slash = 0; SetCurrentDirectoryA(exe); }
  WNDCLASSA wc = {};
  wc.style = CS_HREDRAW | CS_VREDRAW; wc.lpfnWndProc = wndProc; wc.hInstance = hi;
  wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION);
  wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); wc.lpszClassName = "realn";
  RegisterClassA(&wc);
  RECT rc = {0, 0, 1600, 900};
  AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
  HWND hwnd = CreateWindowA("realn", "REALN", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                            rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0);
  fontInit();
  initEnemyAttacks();
  sprInit();
  rendererInit(hi, hwnd);
  g_rng ^= GetTickCount() * 2654435761u; if (!g_rng) g_rng = 1;
  loadGame();
  audioInit();
  g.state = ST_TITLE;

  LARGE_INTEGER freq, last, now;
  QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&last);
  while (!g_quit) {
    MSG msg;
    while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
    if (g_quit) break;
    QueryPerformanceCounter(&now);
    float dt = (float)(now.QuadPart - last.QuadPart) / freq.QuadPart;
    last = now;
    if (dt > 0.05f) dt = 0.05f;

    RECT cr; GetClientRect(hwnd, &cr);
    float W = (float)(cr.right - cr.left), H = (float)(cr.bottom - cr.top);
    if (W < 1 || H < 1 || IsIconic(hwnd)) { Sleep(16); continue; }
    g_W = W; g_H = H; g_lp = std::max(1.0f, H / 360.0f);

    keepPointer(hwnd, g.state == ST_PLAY && !g.paused);
    POINT mp; GetCursorPos(&mp); ScreenToClient(hwnd, &mp);
    Input in = g_in;
    g_in = Input{};
    in.mouse = v2((float)mp.x, (float)mp.y);
    bool fg = GetForegroundWindow() == hwnd;
    in.move = v2(0, 0);
    if (fg) {
      if (GetAsyncKeyState('A') & 0x8000 || GetAsyncKeyState(VK_LEFT) & 0x8000) in.move.x -= 1;
      if (GetAsyncKeyState('D') & 0x8000 || GetAsyncKeyState(VK_RIGHT) & 0x8000) in.move.x += 1;
      if (GetAsyncKeyState('W') & 0x8000 || GetAsyncKeyState(VK_UP) & 0x8000) in.move.y -= 1;
      if (GetAsyncKeyState('S') & 0x8000 || GetAsyncKeyState(VK_DOWN) & 0x8000) in.move.y += 1;
      in.lDown = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
      in.shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
      if (GetAsyncKeyState(VK_SPACE) & 0x8000) in.ability = true;  // hold to keep casting
      if (GetAsyncKeyState('Q') & 0x8000) in.rotate -= 1;
      if (GetAsyncKeyState('E') & 0x8000) in.rotate += 1;
      // hold the middle mouse button and drag sideways to turn the view
      static int lastMx = 0; static bool mDrag = false;
      bool mid = (GetAsyncKeyState(VK_MBUTTON) & 0x8000) != 0;
      if (mid && mDrag) in.rotDrag = (mp.x - lastMx) * 0.006f;
      mDrag = mid; lastMx = mp.x;
    }

    VW.clear(); VO.clear();
    frame(dt, in);
    drawCursor(in.mouse);
    renderFrame(SHADOW_COL);   // the darkest palette colour
  }
  if (g.state == ST_PLAY) leaveToTitle();
  else saveGame();
  vkDeviceWaitIdle(R.dev);
  return 0;
}

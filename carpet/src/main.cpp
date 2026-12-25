// carpet: wizards on flying carpets reshaping a subdividing heightmap. Win32 window + raw mouse input.
#include "base.h"
#include "vk.h"
#include "game.h"

static Input g_in;
static bool g_captured = false, g_running = true, g_fullscreen = false;
static HWND g_hwnd;
static WINDOWPLACEMENT g_wp = {sizeof(WINDOWPLACEMENT)};

static void setCapture(bool on) {
  if (on == g_captured) return;
  g_captured = on;
  if (on) {
    RECT rc; GetClientRect(g_hwnd, &rc);
    POINT a = {rc.left, rc.top}, b = {rc.right, rc.bottom};
    ClientToScreen(g_hwnd, &a); ClientToScreen(g_hwnd, &b);
    RECT clip = {a.x, a.y, b.x, b.y};
    ClipCursor(&clip);
    while (ShowCursor(FALSE) >= 0) {}
  } else {
    ClipCursor(0);
    while (ShowCursor(TRUE) < 0) {}
  }
}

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

static void toggleFullscreen() {
  DWORD st = GetWindowLong(g_hwnd, GWL_STYLE);
  if (!g_fullscreen) {
    MONITORINFO mi = {sizeof(mi)};
    if (GetWindowPlacement(g_hwnd, &g_wp) && GetMonitorInfo(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
      SetWindowLong(g_hwnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW);
      SetWindowPos(g_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left,
                   mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
  } else {
    SetWindowLong(g_hwnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW);
    SetWindowPlacement(g_hwnd, &g_wp);
    SetWindowPos(g_hwnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
  }
  g_fullscreen = !g_fullscreen;
  R.dirty = true;
  if (g_captured) { g_captured = false; setCapture(true); }
}

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_CLOSE: g_running = false; return 0;
    case WM_SIZE: R.dirty = true; if (g_captured) { g_captured = false; setCapture(true); } return 0;
    case WM_KILLFOCUS:
      setCapture(false); memset(g_in.key, 0, sizeof g_in.key); g_in.lmb = g_in.rmb = false;
      if (g_state == ST_PLAY) g_state = ST_PAUSE;
      return 0;
    case WM_MOUSEMOVE: g_in.mx = (float)(short)LOWORD(l); g_in.my = (float)(short)HIWORD(l); return 0;
    case WM_INPUT: {
      RAWINPUT ri; UINT sz = sizeof(ri);
      if (GetRawInputData((HRAWINPUT)l, RID_INPUT, &ri, &sz, sizeof(RAWINPUTHEADER)) != (UINT)-1 && ri.header.dwType == RIM_TYPEMOUSE) {
        if (g_captured && !(ri.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) { g_in.mdx += ri.data.mouse.lLastX; g_in.mdy += ri.data.mouse.lLastY; }
      }
      break;
    }
    case WM_LBUTTONDOWN:
      g_in.mx = (float)(short)LOWORD(l); g_in.my = (float)(short)HIWORD(l);
      if (g_state == ST_PLAY && !g_captured) { setCapture(true); return 0; }
      g_in.lmb = true; g_in.lmbPressed = true; return 0;
    case WM_LBUTTONUP: g_in.lmb = false; return 0;
    case WM_RBUTTONDOWN: if (g_captured) g_in.rmb = true; return 0;
    case WM_RBUTTONUP: g_in.rmb = false; return 0;
    case WM_MOUSEWHEEL: g_in.wheel += GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1 : -1; return 0;
    case WM_SYSKEYDOWN:
      if (w == VK_RETURN) { toggleFullscreen(); return 0; }
      if (w == VK_F4) { g_running = false; return 0; }
      return 0;
    case WM_KEYDOWN:
      if (w < 256) { if (!g_in.key[w]) g_in.pressed[w] = true; g_in.key[w] = true; }
      if (w == VK_F11) toggleFullscreen();
      return 0;
    case WM_KEYUP: if (w < 256) g_in.key[w] = false; return 0;
  }
  return DefWindowProcA(h, m, w, l);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
  SetProcessDPIAware();
  timeBeginPeriod(1);
  WNDCLASSA wc = {};
  wc.style = CS_HREDRAW | CS_VREDRAW; wc.lpfnWndProc = wndProc; wc.hInstance = hi;
  wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "carpet";
  wc.hIcon = LoadIcon(0, IDI_APPLICATION);
  RegisterClassA(&wc);
  RECT r = {0, 0, 1600, 900};
  AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
  g_hwnd = CreateWindowA("carpet", "carpet - click to fly", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                         r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
  RAWINPUTDEVICE rid = {1, 2, 0, g_hwnd};
  RegisterRawInputDevices(&rid, 1, sizeof(rid));

  buildAtlas();
  rendererInit(hi, g_hwnd);
  audioInit();
  gameInit();

  LARGE_INTEGER freq, last, now;
  QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&last);
  while (g_running) {
    MSG msg;
    while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
    if (!g_running) break;
    QueryPerformanceCounter(&now);
    float dt = (float)(now.QuadPart - last.QuadPart) / freq.QuadPart;
    last = now;
    dt = clampf(dt, 0.0005f, 0.05f);
    if (IsIconic(g_hwnd)) { Sleep(20); continue; }
    if (g_state == ST_PLAY && !g_captured) { g_in.lmb = g_in.rmb = false; }
    int before = g_state;
    gameUpdate(g_in, dt);
    if (g_quit) break;
    // the mouse is only grabbed while flying
    if (g_state != ST_PLAY) setCapture(false);
    else if (before != ST_PLAY && GetForegroundWindow() == g_hwnd) setCapture(true);
    keepPointer(g_hwnd, g_captured);
    g_in.mdx = g_in.mdy = 0; g_in.wheel = 0; g_in.lmbPressed = false;
    memset(g_in.pressed, 0, sizeof g_in.pressed);
    float W = (float)std::max(1u, R.ext.width), H = (float)std::max(1u, R.ext.height);
    gameDraw(W, H);
    if (g_state == ST_PLAY && !g_captured) textC(W / 2, H * 0.45f, 30, "Click to fly", rgba(1, 1, 0.8f));
    renderFrame(g_sky, g_frame);
  }
  // stop the audio thread and the GPU before anything is torn down, then leave without running static destructors
  audioShutdown();
  vkDeviceWaitIdle(R.dev);
  ExitProcess(0);
  return 0;
}

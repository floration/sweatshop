// GLOBULAR - an incremental game in a petri dish.
// Win32 window/input/audio, Vulkan rendering, no external libraries.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <math.h>
#include <stdint.h>
#include <vector>
#include "vk.h"
#include "view.h"

static bool g_running = true, g_full = false;
static Mouse g_m;
static WINDOWPLACEMENT g_wp = {sizeof(WINDOWPLACEMENT)};
static char g_savePath[MAX_PATH] = "globular.sav";
static bool g_canSave = false;  // only once the real save has been loaded (never in screenshot mode)

// While the pointer is hidden (over the dish) it stays inside the window. Checked every frame: Windows drops the lock
// whenever another window pops up. The Windows calls go through a table so the self-check can run this same code
// without touching the real mouse.
struct PointerOs {
  bool (*focused)(HWND);  // in front and not minimised
  RECT (*client)(HWND);   // client area on the screen
  POINT (*pos)();
  BOOL (WINAPI *getClip)(RECT*);
  BOOL (WINAPI *setClip)(const RECT*);
};
static bool osFocused(HWND w) { return GetForegroundWindow() == w && !IsIconic(w); }
static RECT osClient(HWND w) { RECT r; GetClientRect(w, &r); MapWindowPoints(w, 0, (POINT*)&r, 2); return r; }
static POINT osPos() { POINT p = {-32000, -32000}; GetCursorPos(&p); return p; }
static PointerOs g_os = {osFocused, osClient, osPos, GetClipCursor, ClipCursor};
static bool g_locked = false;

static void keepPointer(HWND w, bool hidden) {
  RECT r = {}, c;
  if (hidden && !g_os.focused(w)) hidden = false;
  if (hidden) {
    r = g_os.client(w);
    // taking the lock needs the real pointer to be in here: after alt-tab the game's last known position is stale,
    // and locking on it would yank the pointer off the title bar
    if (!g_locked && !PtInRect(&r, g_os.pos())) hidden = false;
  }
  if (!hidden) { if (g_locked) g_os.setClip(0); g_locked = false; return; }
  if (!g_locked || !g_os.getClip(&c) || !EqualRect(&c, &r)) g_os.setClip(&r);
  g_locked = true;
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
    case WM_LBUTTONDOWN: g_m.l = true; g_m.lPressed = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: g_m.l = false; if (!g_m.r) ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_m.r = true; g_m.rPressed = true; SetCapture(h); return 0;
    case WM_RBUTTONUP: g_m.r = false; if (!g_m.l) ReleaseCapture(); return 0;
    case WM_CAPTURECHANGED: if ((HWND)l != h) { g_m.l = false; g_m.r = false; } return 0;
    case WM_KILLFOCUS: g_m.l = false; g_m.r = false; return 0;
    case WM_MOUSEMOVE: g_m.x = (short)LOWORD(l); g_m.y = (short)HIWORD(l); return 0;
    case WM_MOUSEWHEEL: g_m.wheel += (short)HIWORD(w) / 120.0f; return 0;
    case WM_SETCURSOR:
      if (LOWORD(l) == HTCLIENT) { SetCursor(ui.hideCursor && g_os.focused(h) ? 0 : LoadCursor(0, IDC_ARROW)); return TRUE; }
      break;
    case WM_SYSKEYDOWN:
      if (w == VK_RETURN) { if (!(l & (1 << 30))) toggleFullscreen(h); return 0; }
      break;
    case WM_ENDSESSION:
      if (w && g_canSave) { saveGame(G, g_savePath); g_running = false; }  // logging off or shutting down
      return 0;
    case WM_SYSCOMMAND:
      if ((w & 0xFFF0) == SC_KEYMENU) return 0;  // a bare Alt or F10 would freeze the loop in the menu
      break;
    case WM_SYSCHAR:
      if (w == '\r') return 0;  // no error ding on Alt+Enter
      break;
    case WM_KEYDOWN:
      if (l & (1 << 30)) return 0;
      if (w == VK_ESCAPE && g_full) toggleFullscreen(h);
      if (w == VK_F11) toggleFullscreen(h);
      if (w == 'M') g_mute = !g_mute;
      if (w >= '1' && w <= '5') {
        int t = (int)(w - '1');
        bool vis = t == TAB_AP || t == TAB_NOTES || (t == TAB_CAT && catTabVisible(G)) || (t == TAB_FO && foTabVisible(G)) ||
                   (t == TAB_STAR && starTabVisible(G));
        if (vis) ui.tab = t;
      }
      return 0;
  }
  return DefWindowProcA(h, m, w, l);
}

// ---------------------------------------------------------------- screenshot mode (build.bat, development only)
static void shotScenario(HWND hwnd, const char* dir) {
  PostPC pc;
  char path[MAX_PATH];
  auto fresh = [&]() {
    uint32_t seed = 4242;
    G = Game(); G.rng.s = seed;
    ui = UI(); g_parts.clear(); g_rings.clear(); g_pops.clear(); g_toasts.clear(); g_sched.clear(); g_stars.clear();
  };
  auto layoutNow = [&]() {
    RECT cr; GetClientRect(hwnd, &cr);
    doLayout((float)(cr.right - cr.left), (float)(cr.bottom - cr.top));
  };
  auto dishPt = [&](float x, float y, Mouse& m) { m.x = sx(x); m.y = sy(y); };
  auto sim = [&](float secs, Mouse m) {
    int n = (int)(secs * 60);
    for (int i = 0; i < n; i++) {
      MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
      layoutNow();
      Mouse mm = m; if (i > 0) mm.lPressed = false;
      frame(1.0f / 60.0f, mm, pc);
    }
  };
  auto shoot = [&](const char* name, Mouse m) {
    for (int i = 0; i < 3; i++) {
      MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
      layoutNow();
      Mouse mm = m; mm.lPressed = false;
      frame(1.0f / 60.0f, mm, pc);
      snprintf(path, MAX_PATH, "%s\\%s", dir, name);
      renderFrame(pc, i == 2 ? path : 0);
    }
  };
  g_mute = true;
  Mouse none; none.x = -10; none.y = -10;
  layoutNow();

  fresh();
  sim(0.5f, none); shoot("01_title.png", none);

  fresh();
  { Mouse m; dishPt(-150, 80, m); m.l = true; m.lPressed = true; sim(5, m); }
  G.ap[A_PIPETTE] = 3;
  { Mouse m; dishPt(-150, 80, m); m.l = true; sim(4, m); shoot("02_early.png", m); }

  fresh();
  G.ap[A_PIPETTE] = 14; G.ap[A_SQUEEZE] = 4; G.ap[A_PIGMENT] = 8; G.ap[A_TENSION] = 4; G.ap[A_FAT] = 2;
  G.ap[A_SWIRL] = 2; G.ap[A_HEAT] = 3; G.ap[A_CRIT] = 2; G.blooms = 3; G.pearls = 60; G.gloss = 3.2e6; G.runGloss = 5e6;
  G.lifeGloss = 5e6; G.tut = 5;
  sim(40, none);
  { Mouse m; dishPt(300, -200, m); m.r = true; sim(0.6f, m); Mouse h; h.x = L.px + 60; h.y = 200; shoot("03_mid.png", h); }

  fresh();
  G.fo[F_MERC] = G.fo[F_LUCI] = G.fo[F_ACID] = 1; G.distills = 3; G.essenceTotal = 30; G.essence = 4;
  G.ap[A_PIPETTE] = 20; G.ap[A_SQUEEZE] = 6; G.ap[A_FAT] = 3; G.ap[A_CRIT] = 4; G.ap[A_TENSION] = 6; G.ap[A_SWIRL] = 3;
  G.ap[A_SILVER] = 4; G.ap[A_GLOW] = 3; G.ap[A_ACIDP] = 2; G.cat[C_GILD] = 1; G.cat[C_ROD] = 1; G.cat[C_TWIN] = 1;
  G.blooms = 50; G.pearls = 900; G.gloss = 2e9; G.runGloss = 3e9; G.tut = 8;
  sim(30, none);
  G.mote.on = true; G.mote.x = -300; G.mote.y = -350; G.mote.t = 1; G.mote.life = 12; G.mote.vx = 20; G.mote.vy = 0;
  ui.tab = TAB_CAT;
  { Mouse m; dishPt(-100, 300, m); shoot("04_reagents.png", m); }

  fresh();
  G.runGloss = 5e12; G.gloss = 1e12; G.essence = 40; G.essenceTotal = 120; G.distills = 4; G.blooms = 900; G.tut = 7;
  G.fo[F_MERC] = 1; G.fo[F_FERMENT] = 3;
  G.ap[A_PIPETTE] = 20; G.ap[A_SQUEEZE] = 8; G.ap[A_FAT] = 4; G.ap[A_PIGMENT] = 20; G.ap[A_CRIT] = 6; G.ap[A_TENSION] = 8;
  sim(15, none);
  ui.tab = TAB_FO;
  { Mouse m; m.x = L.px + L.pw - 100; m.y = 160; shoot("05_distill.png", m); }

  fresh();
  for (int i = 0; i < F_N; i++) G.fo[i] = 1;
  G.distills = 12; G.essenceTotal = 400; G.coreMass = 2.4e5; G.blooms = 9000; G.obs = 0x3FFF; G.tut = 8;
  G.ap[A_PIPETTE] = 20; G.ap[A_SQUEEZE] = 8; G.ap[A_FAT] = 4; G.ap[A_PIGMENT] = 30; G.ap[A_CRIT] = 8; G.ap[A_TENSION] = 8;
  G.ap[A_SILVER] = 6; G.ap[A_SWIRL] = 4; G.ap[A_GRAV] = 2;
  sim(25, none);
  ui.tab = TAB_NOTES;
  { Mouse m; dishPt(500, 500, m); shoot("06_core.png", m); }

  fresh();
  G.ap[A_PIPETTE] = 6; G.ap[A_CRIT] = 0; G.tut = 8;
  sim(3, none);
  {
    Glob b = makeGlob(G, 100, -100, 23.0f, K_INK); b.age = 1; G.globs.push_back(b);
    Mouse m; dishPt(100, -100, m); m.l = true; m.lPressed = true;
    sim(0.2f, m);
    m.l = false; m.lPressed = false;
    sim(0.35f, m);
    shoot("07_bloom.png", m);
  }

  fresh();
  G.fo[F_CORE] = 1; G.coreMass = G.coreGoal * 0.999; G.ap[A_PIPETTE] = 20; G.ap[A_FAT] = 4; G.tut = 8;
  sim(8, none);
  G.coreMass = G.coreGoal;
  sim(14.5f, none);
  shoot("08_finale.png", none);

  // save/load round trip
  fresh();
  G.gloss = 123456.5; G.ap[A_PIGMENT] = 7; G.cat[C_NACRE] = 3; G.fo[F_FERMENT] = 2; G.obs = 5; G.coreMass = 77;
  G.con[N_DEEP] = 2; G.starPts = 4; G.trial = T_STILL; G.trialGoal = 5e12; G.trialsDone = 9;
  sim(2, none);
  size_t ng = G.globs.size();
  snprintf(path, MAX_PATH, "%s\\roundtrip.sav", dir);
  saveGame(G, path);
  Game g2;
  bool ok = loadGame(g2, path);
  snprintf(path, MAX_PATH, "%s\\roundtrip.txt", dir);
  FILE* f = fopen(path, "w");
  if (f) {
    fprintf(f, "load %d gloss %.3f/%.3f pig %d nacre %d ferment %d obs %u core %.1f globs %zu/%zu\n", ok, g2.gloss, G.gloss,
            g2.ap[A_PIGMENT], g2.cat[C_NACRE], g2.fo[F_FERMENT], g2.obs, g2.coreMass, g2.globs.size(), ng);
    fprintf(f, "deep %d stars %d trial %d goal %.3g done %u\n", g2.con[N_DEEP], g2.starPts, g2.trial, g2.trialGoal, g2.trialsDone);
    fclose(f);
  }
}

// ---------------------------------------------------------------- pointer lock check (part of screenshot mode)
// Runs the real frame() and keepPointer() against a pretend desktop. The real mouse is never locked or moved.
struct FakeOs { bool focus; RECT win, clip; POINT pos; int sets; };
static FakeOs g_fake;
static const RECT FAKE_DESK = {0, 0, 5000, 3000};
static bool fakeFocused(HWND) { return g_fake.focus; }
static RECT fakeClient(HWND) { return g_fake.win; }
static POINT fakePos() { return g_fake.pos; }
static BOOL WINAPI fakeGetClip(RECT* r) { *r = g_fake.clip; return TRUE; }
static BOOL WINAPI fakeSetClip(const RECT* r) { g_fake.clip = r ? *r : FAKE_DESK; g_fake.sets++; return TRUE; }

static void captureCheck(HWND hwnd, const char* dir) {
  char path[MAX_PATH];
  snprintf(path, MAX_PATH, "%s\\capture.txt", dir);
  FILE* f = fopen(path, "w");
  if (!f) return;
  PointerOs real = g_os;
  g_os = {fakeFocused, fakeClient, fakePos, fakeGetClip, fakeSetClip};
  g_locked = false;
  G = Game(); G.rng.s = 4242; ui = UI();
  RECT cr; GetClientRect(hwnd, &cr);
  doLayout((float)cr.right, (float)cr.bottom);
  g_fake.focus = true; g_fake.clip = FAKE_DESK; g_fake.sets = 0;
  g_fake.win = {100, 100, 100 + cr.right, 100 + cr.bottom};
  int bad = 0;
  PostPC pc;
  auto at = [&](float x, float y) {
    Mouse m; m.x = x; m.y = y;
    g_fake.pos = {(LONG)(g_fake.win.left + x), (LONG)(g_fake.win.top + y)};
    frame(1.0f / 60.0f, m, pc);
    keepPointer(hwnd, ui.hideCursor);
  };
  auto want = [&](const char* what, bool locked) {
    const RECT& e = locked ? g_fake.win : FAKE_DESK;
    bool ok = EqualRect(&g_fake.clip, &e) && g_locked == locked;
    if (!ok) bad++;
    fprintf(f, "%s  %s\n", ok ? "ok  " : "FAIL", what);
  };
  float dx = L.cx, dy = L.cy, px = L.px + 60, py = 200;
  at(px, py); want("free over the panel", false);
  at(dx, dy); want("locked over the dish", true);
  int n = g_fake.sets;
  at(dx + 5, dy);
  if (g_fake.sets != n) { bad++; fprintf(f, "FAIL  lock set again although nothing changed\n"); }
  g_fake.clip = FAKE_DESK; at(dx, dy); want("lock taken back after Windows dropped it", true);
  g_fake.win.left += 40; g_fake.win.right += 40; at(dx, dy); want("lock follows a moved window", true);
  g_fake.focus = false; at(dx, dy); want("released on alt-tab", false);
  g_fake.focus = true; g_fake.pos = {g_fake.win.left + 50, g_fake.win.top - 15};
  keepPointer(hwnd, ui.hideCursor); want("not grabbed off the title bar when coming back", false);
  at(dx, dy); want("locked again back over the dish", true);
  at(px, py); want("released on the way to the panel", false);
  at(dx, dy); keepPointer(hwnd, false); want("released when minimised or closing", false);
  at(dx, dy); G.ending = true; at(dx, dy); want("free during the finale", false);
  fprintf(f, bad ? "CAPTURE CHECK FAILED\n" : "CAPTURE CHECK OK\n");
  fclose(f);
  g_os = real; g_locked = false;
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
  SetProcessDPIAware();
  timeBeginPeriod(1);
  bool shots = cmd && strncmp(cmd, "--shots", 7) == 0;
  char shotDir[MAX_PATH] = "shots";
  if (shots) {
    const char* p = cmd + 7;
    while (*p == ' ') p++;
    if (*p) snprintf(shotDir, MAX_PATH, "%s", p);
  }
  {
    char exe[MAX_PATH];
    DWORD n = GetModuleFileNameA(0, exe, MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
      char* s = strrchr(exe, '\\');
      if (s) { s[1] = 0; snprintf(g_savePath, MAX_PATH, "%sglobular.sav", exe); }
    }
  }
  WNDCLASSA wc = {};
  wc.style = CS_HREDRAW | CS_VREDRAW; wc.lpfnWndProc = wndProc; wc.hInstance = hi;
  wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION);
  wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); wc.lpszClassName = "globular";
  RegisterClassA(&wc);
  RECT rc = {0, 0, shots ? 1280 : 1600, shots ? 720 : 900};
  AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
  HWND hwnd = CreateWindowA("globular", "GLOBULAR", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                            rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0);
  ShowWindow(hwnd, SW_SHOWNOACTIVATE);  // (the first ShowWindow can be overridden by the launcher's settings)
  if (!shots) { ShowWindow(hwnd, SW_SHOW); SetForegroundWindow(hwnd); }  // a screenshot run must not take the focus
  fontInit();
  rendererInit(hi, hwnd);
  audioInit();
  if (shots) {
    shotScenario(hwnd, shotDir);
    captureCheck(hwnd, shotDir);
    vkDeviceWaitIdle(R.dev);
    return 0;
  }
  G.rng.s ^= GetTickCount() * 2654435761u; if (!G.rng.s) G.rng.s = 1;
  if (loadGame(G, g_savePath)) {
    if (G.tut > 0 || G.totalDrips > 0) ui.titleFade = 0;
    if (G.offlineGain > 0) {
      char t[32]; fmtTime(G.offlineSecs, t, 32);
      toast(C_TEXT, "Welcome back. The dish dripped on for %s: +%s gloss", t, F(G.offlineGain));
    }
  }
  g_canSave = true;

  LARGE_INTEGER freq, last, now;
  QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&last);
  float saveT = 0;
  while (g_running) {
    MSG msg;
    while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
    if (!g_running) break;
    QueryPerformanceCounter(&now);
    float dt = (float)(now.QuadPart - last.QuadPart) / freq.QuadPart;
    last = now;
    if (dt > 0.1f) dt = 0.1f;
    if (dt < 0) dt = 0;

    // the PC slept (or the loop stalled) with the game open: pay the gap like time spent closed
    {
      long long nowW = (long long)time(0);
      if (G.savedAt > 0 && nowW > G.savedAt + 90) {
        double gain = grantOffline(G, (double)(nowW - G.savedAt));
        if (gain > 0) { char t[32]; fmtTime(G.offlineSecs, t, 32); toast(C_TEXT, "The dish dripped on for %s: +%s gloss", t, F(gain)); }
      }
      if (nowW > G.savedAt) G.savedAt = nowW;
    }
    RECT cr; GetClientRect(hwnd, &cr);
    float W = (float)(cr.right - cr.left), H = (float)(cr.bottom - cr.top);
    if (W < 1 || H < 1 || IsIconic(hwnd)) {
      // keep the dish alive while minimised (no drawing)
      keepPointer(hwnd, false);
      Mouse idle; idle.x = -10; idle.y = -10;
      PostPC pc;
      frame(dt, idle, pc);
      saveT += dt;
      if (saveT > 20) { saveT = 0; saveGame(G, g_savePath); }
      Sleep(16);
      continue;
    }
    doLayout(W, H);
    g_m.shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    Mouse m = g_m;
    g_m.lPressed = g_m.rPressed = false; g_m.wheel = 0;
    PostPC pc;
    frame(dt, m, pc);
    keepPointer(hwnd, ui.hideCursor);
    renderFrame(pc);

    saveT += dt;
    if (saveT > 20) { saveT = 0; saveGame(G, g_savePath); ui.savedT = 1.5f; }
  }
  keepPointer(hwnd, false);
  saveGame(G, g_savePath);
  vkDeviceWaitIdle(R.dev);
  return 0;
}

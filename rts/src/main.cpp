// rts - isometric real-time strategy on a 128x128 grid. Win32 window/input/audio, Vulkan rendering, no libraries.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <vector>
#include <algorithm>
#include "png.h"
#include "vk.h"
#include "assets.h"
#include "draw.h"
#include "audio.h"
#include "map.h"
#include "path.h"
#include "game.h"
#include "render.h"
#include "ui.h"

static bool g_running = true, g_full = false;
static WINDOWPLACEMENT g_wp = {sizeof(WINDOWPLACEMENT)};
static int g_rawX = 0, g_rawY = 0;
static bool g_lb = false, g_rb = false, g_mb = false;
static int g_wheelAcc = 0;
static bool g_keys[256], g_keyPressed[256];
static bool g_lbP, g_lbR, g_rbP, g_rbR, g_mbP;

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
    case WM_LBUTTONDOWN: g_lb = true; g_lbP = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: g_lb = false; g_lbR = true; if (!g_rb && !g_mb) ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_rb = true; g_rbP = true; SetCapture(h); return 0;
    case WM_RBUTTONUP: g_rb = false; g_rbR = true; if (!g_lb && !g_mb) ReleaseCapture(); return 0;
    case WM_MBUTTONDOWN: g_mb = true; g_mbP = true; SetCapture(h); return 0;
    case WM_MBUTTONUP: g_mb = false; if (!g_lb && !g_rb) ReleaseCapture(); return 0;
    case WM_MOUSEMOVE: g_rawX = (short)LOWORD(l); g_rawY = (short)HIWORD(l); return 0;
    case WM_MOUSEWHEEL: g_wheelAcc += GET_WHEEL_DELTA_WPARAM(w); return 0;
    case WM_KILLFOCUS: g_lb = g_rb = g_mb = false; memset(g_keys, 0, sizeof g_keys); return 0;
    case WM_CONTEXTMENU: return 0;
    case WM_SETCURSOR:
      if (LOWORD(l) == HTCLIENT) { SetCursor(0); return TRUE; }
      break;
    case WM_SYSKEYDOWN:
      if (w == VK_RETURN) { toggleFullscreen(h); return 0; }
      if (w == VK_F10) return 0;
      break;
    case WM_KEYDOWN:
      if (w == VK_F11) { toggleFullscreen(h); return 0; }
      if (w < 256) { if (!(l & (1 << 30))) g_keyPressed[w] = true; g_keys[w] = true; }
      return 0;
    case WM_KEYUP:
      if (w < 256) g_keys[w] = false;
      return 0;
  }
  return DefWindowProcA(h, m, w, l);
}

static void startGame(uint32_t seed) {
  newGame(seed);
  g_sel.clear();
  for (auto& g : g_groups) g.clear();
  g_mode = MODE_NONE;
  uploadMinimap();
}

static void frameDraw() {
  V.clear();
  drawWorld();
  drawHud();
}

// --shots: headless test run. Plays a scripted bit of game, saves pictures to test_results\ and logs pathing numbers.
static int runShots() {
  CreateDirectoryA("test_results", 0);
  FILE* log = fopen("test_results\\log.txt", "w");
  startGame(1234);
  std::vector<u32> img;
  auto shot = [&](const char* name) {
    frameDraw(); renderToMemory(img);
    char p[128]; sprintf(p, "test_results\\%s.png", name); pngWrite(p, img.data(), VW, VH);
  };
  I.inside = false;
  shot("01_start");
  // select the starting army and send it far across the map
  for (int i = 0; i < (int)U.size(); i++) if (U[i].team == 0 && isMobile(U[i])) g_sel.push_back(i);
  float tx = 64, ty = 64;
  issueGroupOrder(g_sel, O_MOVE, tx, ty, -1, false);
  // spacing while running: each moving soldier's distance to his nearest group mate, sampled 4 times a second
  int spSamples = 0, spStacked = 0, spEnd = 0; double spSum = 0;
  auto sampleSpacing = [&]() {
    for (int a : g_sel) {
      if (!U[a].alive || !U[a].moving) continue;
      float nn = 1e9f;
      for (int b : g_sel) if (b != a && U[b].alive) nn = fminf(nn, hypotf(U[a].x - U[b].x, U[a].y - U[b].y));
      if (nn > 1e8f) continue;
      spSamples++; spSum += nn; if (nn < 0.2f) { spStacked++; if (remainingPath(U[a]) < 2.5f) spEnd++; }
    }
  };
  for (int k = 0; k < 60 * 3; k++) { simTick(1 / 60.0f); if (k % 15 == 0) sampleSpacing(); }
  g_debug = true;
  {
    float cx = 0, cy = 0; for (int id : g_sel) { cx += U[id].x; cy += U[id].y; }
    centerOn(cx / g_sel.size(), cy / g_sel.size());
  }
  shot("02_moving_debug");
  int steps = 0;
  for (; steps < 60 * 60; steps++) {
    simTick(1 / 60.0f);
    if (steps % 15 == 0) sampleSpacing();
    bool all = true;
    for (int id : g_sel) if (U[id].alive && (U[id].moving || !U[id].orders.empty())) all = false;
    if (all) break;
  }
  float cx = 0, cy = 0, furthest = 0; int n = 0;
  for (int id : g_sel) if (U[id].alive) { cx += U[id].x; cy += U[id].y; n++; furthest = fmaxf(furthest, hypotf(U[id].x - tx, U[id].y - ty)); }
  fprintf(log, "group move: %d units arrived after %.1f s, furthest %.2f cells from the click\n", n, steps / 60.0f, furthest);
  for (int id : g_sel) {
    Unit& u = U[id];
    if (u.alive && (u.moving || !u.orders.empty()))
      fprintf(log, "  still going: %.2f,%.2f moving %d path %d/%d goal %.2f,%.2f orders %d started %d\n", u.x, u.y, u.moving, u.pi, (int)u.path.size(), u.gx, u.gy, (int)u.orders.size(), u.orderStarted);
  }
  fprintf(log, "spacing on the run: nearest mate %.2f cells on average, %d of %d samples stacked (< 0.2), %d of those in the last steps onto the slots\n", spSamples ? spSum / spSamples : 0.0, spStacked, spSamples, spEnd);
  fprintf(log, "A*: %d searches, %d nodes expanded, %.2f ms total\n", g_pstat.searches, g_pstat.expanded, g_pstat.ms);
  {
    std::vector<int> per(MN, 0); int maxPer = 0, onSlot = 0, cellsUsed = 0;
    for (int id : g_sel) {
      Unit& u = U[id];
      if (!u.alive) continue;
      int c = cidx((int)floorf(u.x), (int)floorf(u.y));
      if (++per[c] == 1) cellsUsed++;
      maxPer = std::max(maxPer, per[c]);
      if (u.resSlot >= 0) { P2 p = slotPos(u.resCell, u.resSlot); if (hypotf(p.x - u.x, p.y - u.y) < 0.05f) onSlot++; }
    }
    fprintf(log, "tile stacking: %d units on %d tiles, most in one tile %d, %d standing on their slot\n", n, cellsUsed, maxPer, onSlot);
  }
  if (n) centerOn(cx / n, cy / n);
  g_debug = false;
  shot("03_arrived");
  g_zoom = 0.5f; clampCamera(); shot("04_zoom_out");
  g_zoom = 2; clampCamera(); shot("05_zoom_in");
  g_zoom = 1;
  // a fight: attack-move into the nearest camp
  int camp = -1; float cd = 1e9f;
  for (int i = 0; i < (int)U.size(); i++) if (U[i].alive && U[i].ai == 1) { float d = hypotf(U[i].x - cx / n, U[i].y - cy / n); if (d < cd) { cd = d; camp = i; } }
  if (camp >= 0) {
    issueGroupOrder(g_sel, O_AMOVE, U[camp].x, U[camp].y, -1, false);
    int firstDeath = -1;
    for (int k = 0; k < 60 * 40; k++) {
      simTick(1 / 60.0f);
      if (firstDeath < 0 && !g_corpses.empty()) firstDeath = k;
      if (firstDeath >= 0 && k == firstDeath + 4) {  // close up on the first man down, mid-fight
        centerOn(g_corpses[0].x, g_corpses[0].y); g_zoom = 2; clampCamera();
        shot("06a_fight_close"); g_zoom = 1;
      }
    }
    float fx = 0, fy = 0; int m = 0;
    for (int id : g_sel) if (U[id].alive) { fx += U[id].x; fy += U[id].y; m++; }
    if (m) centerOn(fx / m, fy / m);
    fprintf(log, "after attacking camp: %d of %d alive, kills %d\n", m, n, G.kills);
    shot("06_fight");
  }
  centerOn(M.px + 1.0f, M.py + 1.0f);
  g_sel.clear(); g_sel.push_back(G.barracks);
  g_help = true; shot("07_help"); g_help = false;
  int bad = 0;
  for (auto& u : U) if (u.alive && isMobile(u) && !passable((int)u.x, (int)u.y)) bad++;
  fprintf(log, "units standing inside blocked cells: %d\n", bad);
  {
    // on-screen running speed in each direction (pixels per second at zoom 1)
    const char* nm[4] = {"right", "down", "down-right", "up-left"};
    const float DXY[4][2] = {{1, -1}, {1, 1}, {1, 0}, {-1, 0}};
    fprintf(log, "screen speed px/s:");
    for (int k = 0; k < 4; k++) {
      Unit t = U[0];
      t.team = 0; t.type = UT_TROOPER; t.alive = true; t.group = -999; t.x = 64.5f; t.y = 64.5f;
      t.path = {{64.5f + DXY[k][0] * 20, 64.5f + DXY[k][1] * 20}}; t.pi = 0; t.moving = true; t.needPath = false;
      U.push_back(t);
      int id = (int)U.size() - 1;
      steer(id, 0.5f);
      float px = isoLen(U[id].x - 64.5f, U[id].y - 64.5f) * 45.254834f / 0.5f;
      U.pop_back();
      fprintf(log, " %s %.0f", nm[k], px);
    }
    fprintf(log, "\n");
  }
  for (int t = 0; t < 3; t++) fprintf(log, "%s sprite: %d px tall, %d px wide\n", UT[t].name, g_sprH[t], g_sprW[t]);
  // sprite sheet at 3x: each action of the trooper (rows), then every type and team idle in all 8 facings
  V.clear();
  rect(0, 0, (float)VW, (float)VH, rgba(96, 112, 70));
  for (int act = 0; act < ACT_COUNT; act++)
    for (int f = 0; f < ACT_FRAMES[act]; f++) {
      const USpr& s = g_usp[0][0][act][1][f];
      float fx = 30 + f * 52.0f, fy = 40 + act * 52.0f;
      spriteWH(s.s, fx + s.ox * 3, fy + s.oy * 3, s.s.w * 3.0f, s.s.h * 3.0f, 0xffffffffu, 1);
    }
  for (int team = 0; team < 2; team++)
    for (int t = 0; t < 3; t++)
      for (int d = 0; d < 8; d++) {
        const USpr& s = g_usp[team][t][ACT_IDLE][d][0];
        float fx = 350 + d * 34.0f, fy = 40 + (team * 3 + t) * 52.0f;
        spriteWH(s.s, fx + s.ox * 2, fy + s.oy * 2, s.s.w * 2.0f, s.s.h * 2.0f, 0xffffffffu, 1);
      }
  renderToMemory(img); pngWrite("test_results\\08_sprites.png", img.data(), VW, VH);
  fclose(log);
  return 0;
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
  SetProcessDPIAware();
  timeBeginPeriod(1);
  bool shots = cmd && strstr(cmd, "--shots");
  WNDCLASSA wc = {};
  wc.style = CS_HREDRAW | CS_VREDRAW; wc.lpfnWndProc = wndProc; wc.hInstance = hi;
  wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION);
  wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); wc.lpszClassName = "rts";
  RegisterClassA(&wc);
  RECT rc = {0, 0, 1280, 720};
  AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
  HWND hwnd = CreateWindowA("rts", "rts", WS_OVERLAPPEDWINDOW | (shots ? 0 : WS_VISIBLE), CW_USEDEFAULT, CW_USEDEFAULT,
                            rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0);
  rendererInit(hi, hwnd, shots);
  assetsInit();
  if (shots) return runShots();
  audioInit();
  startGame(GetTickCount() | 1);

  LARGE_INTEGER freq, last, now;
  QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&last);
  double acc = 0;
  while (g_running) {
    MSG msg;
    while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
    if (!g_running) break;
    QueryPerformanceCounter(&now);
    float dt = (float)(now.QuadPart - last.QuadPart) / freq.QuadPart;
    last = now;
    if (dt > 0.1f) dt = 0.1f;

    RECT cr; GetClientRect(hwnd, &cr);
    float W = (float)(cr.right - cr.left), H = (float)(cr.bottom - cr.top);
    if (W < 1 || H < 1 || IsIconic(hwnd)) { Sleep(16); continue; }
    // mailbox presents run uncapped: keep it to ~360 fps so the GPU isn't spinning for nothing
    {
      static LARGE_INTEGER prev = {};
      for (;;) {
        LARGE_INTEGER t; QueryPerformanceCounter(&t);
        double ms = (t.QuadPart - prev.QuadPart) * 1000.0 / freq.QuadPart;
        if (ms >= 2.7) { prev = t; break; }
        if (ms < 1.8) Sleep(1);
      }
    }
    waitFrame();
    // read the mouse as late as possible, straight from the OS
    float ox, oy, s; viewRect(W, H, ox, oy, s);
    POINT cp; GetCursorPos(&cp); ScreenToClient(hwnd, &cp);
    I.inside = cp.x >= 0 && cp.y >= 0 && cp.x < W && cp.y < H;
    I.focus = GetForegroundWindow() == hwnd;
    if (I.inside) { g_rawX = cp.x; g_rawY = cp.y; }
    I.mx = fmaxf(0, fminf(VW - 1, (g_rawX - ox) / s)); I.my = fmaxf(0, fminf(VH - 1, (g_rawY - oy) / s));
    I.lb = g_lb; I.rb = g_rb; I.mb = g_mb; I.lbP = g_lbP; I.lbR = g_lbR; I.rbP = g_rbP; I.rbR = g_rbR; I.mbP = g_mbP;
    I.wheel = g_wheelAcc / 120; g_wheelAcc -= I.wheel * 120;
    memcpy(I.key, g_keys, sizeof g_keys); memcpy(I.keyP, g_keyPressed, sizeof g_keyPressed);
    I.key[VK_SHIFT] = GetKeyState(VK_SHIFT) < 0; I.key[VK_CONTROL] = GetKeyState(VK_CONTROL) < 0;
    g_lbP = g_lbR = g_rbP = g_rbR = g_mbP = false; memset(g_keyPressed, 0, sizeof g_keyPressed);

    handleInput(dt);
    if (g_quit) break;
    if (g_newMap) { g_newMap = false; startGame(GetTickCount() | 1); }
    if (!g_paused) {
      acc += dt;
      int n = 0;
      while (acc >= 1 / 60.0 && n < 6) { simTick(1 / 60.0f); acc -= 1 / 60.0; n++; }
      if (n == 6) acc = 0;
    }
    frameDraw();
    renderFrame();
  }
  vkDeviceWaitIdle(R.dev);
  return 0;
}

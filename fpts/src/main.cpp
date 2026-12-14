// FPTS: a pocketful of minigames. Pick a category, pick a game, play. Windows + Vulkan, no libraries.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "vk.h"
#include "audio.h"
#include "core.h"
#include "games_levels.h"
#include "games_score.h"
#include "games_reflex.h"
#include "games_casino.h"
#include "games_other.h"

static HWND g_hwnd;
static bool g_quit = false, g_full = false;
static WINDOWPLACEMENT g_wp = {sizeof(g_wp)};
static float g_pxX, g_pxY;  // mouse in window pixels
static bool g_mdown, g_mpress, g_mrel, g_rdown, g_rpress;

static void toggleFull() {
  DWORD st = GetWindowLong(g_hwnd, GWL_STYLE);
  if (!g_full) {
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
  g_full = !g_full;
  R.dirty = true;
}

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: R.dirty = true; return 0;
    case WM_MOUSEMOVE: g_pxX = (float)(short)LOWORD(l); g_pxY = (float)(short)HIWORD(l); return 0;
    case WM_LBUTTONDOWN: g_mdown = true; g_mpress = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: g_mdown = false; g_mrel = true; if (!g_rdown) ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_rdown = true; g_rpress = true; SetCapture(h); return 0;
    case WM_RBUTTONUP: g_rdown = false; if (!g_mdown) ReleaseCapture(); return 0;
    case WM_MOUSEWHEEL: M.wheel += (short)HIWORD(w) / 120.0f; return 0;
    case WM_SYSKEYDOWN:
      if (w == VK_RETURN) { toggleFull(); return 0; }
      break;
    case WM_KEYDOWN:
      if (w < 256) { if (!(l & (1 << 30))) g_kp[w] = true; g_kd[w] = true; }
      if (w == VK_F11) toggleFull();
      return 0;
    case WM_KEYUP: if (w < 256) g_kd[w] = false; return 0;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(LoadCursor(0, IDC_ARROW)); return TRUE; } break;
  }
  return DefWindowProcA(h, m, w, l);
}

// ---- screens ----
static int g_cat = 0;
static float g_stateT = 0;

static void startGame(int gi, int level) {
  g_cur = gi; g_level = level; g_parts.clear(); g_pops.clear();
  games()[gi].start(level);
  g_state = ST_PLAY; g_stateT = 0;
}
static void wrapText(float x, float y, float w, const char* s, float size, Col c, int align = 1) {
  char line[256]; int ln = 0; const char* p = s; float lh = size * 1.3f;
  while (*p) {
    const char* q = p; int best = -1; char buf[256];
    int n = 0;
    while (*q && n < 250) { buf[n++] = *q; buf[n] = 0; if (*q == ' ' || !q[1]) { if (textW(buf, size) <= w) best = n; else break; } q++; }
    if (best < 0) best = n;
    memcpy(line, p, best); line[best] = 0;
    while (best > 0 && line[best - 1] == ' ') line[--best] = 0;
    textS(x, y + ln * lh, line, size, c, align);
    p += strlen(line); while (*p == ' ') p++; ln++;
    if (ln > 12) break;
  }
}
static const char* bestStr(int gi) {
  const GameDef& g = games()[gi];
  float b = g_save.best[gi];
  if (g.best == B_LEVEL) return g_save.best[gi] >= 1 ? fmt("ALL %d CLEARED", g.maxLevel) : fmt("LEVEL %d / %d", g_save.lvl[gi], g.maxLevel);
  if (g.best == B_COINS) return fmt("COINS %d", g_save.coins);
  if (g.best == B_NONE) return "JUST FOR FUN";
  if (b <= 0) return "BEST  -";
  return fmt("BEST  %s", scoreStr(gi, b));
}

static void drawLogo(float cx, float y) {
  const char* L = "FPTS";
  static const unsigned lc[4] = {0xE8483B, 0xE0A21C, 0x3FA34D, 0x2F8FE0};
  float x = cx - 2 * 74 + 37;
  for (int i = 0; i < 4; i++) {
    float b = sinf(g_time * 3 + i * 0.7f) * 6;
    char s[2] = {L[i], 0};
    panel(x + i * 74 - 33, y + b, 66, 72, 16, hexc(lc[i]), 7);
    text(x + i * 74, y + b + 2, s, 62, WHITE, 1, 0.12f);
  }
}

static void menuScreen() {
  Col cc = hexc(CAT_COL[g_cat]);
  bgPattern(shade(cc, 0.55f), shade(cc, 0.65f), 18);
  drawLogo(LW / 2, 22);
  textS(LW / 2, 108, "a pocketful of minigames", 24, INK, 1);
  if (g_kp[VK_LEFT]) { g_cat = (g_cat + NCAT - 1) % NCAT; sClick(); }
  if (g_kp[VK_RIGHT]) { g_cat = (g_cat + 1) % NCAT; sClick(); }
  // category tabs
  float tw = 172, tx = (LW - NCAT * tw - (NCAT - 1) * 8) / 2;
  for (int c = 0; c < NCAT; c++) {
    float x = tx + c * (tw + 8), y = 152 + (c == g_cat ? 0 : 8);
    bool hov = inRect(M.x, M.y, x, y, tw, 52);
    Col col = hexc(CAT_COL[c]);
    if (c != g_cat) col = mixc(col, rgba(0.6f, 0.6f, 0.65f), hov ? 0.2f : 0.45f);
    rbox(x, y + 6, tw, 60, 16, shade(col, -0.4f));
    rbox(x, y, tw, 60, 16, col);
    textS(x + tw / 2, y + 14, CAT_NAME[c], 28, WHITE, 1);
    if (hov && M.pressed && c != g_cat) { g_cat = c; sClick(); }
  }
  rbox(20, 212, LW - 40, 440, 24, hexc(CAT_COL[g_cat]));
  rbox(28, 220, LW - 56, 424, 18, shade(hexc(CAT_COL[g_cat]), 0.75f));
  // game tiles for this category
  std::vector<int> list;
  for (int i = 0; i < (int)games().size(); i++) if (games()[i].cat == g_cat) list.push_back(i);
  for (int k = 0; k < (int)list.size(); k++) {
    int gi = list[k]; const GameDef& g = games()[gi];
    float x = 48 + (k % 2) * 440, y = 238 + (k / 2) * 200, w = 424, h = 184;
    bool hov = inRect(M.x, M.y, x, y, w, h);
    float lift = hov ? 4 : 0;
    rbox(x, y + 8, w, h, 20, shade(hexc(g.col), -0.45f));
    rbox(x, y - lift, w, h, 20, hov ? shade(hexc(g.col), 0.12f) : hexc(g.col));
    rbox(x + 6, y - lift + 6, w - 12, 50, 14, withA(WHITE, 0.12f));
    disc(x + 92, y - lift + h / 2, 72, withA(WHITE, 0.92f));
    g.icon(x + 92, y - lift + h / 2, 52);
    textS(x + 180, y - lift + 40, g.name, 34, WHITE);
    text(x + 182, y - lift + 92, bestStr(gi), 22, withA(WHITE, 0.85f));
    if (g.best == B_LEVEL) {
      float fr = g_save.best[gi] >= 1 ? 1 : (g_save.lvl[gi] - 1) / (float)g.maxLevel;
      rbox(x + 182, y - lift + 128, 210, 12, 6, withA(BLACK, 0.3f));
      if (fr > 0) rbox(x + 182, y - lift + 128, 210 * fr, 12, 6, hexc(0xFFE066));
    } else if (g_save.played[gi] == 0 && g.best != B_COINS && g.best != B_NONE) {
      rbox(x + w - 84, y - lift + 12, 70, 30, 10, hexc(0xFFE066)); text(x + w - 49, y - lift + 15, "NEW", 22, INK, 1, 0.1f);
    }
    if (hov && M.pressed) { g_cur = gi; g_level = g.best == B_LEVEL ? g_save.lvl[gi] : 1; g_state = ST_INTRO; g_stateT = 0; sGood(); }
  }
  // footer
  coinIcon(44, 688, 16);
  textS(68, 670, fmt("%d", g_save.coins), 30, hexc(0xFFE066));
  textS(LW / 2, 674, "Arrow keys or click to switch category", 22, withA(INK, 0.75f), 1);
  if (button(LW - 140, 664, 120, 46, "QUIT", hexc(0x6C757D), true, 24)) g_quit = true;
  if (g_kp[VK_ESCAPE]) g_quit = true;
}

static void introScreen() {
  const GameDef& g = games()[g_cur];
  Col cc = hexc(g.col);
  bgPattern(shade(cc, 0.5f), shade(cc, 0.6f), 18);
  float py = 40 + (1 - backOut(g_stateT / 0.3f)) * 400;
  panel(80, py, 800, 620, 30, cc, 10);
  rbox(92, py + 12, 776, 596, 22, shade(cc, 0.82f));
  disc(200, py + 120, 86, WHITE);
  g.icon(200, py + 120, 64);
  text(310, py + 60, CAT_NAME[g.cat], 24, shade(cc, -0.2f), 0, 0.08f);
  text(310, py + 90, g.name, 56, INK, 0, 0.1f);
  text(312, py + 162, bestStr(g_cur), 26, shade(cc, -0.3f), 0, 0.05f);
  wrapText(480, py + 236, 700, g.how, 26, INK);
  bool canPlay = true;
  if (g.best == B_LEVEL) {
    int maxU = g_save.best[g_cur] >= 1 ? g.maxLevel : g_save.lvl[g_cur];
    float bw = 56, gap = 10;
    int cols = 10; float gx = 480 - (cols * bw + (cols - 1) * gap) / 2;
    for (int i = 1; i <= g.maxLevel; i++) {
      float x = gx + ((i - 1) % cols) * (bw + gap), y = py + 380 + ((i - 1) / cols) * 56;
      bool unl = i <= maxU, sel = i == g_level;
      if (sel) rbox(x - 4, y - 4, bw + 8, 52, 12, INK);
      if (button(x, y, bw, 44, unl ? fmt("%d", i) : "-", unl ? (i < maxU || g_save.best[g_cur] >= 1 ? hexc(0x3FA34D) : hexc(0xE0A21C)) : hexc(0x999999), unl, 22)) g_level = i;
    }
  }
  if (button(130, py + 540, 200, 60, "BACK", hexc(0x6C757D)) || g_kp[VK_ESCAPE]) { g_state = ST_MENU; return; }
  if (canPlay && (button(630, py + 540, 220, 64, g.best == B_LEVEL ? fmt("PLAY %d", g_level) : "PLAY", hexc(0xE0A21C)) || g_kp[VK_RETURN] || g_kp[VK_SPACE]))
    startGame(g_cur, g_level);
}

static void overlayDim(float k) { rectF(0, 0, LW, LH, rgba(0.05f, 0.04f, 0.1f, 0.6f * k)); }

static void pauseScreen() {
  overlayDim(1);
  panel(280, 170, 400, 380, 28, hexc(0x3D3A50), 8);
  textS(LW / 2, 200, "PAUSED", 54, WHITE, 1);
  if (button(340, 290, 280, 62, "RESUME", hexc(0x3FA34D)) || g_kp[VK_ESCAPE]) { g_state = ST_PLAY; return; }
  if (button(340, 370, 280, 62, "RESTART", hexc(0xE0A21C))) { startGame(g_cur, g_level); return; }
  if (button(340, 450, 280, 62, "MENU", hexc(0x6C757D))) { g_state = ST_INTRO; g_stateT = 1; }
}

static void resultScreen() {
  const GameDef& g = games()[g_cur];
  float k = ease(g_resT / 0.3f);
  overlayDim(k);
  float py = 130 + (1 - backOut(g_resT / 0.35f)) * 500;
  Col cc = g_result == R_CLEAR ? hexc(0x3FA34D) : g_result == R_FAIL ? hexc(0xC0392B) : hexc(g.col);
  panel(200, py, 560, 440, 28, cc, 8);
  rbox(212, py + 12, 536, 416, 20, shade(cc, 0.82f));
  const char* title = g_result == R_CLEAR ? "CLEAR!" : g_result == R_FAIL ? "TRY AGAIN" : "GAME OVER";
  text(LW / 2, py + 30, title, 60, shade(cc, -0.2f), 1, 0.12f);
  if (g_resMsg[0]) text(LW / 2, py + 112, g_resMsg, 26, INK, 1, 0.04f);
  if (g_result == R_OVER) {
    if (g.best == B_LOW && g_resScore <= 0) text(LW / 2, py + 170, "-", 72, INK, 1, 0.1f);
    else text(LW / 2, py + 160, scoreStr(g_cur, g_resScore), 72, INK, 1, 0.12f);
    text(LW / 2, py + 256, bestStr(g_cur), 28, shade(cc, -0.3f), 1, 0.06f);
    if (g_newBest) { float s = 1 + 0.08f * sinf(g_time * 8); text(LW / 2, py + 296, "NEW BEST!", 34 * s, hexc(0xE0A21C), 1, 0.12f); if (fmodf(g_time, 0.15f) < 0.02f) burst(frange(260, 700), py + 60, hexc(0xFFD43B), 3, 200, 5, 1); }
  } else {
    text(LW / 2, py + 170, fmt("LEVEL %d", g_level), 54, INK, 1, 0.1f);
    if (g_result == R_CLEAR && g_newBest && g_level < g.maxLevel) text(LW / 2, py + 250, fmt("LEVEL %d UNLOCKED", g_level + 1), 30, hexc(0xE0A21C), 1, 0.1f);
    if (g_result == R_CLEAR && g_level >= g.maxLevel) text(LW / 2, py + 250, "ALL LEVELS CLEARED!", 30, hexc(0xE0A21C), 1, 0.1f);
  }
  bool live = g_resT > 0.45f;
  bool next = g_result == R_CLEAR && g_level < g.maxLevel;
  if (button(240, py + 340, 150, 62, "MENU", hexc(0x6C757D), live) || (live && g_kp[VK_ESCAPE])) { g_state = ST_INTRO; g_stateT = 1; if (next) g_level++; return; }
  if (button(next ? 405 : 570, py + 340, 150, 62, "RETRY", hexc(0xE0A21C), live, 26) || (live && !next && (g_kp[VK_RETURN] || g_kp[VK_SPACE]))) { startGame(g_cur, g_level); return; }
  if (next && (button(570, py + 340, 150, 62, "NEXT", hexc(0x3FA34D), live) || (live && (g_kp[VK_RETURN] || g_kp[VK_SPACE])))) { startGame(g_cur, g_level + 1); return; }
}

static void frame(float dt) {
  g_time += dt; g_stateT += dt;
  VB.clear(); g_clips.clear();
  g_music = g_state == ST_MENU || g_state == ST_INTRO;
  if (g_state == ST_MENU) menuScreen();
  else if (g_state == ST_INTRO) introScreen();
  else {
    // the game always draws; when paused or showing results it gets no time and no input
    if (g_state == ST_PLAY && g_kp[VK_ESCAPE]) {
      g_kp[VK_ESCAPE] = false;
      const GameDef& g = games()[g_cur];
      if (g.cat == CAT_CASINO || g.best == B_NONE) { g_state = ST_INTRO; g_stateT = 1; introScreen(); return; }
      g_state = ST_PAUSE; M.pressed = false;
    }
    bool frozen = g_state != ST_PLAY;
    Mouse saved = M; bool kp[256]; memcpy(kp, g_kp, sizeof kp);
    if (frozen) { M.pressed = M.released = M.down = M.rpressed = M.rdown = false; memset(g_kp, 0, sizeof g_kp); }
    int st0 = g_state;
    games()[g_cur].tick(frozen ? 0 : dt);
    if (!frozen || g_state == ST_RESULT) fxTick(dt);
    fxDraw();
    M = saved; memcpy(g_kp, kp, sizeof kp);
    if (g_state == ST_RESULT) {
      // the click that ended the game must not also press a result button
      if (st0 == ST_PLAY) { M.pressed = false; memset(g_kp, 0, sizeof g_kp); }
      g_resT += dt; resultScreen();
    } else if (g_state == ST_PAUSE) pauseScreen();
  }
  if (g_state == ST_MENU || g_state == ST_INTRO) { fxTick(dt); fxDraw(); }
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
  SetProcessDPIAware();
  timeBeginPeriod(1);
  saveLoad();
  fontInit();
  WNDCLASSA wc = {};
  wc.style = CS_HREDRAW | CS_VREDRAW; wc.lpfnWndProc = wndProc; wc.hInstance = hi;
  wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "fpts"; wc.hIcon = LoadIcon(0, IDI_APPLICATION);
  RegisterClassA(&wc);
  int sh = GetSystemMetrics(SM_CYSCREEN);
  int ch = sh >= 1000 ? 840 : 600, cw = ch * 4 / 3;
  RECT rc = {0, 0, cw, ch};
  AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
  g_hwnd = CreateWindowA("fpts", "FPTS - a pocketful of minigames", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                         rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0);
  rendererInit(hi, g_hwnd);
  audioInit();
  g_rs ^= GetTickCount() * 2654435761u; if (!g_rs) g_rs = 1;

  LARGE_INTEGER freq, last, now;
  QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&last);
  while (!g_quit) {
    MSG msg;
    while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
    if (g_quit) break;
    if (IsIconic(g_hwnd)) { Sleep(30); QueryPerformanceCounter(&last); continue; }
    QueryPerformanceCounter(&now);
    float dt = (float)(now.QuadPart - last.QuadPart) / freq.QuadPart; last = now;
    if (dt > 0.05f) dt = 0.05f;
    // canvas fit
    RECT cr; GetClientRect(g_hwnd, &cr);
    float W = (float)(cr.right - cr.left), H = (float)(cr.bottom - cr.top);
    if (R.ext.width) { W = (float)R.ext.width; H = (float)R.ext.height; }
    g_S = fminf(W / LW, H / LH); g_ox = (W - LW * g_S) * 0.5f; g_oy = (H - LH * g_S) * 0.5f;
    if (g_S <= 0) g_S = 1;
    M.x = (g_pxX - g_ox) / g_S; M.y = (g_pxY - g_oy) / g_S;
    M.down = g_mdown; M.pressed = g_mpress; M.released = g_mrel; M.rdown = g_rdown; M.rpressed = g_rpress;
    g_mpress = g_mrel = g_rpress = false;
    frame(dt);
    // letterbox bars
    if (g_ox > 0.5f || g_oy > 0.5f) {
      float s = g_S, ox = g_ox, oy = g_oy; g_S = 1; g_ox = 0; g_oy = 0;
      Col bar = rgba(0.05f, 0.05f, 0.08f);
      if (ox > 0.5f) { rectF(0, 0, ox, H, bar); rectF(W - ox, 0, ox, H, bar); }
      if (oy > 0.5f) { rectF(0, 0, W, oy, bar); rectF(0, H - oy, W, oy, bar); }
      g_S = s; g_ox = ox; g_oy = oy;
    }
    renderFrame();
    memset(g_kp, 0, sizeof g_kp); M.wheel = 0;
  }
  saveWrite();
  return 0;
}

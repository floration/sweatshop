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
static bool g_quit = false, g_full = false, g_palette = true, g_lcd = true;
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
  static const unsigned lc[4] = {E_RED, E_GOLD, E_GREEN, E_BLUE};
  float x = cx - 2 * 84 + 42;
  for (int i = 0; i < 4; i++) {
    float b = floorf(sinf(g_time * 3 + i * 0.8f) * 2) * 2;
    char s[2] = {L[i], 0};
    panel(x + i * 84 - 36, y + b, 72, 72, 10, hexc(lc[i]), 8);
    textS(x + i * 84, y + b + 4, s, 64, WHITE, 1);
  }
}
// a little "screen" frame holding a game's icon
static void iconFrame(const GameDef& g, float cx, float cy, float s) {
  rbox(cx - s - 4, cy - s - 4, 2 * s + 8, 2 * s + 8, 12, hexc(E_DARK));
  rbox(cx - s, cy - s, 2 * s, 2 * s, 8, hexc(E_PALE));
  rbox(cx - s, cy + s * 0.35f, 2 * s, s * 0.65f, 8, hexc(E_LGREY));
  clipOn(cx - s, cy - s, 2 * s, 2 * s);
  g.icon(cx, cy, s * 0.72f);
  clipOff();
}

static void menuScreen() {
  Col cc = hexc(CAT_COL[g_cat]);
  bgPattern(hexc(E_NAVY), hexc(E_SLATE), 16);
  drawLogo(LW / 2, 16);
  textS(LW / 2, 104, "A POCKETFUL OF MINIGAMES", 16, hexc(E_PALE), 1);
  if (g_kp[VK_LEFT]) { g_cat = (g_cat + NCAT - 1) % NCAT; sClick(); }
  if (g_kp[VK_RIGHT]) { g_cat = (g_cat + 1) % NCAT; sClick(); }
  // category tabs sitting on top of the game panel
  float tw = 168, gap = 10, tx = (LW - NCAT * tw - (NCAT - 1) * gap) / 2;
  for (int c = 0; c < NCAT; c++) {
    bool sel = c == g_cat;
    float x = tx + c * (tw + gap), y = sel ? 136 : 150;
    bool hov = inRect(M.x, M.y, x, y, tw, 50);
    Col col = sel ? hexc(CAT_COL[c]) : (hov ? hexc(E_GREY) : hexc(E_SLATE));
    rbox(x - 4, y - 4, tw + 8, 80, 12, hexc(E_DARK));
    rbox(x, y, tw, 76, 8, col);
    rbox(x + 8, y + 4, tw - 16, 4, 2, withA(WHITE, sel ? 0.45f : 0.2f));
    textS(x + tw / 2, y + 12, CAT_NAME[c], 32, (sel || hov) ? WHITE : hexc(E_LGREY), 1);
    if (hov && M.pressed && !sel) { g_cat = c; sClick(); }
  }
  // game panel
  rbox(16, 196, LW - 32, 456, 16, hexc(E_DARK));
  rbox(20, 200, LW - 40, 448, 12, cc);
  rbox(32, 212, LW - 64, 424, 8, shade(cc, -0.55f));
  std::vector<int> list;
  for (int i = 0; i < (int)games().size(); i++) if (games()[i].cat == g_cat) list.push_back(i);
  for (int k = 0; k < (int)list.size(); k++) {
    int gi = list[k]; const GameDef& g = games()[gi];
    float x = 52 + (k % 2) * 436, y = 228 + (k / 2) * 204, w = 420, h = 180;
    bool hov = inRect(M.x, M.y, x, y, w, h);
    float lift = hov ? 6 : 0;
    Col tc = hov ? shade(hexc(g.col), 0.15f) : hexc(g.col);
    rbox(x - 4, y - 4 - lift, w + 8, h + 16 + lift, 14, hexc(E_DARK));
    rbox(x, y + 8 - lift, w, h, 10, shade(tc, -0.45f));
    rbox(x, y - lift, w, h, 10, tc);
    rbox(x + 8, y + 4 - lift, w - 16, 4, 2, withA(WHITE, 0.4f));
    iconFrame(g, x + 86, y - lift + h / 2, 62);
    textS(x + 166, y - lift + 30, g.name, fitSize(g.name, 32, w - 180), WHITE);
    textS(x + 166, y - lift + 80, bestStr(gi), 16, hexc(E_YELLOW));
    if (g.best == B_LEVEL) {
      float fr = g_save.best[gi] >= 1 ? 1 : (g_save.lvl[gi] - 1) / (float)g.maxLevel;
      rbox(x + 166, y - lift + 120, 220, 16, 4, hexc(E_DARK));
      if (fr > 0) rbox(x + 168, y - lift + 122, 216 * fr, 12, 3, hexc(E_YELLOW));
    } else if (g_save.played[gi] == 0 && g.best != B_COINS && g.best != B_NONE) {
      float bx = x + w - 96, by = y - lift + 116 + floorf(sinf(g_time * 6) * 1.5f) * 2;
      rbox(bx - 4, by - 4, 84, 44, 8, hexc(E_DARK)); rbox(bx, by, 76, 36, 6, hexc(E_YELLOW));
      text(bx + 38, by + 2, "NEW", 32, INK, 1);
    }
    if (hov && M.pressed) { g_cur = gi; g_level = g.best == B_LEVEL ? g_save.lvl[gi] : 1; g_state = ST_INTRO; g_stateT = 0; sGood(); }
  }
  // footer
  rbox(16, 664, 200, 48, 10, hexc(E_DARK));
  coinIcon(44, 688, 14);
  textS(70, 672, fmt("%d", g_save.coins), 32, hexc(E_YELLOW));
  textS(LW / 2, 678, "ARROWS: CATEGORY   F11: FULLSCREEN", 16, hexc(E_LGREY), 1);
  if (button(LW - 140, 664, 120, 40, "QUIT", hexc(E_GREY), true, 32)) g_quit = true;
  if (g_kp[VK_ESCAPE]) g_quit = true;
}

static void introScreen() {
  const GameDef& g = games()[g_cur];
  Col cc = hexc(g.col);
  bgPattern(hexc(E_NAVY), hexc(E_SLATE), 16);
  float py = floorf(28 + (1 - backOut(g_stateT / 0.3f)) * 400);
  panel(60, py, 840, 640, 16, cc, 10);
  rbox(76, py + 16, 808, 608, 10, hexc(E_SAND));
  rbox(76, py + 16, 808, 156, 10, hexc(E_TAN));
  iconFrame(g, 170, py + 94, 62);
  textS(262, py + 34, CAT_NAME[g.cat], 16, hexc(E_DBROWN));
  text(262, py + 58, g.name, fitSize(g.name, 64, 600), INK);
  text(262, py + 126, bestStr(g_cur), 32, hexc(E_RUST));
  wrapText(480, py + 196, 740, g.how, 16, INK);
  if (g.best == B_LEVEL) {
    int maxU = g_save.best[g_cur] >= 1 ? g.maxLevel : g_save.lvl[g_cur];
    float bw = 60, gap = 12;
    int cols = 10; float gx = 480 - (cols * bw + (cols - 1) * gap) / 2;
    text(gx, py + 326, "PICK A LEVEL", 16, hexc(E_DBROWN));
    for (int i = 1; i <= g.maxLevel; i++) {
      float x = gx + ((i - 1) % cols) * (bw + gap), y = py + 360 + ((i - 1) / cols) * 60;
      bool unl = i <= maxU, sel = i == g_level;
      if (sel) rbox(x - 10, y - 10, bw + 20, 68, 10, hexc(E_RED));
      Col bc = !unl ? hexc(E_LGREY) : (i < maxU || g_save.best[g_cur] >= 1) ? hexc(E_DGREEN) : hexc(E_ORANGE);
      if (button(x, y, bw, 40, unl ? fmt("%d", i) : "", bc, unl, 32)) g_level = i;
    }
  }
  if (button(110, py + 552, 200, 52, "BACK", hexc(E_GREY), true, 32) || g_kp[VK_ESCAPE]) { g_state = ST_MENU; return; }
  bool go = button(630, py + 548, 230, 56, g.best == B_LEVEL ? fmt("PLAY %d", g_level) : "PLAY!", hexc(E_RED), true, 32);
  if (go || g_kp[VK_RETURN] || g_kp[VK_SPACE]) startGame(g_cur, g_level);
}

static void overlayDim(float k) { rectF(0, 0, LW, LH, withA(hexc(E_DARK), 0.65f * k)); }

static void pauseScreen() {
  overlayDim(1);
  panel(280, 160, 400, 400, 14, hexc(E_SLATE), 8);
  textS(LW / 2, 186, "PAUSED", 64, WHITE, 1);
  if (button(330, 290, 300, 56, "RESUME", hexc(E_DGREEN), true, 32) || g_kp[VK_ESCAPE]) { g_state = ST_PLAY; return; }
  if (button(330, 374, 300, 56, "RESTART", hexc(E_ORANGE), true, 32)) { startGame(g_cur, g_level); return; }
  if (button(330, 458, 300, 56, "QUIT", hexc(E_GREY), true, 32)) { g_state = ST_INTRO; g_stateT = 1; }
}

static void resultScreen() {
  const GameDef& g = games()[g_cur];
  float k = ease(g_resT / 0.3f);
  overlayDim(k);
  float py = floorf(120 + (1 - backOut(g_resT / 0.35f)) * 500);
  Col cc = g_result == R_CLEAR ? hexc(E_DGREEN) : g_result == R_FAIL ? hexc(E_RED) : hexc(g.col);
  panel(180, py, 600, 460, 14, cc, 8);
  rbox(196, py + 16, 568, 428, 8, hexc(E_SAND));
  rbox(196, py + 16, 568, 92, 8, shade(cc, -0.2f));
  const char* title = g_result == R_CLEAR ? "CLEAR!" : g_result == R_FAIL ? "TRY AGAIN" : "GAME OVER";
  textS(LW / 2, py + 30, title, 64, WHITE, 1);
  if (g_resMsg[0]) text(LW / 2, py + 124, g_resMsg, fitSize(g_resMsg, 32, 540), INK, 1);
  if (g_result == R_OVER) {
    if (g.best == B_LOW && g_resScore <= 0) text(LW / 2, py + 172, "-", 96, INK, 1);
    else text(LW / 2, py + 168, scoreStr(g_cur, g_resScore), 96, INK, 1);
    text(LW / 2, py + 276, bestStr(g_cur), 32, hexc(E_RUST), 1);
    if (g_newBest && fmodf(g_time, 0.5f) < 0.35f) {
      rbox(LW / 2 - 110, py + 318, 220, 40, 6, hexc(E_RED));
      text(LW / 2, py + 322, "NEW BEST!", 32, WHITE, 1);
    }
    if (g_newBest && fmodf(g_time, 0.15f) < 0.02f) burst(frange(240, 720), py + 60, hexc(E_YELLOW), 3, 200, 5, 1);
  } else {
    text(LW / 2, py + 176, fmt("LEVEL %d", g_level), 64, INK, 1);
    if (g_result == R_CLEAR && g_newBest && g_level < g.maxLevel) text(LW / 2, py + 272, fmt("LEVEL %d UNLOCKED", g_level + 1), 32, hexc(E_RUST), 1);
    if (g_result == R_CLEAR && g_level >= g.maxLevel) text(LW / 2, py + 272, "ALL LEVELS CLEARED!", 32, hexc(E_RUST), 1);
  }
  bool live = g_resT > 0.45f;
  bool next = g_result == R_CLEAR && g_level < g.maxLevel;
  if (button(220, py + 372, 160, 52, "MENU", hexc(E_GREY), live, 32) || (live && g_kp[VK_ESCAPE])) { g_state = ST_INTRO; g_stateT = 1; if (next) g_level++; return; }
  if (button(next ? 400 : 580, py + 372, 160, 52, "RETRY", hexc(E_ORANGE), live, 32) || (live && !next && (g_kp[VK_RETURN] || g_kp[VK_SPACE]))) { startGame(g_cur, g_level); return; }
  if (next && (button(580, py + 372, 160, 52, "NEXT", hexc(E_DGREEN), live, 32) || (live && (g_kp[VK_RETURN] || g_kp[VK_SPACE])))) { startGame(g_cur, g_level + 1); return; }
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
  int ch = sh >= 1240 ? SH * 3 : sh >= 840 ? SH * 2 : SH, cw = ch * 4 / 3;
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
    // fit the 480x360 picture into the window: whole-number pixel sizes when that still fills most of it
    RECT cr; GetClientRect(g_hwnd, &cr);
    float W = (float)(cr.right - cr.left), H = (float)(cr.bottom - cr.top);
    if (R.ext.width) { W = (float)R.ext.width; H = (float)R.ext.height; }
    float ps = fminf(W / SW, H / SH), pf = floorf(ps);
    if (pf >= 2 && pf / ps > 0.74f) ps = pf;
    if (ps <= 0) ps = 1;
    float dst[4] = {floorf((W - SW * ps) * 0.5f), floorf((H - SH * ps) * 0.5f), SW * ps, SH * ps};
    float opt[4] = {g_palette ? 1.0f : 0.0f, (g_lcd && ps >= 2.5f) ? 0.16f : 0.0f, 0, 0};
    M.x = (g_pxX - dst[0]) / ps / g_S; M.y = (g_pxY - dst[1]) / ps / g_S;
    if (g_kp[VK_F2]) g_palette = !g_palette;
    if (g_kp[VK_F3]) g_lcd = !g_lcd;
    M.down = g_mdown; M.pressed = g_mpress; M.released = g_mrel; M.rdown = g_rdown; M.rpressed = g_rpress;
    g_mpress = g_mrel = g_rpress = false;
    frame(dt);
    renderFrame(dst, opt);
    memset(g_kp, 0, sizeof g_kp); M.wheel = 0;
  }
  saveWrite();
  return 0;
}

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
  {
    // terrain: the hilliest spot, far and close; and the height range
    float lo = 1e9f, hi = -1e9f; int bx = 64, by = 64; float best = -1;
    for (int i = 0; i < MN; i++) { lo = fminf(lo, g_elev[i]); hi = fmaxf(hi, g_elev[i]); }
    for (int y = 12; y < MH - 12; y += 4)
      for (int x = 12; x < MW - 12; x += 4) {
        float a = groundH(x - 6.0f, (float)y), b = groundH(x + 6.0f, (float)y), c = groundH((float)x, y - 6.0f), d = groundH((float)x, y + 6.0f);
        float r = fmaxf(fmaxf(a, b), fmaxf(c, d)) - fminf(fminf(a, b), fminf(c, d));
        if (r > best) { best = r; bx = x; by = y; }
      }
    fprintf(log, "terrain: cell heights %.2f..%.2f, hilliest spot (%d,%d) rises %.2f over 12 cells\n", lo, hi, bx, by, best);
    float cx0 = g_camX, cy0 = g_camY;
    centerOn((float)bx, (float)by); g_zoom = 0.5f; clampCamera(); shot("01b_terrain_far");
    g_zoom = 1; clampCamera(); shot("01c_terrain");
    size_t nv = V.size();
    fprintf(log, "terrain verts last frame: %d\n", (int)nv);
    g_camX = cx0; g_camY = cy0; g_zoom = 1;
  }
  // a test squad (the group movement NPC squads use) sent far across the map
  {
    std::vector<P2> used;
    int comp = compOfPoint(M.px + 4.0f, M.py + 4.0f);
    int types[12] = {0, 0, 0, 0, 0, 0, 1, 1, 1, 2, 2, 2};
    for (int i = 0; i < 12; i++) {
      P2 s;
      if (slotNear(M.px + 6.5f + (i % 4) * 0.7f, M.py + 3.5f + (i / 4) * 0.7f, comp, 0.3f, used, s)) g_sel.push_back(spawnUnit(types[i], 0, s.x, s.y));
    }
  }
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
    // where they stopped: no grid, so check spacing and that nobody sits on a cell centre lattice
    float nn = 0, minD = 1e9f; int onCentre = 0, cnt = 0;
    for (int id : g_sel) {
      Unit& u = U[id];
      if (!u.alive) continue;
      float best = 1e9f;
      for (int jd : g_sel) if (jd != id && U[jd].alive) best = fminf(best, hypotf(U[jd].x - u.x, U[jd].y - u.y));
      nn += best; minD = fminf(minD, best); cnt++;
      if (fabsf(u.x - floorf(u.x) - 0.5f) < 0.02f && fabsf(u.y - floorf(u.y) - 0.5f) < 0.02f) onCentre++;
    }
    fprintf(log, "stopped: %d units, nearest mate %.2f avg / %.2f min, %d on a tile centre\n", cnt, cnt ? nn / cnt : 0, minD, onCentre);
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
  // ---- the player's man
  {
    // find open ground: a 15x15 patch with nothing blocked
    int ox = -1, oy = -1;
    for (int y = 10; y < MH - 25 && ox < 0; y += 3)
      for (int x = 10; x < MW - 25 && ox < 0; x += 3) {
        bool ok = true;
        for (int yy = y; yy < y + 15 && ok; yy++) for (int xx = x; xx < x + 15 && ok; xx++) if (!passable(xx, yy)) ok = false;
        if (ok) { ox = x; oy = y; }
      }
    if (G.hero >= 0 && U[G.hero].alive && ox >= 0) {
      // clear everything else away so nothing interferes
      for (auto& u : U) if (u.alive && isMobile(u) && !u.hero) u.alive = false;
      g_proj.clear();
      Unit& h = U[G.hero];
      float hx = ox + 7.5f, hy = oy + 7.5f;
      h.x = hx; h.y = hy; h.face = 0; stopMoving(h); h.cd = 0; h.prone = false;
      // a target 5 cells away at an odd angle
      float ta = 2.2f, tx2 = hx + cosf(ta) * 5, ty2 = hy + sinf(ta) * 5;
      int tgt = spawnUnit(UT_BRUISER, 1, tx2, ty2);
      U[tgt].orders.push_back({O_HOLD, 0, 0, -1, 0, 0});  // just stands there
      {
        // free movement: across open ground at an odd angle the route is one straight run to the exact click
        U[tgt].alive = false;
        heroMove(hx + 6.3f, hy + 2.71f); simTick(1 / 60.0f);
        Unit& hh = U[G.hero];
        fprintf(log, "hero free move: %d waypoint(s), ends at %.2f,%.2f (clicked %.2f,%.2f)\n", (int)hh.path.size(), hh.path.empty() ? 0 : hh.path.back().x, hh.path.empty() ? 0 : hh.path.back().y, hx + 6.3f, hy + 2.71f);
        heroStop(); hh.x = hx; hh.y = hy; hh.face = 0;
        U[tgt].alive = true;
      }
      float hp0 = U[tgt].hp;
      // M1 on it while standing: turn, wind up, hitscan, wind down, cooldown, again
      heroAttack(tgt);
      int windF = -1, hitF[3] = {-1, -1, -1}, nh = 0; float lastHp = U[tgt].hp;
      bool shotTaken = false;
      for (int f = 0; f < 200 && nh < 3; f++) {
        simTick(1 / 60.0f);
        if (windF < 0 && U[G.hero].atkPhase == 1) windF = f;
        if (U[tgt].hp < lastHp) { hitF[nh++] = f; lastHp = U[tgt].hp; }
        if (nh == 1 && !shotTaken && !g_tracers.empty()) {
          shotTaken = true;
          centerOn((U[G.hero].x + U[tgt].x) * 0.5f, (U[G.hero].y + U[tgt].y) * 0.5f); g_zoom = 2; clampCamera(); shot("07b_hero_shot"); g_zoom = 1;
        }
      }
      fprintf(log, "hero attack: wind-up starts frame %d, hits on frames %d %d %d (%.2f s apart), hp %.0f -> %.0f, moved %.2f\n", windF, hitF[0], hitF[1], hitF[2],
              (hitF[2] - hitF[1]) / 60.0f, hp0, U[tgt].hp, hypotf(U[G.hero].x - hx, U[G.hero].y - hy));
      heroStop();
      // moving during the wind-up cancels the shot
      {
        Unit& h3 = U[G.hero]; h3.cd = 0; h3.atkPhase = 0;
        float hpb = U[tgt].hp;
        heroAttack(tgt);
        int f = 0;
        for (; f < 60 && U[G.hero].atkPhase != 1; f++) simTick(1 / 60.0f);
        heroMove(hx - 3, hy);
        for (int k = 0; k < 40; k++) simTick(1 / 60.0f);
        fprintf(log, "hero attack cancelled by a move during the wind-up: %s\n", U[tgt].hp == hpb ? "no damage (ok)" : "DAMAGE DEALT");
        heroStop(); U[G.hero].x = hx; U[G.hero].y = hy;
      }
      // out of range: he closes in, then shoots
      {
        Unit& t = U[tgt]; t.x = hx + 20; t.y = hy - 0.5f; t.hp = t.maxHp;
        float hpa = t.hp;
        heroAttack(tgt);
        int f = 0, fired0 = g_shotsFired;
        for (; f < 600 && U[tgt].alive && U[tgt].hp >= hpa; f++) simTick(1 / 60.0f);
        float d = hypotf(U[G.hero].x - U[tgt].x, U[G.hero].y - U[tgt].y);
        fprintf(log, "hero: M1 on enemy 20 away, first hit after %.2f s (%d shots) at distance %.1f\n", f / 60.0f, g_shotsFired - fired0, d);
        heroStop();
      }
      // accuracy by distance: sure hits out to half range, down to 50% at full range
      {
        Unit& t = U[tgt]; Unit& h4 = U[G.hero];
        fprintf(log, "hero accuracy (range %.0f):", HERO_RANGE);
        const float ds[4] = {4, 7, 10.5f, 14};
        for (int k = 0; k < 4; k++) {
          t.x = h4.x + ds[k] + urad(t) + urad(h4); t.y = h4.y;
          int hits = 0;
          for (int n = 0; n < 400; n++) { t.hp = t.maxHp; t.alive = true; h4.atkTgt = tgt; float hb = t.hp; fireHit(G.hero); if (t.hp < hb) hits++; }
          fprintf(log, "  %.1f -> %d%% (expect %d%%)", ds[k], hits / 4, (int)(hitChance(ds[k], HERO_RANGE) * 100 + 0.5f));
        }
        fprintf(log, "\n");
        t.hp = t.maxHp; g_tracers.clear(); g_parts.clear();
      }
      // a grenade into a cluster
      {
        U[tgt].alive = false;
        Unit& h2 = U[G.hero]; h2.x = hx; h2.y = hy; h2.gCd = 0;
        int ids[3]; float gx = hx + 4.5f, gy = hy + 1.5f, sum0 = 0;
        for (int k = 0; k < 3; k++) { ids[k] = spawnUnit(UT_TROOPER, 1, gx + (k - 1) * 0.6f, gy + (k == 1 ? 0.4f : 0)); U[ids[k]].orders.push_back({O_HOLD, 0, 0, -1, 0, 0}); sum0 += U[ids[k]].hp; }
        heroThrow(gx, gy);
        for (int f = 0; f < 30; f++) simTick(1 / 60.0f);
        centerOn(hx + 2.5f, hy + 1); g_zoom = 2; clampCamera(); shot("07c_grenade_flight");
        float sum1 = 0; int dead = 0;
        for (int f = 0; f < 30; f++) simTick(1 / 60.0f);
        shot("07d_grenade_blast"); g_zoom = 1;
        for (int k = 0; k < 3; k++) { if (U[ids[k]].alive) sum1 += U[ids[k]].hp; else dead++; }
        fprintf(log, "grenade: %d in flight, 3 troopers took %.0f damage, %d killed, cooldown %.1f\n", (int)g_gren.size(), sum0 - sum1, dead, U[G.hero].gCd);
        for (int k = 0; k < 3; k++) U[ids[k]].alive = false;
        U[tgt].alive = true;
      }
      // running speed while aiming: run along +x (screen down-right), aim forwards / sideways / backwards
      const char* nm[3] = {"forwards", "sideways", "backwards"};
      const float aimA[3] = {0, 1.5708f, 3.14159f};
      fprintf(log, "hero run speed while aiming (px/s):");
      U[tgt].alive = false;
      for (int k = 0; k < 3; k++) {
        Unit& u = U[G.hero];
        u.x = hx - 6; u.y = hy; u.face = aimA[k]; u.aimHold = 1; u.lastAim = aimA[k]; u.turnSlow = 0; u.atkTarget = -1;
        heroMove(hx + 6, hy);
        for (int f = 0; f < 10; f++) { U[G.hero].aimHold = 1; U[G.hero].lastAim = aimA[k]; simTick(1 / 60.0f); }
        float x0 = U[G.hero].x, y0 = U[G.hero].y;
        for (int f = 0; f < 60; f++) { U[G.hero].aimHold = 1; U[G.hero].lastAim = aimA[k]; simTick(1 / 60.0f); }
        fprintf(log, " %s %.0f", nm[k], isoLen(U[G.hero].x - x0, U[G.hero].y - y0) * 45.254834f);
        if (k == 2) { centerOn(U[G.hero].x, U[G.hero].y); g_zoom = 2; clampCamera(); g_sel.clear(); g_sel.push_back(G.hero); shot("07a_hero_backpedal"); g_zoom = 1; }
      }
      fprintf(log, "\n");
    } else fprintf(log, "hero: no hero or no open ground for the test\n");
  }
  // cliffs: walk the hero off one and watch him tumble
  {
    int steep = 0, land = 0;
    for (int i = 0; i < MN; i++) if (passable(i % MW, i / MW)) { land++; if (g_slope[i] > STEEP) steep++; }
    fprintf(log, "mountains: highest point %.1f, %d of %d open cells are cliffs (%.0f%%)\n", g_maxH, steep, land, 100.0f * steep / (land ? land : 1));
    // a cliff cell with a big drop: find a spot on top and a spot below, 3 cells apart through it
    float best = 0; float ax = 0, ay = 0, bx = 0, by = 0;
    for (int y = 6; y < MH - 6; y++)
      for (int x = 6; x < MW - 6; x++) {
        if (!steepCell(x, y)) continue;
        float gx, gy; slopeAt(x + 0.5f, y + 0.5f, &gx, &gy);
        float gl = hypotf(gx, gy); if (gl < 1e-3f) continue;
        float ux = x + 0.5f + gx / gl * 2.5f, uy = y + 0.5f + gy / gl * 2.5f, dx = x + 0.5f - gx / gl * 2.5f, dy = y + 0.5f - gy / gl * 2.5f;
        if (!passable((int)ux, (int)uy) || !passable((int)dx, (int)dy) || slopeAt(ux, uy) > 0.8f) continue;
        float drop = groundH(ux, uy) - groundH(dx, dy);
        if (drop > best) { best = drop; ax = ux; ay = uy; bx = dx; by = dy; }
      }
    if (best > 1 && G.hero >= 0 && U[G.hero].alive) {
      Unit& h = U[G.hero];
      h.x = ax; h.y = ay; stopMoving(h); h.atkTarget = -1;
      heroMove(bx, by);
      int f = 0; bool fell = false; float topZ = groundH(ax, ay);
      for (; f < 900 && U[G.hero].alive; f++) {
        simTick(1 / 60.0f);
        if (U[G.hero].falling && !fell) fell = true;
        if (fell && f % 6 == 0 && U[G.hero].fallT > 0.35f && U[G.hero].fallT < 0.47f) {
          centerOn(U[G.hero].x, U[G.hero].y); g_zoom = 2; clampCamera(); shot("09a_falling"); g_zoom = 1;
        }
        bool control = heroControllable();
        if (fell && control && U[G.hero].alive) break;
      }
      fprintf(log, "cliff fall: drop %.1f, hero %s, %s after %.2f s, dead at %.1f,%.1f (ground %.1f below the top)\n", best, fell ? "lost his footing" : "DID NOT FALL",
              U[G.hero].alive ? "STILL ALIVE" : "died", f / 60.0f, U[G.hero].x, U[G.hero].y, topZ - groundH(U[G.hero].x, U[G.hero].y));
      centerOn(ax, ay); g_zoom = 1; clampCamera(); shot("09b_cliff");
      if (!U[G.hero].alive) { for (int k = 0; k < 300 && !(G.hero >= 0 && U[G.hero].alive); k++) simTick(1 / 60.0f); }
      g_zoom = 0.5f; centerOn((ax + bx) * 0.5f, (ay + by) * 0.5f); clampCamera(); shot("09c_canyon_wide"); g_zoom = 1;
      // the other way: from the foot of the cliff, click the top. He mustn't climb it (ramp round, or stop at the foot)
      if (G.hero >= 0 && U[G.hero].alive) {
        Unit& h2 = U[G.hero];
        {  // nearest flat open cell to the foot
          float bd = 1e9f; int fx = (int)bx, fy = (int)by;
          for (int y = (int)by - 8; y <= (int)by + 8; y++)
            for (int x = (int)bx - 8; x <= (int)bx + 8; x++) {
              if (!inMap(x, y) || !passable(x, y) || steepCell(x, y) || groundH(x + 0.5f, y + 0.5f) > groundH(bx, by) + 0.5f) continue;
              bool nearSteep = false;
              for (int q = 0; q < 9; q++) if (inMap(x + q % 3 - 1, y + q / 3 - 1) && steepCell(x + q % 3 - 1, y + q / 3 - 1)) nearSteep = true;
              if (nearSteep) continue;
              float d = hypotf(x + 0.5f - bx, y + 0.5f - by);
              if (d < bd) { bd = d; fx = x; fy = y; }
            }
          bx = fx + 0.5f; by = fy + 0.5f;
        }
        h2.x = bx; h2.y = by; stopMoving(h2); h2.atkTarget = -1;
        heroMove(ax, ay);
        int f = 0; bool fell = false; float maxSlope = 0;
        simTick(1 / 60.0f);
        bool wasPartial = g_astar.partial; float goalX = U[G.hero].gx, goalY = U[G.hero].gy;
        for (; f < 1500 && U[G.hero].alive; f++) {
          simTick(1 / 60.0f);
          if (U[G.hero].falling) { fell = true; break; }
          maxSlope = fmaxf(maxSlope, slopeAt(U[G.hero].x, U[G.hero].y));
          if (!U[G.hero].moving && !U[G.hero].needPath) break;
        }
        Unit& h3 = U[G.hero];
        fprintf(log, "cliff climb: start %.1f,%.1f click %.1f,%.1f end %.1f,%.1f goal %.1f,%.1f partial %d, stopped by a cliff: %s\n", bx, by, ax, ay, h3.x, h3.y, goalX, goalY, (int)wasPartial, h3.climbMsgT > 0 ? "yes" : "no");
        fprintf(log, "cliff climb: from the foot to the top (%.1f up): %s after %.1f s, now %.1f below the top, %.1f from the click, steepest ground walked %.2f (cliff > %.2f)\n",
                best, fell ? "FELL" : "no fall", f / 60.0f, groundH(ax, ay) - groundH(h3.x, h3.y), hypotf(h3.x - ax, h3.y - ay), maxSlope, STEEP * 1.1f);
      }
    } else fprintf(log, "cliff fall: no good cliff found (best drop %.1f)\n", best);
  }
  // camera turn around the hero: he must stay put on screen; shots at a few angles
  if (G.hero >= 0 && U[G.hero].alive) {
    Unit& h = U[G.hero];
    centerOn(h.x, h.y);
    float sx0, sy0; w2g(h.x, h.y, 0, sx0, sy0);
    float drift = 0;
    for (int k = 1; k <= 3; k++) {
      turnCamera(0.7f, h.x, h.y);
      float sx, sy; w2g(h.x, h.y, 0, sx, sy);
      drift = fmaxf(drift, hypotf(sx - sx0, sy - sy0));
      char nm[32]; sprintf(nm, "08%c_turned_%d", 'a' + k - 1, (int)(g_yaw * 57.3f + 0.5f)); shot(nm);
    }
    // speed on screen at this angle
    float mx = 0, mn = 1e9f;
    for (int k = 0; k < 8; k++) {
      float a = k * 0.785398f, sxa, sya, sxb, syb;
      float dx = cosf(a), dy = sinf(a), L = isoLen(dx, dy);
      w2s(64, 64, 0, sxa, sya); w2s(64 + dx / L, 64 + dy / L, 0, sxb, syb);
      float px = hypotf(sxb - sxa, syb - sya) / g_zoom;
      mx = fmaxf(mx, px); mn = fminf(mn, px);
    }
    fprintf(log, "camera turn: hero drifted %.1f px on screen over 3 turns; one isoLen unit = %.1f..%.1f px in 8 directions at yaw %.0f deg\n", drift, mn, mx, g_yaw * 57.3f);
    setYaw(0);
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
    keepPointer(hwnd, !g_paused);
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

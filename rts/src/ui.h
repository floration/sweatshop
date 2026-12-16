// Controls and HUD: camera, selection (click, box, shift, ctrl/double-click by type, control groups), orders,
// wall building, the bottom panel (minimap, selection, command card) and overlays.
#pragma once

struct Input {
  float mx = 0, my = 0;  // mouse in 640x360 pixels
  bool inside = false, focus = true;
  bool lb = false, rb = false, mb = false;
  bool lbP = false, lbR = false, rbP = false, rbR = false, mbP = false;
  int wheel = 0;
  bool key[256] = {}, keyP[256] = {};
};
static Input I;
static std::vector<int> g_groups[10];
static float g_groupTapT[10];
enum { MODE_NONE, MODE_AMOVE, MODE_PATROL, MODE_MOVE, MODE_WALL, MODE_RALLY };
static int g_mode = MODE_NONE;
static bool g_help = false, g_paused = false, g_quit = false, g_newMap = false;
static bool g_drag = false; static float g_dragX = 0, g_dragY = 0;
static bool g_wallDrag = false, g_wallRemove = false; static int g_wallX0 = 0, g_wallY0 = 0;
static float g_lastClickT = -10; static int g_lastClickType = -1;
static float g_mmbX = 0, g_mmbY = 0;
static const int WALL_COST = 6;
static const char* g_tip = 0;

static const float MMX = 4, MMY = VIEW_H + 4;
static inline void mm2w(float mx, float my, float& wx, float& wy) {
  float a = (mx - MMX - 64) / 0.5f, b = (my - MMY) / 0.25f;
  wx = (a + b) * 0.5f; wy = (b - a) * 0.5f;
}
static inline void w2mm(float wx, float wy, float& mx, float& my) { mx = MMX + 64 + (wx - wy) * 0.5f; my = MMY + (wx + wy) * 0.25f; }
static bool overMinimap(float mx, float my) {
  float wx, wy; mm2w(mx, my, wx, wy);
  return wx >= -1 && wy >= -1 && wx <= MW + 1 && wy <= MH + 1;
}

static void centerOn(float wx, float wy) { g_camX = (wx - wy) * 32; g_camY = (wx + wy) * 16; clampCamera(); }

static void uploadMinimap() {
  std::vector<u32> px(128 * 128);
  for (int y = 0; y < MH; y++)
    for (int x = 0; x < MW; x++) {
      const Cell& c = M.c[cidx(x, y)];
      u32 col = g_tileAvg[c.sheet][c.tile];
      if (c.block == B_RUIN) col = rgba(150, 150, 150);
      else if (c.block == B_BOULDER) col = rgba(110, 110, 115);
      else if (c.block == B_CRATE) col = rgba(130, 90, 50);
      else if (c.block == B_BUILDING) col = rgba(40, 40, 40);
      px[y * 128 + x] = col | 0xff000000u;
    }
  uploadRegion(g_minimapSpr.ax, g_minimapSpr.ay, 128, 128, px.data());
}

// ---------------------------------------------------------------- picking ----------------------------------------------------------------
static int pickAt(float mx, float my) {
  int best = -1; float bk = -1e9f;
  for (int i = 0; i < (int)U.size(); i++) {
    Unit& u = U[i];
    if (!u.alive) continue;
    if (UT[u.type].building) {
      float w = (float)UT[u.type].bw, x0, y0, x1, y1, x2, y2, x3, y3;
      w2s((float)u.bx, (float)u.by, 0, x0, y0); w2s(u.bx + w, (float)u.by, 0, x1, y1);
      w2s(u.bx + w, u.by + w, 0, x2, y2); w2s((float)u.bx, u.by + w, 0, x3, y3);
      float top = y0 - (u.type == UT_FORTRESS ? 2 : 2) * 32 * g_zoom;
      if (mx >= x3 && mx <= x1 && my >= top && my <= y2) { float k = u.x + u.y - 2; if (k > bk) { bk = k; best = i; } }
      continue;
    }
    float sx, sy; w2s(u.x, u.y, 0, sx, sy);
    float hw = 8 * g_zoom + 2, ht = 24 * g_zoom * (u.type == UT_BRUISER ? 1.2f : 1.0f);
    if (mx >= sx - hw && mx <= sx + hw && my >= sy - ht - 2 && my <= sy + 4) { float k = u.x + u.y; if (k > bk) { bk = k; best = i; } }
  }
  return best;
}

static void selectSound() { sfx(880, 990, 0.05f, 0.08f, W_TRI); }
static void ackSound(bool attack) { if (attack) { sfx(330, 220, 0.08f, 0.12f, W_SQUARE); } else { sfx(660, 660, 0.04f, 0.08f, W_TRI); sfx(990, 990, 0.06f, 0.06f, W_TRI); } }

static bool selHasMobile() { for (int id : g_sel) if (U[id].alive && U[id].team == 0 && isMobile(U[id])) return true; return false; }
static int selBarracks() { for (int id : g_sel) if (U[id].alive && U[id].team == 0 && U[id].type == UT_BARRACKS) return id; return -1; }
static void cleanSelection() {
  g_sel.erase(std::remove_if(g_sel.begin(), g_sel.end(), [](int id) { return id < 0 || id >= (int)U.size() || !U[id].alive; }), g_sel.end());
  for (auto& g : g_groups) g.erase(std::remove_if(g.begin(), g.end(), [](int id) { return id < 0 || id >= (int)U.size() || !U[id].alive; }), g.end());
}

static void orderAt(int type, float wx, float wy, bool queue) {
  if (!selHasMobile()) return;
  int tid = -1;
  if (type == O_AMOVE || type == O_MOVE) {
    int p = pickAt(I.mx, I.my);
    if (p >= 0 && U[p].team == 1 && type == O_AMOVE) tid = p;
  }
  if (tid >= 0) { issueGroupOrder(g_sel, O_ATTACK, U[tid].x, U[tid].y, tid, queue); ackSound(true); g_markers.push_back({U[tid].x, U[tid].y, 0, rgba(255, 70, 60)}); return; }
  issueGroupOrder(g_sel, type, wx, wy, -1, queue);
  ackSound(type == O_AMOVE);
  g_markers.push_back({wx, wy, 0, type == O_AMOVE ? rgba(255, 70, 60) : type == O_PATROL ? rgba(90, 160, 255) : rgba(90, 255, 110)});
}

static void smartOrder(float wx, float wy, bool queue) {
  if (selHasMobile()) {
    int p = pickAt(I.mx, I.my);
    if (p >= 0 && U[p].team == 1) {
      issueGroupOrder(g_sel, O_ATTACK, U[p].x, U[p].y, p, queue);
      ackSound(true); g_markers.push_back({U[p].x, U[p].y, 0, rgba(255, 70, 60)});
    } else {
      issueGroupOrder(g_sel, O_MOVE, wx, wy, -1, queue);
      ackSound(false); g_markers.push_back({wx, wy, 0, rgba(90, 255, 110)});
    }
    return;
  }
  int b = selBarracks();
  if (b >= 0) { U[b].hasRally = true; U[b].rallyX = wx; U[b].rallyY = wy; ackSound(false); g_markers.push_back({wx, wy, 0, rgba(90, 255, 110)}); }
}

static void stopSel() { for (int id : g_sel) if (U[id].team == 0 && isMobile(U[id])) { Unit& u = U[id]; u.orders.clear(); u.orderStarted = false; u.target = -1; stopMoving(u); u.homeX = u.x; u.homeY = u.y; } ackSound(false); }
static void holdSel() { issueGroupOrder(g_sel, O_HOLD, 0, 0, -1, false); ackSound(false); }

// cells on a 4-connected line, so diagonal walls have no gaps
static void wallLine(int x0, int y0, int x1, int y1, std::vector<int>& out) {
  out.clear();
  int dx = abs(x1 - x0), dy = abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, x = x0, y = y0, e = dx - dy;
  out.push_back(cidx(x, y));
  while (x != x1 || y != y1) {
    if (e * 2 > -dy && x != x1 && (2 * e > dy - dx || y == y1)) { e -= dy; x += sx; }
    else { e += dx; y += sy; }
    out.push_back(cidx(x, y));
    if (out.size() > 200) break;
  }
}
static bool wallCellOk(int c) {
  int x = c % MW, y = c / MW;
  if (!passable(x, y) || M.c[c].terr == T_SHALLOW) return false;
  for (auto& u : U) if (u.alive && isMobile(u) && u.x + urad(u) > x && u.x - urad(u) < x + 1 && u.y + urad(u) > y && u.y - urad(u) < y + 1) return false;
  return true;
}

// ---------------------------------------------------------------- command card ----------------------------------------------------------------
struct Button { const char* label; const char* key; const char* tip; int action; bool on; };
enum { A_MOVE, A_STOP, A_HOLD, A_AMOVE, A_PATROL, A_WALL, A_T0, A_T1, A_T2, A_RALLY };
static int buildButtons(Button* b) {
  int n = 0;
  if (selHasMobile()) {
    b[n++] = {"Move", "M", "Move, ignoring enemies on the way", A_MOVE, true};
    b[n++] = {"Stop", "X", "Stop and forget all orders", A_STOP, true};
    b[n++] = {"Hold", "H", "Hold position: shoot, never move", A_HOLD, true};
    b[n++] = {"Attack", "F", "Attack-move: fight everything on the way", A_AMOVE, true};
    b[n++] = {"Patrol", "P", "Patrol between here and a point", A_PATROL, true};
  } else if (selBarracks() >= 0) {
    static char c0[16], c1[16], c2[16];
    sprintf(c0, "Q %dg", UT[0].cost); sprintf(c1, "E %dg", UT[1].cost); sprintf(c2, "R %dg", UT[2].cost);
    b[n++] = {"Troop", c0, "Trooper: rifle, good range", A_T0, G.gold >= UT[0].cost};
    b[n++] = {"Brute", c1, "Bruiser: tough, heavy short-range rifle", A_T1, G.gold >= UT[1].cost};
    b[n++] = {"Runner", c2, "Runner: cheap revolver scout, sees far", A_T2, G.gold >= UT[2].cost};
    b[n++] = {"Rally", "T", "Set where new units walk to", A_RALLY, true};
    b[n++] = {"", "", "", -1, false};
  } else {
    for (int i = 0; i < 5; i++) b[n++] = {"", "", "", -1, false};
  }
  static char wc[16]; sprintf(wc, "B %dg", WALL_COST);
  b[n++] = {"Wall", wc, "Build walls: drag a line, right-drag removes", A_WALL, true};
  return n;
}
static void doAction(int a) {
  switch (a) {
    case A_MOVE: g_mode = MODE_MOVE; break;
    case A_STOP: stopSel(); break;
    case A_HOLD: holdSel(); break;
    case A_AMOVE: g_mode = MODE_AMOVE; break;
    case A_PATROL: g_mode = MODE_PATROL; break;
    case A_WALL: g_mode = g_mode == MODE_WALL ? MODE_NONE : MODE_WALL; break;
    case A_T0: case A_T1: case A_T2: trainUnit(selBarracks(), a - A_T0); break;
    case A_RALLY: g_mode = MODE_RALLY; break;
  }
}
static const float CARD_X = 508, BTN_W = 40, BTN_H = 31;
static int buttonAt(float mx, float my) {
  if (mx < CARD_X || my < VIEW_H + 4) return -1;
  int col = (int)((mx - CARD_X) / (BTN_W + 2)), row = (int)((my - VIEW_H - 4) / (BTN_H + 2));
  if (col < 0 || col > 2 || row < 0 || row > 1) return -1;
  return row * 3 + col;
}

// ---------------------------------------------------------------- input ----------------------------------------------------------------
static void handleInput(float dt) {
  cleanSelection();
  bool shift = I.key[VK_SHIFT], ctrl = I.key[VK_CONTROL];
  if (I.keyP[VK_F1]) g_debug = !g_debug;
  if (I.keyP[VK_F2]) g_help = !g_help;
  if (I.keyP[VK_F5]) g_newMap = true;
  if (g_paused) {
    if (I.keyP[VK_ESCAPE] || I.lbP) g_paused = false;
    if (I.keyP['Q']) g_quit = true;
    return;
  }
  if (I.keyP[VK_ESCAPE]) {
    if (g_help) g_help = false;
    else if (g_mode != MODE_NONE) { g_mode = MODE_NONE; g_wallDrag = false; }
    else g_paused = true;
  }
  // camera
  float pan = 700 * dt / g_zoom;
  bool wasd = !ctrl;  // WASD scrolls (Ctrl held leaves them alone)
  const int EDGE = 14;  // edge-scroll band in screen pixels (of 640x360)
  bool edge = I.focus && I.inside;
  if (I.key[VK_LEFT] || (wasd && I.key['A']) || (edge && I.mx < EDGE)) g_camX -= pan;
  if (I.key[VK_RIGHT] || (wasd && I.key['D']) || (edge && I.mx >= VW - EDGE)) g_camX += pan;
  if (I.key[VK_UP] || (wasd && I.key['W']) || (edge && I.my < EDGE)) g_camY -= pan;
  if (I.key[VK_DOWN] || (wasd && I.key['S']) || (edge && I.my >= VH - EDGE)) g_camY += pan;
  if (I.mbP) { g_mmbX = I.mx; g_mmbY = I.my; }
  if (I.mb) { g_camX -= (I.mx - g_mmbX) / g_zoom; g_camY -= (I.my - g_mmbY) / g_zoom; g_mmbX = I.mx; g_mmbY = I.my; }
  if (I.wheel && I.my < VIEW_H) {
    static const float Z[3] = {0.5f, 1, 2};
    int zi = g_zoom < 0.75f ? 0 : g_zoom < 1.5f ? 1 : 2;
    int nz = zi + (I.wheel > 0 ? 1 : -1);
    if (nz >= 0 && nz <= 2) {
      float wx, wy; s2w(I.mx, I.my, wx, wy);
      g_zoom = Z[nz];
      float ix = (wx - wy) * 32, iy = (wx + wy) * 16;
      g_camX = ix - (I.mx - VW * 0.5f) / g_zoom; g_camY = iy - (I.my - VIEW_H * 0.5f) / g_zoom;
    }
  }
  if (I.keyP[VK_SPACE] && G.alertT > -50) centerOn(G.alertX, G.alertY);
  if (I.keyP[VK_HOME] && G.barracks >= 0 && U[G.barracks].alive) centerOn(U[G.barracks].x, U[G.barracks].y);
  clampCamera();

  // hotkeys
  for (int k = 0; k < 10; k++) {
    if (!I.keyP['0' + k]) continue;
    if (ctrl) { g_groups[k] = g_sel; sfx(700, 700, 0.05f, 0.08f, W_TRI); }
    else if (!g_groups[k].empty()) {
      if (shift) { for (int id : g_groups[k]) if (!isSelected(id)) g_sel.push_back(id); }
      else {
        if (g_sel == g_groups[k] && G.time - g_groupTapT[k] < 0.4f) {
          float cx = 0, cy = 0; for (int id : g_sel) { cx += U[id].x; cy += U[id].y; }
          centerOn(cx / g_sel.size(), cy / g_sel.size());
        }
        g_sel = g_groups[k];
      }
      g_groupTapT[k] = G.time; selectSound();
    }
  }
  bool hasMob = selHasMobile();
  int bar = selBarracks();
  if (hasMob) {
    if (I.keyP['X']) stopSel();
    if (I.keyP['H']) holdSel();
    if (I.keyP['F']) g_mode = MODE_AMOVE;
    if (I.keyP['P']) g_mode = MODE_PATROL;
    if (I.keyP['M']) g_mode = MODE_MOVE;
  } else if (bar >= 0) {
    if (I.keyP['Q']) trainUnit(bar, 0);
    if (I.keyP['E']) trainUnit(bar, 1);
    if (I.keyP['R']) trainUnit(bar, 2);
    if (I.keyP['T']) g_mode = MODE_RALLY;
  }
  if (I.keyP['B']) g_mode = g_mode == MODE_WALL ? MODE_NONE : MODE_WALL;

  float wx, wy; s2w(I.mx, I.my, wx, wy);
  g_tip = 0;
  // ---- panel
  if (I.my >= VIEW_H && !g_drag && !g_wallDrag) {
    if (overMinimap(I.mx, I.my)) {
      float mx, my; mm2w(I.mx, I.my, mx, my);
      mx = fmaxf(0, fminf(MW - 0.01f, mx)); my = fmaxf(0, fminf(MH - 0.01f, my));
      if (I.lb && g_mode == MODE_NONE) centerOn(mx, my);
      if (I.lbP && (g_mode == MODE_AMOVE || g_mode == MODE_PATROL || g_mode == MODE_MOVE)) {
        orderAt(g_mode == MODE_AMOVE ? O_AMOVE : g_mode == MODE_PATROL ? O_PATROL : O_MOVE, mx, my, shift);
        if (!shift) g_mode = MODE_NONE;
      }
      if (I.lbP && g_mode == MODE_RALLY && bar >= 0) { U[bar].hasRally = true; U[bar].rallyX = mx; U[bar].rallyY = my; g_mode = MODE_NONE; }
      if (I.rbP) smartOrder(mx, my, shift);
      return;
    }
    Button bt[8]; int nb = buildButtons(bt);
    int bi = buttonAt(I.mx, I.my);
    if (bi >= 0 && bi < nb && bt[bi].action >= 0) {
      g_tip = bt[bi].tip;
      if (I.lbP) doAction(bt[bi].action);
      return;
    }
    // selection icons
    if (g_sel.size() > 1 && I.mx >= 140 && I.mx < 500 && I.lbP) {
      int col = (int)((I.mx - 140) / 20), row = (int)((I.my - VIEW_H - 6) / 30);
      int k = row * 18 + col;
      if (row >= 0 && row < 2 && col >= 0 && col < 18 && k < (int)g_sel.size()) {
        int id = g_sel[k];
        if (shift) g_sel.erase(g_sel.begin() + k); else { g_sel.clear(); g_sel.push_back(id); }
        selectSound();
      }
    }
    // the barracks queue: click to cancel
    if (g_sel.size() == 1 && bar >= 0 && I.lbP && I.my >= VIEW_H + 40 && I.my < VIEW_H + 62) {
      int k = (int)((I.mx - 140) / 22);
      if (k >= 0 && k < (int)U[bar].queue.size()) { G.gold += UT[U[bar].queue[k]].cost; U[bar].queue.erase(U[bar].queue.begin() + k); if (k == 0) U[bar].prodT = 0; }
    }
    return;
  }
  // ---- world
  if (g_mode == MODE_WALL) {
    int cx = (int)floorf(wx), cy = (int)floorf(wy);
    if ((I.lbP || I.rbP) && inMap(cx, cy)) { g_wallDrag = true; g_wallRemove = I.rbP; g_wallX0 = cx; g_wallY0 = cy; }
    if (g_wallDrag && ((!g_wallRemove && I.lbR) || (g_wallRemove && I.rbR))) {
      g_wallDrag = false;
      cx = std::max(0, std::min(MW - 1, cx)); cy = std::max(0, std::min(MH - 1, cy));
      std::vector<int> cells; wallLine(g_wallX0, g_wallY0, cx, cy, cells);
      int placed = 0;
      for (int c : cells) {
        if (g_wallRemove) { if (M.c[c].block == B_WALL) { M.c[c].block = B_NONE; G.gold += WALL_COST / 2; M.version++; placed++; } }
        else if (wallCellOk(c)) {
          if (G.gold < WALL_COST) { say("Not enough gold"); break; }
          G.gold -= WALL_COST; setBlock(c % MW, c / MW, B_WALL); placed++;
        }
      }
      if (placed) sfx(g_wallRemove ? 300 : 160, g_wallRemove ? 200 : 90, 0.15f, 0.3f, W_NOISE);
    }
    return;
  }
  if (g_mode == MODE_RALLY) {
    if (I.lbP && bar >= 0) { U[bar].hasRally = true; U[bar].rallyX = wx; U[bar].rallyY = wy; ackSound(false); g_markers.push_back({wx, wy, 0, rgba(90, 255, 110)}); g_mode = MODE_NONE; }
    if (I.rbP) g_mode = MODE_NONE;
    return;
  }
  if (g_mode == MODE_AMOVE || g_mode == MODE_PATROL || g_mode == MODE_MOVE) {
    if (I.lbP) {
      orderAt(g_mode == MODE_AMOVE ? O_AMOVE : g_mode == MODE_PATROL ? O_PATROL : O_MOVE, wx, wy, shift);
      if (!shift) g_mode = MODE_NONE;
    }
    if (I.rbP) g_mode = MODE_NONE;
    return;
  }
  if (I.lbP) { g_drag = true; g_dragX = I.mx; g_dragY = I.my; }
  if (g_drag && I.lbR) {
    g_drag = false;
    float dx = I.mx - g_dragX, dy = I.my - g_dragY;
    if (fabsf(dx) < 4 && fabsf(dy) < 4) {
      int p = pickAt(I.mx, I.my);
      if (p < 0) { if (!shift) g_sel.clear(); }
      else {
        bool dbl = (G.time - g_lastClickT < 0.35f && g_lastClickType == U[p].type) || ctrl;
        g_lastClickT = G.time; g_lastClickType = U[p].type;
        if (dbl && U[p].team == 0 && isMobile(U[p])) {
          if (!shift) g_sel.clear();
          for (int i = 0; i < (int)U.size(); i++) {
            Unit& u = U[i];
            if (!u.alive || u.team != 0 || u.type != U[p].type) continue;
            float sx, sy; w2s(u.x, u.y, 0, sx, sy);
            if (sx >= 0 && sx < VW && sy >= 0 && sy < VIEW_H && !isSelected(i)) g_sel.push_back(i);
          }
        } else if (shift && U[p].team == 0 && isMobile(U[p]) && selHasMobile()) {
          auto it = std::find(g_sel.begin(), g_sel.end(), p);
          if (it != g_sel.end()) g_sel.erase(it); else g_sel.push_back(p);
        } else { g_sel.clear(); g_sel.push_back(p); }
        selectSound();
      }
    } else {
      float x0 = fminf(g_dragX, I.mx), x1 = fmaxf(g_dragX, I.mx), y0 = fminf(g_dragY, I.my), y1 = fmaxf(g_dragY, I.my);
      std::vector<int> got;
      for (int i = 0; i < (int)U.size(); i++) {
        Unit& u = U[i];
        if (!u.alive || u.team != 0 || !isMobile(u)) continue;
        float sx, sy; w2s(u.x, u.y, 0, sx, sy);
        sy -= 8 * g_zoom;
        if (sx >= x0 - 4 && sx <= x1 + 4 && sy >= y0 - 6 && sy <= y1 + 6) got.push_back(i);
      }
      if (!got.empty()) {
        if (!shift) g_sel.clear();
        for (int id : got) if (!isSelected(id)) g_sel.push_back(id);
        selectSound();
      } else if (!shift) {
        int p = pickAt((x0 + x1) / 2, (y0 + y1) / 2);
        g_sel.clear(); if (p >= 0) g_sel.push_back(p);
      }
    }
  }
  if (I.rbP) smartOrder(wx, wy, shift);
}

// ---------------------------------------------------------------- HUD ----------------------------------------------------------------
static const u32 PANEL = rgba(28, 30, 38), PANEL_HI = rgba(70, 74, 90), PANEL_LO = rgba(14, 15, 20), TXT = rgba(232, 228, 214), DIM = rgba(150, 150, 140);

static const char* orderName(const Unit& u) {
  if (!isMobile(u)) return u.queue.empty() ? "Ready" : "Training";
  if (u.orders.empty()) return u.target >= 0 ? "Fighting" : u.moving ? "Returning" : "Idle";
  switch (u.orders[0].type) {
    case O_MOVE: return "Moving";
    case O_AMOVE: return u.target >= 0 ? "Fighting" : "Attack-moving";
    case O_ATTACK: return "Attacking";
    case O_PATROL: return "Patrolling";
    case O_HOLD: return "Holding";
  }
  return "";
}

static void drawMinimap() {
  Spr& s = g_minimapSpr;
  float u0 = s.u0, v0 = s.v0, u1 = s.u1, v1 = s.v1;
  float tx = MMX + 64, ty = MMY, rx = MMX + 128, ry = MMY + 32, bx = MMX + 64, by = MMY + 64, lx = MMX, ly = MMY + 32;
  pushV(tx, ty, u0, v0, 0xffffffffu, 1); pushV(rx, ry, u1, v0, 0xffffffffu, 1); pushV(bx, by, u1, v1, 0xffffffffu, 1);
  pushV(tx, ty, u0, v0, 0xffffffffu, 1); pushV(bx, by, u1, v1, 0xffffffffu, 1); pushV(lx, ly, u0, v1, 0xffffffffu, 1);
  for (int c = 0; c < MN; c++) if (M.c[c].block == B_WALL) { float mx, my; w2mm(c % MW + 0.5f, c / MW + 0.5f, mx, my); rect(mx, my, 1, 1, rgba(150, 200, 255)); }
  for (int i = 0; i < (int)U.size(); i++) {
    Unit& u = U[i];
    if (!u.alive) continue;
    float mx, my; w2mm(u.x, u.y, mx, my);
    u32 c = u.team == 0 ? (isSelected(i) ? rgba(140, 255, 140) : rgba(90, 150, 255)) : rgba(255, 70, 60);
    if (UT[u.type].building) rect(mx - 3, my - 2, 6, 4, c); else rect(mx - 1, my - 1, 2, 2, c);
  }
  // camera footprint
  float cx[4], cy[4], sxs[4] = {0, (float)VW, (float)VW, 0}, sys[4] = {0, 0, (float)VIEW_H, (float)VIEW_H};
  for (int k = 0; k < 4; k++) { float wx, wy; s2w(sxs[k], sys[k], wx, wy); w2mm(wx, wy, cx[k], cy[k]); }
  for (int k = 0; k < 4; k++) line(cx[k], cy[k], cx[(k + 1) % 4], cy[(k + 1) % 4], 1, rgba(255, 255, 255, 200));
  if (G.time - G.alertT < 3) {
    float mx, my; w2mm(G.alertX, G.alertY, mx, my);
    float r = 3 + fmodf((G.time - G.alertT) * 12, 8);
    outlineRect(mx - r, my - r, r * 2, r * 2, rgba(255, 80, 60));
  }
}

static void bevel(float x, float y, float w, float h, u32 fill) {
  rect(x, y, w, h, fill);
  rect(x, y, w, 1, PANEL_HI); rect(x, y, 1, h, PANEL_HI);
  rect(x, y + h - 1, w, 1, PANEL_LO); rect(x + w - 1, y, 1, h, PANEL_LO);
}

static void drawUnitIcon(const Unit& u, float x, float y) {
  if (UT[u.type].building) {
    Spr s = g_sheet[u.type == UT_FORTRESS ? SH_STONE : SH_BRICK].tile(u.type == UT_FORTRESS ? 0 : 0);
    spriteWH(s, x, y, 16, 16, 0xffffffffu, 0);
    return;
  }
  const USpr& s = g_usp[u.team][u.type][ACT_IDLE][1][0];
  spriteWH(s.s, x + 6 + s.ox, y + 13 + s.oy, (float)s.s.w, (float)s.s.h, 0xffffffffu, 0);
}

static void drawHud() {
  char buf[160];
  // wall ghost / drag box / targeting
  if (g_mode == MODE_WALL && I.my < VIEW_H) {
    float wx, wy; s2w(I.mx, I.my, wx, wy);
    int cx = (int)floorf(wx), cy = (int)floorf(wy);
    std::vector<int> cells;
    if (g_wallDrag) wallLine(g_wallX0, g_wallY0, std::max(0, std::min(MW - 1, cx)), std::max(0, std::min(MH - 1, cy)), cells);
    else if (inMap(cx, cy)) cells.push_back(cidx(cx, cy));
    int cost = 0;
    for (int c : cells) {
      bool ok = g_wallRemove && g_wallDrag ? M.c[c].block == B_WALL : wallCellOk(c);
      if (ok && !(g_wallRemove && g_wallDrag)) cost += WALL_COST;
      groundDiamond((float)(c % MW), (float)(c / MW), 1, 1, g_wallRemove && g_wallDrag ? rgba(255, 140, 60, ok ? 130 : 40) : ok ? rgba(90, 255, 120, 110) : rgba(255, 60, 60, 90));
    }
    if (!(g_wallRemove && g_wallDrag)) { sprintf(buf, "%dg", cost); text(I.mx + 12, I.my + 14, buf, cost <= G.gold ? TXT : rgba(255, 90, 80)); }
  }
  if (g_drag) {
    float x0 = fminf(g_dragX, I.mx), y0 = fminf(g_dragY, I.my), w = fabsf(I.mx - g_dragX), h = fabsf(I.my - g_dragY);
    if (w > 3 || h > 3) { rect(x0, y0, w, h, rgba(90, 255, 110, 40)); outlineRect(x0, y0, w, h, rgba(90, 255, 110)); }
  }
  // top bar
  rect(0, 0, VW, 16, rgba(14, 15, 20, 200));
  int army = 0; for (auto& u : U) if (u.alive && u.team == 0 && isMobile(u)) army++;
  sprintf(buf, "Gold %d", (int)G.gold); text(6, 3, buf, rgba(255, 214, 90));
  sprintf(buf, "Army %d", army); text(84, 3, buf, TXT);
  sprintf(buf, "Kills %d", G.kills); text(150, 3, buf, TXT);
  if (G.fortress >= 0 && U[G.fortress].alive) {
    int s = (int)ceilf(fmaxf(0, G.nextWave));
    sprintf(buf, "Wave %d in %d:%02d", G.wave + 1, s / 60, s % 60);
    text(230, 3, buf, G.nextWave < 15 ? rgba(255, 110, 90) : TXT);
  }
  const char* hint = "F1 paths  F2 help";
  text(VW - textWidth(hint) - 6, 3, hint, DIM);
  if (g_debug) {
    sprintf(buf, "A* %d searches, %d nodes, %.2f ms", g_pstat.searches, g_pstat.expanded, g_pstat.ms);
    text(6, 20, buf, rgba(120, 230, 255));
  }
  if (G.time - G.msgT < 2.5f) textC(VW / 2.0f, 24, G.msg, withAlpha(TXT, fminf(1, (2.5f - (G.time - G.msgT)) * 2)));
  if (g_mode == MODE_AMOVE) textC(VW / 2.0f, VIEW_H - 16, "Attack-move: left click a spot or an enemy", rgba(255, 120, 100));
  if (g_mode == MODE_PATROL) textC(VW / 2.0f, VIEW_H - 16, "Patrol: left click the far end", rgba(120, 170, 255));
  if (g_mode == MODE_MOVE) textC(VW / 2.0f, VIEW_H - 16, "Move: left click a spot", rgba(120, 255, 140));
  if (g_mode == MODE_RALLY) textC(VW / 2.0f, VIEW_H - 16, "Rally: left click where new units go", rgba(120, 255, 140));
  if (g_mode == MODE_WALL) textC(VW / 2.0f, VIEW_H - 16, "Walls: drag to build, right-drag to remove, Esc done", rgba(150, 200, 255));
  if (g_tip) { int w = textWidth(g_tip); rect(VW - w - 12, VIEW_H - 18, w + 8, 16, rgba(14, 15, 20, 220)); text(VW - w - 8, VIEW_H - 15, g_tip, TXT); }

  // bottom panel
  rect(0, VIEW_H, VW, PANEL_H, PANEL);
  rect(0, VIEW_H, VW, 1, PANEL_HI);
  rect(0, VIEW_H + 1, VW, 1, PANEL_LO);
  bevel(MMX - 2, MMY - 2, 132, 68, PANEL_LO);
  drawMinimap();
  // selection
  bevel(136, VIEW_H + 4, 368, PANEL_H - 8, rgba(22, 24, 30));
  if (g_sel.size() == 1) {
    Unit& u = U[g_sel[0]];
    const UType& T = UT[u.type];
    drawUnitIcon(u, 146, VIEW_H + 16);
    text(170, VIEW_H + 9, T.name, u.team == 0 ? rgba(130, 180, 255) : rgba(255, 120, 100));
    sprintf(buf, "%d/%d", (int)ceilf(u.hp), (int)T.hp); text(250, VIEW_H + 9, buf, TXT);
    drawHealthBar(170 + 40, VIEW_H + 24, u.hp / T.hp, u.team, 80);
    text(270, VIEW_H + 22, orderName(u), DIM);
    if (u.type == UT_BARRACKS && u.team == 0) {
      for (int k = 0; k < 5; k++) {
        float x = 140 + k * 22, y = VIEW_H + 40;
        bevel(x, y, 20, 22, PANEL_LO);
        if (k < (int)u.queue.size()) {
          { const USpr& s = g_usp[0][u.queue[k]][ACT_IDLE][1][0]; spriteWH(s.s, x + 10 + s.ox, y + 18 + s.oy, (float)s.s.w, (float)s.s.h, 0xffffffffu, 0); }
          if (k == 0) rect(x + 1, y + 19, 18 * u.prodT / UT[u.queue[0]].buildTime, 2, rgba(90, 220, 90));
        }
      }
      text(258, VIEW_H + 46, u.queue.empty() ? "Q E R to train" : "click to cancel", DIM);
    } else if (!T.building || T.dmg > 0) {
      sprintf(buf, "Dmg %d  Rng %.1f  Spd %.1f", (int)T.dmg, T.melee ? 0.0f : T.range, T.speed);
      text(146, VIEW_H + 44, buf, DIM);
    }
  } else if (g_sel.size() > 1) {
    for (size_t k = 0; k < g_sel.size() && k < 36; k++) {
      Unit& u = U[g_sel[k]];
      float x = 140 + (k % 18) * 20, y = VIEW_H + 12 + (k / 18) * 30;
      drawUnitIcon(u, x + 2, y);
      drawHealthBar(x + 9, y + 16, u.hp / UT[u.type].hp, u.team, 14);
    }
    if (g_sel.size() > 36) { sprintf(buf, "+%d", (int)g_sel.size() - 36); text(470, VIEW_H + 54, buf, TXT); }
  } else {
    text(146, VIEW_H + 10, "Nothing selected", DIM);
    text(146, VIEW_H + 26, "Drag a box over your units, right click", DIM);
    text(146, VIEW_H + 39, "to move. F2 shows every control.", DIM);
  }
  // command card
  Button bt[8]; int nb = buildButtons(bt);
  int hover = I.my >= VIEW_H ? buttonAt(I.mx, I.my) : -1;
  for (int i = 0; i < 6; i++) {
    float x = CARD_X + (i % 3) * (BTN_W + 2), y = VIEW_H + 4 + (i / 3) * (BTN_H + 2);
    bool real = i < nb && bt[i].action >= 0;
    bool act = real && ((bt[i].action == A_AMOVE && g_mode == MODE_AMOVE) || (bt[i].action == A_PATROL && g_mode == MODE_PATROL) ||
                        (bt[i].action == A_MOVE && g_mode == MODE_MOVE) || (bt[i].action == A_WALL && g_mode == MODE_WALL) || (bt[i].action == A_RALLY && g_mode == MODE_RALLY));
    bevel(x, y, BTN_W, BTN_H, !real ? rgba(20, 21, 26) : act ? rgba(60, 90, 60) : hover == i ? rgba(58, 62, 76) : rgba(40, 43, 54));
    if (!real) continue;
    u32 c = bt[i].on ? TXT : rgba(120, 110, 100);
    textC(x + BTN_W / 2, y + 5, bt[i].label, c);
    textC(x + BTN_W / 2, y + 18, bt[i].key, bt[i].on ? rgba(255, 214, 90) : rgba(130, 110, 80));
  }

  // overlays
  if (g_help) {
    static const char* L[] = {
        "Left click / drag box: select    Shift: add/remove",
        "Double click or Ctrl+click: all of that type on screen",
        "Right click: move, or attack what you click on",
        "Shift+right click: queue waypoints",
        "F attack-move   P patrol   M move   X stop   H hold",
        "Ctrl+1-9 set group, 1-9 recall, tap twice to look",
        "Barracks: Q E R train, T or right click sets rally",
        "B walls: drag a line, right-drag removes",
        "WASD / arrows / edge / middle drag: scroll, wheel: zoom",
        "Space: last alert   Home: barracks   F1: pathing view",
        "F5: new map   F11 or Alt+Enter: fullscreen   Esc: pause",
    };
    int n = sizeof(L) / sizeof(L[0]);
    float h = n * 14 + 30, y0 = (VIEW_H - h) / 2;
    rect(110, y0, 420, h, rgba(14, 15, 20, 235)); outlineRect(110, y0, 420, h, PANEL_HI);
    textC(VW / 2.0f, y0 + 8, "CONTROLS", rgba(255, 214, 90));
    for (int i = 0; i < n; i++) text(122, y0 + 26 + i * 14, L[i], TXT);
  }
  if (G.state != 0) {
    rect(0, VIEW_H / 2 - 30, VW, 60, rgba(10, 10, 14, 210));
    textC(VW / 2.0f, VIEW_H / 2 - 18, G.state == 1 ? "VICTORY - the fortress has fallen" : "DEFEAT - your army is gone", G.state == 1 ? rgba(255, 214, 90) : rgba(255, 90, 80));
    textC(VW / 2.0f, VIEW_H / 2 + 4, "F5 for a new map", TXT);
  }
  if (g_paused) {
    rect(0, 0, VW, VH, rgba(0, 0, 0, 140));
    textC(VW / 2.0f, VH / 2 - 14, "PAUSED", rgba(255, 214, 90));
    textC(VW / 2.0f, VH / 2 + 4, "Esc or click: resume    Q: quit", TXT);
  }
  // cursor
  // cursor: a small CS 1.6 style crosshair, four 1 px lines around an empty centre. White; red over an enemy;
  // tinted while picking a target for an order
  if (I.inside) {
    u32 c = 0xffffffffu;
    if (g_mode == MODE_AMOVE) c = rgba(255, 80, 60);
    else if (g_mode == MODE_PATROL) c = rgba(110, 170, 255);
    else if (g_mode == MODE_MOVE || g_mode == MODE_RALLY) c = rgba(110, 255, 130);
    else { int p = I.my < VIEW_H ? pickAt(I.mx, I.my) : -1; if (p >= 0 && U[p].team == 1) c = rgba(255, 110, 100); }
    float x = floorf(I.mx), y = floorf(I.my);
    const float gap = 2, len = 4;
    for (int pass = 0; pass < 2; pass++) {
      float o = pass ? 0.0f : 1.0f;
      u32 col = pass ? c : rgba(0, 0, 0, 110);  // faint drop shadow so it reads on sand and snow
      rect(x - gap - len + o, y + o, len, 1, col); rect(x + gap + 1 + o, y + o, len, 1, col);
      rect(x + o, y - gap - len + o, 1, len, col); rect(x + o, y + gap + 1 + o, 1, len, col);
    }
  }
}

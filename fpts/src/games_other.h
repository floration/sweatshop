// OTHER games: Memory Match, Minefield, Slide Puzzle, Sketch.
#pragma once

// a picture by number: 0-6 casino symbols, 7-10 the four faces
static void picture(int k, float x, float y, float r) { if (k < 7) drawSym(k, x, y, r); else drawFace(k - 7, x, y + r * 0.1f, r * 0.75f); }

// ============================== MEMORY MATCH ==============================
namespace memory {
static const int C = 5, Rr = 4;
static int card[20], first, second; static bool gone[20], up[20]; static float flipT[20], t, waitT; static int pairs, misses;
static void start(int) {
  int pics[11]; for (int i = 0; i < 11; i++) pics[i] = i; shuffleV(pics, 11);
  for (int i = 0; i < 20; i++) card[i] = pics[i / 2];
  shuffleV(card, 20);
  for (int i = 0; i < 20; i++) { gone[i] = up[i] = false; flipT[i] = 1; }
  first = second = -1; t = 0; waitT = 0; pairs = 0; misses = 0;
}
static void tick(float dt) {
  t += dt; for (auto& f : flipT) f += dt;
  float cw = 140, ch = 128, gx = 16, ox = (LW - (C * cw + (C - 1) * gx)) / 2, oy = 100;
  if (dt > 0) {
    if (waitT > 0) {
      waitT -= dt;
      if (waitT <= 0) {
        if (card[first] == card[second]) { gone[first] = gone[second] = true; }
        else { up[first] = up[second] = false; flipT[first] = flipT[second] = 0; }
        first = second = -1;
        if (pairs == 10) gameOver(t, fmt("%d misses", misses));
      }
    } else if (M.pressed) {
      for (int i = 0; i < 20; i++) {
        float x = ox + (i % C) * (cw + gx), y = oy + (i / C) * (ch + gx);
        if (gone[i] || up[i] || !inRect(M.x, M.y, x, y, cw, ch)) continue;
        up[i] = true; flipT[i] = 0; sFlip();
        if (first < 0) first = i;
        else {
          second = i;
          if (card[first] == card[second]) { pairs++; waitT = 0.45f; sGood();
            float x1 = ox + (second % C) * (cw + gx) + cw / 2, y1 = oy + (second / C) * (ch + gx) + ch / 2; burst(x1, y1, hexc(0xFFD43B), 16, 300, 5, 1); }
          else { misses++; waitT = 0.8f; sfx(300, 220, 0.12f, 0.15f, W_TRI); }
        }
        break;
      }
    }
  }
  bgPattern(hexc(0xFFB5A7), hexc(0xFCD5CE));
  for (int i = 0; i < 20; i++) {
    float x = ox + (i % C) * (cw + gx), y = oy + (i / C) * (ch + gx);
    if (gone[i] && waitT <= 0) { rbox(x, y, cw, ch, 14, withA(WHITE, 0.25f)); continue; }
    float k = clampf(flipT[i] / 0.18f, 0, 1);
    float w = cw * fabsf(1 - 2 * k);
    bool showFace = (k >= 0.5f) == up[i];
    if (flipT[i] >= 0.18f) { w = cw; showFace = up[i]; }
    if (w < 2) continue;
    float xx = x + (cw - w) / 2;
    rbox(xx + 3, y + 5, w, ch, 14, withA(BLACK, 0.2f));
    if (showFace) { rbox(xx, y, w, ch, 14, WHITE); if (w > cw * 0.5f) picture(card[i], x + cw / 2, y + ch / 2, 40 * w / cw); }
    else { bool hov = inRect(M.x, M.y, x, y, cw, ch); rbox(xx, y, w, ch, 14, hov ? hexc(0xF07167) : hexc(0xE5383B)); rbox(xx + 8, y + 8, w - 16, ch - 16, 10, withA(WHITE, 0.15f), true);
           if (w > cw * 0.5f) text(x + cw / 2, y + ch / 2 - 26, "?", 48, withA(WHITE, 0.8f), 1, 0.1f); }
  }
  hud("MEMORY MATCH", fmt("%.1f", t), fmt("PAIRS %d/10", pairs), hexc(0xC9184A));
}
static void icon(float x, float y, float s) {
  rbox(x - s * 0.75f, y - s * 0.5f, s * 0.68f, s * 0.9f, 6, hexc(0xE5383B)); text(x - s * 0.41f, y - s * 0.38f, "?", s * 0.6f, WHITE, 1, 0.1f);
  rbox(x + s * 0.07f, y - s * 0.4f, s * 0.68f, s * 0.9f, 6, WHITE); drawSym(2, x + s * 0.41f, y + s * 0.05f, s * 0.25f);
}
static int id = REG({"MEMORY MATCH", "Flip two cards at a time and find all ten matching pairs as fast as you can.", CAT_OTHER, B_LOW, U_SEC, 0, 0xC9184A, start, tick, icon});
}

// ============================== MINEFIELD ==============================
namespace mines {
static const int W = 16, H = 10, NM = 24;
static bool mine[H][W], open_[H][W], flag[H][W]; static int adj[H][W], opened; static bool placed, dead; static float t, deadT;
static void start(int) { memset(mine, 0, sizeof mine); memset(open_, 0, sizeof open_); memset(flag, 0, sizeof flag); placed = false; dead = false; t = 0; opened = 0; deadT = 0; }
static void place(int sx, int sy) {
  int n = 0;
  while (n < NM) { int x = irand(W), y = irand(H); if (mine[y][x] || (abs(x - sx) <= 1 && abs(y - sy) <= 1)) continue; mine[y][x] = true; n++; }
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
    int c = 0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int xx = x + i, yy = y + j; if (xx >= 0 && yy >= 0 && xx < W && yy < H && mine[yy][xx]) c++; }
    adj[y][x] = c;
  }
  placed = true;
}
static void reveal(int x, int y) {
  if (x < 0 || y < 0 || x >= W || y >= H || open_[y][x] || flag[y][x]) return;
  open_[y][x] = true; opened++;
  if (!adj[y][x] && !mine[y][x]) for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) reveal(x + i, y + j);
}
static void tick(float dt) {
  float cs = 54, ox = (LW - cs * W) / 2, oy = 100;
  if (placed && !dead) t += dt;
  if (dead && dt > 0) { deadT += dt; if (deadT > 1.3f) gameOver(0, "BOOM - you hit a mine"); }
  int mx = (int)floorf((M.x - ox) / cs), my = (int)floorf((M.y - oy) / cs);
  bool in = mx >= 0 && my >= 0 && mx < W && my < H;
  if (dt > 0 && !dead && in) {
    if (M.rpressed && !open_[my][mx]) { flag[my][mx] = !flag[my][mx]; sTick(); }
    if (M.pressed && !flag[my][mx]) {
      if (!placed) place(mx, my);
      if (open_[my][mx]) {  // chord: open neighbours if the flags around match the number
        int f = 0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int xx = mx + i, yy = my + j; if (xx >= 0 && yy >= 0 && xx < W && yy < H && flag[yy][xx]) f++; }
        if (f == adj[my][mx]) for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
          int xx = mx + i, yy = my + j;
          if (xx < 0 || yy < 0 || xx >= W || yy >= H || flag[yy][xx] || open_[yy][xx]) continue;
          if (mine[yy][xx]) { dead = true; open_[yy][xx] = true; sBoom(); burst(ox + xx * cs + cs / 2, oy + yy * cs + cs / 2, hexc(0xFFB020), 40, 500, 7); }
          else reveal(xx, yy);
        }
      } else if (mine[my][mx]) { dead = true; open_[my][mx] = true; sBoom(); burst(ox + mx * cs + cs / 2, oy + my * cs + cs / 2, hexc(0xFFB020), 40, 500, 7); }
      else { reveal(mx, my); sClick(); }
      if (!dead && opened == W * H - NM) gameOver(t);
    }
  }
  bgPattern(hexc(0x606C38), hexc(0x687540));
  rbox(ox - 10, oy - 10, cs * W + 20, cs * H + 20, 14, hexc(0x283618));
  static const unsigned NC[9] = {0, 0x1E6091, 0x2D6A4F, 0xC1121F, 0x5A189A, 0x9D0208, 0x00838F, 0x222222, 0x777777};
  int flags = 0;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      float px = ox + x * cs, py = oy + y * cs;
      flags += flag[y][x];
      if (open_[y][x] || (dead && mine[y][x])) {
        rbox(px + 1, py + 1, cs - 2, cs - 2, 6, (x + y) & 1 ? hexc(0xE9DCC9) : hexc(0xF2E8D8));
        if (mine[y][x]) { drawBomb(px + cs / 2, py + cs / 2 + 3, 15, 1, 0, open_[y][x] && dead, 0); if (open_[y][x]) ring(px + cs / 2, py + cs / 2, 22, 4, hexc(0xE5383B)); }
        else if (adj[y][x]) text(px + cs / 2, py + 6, fmt("%d", adj[y][x]), 34, hexc(NC[adj[y][x]]), 1, 0.12f);
      } else {
        bool hov = in && mx == x && my == y && !dead;
        Col g = (x + y) & 1 ? hexc(0x8AB17D) : hexc(0x95BE86);
        rbox(px + 1, py + 1, cs - 2, cs - 2, 6, hov ? shade(g, 0.2f) : g);
        if (flag[y][x]) { line(px + cs * 0.38f, py + cs * 0.2f, px + cs * 0.38f, py + cs * 0.8f, 4, INK); tri(px + cs * 0.4f, py + cs * 0.2f, px + cs * 0.75f, py + cs * 0.35f, px + cs * 0.4f, py + cs * 0.5f, hexc(0xE5383B)); }
      }
    }
  hud("MINEFIELD", fmt("%.1f", t), fmt("MINES %d", NM - flags), hexc(0x283618));
  textS(LW / 2, 662, "Left click: dig    Right click: flag    Click a number to dig around it", 22, withA(WHITE, 0.75f), 1);
}
static void icon(float x, float y, float s) {
  for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) rbox(x - s * 0.7f + i * s * 0.72f, y - s * 0.7f + j * s * 0.72f, s * 0.68f, s * 0.68f, 5, (i + j) & 1 ? hexc(0xF2E8D8) : hexc(0x8AB17D));
  text(x + s * 0.36f, y - s * 0.62f, "3", s * 0.5f, hexc(0xC1121F), 1, 0.12f);
  drawBomb(x - s * 0.34f, y + s * 0.4f, s * 0.22f, 1, 0.5f, false, 0);
}
static int id = REG({"MINEFIELD", "Dig every square that isn't a mine. Numbers tell you how many mines touch that square. Right click to plant a flag. Your first dig is always safe.", CAT_OTHER, B_LOW, U_SEC, 0, 0x283618, start, tick, icon});
}

// ============================== SLIDE PUZZLE ==============================
namespace slide {
static const int N = 4;
static int b[N * N], moves; static float t, ax[N * N], ay[N * N]; static bool began;
static int blank() { for (int i = 0; i < N * N; i++) if (!b[i]) return i; return 0; }
static void slideAt(int i) {
  int e = blank(), ex = e % N, ey = e / N, x = i % N, y = i / N;
  if (x != ex && y != ey) return;
  if (x == ex && y == ey) return;
  int dx = x > ex ? 1 : x < ex ? -1 : 0, dy = y > ey ? 1 : y < ey ? -1 : 0;
  while (ex != x || ey != y) { int nx = ex + dx, ny = ey + dy; b[ey * N + ex] = b[ny * N + nx]; b[ny * N + nx] = 0; ex = nx; ey = ny; }
}
static void start(int) {
  for (int i = 0; i < N * N; i++) b[i] = (i + 1) % (N * N);
  int last = -1;
  for (int k = 0; k < 400; k++) {
    int e = blank(), ex = e % N, ey = e / N, opts[4], n = 0;
    int d[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (auto& q : d) { int nx = ex + q[0], ny = ey + q[1]; if (nx >= 0 && ny >= 0 && nx < N && ny < N && ny * N + nx != last) opts[n++] = ny * N + nx; }
    int c = opts[irand(n)]; last = e; slideAt(c);
  }
  moves = 0; t = 0; began = false;
  for (int i = 0; i < N * N; i++) { ax[i] = 0; ay[i] = 0; }
}
static void tick(float dt) {
  float cs = 136, ox = (LW - cs * N) / 2, oy = 92;
  if (began) t += dt;
  if (dt > 0 && M.pressed) {
    int x = (int)floorf((M.x - ox) / cs), y = (int)floorf((M.y - oy) / cs);
    if (x >= 0 && y >= 0 && x < N && y < N && b[y * N + x]) {
      int before[N * N]; memcpy(before, b, sizeof b);
      slideAt(y * N + x);
      if (memcmp(before, b, sizeof b)) {
        began = true; moves++; sfx(700, 500, 0.05f, 0.15f, W_TRI);
        // remember where each tile came from so it can glide
        for (int i = 0; i < N * N; i++) if (b[i]) for (int j = 0; j < N * N; j++) if (before[j] == b[i] && j != i) { ax[i] = (j % N - i % N) * cs; ay[i] = (j / N - i / N) * cs; }
        bool ok = true; for (int i = 0; i < N * N - 1; i++) ok &= b[i] == i + 1;
        if (ok) gameOver(t, fmt("%d moves", moves));
      }
    }
  }
  for (int i = 0; i < N * N; i++) { ax[i] *= expf(-dt * 22); ay[i] *= expf(-dt * 22); }
  bgPattern(hexc(0x264653), hexc(0x2C5260));
  rbox(ox - 12, oy - 12, cs * N + 24, cs * N + 24, 18, hexc(0x14262D));
  for (int i = 0; i < N * N; i++) {
    if (!b[i]) continue;
    int v = b[i] - 1;
    float px = ox + (i % N) * cs + ax[i], py = oy + (i / N) * cs + ay[i];
    Col c = mixc(mixc(hexc(0xE76F51), hexc(0xF4A261), (v % N) / (N - 1.f)), mixc(hexc(0x2A9D8F), hexc(0xE9C46A), (v % N) / (N - 1.f)), (v / N) / (N - 1.f));
    bool right = b[i] == i + 1;
    panel(px + 4, py + 4, cs - 8, cs - 14, 14, c, 6);
    text(px + cs / 2, py + cs / 2 - 36, fmt("%d", b[i]), 58, right ? WHITE : withA(WHITE, 0.85f), 1, 0.12f);
    if (right) disc(px + cs - 22, py + 20, 6, withA(WHITE, 0.8f));
  }
  hud("SLIDE PUZZLE", fmt("%.1f", t), fmt("MOVES %d", moves), hexc(0x264653));
  textS(LW / 2, 664, "Put the tiles in order 1 to 15. Click a tile in line with the gap to slide it.", 22, withA(WHITE, 0.7f), 1);
}
static void icon(float x, float y, float s) {
  static const char* n[4] = {"1", "2", "3", ""};
  for (int i = 0; i < 4; i++) { if (!*n[i]) continue; float xx = x - s * 0.7f + (i % 2) * s * 0.72f, yy = y - s * 0.7f + (i / 2) * s * 0.72f; rbox(xx, yy, s * 0.66f, s * 0.66f, 6, hexc(i == 0 ? 0xE76F51 : i == 1 ? 0xF4A261 : 0x2A9D8F)); text(xx + s * 0.33f, yy + s * 0.08f, n[i], s * 0.42f, WHITE, 1, 0.12f); }
}
static int id = REG({"SLIDE PUZZLE", "The classic fifteen puzzle. Slide the tiles around until they read 1 to 15 in order.", CAT_OTHER, B_LOW, U_SEC, 0, 0x264653, start, tick, icon});
}

// ============================== SKETCH ==============================
namespace sketch {
struct Seg { float ax, ay, bx, by, r; int col, stamp; };
static std::vector<Seg> segs;
static int col = 0, size = 1, tool = 0;  // tool 0 pen, 1 stamp
static int stampK = 0; static float lx, ly; static bool drawing;
static const unsigned PAL[12] = {0x222222, 0xFFFFFF, 0xE5383B, 0xF78C6B, 0xFFD166, 0x83D483, 0x06D6A0, 0x118AB2, 0x2F4BA0, 0x9B5DE5, 0xF15BB5, 0x8D5524};
static const float SZ[3] = {3, 8, 18};
static const float CX = 120, CY = 80, CW = 820, CH = 620;
static void start(int) { drawing = false; }
static void tick(float dt) {
  bool inCanvas = inRect(M.x, M.y, CX, CY, CW, CH);
  if (dt > 0) {
    if (M.pressed && inCanvas) {
      if (tool == 0) { drawing = true; lx = M.x; ly = M.y; segs.push_back({lx, ly, lx, ly, SZ[size], col, -1}); }
      else { segs.push_back({M.x, M.y, M.x, M.y, 20 + size * 14.f, col, stampK}); sPop(); }
    }
    if (drawing && M.down && dist(M.x, M.y, lx, ly) > 1.5f && segs.size() < 60000) {
      float x = clampf(M.x, CX, CX + CW), y = clampf(M.y, CY, CY + CH);
      segs.push_back({lx, ly, x, y, SZ[size], col, -1}); lx = x; ly = y;
    }
    if (!M.down) drawing = false;
  }
  rectF(0, 0, LW, LH, hexc(0xD8C7A8));
  panel(CX - 6, CY - 6, CW + 12, CH + 12, 12, hexc(0x8D6E4A), 6);
  rectF(CX, CY, CW, CH, hexc(0xFFFDF5));
  clipOn(CX, CY, CW, CH);
  for (auto& s : segs) {
    if (s.stamp < 0) cap(s.ax, s.ay, s.bx, s.by, s.r, hexc(PAL[s.col]));
    else if (s.stamp < 11) picture(s.stamp, s.ax, s.ay, s.r);
    else star(s.ax, s.ay, s.r, hexc(PAL[s.col]));
  }
  if (inCanvas) { if (tool == 0) ring(M.x, M.y, SZ[size], 1.5f, withA(INK, 0.6f)); }
  clipOff();
  // palette
  for (int i = 0; i < 12; i++) {
    float x = 14 + (i % 2) * 50, y = 84 + (i / 2) * 50;
    if (i == col) rbox(x - 4, y - 4, 48, 48, 12, INK);
    rbox(x, y, 40, 40, 10, hexc(PAL[i]));
    if (M.pressed && inRect(M.x, M.y, x, y, 40, 40)) { col = i; sClick(); }
  }
  for (int i = 0; i < 3; i++) {
    float x = 14, y = 400 + i * 48;
    if (size == i) rbox(x - 4, y - 4, 98, 44, 12, INK);
    rbox(x, y, 90, 36, 10, WHITE); disc(x + 45, y + 18, SZ[i], INK);
    if (M.pressed && inRect(M.x, M.y, x, y, 90, 36)) { size = i; sClick(); }
  }
  // stamp picker: click to cycle through stamps; pen button
  if (tool == 0) rbox(10, 548, 98, 52, 12, INK);
  if (button(14, 552, 90, 40, "PEN", hexc(0x6C757D), true, 20)) tool = 0;
  if (tool == 1) rbox(10, 600, 98, 52, 12, INK);
  {
    float x = 14, y = 604;
    rbox(x, y, 90, 40, 10, hexc(0xFFF3D6));
    if (stampK < 11) picture(stampK, x + 45, y + 20, 16); else star(x + 45, y + 20, 16, hexc(PAL[col]));
    if (M.pressed && inRect(M.x, M.y, x, y, 90, 40)) { if (tool == 1) stampK = (stampK + 1) % 12; tool = 1; sClick(); }
  }
  if (button(14, 662, 90, 42, "CLEAR", hexc(0xC0392B), !segs.empty(), 20)) { segs.clear(); sfx(2000, 200, 0.3f, 0.2f, W_NOISE); }
  hud("SKETCH", 0, "Esc: back to the menu", hexc(0x8D6E4A));
}
static void icon(float x, float y, float s) {
  rbox(x - s * 0.7f, y - s * 0.6f, s * 1.4f, s * 1.2f, 6, hexc(0xFFFDF5));
  arc(x - s * 0.1f, y + s * 0.4f, s * 0.6f, -2.6f, -1.0f, s * 0.12f, hexc(0xE5383B));
  star(x + s * 0.35f, y - s * 0.15f, s * 0.25f, hexc(0xFFD166));
  line(x - s * 0.5f, y + s * 0.3f, x + s * 0.1f, y - s * 0.1f, s * 0.08f, hexc(0x118AB2));
}
static int id = REG({"SKETCH", "A doodle pad. Pick a colour and a brush size and draw, or pick the stamp box (click it again to change the stamp) and stamp faces, symbols and stars. Your drawing stays until you clear it.", CAT_OTHER, B_NONE, U_PTS, 0, 0x8D6E4A, start, tick, icon});
}

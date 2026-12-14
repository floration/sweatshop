// LEVELS games: Lights Out, One Stroke, Brick Break, Color Flood. Each level is generated from its number, so
// level 7 is always the same puzzle; clearing one unlocks the next.
#pragma once

// ============================== LIGHTS OUT ==============================
namespace lights {
static int N, moves, par; static bool on[8][8]; static float flipT[8][8];
static void press(int x, int y) {
  int d[5][2] = {{0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (auto& k : d) { int xx = x + k[0], yy = y + k[1]; if (xx >= 0 && yy >= 0 && xx < N && yy < N) { on[yy][xx] = !on[yy][xx]; flipT[yy][xx] = 0; } }
}
static void start(int L) {
  N = L <= 10 ? 5 : L <= 20 ? 6 : 7;
  memset(on, 0, sizeof on); moves = 0;
  Rng r = seeded(L * 101 + 7);
  int k = std::min(2 + (L - 1) % 10 + (L > 10 ? 2 : 0), N * N / 2);
  bool used[8][8] = {};
  par = 0;
  while (par < k) { int x = r.i(N), y = r.i(N); if (used[y][x]) continue; used[y][x] = true; press(x, y); par++; }
  for (auto& row : flipT) for (auto& f : row) f = 1;
}
static void tick(float dt) {
  float cs = 560.0f / N, ox = (LW - cs * N) / 2, oy = 110;
  for (auto& row : flipT) for (auto& f : row) f += dt;
  if (dt > 0 && M.pressed) {
    int x = (int)floorf((M.x - ox) / cs), y = (int)floorf((M.y - oy) / cs);
    if (x >= 0 && y >= 0 && x < N && y < N) {
      press(x, y); moves++; sfx(on[y][x] ? 660 : 440, on[y][x] ? 990 : 330, 0.08f, 0.2f, W_SQUARE);
      bool any = false; for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) any |= on[j][i];
      if (!any) levelClear(moves <= par ? "Perfect - par or better!" : fmt("%d moves (par %d)", moves, par));
    }
  }
  bgPattern(hexc(0x1B2B34), hexc(0x22353F));
  rbox(ox - 16, oy - 16, cs * N + 32, cs * N + 32, 24, hexc(0x0E171C));
  for (int y = 0; y < N; y++)
    for (int x = 0; x < N; x++) {
      float px = ox + x * cs + cs / 2, py = oy + y * cs + cs / 2;
      float k = clampf(flipT[y][x] / 0.15f, 0, 1), sq = 0.7f + 0.3f * backOut(k);
      float w = cs * 0.86f * sq;
      bool hov = inRect(M.x, M.y, ox + x * cs, oy + y * cs, cs, cs);
      if (on[y][x]) { soft(px, py, cs * 0.9f, rgba(1, 0.85f, 0.3f, 0.5f)); rbox(px - w / 2, py - w / 2, w, w, 14, hexc(0xFFD54F)); rbox(px - w / 2 + 6, py - w / 2 + 6, w - 12, w * 0.35f, 10, withA(WHITE, 0.35f)); }
      else rbox(px - w / 2, py - w / 2, w, w, 14, hov ? hexc(0x3A5260) : hexc(0x2A3D48));
    }
  if (button(LW - 190, 640, 170, 56, "RESET", hexc(0x607D8B))) start(g_level);
  hud(fmt("LIGHTS OUT  %d", g_level), 0, fmt("MOVES %d  PAR %d", moves, par), hexc(0x37474F));
  textS(24, 650, "Turn every light off.", 26, withA(WHITE, 0.7f));
}
static void icon(float x, float y, float s) {
  for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) {
    bool o = (i + j * 2) % 3 == 0;
    if (o) soft(x + (i - 1) * s * 0.55f, y + (j - 1) * s * 0.55f, s * 0.4f, rgba(1, 0.8f, 0.3f, 0.4f));
    rbox(x + (i - 1) * s * 0.55f - s * 0.22f, y + (j - 1) * s * 0.55f - s * 0.22f, s * 0.44f, s * 0.44f, 5, o ? hexc(0xFFD54F) : hexc(0x2A3D48));
  }
}
static int id = REG({"LIGHTS OUT", "Clicking a light flips it and its four neighbours. Switch every light off. Try to match the par.", CAT_LEVELS, B_LEVEL, U_PTS, 30, 0x37474F, start, tick, icon});
}

// ============================== ONE STROKE ==============================
namespace stroke {
static int W, H, open; static bool block[10][10]; static int sx, sy;
static std::vector<int> path;  // cell index y*W+x
static bool drag;
static bool onPath(int c) { for (int p : path) if (p == c) return true; return false; }
static void start(int L) {
  W = H = L <= 5 ? 4 : L <= 10 ? 5 : L <= 18 ? 6 : L <= 25 ? 7 : 8;
  if (L > 12 && L % 3 == 0) W++;
  Rng r = seeded(L * 977 + 3);
  std::vector<int> best;
  for (int attempt = 0; attempt < 400; attempt++) {
    std::vector<int> p; bool vis[10][10] = {};
    int x = r.i(W), y = r.i(H); vis[y][x] = true; p.push_back(y * W + x);
    for (;;) {
      int d[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}}, cand[4], cn = 0, bestDeg = 9;
      for (auto& k : d) {
        int nx = x + k[0], ny = y + k[1];
        if (nx < 0 || ny < 0 || nx >= W || ny >= H || vis[ny][nx]) continue;
        int deg = 0;
        for (auto& k2 : d) { int mx = nx + k2[0], my = ny + k2[1]; if (mx >= 0 && my >= 0 && mx < W && my < H && !vis[my][mx]) deg++; }
        if (r.i(4) == 0) deg += r.i(2);  // a little randomness so the shapes vary
        if (deg < bestDeg) { bestDeg = deg; cn = 0; }
        if (deg == bestDeg) cand[cn++] = ny * W + nx;
      }
      if (!cn) break;
      int c = cand[r.i(cn)]; x = c % W; y = c / W; vis[y][x] = true; p.push_back(c);
    }
    if (p.size() > best.size()) best = p;
    if ((int)best.size() >= W * H - std::max(1, (W * H) / 9) && attempt > 20) break;
  }
  memset(block, 1, sizeof block);
  for (int c : best) block[c / W][c % W] = false;
  open = (int)best.size(); sx = best[0] % W; sy = best[0] / W;
  path.clear(); path.push_back(best[0]); drag = false;
}
static void tick(float dt) {
  float cs = fminf(560.0f / H, 760.0f / W), ox = (LW - cs * W) / 2, oy = 100 + (560 - cs * H) / 2;
  int mx = (int)floorf((M.x - ox) / cs), my = (int)floorf((M.y - oy) / cs);
  bool inside = mx >= 0 && my >= 0 && mx < W && my < H;
  int mc = inside ? my * W + mx : -1;
  if (dt > 0) {
    if (M.pressed && inside && onPath(mc)) {
      while (path.back() != mc) path.pop_back();
      drag = true; sTick();
    }
    if (!M.down) drag = false;
    if (drag && inside && mc != path.back()) {
      int lx = path.back() % W, ly = path.back() / W;
      bool adj = abs(lx - mx) + abs(ly - my) == 1;
      if (adj && path.size() >= 2 && path[path.size() - 2] == mc) { path.pop_back(); sfx(500, 400, 0.04f, 0.12f, W_TRI); }
      else if (adj && !block[my][mx] && !onPath(mc)) {
        path.push_back(mc); sfx(400 + path.size() * 25.f, 500 + path.size() * 25.f, 0.05f, 0.15f, W_SQUARE);
        if ((int)path.size() == open) { drag = false; levelClear(); }
      }
    }
  }
  bgPattern(hexc(0xF3E5C8), hexc(0xEAD8B5));
  rbox(ox - 14, oy - 14, cs * W + 28, cs * H + 28, 20, hexc(0x5D4037));
  Col pc = hexc(0xFF7043);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      float px = ox + x * cs, py = oy + y * cs;
      if (block[y][x]) { rbox(px + 3, py + 3, cs - 6, cs - 6, 8, hexc(0x3E2723)); continue; }
      bool v = onPath(y * W + x);
      rbox(px + 3, py + 3, cs - 6, cs - 6, 10, v ? hexc(0xFFCCBC) : hexc(0xFFF8E1));
    }
  for (size_t i = 1; i < path.size(); i++) {
    int a = path[i - 1], b = path[i];
    line(ox + (a % W + 0.5f) * cs, oy + (a / W + 0.5f) * cs, ox + (b % W + 0.5f) * cs, oy + (b / W + 0.5f) * cs, cs * 0.3f, pc);
  }
  disc(ox + (sx + 0.5f) * cs, oy + (sy + 0.5f) * cs, cs * 0.26f, shade(pc, -0.3f));
  int e = path.back();
  float ex = ox + (e % W + 0.5f) * cs, ey = oy + (e / W + 0.5f) * cs;
  disc(ex, ey, cs * 0.22f + sinf(g_time * 6) * 2, WHITE); disc(ex, ey, cs * 0.15f, pc);
  if (button(LW - 190, 650, 170, 52, "RESET", hexc(0x8D6E63))) { path.resize(1); }
  hud(fmt("ONE STROKE  %d", g_level), 0, fmt("%d / %d", (int)path.size(), open), hexc(0x8D4B2F));
  textS(24, 660, "Drag from the dot through every square once.", 16, hexc(0x5D4037));
}
static void icon(float x, float y, float s) {
  for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) rbox(x + (i - 1.5f) * s * 0.5f + 2, y + (j - 1.5f) * s * 0.5f + 2, s * 0.46f, s * 0.46f, 4, hexc(0xFFF8E1));
  float px[6] = {-0.5f, 0, 0.5f, 0.5f, 0, -0.5f}, py[6] = {-0.5f, -0.5f, -0.5f, 0, 0, 0};
  for (int i = 1; i < 6; i++) line(x + (px[i - 1] - 0.25f) * s, y + (py[i - 1] - 0.25f) * s, x + (px[i] - 0.25f) * s, y + (py[i] - 0.25f) * s, s * 0.14f, hexc(0xFF7043));
  disc(x - 0.75f * s, y - 0.75f * s, s * 0.12f, hexc(0xBF360C));
}
static int id = REG({"ONE STROKE", "Draw one line from the dot that passes through every open square exactly once. Drag backwards to undo.", CAT_LEVELS, B_LEVEL, U_PTS, 30, 0x8D4B2F, start, tick, icon});
}

// ============================== BRICK BREAK ==============================
namespace bricks {
static const int BC = 12, BR = 9;
static int hp[BR][BC], lives, left; static float px, bx, by, vx, vy, spd, hitT[BR][BC]; static bool stuck;
static const float BW = 72, BH = 28, OX = (960 - BC * BW) / 2, OY = 110;
static void start(int L) {
  Rng r = seeded(L * 31337 + 11);
  memset(hp, 0, sizeof hp); left = 0;
  int rows = std::min(4 + L / 2, BR);
  float dens = 0.55f + 0.03f * (L % 5);
  int shape = r.i(4);
  for (int y = 0; y < rows; y++)
    for (int x = 0; x < BC / 2; x++) {
      bool fill;
      if (shape == 0) fill = r.f() < dens;
      else if (shape == 1) fill = (x + y) % 2 == 0 || r.f() < 0.3f;
      else if (shape == 2) fill = x >= y / 2 || r.f() < 0.2f;
      else fill = y % 3 != 1 || x % 2 == 0;
      if (!fill) continue;
      int h = 1;
      if (L >= 3 && r.f() < 0.15f + L * 0.02f) h = 2;
      if (L >= 6 && r.f() < 0.1f + L * 0.015f) h = 3;
      if (L >= 8 && y == rows - 1 && r.f() < 0.25f) h = 9;  // unbreakable
      hp[y][x] = hp[y][BC - 1 - x] = h;
    }
  for (int y = 0; y < BR; y++) for (int x = 0; x < BC; x++) if (hp[y][x] && hp[y][x] < 9) left++;
  if (!left) { hp[0][0] = hp[0][BC - 1] = 1; left = 2; }
  memset(hitT, 0, sizeof hitT);
  lives = 3; stuck = true; px = LW / 2; spd = 440 + L * 12;
}
static void tick(float dt) {
  if (dt > 0) {
    for (auto& row : hitT) for (auto& t : row) t = fmaxf(0, t - dt);
    px += (clampf(M.x, 70, LW - 70) - px) * fminf(1, dt * 25);
    if (stuck) { bx = px; by = 640; if (M.pressed) { stuck = false; float a = -PI / 2 + frange(-0.3f, 0.3f); vx = cosf(a) * spd; vy = sinf(a) * spd; sfx(400, 800, 0.08f, 0.2f, W_SQUARE); } }
    else {
      int steps = 6;
      for (int s = 0; s < steps; s++) {
        float h = dt / steps;
        bx += vx * h; by += vy * h;
        if (bx < 10) { bx = 10; vx = fabsf(vx); sTick(); } if (bx > LW - 10) { bx = LW - 10; vx = -fabsf(vx); sTick(); }
        if (by < 74) { by = 74; vy = fabsf(vy); sTick(); }
        if (vy > 0 && by > 646 && by < 670 && fabsf(bx - px) < 72) {
          float off = (bx - px) / 72, a = -PI / 2 + off * 1.1f;
          vx = cosf(a) * spd; vy = sinf(a) * spd; by = 646; sfx(300, 600, 0.06f, 0.2f, W_SQUARE);
        }
        int cx = (int)floorf((bx - OX) / BW), cy = (int)floorf((by - OY) / BH);
        for (int yy = cy - 1; yy <= cy + 1; yy++)
          for (int xx = cx - 1; xx <= cx + 1; xx++) {
            if (yy < 0 || xx < 0 || yy >= BR || xx >= BC || !hp[yy][xx]) continue;
            float rx = OX + xx * BW, ry = OY + yy * BH;
            float nx = clampf(bx, rx, rx + BW), ny = clampf(by, ry, ry + BH);
            float dx = bx - nx, dy = by - ny;
            if (dx * dx + dy * dy > 81) continue;
            float pxl = fminf(bx - rx, rx + BW - bx), pyl = fminf(by - ry, ry + BH - by);
            if (fabsf(dx) > fabsf(dy) || (dx == 0 && dy == 0 && pxl < pyl)) { vx = dx > 0 ? fabsf(vx) : -fabsf(vx); bx = dx > 0 ? rx + BW + 9 : rx - 9; }
            else { vy = dy > 0 ? fabsf(vy) : -fabsf(vy); by = dy > 0 ? ry + BH + 9 : ry - 9; }
            hitT[yy][xx] = 0.15f;
            if (hp[yy][xx] < 9) {
              hp[yy][xx]--;
              if (!hp[yy][xx]) { left--; burst(rx + BW / 2, ry + BH / 2, hexc(0xFFFFFF), 10, 250, 4); sfx(700 + yy * 60.f, 1000 + yy * 60.f, 0.06f, 0.2f, W_SQUARE); }
              else sfx(500, 500, 0.05f, 0.15f, W_TRI);
            } else sfx(200, 200, 0.05f, 0.2f, W_SQUARE);
            if (left <= 0) { levelClear(); return; }
            goto nextStep;
          }
      nextStep:;
      }
      if (by > LH + 20) { lives--; sBad(); stuck = true; if (lives <= 0) levelFail("Out of balls"); }
    }
  }
  gradRect(0, 0, LW, LH, hexc(0x14213D), hexc(0x0B0F1F));
  static const unsigned rowC[BR] = {0xEF476F, 0xF78C6B, 0xFFD166, 0x83D483, 0x06D6A0, 0x0CB0A9, 0x118AB2, 0x6A4C93, 0xB565A7};
  for (int y = 0; y < BR; y++)
    for (int x = 0; x < BC; x++) {
      if (!hp[y][x]) continue;
      Col c = hp[y][x] == 9 ? hexc(0x8D99AE) : hexc(rowC[y]);
      if (hp[y][x] == 2) c = shade(c, -0.25f); if (hp[y][x] == 3) c = shade(c, -0.45f);
      if (hitT[y][x] > 0) c = WHITE;
      float rx = OX + x * BW, ry = OY + y * BH;
      rbox(rx + 2, ry + 2, BW - 4, BH - 4, 6, c);
      rbox(rx + 5, ry + 4, BW - 10, 7, 3, withA(WHITE, 0.3f));
      if (hp[y][x] == 9) { disc(rx + 10, ry + BH / 2, 3, shade(c, -0.4f)); disc(rx + BW - 10, ry + BH / 2, 3, shade(c, -0.4f)); }
    }
  rbox(px - 70, 650, 140, 18, 9, hexc(0xE0E1DD)); rbox(px - 66, 652, 132, 6, 3, WHITE);
  soft(bx, by, 30, rgba(0.6f, 0.9f, 1, 0.5f)); disc(bx, by, 9, WHITE);
  if (stuck) textS(LW / 2, 520, "CLICK TO LAUNCH", 30, withA(WHITE, 0.5f + 0.5f * sinf(g_time * 5)), 1);
  hud(fmt("BRICK BREAK  %d", g_level), 0, fmt("BRICKS %d", left), hexc(0x1D3557));
  for (int i = 0; i < lives; i++) disc(LW - 40 - i * 26, 690, 9, hexc(0xA8DADC));
}
static void icon(float x, float y, float s) {
  static const unsigned c[3] = {0xEF476F, 0xFFD166, 0x06D6A0};
  for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) if ((i + j) % 4 != 3) rbox(x + (i - 1.5f) * s * 0.56f, y - s * 0.8f + j * s * 0.3f, s * 0.52f, s * 0.24f, 3, hexc(c[j]));
  disc(x + s * 0.2f, y + s * 0.3f, s * 0.12f, WHITE);
  rbox(x - s * 0.45f, y + s * 0.65f, s * 0.9f, s * 0.15f, 4, hexc(0xE0E1DD));
}
static int id = REG({"BRICK BREAK", "Move the paddle with the mouse and click to launch. Break every coloured brick; darker ones take more hits and grey ones never break. Three balls per level.", CAT_LEVELS, B_LEVEL, U_PTS, 20, 0x1D3557, start, tick, icon});
}

// ============================== COLOR FLOOD ==============================
namespace flood {
static int N, NC, limit, moves; static int g[14][14]; static float chT[14][14];
static const unsigned FC[6] = {0xEF476F, 0xFFD166, 0x06D6A0, 0x118AB2, 0x9B5DE5, 0xF78C6B};
static int region(int (*grid)[14], bool (*in)[14]) {
  memset(in, 0, sizeof(bool) * 14 * 14);
  int c = grid[0][0], n = 0; int st[196][2], sp = 0; st[sp][0] = 0; st[sp][1] = 0; sp++; in[0][0] = true;
  while (sp) { sp--; int x = st[sp][0], y = st[sp][1]; n++;
    int d[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (auto& k : d) { int nx = x + k[0], ny = y + k[1]; if (nx >= 0 && ny >= 0 && nx < N && ny < N && !in[ny][nx] && grid[ny][nx] == c) { in[ny][nx] = true; st[sp][0] = nx; st[sp][1] = ny; sp++; } } }
  return n;
}
static void apply(int (*grid)[14], int c) {
  bool in[14][14]; region(grid, in);
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) if (in[y][x]) grid[y][x] = c;
}
static void start(int L) {
  N = L <= 5 ? 8 : L <= 12 ? 10 : L <= 20 ? 12 : 14;
  NC = L <= 3 ? 4 : L <= 14 ? 5 : 6;
  Rng r = seeded(L * 4242 + 5);
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) g[y][x] = r.i(NC);
  // greedy solve to set the move limit
  int t[14][14]; memcpy(t, g, sizeof t);
  int gm = 0; bool in[14][14];
  while (region(t, in) < N * N && gm < 60) {
    int bestC = 0, bestN = -1;
    for (int c = 0; c < NC; c++) { if (c == t[0][0]) continue; int u[14][14]; memcpy(u, t, sizeof u); apply(u, c); int n = region(u, in); if (n > bestN) { bestN = n; bestC = c; } }
    apply(t, bestC); gm++;
  }
  limit = gm + (L <= 5 ? 3 : L <= 15 ? 2 : 1);
  moves = 0;
  for (auto& row : chT) for (auto& v : row) v = 9;
}
static void choose(int c) {
  if (c == g[0][0]) return;
  bool in[14][14]; region(g, in);
  apply(g, c); moves++;
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) if (in[y][x]) chT[y][x] = -(x + y) * 0.018f;
  sfx(300 + c * 80.f, 500 + c * 80.f, 0.1f, 0.2f, W_TRI);
  bool in2[14][14];
  if (region(g, in2) == N * N) levelClear(fmt("%d moves (limit %d)", moves, limit));
  else if (moves >= limit) levelFail("Out of moves");
}
static void tick(float dt) {
  for (auto& row : chT) for (auto& v : row) v += dt;
  float cs = 520.0f / N, ox = (LW - cs * N) / 2, oy = 92;
  if (dt > 0 && M.pressed) {
    int x = (int)floorf((M.x - ox) / cs), y = (int)floorf((M.y - oy) / cs);
    if (x >= 0 && y >= 0 && x < N && y < N) choose(g[y][x]);
  }
  bgPattern(hexc(0x2B2D42), hexc(0x32344D));
  rbox(ox - 12, oy - 12, cs * N + 24, cs * N + 24, 16, hexc(0x14151F));
  for (int y = 0; y < N; y++)
    for (int x = 0; x < N; x++) {
      float k = clampf(chT[y][x] / 0.2f, 0, 1), sq = chT[y][x] < 9 ? 0.75f + 0.25f * backOut(k) : 1;
      float px = ox + x * cs + cs / 2, py = oy + y * cs + cs / 2, w = cs * sq;
      rbox(px - w / 2, py - w / 2, w, w, 3, hexc(FC[g[y][x]]));
    }
  ring(ox, oy, 10, 4, WHITE);
  float bw = 96, gap = 14, tx = (LW - (NC * bw + (NC - 1) * gap)) / 2;
  for (int c = 0; c < NC; c++) {
    if (button(tx + c * (bw + gap), 636, bw, 60, "", hexc(FC[c]), c != g[0][0]) && dt > 0) choose(c);
  }
  hud(fmt("COLOR FLOOD  %d", g_level), 0, fmt("MOVES %d / %d", moves, limit), hexc(0x4A4E69));
}
static void icon(float x, float y, float s) {
  for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) {
    int c = (i + j < 3) ? 2 : (i * 7 + j * 3) % 5;
    rbox(x + (i - 2) * s * 0.4f, y + (j - 2) * s * 0.4f, s * 0.38f, s * 0.38f, 2, hexc(FC[c]));
  }
}
static int id = REG({"COLOR FLOOD", "Your blob starts in the top-left corner. Pick a colour (click a button or a square) and the blob swallows every touching square of that colour. Fill the whole board within the move limit.", CAT_LEVELS, B_LEVEL, U_PTS, 30, 0x4A4E69, start, tick, icon});
}

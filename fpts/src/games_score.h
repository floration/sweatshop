// SCORE games: Bomb Sort, Wanted!, Bonk!, Star Catch.
#pragma once

// a little walking bomb with feet and eyes; col 0 red, 1 black, 2 blue
static const unsigned BOMB_COL[3] = {0xE5383B, 0x2B2B36, 0x2F7FE0};
static void drawBomb(float x, float y, float r, int col, float fuse, bool flash, float walk) {
  Col body = hexc(BOMB_COL[col]), dk = shade(body, -0.45f);
  float st = sinf(walk) * r * 0.18f;
  ellipse(x - r * 0.4f + st, y + r * 0.92f, r * 0.3f, r * 0.17f, hexc(0xF2A541));
  ellipse(x + r * 0.4f - st, y + r * 0.92f, r * 0.3f, r * 0.17f, hexc(0xF2A541));
  disc(x, y, r * 1.04f, INK);
  disc(x, y, r * 0.98f, flash ? WHITE : body);
  disc(x - r * 0.35f, y - r * 0.38f, r * 0.24f, withA(WHITE, flash ? 0 : 0.35f));
  rbox(x - r * 0.28f, y - r * 1.22f, r * 0.56f, r * 0.34f, r * 0.08f, hexc(0x8A8F99));
  float fl = r * 0.55f * clampf(fuse, 0, 1);
  if (fl > 1) arc(x + r * 0.32f, y - r * 1.2f, r * 0.32f, PI, PI + 1.6f * clampf(fuse, 0, 1), r * 0.1f, hexc(0xD8C9A3));
  float a = PI + 1.6f * clampf(fuse, 0, 1);
  float sx = x + r * 0.32f + cosf(a) * r * 0.32f, sy = y - r * 1.2f + sinf(a) * r * 0.32f;
  soft(sx, sy, r * 0.5f, rgba(1, 0.7f, 0.2f, 0.9f));
  star(sx, sy, r * (0.18f + 0.08f * sinf(g_time * 40)), hexc(0xFFE066), g_time * 9);
  Col ew = col == 1 ? WHITE : hexc(0xFFF6E0);
  ellipse(x - r * 0.28f, y - r * 0.02f, r * 0.13f, r * 0.24f, ew);
  ellipse(x + r * 0.28f, y - r * 0.02f, r * 0.13f, r * 0.24f, ew);
  disc(x - r * 0.26f, y + r * 0.04f, r * 0.08f, INK); disc(x + r * 0.3f, y + r * 0.04f, r * 0.08f, INK);
  (void)dk;
}

// ============================== BOMB SORT ==============================
namespace bombsort {
struct Bomb { float x, y, vx, vy, fuse, maxFuse, wt, walk, pt; int col, st; };  // st 0 enter, 1 free, 2 held, 3 penL, 4 penR
static std::vector<Bomb> B;
static int score, held; static float spawnT, boomT, boomX, boomY, elapsed; static bool dead;
static const float PL = 250, PR = 710, ZX0 = 300, ZX1 = 660, ZY0 = 140, ZY1 = 680;
static void start(int) { B.clear(); score = 0; held = -1; spawnT = 0.6f; dead = false; boomT = 0; elapsed = 0; }
static void spawn() {
  Bomb b = {};
  bool top = irand(2);
  b.x = 480 + frange(-60, 60); b.y = top ? 70 : 760; b.vx = 0; b.vy = top ? 1 : -1;
  b.col = irand(2); b.st = 0;
  b.maxFuse = b.fuse = fmaxf(6.0f, 10.5f - score * 0.05f) + frand() * 2;
  b.walk = frand() * 6;
  B.push_back(b);
}
static void explode(Bomb& b) { dead = true; boomT = 0; boomX = b.x; boomY = b.y; sBoom(); burst(b.x, b.y, hexc(0xFFB020), 60, 600, 9); burst(b.x, b.y, hexc(0x444444), 30, 400, 12); }
static void tick(float dt) {
  elapsed += dt;
  float spd = fminf(115, 45 + score * 1.3f);
  if (!dead && dt > 0) {
    spawnT -= dt;
    if (spawnT <= 0) { spawn(); spawnT = fmaxf(0.55f, 2.1f - score * 0.035f) * frange(0.8f, 1.2f); }
    if (M.pressed && held < 0) {
      float bd = 46; int bi = -1;
      for (int i = 0; i < (int)B.size(); i++) if (B[i].st <= 1) { float d = dist(M.x, M.y, B[i].x, B[i].y); if (d < bd) { bd = d; bi = i; } }
      if (bi >= 0) { held = bi; B[bi].st = 2; sfx(600, 900, 0.05f, 0.15f, W_SQUARE); }
    }
    for (int i = 0; i < (int)B.size() && !dead; i++) {
      Bomb& b = B[i];
      if (b.st <= 2) {
        float before = b.fuse;
        b.fuse -= dt;
        if (b.fuse < 3 && floorf(before * 3) != floorf(b.fuse * 3)) sTick();
        if (b.fuse <= 0) { explode(b); break; }
      }
      if (b.st == 0) {
        b.y += b.vy * spd * 1.2f * dt; b.walk += dt * 10;
        if (b.y > ZY0 + 20 && b.y < ZY1 - 20) { b.st = 1; b.wt = 0; }
      } else if (b.st == 1 || b.st >= 3) {
        b.wt -= dt;
        if (b.wt <= 0) { float a = frand() * 2 * PI; b.vx = cosf(a); b.vy = sinf(a); b.wt = frange(0.6f, 2.0f); }
        float s = b.st == 1 ? spd : 30;
        b.x += b.vx * s * dt; b.y += b.vy * s * dt; b.walk += dt * (b.st == 1 ? 10 : 5);
        float x0 = ZX0, x1 = ZX1, y0 = ZY0, y1 = ZY1;
        if (b.st == 3) { x0 = 50; x1 = PL - 30; } else if (b.st == 4) { x0 = PR + 30; x1 = LW - 50; }
        if (b.st >= 3) { y0 = 170; y1 = 660; }
        if (b.x < x0) { b.x = x0; b.vx = fabsf(b.vx); } if (b.x > x1) { b.x = x1; b.vx = -fabsf(b.vx); }
        if (b.y < y0) { b.y = y0; b.vy = fabsf(b.vy); } if (b.y > y1) { b.y = y1; b.vy = -fabsf(b.vy); }
        if (b.st >= 3) b.pt += dt;
      } else if (b.st == 2) {
        b.x = M.x; b.y = M.y; b.walk += dt * 25;
        if (!M.down) {
          held = -1;
          if (b.x < PL || b.x > PR) {
            int side = b.x < PL ? 0 : 1;
            if (b.col != side) { b.x = clampf(b.x, 50, LW - 50); explode(b); break; }
            b.st = side ? 4 : 3; b.pt = 0; score++;
            b.x = side ? fmaxf(b.x, PR + 30) : fminf(b.x, PL - 30); b.y = clampf(b.y, 170, 660);
            sGood(); burst(b.x, b.y, side ? hexc(0xBBBBCC) : hexc(0xFF8080), 14, 220, 5, 1);
            popText(b.x, b.y - 30, "+1", WHITE);
          } else { b.st = 1; b.x = clampf(b.x, ZX0, ZX1); b.y = clampf(b.y, ZY0, ZY1); b.wt = 0; }
        }
      }
    }
    // free bombs push each other apart
    for (size_t i = 0; i < B.size(); i++)
      for (size_t j = i + 1; j < B.size(); j++) {
        if (B[i].st == 2 || B[j].st == 2 || (B[i].st >= 3) != (B[j].st >= 3)) continue;
        float dx = B[j].x - B[i].x, dy = B[j].y - B[i].y, d = sqrtf(dx * dx + dy * dy);
        if (d < 44 && d > 0.01f) { float p = (44 - d) * 0.5f / d; B[i].x -= dx * p; B[i].y -= dy * p; B[j].x += dx * p; B[j].y += dy * p; }
      }
    // penned bombs eventually get carted away
    for (size_t i = 0; i < B.size(); i++)
      if (B[i].st >= 3 && B[i].pt > 7) { burst(B[i].x, B[i].y, WHITE, 8, 150, 4); B.erase(B.begin() + i); if (held > (int)i) held--; i--; }
  }
  if (dead && dt > 0) { boomT += dt; if (boomT > 1.4f && g_state == ST_PLAY) gameOver((float)score, "KA-BOOM!"); }

  // draw
  rectF(0, 0, LW, LH, hexc(0x8FD16A));
  for (int i = 0; i < 12; i++) for (int j = 0; j < 9; j++) if ((i + j) & 1) rectF(i * 80, j * 80, 80, 80, hexc(0x86C962));
  rbox(24, 130, PL - 24, 560, 26, hexc(0x9B2226)); rbox(30, 136, PL - 36, 548, 22, hexc(0xF28482));
  rbox(PR, 130, LW - PR - 24, 560, 26, hexc(0x15151C)); rbox(PR + 6, 136, LW - PR - 36, 548, 22, hexc(0x5C5C6E));
  for (int i = 0; i < 8; i++) { rbox(PL - 10, 140 + i * 70, 20, 40, 6, hexc(0xA0522D)); rbox(PR - 10, 140 + i * 70, 20, 40, 6, hexc(0xA0522D)); }
  textS(137, 640, "RED", 34, withA(WHITE, 0.8f), 1); textS(823, 640, "BLACK", 34, withA(WHITE, 0.8f), 1);
  rbox(ZX0 - 30, 64, ZX1 - ZX0 + 60, 12, 6, withA(BLACK, 0.12f));
  // draw by y, held one last
  std::vector<int> order; for (int i = 0; i < (int)B.size(); i++) if (i != held) order.push_back(i);
  std::sort(order.begin(), order.end(), [](int a, int b) { return B[a].y < B[b].y; });
  if (held >= 0 && held < (int)B.size()) order.push_back(held);
  for (int i : order) {
    Bomb& b = B[i];
    float a = b.st >= 3 ? clampf((7 - b.pt) / 0.5f, 0, 1) : 1;
    if (b.st == 2) ellipse(b.x, b.y + 50, 30, 10, withA(BLACK, 0.2f)); else ellipse(b.x, b.y + 28, 26, 8, withA(BLACK, 0.2f * a));
    if (a < 1) { float k = a; drawBomb(b.x, b.y - (1 - k) * 20, 28 * (0.5f + 0.5f * k), b.col, 0, false, b.walk); continue; }
    bool fl = b.st <= 2 && b.fuse < 3 && fmodf(b.fuse, 0.33f) < 0.12f;
    drawBomb(b.x, b.y - (b.st == 2 ? 14 : 0), 28, b.col, b.st >= 3 ? 0 : b.fuse / b.maxFuse, fl, b.walk);
  }
  if (dead) {
    float k = boomT / 1.4f;
    soft(boomX, boomY, 80 + 500 * ease(k * 2), rgba(1, 0.75f, 0.3f, 1 - k));
    rectF(0, 0, LW, LH, rgba(1, 1, 1, fmaxf(0, 0.8f - k * 3)));
  }
  hud("BOMB SORT", 0, fmt("SORTED %d", score), hexc(0xE5383B));
}
static void icon(float x, float y, float s) { drawBomb(x - s * 0.35f, y + s * 0.1f, s * 0.38f, 0, 0.7f, false, 0); drawBomb(x + s * 0.38f, y + s * 0.15f, s * 0.38f, 1, 0.4f, false, 1); }
static int id = REG({"BOMB SORT", "Bombs wander out of the middle. Drag every red bomb into the red pen and every black bomb into the black pen before its fuse runs out. One wrong pen and it's over.", CAT_SCORE, B_HIGH, U_PTS, 0, 0xE5383B, start, tick, icon});
}

// ============================== WANTED! ==============================
namespace wanted {
struct F { float x, y, vx, vy, a, r; int id; };
static std::vector<F> fs;
static int level, target, pattern, tIdx; static float timeLeft, foundT, s, introT, penT; static bool found;
static const float AX = 10, AY = 104, AW = 940, AH = 608;
static void setup() {
  fs.clear(); found = false; foundT = 0; introT = 0;
  target = irand(4);
  int n = level <= 1 ? 4 : level == 2 ? 9 : level == 3 ? 16 : (int)fminf(14 + level * 3, 90);
  pattern = level <= 3 ? 0 : irand(6);
  s = clampf(sqrtf(AW * AH / n) * 0.36f, 22, 70);
  int others[3], k = 0; for (int i = 0; i < 4; i++) if (i != target) others[k++] = i;
  // narrow the decoys on some levels so it isn't just a colour hunt
  int nOther = level > 6 && irand(3) == 0 ? 1 + irand(2) : 3;
  float sp = 50 + fminf(level, 40) * 3;
  if (pattern == 0 || pattern == 1) {
    int cols = (int)ceilf(sqrtf(n * AW / AH)), rows = (int)ceilf((float)n / cols);
    float cw = AW / cols, ch = AH / rows;
    s = fminf(cw, ch) * 0.36f;
    for (int r = 0; r < rows; r++)
      for (int c = 0; c < cols; c++) {
        F f = {AX + cw * (c + 0.5f), AY + ch * (r + 0.5f), pattern == 1 ? ((r & 1) ? sp : -sp) : 0, 0, 0, 0, 0};
        if (pattern == 1) f.x += (r & 1) ? cw * 0.5f : 0;
        fs.push_back(f);
      }
  } else if (pattern == 3) {
    float cx = AX + AW / 2, cy = AY + AH / 2;
    fs.push_back({cx, cy, 0, 0, 0, 0, 0});
    for (int ringI = 1; (int)fs.size() < n && ringI < 12; ringI++) {
      float rr = ringI * s * 2.3f; if (rr > AH * 0.75f) break;
      int cnt = (int)(2 * PI * rr / (s * 2.2f));
      float spd = ((ringI & 1) ? 1 : -1) * sp / rr;
      for (int i = 0; i < cnt; i++) fs.push_back({cx, cy, spd, 0, 2 * PI * i / cnt, rr, 0});
    }
  } else {
    for (int i = 0; i < n; i++) {
      float a = frand() * 2 * PI;
      F f = {AX + s + frand() * (AW - 2 * s), AY + s + frand() * (AH - 2 * s), 0, 0, 0, 0, 0};
      if (pattern == 2) { f.vx = cosf(a) * sp; f.vy = sinf(a) * sp; }
      if (pattern == 4) { f.vy = sp * frange(0.6f, 1.4f); }
      fs.push_back(f);
    }
  }
  for (auto& f : fs) f.id = others[irand(nOther)];
  tIdx = irand((int)fs.size());
  fs[tIdx].id = target;
  sfx(523, 523, 0.08f, 0.15f, W_SQUARE); sfx(784, 784, 0.15f, 0.12f, W_SQUARE);
}
static void start(int) { level = 1; timeLeft = 10; penT = 0; setup(); }
static void pos(const F& f, float& x, float& y) {
  if (pattern == 3 && f.r > 0) { x = f.x + cosf(f.a) * f.r; y = f.y + sinf(f.a) * f.r; } else { x = f.x; y = f.y; }
}
static void tick(float dt) {
  introT += dt; penT -= dt;
  if (!found && dt > 0) {
    timeLeft -= dt;
    if (timeLeft <= 0) { timeLeft = 0; gameOver((float)(level - 1), fmt("You found %d", level - 1)); }
    for (auto& f : fs) {
      if (pattern == 3) f.a += f.vx * dt;
      else {
        f.x += f.vx * dt; f.y += f.vy * dt;
        if (pattern == 1) { float span = AW + 2 * s; if (f.x < AX - s) f.x += span; if (f.x > AX + AW + s) f.x -= span; }
        if (pattern == 2) { if (f.x < AX + s * 0.8f || f.x > AX + AW - s * 0.8f) f.vx = -f.vx; if (f.y < AY + s || f.y > AY + AH - s) f.vy = -f.vy;
                            f.x = clampf(f.x, AX + s * 0.8f, AX + AW - s * 0.8f); f.y = clampf(f.y, AY + s, AY + AH - s); }
        if (pattern == 4) { if (f.y > AY + AH + s * 1.2f) f.y -= AH + s * 2.4f; }
      }
    }
    if (M.pressed && inRect(M.x, M.y, AX, AY, AW, AH)) {
      int hit = -1;
      for (int i = (int)fs.size() - 1; i >= 0; i--) { float x, y; pos(fs[i], x, y); if (dist(M.x, M.y, x, y) < s * 0.85f) { hit = i; break; } }
      if (hit == tIdx) {
        found = true; foundT = 0; timeLeft = fminf(timeLeft + 5, 99);
        float x, y; pos(fs[hit], x, y);
        jClear(); burst(x, y, hexc(0xFFD43B), 30, 400, 6, 1); popText(x, y - s, "+5", hexc(0xFFE066));
      } else if (hit >= 0) {
        timeLeft -= 10; penT = 0.4f; sBad();
        float x, y; pos(fs[hit], x, y); popText(x, y - s, "-10", hexc(0xFF5050));
      }
    }
  }
  if (found && dt > 0) { foundT += dt; if (foundT > 1.4f) { level++; setup(); } }

  rectF(0, 0, LW, LH, hexc(0x1E2440));
  rbox(AX, AY, AW, AH, 16, hexc(0x2B3560));
  clipOn(AX, AY, AW, AH);
  float pop = backOut(introT / 0.35f);
  for (int i = 0; i < (int)fs.size(); i++) {
    float x, y; pos(fs[i], x, y);
    bool isT = i == tIdx;
    if (found && !isT) { drawFace(fs[i].id, x, y, s * pop, 0); continue; }
    drawFace(fs[i].id, x, y, s * pop, sinf(g_time * 2 + i) * 0.8f);
    if (pattern == 1 && fs[i].vx) {  // wrap copies
      float span = AW + 2 * s;
      if (x < AX + s) drawFace(fs[i].id, x + span, y, s, 0); else if (x > AX + AW - s) drawFace(fs[i].id, x - span, y, s, 0);
    }
  }
  if (found) {
    rectF(AX, AY, AW, AH, withA(BLACK, 0.55f * ease(foundT * 4)));
    float x, y; pos(fs[tIdx], x, y);
    float k = 1 + 0.6f * backOut(foundT * 3);
    drawFace(target, x, y, s * k, 0);
    ring(x, y, s * k * 1.25f + 6, 6, hexc(0xFFD43B), 8);
  }
  clipOff();
  if (penT > 0) rectF(0, 0, LW, LH, rgba(1, 0, 0, penT * 0.5f));
  // header + wanted poster
  rectF(0, 0, LW, 98, hexc(E_DARK));
  rectF(0, 94, LW, 4, hexc(E_SLATE));
  textS(24, 14, "LEVEL", 16, hexc(E_LGREY));
  textS(24, 36, fmt("%d", level), 48, WHITE);
  textS(LW - 24, 14, "TIME", 16, hexc(E_LGREY), 2);
  textS(LW - 24, 36, fmt("%d", (int)ceilf(timeLeft)), 48, timeLeft < 5 && fmodf(g_time, 0.4f) < 0.2f ? hexc(E_RED) : WHITE, 2);
  rbox(LW / 2 - 150, 2, 300, 92, 6, hexc(E_DBROWN));
  rbox(LW / 2 - 146, 6, 292, 84, 4, hexc(E_SAND));
  text(LW / 2 - 62, 12, "WANTED", 32, hexc(E_DBROWN), 1);
  text(LW / 2 - 62, 52, FACE_NAME[target], 32, hexc(E_CRIMSON), 1);
  rbox(LW / 2 + 52, 10, 80, 76, 4, hexc(E_TAN));
  clipOn(LW / 2 + 52, 10, 80, 76);
  drawFace(target, LW / 2 + 92, 52, 28, 0);
  clipOff();
}
static void icon(float x, float y, float s) {
  rbox(x - s * 0.7f, y - s * 0.8f, s * 1.4f, s * 1.6f, 8, hexc(0xE9D3A2));
  text(x, y - s * 0.75f, "WANTED", s * 0.28f, hexc(0x6B3E12), 1, 0.12f);
  drawFace(0, x, y + s * 0.2f, s * 0.42f);
}
static int id = REG({"WANTED!", "Find the face on the WANTED poster in the crowd and click it. Each find is +5 seconds, each wrong click is -10. The crowd gets bigger, faster and weirder every level.", CAT_SCORE, B_HIGH, U_PTS, 0, 0xC0392B, start, tick, icon});
}

// ============================== BONK! (whack) ==============================
namespace bonk {
struct Hole { int st, kind, face; float t, up; };  // st 0 empty 1 rising/up 2 hit 3 sinking
static Hole H[9];
static int score; static float timeLeft, spawnT, flashT, hammerT;
static void start(int) { memset(H, 0, sizeof H); score = 0; timeLeft = 40; spawnT = 0.5f; flashT = 0; hammerT = 0; }
static void hpos(int i, float& x, float& y) { x = 220 + (i % 3) * 260; y = 260 + (i / 3) * 175; }
static void tick(float dt) {
  if (dt > 0) {
    timeLeft -= dt; flashT -= dt; hammerT -= dt;
    if (timeLeft <= 0) { gameOver((float)score); }
    float el = 40 - timeLeft;
    spawnT -= dt;
    if (spawnT <= 0) {
      int tries = 10;
      while (tries--) {
        int i = irand(9);
        if (H[i].st) continue;
        int r = irand(100);
        H[i] = {1, r < 12 ? 1 : r < 30 ? 2 : 0, irand(4), 0, 0};
        break;
      }
      spawnT = fmaxf(0.32f, 0.9f - el * 0.016f) * frange(0.7f, 1.3f);
    }
    float stay = fmaxf(0.55f, 1.3f - el * 0.018f);
    for (int i = 0; i < 9; i++) {
      Hole& h = H[i];
      if (!h.st) continue;
      h.t += dt;
      if (h.st == 1) { h.up = fminf(1, h.t / 0.12f); if (h.t > stay) { h.st = 3; h.t = 0; } }
      else if (h.st == 2) { if (h.t > 0.35f) { h.st = 3; h.t = 0; } }
      else { h.up = fmaxf(0, 1 - h.t / 0.12f); if (h.up <= 0) h.st = 0; }
    }
    if (M.pressed) {
      hammerT = 0.12f;
      for (int i = 0; i < 9; i++) {
        float x, y; hpos(i, x, y);
        Hole& h = H[i];
        if (h.st == 1 && h.up > 0.4f && inRect(M.x, M.y, x - 70, y - 120, 140, 140)) {
          h.st = 2; h.t = 0;
          if (h.kind == 2) { score = std::max(0, score - 3); flashT = 0.3f; sBoom(); burst(x, y - 50, hexc(0xFFB020), 30, 400, 7); popText(x, y - 110, "-3", hexc(0xFF5050)); }
          else { int p = h.kind == 1 ? 3 : 1; score += p; sfx(300, 120, 0.1f, 0.4f, W_SQUARE); sfx(2000, 800, 0.05f, 0.2f, W_NOISE);
                 burst(x, y - 50, h.kind ? hexc(0xFFD43B) : WHITE, 12, 300, 5, 1); popText(x, y - 110, fmt("+%d", p), h.kind ? hexc(0xFFE066) : WHITE); }
          break;
        }
      }
    }
  }
  gradRect(0, 0, LW, LH, hexc(0x7EC8F2), hexc(0xC8ECFF));
  rectF(0, 170, LW, LH - 170, hexc(0x6BBE45));
  for (int i = 0; i < 24; i++) disc(i * 44, 170, 30, hexc(0x6BBE45));
  for (int i = 0; i < 9; i++) {
    float x, y; hpos(i, x, y);
    ellipse(x, y, 82, 30, hexc(0x3F7A2A));
    ellipse(x, y + 2, 70, 22, hexc(0x2A1A10));
    Hole& h = H[i];
    if (h.st) {
      clipOn(x - 100, y - 200, 200, 212);
      float yy = y + 40 - 100 * ease(h.up);
      if (h.st == 2) yy += 10;
      if (h.kind == 2) drawBomb(x, yy, 40, 1, 0.8f, false, 0);
      else {
        if (h.kind == 1) soft(x, yy, 80, rgba(1, 0.85f, 0.3f, 0.8f));
        drawFace(h.face, x, yy, 44, 0);
        if (h.kind == 1) star(x + 36, yy - 40, 14, hexc(0xFFD43B), g_time * 3);
        if (h.st == 2) { line(x - 22, yy - 12, x - 8, yy - 2, 5, INK); line(x - 22, yy - 2, x - 8, yy - 12, 5, INK);
                         line(x + 8, yy - 12, x + 22, yy - 2, 5, INK); line(x + 8, yy - 2, x + 22, yy - 12, 5, INK);
                         for (int k = 0; k < 3; k++) star(x + cosf(g_time * 6 + k * 2.1f) * 40, yy - 50 + sinf(g_time * 6 + k * 2.1f) * 8, 8, hexc(0xFFE066)); }
      }
      clipOff();
    }
    // front lip of the hole
    cap(x - 70, y + 16, x + 70, y + 16, 9, hexc(0x4F8E33));
  }
  // hammer cursor
  float hx = M.x, hy = M.y, ang = hammerT > 0 ? 0.9f : -0.3f;
  float ex = hx + cosf(ang + 0.8f) * 80, ey = hy + sinf(ang + 0.8f) * 80;
  line(hx, hy, ex, ey, 12, hexc(0x9C6B3C));
  float px = -sinf(ang + 0.8f), py = cosf(ang + 0.8f);
  cap(hx - px * 30, hy - py * 30, hx + px * 30, hy + py * 30, 20, hexc(0xD94F4F));
  if (flashT > 0) rectF(0, 0, LW, LH, rgba(1, 0.4f, 0.1f, flashT));
  hud("BONK!", fmt("%d", (int)ceilf(fmaxf(0, timeLeft))), fmt("SCORE %d", score), hexc(0x5A9E3A));
}
static void icon(float x, float y, float s) {
  ellipse(x, y + s * 0.5f, s * 0.8f, s * 0.25f, hexc(0x2A1A10));
  clipOn(x - s, y - s, 2 * s, s * 1.5f); drawFace(3, x, y + s * 0.05f, s * 0.42f); clipOff();
  line(x + s * 0.2f, y - s * 0.1f, x + s * 0.8f, y - s * 0.6f, s * 0.1f, hexc(0x9C6B3C));
  cap(x + s * 0.5f, y - s * 0.95f, x + s * 1.0f, y - s * 0.35f, s * 0.17f, hexc(0xD94F4F));
}
static int id = REG({"BONK!", "Faces pop out of the holes: bonk them before they duck. Glowing ones are worth 3. Don't bonk the bombs. 40 seconds.", CAT_SCORE, B_HIGH, U_PTS, 0, 0x5A9E3A, start, tick, icon});
}

// ============================== STAR CATCH ==============================
namespace starcatch {
struct It { float x, y, vy, rot; int kind; };  // 0 star 1 big star 2 bomb 3 heart
static std::vector<It> I;
static int score, lives, combo; static float bx, spawnT, el, hurtT;
static void start(int) { I.clear(); score = 0; lives = 3; combo = 0; bx = LW / 2; spawnT = 0; el = 0; hurtT = 0; }
static void tick(float dt) {
  if (dt > 0) {
    el += dt; hurtT -= dt;
    bx += (clampf(M.x, 70, LW - 70) - bx) * fminf(1, dt * 18);
    spawnT -= dt;
    if (spawnT <= 0) {
      int r = irand(100), k = r < 8 ? 1 : r < 8 + (int)fminf(35, 12 + el * 0.4f) ? 2 : r > 97 ? 3 : 0;
      I.push_back({frange(50, LW - 50), 40, frange(200, 280) + el * 4.5f, frand() * 6, k});
      spawnT = fmaxf(0.22f, 0.75f - el * 0.009f);
    }
    for (size_t i = 0; i < I.size(); i++) {
      It& t = I[i];
      t.y += t.vy * dt; t.rot += dt * 2;
      bool caught = t.y > 610 && t.y < 660 && fabsf(t.x - bx) < 75;
      if (caught) {
        if (t.kind == 2) { lives--; combo = 0; hurtT = 0.4f; sBoom(); burst(t.x, t.y, hexc(0xFFB020), 30, 400, 7);
                           if (lives <= 0) gameOver((float)score); }
        else if (t.kind == 3) { lives = std::min(5, lives + 1); sGood(); popText(t.x, t.y - 20, "+LIFE", hexc(0xFF7090)); }
        else { combo++; int p = (t.kind ? 5 : 1) * (1 + combo / 10); score += p; sfx(880 + std::min(combo, 24) * 40, 1600 + std::min(combo, 24) * 40, 0.07f, 0.18f, W_SQUARE);
               burst(t.x, 630, hexc(0xFFE066), 8, 200, 4, 1); if (t.kind || combo % 10 == 0) popText(t.x, 600, fmt("+%d", p), hexc(0xFFE066)); }
        I.erase(I.begin() + i); i--; continue;
      }
      if (t.y > LH + 40) { if (t.kind <= 1) combo = 0; I.erase(I.begin() + i); i--; }
    }
  }
  gradRect(0, 0, LW, LH, hexc(0x0B1033), hexc(0x3B2A6B));
  for (int i = 0; i < 60; i++) { float x = fmodf(i * 157.3f, LW), y = fmodf(i * 91.7f + g_time * (10 + i % 5 * 6), LH); disc(x, y, 1.5f + (i % 3), withA(WHITE, 0.4f)); }
  rectF(0, 680, LW, 40, hexc(0x2A1F4F));
  for (auto& t : I) {
    if (t.kind == 2) drawBomb(t.x, t.y, 26, 1, 0.6f, fmodf(g_time, 0.3f) < 0.1f, 0);
    else if (t.kind == 3) { heart(t.x, t.y, 22, hexc(0xFF5C8A)); }
    else { soft(t.x, t.y, t.kind ? 60 : 36, rgba(1, 0.9f, 0.4f, 0.5f)); star(t.x, t.y, t.kind ? 32 : 20, hexc(t.kind ? 0xFFB300 : 0xFFE066), t.rot); }
  }
  // basket
  float y = 640;
  Col bc = hurtT > 0 && fmodf(hurtT, 0.1f) < 0.05f ? WHITE : hexc(0xC98B4F);
  rbox(bx - 80, y - 10, 160, 18, 9, shade(bc, -0.3f));
  tri(bx - 80, y, bx + 80, y, bx + 60, y + 50, bc); tri(bx - 80, y, bx + 60, y + 50, bx - 60, y + 50, bc);
  for (int i = 0; i < 5; i++) line(bx - 64 + i * 32, y + 4, bx - 52 + i * 26, y + 46, 3, shade(bc, -0.3f));
  char hearts[16] = {}; (void)hearts;
  hud("STAR CATCH", combo >= 5 ? fmt("COMBO x%d", 1 + combo / 10) : 0, fmt("%d", score), hexc(0x5B3FA8));
  for (int i = 0; i < lives; i++) heart(LW / 2 - (lives - 1) * 18 + i * 36, 100, 13, hexc(0xFF5C8A));
}
static void icon(float x, float y, float s) {
  star(x - s * 0.3f, y - s * 0.45f, s * 0.3f, hexc(0xFFE066), 0.3f); star(x + s * 0.35f, y - s * 0.6f, s * 0.22f, hexc(0xFFB300));
  tri(x - s * 0.7f, y + s * 0.1f, x + s * 0.7f, y + s * 0.1f, x + s * 0.5f, y + s * 0.7f, hexc(0xC98B4F));
  tri(x - s * 0.7f, y + s * 0.1f, x + s * 0.5f, y + s * 0.7f, x - s * 0.5f, y + s * 0.7f, hexc(0xC98B4F));
}
static int id = REG({"STAR CATCH", "Move the basket with the mouse. Catch falling stars (big ones are worth 5, long streaks multiply), dodge the bombs. Three hits and you're out; hearts give a life back.", CAT_SCORE, B_HIGH, U_PTS, 0, 0x5B3FA8, start, tick, icon});
}

// REFLEX games: Quick Draw, Juggle, Echo, Target Pop.
#pragma once

// ============================== QUICK DRAW ==============================
namespace quickdraw {
static int round_, phase; static float waitT, t, times[6]; static bool foul[6];  // phase 0 wait, 1 go, 2 result
static void next() { phase = 0; t = 0; waitT = frange(1.4f, 4.2f); }
static void start(int) { round_ = 0; next(); }
static void tick(float dt) {
  t += dt;
  if (dt > 0) {
    if (phase == 0) {
      if (M.pressed) { foul[round_] = true; times[round_] = 1000; phase = 2; t = 0; sBad(); }
      else if (t >= waitT) { phase = 1; t = 0; sfx(1400, 1400, 0.12f, 0.35f, W_SQUARE); }
    } else if (phase == 1) {
      if (M.pressed) { foul[round_] = false; times[round_] = t * 1000; phase = 2; t = 0; sfx(200, 60, 0.3f, 0.6f, W_NOISE); burst(M.x, M.y, WHITE, 20, 400, 5); }
    } else if (phase == 2 && t > 1.2f) {
      round_++;
      if (round_ >= 5) { float s = 0; for (int i = 0; i < 5; i++) s += times[i]; gameOver(s / 5, "Average of 5 draws (fouls count as 1000 ms)"); }
      else next();
    }
  }
  Col sky = phase == 1 ? hexc(0xFF7B54) : hexc(0x2E1A47);
  gradRect(0, 0, LW, 500, sky, phase == 1 ? hexc(0xFFD56B) : hexc(0x5C3D6E));
  rectF(0, 500, LW, 220, hexc(0x8C5E34));
  disc(LW / 2, 500, 120, phase == 1 ? hexc(0xFFF1C1) : hexc(0xE0D4F0, 0.5f));
  rectF(0, 500, LW, 220, hexc(0x8C5E34));
  for (int i = 0; i < 6; i++) ellipse(100 + i * 160, 560 + (i % 2) * 60, 40, 8, hexc(0x744C29));
  // two duelists
  for (int s = 0; s < 2; s++) {
    float x = s ? 760 : 200, dir = s ? -1 : 1;
    rbox(x - 30, 390, 60, 110, 20, s ? hexc(0x3A3A48) : hexc(0x8E3B2F));
    drawFace(s ? 1 : 0, x, 360, 36, dir);
    bool drawn = phase == 2 && !foul[round_] && s == 0;
    line(x + dir * 20, 420, x + dir * (drawn ? 70 : 30), drawn ? 410 : 460, 14, s ? hexc(0x3A3A48) : hexc(0x8E3B2F));
    if (drawn) rbox(x + dir * 60, 400, 30, 12, 4, hexc(0x555555));
  }
  if (phase == 0) textS(LW / 2, 200, "WAIT...", 64, withA(WHITE, 0.6f + 0.4f * sinf(g_time * 4)), 1);
  if (phase == 1) { textS(LW / 2, 170, "DRAW!", 120, WHITE, 1); }
  if (phase == 2) {
    if (foul[round_]) textS(LW / 2, 180, "TOO EARLY!", 72, hexc(0xFF6B6B), 1);
    else textS(LW / 2, 180, fmt("%d ms", (int)times[round_]), 80, hexc(0xFFE066), 1);
  }
  hud("QUICK DRAW", 0, fmt("ROUND %d / 5", std::min(round_ + 1, 5)), hexc(0x6B3E26));
  for (int i = 0; i < std::min(round_, 5); i++) text(40 + i * 180, 650, foul[i] ? "FOUL" : fmt("%d ms", (int)times[i]), 28, foul[i] ? hexc(0xFFB0B0) : WHITE);
}
static void icon(float x, float y, float s) {
  disc(x, y + s * 0.4f, s * 0.6f, hexc(0xFFD56B));
  rectF(x - s, y + s * 0.4f, 2 * s, s * 0.5f, hexc(0x8C5E34));
  text(x, y - s * 0.75f, "!", s * 1.0f, hexc(0xFF5050), 1, 0.15f);
}
static int id = REG({"QUICK DRAW", "Wait for DRAW! then click as fast as you can. Click too early and it's a foul. Best average over five rounds.", CAT_REFLEX, B_LOW, U_MS, 0, 0xB5562E, start, tick, icon});
}

// ============================== JUGGLE ==============================
namespace juggle {
struct Ball { float x, y, vx, vy, rot; int face; };
static std::vector<Ball> B;
static int score; static float addT;
static void add() { B.push_back({frange(200, LW - 200), 120, frange(-60, 60), 0, 0, irand(4)}); }
static void start(int) { B.clear(); score = 0; add(); addT = 0; }
static void tick(float dt) {
  if (dt > 0) {
    float g = 520 + std::min(score, 80) * 4.0f;
    for (auto& b : B) {
      b.vy += g * dt; b.x += b.vx * dt; b.y += b.vy * dt; b.rot += b.vx * dt * 0.02f;
      if (b.x < 46) { b.x = 46; b.vx = fabsf(b.vx) * 0.9f; } if (b.x > LW - 46) { b.x = LW - 46; b.vx = -fabsf(b.vx) * 0.9f; }
      if (b.y < 110 && b.vy < 0) { b.vy *= 0.5f; }
    }
    if (M.pressed) {
      for (auto& b : B)
        if (dist(M.x, M.y, b.x, b.y) < 62) {
          float off = (b.x - M.x) / 62;
          b.vy = -frange(560, 640) - std::min(score, 60) * 2.f; b.vx = off * 320 + frange(-40, 40);
          score++; sfx(500 + (score % 8) * 60.f, 900 + (score % 8) * 60.f, 0.08f, 0.22f, W_SQUARE);
          burst(M.x, M.y, WHITE, 6, 160, 4);
          if (score % 12 == 0 && B.size() < 4) { add(); popText(LW / 2, 140, "ANOTHER ONE!", hexc(0xFFE066)); }
          break;
        }
    }
    for (auto& b : B) if (b.y > LH + 50) { gameOver((float)score, "Dropped one!"); sBad(); break; }
  }
  gradRect(0, 0, LW, LH, hexc(0x2EC4B6), hexc(0xCBF3F0));
  rectF(0, 680, LW, 40, hexc(0xFF9F1C));
  for (auto& b : B) {
    ellipse(b.x, 690, 30 * clampf(1 - (690 - b.y) / 700, 0.2f, 1), 6, withA(BLACK, 0.2f));
    disc(b.x, b.y, 46, INK); disc(b.x, b.y, 43, WHITE);
    drawFace(b.face, b.x, b.y + 2, 30, b.vx / 300);
    if (b.y < 64) { tri(b.x, 72, b.x - 14, 96, b.x + 14, 96, hexc(0xFF5050)); }
  }
  hud("JUGGLE", 0, fmt("%d", score), hexc(0x0F8B8D));
}
static void icon(float x, float y, float s) {
  disc(x - s * 0.4f, y + s * 0.2f, s * 0.35f, WHITE); drawFace(0, x - s * 0.4f, y + s * 0.2f, s * 0.24f);
  disc(x + s * 0.4f, y - s * 0.35f, s * 0.35f, WHITE); drawFace(3, x + s * 0.4f, y - s * 0.35f, s * 0.24f);
  arc(x, y, s * 0.6f, -2.6f, -0.9f, s * 0.07f, withA(WHITE, 0.7f));
}
static int id = REG({"JUGGLE", "Click the heads to bop them back up. Hit them off-centre to steer. Every 12 bops another one joins. Don't let any hit the floor.", CAT_REFLEX, B_HIGH, U_PTS, 0, 0x0F8B8D, start, tick, icon});
}

// ============================== ECHO (simon) ==============================
namespace echo {
static std::vector<int> seq; static int phase, pos; static float t, lit[4];  // phase 0 show, 1 input, 2 fail
static const unsigned PC[4] = {0x2EC27E, 0xE5383B, 0xF5C400, 0x2F7FE0};
static const int NOTE[4] = {64, 69, 73, 76};
static void play(int k) { lit[k] = 0.35f; note((float)NOTE[k], 0.35f, 0.25f, W_TRI); note((float)NOTE[k] + 12, 0.2f, 0.06f, W_SQUARE); }
static void start(int) { seq.clear(); seq.push_back(irand(4)); phase = 0; pos = 0; t = -0.6f; for (auto& l : lit) l = 0; }
static void tick(float dt) {
  for (auto& l : lit) l -= dt;
  float cx = LW / 2, cy = 400;
  if (dt > 0) {
    t += dt;
    float step = fmaxf(0.28f, 0.6f - seq.size() * 0.025f);
    if (phase == 0) {
      if (t >= step) { t -= step; if (pos < (int)seq.size()) play(seq[pos++]); else { phase = 1; pos = 0; } }
    } else if (phase == 1 && M.pressed) {
      float dx = M.x - cx, dy = M.y - cy, d = sqrtf(dx * dx + dy * dy);
      if (d > 70 && d < 260) {
        int k = dx < 0 ? (dy < 0 ? 0 : 2) : (dy < 0 ? 1 : 3);
        if (k == seq[pos]) {
          play(k); pos++;
          if (pos == (int)seq.size()) { seq.push_back(irand(4)); phase = 0; pos = 0; t = -0.7f; popText(cx, cy - 20, fmt("%d!", (int)seq.size() - 1), WHITE); }
        } else { sBad(); phase = 2; t = 0; lit[seq[pos]] = 1.2f; }
      }
    } else if (phase == 2 && t > 1.2f) gameOver((float)seq.size() - 1, "Wrong pad");
  }
  bgPattern(hexc(0x22223B), hexc(0x2A2A48));
  disc(cx, cy, 275, hexc(0x0D0D18));
  for (int k = 0; k < 4; k++) {
    float a0 = (k == 0 ? PI : k == 1 ? -PI / 2 : k == 2 ? PI / 2 : 0), a1 = a0 + PI / 2;
    bool on = lit[k] > 0;
    Col c = on ? shade(hexc(PC[k]), 0.45f) : shade(hexc(PC[k]), -0.25f);
    float ox = (k == 1 || k == 3 ? 8 : -8), oy = (k >= 2 ? 8 : -8);
    for (int i = 0; i < 24; i++) {
      float b0 = a0 + (a1 - a0) * i / 24, b1 = a0 + (a1 - a0) * (i + 1) / 24;
      float r0 = 80, r1 = 255;
      tri(cx + ox + cosf(b0) * r0, cy + oy + sinf(b0) * r0, cx + ox + cosf(b0) * r1, cy + oy + sinf(b0) * r1, cx + ox + cosf(b1) * r1, cy + oy + sinf(b1) * r1, c);
      tri(cx + ox + cosf(b0) * r0, cy + oy + sinf(b0) * r0, cx + ox + cosf(b1) * r1, cy + oy + sinf(b1) * r1, cx + ox + cosf(b1) * r0, cy + oy + sinf(b1) * r0, c);
    }
    if (on) soft(cx + ox * 18, cy + oy * 18, 160, withA(hexc(PC[k]), 0.6f));
  }
  disc(cx, cy, 70, hexc(0x0D0D18));
  textS(cx, cy - 22, phase == 1 ? "YOU" : phase == 0 ? "LISTEN" : "X", 32, WHITE, 1);
  hud("ECHO", 0, fmt("LENGTH %d", (int)seq.size()), hexc(0x4A4E69));
}
static void icon(float x, float y, float s) {
  for (int k = 0; k < 4; k++) disc(x + (k % 2 ? 0.35f : -0.35f) * s, y + (k / 2 ? 0.35f : -0.35f) * s, s * 0.3f, hexc(PC[k]));
  disc(x, y, s * 0.18f, hexc(0x0D0D18));
}
static int id = REG({"ECHO", "Watch and listen as the pads light up, then click them back in the same order. One more each round.", CAT_REFLEX, B_HIGH, U_PTS, 0, 0x4A4E69, start, tick, icon});
}

// ============================== TARGET POP ==============================
namespace targets {
struct T { float x, y, t, life, vx; };
static std::vector<T> ts;
static int score, hits, shots; static float timeLeft, spawnT;
static void start(int) { ts.clear(); score = 0; hits = 0; shots = 0; timeLeft = 30; spawnT = 0; }
static void tick(float dt) {
  if (dt > 0) {
    timeLeft -= dt;
    if (timeLeft <= 0) { gameOver((float)score, fmt("%d hits, %d%% accuracy", hits, shots ? hits * 100 / shots : 0)); }
    spawnT -= dt;
    float el = 30 - timeLeft;
    if (spawnT <= 0 || ts.empty()) {
      T t = {frange(90, LW - 90), frange(170, 640), 0, fmaxf(0.9f, 2.0f - el * 0.035f), el > 12 && irand(3) == 0 ? frange(-160, 160) : 0};
      ts.push_back(t); spawnT = fmaxf(0.35f, 0.8f - el * 0.015f);
    }
    for (size_t i = 0; i < ts.size(); i++) {
      T& t = ts[i]; t.t += dt; t.x += t.vx * dt;
      if (t.x < 60 || t.x > LW - 60) t.vx = -t.vx;
      if (t.t > t.life) { ts.erase(ts.begin() + i); i--; }
    }
    if (M.pressed) {
      shots++;
      bool hit = false;
      for (int i = (int)ts.size() - 1; i >= 0; i--) {
        T& t = ts[i];
        float k = t.t / t.life, r = 60 * (k < 0.15f ? k / 0.15f : 1 - fmaxf(0, k - 0.7f) / 0.3f);
        float d = dist(M.x, M.y, t.x, t.y);
        if (d < r) {
          int p = d < r * 0.33f ? 3 : d < r * 0.66f ? 2 : 1;
          score += p; hits++; hit = true;
          sfx(900 + p * 200.f, 1400 + p * 200.f, 0.07f, 0.22f, W_SQUARE);
          burst(t.x, t.y, p == 3 ? hexc(0xFFD43B) : WHITE, 6 + p * 4, 300, 5, p == 3);
          popText(t.x, t.y - 30, p == 3 ? "BULLSEYE +3" : fmt("+%d", p), p == 3 ? hexc(0xFFE066) : WHITE);
          ts.erase(ts.begin() + i); break;
        }
      }
      if (!hit) sfx(200, 150, 0.05f, 0.12f, W_NOISE);
    }
  }
  bgPattern(hexc(0x335C67), hexc(0x3A6875));
  for (auto& t : ts) {
    float k = t.t / t.life, r = 60 * (k < 0.15f ? backOut(k / 0.15f) : 1 - fmaxf(0, k - 0.7f) / 0.3f);
    if (r <= 1) continue;
    disc(t.x + 4, t.y + 6, r, withA(BLACK, 0.25f));
    disc(t.x, t.y, r, WHITE); disc(t.x, t.y, r * 0.8f, hexc(0xE63946)); disc(t.x, t.y, r * 0.6f, WHITE);
    disc(t.x, t.y, r * 0.4f, hexc(0xE63946)); disc(t.x, t.y, r * 0.2f, hexc(0xFFD43B));
    arc(t.x, t.y, r + 8, -PI / 2, -PI / 2 + 2 * PI * (1 - k), 5, withA(WHITE, 0.7f));
  }
  ring(M.x, M.y, 16, 3, WHITE); line(M.x - 26, M.y, M.x - 8, M.y, 3, WHITE); line(M.x + 8, M.y, M.x + 26, M.y, 3, WHITE);
  line(M.x, M.y - 26, M.x, M.y - 8, 3, WHITE); line(M.x, M.y + 8, M.x, M.y + 26, 3, WHITE);
  hud("TARGET POP", fmt("%d", (int)ceilf(fmaxf(0, timeLeft))), fmt("%d", score), hexc(0x9E2A2B));
}
static void icon(float x, float y, float s) {
  disc(x, y, s * 0.7f, WHITE); disc(x, y, s * 0.56f, hexc(0xE63946)); disc(x, y, s * 0.42f, WHITE); disc(x, y, s * 0.28f, hexc(0xE63946)); disc(x, y, s * 0.14f, hexc(0xFFD43B));
}
static int id = REG({"TARGET POP", "Targets pop up all over: click them before they shrink away. Dead centre is worth 3. 30 seconds.", CAT_REFLEX, B_HIGH, U_PTS, 0, 0x9E2A2B, start, tick, icon});
}

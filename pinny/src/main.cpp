// pinny: a pinball table in raw C++17 + Vulkan. Win32 window, keyboard input, waveOut sound.
//   pinny.exe                 play
//   pinny.exe -shot <prefix>  render a few frames of the autopilot to <prefix>_*.png in a hidden window, then exit
//   pinny.exe -selftest <txt> simulate a long autopilot session headless and write physics/rules statistics
#include "base.h"
#include "font.h"
#include "audio.h"
#include "vk.h"
#include "table.h"
#include "game.h"
#include "draw.h"

static HWND gHwnd;
static bool gQuit = false, gFull = false, gPaused = false, gActive = true;
static WINDOWPLACEMENT gPrevPlace = {sizeof(WINDOWPLACEMENT)};

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_CLOSE: gQuit = true; return 0;
    case WM_SIZE: R.dirty = true; return 0;
    case WM_ACTIVATE: gActive = LOWORD(w) != WA_INACTIVE; return 0;
    case WM_SYSKEYDOWN: if (w == VK_RETURN) return 0; break;
    case WM_SYSCHAR: return 0;
  }
  return DefWindowProcA(h, m, w, l);
}
static void toggleFullscreen() {
  DWORD style = GetWindowLongA(gHwnd, GWL_STYLE);
  if (!gFull) {
    MONITORINFO mi = {sizeof mi};
    GetWindowPlacement(gHwnd, &gPrevPlace);
    GetMonitorInfoA(MonitorFromWindow(gHwnd, MONITOR_DEFAULTTOPRIMARY), &mi);
    SetWindowLongA(gHwnd, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
    SetWindowPos(gHwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left,
                 mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
  } else {
    SetWindowLongA(gHwnd, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
    SetWindowPlacement(gHwnd, &gPrevPlace);
    SetWindowPos(gHwnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
  }
  gFull = !gFull;
  R.dirty = true;
}

// ---- high score file --------------------------------------------------------------------------------------------------
static char gSavePath[MAX_PATH];
static void loadSave() {
  GetModuleFileNameA(0, gSavePath, MAX_PATH);
  char* s = strrchr(gSavePath, '\\');
  if (s) strcpy(s + 1, "pinny.sav"); else strcpy(gSavePath, "pinny.sav");
  FILE* f = fopen(gSavePath, "r");
  if (!f) return;
  long long hi = 0, last = 0;
  if (fscanf(f, "%lld %lld", &hi, &last) >= 1 && hi > 0) G.high = hi;
  G.last = last;
  fclose(f);
}
static void writeSave() {
  FILE* f = fopen(gSavePath, "w");
  if (!f) return;
  fprintf(f, "%lld %lld\n", G.high, G.last);
  fclose(f);
}

// ---- PNG writer (stored deflate blocks, no compression library needed) ---------------------------------------------------
static uint32_t crcTab[256];
static uint32_t crc32(const uint8_t* d, size_t n, uint32_t c = 0) {
  if (!crcTab[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t k = i; for (int j = 0; j < 8; j++) k = k & 1 ? 0xEDB88320u ^ (k >> 1) : k >> 1; crcTab[i] = k; }
  c = ~c;
  for (size_t i = 0; i < n; i++) c = crcTab[(c ^ d[i]) & 255] ^ (c >> 8);
  return ~c;
}
static void be32(std::vector<uint8_t>& o, uint32_t v) { o.push_back(v >> 24); o.push_back(v >> 16); o.push_back(v >> 8); o.push_back(v); }
static void pngChunk(std::vector<uint8_t>& o, const char* type, const std::vector<uint8_t>& data) {
  be32(o, (uint32_t)data.size());
  size_t s = o.size();
  o.insert(o.end(), type, type + 4);
  o.insert(o.end(), data.begin(), data.end());
  be32(o, crc32(&o[s], data.size() + 4));
}
static bool writePng(const char* path, const std::vector<uint8_t>& rgba, uint32_t w, uint32_t h) {
  std::vector<uint8_t> raw;
  raw.reserve((size_t)(w * 3 + 1) * h);
  for (uint32_t y = 0; y < h; y++) {
    raw.push_back(0);
    for (uint32_t x = 0; x < w; x++) { const uint8_t* p = &rgba[((size_t)y * w + x) * 4]; raw.push_back(p[0]); raw.push_back(p[1]); raw.push_back(p[2]); }
  }
  std::vector<uint8_t> z = {0x78, 0x01};
  size_t pos = 0;
  while (pos < raw.size()) {
    size_t n = std::min<size_t>(65535, raw.size() - pos);
    z.push_back(pos + n >= raw.size() ? 1 : 0);
    z.push_back(n & 255); z.push_back(n >> 8); z.push_back(~n & 255); z.push_back((~n >> 8) & 255);
    z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n);
    pos += n;
  }
  uint32_t a = 1, b = 0;
  for (uint8_t c : raw) { a = (a + c) % 65521; b = (b + a) % 65521; }
  be32(z, (b << 16) | a);
  std::vector<uint8_t> o = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};
  std::vector<uint8_t> ih;
  be32(ih, w); be32(ih, h);
  ih.push_back(8); ih.push_back(2); ih.push_back(0); ih.push_back(0); ih.push_back(0);
  pngChunk(o, "IHDR", ih);
  pngChunk(o, "IDAT", z);
  pngChunk(o, "IEND", {});
  FILE* f = fopen(path, "wb");
  if (!f) return false;
  fwrite(o.data(), 1, o.size(), f);
  fclose(f);
  return true;
}

// ---- one frame ----------------------------------------------------------------------------------------------------------
static void simulate(float dt, bool plungeHeld) {
  physics(dt);
  handleEvents();
  gameUpdate(dt, plungeHeld);
}
static void drawFrame() {
  float W = (float)R.ext.width, H = (float)R.ext.height;
  if (W < 1 || H < 1) { RECT rc; GetClientRect(gHwnd, &rc); W = (float)rc.right; H = (float)rc.bottom; }
  if (W < 1 || H < 1) return;
  gW = gStatic; gA = gStaticA; gFx.clear(); gUi.clear();
  M4 vp;
  cameraFor(W / H, vp);
  drawDynamic();
  drawHud(W, H);
  PushC pw = {};
  memcpy(pw.vp, vp.m, sizeof vp.m);
  pw.cam[0] = gCamPos.x; pw.cam[1] = gCamPos.y; pw.cam[2] = gCamPos.z; pw.cam[3] = G.t;
  pw.lpos[0] = G.lightPos.x; pw.lpos[1] = G.lightPos.y; pw.lpos[2] = G.lightPos.z; pw.lpos[3] = G.lightAmt;
  pw.lcol[0] = G.lightCol.r; pw.lcol[1] = G.lightCol.g; pw.lcol[2] = G.lightCol.b;
  float gi = G.tilted ? 0.15f : (G.state == GS_BALLEND ? 0.5f : 1.0f);
  pw.misc[0] = 0.10f; pw.misc[1] = gi; pw.misc[2] = 0.75f;
  PushC pp = {};
  pp.cam[0] = W; pp.cam[1] = H; pp.cam[2] = G.t;
  pp.misc[0] = G.white * 0.5f; pp.misc[1] = 1.0f; pp.misc[2] = 0.12f;
  renderFrame(pw, pp);
}

// ---- -selftest ------------------------------------------------------------------------------------------------------------
static int selftest(const char* out) {
  gSilent = true;
  FILE* f = fopen(out, "w");
  if (!f) return 1;
  fprintf(f, "pinny selftest\n");
  // 1) plunger strength vs where the ball first lands
  fprintf(f, "\nplunger sweep (pull -> first top lane / outcome after 6 s):\n");
  for (int k = 0; k <= 10; k++) {
    float pull = k * 0.1f;
    gBalls.clear(); gEv.clear(); G.state = GS_ATTRACT; G.ai = false;
    addBall(kShooterRest, {0, 0});
    for (int i = 0; i < 120; i++) physics(1 / 120.0f);
    gBalls[0].v.y = launchSpeed(pull);
    gBalls[0].p.y += 0.2f;
    int lane = -1; bool launched = false; float t = 0;
    for (; t < 6; t += 1 / 240.0f) {
      physics(1 / 240.0f);
      for (auto& e : gEv) {
        if (e.type == EV_LANE && lane < 0) lane = e.idx;
        if (e.type == EV_LAUNCHED) launched = true;
      }
      gEv.clear();
      if (gBalls[0].mode == BM_GONE) break;
    }
    fprintf(f, "  pull %.2f: launched %d, first lane %d, ball at (%.1f, %.1f)\n", pull, launched, lane, gBalls[0].p.x, gBalls[0].p.y);
  }
  // 2) flipper shot map: a ball rolls down an inlane onto the flipper, which fires when the ball reaches a point
  // along it; report the shot direction and the first thing it reaches
  for (int side = 0; side < 2; side++) {
    fprintf(f, "\n%s flipper shots (ball from the inlane, flip when it is at t along the flipper):\n", side ? "right" : "left");
    for (int k = 0; k < 15; k++) {
      float tt = 0.15f + k * 0.06f;
      gBalls.clear(); gEv.clear(); gSaucerBusy = false;
      gDropDown[0] = gDropDown[1] = gDropDown[2] = true;  // targets down: see what is behind
      for (auto& fl : gFl) { fl.held = false; fl.ang = fl.rest; fl.w = 0; }
      Flipper& F = gFl[side];
      addBall(side ? mir({5.7f, 30.0f}) : V2{5.7f, 30.0f}, {0, -40});
      V2 tip = flipTip(F);
      bool fired = false;
      float tf = 0;
      V2 v0 = {0, 0};
      const char* res = "nothing";
      for (float t = 0; t < 5.0f; t += 1 / 480.0f) {
        physics(1 / 480.0f);
        if (gBalls.empty()) break;
        Ball& b = gBalls[0];
        if (!fired) {
          float pt;
          closestOnSeg(b.p, F.piv, tip, &pt);
          if (pt >= tt && len(b.p - F.piv) < F.len + 2) { fired = true; F.held = true; tf = t; }
          if (t > 3) { res = "never reached"; break; }
        } else {
          if (t - tf < 0.08f) v0 = b.v;
          if (t - tf > 0.3f) F.held = false;
        }
        const char* r = nullptr;
        for (auto& e : gEv) {
          if (e.type == EV_RAMP_MADE) r = "RAMP MADE";
          else if (e.type == EV_RAMP_FAIL) r = "ramp rolled back";
          else if (e.type == EV_ORBIT) r = "ORBIT";
          else if (e.type == EV_SAUCER) r = "saucer";
          else if (e.type == EV_BUMPER) r = "bumper";
          else if (e.type == EV_LANE) r = "top lane";
          else if (e.type == EV_DRAIN) r = "drain";
          else if (e.type == EV_SLING) r = "sling";
          else if (e.type == EV_FLIPHIT && e.idx == 2) r = "upper flipper";
        }
        gEv.clear();
        if (r && fired) { res = r; break; }
        if (b.mode == BM_GONE) break;
      }
      fprintf(f, "  t %.2f: speed %3.0f angle %5.1f -> %s\n", tt, len(v0), atan2f(v0.y, v0.x) * 180 / PI, res);
    }
  }
  gDropDown[0] = gDropDown[1] = gDropDown[2] = false;
  for (auto& fl : gFl) { fl.held = false; fl.ang = fl.rest; }
  // 3) long autopilot session
  fprintf(f, "\nautopilot games:\n");
  int games = 0; long long total = 0, best = 0;
  int stuck = 0, escaped = 0, nan = 0;
  float simT = 0;
  const float DT = 1 / 120.0f;
  while (simT < 3600.0f && games < 400) {
    startGame(true);
    float gameT = 0;
    while (G.state != GS_OVER && gameT < 1500) {
      simulate(DT, false);
      gameT += DT; simT += DT;
      if (gameT > 900 && gameT - DT <= 900) {
        fprintf(f, "  long game: state %d ball %d multiball %d toServe %d saucerExtra %d balls:", G.state, G.ball, G.multiball, G.toServe, G.saucerExtra);
        for (auto& b : gBalls) fprintf(f, " [mode %d (%.1f,%.1f) v(%.0f,%.0f) s %.1f]", b.mode, b.p.x, b.p.y, b.v.x, b.v.y, b.s);
        fprintf(f, "\n");
      }
      for (auto& b : gBalls) {
        if (b.mode == BM_GONE) continue;
        if (!(b.p.x == b.p.x) || !(b.p.y == b.p.y)) { nan++; b.p = {24, 60}; b.v = {0, 0}; }
        if (b.p.x < -0.5f || b.p.x > 52.5f || b.p.y > 107.5f) {
          escaped++;
          fprintf(f, "  escaped ball at (%.2f, %.2f) v (%.1f, %.1f)\n", b.p.x, b.p.y, b.v.x, b.v.y);
          b.p = {24, 60}; b.v = {0, 0};
        }
        if (b.mode == BM_TABLE && b.still > 6 && !ballOnPlunger(b)) {
          bool onFlipper = false;
          for (auto& fl : gFl) if (len(b.p - fl.piv) < fl.len + 2.5f) onFlipper = true;
          if (!onFlipper) {
            stuck++;
            fprintf(f, "  stuck ball at (%.2f, %.2f)\n", b.p.x, b.p.y);
          }
          b.v = {frand2() * 40, 60}; b.still = 0;
        }
      }
    }
    games++;
    total += G.score; best = std::max(best, G.score);
    if (games <= 12) fprintf(f, "  game %d: %s points, %.0f s\n", games, commas(G.score).c_str(), gameT);
    G.state = GS_ATTRACT;
  }
  fprintf(f, "\n%d games in %.0f simulated minutes, average %s, best %s\n", games, simT / 60, commas(games ? total / games : 0).c_str(), commas(best).c_str());
  fprintf(f, "launches %lld, drains %lld, ball saves %lld, outlanes %lld, kickbacks %lld\n", G.statLaunch, G.statDrains, G.statSaves, G.statOutlanes, G.statKickbacks);
  fprintf(f, "ramps made %lld, ramp rolled back %lld, orbits %lld, bumper hits %lld, saucer %lld\n", G.statRamps, G.statRampFails, G.statOrbits, G.statBumps, G.statSaucer);
  fprintf(f, "skill shots %lld, locks %lld, multiballs %lld, jackpots %lld\n", G.statSkill, G.statLocks, G.statMultiballs, G.statJackpots);
  fprintf(f, "stuck balls %d, escaped balls %d, NaN %d\n", stuck, escaped, nan);
  fclose(f);
  return 0;
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
  int argc = __argc;
  char** argv = __argv;
  const char* shot = nullptr;
  const char* stest = nullptr;
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "-shot") && i + 1 < argc) shot = argv[++i];
    else if (!strcmp(argv[i], "-selftest") && i + 1 < argc) stest = argv[++i];
  }
  fontInit();
  buildTable();
  g_rng ^= GetTickCount();
  if (stest) return selftest(stest);
  if (shot) gSilent = true;
  loadSave();
  audioInit();

  WNDCLASSA wc = {};
  wc.style = CS_OWNDC; wc.lpfnWndProc = wndProc; wc.hInstance = hi;
  wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "pinny";
  wc.hIcon = LoadIcon(0, IDI_APPLICATION);
  RegisterClassA(&wc);
  int cw = shot ? 1600 : 1600, ch = shot ? 900 : 900;
  RECT r = {0, 0, cw, ch};
  AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
  gHwnd = CreateWindowA("pinny", "pinny", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
  rendererInit(hi, gHwnd);
  buildFieldTexture();
  uploadFieldTexture();
  gFT.clear(); gFT.shrink_to_fit();
  buildStatic();

  if (shot) {
    // autopilot plays; grab a few moments
    g_rng = 12345;
    startGame(true);
    float t = 0;
    const float DT = 1 / 120.0f;
    struct S { float at; const char* name; int cam; } shots[] = {{1.2f, "start", 0}, {9.0f, "play", 0}, {16.0f, "overview", 1},
                                                                  {27.0f, "multiball", 0}, {29.5f, "low", 2}};
    int si = 0;
    bool mbDone = false;
    while (si < 5) {
      MSG msg;
      while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
      if (G.state != GS_PLAY) startGame(true);
      if (!mbDone && t > 24.0f) {
        // force the multiball start: two locks, ball in the saucer
        mbDone = true;
        G.locks = 1; G.lockLit = true;
        int bi = addBall(kSaucer, {0, 0});
        gBalls[bi].mode = BM_SAUCER; gSaucerBusy = true;
        ev(EV_SAUCER, 0, 0, kSaucer, bi);
        handleEvents();
      }
      simulate(DT, false);
      t += DT;
      gCamMode = shots[si].cam;
      if (t >= shots[si].at) {
        std::vector<uint8_t> px;
        drawFrame();
        gGrabOut = &px;
        drawFrame();
        char path[512];
        snprintf(path, sizeof path, "%s_%s.png", shot, shots[si].name);
        if (!px.empty()) writePng(path, px, gGrabW, gGrabH);
        si++;
      } else if (((int)(t * 120)) % 4 == 0) {
        drawFrame();
      }
    }
    vkDeviceWaitIdle(R.dev);
    return 0;
  }

  ShowWindow(gHwnd, SW_SHOWNORMAL);
  G.ai = true;
  G.state = GS_ATTRACT;
  LARGE_INTEGER freq, last, now;
  QueryPerformanceFrequency(&freq);
  QueryPerformanceCounter(&last);
  bool prevKey[256] = {};
  while (!gQuit) {
    MSG msg;
    while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
    if (gQuit) break;
    QueryPerformanceCounter(&now);
    float dt = (float)((now.QuadPart - last.QuadPart) / (double)freq.QuadPart);
    last = now;
    if (dt > 0.05f) dt = 0.05f;
    bool key[256] = {};
    if (gActive && GetForegroundWindow() == gHwnd)
      for (int k = 0; k < 256; k++) key[k] = (GetAsyncKeyState(k) & 0x8000) != 0;
    auto pressed = [&](int k) { return key[k] && !prevKey[k]; };
    if (pressed(VK_ESCAPE)) {
      if (G.state == GS_PLAY || G.state == GS_BALLEND) { G.state = GS_ATTRACT; G.ai = true; G.shows.clear(); gBalls.clear(); gSaucerBusy = false; G.toServe = 0; }
      else gQuit = true;
    }
    if (pressed(VK_F11) || (pressed(VK_RETURN) && (key[VK_MENU] || key[VK_LMENU] || key[VK_RMENU]))) toggleFullscreen();
    if (pressed('C')) gCamMode = (gCamMode + 1) % 4;
    if (pressed('M')) g_musOn = !g_musOn;
    if (pressed('P')) gPaused = !gPaused;
    bool alt = key[VK_MENU];
    if ((G.state == GS_ATTRACT || (G.state == GS_OVER && G.stateT > 1.5f)) && !alt && (pressed(VK_RETURN) || pressed('1') || pressed(VK_SPACE)))
      startGame(false);
    bool leftK = key[VK_LSHIFT] || key['Z'] || key[VK_LEFT];
    bool rightK = key[VK_RSHIFT] || key[VK_OEM_2] || key[VK_RIGHT];
    bool plungeK = key[VK_SPACE] || key[VK_DOWN] || (key[VK_RETURN] && !alt);
    if (!G.ai && !gPaused) {
      bool live = G.state == GS_PLAY && !G.tilted;
      static bool wasL = false, wasR = false;
      if (live && leftK && !wasL) { sndFlipUp(16); rotateLanes(-1); G.fFlip[0] = 0.2f; }
      if (live && !leftK && wasL) sndFlipDown(16);
      if (live && rightK && !wasR) { sndFlipUp(32); rotateLanes(1); G.fFlip[1] = 0.2f; G.fFlip[2] = 0.2f; }
      if (live && !rightK && wasR) sndFlipDown(32);
      wasL = leftK; wasR = rightK;
      gFl[0].held = live && leftK;
      gFl[1].held = live && rightK;
      gFl[2].held = live && rightK;
      if (pressed(VK_UP) || pressed('N')) nudge();
    }
    memcpy(prevKey, key, sizeof key);
    if (!gPaused) {
      long long hiBefore = G.high;
      int stBefore = G.state;
      simulate(dt, plungeK && G.state == GS_PLAY);
      if (G.state == GS_OVER && stBefore != GS_OVER) writeSave();
      if (G.state == GS_ATTRACT && stBefore == GS_OVER) G.ai = true;
      (void)hiBefore;
    }
    drawFrame();
  }
  vkDeviceWaitIdle(R.dev);
  writeSave();
  return 0;
}

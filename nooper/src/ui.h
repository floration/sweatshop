#pragma once
// Scenes: title, options, ready, play, pause, run over. Immediate-mode buttons. Save file.

struct Input { float ax, ay, dx, dy; bool click, held, esc; bool key[256]; };
static Input INP;
static bool g_quitReq = false, g_fsReq = false, g_shots = false;

enum { SC_TITLE, SC_OPTIONS, SC_READY, SC_PLAY, SC_PAUSE, SC_FAIL };
static int g_scene = SC_TITLE;
static float g_sceneT = 0;
static float g_clock = 0;

// (the old stage fields are kept so older save files still load; the run uses endlessBest = furthest section, endlessScore = best score)
struct SaveData {
    uint32_t magic; int ver; int unlocked; int medal[NSTAGES]; float best[NSTAGES];
    int endlessBest, endlessScore; float sens; int music, sfxOn, fullscreen;
};
static SaveData SV;
static char g_savePath[MAX_PATH] = "nooper.sav";
static void saveDefaults() {
    memset(&SV, 0, sizeof SV); SV.magic = 0x4E4F4F50; SV.ver = 3; SV.unlocked = 1; SV.sens = 1.0f; SV.music = 1; SV.sfxOn = 1;
}
static void saveLoad() {
    saveDefaults();
    FILE* f = fopen(g_savePath, "rb"); if (!f) return;
    SaveData d; size_t n = fread(&d, 1, sizeof d, f); fclose(f);
    // version 1 stored raw-mouse sensitivity; from version 2 it is a multiplier on the Windows cursor speed.
    // Version 3 is the single arcade run: the old stage-mode bests don't carry over.
    if (n == sizeof d && d.magic == 0x4E4F4F50 && d.ver >= 1 && d.ver <= 3) {
        SV.sens = d.ver == 1 ? 1.0f : d.sens; SV.music = d.music; SV.sfxOn = d.sfxOn; SV.fullscreen = d.fullscreen;
        if (d.ver == 3) { SV.endlessBest = d.endlessBest; SV.endlessScore = d.endlessScore; }
    }
    SV.sens = tclamp(SV.sens, 0.05f, 4.0f);
}
static void saveWrite() {
    if (g_shots) return;
    FILE* f = fopen(g_savePath, "wb"); if (!f) return; fwrite(&SV, 1, sizeof SV, f); fclose(f);
}
static void applyAudioSettings() { g_musicOn = SV.music != 0; g_sfxVol = SV.sfxOn ? 0.8f : 0.0f; }

static bool wantCapture() { return g_scene == SC_PLAY || g_scene == SC_READY; }
static void setScene(int s) { g_scene = s; g_sceneT = 0; }

// ---- widgets ----
static int g_hover = -1, g_hoverPrev = -1;
static bool button(int id, int x, int y, int w, int h, const char* label, bool enabled = true, int sc = 2) {
    bool hov = enabled && INP.ax >= x && INP.ax < x + w && INP.ay >= y && INP.ay < y + h;
    if (hov) g_hover = id;
    uint32_t bg = !enabled ? C(40, 34, 48) : hov ? C(255, 200, 40) : C(36, 26, 52);
    rectBlend(x + 3, y + 3, w, h, C(0, 0, 0), 0.4f);
    rectFill(x, y, w, h, bg);
    rectLine(x, y, w, h, hov ? C(255, 255, 255) : C(110, 90, 140));
    if (hov) rectFill(x + 1, y + 1, w - 2, 2, C(255, 240, 180));
    int tw = textW(label, sc);
    uint32_t t0 = !enabled ? C(110, 100, 120) : hov ? C(40, 20, 10) : C(255, 255, 255), t1 = !enabled ? C(90, 80, 100) : hov ? C(90, 40, 10) : C(200, 190, 230);
    if (hov) textRaw(x + (w - tw) / 2, y + (h - 7 * sc) / 2, label, sc, t0, t1, 0, 1, 1);
    else text(x + (w - tw) / 2, y + (h - 7 * sc) / 2, label, sc, t0, t1);
    if (hov && INP.click) { INP.click = false; sfx(SFX_CLICK); return true; }
    return false;
}
static void panel(int x, int y, int w, int h) {
    rectBlend(x + 4, y + 4, w, h, C(0, 0, 0), 0.45f);
    rectBlend(x, y, w, h, C(18, 10, 30), 0.92f);
    rectLine(x, y, w, h, C(255, 200, 40)); rectLine(x + 2, y + 2, w - 4, h - 4, C(90, 60, 120));
    for (int i = 0; i < w - 8; i += 8) rectFill(x + 4 + i, y + h - 5, 4, 2, ((i / 8) & 1) ? C(224, 44, 44) : C(244, 244, 244));
}
static void drawCursor() {
    static const char* AR[12] = { "#.......", "##......", "#o#.....", "#oo#....", "#ooo#...", "#oooo#..", "#ooooo#.", "#oooooo#", "#ooo####", "#o#o#...", "##.#o#..", "....##.." };
    int x = (int)INP.ax, y = (int)INP.ay;
    for (int r = 0; r < 12; r++) for (int i = 0; i < 8; i++) {
        char c = AR[r][i];
        if (c == '#') pset(x + i, y + r, C(20, 10, 20)); else if (c == 'o') pset(x + i, y + r, r < 4 ? C(255, 255, 255) : C(255, 220, 80));
    }
}

// ---- flow ----
static void runMusic() {
    if (G.sd.boss) musicPlay(G.sd.seed, 150, 40 + G.sd.world * 2, 2);
    else musicPlay(G.sd.seed, 124 + G.sd.world * 8 + tmin(20, G.section), 45 + G.sd.world * 2 - G.section % 3, G.sd.world % 2);
}
static void startRun() { gameStart(runSection(0), 0); runMusic(); setScene(SC_READY); }

static bool g_newBest = false;
static void recordRun() {
    g_newBest = false;
    if (G.section + 1 > SV.endlessBest) { SV.endlessBest = G.section + 1; g_newBest = true; }
    if (G.score > SV.endlessScore) { SV.endlessScore = G.score; g_newBest = true; }
    saveWrite();
}
static int bossesBeaten() { int n = 0; for (int i = 0; i < G.section; i++) if (runSection(i).boss) n++; return n; }

// title demo
static int g_demoSeed = 3;
static void demoStart() {
    StageDef d = endlessStage(5 + g_demoSeed % 7); d.boss = 0; d.morph = 0.5f; d.laps = 99; d.timeLimit = 999; d.chaser = 0; d.turrets = 0;
    d.world = g_demoSeed % 3; d.seed = 9000 + g_demoSeed; d.veh = (g_demoSeed * 3) % 8;
    gameStart(d, 0);
    G.bot = true; G.invincible = true; G.countdown = 0; G.started = true; G.timeLeft = 999;
}

static void sceneTitle(float dt) {
    if (g_sceneT == 0 || G.sd.laps != 99) { demoStart(); musicPlay(77, 116, 45, 1); }
    float dx, dy; botDelta(dt, dx, dy, 190);
    gameUpdate(dt, dx, dy);
    if (G.time > 14) { g_demoSeed++; demoStart(); }
    drawWorld(g_clock);
    rectBlend(0, 0, W, H, C(10, 4, 20), 0.45f);
    // logo
    int sc = 9;
    std::string logo = "NOOPER";
    int lw = textW(logo, sc), lx = W / 2 - lw / 2, ly = 46;
    float wob = sinf(g_clock * 2) * 2;
    text(lx, ly + (int)wob, logo, sc, C(255, 230, 90), C(255, 120, 30));
    textC(W / 2, ly + 7 * sc + 12, "ONE ROAD THAT NEVER ENDS. START ON A BIKE, END UP HAULING TRAILERS.", 1, C(230, 220, 255), C(180, 160, 220));
    int bx = W / 2 - 90, by = 176;
    if (button(1, bx, by, 180, 30, "PLAY", true, 3)) { startRun(); return; }
    if (button(3, bx, by + 38, 180, 26, "OPTIONS")) setScene(SC_OPTIONS);
    if (button(4, bx, by + 70, 180, 26, "QUIT")) g_quitReq = true;
    if (SV.endlessScore > 0) textC(W / 2, H - 22, fmt("BEST: %d PTS, REACHED SECTION %d", SV.endlessScore, SV.endlessBest), 1, C(255, 220, 80), C(255, 150, 40));
    textR(W - 6, H - 10, "F11 FULLSCREEN", 1, C(140, 130, 170), C(110, 100, 140));
    if (INP.esc) g_quitReq = true;
}

static void sceneOptions(float dt) {
    (void)dt;
    if (g_bgWorld < 0) buildBg(0);
    memcpy(FB, g_bg, sizeof FB);
    rectBlend(0, 0, W, H, C(10, 4, 20), 0.5f);
    panel(150, 40, 340, 274);
    textC(W / 2, 54, "OPTIONS", 3, C(255, 220, 80), C(255, 150, 40));
    int y = 90;
    text(170, y + 6, fmt("MOUSE SPEED %.2f", SV.sens), 2, C(255, 255, 255), C(200, 200, 230));
    if (button(20, 380, y, 40, 24, "-")) { SV.sens = tmax(0.05f, SV.sens - 0.05f); saveWrite(); }
    if (button(21, 426, y, 40, 24, "+")) { SV.sens = tmin(4.0f, SV.sens + 0.05f); saveWrite(); }
    y += 36;
    text(170, y + 6, "MUSIC", 2, C(255, 255, 255), C(200, 200, 230));
    if (button(22, 380, y, 86, 24, SV.music ? "ON" : "OFF")) { SV.music = !SV.music; applyAudioSettings(); saveWrite(); }
    y += 36;
    text(170, y + 6, "SOUND", 2, C(255, 255, 255), C(200, 200, 230));
    if (button(23, 380, y, 86, 24, SV.sfxOn ? "ON" : "OFF")) { SV.sfxOn = !SV.sfxOn; applyAudioSettings(); saveWrite(); sfx(SFX_CLICK); }
    y += 36;
    text(170, y + 6, "FULLSCREEN", 2, C(255, 255, 255), C(200, 200, 230));
    if (button(24, 380, y, 86, 24, SV.fullscreen ? "ON" : "OFF")) g_fsReq = true;
    textC(W / 2, 240, "MOUSE SPEED 1.00 = EXACTLY YOUR WINDOWS POINTER SPEED", 1, C(190, 180, 220), C(150, 140, 190));
    textC(W / 2, 252, "[ AND ] ALSO CHANGE IT DURING A RUN", 1, C(190, 180, 220), C(150, 140, 190));
    if (button(25, W / 2 - 50, 274, 100, 24, "BACK") || INP.esc) setScene(SC_TITLE);
}

static void sceneReady(float dt) {
    (void)dt;
    drawWorld(g_clock);
    drawHUD(g_clock);
    float a = tmin(1.0f, g_sceneT * 4);
    rectBlend(0, 0, W, H, C(10, 4, 20), 0.35f * a);
    rectBlend(W / 2 - 220, 96, 440, 168, C(10, 4, 20), 0.6f * a);
    textC(W / 2, 104, "THE RUN", 4, C(255, 220, 80), C(255, 150, 40), a);
    int y = 140;
    auto line = [&](const char* s, uint32_t c0, uint32_t c1) { textC(W / 2, y, s, 1, c0, c1, a); y += 11; };
    uint32_t A0 = C(230, 230, 255), A1 = C(190, 190, 230);
    line("ONE ROAD, LAID OUT IN FRONT OF YOU AS YOU GO. DRIVE ANYWHERE.", A0, A1);
    line("CHECKPOINT RINGS ADD TIME. THE ROAD IS FAST, OFF ROAD IS SLOW.", A0, A1);
    line("EVERY FEW SECTIONS YOUR RIDE UPGRADES: BIKE, CAR, TRUCK, BUS, SEMI,", C(120, 255, 200), C(60, 200, 150));
    line("THEN ROAD TRAINS WITH MORE AND MORE TRAILERS. BIG RIGS FLATTEN SMALL STUFF.", C(120, 255, 200), C(60, 200, 150));
    line("BOSSES SHOW UP ALONG THE WAY: GRAB THE GLOWING CORES TO HIT THEM.", C(255, 160, 170), C(220, 120, 130));
    line("OUT OF TIME OR OUT OF HEARTS = GAME OVER. HOW FAR CAN YOU GET?", C(255, 160, 170), C(220, 120, 130));
    textC(W / 2, y + 4, fmt("RIDE: %s", vehName(G.vehicle)), 2, C(120, 255, 200), C(60, 200, 150), a);
    if (fmodf(g_clock, 1.0f) < 0.7f) textC(W / 2, y + 26, "CLICK TO START", 2, C(255, 255, 255), C(255, 220, 120), a);
    textC(W / 2, H - 14, "ESC PAUSES", 1, C(170, 160, 200), C(130, 120, 160), a);
    if (INP.click && g_sceneT > 0.25f) { INP.click = false; setScene(SC_PLAY); }
    if (INP.esc) { musicStop(); setScene(SC_TITLE); }
}

static void scenePlay(float dt, float mdx, float mdy) {
    if (INP.key[VK_OEM_4]) { SV.sens = tmax(0.05f, SV.sens - 0.05f); saveWrite(); say(fmt("MOUSE SPEED %.2f", SV.sens).c_str()); }
    if (INP.key[VK_OEM_6]) { SV.sens = tmin(4.0f, SV.sens + 0.05f); saveWrite(); say(fmt("MOUSE SPEED %.2f", SV.sens).c_str()); }
    gameUpdate(dt, mdx, mdy);
    if (G.musicReq) { G.musicReq = false; runMusic(); }
    drawWorld(g_clock);
    applyShake();
    drawHUD(g_clock);
    if (G.failed && G.endT > 1.4f) { recordRun(); setScene(SC_FAIL); return; }
    if (G.failed) textC(W / 2, 100, G.failReason ? "TIME UP" : "WRECKED", 4, C(255, 90, 90), C(200, 40, 40));
    if (INP.esc) setScene(SC_PAUSE);
}

static void scenePause(float dt) {
    (void)dt;
    drawWorld(g_clock); drawHUD(g_clock);
    rectBlend(0, 0, W, H, C(10, 4, 20), 0.55f);
    panel(W / 2 - 110, 90, 220, 170);
    textC(W / 2, 104, "PAUSED", 3, C(255, 220, 80), C(255, 150, 40));
    if (button(30, W / 2 - 80, 140, 160, 26, "RESUME") || INP.esc) { setScene(SC_PLAY); return; }
    if (button(31, W / 2 - 80, 172, 160, 26, "RESTART")) { recordRun(); startRun(); return; }
    if (button(32, W / 2 - 80, 204, 160, 26, "QUIT RUN")) { musicStop(); recordRun(); setScene(SC_TITLE); }
}

static void sceneFail(float dt) {
    (void)dt;
    drawWorld(g_clock);
    rectBlend(0, 0, W, H, C(20, 4, 10), 0.55f);
    panel(W / 2 - 160, 56, 320, 240);
    textC(W / 2, 68, G.failReason ? "TIME UP" : "WRECKED", 3, C(255, 90, 90), C(200, 40, 40));
    textC(W / 2, 96, fmt("SCORE %d", G.score), 3, C(255, 220, 80), C(255, 150, 40));
    if (g_newBest && fmodf(g_clock, 0.6f) < 0.4f) textC(W / 2, 122, "NEW BEST!", 1, C(120, 255, 160), C(60, 200, 110));
    int y = 136, lx = W / 2 - 130, rx = W / 2 + 130;
    auto row = [&](const char* k, const std::string& v) { text(lx, y, k, 1, C(200, 190, 230), C(170, 160, 200)); textR(rx, y, v, 1, C(255, 255, 255), C(220, 220, 240)); y += 13; };
    row("REACHED", fmt("SECTION %d: %s", G.section + 1, G.sd.name));
    row("RIDE", vehName(G.vehicle));
    row("DISTANCE", fmt("%dM", (int)(G.pl.prog * SP / 10)));
    row("CHECKPOINTS", fmt("%d", G.cpNext));
    row("BOSSES BEATEN", fmt("%d", bossesBeaten()));
    row("GEMS", fmt("%d", G.gems));
    row("RUN TIME", fmtTime(G.time));
    textC(W / 2, y + 6, fmt("BEST: %d PTS, SECTION %d", SV.endlessScore, SV.endlessBest), 1, C(200, 190, 230), C(160, 150, 200));
    if (button(52, W / 2 - 125, 258, 120, 26, "AGAIN") || INP.key['R']) { startRun(); return; }
    if (button(53, W / 2 + 5, 258, 120, 26, "MENU") || INP.esc) { setScene(SC_TITLE); return; }
}

// one frame of the whole app; mdx/mdy are this frame's mouse motion in game pixels
static void appFrame(float dt, float mdx, float mdy) {
    g_clock += dt;
    g_hover = -1;
    int sc = g_scene;
    switch (g_scene) {
    case SC_TITLE: sceneTitle(dt); break;
    case SC_OPTIONS: sceneOptions(dt); break;
    case SC_READY: sceneReady(dt); break;
    case SC_PLAY: scenePlay(dt, mdx, mdy); break;
    case SC_PAUSE: scenePause(dt); break;
    case SC_FAIL: sceneFail(dt); break;
    }
    if (sc == g_scene) g_sceneT += dt;
    if (g_hover != g_hoverPrev && g_hover >= 0) sfx(SFX_HOVER);
    g_hoverPrev = g_hover;
    if (!wantCapture()) drawCursor();
}

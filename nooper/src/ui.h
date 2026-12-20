#pragma once
// Scenes: title, stage map, options, ready, play, pause, clear, fail. Immediate-mode buttons. Save file.

struct Input { float ax, ay, dx, dy; bool click, held, esc; bool key[256]; };
static Input INP;
static bool g_quitReq = false, g_fsReq = false, g_shots = false;

enum { SC_TITLE, SC_MAP, SC_OPTIONS, SC_READY, SC_PLAY, SC_PAUSE, SC_CLEAR, SC_FAIL };
static int g_scene = SC_TITLE;
static float g_sceneT = 0;
static float g_clock = 0;

struct SaveData {
    uint32_t magic; int ver; int unlocked; int medal[NSTAGES]; float best[NSTAGES];
    int endlessBest, endlessScore; float sens; int music, sfxOn, fullscreen;
};
static SaveData SV;
static char g_savePath[MAX_PATH] = "nooper.sav";
static void saveDefaults() {
    memset(&SV, 0, sizeof SV); SV.magic = 0x4E4F4F50; SV.ver = 2; SV.unlocked = 1; SV.sens = 1.0f; SV.music = 1; SV.sfxOn = 1;
}
static void saveLoad() {
    saveDefaults();
    FILE* f = fopen(g_savePath, "rb"); if (!f) return;
    SaveData d; size_t n = fread(&d, 1, sizeof d, f); fclose(f);
    // version 1 stored raw-mouse sensitivity; from version 2 it is a multiplier on the Windows cursor speed
    if (n == sizeof d && d.magic == 0x4E4F4F50 && (d.ver == 1 || d.ver == 2)) { SV = d; if (d.ver == 1) { SV.sens = 1.0f; SV.ver = 2; } }
    SV.sens = tclamp(SV.sens, 0.05f, 4.0f); SV.unlocked = tclamp(SV.unlocked, 1, NSTAGES);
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
static const char* MEDAL_NAMES[4] = { "", "BRONZE", "SILVER", "GOLD" };
static uint32_t medalCol(int m) { return m == 3 ? C(255, 210, 50) : m == 2 ? C(210, 220, 235) : m == 1 ? C(220, 130, 60) : C(80, 70, 90); }
static void drawMedal(float x, float y, int m, float r = 6) {
    if (m <= 0) { ring(x, y, r, 1, C(90, 80, 100)); return; }
    circleFill(x, y + 1, r, shade(medalCol(m), 0.6f)); circleFill(x, y, r, medalCol(m)); circleFill(x - r * 0.3f, y - r * 0.3f, r * 0.4f, mixc(medalCol(m), C(255, 255, 255), 0.5f));
}

// ---- flow ----
static void stageMusic() {
    if (G.sd.boss) musicPlay(G.sd.seed, 150, 40 + G.sd.world * 2, 2);
    else musicPlay(G.sd.seed, 124 + G.sd.world * 8 + (G.endless ? tmin(20, G.endlessLevel) : G.stage % 4 * 2), 45 + G.sd.world * 2 - G.stage % 3, G.sd.world % 2);
}
static void startStage(int i) { gameStart(CAMPAIGN[i], i, false, 0, 0, 0); stageMusic(); setScene(SC_READY); }
static void startEndless(int lvl, int hearts, int score) { gameStart(endlessStage(lvl), -1, true, lvl, hearts, score); stageMusic(); setScene(SC_READY); }
static void retryStage() {
    if (G.endless) startEndless(1, 0, 0); else startStage(G.stage);
}

// title demo
static int g_demoSeed = 3;
static void demoStart() {
    StageDef d = endlessStage(5 + g_demoSeed % 7); d.boss = 0; d.morph = 0.5f; d.laps = 99; d.timeLimit = 999; d.chaser = 0; d.turrets = 0;
    d.world = g_demoSeed % 3; d.seed = 9000 + g_demoSeed;
    gameStart(d, 0, false, 0, 0, 0);
    G.bot = true; G.invincible = true; G.countdown = 0; G.started = true;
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
    textC(W / 2, ly + 7 * sc + 12, "STEER WITH YOUR MOUSE. THE ROAD IS BUILT AS YOU GO.", 1, C(230, 220, 255), C(180, 160, 220));
    int bx = W / 2 - 90, by = 170;
    if (button(1, bx, by, 180, 26, "CAMPAIGN")) setScene(SC_MAP);
    bool endlessOpen = SV.unlocked >= 5;
    if (button(2, bx, by + 32, 180, 26, endlessOpen ? "ENDLESS" : "ENDLESS (LOCKED)", true, endlessOpen ? 2 : 1)) {
        if (endlessOpen) startEndless(1, 0, 0); else sfx(SFX_FAIL);
    }
    if (button(3, bx, by + 64, 180, 26, "OPTIONS")) setScene(SC_OPTIONS);
    if (button(4, bx, by + 96, 180, 26, "QUIT")) g_quitReq = true;
    if (!endlessOpen && INP.ax >= bx && INP.ax < bx + 180 && INP.ay >= by + 32 && INP.ay < by + 58) textC(W / 2, by + 128, "BEAT GEARHEART (STAGE 4) TO OPEN ENDLESS", 1, C(255, 160, 160), C(220, 100, 100));
    if (SV.endlessBest > 0) textC(W / 2, H - 22, fmt("ENDLESS BEST: %d LEVELS CLEARED, %d PTS", SV.endlessBest, SV.endlessScore), 1, C(200, 190, 230), C(160, 150, 200));
    textR(W - 6, H - 10, "F11 FULLSCREEN", 1, C(140, 130, 170), C(110, 100, 140));
    if (INP.esc) g_quitReq = true;
}

static void nodePos(int i, int& x, int& y) {
    x = 62 + i * 47; y = 150 + (int)(sinf(i * 0.95f + 0.4f) * 52);
}
static void sceneMap(float dt) {
    (void)dt;
    if (g_sceneT == 0) musicPlay(77, 116, 45, 1);
    // world bands
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        int w = x < 62 + 4 * 47 - 24 ? 0 : x < 62 + 8 * 47 - 24 ? 1 : 2;
        uint32_t c = w == 0 ? C(52, 104, 48) : w == 1 ? C(168, 128, 78) : C(26, 12, 44);
        uint32_t h = hash2(x, y);
        FB[y * W + x] = shade(c, 0.9f + (h & 15) * 0.01f);
    }
    for (int w = 0; w < 3; w++) {
        textC(62 + w * 188 + 70, 30, WORLD_NAMES[w], 2, C(255, 255, 255), C(220, 210, 240));
        int vx = 62 + w * 188 + 70;
        static const char* RIDES[3] = { "BIKE, THEN A CAR", "TRUCK, THEN A BUS", "SEMI, THEN ROAD TRAINS" };
        textC(vx, 50, RIDES[w], 1, C(120, 255, 200), C(60, 200, 150));
        // the two rides of this world, parked side by side
        for (int k = 0; k < 2; k++) {
            int v = (w == 2 && k == 1) ? CAMPAIGN[NSTAGES - 1].veh : CAMPAIGN[w * 4 + k * 2].veh;
            float len = 0; for (int j = 0; j < vehJoints(v); j++) len += vehJointLen(v, j);
            drawVehiclePreview(v, vx + len * 0.5f + 3, 64.0f + k * 12, 0, g_clock, v <= 1 ? 1.5f : 1.0f);
        }
    }
    textC(W / 2, 8, "PICK A STAGE", 1, C(255, 220, 80), C(255, 150, 40));
    // road between nodes
    for (int i = 0; i + 1 < NSTAGES; i++) {
        int x0, y0, x1, y1; nodePos(i, x0, y0); nodePos(i + 1, x1, y1);
        lineThick((float)x0 + 2, (float)y0 + 3, (float)x1 + 2, (float)y1 + 3, 9, C(0, 0, 0), 0.3f);
        lineThick((float)x0, (float)y0, (float)x1, (float)y1, 9, i + 1 < SV.unlocked ? C(80, 82, 92) : C(60, 56, 66));
        lineThick((float)x0, (float)y0, (float)x1, (float)y1, 1, C(230, 230, 230), 0.5f);
    }
    int hoverStage = -1;
    for (int i = 0; i < NSTAGES; i++) {
        int x, y; nodePos(i, x, y);
        bool open = i < SV.unlocked, boss = CAMPAIGN[i].boss != 0;
        float r = boss ? 14.0f : 10.0f;
        float dx = INP.ax - x, dy = INP.ay - y;
        bool hov = dx * dx + dy * dy < (r + 3) * (r + 3);
        if (hov) { hoverStage = i; g_hover = 100 + i; }
        circleBlend(x + 3.0f, y + 3.0f, r, C(0, 0, 0), 0.4f);
        uint32_t c = !open ? C(70, 64, 80) : boss ? C(220, 50, 70) : C(255, 200, 40);
        if (hov && open) c = C(255, 255, 255);
        circleFill((float)x, (float)y, r + 2, C(16, 10, 20)); circleFill((float)x, (float)y, r, c);
        circleFill(x - r * 0.3f, y - r * 0.35f, r * 0.35f, mixc(c, C(255, 255, 255), 0.5f));
        std::string n = boss ? "!" : fmt("%d", i + 1);
        if (!open) n = "-";
        int sc = boss ? 2 : 1;
        textRaw(x - textW(n, sc) / 2 + 1, y - 7 * sc / 2, n.c_str(), sc, C(40, 20, 20), C(70, 30, 30), 0, 1, 1);
        if (open && SV.medal[i]) drawMedal(x + r * 0.8f, y + r * 0.8f, SV.medal[i], 4);
        if (open && i == SV.unlocked - 1 && fmodf(g_clock, 1.0f) < 0.6f) textC(x, y - (int)r - 14, "NEXT", 1, C(255, 255, 255), C(255, 220, 120));
    }
    // info
    panel(140, 250, 360, 74);
    int si = hoverStage >= 0 ? hoverStage : tmin(SV.unlocked - 1, NSTAGES - 1);
    const StageDef& d = CAMPAIGN[si];
    text(152, 260, fmt("%d. %s", si + 1, d.name), 2, C(255, 220, 80), C(255, 150, 40));
    if (d.boss) text(152, 280, fmt("BOSS FIGHT. GRAB CORES TO HIT IT. %d SECONDS.", (int)d.timeLimit), 1, C(255, 140, 150), C(230, 100, 110));
    else text(152, 280, fmt("%d CHECKPOINTS TO THE FINISH, EACH ONE ADDS TIME", d.laps * 3 - 1), 1, C(230, 230, 255), C(190, 190, 230));
    std::string feats;
    if (d.crawlers) feats += "CRAWLERS  "; if (d.spinners) feats += "SPINNERS  "; if (d.gates) feats += "GATES  "; if (d.pulsers) feats += "PULSERS  ";
    if (d.cones) feats += "CONES  "; if (d.turrets) feats += "TURRETS  "; if (d.chaser > 0) feats += "CHASERS  "; if (d.shuffle) feats += "RESHAPES";
    if (!d.boss) text(152, 291, feats.empty() ? "A GENTLE WARM-UP" : feats, 1, C(200, 190, 230), C(160, 150, 200));
    {
        std::string ride = fmt("RIDE: %s", vehName(d.veh));
        text(152, 305, ride, 1, C(120, 255, 200), C(60, 200, 150));
        float len = 0; for (int j = 0; j < vehJoints(d.veh); j++) len += vehJointLen(d.veh, j);
        drawVehiclePreview(d.veh, 152 + textW(ride, 1) + 14 + len, 309, 0, g_clock, d.veh <= 1 ? 1.4f : 1.0f);
    }
    if (si < SV.unlocked) {
        if (SV.medal[si]) { drawMedal(470, 266, SV.medal[si], 7); textR(460, 300, fmt("BEST %s LEFT", fmtTime(SV.best[si]).c_str()), 1, C(255, 255, 255), C(200, 200, 220)); }
        if (hoverStage < 0) textR(490, 310, "CLICK A STAGE", 1, C(180, 170, 210), C(140, 130, 170));
    } else textR(490, 310, "LOCKED", 1, C(255, 120, 120), C(200, 80, 80));
    if (hoverStage >= 0 && INP.click) {
        INP.click = false;
        if (hoverStage < SV.unlocked) { sfx(SFX_CLICK); startStage(hoverStage); return; }
        sfx(SFX_FAIL);
    }
    if (button(10, 10, H - 34, 90, 24, "BACK") || INP.esc) setScene(SC_TITLE);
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
    textC(W / 2, 252, "[ AND ] ALSO CHANGE IT DURING A RACE", 1, C(190, 180, 220), C(150, 140, 190));
    if (button(25, W / 2 - 50, 274, 100, 24, "BACK") || INP.esc) setScene(SC_TITLE);
}

static void sceneReady(float dt) {
    (void)dt;
    drawWorld(g_clock);
    drawHUD(g_clock);
    float a = tmin(1.0f, g_sceneT * 4);
    rectBlend(0, 0, W, H, C(10, 4, 20), 0.35f * a);
    rectBlend(W / 2 - 200, 104, 400, 152, C(10, 4, 20), 0.6f * a);
    std::string head = G.endless ? fmt("ENDLESS LEVEL %d", G.endlessLevel) : fmt("STAGE %d", G.stage + 1);
    textC(W / 2, 112, head, 2, C(255, 220, 80), C(255, 150, 40), a);
    textC(W / 2, 132, G.sd.name, 4, C(255, 255, 255), C(210, 200, 240), a);
    std::string info = G.sd.boss ? fmt("GRAB THE GLOWING CORES TO HIT THE BOSS. %d SECONDS", (int)G.sd.timeLimit) : fmt("DRIVE ANYWHERE. HIT %d CHECKPOINTS FOR TIME, THEN THE FINISH", G.cpCount - 1);
    textC(W / 2, 172, info, 1, C(230, 230, 255), C(190, 190, 230), a);
    textC(W / 2, 184, "THE ROAD IS FAST, OFF ROAD IS SLOW. ENEMIES AND SHOTS COST A HEART", 1, C(255, 160, 170), C(220, 120, 130), a);
    // did the ride just get bigger?
    int prevVeh = G.endless ? endlessVeh(tmax(1, G.endlessLevel - 1)) : G.stage > 0 ? CAMPAIGN[G.stage - 1].veh : G.vehicle;
    bool upgrade = G.vehicle > prevVeh && (G.endless ? G.endlessLevel > 1 : G.stage > 0);
    std::string vn = fmt(upgrade ? "UPGRADE! NEW RIDE: %s" : "RIDE: %s", vehName(G.vehicle));
    textC(W / 2, 198, vn, 2, upgrade ? C(255, 255, 120) : C(120, 255, 200), upgrade ? C(255, 180, 40) : C(60, 200, 150), a);
    textC(W / 2, 215, vehTip(G.vehicle), 1, C(200, 255, 230), C(150, 220, 190), a);
    if (G.nj > 0) textC(W / 2, 225, "ONLY THE CAB GETS HIT. THE REST JUST HAS TO CLEAR THE SCENERY", 1, C(200, 255, 230), C(150, 220, 190), a);
    if (fmodf(g_clock, 1.0f) < 0.7f) textC(W / 2, 238, "CLICK TO START", 2, C(255, 255, 255), C(255, 220, 120), a);
    textC(W / 2, H - 14, "ESC PAUSES", 1, C(170, 160, 200), C(130, 120, 160), a);
    if (INP.click && g_sceneT > 0.25f) { INP.click = false; setScene(SC_PLAY); }
    if (INP.esc) { musicStop(); setScene(G.endless ? SC_TITLE : SC_MAP); }
}

static void recordClear() {
    if (G.endless) return;
    int i = G.stage;
    if (G.medal > SV.medal[i]) SV.medal[i] = G.medal;
    if (G.timeLeft > SV.best[i]) SV.best[i] = G.timeLeft;
    if (i + 1 < NSTAGES && SV.unlocked < i + 2) SV.unlocked = i + 2;
    if (i + 1 >= NSTAGES) SV.unlocked = NSTAGES;
    saveWrite();
}
static void recordEndless() {
    if (!G.endless) return;
    int lvl = G.endlessLevel - 1, sc = G.runScore + G.score;
    if (lvl > SV.endlessBest) SV.endlessBest = lvl;
    if (sc > SV.endlessScore) SV.endlessScore = sc;
    saveWrite();
}

static void scenePlay(float dt, float mdx, float mdy) {
    if (INP.key[VK_OEM_4]) { SV.sens = tmax(0.05f, SV.sens - 0.05f); saveWrite(); say(fmt("MOUSE SPEED %.2f", SV.sens).c_str()); }
    if (INP.key[VK_OEM_6]) { SV.sens = tmin(4.0f, SV.sens + 0.05f); saveWrite(); say(fmt("MOUSE SPEED %.2f", SV.sens).c_str()); }
    gameUpdate(dt, mdx, mdy);
    drawWorld(g_clock);
    applyShake();
    drawHUD(g_clock);
    if (G.cleared && G.endT > 1.6f) { finalizeClear(); recordClear(); setScene(SC_CLEAR); return; }
    if (G.failed && G.endT > 1.4f) { recordEndless(); setScene(SC_FAIL); return; }
    if (G.cleared && G.endT < 1.6f) textC(W / 2, 100, G.sd.boss ? "BOSS DOWN!" : "FINISH!", 4, C(255, 255, 255), C(255, 220, 80));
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
    if (button(31, W / 2 - 80, 172, 160, 26, "RETRY")) { retryStage(); return; }
    if (button(32, W / 2 - 80, 204, 160, 26, G.endless ? "END RUN" : "STAGE MAP")) {
        musicStop();
        if (G.endless) { recordEndless(); setScene(SC_TITLE); } else setScene(SC_MAP);
    }
}

static void sceneClear(float dt) {
    (void)dt;
    drawWorld(g_clock);
    rectBlend(0, 0, W, H, C(10, 4, 20), 0.5f);
    panel(W / 2 - 150, 50, 300, 262);
    bool last = !G.endless && G.stage == NSTAGES - 1;
    textC(W / 2, 62, G.endless ? fmt("LEVEL %d CLEAR", G.endlessLevel) : std::string(G.sd.boss ? "BOSS DEFEATED" : "STAGE CLEAR"), 3, C(255, 220, 80), C(255, 150, 40));
    textC(W / 2, 90, G.sd.name, 2, C(255, 255, 255), C(210, 200, 240));
    int y = 114, lx = W / 2 - 120, rx = W / 2 + 120;
    auto row = [&](const char* k, const std::string& v) { text(lx, y, k, 1, C(200, 190, 230), C(170, 160, 200)); textR(rx, y, v, 1, C(255, 255, 255), C(220, 220, 240)); y += 13; };
    row("TIME LEFT", fmtTime(G.timeLeft));
    row("GEMS", fmt("%d", G.gems));
    row("TIME BONUS", fmt("+%d", G.bonusTime));
    row("HEART BONUS", fmt("+%d", G.bonusHearts));
    row("HITS TAKEN", fmt("%d", G.pl.hits));
    row(G.endless ? "RUN SCORE" : "SCORE", fmt("%d", G.endless ? G.runScore + G.score : G.score));
    if (!G.endless) {
        float pop = tmin(1.0f, g_sceneT * 3);
        drawMedal((float)W / 2 - 40, (float)y + 14, G.medal, 10 * pop);
        text(W / 2 - 24, y + 10, MEDAL_NAMES[G.medal], 2, medalCol(G.medal), shade(medalCol(G.medal), 0.7f));
        y += 30;
    }
    if (last) { textC(W / 2, y + 2, "YOU BEAT THE KING. ENDLESS MODE IS OPEN!", 1, C(120, 255, 160), C(60, 200, 110)); }
    else if (!G.endless && G.stage == 3) { textC(W / 2, y + 2, "ENDLESS MODE IS NOW OPEN", 1, C(120, 255, 160), C(60, 200, 110)); }
    int by = 274;
    if (G.endless) {
        if (button(40, W / 2 - 135, by, 130, 26, "NEXT")) { startEndless(G.endlessLevel + 1, G.hearts, G.runScore + G.score); return; }
        if (button(41, W / 2 + 5, by, 130, 26, "END RUN")) { G.endlessLevel++; recordEndless(); setScene(SC_TITLE); return; }
    } else {
        if (button(42, W / 2 - 140, by, 90, 26, last ? "MAP" : "NEXT")) { if (last) setScene(SC_MAP); else startStage(G.stage + 1); return; }
        if (button(43, W / 2 - 45, by, 90, 26, "RETRY")) { startStage(G.stage); return; }
        if (button(44, W / 2 + 50, by, 90, 26, "MAP")) { setScene(SC_MAP); return; }
    }
    if (INP.esc) setScene(G.endless ? SC_TITLE : SC_MAP);
}

static void sceneFail(float dt) {
    (void)dt;
    drawWorld(g_clock);
    rectBlend(0, 0, W, H, C(20, 4, 10), 0.55f);
    panel(W / 2 - 140, 80, 280, 190);
    if (G.endless) {
        textC(W / 2, 94, "RUN OVER", 3, C(255, 90, 90), C(200, 40, 40));
        textC(W / 2, 126, fmt("REACHED LEVEL %d", G.endlessLevel), 2, C(255, 255, 255), C(220, 210, 240));
        textC(W / 2, 148, fmt("SCORE %d", G.runScore + G.score), 2, C(255, 220, 80), C(255, 150, 40));
        textC(W / 2, 172, fmt("BEST: %d LEVELS CLEARED, %d PTS", SV.endlessBest, SV.endlessScore), 1, C(200, 190, 230), C(160, 150, 200));
        if (button(50, W / 2 - 125, 228, 120, 26, "AGAIN")) { startEndless(1, 0, 0); return; }
        if (button(51, W / 2 + 5, 228, 120, 26, "MENU") || INP.esc) { setScene(SC_TITLE); return; }
    } else {
        textC(W / 2, 94, G.failReason ? "TIME UP" : "WRECKED", 3, C(255, 90, 90), C(200, 40, 40));
        textC(W / 2, 128, G.sd.name, 2, C(255, 255, 255), C(220, 210, 240));
        std::string hint = G.failReason ? "GRAB A CLOCK PERK OR CUT THE CORNERS" : G.sd.boss ? "WATCH THE TELEGRAPHS AND KEEP MOVING" : "SLOW DOWN IN THE TIGHT BENDS";
        textC(W / 2, 160, hint, 1, C(200, 190, 230), C(160, 150, 200));
        if (!G.sd.boss) textC(W / 2, 176, fmt("MADE IT THROUGH %d OF %d CHECKPOINTS", G.cpNext, G.cpCount - 1), 1, C(255, 220, 80), C(255, 150, 40));
        else textC(W / 2, 176, fmt("BOSS HP LEFT %d OF %d", (int)G.boss.hp, (int)G.boss.maxhp), 1, C(255, 220, 80), C(255, 150, 40));
        if (button(52, W / 2 - 125, 228, 120, 26, "RETRY") || INP.key['R']) { startStage(G.stage); return; }
        if (button(53, W / 2 + 5, 228, 120, 26, "MAP") || INP.esc) { setScene(SC_MAP); return; }
    }
}

// one frame of the whole app; mdx/mdy are this frame's mouse motion in game pixels
static void appFrame(float dt, float mdx, float mdy) {
    g_clock += dt;
    g_hover = -1;
    int sc = g_scene;
    switch (g_scene) {
    case SC_TITLE: sceneTitle(dt); break;
    case SC_MAP: sceneMap(dt); break;
    case SC_OPTIONS: sceneOptions(dt); break;
    case SC_READY: sceneReady(dt); break;
    case SC_PLAY: scenePlay(dt, mdx, mdy); break;
    case SC_PAUSE: scenePause(dt); break;
    case SC_CLEAR: sceneClear(dt); break;
    case SC_FAIL: sceneFail(dt); break;
    }
    if (sc == g_scene) g_sceneT += dt;
    if (g_hover != g_hoverPrev && g_hover >= 0) sfx(SFX_HOVER);
    g_hoverPrev = g_hover;
    if (!wantCapture()) drawCursor();
}

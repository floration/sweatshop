// Sean Goochie's Pro Grappler 2 - first-person PSX-style skate/grind game.
// Raw C++17 + Vulkan 1.3 (vulkan-1.dll loaded at runtime), Win32 window/input. No external libraries.
// Scene renders at 428x240, UI at 640x360, both composited (nearest) onto the window.
#include "player.h"

// ---------------------------------------------------------------- save / career progress
static char g_savePath[MAX_PATH];
static int g_goals[NLEV], g_bestRun[NLEV], g_cash = 0;
static bool g_showDebug = false, g_shotMode = false;
static void saveGame() {
    if (g_shotMode) return;
    FILE* f = fopen(g_savePath, "w"); if (!f) return;
    fprintf(f, "cash=%d\ndebug=%d\n", g_cash, g_showDebug ? 1 : 0);
    for (int i = 0; i < NLEV; i++) fprintf(f, "goals%d=%d\nbest%d=%d\n", i, g_goals[i], i, g_bestRun[i]);
    for (int i = 0; i < U_COUNT; i++) fprintf(f, "up_%s=%d\n", upName[i], g_up[i]);
    for (int i = 0; i < X_COUNT; i++) fprintf(f, "extra%d=%d\n", i, g_extra[i] ? 1 : 0);
    fclose(f);
}
static void loadGame() {
    FILE* f = fopen(g_savePath, "r"); if (!f) return; char line[128];
    while (fgets(line, sizeof line, f)) {
        char* eq = strchr(line, '='); if (!eq) continue; *eq = 0; int v = atoi(eq + 1), i = 0;
        if (!strcmp(line, "cash")) g_cash = v;
        else if (!strcmp(line, "debug")) g_showDebug = v != 0;
        else if (sscanf(line, "goals%d", &i) == 1 && i >= 0 && i < NLEV) g_goals[i] = v;
        else if (sscanf(line, "best%d", &i) == 1 && i >= 0 && i < NLEV) g_bestRun[i] = v;
        else if (!strncmp(line, "up_", 3)) { for (int u = 0; u < U_COUNT; u++) if (!strcmp(line + 3, upName[u])) g_up[u] = std::min(v, UP_MAX); }
        else if (sscanf(line, "up%d", &i) == 1 && i >= 0 && i < 4) { static const int legacy[4] = { U_SPEED, U_JUMP, U_SPIN, U_BALANCE }; g_up[legacy[i]] = std::min(v, UP_MAX); }   // old saves
        else if (sscanf(line, "extra%d", &i) == 1 && i >= 0 && i < X_COUNT) g_extra[i] = v != 0;
    }
    fclose(f);
}
static int bits5(int m) { int n = 0; for (int k = 0; k < 5; k++) n += (m >> k) & 1; return n; }
static int totalGoals() { int n = 0; for (int i = 0; i < NLEV; i++) n += bits5(g_goals[i]); return n; }
static bool levelUnlocked(int i) { return totalGoals() >= g_lv[i].need; }
static const int FREESTYLE_NEED = 3, EXTRAS_NEED = 12;

// ---------------------------------------------------------------- game states
enum { S_MENU, S_OPTIONS, S_EXTRAS, S_SELECT, S_SHOP, S_PLAY, S_PAUSE, S_RESULTS };
static int g_state = S_MENU, g_menuSel = 0, g_optSel = 0, g_extSel = 0, g_selItem = 0, g_shopSel = 0, g_pauseSel = 0;
static bool g_careerMode = true, g_resetArmed = false;
static char g_msg[96]; static float g_msgT = 0;
static void flashMsg(const char* fmt, ...) { va_list a; va_start(a, fmt); vsnprintf(g_msg, sizeof g_msg, fmt, a); va_end(a); g_msgT = 2.5f; }

static bool g_tabShot = false;   // screenshot tour: show the TAB objectives
static bool g_freeCam = false; static V3 g_fcPos; static float g_fcYaw = 0, g_fcPitch = 0;
struct Run { bool career, ending; float timeLeft, endT; bool letters[5]; bool newGoal[5]; int cash; } R;
static const float RUN_TIME = 120.0f;
static char g_goalFlash[64]; static float g_goalFlashT = 0;
static void startRun(int level, bool career) {
    g_cur = level; respawn(); g_freeCam = false; g_score = 0; g_best = 0; g_lastSpin = 0; g_popupT = 0; R = Run(); R.career = career; R.timeLeft = RUN_TIME; g_state = S_PLAY;
}
static void finishRun() {
    bankCombo(); g_bestRun[g_cur] = std::max(g_bestRun[g_cur], g_score); saveGame(); g_state = S_RESULTS;
}
static void checkGoals() {
    Level& L = g_lv[g_cur]; bool allLetters = true; for (int k = 0; k < 5; k++) allLetters &= R.letters[k];
    for (int k = 0; k < 5; k++) {
        if ((g_goals[g_cur] >> k) & 1) continue;
        const Goal& g = L.goals[k]; bool done = false;
        switch (g.type) {
        case G_SCORE: done = g_score >= g.v; break;
        case G_COMBO: done = C.mult >= g.v; break;
        case G_SPIN: done = g_lastSpin >= g.v; break;
        case G_GRIND: done = P.st == ST_GRIND && P.gdist >= g.v; break;
        case G_WALL: done = P.st == ST_WALL && P.wtime >= g.v; break;
        case G_SKATE: done = allLetters; break;
        }
        if (!done) continue;
        g_goals[g_cur] |= 1 << k; g_cash += g.cash; R.cash += g.cash; R.newGoal[k] = true;
        snprintf(g_goalFlash, sizeof g_goalFlash, "GOAL! %s  +$%d", g.label, g.cash); g_goalFlashT = 3.0f; saveGame();
    }
}

// ---------------------------------------------------------------- level select layout
enum { ITEM_SHOP = NLEV, ITEM_BACK = NLEV + 1, NITEMS = NLEV + 2 };
static V3 itemPos(int i) { return i < NLEV ? v3(g_lv[i].mapX, 0, g_lv[i].mapZ) : i == ITEM_SHOP ? v3(-31, 0, -15) : v3(10, 0, -21); }
static WorldPC mapCam() { return camOrtho(v3(0, 0, 2), 0, -50 * PI / 180, 22, (float)SW / SH); }
static int navPick(int cur, float dx, float dy) {
    WorldPC pc = mapCam(); float px[NITEMS], py[NITEMS];
    for (int i = 0; i < NITEMS; i++) projectUI(pc, itemPos(i), px[i], py[i]);
    int best = cur; float bc = 1e9f;
    for (int j = 0; j < NITEMS; j++) {
        if (j == cur) continue; float ex = px[j] - px[cur], ey = py[j] - py[cur], along = ex * dx + ey * dy; if (along < 4) continue;
        float cost = along + fabsf(ex * dy - ey * dx) * 2; if (cost < bc) { bc = cost; best = j; }
    }
    return best;
}
// UI-space preview window and its matching 428x240 scene rectangle
static const int PVX = 296, PVY = 35, PVW = 124, PVH = 69;
static float uiX(int sx) { return sx * (float)UIW / SW; }
static float uiY(int sy) { return sy * (float)UIH / SH; }

// ---------------------------------------------------------------- scenes (3D)
static void levelGeometry(V3 center, float radius, float time, int highlight) {
    static std::vector<Obj> vis; static std::vector<Rail> visRails;
    gather(center.x, center.z, std::min(8, (int)ceilf((radius + 16) / CELL)), vis, visRails);
    for (auto& o : vis) { if (len(v3(o.cx - center.x, 0, o.cz - center.z)) - std::max(o.hl, o.hw) > radius + 2) continue; objMesh(o, highlight, time); }
    for (auto& rl : visRails) {
        float dmin = 1e9f; for (size_t i = 0; i < rl.p.size(); i += 4) dmin = std::min(dmin, len(flat(rl.p[i] - center)));
        if (dmin < radius + 6) railMesh(rl, highlight, time);
    }
}
static void menuScene(float time) {
    V3 c = g_lv[g_cur].center + v3(0, 2, 0); float a = time * 0.06f;
    V3 eye = c + v3(sinf(a) * 36, 12, cosf(a) * 36), d = c - eye;
    WorldPC pc = camPersp(eye, headingOf(d), atan2f(d.y, len(flat(d))), 0, 60, 18, 70, (float)SW / SH);
    beginSeg(pc); groundMesh(c, 72); flatDone(); levelGeometry(c, 72, time, -1); endSeg();
}
static WorldPC g_mapPC;
static void selectScene(float time) {
    g_mapPC = mapCam();
    beginSeg(g_mapPC);
    g_wv.insert(g_wv.end(), g_mapMesh.begin(), g_mapMesh.end());
    { float pulse = 0.7f + 0.3f * sinf(time * 6); ringMesh(itemPos(g_selItem) + v3(0, 0.06f, 0), 3.6f, 4.4f, v3(1.0f, 0.8f, 0.15f) * pulse); }
    flatDone();
    for (int i = 0; i < NITEMS; i++) {
        bool sel = i == g_selItem; V3 b = itemPos(i);
        float bob = sel ? 0.5f + 0.4f * sinf(time * 4) : 0, yaw = sel ? 0.3f * sinf(time * 2) : 0.08f * sinf(time * 0.7f + i);
        V3 base = b + v3(0, bob, 0);
        if (i < NLEV) tvMesh(base, yaw, 0.9f, !levelUnlocked(i), g_lv[i].tint, time, i * 17 + 3);
        else if (i == ITEM_SHOP) shopMesh(base, yaw, 0.9f);
        else backSignMesh(base, yaw, 0.9f);
    }
    endSeg();
    // the preview window on the right
    float asp = (float)PVW / PVH; int it = g_selItem;
    if (it < NLEV && levelUnlocked(it)) {
        int keep = g_cur; g_cur = it; V3 c = g_lv[it].center;
        beginSeg(camOrtho(c + v3(0, 4, 0), time * 0.25f, -38 * PI / 180, 30, asp), PVX, PVY, PVW, PVH, true, v3(0.33f, 0.4f, 0.46f));
        groundMesh(c, 44); flatDone(); levelGeometry(c, 46, time, -1); endSeg(); g_cur = keep;
    } else if (it == ITEM_SHOP) {
        beginSeg(camOrtho(v3(0, 3, 0), time * 0.5f, -25 * PI / 180, 5, asp), PVX, PVY, PVW, PVH, true, v3(0.33f, 0.4f, 0.46f));
        shopMesh(v3(0, 0, 0), 0, 1.0f); endSeg();
    } else if (it == ITEM_BACK) {
        beginSeg(camOrtho(v3(0, 4, 0), time * 0.5f, -10 * PI / 180, 5, asp), PVX, PVY, PVW, PVH, true, v3(0.33f, 0.4f, 0.46f));
        backSignMesh(v3(0, 0, 0), 0, 1.0f); endSeg();
    } else {   // locked: a screenful of static
        beginSeg(camIdentity(), PVX, PVY, PVW, PVH, true, v3(0, 0, 0));
        g_uo = hashf((int)(time * 30), 9, 1) * 7; g_vo = hashf((int)(time * 30), 9, 2) * 7;
        quad(v3(-1, -1, 0.5f), v3(2, 0, 0), v3(0, 2, 0), 1.2f, T_STATIC, v3(1, 1, 1), 0.45f + 0.1f * hashf((int)(time * 20), 9, 3), 1.0f);
        g_uo = g_vo = 0; endSeg();
    }
}
// F2 free camera: fly around without the skater (physics and the career timer pause)
static void toggleFreeCam() {
    g_freeCam = !g_freeCam;
    if (g_freeCam) { g_fcPos = P.p + v3(0, EYE - P.dip, 0) + P.camOff; g_fcYaw = P.yaw + P.yawOff; g_fcPitch = P.pitch; }
}
static void updateFreeCam(float dt) {
    static POINT lastM; static bool dragging = false; POINT m; GetCursorPos(&m);
    bool rmb = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) && GetForegroundWindow() == g_hwnd;
    if (rmb && dragging) { g_fcYaw += (m.x - lastM.x) * 0.004f; g_fcPitch -= (m.y - lastM.y) * 0.004f; }
    dragging = rmb; lastM = m;
    float look = 1.8f * dt;
    if (g_down[VK_LEFT]) g_fcYaw -= look; if (g_down[VK_RIGHT]) g_fcYaw += look;
    if (g_down[VK_UP]) g_fcPitch += look; if (g_down[VK_DOWN]) g_fcPitch -= look;
    g_fcPitch = clampf(g_fcPitch, -1.5f, 1.5f);
    float sp = (g_down[VK_SHIFT] ? 30.0f : 8.0f) * dt, cp = cosf(g_fcPitch);
    V3 f = v3(sinf(g_fcYaw) * cp, sinf(g_fcPitch), cosf(g_fcYaw) * cp), r = rightOf(g_fcYaw);
    if (g_down['W']) g_fcPos = g_fcPos + f * sp; if (g_down['S']) g_fcPos = g_fcPos - f * sp;
    if (g_down['D']) g_fcPos = g_fcPos + r * sp; if (g_down['A']) g_fcPos = g_fcPos - r * sp;
    if (g_down['E'] || g_down[VK_SPACE]) g_fcPos.y += sp; if (g_down['Q'] || g_down[VK_CONTROL]) g_fcPos.y -= sp;
    g_fcPos.y = std::max(g_fcPos.y, 0.1f);
}
static void playScene(float time) {
    V3 eye = P.p + v3(0, EYE - P.dip, 0) + P.camOff; float fogFar = PV(P_FOGFAR);
    if (g_freeCam) { eye = g_fcPos; beginSeg(camPersp(eye, g_fcYaw, g_fcPitch, 0, PV(P_FOV), PV(P_FOGNEAR), fogFar, (float)SW / SH)); }
    else beginSeg(camPersp(eye, P.yaw + P.yawOff, P.pitch, P.roll, PV(P_FOV), PV(P_FOGNEAR), fogFar, (float)SW / SH));
    groundMesh(eye, fogFar + 2); flatDone(); levelGeometry(eye, fogFar, time, g_candidate);
    if (g_cur == TESTLV) testCubeMesh(v3(0, 3.5f, 8), 1.5f, time);
    if (R.career) for (int k = 0; k < 5; k++) if (!R.letters[k]) {
        V3 lp = g_lv[g_cur].letters[k] + v3(0, 0.15f * sinf(time * 3 + k), 0);
        if (len(lp - eye) < fogFar + 2) voxelLetter("SKATE"[k], lp, time * 2.0f + k, 0.13f, v3(1.0f, 0.85f, 0.15f) * (0.85f + 0.15f * sinf(time * 8)));
    }
    endSeg();
}

// ---------------------------------------------------------------- UI screens
static u32 selCol(bool sel, bool locked = false) { return locked ? 0x707070ff : sel ? 0xffd030ff : 0xe0e0e0ff; }
static void drawMainMenu(float time) {
    uiText(24, 22, "SEAN GOOCHIE'S", 0xffd030ff, 2);
    uiText(24, 48, "PRO GRAPPLER 2", 0xffffffff, 4);
    static const char* items[6] = { "CAREER", "FREESTYLE", "EXTRAS", "OPTIONS", "TEST LEVEL", "EXIT" };
    int tg = totalGoals();
    for (int i = 0; i < 6; i++) {
        bool locked = (i == 1 && tg < FREESTYLE_NEED) || (i == 2 && tg < EXTRAS_NEED), sel = i == g_menuSel; float y = 140.0f + i * 32;
        if (sel) uiRect(28, y - 4, 230, 32, 0x00000090), uiRect(28, y - 4, 4, 32, 0xffd030ff);
        uiText(44 + (sel ? 4 * sinf(time * 6) : 0), y, items[i], selCol(sel, locked), 2);
        if (locked) uiPadlock(48 + textW(items[i], 2) + 6, y + 4, sel ? 0xc0c0c0ff : 0x909090ff);
    }
    uiTextf(UIW - 8 - 22 * fontCW, UIH - 22, 0xb0b0b0ff, "$%-6d   GOALS %2d/%d", g_cash, tg, NLEV * 5);
    uiText(24, UIH - 22, "ARROWS MOVE   ENTER SELECT", 0x909090ff);
}
static void drawListPanel(const char* title, const std::vector<std::string>& rows, const std::vector<std::string>& descs, int sel) {
    float w = 360, h = 40 + rows.size() * 28.0f + 24, x = (UIW - w) / 2, y = (UIH - h) / 2;
    uiFrame(x, y, w, h, 0x000018d8, 0xffd030ff);
    uiTextCx(UIW / 2, y + 10, title, 0xffd030ff, 2);
    for (size_t i = 0; i < rows.size(); i++) {
        float ry = y + 40 + i * 28.0f; bool s = (int)i == sel;
        if (s) uiRect(x + 6, ry - 3, w - 12, 26, 0xffd03040);
        uiText(x + 16, ry, rows[i].c_str(), s ? 0xffffffff : 0xc0c0c0ff);
        if (i < descs.size() && !descs[i].empty()) uiText(x + 16, ry + fontCH, descs[i].c_str(), 0x808080ff);
    }
    uiText(x + 10, y + h - 16, "ENTER/LEFT/RIGHT CHANGE   ESC BACK", 0x808080ff);
}
static void drawOptions() {
    std::vector<std::string> rows = {
        std::string("DEBUG BOX IN GAME     ") + (g_showDebug ? "ON" : "OFF"),
        std::string("FULLSCREEN            ") + (g_fullscreen ? "ON" : "OFF"),
        std::string("AFFINE TEXTURE WARP   ") + (prm[P_AFFINE].v > 0.5f ? "ON" : "OFF"),
        std::string("DITHERING             ") + (prm[P_DITHER].v > 0.5f ? "ON" : "OFF"),
        g_resetArmed ? "RESET CAREER - SURE? ENTER AGAIN" : "RESET CAREER",
        "BACK" };
    drawListPanel("OPTIONS", rows, { "F1 also toggles it while skating", "F11 / ALT+ENTER", "PS1 style texture swim", "15-bit colour dither", "wipes goals, cash, upgrades", "" }, g_optSel);
}
static void drawExtras() {
    std::vector<std::string> rows, descs;
    for (int i = 0; i < X_COUNT; i++) { char b[64]; snprintf(b, sizeof b, "%-20s %s", extraName[i], g_extra[i] ? "ON" : "OFF"); rows.push_back(b); descs.push_back(extraDesc[i]); }
    rows.push_back("BACK"); descs.push_back("");
    drawListPanel("EXTRAS", rows, descs, g_extSel);
}
static void drawSelect(float time) {
    uiText(12, 8, g_careerMode ? "CAREER" : "FREESTYLE", 0xffd030ff, 2);
    uiTextf(12, 34, 0xb0b0b0ff, g_careerMode ? "2 MINUTE RUNS - COMPLETE GOALS FOR CASH" : "NO TIMER - JUST SKATE");
    for (int i = 0; i < NITEMS; i++) {   // titles under the models
        float x, y; if (!projectUI(g_mapPC, itemPos(i) + v3(0, 0, -3.4f), x, y)) continue;
        const char* t = i < NLEV ? (levelUnlocked(i) ? g_lv[i].name : "?") : i == ITEM_SHOP ? "SKATE SHOP" : "MAIN MENU";
        uiTextCx(x, y + 2, t, i == g_selItem ? 0xffd030ff : 0xffffffff, (i < NLEV && !levelUnlocked(i)) ? 2 : 1);
    }
    // right panel with a hole for the 3D preview
    float px = 432, pw = 204, ux = uiX(PVX), uy = uiY(PVY), uw = uiX(PVW), uh = uiY(PVH); u32 bg = 0x0a0e1ce8;
    uiRect(px, 4, pw, uy - 5, bg); uiRect(px, uy + uh + 1, pw, UIH - 4 - (uy + uh + 1), bg);
    uiRect(px, uy - 1, ux - px - 1, uh + 2, bg); uiRect(ux + uw + 1, uy - 1, px + pw - (ux + uw + 1), uh + 2, bg);
    uiRect(px, 4, pw, 1, 0xffd030ff); uiRect(px, UIH - 5, pw, 1, 0xffd030ff); uiRect(px, 4, 1, UIH - 8, 0xffd030ff); uiRect(px + pw - 1, 4, 1, UIH - 8, 0xffd030ff);
    uiRect(ux - 1, uy - 1, uw + 2, 1, 0xffffffff); uiRect(ux - 1, uy + uh, uw + 2, 1, 0xffffffff); uiRect(ux - 1, uy - 1, 1, uh + 2, 0xffffffff); uiRect(ux + uw, uy - 1, 1, uh + 2, 0xffffffff);
    float tx = px + 8, ty = uy + uh + 8; int it = g_selItem;
    auto title = [&](const char* s) { int sc = textW(s, 2) <= pw - 16 ? 2 : 1; uiText(tx, 12 + (sc == 1 ? 6 : 0), s, 0xffffffff, sc); };
    if (it < NLEV && levelUnlocked(it)) {
        const Level& L = g_lv[it]; title(L.name); uiText(tx, 32, L.sub, 0x90a0c0ff);
        if (g_careerMode) {
            uiTextf(tx, ty, 0xffd030ff, "GOALS %d/5", bits5(g_goals[it])); ty += fontCH + 4;
            for (int k = 0; k < 5; k++) {
                bool done = (g_goals[it] >> k) & 1; uiFrame(tx, ty + 2, 8, 8, done ? 0x30c040ff : 0x00000080, 0xc0c0c0ff);
                uiText(tx + 13, ty, L.goals[k].label, done ? 0x80ff80ff : 0xe0e0e0ff); ty += fontCH + 3;
            }
            ty += 6; uiTextf(tx, ty, 0xb0b0b0ff, "BEST RUN %d", g_bestRun[it]);
        } else { uiText(tx, ty, "FREE SKATE, NO TIMER", 0xe0e0e0ff); uiText(tx, ty + fontCH + 2, "NO GOALS, NO PRESSURE", 0xe0e0e0ff); }
    } else if (it < NLEV) {
        uiText(tx, 10, "?", 0xffffffff, 3); uiText(tx, ty, "LOCKED", 0xff6060ff, 2); ty += 30;
        uiTextf(tx, ty, 0xe0e0e0ff, "COMPLETE %d MORE", g_lv[it].need - totalGoals()); uiText(tx, ty + fontCH + 2, "CAREER GOALS", 0xe0e0e0ff);
    } else if (it == ITEM_SHOP) {
        title("SKATE SHOP"); uiText(tx, 32, "UPGRADES FOR CASH", 0x90a0c0ff);
        for (int u = 0; u < U_COUNT; u++) { uiTextf(tx, ty, 0xe0e0e0ff, "%-9s", upName[u]); for (int k = 0; k < UP_MAX; k++) uiRect(tx + 84 + k * 10, ty + 2, 8, 8, k < g_up[u] ? 0xffd030ff : 0x404040ff); ty += fontCH + 3; }
    } else { title("MAIN MENU"); uiText(tx, 32, "BACK TO THE TITLE", 0x90a0c0ff); }
    uiTextf(tx, UIH - 40, 0x60ff60ff, "$%d", g_cash); uiTextf(px + pw - 8 - 11 * fontCW, UIH - 40, 0xb0b0b0ff, "GOALS %2d/%d", totalGoals(), NLEV * 5);
    uiText(tx, UIH - 22, "ENTER GO  ESC BACK", 0x808080ff);
    uiText(12, UIH - 18, "ARROWS / WASD MOVE", 0x808080ff);
}
static void drawShop() {
    float w = 400, h = 250, x = (UIW - w) / 2, y = (UIH - h) / 2;
    uiFrame(x, y, w, h, 0x000018ff, 0xffd030ff);
    uiTextCx(UIW / 2, y + 10, "SKATE SHOP", 0xffd030ff, 2);
    uiTextf(x + w - 12 - 10 * fontCW, y + 14, 0x60ff60ff, "$%d", g_cash);
    for (int u = 0; u <= U_COUNT; u++) {
        float ry = y + 44 + u * 34.0f; bool s = u == g_shopSel;
        if (s) uiRect(x + 6, ry - 4, w - 12, 32, 0xffd03040);
        if (u == U_COUNT) { uiText(x + 16, ry + 4, "BACK", s ? 0xffffffff : 0xc0c0c0ff); break; }
        uiText(x + 16, ry, upName[u], s ? 0xffffffff : 0xc0c0c0ff, 1);
        for (int k = 0; k < UP_MAX; k++) uiRect(x + 120 + k * 16, ry + 1, 13, 10, k < g_up[u] ? 0xffd030ff : 0x303030ff);
        if (g_up[u] >= UP_MAX) uiText(x + w - 60, ry, "MAX", 0x80ff80ff);
        else uiTextf(x + w - 80, ry, g_cash >= upCost(g_up[u]) ? 0x60ff60ff : 0xff6060ff, "$%d", upCost(g_up[u]));
        uiText(x + 16, ry + fontCH + 2, upDesc[u], 0x808080ff);
    }
    uiText(x + 10, y + h - 16, "ENTER BUY   ESC BACK", 0x808080ff);
}
static void drawHud(float time, float fps, int sel) {
    float hs = P.st == ST_GRIND ? P.gspeed : P.st == ST_GROUND ? P.speed : P.st == ST_WALL ? P.wspeed : len(flat(P.v));
    uiTextf(8, 8, 0xffffffff, "%s  %.1f m/s%s", P.manual ? manName[P.manual] : stName[P.st], hs, P.boosted ? "  BOOST!" : "");
    // balance meters: needle colour goes green -> yellow -> red as it tips
    auto needleCol = [](float b) { float a = fabsf(b); return a < 0.5f ? 0x60ff60ffu : a < 0.8f ? 0xffd030ffu : 0xff4040ffu; };
    if (P.st == ST_GRIND) {
        float cx = UIW / 2.0f, y = 196, w = 160;
        uiFrame(cx - w / 2 - 2, y - 2, w + 4, 12, 0x00000090, 0xc0c0c0ff);
        uiRect(cx - 1, y, 2, 8, 0x808080ff);
        uiRect(cx + P.bal * (w / 2 - 2) - 2, y - 4, 4, 16, needleCol(P.bal));
    }
    if (P.manual) {
        float cx = UIW / 2.0f + 120, y = 140, h = 100;
        uiFrame(cx - 6, y - 2, 12, h + 4, 0x00000090, 0xc0c0c0ff);
        uiRect(cx - 4, y + h / 2 - 1, 8, 2, 0x808080ff);
        uiRect(cx - 8, y + h / 2 - P.bal * (h / 2 - 2) - 2, 16, 4, needleCol(P.bal));
    }
    if (P.st == ST_AIR && P.manQueued) uiTextC(200, P.manQueued == MAN_NOSE ? "NOSE MANUAL READY" : "MANUAL READY", 0x60c0ffff);
    uiTextf(8, 8 + fontCH, 0xffd030ff, "SCORE %d", g_score);
    uiTextf(8, 8 + fontCH * 2, 0x909090ff, "best combo %d", g_best);
    if (P.st == ST_GROUND && g_down['S'] && P.speed <= 0.0f) uiText(8, 8 + fontCH * 3, "STOPPED", 0xff6060ff);
    if (R.career) {
        int t = (int)ceilf(std::max(0.0f, R.timeLeft)); char b[16]; snprintf(b, sizeof b, "%d:%02d", t / 60, t % 60);
        uiTextC(6, R.ending ? "TIME UP" : b, (R.timeLeft < 10 && ((int)(time * 4) & 1)) || R.ending ? 0xff5050ff : 0xffffffff, 2);
        for (int k = 0; k < 5; k++) { char s[2] = { "SKATE"[k], 0 }; uiText(UIW / 2 - 40 + k * 18.0f, 32, s, R.letters[k] ? 0xffd030ff : 0x404040ff, 2); }
        if (g_goalFlashT > 0) uiTextC(80, g_goalFlash, ((int)(g_goalFlashT * 8) & 1) ? 0x60ff60ff : 0xffffffff);
    }
    if (P.st == ST_AIR) { int n = spinHalfTurns(); if (n >= 1) { char b[16]; snprintf(b, sizeof b, "%d", n * 180); uiTextC(110, b, 0xffffffff, 3); } }
    if (g_trickFlashT > 0 && P.st != ST_AIR) uiTextC(110, g_trickFlash, g_trickFlashT > 0.8f ? 0xffffffff : 0xffd030ff, 2);
    if (P.st == ST_GRIND) { char b[64]; snprintf(b, sizeof b, "%s  %.1fs  %.1fm", railName[P.rail.kind], P.gtime, P.gdist); uiTextC(228, b, 0xffd030ff); }
    else if (P.st == ST_WALL) uiTextC(228, "WALLRIDE - SPACE to jump off", 0xffd030ff);
    else if (P.st == ST_AIR && g_candidate != -1) uiTextC(228, "SPACE: GRIND", (int)(time * 8) & 1 ? 0x60ff60ff : 0xffffffff);
    else if (P.st == ST_AIR && g_wallCandidate) uiTextC(228, "SPACE: WALLRIDE", (int)(time * 8) & 1 ? 0x60c0ffff : 0xffffffff);
    if (C.active) {
        char b[64]; snprintf(b, sizeof b, "%d x%d", C.pts, C.mult); uiTextC(254, b, 0xffffffff, 2);
        std::string list; size_t from = C.tricks.size() > 5 ? C.tricks.size() - 5 : 0; if (from) list = "... + ";
        for (size_t i = from; i < C.tricks.size(); i++) { if (i > from) list += " + "; list += C.tricks[i]; }
        uiTextC(254 + fontCH * 2 + 2, list.c_str(), 0xd0d0d0ff);
    } else {
        char b[32]; snprintf(b, sizeof b, "COMBO x%d", C.mult); uiTextC(254, b, 0x707070ff);
        if (g_popupT > 0) uiTextC(254 + fontCH + 4, g_popup, ((int)(g_popupT * 10) & 1) ? 0x60ff60ff : 0xffffffff, 2);
    }
    uiTextf(UIW - 8 - 7 * fontCW, UIH - 8 - fontCH, 0x808080ff, "%3.0f fps", fps);
    if (g_freeCam) {
        uiTextC(UIH - 58, "FREE CAM", 0x60c0ffff, 2);
        uiTextC(UIH - 32, "WASD move  Q/E down/up  SHIFT fast  ARROWS or RIGHT MOUSE look  F2 back", 0xc0c0c0ff);
    }
    if (g_showDebug && g_state == S_PLAY) {
        float bw = 33.0f * fontCW + 12, bx = UIW - bw - 6, by = 4, lh = (float)fontCH, bh = lh * (P_COUNT + 3) + 10;
        if (bh > UIH - 8) { lh = (float)((UIH - 18) / (P_COUNT + 3)); bh = lh * (P_COUNT + 3) + 10; }
        uiFrame(bx, by, bw, bh, 0x000000b0, 0xffd030ff);
        uiText(bx + 6, by + 5, "DEBUG  F1 hide  F3 reset all", 0xffd030ff);
        for (int i = 0; i < P_COUNT; i++) {
            float y = by + 5 + lh * (i + 1); char val[32]; snprintf(val, sizeof val, prm[i].fmt, prm[i].v);
            if (i == sel) uiRect(bx + 3, y - 1, bw - 6, lh + 1, 0xffd03050);
            uiText(bx + 6, y, i == sel ? ">" : " ", 0xffd030ff);
            uiText(bx + 6 + fontCW, y, prm[i].name, i == sel ? 0xffffffff : 0xb0b0b0ff);
            uiText(bx + bw - 6 - textW(val), y, val, i == sel ? 0xffffffff : 0xb0b0b0ff);
        }
        uiText(bx + 6, by + 5 + lh * (P_COUNT + 1) + 1, "up/dn pick  lt/rt adjust", 0x909090ff);
        uiText(bx + 6, by + 5 + lh * (P_COUNT + 2) + 1, "shift x10  ctrl x0.1  R reset", 0x909090ff);
    }
}
static void drawObjectives() {   // held TAB while skating
    const Level& L = g_lv[g_cur]; float w = 360, h = 170, x = (UIW - w) / 2, y = 60;
    uiFrame(x, y, w, h, 0x000018f4, 0xffd030ff);
    uiTextCx(UIW / 2, y + 8, L.name, 0xffd030ff, 2);
    float ty = y + 36;
    if (!R.career || g_cur == TESTLV) {
        uiTextCx(UIW / 2, ty + 20, g_cur == TESTLV ? "TEST LEVEL - NO OBJECTIVES" : "FREESTYLE - NO OBJECTIVES", 0xe0e0e0ff);
        uiTextCx(UIW / 2, ty + 40, "JUST SKATE", 0x909090ff);
        return;
    }
    for (int k = 0; k < 5; k++) {
        bool done = (g_goals[g_cur] >> k) & 1; uiFrame(x + 20, ty + 2, 8, 8, done ? 0x30c040ff : 0x00000080, 0xc0c0c0ff);
        char b[96]; const Goal& g = L.goals[k];
        if (g.type == G_SKATE) { int n = 0; for (int i = 0; i < 5; i++) n += R.letters[i]; snprintf(b, sizeof b, "%s  (%d/5)", g.label, n); }
        else snprintf(b, sizeof b, "%s", g.label);
        uiText(x + 34, ty, b, done ? 0x80ff80ff : 0xe0e0e0ff);
        uiTextf(x + w - 60, ty, 0x60ff60ff, "$%d", g.cash);
        ty += fontCH + 8;
    }
    uiTextf(x + 20, ty + 4, 0xb0b0b0ff, "SCORE %d   BEST RUN %d", g_score, g_bestRun[g_cur]);
}
static void drawPause() {
    std::vector<std::string> rows = { "RESUME", "RESTART RUN", "LEVEL SELECT", "MAIN MENU" };
    drawListPanel("PAUSED", rows, {}, g_pauseSel);
}
static void drawResults() {
    const Level& L = g_lv[g_cur]; float w = 380, h = 250, x = (UIW - w) / 2, y = (UIH - h) / 2;
    uiFrame(x, y, w, h, 0x000018e8, 0xffd030ff);
    uiTextCx(UIW / 2, y + 10, "RUN OVER", 0xffd030ff, 2);
    uiTextCx(UIW / 2, y + 36, L.name, 0xffffffff);
    char b[64]; snprintf(b, sizeof b, "SCORE %d", g_score); uiTextCx(UIW / 2, y + 54, b, 0xffffffff, 2);
    snprintf(b, sizeof b, "BEST COMBO %d    BEST RUN %d", g_best, g_bestRun[g_cur]); uiTextCx(UIW / 2, y + 80, b, 0xb0b0b0ff);
    for (int k = 0; k < 5; k++) {
        float ry = y + 100 + k * 18.0f; bool done = (g_goals[g_cur] >> k) & 1;
        uiFrame(x + 30, ry + 2, 8, 8, done ? 0x30c040ff : 0x00000080, 0xc0c0c0ff);
        uiText(x + 44, ry, L.goals[k].label, R.newGoal[k] ? 0x60ff60ff : done ? 0x80a080ff : 0xe0e0e0ff);
        if (R.newGoal[k]) uiText(x + w - 70, ry, "NEW!", 0x60ff60ff);
    }
    snprintf(b, sizeof b, "CASH EARNED $%d", R.cash); uiTextCx(UIW / 2, y + 196, b, 0x60ff60ff);
    uiTextCx(UIW / 2, y + h - 20, "ENTER CONTINUE", 0x808080ff);
}

// ---------------------------------------------------------------- render
static void renderFrame(float time) {
    if (g_resized) { g_resized = false; createSwapchain(); }
    if (!swapOk) { createSwapchain(); if (!swapOk) { Sleep(16); return; } }
    VKC(vkWaitForFences(dev, 1, &fence[fi], VK_TRUE, UINT64_MAX));
    u32 img; VkResult ar = vkAcquireNextImageKHR(dev, sc, UINT64_MAX, semAcq[fi], VK_NULL_HANDLE, &img);
    if (ar == VK_ERROR_OUT_OF_DATE_KHR) { createSwapchain(); return; }
    if (ar < 0) fatal("vkAcquireNextImageKHR failed (%d)", (int)ar);
    VKC(vkResetFences(dev, 1, &fence[fi]));

    size_t maxW = (VBYTES - 1024 * 1024) / sizeof(WV); if (g_wv.size() > maxW) g_wv.resize(maxW / 3 * 3);
    for (auto& s : g_segs) { if (s.first > g_wv.size()) s.first = (u32)g_wv.size(); if (s.first + s.count > g_wv.size()) s.count = (u32)g_wv.size() - s.first; }
    size_t uiOff = (g_wv.size() * sizeof(WV) + 255) & ~(size_t)255; size_t maxU = (VBYTES - uiOff) / sizeof(UV); if (g_uv.size() > maxU) g_uv.resize(maxU / 6 * 6);
    memcpy(vmap[fi], g_wv.data(), g_wv.size() * sizeof(WV)); memcpy(vmap[fi] + uiOff, g_uv.data(), g_uv.size() * sizeof(UV));

    VkCommandBuffer c = cb[fi]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
    const VkPipelineStageFlags2 FS = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, DT = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
    barrier(c, sceneImg.i, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, FS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
    barrier(c, uiImg.i, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, FS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
    barrier(c, depthImg.i, VK_IMAGE_ASPECT_DEPTH_BIT, 1, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, DT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DT,
            VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT);
    VkDeviceSize zero = 0, uoff = uiOff;
    {   // world at 428x240, one draw per camera segment
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = sceneImg.v; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingAttachmentInfo da = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; da.imageView = depthImg.v; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil.depth = 1;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = { (u32)SW, (u32)SH }; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da;
        vkCmdBeginRendering(c, &ri);
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &dsWorld, 0, 0);
        vkCmdBindVertexBuffers(c, 0, 1, &vbuf[fi], &zero);
        for (auto& s : g_segs) {
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, s.flat ? pFlat : pWorld);
            VkViewport vp = { (float)s.x, (float)s.y, (float)s.w, (float)s.h, 0, 1 }; VkRect2D sr = { { s.x, s.y }, { (u32)s.w, (u32)s.h } };
            vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
            if (s.clear) {
                VkClearAttachment cl[2] = {}; cl[0].aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; cl[0].colorAttachment = 0; cl[0].clearValue.color.float32[0] = s.cr; cl[0].clearValue.color.float32[1] = s.cg; cl[0].clearValue.color.float32[2] = s.cb; cl[0].clearValue.color.float32[3] = 1;
                cl[1].aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT; cl[1].clearValue.depthStencil.depth = 1;
                VkClearRect rc = { sr, 0, 1 }; vkCmdClearAttachments(c, 2, cl, 1, &rc);
            }
            vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(WorldPC), &s.pc);
            if (s.count) vkCmdDraw(c, s.count, 1, s.first, 0);
        }
        vkCmdEndRendering(c);
    }
    {   // UI at 640x360
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = uiImg.v; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = { (u32)UIW, (u32)UIH }; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca;
        vkCmdBeginRendering(c, &ri);
        VkViewport vp = { 0, 0, (float)UIW, (float)UIH, 0, 1 }; VkRect2D sr = { { 0, 0 }, { (u32)UIW, (u32)UIH } }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &dsWorld, 0, 0);
        float sz[4] = { (float)UIW, (float)UIH, 0, 0 }; vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof sz, sz);
        vkCmdBindVertexBuffers(c, 0, 1, &vbuf[fi], &uoff); if (!g_uv.empty()) vkCmdDraw(c, (u32)g_uv.size(), 1, 0, 0);
        vkCmdEndRendering(c);
    }
    barrier(c, sceneImg.i, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, FS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    barrier(c, uiImg.i, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, FS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    barrier(c, scImg[img], VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, CO, 0, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    {   // composite, letterboxed to 16:9
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = scView[img]; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = scExt; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca;
        vkCmdBeginRendering(c, &ri);
        float W = (float)scExt.width, H = (float)scExt.height, vw = W, vh = H;
        if (W / H > 16.0f / 9.0f) vw = floorf(H * 16.0f / 9.0f); else vh = floorf(W * 9.0f / 16.0f);
        VkViewport vp = { floorf((W - vw) / 2), floorf((H - vh) / 2), vw, vh, 0, 1 }; VkRect2D sr = { { 0, 0 }, scExt };
        vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pComp); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &dsComp, 0, 0);
        float cp[4] = { g_fx[3], 0, 0, 0 }; vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof cp, cp);
        vkCmdDraw(c, 3, 1, 0, 0);
        vkCmdEndRendering(c);
    }
    barrier(c, scImg[img], VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_NONE, 0);
    VKC(vkEndCommandBuffer(c));
    VkPipelineStageFlags ws = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.waitSemaphoreCount = 1; si.pWaitSemaphores = &semAcq[fi]; si.pWaitDstStageMask = &ws; si.commandBufferCount = 1; si.pCommandBuffers = &c;
    si.signalSemaphoreCount = 1; si.pSignalSemaphores = &semDone[img]; VKC(vkQueueSubmit(q, 1, &si, fence[fi]));
    VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[img]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &img;
    VkResult pr = vkQueuePresentKHR(q, &pi);
    if (pr == VK_ERROR_OUT_OF_DATE_KHR || pr == VK_SUBOPTIMAL_KHR) g_resized = true; else if (pr < 0) fatal("vkQueuePresentKHR failed (%d)", (int)pr);
    fi = (fi + 1) % FIF;
}

// ---------------------------------------------------------------- main
// --shots: renders a fixed tour of the menus and levels into shots\*.png and quits (fresh career, nothing saved)
struct Shot { const char* name; float wait; void (*setup)(); };
static const Shot g_shots[] = {
    { "01_main_menu", 1.5f, [] { g_state = S_MENU; g_menuSel = 0; } },
    { "02_level_select", 1.2f, [] { g_state = S_SELECT; g_careerMode = true; g_selItem = 0; } },
    { "03_locked_level", 1.0f, [] { g_selItem = 1; } },
    { "04_skate_shop_icon", 1.0f, [] { g_selItem = ITEM_SHOP; } },
    { "05_shop", 0.5f, [] { g_state = S_SHOP; g_shopSel = 0; g_cash = 1250; } },
    { "06_select_progress", 1.2f, [] { g_state = S_SELECT; g_goals[0] = 31; g_goals[1] = 7; g_goals[2] = 3; g_selItem = 2; } },
    { "07_plaza", 2.5f, [] { startRun(0, true); } },
    { "08_rooftops", 1.5f, [] { startRun(1, true); } },
    { "09_coaster_yard", 3.0f, [] { startRun(2, true); } },
    { "10_the_loop", 2.0f, [] { startRun(4, true); } },
    { "11_pause", 0.3f, [] { g_state = S_PAUSE; g_pauseSel = 0; } },
    { "12_main_menu_unlocked", 1.0f, [] { g_state = S_MENU; g_menuSel = 1; } },
    { "13_vent", 0.1f, [] { startRun(0, true); P.p = v3(-6, 0, -0.5f); } },
    { "14_test_level", 0.1f, [] { startRun(TESTLV, false); } },
    { "15_free_cam", 0.6f, [] { g_freeCam = true; g_fcPos = v3(2.5f, 4.2f, 3.5f); g_fcYaw = atan2f(-2.5f, 4.5f); g_fcPitch = -0.13f; } },
    { "16_grind_balance", 0.05f, [] {
        startRun(TESTLV, false); gather(P.p.x, P.p.z, 1, g_near, g_nearPaths); g_rails = g_nearPaths;
        P.p = v3(0.3f, 0.9f, -4); P.v = v3(8, 0, 0); P.st = ST_AIR; float s; int ri = findGrind(&s); if (ri >= 0) startGrind(ri, s); P.bal = 0.55f; P.balV = 0; } },
    { "17_manual", 0.4f, [] { startRun(0, true); P.speed = 8; startManual(MAN_MANUAL); P.bal = -0.3f; P.balV = 0; } },
    { "18_tab_objectives", 0.2f, [] { startRun(0, true); g_goals[0] = 5; R.letters[0] = R.letters[2] = true; g_tabShot = true; } },
    { "19_shop", 0.3f, [] { g_tabShot = false; g_state = S_SHOP; g_shopSel = 4; g_cash = 2000; g_up[U_SPEED] = 2; g_up[U_BALANCE] = 1; } },
};
static char g_exeDir[MAX_PATH];
static void takeShot(const char* name) {
    char dir[MAX_PATH], path[MAX_PATH]; snprintf(dir, sizeof dir, "%sshots", g_exeDir); CreateDirectoryA(dir, 0);
    if (name) snprintf(path, sizeof path, "%s\\%s.png", dir, name);
    else { SYSTEMTIME t; GetLocalTime(&t); snprintf(path, sizeof path, "%s\\shot_%04d%02d%02d_%02d%02d%02d.png", dir, t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond); }
    saveScreenshot(path, g_fx[3] > 0.5f);if (!name) flashMsg("SCREENSHOT SAVED TO shots\\");
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmdLine, int) {
    GetModuleFileNameA(0, g_cfgPath, MAX_PATH); { char* s = strrchr(g_cfgPath, '\\'); if (s) s[1] = 0; }
    strcpy(g_exeDir, g_cfgPath); strcpy(g_savePath, g_cfgPath); strcat(g_cfgPath, "grappler.cfg"); strcat(g_savePath, "grappler_save.cfg");
    g_shotMode = cmdLine && strstr(cmdLine, "--shots");
    if (!g_shotMode) { loadCfg(); loadGame(); }
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "ProGrappler2"; wc.hIcon = LoadIcon(0, IDI_APPLICATION);
    RegisterClassA(&wc);
    RECT r = { 0, 0, 1280, 720 }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_hwnd = CreateWindowA("ProGrappler2", "Sean Goochie's Pro Grappler 2", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
    initVulkan(hi);
    initLevels(); buildMapMesh(); respawn();

    int dbgSel = 0; float time = 0; bool cfgDirty = false; float cfgTimer = 0;
    LARGE_INTEGER freq, last, now; QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&last);
    float fpsAcc = 0; int fpsN = 0; float fps = 0;
    while (!g_quit) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
        if (g_quit) break;
        QueryPerformanceCounter(&now); float dt = (float)(now.QuadPart - last.QuadPart) / freq.QuadPart; last = now; dt = clampf(dt, 0.0f, 1.0f / 20.0f);
        static int shotIdx = -1; static float shotT = 0; bool shotNow = false;
        if (g_shotMode) {
            dt = 1.0f / 60.0f; g_ev.clear();
            if (shotIdx < 0 || shotT >= g_shots[shotIdx].wait) {
                shotIdx++; shotT = 0;
                if (shotIdx >= (int)(sizeof g_shots / sizeof g_shots[0])) break;
                g_shots[shotIdx].setup();
            }
            shotT += dt; shotNow = shotT >= g_shots[shotIdx].wait;
        }
        time += dt;
        fpsAcc += dt; fpsN++; if (fpsAcc > 0.5f) { fps = fpsN / fpsAcc; fpsAcc = 0; fpsN = 0; }
        if (g_msgT > 0) g_msgT -= dt; if (g_goalFlashT > 0) g_goalFlashT -= dt;
        computeEff();

        // ---- input
        bool jumpPressed = false, takeShotKey = false, upPressed = false, downPressed = false;
        for (auto& e : g_ev) {
            int k = e.vk; bool shift = g_down[VK_SHIFT], ctrl = g_down[VK_CONTROL];
            if (k == VK_F12 && !e.repeat) takeShotKey = true;
            bool up = k == VK_UP || k == 'W', down = k == VK_DOWN || k == 'S', left = k == VK_LEFT || k == 'A', right = k == VK_RIGHT || k == 'D';
            bool ok = (k == VK_RETURN || k == VK_SPACE) && !e.repeat, back = (k == VK_ESCAPE || k == VK_BACK) && !e.repeat;
            if (k == VK_F11 && !e.repeat) toggleFullscreen();
            switch (g_state) {
            case S_MENU: {
                if (up) g_menuSel = (g_menuSel + 5) % 6; if (down) g_menuSel = (g_menuSel + 1) % 6;
                if (!ok) break; int tg = totalGoals();
                if (g_menuSel == 0) { g_careerMode = true; g_state = S_SELECT; if (g_selItem >= NLEV || !levelUnlocked(g_selItem)) g_selItem = 0; }
                else if (g_menuSel == 1) { if (tg < FREESTYLE_NEED) flashMsg("LOCKED - COMPLETE %d CAREER GOALS", FREESTYLE_NEED); else { g_careerMode = false; g_state = S_SELECT; g_selItem = 0; } }
                else if (g_menuSel == 2) { if (tg < EXTRAS_NEED) flashMsg("LOCKED - COMPLETE %d CAREER GOALS", EXTRAS_NEED); else { g_state = S_EXTRAS; g_extSel = 0; } }
                else if (g_menuSel == 3) { g_state = S_OPTIONS; g_optSel = 0; g_resetArmed = false; }
                else if (g_menuSel == 4) startRun(TESTLV, false);
                else g_quit = true;
            } break;
            case S_OPTIONS: {
                if (up) { g_optSel = (g_optSel + 5) % 6; g_resetArmed = false; } if (down) { g_optSel = (g_optSel + 1) % 6; g_resetArmed = false; }
                if (back) { g_state = S_MENU; break; }
                if (!(ok || left || right)) break;
                if (g_optSel == 0) { g_showDebug = !g_showDebug; saveGame(); }
                else if (g_optSel == 1) toggleFullscreen();
                else if (g_optSel == 2) { prm[P_AFFINE].v = prm[P_AFFINE].v > 0.5f ? 0.0f : 1.0f; cfgDirty = true; }
                else if (g_optSel == 3) { prm[P_DITHER].v = prm[P_DITHER].v > 0.5f ? 0.0f : 1.0f; cfgDirty = true; }
                else if (g_optSel == 4 && ok) {
                    if (!g_resetArmed) g_resetArmed = true;
                    else { memset(g_goals, 0, sizeof g_goals); memset(g_bestRun, 0, sizeof g_bestRun); memset(g_up, 0, sizeof g_up); memset(g_extra, 0, sizeof g_extra); g_cash = 0; g_resetArmed = false; saveGame(); flashMsg("CAREER RESET"); }
                }
                else if (g_optSel == 5 && ok) g_state = S_MENU;
            } break;
            case S_EXTRAS: {
                if (up) g_extSel = (g_extSel + X_COUNT) % (X_COUNT + 1); if (down) g_extSel = (g_extSel + 1) % (X_COUNT + 1);
                if (back || (ok && g_extSel == X_COUNT)) { g_state = S_MENU; break; }
                if ((ok || left || right) && g_extSel < X_COUNT) { g_extra[g_extSel] = !g_extra[g_extSel]; saveGame(); }
            } break;
            case S_SELECT: {
                if (up) g_selItem = navPick(g_selItem, 0, -1); if (down) g_selItem = navPick(g_selItem, 0, 1);
                if (left) g_selItem = navPick(g_selItem, -1, 0); if (right) g_selItem = navPick(g_selItem, 1, 0);
                if (back) { g_state = S_MENU; break; }
                if (!ok) break;
                if (g_selItem == ITEM_BACK) g_state = S_MENU;
                else if (g_selItem == ITEM_SHOP) { g_state = S_SHOP; g_shopSel = 0; }
                else if (!levelUnlocked(g_selItem)) flashMsg("LOCKED - COMPLETE %d MORE CAREER GOALS", g_lv[g_selItem].need - totalGoals());
                else startRun(g_selItem, g_careerMode);
            } break;
            case S_SHOP: {
                if (up) g_shopSel = (g_shopSel + U_COUNT) % (U_COUNT + 1); if (down) g_shopSel = (g_shopSel + 1) % (U_COUNT + 1);
                if (back || (ok && g_shopSel == U_COUNT)) { g_state = S_SELECT; break; }
                if (ok) {
                    int u = g_shopSel;
                    if (g_up[u] >= UP_MAX) flashMsg("%s IS MAXED OUT", upName[u]);
                    else if (g_cash < upCost(g_up[u])) flashMsg("NOT ENOUGH CASH");
                    else { g_cash -= upCost(g_up[u]); g_up[u]++; saveGame(); flashMsg("%s UPGRADED TO %d", upName[u], g_up[u]); }
                }
            } break;
            case S_PLAY: {
                if (k == VK_ESCAPE && !e.repeat) { g_state = S_PAUSE; g_pauseSel = 0; break; }
                if (e.repeat && k != VK_LEFT && k != VK_RIGHT && k != VK_UP && k != VK_DOWN) break;
                if (k == VK_F2 && !e.repeat) toggleFreeCam();
                if (k == VK_SPACE && !g_freeCam) jumpPressed = true;
                if (!e.repeat && !g_freeCam && (k == 'W' || (k == VK_UP && !g_showDebug))) upPressed = true;
                if (!e.repeat && !g_freeCam && (k == 'S' || (k == VK_DOWN && !g_showDebug))) downPressed = true;
                if (k == VK_F1) { g_showDebug = !g_showDebug; saveGame(); }
                if (k == VK_BACK || k == VK_F5) respawn();
                if (g_showDebug && !g_freeCam) {
                    if (k == VK_UP) dbgSel = (dbgSel + P_COUNT - 1) % P_COUNT;
                    if (k == VK_DOWN) dbgSel = (dbgSel + 1) % P_COUNT;
                    if (k == VK_LEFT || k == VK_RIGHT) {
                        float st = prm[dbgSel].step * (shift ? 10.0f : ctrl ? 0.1f : 1.0f) * (k == VK_LEFT ? -1 : 1);
                        prm[dbgSel].v = clampf(prm[dbgSel].v + st, prm[dbgSel].mn, prm[dbgSel].mx); cfgDirty = true;
                    }
                    if (k == 'R') { prm[dbgSel].v = prm[dbgSel].def; cfgDirty = true; }
                    if (k == VK_F3) { for (auto& p : prm) p.v = p.def; cfgDirty = true; }
                }
            } break;
            case S_PAUSE: {
                if (up) g_pauseSel = (g_pauseSel + 3) % 4; if (down) g_pauseSel = (g_pauseSel + 1) % 4;
                if (back) { g_state = S_PLAY; break; }
                if (!ok) break;
                if (g_pauseSel == 0) g_state = S_PLAY;
                else if (g_pauseSel == 1) startRun(g_cur, R.career);
                else if (g_pauseSel == 2) { if (g_cur == TESTLV) g_state = S_MENU; else { g_state = S_SELECT; g_selItem = g_cur; } }
                else g_state = S_MENU;
            } break;
            case S_RESULTS: if (ok || back) { g_state = S_SELECT; g_selItem = g_cur; } break;
            }
        }
        g_ev.clear();
        if (cfgDirty && (cfgTimer += dt) > 1.0f) { saveCfg(); cfgDirty = false; cfgTimer = 0; }

        // ---- update
        if (g_state == S_PLAY && g_freeCam) updateFreeCam(dt);
        else if (g_state == S_PLAY) {
            updateSkater(dt, time, jumpPressed, upPressed, downPressed, !g_showDebug);
            if (R.career) {
                Level& L = g_lv[g_cur];
                for (int k = 0; k < 5; k++) if (!R.letters[k] && len(P.p + v3(0, 1.0f, 0) - L.letters[k]) < 1.6f) { R.letters[k] = true; char s[16]; snprintf(s, sizeof s, "%c!", "SKATE"[k]); snprintf(g_trickFlash, sizeof g_trickFlash, "%s", s); g_trickFlashT = 1.0f; }
                checkGoals();
                R.timeLeft -= dt;
                if (R.timeLeft <= 0 && !R.ending) { R.ending = true; R.endT = 0; }
                if (R.ending) { R.endT += dt; if (P.st == ST_GROUND || R.endT > 6) finishRun(); }
            }
        }

        // ---- build the frame
        g_wv.clear(); g_uv.clear(); g_segs.clear();
        switch (g_state) {
        case S_MENU: case S_OPTIONS: case S_EXTRAS: menuScene(time); break;
        case S_SELECT: case S_SHOP: selectScene(time); break;
        default: playScene(time); break;
        }
        switch (g_state) {
        case S_MENU: drawMainMenu(time); break;
        case S_OPTIONS: drawMainMenu(time); drawOptions(); break;
        case S_EXTRAS: drawMainMenu(time); drawExtras(); break;
        case S_SELECT: drawSelect(time); break;
        case S_SHOP: drawSelect(time); drawShop(); break;
        case S_PLAY: drawHud(time, fps, dbgSel); if (g_down[VK_TAB] || g_tabShot) drawObjectives(); break;
        case S_PAUSE: drawHud(time, fps, dbgSel); drawPause(); break;
        case S_RESULTS: drawResults(); break;
        }
        if (g_msgT > 0) { float w = textW(g_msg) + 20; uiFrame((UIW - w) / 2, UIH - 60, w, 22, 0x000000d0, 0xff5050ff); uiTextC(UIH - 54, g_msg, 0xffffffff); }
        renderFrame(time);
        if (shotNow) takeShot(g_shots[shotIdx].name);
        if (takeShotKey) takeShot(nullptr);
    }
    if (cfgDirty) saveCfg();
    saveGame();
    if (dev) vkDeviceWaitIdle(dev);
    return 0;
}

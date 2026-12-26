// menu.h - every screen that isn't the run: title, gear, ski pass, options, how to play, pause and the end of a run. They all work the
// same way: W S (or up/down) moves, A D (or left/right) changes, ENTER or a click picks, ESC goes back, and the mouse can do all of it.
// Each one is drawn and answers its keys in the same place; anything that starts or ends a run is left in g_act for the main loop to do
// at the top of the next frame. Included by main.cpp.
#pragma once

enum { SC_MAIN, SC_GEAR, SC_PASS, SC_OPT, SC_HOW };                             // which one is up (over the title, a pause or the end of a run)
enum { ACT_NONE, ACT_START, ACT_RESUME, ACT_RESTART, ACT_TITLE, ACT_QUIT, ACT_FULL, ACT_TUNE };
static int g_screen = SC_MAIN, g_act = ACT_NONE; static bool g_uiLive = false;   // live: the keys and the mouse are ours this frame
static int g_selMain = 0, g_selPause = 0, g_selOver = 0, g_selOpt = 0, g_selGoal = 0, g_gearSlot = 0, g_gearItem = 0, g_optDrag = -1, g_howFrom = 0;
static float g_mx = -1, g_my = -1; static bool g_mMoved = false;

static const u32 K_TXT = 0xf0f4f8ff, K_DIM = 0x9cb0c4ff, K_OFF = 0x5c6c7cff, K_GOLDC = 0xffd040ff, K_PANEL = 0x0a0e18d0, K_GOOD = 0x80e890ff, K_BAD = 0xff8070ff;
static const u32 MEDALC[4] = { 0xd08850ff, 0xc8d4e0ff, 0xffd040ff, 0x50d8ffff };

static void tuneMouse(float& x, float& y) {
    POINT p; GetCursorPos(&p); ScreenToClient(g_hwnd, &p); RECT rc; GetClientRect(g_hwnd, &rc);
    x = rc.right > 0 ? p.x * (float)UIW / rc.right : 0; y = rc.bottom > 0 ? p.y * (float)UIH / rc.bottom : 0;
}
static void menuFrame(bool live) {
    g_uiLive = live; if (!live) { g_mx = g_my = -1; g_mMoved = false; g_optDrag = -1; return; }
    float x, y; tuneMouse(x, y); g_mMoved = fabsf(x - g_mx) + fabsf(y - g_my) > 0.3f; g_mx = x; g_my = y;
}
static bool key(int a, int b = 0) { return g_uiLive && (pressed(a) || (b && pressed(b))); }
static bool over(float x, float y, float w, float h) { return g_uiLive && g_mx >= x && g_mx < x + w && g_my >= y && g_my < y + h; }
static bool clicked(float x, float y, float w, float h) { return over(x, y, w, h) && pressed(VK_LBUTTON); }
static void tick(float rate = 1) { g_au.ui(S_SWITCH, 0.3f, rate); }
static void panel(float x, float y, float w, float h) { uiRect(x, y, w, h, K_PANEL); uiRect(x, y, w, 1, 0xffffff30); }
static void dim(float a) { uiRect(0, 0, UIW, UIH, colA(V(0.02f, 0.03f, 0.06f), a)); }
static void footer(const char* s) { uiRect(0, 342, UIW, 18, 0x0a0e18d0); uiTextC(UIW / 2, 345, s, K_DIM); }
static void bar(float x, float y, float w, float h, float k, u32 c) { uiRect(x, y, w, h, 0x00000090); uiRect(x, y, floorf(w * clampf(k, 0, 1)), h, c); }
// text that breaks between words; returns where the next line would go
static float wrapText(float x, float y, float w, const char* s, u32 c, float lh = 13) {
    std::string line, word; auto put = [&]() { uiText(x, y, line.c_str(), c); y += lh; line.clear(); };
    for (const char* p = s;; p++) { if (*p && *p != ' ') { word += *p; continue; } if (!word.empty()) { const std::string more = line.empty() ? word : line + " " + word; if (!line.empty() && textW(more.c_str()) > w) { put(); line = word; } else line = more; word.clear(); } if (!*p) break; }
    if (!line.empty()) put(); return y;
}
// up and down a list of n
static void listKeys(int& sel, int n) { if (key('W', VK_UP)) { sel = (sel + n - 1) % n; tick(); } if (key('S', VK_DOWN)) { sel = (sel + 1) % n; tick(); } if (g_uiLive && g_wheel) { sel = (sel + (g_wheel > 0 ? n - 1 : 1)) % n; tick(); } }
// one line of a menu. value: something A D changes, shown with an arrow either side (step comes back -1 or 1). Returns true when it's picked
static bool row(int i, int& sel, float x, float y, float w, float h, const char* label, const char* value = 0, int* step = 0, u32 vc = K_TXT, int scale = 1, const char* badge = 0) {
    if (over(x, y, w, h) && g_mMoved && sel != i) { sel = i; } const bool on = sel == i; const float ty = floorf(y + (h - 12 * scale) / 2);
    if (on) { uiRect(x, y, w, h, 0x34507ed0); uiRect(x, y, 3, h, K_GOLDC); } uiText(x + 10, ty, label, on ? 0xffffffff : 0xc8d4e0ff, scale);
    if (badge) uiTextR(x + w - 10, ty, badge, K_GOLDC);
    if (value) { const float vr = x + w - 10, vw = textW(value); uiTextR(vr - (step ? 12 : 0), ty, value, vc); if (step) { const float ax = vr - vw - 22; drawArrow(vr - 4, y + h / 2, 0, 4, on ? 0xffffffff : 0xffffff50); drawArrow(ax, y + h / 2, PI, 4, on ? 0xffffffff : 0xffffff50);
            *step = 0; if (on) { if (key('A', VK_LEFT)) *step = -1; if (key('D', VK_RIGHT)) *step = 1; } if (clicked(x, y, w, h)) *step = g_mx < ax + 14 && g_mx > ax - 14 ? -1 : 1; else if (on && key(VK_RETURN, VK_SPACE)) *step = 1; return false; } }
    return clicked(x, y, w, h) || (on && key(VK_RETURN, VK_SPACE));
}
static void medalRow(float x, float y, int have, float gap = 14) { for (int i = 0; i < 4; i++) { const float cx = x + 5 + i * gap; if (i < have) { uiDisc(cx, y, 5, MEDALC[i]); uiDisc(cx, y, 3, 0x00000030); } else { uiRing(cx, y, 4, 5, 0xffffff50, 20); } } }
// the three goals: what, and how far along
static void goalLines(float x, float y, float w, float lh) {
    for (int i = 0; i < 3; i++, y += lh) { const GoalSlot& g = g_goal[i]; if (g.id < 0) { uiText(x, y, "-", K_OFF); continue; } char t[64], a[24], b[24], p[56]; goalText(g.id, t, sizeof t); const long long need = goalNeed(g.id); fmtN(tmin(g.n, need), a, sizeof a); fmtN(need, b, sizeof b);
        uiText(x, y, t, g.done ? K_GOLDC : K_TXT); if (g.done) snprintf(p, sizeof p, "DONE"); else if (need >= 10000) snprintf(p, sizeof p, "%d%%", (int)(100 * g.n / need)); else if (need == 1) p[0] = 0; else snprintf(p, sizeof p, "%s/%s", a, b); uiTextR(x + w, y, p, g.done ? K_GOLDC : K_DIM);
        bar(x, y + 13, w, 2, need > 0 ? (float)((double)g.n / need) : 0, g.done ? K_GOLDC : 0x5080c0ff); }
}
static void levelBar(float x, float y, float w, long long xp, float numY = 0) {   // numY: the numbers go down there instead, where there's room for them
    const int l = levelOf(xp); char b[64], c[64], p[24], q[24]; snprintf(b, sizeof b, "LEVEL %d", l); const long long a = xpAt(l), z = xpAt(l + 1); fmtN(xp - a, p, sizeof p); fmtN(z - a, q, sizeof q); snprintf(c, sizeof c, "%s / %s", p, q);
    uiText(x, y, b, 0xffffffff); if (numY > 0 || textW(b) + textW(passTitle(l)) + textW(c) + 20 <= w) uiText(x + textW(b) + 10, y, passTitle(l), K_DIM); uiTextR(x + w, numY > 0 ? numY : y, c, K_DIM);
    bar(x, y + 14, w, 5, (float)((double)(xp - a) / (z - a)), K_GOLDC);
}
static const char* nextUp(int lvl, char* b, size_t n) { for (int i = tmax(0, lvl - 1); i < NUNLOCK; i++) if (!(g_own >> i & 1) && !g_unlockAll) { snprintf(b, n, "level %d opens %s", i + 2, unlockName(i)); return b; } snprintf(b, n, "everything is open"); return b; }

// ---------------------------------------------------------------- the title
static void openScreen(int s) { g_screen = s; tick(0.8f); if (s == SC_GEAR) g_gearItem = g_gear[g_gearSlot]; if (s == SC_PASS) { g_seenNew = true; saveCfg(); } if (s == SC_OPT) g_optDrag = -1; }
static void drawTitle(float t) {
    uiRect(0, 0, UIW, UIH, 0x060a1450); (void)t; char b[160], q[64];
    uiText(27, 21, "SKIIBAL", 0x40001080, 5, false); uiText(24, 18, "SKIIBAL", 0xffffffff, 5);
    const bool locked = !g_daily && !mtnOpen(g_mtn); const float X = 24, W = 268; float y = 92; panel(X, y - 4, W, 26 + 7 * 19 + 8);
    listKeys(g_selMain, 8); int st = 0;
    if (g_selMain == 0) { if (key('A', VK_LEFT)) st = -1; if (key('D', VK_RIGHT)) st = 1; }   // (A D on the first line goes round the mountains too)
    if (row(0, g_selMain, X, y, W, 26, locked ? "LOCKED" : "DROP IN", 0, 0, K_TXT, 2)) { if (locked) g_au.ui(S_DRY, 0.5f); else if (!LF.runs && !g_xp && !g_howFrom) { g_howFrom = 1; openScreen(SC_HOW); } else g_act = ACT_START; }
    y += 28; int s1 = 0, s2 = 0; row(1, g_selMain, X, y, W, 18, "MOUNTAIN", g_daily ? "DAILY" : MT.name, &s1, locked ? K_DIM : K_TXT); y += 19;
    row(2, g_selMain, X, y, W, 18, "DIFFICULTY", DF.name, &s2, DIFFCOL[g_diff]); y += 19;
    if (row(3, g_selMain, X, y, W, 18, "GEAR")) openScreen(SC_GEAR); y += 19;
    if (row(4, g_selMain, X, y, W, 18, "SKI PASS", 0, 0, K_TXT, 1, g_seenNew ? 0 : "NEW")) openScreen(SC_PASS); y += 19;
    if (row(5, g_selMain, X, y, W, 18, "OPTIONS")) openScreen(SC_OPT); y += 19;
    if (row(6, g_selMain, X, y, W, 18, "HOW TO PLAY")) { g_howFrom = 0; openScreen(SC_HOW); } y += 19;
    if (row(7, g_selMain, X, y, W, 18, "QUIT")) g_act = ACT_QUIT;
    if (key('G')) openScreen(SC_GEAR);
    // the mountain you're looking at
    const float cx = 308, cw = 308; panel(cx, 88, cw, 167); uiText(cx + 12, 96, g_daily ? "DAILY MOUNTAIN" : MT.name, locked ? K_DIM : 0xffeec8ff, 2); snprintf(b, sizeof b, "%d/%d", mtnSlot() + 1, NMTN + 1); uiTextR(cx + cw - 10, 96, b, K_OFF);
    float ty = wrapText(cx + 12, 126, cw - 24, g_daily ? "the same mountain for everyone, all day long." : MT.blurb, K_TXT); ty = wrapText(cx + 12, ty + 3, cw - 24, g_daily ? "it has its own best, and a new one opens at midnight." : MT.blurb2, K_DIM);
    if (locked) { snprintf(b, sizeof b, "OPENS AT LEVEL %d", unlockLvl(U_MTN, g_mtn)); uiText(cx + 12, 204, b, K_GOLDC); snprintf(b, sizeof b, "you're level %d", levelOf(g_xp)); uiText(cx + 12, 220, b, K_DIM); }
    else {
        const char* DN[3] = { "EASY", "NORMAL", "HARD" }; for (int d = 0; d < 3; d++) { const float bx = cx + 12 + d * 98; const long long v = g_daily ? g_dailyBests[d] : g_bestM[g_mtn][d]; uiText(bx, 192, DN[d], d == g_diff ? DIFFCOL[d] : K_OFF); if (v > 0) fmtN(v, q, sizeof q); else snprintf(q, sizeof q, "-"); uiText(bx, 205, q, d == g_diff ? K_TXT : K_DIM); }
        if (g_daily) { snprintf(b, sizeof b, "%s", mtnName() + 16); uiText(cx + 12, 232, b, K_DIM); }
        else { const int m = medalOf(mtnBest(g_mtn)); medalRow(cx + 12, 238, m, 15); if (m < 4) { fmtN(MEDALAT[m], q, sizeof q); snprintf(b, sizeof b, "%s at %s", MEDALN[m], q); } else snprintf(b, sizeof b, "every medal"); uiTextR(cx + cw - 10, 232, b, K_DIM); } }
    // where you are with the pass
    panel(24, 262, 268, 72); levelBar(34, 268, 248, g_xp, 317); nextUp(levelOf(g_xp), b, sizeof b); wrapText(34, 291, 248, b, K_DIM);
    panel(308, 262, 308, 72); goalLines(318, 269, 288, 21);
    footer("W S  move     A D  change     ENTER or click  pick");
    if (st || s1) { setMtn(mtnSlot() + (st ? st : s1)); g_au.ui(S_TRICK, 0.35f, (st + s1) > 0 ? 1.2f : 0.8f); } if (s2) { setDiff(g_diff + s2); g_au.ui(S_TRICK, 0.3f, s2 > 0 ? 1.1f : 0.9f); }
}

// ---------------------------------------------------------------- gear: the slots along the top, everything there is for the one you're on, and what it would do to you
static void drawGear() {
    dim(0.60f); char b[64]; uiText(24, 12, "GEAR", 0xffffffff, 2); const float TW = 98.6f;
    int ds = 0; if (key('A', VK_LEFT)) ds = -1; if (key('D', VK_RIGHT)) ds = 1; if (key('Q')) ds = -1; if (key('E')) ds = 1;
    for (int i = 0; i < GSLOTS; i++) { const float x = 24 + i * TW; const bool on = i == g_gearSlot; if (clicked(x, 42, TW - 3, 18)) { ds = 0; g_gearSlot = i; g_gearItem = g_gear[i]; tick(); }
        uiRect(x, 42, TW - 3, 18, on ? 0x34507eff : over(x, 42, TW - 3, 18) ? 0x26324ae0 : K_PANEL); if (on) uiRect(x, 58, TW - 3, 2, K_GOLDC); uiTextC(x + (TW - 3) / 2, 45, GSLOT[i], on ? 0xffffffff : i == 5 && !isOpen(U_PERK2, 0) ? K_OFF : 0xb8c8d8ff); }
    if (ds) { g_gearSlot = (g_gearSlot + ds + GSLOTS) % GSLOTS; g_gearItem = g_gear[g_gearSlot]; tick(1.1f); }
    int n; const GearItem* L = gearList(g_gearSlot, n); const bool slotOpen = g_gearSlot != 5 || isOpen(U_PERK2, 0); g_gearItem = tmin(g_gearItem, n - 1); listKeys(g_gearItem, n);
    panel(24, 66, 286, 268);
    for (int i = 0; i < n; i++) { const float y = 72 + i * 22.0f; const bool open = slotOpen && isOpen(g_gearSlot, i), worn = open && g_gear[g_gearSlot] == i; char lv[24]; snprintf(lv, sizeof lv, "level %d", unlockLvl(g_gearSlot, i)); if (over(24, y, 286, 21) && g_mMoved) g_gearItem = i; const bool on = g_gearItem == i;
        if (on) { uiRect(24, y, 286, 21, 0x34507ed0); uiRect(24, y, 3, 21, K_GOLDC); } if (worn) uiDisc(39, y + 10, 4, K_GOLDC, 12); else uiRing(39, y + 10, 3, 4, open ? 0xffffff60 : 0xffffff20, 12);
        uiText(52, y + 4, L[i].name, !open ? (on ? K_DIM : K_OFF) : worn ? K_GOLDC : on ? 0xffffffff : 0xc8d4e0ff); if (!open) uiTextR(300, y + 4, slotOpen ? lv : "", on ? K_DIM : K_OFF); else if (worn) uiTextR(300, y + 4, "ON", K_GOLDC); else if (g_gearSlot >= 4 && i && wearing(9 - g_gearSlot) && g_gear[9 - g_gearSlot] == i) uiTextR(300, y + 4, g_gearSlot == 4 ? "perk 2" : "perk 1", K_DIM);
        if ((clicked(24, y, 286, 21) || (on && key(VK_RETURN, VK_SPACE)))) { if (!open) g_au.ui(S_DRY, 0.5f); else if (!worn) { equip(g_gearSlot, i); saveCfg(); g_au.ui(S_SWITCH, 0.5f, 1.2f); } } }
    if (!slotOpen) { snprintf(b, sizeof b, "opens at level %d", unlockLvl(U_PERK2, 0)); uiText(34, 312, b, K_GOLDC); }
    // what the one you're on does, and the whole build with it on
    panel(320, 66, 296, 268); const GearItem& g = L[g_gearItem]; uiText(332, 74, g.name, 0xffffffff); float y = wrapText(332, 92, 274, g.good, K_GOOD); if (g.bad[0]) wrapText(332, y + 2, 274, g.bad, !strncmp(g.bad, "nothing", 7) ? K_DIM : K_BAD);
    const Mods now = modsWorn(); int keep[GSLOTS]; memcpy(keep, g_gear, sizeof keep); equip(g_gearSlot, g_gearItem); const long long xp0 = g_xp; Mods m; for (int i = 0; i < GSLOTS; i++) if (((i == g_gearSlot) || wearing(i)) && (i != 5 || g_gear[5] != g_gear[4])) gearOf(i).f(m); memcpy(g_gear, keep, sizeof keep); g_xp = xp0;
    auto kOf = [](const Mods& q, int i) { switch (i) { case 0: return 1 / q.drag; case 1: return q.turn * sqrtf(q.grip); case 2: return q.jump; case 3: return q.landHurt * q.landFlip; case 4: return q.recoilG; default: return q.flip * q.trick; } };
    static const char* BN[6] = { "SPEED", "TURNING", "JUMP", "LANDING", "RECOIL", "TRICKS" }; uiText(332, 176, "YOUR BUILD WITH IT", K_DIM);
    for (int i = 0; i < 6; i++) { const float by = 194 + i * 17.0f, k = kOf(m, i), k0 = kOf(now, i); auto at = [](float v) { return clampf(0.5f + 0.42f * log2f(tmax(0.05f, v)), 0.03f, 1.0f); }; uiText(332, by, BN[i], 0xd0dce8ff); const float x0 = 410, w = 190; uiRect(x0, by + 2, w, 8, 0x000000a0); uiRect(x0, by + 2, w * at(k), 8, k > 1.02f ? 0x60d880ff : k < 0.98f ? 0xe06050ff : 0x7890a8ff); uiRect(x0 + w * 0.5f, by, 1, 12, 0xffffff60); if (fabsf(k - k0) > 0.01f) uiRect(x0 + w * at(k0) - 1, by, 2, 12, 0xffffffff); }
    { std::string s; for (int i = 4; i < 6; i++) if (wearing(i) && g_gear[i]) { if (!s.empty()) s += " + "; s += gearOf(i).name; } if (!s.empty()) { uiText(332, 300, "PERKS", K_DIM); uiText(332, 314, s.c_str(), 0xffe0a0ff); } }
    footer("A D  slot     W S  look     ENTER or click  put it on     ESC  back"); if (key(VK_ESCAPE, 'G') || key(VK_RBUTTON)) { g_screen = SC_MAIN; tick(0.8f); }
}

// ---------------------------------------------------------------- the ski pass: level, what opens next, the goals, and everything you've done
static void drawPass() {
    dim(0.60f); char b[96], q[32]; uiText(24, 12, "SKI PASS", 0xffffffff, 2); const int lvl = levelOf(g_xp);
    panel(24, 42, 300, 46); levelBar(34, 50, 280, g_xp); nextUp(lvl, b, sizeof b); uiText(34, 73, b, K_DIM);
    panel(24, 94, 300, 122); uiText(34, 100, "GOALS", 0xffeec8ff); uiTextR(314, 100, "xp when you're done", K_OFF); listKeys(g_selGoal, 3);
    for (int i = 0; i < 3; i++) { const float y = 116 + i * 32.0f; if (over(24, y, 300, 31) && g_mMoved) g_selGoal = i; if (g_selGoal == i) { uiRect(24, y, 300, 31, 0x34507ed0); uiRect(24, y, 3, 31, K_GOLDC); } const GoalSlot& g = g_goal[i]; if (g.id < 0) { uiText(34, y + 5, "finish the others first", K_OFF); continue; }
        goalText(g.id, b, sizeof b); uiText(34, y + 4, b, K_TXT); snprintf(q, sizeof q, "+%d", goalXp(g.id)); uiTextR(314, y + 4, q, K_GOLDC); const long long need = goalNeed(g.id); bar(34, y + 20, 200, 4, GOALS[g.id].kind == G_SUM ? (float)((double)g.n / need) : 0, 0x5080c0ff); if (GOALS[g.id].kind == G_SUM) { snprintf(q, sizeof q, "%lld/%lld", g.n, need); uiTextR(314, y + 17, q, K_DIM); } else uiTextR(314, y + 17, "one run", K_OFF);
        if (g_state == ST_TITLE && ((g_selGoal == i && key(VK_RETURN, 'R')) || clicked(24, y, 300, 31))) { goalSwap(i); saveCfg(); g_au.ui(S_SWITCH, 0.45f, 1.2f); } }
    panel(24, 222, 300, 112); uiText(34, 228, "SO FAR", 0xffeec8ff); char v[6][32]; fmtN(LF.runs, v[0], 32); fmtN(LF.m / 1000, v[1], 32); strcat(v[1], " km"); fmtN(LF.kills, v[2], 32); fmtN(LF.bosses, v[3], 32); snprintf(v[4], 32, "%lldh %02lldm", LF.secs / 3600, LF.secs / 60 % 60); int md = 0; for (int m = 0; m < NMTN; m++) md += medalOf(mtnBest(m)); snprintf(v[5], 32, "%d of %d", md, NMTN * 4);
    static const char* SN[6] = { "runs", "skied", "kills", "bosses", "time", "medals" }; for (int i = 0; i < 6; i++) { uiText(34, 244 + i * 14.5f, SN[i], K_DIM); uiTextR(314, 244 + i * 14.5f, v[i], K_TXT); }
    // the track: one thing a level
    panel(334, 42, 282, 292); uiText(344, 48, "WHAT OPENS WHEN", 0xffeec8ff); const int ROWS = 17, from = (int)clampf((float)(lvl - 1 - 6), 0, (float)(NUNLOCK - ROWS));
    for (int r = 0; r < ROWS && from + r < NUNLOCK; r++) { const int i = from + r; const float y = 64 + r * 15.6f; const Unlock& u = UNLOCKS[i]; const bool open = isOpen(u.slot, u.item), next = !open && (i == 0 || i + 2 == lvl + 1); if (next) uiRect(334, y - 1, 282, 15, 0x34507ed0); snprintf(b, sizeof b, "%2d", i + 2); uiText(344, y, b, open ? K_GOLDC : next ? 0xffffffff : K_OFF); uiText(370, y, unlockName(i), open ? K_TXT : next ? 0xffffffff : K_OFF); uiTextR(608, y, unlockKind(i), open || next ? K_DIM : K_OFF); }
    footer("W S  goal     ENTER or click  swap it for another     ESC  back"); if (key(VK_ESCAPE) || key(VK_RBUTTON)) { g_screen = SC_MAIN; tick(0.8f); }
}

// ---------------------------------------------------------------- options: the handful people look for. Every number in the game is one more line down
static void drawOptions() {
    dim(0.60f); uiText(24, 12, "OPTIONS", 0xffffffff, 2); panel(24, 42, 592, 292); listKeys(g_selOpt, 13); char b[32]; bool save = false;
    struct Opt { const char* n; float* v; float lo, hi, def; }; const Opt O[8] = { { "MOUSE SPEED", &g_sens, 0.1f, 3, 1 }, { "FIELD OF VIEW", &T_FOV, 60, 120, 80 }, { "MASTER VOLUME", &T_MASTER, 0, 1.5f, 0.8f }, { "MUSIC", &T_MUSVOL, 0, 1.5f, 0.55f }, { "SOUND EFFECTS", &T_SFXVOL, 0, 2, 0.8f }, { "SCREEN SHAKE", &T_SHAKE, 0, 2, 1 }, { "SPEED BLUR", &T_SMEAR, 0, 2, 1 }, { "BLOOD", &T_BLOOD, 0, 4, 2 } };
    for (int i = 0; i < 8; i++) { const Opt& o = O[i]; const float y = 48 + i * 21.5f, sx = 260, sw = 250; const bool mus = o.v == &T_MUSVOL; int none = 0; (void)none; if (over(24, y, 592, 21) && g_mMoved && g_optDrag < 0) g_selOpt = i; const bool on = g_selOpt == i; if (on) { uiRect(24, y, 592, 21, 0x34507ed0); uiRect(24, y, 3, 21, K_GOLDC); }
        uiText(34, y + 4, o.n, on ? 0xffffffff : 0xc8d4e0ff); float v = *o.v; if (on && key('A', VK_LEFT)) v -= (o.hi - o.lo) / 20; if (on && key('D', VK_RIGHT)) v += (o.hi - o.lo) / 20; if (clicked(sx - 8, y, sw + 16, 21)) g_optDrag = i; if (g_optDrag == i) { v = o.lo + (o.hi - o.lo) * clampf((g_mx - sx) / sw, 0, 1); if (!g_down[VK_LBUTTON]) { g_optDrag = -1; save = true; } } if (on && key(VK_BACK)) v = o.def; if (over(24, y, 592, 21) && key(VK_RBUTTON)) v = o.def;
        v = clampf(v, tmin(o.lo, *o.v), tmax(o.hi, *o.v)); if (v != *o.v) { *o.v = v; if (mus) g_music = true; if (g_optDrag != i) save = true; } const float k = clampf((*o.v - o.lo) / (o.hi - o.lo), 0, 1); uiRect(sx, y + 9, sw, 3, 0x404a5aff); uiRect(sx, y + 9, sw * k, 3, 0x6090d0ff); uiRect(sx + sw * (o.def - o.lo) / (o.hi - o.lo), y + 6, 1, 9, 0xffffff60); uiRect(sx + sw * k - 2, y + 5, 5, 11, 0xffffffff);
        if (i == 0) snprintf(b, sizeof b, "%.2f", *o.v); else if (i == 1) snprintf(b, sizeof b, "%.0f", *o.v); else snprintf(b, sizeof b, "%.0f%%", *o.v / o.def * 100); uiTextR(604, y + 4, mus && !g_music ? "OFF" : b, K_TXT); }
    float y = 48 + 8 * 21.5f + 4; int s = 0; row(8, g_selOpt, 24, y, 592, 21, "FULLSCREEN", g_fullscreen ? "ON" : "OFF", &s); if (s) g_act = ACT_FULL; y += 21.5f;
    row(9, g_selOpt, 24, y, 592, 21, "OPEN EVERYTHING AT ONCE", g_unlockAll ? "ON" : "OFF", &s); if (s) { g_unlockAll = !g_unlockAll; save = true; tick(); } y += 21.5f;
    if (row(10, g_selOpt, 24, y, 592, 21, "EVERY NUMBER IN THE GAME", "TAB", 0, K_DIM)) g_act = ACT_TUNE; y += 21.5f; bool back = row(11, g_selOpt, 24, y, 592, 21, "PUT THESE BACK TO NORMAL"); if (back) { for (auto& o : O) *o.v = o.def; g_music = true; save = true; tick(); } y += 21.5f;
    back = row(12, g_selOpt, 24, y, 592, 21, "BACK"); if (save && !g_shots) { saveCfg(); saveTunes(); }
    footer("W S  move     A D or drag  change     RIGHT CLICK  default     ESC  back"); if (back || key(VK_ESCAPE)) { g_screen = SC_MAIN; tick(0.8f); }
}

// ---------------------------------------------------------------- how to play
static void drawHow() {
    dim(0.60f); uiText(24, 12, "HOW TO PLAY", 0xffffffff, 2);
    static const char* A[][2] = { { "MOUSE", "aim" }, { "LEFT CLICK", "fire" }, { "RIGHT CLICK", "scope, aim" }, { "1-5  WHEEL  Q", "weapons" }, { "R", "reload" }, { "A D", "carve" }, { "S", "brake" }, { "SPACE", "jump (hold: higher)" }, { 0, "IN THE AIR" }, { "A D", "drift" }, { "W S", "flip" }, { "SHIFT", "grab" }, { "SPACE", "stomp down" }, { 0, 0 }, { "ESC", "pause" }, { "M  F11", "music, fullscreen" } };
    panel(24, 42, 290, 292); float y = 50; for (auto& r : A) { if (r[0]) { uiText(36, y, r[0], K_GOLDC); uiText(152, y, r[1], K_TXT); } else if (r[1]) { y += 4; uiText(36, y, r[1], 0xffeec8ff); } y += r[1] ? 17.5f : 6; }
    static const char* T[] = { "Nobody bothers you until you fire the first shot.", "Land with your skis under you. Crooked is a wipeout.", "Everything you do scores and builds the combo. Mix it up: the same trick again pays less.", "The faster you go, the more points are worth.", "A rifle kill gives the round back. Kills with one gun feed the others.", "Every gun kicks. Shoot behind you to speed up, at your feet to hop.", "Bosses drop a perk that lasts the run. Your gear lasts for good." };
    panel(324, 42, 292, 292); y = 50; for (auto s : T) { uiRect(334, y + 5, 3, 3, K_GOLDC); y = wrapText(344, y, 264, s, K_TXT, 13) + 6; }
    if (g_howFrom == 1) { footer("ENTER or click  drop in     ESC  back"); if (key(VK_RETURN, VK_SPACE) || key(VK_LBUTTON)) { g_screen = SC_MAIN; g_howFrom = 2; g_act = ACT_START; } if (key(VK_ESCAPE)) { g_howFrom = 0; g_screen = SC_MAIN; tick(0.8f); } }
    else { footer("ESC or click  back"); if (key(VK_ESCAPE, VK_RETURN) || key(VK_LBUTTON, VK_RBUTTON) || key(VK_SPACE)) { g_screen = SC_MAIN; tick(0.8f); } }
}

// ---------------------------------------------------------------- pause
static void drawPause() {
    dim(0.55f); uiText(24, 18, "PAUSED", 0xffffffff, 4); char b[96]; const float X = 24, W = 220; float y = 92; panel(X, y - 4, W, 5 * 23 + 8); listKeys(g_selPause, 5);
    if (row(0, g_selPause, X, y, W, 22, "RESUME")) g_act = ACT_RESUME; y += 23; if (row(1, g_selPause, X, y, W, 22, "OPTIONS")) openScreen(SC_OPT); y += 23; if (row(2, g_selPause, X, y, W, 22, "HOW TO PLAY")) { g_howFrom = 0; openScreen(SC_HOW); } y += 23;
    if (row(3, g_selPause, X, y, W, 22, "RESTART")) g_act = ACT_RESTART; y += 23; if (row(4, g_selPause, X, y, W, 22, "END THE RUN")) g_act = ACT_TITLE;
    if (key(VK_ESCAPE)) g_act = ACT_RESUME; if (key('R')) g_act = ACT_RESTART; if (key('Q')) g_act = ACT_TITLE;
    panel(260, 88, 356, 86); uiText(270, 94, "GOALS", 0xffeec8ff); if (g_runTuned) uiTextR(606, 94, "tuned run: they don't count", K_BAD); goalLines(270, 110, 336, 20);
    panel(260, 182, 356, 152); uiText(270, 188, "GEAR", 0xffeec8ff); y = 204; for (int i = 0; i < GSLOTS; i++) if (wearing(i) && (g_gear[i] || i < 4)) { uiText(270, y, GSLOT[i], K_DIM); uiText(366, y, gearOf(i).name, K_TXT); y += 14; }
    y = tmax(y + 4, 278.0f); bool any = false; std::string s; for (int i = 0; i < PK_COUNT; i++) if (g_perk[i]) { any = true; if (!s.empty()) s += ", "; s += PERKS[i].name; if (g_perk[i] > 1) { snprintf(b, sizeof b, " x%d", g_perk[i]); s += b; } }
    if (y < 300) { uiText(270, y, "FROM BOSSES", 0xffeec8ff); wrapText(270, y + 14, 336, any ? s.c_str() : "nothing yet. every boss drops one.", any ? 0xffe0a0ff : K_DIM); }
    footer("W S  move     ENTER or click  pick     ESC  resume");
}

// ---------------------------------------------------------------- the end of a run: what you did on the left, what it was worth on the right
static void drawOver(float t) {
    dim(tmin(0.62f, t * 0.8f)); char b[96], q[40]; const float a = clampf((t - 0.25f) / 0.3f, 0, 1); uiText(24, 14, P.dead ? "WIPED OUT" : "RUN OVER", P.dead ? 0xff5040ff : 0xffffffff, 3); snprintf(b, sizeof b, "%s", mtnName()); uiTextR(616, 18, b, K_TXT); uiTextR(616, 32, DF.name, DIFFCOL[g_diff]); g_uiAlpha = a;
    panel(24, 58, 290, 246); fmtN(S.total, q, sizeof q); uiText(36, 66, q, 0xffffffff, 3);
    if (g_runTuned) uiText(36, 106, "tuned run: no best, no xp", K_BAD); else if (g_newBest) uiText(36, 106, "NEW BEST", fmodf(t, 0.6f) < 0.4f ? K_GOLDC : 0xffffffff); else { fmtN(curBest(), q, sizeof q); snprintf(b, sizeof b, "best %s", q); uiText(36, 106, b, K_DIM); }
    char v[10][40]; const int acc = S.shots ? tmin(100, S.hits * 100 / S.shots) : 0; snprintf(v[0], 40, "%.1f km", (P.pos.z - P.startZ) / 1000); snprintf(v[1], 40, "%d:%02d", (int)g_playT / 60, (int)g_playT % 60); snprintf(v[2], 40, "%d km/h", (int)(g_runSpeedMax * 3.6f)); snprintf(v[3], 40, "%d", S.kills); snprintf(v[4], 40, "%d", S.heads); snprintf(v[5], 40, "%d%%", acc); snprintf(v[6], 40, "%d", S.bestStreak); fmtN(S.bestCombo, v[7], 40); snprintf(v[8], 40, "%d", S.tricks); snprintf(v[9], 40, "%d / %d m", g_gatesHit, (int)g_grindM);
    static const char* N[10] = { "distance", "time", "top speed", "kills", "headshots", "accuracy", "best streak", "best combo", "tricks", "gates / rail" }; for (int i = 0; i < 10; i++) { const float y = 128 + i * 17.2f; if (i & 1) uiRect(24, y - 2, 290, 17, 0xffffff08); uiText(36, y, N[i], K_DIM); uiTextR(302, y, v[i], K_TXT); }
    // the pass: what the run paid, filling the bar as it's counted in
    panel(324, 58, 292, 246); const float k = smooth(0.7f, 2.0f, t); const long long xp = ER.on ? ER.xp0 + (long long)(ER.total * (double)k) : g_xp; levelBar(336, 66, 268, xp); float y = 96;
    if (ER.on) { auto line = [&](const char* n, int p, u32 c) { uiText(336, y, n, c); q[0] = '+'; fmtN(p, q + 1, sizeof q - 1); uiTextR(604, y, q, c); y += 15; }; line("score", ER.score, K_TXT); if (ER.medal) { snprintf(b, sizeof b, "%s medal", MEDALN[tmax(0, ER.medalN - 1)]); line(b, ER.medal, MEDALC[tmax(0, ER.medalN - 1)]); }
        for (int i = 0; i < 3; i++) if (ER.goalId[i] >= 0) { char t2[40]; fmtN(ER.goalNeed_[i], t2, sizeof t2); snprintf(b, sizeof b, GOALS[ER.goalId[i]].text, t2); line(b, ER.goalPay[i], K_GOLDC); }
        y += 4; if (!g_unlockAll && ER.lvl1 > ER.lvl0) { int shown = 0, more = 0; for (int l = ER.lvl0 + 1; l <= ER.lvl1 && l <= TOPLVL; l++) { if (g_own >> (l - 2) & 1) continue; if (levelOf(xp) < l) continue; if (y > 192) { more++; continue; } uiRect(332, y - 2, 276, 17, 0x6a4e10c0); snprintf(b, sizeof b, "NEW: %s", unlockName(l - 2)); uiText(338, y + 1, b, K_GOLDC); uiTextR(602, y + 1, unlockKind(l - 2), 0xffe8b0ff); y += 19; shown++; } if (more) { snprintf(b, sizeof b, "and %d more", more); uiText(338, y, b, K_GOLDC); } (void)shown; } }
    else { uiText(336, y, g_runTuned ? "sliders moved: nothing earned" : "", K_DIM); }
    uiText(336, 230, "GOALS", 0xffeec8ff); goalLines(336, 244, 268, 19); g_uiAlpha = 1;
    // one row of buttons
    if (t < 0.9f) return; static const char* BT[4] = { "AGAIN", "GEAR", "SKI PASS", "TITLE" }; if (key('A', VK_LEFT) || key('W', VK_UP)) { g_selOver = (g_selOver + 3) % 4; tick(); } if (key('D', VK_RIGHT) || key('S', VK_DOWN)) { g_selOver = (g_selOver + 1) % 4; tick(); }
    for (int i = 0; i < 4; i++) { const float x = 24 + i * 149.0f, w = 145; if (over(x, 312, w, 22) && g_mMoved) g_selOver = i; const bool on = g_selOver == i; uiRect(x, 312, w, 22, on ? 0x34507eff : K_PANEL); if (on) uiRect(x, 332, w, 2, K_GOLDC); uiTextC(x + w / 2, 317, BT[i], on ? 0xffffffff : 0xb8c8d8ff);
        if (clicked(x, 312, w, 22) || (on && key(VK_RETURN, VK_SPACE))) { if (i == 0) g_act = ACT_START; else if (i == 3) g_act = ACT_TITLE; else openScreen(i == 1 ? SC_GEAR : SC_PASS); } }
    if (key('G')) openScreen(SC_GEAR); if (key('R')) g_act = ACT_START; if (key(VK_ESCAPE)) g_act = ACT_TITLE; footer("ENTER  again     A D  move     ESC  title");
}
// the three goals, for the first few seconds of a run
static void goalIntro() {
    if (!g_goalsOn || g_playT > 7) return; g_uiAlpha = clampf(g_playT * 3, 0, 1) * clampf(7 - g_playT, 0, 1); uiRect(14, 92, 268, 72, 0x0a0e1890); uiText(22, 96, "GOALS", 0xffeec8ff); for (int i = 0; i < 3; i++) if (g_goal[i].id >= 0) { char b[64]; goalText(g_goal[i].id, b, sizeof b); uiText(22, 112 + i * 16.0f, b, K_TXT); } g_uiAlpha = 1;
}
// whichever one is up
static void drawMenus(float realT, float stateT) {
    if (g_state == ST_PLAY) return;
    switch (g_screen) { case SC_GEAR: drawGear(); return; case SC_PASS: drawPass(); return; case SC_OPT: drawOptions(); return; case SC_HOW: drawHow(); return; }
    if (g_state == ST_TITLE) drawTitle(realT); else if (g_state == ST_PAUSE) drawPause(); else drawOver(stateT);
}

// menu.h - every screen that isn't the run: title, gear, ski pass, options, controls, pause and the end of a run, and the hints of a first
// run. They all work the same way: W S (or up/down) moves, A D (or left/right) changes, ENTER or a click picks, ESC goes back.
// The rule for all of them: only what you need to decide something here and now. No screen explains more than the line you're on, and
// what a new player can't use yet isn't shown at all. Anything that starts or ends a run is left in g_act for the main loop.
#pragma once

enum { SC_MAIN, SC_GEAR, SC_PASS, SC_OPT, SC_HOW };                             // which one is up (over the title, a pause or the end of a run)
enum { ACT_NONE, ACT_START, ACT_RESUME, ACT_RESTART, ACT_TITLE, ACT_QUIT, ACT_FULL, ACT_TUNE };
enum { M_GO, M_MTN, M_DIFF, M_GEAR, M_PASS, M_OPT, M_QUIT };                    // the lines of the title
static int g_screen = SC_MAIN, g_act = ACT_NONE; static bool g_uiLive = false;   // live: the keys and the mouse are ours this frame
static int g_selMain = 0, g_selPause = 0, g_selOver = 0, g_selOpt = 0, g_selGoal = 0, g_gearSlot = 0, g_gearItem = 0, g_optDrag = -1; static bool g_optMore = false;
static float g_mx = -1, g_my = -1; static bool g_mMoved = false;

static const u32 K_TXT = 0xf0f4f8ff, K_DIM = 0x9cb0c4ff, K_GOLDC = 0xffd040ff, K_PANEL = 0x0a0e18d0, K_GOOD = 0x80e890ff, K_BAD = 0xff8070ff;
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
static bool footer(const char* s) { const bool on = over(530, 334, 110, 26); uiTextR(616, 342, s, on ? 0xffffffff : K_DIM); return on && pressed(VK_LBUTTON); }   // it ends in "ESC  back", which can be clicked too
static void bar(float x, float y, float w, float h, float k, u32 c) { uiRect(x, y, w, h, 0x00000090); uiRect(x, y, floorf(w * clampf(k, 0, 1)), h, c); }
// text that breaks between words; returns where the next line would go
static float wrapText(float x, float y, float w, const char* s, u32 c, float lh = 14) {
    std::string line, word; auto put = [&]() { uiText(x, y, line.c_str(), c); y += lh; line.clear(); };
    for (const char* p = s;; p++) { if (*p && *p != ' ') { word += *p; continue; } if (!word.empty()) { const std::string more = line.empty() ? word : line + " " + word; if (!line.empty() && textW(more.c_str()) > w) { put(); line = word; } else line = more; word.clear(); } if (!*p) break; }
    if (!line.empty()) put(); return y;
}
// up and down a list of n
static void listKeys(int& sel, int n) { if (key('W', VK_UP)) { sel = (sel + n - 1) % n; tick(); } if (key('S', VK_DOWN)) { sel = (sel + 1) % n; tick(); } if (g_uiLive && g_wheel) { sel = (sel + (g_wheel > 0 ? n - 1 : 1)) % n; tick(); } }
// one line of a menu. value: something A D changes, shown with an arrow either side (step comes back -1 or 1). Returns true when it's picked
static bool row(int i, int& sel, float x, float y, float w, float h, const char* label, const char* value = 0, int* step = 0, u32 vc = K_TXT, int scale = 1) {
    if (over(x, y, w, h) && g_mMoved && sel != i) { sel = i; } const bool on = sel == i; const float ty = floorf(y + (h - 12 * scale) / 2);
    if (on) { uiRect(x, y, w, h, 0x34507ed0); uiRect(x, y, 3, h, K_GOLDC); } uiText(x + 10, ty, label, on ? 0xffffffff : 0xc8d4e0ff, scale);
    if (value) { const float vr = x + w - 10, vw = textW(value); uiTextR(vr - (step ? 12 : 0), ty, value, vc); if (step) { const float ax = vr - vw - 22; if (on) { drawArrow(vr - 4, y + h / 2, 0, 4, 0xffffffff); drawArrow(ax, y + h / 2, PI, 4, 0xffffffff); }
            *step = 0; if (on) { if (key('A', VK_LEFT)) *step = -1; if (key('D', VK_RIGHT)) *step = 1; } if (clicked(x, y, w, h)) *step = g_mx < ax + 14 && g_mx > ax - 14 ? -1 : 1; else if (on && key(VK_RETURN, VK_SPACE)) *step = 1; return false; } }
    return clicked(x, y, w, h) || (on && key(VK_RETURN, VK_SPACE));
}
// the three goals: what, and how far along
static void goalLines(float x, float y, float w, float lh) {
    for (int i = 0; i < 3; i++, y += lh) { const GoalSlot& g = g_goal[i]; if (g.id < 0) continue; char t[64], a[24], b[24], p[56]; goalText(g.id, t, sizeof t); const long long need = goalNeed(g.id); fmtN(tmin(g.n, need), a, sizeof a); fmtN(need, b, sizeof b);
        uiText(x, y, t, g.done ? K_GOLDC : K_TXT); if (g.done) snprintf(p, sizeof p, "DONE"); else if (need >= 10000) snprintf(p, sizeof p, "%d%%", (int)(100 * g.n / need)); else if (need == 1) p[0] = 0; else snprintf(p, sizeof p, "%s/%s", a, b); uiTextR(x + w, y, p, g.done ? K_GOLDC : K_DIM); }
}
static int nextLock(int lvl) { if (!g_unlockAll) for (int i = tmax(0, lvl - 1); i < NUNLOCK; i++) if (!(g_own >> i & 1)) return i; return -1; }
static void levelBar(float x, float y, float w, long long xp) { const int l = levelOf(xp); char b[32]; snprintf(b, sizeof b, "LEVEL %d", l); uiText(x, y, b, 0xffffffff, 2); bar(x, y + 28, w, 6, (float)((double)(xp - xpAt(l)) / (xpAt(l + 1) - xpAt(l))), K_GOLDC); }

// ---------------------------------------------------------------- the title: a short list, and one line at the bottom about the thing you're on
static bool brandNew() { return !LF.runs && !g_xp; }                             // before the first run there's nothing to choose yet
static void openScreen(int s) { g_screen = s; tick(0.8f); g_optDrag = -1; g_optMore = false; if (s == SC_GEAR) g_gearItem = g_gear[g_gearSlot]; if (s == SC_OPT) g_selOpt = 0; if (s == SC_PASS) { g_seenNew = true; saveCfg(); } }
static void drawTitle(float) {
    char b[160], q[64]; uiText(27, 27, "SKIIBAL", 0x40001080, 5, false); uiText(24, 24, "SKIIBAL", 0xffffffff, 5);
    const bool locked = !g_daily && !mtnOpen(g_mtn), fresh = brandNew(); int vis[7], n = 0, p = 0; for (int i = M_GO; i <= M_QUIT; i++) if (!fresh || i == M_GO || i == M_OPT || i == M_QUIT) { if (i == g_selMain) p = n; vis[n++] = i; }
    listKeys(p, n); g_selMain = vis[p]; const float X = 24, W = 268; float y = 100; panel(X, y - 4, W, 36 + (n - 1) * 22.0f); int st = 0, sd = 0;
    for (int k = 0; k < n; k++) { const int i = vis[k]; const float h = i == M_GO ? 28.0f : 22.0f;
        switch (i) {
        case M_GO: if (!fresh && g_selMain == M_GO) { if (key('A', VK_LEFT)) st = -1; if (key('D', VK_RIGHT)) st = 1; }   // (A D here goes round the mountains too)
            if (row(i, g_selMain, X, y, W, h, locked ? "LOCKED" : "DROP IN", 0, 0, K_TXT, 2)) { if (locked) g_au.ui(S_DRY, 0.5f); else g_act = ACT_START; } break;
        case M_MTN: { int s = 0; row(i, g_selMain, X, y, W, h, "MOUNTAIN", g_daily ? "DAILY" : MT.name, &s, locked ? K_DIM : K_TXT); if (s) st = s; break; }
        case M_DIFF: row(i, g_selMain, X, y, W, h, "DIFFICULTY", DF.name, &sd, DIFFCOL[g_diff]); break;
        case M_GEAR: if (row(i, g_selMain, X, y, W, h, "GEAR")) openScreen(SC_GEAR); break;
        case M_PASS: snprintf(b, sizeof b, g_seenNew ? "LEVEL %d" : "NEW!", levelOf(g_xp)); if (row(i, g_selMain, X, y, W, h, "SKI PASS", b, 0, g_seenNew ? K_DIM : K_GOLDC)) openScreen(SC_PASS); break;
        case M_OPT: if (row(i, g_selMain, X, y, W, h, "OPTIONS")) openScreen(SC_OPT); break;
        default: if (row(i, g_selMain, X, y, W, h, "QUIT")) g_act = ACT_QUIT; break; }
        y += h; }
    if (!fresh && key('G')) openScreen(SC_GEAR);
    // the one line
    b[0] = 0; const long long best = curBest(); static const char* DT[3] = { "fewer of them, softer hits, plenty of ammo", "a fair fight", "more of them, better aim, less ammo" }; if (fresh) snprintf(b, sizeof b, "%s", g_selMain == M_GO ? "ski down. shoot back. don't fall over." : "");
    else if (g_selMain == M_GO || g_selMain == M_MTN) { const int m = g_daily ? 4 : medalOf(mtnBest(g_mtn)); if (locked) snprintf(b, sizeof b, "opens at level %d", unlockLvl(U_MTN, g_mtn)); else if (g_selMain == M_MTN || best <= 0) snprintf(b, sizeof b, "%s", g_daily ? "a new one every day, the same for everyone" : MT.blurb);
        else { fmtN(best, q, sizeof q); snprintf(b, sizeof b, "your best: %s", q); if (m < 4) { fmtN(MEDALAT[m], q, sizeof q); const size_t l = strlen(b); snprintf(b + l, sizeof b - l, "     %s medal: %s", MEDALN[m], q); } } }
    else if (g_selMain == M_DIFF) snprintf(b, sizeof b, "%s", DT[g_diff]); else if (g_selMain == M_GEAR) snprintf(b, sizeof b, "what you're wearing"); else if (g_selMain == M_PASS) { const int i = nextLock(levelOf(g_xp)); if (i >= 0) snprintf(b, sizeof b, "next: %s", unlockName(i)); else snprintf(b, sizeof b, "goals"); }
    if (b[0]) { uiRect(0, 334, UIW, 26, K_PANEL); uiText(34, 341, b, K_TXT); }
    if (st) { setMtn(mtnSlot() + st); g_au.ui(S_TRICK, 0.35f, st > 0 ? 1.2f : 0.8f); } if (sd) { setDiff(g_diff + sd); g_au.ui(S_TRICK, 0.3f, sd > 0 ? 1.1f : 0.9f); }
}

// ---------------------------------------------------------------- gear: what you own for a slot, and what the one you're on does. Slots with nothing to choose from aren't there yet
static int gearOwned(int slot, int* ids) { int n, k = 0; gearList(slot, n); if (slot == 5 && !isOpen(U_PERK2, 0)) return 0; for (int i = 0; i < n; i++) if (isOpen(slot, i)) ids[k++] = i; return k; }
static void drawGear() {
    dim(0.60f); uiText(24, 14, "GEAR", 0xffffffff, 3); int ids[16], vis[GSLOTS], nv = 0, p = 0; for (int s = 0; s < GSLOTS; s++) if (gearOwned(s, ids) > 1) { if (s == g_gearSlot) p = nv; vis[nv++] = s; }
    int ds = 0; if (key('A', VK_LEFT) || key('Q')) ds = -1; if (key('D', VK_RIGHT) || key('E')) ds = 1; const int was = g_gearSlot; const float TW = 98.6f; p = (p + ds + nv) % nv;
    for (int i = 0; i < nv; i++) if (clicked(24 + i * TW, 60, TW - 3, 22)) p = i; g_gearSlot = vis[p]; if (g_gearSlot != was) { g_gearItem = g_gear[g_gearSlot]; tick(1.1f); }
    if (nv > 1) for (int i = 0; i < nv; i++) { const float x = 24 + i * TW; const bool on = i == p; uiRect(x, 60, TW - 3, 22, on ? 0x34507eff : over(x, 60, TW - 3, 22) ? 0x26324ae0 : K_PANEL); if (on) uiRect(x, 80, TW - 3, 2, K_GOLDC); uiTextC(x + (TW - 3) / 2, 65, GSLOT[vis[i]], on ? 0xffffffff : 0xb8c8d8ff); }
    int total; const GearItem* L = gearList(g_gearSlot, total); const int n = gearOwned(g_gearSlot, ids); int k = 0; for (int i = 0; i < n; i++) if (ids[i] == g_gearItem) k = i; listKeys(k, n); g_gearItem = ids[k];
    for (int i = 0; i < n; i++) { const int id = ids[i]; const float y = 92 + i * 24.0f; const bool worn = g_gear[g_gearSlot] == id; if (over(24, y, 250, 24) && g_mMoved) g_gearItem = id; const bool on = g_gearItem == id;
        uiRect(24, y, 250, 24, on ? 0x34507eff : K_PANEL); if (on) uiRect(24, y, 3, 24, K_GOLDC); if (worn) uiDisc(41, y + 12, 4, K_GOLDC, 12); uiText(54, y + 6, L[id].name, worn ? K_GOLDC : on ? 0xffffffff : 0xc8d4e0ff);
        if (clicked(24, y, 250, 24) || (on && key(VK_RETURN, VK_SPACE))) { g_gearItem = id; if (!worn) { equip(g_gearSlot, id); saveCfg(); g_au.ui(S_SWITCH, 0.5f, 1.2f); } } }
    const GearItem& g = L[g_gearItem]; uiText(296, 96, g.name, 0xffffffff, 2); const float y = wrapText(296, 128, 320, g.good, K_GOOD, 16); if (g.bad[0] && strncmp(g.bad, "nothing", 7)) wrapText(296, y, 320, g.bad, K_BAD, 16);
    if (footer("ESC  back") || key(VK_ESCAPE, 'G') || key(VK_RBUTTON)) { g_screen = SC_MAIN; tick(0.8f); }
}

// ---------------------------------------------------------------- the ski pass: your level, the next thing it opens, three goals
static void drawPass() {
    dim(0.60f); char b[96], q[48]; uiText(24, 14, "SKI PASS", 0xffffffff, 3); panel(24, 66, 420, 92); levelBar(38, 76, 392, g_xp); const int nx = nextLock(levelOf(g_xp));
    if (nx >= 0) { const Unlock& u = UNLOCKS[nx]; snprintf(b, sizeof b, "next: %s", unlockName(nx)); uiText(38, 119, b, K_GOLDC); int c; uiText(38, 136, u.slot == U_MTN ? "a new mountain" : u.slot == U_PERK2 ? "wear two perks at once" : u.slot == U_GUN ? GUNGOOD[u.item] : gearList(u.slot, c)[u.item].good, K_DIM); } else uiText(38, 122, "everything is open", K_DIM);
    uiText(24, 178, "GOALS", 0xffeec8ff, 2); listKeys(g_selGoal, 3);
    for (int i = 0; i < 3; i++) { const float y = 206 + i * 34.0f; if (over(24, y, 420, 32) && g_mMoved) g_selGoal = i; const bool on = g_selGoal == i; uiRect(24, y, 420, 32, on ? 0x34507ed0 : K_PANEL); if (on) uiRect(24, y, 3, 32, K_GOLDC); const GoalSlot& g = g_goal[i]; if (g.id < 0) continue;
        goalText(g.id, b, sizeof b); const long long need = goalNeed(g.id); const bool sum = GOALS[g.id].kind == G_SUM && need > 1; uiText(38, y + (sum ? 6 : 10), b, K_TXT); if (sum) { bar(38, y + 22, 300, 4, (float)((double)g.n / need), 0x5080c0ff); snprintf(q, sizeof q, "%lld/%lld", g.n, need); uiTextR(430, y + 10, q, K_DIM); }
        if (g_state == ST_TITLE && ((on && key(VK_RETURN, 'R')) || clicked(24, y, 420, 32))) { goalSwap(i); saveCfg(); g_au.ui(S_SWITCH, 0.45f, 1.2f); } }
    if (footer("ENTER  a different goal     ESC  back") || key(VK_ESCAPE) || key(VK_RBUTTON)) { g_screen = SC_MAIN; tick(0.8f); }
}

// ---------------------------------------------------------------- options: what everybody looks for first, the rest behind MORE
struct Opt { const char* n; float* v; float lo, hi, def; };
static const Opt OPTS[9] = { { "MOUSE SPEED", &g_sens, 0.1f, 3, 1 }, { "LEFT / RIGHT (A D)", &g_turnSens, 0.2f, 1.8f, 1 },{ "FIELD OF VIEW", &T_FOV, 60, 120, 80 }, { "VOLUME", &T_MASTER, 0, 1.5f, 0.8f }, { "MUSIC", &T_MUSVOL, 0, 1.5f, 0.55f }, { "SCREEN SHAKE", &T_SHAKE, 0, 2, 1 }, { "SOUND EFFECTS", &T_SFXVOL, 0, 2, 0.8f }, { "SPEED BLUR", &T_SMEAR, 0, 2, 1 }, { "BLOOD", &T_BLOOD, 0, 4, 2 } };
static void drawOptions() {
    const bool more = g_optMore; const int i0 = more ? 6 : 0, ns = more ? 3 : 6, n = more ? 7 : 10; const float X = 24, W = 500, H = 26, Y0 = 64; char b[32]; bool save = false, back = false; int s = 0;
    dim(0.60f); uiText(24, 14, more ? "MORE OPTIONS" : "OPTIONS", 0xffffffff, 3); panel(X, Y0 - 4, W, n * H + 8); listKeys(g_selOpt, n);
    for (int i = 0; i < ns; i++) { const Opt& o = OPTS[i0 + i]; const float y = Y0 + i * H, sx = 200, sw = 250; const bool mus = o.v == &T_MUSVOL; if (over(X, y, W, H) && g_mMoved && g_optDrag < 0) g_selOpt = i; const bool on = g_selOpt == i; if (on) { uiRect(X, y, W, H, 0x34507ed0); uiRect(X, y, 3, H, K_GOLDC); }
        uiText(34, y + 7, o.n, on ? 0xffffffff : 0xc8d4e0ff); float v = *o.v; if (on && key('A', VK_LEFT)) v -= (o.hi - o.lo) / 20; if (on && key('D', VK_RIGHT)) v += (o.hi - o.lo) / 20; if (clicked(sx - 8, y, sw + 16, H)) g_optDrag = i; if (g_optDrag == i) { v = o.lo + (o.hi - o.lo) * clampf((g_mx - sx) / sw, 0, 1); if (!g_down[VK_LBUTTON]) { g_optDrag = -1; save = true; } } if ((on && key(VK_BACK)) || (over(X, y, W, H) && key(VK_RBUTTON))) v = o.def;
        v = clampf(v, tmin(o.lo, *o.v), tmax(o.hi, *o.v)); if (v != *o.v) { *o.v = v; if (mus) g_music = true; if (g_optDrag != i) save = true; } const float k = clampf((*o.v - o.lo) / (o.hi - o.lo), 0, 1); uiRect(sx, y + 12, sw, 3, 0x404a5aff); uiRect(sx, y + 12, sw * k, 3, 0x6090d0ff); uiRect(floorf(sx + sw * k) - 2, y + 8, 5, 11, 0xffffffff);
        if (o.v == &g_sens) snprintf(b, sizeof b, "%.2f", *o.v); else if (o.v == &T_FOV) snprintf(b, sizeof b, "%.0f", *o.v); else snprintf(b, sizeof b, "%.0f%%", *o.v / o.def * 100); uiTextR(514, y + 7, mus && !g_music ? "OFF" : b, K_TXT); }
    float y = Y0 + ns * H;
    if (!more) { row(6, g_selOpt, X, y, W, H, "FULLSCREEN", g_fullscreen ? "ON" : "OFF", &s); if (s) g_act = ACT_FULL; y += H;
        if (row(7, g_selOpt, X, y, W, H, "CONTROLS")) { g_screen = SC_HOW; tick(0.8f); } y += H; const bool go = row(8, g_selOpt, X, y, W, H, "MORE"); y += H; back = row(9,g_selOpt, X, y, W, H, "BACK"); if (go) { g_optMore = true; g_selOpt = 0; tick(); } }
    else { row(3, g_selOpt, X, y, W, H, "OPEN EVERYTHING ON THE PASS", g_unlockAll ? "ON" : "OFF", &s); if (s) { g_unlockAll = !g_unlockAll; save = true; tick(); } y += H; if (row(4, g_selOpt, X, y, W, H, "EVERY NUMBER IN THE GAME", "TAB", 0, K_DIM)) g_act = ACT_TUNE; y += H;
        if (row(5, g_selOpt, X, y, W, H, "PUT THE OPTIONS BACK TO NORMAL")) { for (auto& o : OPTS) *o.v = o.def; g_music = true; save = true; tick(); } y += H; back = row(6, g_selOpt, X, y, W, H, "BACK"); }
    if (save && !g_shots) { saveCfg(); saveTunes(); } if (footer("ESC  back")) back = true; if (back || key(VK_ESCAPE)) { tick(0.8f); if (more) { g_optMore = false; g_selOpt = 8; } else g_screen = SC_MAIN; }
}

// ---------------------------------------------------------------- the controls, for looking one up. A first run teaches them itself (hints, below)
static void drawHow() {
    dim(0.60f); uiText(24, 14, "CONTROLS", 0xffffffff, 3); panel(24, 60, 330, 268);
    static const char* A[][2] = { { "MOUSE", "aim, shoot, scope" }, { "A D", "turn" }, { "W", "a bit faster" }, { "S", "brake" }, { "SPACE", "hold, let go to jump" }, { "R", "reload" }, { "1-5  WHEEL", "weapons" }, { 0, "IN THE AIR" }, { "WHEEL", "flip" }, { "A D", "drift" }, { "W S", "a bit faster, slower" }, { "SHIFT", "grab" }, { "SPACE", "stomp down" } };
    float y = 68; for (auto& r : A) { if (r[0]) { uiText(38, y, r[0], K_GOLDC); uiText(150, y, r[1], K_TXT); y += 19; } else { y += 5; uiText(38, y, r[1], 0xffeec8ff); y += 19; } }
    footer("ESC  back"); if (key(VK_ESCAPE, VK_RETURN) || key(VK_LBUTTON, VK_RBUTTON) || key(VK_SPACE)) { g_screen = SC_OPT; g_optMore = false; g_selOpt = 7; tick(0.8f); }
}

// ---------------------------------------------------------------- pause
static void drawPause() {
    dim(0.55f); uiText(24, 24, "PAUSED", 0xffffffff, 4); const float X = 24, W = 220; float y = 100; panel(X, y - 4, W, 4 * 24 + 8); listKeys(g_selPause, 4);
    if (row(0, g_selPause, X, y, W, 24, "RESUME")) g_act = ACT_RESUME; y += 24; if (row(1, g_selPause, X, y, W, 24, "OPTIONS")) openScreen(SC_OPT); y += 24;
    if (row(2, g_selPause, X, y, W, 24, "RESTART")) g_act = ACT_RESTART; y += 24; if (row(3, g_selPause, X, y, W, 24, "END THE RUN")) g_act = ACT_TITLE;
    if (key(VK_ESCAPE)) g_act = ACT_RESUME; if (key('R')) g_act = ACT_RESTART; if (key('Q')) g_act = ACT_TITLE;
    if (g_goalsOn) { uiText(24, 230, "GOALS", 0xffeec8ff); goalLines(24, 250, 300, 18); }
    float py = 100; for (int i = 0; i < PK_COUNT; i++) if (g_perk[i]) { if (py == 100) { uiText(400, py, "PERKS", 0xffeec8ff); py = 120; } char b[40]; snprintf(b, sizeof b, "%s%s", PERKS[i].name, g_perk[i] > 1 ? (g_perk[i] > 2 ? " III" : " II") : ""); uiText(400, py, b, K_TXT); py += 16; }
}

// ---------------------------------------------------------------- the end of a run: the score, three numbers, and what it brought you
static void drawOver(float t) {
    dim(tmin(0.62f, t * 0.8f)); char b[96], q[40]; g_uiAlpha = clampf((t - 0.25f) / 0.3f, 0, 1); uiText(24, 20, P.dead ? "WIPED OUT" : "RUN OVER", P.dead ? 0xff5040ff : 0xffffffff, 3);
    fmtN(S.total, q, sizeof q); uiText(24, 76, q, 0xffffffff, 4);
    if (g_runTuned) uiText(24, 130, "sliders moved: this one doesn't count", K_BAD); else if (g_newBest) uiText(24, 130, "NEW BEST", fmodf(t, 0.6f) < 0.4f ? K_GOLDC : 0xffffffff, 2); else if (curBest() > 0) { fmtN(curBest(), q, sizeof q); snprintf(b, sizeof b, "best %s", q); uiText(24, 130, b, K_DIM); }
    char v[3][40]; snprintf(v[0], 40, "%.1f km", (P.pos.z - P.startZ) / 1000); snprintf(v[1], 40, "%d", S.kills); fmtN(S.bestCombo, v[2], 40); static const char* N[3] = { "distance", "kills", "best combo" }; for (int i = 0; i < 3; i++) { uiText(24, 172 + i * 20.0f, N[i], K_DIM); uiTextR(250, 172 + i * 20.0f, v[i], K_TXT); }
    if (ER.on) { const float k = smooth(0.7f, 2.0f, t); const long long xp = ER.xp0 + (long long)(ER.total * (double)k); panel(330, 66, 286, 222); levelBar(344, 78, 258, xp); float y = 122;
        auto line = [&](const char* s, u32 c) { uiText(344, y, s, c); y += 18; }; if (ER.medal) { snprintf(b, sizeof b, "%s medal", MEDALN[tmax(0, ER.medalN - 1)]); line(b, MEDALC[tmax(0, ER.medalN - 1)]); }
        for (int i = 0; i < 3; i++) if (ER.goalId[i] >= 0) { char t2[40]; fmtN(ER.goalNeed_[i], t2, sizeof t2); snprintf(b, sizeof b, GOALS[ER.goalId[i]].text, t2); uiTextR(602, y, "DONE", K_GOLDC); line(b, K_TXT); }
        y += 4; int news = 0, extra = 0; if (!g_unlockAll) for (int l = ER.lvl0 + 1; l <= ER.lvl1 && l <= TOPLVL; l++) { if (g_own >> (l - 2) & 1 || levelOf(xp) < l) continue; if (y > 240) { extra++; continue; } uiRect(336, y - 2, 274, 20, 0x6a4e10c0); snprintf(b, sizeof b, "NEW: %s", unlockName(l - 2)); uiText(344, y + 2, b, K_GOLDC); if (UNLOCKS[l - 2].slot == U_GUN) { snprintf(b, sizeof b, "press %d", UNLOCKS[l - 2].item + 1); uiTextR(602, y + 2, b, K_TXT); } y += 23; news++; }
        if (extra) { snprintf(b, sizeof b, "and %d more", extra); uiText(344, y, b, K_GOLDC); } const int nx = nextLock(ER.lvl1); if (!news && nx >= 0) { snprintf(b, sizeof b, "next: %s", unlockName(nx)); uiText(344, y, b, K_DIM); } }
    g_uiAlpha = 1; if (t < 0.9f) return;
    // one row of buttons
    static const char* BT[3] = { "AGAIN", "GEAR", "TITLE" }; if (key('A', VK_LEFT) || key('W', VK_UP)) { g_selOver = (g_selOver + 2) % 3; tick(); } if (key('D', VK_RIGHT) || key('S', VK_DOWN)) { g_selOver = (g_selOver + 1) % 3; tick(); }
    for (int i = 0; i < 3; i++) { const float x = 24 + i * 199.0f, w = 194; if (over(x, 308, w, 28) && g_mMoved) g_selOver = i; const bool on = g_selOver == i; uiRect(x, 308, w, 28, on ? 0x34507eff : K_PANEL); if (on) uiRect(x, 334, w, 2, K_GOLDC); uiTextC(x + w / 2, 316, BT[i], on ? 0xffffffff : 0xb8c8d8ff);
        if (clicked(x, 308, w, 28) || (on && key(VK_RETURN, VK_SPACE))) { if (i == 0) g_act = ACT_START; else if (i == 2) g_act = ACT_TITLE; else openScreen(SC_GEAR); } }
    if (key('G')) openScreen(SC_GEAR); if (key('R')) g_act = ACT_START; if (key(VK_ESCAPE)) g_act = ACT_TITLE;
}

// ---------------------------------------------------------------- during a run
// the controls, one at a time, each when it's some use, until you've done it (or had it in front of you for long enough). Kept in the save
enum { HT_TURN, HT_JUMP, HT_SHOOT, HT_AIR, HT_SCOPE, HT_WEAPON, HT_RELOAD, HT_N };
static const u32 HINTS_ALL = (1u << HT_N) - 1; static float g_hintT[HT_N] = {}; static bool g_hintDid[HT_N] = {}; static int g_hintUp = -1; static float g_hintGap = 0;
static int hintPick() {
    auto has = [](int h) { return (g_hintDone >> h & 1) != 0; };
    if (g_lesUp >= 0 || g_shOn) return -1;   // (it uses the same spot as everything else that's said, so it waits)
    if (!has(HT_AIR) && has(HT_JUMP) && !P.ground && P.airT > 0.25f) return HT_AIR; if (!has(HT_RELOAD) && P.mag[P.weapon] <= 0 && WD[P.weapon].mag > 0 && !outOf(P.weapon)) return HT_RELOAD;
    if (g_playT < 1.0f || g_hintGap > 0 || g_lesUp >= 0) return -1; if (!has(HT_TURN)) return HT_TURN; if (!has(HT_JUMP)) return HT_JUMP; if (!has(HT_SHOOT)) return HT_SHOOT; if (g_atWar && !has(HT_SCOPE)) return HT_SCOPE; if (g_atWar && S.kills >= 2 && !has(HT_WEAPON) && anyGun()) return HT_WEAPON; return -1;
}
static void hintStep(float dt) {
    if ((g_hintDone & HINTS_ALL) == HINTS_ALL) { g_hintUp = -1; return; } g_hintGap = tmax(0.0f, g_hintGap - dt);
    const bool now[HT_N] = { g_down['A'] || g_down['D'], P.jumpPow > 0.95f && g_playT - g_jumpAt < 0.3f /* (a full one: held, then let go) */, g_atWar, !P.ground && (P.flipWant != 0 || g_down[VK_SHIFT]), g_down[VK_RBUTTON], P.weapon != W_RIFLE, P.reloadT > 0 };
    const int h = hintPick(); g_hintUp = h; if (h < 0) return; g_hintT[h] += dt; g_hintDid[h] |= now[h]; if ((g_hintDid[h] && g_hintT[h] > 1.0f) || g_hintT[h] > (h == HT_SHOOT || h == HT_JUMP ? 25.0f : 12.0f)) { g_hintDone |= 1u << h; g_hintGap = 1.5f; }
}
static void drawHint() {
    if (g_hintUp < 0) return; static const char* K[HT_N][2] = { { "A D", "turn" }, { "HOLD SPACE", "then let go to jump" }, { "CLICK", "shoot, when you want a fight" }, { "WHEEL", "flip, then land straight" }, { "RIGHT CLICK", "look through the scope" }, { "WHEEL", "your other guns" }, { "R", "reload" } };
    const char* const* h = K[g_hintUp]; const float a = textW(h[0], 2), w = a + 14 + textW(h[1], 2), x = floorf((UIW - w) / 2), y = 122; uiRect(x - 12, y - 7, w + 24, 37, 0x0a0e18b0); uiText(x, y, h[0], K_GOLDC, 2); uiText(x + a + 14, y, h[1], 0xffffffff, 2);
}
// the three goals, for the first few seconds of a run (not while you're still learning the keys)
static void goalIntro() {
    if (!g_goalsOn || g_playT > 5 || g_playT - g_perkAt < 5 || ((g_hintDone | (anyGun() ? 0 : 1u << HT_WEAPON)) & HINTS_ALL) != HINTS_ALL) return; g_uiAlpha = clampf(g_playT * 3, 0, 1) * clampf(5 - g_playT, 0, 1); for (int i = 0; i < 3; i++) if (g_goal[i].id >= 0) { char b[64]; goalText(g_goal[i].id, b, sizeof b); uiText(14, 168 + i * 16.0f, b, 0xffeec8ff); } g_uiAlpha = 1;
}
// whichever one is up
static void drawMenus(float realT, float stateT) {
    if (g_state == ST_PLAY) return;
    switch (g_screen) { case SC_GEAR: drawGear(); return; case SC_PASS: drawPass(); return; case SC_OPT: drawOptions(); return; case SC_HOW: drawHow(); return; }
    if (g_state == ST_TITLE) drawTitle(realT); else if (g_state == ST_PAUSE) drawPause(); else drawOver(stateT);
}

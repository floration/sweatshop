#pragma once
// ---- the world editor (F2): build every sector of the world by hand and save it to world.txt ----
// Left: the 8x8 world (pick a sector) and the sector's name, biome and level.
// Middle: the sector's map. Left-click a place to select it, drag to move it, right-click empty ground to
// add a place of the chosen kind, right-click another place to add or remove a path to the selected one.
// Right: the kinds of place, the selected place (name, level, delete), save and close.
// Sectors you change become hand-made and are written to world.txt; the rest stay generated.

static int g_edSX = START_X, g_edSY = START_Y, g_edSel = -1, g_edKind = NK_CLEARING, g_edField = 0;
static int g_edHoverEdge = -1;   // the path row under the mouse in the side panel (drawn highlighted on the map next frame)
static bool g_edDrag = false, g_edMoved = false, g_edUnsaved = false;
static float g_edDX = 0, g_edDY = 0;
static bool g_edDirty[WORLD][WORLD];
static std::string g_edMsg; static double g_edMsgT = 0;
static std::string g_edTyped; static int g_edBacks = 0;   // this frame's typing, for the focused text field
enum { EF_NONE, EF_SECNAME, EF_NODENAME };

static void edSay(const std::string& m) { g_edMsg = m; g_edMsgT = wallSec(); }
static void edTouch() { g_handmade[g_edSX][g_edSY] = true; g_edDirty[g_edSX][g_edSY] = true; g_edUnsaved = true; }
static bool edCtrl() { return (GetKeyState(VK_CONTROL) & 0x8000) != 0; }
static bool edShift() { return (GetKeyState(VK_SHIFT) & 0x8000) != 0; }

static int edFindEdge(const Sector& S, int a, int b) { for (int e = 0; e < S.ne; e++) if ((S.ea[e] == a && S.eb[e] == b) || (S.ea[e] == b && S.eb[e] == a)) return e; return -1; }
static void edToggleEdge(Sector& S, int a, int b) {
    int e = edFindEdge(S, a, b);
    if (e >= 0) { for (int k = e; k + 1 < S.ne; k++) { S.ea[k] = S.ea[k + 1]; S.eb[k] = S.eb[k + 1]; S.ed[k] = S.ed[k + 1]; } S.ne--; edSay("path removed"); }
    else if (S.ne >= MAXE) { edSay(fmt("a sector can't have more than %d paths", MAXE)); return; }
    else { addEdge(S, a, b); edSay("path added"); }
    edTouch();
}
static void edDeleteNode(Sector& S, int i) {
    int ne = 0;
    for (int e = 0; e < S.ne; e++) {
        int a = S.ea[e], b = S.eb[e]; if (a == i || b == i) continue;
        S.ea[ne] = a > i ? a - 1 : a; S.eb[ne] = b > i ? b - 1 : b; S.ed[ne] = S.ed[e]; ne++;
    }
    S.ne = ne;
    for (int j = i; j + 1 < S.nn; j++) { S.n[j] = S.n[j + 1]; g_nodeNameOv[g_edSX][g_edSY][j] = g_nodeNameOv[g_edSX][g_edSY][j + 1]; }
    g_nodeNameOv[g_edSX][g_edSY][S.nn - 1].clear();
    S.nn--; g_edSel = -1; edTouch(); edSay("place deleted");
}
static int edAddNode(Sector& S, float x, float y) {
    if (S.nn >= MAXN) { edSay(fmt("a sector can't have more than %d places", MAXN)); return -1; }
    Node n; n.x = x; n.y = y; n.kind = g_edKind; n.level = S.level; n.exitDir = -1;
    if (n.kind == NK_EXIT) snapExit(n);
    int id = S.nn; S.n[S.nn++] = n; g_nodeNameOv[g_edSX][g_edSY][id].clear();
    edTouch(); edSay(fmt("added a %s", KD[n.kind].name));
    return id;
}

static void edOpen() {
    if (g_editOn) return;
    g_editOn = true; g_edSX = st.sx; g_edSY = st.sy; g_edSel = -1; g_edField = 0; g_edDrag = false;
    edSay("world editor: your changes go to world.txt");
    sfx(SFX_CLICK);
}
static bool edSave() {
    std::string t = worldToText();
    FILE* f = fopen(g_worldPath.c_str(), "wb");
    if (!f) { edSay("couldn't write " + g_worldPath); sfx(SFX_ERR); return false; }
    fwrite(t.data(), 1, t.size(), f); fclose(f);
    int n = 0; for (int x = 0; x < WORLD; x++) for (int y = 0; y < WORLD; y++) n += g_handmade[x][y];
    g_edUnsaved = false; edSay(fmt("saved %d hand-made sector%s to world.txt", n, n == 1 ? "" : "s")); sfx(SFX_COIN);
    LOG("editor: saved %d sectors to %s", n, g_worldPath.c_str());
    return true;
}
// back to the game: anything you changed loses its progress, and you're put somewhere valid
static void edClose() {
    if (g_edUnsaved) edSave();
    g_editOn = false; g_edField = 0; g_edDrag = false;
    bool curDirty = g_edDirty[st.sx][st.sy];
    for (int x = 0; x < WORLD; x++) for (int y = 0; y < WORLD; y++) if (g_edDirty[x][y]) {
        memset(&st.sec[x][y], 0, sizeof st.sec[x][y]); memset(st.found[x][y], 0, sizeof st.found[x][y]); g_edDirty[x][y] = false;
    }
    if (g_handmade[START_X][START_Y] && sector(START_X, START_Y).nn == 0) { g_handmade[START_X][START_Y] = false; g_secGen[START_X][START_Y] = false; }
    if (curDirty) {
        st.traveling = 0; st.running = 0; g_run.on = false;
        if (curSec().nn == 0) { st.sx = START_X; st.sy = START_Y; }
        Sector& S = curSec(); st.node = 0;
        for (int i = 0; i < S.nn; i++) if (S.n[i].kind == NK_TOWN) { st.node = i; break; }
        SectorProg& P = curProg(); P.visited = 1; P.nodeVisited |= 1u << st.node; P.charted[st.node] = 100;
        revealPaths(st.sx, st.sy, st.node);
        logLine(C_CYN, "the world changed around you. this sector starts fresh.");
    }
    g_nameReady = false;
    sfx(SFX_CLICK);
}

// a one-line text field; typing goes to it while it's focused (click it, enter or esc to finish)
static void edField(int x, int y, int w, int id, std::string& val, const std::string& placeholder, int maxLen) {
    bool focus = g_edField == id, hv = hov(x, y, w, 14);
    fill(x, y, w, 14, focus ? shade(C_FRAME, .5f) : hv ? C_HOV : C_BG);
    box(x, y, w, 14, focus ? C_HI : C_FRAME);
    if (focus) {
        for (int i = 0; i < g_edBacks && !val.empty(); i++) val.pop_back();
        for (char c : g_edTyped) if (c != '"' && (int)val.size() < maxLen) val += c;
    }
    int tx = x + 4;
    if (val.empty() && !focus) text(tx, y + 1, fitText(placeholder, w - 8), C_DIM);
    else {
        std::string shown = val; while (textW(shown) > w - 12 && !shown.empty()) shown.erase(0, 1);
        int ex = text(tx, y + 1, "\x01" + shown, C_HI);
        if (focus && ((int)(wallSec() * 2) & 1)) vline(ex + 1, y + 3, y + 11, C_HI);
    }
    if (clickIn(x, y, w, 14)) { g_edField = id; sfx(SFX_CLICK); }
}
// - n + for a number
static void edStepper(int x, int y, const char* label, int& v, int lo, int hi, bool& changed) {
    text(x, y, label, C_DIM);
    int bx = x + 60;
    if (chBtn(bx, y - 2, 14, 14, "-", v > lo)) { v--; changed = true; }
    textC(bx + 30, y, fmt("%d", v), C_HI);
    if (chBtn(bx + 46, y - 2, 14, 14, "+", v < hi)) { v++; changed = true; }
}

// what looks wrong in a sector (shown under its settings)
static std::vector<std::string> edWarnings(int sx, int sy) {
    std::vector<std::string> w; Sector& S = sector(sx, sy);
    if (S.nn == 0) { w.push_back("empty: you can't walk in here"); return w; }
    // everything reachable from the first place?
    std::vector<int> seen(S.nn, 0), q{ 0 }; seen[0] = 1;
    for (size_t h = 0; h < q.size(); h++) for (int e = 0; e < S.ne; e++) { int o = S.ea[e] == q[h] ? S.eb[e] : S.eb[e] == q[h] ? S.ea[e] : -1; if (o >= 0 && !seen[o]) { seen[o] = 1; q.push_back(o); } }
    int cut = 0; for (int i = 0; i < S.nn; i++) cut += !seen[i];
    if (cut) w.push_back(fmt("%d place%s not connected to the rest", cut, cut == 1 ? "" : "s"));
    for (int i = 0; i < S.nn; i++) {
        const Node& n = S.n[i]; if (n.kind != NK_EXIT) continue;
        int tx = sx + DX[n.exitDir], ty = sy + DY[n.exitDir];
        static const char* DN[4] = { "north", "east", "south", "west" };
        if (tx < 0 || ty < 0 || tx >= WORLD || ty >= WORLD) { w.push_back(fmt("the %s exit leads off the world", DN[n.exitDir])); continue; }
        Sector& T = sector(tx, ty); bool back = false;
        for (int j = 0; j < T.nn; j++) if (T.n[j].kind == NK_EXIT && T.n[j].exitDir == (n.exitDir + 2) % 4) back = true;
        if (T.nn == 0) w.push_back(fmt("the %s exit leads to empty %s", DN[n.exitDir], secCode(tx, ty).c_str()));
        else if (!back) w.push_back(fmt("%s has no exit back (%s side)", secCode(tx, ty).c_str(), DN[(n.exitDir + 2) % 4]));
    }
    if (sx == START_X && sy == START_Y) { bool town = false; for (int i = 0; i < S.nn; i++) town |= S.n[i].kind == NK_TOWN; if (!town) w.push_back("the start sector has no town"); }
    return w;
}

static void edKeys() {
    g_edTyped.clear(); g_edBacks = 0;
    for (int k : g_in.keys) {
        if (g_edField) {
            if (k == VK_RETURN || k == VK_ESCAPE || k == VK_TAB) g_edField = 0;
            else if (k == VK_BACK) g_edBacks++;
            continue;
        }
        if (k == VK_F2 || k == VK_ESCAPE) { edClose(); break; }
        if (k == 'S' && edCtrl()) edSave();
        else if ((k == VK_DELETE || k == VK_BACK) && g_edSel >= 0) edDeleteNode(sector(g_edSX, g_edSY), g_edSel);
    }
    if (g_edField) for (char c : g_in.chars) if (c >= 32 && c < 127) g_edTyped += c;
    g_in.keys.clear(); g_in.chars.clear();
}

static void edWorldPanel(int x, int y, int w, int h) {
    int cy = panel(x, y, w, h, "world", C_HI, g_edUnsaved ? "unsaved" : "", C_YEL);
    const int CS = 29, gx = x + (w - CS * WORLD) / 2;
    for (int sy = 0; sy < WORLD; sy++) for (int sx = 0; sx < WORLD; sx++) {
        int cx = gx + sx * CS, cyy = cy + sy * CS;
        bool hm = g_handmade[sx][sy];
        const Sector& S = sector(sx, sy);
        u32 wc = lookC(S, LK_WCOL);
        fill(cx + 1, cyy + 1, CS - 2, CS - 2, S.look[LK_WCOL] >= 0 ? dimc(wc, hm ? .45f : .25f) : shade(BD[S.biome].col, hm ? .4f : .2f));
        patFill(lookP(S, LK_WPAT), cx + 1, cyy + 1, CS - 2, CS - 2, hm ? (S.look[LK_WCOL] >= 0 ? wc : shade(BD[S.biome].col, .7f)) : wc);
        textC(cx + CS / 2, cyy + 4, secCode(sx, sy), hm ? C_HI : C_DIM);
        if (sx == START_X && sy == START_Y) textC(cx + CS / 2, cyy + 15, "start", C_YEL);
        else if (sx == st.sx && sy == st.sy) textC(cx + CS / 2, cyy + 15, "you", C_CYN);
        bool sel = sx == g_edSX && sy == g_edSY, hv = hov(cx, cyy, CS, CS);
        if (sel) box(cx, cyy, CS, CS, C_HI); else if (hv) box(cx, cyy, CS, CS, C_TXT);
        if (hv) g_tip = fmt("%s %s\n%s, lv %d, %d places\n%s", secCode(sx, sy).c_str(), S.name, BD[S.biome].name, S.level, S.nn, hm ? "hand-made" : "generated (edit it to make it hand-made)");
        if (clickIn(cx, cyy, CS, CS)) { g_edSX = sx; g_edSY = sy; g_edSel = -1; g_edField = 0; sfx(SFX_CLICK); }
    }
    int ry = cy + CS * WORLD + 8;
    text(x + 8, ry, "bright = hand-made, dim = generated", C_DIM); ry += LH + 6;
    dashH(x + 6, x + w - 7, ry, C_FRAME); ry += 6;

    Sector& S = sector(g_edSX, g_edSY);
    text(x + 8, ry, fmt("sector %s", secCode(g_edSX, g_edSY).c_str()), C_HI);
    textR(x + w - 8, ry, g_handmade[g_edSX][g_edSY] ? "hand-made" : "generated", g_handmade[g_edSX][g_edSY] ? C_GRN : C_DIM); ry += LH + 4;
    text(x + 8, ry + 1, "name", C_DIM);
    std::string nm = S.name; edField(x + 60, ry, w - 68, EF_SECNAME, nm, "(no name)", 38);
    if (nm != S.name) { snprintf(S.name, sizeof S.name, "%s", nm.c_str()); edTouch(); }
    ry += 20;
    text(x + 8, ry, "biome", C_DIM);
    if (chBtn(x + 60, ry - 2, 14, 14, "<")) { S.biome = (S.biome + BIOME_N - 1) % BIOME_N; edTouch(); }
    textC(x + 60 + 56, ry, BD[S.biome].name, BD[S.biome].col);
    if (chBtn(x + 60 + 98, ry - 2, 14, 14, ">")) { S.biome = (S.biome + 1) % BIOME_N; edTouch(); }
    ry += LH + 6;
    bool ch = false; edStepper(x + 8, ry, "level", S.level, 1, 99, ch); if (ch) edTouch(); ry += LH + 6;
    text(x + 8, ry, fmt("%d / %d places, %d / %d paths", S.nn, MAXN, S.ne, MAXE), C_TXT); ry += LH + 6;
    if (btn(x + 8, ry, 70, 18, "clear", S.nn > 0)) {
        S.nn = 0; S.ne = 0; for (int i = 0; i < MAXN; i++) g_nodeNameOv[g_edSX][g_edSY][i].clear();
        g_edSel = -1; edTouch(); edSay(fmt("%s cleared", secCode(g_edSX, g_edSY).c_str()));
    }
    if (hov(x + 8, ry, 70, 18)) g_tip = "remove every place and path in this sector\n(it stays hand-made, so it saves empty)";
    if (btn(x + 84, ry, w - 92, 18, "back to random", g_handmade[g_edSX][g_edSY])) {
        g_handmade[g_edSX][g_edSY] = false; g_secGen[g_edSX][g_edSY] = false;
        for (int i = 0; i < MAXN; i++) g_nodeNameOv[g_edSX][g_edSY][i].clear();
        g_edDirty[g_edSX][g_edSY] = true; g_edUnsaved = true; g_edSel = -1; edSay("back to the generated sector");
    }
    if (hov(x + 84, ry, w - 92, 18)) g_tip = "throw away the hand-made version:\nthis sector goes back to being generated";
    ry += 26;
    dashH(x + 6, x + w - 7, ry, C_FRAME); ry += 6;
    auto warn = edWarnings(g_edSX, g_edSY);
    text(x + 8, ry, warn.empty() ? "no problems" : "problems", warn.empty() ? C_GRN : C_ORG); ry += LH + 2;
    for (auto& s : warn) { if (ry > y + h - 18) break; for (auto& l : wrapText(s, w - 20)) { text(x + 12, ry, l, C_ORG); ry += LH; } }
}

static void edMapPanel(int x, int y, int w, int h) {
    Sector& S = sector(g_edSX, g_edSY);
    int cy = panel(x, y, w, h, secCode(g_edSX, g_edSY) + " " + S.name, BD[S.biome].col, fmt("lv %d", S.level), C_TXT, FR_FANCY);
    Inner in = frameInner(FR_FANCY);
    int aw = w - in.l - in.r, ah = y + h - in.b - cy;
    int side = tmin(aw, ah), ax = x + in.l + (aw - side) / 2, ay = cy;
    fill(ax, ay, side, side, C_BG);
    patFill(lookP(S, LK_MPAT), ax, ay, side, side, lookC(S, LK_MCOL));
    box(ax, ay, side, side, shade(C_FRAME, .6f));
    int mx0 = ax + 8, my0 = ay + 8, mw = side - 16, mh = side - 16;
    auto pix = [&](const Node& n, int& px_, int& py_) { px_ = mx0 + (int)(n.x * mw); py_ = my0 + (int)(n.y * mh); };
    // which place is under the mouse
    int hit = -1;
    for (int i = 0; i < S.nn; i++) { int nx, ny; pix(S.n[i], nx, ny); if (hov(nx - 10, ny - 10, 21, 21)) hit = i; }
    bool inMap = hov(ax, ay, side, side);
    float fx = tclamp((g_in.mx - mx0) / (float)mw, 0.02f, 0.98f), fy = tclamp((g_in.my - my0) / (float)mh, 0.02f, 0.98f);
    // mouse
    if (g_in.click && inMap) {
        g_in.click = false; g_edField = 0;
        if (hit >= 0 && edShift() && g_edSel >= 0 && hit != g_edSel) edToggleEdge(S, g_edSel, hit);
        else if (hit >= 0) { g_edSel = hit; g_edDrag = true; g_edMoved = false; g_edDX = S.n[hit].x - fx; g_edDY = S.n[hit].y - fy; }
        else g_edSel = -1;
    }
    if (g_in.rclick && inMap) {
        g_in.rclick = false; g_edField = 0;
        if (hit >= 0) { if (g_edSel >= 0 && hit != g_edSel) edToggleEdge(S, g_edSel, hit); else g_edSel = hit; }
        else { int id = edAddNode(S, fx, fy); if (id >= 0) { if (g_edSel >= 0 && edShift()) edToggleEdge(S, g_edSel, id); g_edSel = id; } }
    }
    if (g_edDrag) {
        if (!g_in.ldown || g_edSel < 0 || g_edSel >= S.nn) g_edDrag = false;
        else {
            Node& n = S.n[g_edSel]; float nx = tclamp(fx + g_edDX, 0.02f, 0.98f), ny = tclamp(fy + g_edDY, 0.02f, 0.98f);
            if (fabsf(nx - n.x) > 0.0005f || fabsf(ny - n.y) > 0.0005f) { n.x = nx; n.y = ny; if (n.kind == NK_EXIT) snapExit(n); if (!g_edMoved) { g_edMoved = true; } edTouch(); }
        }
    }
    // paths
    for (int e = 0; e < S.ne; e++) {
        int x0, y0, x1, y1; pix(S.n[S.ea[e]], x0, y0); pix(S.n[S.eb[e]], x1, y1);
        bool selE = g_edSel >= 0 && (S.ea[e] == g_edSel || S.eb[e] == g_edSel);
        bool hvE = e == g_edHoverEdge && g_edHoverEdge < S.ne;
        line(x0, y0, x1, y1, hvE ? C_HI : selE ? C_YEL : C_DIM, hvE ? 2 : 0);
        // each path's find chance at its middle (green "always" paths show nothing)
        if (S.ed[e] < 100) { int mx = (x0 + x1) / 2, my = (y0 + y1) / 2; std::string s = fmt("%d%%", (int)S.ed[e]); int tw = textW(s); fill(mx - tw / 2 - 2, my - 5, tw + 4, 11, C_BG); textC(mx, my - 4, s, selE || hvE ? C_YEL : C_GREY); }
    }
    g_edHoverEdge = -1;
    // a preview of the path a right-click would toggle
    if (g_edSel >= 0 && g_edSel < S.nn && hit >= 0 && hit != g_edSel) {
        int x0, y0, x1, y1; pix(S.n[g_edSel], x0, y0); pix(S.n[hit], x1, y1);
        line(x0, y0, x1, y1, edFindEdge(S, g_edSel, hit) >= 0 ? C_RED : C_GRN, 2);
    }
    // places
    for (int i = 0; i < S.nn; i++) {
        const Node& n = S.n[i]; int nx, ny; pix(n, nx, ny);
        u32 c = n.kind == NK_EXIT ? C_CYN : KD[n.kind].col;
        fill(nx - 9, ny - 9, 19, 19, C_BG);
        icon(kindIcon(n.kind), nx - 8, ny - 8, c);
        if (i == g_edSel) box(nx - 11, ny - 11, 23, 23, C_YEL); else if (i == hit) box(nx - 10, ny - 10, 21, 21, C_HI);
        std::string nm = n.kind == NK_EXIT ? fmt("to %s", secCode(g_edSX + DX[n.exitDir], g_edSY + DY[n.exitDir]).c_str()) : nodeName(g_edSX, g_edSY, i, KD[n.kind].name);
        textC(nx + 1, ny + 11, fitText(nm, 120), i == g_edSel ? C_HI : g_nodeNameOv[g_edSX][g_edSY][i].empty() ? C_DIM : C_TXT);
    }
    if (hit >= 0) {
        const Node& n = S.n[hit];
        g_tip = fmt("%s\n%s, lv %d", nodeName(g_edSX, g_edSY, hit, KD[n.kind].name).c_str(), KD[n.kind].name, n.level);
        if (g_edSel >= 0 && hit != g_edSel) g_tip += edFindEdge(S, g_edSel, hit) >= 0 ? "\n\nright-click: remove the path to the selected place" : "\n\nright-click: add a path from the selected place";
        else g_tip += "\n\ndrag to move. delete key removes it.";
    } else if (inMap && !g_edDrag) {
        int tx = g_in.mx + 12, ty = g_in.my + 10;
        text(tx, ty, fmt("right-click: add %s", KD[g_edKind].name), C_DIM);
    }
    if (S.nn == 0) textC(ax + side / 2, ay + side / 2 - 6, "empty sector: right-click to place things", C_DIM);
}

// ---- the look tab: this sector's backgrounds, colours and fight theme ----
static int g_edTab = 0, g_edPick = -1;   // side panel tab (0 places, 1 look); the look entry whose colour picker is open
// which colour goes with a pattern entry (so its swatch shows the pattern in the colour it'll be drawn in)
static int lkColFor(int k) { return k == LK_WPAT ? LK_WCOL : k == LK_MPAT ? LK_MCOL : LK_RCOL; }
static void edLookPreview(Sector& S, int x, int y, int w, int h, bool fight) {
    fill(x, y, w, h, C_BG);
    setClip(x, y, w, h);
    patFill(lookP(S, fight ? LK_RPAT : LK_MPAT), x, y, w, h, lookC(S, fight ? LK_RCOL : LK_MCOL));
    int b = fight ? lookTheme(S) : S.biome;
    u32 blk = lookC(S, fight ? LK_RBLOCK : LK_MBLOCK), blkD = dimc(blk, .55f);
    isoTile(isoPiece(b, 3), x + w - 44, y + h - 40, blk, blkD);
    for (int i = 0; i < 7; i++) {
        u32 hh = hash32(i * 977 + b * 31 + (fight ? 7 : 0));
        int p = i == 0 ? plantOf(PK_ROCK, hh) : i == 1 && fight ? plantOf(PK_GRASS, hh) : biomePlant(b, hh, fight); if (p < 0) continue;
        int kk = PLANTS[p].kind; bool rock = kk == PK_ROCK || kk == PK_BOULDER;
        u32 c = rock ? lookC(S, fight ? LK_RROCK : LK_MROCK) : fight ? (PLANTS[p].h > 16 ? lookC(S, LK_RPLANT) : lookC(S, LK_RLOW)) : lookC(S, LK_MPLANT);
        plant(p, x + 14 + i * (w - 60) / 7, y + h - 8 - (i & 1) * 12, c, hh >> 9 & 1);
    }
    noClip();
    box(x, y, w, h, shade(C_FRAME, .6f));
}
static void edLookBody(int x, int ry, int w, int bottom) {
    Sector& S = sector(g_edSX, g_edSY);
    if (g_edPick >= 0) {   // the colour picker: every colour of the palette, plus back to the biome's own
        int k = g_edPick;
        text(x + 8, ry, fmt("%s: pick a colour", LK_LABEL[k]), C_HI); ry += LH + 6;
        const int SW = (w - 16) / 8, SH = 18;
        for (int i = 0; i < 64; i++) {
            int sx = x + 8 + (i % 8) * SW, sy = ry + (i / 8) * SH;
            fill(sx + 1, sy + 1, SW - 2, SH - 2, PALC(PAL_HEX[i]));
            if (S.look[k] == i) box(sx, sy, SW, SH, C_HI);
            if (hov(sx, sy, SW, SH)) { box(sx, sy, SW, SH, C_YEL); g_tip = fmt("%06x", PAL_HEX[i]); }
            if (clickIn(sx, sy, SW, SH)) { S.look[k] = (short)i; edTouch(); g_edPick = -1; sfx(SFX_CLICK); }
        }
        ry += 8 * SH + 8;
        if (btn(x + 8, ry, (w - 20) / 2, 18, "biome default")) { S.look[k] = -1; edTouch(); g_edPick = -1; }
        if (btn(x + 12 + (w - 20) / 2, ry, (w - 20) / 2, 18, "cancel")) g_edPick = -1;
        return;
    }
    text(x + 8, ry, "this sector's look (x = back to the biome's)", C_DIM); ry += LH + 6;
    const int cx = x + 96, sw = 64;
    for (int k = 0; k < LK_N; k++) {
        if (k == LK_MPAT || k == LK_THEME) { ry += 4; dashH(x + 6, x + w - 7, ry - 3, shade(C_FRAME, .6f)); ry += 2; }
        bool own = S.look[k] >= 0;
        text(x + 8, ry + 1, LK_LABEL[k], own ? C_TXT : C_GREY);
        if (LK_TYPE[k] == LKT_PAT) {
            int v = lookP(S, k);
            if (chBtn(cx, ry, 14, 14, "<")) { S.look[k] = (short)((v + PAT_N - 1) % PAT_N); edTouch(); }
            fill(cx + 17, ry, sw, 14, C_BG); patFill(v, cx + 17, ry, sw, 14, lookC(S, lkColFor(k))); box(cx + 17, ry, sw, 14, shade(C_FRAME, .6f));
            if (chBtn(cx + 20 + sw, ry, 14, 14, ">")) { S.look[k] = (short)((v + 1) % PAT_N); edTouch(); }
            text(cx + 38 + sw, ry + 1, fmt("%d", v), own ? C_HI : C_GREY);
            if (hov(cx + 17, ry, sw, 14)) g_tip = fmt("pattern %d (test_results\\pat_p*.png has them all)\n< > to step through them", v);
        } else if (LK_TYPE[k] == LKT_COL) {
            u32 c = lookC(S, k);
            fill(cx + 17, ry, sw, 14, c); box(cx + 17, ry, sw, 14, hov(cx + 17, ry, sw, 14) ? C_HI : shade(C_FRAME, .6f));
            if (hov(cx + 17, ry, sw, 14)) g_tip = "click to pick a colour";
            if (clickIn(cx + 17, ry, sw, 14)) { g_edPick = k; sfx(SFX_CLICK); }
        } else {
            int v = lookTheme(S);
            if (chBtn(cx, ry, 14, 14, "<")) { S.look[k] = (short)((v + BIOME_N - 1) % BIOME_N); edTouch(); }
            textC(cx + 17 + sw / 2, ry + 1, BD[v].name, own ? BD[v].col : C_GREY);
            if (chBtn(cx + 20 + sw, ry, 14, 14, ">")) { S.look[k] = (short)((v + 1) % BIOME_N); edTouch(); }
            if (hov(cx + 17, ry, sw, 14)) g_tip = "which land's plants, rocks and blocks\nthe fight map is dressed with";
        }
        if (own && chBtn(x + w - 22, ry, 14, 14, "x")) { S.look[k] = -1; edTouch(); }
        ry += 16;
    }
    // previews: the world tile, the node map's ground and the fight map's ground with their scenery
    ry += 8;
    if (ry + 74 < bottom) {
        int pw = (w - 16 - 34 - 8) / 2;
        text(x + 8, ry, "world", C_DIM); text(x + 8 + 34 + 4, ry, "map", C_DIM); text(x + 8 + 34 + 8 + pw, ry, "fight", C_DIM); ry += LH;
        fill(x + 8, ry, 30, 30, C_BG); patFill(lookP(S, LK_WPAT), x + 8, ry, 30, 30, lookC(S, LK_WCOL)); box(x + 8, ry, 30, 30, shade(C_FRAME, .6f));
        edLookPreview(S, x + 8 + 34, ry, pw, 60, false);
        edLookPreview(S, x + 8 + 34 + 8 + pw - 4, ry, pw + 4, 60, true);
    }
}

static void edSidePanel(int x, int y, int w, int h) {
    int cy = panel(x, y, w, h, g_edTab ? "look" : "places", C_HI);
    Sector& S = sector(g_edSX, g_edSY);
    if (g_edSel >= S.nn) g_edSel = -1;
    int ry = cy;
    {   // tabs: places | look
        int tw = (w - 20) / 2;
        if (btn(x + 8, ry, tw, 16, "places", true, g_edTab == 0 ? C_HI : C_GREY)) { g_edTab = 0; g_edPick = -1; }
        if (btn(x + 12 + tw, ry, tw, 16, "look", true, g_edTab == 1 ? C_HI : C_GREY)) g_edTab = 1;
        ry += 24;
    }
    if (g_edTab == 1) edLookBody(x, ry, w, y + h - 70);
    else {
    text(x + 8, ry, "kind to place (right-click the map)", C_DIM); ry += LH + 4;
    for (int k = 0; k < NK_N; k++) {
        bool cur = g_edKind == k, hv = hov(x + 4, ry - 1, w - 8, 13);
        if (hv) fill(x + 4, ry - 1, w - 8, 13, C_HOV);
        u32 c = k == NK_EXIT ? C_CYN : KD[k].col;
        iconForText(kindIcon(k), x + 10, ry, c);
        text(x + 24, ry, k == NK_EXIT ? "exit (path out)" : KD[k].name, cur ? C_HI : hv ? C_TXT : C_GREY);
        if (cur) text(x + w - 18, ry, "<", C_YEL);
        if (hv) g_tip = k == NK_EXIT ? "an exit to the next sector: it snaps to the nearest edge\nand leads to the sector on that side" : std::string(KD[k].name) + ": " + KD[k].blurb;
        if (clickIn(x + 4, ry - 1, w - 8, 13)) {
            g_edKind = k; sfx(SFX_CLICK);
            if (g_edSel >= 0) { Node& n = S.n[g_edSel]; n.kind = k; if (k == NK_EXIT) snapExit(n); else n.exitDir = -1; edTouch(); edSay(fmt("now a %s", KD[k].name)); }
        }
        ry += 13;
    }
    ry += 6; dashH(x + 6, x + w - 7, ry, C_FRAME); ry += 6;
    if (g_edSel >= 0) {
        Node& n = S.n[g_edSel];
        text(x + 8, ry, fmt("selected: %s", KD[n.kind].name), C_HI); ry += LH + 4;
        text(x + 8, ry + 1, "name", C_DIM);
        std::string& ov = g_nodeNameOv[g_edSX][g_edSY][g_edSel]; std::string before = ov;
        std::string saved = ov; ov.clear(); std::string auto_ = nodeName(g_edSX, g_edSY, g_edSel, KD[n.kind].name); ov = saved;
        edField(x + 50, ry, w - 58, EF_NODENAME, ov, auto_ + " (auto)", 38);
        if (ov != before) edTouch();
        ry += 20;
        bool ch = false; edStepper(x + 8, ry, "level", n.level, 1, 99, ch); if (ch) edTouch(); ry += LH + 6;
        if (n.kind == NK_EXIT) {
            int tx = g_edSX + DX[n.exitDir], ty = g_edSY + DY[n.exitDir];
            bool ok = tx >= 0 && ty >= 0 && tx < WORLD && ty < WORLD;
            text(x + 8, ry, ok ? fmt("leads to %s %s", secCode(tx, ty).c_str(), sector(tx, ty).name) : std::string("leads off the world!"), ok ? C_CYN : C_RED); ry += LH + 4;
        }
        // its paths, each with how likely an explore survey is to find it (100% = always visible)
        int deg = 0; for (int e = 0; e < S.ne; e++) deg += S.ea[e] == g_edSel || S.eb[e] == g_edSel;
        text(x + 8, ry, fmt("%d path%s, find chance", deg, deg == 1 ? "" : "s"), C_TXT); ry += LH + 2;
        for (int e = 0; e < S.ne; e++) {
            if (S.ea[e] != g_edSel && S.eb[e] != g_edSel) continue;
            int o = S.ea[e] == g_edSel ? S.eb[e] : S.ea[e];
            bool hv = hov(x + 4, ry - 1, w - 8, 15); if (hv) { fill(x + 4, ry - 1, w - 8, 15, C_HOV); g_edHoverEdge = e; }
            text(x + 10, ry + 1, fitText("to " + nodeName(g_edSX, g_edSY, o, KD[S.n[o].kind].name), w - 110), hv ? C_HI : C_GREY);
            int v = S.ed[e], step = edShift() ? 1 : 5, bx = x + w - 92;
            if (chBtn(bx, ry, 14, 14, "-", v > 1)) { v = tmax(1, v - step); edTouch(); }
            textC(bx + 33, ry + 1, v >= 100 ? std::string("always") : fmt("%d%%", v), v >= 100 ? C_GRN : C_HI);
            if (chBtn(bx + 52, ry, 14, 14, "+", v < 100)) { v = tmin(100, v + step); edTouch(); }
            S.ed[e] = (u8)v;
            if (hv) g_tip = "the chance each explore survey at either end finds this path\n(+/- by 5, shift by 1; 100% = always visible)";
            ry += 16;
        }
        ry += 4;
        if (btn(x + 8, ry, 80, 18, "delete", true, C_RED)) edDeleteNode(S, g_edSel);
        ry += 26;
    } else { text(x + 8, ry, "nothing selected", C_DIM); ry += LH + 4; text(x + 8, ry, "click a place on the map", C_DIM); ry += LH + 18; }
    dashH(x + 6, x + w - 7, ry, C_FRAME); ry += 6;
    static const char* HELP[] = {
        "left-click a place: select it",
        "drag: move it",
        "right-click ground: add a place",
        "right-click another place: add or",
        "  remove a path to the selected one",
        "shift+right-click ground: add a",
        "  place already linked to the selected",
        "delete: remove the selected place",
        "ctrl+s: save    f2 / esc: back to game" };
    for (auto s : HELP) { text(x + 8, ry, s, C_GREY); ry += LH; }
    }
    // save and close at the bottom
    int by = y + h - 64;
    if (btn(x + 8, by, w - 16, 20, "save world.txt", true, g_edUnsaved ? C_YEL : C_TXT)) edSave();
    if (hov(x + 8, by, w - 16, 20)) g_tip = "writes every hand-made sector to world.txt next to the exe.\nsend that file to claude and it gets built into the game.";
    if (btn(x + 8, by + 24, w - 16, 20, "back to the game")) edClose();
    if (!g_edMsg.empty() && wallSec() - g_edMsgT < 4) textC(x + w / 2, by - 14, g_edMsg, C_CYN);
}

static void drawEditor() {
    edKeys();
    if (!g_editOn) return;   // closed by a key this frame
    edWorldPanel(4, 4, 262, H - 8);
    edMapPanel(270, 4, 720, H - 8);
    edSidePanel(994, 4, W - 998, H - 8);
}

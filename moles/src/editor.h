#pragma once
// The level editor. Part of main.cpp. The level lies in the same masks as in a match (g_solid and g_back), only
// without graves, fossils and players, so what is painted looks the way it is going to look. Every change goes through begin(), which
// keeps the whole level for Undo (a few KB, see level.h), and recolor(), which gives the touched pixels their soil and grass.
enum { ET_BRUSH, ET_LINE, ET_FILL, ET_ISLE, ETS }; static const char* const ET_NAME[ETS] = { "Brush", "Line", "Fill", "Island" };
enum { ASK_NO, ASK_NEW, ASK_LOAD, ASK_MENU, ASK_REPLACE };
static const int EPW = 158;   // the panel on the left
static int g_edTool = ET_BRUSH, g_edZoom = 4, g_edStroke, g_edAsk, g_edAskAt, g_edPage; static float g_edR = 26, g_edVX, g_edVY, g_edLX, g_edLY; static bool g_edRough = true, g_edList, g_edPan, g_edSized;
static std::vector<Level> g_undo, g_redo; static Level g_edBase, g_edTable; static u32 g_edSaved; static std::string g_edFile, g_edMsg; static float g_edMsgT; static uint32_t g_edDice = 77; static Isle g_edIsle; static int g_edForm;
static void edSay(const std::string& s) { g_edMsg = s; g_edMsgT = -1; }   // the time is filled in when it is drawn

// ---- the ground ----
static void recolor(int x0, int y0, int x1, int y1) {   // and y0 - 1 is known to be right. x may lie outside of the map
    y0 = tmax(0, y0); y1 = tmin(WH - 1, y1); if (x1 - x0 >= WW) { x0 = 0; x1 = WW - 1; } for (int y = y0; y <= y1; y++) memcpy(g_back.r[y], g_solid.r[y], RW * 8);
    makeSoil(x0, x1, y0, y1);
}
static Level edLevel() { Level l = g_ed; l.w = WW; l.h = WH; l.soil = g_isleSoil; l.sky = g_isleSky; l.tint = g_isleTint; l.deco = g_isleDeco; l.ground = packGround(g_solid); return l; }
static void edPut(const Level& l) {   // the level on the table
    bool same = WW == l.w && WH == l.h; static Mask was; if (same) was = g_solid; else { setIsleSize(l.w, l.h); clearIsles(); } bool soil = !same || g_isleSoil != l.soil || g_isleDeco != l.deco; useDeco(l.deco); g_isleSoil = l.soil; g_isleSky = l.sky; g_isleTint = l.tint; unpackGround(l, g_solid); g_ed.w = l.w; g_ed.h = l.h; g_ed.graves = l.graves; g_ed.seed = l.seed;
    int x0 = 0, x1 = WW - 1, y0 = 0, y1 = WH - 1; if (!soil) { x0 = WW; x1 = -1; y0 = WH; y1 = -1; for (int y = 0; y < WH; y++) for (int w = 1; w <= WW / 64; w++) if (was.r[y][w] != g_solid.r[y][w]) { x0 = tmin(x0, w * 64 - 64); x1 = tmax(x1, w * 64 - 1); y0 = tmin(y0, y); y1 = tmax(y1, y); } if (y1 < 0) return; } recolor(x0, y0, x1, y1 + 8);
}
static void begin() { g_undo.push_back(edLevel()); if (g_undo.size() > 80) g_undo.erase(g_undo.begin()); g_redo.clear(); g_edSized = false; }
static void edStep(std::vector<Level>& from, std::vector<Level>& to) { if (from.empty()) return; to.push_back(edLevel()); Level l = from.back(); from.pop_back(); edPut(l); g_edSized = false; }
static void edResize(int w, int h) {
    w = tclamp(w, LV_MINW, LV_MAXW); h = tclamp(h, LV_MINH, LV_MAXH); if (w == WW && h == WH) return; if (!g_edSized) { begin(); g_edBase = g_undo.back(); g_edSized = true; }   // smaller and then bigger again brings back what was cut off
    setIsleSize(w, h); clearIsles(); unpackGround(g_edBase, g_solid); g_ed.w = w; g_ed.h = h; recolor(0, 0, WW - 1, WH - 1);
}
static float torn(int x, int y) { int u = texX(x, y); return (g_cloud[(y * 3) & DM][(u * 3) & DM] - 128) / 128.f * .7f + (g_cloud[(y * 11 + 300) & DM][(u * 11) & DM] - 128) / 128.f * .3f; }   // -1..1, the same at the same place
// Everything inside of a shape. dist(x, y): how far outside a point is. rough: how many pixels the edge wanders
template <class F> static void edShape(float x0, float y0, float x1, float y1, float rough, bool add, F dist) {
    int a = fl(x0 - rough) - 1, b = fl(x1 + rough) + 2, t = tmax(2, fl(y0 - rough) - 1), u = tmin(LAKE - 7, fl(y1 + rough) + 2); if (b - a >= WW) b = a + WW - 1;
    for (int y = t; y <= u; y++) for (int X = a; X <= b; X++) { float d = dist((float)X, (float)y); if (d > rough || (d > 0 && !rough)) continue; int x = wrapX(X); if (rough && d > -rough && d + torn(x, y) * rough > 0) continue; u64& w = g_solid.r[y][(x >> 6) + 1]; u64 m = 1ull << (x & 63); if (add) w |= m; else w &= ~m; }
    if (t <= u) recolor(a, t, b, u + 8);
}
static float capDist(float x, float y, float ax, float ay, float bx, float by, float r) { float dx = bx - ax, dy = by - ay, k = sat(((x - ax) * dx + (y - ay) * dy) / tmax(1e-3f, dx * dx + dy * dy)), ex = ax + dx * k - x, ey = ay + dy * k - y; return sqrtf(ex * ex + ey * ey) - r; }
static void edStamp(float ax, float ay, float bx, float by, bool add) { float r = g_edR, q = g_edRough ? tclamp(r * .34f, 1.5f, 15.f) : 0; edShape(tmin(ax, bx) - r, tmin(ay, by) - r, tmax(ax, bx) + r, tmax(ay, by) + r, q, add, [&](float x, float y) { return capDist(x, y, ax, ay, bx, by, r); }); }
// Air that is closed in gets soil; soil that hangs together goes away. false if the air reaches the sky or the lake
static bool edFill(int x, int y, bool add) {
    x = wrapX(x); if (y < 2 || y >= LAKE - 6 || g_solid.get(x, y) == add) return true; std::vector<u8> seen((size_t)WW * LAKE, 0); std::vector<int> q; q.push_back(y * WW + x); seen[q[0]] = 1; int y0 = y, y1 = y;
    for (size_t i = 0; i < q.size(); i++) { static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 }; int a = q[i] % WW, b = q[i] / WW; y0 = tmin(y0, b); y1 = tmax(y1, b); if (add && (b <= 2 || b >= LAKE - 7)) return false; for (int k = 0; k < 4; k++) { int u = wrapX(a + DX[k]), v = b + DY[k]; if (v < 0 || v >= LAKE || seen[(size_t)v * WW + u] || g_solid.get(u, v) == add) continue; seen[(size_t)v * WW + u] = 1; q.push_back(v * WW + u); } }
    begin(); for (int c : q) { u64& w = g_solid.r[c / WW][(c % WW >> 6) + 1]; u64 m = 1ull << (c % WW & 63); if (add) w |= m; else w &= ~m; } recolor(0, y0, WW - 1, y1 + 8); return true;
}
static void edRoll() { g_edForm = (g_edForm + 1) % 6; g_edDice = g_edDice * 1103515245u + 12345u; }
static void edForm(float x, float y) { uint32_t s = g_edDice | 1; for (int i = 0; i < 4; i++) xrand(s); g_edIsle = makeIsle(s, g_edForm, x, y, .18f + g_edR / 44); }
static void edIsle(bool add) { const Isle& e = g_edIsle; edShape(e.x0, e.y0, e.x1, e.y1, g_edRough ? 17.f : 0.f, add, [&](float x, float y) { return isleDist(e, x, y); }); }

// ---- levels in and out ----
static void edCenter() { g_edVX = WW / 2.f - (EPW + (W - EPW) / 2) * g_edZoom; g_edVY = WH / 2.f - H * g_edZoom / 2.f; }
static void edOpen(const Level& l, bool fresh) {   // fresh: nothing to undo, nothing to lose
    g_live = false; g_madeMap = -1; for (int i = 0; i < PLAYERS; i++) clearPl(i); g_self = 0; clearMatch(); g_heartOn = false; g_items.clear(); g_evq.clear(); g_feed.clear(); g_msgT = 0; g_lap = 0; g_over = 0; makeDirt(); makeRelics(); g_stand.clear(); g_dread.clear();
    WW = 0; g_ed = l; g_ed.ground.clear(); edPut(l); g_isleMap = OWNMAP; g_mode = M_EDIT; g_field = -1; g_edStroke = 0; g_edAsk = ASK_NO; g_edList = g_edSized = g_edPan = false; g_edMsg.clear(); if (!fresh) return; g_undo.clear(); g_redo.clear(); g_edSaved = levelHash(edLevel()); g_edZoom = 4; edCenter();
}
static void edNew() {
    Level l; l.w = 2048; l.h = 1536; l.soil = 1; l.sky = 2; l.tint = 2; l.seed = GetTickCount() | 1; edOpen(l, true); float cx = WW / 2.f, cy = LAKE / 2.f; edShape(cx - 250, cy - 70, cx + 250, cy + 70, 15, true, [&](float x, float y) { return capDist(x, y, cx - 170, cy, cx + 170, cy + 8, 52); }); g_edFile.clear(); g_edSaved = levelHash(edLevel());
}
static Level copyOf(int m) {   // a built-in map, without its graves: those come back by themselves
    Level l; snprintf(l.name, sizeof l.name, "%s 2", ISLEMAP[m].name); l.seed = ISLEMAP[m].seed; g_rawGround = &l.ground; g_madeMap = -1; loadIsles(m, l.seed); g_rawGround = 0; g_madeMap = -1; l.w = WW; l.h = WH; l.soil = g_isleSoil; l.sky = g_isleSky; l.tint = g_isleTint; l.deco = g_isleDeco; return l;
}
static void edLoad(int i) { if (i < 0 || i >= mapCount()) return; if (i < ISLEMAPS) { edOpen(copyOf(i), true); g_edFile.clear(); } else { Level l = g_levels[i - ISLEMAPS]; edOpen(l, true); g_edFile = l.name; } }
static bool edDirty() { return levelHash(edLevel()) != g_edSaved; }
static bool edSave(bool sure = false) {
    if (!g_ed.name[0]) { g_field = 2; edSay("Give it a name first"); return false; } if (!sure && _stricmp(g_edFile.c_str(), g_ed.name) && GetFileAttributesA(levelPath(g_ed.name).c_str()) != INVALID_FILE_ATTRIBUTES) { g_edAsk = ASK_REPLACE; return false; }
    Level l = edLevel(); if (!saveLevel(l)) { edSay("Could not write the file"); return false; } g_edFile = l.name; g_edSaved = levelHash(l); scanLevels(); edSay("Saved"); return true;
}
static void edKeep() { if (g_mode != M_EDIT && !g_fromEdit) return; Level l = g_mode == M_EDIT ? edLevel() : g_edTable; if (levelHash(l) == g_edSaved) return; strcpy(l.name, "unsaved"); saveLevel(l); }   // the window is being closed
static void edDo(int what) { if (what == ASK_NEW) edNew(); else if (what == ASK_LOAD) edLoad(g_edAskAt); else if (what == ASK_MENU) { g_fromEdit = false; toTitle(); } }
static void edLeave(int what) { if (edDirty()) g_edAsk = what; else edDo(what); }
static void edPlay() { g_edTable = g_level = edLevel(); g_isleMap = OWNMAP; beginMatch(3); g_fromEdit = true; }
static void edBack() { Level l = g_edTable; leaveGame(""); g_bots = 0; edOpen(l, false); }

// ---- the picture ----
static void edClamp() { float far_ = (float)WH - H * g_edZoom; g_edVY = far_ < 0 ? far_ / 2 : tclamp(g_edVY, 0.f, far_); if (!g_edStroke) { float w = floorf((g_edVX + EPW * g_edZoom) / WW) * WW; g_edVX -= w; } }
static void edFar(float time) {   // from further away: one pixel stands for 4, 16 or 64
    const int z = g_edZoom, vx = fl(g_edVX), vy = fl(g_edVY); isleSky(vx / z, tclamp((int)((WH - H) * tclamp((vy + H * z / 2 - H / 2) / (float)tmax(1, WH - H), 0.f, 1.f)), 0, WH - H), time);
    for (int j = 0; j < H; j++) { int wy = vy + j * z + z / 2; u32* out = &FB[j * W]; if (wy < 0 || wy >= WH) { for (int i = 0; i < W; i++) out[i] = (i + j) & 7 ? TK(0) : TK(1); continue; }
        for (int i = EPW; i < W; i++) { int wx = wrapX(vx + i * z + z / 2); if (wy >= LAKE) { float v = 1.3f + (wy - LAKE < z) * 4 + (g_cloud[(wy * 3 + (int)(time * 9)) & DM][(wx + (int)(time * 14)) & DM] - 128) / 70.f; out[i] = g_sky[tclamp(skyDither(v, i, j, .8f), 0, 6)]; continue; } if (!g_solid.get(wx, wy)) continue;
            int k = tmin(groundShade(wx, wy), 5); if (!g_solid.get(wx, wy - z)) k = 6; else if (!g_solid.get(wx, wy + z)) k = 0; out[i] = toPal(TK(k), g_isleSoil); } }
}
static int edSX(float x) { return fl((x - g_edVX) / g_edZoom); } static int edSY(float y) { return fl((y - g_edVY) / g_edZoom); }
template <class F> static void edGhost(float x0, float y0, float x1, float y1, u32 c, F dist) {   // the outline of a shape, in dots
    float z = (float)g_edZoom; for (int j = tmax(0, edSY(y0) - 1); j <= tmin(H - 1, edSY(y1) + 1); j++) for (int i = tmax(EPW, edSX(x0) - 1); i <= tmin(W - 1, edSX(x1) + 1); i++) { float d = dist(g_edVX + (i + .5f) * z, g_edVY + (j + .5f) * z); if (fabsf(d) < z * .6f) pset(i, j, (i + j) & 2 ? c : TK(0)); else if (fabsf(d - z) < z * .5f) pset(i, j, TK(0)); }
}
static void edFrame(int x, int y, int w, int h) { rectFill(x, y, w, h, TK(0)); rectLine(x, y, w, h, TK(5)); }
static bool edButton(int x, int y, int w, const char* s, bool on = false) { bool h = over(x, y, w, 19); rectFill(x, y, w, 19, on ? TK(3) : h ? TK(2) : TK(0)); rectLine(x, y, w, 19, on || h ? TK(7) : TK(3)); textC(x + w / 2, y + 5, s, TK(on || h ? 7 : 6)); return clicked(x, y, w, 19); }
static int edArrows(int y, const char* s) { const int x = 6, w = EPW - 12; int r = 0; if (edButton(x, y, 18, "<")) r = -1; if (edButton(x + w - 18, y, 18, ">")) r = 1; rectFill(x + 18, y, w - 36, 19, TK(0)); textC(x + w / 2, y + 5, s, TK(7)); if (!r && clicked(x + 18, y, w - 36, 19)) r = 1; return r; }
static std::string edNamed(const char* what, const char* name) { std::string s = fmt("%s: %s", what, name); return textW(s.c_str()) <= EPW - 50 ? s : std::string(name); }
static void edPanel(float time) {
    rectFill(0, 0, EPW, H, TK(0)); rectFill(EPW - 1, 0, 1, H, TK(4)); const int x = 6, w = EPW - 12, h2 = (w - 4) / 2, P = 21; int y = 5; typeField(2, x, y, w, g_ed.name, "Name of the level", time); y += 26;
    for (int i = 0; i < ETS; i++) if (edButton(x + (i & 1) * (h2 + 4), y + i / 2 * P, h2, ET_NAME[i], g_edTool == i)) g_edTool = i; y += 2 * P;
    { text(x + 2, y + 5, "Size", TK(6)); float v = g_edR - 3; if (slider(40, x + 36, y + 9, w - 70, v, 137, TK(5))) g_edR = floorf(v + 3.5f); text(x + w - 26, y + 5, fmt("%d", (int)g_edR * 2).c_str(), TK(7)); y += P; }
    if (edButton(x, y, w, g_edRough ? "Ragged edges" : "Smooth edges")) g_edRough = !g_edRough; y += P + 4;
    if (int d = edArrows(y, fmt("Width %d", WW).c_str())) edResize(WW + d * LV_STEP, WH); y += P; if (int d = edArrows(y, fmt("Height %d", WH).c_str())) edResize(WW, WH + d * LV_STEP); y += P;
    if (int d = edArrows(y, edNamed("Soil", ZONE_NAME[g_isleSoil] + 4).c_str())) { begin(); setSoil((g_isleSoil + d + ZONES) % ZONES); } y += P;
    if (edArrows(y, fmt("Buried: %s", DECO_NAME[g_isleDeco]).c_str())) { begin(); useDeco(!g_isleDeco); recolor(0, 0, WW - 1, WH - 1); } y += P;   // patches only: what lies in it comes when the level is played, like the graves
    if (int d = edArrows(y, edNamed("Sky", SKY_NAME[g_isleSky]).c_str())) { begin(); g_isleSky = (g_isleSky + d + SKIES) % SKIES; g_isleTint = g_isleSky; } y += P;
    if (int d = edArrows(y, fmt("Color: %s", TINT_NAME[g_isleTint]).c_str())) { begin(); g_isleTint = (g_isleTint + d + TINTS) % TINTS; } y += P;
    if (edButton(x, y, w, g_ed.graves ? "Graves and trees: on" : "Graves and trees: off")) { begin(); g_ed.graves ^= 1; } y += P + 4;
    if (edButton(x, y, h2, "Undo")) edStep(g_undo, g_redo); if (edButton(x + h2 + 4, y, h2, "Redo")) edStep(g_redo, g_undo); y += P;
    if (edButton(x, y, h2, "New")) edLeave(ASK_NEW); if (edButton(x + h2 + 4, y, h2, "Load")) { scanLevels(); g_edList = true; g_edPage = 0; } y += P;
    if (edButton(x, y, h2, "Save")) edSave(); if (edButton(x + h2 + 4, y, h2, "Menu")) { edLeave(ASK_MENU); return; } y += P;
    if (edButton(x, y, w, "Play it")) edPlay();
}
static void edDialogs() {
    if (g_edAsk) {
        const int w = 330, x = EPW + (W - EPW - w) / 2, y = 140; edFrame(x, y, w, 74); bool rep = g_edAsk == ASK_REPLACE; textC(x + w / 2, y + 14, rep ? "There is a level with that name already" : "This level has changes that aren't saved", TK(7)); int what = g_edAsk;
        if (edButton(x + 12, y + 44, 96, rep ? "Replace it" : "Save")) { g_edAsk = ASK_NO; if (edSave(rep) && !rep) edDo(what); } else if (!rep && edButton(x + 117, y + 44, 96, "Throw away")) { g_edAsk = ASK_NO; edDo(what); } else if (edButton(x + 222, y + 44, 96, "Cancel")) g_edAsk = ASK_NO; return;
    }
    if (!g_edList) return; const int w = 300, x = EPW + (W - EPW - w) / 2, y = 50, PER = 8; edFrame(x, y, w, 246); textC(x + w / 2, y + 10, "Load a level", TK(7)); int n = mapCount();
    for (int i = g_edPage * PER; i < tmin(n, g_edPage * PER + PER); i++) if (edButton(x + 12, y + 30 + i % PER * 22, w - 24, i < ISLEMAPS ? fmt("Copy of %s", ISLEMAP[i].name).c_str() : fmt("%s, %d x %d", mapTitle(i), g_levels[i - ISLEMAPS].w, g_levels[i - ISLEMAPS].h).c_str())) { g_edList = false; g_edAskAt = i; edLeave(ASK_LOAD); return; }
    if (n > PER) { if (edButton(x + 12, y + 216, 60, "<") && g_edPage) g_edPage--; if (edButton(x + 78, y + 216, 60, ">") && (g_edPage + 1) * PER < n) g_edPage++; } if (edButton(x + w - 108, y + 216, 96, "Cancel")) g_edList = false;
}
// One frame: what the mouse does, and then the picture. Returns right away when the editor was left
static void drawEditor(float time) {
    if (!g_lmb) g_drag = -1; const bool busy = g_edAsk || g_edList, off = g_curX < EPW || busy; const float z = (float)g_edZoom; static int px, py; bool ctrl = g_down[VK_CONTROL];
    if (g_lmbHit) g_field = -1;   // a click into the line for the name sets it again
    if (g_wheel && !off && !g_edStroke) { if (g_down[VK_SHIFT]) g_edR = tclamp(g_edR * (g_wheel < 0 ? 1.18f : 1 / 1.18f) + (g_wheel < 0 ? .5f : -.5f), 3.f, 140.f); else { float wx = g_edVX + g_curX * z, wy = g_edVY + g_curY * z; g_edZoom = g_wheel < 0 ? tmax(1, g_edZoom / 2) : tmin(8, g_edZoom * 2); g_edVX = wx - g_curX * (float)g_edZoom; g_edVY = wy - g_curY * (float)g_edZoom; } }
    if (g_mmb) { if (g_edPan) { g_edVX -= (g_curX - px) * z; g_edVY -= (g_curY - py) * z; } g_edPan = !busy; } else g_edPan = false; px = g_curX; py = g_curY;
    if (g_field < 0 && !busy) {
        static float last = 0; float v = 420 * z * tclamp(time - last, 0.f, .05f); last = time; if (!ctrl) {   // as fast on every monitor
 g_edVX += v * ((g_down['D'] || g_down[VK_RIGHT]) - (g_down['A'] || g_down[VK_LEFT])); g_edVY += v * ((g_down['S'] || g_down[VK_DOWN]) - (g_down['W'] || g_down[VK_UP])); for (int i = 0; i < ETS; i++) if (g_hit['1' + i]) g_edTool = i; }
        else if (!g_edStroke) { if (g_hit['Z']) { if (g_down[VK_SHIFT]) edStep(g_redo, g_undo); else edStep(g_undo, g_redo); } if (g_hit['Y']) edStep(g_redo, g_undo); } }
    if (ctrl && g_hit['S'] && !busy && !g_edStroke) edSave();
    edClamp(); const float mx = g_edVX + (g_curX + .5f) * g_edZoom, my = g_edVY + (g_curY + .5f) * g_edZoom; if (g_edTool == ET_ISLE) edForm(mx, my);
    int press = off || g_edStroke ? 0 : g_lmbHit ? 1 : g_rmbHit ? 2 : 0; if (press) {
        if (g_edTool == ET_BRUSH) { begin(); g_edStroke = press; g_edLX = mx; g_edLY = my; edStamp(mx, my, mx, my, press == 1); } else if (g_edTool == ET_LINE) { g_edStroke = press; g_edLX = mx; g_edLY = my; }
        else if (g_edTool == ET_FILL) { if (!edFill(fl(mx), fl(my), press == 1)) edSay("That isn't closed in"); } else if (press == 1) { begin(); edIsle(true); edRoll(); edForm(mx, my); } else { edRoll(); edForm(mx, my); } g_lmbHit = false; }
    else if (g_edStroke) { bool held = g_edStroke == 1 ? g_lmb : g_rmb; if (g_edTool == ET_BRUSH && (mx != g_edLX || my != g_edLY)) { edStamp(g_edLX, g_edLY, mx, my, g_edStroke == 1); g_edLX = mx; g_edLY = my; } if (!held) { if (g_edTool == ET_LINE) { begin(); edStamp(g_edLX, g_edLY, mx, my, g_edStroke == 1); } g_edStroke = 0; } }

    if (g_edZoom == 1) { g_camX = floorf(g_edVX); g_camY = floorf(g_edVY); g_shake = 0; drawWorld(time); } else edFar(time);
    for (int X = EPW; X < W; X++) { int a = fl(g_edVX + X * (float)g_edZoom), b = a + g_edZoom - 1; if (fl(a / (float)WW) != fl(b / (float)WW) || wrapX(a) == 0) for (int y = 0; y < H; y++) if (y / 4 & 1) pset(X, y, TK(y / 4 & 2 ? 7 : 0)); }   // where the map starts over
    if (!off || g_edStroke) { u32 c = g_edStroke == 2 || (!g_edStroke && g_rmb) ? RAW(0xff252b) : PURE; float r = g_edR; if (g_edTool == ET_BRUSH) edGhost(mx - r, my - r, mx + r, my + r, c, [&](float x, float y) { return capDist(x, y, mx, my, mx, my, r); });
        else if (g_edTool == ET_LINE) { float ax = g_edStroke ? g_edLX : mx, ay = g_edStroke ? g_edLY : my; edGhost(tmin(ax, mx) - r, tmin(ay, my) - r, tmax(ax, mx) + r, tmax(ay, my) + r, c, [&](float x, float y) { return capDist(x, y, ax, ay, mx, my, r); }); }
        else if (g_edTool == ET_ISLE) { const Isle& e = g_edIsle; edGhost(e.x0, e.y0, e.x1, e.y1, c, [&](float x, float y) { return isleDist(e, x, y); }); } }
    static const char* const TIP[ETS] = { "Left paints, right erases", "Hold, drag and let go. Right erases", "Left fills a hole, right removes a whole piece", "Left puts it down, right gives another shape" }; if (!busy) { std::string s = TIP[g_edTool]; if (g_edMsgT < 0) g_edMsgT = time + 3; if (!g_edMsg.empty()) { if (time < g_edMsgT && g_edMsgT - time < 4) s = g_edMsg; else g_edMsg.clear(); } int tw = textW(s.c_str()); rectFill(W - tw - 16, H - 19, tw + 16, 19, TK(0)); text(W - tw - 8, H - 14, s.c_str(), TK(g_edMsg.empty() ? 6 : 7)); }
    bool hit = g_lmbHit; if (busy) g_lmbHit = false; edPanel(time); if (g_mode != M_EDIT) return; if (busy) { g_lmbHit = hit; edDialogs(); }
}
static bool edEscape() { if (g_edAsk) g_edAsk = ASK_NO; else if (g_edList) g_edList = false; else if (g_field == 2) g_field = -1; else if (!g_edStroke) { edLeave(ASK_MENU); } return true; }

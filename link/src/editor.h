#pragma once
// The dev editor (F1): world, room map, sprites, tiles, palettes, actors and settings. It changes P directly;
// Ctrl+S writes link_world.txt next to the exe and the game loads that in place of the built-in world.
enum { T_WORLD, T_MAP, T_SPRITES, T_TILES, T_PALS, T_ACTORS, T_SET, T_N };
static const char* TAB_NAME[T_N] = { "WORLD", "MAP", "SPRITES", "TILES", "PALETTES", "ACTORS", "SETTINGS" };
static bool g_edOn = false, g_unsaved = false; static int g_tab = T_WORLD; static std::string g_savePath = "link_world.txt", g_msg; static unsigned g_msgT = 0;
static int g_room = 0;                                   // the room being edited
static void say(const std::string& s) { g_msg = s; g_msgT = g_tick; }

// ---- undo: a copy of whatever the tab edits is taken when a click or key could start a change, and kept if one happens ----
struct Snap { int kind = -1, idx = 0; std::vector<Room> rooms; std::vector<Sprite> spr; std::vector<Tile> tiles; std::vector<TileAnim> anims; std::vector<Pal> pals; std::vector<Actor> actors; Settings set; };
static std::vector<Snap> g_undo, g_redo; static Snap g_pend; static bool g_pendOn = false;
static Snap snapOf(int kind, int idx) {
    Snap s; s.kind = kind; s.idx = idx;
    switch (kind) {
    case T_WORLD: s.rooms.push_back(P.rooms[idx]); break;
    case T_MAP: s.rooms = P.rooms; break;
    case T_SPRITES: s.spr.push_back(P.sprites[idx]); break;
    case T_TILES: s.tiles.assign(P.tiles.begin() + SHEETS[idx].first, P.tiles.begin() + SHEETS[idx].first + SHEETS[idx].cols * SHEETS[idx].rows); s.anims = P.anims; break;
    case T_PALS: s.pals = P.pals; break;
    case T_ACTORS: s.actors = P.actors; s.rooms = P.rooms; break;
    case T_SET: s.set = P.set; break;
    }
    return s;
}
static bool snapPut(const Snap& s) {
    switch (s.kind) {
    case T_WORLD: if (s.idx >= (int)P.rooms.size()) return false; P.rooms[s.idx] = s.rooms[0]; g_room = s.idx; break;
    case T_MAP: P.rooms = s.rooms; g_room = tclamp(g_room, 0, (int)P.rooms.size() - 1); break;
    case T_SPRITES: if (s.idx >= (int)P.sprites.size()) return false; { std::string n = P.sprites[s.idx].name; P.sprites[s.idx] = s.spr[0]; P.sprites[s.idx].name = n; P.sprites[s.idx].dirty = true; } break;   // actors know it by its name, so that stays
    case T_TILES: std::copy(s.tiles.begin(), s.tiles.end(), P.tiles.begin() + SHEETS[s.idx].first); P.anims = s.anims; buildAnims(); break;
    case T_PALS: if (s.pals.size() < P.pals.size()) { auto keep = P.pals; P.pals = s.pals; P.pals.insert(P.pals.end(), keep.begin() + s.pals.size(), keep.end()); } else P.pals = s.pals; break;   // a palette that's in use never goes away
    case T_ACTORS: P.actors = s.actors; P.rooms = s.rooms; g_room = tclamp(g_room, 0, (int)P.rooms.size() - 1); break;
    case T_SET: P.set = s.set; break;
    }
    for (auto& r : P.rooms) for (auto& o : r.objs) if (o.def >= (int)P.actors.size()) o.def = 0;
    return true;
}
static void pend(int kind, int idx) { if ((U.lp || U.rp || U.wheel || !U.keys.empty() || !U.chars.empty()) && !(U.ctrl && !U.keys.empty())) { g_pend = snapOf(kind, idx); g_pendOn = true; } }
static void touch() { g_unsaved = true; if (!g_pendOn) return; g_pendOn = false; g_undo.push_back(std::move(g_pend)); g_redo.clear();
    // 200 steps, or fewer when they are big: whole-map copies add up
    size_t sum = 0, k = g_undo.size(); while (k > 0) { const Snap& s = g_undo[k - 1]; size_t b = 2000; for (auto& r : s.rooms) b += r.col.size() * 13 + 200; for (auto& q : s.spr) b += q.cells.size() * sizeof(SCell); b += s.tiles.size() * sizeof(Tile); if (sum + b > (128u << 20) || g_undo.size() - k >= 200) break; sum += b; k--; }
    if (k == g_undo.size() && k) k--; g_undo.erase(g_undo.begin(), g_undo.begin() + k);
}
static void undoStep(std::vector<Snap>& from, std::vector<Snap>& to, const char* w) {
    if (from.empty()) { say(sf("Nothing to %s", w)); return; }
    Snap s = std::move(from.back()); from.pop_back(); if (s.kind == T_WORLD && s.idx >= (int)P.rooms.size() || s.kind == T_SPRITES && s.idx >= (int)P.sprites.size()) return;
    to.push_back(snapOf(s.kind, s.idx)); snapPut(s); g_tab = s.kind; g_unsaved = true; say(sf("%s: %s", w, TAB_NAME[s.kind]));
}
static bool saveWorld() { std::string t = saveText(P); std::string tmp = g_savePath + ".tmp"; FILE* f = fopen(tmp.c_str(), "wb"); if (!f) { say("Could not write " + g_savePath); return false; } bool ok = fwrite(t.data(), 1, t.size(), f) == t.size(); ok = fclose(f) == 0 && ok; if (!ok || !MoveFileExA(tmp.c_str(), g_savePath.c_str(), MOVEFILE_REPLACE_EXISTING)) { say("Could not write " + g_savePath); return false; } g_unsaved = false; say(sf("Saved link_world.txt (%d KB)", (int)t.size() / 1024)); sfx(SFX_SAVE); return true; }

// ---- popups: palette and sprite pickers, yes/no ----
enum { POP_NONE, POP_PAL, POP_SPRITE, POP_ASK };
static int g_pop = POP_NONE, g_popScroll = 0; static std::function<void(int)> g_popFn; static std::string g_popText, g_filter; static bool g_popNew = false;
static void openPop(int k, std::function<void(int)> f, const std::string& t = "") { g_pop = k; g_popFn = f; g_popText = t; g_popScroll = 0; g_popNew = true; g_filter.clear(); }
static void swatch(int x, int y, int pal, int s = 7, int h = 9) { if (pal < 0 || pal >= (int)P.pals.size()) return; for (int i = 0; i < 4; i++) fill(x + i * s, y, s, h, P.pals[pal].c[i]); }
static bool has(const std::string& s, std::string f) { auto up = [](std::string q) { for (char& c : q) c = (char)toupper((unsigned char)c); return q; }; return f.empty() || up(s).find(up(f)) != std::string::npos; }
static void drawPop() {
    int x = 90, y = 30, w = 460, h = 300; if (g_pop == POP_ASK) { x = 200; y = 140; w = 240; h = 60; }
    fill(x + 3, y + 3, w, h, 0x000000); fill(x, y, w, h, K_PAN); box(x, y, w, h, K_HOV); int done = -2;
    if (g_pop == POP_ASK) { label(x + 10, y + 12, g_popText, K_TXT); if (btn(x + 10, y + 36, 105, "YES")) done = 1; if (btn(x + 125, y + 36, 105, "NO")) done = -1; }
    if (g_pop == POP_PAL) {
        label(x + 8, y + 5, "Pick a palette", K_TXT); if (btn(x + w - 130, y + 4, 70, "OWN / AUTO", false, "Use the tile's or sprite's own palette")) done = 0; if (over(x, y, w, h) && U.wheel) g_popScroll -= U.wheel; int cols = 9, cw = 50, rows = (h - 24) / 13, n = (int)P.pals.size(); g_popScroll = tclamp(g_popScroll, 0, tmax(0, (n + cols - 1) / cols - rows));
        for (int i = g_popScroll * cols; i < n && i < (g_popScroll + rows) * cols; i++) { int xx = x + 6 + i % cols * cw, yy = y + 20 + (i / cols - g_popScroll) * 13; bool o = over(xx, yy, cw - 2, 12); if (o) { fill(xx - 1, yy - 1, cw - 1, 13, K_HI); U.tip = P.pals[i].name; } swatch(xx, yy, i, 11, 11); if (o && U.lp) done = i + 1; }
    }
    if (g_pop == POP_SPRITE) {
        label(x + 8, y + 5, "Pick a sprite", K_TXT); U.id = 400; edit(x + 90, y + 4, 140, 1, g_filter, 24, "type to filter"); if (btn(x + w - 130, y + 4, 60, "NONE")) done = 0;
        std::vector<int> v; for (size_t i = 0; i < P.sprites.size(); i++) if (has(P.sprites[i].name, g_filter)) v.push_back((int)i); int cols = 9, cw = 50, ch = 54, rows = (h - 24) / ch; if (over(x, y, w, h) && U.wheel) g_popScroll -= U.wheel; g_popScroll = tclamp(g_popScroll, 0, tmax(0, ((int)v.size() + cols - 1) / cols - rows));
        for (int k = g_popScroll * cols; k < (int)v.size() && k < (g_popScroll + rows) * cols; k++) { int xx = x + 6 + k % cols * cw, yy = y + 20 + (k / cols - g_popScroll) * ch; const Sprite& s = P.sprites[v[k]]; bool o = over(xx, yy, cw - 2, ch - 2); fill(xx, yy, cw - 2, ch - 2, o ? K_HOV : K_BG); { Clip c(xx, yy, cw - 2, ch - 2); drawSprite(v[k], g_tick / tmax(1, s.delay) % s.frames, xx + (cw - s.fw * 8) / 2 + s.ox, yy + (ch - s.fh * 8) / 2 + s.oy); } if (o) { U.tip = s.name; if (U.lp) done = v[k] + 1; } }
    }
    if (g_pop != POP_ASK && btn(x + w - 54, y + 4, 48, "CLOSE")) done = -1;
    if (pressed(VK_ESCAPE) && !g_popNew) done = -1;
    if (U.lp && done == -2 && !g_popNew && !over(x, y, w, h)) done = -1;
    if (done != -2) { auto f = g_popFn; g_pop = POP_NONE; U.focus = 0; if (done >= 0) f(done); }
    g_popNew = false;
}
static void ask(const std::string& s, std::function<void()> f) { openPop(POP_ASK, [f](int) { f(); }, s); }

// ---- colour sliders ----
static bool rgbEdit(int x, int y, int w, u32& c, int which) {   // which: the hex box each place on screen remembers
    bool ch = false; static const char* N[3] = { "R", "G", "B" }; static const u32 M[3] = { 0xD04040, 0x40B050, 0x4070E0 };
    for (int i = 0; i < 3; i++) { int sh = 16 - i * 8, v = c >> sh & 255, id = 5000 + ++U.id, yy = y + i * 12; label(x, yy + 1, N[i]); int bx = x + 10, bw = w - 34; fill(bx, yy, bw, 10, K_BG); fill(bx, yy, bw * v / 255, 10, M[i]); if (over(bx, yy, bw, 10)) { if (U.lp) U.hot = id; if (U.wheel) { v = tclamp(v + U.wheel, 0, 255); ch = true; } } if (U.hot == id) { int n = tclamp((U.mx - bx) * 255 / bw, 0, 255); if (n != v) { v = n; ch = true; } if (!U.l) U.hot = 0; } label(bx + bw + 3, yy + 1, sf("%d", v), K_TXT); c = (c & ~(255u << sh)) | (u32)v << sh; }
    static std::string hexes[3]; static u32 showns[3] = { ~0u, ~0u, ~0u }; std::string& hex = hexes[which]; u32& shown = showns[which]; if (shown != c && !U.focus) { hex = sf("%06X", c); shown = c; }
    label(x, y + 38, "#"); if (edit(x + 10, y + 36, 54, 1, hex, 6, "", "Type a hex color") && hex.size() == 6) { c = (u32)strtoul(hex.c_str(), 0, 16) & 0xFFFFFF; shown = c; ch = true; } else if (ch) { hex = sf("%06X", c); shown = c; }
    fill(x + 66, y + 36, w - 66, 12, c); return ch;
}

// ---- the tile picker, shared by WORLD and TILES ----
struct Brush { int w = 2, h = 2; std::vector<Cell> c; }; static Brush g_brush;
static int g_sheet = 0, g_selX = 6, g_selY = 5, g_selW = 2, g_selH = 2, g_brPal = 0, g_brFl = 0; static int g_shX[3] = {}, g_shY[3] = {}; static bool g_snap = true;
static void brushFromSel() { g_brush.w = g_selW; g_brush.h = g_selH; g_brush.c.assign((size_t)g_selW * g_selH, Cell()); for (int y = 0; y < g_selH; y++) for (int x = 0; x < g_selW; x++) { int xx = g_brFl & F_FLIPX ? g_selW - 1 - x : x, yy = g_brFl & F_FLIPY ? g_selH - 1 - y : y; Cell& c = g_brush.c[(size_t)yy * g_selW + xx]; c.t = (u16)(SHEETS[g_sheet].first + (g_selY + y) * SHEETS[g_sheet].cols + g_selX + x); c.pal = (u8)g_brPal; c.fl = (u8)g_brFl; } }
static bool sheetPicker(int x, int y, int w, int h, int maxSel) {
    bool ch = false; for (int i = 0; i < 3; i++) if (btn(x + i * (w / 3), y, w / 3 - 1, SHEETS[i].name, g_sheet == i)) { g_sheet = i; g_selX = g_selY = 0; g_selW = g_selH = 2; ch = true; }
    y += 13; h -= 13; const Sheet& S = SHEETS[g_sheet]; int &sx = g_shX[g_sheet], &sy = g_shY[g_sheet]; fill(x, y, w, h, 0x0A0A12); Clip c(x, y, w, h); static int drag = 0, ax, ay; bool o = over(x, y, w, h);
    if (o && U.wheel) { if (U.shift) sx -= U.wheel * 24; else sy -= U.wheel * 24; } if (o && (U.rp || U.mp)) { drag = 2; } if (drag == 2) { sx -= U.mx - U.pmx; sy -= U.my - U.pmy; if (!U.r && !U.m) drag = 0; }
    sx = tclamp(sx, 0, tmax(0, S.cols * 8 - w)); sy = tclamp(sy, 0, tmax(0, S.rows * 8 - h));
    for (int cy = sy / 8; cy < S.rows && cy * 8 < sy + h; cy++) for (int cx = sx / 8; cx < S.cols && cx * 8 < sx + w; cx++) { Cell q; q.t = (u16)(S.first + cy * S.cols + cx); drawCell(q, x + cx * 8 - sx, y + cy * 8 - sy, 1, false); }
    int st = g_snap ? 2 : 1, mx = tclamp((U.mx - x + sx) / 8, 0, S.cols - 1) / st * st, my = tclamp((U.my - y + sy) / 8, 0, S.rows - 1) / st * st;
    if (o && U.lp) { drag = 1; ax = mx; ay = my; U.focus = 0; }
    if (drag == 1) { g_selX = tmin(ax, mx); g_selY = tmin(ay, my); g_selW = tmin(maxSel, tmin(abs(mx - ax) + st, S.cols - g_selX)); g_selH = tmin(maxSel, tmin(abs(my - ay) + st, S.rows - g_selY)); if (!U.l) { drag = 0; } ch = true; }
    box(x + g_selX * 8 - sx - 1, y + g_selY * 8 - sy - 1, g_selW * 8 + 2, g_selH * 8 + 2, g_tick >> 4 & 1 ? 0xFFFFFF : K_HI);
    if (o) { int t = S.first + (U.my - y + sy) / 8 * S.cols + (U.mx - x + sx) / 8; if (t > 0 && t < TILE_N) U.tip = sf("Tile %d, %s. Drag to pick a block, right drag or wheel to look around.", t, COL_NAME[P.tiles[t].col]); }
    return ch;
}

// ---- WORLD ----
static const u32 COL_RGB[C_N] = { 0x000000, 0xE03030, 0xE06030, 0xE06030, 0xE06030, 0xE06030, 0x3060F0, 0x8020A0, 0x30B040, 0xD0C030, 0x40D0E0, 0xFF60C0, 0xFF60C0, 0xFF60C0, 0xFF60C0, 0x90E030 };
enum { TL_PAINT, TL_RECT, TL_FILL, TL_ERASE, TL_COLOR };
static int g_layer = 0, g_tool = TL_PAINT, g_colPick = C_SOLID, g_obj = -1, g_addDef = 0, g_zoom = 1; static bool g_show[6] = { true, true, true, false, true, false }, g_autoCol = true; static float g_vx0 = 0, g_vy0 = 0;
static const int VX = 168, VY = 14, VW = W - VX, VH = H - VY - 12;
static int g_aimRoom = -1, g_aimObj = -1;   // choosing where a warp leads
static void centerOn(int r) { const Room& q = P.rooms[r]; g_vx0 = q.x * 8 + q.w * 4 - VW / 2.f / g_zoom; g_vy0 = q.y * 8 + q.h * 4 - VH / 2.f / g_zoom; }
static void drawCol(int c, int x, int y, int k) { if (!c) return; int s = 8 * k; if (c >= C_NW && c <= C_SE) { for (int j = 0; j < s; j++) { int n = c == C_NW || c == C_NE ? s - j : j + 1; tint(c == C_NW || c == C_SW ? x : x + s - n, y + j, n, 1, COL_RGB[c], 150); } } else { tint(x, y, s, s, COL_RGB[c], 120); if (c >= C_LEDGE_S && c <= C_LEDGE_W) { int d = c - C_LEDGE_S; fill(x + s / 2 + DX[d] * s / 4 - 1, y + s / 2 + DY[d] * s / 4 - 1, 2, 2, 0xFFFFFF); fill(x + s / 2 - 1, y + s / 2 - 1, 2, 2, 0xFFFFFF); } } }
static void putCell(Room& R, int x, int y, const Cell& c) {
    if (!R.in(x, y)) return; size_t k = (size_t)y * R.w + x;
    if (g_tool == TL_COLOR) { R.L[g_layer][k].pal = (u8)g_brPal; return; }
    R.L[g_layer][k] = c; if (!g_autoCol || g_layer == 2) return;
    if (g_layer == 0) R.col[k] = P.tiles[c.t].col; else R.col[k] = c.t && P.tiles[c.t].col ? P.tiles[c.t].col : P.tiles[R.L[0][k].t].col;
}
static Cell brushAt(int x, int y) { if (g_tool == TL_ERASE || g_brush.c.empty()) return Cell(); int bx = ((x % g_brush.w) + g_brush.w) % g_brush.w, by = ((y % g_brush.h) + g_brush.h) % g_brush.h; return g_brush.c[(size_t)by * g_brush.w + bx]; }
static void objPanel(Room& R, int x, int y) {
    if (P.actors.empty()) { label(x, y, "Make an actor in the ACTORS tab first."); return; }
    g_addDef = tclamp(g_addDef, 0, (int)P.actors.size() - 1); int add = -1;
    for (int i = 0; i < O_N; i++) if (btn(x + i % 2 * 81, y + i / 2 * 13, 80, std::string("+ ") + OBJ_NAME[i], false, "Add one in the middle of the view")) add = i;
    if (int d = pick(x, y + 26, 161, "NEXT", P.actors[g_addDef].name, "Which actor a new one is. Right click in the room adds it there.")) g_addDef = (g_addDef + d + (int)P.actors.size()) % (int)P.actors.size();
    if (add >= 0) { Obj o; o.type = add; o.def = g_addDef; o.x = tclamp((int)(g_vx0 + VW / 2 / g_zoom) - R.x * 8, 8, R.w * 8 - 8) & ~7; o.y = tclamp((int)(g_vy0 + VH / 2 / g_zoom) - R.y * 8, 8, R.h * 8 - 8) & ~7; if (add == O_WARP) o.room = R.name; o.tx = o.x; o.ty = o.y + 24; touch(); R.objs.push_back(o); g_obj = (int)R.objs.size() - 1; }
    y += 42; fill(x, y - 2, 161, 1, K_BTN); if (g_obj < 0 || g_obj >= (int)R.objs.size()) { label(x, y + 2, "Click a thing to change it."); label(x, y + 13, "Drag it to move it."); label(x, y + 24, sf("%d in this room", (int)R.objs.size())); return; }
    Obj& o = R.objs[g_obj]; label(x, y, sf("%s %d", OBJ_NAME[o.type], g_obj + 1), K_HI);
    if (btn(x + 85, y - 1, 38, "COPY")) { touch(); Obj c = o; c.x += 16; R.objs.push_back(c); g_obj = (int)R.objs.size() - 1; return; }
    if (btn(x + 125, y - 1, 36, "DEL", false, "Delete it (Del)")) { touch(); R.objs.erase(R.objs.begin() + g_obj); g_obj = -1; return; }
    y += 13; bool ch = num(x, y, 80, "X", o.x, 0, R.w * 8) | num(x + 81, y, 80, "Y", o.y, 0, R.h * 8); y += 13;
    if (o.type == O_SIGN || o.type == O_WARP) { ch |= num(x, y, 80, "W", o.w, 1, 512) | num(x + 81, y, 80, "H", o.h, 1, 512); y += 13; }
    if (o.type == O_ACTOR) {
        o.def = tclamp(o.def, 0, (int)P.actors.size() - 1); if (int d = pick(x, y, 161, "WHO", P.actors[o.def].name)) { o.def = (o.def + d + (int)P.actors.size()) % (int)P.actors.size(); ch = true; } y += 13;
        if (btn(x, y, 161, "EDIT THIS ACTOR", false, "Looks, speed, health: open it in ACTORS")) { extern int g_actor; g_actor = o.def; g_tab = T_ACTORS; } y += 13;
    }
    if (o.type != O_SIGN) { if (int d = pick(x, y, 161, o.type == O_WARP ? "ARRIVE FACING" : "FACING", DIR_NAME[o.dir & 3])) { static const int O[4] = { DIR_S, DIR_W, DIR_N, DIR_E }; int i = 0; while (O[i] != o.dir && i < 3) i++; o.dir = O[(i + d + 4) & 3]; ch = true; } y += 13; }
    if (o.type == O_WARP) {
        int r = P.room(o.room), n = (int)P.rooms.size(); if (int d = pick(x, y, 161, "TO", r < 0 ? "(no room)" : o.room)) { o.room = P.rooms[(r + d + n) % n].name; ch = true; } y += 13;
        ch |= num(x, y, 80, "AT X", o.tx, 0, 4096) | num(x + 81, y, 80, "Y", o.ty, 0, 4096); y += 13;
        static const char* ST[3] = { "CIRCLE", "FADE", "CUT" }; if (int d = pick(x, y, 161, "EFFECT", ST[tclamp(o.style, 0, 2)])) { o.style = (o.style + d + 3) % 3; ch = true; } y += 13;
        if (btn(x, y, 80, g_aimRoom >= 0 ? "CLICK A SPOT" : "AIM IT", g_aimRoom >= 0, "Then click where it leads, in any room (use MAP to reach other maps)")) { g_aimRoom = g_aimRoom >= 0 ? -1 : g_room; g_aimObj = g_obj; } if (btn(x + 81, y, 80, "GO THERE") && r >= 0) { g_room = r; g_obj = -1; centerOn(r); return; } y += 13;
    }
    if (o.type == O_SIGN || o.type == O_ACTOR && P.actors[o.def].kind == K_NPC) { label(x, y + 1, "SAYS"); label(x + 40, y + 1, sf("%d letters", (int)o.text.size())); y += 12; ch |= edit(x, y, 161, 9, o.text, 400, "Click and type. Blank: the actor's usual line.", "Click to type, Enter when done, Delete clears it"); y += 94; const char* w = o.text.size() > 81 ? "More than one page in the game" : ""; label(x, y, w); }
    if (ch) touch();
}
static void tabWorld() {
    pend(T_WORLD, g_room); Room& R0 = P.rooms[g_room]; int x = 3, y = 16; fill(0, 13, VX - 1, H, K_PAN);
    static const char* LN[5] = { "GROUND", "DETAIL", "OVER", "COLLIDE", "OBJECTS" }; static const char* LT[5] = { "Under everything (1)", "On top of the ground, under people (2)", "On top of people (3)", "Where you can walk (4)", "Actors, signs, warps, the start (5)" };
    for (int i = 0; i < 5; i++) if (btn(x + (i < 3 ? i * 54 : (i - 3) * 81), y + (i < 3 ? 0 : 13), i < 3 ? 53 : 80, LN[i], g_layer == i, LT[i]) || key('1' + i)) g_layer = i;
    y += 27; label(x, y + 1, "SHOW"); static const char* SN[6] = { "G", "D", "O", "C", "T", "#" }; static const char* ST[6] = { "Ground", "Detail", "Over", "Collision (C)", "Things", "Grid (H)" }; for (int i = 0; i < 6; i++) toggle(x + 32 + i * 21, y, 20, SN[i], g_show[i], ST[i]);
    if (key('C')) g_show[3] = !g_show[3]; if (key('H')) g_show[5] = !g_show[5]; y += 14;
    if (g_layer < 3) {
        static const char* TN[5] = { "PEN", "BOX", "FILL", "RUB", "PAL" }; static const char* TT[5] = { "Paint with the picked tiles (B)", "Drag out a box of them (R)", "Fill an area (F)", "Erase (E)", "Change only the palette of what's there (P)" }; static const char TK[] = "BRFEP";
        for (int i = 0; i < 5; i++) if (btn(x + i * 32 + (i > 0 ? 2 : 0), y, i ? 31 : 33, TN[i], g_tool == i, TT[i]) || key(TK[i])) g_tool = i; y += 13;
        toggle(x, y, 80, "AUTO WALLS", g_autoCol, "Painting also sets the tile's usual collision"); if (toggle(x + 81, y, 80, "SNAP 16 PX", g_snap, "Off: pick and paint single 8x8 tiles")) {} y += 13;
        bool a = (g_brFl & 1) != 0, b = (g_brFl & 2) != 0, k = (g_brFl & 4) != 0; bool ch = toggle(x, y, 53, "FLIP X", a, "Mirror the picked tiles (X)") | toggle(x + 54, y, 53, "FLIP Y", b, "Turn them upside down (Y)") | toggle(x + 108, y, 53, "KEY", k, "See through palette color 1, usually the grass or snow"); if (key('X')) { a = !a; ch = true; } if (key('Y')) { b = !b; ch = true; } if (ch) { g_brFl = (a ? 1 : 0) + (b ? 2 : 0) + (k ? 4 : 0); brushFromSel(); } y += 13;
        if (btn(x, y, 110, g_brPal ? sf("PALETTE %d", g_brPal) : "PALETTE: OWN", g_brPal != 0, "Paint with a different palette")) openPop(POP_PAL, [](int i) { g_brPal = i; brushFromSel(); }); if (g_brPal) swatch(x + 114, y + 1, g_brPal - 1, 11); y += 14;
        if (sheetPicker(x, y, 162, H - 12 - y - 2, 40)) brushFromSel();
    } else if (g_layer == 3) {
        label(x, y + 1, "Left paints, right clears."); y += 13; for (int i = 0; i < C_N; i++) { if (btn(x + 14, y + i * 13, 147, COL_NAME[i], g_colPick == i)) g_colPick = i; fill(x, y + i * 13, 12, 11, COL_RGB[i]); } y += C_N * 13 + 2; toggle(x, y, 80, "SNAP 16 PX", g_snap); if (btn(x + 81, y, 80, "FROM TILES", false, "Reset this room's collision to what its tiles say")) { touch(); for (size_t k = 0; k < R0.col.size(); k++) { int c = P.tiles[R0.L[0][k].t].col, d = P.tiles[R0.L[1][k].t].col; R0.col[k] = (u8)(R0.L[1][k].t && d ? d : c); } }
    } else objPanel(R0, x, y);

    // the view
    if (g_tab != T_WORLD) return; Clip clip(VX, VY, VW, VH); fill(VX, VY, VW, VH, 0x0C0E13); bool o = over(VX, VY, VW, VH); int z = g_zoom;
    if (o && U.wheel) { float wx = g_vx0 + (U.mx - VX) / (float)z, wy = g_vy0 + (U.my - VY) / (float)z; g_zoom = tclamp(z + U.wheel, 1, 6); z = g_zoom; g_vx0 = wx - (U.mx - VX) / (float)z; g_vy0 = wy - (U.my - VY) / (float)z; }
    static bool pan = false; if (o && U.mp) pan = true; if (pan) { g_vx0 -= (U.mx - U.pmx) / (float)z; g_vy0 -= (U.my - U.pmy) / (float)z; if (!U.m) pan = false; }
    if (!U.focus && !U.ctrl) { float v = 5.f / z + 1; if (!g_pop) { g_vx0 += v * (U.held[VK_RIGHT] - U.held[VK_LEFT]); g_vy0 += v * (U.held[VK_DOWN] - U.held[VK_UP]); } } if (key(VK_HOME)) centerOn(g_room);
    int vx = (int)floorf(g_vx0), vy = (int)floorf(g_vy0); auto SX = [&](int w) { return VX + (w - vx) * z; }; auto SY = [&](int w) { return VY + (w - vy) * z; };
    for (int pass = 0; pass < 2; pass++) for (size_t i = 0; i < P.rooms.size(); i++) {
        Room& r = P.rooms[i]; if (r.map != R0.map || ((int)i == g_room) != (pass == 1)) continue; int rx = SX(r.x * 8), ry = SY(r.y * 8), rw = r.w * 8 * z, rh = r.h * 8 * z; if (rx > VX + VW || ry > VY + VH || rx + rw < VX || ry + rh < VY) continue;
        fill(rx, ry, rw, rh, 0); for (int l = 0; l < 3; l++) if (g_show[l] || (pass && g_layer == l)) { if (l == 2 && g_show[4] && pass) continue; drawLayer(r, l, rx, ry, z); }
        if (!pass) tint(rx, ry, rw, rh, 0x101218, 120);
    }
    int rx = SX(R0.x * 8), ry = SY(R0.y * 8); int mxw = (int)floorf((U.mx - VX) / (float)z) + vx - R0.x * 8, myw = (int)floorf((U.my - VY) / (float)z) + vy - R0.y * 8;
    if (g_show[4] || g_layer == 4) for (size_t i = 0; i < R0.objs.size(); i++) { Obj& b = R0.objs[i]; if (b.type != O_ACTOR || b.def >= (int)P.actors.size()) continue; int id = P.sprite(P.actors[b.def].spr[b.dir & 3]); drawSprite(id, 0, rx + b.x * z, ry + b.y * z, z, P.actors[b.def].pal); if (id < 0) box(rx + b.x * z - 4, ry + b.y * z - 8, 8, 8, K_RED); }
    if (g_show[4] && (g_show[2] || g_layer == 2)) drawLayer(R0, 2, rx, ry, z);
    if (g_show[3] || g_layer == 3) for (int cy = 0; cy < R0.h; cy++) for (int cx = 0; cx < R0.w; cx++) { int px = rx + cx * 8 * z, py = ry + cy * 8 * z; if (px < VX + VW && py < VY + VH && px + 8 * z > VX && py + 8 * z > VY) drawCol(R0.col[(size_t)cy * R0.w + cx], px, py, z); }
    if (g_show[5]) { for (int cx = 0; cx <= R0.w; cx += 2) tint(rx + cx * 8 * z, ry, 1, R0.h * 8 * z, 0, 90); for (int cy = 0; cy <= R0.h; cy += 2) tint(rx, ry + cy * 8 * z, R0.w * 8 * z, 1, 0, 90); }
    if (g_show[4] || g_layer == 4) for (size_t i = 0; i < R0.objs.size(); i++) { Obj& b = R0.objs[i]; if (b.type == O_ACTOR) continue; static const u32 OC[4] = { 0, 0xFFD866, 0x60C8FF, 0x70F090 }; box(rx + b.x * z, ry + b.y * z, b.w * z, b.h * z, OC[b.type]); if (z > 1 || g_layer == 4) text(rx + b.x * z + 2, ry + b.y * z + 1, b.type == O_SIGN ? "S" : b.type == O_WARP ? "W" : "P1", OC[b.type]); }
    box(rx - 1, ry - 1, R0.w * 8 * z + 2, R0.h * 8 * z + 2, K_HI); text(rx + 2, ry - 11, R0.name, K_HI);
    if (g_layer == 4 && g_obj >= 0 && g_obj < (int)R0.objs.size()) { Obj& b = R0.objs[g_obj]; if (b.type == O_ACTOR) { const Actor& a = P.actors[tclamp(b.def, 0, (int)P.actors.size() - 1)]; box(rx + (b.x - a.bw / 2) * z - 1, ry + (b.y - a.bh) * z - 1, a.bw * z + 2, a.bh * z + 2, 0xFFFFFF); } else box(rx + b.x * z - 1, ry + b.y * z - 1, b.w * z + 2, b.h * z + 2, 0xFFFFFF); if (b.type == O_WARP && b.room == R0.name) box(rx + b.tx * z - 3, ry + b.ty * z - 3, 6, 6, 0x60C8FF); }
    if (!o || pan || g_pop) return;
    bool in = mxw >= 0 && myw >= 0 && mxw < R0.w * 8 && myw < R0.h * 8;
    if (g_aimRoom >= 0) {   // the warp's other end
        U.tip = "Click the spot where you come out. Esc cancels."; box(U.mx - 4, U.my - 4, 9, 9, 0x60C8FF); if (key(VK_ESCAPE)) g_aimRoom = -1;
        if (U.lp) { int n = P.roomAt(R0.map, (vx + (U.mx - VX) / z) >> 3, (vy + (U.my - VY) / z) >> 3); if (n >= 0 && g_aimRoom < (int)P.rooms.size() && g_aimObj < (int)P.rooms[g_aimRoom].objs.size()) { g_pend = snapOf(T_WORLD, g_aimRoom); g_pendOn = true; touch(); Obj& b = P.rooms[g_aimRoom].objs[g_aimObj]; b.room = P.rooms[n].name; b.tx = vx + (U.mx - VX) / z - P.rooms[n].x * 8; b.ty = vy + (U.my - VY) / z - P.rooms[n].y * 8; g_room = g_aimRoom; g_obj = g_aimObj; g_aimRoom = -1; centerOn(g_room); say("Warp aimed at " + b.room); } }
        return;
    }
    if (key('T')) { extern void playFrom(int, int, int); if (in) playFrom(g_room, mxw, myw); return; }
    static int act = 0, ax, ay, objDx, objDy;   // 1 painting, 2 box, 3 picking up, 4 dragging a thing
    if (U.lp && !in && !act) { int n = P.roomAt(R0.map, (vx + (U.mx - VX) / z) >> 3, (vy + (U.my - VY) / z) >> 3); if (n >= 0) { g_room = n; g_obj = -1; } return; }
    int st = g_snap ? 2 : 1, cx = (mxw >> 3) / st * st, cy = (myw >> 3) / st * st;
    if (in) U.tip = g_layer == 4 ? "Left: pick and drag. Right click: add an actor. T: play from here." : g_layer == 3 ? "Left paints, right clears. T: play from here." : "Left paints, right drag picks tiles up, wheel zooms, middle drag pans. T: play from here.";
    if (g_layer < 3) {
        if (U.lp && in) { act = g_tool == TL_RECT ? 2 : 1; ax = cx; ay = cy; if (g_tool == TL_FILL) { act = 0; Cell c0 = R0.L[g_layer][(size_t)(myw >> 3) * R0.w + (mxw >> 3)]; std::vector<u8> seen(R0.col.size()); std::vector<int> q = { (myw >> 3) * R0.w + (mxw >> 3) }; seen[q[0]] = 1; touch(); std::vector<int> all; while (!q.empty()) { int k = q.back(); q.pop_back(); all.push_back(k); int kx = k % R0.w, ky = k / R0.w; for (int d = 0; d < 4; d++) { int nx = kx + DX[d], ny = ky + DY[d]; if (R0.in(nx, ny) && !seen[ny * R0.w + nx] && R0.L[g_layer][(size_t)ny * R0.w + nx] == c0) { seen[ny * R0.w + nx] = 1; q.push_back(ny * R0.w + nx); } } } for (int k : all) putCell(R0, k % R0.w, k / R0.w, brushAt(k % R0.w - ax, k / R0.w - ay)); } }
        if (U.rp) { act = 3; ax = cx; ay = cy; }
        int bw = g_tool == TL_ERASE || g_tool == TL_COLOR ? st : g_brush.w, bh = g_tool == TL_ERASE || g_tool == TL_COLOR ? st : g_brush.h;
        if (act == 1) { touch(); for (int j = 0; j < bh; j++) for (int i = 0; i < bw; i++) putCell(R0, cx + i, cy + j, brushAt(cx + i - ax, cy + j - ay)); if (!U.l) act = 0; }
        else if (act == 2 || act == 3) { int x0 = tclamp(tmin(ax, cx), 0, R0.w - 1), y0 = tclamp(tmin(ay, cy), 0, R0.h - 1), x1 = tclamp(tmax(ax, cx) + st, 1, R0.w), y1 = tclamp(tmax(ay, cy) + st, 1, R0.h); box(rx + x0 * 8 * z, ry + y0 * 8 * z, (x1 - x0) * 8 * z, (y1 - y0) * 8 * z, act == 2 ? 0xFFFFFF : 0x60C8FF);
            if (act == 2 && !U.l) { touch(); for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) putCell(R0, i, j, brushAt(i - x0, j - y0)); act = 0; }
            if (act == 3 && !U.r) { g_brush.w = x1 - x0; g_brush.h = y1 - y0; g_brush.c.clear(); for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) g_brush.c.push_back(R0.L[g_layer][(size_t)j * R0.w + i]); if (g_tool == TL_ERASE || g_tool == TL_COLOR) g_tool = TL_PAINT; act = 0; int t = g_brush.c[0].t; for (int s = 0; s < 3; s++) if (t >= SHEETS[s].first) { g_sheet = s; } if (t) { int rel = t - SHEETS[g_sheet].first; g_selX = rel % SHEETS[g_sheet].cols; g_selY = rel / SHEETS[g_sheet].cols; g_selW = tmin(g_brush.w, SHEETS[g_sheet].cols - g_selX); g_selH = tmin(g_brush.h, SHEETS[g_sheet].rows - g_selY); g_shX[g_sheet] = g_selX * 8 - 70; g_shY[g_sheet] = g_selY * 8 - 90; } } }
        else if (in) { if (g_tool == TL_PAINT) for (int j = 0; j < bh; j++) for (int i = 0; i < bw; i++) if (R0.in(cx + i, cy + j)) drawCell(brushAt(i, j), rx + (cx + i) * 8 * z, ry + (cy + j) * 8 * z, z); box(rx + cx * 8 * z, ry + cy * 8 * z, bw * 8 * z, bh * 8 * z, 0xFFFFFF); }
    } else if (g_layer == 3) {
        if (in) { box(rx + cx * 8 * z, ry + cy * 8 * z, st * 8 * z, st * 8 * z, 0xFFFFFF); if (U.l || U.r) { int c = U.r ? (int)C_OPEN : g_colPick; bool ch = false; for (int j = 0; j < st; j++) for (int i = 0; i < st; i++) if (R0.in(cx + i, cy + j)) { u8& q = R0.col[(size_t)(cy + j) * R0.w + cx + i]; if (q != c) { if (!ch) touch(); ch = true; q = (u8)c; } } } }
    } else {
        if (U.lp) { int best = -1, bd = 1 << 20; for (size_t i = 0; i < R0.objs.size(); i++) { Obj& b = R0.objs[i]; int x0 = b.type == O_ACTOR ? b.x - 8 : b.x, y0 = b.type == O_ACTOR ? b.y - 16 : b.y, w = b.type == O_ACTOR ? 16 : b.w, h = b.type == O_ACTOR ? 17 : b.h; if (mxw >= x0 - 1 && myw >= y0 - 1 && mxw <= x0 + w && myw <= y0 + h) { int d = w * h; if (d <= bd) { bd = d; best = (int)i; } } } g_obj = best; if (best >= 0) { act = 4; objDx = R0.objs[best].x - mxw; objDy = R0.objs[best].y - myw; ax = mxw; ay = myw; } }
        if (act == 4) { if (g_obj >= 0 && g_obj < (int)R0.objs.size() && (abs(mxw - ax) > 1 || abs(myw - ay) > 1 || !g_pendOn)) { Obj& b = R0.objs[g_obj]; int nx = mxw + objDx, ny = myw + objDy; if (b.type != O_ACTOR && g_snap) { nx = (nx + 4) & ~7; ny = (ny + 4) & ~7; } nx = tclamp(nx, 0, R0.w * 8); ny = tclamp(ny, 0, R0.h * 8); if (nx != b.x || ny != b.y) { touch(); b.x = nx; b.y = ny; } } if (!U.l) act = 0; }
        if (U.rp && in) { Obj n; n.def = g_addDef; n.x = mxw; n.y = myw; touch(); R0.objs.push_back(n); g_obj = (int)R0.objs.size() - 1; }
        if (key(VK_DELETE) && g_obj >= 0 && g_obj < (int)R0.objs.size()) { touch(); R0.objs.erase(R0.objs.begin() + g_obj); g_obj = -1; }
    }
    if (!U.l && !U.r) act = 0;
}

// ---- MAP: where the rooms are ----
static u32 tileAvg(const Cell& c) { static std::vector<u32> memo; static unsigned when = 0; if (memo.empty() || g_tick - when > 120) { memo.assign(TILE_N, 0xFFFFFFFF); when = g_tick; } if (!c.t) return 0; u32& m = memo[c.t]; if (m == 0xFFFFFFFF) { const Tile& t = P.tiles[c.t]; int r = 0, g = 0, b = 0; for (u8 v : t.px) if (v) { u32 q = P.pals[t.pal].c[v - 1]; r += q >> 16; g += q >> 8 & 255; b += q & 255; } m = (u32)(r / 64) << 16 | (u32)(g / 64) << 8 | (u32)(b / 64); } return m; }
static void tabMap() {
    pend(T_MAP, 0); static int scroll = 0, z = 1; static float mx0 = -170, my0 = -70; static int grab = -1, gx, gy; static bool pan = false; fill(0, 13, VX - 1, H, K_PAN); int x = 3, y = 16; Room* R = &P.rooms[g_room]; int map = R->map;
    int hit = list(x, y, 162, 130, (int)P.rooms.size(), g_room, scroll, [&](int i) { return sf("%d  %s", P.rooms[i].map, P.rooms[i].name.c_str()); }); if (hit >= 0) { g_room = hit; g_obj = -1; R = &P.rooms[g_room]; if (R->map != map) { mx0 = (float)R->x + R->w / 2 - VW / 2 / z; my0 = (float)R->y + R->h / 2 - VH / 2 / z; } map = R->map; }
    y += 134; std::string nm = R->name; label(x, y + 1, "NAME"); if (edit(x + 32, y, 129, 1, nm, 24) && !nm.empty() && P.room(nm) < 0) { touch(); for (auto& r : P.rooms) for (auto& o : r.objs) if (o.room == R->name) o.room = nm; R->name = nm; } y += 15;
    int m = R->map, rx = R->x, ry = R->y, rw = R->w, rh = R->h; if (num(x, y, 161, "MAP", m, 0, 99, 1, "Rooms on the same map can slide into each other")) { touch(); R->map = m; } y += 13;
    if (num(x, y, 80, "X", rx, -2000, 2000) | num(x + 81, y, 80, "Y", ry, -2000, 2000)) { touch(); R->x = rx; R->y = ry; } y += 13;
    if (num(x, y, 80, "W", rw, 4, 256, 1, "In 8 px tiles. One screen is 32") | num(x + 81, y, 80, "H", rh, 4, 256, 1, "In 8 px tiles. One screen is 18")) { touch(); R->size(rw, rh); } y += 15;
    if (btn(x, y, 80, "NEW ROOM", false, "One screen, to the right of this one")) { touch(); Room n; n.map = R->map; n.x = R->x + R->w; n.y = R->y; n.size(32, 18); while (P.roomAt(n.map, n.x + 16, n.y + 9) >= 0) n.x += 32; int k = 1; do n.name = sf("ROOM %d", k++); while (P.room(n.name) >= 0); for (auto& c : n.L[0]) c = g_brush.c.empty() ? Cell() : g_brush.c[0]; for (size_t i = 0; i < n.col.size(); i++) n.col[i] = P.tiles[n.L[0][i].t].col; P.rooms.push_back(n); g_room = (int)P.rooms.size() - 1; return; }
    if (btn(x + 81, y, 80, "COPY ROOM")) { touch(); Room n = *R; int k = 2; do n.name = sf("%s %d", R->name.c_str(), k++); while (P.room(n.name) >= 0); while (P.roomAt(n.map, n.x + n.w / 2, n.y + n.h / 2) >= 0) n.x += n.w; P.rooms.push_back(n); g_room = (int)P.rooms.size() - 1; return; } y += 13;
    if (btn(x, y, 80, "EDIT ROOM", false, "Open it in WORLD (or double click)")) { g_tab = T_WORLD; centerOn(g_room); } if (btn(x + 81, y, 80, "DELETE") && P.rooms.size() > 1) ask("Delete " + fitText(R->name, 130) + "?", [] { g_pend = snapOf(T_MAP, 0); g_pendOn = true; touch(); P.rooms.erase(P.rooms.begin() + g_room); g_room = tclamp(g_room - 1, 0, (int)P.rooms.size() - 1); g_obj = -1; g_aimRoom = -1; }); y += 17;
    label(x, y, "Rooms that touch are joined:"); label(x, y + 10, "walk off the edge and the"); label(x, y + 20, "screen slides across."); label(x, y + 34, "Bigger rooms scroll.");
    Clip c(VX, VY, VW, VH); fill(VX, VY, VW, VH, 0x0C0E13); bool o = over(VX, VY, VW, VH); if (o && U.wheel) { float wx = mx0 + (U.mx - VX) / (float)z, wy = my0 + (U.my - VY) / (float)z; z = tclamp(z + U.wheel, 1, 5); mx0 = wx - (U.mx - VX) / (float)z; my0 = wy - (U.my - VY) / (float)z; }
    if (o && (U.mp || U.rp)) pan = true; if (pan) { mx0 -= (U.mx - U.pmx) / (float)z; my0 -= (U.my - U.pmy) / (float)z; if (!U.m && !U.r) pan = false; }
    int wx = (int)floorf(mx0 + (U.mx - VX) / (float)z), wy = (int)floorf(my0 + (U.my - VY) / (float)z);
    for (size_t i = 0; i < P.rooms.size(); i++) { Room& r = P.rooms[i]; if (r.map != map) continue; int sx = VX + (int)floorf((r.x - mx0) * z), sy = VY + (int)floorf((r.y - my0) * z); for (int j = 0; j < r.h; j++) for (int k = 0; k < r.w; k++) { size_t q = (size_t)j * r.w + k; fill(sx + k * z, sy + j * z, z, z, tileAvg(r.L[1][q].t ? r.L[1][q] : r.L[0][q])); } box(sx, sy, r.w * z, r.h * z, (int)i == g_room ? K_HI : 0x000000); if ((int)i == g_room || (o && r.in(wx - r.x, wy - r.y))) text(sx + 2, sy - 10, r.name, (int)i == g_room ? K_HI : 0xFFFFFF); }
    if (o) U.tip = "Drag rooms to move them, right drag to look around, wheel zooms, double click to edit.";
    static ULONGLONG last = 0; if (o && U.lp) { int n = P.roomAt(map, wx, wy); if (n >= 0) { if (n == g_room && GetTickCount64() - last < 350) { g_tab = T_WORLD; centerOn(n); } last = GetTickCount64(); g_room = n; g_obj = -1; grab = n; gx = wx - P.rooms[n].x; gy = wy - P.rooms[n].y; } }
    if (grab >= 0) { if (!U.l || grab >= (int)P.rooms.size()) grab = -1; else { Room& r = P.rooms[grab]; int nx = wx - gx, ny = wy - gy; auto sn = [&](int v, int s) { return (int)roundf(v / (float)s) * s; }; if (!U.shift) { nx = sn(nx, 2); ny = sn(ny, 2); for (auto& q : P.rooms) if (&q != &r && q.map == r.map) { if (abs(nx - (q.x + q.w)) < 5) nx = q.x + q.w; if (abs(nx + r.w - q.x) < 5) nx = q.x - r.w; if (abs(ny - (q.y + q.h)) < 5) ny = q.y + q.h; if (abs(ny + r.h - q.y) < 5) ny = q.y - r.h; if (abs(nx - q.x) < 3) nx = q.x; if (abs(ny - q.y) < 3) ny = q.y; } } if (nx != r.x || ny != r.y) { touch(); r.x = nx; r.y = ny; } } }
}

// ---- the pixel tools, shared by SPRITES and TILES ----
static int g_ink = 1, g_ptool = 0, g_pal = 0; enum { PX_PEN, PX_FILL, PX_PAL };
static void pixelPanel(int x, int y, int w) {
    static const char* N[3] = { "PEN", "FILL", "PAL" }; static const char* T[3] = { "Draw. Right click picks a color up", "Fill an area", "Give an 8x8 tile the palette below: each tile has 4 colors" };
    for (int i = 0; i < 3; i++) if (btn(x + i * (w / 3), y, w / 3 - 1, N[i], g_ptool == i, T[i])) g_ptool = i; y += 14; int s = w / 5;
    for (int i = 0; i < 5; i++) { if (i) fill(x + i * s, y, s - 2, 16, P.pals[g_pal].c[i - 1]); else for (int k = 0; k < 8; k++) fill(x + k % 4 * (s - 2) / 4, y + k / 4 * 8, (s - 2) / 4, 8, (k + k / 4) & 1 ? 0x505868 : 0x303640); if (g_ink == i) box(x + i * s - 1, y - 1, s, 18, 0xFFFFFF); if (over(x + i * s, y, s - 2, 16)) { U.tip = i ? sf("Color %d of the palette (key %d)", i, i) : "See-through (key 0)"; if (U.lp) g_ink = i; } if (key('0' + i)) g_ink = i; } y += 20;
    if (btn(x, y, w, sf("%d %s", g_pal, P.pals[g_pal].name.c_str()), false, "Choose another palette")) openPop(POP_PAL, [](int i) { if (i) { g_pal = i - 1; g_ptool = PX_PAL; } });
    if (btn(x, y + 13, w, "EDIT THIS PALETTE")) { extern int g_palSel; g_palSel = g_pal; g_tab = T_PALS; }
}
struct PixView { int cw, ch; std::function<u8*(int, int)> px; std::function<u8&(int, int)> pal; };   // by 8x8 tile
static bool pixelCanvas(PixView& V, int x, int y, int k, bool grid = true) {
    int w = V.cw * 8, h = V.ch * 8; bool ch = false; static bool drawing = false; for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { int v = V.px(i >> 3, j >> 3)[(j & 7) * 8 + (i & 7)]; fill(x + i * k, y + j * k, k, k, v ? P.pals[V.pal(i >> 3, j >> 3)].c[v - 1] : ((i >> 1) + (j >> 1)) & 1 ? 0x2A2F3A : 0x23272F); }
    if (grid) for (int i = 0; i <= V.cw; i++) tint(x + i * 8 * k, y, 1, h * k, 0xFFFFFF, 60); if (grid) for (int j = 0; j <= V.ch; j++) tint(x, y + j * 8 * k, w * k, 1, 0xFFFFFF, 60); box(x - 1, y - 1, w * k + 2, h * k + 2, K_HOV);
    if (!over(x, y, w * k, h * k)) { if (!U.l) drawing = false; return false; } int mx = (U.mx - x) / k, my = (U.my - y) / k, cx = mx >> 3, cy = my >> 3; box(x + mx * k, y + my * k, k, k, 0xFFFFFF); U.tip = sf("%d,%d, tile palette %d. Right click picks up the color.", mx, my, V.pal(cx, cy));
    if (U.r) { int v = V.px(cx, cy)[(my & 7) * 8 + (mx & 7)]; g_ink = v; if (v) g_pal = V.pal(cx, cy); if (g_ptool == PX_PAL) g_ptool = PX_PEN; }
    if (U.lp) { drawing = true; U.focus = 0; } if (!U.l) drawing = false; if (!drawing) return false;
    auto empty = [&](int a, int b) { const u8* q = V.px(a, b); for (int i = 0; i < 64; i++) if (q[i]) return false; return true; };
    auto set = [&](int a, int b) { u8& q = V.px(a >> 3, b >> 3)[(b & 7) * 8 + (a & 7)]; if (q == g_ink) return; touch(); if (g_ink && empty(a >> 3, b >> 3)) V.pal(a >> 3, b >> 3) = (u8)g_pal; q = (u8)g_ink; ch = true; };
    if (g_ptool == PX_PAL) { if (V.pal(cx, cy) != g_pal) { touch(); V.pal(cx, cy) = (u8)g_pal; ch = true; } }
    else if (g_ptool == PX_FILL && U.lp) { int v0 = V.px(cx, cy)[(my & 7) * 8 + (mx & 7)]; if (v0 != g_ink) { std::vector<std::pair<int, int>> q = { { mx, my } }; while (!q.empty()) { auto [a, b] = q.back(); q.pop_back(); if (a < 0 || b < 0 || a >= w || b >= h || V.px(a >> 3, b >> 3)[(b & 7) * 8 + (a & 7)] != v0) continue; set(a, b); for (int d = 0; d < 4; d++) q.push_back({ a + DX[d], b + DY[d] }); } } }
    else if (g_ptool == PX_PEN) { int x0 = (U.pmx - x) / k, y0 = (U.pmy - y) / k, n = U.lp ? 0 : tmax(abs(mx - x0), abs(my - y0)); for (int i = 0; i <= n; i++) { int a = n ? x0 + (mx - x0) * i / n : mx, b = n ? y0 + (my - y0) * i / n : my; if (a >= 0 && b >= 0 && a < w && b < h) set(a, b); } }
    return ch;
}

// ---- SPRITES ----
static int g_spr = 0, g_frame = 0;
static void tabSprites() {
    g_spr = tclamp(g_spr, 0, (int)P.sprites.size() - 1); pend(T_SPRITES, g_spr); static int scroll = 0, nw = 2, nh = 2; static std::string flt; static bool playing = true; int x = 3, y = 16; fill(0, 13, 150, H, K_PAN);
    edit(x, y, 144, 1, flt, 24, "type to filter"); y += 14; std::vector<int> v; int sel = -1; for (size_t i = 0; i < P.sprites.size(); i++) if (has(P.sprites[i].name, flt)) { if ((int)i == g_spr) sel = (int)v.size(); v.push_back((int)i); }
    int hit = list(x, y, 144, 220, (int)v.size(), sel, scroll, [&](int i) { return P.sprites[v[i]].name + (P.sprites[v[i]].dirty ? " *" : ""); }); if (hit >= 0) { g_spr = v[hit]; g_frame = 0; } y += 224;
    if (!U.focus && sel >= 0) { int d = pressed(VK_DOWN) - pressed(VK_UP); if (d) { sel = tclamp(sel + d, 0, (int)v.size() - 1); g_spr = v[sel]; g_frame = 0; showRow(sel, 220, scroll); } }
    label(x, y + 1, "NEW"); num(x + 26, y, 58, "W", nw, 1, 12, 1, "Width in 8 px tiles"); num(x + 86, y, 58, "H", nh, 1, 12, 1, "Height in 8 px tiles"); y += 13;
    auto fresh = [&](std::string b) { int k = 1; std::string n = b; while (P.sprite(n) >= 0) n = sf("%s%d", b.c_str(), ++k); return n; };
    if (btn(x, y, 71, "CREATE", false, "A blank sprite of that size")) { Sprite s; s.name = fresh("MySprite"); s.fw = nw; s.fh = nh; s.ox = nw * 4; s.oy = nh * 8; s.cells.resize((size_t)nw * nh); for (auto& c : s.cells) c.pal = (u8)g_pal; s.dirty = true; P.sprites.push_back(s); g_spr = (int)P.sprites.size() - 1; g_frame = 0; flt.clear(); scroll = 9999; g_unsaved = true; g_pendOn = false; return; }
    if (btn(x + 73, y, 71, "DUPLICATE", false, "Copy the whole sprite under a new name")) { Sprite s = P.sprites[g_spr]; s.name = fresh(s.name + "_"); s.dirty = true; P.sprites.push_back(s); g_spr = (int)P.sprites.size() - 1; flt.clear(); scroll = 9999; g_unsaved = true; g_pendOn = false; return; } y += 15;
    Sprite& s = P.sprites[g_spr]; label(x, y, sf("%dx%d px, %d frame%s", s.fw * 8, s.fh * 8, s.frames, s.frames == 1 ? "" : "s")); y += 11; label(x, y, "Actors use sprites by name;"); label(x, y + 10, "set them in ACTORS.");
    g_frame = tclamp(g_frame, 0, s.frames - 1); const int px = 506; fill(px - 4, 13, W, H, K_PAN);
    // start with a palette this sprite uses
    static int palFor = -1; if (palFor != g_spr) { palFor = g_spr; bool got = false; for (auto& c : s.cells) { for (u8 q : c.px) if (q && !got) { got = true; g_pal = c.pal; } } }
    // canvas
    int k = tmin(16, tmin(340 / (s.fw * 8), 262 / (s.fh * 8))), cx = 152 + (350 - s.fw * 8 * k) / 2, cy = 18 + (264 - s.fh * 8 * k) / 2; fill(151, 13, 350, H, K_BG); PixView V; V.cw = s.fw; V.ch = s.fh; int fr = g_frame; V.px = [&s, fr](int a, int b) { return s.at(fr, a, b).px; }; V.pal = [&s, fr](int a, int b) -> u8& { return s.at(fr, a, b).pal; };
    if (pixelCanvas(V, cx, cy, k)) s.dirty = true;
    { int ox = cx + s.ox * k, oy = cy + s.oy * k; fill(ox - 4, oy, 9, 1, 0xFF50FF); fill(ox, oy - 4, 1, 9, 0xFF50FF); }
    // frames
    int fy = 290, tw = s.fw * 8 + 4; fill(152, fy, 348, 57, 0x181C24); { Clip c(152, fy, 348, 57); int fs = tmax(0, tmin((g_frame + 2) * tw - 348, s.frames * tw - 348)); for (int f = 0; f < s.frames; f++) { int xx = 154 + f * tw - fs; bool o = over(tmax(152, xx), fy, tw, 57); if (f == g_frame) fill(xx - 1, fy + 1, tw - 1, 55, K_ON); else if (o) fill(xx - 1, fy + 1, tw - 1, 55, K_BTN); drawSprite(g_spr, f, xx + 1 + s.ox, fy + 5 + s.oy); if (o && U.lp) g_frame = f; } }
    if (key(VK_LEFT) || key(0xBC)) g_frame = (g_frame + s.frames - 1) % s.frames; if (key(VK_RIGHT) || key(0xBE)) g_frame = (g_frame + 1) % s.frames;
    // right side
    int x2 = px, y2 = 16, w2 = W - px - 3; std::string nm = s.name; if (edit(x2, y2, w2, 1, nm, 40, "", "The sprite's name. Actors that use it follow along") && !nm.empty() && P.sprite(nm) < 0) { std::string old = s.name; g_pendOn = false; g_unsaved = true; for (auto& a : P.actors) for (auto& q : a.spr) if (q == old) q = nm; s.name = nm; s.dirty = true; } y2 += 15;
    pixelPanel(x2, y2, w2); y2 += 64; bool ch = false; int hw = w2 / 2 - 1, n = s.fw * s.fh; auto at = [&](int f) { return s.cells.begin() + f * n; };
    label(x2, y2, "FRAMES", K_HI); y2 += 11; if (btn(x2, y2, hw, "ADD", false, "A copy of this frame after it") && s.frames < 64) { touch(); std::vector<SCell> c(at(g_frame), at(g_frame + 1)); s.cells.insert(at(g_frame + 1), c.begin(), c.end()); s.frames++; g_frame++; ch = true; } if (btn(x2 + hw + 2, y2, hw, "DELETE") && s.frames > 1) { touch(); s.cells.erase(at(g_frame), at(g_frame + 1)); s.frames--; g_frame = tmin(g_frame, s.frames - 1); ch = true; } y2 += 13;
    if (btn(x2, y2, hw, "< EARLIER") && g_frame > 0) { touch(); std::swap_ranges(at(g_frame), at(g_frame + 1), at(g_frame - 1)); g_frame--; ch = true; } if (btn(x2 + hw + 2, y2, hw, "LATER >") && g_frame + 1 < s.frames) { touch(); std::swap_ranges(at(g_frame), at(g_frame + 1), at(g_frame + 1)); g_frame++; ch = true; } y2 += 13;
    if (num(x2, y2, w2, "DELAY", s.delay, 1, 120, 1, "Ticks each frame stays up; 60 a second")) { touch(); ch = true; } y2 += 13; if (toggle(x2, y2, hw, "LOOP", s.loop)) { touch(); ch = true; } if (btn(x2 + hw + 2, y2, hw, playing ? "PAUSE" : "PLAY", playing)) playing = !playing; y2 += 13;
    if (num(x2, y2, hw, "X", s.ox, -64, 160, 1, "The pink cross: where the actor's feet are") | num(x2 + hw + 2, y2, hw, "Y", s.oy, -64, 160, 1, "The pink cross: where the actor's feet are")) { touch(); ch = true; } y2 += 16;
    label(x2, y2, "CHANGE FRAME", K_HI); y2 += 11; auto remap = [&](std::function<std::pair<int, int>(int, int)> f) { touch(); ch = true; std::vector<SCell> c(at(g_frame), at(g_frame + 1)); int pw = s.fw * 8, ph = s.fh * 8; std::vector<SCell> q = c; auto src = [&](int a, int b) -> SCell& { return q[(size_t)(b >> 3) * s.fw + (a >> 3)]; }; for (int b = 0; b < ph; b++) for (int a = 0; a < pw; a++) { auto [i, j] = f(a, b); i = (i % pw + pw) % pw; j = (j % ph + ph) % ph; SCell& d = s.at(g_frame, a >> 3, b >> 3); u8 v2 = src(i, j).px[(j & 7) * 8 + (i & 7)]; d.px[(b & 7) * 8 + (a & 7)] = v2; if (v2) d.pal = src(i, j).pal; } };
    int pw = s.fw * 8, ph = s.fh * 8; if (btn(x2, y2, hw, "FLIP X")) remap([&](int a, int b) { return std::make_pair(pw - 1 - a, b); }); if (btn(x2 + hw + 2, y2, hw, "FLIP Y")) remap([&](int a, int b) { return std::make_pair(a, ph - 1 - b); }); y2 += 13; int qw = w2 / 4 - 1; static const char* AN[4] = { "DN", "UP", "RT", "LT" }; for (int d = 0; d < 4; d++) if (btn(x2 + d * (qw + 1), y2, qw, AN[d], false, "Move the drawing 1 px")) remap([&](int a, int b) { return std::make_pair(a - DX[d], b - DY[d]); }); y2 += 16;
    if (ch) s.dirty = true; int ph2 = H - 14 - y2; fill(x2, y2, w2, ph2, K_BG); { Clip c(x2, y2, w2, ph2); static int pt = 0; if (playing) pt++; drawSprite(g_spr, playing ? (pt / tmax(1, s.delay)) % s.frames : g_frame, x2 + w2 / 2 + (s.ox - s.fw * 4) * 2, y2 + ph2 / 2 + (s.oy - s.fh * 4) * 2, 2); }
}

// ---- TILES ----
static void tabTiles() {
    pend(T_TILES, g_sheet); fill(0, 13, W, H, K_PAN); sheetPicker(3, 16, 330, H - 30, 40); const Sheet& S = SHEETS[g_sheet]; int cw = tmin(g_selW, 6), ch = tmin(g_selH, 6), first = S.first + g_selY * S.cols + g_selX; auto T = [&](int a, int b) -> Tile& { return P.tiles[first + b * S.cols + a]; };
    static int palFor = -1; if (palFor != first) { palFor = first; g_pal = T(0, 0).pal; }
    int x = 338, k = tmin(12, tmin(160 / (cw * 8), 160 / (ch * 8))); PixView V; V.cw = cw; V.ch = ch; V.px = [&](int a, int b) { return T(a, b).px; }; V.pal = [&](int a, int b) -> u8& { return T(a, b).pal; }; fill(x, 16, 164, 164, K_BG); if (pixelCanvas(V, x + 2, 18, k)) for (int b = 0; b < ch; b++) for (int a = 0; a < cw; a++) T(a, b).dirty = true;
    pixelPanel(506, 16, 131); label(506, 82, sf("Tile %d, %dx%d", first, g_selW, g_selH)); toggle(506, 94, 131, "SNAP 16 PX", g_snap);
    // tiled preview
    { Clip c(506, 110, 131, 70); fill(506, 110, 131, 70, 0); for (int yy = 0; yy < 9; yy++) for (int xx = 0; xx < 17; xx++) { Cell q; q.t = (u16)(first + yy % ch * S.cols + xx % cw); drawCell(q, 506 + xx * 8, 110 + yy * 8); } }
    int y = 186; label(x, y, "USUAL COLLISION", K_HI); label(x + 112, y, "used by AUTO WALLS in WORLD"); y += 12;
    for (int i = 0; i < C_N; i++) { int xx = x + i % 4 * 75, yy = y + i / 4 * 13; bool on = true; for (int b = 0; b < g_selH; b++) for (int a = 0; a < g_selW; a++) on &= T(a, b).col == i; if (btn(xx, yy, 73, COL_NAME[i], on)) { touch(); for (int b = 0; b < g_selH; b++) for (int a = 0; a < g_selW; a++) { T(a, b).col = (u8)i; T(a, b).dirty = true; } } } y += 58;
    label(x, y, "A cut BUSH becomes the 16x16 tile to its right."); y += 16; label(x, y, "ANIMATION", K_HI); y += 12; int ai = first < TILE_N ? g_animOf[first] : -1;
    if (ai < 0) { label(x, y + 1, "These tiles stand still."); if (btn(x + 150, y, 149, "ANIMATE", false, "The next frames are the blocks to the right, by default")) { touch(); TileAnim a; a.first = first; a.w = g_selW; a.h = g_selH; a.step = g_selW; a.frames = 2; P.anims.push_back(a); buildAnims(); } }
    else { TileAnim& a = P.anims[ai]; bool c = num(x, y, 98, "FRAMES", a.frames, 2, 16) | num(x + 100, y, 98, "DELAY", a.delay, 1, 240, 1, "Ticks per frame; 60 a second") | num(x + 200, y, 99, "STEP", a.step, -4000, 4000, 1, sf("Tiles from one frame to the next. One row down is %d", S.cols).c_str()); y += 13; label(x, y + 1, sf("%dx%d tiles from tile %d", a.w, a.h, a.first)); if (c) { touch(); buildAnims(); } if (btn(x + 200, y, 99, "STOP ANIMATING")) { touch(); P.anims.erase(P.anims.begin() + ai); buildAnims(); } }
    y = H - 36; label(x, y, "EXTRA has empty rows for your own tiles."); label(x, y + 11, "Changing a tile changes it in every room.");
}

// ---- PALETTES ----
int g_palSel = 0;
static const u32 SWATCHES[] = {
    0xFFFFCC, 0xCCCC99, 0x999966, 0x666633, 0x333300, 0x666600, 0x999933, 0xCCCC66, 0xFFFF99, 0xFFFF66, 0xCCCC33, 0x999900,
    0xCCFF99, 0x99CC66, 0x669933, 0x336600, 0x003300, 0x336633, 0x669966, 0x99CC99, 0xCCFFCC, 0xCCFFFF, 0x99CCCC, 0x669999,
    0x336666, 0x003333, 0x000033, 0x333366, 0x666699, 0x9999CC, 0xFFCCFF, 0xCC99CC, 0x996699, 0x663366, 0x330033, 0x660033,
    0x990033, 0xCC3333, 0xFF6633, 0xFF9966, 0xFFCCCC, 0xCC9999, 0x996666, 0x663333, 0x996600, 0xCC9933, 0xFFCC66, 0xFFCC99,
    0xCC9966, 0x996633, 0x663300, 0xCC9900, 0xFFCC00, 0xFF9900, 0xCC6600, 0x993300, 0x660000, 0x330000, 0x000000, 0x333333,
    0x666666, 0x999999, 0xCCCCCC, 0xFFFFFF };
static const int SWATCH_N = sizeof SWATCHES / sizeof SWATCHES[0];
static void tabPals() {
    pend(T_PALS, 0); fill(0, 13, W, H, K_PAN); static int scroll = 0, slot = 0; static u32 clip[4] = {}; static bool hasClip = false; g_palSel = tclamp(g_palSel, 0, (int)P.pals.size() - 1); const int cols = 8, cw = 57, rows = (H - 30) / 13; if (over(0, 13, 460, H) && U.wheel) scroll -= U.wheel; scroll = tclamp(scroll, 0, tmax(0, ((int)P.pals.size() + cols - 1) / cols - rows));
    for (int i = scroll * cols; i < (int)P.pals.size() && i < (scroll + rows) * cols; i++) { int xx = 4 + i % cols * cw, yy = 17 + (i / cols - scroll) * 13; if (i == g_palSel) fill(xx - 1, yy - 1, cw - 1, 13, 0xFFFFFF); swatch(xx, yy, i, 13, 11); if (over(xx, yy, cw - 2, 12)) { U.tip = sf("%d: %s", i, P.pals[i].name.c_str()); if (U.lp) { g_palSel = i; } } }
    Pal& p = P.pals[g_palSel]; int x = 466, y = 17, w = W - x - 5; bool ch = false; label(x, y, sf("PALETTE %d%s", g_palSel, p.dirty ? " *" : ""), K_HI); y += 12; ch |= edit(x, y, w, 1, p.name, 30); y += 16; int s = w / 4;
    for (int i = 0; i < 4; i++) { fill(x + i * s, y, s - 2, 28, p.c[i]); if (slot == i) box(x + i * s - 1, y - 1, s, 30, 0xFFFFFF); if (over(x + i * s, y, s - 2, 28)) { U.tip = sf("Color %d", i + 1); if (U.lp) slot = i; } } y += 34; ch |= rgbEdit(x, y, w, p.c[slot], 0); y += 54;
    // goochie's color sheet: 6 to a row there, 6 to a column here
    for (int i = 0; i < SWATCH_N; i++) { int xx = x + i / 6 * 15, yy = y + i % 6 * 9; u32 c = SWATCHES[i]; fill(xx, yy, 15, 9, c); bool o = over(xx, yy, 15, 9); if (c == p.c[slot] || o) box(xx, yy, 15, 9, (c >> 8 & 255) > 140 ? 0x000000 : 0xFFFFFF); if (o) { U.tip = sf("#%06X: click to make it color %d", c, slot + 1); if (U.lp && p.c[slot] != c) { p.c[slot] = c; ch = true; } } } y += 58;
    if (btn(x, y, w / 2 - 1, "COPY")) { memcpy(clip, p.c, sizeof clip); hasClip = true; } if (btn(x + w / 2 + 1, y, w / 2 - 1, "PASTE") && hasClip) { memcpy(p.c, clip, sizeof clip); ch = true; } y += 13;
    if (btn(x, y, w, "SNAP TO GBC COLORS", false, "Round to the Game Boy Color's 32 steps per channel")) { for (u32& c : p.c) { u32 o = 0; for (int q = 0; q < 24; q += 8) { int v = (c >> q & 255) >> 3; o |= (u32)(v << 3 | v >> 2) << q; } c = o; } ch = true; } y += 13;
    if (btn(x, y, w, "NEW PALETTE", false, "A copy of this one") && P.pals.size() < 254) { touch(); Pal n = p; n.name += " COPY"; n.dirty = true; P.pals.push_back(n); g_palSel = (int)P.pals.size() - 1; scroll = 999; return; } y += 18;
    if (ch) { touch(); p.dirty = true; } label(x, y, "To recolor one spot, paint"); label(x, y + 10, "with PAL in WORLD. To"); label(x, y + 20, "recolor one character, give"); label(x, y + 30, "it a palette in ACTORS."); y += 44;
    fill(x, y, w, H - 16 - y, 0); Clip c(x, y, w, H - 16 - y); label(x + 3, y + 3, "live room"); const Room& R = P.rooms[g_room]; for (int l = 0; l < 3; l++) drawLayer(R, l, x, y);
}

// ---- ACTORS ----
int g_actor = 0;
static void tabActors() {
    fill(0, 13, W, H, K_PAN); static int scroll = 0; pend(T_ACTORS, 0); g_actor = tclamp(g_actor, 0, tmax(0, (int)P.actors.size() - 1)); int x = 3, y = 16;
    int hit = list(x, y, 144, 290, (int)P.actors.size(), g_actor, scroll, [&](int i) { return P.actors[i].name; }, [&](int i, int xx, int yy) { static const u32 KC[4] = { 0x70F090, 0xF06050, 0xFFD866, 0x9098A8 }; fill(xx, yy + 1, 2, 8, KC[P.actors[i].kind]); }); if (hit >= 0) g_actor = hit; y += 294;
    if (btn(x, y, 47, "NEW")) { touch(); Actor a; int k = 1; do a.name = sf("ACTOR %d", k++); while (P.actor(a.name) >= 0); for (auto& s : a.spr) s = "OldManS"; P.actors.push_back(a); g_actor = (int)P.actors.size() - 1; scroll = 999; }
    if (P.actors.empty()) return;
    if (btn(x + 48, y, 47, "COPY")) { touch(); Actor a = P.actors[g_actor]; std::string b = a.name; int k = 2; do a.name = sf("%s %d", b.c_str(), k++); while (P.actor(a.name) >= 0); P.actors.push_back(a); g_actor = (int)P.actors.size() - 1; scroll = 999; }
    if (btn(x + 96, y, 48, "DELETE")) { int used = 0; for (auto& r : P.rooms) for (auto& o : r.objs) used += o.type == O_ACTOR && o.def == g_actor; ask(used ? sf("Delete it and the %d in rooms?", used) : "Delete " + fitText(P.actors[g_actor].name, 120) + "?", [] { g_pend = snapOf(T_ACTORS, 0); g_pendOn = true; touch(); for (auto& r : P.rooms) { r.objs.erase(std::remove_if(r.objs.begin(), r.objs.end(), [](const Obj& o) { return o.type == O_ACTOR && o.def == g_actor; }), r.objs.end()); for (auto& o : r.objs) if (o.def > g_actor) o.def--; } P.actors.erase(P.actors.begin() + g_actor); g_obj = -1; }); }
    Actor& a = P.actors[g_actor]; bool ch = false; x = 156; y = 18; int w = 230; label(x, y + 1, "NAME"); std::string nm = a.name; if (edit(x + 40, y, w - 40, 1, nm, 24) && !nm.empty() && P.actor(nm) < 0) { a.name = nm; ch = true; } y += 15;
    if (int d = pick(x, y, w, "KIND", KIND_NAME[a.kind], "NPCs talk, enemies hurt, items are picked up, props just stand there")) { a.kind = (a.kind + d + K_N) % K_N; ch = true; } y += 13; if (int d = pick(x, y, w, "MOVES", AI_NAME[a.ai])) { a.ai = (a.ai + d + AI_N) % AI_N; ch = true; } y += 13;
    ch |= num(x, y, w, "SPEED, PX A FRAME", a.speed, 0, 6, .05f); y += 13; ch |= num(x, y, w, "HEALTH, SWORD HITS", a.hp, 1, 99); y += 13; ch |= num(x, y, w, a.kind == K_ITEM ? "WORTH" : "HURTS, QUARTER HEARTS", a.dmg, 0, 99, 1, a.kind == K_ITEM ? "1 gives rubies; 2 or more, or an item named HEART, heals that many quarter hearts" : "What touching it costs you"); y += 13; ch |= num(x, y, w / 2 - 1, "BODY W", a.bw, 2, 64) | num(x + w / 2 + 1, y, w / 2 - 1, "H", a.bh, 2, 64); y += 13;
    if (btn(x, y, 140, a.pal ? sf("PALETTE %d", a.pal - 1) : "PALETTE: ITS OWN", a.pal != 0, "Recolor the whole actor")) openPop(POP_PAL, [](int i) { g_pend = snapOf(T_ACTORS, 0); g_pendOn = true; touch(); P.actors[g_actor].pal = i; }); if (a.pal) swatch(x + 146, y + 1, a.pal - 1, 20); y += 17;
    label(x, y, "SPRITES", K_HI); label(x + 62, y, "click one to change it"); y += 12;
    for (int d = 0; d < 4; d++) { static const int O[4] = { DIR_S, DIR_N, DIR_E, DIR_W }; int q = O[d], xx = x + d * 58; bool o = over(xx, y, 56, 74); fill(xx, y, 56, 74, o ? K_HOV : K_BG); int id = P.sprite(a.spr[q]); { Clip c(xx, y, 56, 63); if (id >= 0) { const Sprite& s = P.sprites[id]; int k = s.fw <= 3 && s.fh <= 3 ? 2 : 1; drawSprite(id, g_tick / tmax(1, s.delay) % s.frames, xx + 28 + (s.ox - s.fw * 4) * k, y + 32 + (s.oy - s.fh * 4) * k, k, a.pal); } } label(xx + (56 - textW(DIR_NAME[q])) / 2, y + 64, DIR_NAME[q]); if (o) { U.tip = a.spr[q].empty() ? "No sprite" : a.spr[q]; if (U.lp) openPop(POP_SPRITE, [q](int i) { g_pend = snapOf(T_ACTORS, 0); g_pendOn = true; touch(); std::string n = i ? P.sprites[i - 1].name : ""; Actor& b = P.actors[g_actor]; b.spr[q] = n; if (q == DIR_S && n.size() > 1 && n.back() == 'S') { std::string base = n.substr(0, n.size() - 1); static const char* E = "SNEW"; for (int j = 1; j < 4; j++) if (P.sprite(base + E[j]) >= 0) b.spr[j] = base + E[j]; } }); } } y += 78;
    if (btn(x, y, 114, "SAME ALL ROUND", false, "Use the south sprite for every direction")) { for (int d = 1; d < 4; d++) a.spr[d] = a.spr[0]; ch = true; } if (btn(x + 116, y, 114, "EDIT THE SPRITE") && P.sprite(a.spr[0]) >= 0) { g_spr = P.sprite(a.spr[0]); g_frame = 0; g_tab = T_SPRITES; } y += 17;
    if (a.kind == K_NPC) { label(x, y, "USUAL LINE", K_HI); label(x + 78, y, "(rooms can override it)"); y += 12; ch |= edit(x, y, w, 4, a.text, 400, "Click and type"); } if (ch) touch();
    // where it is
    x = 396; y = 18; label(x, y, "PLACED IN", K_HI); label(x + 70, y, "click to go there"); y += 12; int row = 0; for (size_t r = 0; r < P.rooms.size(); r++) for (size_t i = 0; i < P.rooms[r].objs.size(); i++) { const Obj& o = P.rooms[r].objs[i]; if (o.type != O_ACTOR || o.def != g_actor || row >= 24) continue; bool h = over(x, y + row * 13, 240, 12); fill(x, y + row * 13, 240, 12, h ? K_HOV : K_BTN); Clip c(x, y + row * 13, 240, 12); label(x + 3, y + row * 13 + 1, P.rooms[r].name, K_TXT); label(x + 84, y + row * 13 + 1, fitText(o.text, 150)); if (h && U.lp) { g_room = (int)r; g_obj = (int)i; g_layer = 4; g_tab = T_WORLD; centerOn(g_room); } row++; } if (!row) label(x, y + 2, "Nowhere yet. Add it with + ACTOR in WORLD, layer OBJECTS.");
}

// ---- SETTINGS ----
static void tabSet() {
    pend(T_SET, 0); fill(0, 13, W, H, K_PAN); int n = 0; bool ch = false; for (auto& d : SETS) { if (!d.label) continue; int x = 4 + n / 18 * 214, y = 18 + n % 18 * 13; ch |= num(x, y, 210, d.label, P.set.*d.p, d.lo, d.hi, d.step); n++; }
    int y = 262; label(4, y, "PAPER", K_HI); label(120, y, "INK", K_HI); u32 a = (u32)P.set.paper, b = (u32)P.set.ink; if (rgbEdit(4, y + 12, 108, a, 1)) { P.set.paper = (float)a; ch = true; } if (rgbEdit(120, y + 12, 108, b, 2)) { P.set.ink = (float)b; ch = true; } paperBox(240, y + 6, 220, 42, a, b); text8(250, y + 13, "The quick brown fox jumps", b); text8(250, y + 23, "over 12 lazy dogs!", b);
    if (btn(434, 18, 200, "RESET EVERY NUMBER")) { P.set = Settings(); ch = true; } static const char* TX[] = { "Walking follows the 16-bit game:", "1.5 px a frame as 2,1,2,1 and", "1 px per axis on diagonals.", "", "HALF GRID ASSIST at 1 adds the", "first game's pull to the 8 px grid.", "", "Times are in frames, 60 a second.", "", "SWING FRAME 1 to 3: how long each", "sword picture stays up.", "", "START ON THE DEV MAP at 0 puts", "you back in the village." }; for (int i = 0; i < 14; i++) label(434, 38 + i * 11, TX[i]); if (ch) touch();
}

void playFrom(int room, int x, int y);
static void edOpen() { g_edOn = true; g_vw = W; g_vh = H; g_room = tclamp(G.room, 0, (int)P.rooms.size() - 1); if (g_brush.c.empty()) brushFromSel(); g_obj = -1; g_aimRoom = -1; centerOn(g_room); U.focus = 0; }
static void edClose() { g_edOn = false; g_vw = GW; g_vh = GH; U.focus = 0; g_pop = POP_NONE; g_aimRoom = -1; buildAnims(); }
void playFrom(int room, int x, int y) { edClose(); int hp = G.p.hp > 0 ? G.p.hp : (int)P.set.hearts * 4, ruby = G.p.ruby; enterAt(room, x, y, DIR_S); G.p.hp = hp; G.p.ruby = ruby; }
// back into the game where you left it, with the room as it is now
static void edPlay() { int r = tclamp(G.room, 0, (int)P.rooms.size() - 1), x = tclamp(G.p.x, 8, P.rooms[r].w * 8 - 8), y = tclamp(G.p.y, 12, P.rooms[r].h * 8 - 2), d = G.p.dir; playFrom(r, x, y); G.p.dir = d; if (!playerFits(G.R, x, y, false)) { int hp = G.p.hp; newGame(); G.p.hp = hp; } }
static void edFrame() {
    U.id = 0; U.tip.clear(); CX0 = CY0 = 0; CX1 = W; CY1 = H; fill(0, 0, W, H, K_BG); U.eat = g_pop != POP_NONE; bool popWas = g_pop != POP_NONE;
    if (ctrlKey('S')) saveWorld(); if (ctrlKey('Z')) { U.focus = 0; undoStep(g_undo, g_redo, "undo"); } if (ctrlKey('Y')) { U.focus = 0; undoStep(g_redo, g_undo, "redo"); }
    std::vector<int> keys = U.keys; std::string chars = U.chars; if (popWas) { U.keys.clear(); U.chars.clear(); }
    int tab = g_tab; switch (tab) { case T_WORLD: tabWorld(); break; case T_MAP: tabMap(); break; case T_SPRITES: tabSprites(); break; case T_TILES: tabTiles(); break; case T_PALS: tabPals(); break; case T_ACTORS: tabActors(); break; case T_SET: tabSet(); break; }
    fill(0, 0, W, 13, K_LINE); int x = 2; for (int i = 0; i < T_N; i++) { int w = textW(TAB_NAME[i]) + 10; if (btn(x, 1, w, TAB_NAME[i], g_tab == i)) { g_tab = i; if (i == T_WORLD) centerOn(g_room); } x += w + 2; }
    if (btn(W - 182, 1, 38, "UNDO", false, "Ctrl+Z")) undoStep(g_undo, g_redo, "undo"); if (btn(W - 142, 1, 38, "REDO", false, "Ctrl+Y")) undoStep(g_redo, g_undo, "redo"); if (btn(W - 100, 1, 48, g_unsaved ? "SAVE *" : "SAVE", g_unsaved, "Ctrl+S: writes link_world.txt next to the game")) saveWorld(); if (btn(W - 50, 1, 48, "PLAY", false, "F1: back to the game")) { edPlay(); return; }
    if (popWas && g_pop) { U.eat = false; U.keys = keys; U.chars = chars; drawPop(); } else if (g_pop && !popWas) g_popNew = true;
    CX0 = CY0 = 0; CX1 = W; CY1 = H; fill(0, H - 12, W, 12, K_LINE); bool m = !g_msg.empty() && g_tick - g_msgT < 180; text(4, H - 11, fitText(m ? g_msg : U.tip.empty() ? "F1 plays, Ctrl+S saves, Ctrl+Z undoes. Hover anything for help." : U.tip, W - 8), m ? K_HI : K_DIM);
}

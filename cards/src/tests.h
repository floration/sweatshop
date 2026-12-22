#pragma once
// Developer self test (build.bat runs it when obj\autotest exists): pictures, rules, random play, a playing bot and a solver.
#include <queue>
#include <unordered_set>
static void savePNG(const std::string& path) {
    FILE* f = fopen(path.c_str(), "wb"); if (!f) return; static u32 ct[256]; if (!ct[1]) for (u32 i = 0; i < 256; i++) { u32 k = i; for (int j = 0; j < 8; j++) k = k & 1 ? 0xEDB88320u ^ (k >> 1) : k >> 1; ct[i] = k; }
    typedef std::vector<u8> B; auto be = [](B& v, u32 x) { for (int s = 24; s >= 0; s -= 8) v.push_back((u8)(x >> s)); };
    auto chunk = [&](const char* t, const B& d) { B b; be(b, (u32)d.size()); b.insert(b.end(), t, t + 4); b.insert(b.end(), d.begin(), d.end()); u32 c = ~0u; for (size_t i = 4; i < b.size(); i++) c = ct[(c ^ b[i]) & 255] ^ c >> 8; be(b, ~c); fwrite(b.data(), 1, b.size(), f); };
    const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); const int k = 2; B h; be(h, W * k); be(h, H * k); h.insert(h.end(), { 8, 2, 0, 0, 0 }); chunk("IHDR", h);
    B raw; for (int y = 0; y < H * k; y++) { raw.push_back(0); for (int x = 0; x < W * k; x++) { u32 c = FB[y / k * W + x / k]; raw.push_back((u8)(c >> 16)); raw.push_back((u8)(c >> 8)); raw.push_back((u8)c); } }
    B z = { 0x78, 1 }; u32 a = 1, b = 0; for (u8 v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    for (size_t p = 0; p < raw.size();) { size_t n = std::min<size_t>(65535, raw.size() - p); z.push_back(p + n == raw.size()); z.push_back(n & 255); z.push_back((u8)(n >> 8)); z.push_back(~n & 255); z.push_back((u8)(~n >> 8)); z.insert(z.end(), raw.begin() + p, raw.begin() + p + n); p += n; }
    be(z, b << 16 | a); chunk("IDAT", z); chunk("IEND", {}); fclose(f);
}
static void check(bool ok, const char* f, ...) { char b[256]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); LOG("%s %s", ok ? "ok  " : "FAIL", b); }
static void run(double s) { for (int i = 0; i < (int)(s * 60); i++) frame(1 / 60.); }
static void press(int x, int y) { I.mx = x; I.my = y; I.l = I.lp = true; frame(1 / 60.); I.l = false; I.lr = true; frame(1 / 60.); }
static void dragTo(int x0, int y0, int x1, int y1, bool drop = true) { I.mx = x0; I.my = y0; I.l = I.lp = true; frame(1 / 60.); I.mx = (x0 + x1) / 2; I.my = (y0 + y1) / 2; frame(1 / 60.); I.mx = x1; I.my = y1; frame(1 / 60.); if (drop) { I.l = false; I.lr = true; frame(1 / 60.); } }
static const char* fullName(int m) { static char b[NMODES][40]; snprintf(b[m], 40, "%s_%s", m / TIERS == FORTY ? "FortyThieves" : MODES[m].name, TIER_NAMES[MODES[m].tier]); return b[m]; }
static bool samePiles(const State& a, const State& b) { for (int p = 0; p < P_N; p++) if (a.p[p] != b.p[p]) return false; return a.base == b.base && a.shifts == b.shifts; }
static void load(const State& s) { G.s = s; G.play = true; G.time = 0; resetTable(); snapAll(); }

// opens every game in every tier through the picker and plays a little
static void testModes(const std::string& out) {
    int widest = 0; for (int m = 0; m < NMODES; m++) {
        int g = m / TIERS, t = m % TIERS, x, y; g_theme = g == CRES || g == YUK ? t % 3 : (g + t) % 3; g_spSuits = g == SPID ? 4 : 1; g_draw = t == 2 ? 3 : 1; g_seed = 777 + m; tabPos(t, x); press(x + 20, 52); tilePos(g, x, y); press(x + 30, y + 40);
        bool ok = G.play && G.s.mode == m && isSane(G.s); check(ok, "%s opens: %d cards, %d columns, %d in stock", fullName(m), G.s.total(), G.s.cols(), (int)G.s.p[P_STOCK].size()); if (!ok) return;
        run(4); widest = tmax(widest, g_barEnd); bool in_ = true; for (int p = 0; p < P_N; p++) for (u16 q : G.s.p[p]) { const CardView& c = g_cv[cid(q)]; in_ = in_ && c.x >= 2 && c.x + CW <= W - 2 && c.y >= 20 && c.y + CH <= H && c.x == c.tx && c.y == c.ty; } check(in_, "every card is on the screen");
        std::vector<Mv> v; for (int k = 0; k < 14; k++) { listMoves(G.s, v); if (!v.empty() && v[0].score > 0) playMove(v[0].from, v[0].i, v[0].to); else if (canTap(G.s)) playStock(); run(.05); }
        G.toastT = 0; run(1.5); savePNG(out + fullName(m) + ".png"); if (!isSane(G.s)) check(false, "%s broke", fullName(m));
        for (auto& l : rulesText(G.s)) if (textW(l.c_str()) > 392) check(false, "rules line too wide (%d): %s", textW(l.c_str()), l.c_str());
        nextHint(); run(.1); if (t == 1) savePNG(out + fullName(m) + "_hint.png"); press(436, 8); check(G.rules, "rules open"); run(.05); if (t == 3) savePNG(out + fullName(m) + "_rules.png"); press(300, 200); I.mx = I.my = -1;
        int um = G.s.moves; if (!G.undo.empty()) { doUndo(); check(G.s.moves < um && isSane(G.s), "undo"); } press(20, 8); check(!G.play && g_save[m].has, "menu keeps the game");
    }
    check(widest <= 232, "the longest name ends at %d, before the clock", widest);
    g_theme = 0; g_stat[0].played = 12; g_stat[0].won = 5; int x, y; for (int t = 0; t < TIERS; t++) { tabPos(t, x); press(x + 20, 52); I.mx = I.my = -1; run(.5); savePNG(out + "menu_" + TIER_NAMES[t] + ".png"); } g_theme = 1; g_pick = EASY; tilePos(7, x, y); I.mx = x + 40; I.my = y + 40; run(.5); savePNG(out + "menu_hover.png");
    // every tier next to each other in every theme
    for (int t = 0; t < 3; t++) { g_theme = t; drawTable(); for (int r = 0; r < TIERS; r++) { g_tier = r; for (int u = 0; u < (r ? 6 : 4); u++) { drawCell(100 + u * 52, 24 + r * 82, faceCell(u, 9)); if (r < 3) continue; } text(20, 50 + r * 82, TIER_NAMES[r], T().text); } savePNG(out + "colors_" + THEMES[t].name + ".png"); }
    // board patterns: the button, the key, a sheet of all of them per theme, and each one under a game
    g_theme = 0; G.play = false; press(460, 344); check(g_pattern == 1, "the pattern button"); I.keys.push_back('P'); frame(1 / 60.); check(g_pattern == 2, "P changes the pattern"); I.mx = I.my = -1;
    static u32 sheet[W * H]; for (int t = 0; t < 3; t++) { for (int p = 0; p < PATTERNS; p++) { g_pattern = p; buildTables(); int ox = p % 5 * 128, oy = p / 5 * 180; for (int j = 0; j < 180; j++) memcpy(&sheet[(oy + j) * W + ox], &g_table[t][(j + 90) * W + 256], 128 * 4); } g_theme = t; memcpy(FB, sheet, sizeof FB); for (int p = 0; p < PATTERNS; p++) { text(p % 5 * 128 + 6, p / 5 * 180 + 6, PAT_NAMES[p], T().text); if (textW((std::string("Pattern: ") + PAT_NAMES[p]).c_str()) > 124) check(false, "pattern name too wide"); } savePNG(out + "patterns_" + THEMES[t].name + ".png"); }
    for (int p = 0; p < PATTERNS; p++) { g_pattern = p; buildTables(); g_theme = p % 3; g_draw = 1; g_seed = 900 + p; fresh(modeOf(p % 2 ? FREE : KLON, p % 4)); run(4); savePNG(out + "board_" + PAT_NAMES[p] + ".png"); }
    G.play = false; g_theme = 0; g_pattern = PAT_SUITS; buildTables(); frame(1 / 60.); savePNG(out + "menu_pattern.png");
    // the new suits screen
    check(initSymbols(), "%d new suits, pips found on ace to ten", NSYM); check(textW("Dev: new suits") <= 94, "dev labels fit"); for (auto& s : SYMS) if (textW(s.name) > 56) check(false, "suit name too wide (%d): %s", textW(s.name), s.name);
    for (const char* c : CATS) if (textW((std::string(c) + " 32").c_str()) > 74) check(false, "tab name too wide: %s", c);
    int same2 = 0; for (int a = 0; a < NSYM; a++) for (int b = 0; b < a; b++) { int db = 0, ds = 0; for (int i = 0; i < BIG * BIG; i++) db += g_big[a][i] != g_big[b][i]; for (int i = 0; i < PIP * PIP; i++) ds += g_small[a][i] != g_small[b][i]; if (!strcmp(SYMS[a].name, SYMS[b].name) || db < 30 || ds < 4) { same2++; LOG("  alike: %s and %s, %d pixels apart, pips %d", SYMS[a].name, SYMS[b].name, db, ds); } } check(!same2, "no two suits share a name or look alike");
    press(588, 23); check(g_symMenu, "the new suits button"); for (int s : { 0, 5, 5, 31, 16 }) { int tx, ty; symTile(s, tx, ty); press(tx + 20, ty + 30); } press(8 + 5 * 81 + 39, 19); check(g_symCat == 5, "a tab by mouse"); { int tx, ty; symTile(0, tx, ty); press(tx + 20, ty + 30); }
    check(symList() == "Tarot: 1 Crown, 17 Scepter, 32 Throne; Runes: 1 Fehu", "picking and dropping: %s", symList().c_str()); press(565, 275); check(g_symCopied > 0, "copy picks");
    I.keys.push_back(VK_RIGHT); frame(1 / 60.); check(g_symCat == 0, "right goes round to the first tab"); I.keys.push_back(VK_LEFT); frame(1 / 60.); check(g_symCat == 5, "left goes back"); u32 before[NCAT]; memcpy(before, g_symPicks, sizeof before); press(565, 298); check(symList() == "Tarot: 1 Crown, 17 Scepter, 32 Throne", "clearing a tab leaves the others"); memcpy(g_symPicks, before, sizeof before);
    for (int c = 0; c < NCAT; c++) {
        g_theme = c % 3; g_symCat = c; g_symInk = c; g_symAt = 9 + c; I.mx = I.my = -1; frame(1 / 60.); savePNG(out + "suits_" + CATS[c] + ".png");
        g_theme = 0; rect(0, 0, W, H, 0xEFE6D6); for (int k = 0; k < PERCAT; k++) { int s = g_tab[c][k], x = k % 8 * 80 + 1, y = k / 8 * 90 + 1; for (int j = 0; j < BIG; j++) for (int i = 0; i < BIG; i++) if (g_big[s][j * BIG + i]) rect(x + i * 2, y + j * 2, 2, 2, 0x202020); for (int j = 0; j < PIP; j++) for (int i = 0; i < PIP; i++) if (g_small[s][j * PIP + i]) rect(x + 54 + i * 2, y + 14 + j * 2, 2, 2, 0x902020); text(x + 4, y + 60, SYMS[s].name, 0x202020, 1, false); } savePNG(out + "suitsheet_" + CATS[c] + ".png");
    }
    g_symCat = 0; I.keys.push_back(VK_ESCAPE); frame(1 / 60.); check(!g_symMenu && !G.play, "Esc leaves it"); u32 picks[NCAT]; memcpy(picks, g_symPicks, sizeof picks);
    // save file round trip, all forty
    g_savePath = out + "roundtrip.sav";g_draw = 3; g_spSuits = 2; g_pick = 2; static Save keep[NMODES]; for (int m = 0; m < NMODES; m++) { fresh(m); for (int k = 0; k < 3; k++) if (hasStock(G.s.kind())) tapStock(G.s); G.counted = true; store(); keep[m] = g_save[m]; } G.play = false; for (auto& s : g_save) s = Save(); g_draw = 1; g_pick = 0; g_pattern = 0; memset(g_symPicks, 0, sizeof g_symPicks); loadAll();
    bool same = !memcmp(g_symPicks, picks, sizeof picks) && g_draw == 3 && g_pick == 2 && g_pattern == PAT_SUITS; for (int m = 0; m < NMODES; m++) same = same && g_save[m].has == !isWon(keep[m].s) && samePiles(g_save[m].s, keep[m].s) && g_save[m].s.moves == keep[m].s.moves; check(same, "save file round trip");
    // a file from the version with six games: FreeCell Extreme becomes FreeCell Normal
    State o = newDeal(modeOf(FREE, NORMAL), 6, 1, 42); FILE* f = fopen(g_savePath.c_str(), "w"); fprintf(f, "cards1\nopt 0 3 1 1 1\nsymbols 65537\nstat 8 9 4 77 120.50\ngame 4 6 1 5 42 33.00 1\n"); for (int p = 0; p < 30; p++) { fprintf(f, "%d", (int)o.p[p].size()); for (u16 c : o.p[p]) fprintf(f, " %d", c); fputc('\n', f); } fclose(f);
    for (auto& s : g_save) s = Save(); for (auto& s : g_stat) s = Stat(); memset(g_symPicks, 0, sizeof g_symPicks); loadAll(); check(symList() == "Omens: 1 Eye; Witch: 3 Candle", "picks from before the tabs are kept: %s", symList().c_str()); memset(g_symPicks, 0, sizeof g_symPicks); const Save& n = g_save[modeOf(FREE, NORMAL)]; check(n.has && samePiles(n.s, o) && n.s.moves == 5 && g_stat[variant(modeOf(FREE, NORMAL), 6, 1)].won == 4, "old save files still load"); DeleteFileA(g_savePath.c_str()); g_savePath.clear();
}

static u16 card(int suit, int rank, int suits = 0, int deck = 0) { return (u16)(((deck * suits + suit) * 13 + rank) | UP); }
static void testRules() {
    enum { C, S, H_, D, ST, M };
    auto on = [](int game, int tier, u16 a, u16 b) { State s; s.mode = modeOf(game, tier); s.suits = tier ? 6 : 4; s.p[P_COL] = { a }; s.p[P_COL + 1] = { b }; return canDrop(s, P_COL + 1, 0, P_COL); };
    int want[TIERS][6] = { { 0, 0, 1, 1, 0, 0 }, { 0, 1, 1, 1, 1, 1 }, { 0, 0, 1, 1, 1, 1 }, { 0, 0, 1, 1, 1, 0 } }; bool ok = true;   // what may go on a club
    for (int g : { KLON, FREE, YUK, CANF }) for (int t = 0; t < TIERS; t++) for (int u = 0; u < (t ? 6 : 4); u++) ok = ok && on(g, t, card(C, 8), card(u, 7)) == (want[t][u] != 0); check(ok, "colors: what goes on a club in every tier");
    ok = !on(KLON, EXTREME, card(H_, 8), card(ST, 7)) && !on(KLON, EXTREME, card(D, 8), card(ST, 7)) && on(KLON, EXTREME, card(M, 8), card(ST, 7)) && on(KLON, NORMAL, card(H_, 8), card(ST, 7)) && !on(KLON, NORMAL, card(M, 8), card(ST, 7)) && on(KLON, EASY, card(M, 8), card(ST, 7)); check(ok, "colors: what goes with a star");
    check(on(CANF, 0, card(H_, 0), card(C, 12)) && !on(KLON, 0, card(H_, 0), card(C, 12)), "canfield puts a king on an ace, klondike does not");
    check(on(SCOR, 0, card(H_, 8), card(H_, 7)) && !on(SCOR, 0, card(H_, 8), card(D, 7)) && on(FORTY, 0, card(H_, 8), card(H_, 7)) && !on(FORTY, 0, card(H_, 8), card(C, 7)), "scorpion and forty thieves build in suit");
    check(on(CRES, 0, card(H_, 8), card(H_, 7)) && on(CRES, 0, card(H_, 7), card(H_, 8)) && on(CRES, 0, card(H_, 0), card(H_, 12)) && !on(CRES, 0, card(H_, 7), card(C, 8)), "crescent builds both ways in suit");
    auto play = [](int game, u16 open, u16 c) { State s; s.mode = modeOf(game, 0); s.p[P_WASTE] = { open }; s.p[P_COL] = { c }; return canDrop(s, P_COL, 0, P_WASTE); };
    check(play(GOLF, card(C, 4), card(C, 5)) && play(GOLF, card(C, 4), card(H_, 3)) && !play(GOLF, card(C, 0), card(H_, 12)) && play(TRI, card(C, 0), card(H_, 12)) && !play(TRI, card(C, 4), card(H_, 4)), "golf and tripeaks play up and down, only tripeaks goes round");
    for (int g : { YUK, SCOR }) { State s; s.mode = modeOf(g, 0); s.p[P_COL] = { card(H_, 8) }; s.p[P_COL + 1] = { card(S, 2), card(g == YUK ? S : H_, 7), card(C, 1), card(D, 12) }; bool a = canDrop(s, P_COL + 1, 1, P_COL), e = !canDrop(s, P_COL + 1, 1, P_COL + 3) && canDrop(s, P_COL + 1, 3, P_COL + 3); check(a && e, "%s moves a loose pile, and only kings to empty columns", MODES[s.mode].name); }
    {   // a finished run that is laid bare leaves as well
        State s; s.mode = modeOf(SCOR, 0); for (int r = 12; r >= 0; r--) s.p[P_COL].push_back(card(S, r)); s.p[P_COL].push_back(card(H_, 3)); s.p[P_COL + 1] = { card(H_, 4) }; bool r = doMove(s, P_COL, 13, P_COL + 1); check(r && s.p[P_COL].empty() && s.p[P_FOUND].size() == 13, "scorpion takes a run that is laid bare");
    }
    {   // canfield: the reserve fills the hole, foundations go round the corner
        State s = newDeal(modeOf(CANF, 0), 4, 1, 3); int res = (int)s.p[P_RES].size(); bool shape = res == 13 && isUp(s.p[P_RES][12]) && !isUp(s.p[P_RES][0]) && s.p[P_STOCK].size() == 34 && homeCount(s) == 1; s.p[P_COL + 1].insert(s.p[P_COL + 1].end(), s.p[P_COL].begin(), s.p[P_COL].end()); s.p[P_COL].clear(); s.p[P_COL].push_back(s.p[P_COL + 1].back()); s.p[P_COL + 1].pop_back();
        doMove(s, P_COL, 0, P_COL + 1); check(shape && s.p[P_COL].size() == 1 && s.p[P_RES].size() == 12 && isUp(s.p[P_RES].back()), "canfield deals 13 in reserve and refills an empty column"); s.base = 11; for (auto& p : s.p) p.clear(); s.p[P_FOUND + H_] = { card(H_, 11), card(H_, 12) }; check(homeOf(s, card(H_, 0)) == P_FOUND + H_ && homeOf(s, card(H_, 1)) < 0, "canfield foundations go from king to ace");
    }
    {   State s = newDeal(modeOf(CRES, 1), 6, 1, 3); check(homeCount(s) == 12 && s.p[P_COL].size() == 6 && homeOf(s, card(H_, 1)) == P_FOUND + H_ && homeOf(s, card(H_, 11)) == P_FOUND + 6 + H_, "crescent foundations go up and down"); u16 b = s.p[P_COL + 3][0]; for (int k = 0; k < 3; k++) { tapStock(s); if (k == 0) check(s.p[P_COL + 3].back() == b, "crescent turns the bottom card to the top"); } check(tapStock(s) == ST_NONE, "three times only"); }
    {   State s = newDeal(modeOf(TRI, 0), 4, 1, 3), e = newDeal(modeOf(TRI, 2), 6, 1, 3); int u = 0, w = 0; for (int k = 0; k < 28; k++) u += isUp(s.p[P_COL + k][0]); for (int k = 0; k < 37; k++) w += isUp(e.p[P_COL + k][0]); check(u == 10 && w == 13, "tripeaks: 10 and 13 open cards"); s.p[P_COL + 18].clear(); flipTop(s, P_COL + 18); bool one = !isUp(s.p[P_COL + 9][0]); s.p[P_COL + 19].clear(); flipTop(s, P_COL + 19); check(one && isUp(s.p[P_COL + 9][0]), "a peak card opens once both cards on it are gone"); }
}

static void testShots(const std::string& out) {
    check(g_pf.ok, "Determination font"); testRules();
    // real dragging and double clicking on a known klondike table
    State s; s.mode = 0; s.suits = 4; int id = 0; auto C = [&](int suit, int r) { return (u16)((suit * 13 + r) | UP); }; std::vector<char> used(52, 0); auto P = [&](int p, u16 c) { s.p[p].push_back(c); used[cid(c)] = 1; };
    P(P_COL, C(1, 12)); P(P_COL + 1, C(2, 11)); P(P_COL + 1, C(0, 10)); P(P_COL + 2, C(3, 0)); P(P_COL + 3, C(0, 12)); P(P_COL + 6, C(3, 5)); for (id = 0; id < 52; id++) if (!used[id]) s.p[P_STOCK].push_back((u16)id);
    load(s); run(.1); int a = colX(s, 1) + 10, b = colX(s, 0) + 14;
    dragTo(a, COLY + 6, b, COLY + 24, false); savePNG(out + "drag.png"); I.l = false; I.lr = true; frame(1 / 60.); check(G.s.p[P_COL].size() == 3 && G.s.p[P_COL + 1].empty(), "drag a run of two onto a king"); run(.6);
    int c2 = colX(s, 2) + 20; press(c2, COLY + 30); press(c2, COLY + 30); check(G.s.p[P_FOUND + 3].size() == 1, "double click sends the ace home"); run(.5);
    dragTo(colX(s, 6) + 10, COLY + 10, colX(s, 4) + 10, COLY + 10); check(G.s.p[P_COL + 6].size() == 1, "a six is refused by an empty column"); run(.5);
    dragTo(colX(s, 3) + 10, COLY + 10, colX(s, 5) + 10, COLY + 10); check(G.s.p[P_COL + 5].size() == 1, "a king may move to an empty column"); run(.5);
    press(colX(s, 0) + 10, TOPY + 20); check(G.s.p[P_WASTE].size() == 1, "clicking the stock turns a card"); I.keys.push_back('U'); frame(1 / 60.); check(G.s.p[P_WASTE].empty(), "U undoes it"); check(isSane(G.s), "sane");
    // the mouse in the other games: whatever move the rules offer must also work by hand
    for (int g = 0; g < GAMES; g++) for (int t : { 0, 3 }) {
        int m = modeOf(g, t), tried = 0, bad = 0; for (int d = 0; d < 6; d++) { State q = newDeal(m, 1, 1, 60 + d); for (int k = 0; k < 4 + d * 3; k++) { std::vector<Mv> v; listMoves(q, v); if (!v.empty() && v[0].score > 0 && !isWon(q)) doMove(q, v[0].from, v[0].i, v[0].to); else tapStock(q); } std::vector<Mv> v; listMoves(q, v);
            for (size_t k = 0; k < v.size() && k < 8; k++) { Mv c = v[k]; load(q); frame(1 / 60.); State w = q; doMove(w, c.from, c.i, c.to); float x, y, x2, y2; cardPos(q, c.from, c.i, x, y); int n = (int)q.p[c.to].size(); if (n) cardPos(q, c.to, n - 1, x2, y2); else { int px, py; pilePos(q, c.to, px, py); x2 = (float)px; y2 = (float)py; }
                bool click = ontoWaste(g) && k % 2; if (click) press((int)x + 5, (int)y + (g == TRI ? 5 : 6)); else dragTo((int)x + 5, (int)y + 3, (int)x2 + 5, (int)y2 + 3); tried++; bool good = G.win || samePiles(G.s, w); if (!good && isFound(c.to)) good = homeCount(G.s) == homeCount(w); bad += !good; G.win = 0; } }
        check(tried > 0 && !bad, "%s: %d moves by mouse, %d went wrong", fullName(m), tried, bad);
    }
    // long columns still fit
    State q = newDeal(modeOf(SPID, 2), 6, 1, 5); while (!q.p[P_STOCK].empty()) tapStock(q); for (int c = 1; c < 3; c++) { auto& f = q.p[P_COL + c]; q.p[P_COL].insert(q.p[P_COL].end(), f.begin(), f.end()); f.clear(); } g_theme = 1; load(q); I.mx = -1; run(.05); savePNG(out + "long.png"); check(g_cv[cid(q.p[P_COL].back())].ty + CH <= H, "%d cards fit in one column", (int)q.p[P_COL].size());
    q = newDeal(modeOf(CRES, 3), 6, 1, 5); for (int c = 1; c < 4; c++) for (int r : { 0, 12 }) { auto& f = q.p[P_COL + r + c]; auto& d = q.p[P_COL + r]; d.insert(d.end(), f.begin(), f.end()); f.clear(); } load(q); run(.05); savePNG(out + "long_crescent.png"); check(g_cv[cid(q.p[P_COL].back())].ty + CH <= CRESY[1] && g_cv[cid(q.p[P_COL + 12].back())].ty + CH <= H, "24 cards fit in a crescent pile");
    // finish button, cascade and win panel
    for (int m : { modeOf(KLON, 2), modeOf(SPID, 0), modeOf(SPID, 3), modeOf(CANF, 1), modeOf(FORTY, 3), modeOf(YUK, 3), modeOf(GOLF, 0), modeOf(TRI, 1) }) {
        g_theme = m % 3; State w = newDeal(m, 4, 1, 9); for (auto& v : w.p) v.clear(); int n = w.total() / 13, k = w.kind(); w.base = 0;
        if (k == SPID) { for (int f = 0; f < n; f++) for (int r = 12; r >= 0; r--) if (f < n - 1 || r > 0) w.p[f < n - 1 ? P_FOUND + f : P_COL].push_back((u16)((f * 13 + r) | UP)); w.p[P_COL + 1].push_back((u16)(((n - 1) * 13) | UP)); }
        else if (ontoWaste(k)) { w.p[P_COL].push_back((u16)(5 | UP)); for (int c = 6; c < w.total(); c++) w.p[P_STOCK].push_back((u16)c); for (int c = 0; c < 5; c++) w.p[P_WASTE].push_back((u16)(c | UP)); }
        else for (int f = 0; f < n; f++) { for (int r = 0; r < 9; r++) w.p[P_FOUND + f].push_back((u16)((f * 13 + r) | UP)); for (int r = 12; r >= 9; r--) w.p[P_COL + f % w.cols()].push_back((u16)((f * 13 + r) | UP)); }
        load(w); G.time = 754; run(.1); check(isSane(w), "test table is sane"); Stat was = g_stat[variant(m, 4, 1)]; bool fin = hasHomes(k);
        if (k == SPID) playMove(P_COL + 1, 0, P_COL); else if (!fin) { int x, y; pilePos(w, P_COL, x, y); press(x + 10, y + 10); } else { check(G.canFin, "finish is offered"); press(388, 8); }
        run(fin ? .5 : .3); double t = 0; while (G.win < 2 && t < 20) { run(.1); t += .1; } check(G.win == 2 && g_stat[variant(m, 4, 1)].won == was.won + 1, "%s is won", fullName(m)); run(3); savePNG(out + "cascade_" + fullName(m) + ".png");
        t = 0; while (G.win < 3 && t < 60) { run(.5); t += .5; } check(G.win == 3, "cascade ends after %.0f s", t + 3); run(.05); savePNG(out + "won_" + fullName(m) + ".png"); check(!g_save[m].has, "a won game is not kept"); press(320 - 120 + 50, 118 + 100); check(G.play && !G.win && G.s.moves == 0, "new deal from the win panel"); run(2);
    }
    int near_ = 256; for (int part = R_INK; part <= R_EDGE; part++) for (int p = 0; p < 64; p++) { int o = rainOffset((u16)(part << 14 | p << 8), 0); near_ = tmin(near_, tmin(o, 256 - o)); } check(near_ >= 75, "print and border stay at least %d degrees of hue from their card", near_ * 360 / 256);
}
static void testDev(const std::string& out, int half) {
    for (int g = half * 5; g < half * 5 + 5; g++) {
        int m = modeOf(g, g % 4); g_theme = m % 3; g_seed = 50 + m; fresh(m); run(4); if (canTap(G.s)) playStock(); run(1); State before = G.s; Stat st = g_stat[variant(m, G.s.suits, G.s.draw)]; press(386, 8); check(G.win == 1 && isSane(G.s) && isWon(G.s), "dev win button in %s", fullName(m));
        run(.8); savePNG(out + "dev_" + fullName(m) + ".png"); double t = 0; while (G.win < 2 && t < 10) { run(.1); t += .1; } check(G.win == 2, "cards are home after %.1f s", t + .8);
        int hid = 0; for (int k = 0; k < 180 && G.win == 2; k++) { static u16 was[W * H]; memcpy(was, g_rain, sizeof was); frame(1 / 60.); if (G.win != 2) break; int flow = rainFlow(), fast = rainFast(); for (int i = 0; i < W * H; i++) { hid += was[i] && !g_rain[i]; bool head = false; if (!g_rain[i]) continue; for (auto& f : G.fly) { int hx = i % W - (int)floorf(f.x), hy = i / W - (int)floorf(f.y); head = head || (hx >= 0 && hy >= 0 && hx < CW && hy < CH); } if (!head) hid += FB[i] != rainColor(g_rain[i], flow, fast); } } check(hid == 0, "nothing covers the win cards (%d pixels)", hid); savePNG(out + "over_" + fullName(m) + ".png"); press(300, 200); run(.05);
        Stat now = g_stat[variant(m, before.suits, before.draw)]; check(now.won == st.won && now.played == st.played && now.best == st.best, "records untouched"); press(320 - 120 + 150, 118 + 100); check(!G.play && resumable(m), "back to the picker"); enter(m); check(samePiles(G.s, before), "the real table is still there");
    }
}

// random legal play through every rule, checking the table after each step
static void testFuzz() {
    for (int m = 0; m < NMODES; m++) for (int su : { 1, 2, 4 }) {
        if (su != 4 && m != modeOf(SPID, 0)) continue; bool ok = true; int steps = 0;
        for (int g = 0; g < 40 && ok; g++) { State s = newDeal(m, su, g % 2 ? 3 : 1, 100 + g); ok = isSane(s); std::vector<Mv> v; for (int k = 0; k < 400 && ok; k++) { listMoves(s, v); if (!v.empty() && rnd(100) < 85) { const Mv& c = v[rnd(3) ? rnd((int)v.size()) : 0]; doMove(s, c.from, c.i, c.to); } else tapStock(s); ok = isSane(s); steps++; if (isWon(s)) break; if (k % 20 == 0) { canFinish(s); isStuck(s); } } }
        check(ok, "%s %d suits: %d random steps", fullName(m), MODES[m].ex ? 6 : su, steps);
    }
}
// greedy best-first search. It gives up early, so what it solves is a floor and not the real odds
static int solve(const State& start, int limit) {
    int kind = start.kind(); auto rate = [kind](const State& s) {
        if (ontoWaste(kind)) { int h = 0; for (int c = 0; c < s.cols(); c++) h += (int)s.p[P_COL + c].size() * 5; return h - (int)s.p[P_STOCK].size() * 3; }
        int h = (s.total() - homeCount(s)) * 4; if (kind == FREE) for (int c = 0; c < 4; c++) h += s.p[P_CELL + c].empty() ? 0 : 3; if (kind == CANF) h += (int)s.p[P_RES].size() * 6; if (kind == CRES) h -= s.shifts * 4;
        for (int c = 0; c < s.cols(); c++) { const Pile& v = s.p[P_COL + c]; if (v.empty()) h -= 4; for (size_t i = 0; i < v.size(); i++) { bool bury = false; if (kind != CRES) for (size_t j = 0; j < i; j++) bury |= rankOf(v[j]) < rankOf(v[i]); h += bury * 3 + !isUp(v[i]) * 6; if (i && !linked(s, v[i - 1], v[i])) h += runsLeave(kind) ? 4 : 1; } } return h; };
    auto key = [](const State& s) { std::vector<std::string> k; for (int p = 0; p < P_COL + s.cols(); p++) if (!isFound(p)) { std::string t(1, isCell(p) ? 'a' : isCol(p) && s.kind() != TRI ? 'b' : (char)(p + 'c')); for (u16 c : s.p[p]) t += (char)(cid(c) + 1); k.push_back(t); } std::sort(k.begin(), k.end()); unsigned long long h = 1469598103934665603ull + s.shifts; for (auto& t : k) { for (char c : t) h = (h ^ (u8)c) * 1099511628211ull; h = (h ^ 255) * 1099511628211ull; } return h; };
    typedef std::pair<int, int> II; std::vector<State> pool; auto cmp = [](const II& a, const II& b) { return a.first != b.first ? a.first > b.first : a.second < b.second; }; std::priority_queue<II, std::vector<II>, decltype(cmp)> q(cmp); std::unordered_set<unsigned long long> seen;
    pool.push_back(start); q.push({ rate(start), 0 }); seen.insert(key(start)); std::vector<Mv> v;
    while (!q.empty() && (int)pool.size() < limit) {
        State s = pool[q.top().second]; q.pop(); listMoves(s, v); v.push_back({ -1, 0, 0, 0 });
        for (auto& m : v) { State t = s; if (m.from < 0) { int r = tapStock(t); if (r == ST_NONE || r == ST_BLOCKED) continue; } else { if ((isFound(m.from) && kind != CRES) || (isCell(m.from) && isCell(m.to))) continue; doMove(t, m.from, m.i, m.to); } if (isWon(t)) return (int)pool.size(); if (seen.insert(key(t)).second) { q.push({ rate(t), (int)pool.size() }); pool.push_back(std::move(t)); } }
    }
    return 0;
}
// for the games that search does badly at: many quick random games that lean towards the better looking moves
static bool luck(const State& start, DWORD ms) {
    DWORD t = GetTickCount(); std::vector<Mv> v; int k = start.kind();
    while (GetTickCount() - t < ms) {
        State s = start; for (int step = 0; step < 900; step++) {
            listMoves(s, v); int sum = 0; for (auto& m : v) { if (m.score == 100 && !ontoWaste(k)) { v[0] = m; sum = -1; break; } if (k == GOLF || k == TRI) m.score = (m.score - 45) * (m.score - 45); sum += m.score * m.score; }
            if (sum < 0) { doMove(s, v[0].from, v[0].i, v[0].to); if (isWon(s)) return true; continue; }
            bool tap = canTap(s) && (!sum || rnd(k == CRES ? 60 : 25) == 0); if (tap) { int r = tapStock(s); if (r != ST_NONE && r != ST_BLOCKED) continue; }
            if (!sum) break; int r = rnd(sum); for (auto& m : v) { r -= m.score * m.score; if (r < 0) { doMove(s, m.from, m.i, m.to); break; } } if (isWon(s)) return true;
        }
    }
    return false;
}
static void testSolve(int part) {
    int turn = 0; for (int m = 0; m < NMODES; m++) {
        const Mode& M = MODES[m]; if (!byColor(M.kind) && M.tier > EASY) continue; if (turn++ % 4 != part) continue;   // the other games play the same in all three six-suit tiers
        int ok = 0, n = 0; DWORD t = GetTickCount(); for (; n < 40 && GetTickCount() - t < 5500; n++) { State s = newDeal(m, M.kind == SPID ? 1 : 4, 1, 300 + n); bool lucky = M.kind == SPID || M.kind == FORTY || M.kind == CRES || M.kind == GOLF; ok += lucky ? luck(s, 450) : solve(s, 12000) > 0; } LOG("%s solver: %s, %d of %d deals", ok ? "ok  " : "note", fullName(m), ok, n);
    }
}
#include "freecell_solver.h"
static void runTests(const std::string& part, const std::string& out) {
    if (part.substr(0, 4) == "free") testFreecell(part[4] - '0', part[5] - '0');
    if (part == "shots") testShots(out); if (part == "modes") testModes(out); if (part == "fuzz") testFuzz();
    if (part == "dev0") testDev(out, 0); if (part == "dev1") testDev(out, 1);
    if (part.substr(0, 5) == "solve") testSolve(part[5] - '0');
}

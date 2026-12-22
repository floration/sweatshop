#pragma once
// Developer self test (build.bat runs it when obj\autotest exists): pictures, random play, a playing bot and a FreeCell solver.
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
static const char* fullName(int m) { static char b[6][32]; snprintf(b[m], 32, "%s%s", MODES[m].name, MODES[m].ex ? "X" : ""); return b[m]; }

static void testShots(const std::string& out) {
    check(g_pf.ok, "Determination font"); run(.2); savePNG(out + "menu.png");
    for (int m = 0; m < 6; m++) {
        g_theme = m % 3; g_spSuits = m == 2 ? 4 : 1; g_draw = m == 3 ? 3 : 1; g_seed = 777 + m; press(13 + m % 3 * 208 + 20, 58 + m / 3 * 132 + 10); check(G.play && G.s.mode == m, "tile %d opens %s", m, fullName(m));
        check(G.s.cols() == MODES[m].cols && isSane(G.s), "%s deals %d cards in %d columns, %d in stock", fullName(m), G.s.total(), G.s.cols(), (int)G.s.p[P_STOCK].size());
        run(.7); if (m == 5) savePNG(out + "dealing.png"); run(3);
        std::vector<Mv> v; for (int k = 0; k < 14; k++) { listMoves(G.s, v); if (!v.empty() && v[0].score > 0) playMove(v[0].from, v[0].i, v[0].to); else if (G.s.kind() != FREE) playStock(); run(.05); }
        run(1.5); savePNG(out + fullName(m) + ".png"); check(isSane(G.s), "%s still sane", fullName(m));
        for (auto& l : rulesText(G.s)) if (textW(l.c_str()) > 392) check(false, "rules line too wide (%d): %s", textW(l.c_str()), l.c_str());
        nextHint(); run(.1); savePNG(out + fullName(m) + "_hint.png"); press(436, 8); check(G.rules, "rules open"); run(.05); savePNG(out + fullName(m) + "_rules.png"); press(300, 200); check(!G.rules, "rules close"); I.mx = I.my = -1;
        int um = G.s.moves; if (!G.undo.empty()) { doUndo(); check(G.s.moves < um && isSane(G.s), "undo"); } press(20, 8); check(!G.play && g_save[m].has, "menu keeps the game");
    }
    g_theme = 0; g_stat[0].played = 12; g_stat[0].won = 5; I.mx = 300; I.my = 240; run(.5); savePNG(out + "menu_hover.png"); I.mx = 170; I.my = 338; run(.1); savePNG(out + "menu_back.png");
    // real dragging and double clicking on a known klondike table
    State s; s.mode = 0; s.suits = 4; int id = 0; auto C = [&](int suit, int r) { return (u16)((suit * 13 + r) | UP); }; std::vector<char> used(52, 0); auto P = [&](int p, u16 c) { s.p[p].push_back(c); used[cid(c)] = 1; };
    P(P_COL, C(1, 12)); P(P_COL + 1, C(2, 11)); P(P_COL + 1, C(0, 10)); P(P_COL + 2, C(3, 0)); P(P_COL + 3, C(0, 12)); P(P_COL + 6, C(3, 5)); for (id = 0; id < 52; id++) if (!used[id]) s.p[P_STOCK].push_back((u16)id);
    G.s = s; G.play = true; G.time = 0; resetTable(); snapAll(); run(.1); int a = colX(s, 1) + 10, b = colX(s, 0) + 14;
    dragTo(a, COLY + 6, b, COLY + 24, false); savePNG(out + "drag.png"); I.l = false; I.lr = true; frame(1 / 60.); check(G.s.p[P_COL].size() == 3 && G.s.p[P_COL + 1].empty(), "drag a run of two onto a king"); run(.6);
    int c2 = colX(s, 2) + 20; press(c2, COLY + 30); press(c2, COLY + 30); check(G.s.p[P_FOUND + 3].size() == 1, "double click sends the ace home"); run(.5);
    dragTo(colX(s, 6) + 10, COLY + 10, colX(s, 4) + 10, COLY + 10); check(G.s.p[P_COL + 6].size() == 1, "a six is refused by an empty column"); run(.5);
    dragTo(colX(s, 3) + 10, COLY + 10, colX(s, 5) + 10, COLY + 10); check(G.s.p[P_COL + 5].size() == 1, "a king may move to an empty column"); run(.5);
    press(colX(s, 0) + 10, TOPY + 20); check(G.s.p[P_WASTE].size() == 1, "clicking the stock turns a card"); I.keys.push_back('U'); frame(1 / 60.); check(G.s.p[P_WASTE].empty(), "U undoes it"); check(isSane(G.s), "sane");
    // long columns still fit
    State q = newDeal(5, 6, 1, 5); while (!q.p[P_STOCK].empty()) tapStock(q); for (int c = 1; c < 3; c++) { auto& f = q.p[P_COL + c]; q.p[P_COL].insert(q.p[P_COL].end(), f.begin(), f.end()); f.clear(); } G.s = q; resetTable(); snapAll(); g_theme = 1; I.mx = -1; run(.05); savePNG(out + "long.png");
    check(g_cv[cid(q.p[P_COL].back())].ty + CH <= H, "%d cards fit in one column", (int)q.p[P_COL].size());
    // finish button, cascade and win panel for each game
    for (int m : { 3, 2, 5 }) {
        g_theme = m % 3; State w = newDeal(m, 4, 1, 9); for (auto& v : w.p) v.clear(); int n = w.total() / 13;
        if (w.kind() == SPID) { for (int f = 0; f < n; f++) for (int r = 12; r >= 0; r--) if (f < n - 1 || r > 0) w.p[f < n - 1 ? P_FOUND + f : P_COL].push_back((u16)((f * 13 + r) | UP)); w.p[P_COL + 1].push_back((u16)(((n - 1) * 13) | UP)); }
        else for (int f = 0; f < n; f++) { for (int r = 0; r < 9; r++) w.p[P_FOUND + f].push_back((u16)((f * 13 + r) | UP)); for (int r = 12; r >= 9; r--) w.p[P_COL + f].push_back((u16)((f * 13 + r) | UP)); }
        G.s = w; G.play = true; resetTable(); G.time = 754; snapAll(); run(.1); check(isSane(w), "test table is sane"); int won = g_stat[variant(m, 4, 1)].won;
        if (w.kind() == SPID) playMove(P_COL + 1, 0, P_COL); else { check(G.canFin, "finish is offered"); press(388, 8); }
        run(w.kind() == SPID ? .3 : .5); savePNG(out + "finish_" + fullName(m) + ".png"); double t = 0; while (G.win < 2 && t < 20) { run(.1); t += .1; } check(G.win == 2 && g_stat[variant(m, 4, 1)].won == won + 1, "%s is won", fullName(m)); run(3); savePNG(out + "cascade_" + fullName(m) + ".png");
        t = 0; while (G.win < 3 && t < 60) { run(.5); t += .5; } check(G.win == 3, "cascade ends after %.0f s", t + 3); run(.05); savePNG(out + "won_" + fullName(m) + ".png"); check(!g_save[m].has, "a won game is not kept"); press(320 - 120 + 50, 118 + 100); check(G.play && !G.win && G.s.moves == 0, "new deal from the win panel"); run(2);
    }
    for (int m = 0; m < 6; m++) {   // the dev button
        g_theme = m % 3; g_seed = 50 + m; fresh(m); run(4); if (G.s.kind() != FREE) playStock(); run(1); State before = G.s; Stat st = g_stat[variant(m, G.s.suits, G.s.draw)]; press(386, 8); check(G.win == 1 && isSane(G.s) && isWon(G.s), "dev win button in %s", fullName(m));
        run(.8); savePNG(out + "dev_" + fullName(m) + ".png"); double t = 0; while (G.win < 2 && t < 10) { run(.1); t += .1; } check(G.win == 2, "cards are home after %.1f s", t + .8);
        int hid = 0; for (int k = 0; k < 180 && G.win == 2; k++) { static u16 was[W * H]; memcpy(was, g_rain, sizeof was); frame(1 / 60.); if (G.win != 2) break; int flow = rainFlow(), fast = rainFast(); for (int i = 0; i < W * H; i++) { hid += was[i] && !g_rain[i]; bool head = false; if (!g_rain[i]) continue; for (auto& f : G.fly) { int hx = i % W - (int)floorf(f.x), hy = i / W - (int)floorf(f.y); head = head || (hx >= 0 && hy >= 0 && hx < CW && hy < CH); } if (!head) hid += FB[i] != rainColor(g_rain[i], flow, fast); } } check(hid == 0, "nothing covers the win cards (%d pixels)", hid); savePNG(out + "over_" + fullName(m) + ".png"); press(300, 200); run(.05); if (m == 4) savePNG(out + "dev_panel.png");
        Stat now = g_stat[variant(m, before.suits, before.draw)]; check(now.won == st.won && now.played == st.played && now.best == st.best, "records untouched"); press(320 - 120 + 150, 118 + 100); check(!G.play && resumable(m), "back to the picker"); enter(m); bool same = true; for (int p = 0; p < P_N; p++) same = same && G.s.p[p] == before.p[p]; check(same, "the real table is still there");
    }
    int near_ = 256; for (int part = R_INK; part <= R_EDGE; part++) for (int p = 0; p < 64; p++) { int o = rainOffset((u16)(part << 14 | p << 8), 0); near_ = tmin(near_, tmin(o, 256 - o)); } check(near_ >= 75, "print and border stay at least %d degrees of hue from their card", near_ * 360 / 256);
    // save file round trip
    g_savePath = out + "roundtrip.sav"; g_draw = 3; for (int m = 0; m < 6; m++) { fresh(m); for (int k = 0; k < 6; k++) if (G.s.kind() != FREE) tapStock(G.s); G.counted = true; store(); } G.play = false; Save keep[6]; for (int m = 0; m < 6; m++) { keep[m] = g_save[m]; g_save[m] = Save(); } g_draw = 1; loadAll();
    bool same = g_draw == 3; for (int m = 0; m < 6; m++) { same = same && g_save[m].has && g_save[m].s.moves == keep[m].s.moves; for (int p = 0; p < P_N; p++) same = same && g_save[m].s.p[p] == keep[m].s.p[p]; } check(same, "save file round trip"); DeleteFileA(g_savePath.c_str()); g_savePath.clear();
}

// random legal play through every rule, checking the table after each step
static void testFuzz() {
    for (int m = 0; m < 6; m++) for (int su : { 1, 2, 4 }) {
        if (su != 4 && (m != 2)) continue; bool ok = true; int steps = 0;
        for (int g = 0; g < 60 && ok; g++) { State s = newDeal(m, su, g % 2 ? 3 : 1, 100 + g); std::vector<Mv> v; for (int k = 0; k < 400 && ok; k++) { listMoves(s, v); if (!v.empty() && rnd(100) < 85) { const Mv& c = v[rnd(3) ? rnd((int)v.size()) : 0]; doMove(s, c.from, c.i, c.to); } else tapStock(s); ok = isSane(s); steps++; if (isWon(s)) break; } }
        check(ok, "%s %d suits: %d random steps", fullName(m), MODES[m].ex ? 6 : su, steps);
    }
}
// plays by the hint order; only a rough guide, a person does much better
static void testBot(int mode, int suits, int draw, int games) {
    int won = 0, home = 0; for (int g = 0; g < games; g++) { State s = newDeal(mode, suits, draw, 5000 + g); std::vector<Mv> v; int idle = 0; for (int k = 0; k < 2500 && !isWon(s); k++) { listMoves(s, v); if (!v.empty() && v[0].score >= (s.kind() == KLON ? 40 : 20)) { doMove(s, v[0].from, v[0].i, v[0].to); idle = 0; } else { if (tapStock(s) != ST_OK && s.kind() == SPID) { if (v.empty() || v[0].score <= 0) break; doMove(s, v[0].from, v[0].i, v[0].to); } if (++idle > 90) break; } } won += isWon(s); home += homeCount(s); }
    check(true, "bot %s suits %d draw %d: won %d of %d, %d%% of cards home", fullName(mode), suits, draw, won, games, home * 100 / (games * newDeal(mode, suits, draw, 1).total()));
}
// greedy best-first search over FreeCell positions
static int solve(const State& start, int limit) {
    struct Node { State s; int h; }; auto H_ = [](const State& s) {
        int h = (s.total() - homeCount(s)) * 4; for (int c = 0; c < 4; c++) h += s.p[P_CELL + c].empty() ? 0 : 3;
        for (int c = 0; c < s.cols(); c++) { const Pile& v = s.p[P_COL + c]; if (v.empty()) h -= 4; for (size_t i = 0; i < v.size(); i++) { bool bury = false; for (size_t j = 0; j < i; j++) bury |= rankOf(v[j]) < rankOf(v[i]); h += bury * 3; if (i && !linked(s, v[i - 1], v[i])) h += 1; } } return h; };
    auto key = [](const State& s) { std::vector<std::string> k; for (int p = P_CELL; p < P_COL + s.cols(); p++) if (!isFound(p)) { std::string t(1, isCell(p) ? 'a' : 'b'); for (u16 c : s.p[p]) t += (char)(cid(c) + 1); k.push_back(t); } std::sort(k.begin(), k.end()); unsigned long long h = 1469598103934665603ull; for (auto& t : k) { for (char c : t) h = (h ^ (u8)c) * 1099511628211ull; h = (h ^ 255) * 1099511628211ull; } return h; };
    std::vector<Node> pool; auto cmp = [](const std::pair<int, int>& a, const std::pair<int, int>& b) { return a.first != b.first ? a.first > b.first : a.second < b.second; }; std::priority_queue<std::pair<int, int>, std::vector<std::pair<int, int>>, decltype(cmp)> q(cmp); std::unordered_set<unsigned long long> seen;
    pool.push_back({ start, 0 }); q.push({ H_(start), 0 }); seen.insert(key(start)); std::vector<Mv> v;
    while (!q.empty() && (int)pool.size() < limit) { State s = pool[q.top().second].s; q.pop(); if (isWon(s)) return (int)pool.size(); listMoves(s, v); for (auto& m : v) { if (isFound(m.from) || (isCell(m.from) && isCell(m.to))) continue; State t = s; doMove(t, m.from, m.i, m.to); if (isWon(t)) return (int)pool.size(); if (seen.insert(key(t)).second) { q.push({ H_(t), (int)pool.size() }); pool.push_back({ t, 0 }); } } }
    return 0;
}
static void testSolve(int mode) {
    int ok = 0, n = 0; DWORD t = GetTickCount(); for (; n < 20 && GetTickCount() - t < 40000; n++) ok += solve(newDeal(mode, 4, 1, 300 + n), 60000) > 0; check(ok > 0, "solver: %s, %d of %d deals solved within 60000 positions, %.1f s", fullName(mode), ok, n, (GetTickCount() - t) / 1000.);
}
static void runTests(const std::string& part, const std::string& out) {
    if (part == "shots") testShots(out); if (part == "fuzz") testFuzz();
    if (part == "bot") { testBot(0, 4, 1, 200); testBot(0, 4, 3, 200); testBot(3, 6, 1, 200); testBot(3, 6, 3, 200); testBot(2, 1, 1, 60); testBot(2, 2, 1, 60); testBot(2, 4, 1, 60); testBot(5, 6, 1, 40); }
    if (part == "solve1") testSolve(1); if (part == "solve4") testSolve(4);
}

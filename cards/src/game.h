#pragma once
// The picker, the table and everything on it. frame(dt) reads the input and draws one picture.
struct Input { int mx = -1, my = -1; bool l = false, lp = false, lr = false, rp = false; std::vector<int> keys; bool ctrl = false; };
static Input I;
static bool g_wantFull = false, g_quit = false;

struct Save { bool has = false, counted = false; State s; double time = 0; };
struct Stat { int played = 0, won = 0, bestMoves = 0; double best = 0; };
static Save g_save[6]; static Stat g_stat[10];
static int g_back = 5, g_draw = 1, g_spSuits = 1; static std::string g_savePath;

static int variant(int mode, int suits, int draw) {
    const Mode& m = MODES[mode]; int b = m.ex ? 6 : 0;
    if (m.kind == KLON) return b + (draw == 3); if (m.kind == FREE) return b + 2;
    return m.ex ? 9 : suits == 1 ? 3 : suits == 2 ? 4 : 5;
}

// ---- saving: settings, records and one game in progress per mode, as plain text ----
static void saveAll() {
    if (g_savePath.empty()) return; std::string tmp = g_savePath + ".tmp"; FILE* f = fopen(tmp.c_str(), "w"); if (!f) return;
    fprintf(f, "cards1\nopt %d %d %d %d %d\n", g_theme, g_back, g_draw, g_spSuits, (int)g_sound);
    for (int i = 0; i < 10; i++) fprintf(f, "stat %d %d %d %d %.2f\n", i, g_stat[i].played, g_stat[i].won, g_stat[i].bestMoves, g_stat[i].best);
    for (int m = 0; m < 6; m++) if (g_save[m].has) {
        const Save& v = g_save[m]; fprintf(f, "game %d %d %d %d %u %.2f %d\n", m, v.s.suits, v.s.draw, v.s.moves, v.s.seed, v.time, (int)v.counted);
        for (int p = 0; p < P_N; p++) { fprintf(f, "%d", (int)v.s.p[p].size()); for (u16 c : v.s.p[p]) fprintf(f, " %d", c); fputc('\n', f); }
    }
    bool ok = !ferror(f); fclose(f); if (ok) MoveFileExA(tmp.c_str(), g_savePath.c_str(), MOVEFILE_REPLACE_EXISTING);
}
static void loadAll() {
    FILE* f = fopen(g_savePath.c_str(), "r"); if (!f) return; char w[32]; bool ok = fscanf(f, "%31s", w) == 1 && !strcmp(w, "cards1");
    while (ok && fscanf(f, "%31s", w) == 1) {
        if (!strcmp(w, "opt")) { int a, b, c, d, e; if (fscanf(f, "%d%d%d%d%d", &a, &b, &c, &d, &e) != 5) break; g_theme = tclamp(a, 0, 2); g_back = tclamp(b, 0, 11); g_draw = c == 3 ? 3 : 1; g_spSuits = d == 4 ? 4 : d == 2 ? 2 : 1; g_sound = e != 0; }
        else if (!strcmp(w, "stat")) { int i; Stat t; if (fscanf(f, "%d%d%d%d%lf", &i, &t.played, &t.won, &t.bestMoves, &t.best) != 5) break; if (i >= 0 && i < 10) g_stat[i] = t; }
        else if (!strcmp(w, "game")) {
            int m, cnt; Save v; if (fscanf(f, "%d%d%d%d%u%lf%d", &m, &v.s.suits, &v.s.draw, &v.s.moves, &v.s.seed, &v.time, &cnt) != 7 || m < 0 || m > 5) break;
            v.s.mode = m; v.counted = cnt != 0; v.has = true;
            for (int p = 0; p < P_N && ok; p++) { int n; if (fscanf(f, "%d", &n) != 1 || n < 0 || n > 156) { ok = false; break; } while (n--) { int c; if (fscanf(f, "%d", &c) != 1 || c < 0 || c > 511) { ok = false; break; } v.s.p[p].push_back((u16)c); } }
            int k = v.s.suits; bool sg = MODES[m].kind == SPID && !MODES[m].ex ? k == 1 || k == 2 || k == 4 : k == MODES[m].suits;
            if (ok && sg && isSane(v.s) && !isWon(v.s)) g_save[m] = v;
        } else break;
    }
    fclose(f);
}

// ---- the running game ----
struct CardView { float x = 0, y = 0, tx = 0, ty = 0, fv = 0, delay = 0; };
struct Bounce { float x, y, vx, vy; int cell, hue; float sx, sy; };   // sx, sy: where the last copy was left
struct Game {
    bool play = false, counted = false, rules = false, finishing = false, canFin = false, quietDeal = false; State s; std::vector<State> undo; double time = 0;
    bool drag = false, dragMoved = false; int dfrom = 0, di = 0, dox = 0, doy = 0, dpx = 0, dpy = 0;
    int lastCard = -1; double lastT = -9, now = 0, finT = 0;
    std::vector<Mv> hints; int hintIdx = 0; double hintT = 0; Mv hint = {}; bool hintsOk = false;
    std::string toast; double toastT = 0; double sureT = 0;
    bool dev = false; Pile devOrder;   // dev win: the cards in the order they lay on the table
    int win = 0; double winT = 0; bool best = false; std::vector<std::pair<int, int>> launch; size_t launched = 0; std::vector<Bounce> fly; double acc = 0;
};
static Game G; static CardView g_cv[156]; static u32 g_trail[W * H];
static const int TOPY = 24, COLY = 96;

static int colPitch(const State& s) { return tmin(62, (W - 8 - CW) / (s.cols() - 1)); }
static int colX(const State& s, int c) { int p = colPitch(s); return (W - (p * (s.cols() - 1) + CW)) / 2 + c * p; }
static void pilePos(const State& s, int p, int& x, int& y) {
    y = TOPY; int apart = s.kind() == FREE && s.cols() == 8 ? 12 : 0;
    if (p == P_STOCK) x = colX(s, 0); else if (p == P_WASTE) x = colX(s, 1); else if (isCell(p)) x = colX(s, p - P_CELL) - apart;
    else if (isFound(p)) x = s.kind() == SPID ? colX(s, s.cols() - 1) - (p - P_FOUND) * 22 : colX(s, s.cols() - s.suits + p - P_FOUND) + apart;
    else { x = colX(s, p - P_COL); y = COLY; }
}
static void colStep(const State& s, int p, float& dn, float& up) {
    int nd = 0, nu = 0; const Pile& v = s.p[p]; for (size_t i = 0; i + 1 < v.size(); i++) (isUp(v[i]) ? nu : nd)++;
    float room = (float)(H - 5 - CH - COLY); dn = 6; up = 15; if (nd * dn + nu * up <= room) return;
    dn = 3; if (nu) up = tmin(15.f, (room - nd * dn) / nu); if (nd && nu == 0) dn = tmin(6.f, room / nd);
}
static void cardPos(const State& s, int p, int i, float& x, float& y) {
    int px, py; pilePos(s, p, px, py); x = (float)px; y = (float)py; int n = (int)s.p[p].size();
    if (p == P_STOCK) { if (s.kind() == SPID) x += i / s.cols() * 5; else y -= i / 12; }
    else if (p == P_WASTE) x += tmax(0, i - tmax(0, n - 3)) * 14;
    else if (isCol(p)) { float dn, up; colStep(s, p, dn, up); for (int k = 0; k < i; k++) y += isUp(s.p[p][k]) ? up : dn; }
}
static void relayout() { for (int p = 0; p < P_N; p++) for (int i = 0; i < (int)G.s.p[p].size(); i++) { CardView& c = g_cv[cid(G.s.p[p][i])]; cardPos(G.s, p, i, c.tx, c.ty); } }
static void snapAll() { relayout(); for (int p = 0; p < P_N; p++) for (u16 q : G.s.p[p]) { CardView& c = g_cv[cid(q)]; c.x = c.tx; c.y = c.ty; c.fv = isUp(q) ? 1.f : 0.f; c.delay = 0; } }
static void toast(const char* t) { G.toast = t; G.toastT = 2.6; }

static void store() { Save& v = g_save[G.s.mode]; v.has = !isWon(G.s); v.s = G.s; v.time = G.time; v.counted = G.counted; saveAll(); }
static void resetTable() { G.dev = false; G.devOrder.clear(); G.undo.clear(); G.drag = G.rules = G.finishing = false; G.win = 0; G.fly.clear(); G.hintT = G.toastT = G.sureT = 0; G.hintsOk = false; G.lastCard = -1; G.canFin = canFinish(G.s); }
static void dealAnim() {
    relayout(); int px, py; pilePos(G.s, P_STOCK, px, py); if (G.s.kind() == FREE) { px = W / 2 - CW / 2; py = H + 12; }
    for (int p = 0; p < P_COL; p++) for (u16 q : G.s.p[p]) { CardView& c = g_cv[cid(q)]; c.x = c.tx; c.y = c.ty; c.fv = 0; c.delay = 0; }
    int n = 0; for (int i = 0; i < 16; i++) for (int c = 0; c < G.s.cols(); c++) { const Pile& v = G.s.p[P_COL + c]; if (i >= (int)v.size()) continue; CardView& q = g_cv[cid(v[i])]; q.x = (float)px; q.y = (float)py; q.fv = 0; q.delay = .25f + .016f * n++; }
    G.quietDeal = true; sfx(S_SHUFFLE);
}
static void fresh(int mode) {
    G.s = newDeal(mode, g_spSuits, g_draw, rnd() | 1); G.time = 0; G.counted = false; G.play = true; resetTable(); dealAnim(); store();
}
static bool resumable(int m) { return g_save[m].has && (MODES[m].kind != SPID || MODES[m].ex || g_save[m].s.suits == g_spSuits); }
static void enter(int m) {
    if (!resumable(m)) { fresh(m); return; }
    G.s = g_save[m].s; G.s.draw = g_draw; G.time = g_save[m].time; G.counted = g_save[m].counted; G.play = true; resetTable(); snapAll(); sfx(S_CARD);
}
static void leave() { if (!G.win) store(); G.play = false; G.win = 0; }

static void winGame() {
    G.win = 1; G.winT = 0; G.finishing = false; G.undo.clear(); Stat& t = g_stat[variant(G.s.mode, G.s.suits, G.s.draw)]; t.won++;
    G.best = t.best <= 0 || G.time < t.best; if (G.best) t.best = tmax(1., G.time); if (!t.bestMoves || G.s.moves < t.bestMoves) t.bestMoves = G.s.moves; g_save[G.s.mode].has = false; saveAll();
}
// dev button: every card flies home and the win plays. Records are left alone and the real table stays saved
static void devWin() {
    if (G.win) return; store(); G.drag = G.finishing = G.rules = false; G.undo.clear(); G.hintT = G.toastT = G.sureT = 0; G.devOrder.clear(); for (auto& v : G.s.p) { G.devOrder.insert(G.devOrder.end(), v.begin(), v.end()); v.clear(); }
    int n = G.s.total(), sets = n / 13; bool sp = G.s.kind() == SPID;
    for (int f = 0; f < sets; f++) for (int k = 0; k < 13; k++) G.s.p[P_FOUND + f].push_back((u16)((f * 13 + (sp ? 12 - k : k)) | UP));
    relayout(); for (int f = 0; f < sets; f++) for (int k = 0; k < 13; k++) { CardView& c = g_cv[cid(G.s.p[P_FOUND + f][k])]; bool home = c.x == c.tx && c.y == c.ty; c.delay = home ? 0 : .05f + (sp ? f * 13 + k : k * sets + f) * 1.8f / n; }
    G.quietDeal = G.dev = true; G.win = 1; G.winT = 0;
}
static void commit(bool check = true) {
    if (!G.counted) { G.counted = true; g_stat[variant(G.s.mode, G.s.suits, G.s.draw)].played++; }
    relayout(); G.hintsOk = false; G.hintT = 0; G.hintIdx = 0; G.quietDeal = false; for (CardView& c : g_cv) c.delay = 0;
    if (isWon(G.s)) { winGame(); return; }
    G.canFin = canFinish(G.s); store(); if (check && !G.finishing && isStuck(G.s)) toast("No moves left. Undo or start a new deal.");
}
static void pushUndo() { G.undo.push_back(G.s); if (G.undo.size() > 3000) G.undo.erase(G.undo.begin()); }
static void homeSound(int rank) { sfx(S_HOME, powf(2, rank / 12.f * .75f)); }
static void playMove(int from, int i, int to) {
    int rank = rankOf(G.s.p[from][i]), had = homeCount(G.s); pushUndo(); bool run = doMove(G.s, from, i, to);
    if (isFound(to)) homeSound(rank); else sfx(run ? S_RUN : S_CARD, frnd(.93f, 1.07f)); commit();
    if (run) for (int f = P_FOUND; f < P_COL; f++) if (!G.s.p[f].empty() && (f == P_COL - 1 || G.s.p[f + 1].empty())) { if (homeCount(G.s) > had) for (int k = 0; k < 13; k++) g_cv[cid(G.s.p[f][k])].delay = .12f + (12 - k) * .035f; break; }
}
static void playStock() {
    State old = G.s; int r = tapStock(G.s);
    if (r == ST_NONE) { sfx(S_NO); return; }
    if (r == ST_BLOCKED) { sfx(S_NO); toast("Put a card in every empty column first."); return; }
    G.undo.push_back(old); sfx(r == ST_RECYCLE ? S_SHUFFLE : S_FLIP, 1, r == ST_RECYCLE ? .7f : 1.f); bool ran = homeCount(G.s) > homeCount(old); if (ran) sfx(S_RUN); commit();
    if (G.s.kind() == SPID) { G.quietDeal = true; int n = 0; for (int c = 0; c < G.s.cols(); c++) if (!G.s.p[P_COL + c].empty()) g_cv[cid(G.s.p[P_COL + c].back())].delay = .02f + .04f * n++; }
    else if (r == ST_OK) { int n = (int)G.s.p[P_WASTE].size(), k = tmin(G.s.draw, n); for (int j = 0; j < k; j++) g_cv[cid(G.s.p[P_WASTE][n - k + j])].delay = .001f + .05f * j; }
}
static void doUndo() { if (G.undo.empty() || G.win) { sfx(S_NO); return; } G.finishing = false; G.s = G.undo.back(); G.undo.pop_back(); G.s.draw = g_draw; sfx(S_PICK, .85f); commit(false); }
static void restart() { if (!G.s.moves) return; pushUndo(); G.s = newDeal(G.s.mode, G.s.suits, g_draw, G.s.seed); sfx(S_SHUFFLE, 1, .7f); commit(false); }
static void sendHome() {   // right click: everything that can go home goes
    if (G.s.kind() == SPID) return; State old = G.s; int n = 0; bool any = true;
    while (any) { any = false; for (int f = P_WASTE; f < P_COL + G.s.cols() && !any; f++) { if (isFound(f) || G.s.p[f].empty()) continue; int i = (int)G.s.p[f].size() - 1; int to = P_FOUND + suitOf(G.s, G.s.p[f][i]); if (canDrop(G.s, f, i, to)) { doMove(G.s, f, i, to); n++; any = true; } } }
    if (n) { G.undo.push_back(old); homeSound(tmin(12, n + 2)); commit(); } else sfx(S_NO);
}
static void smartMove(int p, int i) {
    std::vector<Mv> m; listMoves(G.s, m);
    for (auto& v : m) if (v.from == p && v.i == i && !(isCol(v.to) && G.s.p[v.to].empty() && (isCol(p) && i == 0))) { playMove(v.from, v.i, v.to); return; }
    sfx(S_NO);
}
static void nextHint() {
    if (!G.hintsOk) { listMoves(G.s, G.hints); G.hints.erase(std::remove_if(G.hints.begin(), G.hints.end(), [](const Mv& m) { return m.score <= 0; }), G.hints.end()); G.hintsOk = true; G.hintIdx = 0; }
    bool stock = !G.s.p[P_STOCK].empty() || (G.s.kind() == KLON && !G.s.p[P_WASTE].empty()); int n = (int)G.hints.size() + stock;
    if (!n || isStuck(G.s)) { toast("No moves left. Undo or start a new deal."); return; }
    int k = G.hintIdx++ % n; G.hint = k < (int)G.hints.size() ? G.hints[k] : Mv{ P_STOCK, 0, P_STOCK, 0 }; G.hintT = 1.8; sfx(S_CLICK);
}

// ---- finding things under the mouse ----
static bool in(int x, int y, int w, int h) { return I.mx >= x && I.my >= y && I.mx < x + w && I.my < y + h; }
static bool cardAt(int& p, int& i) {
    for (p = P_COL + G.s.cols() - 1; p >= P_WASTE; p--) for (i = (int)G.s.p[p].size() - 1; i >= 0; i--) {
        const CardView& c = g_cv[cid(G.s.p[p][i])]; if (in((int)c.tx, (int)c.ty, CW, CH)) return true;
        if (!isCol(p)) break;
    }
    return false;
}
static int dropTarget() {
    u16 q = G.s.p[G.dfrom][G.di]; const CardView& c = g_cv[cid(q)]; int best = -1; float ba = 0;
    for (int t = P_CELL; t < P_COL + G.s.cols(); t++) {
        if (isFound(t) && (G.s.kind() == SPID || t >= P_FOUND + G.s.suits)) continue;
        int to = isFound(t) ? P_FOUND + suitOf(G.s, q) : t; if (!canDrop(G.s, G.dfrom, G.di, to)) continue;
        int x, y; pilePos(G.s, t, x, y); float bottom = (float)(y + CH); if (isCol(t)) bottom = (float)H + CH;
        float ox = tmin(c.x, (float)x) + CW - tmax(c.x, (float)x), oy = tmin(c.y + CH, bottom) - tmax(c.y, (float)y); if (ox <= 0 || oy <= 0) continue;
        if (ox * oy > ba) { ba = ox * oy; best = to; }
    }
    return best;
}

// ---- little UI pieces ----
static bool button(int x, int y, int w, int h, const char* label, bool on = true, bool hot = false) {
    bool ov = on && in(x, y, w, h); rect(x + 1, y + 1, w, h, T().edge, .6f); rect(x, y, w, h, hot ? T().accent : ov ? T().hover : T().panel); frame(x, y, w, h, T().edge);
    int tx = x + (w - textW(label)) / 2, ty = y + (h - 9) / 2; if (hot) text(tx, ty, label, T().edge, 1, false); else text(tx, ty, label, !on ? mix(T().dim, T().panel, .55f) : ov ? T().accent : T().text);
    if (ov && I.lp) { I.lp = false; sfx(S_CLICK); return true; } return false;
}
static void panel(int x, int y, int w, int h) { rect(x + 3, y + 3, w, h, 0, .35f); rect(x, y, w, h, T().panel); frame(x, y, w, h, T().edge); frame(x + 2, y + 2, w - 4, h - 4, T().hover); }
static std::string clockText(double t) { char b[32]; int s = (int)t; if (s >= 3600) snprintf(b, sizeof b, "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60); else snprintf(b, sizeof b, "%d:%02d", s / 60, s % 60); return b; }

static std::vector<std::string> rulesText(const State& s) {
    std::vector<std::string> v; const Mode& m = s.m(); char b[96];
    if (m.kind == KLON) {
        v = { "Fill every foundation from ace to king, one suit each.", "Build columns down, each card on a different color.", "Only a king can move to an empty column." };
        snprintf(b, sizeof b, "Click the stock to turn over %s, as often as you like.", s.draw == 3 ? "3 cards" : "a card"); v.push_back(b);
    } else if (m.kind == FREE) v = { "Fill every foundation from ace to king, one suit each.", "Build columns down, each card on a different color.", "The four free cells hold one card each.", "More free cells and empty columns let you move longer runs." };
    else {
        v = { "Build runs from king down to ace in a single suit.", "Any card can go on one that is a rank higher, but only", "runs of the same suit move together. Finished runs leave." };
        snprintf(b, sizeof b, "Click the stock to deal one card to each column."); v.push_back(b);
    }
    if (m.ex && m.kind == SPID) v.push_back("Extreme: stars and moons join in, 156 cards, 12 runs.");
    else if (m.ex) v.push_back("Extreme: stars and moons are a third color, 78 cards.");
    v.push_back(""); v.push_back("Drag cards, or double click to send one where it fits."); if (m.kind != SPID) v.push_back("Right click sends every card home that can go.");
    v.push_back(m.kind == FREE ? "U undo   H hint   R restart   N new" : "U undo   H hint   R restart   N new   Space stock"); v.push_back("T colors   B card back   M sound   F11 full screen"); return v;
}

// ---- the winning cascade. Copies are kept as part << 14 | phase << 8 | hue, not as colors, so the rainbow keeps flowing after they land ----
enum { R_FACE = 1, R_INK, R_EDGE };
static u16 g_rain[W * H]; static u32 g_rainPal[256];
// Card, print and border share one full-strength rainbow. Print and border sit across the color wheel from their card and
// sweep quickly to either side of that, but never reach the card's own hue, so the suit and number always show.
static int rainOffset(u16 r, int fast) { if (r >> 14 == R_FACE) return 0; int p = ((r >> 8) - fast) & 63; return 128 + (p < 32 ? p - 16 : 48 - p) * 3; }
static u32 rainColor(u16 r, int flow, int fast) { return g_rainPal[((r & 255) - flow + rainOffset(r, fast)) & 255]; }
static int rainFlow() { return (int)(G.now * 110); }
static int rainFast() { return (int)(G.now * 70); }
static void initRain() {
    for (int i = 0; i < 256; i++) {
        float h = i / 256.f * 6; auto ch = [&](float o) { float d = fmodf(h + o, 6.f); return (u32)(tclamp(fabsf(d - 3) - 1, 0.f, 1.f) * 255); }; g_rainPal[i] = ch(0) << 16 | ch(4) << 8 | ch(2);
    }
}
static void rainCard(int x, int y, int cell, int hue) {
    const u32* s = &g_sheet[g_theme][(cell / 14) * CH * SHW + (cell % 14) * CW];
    for (int j = 0; j < CH; j++) for (int i = 0; i < CW; i++) {
        if ((unsigned)(x + i) >= (unsigned)W || (unsigned)(y + j) >= (unsigned)H) continue; bool edge = i < 2 || j < 2 || i >= CW - 2 || j >= CH - 2; int part = edge ? R_EDGE : s[j * SHW + i] == g_face[g_theme] ? R_FACE : R_INK;
        g_rain[(y + j) * W + x + i] = (u16)(part << 14 | (((i + j) * 3 + (part == R_EDGE ? 32 : 0)) & 63) << 8 | (hue & 255));
    }
}
// over: only the rainbow cards, on top of whatever is drawn already
static void drawCascade(bool over) {
    static u16 keep[W * H]; memcpy(keep, g_rain, sizeof keep); for (auto& b : G.fly) rainCard((int)floorf(b.x), (int)floorf(b.y), b.cell, b.hue);
    int flow = rainFlow(), fast = rainFast(); for (int i = 0; i < W * H; i++) { u16 r = g_rain[i]; if (r) FB[i] = rainColor(r, flow, fast); else if (!over) FB[i] = g_trail[i]; }
    memcpy(g_rain, keep, sizeof keep);
}
static void startCascade() {
    memset(g_rain, 0, sizeof g_rain); if (!g_rainPal[0]) initRain();
    G.win = 2; G.acc = 0; G.launched = 0; G.launch.clear(); G.fly.clear(); memcpy(g_trail, FB, sizeof FB); sfx(S_WIN);
    for (int k = 12; k >= 0; k--) for (int f = P_FOUND; f < P_COL; f++) if ((int)G.s.p[f].size() > k) G.launch.push_back({ f, k });
}
static void cascadeStep() {   // 1/60 s
    G.winT += 1 / 60.; double gap = tmin(.11, 9. / G.launch.size());
    while (G.launched < G.launch.size() && G.winT > G.launched * gap) {
        auto L = G.launch[G.launched++]; int x, y; pilePos(G.s, L.first, x, y); u16 c = G.s.p[L.first][L.second]; float v = frnd(70, 250);
        if (G.s.kind() != SPID) { memcpy(FB, g_trail, sizeof FB); if (L.second > 0) { u16 u = G.s.p[L.first][L.second - 1]; drawCell(x, y, faceCell(suitOf(G.s, u), rankOf(u))); } else { for (int j = 0; j < CH; j++) memcpy(&FB[(y + j) * W + x], &g_table[g_theme][(y + j) * W + x], CW * 4); drawSlot(x, y, suitOf(G.s, c)); } memcpy(g_trail, FB, sizeof FB); }
        G.fly.push_back({ (float)x, (float)y, rnd(100) < (x > W / 2 ? 75 : 25) ? -v : v, frnd(-130, 20), faceCell(suitOf(G.s, c), rankOf(c)), (int)(G.launched * 37 & 255), (float)x, (float)y });
    }
    for (auto& b : G.fly) {
        b.vy += 620 / 60.f; b.x += b.vx / 60; b.y += b.vy / 60; if (b.y > H - CH) { b.y = (float)(H - CH); b.vy *= -.82f; }
        // a copy every 10 pixels, each a step further round the rainbow
        float dx = b.x - b.sx, dy = b.y - b.sy; if (dx * dx + dy * dy >= 100) { b.sx = b.x; b.sy = b.y; rainCard((int)floorf(b.x), (int)floorf(b.y), b.cell, b.hue); b.hue = (b.hue + 12) & 255; }
    }
    G.fly.erase(std::remove_if(G.fly.begin(), G.fly.end(), [](const Bounce& b) { return b.x < -CW || b.x > W; }), G.fly.end());
    if (G.launched == G.launch.size() && G.fly.empty()) G.win = 3;
}

// ---- the table ----
static void drawCardView(u16 q, bool lift) {
    const CardView& c = g_cv[cid(q)]; int x = (int)floorf(c.x + .5f), y = (int)floorf(c.y + .5f); if (lift) shadow(x + 4, y + 5, CW, CH, .28f);
    float sq = fabsf(2 * c.fv - 1); drawCell(x, y, c.fv > .5f ? faceCell(suitOf(G.s, q), rankOf(q)) : backCell(g_back), sq < .08f ? .08f : sq);
}
static void drawCards() {
    const State& s = G.s; for (int p = 0; p < P_COL + s.cols(); p++) {
        int x, y; pilePos(s, p, x, y); if (p == P_STOCK && s.kind() != FREE) { drawSlot(x, y); if (s.kind() == KLON && !s.p[P_WASTE].empty()) { u32 k = slotColor(); for (int j = -13; j < 13; j++) for (int i = -13; i < 13; i++) { int d = i * i + j * j; if (d >= 90 && d < 170) put(x + CW / 2 + i, y + CH / 2 + j, k); } } }
        else if (isCell(p) && s.kind() == FREE) drawSlot(x, y); else if (isCol(p)) drawSlot(x, y);
        else if (isFound(p) && s.kind() != SPID && p < P_FOUND + s.suits) drawSlot(x, y, p - P_FOUND);
        else if (p == P_FOUND && s.kind() == SPID && s.p[p].empty()) drawSlot(x, y);
    }
    std::vector<u16> mv;
    for (int p = 0; p < P_COL + s.cols(); p++) for (int i = 0; i < (int)s.p[p].size(); i++) {
        u16 q = s.p[p][i]; const CardView& c = g_cv[cid(q)]; if (G.drag && p == G.dfrom && i >= G.di) continue;
        if (fabsf(c.x - c.tx) + fabsf(c.y - c.ty) > 1 && c.delay <= 0) mv.push_back(q); else if (!G.dev || c.delay <= 0) drawCardView(q, false);
    }
    if (G.dev) for (u16 q : G.devOrder) if (g_cv[cid(q)].delay > 0) drawCardView(q, false);
    for (u16 q : mv) drawCardView(q, false);
    if (G.drag) for (size_t i = G.di; i < s.p[G.dfrom].size(); i++) drawCardView(s.p[G.dfrom][i], G.dragMoved);
    if (G.hintT > 0 && fmod(G.hintT, .45) > .12) {
        if (G.hint.from == P_STOCK) { int x, y; pilePos(s, P_STOCK, x, y); frame(x - 1, y - 1, CW + 2, CH + 2, T().accent, 3); }
        else {
            float x, y, x2, y2; int n = (int)s.p[G.hint.from].size(); cardPos(s, G.hint.from, G.hint.i, x, y); cardPos(s, G.hint.from, n - 1, x2, y2); frame((int)x - 1, (int)y - 1, CW + 2, (int)(y2 - y) + CH + 2, T().accent, 3);
            int m = (int)s.p[G.hint.to].size(); if (m) cardPos(s, G.hint.to, m - 1, x, y); else { int a, b; pilePos(s, G.hint.to, a, b); x = (float)a; y = (float)b; } frame((int)x - 1, (int)y - 1, CW + 2, CH + 2, T().accent, 3);
        }
    }
}
static void tableInput(double dt) {
    if (I.lp) {
        int p, i, sx, sy; pilePos(G.s, P_STOCK, sx, sy); int sw = CW + (G.s.kind() == SPID ? tmax(0, ((int)G.s.p[P_STOCK].size() - 1) / G.s.cols()) * 5 : 0);
        if (G.s.kind() != FREE && in(sx, sy - 3, sw, CH + 3)) { playStock(); G.lastCard = -1; }
        else if (cardAt(p, i)) {
            int id = cid(G.s.p[p][i]); bool dbl = id == G.lastCard && G.now - G.lastT < .4; G.lastCard = id; G.lastT = G.now;
            if (!canPick(G.s, p, i)) { if (dbl) sfx(S_NO); }
            else if (dbl) { G.lastCard = -1; smartMove(p, i); }
            else { G.drag = true; G.dragMoved = false; G.dfrom = p; G.di = i; const CardView& c = g_cv[id]; G.dox = I.mx - (int)c.tx; G.doy = I.my - (int)c.ty; G.dpx = I.mx; G.dpy = I.my; for (size_t k = i; k < G.s.p[p].size(); k++) g_cv[cid(G.s.p[p][k])].delay = 0; }
        }
    }
    if (I.rp && !G.drag) sendHome();
    if (G.drag) {
        if (!G.dragMoved && abs(I.mx - G.dpx) + abs(I.my - G.dpy) > 3) { G.dragMoved = true; sfx(S_PICK); }
        if (G.dragMoved) for (size_t k = G.di; k < G.s.p[G.dfrom].size(); k++) { CardView& c = g_cv[cid(G.s.p[G.dfrom][k])]; c.x = (float)(I.mx - G.dox); c.y = (float)(I.my - G.doy) + 15.f * (k - G.di); }
        if (I.lr || !I.l) { G.drag = false; if (G.dragMoved) { G.lastCard = -1; int t = dropTarget(); if (t >= 0) playMove(G.dfrom, G.di, t); else sfx(S_PICK, .8f); } }
    }
    (void)dt;
}
static void newPressed() { if (G.s.moves && !G.win && G.sureT <= 0) { G.sureT = 2.5; return; } fresh(G.s.mode); }
static void playFrame(double dt) {
    G.now += dt; if (G.toastT > 0) G.toastT -= dt; if (G.hintT > 0) G.hintT -= dt; if (G.sureT > 0) G.sureT -= dt;
    if (!G.win && G.s.moves && !G.rules) G.time += dt;
    if (G.finishing && !G.win) { G.finT -= dt; if (G.finT <= 0) { G.finT = .07; int h = homeCount(G.s); if (!finishStep(G.s)) G.finishing = false; else { if (homeCount(G.s) > h) homeSound(tmin(12, homeCount(G.s) / 6)); else sfx(S_FLIP, 1, .5f); commit(false); } } }
    if (!G.win && !G.rules && !G.finishing) tableInput(dt);
    if (G.win == 2) { if (I.lp) { G.win = 3; I.lp = false; } else { G.acc += dt; while (G.acc >= 1 / 60. && G.win == 2) { G.acc -= 1 / 60.; cascadeStep(); } } }
    bool still = true;
    for (int p = 0; p < P_COL + G.s.cols(); p++) for (int i = 0; i < (int)G.s.p[p].size(); i++) {
        u16 q = G.s.p[p][i]; CardView& c = g_cv[cid(q)]; if (G.drag && G.dragMoved && p == G.dfrom && i >= G.di) { still = false; continue; }
        if (c.delay > 0) { c.delay -= (float)dt; still = false; if (c.delay > 0) continue; if (G.quietDeal) sfx(S_CARD, frnd(.9f, 1.15f), .35f); }
        float k = 1 - expf(-(float)dt * 17); c.x += (c.tx - c.x) * k; c.y += (c.ty - c.y) * k; if (fabsf(c.x - c.tx) + fabsf(c.y - c.ty) < .6f) { c.x = c.tx; c.y = c.ty; } else still = false;
        float g = isUp(q) ? 1.f : 0.f; c.fv += tclamp(g - c.fv, -(float)dt * 7, (float)dt * 7); if (c.fv != g) still = false;
    }
    if (G.win >= 2) drawCascade(false); else { drawTable(); drawCards(); }
    if (G.win == 1) { G.winT += dt; if (still && G.winT > .35) { G.winT = 0; startCascade(); } }

    // the bar along the top
    rect(0, 0, W, 18, T().panel); rect(0, 18, W, 1, T().edge); char b[96]; bool on = !G.win && !G.rules;
    // the win covers the bar too, so its buttons are off then; the win panel has both
    if (button(3, 2, 40, 14, "Menu", G.win < 2)) { leave(); return; }
    snprintf(b, sizeof b, "%s", G.s.m().name); text(51, 5, b, T().text); int x = 51 + textW(b) + 6; if (G.s.m().ex) { text(x, 5, "Extreme", T().accent); x += textW("Extreme") + 6; }
    if (G.s.kind() == KLON) snprintf(b, sizeof b, "Draw %d", G.s.draw); else if (G.s.kind() == SPID) snprintf(b, sizeof b, "%d suit%s", G.s.suits, G.s.suits > 1 ? "s" : ""); else b[0] = 0; text(x, 5, b, T().dim);
    text(236, 5, clockText(G.time).c_str(), T().text); snprintf(b, sizeof b, "%d move%s", G.s.moves, G.s.moves == 1 ? "" : "s"); text(284, 5, b, T().dim);
    if (G.canFin && on && !G.finishing && button(364, 2, 50, 14, "Finish", true, fmod(G.now, .8) < .55)) { pushUndo(); G.finishing = true; G.finT = 0; }
    if (!G.canFin && on && button(360, 2, 54, 14, "Dev win")) devWin();
    if (button(418, 2, 42, 14, "Rules", G.win == 0)) { G.rules = !G.rules; G.drag = false; }
    if (button(462, 2, 36, 14, "Hint", on)) nextHint();
    if (button(500, 2, 40, 14, "Undo", on && !G.undo.empty())) doUndo();
    if (button(542, 2, 54, 14, "Restart", on && G.s.moves > 0)) restart();
    if (button(598, 2, 39, 14, G.sureT > 0 ? "Sure?" : "New", !G.rules && G.win < 2, G.sureT > 0)) newPressed();
    if (G.win >= 2) drawCascade(true);

    if (G.toastT > 0 && !G.win) { int w = textW(G.toast.c_str()) + 24; panel((W - w) / 2, 322, w, 24); textC(W / 2, 330, G.toast.c_str(), T().text); }
    if (G.rules) {
        auto v = rulesText(G.s); int h = 46 + (int)v.size() * 14, w = 420, y = (H - h) / 2; rect(0, 19, W, H - 19, 0, .35f); panel((W - w) / 2, y, w, h); snprintf(b, sizeof b, "%s%s", G.s.m().name, G.s.m().ex ? " Extreme" : ""); textC(W / 2, y + 12, b, T().accent);
        for (size_t i = 0; i < v.size(); i++) text((W - w) / 2 + 16, y + 32 + (int)i * 14, v[i].c_str(), T().text); if (I.lp) { G.rules = false; I.lp = false; }
    }
    if (G.win == 3) {
        const Stat& t = g_stat[variant(G.s.mode, G.s.suits, G.s.draw)]; int px = W / 2 - 120, py = 118; panel(px, py, 240, 124); textC(W / 2, py + 14, "You won!", T().accent, 2);
        snprintf(b, sizeof b, "%s, %d move%s", clockText(G.time).c_str(), G.s.moves, G.s.moves == 1 ? "" : "s"); textC(W / 2, py + 44, b, T().text);
        if (G.dev) snprintf(b, sizeof b, "Dev win, not counted"); else if (G.best && t.won > 1) snprintf(b, sizeof b, "Your fastest yet!"); else snprintf(b, sizeof b, "Best time %s, fewest moves %d", clockText(t.best).c_str(), t.bestMoves); textC(W / 2, py + 60, b, T().dim);
        snprintf(b, sizeof b, "Won %d of %d", t.won, t.played); textC(W / 2, py + 76, b, T().dim);
        if (button(px + 24, py + 96, 92, 18, "New deal")) { fresh(G.s.mode); return; } if (button(px + 124, py + 96, 92, 18, "Menu")) leave();
    }
}

// ---- the picker ----
static float g_hov[6];
static void menuFrame(double dt) {
    drawTable(); textC(W / 2, 14, "Solitaire", T().text, 3);
    // suit, rank for the three cards on each tile
    static const int FAN[6][3][2] = { { { 1, 12 }, { 2, 11 }, { 0, 10 } }, { { 0, 0 }, { 3, 0 }, { 1, 0 } }, { { 1, 2 }, { 1, 1 }, { 1, 0 } }, { { 4, 12 }, { 2, 11 }, { 5, 10 } }, { { 5, 0 }, { 1, 0 }, { 4, 0 } }, { { 5, 2 }, { 5, 1 }, { 5, 0 } } };
    for (int m = 0; m < 6; m++) {
        const Mode& M = MODES[m]; const int w = 198, h = 124; int x = 13 + m % 3 * 208, y = 58 + m / 3 * 132; bool ov = in(x, y, w, h); g_hov[m] += ((ov ? 1.f : 0.f) - g_hov[m]) * (1 - expf(-(float)dt * 14)); float hv = g_hov[m];
        rect(x + 3, y + 3, w, h, 0, .3f); rect(x, y, w, h, mix(T().panel, T().hover, hv * .45f)); frame(x, y, w, h, ov ? T().accent : T().edge);
        for (int k = 0; k < 3; k++) { int cx = x + 10 + (int)(k * (14 + hv * 3) + .5f), cy = y + 22 + (int)(k * (8 - hv * 5) + hv * 4 + .5f); shadow(cx + 2, cy + 2, CW, CH, .3f); drawCell(cx, cy, faceCell(FAN[m][k][0], FAN[m][k][1])); }
        int tx = x + 100, ty = y + 11; char b[64]; text(tx, ty, M.name, T().text); ty += 14; if (M.ex) { text(tx, ty, "Extreme", T().accent); ty += 14; } ty += 3;
        bool chipSp = M.kind == SPID && !M.ex; snprintf(b, sizeof b, "%d columns", M.cols); text(tx, ty, b, T().dim); ty += 13; if (!chipSp) { snprintf(b, sizeof b, "%d suits", M.suits); text(tx, ty, b, T().dim); ty += 13; }
        const Stat& t = g_stat[variant(m, g_spSuits, g_draw)]; if (t.played) { snprintf(b, sizeof b, "Won %d of %d", t.won, t.played); text(tx, ty, b, T().dim); }
        if (M.kind == KLON && button(tx, y + 84, 60, 15, g_draw == 3 ? "Draw 3" : "Draw 1")) { g_draw = g_draw == 3 ? 1 : 3; saveAll(); }
        if (chipSp) { snprintf(b, sizeof b, "%d suit%s", g_spSuits, g_spSuits > 1 ? "s" : ""); if (button(tx, y + 84, 60, 15, b)) { g_spSuits = g_spSuits == 1 ? 2 : g_spSuits == 2 ? 4 : 1; saveAll(); } }
        if (resumable(m)) text(tx, y + h - 17, "Continue", T().accent);
        if (ov && I.lp) { I.lp = false; enter(m); return; }
    }
    char b[64]; int y = 330; snprintf(b, sizeof b, "Colors: %s", T().name); if (button(13, y, 120, 18, b)) { g_theme = (g_theme + 1) % 3; saveAll(); }
    if (button(139, y, 80, 18, "Card back")) { g_back = (g_back + 1) % 12; saveAll(); }
    if (in(139, y, 80, 18)) { shadow(158, y - 67, CW, CH); drawCell(155, y - 70, backCell(g_back)); }
    if (button(225, y, 80, 18, g_sound ? "Sound: on" : "Sound: off")) { g_sound = !g_sound; saveAll(); }
    if (button(311, y, 84, 18, "Full screen")) g_wantFull = true;
    if (button(567, y, 60, 18, "Quit")) g_quit = true;
}

static void onKey(int k) {
    if (k == 'M') { g_sound = !g_sound; saveAll(); } if (k == 'T') { g_theme = (g_theme + 1) % 3; saveAll(); if (G.win == 2) G.win = 3; } if (k == 'B') { g_back = (g_back + 1) % 12; saveAll(); }
    if (!G.play) { if (k >= '1' && k <= '6') enter(k - '1'); return; }
    if (k == VK_ESCAPE) { if (G.rules) G.rules = false; else leave(); return; }
    if (k == VK_F1 && !G.win) { G.rules = !G.rules; G.drag = false; } if (G.rules || G.drag) return;
    if (k == 'N') { newPressed(); return; } if (G.win) return;
    if (k == 'U' || k == VK_BACK || (k == 'Z' && I.ctrl)) doUndo(); if (G.finishing) return;
    if (k == VK_F2) { devWin(); return; }
    if (k == 'H') nextHint(); if (k == 'R') restart(); if (k == VK_SPACE || k == 'D') { if (G.s.kind() != FREE) playStock(); } if (k == 'F' && G.canFin) { pushUndo(); G.finishing = true; G.finT = 0; }
}
static void frame(double dt) {
    for (int k : I.keys) onKey(k); I.keys.clear();
    if (G.play) playFrame(dt); else menuFrame(dt);
    I.lp = I.lr = I.rp = false;
}

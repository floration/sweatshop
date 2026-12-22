#pragma once
#include "ui.h"
// Self-test, never part of normal play. "--test shots" draws every screen and tower without a window, "--test sound" measures
// every sound, "--test balance" lets bots play the real simulation. Results land in test_results\.

struct Goal { int type, a, b; };
struct Bot { const char* name; std::vector<Goal> g; bool loop; };
static const int NMIX = 5;  // the first five bots mix towers, the rest use one kind
static std::vector<Bot> bots() {
    std::vector<Bot> v;
    v.push_back({"mix-A cannon+mage+titan", {{T_DART, 0, 1}, {T_DART, 0, 0}, {T_HERO, 0, 0}, {T_CANNON, 0, 0}, {T_DART, 2, 0}, {T_CANNON, 2, 0}, {T_MAGE, 0, 3}, {T_DART, 3, 2}, {T_SNOW, 2, 2}, {T_CANNON, 2, 3}, {T_DART, 2, 3}, {T_SNIPER, 3, 1}, {T_DRUMS, 2, 1}, {T_MAGE, 3, 2}, {T_CANNON, 2, 4}, {T_TITAN, 2, 2}, {T_DART, 2, 4}, {T_TITAN, 4, 2}, {T_MAGE, 4, 2}, {T_TITAN, 4, 2}}, true});
    v.push_back({"mix-B rang+tack+sap+mill", {{T_TACK, 0, 0}, {T_DART, 0, 0}, {T_RANG, 0, 0}, {T_HERO, 0, 0}, {T_TACK, 0, 2}, {T_DART, 2, 0}, {T_RANG, 2, 0}, {T_CANNON, 1, 0}, {T_SAP, 2, 1}, {T_DART, 3, 2}, {T_MAGE, 0, 2}, {T_TACK, 0, 3}, {T_RANG, 3, 2}, {T_MILL, 2, 2}, {T_SNIPER, 2, 2}, {T_DRUMS, 2, 1}, {T_TACK, 2, 4}, {T_CANNON, 2, 3}, {T_RANG, 4, 2}, {T_MILL, 3, 2}, {T_SNIPER, 4, 2}, {T_MILL, 4, 2}, {T_RANG, 2, 4}, {T_TITAN, 3, 2}}, true});
    v.push_back({"mix-C market first", {{T_DART, 0, 0}, {T_DART, 0, 0}, {T_DART, 0, 0}, {T_FRUIT, 0, 0}, {T_HERO, 0, 0}, {T_DART, 2, 0}, {T_FRUIT, 1, 0}, {T_CANNON, 1, 0}, {T_MAGE, 0, 2}, {T_FRUIT, 2, 0}, {T_CANNON, 2, 2}, {T_DART, 3, 2}, {T_FRUIT, 2, 0}, {T_MAGE, 0, 3}, {T_DRUMS, 2, 1}, {T_CANNON, 2, 3}, {T_FRUIT, 3, 0}, {T_TITAN, 2, 2}, {T_CANNON, 2, 4}, {T_TITAN, 4, 2}, {T_MAGE, 4, 2}, {T_TITAN, 4, 2}}, true});
    v.push_back({"mix-D boats+planes", {{T_BOAT, 0, 0}, {T_DART, 0, 0}, {T_HERO, 0, 0}, {T_BOAT, 2, 1}, {T_CANNON, 0, 0}, {T_BOAT, 2, 2}, {T_PLANE, 2, 0}, {T_CANNON, 2, 1}, {T_BOAT, 2, 3}, {T_PLANE, 0, 2}, {T_BOAT, 3, 2}, {T_PLANE, 2, 3}, {T_DRUMS, 2, 1}, {T_BOAT, 4, 2}, {T_BOAT, 2, 4}, {T_PLANE, 4, 2}, {T_PLANE, 2, 4}, {T_TITAN, 3, 2}}, true});
    v.push_back({"mix-E boats+market+planes", {{T_BOAT, 0, 0}, {T_DART, 0, 0}, {T_HERO, 0, 0}, {T_BOAT, 2, 1}, {T_CANNON, 0, 0}, {T_BOAT, 2, 2}, {T_PLANE, 2, 0}, {T_CANNON, 2, 1}, {T_BOAT, 2, 3}, {T_PLANE, 0, 2}, {T_BOAT, 3, 2}, {T_FRUIT, 3, 0}, {T_PLANE, 2, 3}, {T_DRUMS, 2, 1}, {T_BOAT, 4, 2}, {T_BOAT, 2, 4}, {T_PLANE, 4, 2}, {T_FRUIT, 5, 2}, {T_PLANE, 2, 4}, {T_BOAT, 5, 2}, {T_PLANE, 2, 5}, {T_PLANE, 4, 2}, {T_TITAN, 3, 2}, {T_TITAN, 5, 2}}, true});
    static const Goal lg[4][3] = {{{T_CANNON, 2, 5}, {T_MAGE, 5, 2}, {T_TITAN, 5, 2}}, {{T_RANG, 5, 2}, {T_SNIPER, 5, 2}, {T_MILL, 5, 2}}, {{T_TITAN, 5, 2}, {T_CANNON, 2, 5}, {T_MAGE, 5, 2}}, {{T_BOAT, 5, 2}, {T_PLANE, 2, 5}, {T_PLANE, 4, 2}}}; for (int i = 0; i < 4; i++) for (auto& g : lg[i]) v[i].g.push_back(g);  // 5 = and make it a legend
    // the long way to 150: every other legend, then the last six over and over
    static const Goal rich[] = {{T_DRUMS, 5, 2}, {T_SNIPER, 5, 2}, {T_TITAN, 5, 2}, {T_MILL, 5, 2}, {T_PLANE, 2, 5}, {T_MAGE, 5, 2}, {T_CANNON, 2, 5}, {T_RANG, 5, 2}, {T_TITAN, 4, 2}, {T_PLANE, 4, 2}, {T_SNIPER, 4, 2}, {T_PLANE, 2, 4}, {T_MILL, 4, 2}, {T_TITAN, 2, 4}}; for (int i = 0; i < NMIX; i++) for (auto& g : rich) v[i].g.push_back(g);
    for (int t = 0; t < T_COUNT; t++) if (t != T_DRUMS && t != T_FRUIT && t != T_HERO) { v.push_back({TD[t].name, {{t, 0, 0}, {t, 2, 1}, {t, 2, 3}, {t, 3, 2}, {t, 2, 4}, {t, 4, 2}}, true}); }
    return v;
}
static bool bestSpot(int type, float& bx, float& by) {
    float lane[2] = {1, 1};  // with two lanes, favor the one that has less spent on it
    if (G.nPath > 1) { float c[2] = {1, 1}; for (auto& t : G.tw) if (t.alive && t.s.range < 1000) for (int k = 0; k < 2; k++) for (size_t i = 0; i < G.path[k].x.size(); i += 8) if (len2(G.path[k].x[i] - t.x, G.path[k].y[i] - t.y) < t.s.range * t.s.range) c[k] += t.spent; for (int k = 0; k < 2; k++) lane[k] = tclamp(2 * c[1 - k] / (c[0] + c[1]), 0.2f, 1.8f); }
    Tower q; q.type = type; St s = baseStats(q); float best = -1e9f; bool far = s.range > 1000 || type == T_FRUIT;
    for (float y = 24; y < 700; y += 17) for (float x = 24; x < 980; x += 17) {
        if (!canPlace(type, x, y)) continue; float v = 0;
        if (type == T_DRUMS) { for (auto& t : G.tw) if (t.alive && len2(t.x - x, t.y - y) < s.range * s.range) v += t.spent; }
        else if (far) v = tmin(distToPath(x, y), 90.f);
        else { for (int k = 0; k < G.nPath; k++) for (size_t i = 0; i < G.path[k].x.size(); i += 5) { float f = i * PathLine::STEP / G.path[k].len; if (MD[G.map].tun1 > 0 && f > MD[G.map].tun0 && f < MD[G.map].tun1) continue; if (len2(G.path[k].x[i] - x, G.path[k].y[i] - y) < s.range * s.range) v += (f > 0.93f ? 0.5f : 1) * lane[k]; } for (auto& t : G.tw) if (t.alive && t.type == type && len2(t.x - x, t.y - y) < 60 * 60) v -= 4; }
        if (v > best) { best = v; bx = x; by = y; }
    }
    return best > -1e8f;
}
struct BotRun { size_t gi = 0; int cur = -1; int placeFails = 0; bool again = false; };
// a goal is done; on a two-lane map a tower with camo sight is bought once more, for the other lane
static void goalDone(BotRun& r) { bool see = r.cur >= 0 && G.tw[r.cur].s.sight && G.tw[r.cur].type != T_HERO; r.cur = -1; if (G.nPath > 1 && see && !r.again) r.again = true; else { r.again = false; r.gi++; } }
static void botBuy(const Bot& B, BotRun& r) {
    for (int guard = 0; guard < 60; guard++) {
        if (r.gi >= B.g.size()) { if (!B.loop) return; r.gi = B.g.size() > 7 ? B.g.size() - 6 : 0; }
        Goal g = B.g[r.gi]; if (g.type == T_BOAT && MD[G.map].water.empty()) g.type = T_DART; if (r.placeFails > 12) return;
        bool leg = g.a > 4 || g.b > 4;
        if (r.cur < 0 && leg) { if (legendTaken(g.type)) { r.gi++; continue; } for (int i = 0; i < (int)G.tw.size(); i++) if (G.tw[i].alive && G.tw[i].type == g.type && canLegend(G.tw[i])) r.cur = i; }
        if (r.cur >= 0 && leg && canLegend(G.tw[r.cur])) { if (!buyLegend(r.cur)) return; goalDone(r); continue; }
        if (r.cur < 0) {
            if (g.type == T_HERO && hero()) { r.gi++; continue; }
            if (G.cash < TD[g.type].cost * DD[G.diff].cost + 5) return; float x, y; if (!bestSpot(g.type, x, y)) { r.gi++; r.placeFails++; continue; } r.cur = placeTower(g.type, x, y); if (r.cur < 0) return; if (g.type == T_SNIPER) G.tw[r.cur].tgt = 3; continue;
        }
        Tower& t = G.tw[r.cur]; int p = -1; if (g.a <= 2 && t.up[0] < g.a) p = 0; else if (g.b <= 2 && t.up[1] < g.b) p = 1; else if (t.up[0] < g.a) p = 0; else if (t.up[1] < g.b) p = 1;
        if (p < 0 || !upAllowed(t, p)) { goalDone(r); continue; } if (!buyUp(r.cur, p)) return;
    }
}
// plays until the lives are gone or the target round is done; returns the last round finished
static int botPlay(const Bot& B, int map, int diff, int upTo, std::string* trail = 0) {
    startGame(map, diff); BotRun r; int lastLives = G.lives; double gameTime = 0;
    while (!G.over && G.round < upTo) {
        botBuy(B, r); startRound(); float t = 0;
        while (G.active && t < 400) { step(); t += DT; if ((int)(t * 60) % 60 == 0) { botBuy(B, r); if (G.b.size() > 60) useCry(); bool big = false; for (auto& b : G.b) big |= isBlimp(b.type); if (big) { useRally(); useCry(); } } }
        gameTime += t; if (t >= 400) { if (trail) *trail += fmt(" STUCK r%d (%d balloons)", G.round, (int)G.b.size()); break; }
        if (G.lives != lastLives) { if (trail && G.lives < lastLives) *trail += fmt(" r%d:-%d", G.round, lastLives - G.lives); lastLives = G.lives; }
    }
    if (trail) *trail += fmt(" | cash %.0f, earned %.0f, towers %d, %.0f min", G.cash, G.earned, (int)G.tw.size(), gameTime / 60);
    return G.over ? G.round - 1 : G.round;
}
struct Job { int bot, map, diff; bool far; };  // far: keep going to round 150 whatever the difficulty says
static std::vector<Job> jobs() { std::vector<Job> j; for (int b = 0; b < NMIX; b++) for (int m = 0; m < NMAPS; m++) for (int d = 0; d < NDIFF; d++) j.push_back({b, m, d, false}); int n = (int)bots().size(); for (int b = NMIX; b < n; b++) for (int m : {0, 2, 3}) j.push_back({b, m, 1, false}); for (int b = 0; b < NMIX; b++) for (int m = 0; m < NMAPS; m++) j.push_back({b, m, 0, true}); return j; }
static void runJob(int k) {
    g_headless = true; Job j = jobs()[k]; auto B = bots(); std::string tr; int want = j.far ? 150 : DD[j.diff].rounds; LARGE_INTEGER a, b, f; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&a);
    int r = botPlay(B[j.bot], j.map, j.diff, want, &tr); QueryPerformanceCounter(&b); FILE* o = fopen(fmt("obj\\bal_%03d.txt", k).c_str(), "w"); if (!o) return;
    std::string bs = "-"; if (G.over) for (auto& q : G.b) if (isBoss(q.type)) bs = fmt("%c%.0f%%", "FPGKDBN"[q.type - B_FOGHORN], 100 * q.hp / q.maxHp);
    fprintf(o, "%d %d %d %s\n", r >= want && !G.over, G.over ? G.round : r, G.lives, bs.c_str());
    std::string share; double tot = 1; for (double d : G.dmgBy) tot += d; for (int t = 0; t < T_COUNT; t++) if (G.dmgBy[t] > tot * 0.03) share += fmt(" %s %.0f%%", TD[t].name, 100 * G.dmgBy[t] / tot);
    fprintf(o, "%-28s %-15s %-6s %s round %2d/%d lives %3d |%s | dmg:%s | %.1fs\n", B[j.bot].name, MD[j.map].name, DD[j.diff].name, r >= want && !G.over ? "WIN " : "LOSE", r, want, G.lives, tr.c_str(), share.c_str(), (double)(b.QuadPart - a.QuadPart) / f.QuadPart); fclose(o);
}
static void testBalance() {
    char me[MAX_PATH]; GetModuleFileNameA(0, me, MAX_PATH); int n = (int)jobs().size(), next = 0; SYSTEM_INFO si; GetSystemInfo(&si); int par = tclamp((int)si.dwNumberOfProcessors / 2, 1, 10); std::vector<HANDLE> run;
    while (next < n || !run.empty()) {
        while (next < n && (int)run.size() < par) { std::string c = fmt("\"%s\" --job %d", me, next++); STARTUPINFOA st = {sizeof st}; PROCESS_INFORMATION pi; if (CreateProcessA(0, &c[0], 0, 0, FALSE, CREATE_NO_WINDOW | IDLE_PRIORITY_CLASS, 0, 0, &st, &pi)) { CloseHandle(pi.hThread); run.push_back(pi.hProcess); } }
        DWORD w = WaitForMultipleObjects((DWORD)run.size(), run.data(), FALSE, 240000); if (w == WAIT_TIMEOUT || w >= run.size()) { for (auto h : run) TerminateProcess(h, 1); break; } CloseHandle(run[w]); run.erase(run.begin() + w);
    }
    // summary: W = finished with that many lives, L = died in that round (F P G K = to which boss, with how much health left)
    FILE* sm = fopen("test_results\\summary.txt", "w"); auto J = jobs(); auto B = bots(); int lastBot = -1, lastMap = -1;
    FILE* o = fopen("test_results\\balance.txt", "w"); if (!o || !sm) return; for (int i = 0; i < n; i++) { std::string p = fmt("obj\\bal_%03d.txt", i); FILE* f = fopen(p.c_str(), "r");
        if (J[i].bot != lastBot) { fprintf(sm, "%s%-24.24s", i ? "\n" : "", B[J[i].bot].name); lastBot = J[i].bot; lastMap = -1; } if (J[i].map != lastMap) { fprintf(sm, " | %.4s", MD[J[i].map].name); lastMap = J[i].map; }
        if (!f) { fprintf(o, "job %d: no result\n", i); fprintf(sm, " ??"); continue; } int w = 0, rd = 0, ck = 0; char bs[32] = "-"; char b[4096]; if (fgets(b, sizeof b, f)) sscanf(b, "%d %d %d %31s", &w, &rd, &ck, bs); if (i + 1 == n) {} fprintf(sm, w ? " W%d" : " L%d", w ? ck : rd); if (!w && bs[0] != '-') fprintf(sm, "%s", bs); if (i + 1 == n) fprintf(sm, "\n"); while (fgets(b, sizeof b, f)) fputs(b, o); fclose(f); DeleteFileA(p.c_str()); } fclose(o); fclose(sm);
}

// ---------------------------------------------------------------- pictures
static void snap(const char* name) { gpuFrame(g_t); writePNG(fmt("test_results\\%s.png", name).c_str(), (const uint8_t*)R.rbMap, R.ext.width, R.ext.height); LOG("%s: %d shapes", name, (int)g_pr.size()); }
static void frame() { IN.mx = tmax(IN.mx, -500.f); appFrame(1 / 60.0f); }
static void sheet(int bg) { g_pr.clear(); X = Xf(); box(640, 360, 640, 360, 0, K(bg), K(bg)); }
static void testShots(int part) {  // 0 screens and towers, 1 and 2 the maps, 3 bosses: separate processes, because the bots play up to each scene
    fontInit(); gpuInit(0, 0, 1600, 900); g_t = 3.3f; IN.mx = -400; auto B = bots();
    if (part == 0) {
    frame(); snap("title"); g_scr = SC_MAPS; frame(); snap("maps"); g_scr = SC_BOOK; for (g_bookTab = 0; g_bookTab < 6; g_bookTab++) { frame(); snap(fmt("book%d", g_bookTab).c_str()); }
    for (int s = 0; s < 2; s++) {  // every tower: base, then each path at tiers 2, 3 and 4
        sheet(0x9CB890); for (int i = 0; i < 8 && s * 8 + i < T_COUNT; i++) { int t = s * 8 + i; text(14, 40 + i * 88.f, TD[t].name, 11, K(0x302030)); static const int up[9][2] = {{0, 0}, {1, 0}, {2, 0}, {3, 0}, {4, 0}, {0, 1}, {0, 2}, {0, 3}, {0, 4}}; for (int k = 0; k < 9; k++) { Push p(at(210 + k * 118.f, 48 + i * 88.f, 0, 1.6f)); drawTower(t, up[k][0], up[k][1], -PI / 2, 0, 1.3f, 1 + k, 0, true); if (t == T_PLANE) drawPlane(up[k][0], up[k][1], -PI / 2, 1); } } snap(fmt("towers%d", s).c_str());
    }
    sheet(0x88A890); for (int i = 0; i < 10; i++) { for (int k = 0; k < 4; k++) { Push p(at(70 + i * 126.f, 60 + k * 82.f, 0, 1.7f)); drawBalloon(i, k == 1 ? MOD_CAMO : k == 2 ? MOD_REGROW : k == 3 ? MOD_ARMOR : 0, BD[i].r, (float)i, 2); } } for (int i = 0; i < 10; i++) { Push p(at(70 + i * 126.f, 420, 0, 0.72f)); int t = B_MINNOW + (i < 6 ? i : i + 2); drawBalloon(t, t == B_STINGRAY ? MOD_CAMO : 0, BD[t].r, 1, 2, 1, 4); } for (int i = 0; i < 4; i++) { Push p(at(80 + i * 150.f, 630)); drawBalloon(B_KING, 0, 60, 1, 2, 1, 4 - i); } for (int i = 0; i < 5; i++) { static const int bt[] = {B_MINNOW, B_WHALE, B_LEVIATHAN, B_CLAY, B_CLAY}; Push p(at(680 + i * 135.f - (i > 2 ? i * 12 : 0), 630, 0, i > 2 ? 1.8f : 0.8f)); drawBalloon(bt[i], i == 4 ? MOD_CAMO : i < 3 ? MOD_ARMOR : 0, BD[bt[i]].r, 1, 2, 0.2f, 4, i < 3 ? -0.6f : 0); } snap("balloons");
    // the specials: large with names, then real size on real ground, then camo and regrow, then the two blimps
    sheet(0x88A890); for (int i = 0; i < 8; i++) { int t = B_SLICK + i; float x = 85 + i * 158.f; { Push p(at(x, 90, 0, 3)); drawBalloon(t, 0, BD[t].r, (float)i, 2.2f); } text(x, 156, BD[t].name, 14, K(0xFFFFFF), 0, 1.3f, 2); for (int k = 0; k < 4; k++) { Push p(at(x + (k - 1.5f) * 38, 215)); drawBalloon(t, k == 1 ? MOD_CAMO : k == 2 ? MOD_REGROW : 0, BD[t].r, (float)i, 2, k == 3 ? 0.2f : 1); } }
    for (int i = 0; i < 6; i++) { int t = i < 3 ? B_JELLY : B_TURTLE; { Push p(at(120 + i * 206.f, 390, 0, 1.6f)); drawBalloon(t, i == 2 || i == 5 ? MOD_ARMOR : 0, BD[t].r, 1, 2, i == 1 ? 0.2f : 1, i == 4 ? 0 : 4, i == 2 ? 0.9f : 0); } } text(326, 490, BD[B_JELLY].name, 16, K(0xFFFFFF), 0, 1.3f, 2); text(944, 490, BD[B_TURTLE].name, 16, K(0xFFFFFF), 0, 1.3f, 2); snap("specials");
    // and all of them at work
    startGame(0, 0); G.cash = 99999; G.round = 40; g_scr = SC_PLAY; g_wantTune = 0; static const int tp[][3] = {{T_DART, 225, 300}, {T_CANNON, 370, 250}, {T_SAP, 410, 330}, {T_MAGE, 400, 420}, {T_DART, 260, 500}, {T_SNOW, 330, 480}, {T_TACK, 560, 290}}; for (auto& q : tp) { int k = placeTower(q[0], (float)q[1], (float)q[2]); LOG("place %d: %d", q[0], k); }
    startRound(); G.q.clear(); G.qi = 0; static const int bt0[] = {B_SMOKE, B_PINK, B_BLACK, B_ROCKET, B_ZAPPER, B_BUBBLER, B_CLAY, B_STRIPED, B_MEDIC, B_STONE, B_DECOY, B_SLICK, B_WHITE, B_YELLOW, B_BUBBLER, B_JELLY, B_TURTLE}; for (int i = 0; i < 17; i++) G.b.push_back(mkBalloon(bt0[i], 0, 0, 1010 - i * 58.f)); for (int i = 0; i < 95; i++) step(); frame(); snap("specials_play"); g_scr = SC_TITLE;
    for (int i = 0; i < 60 * 40 && !G.b.empty(); i++) step(); LOG("after 40 s: %d balloons left, lives %d", (int)G.b.size(), G.lives);
    // the modifiers: large on four skins, real size on the specials, then pairs of them, then all at work
    sheet(0x4C4634); for (int k = 0; k < NMODS; k++) { float x = 82 + k * 159.f; static const int sk[] = {B_RED, B_GREEN, B_YELLOW, B_CLAY}; text(x, 14, MOD[k].name, 14, K(0xFFFFFF), 0, 1.3f, 2); for (int j = 0; j < 4; j++) { Push p(at(x + (j & 1 ? 38 : -38), 88 + (j / 2) * 100.f, 0, 1.9f)); drawBalloon(sk[j], 1 << k, BD[sk[j]].r, (float)j, 2.2f); } for (int j = 0; j < 8; j++) { Push p(at(x + (j % 4 - 1.5f) * 38, 290 + (j / 4) * 50.f)); drawBalloon(B_SLICK + j, 1 << k, BD[B_SLICK + j].r, (float)j, 2.2f); } }
    { static const int co[] = {MOD_CURSE | MOD_WRATH, MOD_CHAIN | MOD_CURSE, MOD_CHAIN | MOD_ARMOR, MOD_WRATH | MOD_ARMOR, MOD_CAMO | MOD_CURSE, MOD_REGROW | MOD_WRATH, MOD_BLOAT | MOD_CHAIN, MOD_GILD | MOD_CURSE, MOD_REGROW | MOD_CURSE, 255}; for (int k = 0; k < 10; k++) { Push p(at(70 + k * 126.f, 450, 0, 2)); drawBalloon(k == 5 || k == 8 ? B_GREEN : k == 0 || k == 4 ? B_PINK : B_CLAY, co[k], 19, (float)k, 2.2f); } } for (int i = 0; i < 10; i++) for (int k = 0; k < 5; k++) { Push p(at(40 + i * 126.f + k * 24, 540 + k * 32.f)); drawBalloon(i, MOD_GILD << k, BD[i].r, (float)i, 2.2f); } snap("mods");
    startGame(0, 0); G.cash = 99999; G.round = 40; g_scr = SC_PLAY; for (auto& q : tp) placeTower(q[0], (float)q[1], (float)q[2]); startRound(); G.q.clear(); G.qi = 0; { static const int mt[] = {B_GREEN, B_YELLOW, B_PINK, B_CLAY}; for (int i = 0; i < 26; i++) G.b.push_back(mkBalloon(mt[i % 4], i < 5 ? MOD_CHAIN : i < 10 ? MOD_WRATH : i < 14 ? MOD_CURSE : i < 17 ? MOD_GILD : i < 21 ? MOD_BLOAT : MOD_CHAIN, 0, 1130 - i * 42.f)); } double c0 = G.cash; for (int i = 0; i < 70; i++) step(); frame(); snap("mods_play"); int cur = 0; for (int i = 0; i < 90; i++) { step(); if (i == 20 || i == 50) { frame(); snap(fmt("mods_play%d", i).c_str()); } } for (auto& t : G.tw) cur += t.curseCd > 0; LOG("mods: cash +%.0f, cursed towers %d, balloons %d", G.cash - c0, cur, (int)G.b.size()); g_scr = SC_TITLE;
    // the real rounds that bring them in, with the hint on screen
    { static const int rn[] = {9, 22}; for (int n : rn) { startGame(0, 0); G.cash = 9000; for (auto& q : tp) placeTower(q[0], (float)q[1], (float)q[2]); G.round = n - 1; startRound(); int want = n == 22 ? MOD_CHAIN : MOD_GILD, seen = 0; double c = 0; for (int i = 0; i < 60 * 60 && seen < (n == 22 ? 9 : 1); i++) { c = G.cash; step(); seen = 0; if (n == 9) seen = G.cash - c > 30; else for (auto& b : G.b) seen += (b.mods & want) && b.linked && b.s > 150; } if (n == 9) for (int i = 0; i < 8; i++) step(); G.bannerT = 3; g_scr = SC_PLAY; frame(); snap(fmt("round%d", n).c_str()); } }
    // rules, one at a time: held links are dragged, a burst reaches its neighbors, gold is worth more early, rage and curse arrive
    { startGame(0, 0); G.active = true; G.round = 20; G.qi = 0; auto fresh = [&]() { G.b.clear(); G.bursts.clear(); }; St ice; ice.dt = DT_COLD; ice.dmg = 0; ice.stun = 2; ice.slow = 0.5f; ice.slowT = 3;
        for (int ch = 0; ch < 2; ch++) { fresh(); for (int i = 0; i < 2; i++) G.b.push_back(mkBalloon(B_GREEN, ch ? MOD_CHAIN : 0, 0, 300 - i * 40.f)); step(); hitB(1, ice, -1); float s0 = G.b[1].s; for (int i = 0; i < 60; i++) step(); LOG("frozen follower, chained %d: moved %.0f in a second", ch, G.b[1].s - s0); }
        fresh(); for (int i = 0; i < 2; i++) G.b.push_back(mkBalloon(B_GREEN, MOD_CHAIN, 0, 300 - i * 40.f)); step(); for (int i = 0; i < 2; i++) hitB(i, ice, -1); { float s0 = G.b[1].s; for (int i = 0; i < 60; i++) step(); LOG("whole chain frozen: moved %.0f in a second", G.b[1].s - s0); }
        fresh(); G.b.push_back(mkBalloon(B_PINK, MOD_BLOAT, 0, 300)); G.b.push_back(mkBalloon(B_PINK, 0, 0, 340)); G.b.push_back(mkBalloon(B_PINK, 0, 0, 500)); step(); hurt(0, 3, -1); LOG("bloated after 3 hits: type %d hp %.0f", G.b[0].type, G.b[0].hp); hurt(0, 1, -1); for (int i = 0; i < 10; i++) step(); LOG("after the 4th: itself %d, neighbor %d, far one %d (pink is %d)", G.b[0].type, G.b[1].type, G.b[2].type, B_PINK);
        fresh(); for (int k = 0; k < 2; k++) { G.b.push_back(mkBalloon(B_GREEN, MOD_GILD, 0, G.path[0].len * (k ? 0.8f : 0.1f))); double c = G.cash; hurt(k, 1, -1); LOG("gold at %d%%: +%.0f", k ? 80 : 10, G.cash - c); }
        fresh(); for (int i = 0; i < 3; i++) G.b.push_back(mkBalloon(B_GREEN, i < 2 ? MOD_WRATH : 0, 0, 300 - i * 30.f)); hurt(0, 1, -1); LOG("rage: popped %.1f, other wrathful %.1f, plain %.1f", G.b[0].rageT, G.b[1].rageT, G.b[2].rageT);
        int ti = placeTower(T_DART, 225, 250); fresh(); G.b.push_back(mkBalloon(B_GREEN, MOD_CURSE, 0, 300)); if (ti >= 0) { hurt(0, 1, ti); LOG("curse on the tower: %.1f s, safe for %.1f s", G.tw[ti].curse, G.tw[ti].curseCd); } }
    // the late game: its beasts and bosses up close, then a round with legends on the map
    sheet(0x5C5444); { static const int lt[] = {B_EEL, B_LANTERN, B_DIGGER, B_BREATH}; for (int i = 0; i < 4; i++) { { Push p(at(330 + (i & 1) * 620.f, 170 + (i / 2) * 350.f, 0, 1.75f)); drawBalloon(lt[i], 0, BD[lt[i]].r, 1, 2.2f); } text(330 + (i & 1) * 620.f, 320 + (i / 2) * 350.f, BD[lt[i]].name, 18, K(0xFFFFFF), 0, 1.3f, 2); } } snap("late");
    sheet(0x5C5444); for (int i = 0; i < 2; i++) { { Push p(at(360 + i * 580.f, 330, 0, 2.1f)); drawBalloon(B_KNOT, 0, BD[B_KNOT].r, 1, 2.2f, 1, i ? 1 : 4); } text(360 + i * 580.f, 600, i ? "The last quarter" : BD[B_KNOT].name, 18, K(0xFFFFFF), 0, 1.3f, 2); } snap("knot");
    for (int d = 0; d < NDIFF; d++) {  // what each difficulty changes
        startGame(0, d); int n[2] = {0, 0}; for (int e = 0; e < 2; e++) { G.round = e ? 10 : 40; for (int i = 0; i < 1000; i++) n[e] += extraMod(B_PINK, 0) != 0; }
        G.cash = 9999; G.round = 40; G.lives = 5; int k = placeTower(T_FRUIT, 480, 150); if (k >= 0) { G.tw[k].up[1] = 2; refreshStats(); } endRound(); LOG("%s: %d of 1000 get something extra (%d before round 20), whale %.0f, 5 lives become %d", DD[d].name, n[0], n[1], hpOf(B_WHALE, 0), G.lives);
    }
    { std::string keep = g_dir; g_dir = "obj\\savetest_"; auto clear = []() { memset(g_best, 0, sizeof g_best); memset(g_medal, 0, sizeof g_medal); }; for (int d = 0; d < NDIFF; d++) { g_best[2][d] = 10 + d; g_medal[2][d] = d & 1; } saveSettings(); clear(); loadSettings(); int ok = 0; for (int d = 0; d < NDIFF; d++) ok += g_best[2][d] == 10 + d && g_medal[2][d] == ((d & 1) != 0); LOG("records kept: %d of %d", ok, NDIFF); clear(); DeleteFileA("obj\\savetest_grimtroop.cfg"); g_dir = keep; }
    g_scr = SC_MAPS; g_pickDiff = NDIFF - 1; for (int d = 0; d < NDIFF; d++) g_medal[0][d] = true; frame(); snap("maps_last"); g_pickDiff = 0; memset(g_medal, 0, sizeof g_medal);
    startGame(0, 0); G.cash = 999999; G.round = 72; g_scr = SC_PLAY; { static const int lp[][3] = {{T_TITAN, 390, 300}, {T_CANNON, 750, 330}, {T_MAGE, 400, 420}, {T_RANG, 260, 480}, {T_SNOW, 340, 480}, {T_TACK, 560, 290}, {T_DART, 390, 500}, {T_DRUMS, 560, 480}}; int made = 0; for (auto& q : lp) { int k = placeTower(q[0], (float)q[1], (float)q[2]); if (k < 0) continue; for (int i = 0; i < 4; i++) buyUp(k, 0); for (int i = 0; i < 2; i++) buyUp(k, 1); made += buyLegend(k); if (q[0] == T_DART) { int k2 = placeTower(T_DART, 600, 420); if (k2 >= 0) { for (int i = 0; i < 4; i++) buyUp(k2, 0); LOG("second dart legend refused: %d", !buyLegend(k2)); } } } LOG("legends made: %d of 8", made); g_sel = 0; }
    startRound(); G.q.clear(); G.qi = 0; { static const int bt2[][2] = {{B_LANTERN, 560}, {B_WHALE, 640}, {B_CLAY, 500}, {B_CLAY, 470}, {B_STRIPED, 440}, {B_EEL, 860}, {B_EEL, 260}, {B_CLAY, 610}, {B_CLAY, 690}}; for (auto& q : bt2) G.b.push_back(mkBalloon(q[0], 0, 0, (float)q[1])); for (auto& b : G.b) { b.hp *= 40; b.maxHp *= 40; } } G.b[6].bcd = 0.01f; for (int i = 0; i < 50; i++) step(); frame(); snap("late_play"); { int sh = 0, hid = 0; for (auto& b : G.b) { sh += b.shade; hid += b.type == B_EEL && b.hidden; } LOG("late: %d of %d shaded, eels under the path %d", sh, (int)G.b.size(), hid); }
    { float a = 0, b = 0; startGame(0, 0); G.active = true; G.b.push_back(mkBalloon(B_LANTERN, 0, 0, 300)); G.b.push_back(mkBalloon(B_WHALE, 0, 0, 380)); G.b.push_back(mkBalloon(B_WHALE, 0, 0, 900)); step(); hurt(1, 100, -1); hurt(2, 100, -1); a = G.b[1].maxHp - G.b[1].hp; b = G.b[2].maxHp - G.b[2].hp; LOG("100 damage: %.0f in the light, %.0f outside", a, b); hurt(0, 100, -1); LOG("the lantern itself: %.0f", G.b[0].maxHp - G.b[0].hp); }
    { std::string keep = g_dir; g_dir = "obj\\savetest_"; startGame(1, 3); G.cash = 99999; int k = placeTower(T_CANNON, 640, 300); if (k >= 0) { for (int i = 0; i < 4; i++) buyUp(k, 0); buyLegend(k); G.tw[k].tgt = 2; } G.round = 64; saveGame(); bool ok = k >= 0 && loadGame(); LOG("save and load: %s, difficulty %d, legend %d, aim %d", ok ? "ok" : "FAILED", G.diff, ok ? (int)G.tw[0].legend : -1, ok ? G.tw[0].tgt : -1); DeleteFileA("obj\\savetest_grimtroop.sav"); g_hasSave = false; g_dir = keep; } g_sel = -1;
    for (int n = 1; n <= 200; n++) { auto q = buildRound(n); int bad = 0; for (auto& w : q) bad += (w.mods & ~7) && isBlimp(w.type); if (q.empty() || bad) LOG("ROUND %d IS WRONG: %d spawns, %d beasts with small modifiers", n, (int)q.size(), bad); } LOG("rounds 1 to 200 read");
    g_scr = SC_TITLE; sheet(0xFFF0E0); text(30, 30, "ABCDEFGHIJKLMNOPQRSTUVWXYZ", 34, BROWN, -1, 1.2f); text(30, 90, "abcdefghijklmnopqrstuvwxyz", 34, BROWN, -1, 1.2f); text(30, 160, "0123456789 .,!?:'\"-+/()%$*=<>", 34, BROWN, -1, 1.2f); text(30, 230, "The quick brown fox jumps over the lazy dog. Sphinx of black quartz, judge my vow!", 14, BROWN); text(30, 262, "The quick brown fox jumps over the lazy dog. Sphinx of black quartz, judge my vow!", 10.5f, BROWN); text(30, 300, "Rootcarve 128", 80, K(0xFFFFFF), -1, 1.6f, 6); snap("font"); }
    static const int upto[] = {12, 20, 26, 18, 27, 30}, bt[] = {0, 1, 3, 0, 3, 1}, extra[] = {9, 8, 10, 8, 9, 10};
    for (int m = 0; m < NMAPS; m++) if (part == 1 + m / 3) { g_headless = true; botPlay(B[bt[m]], m, 0, upto[m]); g_headless = false; G.over = false; G.lives = tmax(G.lives, 60); g_scr = SC_PLAY; g_place = g_sel = -1; g_wantTune = 0; if (!G.active) startRound(); for (int i = 0; i < extra[m] * 60 && G.active; i++) step(); if (m == 1) g_sel = 0; G.wonShown = true; if (m == 2) { IN.mx = 1050; IN.my = 300; } frame(); snap(fmt("map%d", m).c_str()); IN.mx = -400; if (m == 0) { g_place = T_CANNON; IN.mx = 400; IN.my = 270; frame(); snap("placing"); g_place = -1; IN.mx = -400; for (int i = 0; i < (int)G.tw.size(); i++) if (G.tw[i].type == T_HERO) g_sel = i; g_pause = true; frame(); snap("pause"); g_pause = false; g_sel = -1; G.over = true; frame(); frame(); snap("over"); } }
    if (part == 3) for (int k = 0; k < 8; k++) { static const int mp[] = {0, 2, 3, 1, 0, 1, 0, 1}; const int before = k == 7 ? 149 : 15 * k + 14; g_headless = true; botPlay(B[k == 1 || k > 3 ? 3 : k == 2 ? 1 : 0], mp[k], k > 3 ? 0 : 1, before); g_headless = false; G.over = false; G.active = false; G.b.clear(); G.pr.clear(); G.lives = 77; G.round = before; startRound(); G.cash = 5000; G.wonShown = true; g_scr = SC_PLAY; for (int i = 0; i < 60 * 13 && G.active; i++) { step(); bool any = false; for (auto& b : G.b) if (isBoss(b.type)) { any = true; if (b.hp < b.maxHp * 0.7f) i = 99999; } (void)any; } frame(); snap(fmt("boss%d", k).c_str()); }
    if (part == 3) { G.over = false; G.won = true; G.wonShown = false; frame(); snap("won"); }
    LOG("most shapes in one frame: %d of %d", g_primPeak, MAXP);
}

// ---------------------------------------------------------------- sound: numbers plus a picture of every spectrogram, since nobody can listen here
static void testSound(int part) {  // 0 and 1 the effects, 2 to 6 one tune each
    noDenormals();
    static const char* N[] = {"pop", "tink", "clay", "minnow", "whale", "scream", "horn", "vanish", "inhale", "skin", "bossdie", "leak", "lose", "win", "dart", "tacks", "rang", "cannon", "boom", "snow", "sap", "snipe", "boat", "plane", "magic", "zap", "fire", "spikes", "laser", "stomp", "sling", "horn blast", "rally", "level", "place", "upgrade", "sell", "click", "no", "start", "round", "shock", "puff", "bubble", "heal", "fuse", "gold", "burst", "rage", "chain", "curse", "dive", "dig", "breath", "legend", "knot"}; static_assert(sizeof N / sizeof *N == SFX_COUNT, "every sound needs a name here");
    g_songDirty = false; const int W = 1640, H = 960; std::vector<uint8_t> px(W * H * 4, 20); auto spec = [&](const std::vector<float>& s, int ox, int oy, int w, int h) {
        const int F = 1024; for (int x = 0; x < w - 4; x++) { size_t at = (size_t)((s.size() - F) * (double)x / (w - 4)); for (int y = 0; y < h - 4; y++) { float f = 60 * powf(200, 1 - (float)y / (h - 4)), c = 2 * cosf(TAU * f / SR), a = 0, b = 0; for (int i = 0; i < F; i++) { float n = s[at + i] * (0.5f - 0.5f * cosf(TAU * i / F)) + c * a - b; b = a; a = n; } float p = sqrtf(tmax(0.f, a * a + b * b - c * a * b)) / F * 4, v = tclamp((20 * log10f(p + 1e-6f) + 70) / 60, 0.f, 1.f); uint8_t* o = &px[((oy + y) * W + ox + x) * 4]; o[0] = (uint8_t)(255 * tclamp(v * 1.6f, 0.f, 1.f)); o[1] = (uint8_t)(255 * tclamp(v * 1.8f - 0.6f, 0.f, 1.f)); o[2] = (uint8_t)(255 * tclamp(0.25f + v * 0.5f - (v > 0.6f ? (v - 0.6f) : 0), 0.f, 1.f)); } } };
    if (part < 2) LOG("%-9s %6s %6s %7s %8s", "sound", "peak", "rms", "ms", "bright");
    for (int id = 0; id < SFX_COUNT; id++) if (part == id / 28) {
        a_vo.clear(); g_pend.clear(); memset(a_rv, 0, sizeof a_rv); memset(a_hall, 0, sizeof a_hall); memset(a_ap, 0, sizeof a_ap); g_volSfx = 0.8f; g_pan = 0; sfxVoices(id, 1); int n = SR * 2; std::vector<float> l(n), r(n); audioRender(l.data(), r.data(), n, false);
        float pk = 0; double e = 0, zc = 0; int last = 0; for (int i = 0; i < n; i++) { pk = tmax(pk, fabsf(l[i])); if (fabsf(l[i]) > 0.01f) last = i; } for (int i = 1; i <= last; i++) { e += l[i] * l[i]; zc += (l[i] > 0) != (l[i - 1] > 0); } LOG("%-9s %6.2f %6.3f %7.0f %6.0f Hz", N[id], pk, last ? sqrt(e / last) : 0, last * 1000.0 / SR, last ? zc / 2 / (last / (double)SR) : 0); spec(l, 4 + id % 10 * 163, 4 + id / 10 * 160, 160, 156);
    }
    if (part < 2) writePNG(fmt("test_results\\sounds%d.png", part).c_str(), px.data(), W, H);
    for (int t = 0; t < 5; t++) if (part == t + 2) {
        Song s; songLoad(s, t, 120, 0, 0); LOG("tune %d: %d steps, %d bars of chords x %d = %d %s", t, (int)s.mel.size(), (int)s.root.size(), s.bar, (int)s.root.size() * s.bar, s.mel.size() == s.root.size() * s.bar ? "ok" : "MISMATCH");
        int clash = 0, tot = 0; for (size_t i = 0; i < s.mel.size(); i++) if (s.mel[i] >= 0 && i % s.bar == 0) { int rt = s.root[i / s.bar % s.root.size()], d = ((s.mel[i] - rt) % 12 + 12) % 12, th = s.minor[i / s.bar % s.root.size()] ? 3 : 4; tot++; if (d != 0 && d != th && d != 7) clash++; } LOG("   downbeats off the chord: %d of %d", clash, tot);
        a_vo.clear(); g_busy = true; g_volMus = 0.5f; g_wantTune = t; { static const float bp[] = {84, 96, 92, 146, 72}; g_wantBpm = bp[t]; } g_wantLead = t % 3; g_wantKey = 0; g_songDirty = true; int n = SR * 34; std::vector<float> l(n), r(n); double t0 = nowSec(); size_t most = 0; for (int i = 0; i < n; i += 1024, most = tmax(most, a_vo.size())) audioRender(&l[i], &r[i], tmin(1024, n - i)); float pk = 0; double e = 0; for (float v : l) { pk = tmax(pk, fabsf(v)); e += v * v; } LOG("   peak %.2f rms %.3f, at most %d voices, %.1f s of one core for 34 s of music", pk, sqrt(e / n), (int)most, nowSec() - t0); spec(l, 4, 4, W - 8, 186);
        writePNG(fmt("test_results\\music%d.png", t).c_str(), px.data(), W, 194);
    }
}
static void runTests(const char* what) {
    // people use this PC while it tests: idle priority and at most half the threads, ten at most. Child processes inherit both.
    { SYSTEM_INFO si; GetSystemInfo(&si); int n = tclamp((int)si.dwNumberOfProcessors / 2, 1, 10); SetProcessAffinityMask(GetCurrentProcess(), ((DWORD_PTR)1 << n) - 1); SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); }
    if (strchr(what, '+')) {  // several at once: each test gets its own process, all started together
        char me[MAX_PATH]; GetModuleFileNameA(0, me, MAX_PATH); std::vector<HANDLE> hs; std::string w = what; size_t p = 0;
        while (p < w.size()) { size_t e = w.find('+', p); if (e == std::string::npos) e = w.size(); std::string c = fmt("\"%s\" --test %s", me, w.substr(p, e - p).c_str()); p = e + 1; STARTUPINFOA st = {sizeof st}; PROCESS_INFORMATION pi; if (CreateProcessA(0, &c[0], 0, 0, FALSE, IDLE_PRIORITY_CLASS, 0, 0, &st, &pi)) { CloseHandle(pi.hThread); hs.push_back(pi.hProcess); } }
        if (!hs.empty()) WaitForMultipleObjects((DWORD)hs.size(), hs.data(), TRUE, 300000); return;
    }
    CreateDirectoryA("test_results", 0); g_log = fopen(fmt("test_results\\log_%s.txt", what).c_str(), "w"); g_dir = "";
    double t0 = nowSec(); if (const char* p = strstr(what, "shots")) testShots(tclamp(p[5] - '0', 0, 3)); if (const char* p = strstr(what, "sound")) testSound(tclamp(p[5] - '0', 0, 6)); if (strstr(what, "balance")) testBalance(); LOG("done in %.1f s", nowSec() - t0); if (g_log) fclose(g_log);
}

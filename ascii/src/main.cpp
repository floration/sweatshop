// ascii: a 1-bit, mostly-text idle MMO-lite. Local single player for now.
// Raw C++17 + Vulkan (loaded at runtime) + Win32. No external libraries.
#include "base.h"
#include "gfx.h"
#include "game.h"
#include "audio.h"
#include "ui.h"
#include "editor.h"
#include "vk.h"

static bool g_quit = false, g_resized = false, g_fullscreen = false;
static WINDOWPLACEMENT g_wp = { sizeof g_wp };

static void mouseTo(LPARAM lp) {
    int wx = (short)LOWORD(lp), wy = (short)HIWORD(lp);
    g_in.mx = (int)floorf((wx - V.vpx) / V.vps); g_in.my = (int)floorf((wy - V.vpy) / V.vps);
}
static void toggleFullscreen(HWND h) {
    DWORD style = GetWindowLong(h, GWL_STYLE);
    if (!g_fullscreen) {
        MONITORINFO mi = { sizeof mi };
        if (GetWindowPlacement(h, &g_wp) && GetMonitorInfo(MonitorFromWindow(h, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            SetWindowLong(h, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
            SetWindowPos(h, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        }
    } else {
        SetWindowLong(h, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(h, &g_wp);
        SetWindowPos(h, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
    g_fullscreen = !g_fullscreen; g_resized = true;
}

static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_resized = true; return 0;
    case WM_MOUSEMOVE: mouseTo(lp); return 0;
    case WM_LBUTTONDOWN: mouseTo(lp); g_in.click = true; g_in.ldown = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: g_in.ldown = false; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: mouseTo(lp); g_in.rclick = true; return 0;
    case WM_MOUSEWHEEL: g_in.wheel += GET_WHEEL_DELTA_WPARAM(wp) > 0 ? 1 : -1; return 0;
    case WM_CHAR: if (wp >= 32 && wp < 127) g_in.chars += (char)wp; return 0;
    case WM_KEYDOWN:
        if (wp == VK_F11) { toggleFullscreen(h); return 0; }
        g_in.shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
        g_in.keys.push_back((int)wp); return 0;
    case WM_SYSKEYDOWN:
        if (wp == VK_RETURN) { toggleFullscreen(h); return 0; }
        break;
    case WM_ERASEBKGND: return 1;
    }
    return DefWindowProcW(h, m, wp, lp);
}

static std::string exeDir() {
    char p[MAX_PATH]; GetModuleFileNameA(0, p, MAX_PATH); std::string s = p; size_t k = s.find_last_of("\\/"); return k == std::string::npos ? "" : s.substr(0, k + 1);
}

// ---- --shots: scripted run with a fake clock; renders PNGs into test_results\ without opening a window ----
static void shot(const char* name) {
    drawAll();
    std::string p = std::string("test_results\\") + name + ".png"; writePNG(p.c_str()); LOG("shot %s", p.c_str());
}
static int firstRevealedNeighbor(bool wantExit) {
    Sector& S = curSec(); SectorProg& P = curProg();
    for (int e = 0; e < S.ne; e++) {
        if (!edgeRevealed(P, e)) continue;
        int o = S.ea[e] == st.node ? S.eb[e] : S.eb[e] == st.node ? S.ea[e] : -1;
        if (o < 0) continue;
        if ((S.n[o].kind == NK_EXIT) == wantExit && S.n[o].kind != NK_TOWN) return o;
    }
    return -1;
}
static void hoverNode(int i) { int x, y; nodePix(curSec().n[i], x, y); g_in.mx = g_mapAX + (x - g_mapAX) * g_mapZ; g_in.my = g_mapAY + (y - g_mapAY) * g_mapZ; }
// every baked frame, numbered, for picking styles
static void frameShowcase() {
    for (int page = 0; page * 60 < FRAME_N; page++) {
        for (int i = 0; i < W * H; i++) FB[i] = C_BG;
        for (int k = 0; k < 60 && page * 60 + k < FRAME_N; k++) {
            int f = page * 60 + k, gx = (k % 10) * 64, gy = (k / 10) * 60;
            if (!frame9(f, gx + 2, gy + 2, 60, 44, C_HI)) box(gx + 2, gy + 2, 60, 44, C_RED);
            text(gx + 4, gy + 47, fmt("%d c%d", f, FRAMES[f].c), C_YEL);
        }
        writePNG(fmt("test_results\\frames_p%d.png", page + 1).c_str(), 0, 0, W, H, 2);
    }
    // font sheet: every printable character, then a sample sentence, zoomed so each pixel reads
    for (int i = 0; i < W * H; i++) FB[i] = C_BG;
    { std::string all; for (int c = 32; c < 127; c++) all += (char)c;
      for (int r = 0; r < 4; r++) text(4, 4 + r * LH, all.substr(r * 24, 24), C_HI);
      text(4, 4 + 5 * LH, "The quick brown fox jumps over the lazy dog. 0123456789", C_TXT);
      text(4, 4 + 6 * LH, "HUNT GATHER EXPLORE  bag skills equip stats", C_YEL);
      writePNG("test_results\\font.png", 0, 0, 320, 90, 4); }
    { fill(0, 0, 600, 200, C_BG);   // every baked plant/rock, labelled with index and kind
      for (int i = 0; i < PLANT_N; i++) { int cx = 20 + (i % 16) * 36, by = 50 + (i / 16) * 48; plant(i, cx, by, PLANTS[i].kind == PK_ROCK || PLANTS[i].kind == PK_BOULDER ? C_DIM : C_GRN); text(cx - 14, by + 2, fmt("%d%c", i, "rsptbg"[PLANTS[i].kind]), C_TXT); }
      quantizeFB(); writePNG("test_results\\plants_baked.png", 0, 0, 600, 200, 2); }
    // sprites, numbered: 20 per row, 10 rows per page; small 8px version next to each
    for (int page = 0; page * 200 < SPR_N; page++) {
        for (int i = 0; i < W * H; i++) FB[i] = C_BG;
        for (int k = 0; k < 200 && page * 200 + k < SPR_N; k++) {
            int t = page * 200 + k, gx = (k % 20) * 32, gy = (k / 20) * 36;
            sprite(t, gx + 2, gy + 2, C_HI); sprite(t, gx + 20, gy + 6, C_GRN, true);
            text(gx + 4, gy + 24, fmt("%d", t), C_YEL);
        }
        writePNG(fmt("test_results\\sprites_p%d.png", page + 1).c_str(), 0, 0, W, H, 2);
        for (int q = 0; q < 4; q++) writePNG(fmt("test_results\\sprites_p%d_%c.png", page + 1, 'a' + q).c_str(), (q & 1) * 320, (q >> 1) * 180, 320, 180, 4);
    }
}
// every pattern, numbered (each shown as a 2x2 tiling so seams show)
static void patShowcase() {
    for (int page = 0; page * 60 < PAT_N; page++) {
        for (int i = 0; i < W * H; i++) FB[i] = C_BG;
        for (int k = 0; k < 60 && page * 60 + k < PAT_N; k++) {
            int t = page * 60 + k, gx = (k % 12) * 53 + 2, gy = (k / 12) * 72 + 2;
            fill(gx, gy, 32, 32, C_FRAME); patFill(t, gx, gy, 32, 32, C_HI);
            text(gx, gy + 36, fmt("%d", t), C_YEL);
        }
        writePNG(fmt("test_results\\pat_p%d.png", page + 1).c_str(), 0, 0, W, H, 2);
    }
}
// every effect tile, plus the three interference frames side by side
static void fxShowcase() {
    for (int i = 0; i < W * H; i++) FB[i] = C_BG;
    int x = 4, y = 4, rowH = 0;
    for (int i = 0; i < FX_N; i++) {
        if (x + fxW(i) > W) { x = 4; y += rowH + 14; rowH = 0; }
        fxDraw(i, x, y, C_HI); text(x, y + fxH(i) + 2, fmt("%d", i), C_YEL);
        x += fxW(i) + 8; rowH = tmax(rowH, fxH(i));
    }
    writePNG("test_results\\fx_all.png", 0, 0, W, H, 2);
}
// every iso tile, numbered
static void isoShowcase() {
    for (int page = 0; page * 160 < ISO_N; page++) {
        for (int i = 0; i < W * H; i++) FB[i] = C_BG;
        for (int k = 0; k < 160 && page * 160 + k < ISO_N; k++) {
            int t = page * 160 + k, gx = (k % 20) * 32, gy = (k / 20) * 45;
            isoTile(t, gx, gy, C_HI, C_FRAME);
            text(gx + 2, gy + 34, fmt("%d", t), C_YEL);
        }
        writePNG(fmt("test_results\\iso_p%d.png", page + 1).c_str(), 0, 0, W, H, 2);
    }
}
// every creature with its name, grouped by node kind (red = only at node level 4+)
static void bestiaryShot() {
    {   // every creature needs a loot table
        int missing = 0, total = 0;
        for (int k = 0; k < NK_N; k++) for (int b = 0; b < 2; b++) {
            const Creature* c = b ? CREATURES[k].big : CREATURES[k].small;
            for (int i = 0; i < crCount(c); i++) { total++; if (!lootOf(c[i].name)) { missing++; LOG("no loot table for '%s'", c[i].name); } }
        }
        LOG("loot check: %d creature slots, %d missing tables, %d tables, %d items", total, missing, (int)LOOT.size(), (int)IT.size());
    }
    for (int big = 0; big < 2; big++) {
        for (int i = 0; i < W * H; i++) FB[i] = C_BG;
        int row = 0;
        for (int k = 0; k < NK_N; k++) {
            const Creature* L = big ? CREATURES[k].big : CREATURES[k].small;
            if (!L[0].name) continue;
            int y = 2 + row * 50; text(4, y, KD[k].name, KD[k].col);
            for (int c = 0; c < crCount(L); c++) {
                int x = 4 + c * 53; u32 col = big ? C_RED : C_HI;
                sprite(L[c].spr, x + 18, y + 12, col);
                textC(x + 26, y + 31, fitText(L[c].name, 52), col);
            }
            row++;
        }
        writePNG(big ? "test_results\\bestiary_big.png" : "test_results\\bestiary_small.png", 0, 0, W, H, 2);
    }
    // how many big beasts live in the first sectors east of the start
    for (int sx = 4; sx < 8; sx++) { Sector& S = sector(sx, 4); int big = 0, all = 0; for (int i = 0; i < S.nn; i++) if (const Creature* c = nodeCreature(sx, 4, i)) { all++; for (int b = 0; b < CR_MAX; b++) if (c == &CREATURES[S.n[i].kind].big[b]) big++; } LOG("sector %s lv %d: %d creatures, %d big", secCode(sx, 4).c_str(), S.level, all, big); }
}
static void runShots() {
    CreateDirectoryA("test_results", 0);
    frameShowcase();
    isoShowcase();
    patShowcase();
    fxShowcase();
    g_now = 1.0e9;
    newGame();
    // spend the starting points like a sling user would: dex for hit and ranged atk, then agi, vit, luk
    { int plan[STAT_N] = { 0, 40, 30, 20, 0, 10 }; for (int s = 0; s < STAT_N; s++) for (int k = 0; k < plan[s]; k++) raiseStat(s); st.hp = hpMax(); st.mp = mpMax(); }
    LOG("combat stats: hp %d sp %d, atk %d+%d (%s), matk %d~%d, hit %d, flee %d, crit %d, aspd %d (%.2f/s), def %d+%d~%d",
        (int)hpMax(), (int)mpMax(), statusAtk() + strBonus(), weaponAtk(), WT_NAME[weaponType()], matkMin(), matkMax(), hitStat(), fleeStat(), critStat(), aspdStat(), attacksPerSec(), playerHardDef(), softDefMin(), softDefMax());
    for (int lv : { 1, 3, 6, 10 }) {
        static const Creature dummy = { "rat", 0 };
        Foe f = makeFoe(&dummy, false, lv), b = makeFoe(&dummy, true, lv);
        LOG("  lv %d foe: %s | big: hp %d atk %d-%d | your dps vs it %.1f, vs big %.1f", lv, foeStatText(f).c_str(), b.mx, b.atkMin, b.atkMax, expectedDps(f), expectedDps(b));
    }
    bestiaryShot();
    LOG("starting weapon: %s (%s), weapon atk %d; bag: blade %d, falchion %d, sling %d", IT[st.equip[S_WEAPON]].name.c_str(), WT_NAME[weaponType()], weaponAtk(), st.inv[itemId("blade")], st.inv[itemId("falchion")], st.inv[itemId("sling")]);
    g_in.mx = -100; g_in.my = -100;
    shot("01_town");
    int to = firstRevealedNeighbor(false);
    LOG("town node %d, neighbour %d, sector %s, %d nodes %d edges", st.node, to, curSec().name, curSec().nn, curSec().ne);
    if (to >= 0) {
        startTravel(to); g_now += 0.5; shot("02_walking");
        LOG("walking to node %d: reveals %d, %.1fs", to, (int)travelReveals(), st.travEnd - st.travStart);
        if (travelReveals()) { g_now = st.travEnd - 0.6; shot("02b_reveal"); writePNG("test_results\\zoom_reveal.png", LAY_MX, 4, LAY_MW, LAY_MAPH, 2); }
        g_now = st.travEnd + 0.01; updateGame();
    }
    LOG("now at node %d kind %s", st.node, KD[curNode().kind].name);
    {   // multi-stop walking: click a place two or more stops away, through places already visited
        SectorProg& P = curProg(); auto er0 = P.edgeRevealed; auto nv0 = P.nodeVisited;
        for (int e = 0; e < curSec().ne; e++) P.edgeRevealed |= 1ull << e;   // pretend the whole sector is known, for the test
        for (int i = 0; i < curSec().nn; i++) if (i != 5 && curSec().n[i].kind != NK_EXIT) P.nodeVisited |= 1u << i;   // all but one place visited
        int home = st.node, dst = -1, rt[MAXN], rn = 0;
        for (int i = 0; i < curSec().nn; i++) { int n; if (nodeSeen(curSec(), curProg(), i) && curSec().n[i].kind != NK_EXIT && (n = findRoute(st.node, i, rt)) >= 2 && n > rn) { rn = n; dst = i; } }
        if (dst >= 0) {
            startTravel(dst); g_now += 0.3;
            for (int k = 0; k < 12 && st.traveling; k++) { if (k == 0) { hoverNode(dst); drawAll(); writePNG("test_results\\zoom_route.png", LAY_MX, 4, LAY_MW, LAY_MAPH, 2); } g_now = st.travEnd + 0.01; updateGame(); }
            int got = st.node;
            startTravel(home); for (int k = 0; k < 12 && st.traveling; k++) { g_now = st.travEnd + 0.01; updateGame(); }
            LOG("route: %d stops to node %d, arrived at %d; back home %d (%s)", rn, dst, got, st.node, st.node == home && got == dst ? "ok" : "FAIL");
        } else LOG("route: no place 2+ stops away to test");
        P.edgeRevealed = er0; P.nodeVisited = nv0;
        g_in.mx = g_in.my = -100;
    }
    {   // every node slot in the world must get a different name
        std::set<std::string> seen; int dup = 0, total = 0, adj = 0; std::string ex;
        for (int x = 0; x < WORLD; x++) for (int y = 0; y < WORLD; y++) { Sector& S = sector(x, y); for (int i = 0; i < S.nn; i++) {
            std::string nm = nodeName(x, y, i, KD[S.n[i].kind].name); total++; if (!seen.insert(nm).second) dup++;
            if (g_nameIdx[x][y][i] >= NAME_NOUN_N) adj++;
            if (x == 2 && i < 6) ex += nm + ", "; } }
        LOG("node names: %d places, %d duplicates, %d with an adjective; here: %s; e.g. %s", total, dup, adj, nodeName(st.sx, st.sy, st.node, KD[curNode().kind].name).c_str(), ex.c_str());
    }
    // make sure points are spent on something this node offers
    memset(st.alloc, 0, sizeof st.alloc);
    for (int a = 0, left = focusMax(); a < ACT_N && left > 0; a++) if (KD[curNode().kind].rich[a] > 0) { int p = a == HUNT ? 2 : 1; st.alloc[a] = tmin(p, left); left -= st.alloc[a]; }
    std::string why; LOG("can start: %d %s", canStartRun(&why), why.c_str());
    toggleRun();
    {
        std::string plan; for (auto& e : g_run.ev) plan += fmt("%s%s(%d foes, %d reps) ", ACT_NAME[e.act], e.ambush ? "+ambush" : "", e.nfoe, e.reps);
        LOG("run scene: %d stops: %s est %.1fs", (int)g_run.ev.size(), plan.c_str(), st.runEnd - st.runStart);
    }
    // scene frames through the run: walking, fighting, working
    // (stepped at 30 fps so the arena's motion runs as it would live; arena frames saved every 0.3s)
    {
        int arenaShots = 0; double nextArena = 0;
        for (int k = 0; k < 6; k++) {
            double until = g_now + (k == 0 ? 1.0 : 1.9);
            while (g_now < until) {
                g_now = tmin(until, g_now + 1.0 / 30); updateGame(); g_in.mx = -100; drawAll();
                if (arenaShots < 8 && arenaActive(g_run, g_now) && g_now >= nextArena) {
                    writePNG(fmt("test_results\\zoom_arena%d.png", arenaShots).c_str(), LAY_MX, 4, LAY_MW, LAY_MAPH, 2);
                    LOG("arena frame %d: beat %d/%d hp %d", arenaShots, g_run.ev[g_run.cur].bi, (int)g_run.ev[g_run.cur].beats.size(), (int)st.hp);
                    arenaShots++; nextArena = g_now + 0.3;
                }
            }
            writePNG(fmt("test_results\\zoom_run%d.png", k).c_str(), LAY_MX, 4, LAY_MW, LAY_MAPH, 2);
            LOG("run frame %d: stop %d/%d phase %d hp %d kills %d finds %d", k, g_run.cur + 1, (int)g_run.ev.size(), g_run.phase, (int)st.hp, g_run.kills, g_run.finds);
        }
    }
    g_in.mx = 438; g_in.my = 381; shot("03_running");
    g_in.mx = 508; g_in.my = 376; shot("03b_hunt_loot"); g_in.mx = 438; g_in.my = 381;
    for (int i = 0; i < 12; i++) { g_now = tmax(g_now, st.runEnd) + 0.01; updateGame(); g_now += 5; chatSim(); }
    LOG("after runs: hp %d/%d, total runs %d, level %d", (int)st.hp, (int)hpMax(), st.totalRuns, st.level);
    for (size_t i = g_log.size() > 16 ? g_log.size() - 16 : 0; i < g_log.size(); i++) LOG("  game log: %s", g_log[i].s.c_str());
    // exploring: a few runs of nothing but explore at this node, then count what turned up
    if (KD[curNode().kind].rich[EXPLORE] > 0) {
        size_t log0 = g_log.size();
        for (int r = 0; r < 8; r++) {
            st.hp = hpMax(); st.mp = mpMax(); memset(st.alloc, 0, sizeof st.alloc); st.alloc[EXPLORE] = 1;
            startRun(g_now); double t0 = g_now;
            while (st.running && g_now < t0 + 120) { g_now += 0.25; updateGame(); }
        }
        NodePool P = nodePool(st.sx, st.sy, st.node); int seen = 0; for (int q = 0; q < P.ne; q++) seen += mobSeen(st.sx, st.sy, st.node, q);
        auto gf = nodeFinds(st.sx, st.sy, st.node, GATHER); int gfound = 0; for (int q = 0; q < (int)gf.size(); q++) gfound += isFound(st.sx, st.sy, st.node, GATHER, q);
        int lr = 0; for (int id : nodeLore(st.sx, st.sy, st.node)) lr += loreRead(id);
        LOG("explore x8 at %s: creatures %d/%d, gather %d/%d, lore %d/%d, dungeon %d (has %d)", KD[curNode().kind].name, seen, P.ne, gfound, (int)gf.size(), lr, (int)nodeLore(st.sx, st.sy, st.node).size(), dungeonFound(st.sx, st.sy, st.node), nodeHasDungeon(st.sx, st.sy, st.node));
        for (size_t i = log0; i < g_log.size(); i++) if (g_log[i].s.find("explor") != std::string::npos || g_log[i].s.find("lore") != std::string::npos || g_log[i].s.find("dungeon") != std::string::npos) LOG("  game log: %s", g_log[i].s.c_str());
        g_in.mx = -100; g_in.my = -100; drawAll(); writePNG("test_results\\zoom_explored.png", LAY_MX, LAY_NY, LAY_MW, H - 4 - LAY_NY, 2);
    }
    // the world editor: open it on this sector, make it hand-made, save, and read the file back
    {
        g_worldPath = "test_results\\world_test.txt";
        edOpen(); Sector& S = sector(g_edSX, g_edSY);
        g_edSel = 0; g_nodeNameOv[g_edSX][g_edSY][0] = "Pond of Testing"; edTouch();
        int nx = 270 + 8 + 8 + (int)(S.n[1].x * 664), ny = 4 + 30 + (int)(S.n[1].y * 664);
        g_in.mx = nx; g_in.my = ny; drawAll(); shot("10_editor");
        g_in.mx = -100; g_in.my = -100;
        // the look tab: a few overrides, then the colour picker
        S.look[LK_MPAT] = 37; S.look[LK_MCOL] = 44; S.look[LK_THEME] = 3; S.look[LK_RCOL] = 53; S.look[LK_RPLANT] = 15; S.look[LK_WCOL] = 2; edTouch();
        g_edTab = 1; drawAll(); shot("10b_editor_look");
        g_edPick = LK_RPLANT; drawAll(); shot("10c_editor_pick"); g_edPick = -1; g_edTab = 0;
        edSave();
        std::string before = worldToText(), txt, err; readWholeFile(g_worldPath, txt);
        int n = worldFromText(txt, err); std::string after = worldToText();
        LOG("editor: wrote %d bytes, read back %d sectors%s, round trip %s", (int)txt.size(), n, err.empty() ? "" : (" (" + err + ")").c_str(), before == after ? "identical" : "DIFFERENT");
        g_edUnsaved = false; edClose();
        LOG("editor closed: at %s node %d of %d", secCode(st.sx, st.sy).c_str(), st.node, curSec().nn);
        g_handmade[st.sx][st.sy] = false;
        for (int k = 0; k < LK_N; k++) curSec().look[k] = -1;
    }
    // a run far beyond you: a level 1 wanderer at a lv 9 den should fail
    {
        State keepSt = st; RunScene keepRun = g_run;
        Sector& S = curSec(); int keepLv = 0; int ni = -1;
        for (int i = 0; i < S.nn; i++) if (nodeCreature(st.sx, st.sy, i)) { ni = i; break; }
        if (ni >= 0) {
            Node& nn = S.n[ni]; keepLv = nn.level; nn.level = 9; st.node = ni; st.level = 1; st.hp = hpMax();
            memset(st.alloc, 0, sizeof st.alloc); st.alloc[HUNT] = 3; st.repeat = 1;
            startRun(g_now); double t0 = g_now;
            while (st.running && g_now < t0 + 120) { g_now += 0.25; updateGame(); }
            LOG("hard run: failed %d, hp %d, kills %d, stops reached %d/%d", g_run.failed, (int)st.hp, g_run.kills, g_run.cur + 1, (int)g_run.ev.size());
            g_now = g_run.endT + 0.1; g_in.mx = -100; drawAll(); writePNG("test_results\\zoom_defeat.png", LAY_MX, 4, LAY_MW, LAY_MAPH, 2); shot("03d_defeat");
            nn.level = keepLv;
        }
        st = keepSt; g_run = keepRun; g_run.on = false;
    }
    // auto-explore: let it chart the start sector for a while
    {
        State keepSt = st; double keepNow = g_now;
        st.running = 0; st.traveling = 0; st.hp = hpMax(); toggleAuto();
        int ch0 = 0; for (int i = 0; i < curSec().nn; i++) ch0 += curProg().charted[i] >= 100;
        int moves = 0, lastNode = st.node; bool shotTaken = false;
        for (int s = 0; s < 3000 && st.autoEx; s++) {
            g_now += 1.0; updateGame(); chatSim();
            if (st.node != lastNode) { moves++; lastNode = st.node; }
            if (!shotTaken && st.traveling) { g_in.mx = -100; shot("03e_auto_walk"); shotTaken = true; }
        }
        int ch1 = 0; for (int i = 0; i < curSec().nn; i++) ch1 += curProg().charted[i] >= 100;
        LOG("auto: charted nodes %d -> %d of %d, %d moves, still on %d, level %d, runs %d, hp %d", ch0, ch1, curSec().nn, moves, st.autoEx, st.level, st.totalRuns, (int)st.hp);
        for (size_t i = g_log.size() > 6 ? g_log.size() - 6 : 0; i < g_log.size(); i++) LOG("  game log: %s", g_log[i].s.c_str());
        st = keepSt; g_now = keepNow; g_run.on = false; g_lastRegen = g_now;
    }
    g_in.mx = -100; g_in.my = -100; g_leftTab = 4;
    shot("04_after_runs");
    {   // the debug palette menu, then palette 2 in light and dark (restored afterwards; never saved)
        int p0 = g_palSel; bool l0 = g_light;
        g_dbgOpen = true; g_in.mx = DBG_X + 60; g_in.my = DBG_Y + 70; shot("09_debug_menu");
        g_dbgOpen = false; g_in.mx = g_in.my = -100;
        g_palSel = 1; g_light = true; applyMode(); shot("09b_palette2_light");
        g_light = false; applyMode(); shot("09c_palette2_dark");
        g_palSel = p0; g_light = l0; applyMode();
    }
    writePNG("test_results\\zoom_left.png", 0, 0, 328, 200, 2);
    { std::string miss; int nm = 0; for (size_t i = 0; i < IT.size(); i++) if (itemSprite((int)i) < 0) { miss += IT[i].name + ", "; nm++; } LOG("items without a sprite: %d: %s", nm, miss.c_str()); }
    g_in.mx = 132; g_in.my = 176; shot("04c_bag_hover"); writePNG("test_results\\zoom_bag.png", 0, 100, 640, 300, 2); g_in.mx = -100; g_in.my = -100;
    { int keep = g_leftTab; g_leftTab = 4; LOG("stat points before: %d (level %d)", st.statPts, st.level);
      raiseStat(STR); raiseStat(STR); raiseStat(VIT); raiseStat(AGI);
      st.hp = hpMax() * .7f; st.mp = mpMax() * .6f; g_in.mx = 60; g_in.my = 332; shot("04b_character"); writePNG("test_results\\zoom_character.png", 0, 0, 328, 560, 2); g_in.mx = -100; g_in.my = -100; g_leftTab = keep; st.hp = hpMax(); }
    writePNG("test_results\\zoom_map.png", LAY_MX, 4, LAY_MW, LAY_MAPH, 2);
    writePNG("test_results\\zoom_world.png", LAY_RX, 4, LAY_RW, 300, 2);
    writePNG("test_results\\zoom_node.png", LAY_MX, LAY_NY, LAY_MW, H - 4 - LAY_NY, 2);
    writePNG("test_results\\zoom_chat.png", LAY_RX, 308, LAY_RW, 408, 2);
    g_chatTab = 3; drawAll(); writePNG("test_results\\zoom_log.png", LAY_RX, 308, LAY_RW, 408, 2); g_chatTab = 0;
    { int hv = -1; for (int i = 0; i < curSec().nn; i++) if (i != st.node && (curProg().nodeVisited >> i & 1) && curSec().n[i].kind == NK_DEN) hv = i;
      if (hv < 0) for (int i = 0; i < curSec().nn; i++) if (i != st.node && (curProg().nodeVisited >> i & 1) && nodeHasActs(curSec().n[i])) hv = i;
      if (hv >= 0) { hoverNode(hv); drawAll(); writePNG("test_results\\zoom_node_hover.png", LAY_MX, LAY_NY, LAY_MW, H - 4 - LAY_NY, 2); } g_in.mx = -100; g_in.my = -100; }
    g_leftTab = 1; shot("05_gear");
    g_leftTab = 7; g_in.mx = 60; g_in.my = 150; shot("05f_tools"); writePNG("test_results\\zoom_tools.png", 0, 0, 328, 300, 2); g_in.mx = -100; g_in.my = -100;
    {   // talents, with a few levels in so the milestone roads show progress
        Skill keep[ACT_N]; for (int a = 0; a < ACT_N; a++) keep[a] = st.skill[a];
        st.skill[HUNT].level = 17; st.skill[GATHER].level = 9; st.skill[EXPLORE].level = 3;
        LOG("talent power: hunt %d gather %d explore %d", talentPower(HUNT), talentPower(GATHER), talentPower(EXPLORE));
        g_leftTab = 2; shot("05c_skills"); writePNG("test_results\\zoom_skills.png", 0, 0, 328, 720, 2);
        for (int a = 0; a < ACT_N; a++) st.skill[a] = keep[a];
    }
    {   // combat skills: a level 14 swordsman with a few points in the blade tree
        int lv0 = st.level; st.level = 14;
        st.cskill[0][0] = 3; st.cskill[0][1] = 1; st.cskill[0][2] = 2; st.cskill[0][3] = 1;
        LOG("combat skills: %d points left, block on whirling blade: '%s', thousand cuts: '%s', refund slash: %d",
            csPoints(), csBlock(0, 4).c_str(), csBlock(0, 5).c_str(), (int)csCanRefund(0, 0));
        g_leftTab = 8; g_csTree = 0; shot("05g_combat_skills"); writePNG("test_results\\zoom_combat_skills.png", 0, 0, 328, 720, 2);
        memset(st.cskill, 0, sizeof st.cskill); st.level = lv0;
    }
    { const auto& B = beasts(); LOG("bestiary: %d creatures", (int)B.size()); g_leftTab = 6; g_in.mx = 30; g_in.my = 134; shot("05e_bestiary"); writePNG("test_results\\zoom_bestiary.png", 0, 0, 328, 560, 2); g_in.mx = -100; g_in.my = -100; }
    g_leftTab = 0; g_bagCat = 3; shot("05d_bag_consumables"); writePNG("test_results\\zoom_bag_cons.png", 0, 80, 328, 300, 2);
    g_bagCat = 2; shot("05e_bag_cards"); g_bagCat = 0;
    g_in.mx = -100; g_in.my = -100;
    // back in town
    for (int i = 0; i < curSec().nn; i++) if (curSec().n[i].kind == NK_TOWN) st.node = i;
    st.running = 0; st.gold += 400;
    // chart the whole start sector, then cross into the next one
    for (int i = 0; i < curSec().nn; i++) { curProg().charted[i] = 100; curProg().nodeVisited |= 1u << i; revealPaths(st.sx, st.sy, i); }
    shot("07_charted");
    int ex = -1; for (int i = 0; i < curSec().nn; i++) if (curSec().n[i].kind == NK_EXIT && curSec().n[i].exitDir == 1) ex = i;
    if (ex >= 0) { st.node = ex; crossExit(); }
    g_leftTab = 2; useBuff(itemId("oil flask")); hoverNode(st.node);
    { Sector& S = curSec(); int cw = (LAY_RW - 40) / WORLD, wx = LAY_RX + 24 + st.sx * cw + cw / 2, wy = 36 + st.sy * 32 + 16; (void)S; g_in.mx = wx; g_in.my = wy; }
    shot("08_next_sector");
    LOG("sector %s %s lv %d, focus %d, gold %d, level %d", secCode(st.sx, st.sy).c_str(), curSec().name, curSec().level, focusMax(), st.gold, st.level);
    // sanity: every sector generates a connected graph with exits
    int bad = 0;
    for (int sy = 0; sy < WORLD; sy++) for (int sx = 0; sx < WORLD; sx++) {
        Sector& S = sector(sx, sy); std::vector<int> seen(S.nn, 0), q = { 0 }; seen[0] = 1;
        for (size_t k = 0; k < q.size(); k++) for (int e = 0; e < S.ne; e++) { int a = S.ea[e], b = S.eb[e]; if (a == q[k] && !seen[b]) { seen[b] = 1; q.push_back(b); } if (b == q[k] && !seen[a]) { seen[a] = 1; q.push_back(a); } }
        if ((int)q.size() != S.nn) { bad++; LOG("sector %s not connected (%d/%d)", secCode(sx, sy).c_str(), (int)q.size(), S.nn); }
    }
    LOG("sector graph check: %d bad of 64", bad);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    bool shots = cmd && strstr(cmd, "--shots");
    initColors(); initData();
    if (shots) {
        CreateDirectoryA("test_results", 0);
        g_logf = fopen("test_results\\log.txt", "w");
        loadAlkFont(); loadFont(); loadWorldAtStart(false); runShots();
        if (g_logf) fclose(g_logf);
        return 0;
    }
    SetProcessDPIAware();
    std::string dir = exeDir();
    g_savePath = dir + "ascii.sav";
    g_logf = fopen((dir + "ascii.log").c_str(), "w");
    loadAlkFont(); loadFont(); initAudio();
    g_worldPath = dir + "world.txt"; loadWorldAtStart(true);   // the hand-made world, before the save that lives in it
    g_now = wallSec();
    if (!loadGame()) newGame();

    WNDCLASSW wc = {}; wc.lpfnWndProc = WndProc; wc.hInstance = hi; wc.lpszClassName = L"ascii"; wc.hCursor = LoadCursor(0, IDC_ARROW);
    wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassW(&wc);
    RECT wa; SystemParametersInfo(SPI_GETWORKAREA, 0, &wa, 0);
    int scale = 1;
    for (int s = 4; s >= 1; s--) { RECT r = { 0, 0, W * s, H * s }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE); if (r.right - r.left <= wa.right - wa.left && r.bottom - r.top <= wa.bottom - wa.top) { scale = s; break; } }
    RECT r = { 0, 0, W * scale, H * scale }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    int ww = r.right - r.left, wh = r.bottom - r.top;
    HWND hwnd = CreateWindowW(L"ascii", L"ascii", WS_OVERLAPPEDWINDOW, wa.left + (wa.right - wa.left - ww) / 2, wa.top + (wa.bottom - wa.top - wh) / 2, ww, wh, 0, 0, hi, 0);
    ShowWindow(hwnd, SW_SHOW);
    // window borders cost one scale step (1080p: 2x windowed, 3x fullscreen), so start fullscreen when that's bigger
    if (GetSystemMetrics(SM_CXSCREEN) >= W * (scale + 1) && GetSystemMetrics(SM_CYSCREEN) >= H * (scale + 1)) toggleFullscreen(hwnd);
    if (!vkInit(hi, hwnd)) { MessageBoxA(hwnd, g_vkErr, "ascii: Vulkan failed", MB_ICONERROR); return 1; }

    double lastSave = g_now;
    while (!g_quit) {
        MSG msg;
        while (PeekMessageW(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
        if (g_quit) break;
        if (g_resized) { g_resized = false; vkRecreate(); }
        g_now = wallSec();
        updateGame();
        drawAll();
        if (IsIconic(hwnd)) { Sleep(50); continue; }
        vkPresentFrame();
        if (g_now - lastSave > 20) { saveGame(); lastSave = g_now; }
    }
    saveGame();
    if (V.dev) vkDeviceWaitIdle(V.dev);
    if (g_logf) fclose(g_logf);
    return 0;
}

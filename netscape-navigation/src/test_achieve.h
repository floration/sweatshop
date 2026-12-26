// test_achieve.h - part of the self test: achievements. Each one is earned by playing, and nothing else earns it; the popup and the
// window; saving; and the talk with Steam, with obj\fakesteam\steam_api64.dll (tools\fakesteam.cpp) in its place.
// It also writes what has to be typed into Steamworks: steam\achievements.txt and steam\icons.
#pragma once

static void achieveForget() { GS.ach.clear(); ACH.queue.clear(); ACH.since = 0; }

static void achieveTable() {
    for (int a = 0; a < ACH_COUNT; a++) {
        const AchRow& r = ACH_ROWS[a]; const str n = r.id; bool plain = n.compare(0, 4, "ACH_") == 0;
        for (char c : n) plain &= (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
        check(plain, "a name for Steam: " + n); check(ico98(r.game) != nullptr, "the icon of " + n);
        check(textW(UI(), r.how) < 376 && textW(UIB(), r.title) < 250, "the text fits: " + n); check(textW(UIB(), r.badge) <= 56, "the badge fits: " + n);
        for (int b = 0; b < a; b++) check(n != ACH_ROWS[b].id && strcmp(r.title, ACH_ROWS[b].title), "two are the same: " + n);
    }
}

// ---- Apple Eater: every level, and every number of apples after which one can turn around
static void achieveApple() {
    AppleWin* w = (AppleWin*)openGame("apple"); check(w != nullptr, "Apple Eater opens"); if (!w) return; const int lvl = GS.appleLvl; str who;
    for (int l = 1; l <= 9; l++) for (int n = 0; n <= APPLES; n++) {
        achieveForget(); GS.appleLvl = l; w->start(); int cap = 0;
        while (w->st == AS_PLAY && w->eaten < n && cap++ < 5000) w->step();
        if (n < APPLES) { w->want = -w->dir; w->step(); } else while (w->st == AS_PLAY && cap++ < 5000) w->step();
        check(w->st == AS_BITE && w->score == l * n, "the snake bites itself with " + num(n) + " apples");
        const bool a17 = achieved(ACH_APPLE_17), a153 = achieved(ACH_APPLE_153), a49 = achieved(ACH_APPLE_49);
        check(a17 == (l == 1 && n == 17) && a153 == (l == 9 && n == 17) && a49 == (l == 7 && n == 7), "level " + num(l) + " with " + num(n) + " apples earns the right thing");
        if (a17 || a153 || a49) who += "  level " + num(l) + ", " + num(n) + " apples: " + num(w->score);
    }
    LOGT("Apple Eater:%s", who.c_str()); GS.appleLvl = lvl; closeAll();
}

// ---- World Leaders: played with the keyboard
static void achieveLeaders() {
    achieveForget(); LeadersWin* w = (LeadersWin*)openGame("leaders"); check(w != nullptr, "World Leaders opens"); if (!w) return;
    auto wait = [&](auto until) { int n = 0; while (!until() && n++ < 4000) frames(1); return until(); };
    auto type_ = [&](int v) { IN_.ch = num(v); frames(1); key(VK_RETURN); frames(1); };
    auto mine = [&] { return w->turn == 0 && w->phase == LeadersWin::ASK; }; auto over = [&] { return w->phase == LeadersWin::WON; };
    auto hit = [&] {                                         // the numbers that hit him
        for (int i = 20; i < 88; i++) for (int j = 25; j < 170; j++) { WlShot s(w->city, 0, i, j); if (s.fly(w->city) == WL_MAN1) { type_(i); type_(j); return true; } }
        return false;
    };
    auto fresh = [&] { for (int i = 0; i < 20; i++) { w->round(); for (int a = 20; a < 88; a++) for (int v = 25; v < 170; v += 2) { WlShot s(w->city, 0, a, v); if (s.fly(w->city) == WL_MAN1) return; } } };
    // a miss, and then a hit: that is a win, but not with the first throw
    fresh(); type_(90); type_(0); check(achieveHas(ACH_WL_THREE_WINS) == 0, "nothing yet");
    if (w->city.man[0].there && wait(mine) && hit() && wait(over) && !w->winner) check(!achieved(ACH_WL_FIRST_THROW) && achieveHas(ACH_WL_THREE_WINS) == 1, "a second throw is not a first throw");
    achieveForget();
    fresh(); check(hit() && wait(over) && w->winner == 0, "one throw, one hit"); check(achieved(ACH_WL_FIRST_THROW) && achieveHas(ACH_WL_THREE_WINS) == 1, "the first throw counts");
    fresh(); check(hit() && wait(over), "a second win"); check(achieveHas(ACH_WL_THREE_WINS) == 2 && !achieved(ACH_WL_THREE_WINS), "two of three");
    showW<AchWin>(); frames(2); shot("achieve_some"); findW<AchWin>()->dead = true; frames(2); g_front = w; frames(1);
    // who runs away in the middle has to begin again
    fresh(); type_(90); type_(0); key(VK_F2); frames(2); check(achieveHas(ACH_WL_THREE_WINS) == 0, "running away ends the row");
    for (int i = 0; i < 3; i++) { check(!achieved(ACH_WL_THREE_WINS), "not before the third"); fresh(); check(hit() && wait(over), "win " + num(i + 1)); }
    check(achieved(ACH_WL_THREE_WINS), "three in a row"); closeAll();
}

// ---- Room: a minute and an hour, and only while the game runs
static void achieveRoom() {
    achieveForget(); RoomWin* w = (RoomWin*)openGame("room"); check(w != nullptr, "Room opens"); if (!w) return; while (!w->art->ok) Sleep(10);
    frames(4); key(VK_RETURN); frames(30); check(w->page == RoomWin::GAME && w->g, "in the room"); if (!w->g) return;
    // the clock itself, at a crooked frame rate: 3600 seconds have to be 3600 seconds
    { RoomGame g(&w->art->room); double real = 0; while (real < 3600) { const float dt = 1 / 143.9f; real += dt; g.step(dt); } LOGT("Room: an hour is %.1f s long", g.clock); check(fabs(g.clock - 3600) < 5, "an hour is an hour"); }
    int n = 0; while (!achieved(ACH_ROOM_MINUTE) && n++ < 3000) frames(1); check(w->g->clock >= 60 && w->g->clock < 60.2 && !achieved(ACH_ROOM_HOUR), "a minute");
    const double at = w->g->clock; w->paused = true; frames(60); check(w->g->clock == at, "a pause does not count"); w->paused = false;
    // whoever sits still for an hour gets a screen saver. That hour counts too
    const bool was = g_svTest; g_svTest = true; saverStart(saverNow()); const double c1 = w->g->clock; frames(60); check(SV.on && w->g->clock > c1 + 1.9, "it goes on behind a screen saver");
    IN_.mx += 40; frames(2); check(!SV.on, "the screen saver ends"); g_svTest = was;
    w->g->clock = 3599; frames(20); check(!achieved(ACH_ROOM_HOUR), "not a second too early"); frames(20); check(achieved(ACH_ROOM_HOUR), "an hour"); shot("achieve_hour"); closeAll();
}

// ---- Hateris: a piece that only lands earns nothing, a full row does
static void achieveHateris() {
    achieveForget(); GS.hateLines = 0; HaterisWin* w = showW<HaterisWin>(); frames(3);   // not from the desktop: its icon is only there after Binny was sick
    key(VK_RETURN); frames(2); key(VK_SPACE); frames(2); check(w->st == HaterisWin::PLAY && w->pit.pieces == 2 && !achieved(ACH_HATERIS_ROW), "a piece is not a row");
    for (int x = 0; x < HatePit::BW; x++) w->pit.cell[HatePit::BH - 1][x] = (u8)(1 + x % 7);
    ACH.quiet = false; key(VK_SPACE); frames(20); check(achieved(ACH_HATERIS_ROW), "a row in Hateris"); shot("achieve_hateris"); ACH.quiet = true;
    achieveForget(); GS.hateLines = 1; w->fresh(); check(achieved(ACH_HATERIS_ROW), "an old row counts too"); closeAll();
}

static void achieveSaving() {
    const State a = GS; auto seen = g_visited; const std::wstring od = g_dir; GS.ach["ACH_WL_THREE_WINS"] = { 0, 2 }; GS.ach["ACH_OF_LATER"] = { 77, 0 }; const auto want = GS.ach;
    g_dir = L"test_results"; g_quiet = false; g_saveNow = true; saveState(); g_quiet = true; GS = State(); loadState(); g_dir = od;
    bool same = GS.ach.size() == want.size(); for (auto& w : want) same &= GS.ach[w.first].when == w.second.when && GS.ach[w.first].n == w.second.n;
    check(same, "achievements are remembered, also ones this version does not know"); GS = a; g_visited = seen;
}

static void achieveLooks() {
    achieveForget(); ACH.quiet = false; GS.binny = 1;
    achieve(ACH_APPLE_49); achieve(ACH_APPLE_49); achieve(ACH_WL_FIRST_THROW); check(ACH.queue.size() == 2, "one popup for each");
    frames(30); check(ACH.queue.size() == 2 && ACH.since > 0, "the first popup"); shot("achieve_popup"); crop("achieve_popup_big", SW - 260, 0, 260, 64, 4);
    frames(150); check(ACH.queue.size() == 1, "the second one waits for the first"); frames(200); check(ACH.queue.empty(), "and then it is quiet"); ACH.quiet = true;
    achieve(ACH_ROOM_MINUTE); AchWin* w = showW<AchWin>(); frames(2); check(achievedAll() == 3, "three of them"); shot("achieve_window"); crop("achieve_window_big", w->x, w->y, w->w, w->h, 2); closeAll();
    GS.res = 0; frames(4); ACH.quiet = false; achieve(ACH_ROOM_HOUR); w = showW<AchWin>(); frames(20); check(w->x >= 0 && w->y >= 0 && w->x + w->w <= SW && w->y + w->h <= SH - BAR, "it fits at 640"); shot("achieve_640");
    ACH.quiet = true; closeAll(); GS.res = NMODE - 1; frames(4);
}

// ---- Steam. The stand-in has the same functions as the real file and remembers what it was told
static void achieveSteam() {
    achieveForget(); SteamLink none; check(none.start(L"test_results", 0) && !none.on, "without the file everything goes on"); check(!none.unlock("ACH_ROOM_HOUR") && !none.store(), "and every call is harmless");
    achieve(ACH_ROOM_MINUTE);                                // earned before Steam was there
    const HMODULE d = LoadLibraryW((std::wstring(g_dir) + L"\\obj\\fakesteam\\steam_api64.dll").c_str()); check(d != nullptr, "the stand-in for Steam was built"); if (!d) return;
    const auto know = (void (*)(const char*, bool))GetProcAddress(d, "fake_know"); const auto kept = (int (*)(const char*))GetProcAddress(d, "fake_kept"); const auto count = (int (*)(int))GetProcAddress(d, "fake_count");
    for (int a = 0; a < ACH_COUNT; a++) know(ACH_ROWS[a].id, a == ACH_APPLE_17);   // earned on another computer
    check(STEAM.start(g_dir + L"\\obj\\fakesteam", 0) && STEAM.on, "Steam starts: " + STEAM.why);
    frames(120); check(achieved(ACH_APPLE_17) && ACH.queue.empty(), "what Steam knows comes back, quietly"); check(kept("ACH_ROOM_MINUTE") == 1, "Steam hears about what was earned without it"); check(kept("ACH_ROOM_HOUR") == 0, "and about nothing else");
    achieveCount(ACH_WL_THREE_WINS, 2); frames(60); check(kept("STAT_WL_THREE_WINS") == 2 && count(1) == 1 && kept("ACH_WL_THREE_WINS") == 0, "two of three, with a hint");
    achieveCount(ACH_WL_THREE_WINS, 3); frames(60); check(kept("STAT_WL_THREE_WINS") == 3 && kept("ACH_WL_THREE_WINS") == 1, "three of three");
    const int stores = count(0); frames(300); check(count(0) == stores, "nothing new, nothing sent"); STEAM.stop(); check(!STEAM.on && !count(2), "Steam is let go");
    LOGT("Steam (the stand-in): %d stores", stores);
}

// ---- for Steamworks: 256 x 256 pictures, with the file names it wants, and the list
static void achieveExport() {
    CreateDirectoryA("steam", 0); CreateDirectoryA("steam\\icons", 0); const int N = 64, Z = 4; std::vector<u32> all((size_t)N * Z * ACH_COUNT * N * Z * 2);
    for (int a = 0; a < ACH_COUNT; a++) for (int got = 0; got < 2; got++) {
        std::vector<u32> b(N * N), big((size_t)N * Z * N * Z); Surf s = { b.data(), N, N, { 0, 0, N, N } }, *o = SF; SF = &s;
        bevel(0, 0, N, N, false, got ? 0x008080 : 0x909090); achIcon(a, got != 0, 16, 7);
        const str t = ACH_ROWS[a].badge; ut((N - textW(UIB(), t)) / 2, 45, t, got ? 0xFFFFFF : 0x505050, true); SF = o;
        for (int y = 0; y < N * Z; y++) for (int x = 0; x < N * Z; x++) big[(size_t)y * N * Z + x] = all[(size_t)((1 - got) * N * Z + y) * N * Z * ACH_COUNT + a * N * Z + x] = b[y / Z * N + x / Z];
        writePng((L"steam\\icons\\" + widen(ACH_ROWS[a].id) + (got ? L"_ACHIEVED.png" : L"_UNACHIEVED.png")).c_str(), big.data(), N * Z, N * Z);
    }
    writePng(L"test_results\\achieve_icons.png", all.data(), N * Z * ACH_COUNT, N * Z * 2);
    FILE* f = fopen("steam\\achievements.txt", "w"); check(f != nullptr, "steam\\achievements.txt"); if (!f) return;
    fprintf(f, "What to enter in Steamworks, under Stats & Achievements. Written by the self test from src\\achieve_list.h, do not edit.\nThe icons are in steam\\icons.\n\nSTATS (type INT, set by the client)\n");
    for (int a = 0; a < ACH_COUNT; a++) if (ACH_ROWS[a].goal) fprintf(f, "  %s\n", achStat(a).c_str());
    fprintf(f, "\nACHIEVEMENTS (set by the client)\n");
    for (int a = 0; a < ACH_COUNT; a++) {
        const AchRow& r = ACH_ROWS[a]; fprintf(f, "\n  API name     %s\n  Name         %s\n  Description  %s\n", r.id, r.title, r.how);
        if (r.goal) fprintf(f, "  Progress     %s, from 0 to %d\n", achStat(a).c_str(), r.goal);
    }
    fclose(f);
}

static void achieveTest() {
    const State was = GS; const bool quiet = ACH.quiet; ACH.quiet = true; GS.res = NMODE - 1; GS.binny = 1; frames(3); closeAll();
    achieveTable(); achieveApple(); achieveLeaders(); achieveRoom(); achieveHateris(); achieveSaving(); achieveLooks(); achieveSteam(); achieveExport();
    achieveForget(); GS = was; ACH.quiet = quiet; frames(3); closeAll();
}

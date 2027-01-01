#pragma once
// moles.exe --server: hosts the archipelago without playing, for a PC that is always on. No window, no Vulkan, no sound, no font,
// and no colors: it only keeps the shape of the ground (g_headless in terrain.h).
// It also runs on Linux under Wine, and has to be this very exe there: only then does it make the same map as everybody else
// (server\install.sh sets that up). Settings, all optional:
//   --map 1 or 2     always this map (1 Drowned Vault, 2 The Furnace). Without it they take turns
//   --kills 20       kills to win        --bots 3       up to 7, people take their places
//   --name Server    shown in the lobby on the same network        --port 47620
//   --console        opens a window with the log (Windows)         --local   only for this PC, for the self-test
static int serverArg(const char* cmd, const char* name, int def, int lo, int hi) { const char* p = strstr(cmd, name); return p ? tclamp(atoi(p + strlen(name)), lo, hi) : def; }
static void serverSay(const std::string& s) {   // to whoever started it, and into moles_server.log
    SYSTEMTIME t; GetLocalTime(&t); std::string l = fmt("%04d-%02d-%02d %02d:%02d:%02d  ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond) + s; LOG("%s", l.c_str());
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE); l += "\r\n"; DWORD n; if (h && h != INVALID_HANDLE_VALUE) WriteFile(h, l.data(), (DWORD)l.size(), &n, 0);
}
static int runServer(const char* cmd) {
    bool local = strstr(cmd, "--local") != 0; strcpy(g_logPath, local ? "test_results/server.txt" : "moles_server.log"); if (strstr(cmd, "--console")) AllocConsole();
    int map = serverArg(cmd, "--map ", 0, 0, ISLEMAPS); g_port = serverArg(cmd, "--port ", NET_PORT, 1, 65535); g_limit = serverArg(cmd, "--kills ", 20, 1, 100); g_bots = serverArg(cmd, "--bots ", 3, 0, PLAYERS - 1);
    strcpy(g_selfName, "Server"); if (const char* p = strstr(cmd, "--name ")) { int n = 0; for (p += 7; *p > 32 && *p < 127 && n < 15; p++) g_selfName[n++] = *p; g_selfName[n] = 0; }
    g_headless = g_dedicated = true; g_takeTurns = !map; if (!hostGame(local)) { serverSay(g_why); return 1; }
    timeBeginPeriod(1); g_theme = 1; g_hero = 1; g_isles = true; g_isleMap = tmax(0, map - 1); newGame(ISLEMAP[g_isleMap].seed);
    serverSay(fmt("Server is up on UDP port %d. Map: %s%s, %d kills to win, %d bots", local ? NET_PORT + 7 : g_port, ISLEMAP[g_isleMap].name, map ? "" : ", then the next", g_limit, g_bots));
    double next = netNow(); int before = 0, empty = 0, over_ = 0, on = g_isleMap;
    for (;;) {
        netPoll(); int people = (int)g_peers.size();
        if (people != before) { serverSay(fmt("%d playing", people)); before = people; }
        // nobody there: it stands still and costs nothing. Whoever comes first gets a new match
        if (!people) { if (empty < 120) empty++; else { if (empty == 120) { empty++; queueMatch(g_isleMap, g_limit); } Sleep(15); next = netNow(); continue; } } else empty = 0;
        realTime(next); tickGame(Input());
        if (g_over && !over_ && g_winner >= 0) serverSay(fmt("%s won", g_pl[g_winner].name)); over_ = g_over; if (on != g_isleMap) { on = g_isleMap; serverSay(fmt("Map: %s", ISLEMAP[on].name)); }
    }
}

// HANGTOWN - a city that hangs upside down over the sky, a rope, and a rifle.
// Win32 + Vulkan + waveOut, same engine as MURK. No third-party code beyond the Khronos header that declares the Vulkan API.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
static const float HAZE_D = 135.0f;
#include "scene.h"

static FILE* g_log;
static HWND g_wnd;
static bool g_quiet;
void logf_(const char* fmt, ...) {
    char b[2048];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    if (g_log) {
        fprintf(g_log, "%s\n", b);
        fflush(g_log);
    }
}
void fatal(const char* fmt, ...) {
    char b[2048];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    LOG("FATAL: %s", b);
    if (!g_quiet) MessageBoxA(g_wnd, b, "HANGTOWN", MB_ICONERROR | MB_OK);
    ExitProcess(1);
}

struct Best {
    long long score;
    int threat, kills, secs;
    u32 seed;
    int stage;
}; // stage: level reached, 9 = endless, 0 = from before there were levels
// A campaign as it stood at its last gate. level: the one just cleared. mine: this run's line in the best list, so that a later save replaces it.
struct RunSave {
    int on, level, weapon;
    u32 seed;
    long long score, purse, spent;
    float hp, now, air, dist, top, bestFlow;
    int kills, up[U_COUNT];
    Best mine;
};
struct Config {
    float sens;
    int fov, volume, music, wind, fullscreen, vsync, lines, hookToggle;
    Best best[5];
    long long lvBest[9];
    int weapons, beat, found, secrets,
        practice
            [8]; // bit w: weapon w. beat: campaigns won with it. found/secrets: secret bosses seen/beaten. practice[l]: weapons that cleared level l in a campaign
    RunSave run;
    int dailyDate;
    long long dailyBest; // dailyDate: yyyymmdd of today's city, dailyBest: your best there
    int perk[P_COUNT], crowns, bossSeen;
    u32 runPaid; // the tree, what is left to spend on it, who has ever paid, and what already paid in the saved campaign
};
static Config cfg = { 1.0f, 70, 80, 60, 30, 1, 1, 540, 0, {}, {}, 1, 0, 0, 0, {}, {} };
static char g_dir[MAX_PATH];
static bool g_noSave;
static void cfgPath(char* o) {
    snprintf(o, MAX_PATH, "%shangtown.cfg", g_dir);
}
static void readRun(const char* v) {
    RunSave r = {};
    Best& m = r.mine;
    int n = 0, u[U_COUNT] = {};
    if (sscanf(v, "%d %d %u %lld %lld %lld %f %f %f %f %f %f %d %lld %d %d %d %u %d%n", &r.level, &r.weapon, &r.seed, &r.score,
               &r.purse, &r.spent, &r.hp, &r.now, &r.air, &r.dist, &r.top, &r.bestFlow, &r.kills, &m.score, &m.threat, &m.kills,
               &m.secs, &m.seed, &m.stage, &n) != 19)
        return;
    for (int i = 0; i < U_COUNT; i++) {
        int k = 0;
        if (sscanf(v + n, "%d%n", &u[i], &k) != 1) return;
        n += k;
        r.up[i] = (int)clampf((float)u[i], 0, (float)UPS[i].max);
    }
    if (r.level < 0 || r.level >= LEVELS || r.weapon < 0 || r.weapon >= W_COUNT || !(r.hp > 0) || r.score < 0 || r.purse < 0)
        return;
    r.on = 1;
    cfg.run = r;
}
static int stagesDone() { // how far you have ever got: the number of stages cleared in a campaign, with any weapon
    int n = 0;
    for (int i = 0; i < 8; i++)
        if (cfg.practice[i]) n = i + 1;
    return cfg.beat ? LEVELS : n;
}
static bool endlessOpen() {
    return cfg.perk[P_ENDLESS] > 0;
}
static void syncUnlocks() { // the weapons you own are the ones on the tree
    cfg.weapons = 1;
    for (int w = 1; w < W_COUNT; w++)
        if (cfg.perk[WPERK[w]]) cfg.weapons |= 1 << w;
}
// A save from before the tree: what you had is already on it, and the bosses you have beaten pay up.
static void plantTree() {
    static const int AT[W_COUNT] = { 0, 1, 2, 3, 5 }; // how weapons used to come: by stages cleared
    int n = stagesDone();
    for (int w = 1; w < W_COUNT; w++)
        if (n >= AT[w] || (cfg.weapons >> w & 1))
            for (int p = WPERK[w]; p >= 0; p = PERKS[p].parent) cfg.perk[p] = 1;
    if (n >= 4)
        for (int p = P_ENDLESS; p >= 0; p = PERKS[p].parent) cfg.perk[p] = 1;
    for (int s = 0; s < n; s++) {
        cfg.crowns += bossCrowns(s) * 2;
        cfg.bossSeen |= 1 << s;
    }
    for (int s = 0; s < SECRETS; s++)
        if (cfg.secrets >> s & 1) {
            cfg.crowns += SECRET_FIRST;
            cfg.bossSeen |= 1 << (REGULAR + s);
        }
}
static void loadFrom(const char* p) {
    FILE* f = fopen(p, "r");
    if (!f) return;
    char l[600], k[64], v[512];
    int nb = 0;
    bool tree = false;
    while (fgets(l, sizeof l, f))
        if (sscanf(l, "%63s %511[^\r\n]", k, v) == 2) {
            if (!strcmp(k, "tree")) {
                int n = 0, m = 0, q = 0;
                if (sscanf(v, "%d %d%n", &cfg.crowns, &cfg.bossSeen, &n) == 2) {
                    tree = true;
                    cfg.crowns = tmax(cfg.crowns, 0);
                    for (int p = 0; p < P_COUNT && sscanf(v + n, "%d%n", &q, &m) == 1; p++, n += m)
                        cfg.perk[p] = tmax(0, tmin(q, PERKS[p].max));
                }
            }
            if (!strcmp(k, "paid")) cfg.runPaid = (u32)strtoul(v, 0, 10);
            if (!strcmp(k, "run2")) readRun(v);
            if (!strcmp(k, "run")) { // from when the upgrades were others: hand back everything spent on them
                readRun(v);
                cfg.run.purse += cfg.run.spent;
                cfg.run.spent = 0;
                memset(cfg.run.up, 0, sizeof cfg.run.up);
            }
#define I(x)                                                                                                                     \
    if (!strcmp(k, #x)) cfg.x = atoi(v);
            I(fov)
            I(volume)
            I(music) I(wind) I(fullscreen) I(vsync) I(lines) I(hookToggle) if (!strcmp(k, "sens")) cfg.sens = (float)atof(v);
            if (!strcmp(k, "best") && nb < 5) {
                Best b = {};
                if (sscanf(v, "%lld %d %d %d %u %d", &b.score, &b.threat, &b.kills, &b.secs, &b.seed, &b.stage) >= 5)
                    cfg.best[nb++] = b;
            }
            if (!strcmp(k, "level")) {
                int i = -1;
                long long b = 0;
                if (sscanf(v, "%d %lld", &i, &b) == 2 && i >= 0 && i < 9) cfg.lvBest[i] = b;
            }
            if (!strcmp(k, "unlocks")) sscanf(v, "%d %d %d %d", &cfg.weapons, &cfg.beat, &cfg.found, &cfg.secrets);
            if (!strcmp(k, "daily")) sscanf(v, "%d %lld", &cfg.dailyDate, &cfg.dailyBest);
            if (!strcmp(k, "practice")) {
                int i = -1, m = 0;
                if (sscanf(v, "%d %d", &i, &m) == 2 && i >= 0 && i < 8) cfg.practice[i] = m & 31;
            }
        }
#undef I
    fclose(f);
    cfg.sens = clampf(cfg.sens, .05f, 10);
    if (!tree) plantTree();
    syncUnlocks();
    if (cfg.run.on && !(cfg.weapons >> cfg.run.weapon & 1)) cfg.run.on = 0;
    cfg.fov = (int)clampf((float)cfg.fov, 50, 95);
    cfg.volume = (int)clampf((float)cfg.volume, 0, 100);
    cfg.music = (int)clampf((float)cfg.music, 0, 100);
    cfg.wind = (int)clampf((float)cfg.wind, 0, 100);
    cfg.beat &= 31;
    cfg.found &= 15;
    cfg.secrets &= 15;
    if (cfg.lines != 270 && cfg.lines != 360 && cfg.lines != 1080) cfg.lines = 540;
}
static void loadCfg() {
    char p[MAX_PATH];
    cfgPath(p);
    loadFrom(p);
}
// Written next to the old file and then swapped in, so a crash or a power cut in the middle leaves the old one whole.
static bool saveTo(const char* p) {
    char tmp[MAX_PATH + 16];
    snprintf(tmp, sizeof tmp, "%s.new.cfg", p);
    FILE* f = fopen(tmp, "w");
    if (!f) return false;
    fprintf(f, "sens %.2f\nfov %d\nvolume %d\nmusic %d\nwind %d\nfullscreen %d\nvsync %d\nlines %d\nhookToggle %d\n", cfg.sens,
            cfg.fov, cfg.volume, cfg.music, cfg.wind, cfg.fullscreen, cfg.vsync, cfg.lines, cfg.hookToggle);
    for (int i = 0; i < 5; i++)
        if (cfg.best[i].score > 0)
            fprintf(f, "best %lld %d %d %d %u %d\n", cfg.best[i].score, cfg.best[i].threat, cfg.best[i].kills, cfg.best[i].secs,
                    cfg.best[i].seed, cfg.best[i].stage);
    for (int i = 0; i < 9; i++)
        if (cfg.lvBest[i] > 0) fprintf(f, "level %d %lld\n", i, cfg.lvBest[i]);
    fprintf(f, "unlocks %d %d %d %d\n", cfg.weapons, cfg.beat, cfg.found, cfg.secrets);
    for (int i = 0; i < 8; i++)
        if (cfg.practice[i]) fprintf(f, "practice %d %d\n", i, cfg.practice[i]);
    if (cfg.dailyDate) fprintf(f, "daily %d %lld\n", cfg.dailyDate, cfg.dailyBest);
    fprintf(f, "tree %d %d", cfg.crowns, cfg.bossSeen);
    for (int p = 0; p < P_COUNT; p++) fprintf(f, " %d", cfg.perk[p]);
    fprintf(f, "\n");
    const RunSave& r = cfg.run;
    if (r.on) {
        fprintf(f, "paid %u\n", cfg.runPaid);
        fprintf(f, "run2 %d %d %u %lld %lld %lld %.2f %.1f %.1f %.0f %.1f %.2f %d %lld %d %d %d %u %d", r.level, r.weapon, r.seed,
                r.score, r.purse, r.spent, r.hp, r.now, r.air, r.dist, r.top, r.bestFlow, r.kills, r.mine.score, r.mine.threat,
                r.mine.kills, r.mine.secs, r.mine.seed, r.mine.stage);
        for (int i = 0; i < U_COUNT; i++) fprintf(f, " %d", r.up[i]);
        fprintf(f, "\n");
    }
    bool ok = !ferror(f);
    if (fclose(f)) ok = false;
    if (!ok) {
        remove(tmp);
        return false;
    }
    return MoveFileExA(tmp, p, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
}
static void saveCfg() {
    if (g_noSave) return;
    char p[MAX_PATH];
    cfgPath(p);
    if (!saveTo(p)) LOG("could not save %s", p);
}

// ------------------------------------------------------------------ input
static bool g_key[256], g_hit[256], g_mb[2], g_mbHit[2], g_focus = true, g_captured, g_quit, g_resized;
static float g_mx, g_my;
static POINT g_cursor;
static void clearInput() {
    memset(g_key, 0, sizeof g_key);
    g_mb[0] = g_mb[1] = false;
    g_mx = g_my = 0;
}
static void capture(
    bool
        on) { // pins the hidden cursor to the middle of the window every frame, so it can't wander off, and lets go whenever we're not in front
    if (on && GetForegroundWindow() != g_wnd) on = false;
    RECT r;
    GetClientRect(g_wnd, &r);
    POINT c = { (r.left + r.right) / 2, (r.top + r.bottom) / 2 };
    ClientToScreen(g_wnd, &c);
    RECT pin = { c.x, c.y, c.x + 1, c.y + 1 };
    if (on != g_captured) {
        g_captured = on;
        g_mx = g_my = 0;
        if (on) {
            while (ShowCursor(FALSE) >= 0) {}
        } else {
            ClipCursor(0);
            while (ShowCursor(TRUE) < 0) {}
        }
        if (!on) return;
        BOOL ok = ClipCursor(&pin);
        LOG("mouse held%s", ok ? "" : " (Windows refused to confine it)");
    }
    if (!on) return;
    ClipCursor(&pin);
    POINT p;
    if (GetCursorPos(&p) && (p.x != c.x || p.y != c.y)) SetCursorPos(c.x, c.y);
    SetCursor(0);
}
static LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_resized = true; return 0;
    case WM_SETFOCUS: g_focus = true; return 0;
    case WM_KILLFOCUS:
        g_focus = false;
        clearInput();
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE) {
            g_focus = false;
            clearInput();
        } else
            g_focus = true;
        break;
    case WM_SETCURSOR:
        if (g_captured && LOWORD(lp) == HTCLIENT) {
            SetCursor(0);
            return TRUE;
        }
        break;
    case WM_ERASEBKGND: return 1;
    case WM_SYSCOMMAND:
        if ((wp & 0xfff0) == SC_KEYMENU || (wp & 0xfff0) == SC_SCREENSAVE) return 0;
        break;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN: {
        if (m == WM_SYSKEYDOWN && wp == VK_F4) {
            g_quit = true;
            return 0;
        }
        int k = (int)wp & 255;
        if (!(lp & (1 << 30)))
            g_hit[k] = true;
        else if (k == VK_LEFT || k == VK_RIGHT || k == VK_BACK)
            g_hit[k] = true;
        g_key[k] = true;
        if (m == WM_SYSKEYDOWN && wp == VK_RETURN) {
            g_hit[VK_RETURN] = false;
            g_hit[VK_F11] = true;
        }
        return 0;
    }
    case WM_KEYUP:
    case WM_SYSKEYUP: g_key[wp & 255] = false; return 0;
    case WM_LBUTTONDOWN:
        g_mb[0] = g_mbHit[0] = true;
        SetCapture(w);
        return 0;
    case WM_LBUTTONUP:
        g_mb[0] = false;
        ReleaseCapture();
        return 0;
    case WM_RBUTTONDOWN: g_mb[1] = g_mbHit[1] = true; return 0;
    case WM_RBUTTONUP: g_mb[1] = false; return 0;
    case WM_MOUSEMOVE:
        g_cursor.x = (short)LOWORD(lp);
        g_cursor.y = (short)HIWORD(lp);
        return 0;
    case WM_INPUT: {
        RAWINPUT r;
        UINT n = sizeof r;
        if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 &&
            r.header.dwType == RIM_TYPEMOUSE && g_captured && g_focus) {
            if (r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) {
                static int lx = -1, ly;
                float sx = GetSystemMetrics(SM_CXSCREEN) / 65535.0f, sy = GetSystemMetrics(SM_CYSCREEN) / 65535.0f;
                if (lx >= 0) {
                    g_mx += (r.data.mouse.lLastX - lx) * sx;
                    g_my += (r.data.mouse.lLastY - ly) * sy;
                }
                lx = r.data.mouse.lLastX;
                ly = r.data.mouse.lLastY;
            } else {
                g_mx += r.data.mouse.lLastX;
                g_my += r.data.mouse.lLastY;
            }
        }
        break;
    }
    }
    return DefWindowProcA(w, m, wp, lp);
}
static void setFullscreen(bool on) {
    static RECT old = { 80, 80, 80 + 1296, 80 + 759 };
    static bool cur = false;
    if (on && !cur) GetWindowRect(g_wnd, &old);
    cur = on;
    if (on) {
        MONITORINFO mi = { sizeof mi };
        GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST), &mi);
        RECT r = mi.rcMonitor;
        SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowPos(g_wnd, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_FRAMECHANGED);
    } else {
        SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
        SetWindowPos(g_wnd, HWND_NOTOPMOST, old.left, old.top, old.right - old.left, old.bottom - old.top, SWP_FRAMECHANGED);
    }
}

// ------------------------------------------------------------------ the rest of the program
static Renderer R;
static Game G;
static Audio A;
static FrameDesc F;
static Scene S;
enum Screen { SC_TITLE, SC_PLAY, SC_PAUSE, SC_SHOP, SC_DEAD, SC_NEXT, SC_PICK, SC_DONE, SC_TREE };
static Screen g_sc = SC_TITLE;
static int g_page, g_rank = -1;
static bool g_stats, g_toggled;
static float g_yaw, g_pitch, g_t, g_fade = 1, g_fps, g_bobA, g_lagY, g_lagP, g_hookF, g_roll, g_fovK;
static u32 g_seed = 0, g_menuSeed;
static int g_from, g_run = RUN_CAMPAIGN, g_weapon = W_REVOLVER, g_secretPick;
static bool g_newBest, g_anyWeapon;
static char g_note[2][96]; // g_note: what this run unlocked, said on the screen after it
static int UK() {
    return tmax(1, tmin((int)(R.H / 270.0f + .25f), R.W / 420));
} // whole-number UI scale; every screen is laid out to fit 420 x 236 of these units
static int fit(const char* s, float room, int big, int k) {
    while (big > 1 && Ui::width(s, big * k) > room) big--;
    return big * k;
}
static u32 newSeed() {
    u32 s = (u32)GetTickCount() * 2654435761u ^ 0x5bd1e995u;
    return s % 999983 + 1;
}
static void arrive() {
    g_yaw = G.p.yaw;
    g_pitch = G.p.pitch;
    g_sc = SC_PLAY;
    g_fade = 1;
    g_toggled = false;
    G.p.invuln = 1.5f;
    clearInput();
}
static Best g_mine;
static bool g_auto; // g_mine: where the current run stands in the best list. g_auto: the autopilot is playing, so nothing counts
// Today's city: one seed a day, the same for everyone. Your best try at it is kept as a ghost you race on the next one.
static bool g_daily;
static std::vector<GhostPt> g_ghost, g_rec;
static long long g_ghostScore;
static int g_recLevel = -1;
static float g_recNext;
static int today() {
    SYSTEMTIME st;
    GetLocalTime(&st);
    return st.wYear * 10000 + st.wMonth * 100 + st.wDay;
}
static u32 dailySeed() {
    return hash2(today(), 77, 0x5eedu) % 999983 + 1;
}
struct GhostHead {
    char magic[4];
    int date;
    long long score;
    u32 n;
};
static void ghostPath(char* o) {
    snprintf(o, MAX_PATH, "%shangtown_ghost.dat", g_dir);
}
static void loadGhost() {
    g_ghost.clear();
    g_ghostScore = 0;
    char p[MAX_PATH];
    ghostPath(p);
    FILE* f = fopen(p, "rb");
    if (!f) return;
    GhostHead h;
    if (fread(&h, sizeof h, 1, f) == 1 && !memcmp(h.magic, "HTG1", 4) && h.date == today() && h.n < 2000000) {
        g_ghost.resize(h.n);
        if (h.n && fread(g_ghost.data(), sizeof(GhostPt), h.n, f) != h.n)
            g_ghost.clear();
        else
            g_ghostScore = h.score;
    }
    fclose(f);
}
static void saveGhost() {
    if (g_noSave) return;
    char p[MAX_PATH];
    ghostPath(p);
    FILE* f = fopen(p, "wb");
    if (!f) return;
    GhostHead h = { { 'H', 'T', 'G', '1' }, today(), G.score, (u32)g_rec.size() };
    fwrite(&h, sizeof h, 1, f);
    if (h.n) fwrite(g_rec.data(), sizeof(GhostPt), h.n, f);
    fclose(f);
}
static void dailyDone() { // the run is over: if it's your best today, it becomes the ghost
    int d = today();
    if (cfg.dailyDate != d) {
        cfg.dailyDate = d;
        cfg.dailyBest = 0;
    }
    if (G.score <= cfg.dailyBest) return;
    cfg.dailyBest = G.score;
    saveGhost();
    g_ghost = g_rec;
    g_ghostScore = G.score;
    for (int q = 1; q >= 0; q--)
        if (!g_note[q][0]) {
            snprintf(g_note[q], 96, "your best in today's city");
            break;
        }
}
static void recordGhost() {
    if (!g_daily || G.dead) return;
    if (G.level != g_recLevel) {
        g_recLevel = G.level;
        g_recNext = 0;
    }
    if (G.levelT >= g_recNext) {
        GhostPt q = { G.level, G.levelT, G.p.pos };
        g_rec.push_back(q);
        g_recNext = G.levelT + .1f;
    }
}
static void begin(u32 seed, int from) {
    if (!(cfg.weapons >> g_weapon & 1) && !g_anyWeapon) g_weapon = W_REVOLVER;
    if (g_daily) // today's city starts everybody level
        memset(G.perk, 0, sizeof G.perk);
    else
        memcpy(G.perk, cfg.perk, sizeof G.perk);
    G.start(seed, from, g_run, g_weapon, g_secretPick);
    G.secretMask = cfg.secrets;
    G.bossSeen = cfg.bossSeen;
    g_mine = Best();
    g_rec.clear();
    g_recLevel = -1;
    g_recNext = 0;
    if (g_daily)
        loadGhost();
    else
        g_ghost.clear();
    g_rank = -1;
    g_note[0][0] = g_note[1][0] = 0;
    LOG("start: %s, %s, level %d",
        g_run == RUN_PRACTICE ? "practice"
        : from == ENDLESS     ? "endless"
        : from == SECRET      ? "secret"
                              : "campaign",
        WNAME[g_weapon], from + 1);
    arrive();
}
static bool sameRun(const Best& a, const Best& b) {
    return a.score > 0 && a.score == b.score && a.seed == b.seed && a.secs == b.secs && a.kills == b.kills;
}
static bool savedRun() {
    return cfg.run.on && G.run == RUN_CAMPAIGN && cfg.run.seed == G.runSeed && cfg.run.weapon == G.p.weapon;
} // is the saved campaign this one?
// Writes the score down. Safe to call as often as you like: a run has one line in the list, and a later call replaces it.
static void record() {
    if (g_daily && G.run == RUN_CAMPAIGN) dailyDone();
    if (G.run == RUN_PRACTICE) {
        int l = G.level;
        g_rank = -1;
        g_newBest = G.score > cfg.lvBest[l];
        if (g_newBest) cfg.lvBest[l] = G.score;
        saveCfg();
        return;
    }
    g_newBest = false;
    Best b = { G.score, G.threat, G.kills, (int)G.lived, G.runSeed, G.level + 1 };
    g_rank = -1;
    if (b.score <= 0) return;
    for (int i = 0; i < 5; i++)
        if (sameRun(cfg.best[i], g_mine)) {
            for (int k = i; k < 4; k++) cfg.best[k] = cfg.best[k + 1];
            cfg.best[4] = Best();
            break;
        }
    g_mine = b;
    if (savedRun()) cfg.run.mine = b;
    for (int i = 0; i < 5; i++)
        if (b.score > cfg.best[i].score) {
            for (int k = 4; k > i; k--) cfg.best[k] = cfg.best[k - 1];
            cfg.best[i] = b;
            g_rank = i;
            break;
        }
    saveCfg();
}
static void saveRun() { // at a gate: the campaign can be carried on from here
    if (G.run != RUN_CAMPAIGN || G.level >= LEVELS || g_auto || g_daily)
        return; // today's city is one sitting: it never replaces the campaign you can carry on
    RunSave r = {};
    r.on = 1;
    r.level = G.level;
    r.weapon = G.p.weapon;
    r.seed = G.runSeed;
    r.score = G.score;
    r.purse = G.purse;
    r.spent = G.spent;
    r.hp = G.p.hp;
    r.now = G.now;
    r.air = G.airTotal;
    r.dist = G.dist;
    r.top = G.topSpeed;
    r.bestFlow = G.bestFlow;
    r.kills = G.kills;
    memcpy(r.up, G.up, sizeof r.up);
    r.mine = g_mine;
    cfg.run = r;
    cfg.runPaid = G.paid;
    saveCfg();
}
static void bankCrowns() { // written down the moment it drops: whatever happens next, it is yours
    if (!G.crownsNew) return;
    if (!g_auto) {
        cfg.crowns += G.crownsNew;
        cfg.bossSeen |= G.bossSeen;
        if (savedRun()) cfg.runPaid |= G.paid;
        saveCfg();
    }
    G.crownsNew = 0;
}
static void endRun() {
    if (savedRun()) {
        cfg.run.on = 0;
        saveCfg();
    }
} // dead, or won: one life, so there is nothing left to carry on
static void leave() { // walking away from a run that isn't over: its score still counts
    if (g_auto || !G.running || G.dead || g_sc == SC_DONE) return;
    record();
    if (g_sc == SC_NEXT) saveRun();
}
static void carryOn() {
    RunSave r = cfg.run;
    g_daily = false;
    g_ghost.clear();
    g_run = RUN_CAMPAIGN;
    g_weapon = r.weapon;
    g_from = 0;
    memcpy(G.perk, cfg.perk, sizeof G.perk);
    G.start(r.seed, r.level, RUN_CAMPAIGN, r.weapon, r.weapon < SECRETS ? r.weapon : 0);
    G.secretMask = cfg.secrets;
    G.bossSeen = cfg.bossSeen;
    G.paid = cfg.runPaid;
    for (int u = 0; u < U_COUNT; u++) G.up[u] = tmax(G.up[u], r.up[u]); // the tree may have grown since
    G.score = r.score;
    G.purse = r.purse;
    G.spent = r.spent;
    G.p.hp = tmin(r.hp, G.maxHp());
    G.now = G.lived = r.now;
    G.airTotal = r.air;
    G.dist = r.dist;
    G.topSpeed = r.top;
    G.bestFlow = r.bestFlow;
    G.kills = r.kills;
    G.cleared = true;
    G.bonus = 1000LL * (r.level + 1);
    g_mine = r.mine;
    g_rank = -1;
    g_note[0][0] = g_note[1][0] = 0;
    if (r.level == LEVELS - 1) snprintf(g_note[0], 96, "something stirs under the root");
    g_yaw = G.p.yaw;
    g_pitch = G.p.pitch;
    g_sc = SC_NEXT;
    g_page = 0;
    g_fade = 1;
    LOG("carries on after level %d with the %s, score %lld", r.level + 1, WNAME[r.weapon], r.score);
}
static Screen cleared() {
    int w = G.p.weapon, l = G.level;
    g_note[0][0] = g_note[1][0] = 0;
    if (G.run == RUN_PRACTICE) {
        record();
        return SC_DONE;
    }
    if (l == SECRET) {
        if (!(cfg.secrets >> G.secret & 1)) snprintf(g_note[0], 96, "it joins endless now");
        cfg.secrets |= 1 << G.secret;
        cfg.found |= 1 << G.secret;
        saveCfg();
        record();
        endRun();
        LOG("secret %d beaten with the %s", G.secret, WNAME[w]);
        return SC_DONE;
    }
    if (G.run == RUN_SECRET) {
        record();
        return SC_DONE;
    }
    cfg.practice[l] |= 1 << w;
    record();
    if (l < LEVELS - 1) {
        saveRun();
        return SC_NEXT;
    }
    cfg.beat |= 1 << w;
    if (w < SECRETS && !(cfg.secrets >> w & 1)) {
        cfg.found |= 1 << w;
        G.secret = w;
        snprintf(g_note[0], 96, "something stirs under the root");
        saveRun();
        return SC_NEXT;
    }
    saveCfg();
    endRun();
    return SC_DONE;
}
static void brief(char* o, long long v) {
    if (v < 100000) {
        snprintf(o, 32, v < 10000 ? "%lld" : "%lld %03lld", v < 10000 ? v : v / 1000, v % 1000);
        if (v >= 1000 && v < 10000) snprintf(o, 32, "%lld %03lld", v / 1000, v % 1000);
    } else if (v < 1000000)
        snprintf(o, 32, "%lldk", v / 1000);
    else if (v < 100000000)
        snprintf(o, 32, "%.1fm", v / 1e6);
    else if (v < 1000000000)
        snprintf(o, 32, "%lldm", v / 1000000);
    else
        snprintf(o, 32, "%.1fb", v / 1e9);
}
static void num(char* o, long long v) {
    char t[32];
    snprintf(t, 32, "%lld", v);
    int n = (int)strlen(t), k = 0;
    for (int i = 0; i < n; i++) {
        o[k++] = t[i];
        if ((n - 1 - i) % 3 == 0 && i < n - 1) o[k++] = ' ';
    }
    o[k] = 0;
}

static void bestTable(Ui& u, float x, float y, int k, int mark) {
    u.text(x, y, "best runs", DUSK, k);
    y += 13 * k;
    if (!cfg.best[0].score) {
        u.text(x, y, "none yet", fade(DUSK, .7f), k);
        return;
    }
    for (int i = 0; i < 5; i++)
        if (cfg.best[i].score) {
            char n[32];
            num(n, cfg.best[i].score);
            u.textf(x + 60 * k, y, i == mark ? LIP : PAPER, k, 2, "%s", n);
            u.textf(x + 70 * k, y, i == mark ? LIP : DUSK, k, 0,
                    cfg.best[i].stage == SECRET + 1 ? "the hollow"
                    : cfg.best[i].stage > ENDLESS   ? "endless %d"
                    : cfg.best[i].stage             ? "level %d"
                                                    : "threat %d",
                    cfg.best[i].stage && cfg.best[i].stage <= ENDLESS ? cfg.best[i].stage : cfg.best[i].threat);
            u.textf(x + 166 * k, y, i == mark ? LIP : DUSK, k, 2, "%d:%02d", cfg.best[i].secs / 60, cfg.best[i].secs % 60);
            y += 11 * k;
        }
}

static void again() {
    leave();
    if (G.run == RUN_CAMPAIGN && G.level != ENDLESS) {
        g_run = RUN_CAMPAIGN;
        g_from = 0;
    } else if (G.run == RUN_ENDLESS)
        g_from = ENDLESS;
    else if (G.run == RUN_SECRET) {
        g_from = SECRET;
        g_secretPick = G.secret;
    } else {
        g_run = RUN_PRACTICE;
        g_from = G.level;
    }
    begin(g_daily && g_run == RUN_CAMPAIGN ? dailySeed() : newSeed(), g_from);
}
#include "menus.h"

static bool outside() { // no run behind the menu, just the city going by
    Screen s = g_sc == SC_TREE ? g_back : g_sc;
    return s == SC_TITLE || s == SC_PICK;
}
static bool project(vec3 rel, float& x, float& y) {
    const ViewDesc& v = F.view;
    float z = dot(rel, v.f);
    if (z < .1f) return false;
    x = (dot(rel, v.r) / (z * v.tx) * .5f + .5f) * R.W;
    y = (-dot(rel, v.u) / (z * v.ty) * .5f + .5f) * R.H;
    return true;
}
static void hud() {
    Ui u = { &F.ui, R.W, R.H };
    int k = UK();
    float W = (float)R.W, H = (float)R.H, cx = floorf(W / 2), cy = floorf(H / 2);
    Player& p = G.p;
    float m = 12.0f * k;
    u.whole();
    if (!p.hooked && !p.flying) {
        if (G.aimOk) {
            float x, y;
            if (project(delta(G.aimPt, F.view.cam), x, y)) {
                x = floorf(x);
                y = floorf(y);
                Col c = LIP;
                float s = 5.0f * k;
                for (int i = 0; i < 4; i++) {
                    float sx = i & 1 ? 1.0f : -1.0f, sy = i & 2 ? 1.0f : -1.0f;
                    u.rect(sx > 0 ? x + s - 2 * k : x - s, y + sy * s, 3.0f * k, (float)k, c);
                    u.rect(x + sx * s, sy > 0 ? y + s - 2 * k : y - s, (float)k, 3.0f * k, c);
                }
            }
        }
    }
    Col cr = G.hitMark > 0 ? LIP : PAPER;
    float g = floorf((3 + p.kick * 3) * k);
    u.rect(cx, cy, (float)k, (float)k, cr);
    u.rect(cx - g - 3 * k, cy, 3.0f * k, (float)k, cr);
    u.rect(cx + g + k, cy, 3.0f * k, (float)k, cr);
    u.rect(cx, cy - g - 3 * k, (float)k, 3.0f * k, cr);
    u.rect(cx, cy + g + k, (float)k, 3.0f * k, cr);
    if (G.killMark > 0)
        for (int i = 4; i < 8; i++)
            for (int q = 0; q < 4; q++)
                u.rect(cx + (q & 1 ? i : -i) * k, cy + (q & 2 ? i : -i) * k, (float)k, (float)k,
                       fade(HURT, tmin(1.0f, G.killMark * 2)));
    if (p.reloadT > 0) {
        float w = 30.0f * k;
        u.rect(cx - w / 2, cy + 16 * k, w, 2.0f * k, fade(INK, .6f));
        u.rect(cx - w / 2, cy + 16 * k, w * (1 - p.reloadT / G.reloadNow()), 2.0f * k, PAPER);
    }
    if (p.hurtT > 0) {
        vec3 d = delta(G.hurtFrom, F.view.cam);
        float a = wrapAngle(yawOf(d) - p.yaw);
        for (int i = -5; i <= 5; i++) {
            float q = a + i * .05f;
            u.rect(cx + sinf(q) * 44 * k - k, cy - cosf(q) * 44 * k - k, 3.0f * k, 3.0f * k, fade(HURT, p.hurtT));
        }
    }
    // health, bottom left; rounds, bottom right
    float y = H - m - 8 * k, bw = tmin(W * .30f, (60 + G.maxHp() * .4f) * k), q = p.hp / G.maxHp();
    u.rect(m - k, y - k, bw + 2 * k, 10.0f * k, fade(INK, .7f));
    u.rect(m, y, bw * q, 8.0f * k, q < .35f ? HURT : PAPER);
    u.textf(m, y - 20 * k, q < .35f ? HURT : PAPER, 2 * k, 0, "%d", (int)ceilf(p.hp));
    if (G.up[U_DASH]) {
        u.rect(m, y - 25 * k, 30.0f * k, 2.0f * k, fade(INK, .6f));
        u.rect(m, y - 25 * k, 30 * k * (1 - clampf(p.dashCd / G.dashTime(), 0, 1)), 2.0f * k, LIP);
    }
    if (p.weapon == W_SHIELD) {
        float sp = tmax(0.0f, dot(p.vel, G.look()));
        u.textf(W - m, y - 13 * k, sp > 20 ? LIP : PAPER, 2 * k, 2, "%.0f", G.ramDamage(sp));
        float q2 = 1 - clampf(p.lungeCd / G.lungeTime(), 0, 1);
        u.rect(W - m - 30 * k, y - 23 * k, 30.0f * k, 2.0f * k, fade(INK, .6f));
        if (p.breakT <= 0)
            u.rect(W - m - 30 * k, y - 23 * k, 30 * k * p.stam, 2.0f * k, p.stam < .35f ? HURT : PAPER);
        else if ((int)(G.now * 8) & 1)
            u.rect(W - m - 30 * k, y - 23 * k, 30.0f * k, 2.0f * k, HURT);
        u.rect(W - m - 30 * k, y - 19 * k, 30.0f * k, 2.0f * k, fade(INK, .6f));
        u.rect(W - m - 30 * k, y - 19 * k, 30 * k * q2, 2.0f * k, LIP);
    } else if (p.weapon == W_MISSILE)
        for (int q2 = 0; q2 < tmin(G.rack(), 16); q2++)
            u.rect(W - m - (q2 + 1) * 6 * k, y - 11 * k, 4.0f * k, 12.0f * k, q2 < p.missiles ? LIP : fade(INK, .55f));
    else if (p.weapon != W_RIFLE)
        for (int q2 = 0; q2 < tmin(G.magSize(), 16); q2++)
            u.rect(W - m - (q2 + 1) * 6 * k, y - 11 * k, 4.0f * k, 12.0f * k,
                   q2 < p.ammo ? (p.weapon == W_SHOTGUN ? HURT : PAPER) : fade(INK, .55f));
    else
        u.textf(W - m, y - 13 * k, p.ammo <= G.magSize() / 5 ? HURT : PAPER, 2 * k, 2, "%d", p.ammo);
    u.textf(W - m, H - m - 1 * k, DUSK, k, 2, "%s", WNAME[p.weapon]);
    if (G.lock >= 0)
        for (size_t i = 0; i < G.en.size(); i++)
            if (G.en[i].id == G.lock) {
                float x, yy;
                vec3 d = delta(G.center(G.en[i]), F.view.cam);
                if (project(d, x, yy)) {
                    x = floorf(x);
                    yy = floorf(yy);
                    float s = floorf(tmax(8.0f * k, EDEF[G.en[i].type].rad * 1.5f / (len(d) * F.view.ty) * H * .5f)),
                          a = 5.0f * k;
                    for (int q2 = 0; q2 < 4; q2++) {
                        float sx = q2 & 1 ? 1.0f : -1.0f, sy = q2 & 2 ? 1.0f : -1.0f;
                        u.rect(sx > 0 ? x + s - a : x - s, yy + sy * s, a, (float)k, HURT);
                        u.rect(x + sx * s, sy > 0 ? yy + s - a : yy - s, (float)k, a, HURT);
                    }
                }
            }
    u.textf(cx, H - m - 4 * k, fade(DUSK, .9f), k, 1, "%.0f m/s", len(p.vel));
    char n[32];
    num(n, G.score);
    u.whole();
    u.text(m, m, n, PAPER, fit(n, W * .5f - 84 * k - m, 3, k));
    brief(n, G.purse);
    u.textf(m, m + 26 * k, G.canBuy ? LIP : DUSK, k, 0, "%s to spend%s", n, G.canBuy ? "   tab" : "");
    float ml = G.mult();
    u.textf(W - m, m, ml >= 2 ? LIP : PAPER, 3 * k, 2, "x%.2f", ml);
    float fw = 60.0f * k, fr = G.flow * 4 - floorf(G.flow * 4);
    u.rect(W - m - fw, m + 25 * k, fw, 2.0f * k, fade(INK, .55f));
    u.rect(W - m - fw, m + 25 * k, fw * fr, 2.0f * k, LIP);
    u.textf(W - m, m + 31 * k, DUSK, k, 2, p.ground ? "get off the ground" : "flow");
    float tw = 96.0f * k, ty = m;
    int boss = -1, bl[4], nb = 0;
    for (size_t i = 0; i < G.en.size(); i++)
        if (Game::isBoss(G.en[i].type) && !G.en[i].dead) {
            boss = (int)i;
            if (nb < 4) bl[nb++] = (int)i;
        }
    if (G.level < ENDLESS) {
        const StageDef& sd = STAGES[G.level];
        ActDef a = G.actNow();
        int left = tmax(0, (int)ceilf(a.secs - G.actT)), after = G.act + 1 < sd.n ? sd.a[G.act + 1].kind : -1;
        float q = G.gate ? 1 : clampf((G.act + (G.actOn ? G.actFrac() : 0)) / sd.n, 0, 1), far_ = len(delta(G.beaconPos, G.mid()));
        if (G.gate)
            u.textf(cx, m, LIP, k, 1, "swing to the gate  %.0f m", len(delta(G.gatePos, G.mid())));
        else if (boss >= 0)
            u.textf(cx, m, LIME, k, 1, "bring it down");
        else if (a.kind == A_RACE)
            u.textf(cx, m, left < 10 ? HURT : LIP, k, 1, "ring %d of %d  %d:%02d", tmin(G.ringN + 1, RINGS), RINGS, left / 60, left % 60);
        else if (a.kind == A_CHASE)
            u.textf(cx, m, left < 10 ? HURT : LIP, k, 1, "catch the thief  %d:%02d", left / 60, left % 60);
        else if (a.kind == A_BEACON && far_ < BEACON_R)
            u.textf(cx, m, LIP, k, 1, "stay close  %d%%", (int)(G.charge * 100));
        else if (a.kind == A_BEACON)
            u.textf(cx, m, LIP, k, 1, "to the beacon  %.0f m", far_);
        else if (a.kind == A_HUNT && after == A_DUO && G.level)
            u.textf(cx, m, PAPER, k, 1, "%s and %s in %d:%02d", EDEF[E_MOTHER + G.level].name, EDEF[E_MOTHER + G.level - 1].name,
                    left / 60, left % 60);
        else if (a.kind == A_HUNT && (after == A_BOSS || after == A_DUO))
            u.textf(cx, m, PAPER, k, 1, "%s in %d:%02d", EDEF[E_MOTHER + G.level].name, left / 60, left % 60);
        else
            u.textf(cx, m, PAPER, k, 1, "stay alive  %d:%02d", left / 60, left % 60);
        u.rect(cx - tw / 2, m + 10 * k, tw, 3.0f * k, fade(INK, .55f));
        u.rect(cx - tw / 2, m + 10 * k, tw * q, 3.0f * k, LIP);
        for (int i = 1; i < sd.n; i++) u.rect(floorf(cx - tw / 2 + tw * i / sd.n), m + 9 * k, (float)k, 5.0f * k, INK);
        ty = m + 17 * k;
    }
    if (G.level == SECRET) {
        if (G.gate) u.textf(cx, m, LIP, k, 1, "swing to the gate  %.0f m", len(delta(G.gatePos, G.mid())));
    } else {
        u.textf(cx, ty, G.threatFlash > 0 && ((int)(G.threatFlash * 12) & 1) ? LIME : fade(PAPER, .85f), k, 1,
                G.ev                                              ? "threat %d   %s"
                : G.level == ENDLESS && boss < 0 && G.threat % 2 ? "threat %d   a boss at the next"
                                                                  : "threat %d",
                G.threat, EVNAME[G.ev]);
        if (G.level == ENDLESS) {
            u.rect(cx - tw / 2, ty + 9 * k, tw, 2.0f * k, fade(INK, .55f));
            if (boss < 0) u.rect(cx - tw / 2, ty + 9 * k, tw * clampf(G.threatT / STEP_SECS, 0, 1), 2.0f * k, LIME);
        }
    }
    vec3 goal;
    if (G.target(goal)) {
        vec3 d = delta(goal, F.view.cam);
        float x, yy;
        bool on = project(d, x, yy) && x > 10 * k && x < W - 10 * k && yy > 10 * k && yy < H - 10 * k;
        if (!on) {
            float a = wrapAngle(yawOf(d) - p.yaw);
            x = floorf(cx + sinf(a) * H * .34f);
            yy = floorf(cy - cosf(a) * H * .30f);
        } else {
            x = floorf(x);
            yy = floorf(yy);
        }
        float s = 9.0f * k;
        for (int i = 0; i < 4; i++) {
            float sx = i & 1 ? 1.0f : -1.0f, sy = i & 2 ? 1.0f : -1.0f;
            for (int q = 0; q < 9; q++) u.rect(x + sx * (s - q * k), yy + sy * q * k, (float)k, (float)k, LIP);
        }
    }
    for (int b = 0; b < nb; b++) {
        int i = bl[b];
        const Enemy& e = G.en[i];
        float w = W * (nb > 1 ? .22f : .36f), bx = cx + (nb > 1 ? (b - (nb - 1) * .5f) * (w + 12 * k) : 0);
        bool sh = e.shield || G.weakness(e) < 1;
        Col bc = sh ? C(.35f, .75f, 1.0f, 1) : G.weakness(e) > 1 ? LIP : LIME;
        u.textf(bx, m + 40 * k, bc, k, 1, G.weakness(e) > 1 ? "%s  open" : "%s", EDEF[e.type].name);
        u.rect(bx - w / 2 - k, m + 50 * k, w + 2 * k, 6.0f * k, fade(INK, .7f));
        u.rect(bx - w / 2, m + 51 * k, w * clampf(e.hp / e.maxHp, 0, 1), 4.0f * k, bc);
    }
    for (size_t i = 0; i < G.en.size(); i++) {
        const Enemy& e = G.en[i];
        vec3 d = delta(G.center(e), F.view.cam);
        float L = len(d), x, yy;
        bool danger = e.type == E_WASP ? L < 40
                                       : (e.type == E_LANCER && e.charge > .15f) || (e.type == E_SHEARS && p.hooked && L < 50) ||
                                             Game::isBoss(e.type);
        if (!danger || L > 140) continue;
        bool on = project(d, x, yy) && x > 0 && x < W && yy > 0 && yy < H;
        if (on) continue;
        float a = wrapAngle(yawOf(d) - p.yaw);
        u.rect(floorf(cx + sinf(a) * H * .40f) - 2 * k, floorf(cy - cosf(a) * H * .36f) - 2 * k, 5.0f * k, 5.0f * k, LIME);
        u.rect(floorf(cx + sinf(a) * H * .40f) - k, floorf(cy - cosf(a) * H * .36f) - k, 3.0f * k, 3.0f * k, INK);
    } // something dangerous is behind you
    if (G.trickT > 0 && G.trickShow >= 0) {
        float a = tmin(1.0f, G.trickT * 2.5f);
        if (G.chain > 1)
            u.textf(cx, cy + 23 * k, fade(LIME, a), k, 1, "%s  x%d", TNAME[G.trickShow], G.chain);
        else
            u.textf(cx, cy + 23 * k, fade(LIME, a), k, 1, "%s", TNAME[G.trickShow]);
    } // the trick you just pulled, and how long the chain is
    y = cy + 34 * k;
    for (int i = (int)G.pops.size() - 1; i >= 0; i--) {
        Pop& o = G.pops[i];
        float a = tmin(1.0f, (2.2f - o.age) * 2);
        Col c = { o.col.x, o.col.y, o.col.z, a };
        u.textf(cx, y, c, o.big ? 2 * k : k, 1, "%s", o.s);
        y += (o.big ? 19 : 11) * k;
    }
    if (G.bossTipT > 0 && boss >= 0) {
        const char* t = EDEF[G.bossTip].tip;
        float tw2 = Ui::width(t, k) + 12.0f * k;
        u.rect(floorf(cx - tw2 / 2), m + 58 * k, tw2, 15.0f * k, fade(INK, .6f));
        u.textf(cx, m + 62 * k, LIP, k, 1, "%s", t);
    }
    if (G.banner > 0 && G.now > .1f && boss < 0) {
        float a = tmin(1.0f, G.banner) * smooth(3.5f, 3.1f, G.banner);
        const char* nm = THEMES[G.level].name;
        int bk = fit(nm, W - 40 * k, 4, k);
        u.textf(cx, floorf(H * .25f), fade(PAPER, a), bk, 1, "%s", nm);
        if (G.level < ENDLESS)
            u.textf(cx, floorf(H * .25f) + 9 * bk, fade(LIP, a), k, 1, "level %d: %s", G.level + 1, EDEF[G.level].name);
        else if (G.level == SECRET)
            u.textf(cx, floorf(H * .25f) + 9 * bk, fade(LIP, a), k, 1, "something is waiting");
        else
            u.textf(cx, floorf(H * .25f) + 9 * bk, fade(LIP, a), k, 1, "upgrades have no limit here");
    }
    if ((G.tipN || (G.level == 0 && G.now < 18)) && !G.dead) {
        bool teach = G.level == 0 && G.now < 18;
        const char* t = !teach                     ? EDEF[G.tipQ[0]].tip
                        : G.now < 6                ? "hold right mouse to throw a rope at almost anything"
                        : G.now < 12               ? "hold space on the rope to reel in. let go to fly"
                        : G.p.weapon == W_REVOLVER ? "one click, one shot. touch the ground and your multiplier is x1"
                                                   : "touch the ground and your multiplier drops to x1";
        float tw2 = Ui::width(t, k) + 12.0f * k;
        u.rect(floorf(cx - tw2 / 2), floorf(H * .72f) - 5 * k, tw2, 17.0f * k, fade(INK, .6f));
        u.textf(cx, floorf(H * .72f), teach ? PAPER : LIME, k, 1, "%s", t);
    }
}

struct Sky {
    vec3 c[10];
    float night;
};
static const Sky
    SKIES[9] = { // horizon away, horizon at the sun, overhead, below, sun, cloud shade, cloud lit, sunlight, bounce, top light
        { { { .74f, .75f, .74f },
            { 1, .82f, .56f },
            { .24f, .44f, .53f },
            { .72f, .63f, .62f },
            { 1, .97f, .84f },
            { .52f, .49f, .58f },
            { 1, .90f, .77f },
            { 1.02f, .80f, .55f },
            { .62f, .52f, .47f },
            { .29f, .38f, .43f } },
          0 }, // late afternoon
        { { { .66f, .63f, .62f },
            { 1, .70f, .44f },
            { .20f, .36f, .43f },
            { .62f, .47f, .50f },
            { 1, .93f, .74f },
            { .43f, .36f, .47f },
            { 1, .80f, .63f },
            { 1.05f, .68f, .40f },
            { .60f, .44f, .40f },
            { .25f, .35f, .41f } },
          0 }, // golden hour
        { { { .62f, .67f, .58f },
            { 1, .84f, .52f },
            { .17f, .33f, .31f },
            { .53f, .56f, .49f },
            { 1, .97f, .76f },
            { .37f, .42f, .42f },
            { .95f, .90f, .70f },
            { .98f, .82f, .46f },
            { .50f, .52f, .40f },
            { .22f, .34f, .31f } },
          0 }, // pollen haze
        { { { .56f, .50f, .46f },
            { .98f, .60f, .34f },
            { .22f, .26f, .29f },
            { .48f, .39f, .38f },
            { 1, .80f, .52f },
            { .33f, .28f, .31f },
            { .86f, .64f, .50f },
            { .98f, .60f, .36f },
            { .50f, .40f, .36f },
            { .25f, .29f, .33f } },
          .2f }, // smoke
        { { { .24f, .22f, .36f },
            { .92f, .44f, .36f },
            { .06f, .09f, .19f },
            { .21f, .18f, .33f },
            { 1, .70f, .46f },
            { .13f, .12f, .25f },
            { .52f, .38f, .50f },
            { .62f, .36f, .34f },
            { .31f, .25f, .38f },
            { .14f, .17f, .26f } },
          .9f }, // just after sundown
        { { { .56f, .38f, .38f },
            { 1, .50f, .28f },
            { .20f, .15f, .25f },
            { .44f, .26f, .31f },
            { 1, .80f, .52f },
            { .29f, .17f, .26f },
            { .92f, .52f, .42f },
            { 1.02f, .54f, .32f },
            { .52f, .33f, .32f },
            { .25f, .22f, .30f } },
          .3f }, // red
        { { { .60f, .55f, .74f },
            { 1, .74f, .74f },
            { .19f, .20f, .43f },
            { .53f, .44f, .66f },
            { 1, .95f, .96f },
            { .36f, .31f, .53f },
            { 1, .82f, .86f },
            { .95f, .68f, .68f },
            { .52f, .43f, .56f },
            { .27f, .29f, .42f } },
          .4f }, // before dawn
        { { { .27f, .31f, .35f },
            { 1, .62f, .36f },
            { .04f, .07f, .11f },
            { .19f, .19f, .24f },
            { .03f, .03f, .05f },
            { .10f, .10f, .15f },
            { .62f, .45f, .38f },
            { .78f, .50f, .36f },
            { .30f, .27f, .29f },
            { .14f, .18f, .22f } },
          .8f }, // eclipse
        { { { .20f, .16f, .26f },
            { .70f, .36f, .62f },
            { .03f, .02f, .07f },
            { .14f, .10f, .18f },
            { .95f, .70f, 1.0f },
            { .09f, .07f, .14f },
            { .42f, .30f, .50f },
            { .62f, .42f, .70f },
            { .24f, .18f, .30f },
            { .12f, .10f, .20f } },
          .9f }
    }; // the hollow
static void setSky(int level, float threat) {
    int a = level, b = level;
    float t = 0;
    if (level == SECRET)
        a = b = 8;
    else if (level >= ENDLESS) {
        float q = fmodf(tmax(0.0f, threat - LV[ENDLESS].threat) / 4.0f, 8.0f);
        a = (int)q;
        b = (a + 1) & 7;
        t = smooth(.5f, 1, q - a);
    }
    for (int i = 0; i < 10; i++) F.pal[i] = mix(SKIES[a].c[i], SKIES[b].c[i], t);
    F.night = lerpf(SKIES[a].night, SKIES[b].night, t);
    S.dark = G.running ? G.dark : 0;
    if (S.dark > 0) { // blackout: the sky goes nearly out and every window with it
        static const float K[10] = { .16f, .22f, .12f, .14f, .30f, .14f, .20f, .16f, .20f, .20f };
        for (int i = 0; i < 10; i++) {
            float g = dot(F.pal[i], V(.3f, .55f, .15f));
            F.pal[i] = mix(F.pal[i], mix(F.pal[i], V(g * .75f, g * .95f, g * 1.35f), .7f) * K[i], S.dark);
        }
        F.night = lerpf(F.night, -1.1f, S.dark);
    }
}
static void buildView(vec3 cam, float yaw, float pitch, float roll, float fov) {
    ViewDesc& v = F.view;
    v.cam = cam;
    Xf m = xfLook(cam, yaw, pitch);
    v.f = -m.z;
    v.r = rotAxis(m.x, v.f, roll);
    v.u = rotAxis(m.y, v.f, roll);
    v.ty = tanf(fov * PI / 360);
    v.tx = v.ty * R.W / R.H;
    v.zn = .05f;
    v.zf = 420;
}

// Run round each boss at 32 m/s, 30 m out, at its height, never changing height, never shooting. Every boss should keep hitting you.
static int circleTest() {
    Land& l = G.land;
    int caught = 0;
    for (int t = E_MOTHER; t <= E_MAW; t++) {
        G.start(4242, SECRET, RUN_SECRET, W_RIFLE, t >= E_TWIN ? t - E_TWIN : 0);
        G.spawnT = 1e9f;
        G.bossOut = true;
        vec3 q = V(0, 0, 0);
        for (int k2 = 0; k2 < 40000; k2++) {
            vec3 z = V(rnd() * WORLD, rnd(8, 22), rnd() * WORLD);
            if (l.freeAt(z, 34)) {
                q = z;
                break;
            }
        }
        G.p.pos = q + V(30, 0, 0);
        G.spawnBoss(t);
        int b = -1;
        for (size_t e = 0; e < G.en.size(); e++)
            if (G.en[e].type == t) b = (int)e;
        if (b < 0) {
            LOG("  circling %s: could not place it", EDEF[t].name);
            continue;
        }
        for (size_t e = 0; e < G.en.size(); e++) {
            G.en[e].warp = 0;
            G.en[e].pos = canon(q + (G.en[e].pos - G.en[b].pos) * 0);
        }
        int id = G.en[b].id;
        Cmd c = {};
        int hits = 0, seen = 0, frames = 0;
        float lost = 0, ang = 0;
        vec3 anchor = G.center(G.en[b]), prevTo = V(0, 0, 0);
        for (int i = 0; i < 60 * 40; i++) {
            int bi = G.find(id);
            if (bi < 0) break;
            anchor = anchor + delta(G.center(G.en[bi]), anchor) * (1 - expf(-.33f / 60));
            vec3 bc = anchor;
            ang += 32.0f / 30 / 60;
            vec3 to2 = canon(bc + V(cosf(ang) * 30, -1.2f, sinf(ang) * 30));
            G.p.vel = i ? delta(to2, prevTo) * 60.0f : V(-sinf(ang), 0, cosf(ang)) * 32;
            G.p.pos = to2;
            prevTo = to2;
            G.p.hooked = false;
            G.p.hp = 1e6f;
            G.p.invuln = 0;
            G.update(c, 1 / 60.0f);
            frames++;
            seen += l.sees(G.center(G.en[G.find(id) >= 0 ? G.find(id) : 0]), G.mid());
            if (G.p.hp < 1e6f) {
                hits++;
                lost += 1e6f - G.p.hp;
            }
        }
        LOG("  circling %s: hit %d times, %.0f damage in 40 s (saw you %.0f%% of the time)", EDEF[t].name, hits, lost,
            100.0f * seen / tmax(frames, 1));
        caught += hits >= 3;
    }
    return caught;
}
// The upgrade economy over a whole campaign: the bot can't die, buys the cheapest thing it can, and we log what it owns at each gate.
static void econTest() {
    int total = 0;
    for (int u = 0; u < U_COUNT; u++) total += UPS[u].max;
    static const u32 seeds[3] = { 4242, 90210, 777 };
    for (int sk = 0; sk < 2; sk++)
        for (int rn = 0; rn < 3; rn++) {
            float skill = sk ? .95f : .6f;
            g_rng = 500 + rn * 31 + sk;
            G.start(seeds[rn], 0);
            memset((void*)&G.bot, 0, sizeof G.bot);
            Cmd c;
            int maxedAt = 0;
            for (int i = 0; i < 60 * 60 * 130; i++) {
                G.p.hp = G.maxHp();
                G.autopilot(c, 1 / 60.0f, skill);
                G.update(c, 1 / 60.0f);
                if (G.dead) break;
                if (G.cleared) {
                    int own = 0;
                    for (int u = 0; u < U_COUNT; u++) own += G.up[u];
                    long long left = 0;
                    for (int u = 0; u < U_COUNT; u++) {
                        for (int n = G.up[u]; n < UPS[u].max; n++) left += G.costAt(u, n);
                    }
                    if (own >= total && !maxedAt) maxedAt = G.level + 1;
                    LOG("econ %.2f run %d: stage %d done at %.0f s, earned %lld, owns %d of %d levels, damage %d, %lld still to "
                        "buy",
                        skill, rn, G.level + 1, G.now, G.spent + G.purse, own, total, G.up[U_DMG], left);
                    if (G.level == LEVELS - 1) break;
                    G.enter(G.level + 1);
                }
            }
            LOG("econ %.2f run %d: everything bought by stage %d", skill, rn, maxedAt);
        }
}
// only: 0 runs everything. 1 to 6 run one part each; the parts don't depend on each other, so they can run side by side.
static int selfTest(int only) {
    DWORD began = GetTickCount();
    auto part = [&](int k) { return !only || only == k; };
    int bad = 0;
    auto ck = [&](bool ok, const char* f, ...) {
        char b[256];
        va_list a;
        va_start(a, f);
        vsnprintf(b, 256, f, a);
        va_end(a);
        LOG("%s  %s", ok ? "pass" : "FAIL", b);
        if (!ok) bad++;
    };
    Land& l = G.land;
    u32 seeds[6] = { 1, 77, 4242, 90210, 555555, 999983 };
    auto openAir = [&](float r) {
        for (int k = 0; k < 20000; k++) {
            vec3 q = V(rnd() * WORLD, rnd(5, 25), rnd() * WORLD);
            if (l.freeAt(q, r)) return q;
        }
        return V(0, 0, 0);
    };
    if (part(1)) {
        for (int s = 0; s < 10; s++) {
            float seam = 0, hook = 0, N = 0, fewest = 1e9f, perch = 1e9f, ms = 0;
            bool okStart = true;
            u32 thingN = 0;
            for (int q = 0; q < 4; q++) {
                LARGE_INTEGER a, b, f;
                QueryPerformanceFrequency(&f);
                QueryPerformanceCounter(&a);
                G.makeWorld(seeds[q], s);
                QueryPerformanceCounter(&b);
                ms = tmax(ms, (float)((b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart));
                thingN = tmax(thingN, (u32)l.things.size());
                fewest = tmin(fewest, (float)l.nBuild);
                perch = tmin(perch, (float)l.perch.size());
                if (!l.freeAt(l.start + V(0, 1, 0), .5f)) okStart = false;
                for (int i = 0; i < 512; i++) {
                    seam = tmax(seam, fabsf(l.ceil_(-.5f, (float)i) - l.ceil_(.5f, (float)i)));
                    seam = tmax(seam, fabsf(l.ceil_((float)i, -.5f) - l.ceil_((float)i, .5f)));
                }
                for (int i = 0; i < 500; i++) {
                    vec3 p = V(rnd() * WORLD, rnd(-25, 35), rnd() * WORLD);
                    if (!l.freeAt(p, .6f)) continue;
                    N++;
                    vec3 pt, n;
                    int e;
                    for (int k = 0; k < 6; k++)
                        if (G.findHook(p, dirFrom(k * PI / 3, k & 1 ? .7f : 1.15f), pt, n, e)) {
                            hook++;
                            break;
                        }
                }
            }
            ck(seam < 3 && fewest > 25 && perch > 80 && hook > N * .97f && okStart && thingN < 15000,
               "%s: at least %.0f buildings, %.0f perches, at most %u objects; a rope finds something from %.1f%% of the air; "
               "grows in %.0f ms",
               l.th->name, fewest, perch, thingN, 100 * hook / N, ms);
        }
        {
            G.makeWorld(1, 0);
            float a = l.h[999];
            G.makeWorld(2, 0);
            ck(a != l.h[999], "every seed grows a different world");
            a = l.h[500];
            size_t n = l.things.size();
            l.generate(2, 0);
            ck(a == l.h[500] && n == l.things.size(), "the same seed always grows the same world");
        }
        {
            int wrong = 0, n = 0;
            for (int i = 0; i < 4000; i++) {
                vec3 o = V(rnd() * WORLD, rnd(-40, 45), rnd() * WORLD);
                if (!l.freeAt(o, .3f)) continue;
                vec3 d = norm(V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)));
                Hit h;
                if (!l.cast(o, d, 100, h)) continue;
                n++;
                vec3 a = o + d * tmax(0.0f, h.t - .12f), b = o + d * (h.t + .12f);
                vec3 q;
                float da = 9, db = 9;
                l.near_(a, 1, [&](const Shape& s) { da = tmin(da, Land::dist(s, delta(a, s.c), q)); });
                l.near_(b, 1, [&](const Shape& s) { db = tmin(db, Land::dist(s, delta(b, s.c), q)); });
                da = tmin(da, l.ceil_(a.x, a.z) - a.y);
                db = tmin(db, l.ceil_(b.x, b.z) - b.y);
                if (da < -.1f || db > .13f) wrong++;
            }
            ck(wrong < n / 100, "rays and solids agree (%d of %d off)", wrong, n);
        }
        {
            G.start(4242, 0);
            G.spawnT = 1e9f;
            Player& p = G.p;
            Cmd c = {};
            c.yaw = p.yaw;
            for (int i = 0; i < 90; i++) {
                G.threatT = 0;
                G.update(c, 1 / 60.0f);
            }
            ck(p.ground && len(p.vel) < .3f, "standing still stays still");
            float y0 = p.pos.y, top = y0;
            c.jump = c.jumpHit = true;
            for (int i = 0; i < 60; i++) {
                G.update(c, 1 / 60.0f);
                c.jumpHit = false;
                top = tmax(top, p.pos.y);
            }
            ck(top > y0 + 1.6f && top < y0 + 3.2f, "jump clears %.1f m", top - y0);
            vec3 ap;
            bool ok = false;
            for (int k = 0; k < 4000 && !ok; k++) {
                vec3 q = V(rnd() * WORLD, rnd(5, 25), rnd() * WORLD);
                Hit h;
                if (l.freeAt(q, 9) && l.cast(q, norm(V(0, .75f, -.66f)), 50, h) && h.t > 18) {
                    p.pos = q;
                    ap = q;
                    ok = true;
                }
            }
            p.vel = V(0, 0, 0);
            p.ground = false;
            c = Cmd();
            c.hook = true;
            c.yaw = 0;
            c.pitch = asinf(.75f);
            float maxL = 0, vmax = 0;
            bool hk = false;
            for (int i = 0; i < 100; i++) {
                G.threatT = 0;
                G.update(c, 1 / 60.0f);
                if (p.hooked) {
                    hk = true;
                    maxL = tmax(maxL, len(delta(p.anchor, G.mid())) - p.rope);
                }
                vmax = tmax(vmax, len(p.vel));
            }
            ck(ok && hk && maxL < 1.6f && vmax > 9, "rope holds: worst stretch %.2f m, swing reached %.0f m/s", maxL, vmax);
            c.hook = false;
            G.update(c, 1 / 60.0f);
            ck(!p.hooked, "letting go lets go");
            p.pos.y = FALL_Y + .5f;
            p.vel = V(0, -20, 0);
            p.invuln = 0;
            float hp = p.hp;
            G.update(c, 1 / 30.0f);
            ck(p.vel.y > 40 && p.hp < hp && p.hp > 0, "falling costs %.0f health and the updraft throws you back", hp - p.hp);
        }
        {
            G.start(4242, 0);
            G.spawnT = 1e9f;
            G.purse = 100000;
            float d0 = G.dmg(), r0 = G.rate();
            int c0 = G.cost(U_DMG);
            long long sc = G.score;
            G.buy(U_DMG);
            G.buy(U_RATE);
            G.buy(U_JUMP);
            ck(G.dmg() > d0 && G.rate() > r0 && G.up[U_JUMP] == 1 && G.cost(U_DMG) > c0 && G.purse < 100000 && G.score == sc,
               "buying raises stats and price and leaves the score alone");
            G.purse = 0;
            ck(!G.buy(U_HP), "no credit");
            Player& p = G.p;
            Cmd c = {};
            for (int k = 0; k < 5000; k++) {
                vec3 q = V(rnd() * WORLD, rnd(0, 25), rnd() * WORLD);
                if (l.freeAt(q, 6)) {
                    p.pos = q;
                    break;
                }
            }
            p.vel = V(0, -5, 0);
            p.ground = false;
            p.coyote = p.wallT = 0;
            c.yaw = p.yaw;
            G.update(c, 1 / 60.0f);
            c.jumpHit = true;
            G.update(c, 1 / 60.0f);
            ck(p.vel.y > 8, "air jump works in the air (vy %.1f)", p.vel.y);
        }
        {
            G.start(4242, 0);
            G.spawnT = 1e9f;
            Enemy e = {};
            e.type = E_GNAT;
            e.id = 99;
            e.hp = e.maxHp = 34;
            e.fire = 99;
            Cmd c = {};
            c.yaw = G.p.yaw;
            c.pitch = G.p.pitch;
            e.pos = canon(G.eye() + dirFrom(c.yaw, c.pitch) * 14);
            e.face = V(0, 0, 1);
            G.en.push_back(e);
            c.fire = true;
            for (int i = 0; i < 90 && G.kills == 0; i++) {
                if (!G.en.empty()) {
                    G.en[0].pos = canon(G.eye() + dirFrom(c.yaw, c.pitch) * 14);
                    G.en[0].vel = V(0, 0, 0);
                }
                G.update(c, 1 / 60.0f);
            }
            ck(G.kills == 1 && G.score >= 100 && G.purse > G.score && G.purse <= G.score * PURSE_K + 10,
               "the rifle kills and pays (%lld points, %lld to spend, %d shots)", G.score, G.purse, G.shots);
            float a = G.eHp(), b = G.eDmg();
            G.threat = 10;
            ck(G.eHp() > a * 1.8f && G.eDmg() > b * 1.4f, "threat 10: enemies have x%.1f health and hit x%.1f as hard", G.eHp(),
               G.eDmg());
        }
        {
            G.start(4242, 0);
            G.spawnT = 1e9f;
            Cmd c = {};
            G.p.pos = openAir(12);
            G.p.ground = false;
            Hit h;
            vec3 d = norm(V(.3f, 1, 0));
            l.cast(G.eye(), d, 90, h);
            G.p.hooked = true;
            G.p.anchor = canon(G.eye() + d * h.t);
            G.p.rope = h.t;
            G.p.hookHeld = 1;
            c.hook = true;
            c.yaw = G.p.yaw;
            G.spawnAt(E_SHEARS, G.p.pos + V(6, 6, 0), V(0, 0, 0), false);
            G.en[0].fire = 0;
            bool cut = false;
            float t = 0;
            for (; t < 5 && !cut; t += 1 / 60.0f) {
                G.update(c, 1 / 60.0f);
                for (size_t q = 0; q < G.pops.size(); q++)
                    if (!strcmp(G.pops[q].s, "rope cut")) cut = true;
            }
            ck(cut, "shears cut the rope (%.1f s)", t);
        }
        {
            G.start(4242, 0);
            G.spawnT = 1e9f;
            vec3 q = openAir(12);
            G.p.pos = q;
            G.spawnAt(E_GNAT, q + V(8, 0, 0), V(0, 0, 0), false);
            G.spawnAt(E_SHEPHERD, q + V(10, 2, 3), V(0, 0, 0), false);
            Cmd c = {};
            G.update(c, 1 / 60.0f);
            float h0 = G.en[0].hp;
            bool sh = G.en[0].shield;
            G.damage(0, 20, G.en[0].pos, V(1, 0, 0));
            float lost = h0 - G.en[0].hp;
            G.damage(1, 1e6f, G.en[1].pos, V(1, 0, 0));
            G.update(c, 1 / 60.0f);
            ck(sh && lost < 4 && !G.en[0].shield, "a shepherd shields its flock (20 damage became %.0f) until it dies", lost);
        }
        {
            G.start(4242, 0);
            G.spawnT = 1e9f;
            vec3 q = openAir(12);
            G.p.pos = q;
            G.p.vel = V(0, 0, 0);
            G.spawnAt(E_MINE, G.mid() + V(2, 0, 0), V(0, 0, 0), true);
            Cmd c = {};
            float hp = G.p.hp;
            for (int i = 0; i < 130; i++) {
                G.p.pos = q;
                G.p.vel = V(0, 0, 0);
                G.update(c, 1 / 60.0f);
            }
            ck(G.p.hp < hp && G.en.empty() && G.kills == 0, "a mine goes off when you get close (%.0f damage)", hp - G.p.hp);
            G.spawnAt(E_HIVE, q + V(30, 0, 0), V(0, 0, 0), false);
            G.en[0].fire = 0;
            for (int i = 0; i < 20; i++) {
                G.p.pos = q;
                G.update(c, 1 / 60.0f);
            }
            ck(G.en.size() >= 3 && G.en[1].minion, "a hive hatches wasps");
        }
        { // shield
            float lost[3];
            for (int q = 0; q < 3; q++) {
                G.start(4242, 0);
                G.spawnT = 1e9f;
                vec3 a = openAir(16);
                G.p.weapon = W_SHIELD;
                G.p.pos = a + V(0, 0, 4.2f);
                G.p.yaw = 0;
                G.p.pitch = 0;
                G.p.ground = false;
                G.p.vel = V(0, 1, -(12.0f + q * 12));
                G.spawnAt(E_BELL, a + V(0, 1, 0), V(0, 0, 0), false);
                G.en[0].fire = 99;
                float h = G.en[0].hp = G.en[0].maxHp = 5000;
                Cmd c = {};
                for (int i = 0; i < 60 && G.en[0].hp == h; i++) {
                    G.en[0].pos = canon(a + V(0, 1, 0));
                    G.en[0].vel = V(0, 0, 0);
                    G.update(c, 1 / 60.0f);
                }
                lost[q] = h - G.en[0].hp;
            }
            ck(lost[0] > 5 && lost[1] > lost[0] * 2.2f && lost[2] > lost[1] * 1.7f,
               "shield damage follows speed: %.0f at 12 m/s, %.0f at 24, %.0f at 36", lost[0], lost[1], lost[2]);
            G.p.vel = V(0, 0, 0);
            G.p.invuln = 0;
            G.p.hp = 100;
            G.p.guard = 1;
            G.hurt(20, G.eye() + G.look() * 20, "a bolt");
            float front = G.p.hp;
            G.p.invuln = 0;
            G.hurt(20, G.eye() - G.look() * 20, "a bolt");
            ck(front == 100 && G.p.hp <= 80, "shield stops what comes from the front and nothing else");
            G.en.clear();
            Cmd c = {};
            c.fire = c.fireHit = true;
            G.p.lungeCd = 0;
            G.p.pos = openAir(10);
            G.p.vel = V(0, 0, 0);
            G.update(c, 1 / 60.0f);
            ck(dot(G.p.vel, G.look()) > 15, "lunge works (%.0f m/s)", len(G.p.vel));
        }
        { // missiles
            int hit = 0;
            for (int q = 0; q < 12; q++) {
                G.start(4242, 0);
                G.spawnT = 1e9f;
                vec3 a = openAir(17);
                G.p.pos = a + V(0, -1, 14);
                G.p.yaw = 0;
                G.p.pitch = 0;
                G.p.weapon = W_MISSILE;
                G.p.ground = false;
                G.spawnAt(E_GNAT, a + V(rnd(-5, 5), rnd(-3, 3), -8), V(0, 0, 0), false);
                G.en[0].hp = G.en[0].maxHp = 900;
                G.en[0].fire = 99;
                Cmd c = {};
                c.fire = true;
                G.update(c, 1 / 60.0f);
                c.fire = false;
                vec3 pp = G.p.pos;
                for (int i = 0; i < 150 && G.en[0].hp > 899; i++) {
                    G.p.pos = pp;
                    G.p.vel = V(0, 0, 0);
                    G.en[0].vel = V(12 * sinf(i * .05f + q), 5 * cosf(i * .07f), 0);
                    G.update(c, 1 / 60.0f);
                }
                if (!G.en.empty() && G.en[0].hp < 880) hit++;
            }
            ck(hit >= 10, "missiles chase a dodging target (%d of 12 hit)", hit);
            G.start(4242, 0);
            G.spawnT = 1e9f;
            vec3 a = openAir(12);
            G.p.pos = a;
            G.spawnAt(E_GNAT, a + V(9, 0, 0), V(0, 0, 0), false);
            G.spawnAt(E_GNAT, a + V(11, 0, 0), V(0, 0, 0), false);
            G.blast(a + V(10, 0, 0));
            ck(G.en[0].dead && G.en[1].dead, "one blast can take several");
            G.start(4242, 0);
            G.p.ground = true;
            G.p.vel = V(0, 0, 0);
            G.blast(G.p.pos);
            ck(G.p.vel.y > 9 && G.p.hp == 100, "rocket jump: %.0f m/s up, no harm done", G.p.vel.y);
        }
    }
    // what the review of December 2026 found, so that none of it comes back
    if (part(1)) {
        auto hold = [&](vec3 q) {
            G.spawnT = 1e9f;
            G.threatT = 0;
            G.p.hp = 1e6f;
            G.p.pos = q;
            G.p.vel = V(0, 0, 0);
        };
        auto first = [&](int t) {
            for (size_t i = 0; i < G.en.size(); i++)
                if (!G.en[i].dead && G.en[i].type == t) return (int)i;
            return -1;
        };
        const float DT = 1 / 60.0f;
        {
            int least = 600;
            for (int n = 1; n <= 61; n += 5) {
                G.start(4242, ENDLESS);
                G.up[U_DASH] = n;
                vec3 q = openAir(12);
                int land = 0;
                for (int i = 0; i < 600; i++) {
                    Cmd c = {};
                    c.dash = true;
                    hold(q);
                    G.update(c, DT);
                    G.p.hp = 1000;
                    G.hurt(10, q, "x");
                    land += G.p.hp < 1000;
                }
                least = tmin(least, land);
            }
            ck(least > 270, "no amount of air dash makes you untouchable (%d of 600 hits land at worst)", least);
        }
        {
            G.start(4242, SECRET, RUN_SECRET, W_RIFLE, 2);
            G.bossOut = true;
            vec3 q = openAir(14);
            hold(q);
            bool ok = G.spawnBoss(E_SWARM);
            for (int i = 0; i < 300; i++) {
                hold(q);
                G.update(Cmd(), DT);
                int s = first(E_SWARM);
                if (s < 0 || G.en[s].open > 0 || !G.en[s].shield) ok = false;
            }
            ck(ok && G.countWhere(E_DRONE, -1) >= 4, "the swarm arrives shut, with its drones out");
        }
        {
            G.start(4242, 4);
            G.bossOut = true;
            vec3 q = openAir(14);
            hold(q);
            G.spawnBoss(E_KING);
            for (int i = 0; i < 120; i++) {
                hold(q);
                G.update(Cmd(), DT);
            }
            vec3 far_ = q;
            for (int k = 0; k < 40000; k++) {
                vec3 z = V(rnd() * WORLD, rnd(5, 25), rnd() * WORLD);
                if (l.freeAt(z, 6) && len(delta(z, G.en[first(E_KING)].pos)) > 200) {
                    far_ = z;
                    break;
                }
            }
            bool ok = len(delta(far_, G.en[first(E_KING)].pos)) > 200;
            for (int i = 0; i < 60 * 12; i++) {
                hold(far_);
                G.update(Cmd(), DT);
                int s = first(E_KING);
                if (s < 0 || G.en[s].open > 0) ok = false;
            }
            ck(ok && G.countWhere(E_GNAT, -1) == 4, "running away doesn't cost the shepherd king its guard (%d of 4 left)",
               G.countWhere(E_GNAT, -1));
        }
        {
            int n[2];
            for (int sh = 0; sh < 2; sh++) {
                G.start(4242, 4);
                G.spawnT = 1e9f;
                G.p.pos = openAir(14);
                G.spawnBoss(E_KING);
                while (G.en[0].hp > G.en[0].maxHp * .5f) {
                    G.en[0].shield = sh != 0;
                    G.en[0].warp = 0;
                    G.damage(0, 40, G.en[0].pos, V(1, 0, 0));
                }
                n[sh] = (int)G.orbs.size();
            }
            ck(n[0] == n[1] && n[0] <= 10, "a shielded boss gives no more health than an open one (%d and %d orbs to half)", n[1],
               n[0]);
        }
        {
            G.start(4242, SECRET, RUN_SECRET, W_RIFLE, 0);
            G.bossOut = true;
            vec3 q = openAir(14);
            hold(q);
            G.spawnBoss(E_TWIN);
            G.en[0].warp = 0;
            G.damage(0, 1e9f, G.en[0].pos, V(1, 0, 0));
            bool paid = G.score > 0;
            for (int i = 0; i < 60 * 9; i++) {
                hold(q);
                G.update(Cmd(), DT);
            }
            float close = 1e9f;
            for (int i = 0; i < 60 * 20; i++) {
                hold(q);
                G.update(Cmd(), DT);
                if (i > 300 && G.countWhere(E_TWIN, -1) == 2) {
                    int a = first(E_TWIN), b = -1;
                    for (size_t e = a + 1; e < G.en.size(); e++)
                        if (G.en[e].type == E_TWIN) b = (int)e;
                    if (b >= 0) close = tmin(close, len(delta(G.en[a].pos, G.en[b].pos)));
                }
            }
            int back = -1;
            for (size_t e = 0; e < G.en.size(); e++)
                if (G.en[e].revived) back = (int)e;
            long long s0 = G.score;
            if (back >= 0) {
                G.en[back].warp = 0;
                G.damage(back, 1e9f, G.en[back].pos, V(1, 0, 0));
            }
            ck(paid && back >= 0 && G.score == s0 && close > 15,
               "a twin pays once however often it is called back, and comes back in step (%.0f m apart at least)", close);
        }
        {
            G.start(4242, 3);
            G.stall = 30;
            G.spawnAt(E_GNAT, G.p.pos + V(9, 0, 0), V(0, 0, 0), false);
            G.damage(0, 1e6f, G.en[0].pos, V(1, 0, 0));
            long long s0 = G.score;
            G.stall = 500;
            G.spawnAt(E_GNAT, G.p.pos + V(9, 0, 0), V(0, 0, 0), false);
            G.damage(1, 1e6f, G.en[1].pos, V(1, 0, 0));
            ck(s0 > 0 && G.score == s0 && G.kills == 2, "nobody gets rich while threat stands still");
        }
        {
            G.start(4242, 0);
            G.dead = true;
            G.spawnAt(E_GNAT, G.p.pos + V(9, 0, 0), V(0, 0, 0), false);
            G.damage(0, 1e6f, G.en[0].pos, V(1, 0, 0));
            ck(G.en[0].dead && !G.score && !G.kills, "nothing scores once you're dead");
        }
        {
            G.start(4242, 0, RUN_CAMPAIGN, W_SHIELD);
            G.p.guard = 1;
            G.p.hp = 100;
            vec3 f = G.eye() + G.look() * 5;
            G.hurt(40, f, "a ring", true);
            float ring = 100 - G.p.hp;
            G.p.hp = 100;
            int n = 0;
            while (G.p.breakT <= 0 && n < 100) {
                G.p.invuln = 0;
                G.hurt(10, f, "a bolt");
                n++;
            }
            bool broke = !G.covered(f);
            for (int i = 0; i < 60 * 6; i++) {
                G.spawnT = 1e9f;
                Cmd c = {};
                c.yaw = G.p.yaw;
                c.pitch = G.p.pitch;
                G.update(c, DT);
            }
            ck(fabsf(ring - 20) < .1f && broke && n > 4 && n < 20 && G.p.breakT <= 0 && G.p.stam > .9f,
               "the shield halves a ring, breaks after %d more bolts, and mends", n);
        }
        {
            G.start(4242, 0, RUN_CAMPAIGN, W_SHIELD);
            float r0 = G.ramDamage(30), g0 = G.guardK();
            G.up[U_RATE] = 3;
            G.up[U_SPLIT] = 2;
            vec3 q = openAir(12);
            G.p.pos = q;
            G.spawnAt(E_GNAT, q + V(3, 0, 0), V(0, 0, 0), false);
            G.spawnAt(E_GNAT, q + V(6, 0, 0), V(0, 0, 0), false);
            float h = G.en[1].hp;
            G.ram(0, V(1, 0, 0), 20);
            ck(G.ramDamage(30) > r0 * 1.2f && G.guardK() > g0 * 1.4f && G.en[1].hp < h,
               "every upgrade does something for the shield");
        }
        {
            G.start(4242, 0, RUN_CAMPAIGN, W_REVOLVER);
            float best = 0;
            auto dps = [&](int w) {
                G.p.weapon = w;
                return w == W_REVOLVER ? G.magSize() * G.revDmg() / (G.magSize() * tmax(G.revGap(), .2f) + G.reloadNow())
                                       : G.magSize() * G.dmg() * 1.35f / (G.magSize() / G.rate() + G.reloadNow());
            };
            float a = dps(W_REVOLVER), b = dps(W_RIFLE);
            G.up[U_RATE] = 10;
            G.up[U_DMG] = 12;
            float c = dps(W_REVOLVER), d = dps(W_RIFLE);
            G.p.weapon = W_REVOLVER;
            best = 1 / G.revGap();
            ck(b > a && d > c && best < 6.1f,
               "the rifle beats the revolver it replaces: %.0f to %.0f a second, %.0f to %.0f fully upgraded; the revolver never "
               "needs more than %.0f clicks a second",
               b, a, d, c, best);
        }
        {
            int n = 0, hit = 0;
            for (int t = 0; t < E_TYPES; t++) {
                G.start(4242, 0);
                G.en.clear();
                G.spawnAt(t, V(100, 5, 100), V(0, 0, 0), false);
                Enemy& e = G.en[0];
                e.face = norm(V(.4f, .1f, 1));
                const ModelBuilder& mb = models();
                MeshRange r = mb.range[EDEF[t].mesh];
                Xf m = G.pose(e);
                for (u32 i = 0; i + 2 < r.count; i += 3 * tmax(1u, r.count / 240)) {
                    vec3 q = V(0, 0, 0);
                    for (int k = 0; k < 3; k++) {
                        const float* v = mb.v[r.first + i + k].p;
                        q += V(v[0], v[1], v[2]) * (1 / 3.0f);
                    }
                    vec3 w = mul(m, q), o = w + norm(V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1))) * 30;
                    vec3 d = norm(w - o);
                    float a = G.hitRay(e, o, d, 60);
                    n++;
                    hit += a >= 0 && a <= 30.1f;
                }
            }
            ck(n > 1000 && hit >= n - 2, "every part of every enemy you can see can be hit (%d of %d shots)", hit, n);
        }
        { // near misses count, but not through walls, and never instead of what you are really aiming at
            G.start(4242, 0);
            vec3 o = openAir(12), d = V(0, 0, 1), at;
            for (int k = 0; k < 4000; k++) {
                d = norm(V(rnd(-1, 1), rnd(-.4f, .4f), rnd(-1, 1)));
                Hit h;
                bool clear = !l.cast(o, d, 95, h);
                for (int i = 0; i < 12 && clear; i++)
                    clear = !l.cast(o, norm(d + V(cosf(i * .52f), sinf(i * .52f), sinf(i * 1.7f)) * .09f), 95, h);
                if (clear) break;
            }
            vec3 side = norm(cross(d, V(0, 1, 0)));
            float wide[4][3] = {}, old[3] = {}, dist[3] = { 20, 40, 80 };
            for (int r = 0; r < 3; r++) {
                G.en.clear();
                G.spawnAt(E_GNAT, o + d * dist[r], V(0, 0, 0), false);
                for (float x = 0; x < 8; x += .05f) {
                    vec3 q = norm(d * dist[r] + side * x);
                    if (G.hitRay(G.en[0], o, q, 95) >= 0) old[r] = x;
                    for (int kind = 1; kind < 4; kind++) {
                        float best = 95;
                        if (G.findHit(o, q, kind, best, at) == 0) wide[kind][r] = x;
                    }
                }
            }
            ck(wide[1][1] > old[1] * 1.6f && wide[2][1] > wide[1][1] && wide[3][1] > old[1] && wide[2][2] < 5,
               "shots forgive: a gnat 20, 40, 80 m away is hit within %.1f, %.1f, %.1f m by the rifle, %.1f, %.1f, %.1f by the "
               "revolver, "
               "%.1f, %.1f, %.1f by a pellet (its body alone: %.1f, %.1f, %.1f)",
               wide[1][0], wide[1][1], wide[1][2], wide[2][0], wide[2][1], wide[2][2], wide[3][0], wide[3][1], wide[3][2], old[0],
               old[1], old[2]);
            G.en.clear();
            G.spawnAt(E_GNAT, o + d * 25 + side * 1.6f, V(0, 0, 0), false);
            G.spawnAt(E_GNAT, o + d * 40, V(0, 0, 0), false);
            float best = 95;
            bool exact = G.findHit(o, d, 2, best, at) == 1;
            best = 95;
            bool behind = G.findHit(o, -d, 2, best, at) >= 0;
            int n = 0, through = 0;
            for (int k = 0; k < 4000 && n < 200; k++) {
                vec3 w = norm(V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)));
                Hit h;
                if (!l.cast(o, w, 90, h)) continue;
                G.en.clear();
                G.spawnAt(E_GNAT, o + w * (h.t + 4), V(0, 0, 0), false);
                best = h.t;
                n++;
                through += G.findHit(o, w, 2, best, at) >= 0;
            }
            ck(exact && !behind && n > 50 && !through,
               "a shot goes to what is under the crosshair first, never behind you, never through a wall (%d of %d)", through, n);
        }
        {
            int n = 0, got = 0, solid = 0;
            for (int lv = 0; lv < 8; lv += 2) {
                G.makeWorld(4242, lv);
                for (size_t i = 0; i < l.shapes.size(); i++) {
                    const Shape& s = l.shapes[i];
                    if (!s.soft || i % 5) continue;
                    n++;
                    Hit h;
                    vec3 o = s.c + V(s.rad + 1.5f, 0, 0);
                    got += l.cast(canon(o), V(-1, 0, 0), s.rad + 1.5f, h, true);
                    solid += !l.freeAt(canon(s.c), .01f);
                }
            }
            ck(n > 500 && got > n * .97f,
               "a rope catches on trees, cars and lamps (%d of %d), and you fly through them (%d touch something solid)", got, n,
               solid);
        }
        {
            G.start(4242, 0);
            vec3 q = openAir(12);
            for (int i = 0; i < 60 * 110; i++) {
                G.p.hp = 1e6f;
                G.p.pos = q;
                G.p.vel = V(0, 0, 0);
                G.update(Cmd(), DT);
                if (i % 30 == 0)
                    for (size_t e = 0; e < G.en.size(); e++) G.en[e].dead = true;
            }
            ck(G.seen[E_GNAT] && G.seen[E_WASP] && !G.seen[E_SOWER], "stage one has wasps from its second act");
        }
        { // leaving, saving, carrying on
            Config keep = cfg;
            char tp[MAX_PATH];
            snprintf(tp, sizeof tp, "%sselftest.cfg", g_dir);
            cfg.perk[P_RIFLE] = 1;
            syncUnlocks();
            memset(cfg.best, 0, sizeof cfg.best);
            cfg.run = RunSave();
            g_mine = Best();
            g_sc = SC_PLAY;
            G.start(777, 2, RUN_CAMPAIGN, W_RIFLE);
            G.score = 5000;
            G.kills = 7;
            G.lived = 90;
            leave();
            bool a = cfg.best[0].score == 5000;
            G.score = 8000;
            leave();
            a = a && cfg.best[0].score == 8000 && !cfg.best[1].score;
            G.up[U_DMG] = 4;
            G.up[U_HP] = 2;
            G.purse = 1234;
            G.p.hp = 71;
            G.cleared = true;
            g_sc = cleared();
            bool b = g_sc == SC_NEXT && cfg.run.on && cfg.run.level == 2;
            b = b && saveTo(tp) && saveTo(tp);
            cfg.run = RunSave();
            memset(cfg.best, 0, sizeof cfg.best);
            loadFrom(tp);
            b = b && cfg.run.on && cfg.best[0].score == 8000;
            G.start(1, 0);
            g_mine = Best();
            if (cfg.run.on) carryOn();
            b = b && g_sc == SC_NEXT && G.score == 8000 && G.purse == 1234 && G.up[U_DMG] == 4 && G.up[U_HP] == 2 &&
                fabsf(G.p.hp - 71) < .1f && G.kills == 7 && G.runSeed == 777 && G.level == 2 && G.p.weapon == W_RIFLE;
            G.enter(3);
            G.score = 9000;
            g_sc = SC_PLAY;
            record();
            b = b && cfg.best[0].score == 9000 && !cfg.best[1].score && G.up[U_DMG] == 4;
            endRun();
            b = b && !cfg.run.on;
            remove(tp);
            cfg = keep;
            g_mine = Best();
            g_sc = SC_TITLE;
            g_rank = -1;
            ck(a, "leaving a run keeps its score, once");
            ck(b, "a campaign carries on from its last gate, until you die");
        }
    }
    if (part(2))
        for (int w = 0; w < W_COUNT; w++) {
            int RUNS = 4, lv = 0;
            float t = 0;
            bool sane = true;
            int kl = 0;
            for (int rn = 0; rn < RUNS; rn++) {
                g_rng = 500 + rn * 31;
                G.start(seeds[rn], 0, RUN_CAMPAIGN, w);
                memset((void*)&G.bot, 0, sizeof G.bot);
                Cmd c;
                for (int i = 0; i < 60 * 60 * 8 && !G.dead; i++) {
                    G.autopilot(c, 1 / 60.0f, .7f);
                    G.update(c, 1 / 60.0f);
                    if (G.cleared) {
                        if (G.level >= LEVELS - 1) break;
                        G.enter(G.level + 1);
                    }
                    if (!(fabsf(G.p.pos.y) < 130) || !(len(G.p.vel) < 300) ||
                        G.p.pos.y + 1.0f > l.ceil_(G.p.pos.x, G.p.pos.z) + .6f)
                        sane = false;
                }
                lv += G.level + 1;
                t += G.lived;
                kl += G.kills;
            }
            ck(sane && kl > RUNS * 8, "%s only: reaches level %.1f in %.0f s, %.1f kills a minute", WNAME[w], lv / (float)RUNS,
               t / RUNS, kl / (t / 60));
        }
    if (part(6)) {
        {
            int good = 0;
            bool carry = false;
            for (int lvl = 0; lvl < LEVELS; lvl++) {
                G.start(4242, lvl);
                Cmd c = {};
                G.spawnT = 1e9f;
                const StageDef& sd = STAGES[lvl];
                int want = 0, got = 0, t0 = G.threat;
                for (int i = 0; i < sd.n; i++) want += sd.a[i].kind == A_BOSS ? 1 : sd.a[i].kind == A_DUO ? 2 : 0;
                for (int i = 0; i < 60 * 400 && !G.gate; i++) { // do what every act asks for, the quick way
                    G.p.hp = 1e6f;
                    int k2 = G.actNow().kind;
                    if (G.actOn && k2 == A_RACE && i % 60 == 0) G.p.pos = G.ringPos - V(0, 1, 0);
                    if (G.actOn && k2 == A_BEACON) G.p.pos = G.beaconPos - V(0, 1, 0);
                    int th = G.actOn && k2 == A_CHASE ? G.find(G.thief) : -1;
                    if (th >= 0) {
                        G.en[th].warp = 0;
                        G.damage(th, 1e9f, G.en[th].pos, V(1, 0, 0));
                    }
                    for (size_t q = 0; q < G.en.size(); q++)
                        if (Game::isBoss(G.en[q].type) && !G.en[q].dead) {
                            got++;
                            G.en[q].warp = 0;
                            G.en[q].shield = false;
                            G.en[q].open = 1;
                            G.damage(q, 1e9f, G.en[q].pos, V(1, 0, 0));
                        }
                    G.update(c, 1 / 60.0f);
                }
                bool b = got == want && G.threat == t0 + sd.n - 1;
                LOG("  level %d: %d acts in %.0f s with nobody to fight, threat %d to %d", lvl + 1, sd.n, G.levelT, t0, G.threat);
                bool g = G.gate;
                long long s0 = G.score;
                G.p.pos = G.gatePos - V(0, 1, 0);
                G.up[U_DMG] = 3;
                G.update(c, 1 / 60.0f);
                if (b && g && G.cleared && G.score > s0)
                    good++;
                else
                    LOG("  level %d: %d of %d bosses, gate %d, cleared %d", lvl + 1, got, want, g, G.cleared);
                if (lvl == 0) {
                    G.enter(1);
                    carry = G.level == 1 && G.up[U_DMG] == 3 && !G.gate && l.theme == 1;
                }
            }
            ck(good == LEVELS && carry,
               "every level plays through all its acts and bosses to the gate; upgrades come with you (%d of %d)", good, LEVELS);
        }
        { // the city's events
            const float DT = 1 / 60.0f;
            int land_ = 0, hits = 0, cars = 0, carHit = 0, foes = 0, sane = 1;
            for (int kind = EV_METEOR; kind < EV_COUNT; kind++) {
                G.start(4242, 3);
                G.spawnT = 1e9f;
                vec3 q = openAir(14);
                G.actOn = G.beginAct();
                G.startEvent(kind, 40);
                float drift = 0, dk = 0;
                size_t had = 0;
                for (int i = 0; i < 60 * 38; i++) {
                    G.actT = 0;
                    G.p.hp = 1e6f;
                    G.p.pos = q;
                    G.p.vel = V(0, 0, 0);
                    G.p.ground = false;
                    G.p.invuln = 0;
                    if (i % 120 == 0 && kind == EV_METEOR) {
                        for (size_t e = 0; e < G.en.size(); e++) G.en[e].dead = true;
                        G.spawnAt(E_SOWER, q + V(rnd(-9, 9), 7, rnd(-9, 9)), V(0, 0, 0), true);
                        G.en.back().fire = 99;
                    }
                    G.update(Cmd(), DT);
                    drift = tmax(drift, len(V(G.p.vel.x, 0, G.p.vel.z)));
                    dk = tmax(dk, G.dark);
                    if (kind == EV_METEOR) {
                        land_ += G.meteors.size() < had;
                        had = G.meteors.size();
                        hits += G.p.hp < 1e6f;
                        foes = G.kills;
                    }
                    if (kind == EV_TRAFFIC) {
                        cars = tmax(cars, G.countWhere(E_CAR, -1));
                        carHit += G.p.hp < 1e6f;
                    }
                }
                for (int i = 0; i < 60 * 8; i++) {
                    G.actT = 0;
                    G.p.hp = 1e6f;
                    G.p.pos = q;
                    G.update(Cmd(), DT);
                }
                if (G.ev || G.dark > .05f || G.gust > .05f || !G.meteors.empty()) sane = 0;
                if (kind == EV_GALE && drift < .1f) sane = 0;
                if (kind == EV_DARK && dk < .9f) sane = 0;
            }
            ck(sane && land_ > 15 && hits > 0 && hits < 40 && foes > 0,
               "events start and stop; standing still under a meteor shower: %d land, %d hurt you, %d enemies killed", land_, hits,
               foes);
            ck(cars >= 5, "rush hour brings convoys (%d cars at once, hit %d times standing still)", cars, carHit);
        }
        { // each new upgrade does what it says
            const float DT = 1 / 60.0f;
            vec3 q;
            auto fresh = [&](int weapon) {
                G.start(4242, 0, RUN_CAMPAIGN, weapon);
                G.spawnT = 1e9f;
                q = openAir(16);
                G.p.pos = q;
                G.p.ground = false;
            };
            auto still = [&](float secs) {
                for (int i = 0; i < (int)(secs * 60); i++) {
                    G.p.hp = 1e6f;
                    G.p.pos = q;
                    G.p.vel = V(0, 0, 0);
                    Cmd c = {};
                    c.hook = G.p.hooked;
                    G.update(c, DT);
                }
            };
            fresh(W_RIFLE);
            G.up[U_PET] = 1;
            G.spawnAt(E_BELL, q + V(12, 0, 0), V(0, 0, 0), true);
            still(4);
            bool pet = G.en.empty() || G.en[0].hp < G.en[0].maxHp;
            fresh(W_RIFLE);
            G.up[U_BOUNCE] = 1;
            G.spawnAt(E_GNAT, q + V(12, 0, 0), V(0, 0, 0), true);
            G.spawnAt(E_GNAT, q + V(14, 4, 0), V(0, 0, 0), true);
            G.arcs(G.center(G.en[0]), 0, 10, 1);
            bool ric = G.en[1].hp < G.en[1].maxHp && G.en[0].hp == G.en[0].maxHp;
            fresh(W_RIFLE);
            G.up[U_THROW] = 1;
            G.spawnAt(E_GNAT, q + G.look() * 5, V(0, 0, 0), true);
            G.en[0].hp = G.en[0].maxHp = 5000;
            G.p.hooked = true;
            G.p.hookEnemy = G.en[0].id;
            G.p.anchor = G.en[0].pos;
            G.letGo(true);
            bool fl = G.en[0].flung > 0 && len(G.en[0].vel) > 50;
            vec3 from = G.en[0].pos;
            still(2);
            bool thr = fl && !G.en.empty() && G.en[0].hp < 5000 && G.en[0].flung <= 0;
            float flew = G.en.empty() ? 0 : len(delta(G.en[0].pos, from));
            fresh(W_RIFLE);
            G.up[U_WIRE] = 1;
            G.spawnAt(E_BELL, q + V(0, 5, 0), V(0, 0, 0), true);
            G.p.hooked = true;
            G.p.hookEnemy = -1;
            G.p.anchor = q + V(0, 15, 0);
            G.p.rope = 15;
            for (int i = 0; i < 20; i++) G.liveWire(DT);
            bool wire = G.en[0].hp < G.en[0].maxHp;
            fresh(W_RIFLE);
            G.spawnAt(E_CAR, q + V(0, 6, 0), G.look() * 27, true);
            G.en[0].aim = norm(V(G.look().x, 0, G.look().z));
            G.p.hooked = true;
            G.p.hookEnemy = G.en[0].id;
            G.p.anchor = G.center(G.en[0]);
            G.p.rope = 6;
            float tow = 0;
            for (int i = 0; i < 90; i++) {
                Cmd c = {};
                c.hook = true;
                c.yaw = G.p.yaw;
                G.p.hp = 1e6f;
                G.update(c, DT);
                tow = tmax(tow, len(V(G.p.vel.x, 0, G.p.vel.z)));
            }
            ck(pet && ric && thr && wire && tow > 15,
               "new upgrades: sidekick shoots %d, ricochet jumps %d, slingshot hurls and smashes %d (%.0f m), live wire burns %d; a car "
               "tows you at %.0f m/s",
               pet, ric, thr, flew, wire, tow);
        }
        { // bosses: each one does its thing for half a minute without breaking anything, and each can be brought down
            int fine = 0, acted = 0;
            for (int t = E_MOTHER; t <= E_MAW; t++) {
                G.start(4242, t >= E_TWIN ? SECRET : t - E_MOTHER, RUN_CAMPAIGN, W_RIFLE, t >= E_TWIN ? t - E_TWIN : 0);
                G.spawnT = 1e9f;
                vec3 q = openAir(14);
                G.p.pos = q;
                G.p.hp = 1e6f;
                G.spawnBoss(t);
                G.bossOut = true;
                int b0 = 0;
                bool sane = !G.en.empty();
                Cmd c = {};
                for (int i = 0; i < 60 * 30; i++) {
                    G.p.hp = 1e6f;
                    G.p.invuln = 0;
                    G.update(c, 1 / 60.0f);
                    b0 += (int)G.bolts.size() > 0 || G.en.size() > 2 || G.p.hurtT > 0;
                    for (size_t e = 0; e < G.en.size(); e++)
                        if (!(fabsf(G.en[e].pos.y) < 200) || !(G.en[e].hp == G.en[e].hp)) sane = false;
                }
                if (b0 > 30) acted++;
                for (int r2 = 0; r2 < 6; r2++) {
                    for (size_t e = 0; e < G.en.size(); e++)
                        if (Game::isBoss(G.en[e].type)) {
                            G.en[e].warp = 0;
                            G.en[e].shield = false;
                            G.en[e].open = 1;
                            G.damage(e, 1e9f, G.en[e].pos, V(1, 0, 0));
                        }
                    G.update(c, 1 / 60.0f);
                }
                int left = 0;
                for (size_t e = 0; e < G.en.size(); e++) left += Game::isBoss(G.en[e].type);
                if (sane && !left)
                    fine++;
                else
                    LOG("  %s: sane %d, %d bosses left", EDEF[t].name, sane, left);
            }
            ck(fine == 12 && acted == 12, "all twelve bosses fight (%d) and fall (%d)", acted, fine);
            {
                int caught = circleTest();
                ck(caught == 12, "circling doesn't save you: %d of 12 bosses keep hitting a player who runs round them", caught);
            }
            G.start(4242, SECRET, RUN_SECRET, W_RIFLE, 0);
            G.spawnT = 1e9f;
            vec3 q = openAir(14);
            G.p.pos = q;
            G.spawnBoss(E_TWIN);
            G.bossOut = true;
            int tw = G.countWhere(E_TWIN, -1);
            for (size_t e = 0; e < G.en.size(); e++)
                if (G.en[e].type == E_TWIN) {
                    G.en[e].warp = 0;
                    G.damage(e, 1e9f, G.en[e].pos, V(1, 0, 0));
                    break;
                }
            Cmd c = {};
            int after = 0;
            for (int i = 0; i < 60 * 10; i++) {
                G.p.hp = 1e6f;
                G.update(c, 1 / 60.0f);
            }
            after = G.countWhere(E_TWIN, -1);
            ck(tw == 2 && after == 2, "kill one twin and the other brings it back (%d, then %d)", tw, after);
            G.start(4242, SECRET, RUN_SECRET, W_RIFLE, 2);
            G.spawnT = 1e9f;
            G.p.pos = q;
            G.spawnBoss(E_SWARM);
            G.bossOut = true;
            for (int i = 0; i < 60 * 9; i++) {
                G.p.hp = 1e6f;
                G.update(c, 1 / 60.0f);
            }
            int sw = -1;
            for (size_t e = 0; e < G.en.size(); e++)
                if (G.en[e].type == E_SWARM) sw = (int)e;
            bool held = sw >= 0 && G.en[sw].shield;
            for (size_t e = 0; e < G.en.size(); e++)
                if (G.en[e].type == E_DRONE) G.en[e].dead = true;
            G.update(c, 1 / 60.0f);
            for (size_t e = 0; e < G.en.size(); e++)
                if (G.en[e].type == E_SWARM) sw = (int)e;
            ck(held && sw >= 0 && !G.en[sw].shield, "the swarm's heart is shut while its drones live, open when they're gone");
            G.start(4242, 4);
            G.spawnT = 1e9f;
            G.p.pos = q;
            G.spawnBoss(E_KING);
            G.bossOut = true;
            for (int i = 0; i < 60 * 3; i++) {
                G.p.hp = 1e6f;
                G.update(c, 1 / 60.0f);
            }
            int kg = -1;
            for (size_t e = 0; e < G.en.size(); e++)
                if (G.en[e].type == E_KING) kg = (int)e;
            bool kh = kg >= 0 && G.en[kg].shield;
            float h0 = kg >= 0 ? G.en[kg].hp : 0;
            if (kg >= 0) {
                G.en[kg].warp = 0;
                G.damage(kg, 100, G.en[kg].pos, V(1, 0, 0));
            }
            ck(kh && kg >= 0 && h0 - G.en[kg].hp < 35, "the shepherd king hides behind its guard (100 damage became %.0f)",
               h0 - (kg >= 0 ? G.en[kg].hp : 0));
            G.start(4242, SECRET, RUN_SECRET, W_RIFLE, 3);
            G.spawnT = 1e9f;
            G.p.pos = q;
            G.p.vel = V(0, 0, 0);
            G.spawnBoss(E_MAW);
            G.bossOut = true;
            int mw = 0;
            G.en[mw].warp = 0;
            G.en[mw].pos = canon(q + V(0, 0, -40));
            G.en[mw].mode = 0;
            G.en[mw].modeT = 0;
            G.p.ground = false;
            float pulled = 0;
            for (int i = 0; i < 60; i++) {
                G.p.hp = 1e6f;
                G.p.pos = q;
                vec3 v0 = G.p.vel;
                G.update(c, 1 / 60.0f);
                pulled += dot(G.p.vel - v0, V(0, 0, -1));
                G.p.vel = V(0, 0, 0);
            }
            ck(pulled > 3 && G.en[mw].open > 0, "the maw breathes in, pulls you toward it, and is open while it does (%.1f m/s)",
               pulled);
        }
        { // endless: a boss every second threat level, a new enemy after each, then several bosses at once
            G.start(4242, ENDLESS);
            G.secretMask = 15;
            G.spawnT = 1e9f;
            Cmd c = {};
            int bosses = 0, most = 0;
            bool order = true;
            for (int step = 0; step < 34; step++) {
                G.threatT = STEP_SECS;
                G.p.hp = 1e6f;
                G.update(c, 1 / 60.0f);
                int now = 0;
                for (size_t e = 0; e < G.en.size(); e++)
                    if (Game::isBoss(G.en[e].type)) {
                        now++;
                        if (step < 16 && G.en[e].type != E_MOTHER + bosses) order = false;
                    }
                most = tmax(most, now);
                bosses += now > 0 && step < 16;
                for (size_t e = 0; e < G.en.size(); e++)
                    if (Game::isBoss(G.en[e].type)) {
                        G.en[e].warp = 0;
                        G.en[e].shield = false;
                        G.en[e].open = 1;
                        G.damage(e, 1e9f, G.en[e].pos, V(1, 0, 0));
                    }
                for (int f = 0; f < 4; f++) G.update(c, 1 / 60.0f);
            }
            ck(order && G.intro == REGULAR && G.secretShown == 15 && most >= 2,
               "endless: bosses in campaign order, everyone in by threat 16, then the secret ones, then %d at once (threat %d)",
               most, G.threat);
        }
    }
    if (part(1)) {
        { // the rules you asked for
            G.start(4242, 0);
            G.spawnT = 1e9f;
            Cmd c = {};
            G.flow = 2;
            G.p.pos = G.land.start + V(0, .1f, 0);
            G.p.vel = V(0, -1, 0);
            for (int i = 0; i < 10; i++) G.update(c, 1 / 60.0f);
            ck(G.p.ground && G.mult() == 1, "touching the ground puts the multiplier back to x1");
            G.start(4242, 0, RUN_CAMPAIGN, W_REVOLVER);
            G.spawnT = 1e9f;
            c = Cmd();
            c.yaw = G.p.yaw;
            c.fire = true;
            int s0 = G.shots;
            c.fireHit = true;
            G.update(c, 1 / 60.0f);
            c.fireHit = false;
            for (int i = 0; i < 60; i++) G.update(c, 1 / 60.0f);
            int held = G.shots - s0;
            for (int i = 0; i < 4; i++) {
                c.fireHit = true;
                for (int f = 0; f < 15; f++) {
                    G.update(c, 1 / 60.0f);
                    c.fireHit = false;
                }
            }
            ck(held == 1 && G.shots - s0 == 5 && G.magSize() == 6,
               "the revolver fires once a click, six to a cylinder (%d held, %d clicked)", held, G.shots - s0);
            G.start(4242, 0, RUN_CAMPAIGN, W_SHOTGUN);
            G.spawnT = 1e9f;
            G.p.pos = openAir(10);
            G.p.ground = false;
            G.p.vel = V(0, 0, 0);
            c = Cmd();
            c.yaw = 0;
            c.pitch = 0;
            c.fire = c.fireHit = true;
            G.update(c, 1 / 60.0f);
            ck(dot(G.p.vel, G.look()) < -8 && G.trails.size() >= 9,
               "the shotgun throws nine pellets and you backwards (%.0f m/s)", -dot(G.p.vel, G.look()));
        }
        { // the tree is sound: every parent comes closer to the root, no two share a place, the pictures are whole
            bool ok = true;
            int all = 0;
            for (int i = 0; i < P_COUNT; i++) {
                const PerkDef& d = PERKS[i];
                ok = ok && d.max >= 1 && d.max <= 3 && d.branch >= 0 && d.branch < BRANCHES && fabsf(d.turn) <= 30 && d.row >= 1 && d.row <= RINGS_OUT &&
                     d.row == (d.parent < 0 ? 1 : PERKS[d.parent].row + 1) && (d.parent < 0 || PERKS[d.parent].branch == d.branch) &&
                     strlen(d.name) <= 12;
                for (int q = 0; q < d.max; q++) {
                    all += d.cost[q];
                    ok = ok && d.cost[q] > 0;
                }
            }
            for (int i = 0; i < IC_COUNT; i++)
                if (strlen(ICONS[i]) != 121) {
                    ok = false;
                    LOG("  icon %d has %d dots", i, (int)strlen(ICONS[i]));
                }
            ck(ok, "the tree hangs together: %d things on it, %d crowns for all of it", (int)P_COUNT, all);
            // at the smallest and at the largest picture: nothing overlaps, and the keys alone reach everything
            Config keep = cfg;
            int minGap = 999, lost = 0;
            static const int PIC[5][2] = { { 480, 270 }, { 640, 360 }, { 960, 540 }, { 420, 236 }, { 512, 384 } };
            int rw = R.W, rh = R.H, rs = R.scale;
            R.scale = 1;
            for (int z = 0; z < 5; z++) {
                R.W = PIC[z][0];
                R.H = PIC[z][1];
                F.clear();
                g_uiCheck = true;
                g_sc = SC_TREE;
                g_at = 0;
                tree();
                g_uiCheck = false;
                std::vector<Spot> all2 = g_spots;
                for (size_t a = 0; a < all2.size(); a++)
                    for (size_t b = 0; b < a; b++) {
                        const Spot &s = all2[a], &q = all2[b];
                        float gx = tmax(s.x - q.x - q.w, q.x - s.x - s.w), gy = tmax(s.y - q.y - q.h, q.y - s.y - s.h);
                        minGap = tmin(minGap, (int)floorf(tmax(gx, gy) / UK() + .01f));
                    }
                std::vector<int> been(1, P_RIFLE);
                for (size_t a = 0; a < been.size(); a++)
                    for (int d = 0; d < 4; d++) {
                        g_at = been[a];
                        Page::nav(d == 0 ? -1 : d == 1 ? 1 : 0, d == 2 ? -1 : d == 3 ? 1 : 0);
                        if (std::find(been.begin(), been.end(), g_at) == been.end()) been.push_back(g_at);
                    }
                lost += (int)all2.size() - (int)been.size();
            }
            R.W = rw;
            R.H = rh;
            R.scale = rs;
            g_sc = SC_TITLE;
            cfg = keep;
            ck(minGap >= 1 && !lost, "the wheel: things on it stay %d dots apart or more, and the keys reach all but %d of them", minGap, lost);
        }
        { // bosses pay crowns, once a campaign, twice as much the first time ever; practice pays nothing
            Config keep = cfg;
            g_noSave = true;
            cfg = Config();
            memset(G.perk, 0, sizeof G.perk);
            g_auto = false;
            auto fell = [&](int lv, int kind, int type) {
                G.spawnBoss(type);
                int had = G.crowns;
                for (size_t e = 0; e < G.en.size(); e++)
                    if (G.en[e].type == type && !G.en[e].dead) {
                        G.en[e].warp = 0;
                        G.en[e].shield = false;
                        G.en[e].open = 1;
                        G.damage(e, 1e9f, G.en[e].pos, V(1, 0, 0));
                    }
                (void)lv, (void)kind;
                bankCrowns();
                return G.crowns - had;
            };
            G.bossSeen = 0;
            G.start(4242, 0, RUN_CAMPAIGN, W_REVOLVER);
            int a = fell(0, 0, E_MOTHER), a2 = fell(0, 0, E_MOTHER);
            G.start(4242, 0, RUN_CAMPAIGN, W_REVOLVER);
            int b = fell(0, 0, E_MOTHER);
            G.start(4242, 6, RUN_CAMPAIGN, W_REVOLVER);
            int c = fell(6, 0, E_TAILOR), c2 = fell(6, 0, E_QUEEN);
            G.start(4242, 0, RUN_PRACTICE, W_REVOLVER);
            int d = fell(0, 0, E_MOTHER);
            G.start(4242, SECRET, RUN_SECRET, W_REVOLVER, 0);
            int s = fell(9, 0, E_TWIN), s2 = fell(9, 0, E_TWIN);
            G.start(4242, ENDLESS);
            int e1 = fell(8, 0, E_MOTHER), e2 = fell(8, 0, E_TWIN);
            ck(a == 2 && !a2 && b == 1 && c == 6 && c2 == 1 && !d && s == 10 && s2 == 3 && e1 == 1 && e2 == 1 &&
                   cfg.crowns == 2 + 1 + 7 + 13 + 2,
               "bosses drop crowns: %d, again %d, next run %d, late %d and %d, practice %d, secret %d then %d, endless %d and %d", a, a2, b,
               c, c2, d, s, s2, e1, e2);
            // buying: not without the crowns, not before what it hangs from
            cfg.crowns = 5;
            bool buy = !buyPerk(P_SHIELD) && buyPerk(P_RIFLE) && !buyPerk(P_RIFLE) && buyPerk(P_SHIELD) && !buyPerk(P_MISSILE) &&
                       cfg.crowns == 1 && cfg.weapons == 7 && !endlessOpen();
            cfg.crowns = 999;
            for (int round = 0; round < 12; round++)
                for (int p = 0; p < P_COUNT; p++)
                    if (perkCan(p)) buyPerk(p);
            bool full = cfg.weapons == 31 && endlessOpen() && nextPerk() < 0 && !perkAny();
            char tp[MAX_PATH];
            snprintf(tp, sizeof tp, "%sselftree.cfg", g_dir);
            Config was = cfg;
            bool file = saveTo(tp);
            cfg = Config();
            loadFrom(tp);
            file = file && !memcmp(was.perk, cfg.perk, sizeof cfg.perk) && cfg.crowns == was.crowns && cfg.bossSeen == was.bossSeen;
            remove(tp);
            ck(buy && full && file, "the tree sells what hangs from what you own, and the save file keeps it (%d %d %d)", buy, full, file);
            // a save from before the tree
            FILE* f = fopen(tp, "w");
            fprintf(f, "unlocks 15 0 0 0\npractice 0 1\npractice 1 1\npractice 2 1\npractice 3 1\nrun2 3 3 77 5000 100 0 80 200 90 900 30 2 40 0 0 "
                       "0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0\n");
            fclose(f);
            cfg = Config();
            loadFrom(tp);
            remove(tp);
            ck(cfg.weapons == 15 && endlessOpen() && cfg.crowns == 12 && cfg.bossSeen == 15 && cfg.run.on && cfg.run.weapon == W_MISSILE,
               "an old save keeps its weapons, endless and its climb, and gets %d crowns for the bosses it beat", cfg.crowns);
            cfg = keep;
        }
        { // what the perks do
            auto fresh = [&](int p, int weapon = W_REVOLVER, int lv = 0) {
                memset(G.perk, 0, sizeof G.perk);
                if (p >= 0) G.perk[p] = PERKS[p].max;
                G.start(4242, lv, RUN_CAMPAIGN, weapon);
                G.spawnT = 1e9f;
                G.p.pos = openAir(14);
                G.p.ground = false;
            };
            Cmd c = {};
            fresh(P_JUMP);
            bool kit = G.up[U_JUMP] == 1;
            fresh(P_DASH);
            kit = kit && G.up[U_DASH] == 1;
            fresh(P_WIRE);
            kit = kit && G.up[U_WIRE] == 1;
            fresh(P_PET);
            kit = kit && G.up[U_PET] == 1;
            fresh(P_PURSE);
            kit = kit && G.purse == PURSE_PERK * 3;
            fresh(P_SKIN);
            kit = kit && G.maxHp() == 130 && G.p.hp == 130;
            ck(kit, "starting perks: jump, dash, live wire, sidekick, money and health are there from the first second");
            fresh(-1);
            int full = G.cost(U_DMG);
            fresh(P_HAGGLE);
            int less = G.cost(U_DMG);
            G.purse = less;
            bool cheap = less < full * .86f && less > full * .82f && G.buy(U_DMG) && !G.purse;
            fresh(P_GIFT);
            G.p.hp = 10;
            G.finish();
            int got = 0;
            for (int u = 0; u < U_COUNT; u++) got += G.up[u];
            bool gift = got == 1 && G.gift >= 0 && G.up[G.gift] == 1 && G.p.hp < 100;
            fresh(P_PATCH);
            G.p.hp = 10;
            G.finish();
            ck(cheap && gift && G.p.hp == G.maxHp(), "haggling (%d for %d), a gift at the gate, and a gate that heals you", less, full);
            float fall[2], hurt1[2], ground[2];
            for (int q = 0; q < 2; q++) {
                fresh(q ? P_DRAFT : -1);
                G.p.pos.y = FALL_Y + .1f;
                G.p.vel = V(0, -20, 0);
                for (int i = 0; i < 3; i++) G.update(c, 1 / 60.0f);
                fall[q] = 100 - G.p.hp;
                fresh(q ? P_CORNER : -1);
                G.p.hp = 20;
                G.spawnAt(E_BELL, G.p.pos + V(0, 0, -20), V(0, 0, 0), false);
                G.en.back().warp = 0;
                float h0 = G.en.back().hp;
                G.damage(G.en.size() - 1, 10, G.en.back().pos, V(0, 0, 0));
                hurt1[q] = h0 - G.en.back().hp;
                fresh(q ? P_LAND : -1);
                G.p.pos = G.land.start + V(0, .1f, 0);
                G.p.vel = V(0, -1, 0);
                G.flow = 3;
                for (int i = 0; i < 12; i++) G.update(c, 1 / 60.0f);
                ground[q] = G.flow;
                for (int i = 0; i < 240; i++) G.update(c, 1 / 60.0f);
                if (G.flow > 0) ground[q] = -1;
            }
            ck(fall[0] > 21 && fall[1] < 12 && hurt1[1] > hurt1[0] * 1.35f && ground[0] == 0 && ground[1] > 1.5f,
               "updraft (%.0f health instead of %.0f), cornered (%.1f damage instead of %.1f), soft landing (flow %.1f after a moment, "
               "gone after a while)",
               fall[1], fall[0], hurt1[1], hurt1[0], ground[1]);
            fresh(P_SPITE);
            G.spawnAt(E_GNAT, G.p.pos + V(0, 0, -6), V(0, 0, 0), false);
            G.en.back().warp = 0;
            G.hurt(10, G.p.pos + V(0, 0, -6), "a test");
            bool spite = G.en.back().dead || G.en.back().hp < G.en.back().maxHp;
            fresh(P_SCAV);
            G.p.ammo = 2;
            G.spawnAt(E_GNAT, G.p.pos + V(0, 0, -6), V(0, 0, 0), false);
            G.en.back().warp = 0;
            G.damage(G.en.size() - 1, 1e6f, G.en.back().pos, V(0, 0, 0));
            bool scav = G.p.ammo == 3;
            long long pay[2];
            for (int q = 0; q < 2; q++) {
                fresh(q ? P_STORM : -1);
                G.ev = EV_GALE;
                G.spawnAt(E_BELL, G.p.pos + V(0, 0, -20), V(0, 0, 0), false);
                G.en.back().warp = 0;
                G.damage(G.en.size() - 1, 1e6f, G.en.back().pos, V(0, 0, 0));
                pay[q] = G.purse;
            }
            float boss[2];
            for (int q = 0; q < 2; q++) {
                fresh(q ? P_HUNTER : -1);
                G.spawnBoss(E_MOTHER);
                Enemy& e = G.en.back();
                e.warp = 0;
                e.shield = false;
                float h0 = e.hp;
                G.damage(G.en.size() - 1, 10, e.pos, V(0, 0, 0));
                boss[q] = h0 - e.hp;
            }
            ck(spite && scav && pay[1] > pay[0] * 1.4f && boss[1] > boss[0] * 1.15f,
               "spite, scavenger, storm chaser (%lld for %lld) and giant killer (%.1f for %.1f)", pay[1], pay[0], boss[1], boss[0]);
            int toll = 0, stray = 0;
            long long cut[2] = {};
            for (int q = 0; q < 3; q++) {
                fresh(q == 2 ? P_TOLL : q ? P_THIEF : -1, W_REVOLVER, 2);
                if (q == 2) {
                    G.bossSeen = ~0;
                    G.spawnBoss(E_GARDENER);
                    G.en.back().warp = 0;
                    for (int i = 0; i < 50 && !G.en.empty() && !G.en.back().dead; i++)
                        G.damage(G.en.size() - 1, 1e9f, G.en.back().pos, V(0, 0, 0));
                    toll = G.crowns;
                } else {
                    for (int i = 0; i < 600 && G.thief < 0; i++) G.update(c, 1 / 60.0f);
                    int t = G.find(G.thief);
                    if (t >= 0) {
                        G.en[t].warp = 0;
                        G.damage(t, 1e9f, G.en[t].pos, V(0, 0, 0));
                    }
                    for (int i = 0; i < 3; i++) G.update(c, 1 / 60.0f);
                    cut[q] = G.purse - LV[2].purse;
                    stray += G.crowns;
                }
            }
            ck(cut[1] > cut[0] * 1.3f && !stray && toll == 3, "a thief pays more to those who know how (%lld for %lld) but has no crowns; a taxed boss drops one more (%d)",
               cut[1], cut[0], toll);
            { // the second lot
                auto foe = [&](int type, float far_) {
                    G.spawnAt(type, G.p.pos + V(0, 0, -far_), V(0, 0, 0), false);
                    G.en.back().warp = 0;
                    return G.en.size() - 1;
                };
                auto bite = [&](size_t i, float d) {
                    float h = G.en[i].hp;
                    G.damage(i, d, G.en[i].pos, V(0, 0, 0));
                    return h - G.en[i].hp;
                };
                float r[2], m[2], l[2], g[2], rl[2], la[2], fi[2], pi[2], ho[2], gr[2], br[2];
                for (int q = 0; q < 2; q++) {
                    fresh(q ? P_WINCH : -1), r[q] = G.reelK();
                    fresh(q ? P_LONG : -1), l[q] = G.reach();
                    fresh(q ? P_MAG : -1), m[q] = (float)G.magSize();
                    fresh(q ? P_MAG : -1, W_SHIELD), g[q] = G.guardK();
                    fresh(q ? P_QUICK : -1), rl[q] = G.reloadNow();
                    fresh(q ? P_LAST : -1);
                    G.p.ammo = 0;
                    la[q] = G.lastK();
                    fresh(q ? P_FIRST : -1), fi[q] = bite(foe(E_BELL, 20), 10);
                    fresh(q ? P_PIERCE : -1);
                    G.spawnBoss(E_HORNET);
                    G.en.back().warp = G.en.back().open = 0;
                    pi[q] = bite(G.en.size() - 1, 10);
                    fresh(q ? P_HOT : -1);
                    G.flow = 3.5f;
                    ho[q] = bite(foe(E_BELL, 20), 10);
                    fresh(q ? P_GRUDGE : -1);
                    G.hurt(5, G.p.pos, "a test");
                    gr[q] = bite(foe(E_BELL, 20), 10);
                    fresh(q ? P_BRACED : -1);
                    G.hurt(20, G.p.pos, "a test", true);
                    br[q] = 100 - G.p.hp;
                }
                ck(r[1] > r[0] && l[1] == l[0] + 20 && m[0] == 6 && m[1] == 8 && g[1] > g[0] && rl[1] < rl[0] * .75f && la[0] == 1 && la[1] == 3,
                   "winch, long line, deep pockets (%.0f rounds), quick hands (%.2f s) and the last word", m[1], rl[1]);
                ck(fi[1] > fi[0] * 1.4f && pi[1] > pi[0] * 1.4f && ho[1] > ho[0] * 1.1f && gr[1] > gr[0] * 1.2f && br[1] < br[0] * .8f,
                   "first blood %.1f, can opener %.1f, on fire %.1f, grudge %.1f; braced takes %.0f of %.0f", fi[1], pi[1], ho[1], gr[1], br[1], br[0]);
                float up_[2], keepF[2], ch[2], top[2], sl[2], out_[2], fast[2];
                long long show[2], save[2], race[2], troph[2];
                int far2[2];
                for (int q = 0; q < 2; q++) {
                    fresh(q ? P_TAIL : -1), G.addFlow(1), up_[q] = G.flow;
                    fresh(q ? P_CLING : -1);
                    G.flow = 3;
                    G.hurt(5, G.p.pos, "a test");
                    keepF[q] = G.flow;
                    fresh(q ? P_CHAIN : -1), G.trick(T_WALL), ch[q] = G.chainT;
                    fresh(q ? P_HIGH : -1), G.addFlow(50), top[q] = G.mult();
                    fresh(q ? P_SHAVE : -1), G.trick(T_CLOSE), sl[q] = G.slowT;
                    fresh(q ? P_SHOW : -1), G.trick(T_CLOSE), show[q] = G.purse;
                    fresh(q ? P_INTEREST : -1);
                    G.purse = 10000;
                    G.finish();
                    save[q] = G.purse - G.bonus;
                    fresh(q ? P_COURIER : -1), G.reward(1000, "a test"), race[q] = G.purse;
                    fresh(q ? P_TROPHY : -1);
                    G.spawnBoss(E_MOTHER);
                    G.en.back().warp = 0;
                    G.damage(G.en.size() - 1, 1e9f, G.en.back().pos, V(0, 0, 0));
                    troph[q] = G.purse;
                    fresh(q ? P_FUEL : -1);
                    size_t bell = foe(E_BELL, 10);
                    size_t car = G.en.size();
                    G.spawnAt(E_CAR, G.p.pos, V(0, 0, 0), true);
                    G.en[car].warp = 0;
                    G.damage(car, 1e9f, G.en[car].pos, V(0, 0, 0));
                    far2[q] = G.en[bell].hp < G.en[bell].maxHp;
                    fresh(q ? P_CATAPULT : -1);
                    G.p.hooked = true;
                    G.p.vel = V(20, 0, 0);
                    G.letGo(true);
                    out_[q] = G.p.vel.x;
                    fresh(q ? P_SWIFT : -1);
                    G.p.vel = V(0, -90, 0);
                    for (int i = 0; i < 20; i++) G.update(c, 1 / 60.0f);
                    fast[q] = len(G.p.vel);
                }
                ck(up_[1] > up_[0] * 1.3f && keepF[1] > keepF[0] && ch[1] == 5 && top[0] == 6 && top[1] == 8 && !sl[0] && sl[1] > .5f && show[1] > show[0],
                   "tailwind, stubborn, long memory, no ceiling (x%.0f), close shave, showoff (+%lld)", top[1], show[1] - show[0]);
                ck(save[1] == 11000 && save[0] == 10000 && race[1] > race[0] * 1.4f && troph[1] > troph[0] * 1.9f && !far2[0] && far2[1] &&
                       out_[1] > out_[0] * 1.05f && fast[1] > fast[0],
                   "interest, courier, trophies (%lld for %lld), fuel, catapult (%.1f for %.1f m/s), slipstream", troph[1], troph[0], out_[1], out_[0]);
                fresh(P_LEECH);
                G.p.hp = 50;
                G.damage(foe(E_GNAT, 8), 1e6f, G.p.pos, V(0, 0, 0));
                bool leech = G.p.hp == 52;
                fresh(P_FEAST);
                G.p.hp = 9;
                G.spawnBoss(E_MOTHER);
                G.en.back().warp = 0;
                G.damage(G.en.size() - 1, 1e9f, G.en.back().pos, V(0, 0, 0));
                bool more = G.p.hp == G.maxHp();
                fresh(P_ENCORE);
                G.p.hp = 50;
                G.p.ammo = 0;
                for (int i = 0; i < 5; i++) {
                    more = more && G.p.hp == 50 && !G.p.ammo;
                    G.trick(i & 1 ? T_WALL : T_SLING);
                }
                more = more && G.p.hp == 55 && G.p.ammo == G.magSize();
                fresh(P_ZONE);
                G.flow = 5;
                G.hurt(20, G.p.pos, "a test");
                more = more && fabsf(G.p.hp - 85) < .1f;
                fresh(P_RUSH);
                float calm = G.moveK();
                G.p.hp = 20;
                more = more && G.moveK() > calm * 1.19f;
                fresh(P_GIFT);
                G.perk[P_GIFT2] = 1;
                G.finish();
                int got2 = 0;
                for (int u = 0; u < U_COUNT; u++) got2 += G.up[u];
                more = more && got2 == 2 && G.gift >= 0 && G.gift2 >= 0;
                long long el[2];
                for (int q = 0; q < 2; q++) {
                    fresh(q ? P_BOUNTY : -1);
                    size_t b = foe(E_BELL, 20);
                    G.en[b].elite = true;
                    G.damage(b, 1e6f, G.en[b].pos, V(0, 0, 0));
                    el[q] = G.purse;
                }
                ck(more && el[1] > el[0] * 1.9f, "feast, encore, untouchable, adrenaline, two gifts (%d) and bounties (%lld for %lld)", got2, el[1], el[0]);
                fresh(P_REGROW);
                G.p.hp = 20;
                for (int i = 0; i < 40; i++) G.update(c, 1 / 60.0f);
                bool grow = G.p.hp > 20.5f && G.p.hp < 21.5f;
                fresh(P_COMET);
                size_t e = foe(E_BELL, 3);
                G.up[U_DASH] = 1;
                Cmd d = {};
                d.yaw = G.p.yaw = 0;
                d.dash = true;
                float h = G.en[e].hp;
                for (int i = 0; i < 8; i++) G.update(d, 1 / 60.0f);
                float once = (h - G.en[e].hp) / G.dmg();
                fresh(P_CANNON);
                G.p.pos = G.land.start + V(0, 1.5f, 0);
                G.p.vel = V(0, -30, 0);
                e = foe(E_BELL, 6);
                h = G.en[e].hp;
                for (int i = 0; i < 12; i++) G.update(c, 1 / 60.0f);
                bool ball = G.en[e].hp < h;
                ck(leech && grow && once > 6.5f && once < 7.5f && ball, "bloodthirst, regrowth, comet (one hit of %.1f a dash) and cannonball (%d %d %d)", once, leech,
                   grow, ball);
            }
            memset(G.perk, 0, sizeof G.perk);
            G.bossSeen = 0;
        }
        { // what each stage and each win opens
            Config keep = cfg;
            g_noSave = true;
            cfg.beat = cfg.found = cfg.secrets = 0;
            memset(cfg.practice, 0, sizeof cfg.practice);
            memset(cfg.best, 0, sizeof cfg.best);
            Screen a = SC_NEXT;
            for (int lv = 0; lv < 5; lv++) {
                G.start(4242, lv, RUN_CAMPAIGN, W_REVOLVER);
                G.cleared = true;
                if (cleared() != SC_NEXT) a = SC_DONE;
            }
            G.start(4242, 7, RUN_CAMPAIGN, W_REVOLVER);
            G.cleared = true;
            Screen b = cleared();
            bool found = cfg.found == 1 && cfg.beat == 1 && G.secret == 0 && b == SC_NEXT;
            G.enter(SECRET);
            G.cleared = true;
            Screen d = cleared();
            bool rifle = cfg.secrets == 1 && d == SC_DONE && g_note[0][0];
            G.start(4242, 7, RUN_CAMPAIGN, W_REVOLVER);
            G.cleared = true;
            Screen e2 = cleared();
            G.start(4242, 7, RUN_CAMPAIGN, W_SHOTGUN);
            G.cleared = true;
            Screen f2 = cleared();
            ck(a == SC_NEXT && cfg.practice[3] == 1 && found && rifle && e2 == SC_DONE && f2 == SC_DONE && cfg.found == 1,
               "the revolver's campaign finds the twins; a weapon's level unlocks its practice");
            cfg = keep;
        }
        {
            G.start(4242, ENDLESS);
            G.purse = 4000000000000LL;
            bool ok = true;
            for (int u = 0; u < U_COUNT; u++)
                for (int q = 0; q < 60; q++)
                    if (!G.buy(u)) ok = false;
            G.start(4242, 7);
            G.purse = 4000000000000LL;
            bool cap = true;
            for (int u = 0; u < U_COUNT; u++) {
                for (int q = 0; q < 60; q++) G.buy(u);
                if (G.up[u] != UPS[u].max) cap = false;
            }
            ck(ok && cap, "upgrades are capped in the levels and not in endless");
            G.start(4242, ENDLESS);
            for (int u = 0; u < U_COUNT; u++) G.up[u] = 60;
            G.p.hp = G.maxHp();
            memset((void*)&G.bot, 0, sizeof G.bot);
            Cmd c;
            bool sane = true;
            float vm = 0;
            for (int i = 0; i < 60 * 90 && !G.dead; i++) {
                G.autopilot(c, 1 / 60.0f, .9f);
                G.update(c, 1 / 60.0f);
                vm = tmax(vm, len(G.p.vel));
                if (!(fabsf(G.p.pos.y) < 130) || G.p.pos.y + 1.0f > l.ceil_(G.p.pos.x, G.p.pos.z) + .6f) sane = false;
            }
            ck(sane && vm < 400, "sixty of everything does not break the physics (top %.0f m/s, %.0f shots/s, %.0f m rope)", vm,
               G.rate(), G.reach());
        }
    }
    for (int sk = 0; sk < 3; sk++)
        if (part(3 + sk)) { // full campaigns on autopilot
            float skill = .35f + sk * .3f;
            const int RUNS = 4;
            int got[10] = {}, won = 0;
            float lt[9] = {};
            long long pu[9] = {};
            int nl[9] = {};
            bool sane = true;
            float tot = 0;
            double sco = 0;
            int thr = 0;
            for (int rn = 0; rn < RUNS; rn++) {
                g_rng = 1000 + rn * 77 + sk;
                G.start(seeds[rn], 0);
                memset((void*)&G.bot, 0, sizeof G.bot);
                Cmd c;
                long long t0 = 0;
                for (int i = 0; i < 60 * 60 * 60 && !G.dead; i++) {
                    G.autopilot(c, 1 / 60.0f, skill);
                    G.update(c, 1 / 60.0f);
                    if (G.cleared) {
                        lt[G.level] += G.levelT;
                        pu[G.level] += G.score;
                        nl[G.level]++;
                        if (G.level == LEVELS - 1) {
                            G.level = ENDLESS;
                            break;
                        }
                        G.enter(G.level + 1);
                    }
                    if (!(fabsf(G.p.pos.y) < 130) || !(len(G.p.vel) < 250) ||
                        G.p.pos.y + 1.0f > l.ceil_(G.p.pos.x, G.p.pos.z) + .6f)
                        sane = false;
                }
                (void)t0;
                got[G.level]++;
                won += G.level == ENDLESS;
                tot += G.lived;
                sco += (double)G.score;
                thr += G.threat;
            }
            char b[400];
            int n = snprintf(b, sizeof b, "autopilot %.2f, %d runs: ended on level", skill, RUNS);
            for (int q = 0; q < 9; q++)
                if (got[q]) n += snprintf(b + n, sizeof b - n, " %d(x%d)", q + 1, got[q]);
            snprintf(b + n, sizeof b - n, ", %.0f s and %.0f points on average", tot / RUNS, sco / RUNS);
            ck(sane, "%s", b);
            for (int q = 0; q < 8; q++)
                if (nl[q])
                    LOG("      level %d: %.0f s, score so far %lld, %d cleared it", q + 1, lt[q] / nl[q], pu[q] / nl[q], nl[q]);
        }
    if (part(1)) {
        {
            g_noSave = true;
            G.start(4242, 2, RUN_PRACTICE);
            G.score = 500;
            record();
            bool a = g_newBest && cfg.lvBest[2] == 500;
            G.score = 400;
            record();
            bool b = !g_newBest && cfg.lvBest[2] == 500 && !cfg.lvBest[1];
            ck(a && b, "practice keeps each level's best apart from the runs list");
            memset(cfg.lvBest, 0, sizeof cfg.lvBest);
            G.run = RUN_CAMPAIGN;
        }
        {
            g_noSave = true;
            memset(cfg.best, 0, sizeof cfg.best);
            long long v[7] = { 500, 900, 100, 700, 300, 800, 50 };
            int rk[7] = { 0, 0, 2, 1, 3, 1, -1 };
            bool ok = true;
            for (int i = 0; i < 7; i++) {
                G.score = v[i];
                g_mine = Best();
                record();
                if (g_rank != rk[i]) ok = false;
            }
            for (int i = 0; i < 4; i++)
                if (cfg.best[i].score < cfg.best[i + 1].score) ok = false;
            ck(ok && cfg.best[0].score == 900 && cfg.best[4].score == 300, "best runs stay sorted and keep the top five");
        }
        {
            G.start(4242, 0);
            Cmd c = {};
            G.p.pos.y = -60;
            G.p.vel = V(5, -30, 0);
            G.p.hp = 1;
            for (int i = 0; i < 1200; i++) {
                c.yaw = G.p.yaw;
                G.update(c, 1 / 60.0f);
            }
            ck(G.dead && G.p.pos.y >= FALL_Y - 1 && G.lived < 5 && !strcmp(G.deathBy, "the sky"),
               "dying over the void stops at the clouds and stops the clock (%.1f s)", G.lived);
        }
        { // every screen at every size people actually have, at every pixel setting
            static const int SZ[12][2] = { { 1280, 720 },  { 1366, 768 },  { 1600, 900 },  { 1920, 1080 },
                                           { 2560, 1440 }, { 3840, 2160 }, { 3440, 1440 }, { 2560, 1080 },
                                           { 1280, 800 },  { 2560, 1600 }, { 1280, 1024 }, { 1024, 768 } };
            static const int LN[4] = { 270, 360, 540, 1080 };
            int tot = 0, badN = 0;
            g_uiCheck = true;
            G.start(4242, 0);
            G.score = 12345678;
            G.kills = 1234;
            G.threat = 25;
            G.lived = 1234;
            G.airTotal = 1230;
            G.dist = 45678;
            G.topSpeed = 88;
            snprintf(G.deathBy, sizeof G.deathBy, "a bolt");
            for (int i = 0; i < 5; i++) {
                Best b = { 9999999 - i, 25, 1234, 1234, 1 };
                cfg.best[i] = b;
            }
            for (int z = 0; z < 12; z++)
                for (int l2 = 0; l2 < 4; l2++) {
                    R.scale = Renderer::pickScale(SZ[z][0], SZ[z][1], LN[l2]);
                    R.W = (SZ[z][0] + R.scale - 1) / R.scale;
                    R.H = (SZ[z][1] + R.scale - 1) / R.scale;
                    cfg.lines = LN[l2];
                    for (int sc = 0; sc < 26; sc++) {
                        G.p.weapon = sc == 15 ? W_SHIELD : sc == 16 ? W_MISSILE : W_RIFLE;
                        G.p.vel = sc == 15 ? G.look() * 99 : V(0, 0, 0);
                        G.lock = -1;
                        G.level = sc == 9 ? 0 : sc == 13 || sc == 14 ? ENDLESS : 7;
                        cfg.run.on = sc < 4;
                        cfg.run.level = sc & 4 ? 7 : 5;
                        cfg.run.weapon = W_MISSILE;
                        cfg.run.seed = G.runSeed;
                        if (sc < 4) {
                            G.p.weapon = W_MISSILE;
                            G.run = RUN_CAMPAIGN;
                        }
                        if (sc == 7) G.p.weapon = W_SHIELD;
                        G.banner = 2;
                        G.gate = sc == 12;
                        G.bonus = 99000;
                        G.gatePos = G.p.pos + V(0, 3, -120);
                        G.tipN = sc == 12 ? 1 : 0;
                        G.tipQ[0] = E_SHEPHERD;
                        F.clear();
                        g_uiOut = 0;
                        g_cursor.x = g_cursor.y = -50;
                        G.purse = 1234567;
                        G.now = 12;
                        G.dead = false;
                        G.deadT = 0;
                        g_page = sc < 4 ? sc & 1 : 0;
                        g_at = -1;
                        G.gift = G.gift2 = sc == 11 ? U_SPLIT : -1;
                        G.crowns = sc & 1 ? 88 : 0;
                        for (int q = 0; q < U_COUNT; q++) G.up[q] = sc == 7 ? UPS[q].max - 1 : sc == 8 ? UPS[q].max : 0;
                        if (sc >= 17) {
                            Config keep = cfg;
                            bool all = sc != 18;
                            cfg.crowns = all ? 288 : 1;
                            for (int q = 0; q < P_COUNT; q++) cfg.perk[q] = all && sc != 24 ? PERKS[q].max : 0;
                            syncUnlocks();
                            cfg.beat = all ? 31 : 0;
                            cfg.found = all ? 15 : 0;
                            cfg.secrets = all ? 15 : 0;
                            for (int q = 0; q < 9; q++) {
                                cfg.lvBest[q] = all ? 987654321098LL : 0;
                                if (q < 8) cfg.practice[q] = all ? 31 : 0;
                            }
                            if (sc == 18) cfg.found = 3;
                            if (sc <= 18) {
                                g_sc = SC_PICK;
                                cfg.run.on = 1;
                                pick();
                                std::vector<Spot> all2 = g_spots;
                                for (const Spot& s : all2) {
                                    g_at = s.id;
                                    F.clear();
                                    pick();
                                }
                            } else if (sc >= 23) { // the tree: everything, nothing but crowns, nothing at all
                                if (sc == 25) memset(cfg.perk, 0, sizeof cfg.perk), cfg.crowns = 0;
                                g_sc = SC_TREE;
                                for (int q = 0; q < P_COUNT; q++) {
                                    g_at = q;
                                    F.clear();
                                    tree();
                                }
                            } else if (sc >= 21) { // help, and a first start
                                g_sc = SC_TITLE;
                                g_page = sc == 21 ? 2 : 0;
                                cfg.run.on = 0;
                                if (sc == 22) memset(cfg.best, 0, sizeof cfg.best);
                                menu();
                                g_page = 0;
                            } else {
                                G.run = sc == 20 ? RUN_PRACTICE : RUN_CAMPAIGN;
                                G.level = sc == 19 ? SECRET : 6;
                                G.secret = 3;
                                snprintf(g_note[0], 96, "something stirs under the root");
                                snprintf(g_note[1], 96, "endless is open");
                                g_sc = sc == 19 ? SC_DONE : SC_DEAD;
                                g_page = 0;
                                g_newBest = sc == 20;
                                menu();
                                G.run = RUN_CAMPAIGN;
                                g_note[0][0] = g_note[1][0] = 0;
                            }
                            cfg = keep;
                        } else if (sc < 6) {
                            g_sc = sc < 2 ? SC_TITLE : sc < 4 ? SC_PAUSE : SC_DEAD;
                            g_rank = sc & 2 ? 4 : 0;
                            menu();
                        } else if (sc < 9 || sc == 10 || sc == 11 || sc == 13) {
                            if (sc == 13)
                                for (int q = 0; q < U_COUNT; q++) G.up[q] = 70;
                            if (sc == 11) G.level = 5;
                            if (sc == 10) {
                                snprintf(g_note[0], 96, "something stirs under the root");
                                snprintf(g_note[1], 96, "endless is open");
                            } else
                                g_note[0][0] = g_note[1][0] = 0;
                            g_sc = sc == 10 || sc == 11 ? SC_NEXT : SC_SHOP;
                            shop();
                        } else {
                            g_sc = SC_PLAY;
                            F.view.f = V(0, 0, -1);
                            F.view.r = V(1, 0, 0);
                            F.view.u = V(0, 1, 0);
                            F.view.tx = F.view.ty = 1;
                            G.aimOk = false;
                            G.canBuy = true;
                            G.p.hp = G.maxHp();
                            hud();
                            G.gate = false;
                        }
                        tot++;
                        if (g_uiOut) {
                            badN++;
                            LOG("  layout: %dx%d lines %d (%dx%d k%d) screen %d: %d pieces outside", SZ[z][0], SZ[z][1], LN[l2],
                                R.W, R.H, UK(), sc, g_uiOut);
                        }
                    }
                }
            g_uiCheck = false;
            cfg.run = RunSave();
            g_note[0][0] = g_note[1][0] = 0;
            memset(cfg.best, 0, sizeof cfg.best);
            memset(cfg.lvBest, 0, sizeof cfg.lvBest);
            ck(badN == 0, "menus, shop and HUD fit: %d of %d layouts over 12 screen sizes", tot - badN, tot);
        }
        {
            bool ok = true;
            for (int lv = 0; lv < 10; lv++)
                for (float t = 0; t < 120; t += .37f) {
                    setSky(lv, t);
                    for (int i = 0; i < 10; i++)
                        if (!(F.pal[i].x >= 0 && F.pal[i].x <= 1.1f && F.pal[i].y >= 0 && F.pal[i].y <= 1.1f && F.pal[i].z >= 0 &&
                              F.pal[i].z <= 1.1f))
                            ok = false;
                    if (!(F.night >= 0 && F.night <= 1)) ok = false;
                }
            ck(ok, "skies stay sane on every level at every threat");
        }
        {
            int ok = 0, n = 0;
            for (int lv = 0; lv < 10; lv++)
                for (int q = 0; q < 6; q++) {
                    G.start(seeds[q] + 13, lv);
                    vec3 a, b;
                    int e;
                    n++;
                    ok += G.findHook(G.eye(), G.look(), a, b, e);
                }
            ck(ok >= n - 1, "every start looks at something in rope range (%d of %d)", ok, n);
        }
        {
            InitializeCriticalSection(&A.cs);
            A.quit = false;
            A.volume = .8f;
            A.reset();
            A.synth();
            A.musicVol = .6f;
            bool fin = true;
            for (int i = 0; i < S_COUNT; i++) {
                if (A.snd[i].empty()) fin = false;
                for (float x : A.snd[i])
                    if (!(fabsf(x) <= 1.001f)) fin = false;
            }
            static short b[Audio::N * 2];
            int clip = 0;
            auto level = [&](int n) {
                double e = 0;
                for (int i = 0; i < n; i++) {
                    A.mixInto(b);
                    for (int k = 0; k < Audio::N * 2; k++) {
                        e += (double)b[k] * b[k];
                        if (abs(b[k]) > 31900) clip++;
                    }
                }
                return sqrt(e / (n * Audio::N * 2.0));
            };
            A.musicVol = 0;
            A.windVol = .3f;
            A.speed = 1;
            level(1500);
            double w1 = level(400);
            A.speed = 0;
            level(1500);
            double w0 = level(400);
            A.musicVol = .6f;
            A.windVol = 0;
            A.intensity = .6f;
            level(3000);
            double mu = level(1500);
            A.windVol = .3f;
            ck(w1 < mu * .5f && w0 < w1 && w1 > 20, "wind stays in the background: %.0f still, %.0f at full speed, music %.0f",
               w0, w1, mu);
            A.reset();
            double calm = level(400);
            A.intensity = 1;
            A.speed = 1;
            level(1500);
            double full = level(600);
            ck(fin && calm > 60 && full > calm && full < 12000 && clip < 50,
               "sound: calm %.0f, flat out %.0f, %d clipped samples", calm, full, clip);
        }
        {
            Jungle& J = A.jungle;
            double lo = 1e9, hi = 0;
            int off = 0, wild = 0, same = 0;
            float sig[L_COUNT][5] = {};
            for (int id = 0; id < L_COUNT;
                 id++) { // every level's lead: in tune, as loud as the others, and not the same sound twice
                Leads& Q = J.lead;
                Q.silence();
                Q.play(id, 440, .8f, 40000, false, 0);
                double c[3] = {}, q[3] = {};
                for (int i = 0; i < 34000; i++) {
                    float l, r;
                    Q.render(id, .3f, l, r);
                    if (i < 9000) continue;
                    double w = .5 - .5 * cos(2 * PI * (i - 9000) / 25000.0), x = (l + r) * w;
                    for (int k = 0; k < 3; k++) {
                        double f = 440 * pow(2, (k - 1) * 30 / 1200.0), a = fmod(f * i / 44100, 1) * 6.283185307;
                        c[k] += x * cos(a);
                        q[k] += x * sin(a);
                    }
                }
                double m[3];
                for (int k = 0; k < 3; k++) m[k] = c[k] * c[k] + q[k] * q[k];
                if (!(m[1] > m[0] && m[1] > m[2])) off++;
                J.reset();
                J.wantStyle = id;
                J.wantSeed = 4242;
                J.solo = true;
                double e = 0;
                float b[4] = {};
                double be[5] = {};
                for (int i = 0; i < 44100 * 12; i++) {
                    float l, r;
                    J.render(l, r);
                    if (!(fabsf(l) <= 1 && fabsf(r) <= 1)) {
                        wild++;
                        l = r = 0;
                    }
                    float x = (l + r) * .5f;
                    e += x * x;
                    static const float K[4] = { .02f, .06f, .16f, .4f };
                    for (int k = 0; k < 4; k++) {
                        float y = k == 0 ? x : x - b[k - 1];
                        b[k] += (x - b[k]) * K[k];
                        be[k] += y * y;
                    }
                    be[4] += (x - b[3]) * (x - b[3]);
                }
                e = sqrt(e / (44100 * 12));
                lo = tmin(lo, e);
                hi = tmax(hi, e);
                for (int k = 0; k < 5; k++) sig[id][k] = (float)log10(be[k] / be[0] + 1e-6);
                for (int o = 0; o < id; o++) {
                    float d = 0;
                    for (int k = 1; k < 5; k++) d += fabsf(sig[id][k] - sig[o][k]);
                    if (d < .05f) same++;
                }
            }
            J.reset();
            ck(!off && !wild && !same && lo > .02 && hi < lo * 4,
               "lead instruments: %d of %d in tune, level %.3f to %.3f, %d alike", L_COUNT - off, (int)L_COUNT, lo, hi, same);
        }
        {
            int right = 0;
            G.au = &A;
            G.start(4242, 0);
            for (int lv = 0; lv < 10; lv++) {
                G.enter(lv);
                right += (int)A.jungle.wantStyle == lv && (u32)A.jungle.wantSeed == 4242u + lv * 7919u;
            }
            G.au = 0;
            ck(right == 10, "every level asks for its own music (%d of 10)", right);
        }
    }
    if (part(2)) {
        { // the rope catches on corners and comes free again; tricks chain; a fallen boss slows time
            G.start(4242, 0);
            G.spawnT = 1e9f;
            Cmd c = {};
            bool fine = true;
            for (int i = 0; i < 60 * 120; i++) {
                G.p.hp = 1e6f;
                G.autopilot(c, 1 / 60.0f, .9f);
                G.update(c, 1 / 60.0f);
                if (!(G.p.rope == G.p.rope) || G.p.nWrap < 0 || G.p.nWrap > 8 || (G.p.nWrap && !G.p.hooked)) fine = false;
            }
            ck(fine && G.wrapsMade > 0 && G.unwraps > 0, "the rope bends round corners and comes free: %d bends, %d freed",
               G.wrapsMade, G.unwraps);
            ck(G.tricks > 0 && G.chainBest >= 2, "tricks: %d in two minutes, longest chain %d", G.tricks, G.chainBest);
            G.start(4242, 0);
            G.spawnT = 1e9f;
            G.flow = 1;
            G.p.ground = false;
            long long s0 = G.score, p0 = G.purse;
            G.trick(T_WALL);
            G.trick(T_SLING);
            G.trick(T_SLING);
            bool ch = G.chain == 2 && G.score > s0 && G.purse == p0;
            G.p.hp = 100;
            G.p.invuln = 0;
            G.hurt(5, G.eye() + V(0, 0, 5), "a test");
            ck(ch && G.chain == 0, "a chain grows on new tricks, pays score not money, and a hit ends it");
            G.start(4242, 0);
            G.spawnT = 1e9f;
            G.spawnBoss(E_MOTHER);
            int bi = -1;
            for (size_t i = 0; i < G.en.size(); i++)
                if (G.en[i].type == E_MOTHER) bi = (int)i;
            if (bi >= 0) {
                G.en[bi].warp = 0;
                G.damage(bi, 1e9f, G.en[bi].pos, V(0, 0, 1));
            }
            ck(bi >= 0 && G.slowT > 0 && G.slowK() < .3f, "time slows for a moment when a boss falls");
        }
        { // today's city: one seed for the whole day, and a ghost that is found again at the right moment
            u32 s1 = dailySeed(), s2 = dailySeed();
            std::vector<GhostPt> gh;
            for (int l = 0; l < 2; l++)
                for (int i = 0; i < 50; i++) {
                    GhostPt q = { l, i * .1f, V(100 + i * 2.0f, 10 + l * 20.0f, 100) };
                    gh.push_back(q);
                }
            static FrameDesc fd;
            fd.view.cam = V(100, 10, 90);
            fd.view.r = V(1, 0, 0);
            fd.view.u = V(0, 1, 0);
            fd.view.f = V(0, 0, 1);
            fd.view.tx = fd.view.ty = .7f;
            S.H_ = 720;
            size_t n0 = fd.fx.size();
            S.ghost(fd, gh, 1, 2.05f);
            size_t n1 = fd.fx.size();
            S.ghost(fd, gh, 1, 9.0f);
            S.ghost(fd, gh, 2, 1.0f);
            size_t n2 = fd.fx.size();
            fd.fx.clear();
            ck(s1 == s2 && s1 > 0 && n1 > n0 && n2 == n1,
               "today's city keeps one seed, and its ghost shows only while it was on that level");
        }
    }
    float took = (GetTickCount() - began) / 1000.0f;
    if (bad)
        LOG("SELFTEST: %d FAILED (part %d, %.0f s)", bad, only, took);
    else
        LOG("SELFTEST: all passed (part %d, %.0f s)", only, took);
    return bad;
}

// --tour: a fixed list of views for looking at the art. Streets and overviews of every district, then models, then what you hold.
static const int TOUR_WORLDS = 40, TOUR_SHEETS = 12, TOUR = TOUR_WORLDS + TOUR_SHEETS + W_COUNT;
static void tourView(int k, bool first) {
    const Land& l = G.land;
    if (k < TOUR_WORLDS) {
        static vec3 cam;
        static float yaw, pit;
        if (first) {
            int th = k / 4, kind = k % 4;
            if (kind == 0) G.makeWorld(4242 + th, th);
            float best = -1e9f;
            u32 q = 99 + k * 31;
            for (int i = 0; i < 3000; i++) {
                const std::vector<vec3>& rd = l.roads[rnd32(q) % l.roads.size()];
                size_t n = 1 + rnd32(q) % (rd.size() - 2);
                vec3 p = rd[n], t = norm(rd[n + 1] - rd[n - 1]);
                float d = Land::samp(l.town, p.x, p.z), a = rnd01(q), y;
                if (kind == 0) { // down the street
                    p.y = l.ceil_(p.x, p.z) - 3.2f;
                    y = yawOf(t);
                } else if (kind == 1) { // the houses across the road
                    vec3 s = V(-t.z, 0, t.x);
                    p = p + s * 5;
                    p.y = l.ceil_(p.x, p.z) - 5;
                    y = yawOf(-s) + .45f;
                } else { // hanging over the town, or over the wilds
                    p = V(rnd01(q) * WORLD, 0, rnd01(q) * WORLD);
                    d = Land::samp(l.town, p.x, p.z) * (kind == 3 ? -1.0f : 1.0f);
                    p.y = l.ceil_(p.x, p.z) - (kind == 3 ? 9 : 34);
                    y = a * 6.28f;
                }
                float up = kind == 2 ? .28f : kind == 3 ? .12f : -.06f;
                if (!l.freeAt(p, 1.5f)) continue;
                Hit h;
                float room = l.cast(p, dirFrom(y, up), 60, h) ? h.t : 60, sc = d * 60 + tmin(room, kind == 1 ? 14.0f : 45.0f);
                if (kind == 1 && room > 20) sc -= 40;
                if (sc > best) {
                    best = sc;
                    cam = canon(p);
                    yaw = y;
                    pit = up;
                }
            }
        }
        buildView(cam, yaw, pit, 0, 80);
        S.world(F, l);
        return;
    }
    k -= TOUR_WORLDS;
    static const int SHEET[TOUR_SHEETS][6] = {
        { M_GNAT, M_WASP, M_LANCER, M_SHEARS, M_SOWER, M_MINE },
        { M_BELL, M_HIVE, M_SHEPHERD, M_KEEPER, M_MOTHER, M_QUEEN },
        { M_RIFLE, M_SHOTGUN, M_REVOLVER, M_LAUNCHER, M_MISSILE, M_HOOK },
        { M_SHIELD, M_ARM, M_CAR, M_VAN, M_LAMP, M_CRANE },
        { M_TREE0, M_TREE1, M_PINE, M_DEAD, M_BUSH, M_STUMP },
        { M_TUFT, M_FLOWER, M_STONE, M_VINE, M_ROOTS, M_SHROOM },
        { M_BENCH, M_BIN, M_HYDRANT, M_POST, M_SIGNPOST, M_FENCE },
        { M_CRATE, M_DRUMS, M_DOOR, M_SHOP, M_BALCONY, M_AC },
        { M_ESCAPE, M_PLANTER, M_TANK, M_DISH, M_VENT, M_CHIMNEY },
        { M_BILL, M_ROCK0, M_ROCK1, M_ROOF, M_STACK, M_HOOKLINE },
        { M_TWIN, M_STORM, M_SWARM, M_MAW, M_HORNET, M_GARDENER },
        { M_FURNACE, M_KING, M_TAILOR, M_EYE, M_LID, M_GATE },
    };
    if (k < TOUR_SHEETS) { // six models a sheet, each scaled to fill its place, turned a little to the side
        if (first && !k) G.makeWorld(4242, 0);
        vec3 cam = V(0, -65, 0);
        buildView(cam, PI, 0, 0, 60); // the sun is behind us
        const Xf room = xfLook(cam, PI, 0);
        const ModelBuilder& mb = models();
        for (int i = 0; i < 6; i++) {
            int id = SHEET[k][i];
            vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo;
            for (u32 q = 0; q < mb.range[id].count; q++) {
                const float* p = mb.v[mb.range[id].first + q].p;
                lo = V(tmin(lo.x, p[0]), tmin(lo.y, p[1]), tmin(lo.z, p[2]));
                hi = V(tmax(hi.x, p[0]), tmax(hi.y, p[1]), tmax(hi.z, p[2]));
            }
            float s = 1.95f / len(hi - lo);
            bool held = k == 2 || (k == 3 && i < 2);
            Xf m = mul(room, xfLook(V((i % 3 - 1) * 1.75f, .82f - (i / 3) * 1.64f, -3.0f), held ? -2.2f : PI - .65f,
                                    held ? .15f : -.12f));
            m.t = m.t - rot(m, (lo + hi) * .5f) * s;
            bool foe = k < 2 || k > 9;
            F.inst[0][id].push_back(makeInst(scaled(m, V(s, s, s)), foe || held ? V(1, 1, 1) : V(.85f, .80f, .72f), MAT_MODEL, 0,
                                             foe    ? 3.0f
                                             : held ? 55.0f
                                                    : 0,
                                             0));
        }
        return;
    }
    k -= TOUR_SHEETS;
    if (first && !k) G.start(4242, 1);
    G.p.weapon = k;
    vec3 cam = canon(l.start + V(0, 2.2f, 0));
    G.p.pos = cam;
    buildView(cam, G.p.yaw, -.02f, 0, 90);
    S.world(F, l);
    S.hands(F, G, 0, 0, 0, 0, k == 1 ? 1.0f : 0);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH);
    char* sl = strrchr(g_dir, '\\');
    if (sl) sl[1] = 0;
    char lp[MAX_PATH + 64];
    int argc = __argc;
    char** argv = __argv;
    auto arg = [&](const char* n) {
        for (int i = 1; i < argc; i++)
            if (!strcmp(argv[i], n)) return i;
        return 0;
    };
    auto val = [&](const char* n, const char* d) {
        int i = arg(n);
        return i && i + 1 < argc ? (const char*)argv[i + 1] : d;
    };
    snprintf(lp, sizeof lp, "%s%s", g_dir, val("--log", "hangtown.log"));
    g_log = fopen(lp, "w");
    g_quiet = arg("--quiet") != 0;
    g_rng = (u32)GetTickCount() | 1;
    if (arg("--selftest")) {
        g_rng = 12345;
        g_noSave = true;
        return selfTest(atoi(val("--part", "0")));
    }
    if (arg("--econ")) {
        g_rng = 12345;
        econTest();
        return 0;
    }
    if (arg("--bosstest")) {
        g_rng = 12345;
        int n = circleTest();
        LOG("circling: %d of 12", n);
        return 0;
    }
    int maxFrames = atoi(val("--frames", "0"));
    float maxSecs = (float)atof(val("--seconds", "0"));
    g_noSave = maxFrames || maxSecs > 0 || arg("--tour");
    loadCfg();
    if (arg("--windowed")) cfg.fullscreen = 0;
    if (arg("--novsync")) cfg.vsync = 0;
    int ww = 1280, wh = 720;
    sscanf(val("--size", "1280x720"), "%dx%d", &ww, &wh);
    if (arg("--lines")) cfg.lines = atoi(val("--lines", "540"));
    g_seed = (u32)atoi(val("--seed", "0"));
    typedef BOOL(WINAPI * DpiFn)(HANDLE);
    HMODULE u32dll = GetModuleHandleA("user32.dll");
    DpiFn dpi = (DpiFn)(void*)GetProcAddress(u32dll, "SetProcessDpiAwarenessContext");
    if (dpi) dpi((HANDLE)-4);
    timeBeginPeriod(1);
    WNDCLASSEXA wc = { sizeof wc };
    wc.lpfnWndProc = wndProc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursor(0, IDC_ARROW);
    wc.hIcon = LoadIcon(0, IDI_APPLICATION);
    wc.lpszClassName = "hangtown";
    RegisterClassExA(&wc);
    RECT r = { 0, 0, ww, wh };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd =
        CreateWindowExA(0, "hangtown", "HANGTOWN", WS_OVERLAPPEDWINDOW, 80, 60, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
    if (!g_wnd) fatal("Could not create a window");
    RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd };
    RegisterRawInputDevices(&rd, 1, sizeof rd);
    bool tour = arg("--tour") != 0;
    if (tour || arg("--hidden")) // draws as usual, but nothing shows up on the desktop and no input is taken
        g_focus = false;
    else {
        ShowWindow(g_wnd, SW_SHOW);
        SetForegroundWindow(g_wnd);
        SetFocus(g_wnd);
        if (cfg.fullscreen) setFullscreen(true);
    }
    R.init(g_wnd, hi, arg("--validate") != 0, cfg.vsync != 0, cfg.lines);
    if (!arg("--mute"))
        A.init(cfg.volume / 100.0f);
    else {
        A.ok = false;
        A.volume = 0;
    }
    G.au = &A;
    g_from = (int)clampf((float)atoi(val("--level", "1")) - 1, 0, SECRET);
    g_menuSeed = g_seed ? g_seed : newSeed();
    G.makeWorld(g_menuSeed + g_from * 7919, g_from);
    if (!arg("--level")) g_from = 0;
    if (arg("--practice")) g_run = RUN_PRACTICE;
    if (arg("--unlock")) {
        g_noSave = true;
        for (int p = 0; p < P_COUNT; p++) cfg.perk[p] = PERKS[p].max;
        syncUnlocks();
        cfg.beat = 31;
        cfg.found = 15;
        cfg.secrets = 15;
        for (int i = 0; i < 8; i++) cfg.practice[i] = 31;
    }
    if (arg("--weapon")) {
        g_weapon = (int)clampf((float)atoi(val("--weapon", "1")) - 1, 0, W_COUNT - 1);
        g_anyWeapon = true;
    }
    g_secretPick = (int)clampf((float)atoi(val("--secret", "1")) - 1, 0, SECRETS - 1);
    if (arg("--pick")) g_sc = SC_PICK;
    if (arg("--fresh")) {
        g_noSave = true;
        cfg = Config();
        cfg.sens = 1;
        cfg.fov = 70;
        cfg.lines = 540;
        cfg.weapons = 1;
    }
    if (arg("--some")) {// a save a few evenings old, for looking at the menus
        g_noSave = true;
        static const int HAVE[8] = { P_RIFLE, P_SHIELD, P_JUMP, P_SKIN, P_PURSE, P_TAIL, P_DASH, P_CHAIN };
        for (int p : HAVE) cfg.perk[p] = 1;
        cfg.perk[P_SKIN] = 2;
        cfg.crowns = 4;
        syncUnlocks();
        cfg.beat = 1;
        cfg.found = 1;
        for (int i = 0; i < 5; i++) cfg.practice[i] = i < 3 ? 3 : 1;
        cfg.lvBest[1] = 23450;
        static const Best B[4] = { { 184230, 21, 412, 1260, 5, 6 }, { 96110, 14, 240, 870, 6, 4 }, { 52300, 9, 131, 540, 7, 3 }, { 8040, 3, 40, 170, 8, 1 } };
        for (int i = 0; i < 4; i++) cfg.best[i] = B[i];
    }
    if (arg("--tree")) g_sc = SC_TREE;
    g_page = atoi(val("--page", "0"));
    bool autop = g_auto = arg("--auto") != 0;
    float skill = (float)atof(val("--skill", "0.6"));
    if (arg("--play") || autop) begin(g_menuSeed, g_from);
    if (arg("--threat")) {
        G.threat = atoi(val("--threat", "1"));
    }
    if (arg("--rich")) G.purse += 5000;
    if (arg("--act")) G.act = (int)clampf((float)atoi(val("--act", "1")) - 1, 0, G.level < LEVELS ? STAGES[G.level].n - 1 : 0);
    if (arg("--act") || arg("--event")) G.actOn = G.level < LEVELS && G.beginAct();
    if (arg("--event")) G.startEvent((int)clampf((float)atoi(val("--event", "1")), 0, EV_COUNT - 1), 60);
    if (arg("--kit")) // some of everything
        for (int u = 0; u < U_COUNT; u++) G.up[u] = tmin(3, UPS[u].max);
    if (arg("--gate")) G.openGate();
    if (arg("--next")) {
        g_noSave = true;
        G.finish();
        G.cleared = true;
        g_sc = cleared();
    }
    if (arg("--die")) {
        G.p.hp = 1;
        G.score = 12340;
        G.kills = 41;
        G.p.pos.y = -50;
    }
    if (arg("--boss")) {
        G.spawnBoss(G.level < ENDLESS ? E_MOTHER + G.level : E_TWIN + G.secret);
        G.bossOut = true;
    }
    if (arg("--zoo")) {
        G.spawnT = 1e9f;
        int T[8] = { E_GNAT, E_SHEARS, E_SOWER, E_HIVE, E_SHEPHERD, E_BELL, E_MINE, E_KEEPER };
        vec3 o = V(0, 0, 0);
        for (int k = 0; k < 30000; k++) {
            o = V(rnd() * WORLD, rnd(0, 20), rnd() * WORLD);
            if (G.land.freeAt(o, 14)) break;
        }
        G.p.pos = o;
        G.p.yaw = g_yaw = 2.2f;
        for (int i = 0; i < 8; i++) {
            G.spawnAt(T[i], o + dirFrom(g_yaw + (i - 3.2f) * .13f, .06f) * (i == 7 ? 24.0f : 9.5f) + V(0, i == 7 ? 8.0f : 0, 0),
                      V(0, 0, 0), false);
            G.en.back().fire = 99;
            G.en.back().face = dirFrom(g_yaw + PI + .5f, 0);
        }
    }
    memset((void*)&G.bot, 0, sizeof G.bot);
    if (arg("--shop")) g_sc = SC_SHOP;
    if (arg("--pause")) g_sc = SC_PAUSE;
    if (arg("--point")) g_pointAt = atoi(val("--point", "-1"));
    int shotEvery = atoi(val("--shotevery", "0"));
    const char* shot = val("--shot", "shot");
    float fixedDt = (float)atof(val("--dt", "0"));
    LARGE_INTEGER fq, t0, t1;
    QueryPerformanceFrequency(&fq);
    QueryPerformanceCounter(&t0);
    int frame = 0, accN = 0;
    double total = 0, worst = 0, acc = 0, run = 0, work = 0, workMax = 0;
    std::vector<float> packed;
    while (!g_quit) {
        memset(g_hit, 0, sizeof g_hit);
        g_mbHit[0] = g_mbHit[1] = false;
        g_mx = g_my = 0;
        MSG m;
        while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) {
            if (m.message == WM_QUIT) g_quit = true;
            TranslateMessage(&m);
            DispatchMessageA(&m);
        }
        if (g_focus && GetForegroundWindow() != g_wnd) {
            g_focus = false;
            clearInput();
        }
        if (g_resized) {
            g_resized = false;
            R.dirty = true;
        }
        QueryPerformanceCounter(&t1);
        double el = (double)(t1.QuadPart - t0.QuadPart) / fq.QuadPart;
        t0 = t1;
        run += el;
        if (frame > 10) {
            total += el;
            worst = tmax(worst, el);
        }
        acc += el;
        accN++;
        if (acc > .5) {
            g_fps = (float)(accN / acc);
            acc = 0;
            accN = 0;
        }
        float dt = fixedDt > 0 ? fixedDt : clampf((float)el, .0001f, .05f);
        g_t += dt;
        A.volume = cfg.volume / 100.0f;
        A.musicVol = cfg.music / 100.0f;
        A.windVol = cfg.wind / 100.0f;
        {
            bool out = outside();
            float want = g_sc == SC_PLAY ? 0.0f : g_sc == SC_PICK ? .12f : out ? .35f : .92f;
            A.jungle.muffle = damp(A.jungle.muffle, want, 6, dt);
            if (g_sc != SC_PLAY) {
                A.speed = 0;
                A.reel = 0;
            }
            if (out) {
                A.intensity = g_sc == SC_PICK ? .45f : .3f;
                A.jungle.threat = 0;
                A.jungle.wantStyle = G.land.theme;
                A.jungle.wantSeed = G.land.seed;
            }
        }
        if (g_hit[VK_F11]) {
            cfg.fullscreen ^= 1;
            setFullscreen(cfg.fullscreen != 0);
            saveCfg();
        }
        if (g_hit[VK_F3]) g_stats = !g_stats;
        F.clear();
        S.H_ = R.H;
        Player& p = G.p;
        if (g_sc == SC_PLAY) {
            if (g_hit[VK_ESCAPE] || (!g_focus && !autop && maxSecs <= 0 && !maxFrames)) {
                g_sc = SC_PAUSE;
                g_page = 0;
                g_hit[VK_ESCAPE] = false;
            } else if (g_hit[VK_TAB] || g_hit['B']) {
                if (G.bossesAlive) {
                    G.pop(V(1, .55f, .4f), 0, "no shopping while a boss is up");
                    A.ui(S_NO, .3f);
                } else
                    g_sc = SC_SHOP;
                g_hit[VK_TAB] = g_hit['B'] = false;
            }
        }
        bool play = g_sc == SC_PLAY;
        if (play) g_pageKey = -1; // the next screen opens fresh
        capture(play && g_focus && !G.dead);

        if (play || g_sc == SC_DEAD) {
            Cmd c;
            memset((void*)&c, 0, sizeof c);
            if (autop && !G.dead) {
                G.autopilot(c, dt, skill);
                g_yaw = c.yaw;
                g_pitch = c.pitch;
            } else if (play && !G.dead) {
                float k = .0011f * cfg.sens;
                g_yaw += g_mx * k;
                g_pitch = clampf(g_pitch - g_my * k, -1.54f, 1.54f);
                c.fwd = (float)(g_key['W'] - g_key['S']);
                c.side = (float)(g_key['D'] - g_key['A']);
                c.jump = g_key[VK_SPACE];
                c.jumpHit = g_hit[VK_SPACE];
                c.fire = g_mb[0] || g_mbHit[0];
                bool hb = g_mb[1] || g_mbHit[1] || g_key['E'], hh = g_mbHit[1] || g_hit['E'];
                if (cfg.hookToggle) {
                    if (hh) g_toggled = !g_toggled;
                    if (g_toggled && !p.hooked && !p.flying && p.hookHeld > 0 && !hb) g_toggled = false;
                    c.hook = g_toggled;
                } else
                    c.hook = hb;
                c.dash = g_hit[VK_SHIFT];
                c.slide = g_key[VK_CONTROL] || g_key['C'];
                c.reload = g_hit['R'];
                c.fireHit = g_mbHit[0];
                c.yaw = g_yaw;
                c.pitch = g_pitch;
            } else {
                c.yaw = g_yaw;
                c.pitch = g_pitch;
            }
            bool was = G.dead;
            G.update(c, dt * G.slowK());
            G.slowT = tmax(0.0f, G.slowT - dt);
            recordGhost();
            bankCrowns();
            if (G.dead && !was) {
                if (!autop) {
                    record();
                    endRun();
                }
                g_page = 0;
            }
            if (G.dead && G.deadT > 1.4f && g_sc == SC_PLAY) {
                g_sc = SC_DEAD;
                if (autop && (maxFrames || maxSecs > 0)) begin(G.runSeed, g_from);
            }
            if (G.cleared && g_sc == SC_PLAY) {
                if (autop) {
                    if (G.level < LEVELS - 1) {
                        G.enter(G.level + 1);
                        arrive();
                    } else
                        begin(G.runSeed, g_from);
                } else {
                    g_sc = cleared();
                    g_page = 0;
                    G.p.vel = V(0, 0, 0);
                }
            }
        }
        if (G.worldDirty) {
            G.worldDirty = false;
            G.land.pack(packed);
            R.setLand(packed.data());
        }

        F.time = g_t + 10;
        setSky(G.land.theme, G.threat + G.threatT / STEP_SECS);
        bool ingame = !outside();
        if (ingame) {
            float sp = len(p.vel), hs = sqrtf(p.vel.x * p.vel.x + p.vel.z * p.vel.z);
            static float py, pp;
            if (play) {
                float dy = wrapAngle(p.yaw - py), dp = p.pitch - pp;
                py = p.yaw;
                pp = p.pitch;
                g_lagY = damp(g_lagY, clampf(dy * 1.4f, -.08f, .08f), 12, dt);
                g_lagP = damp(g_lagP, clampf(dp * 1.4f, -.08f, .08f), 12, dt);
                g_bobA = damp(g_bobA, p.ground ? clampf(hs / 8, 0, 1.3f) : 0, 9, dt);
                g_hookF = damp(g_hookF, p.hooked || p.flying ? 1.0f : 0.0f, 18, dt);
                float lat = dot(p.vel, G.right());
                g_roll = damp(g_roll, p.ground ? 0 : clampf(lat * .0055f, -.13f, .13f) * (p.hooked ? 1.5f : .7f), 6, dt);
                g_fovK = damp(g_fovK, smooth(9, 42, sp), 5, dt);
            }
            vec3 cam = G.eye();
            float bt = p.step * PI / 2.6f;
            cam.y += fabsf(sinf(bt)) * .05f * g_bobA - p.landDip * p.landDip * .35f;
            float yaw = p.yaw, pit = p.pitch, roll = g_roll;
            if (p.shake > 0) {
                yaw += sinf(G.now * 71) * .02f * p.shake;
                pit += sinf(G.now * 83) * .02f * p.shake;
                roll += sinf(G.now * 59) * .02f * p.shake;
            }
            if (G.dead) {
                float t = clampf(G.deadT / 1.2f, 0, 1);
                roll += t * 1.2f;
                cam.y -= t * .9f;
                F.grey = t * .8f;
            }
            buildView(canon(cam), yaw, pit, roll, cfg.fov * (1 + .20f * g_fovK));
            F.speed = g_fovK;
            F.hurt = p.hurtT;
            F.low = G.dead ? 0 : smooth(.4f, .12f, p.hp / G.maxHp());
            F.danger = G.level < ENDLESS ? smooth(0, 8, (float)(G.threat - G.threatBase)) * .8f : 0;
            S.world(F, G.land);
            S.enemies(F, G);
            S.gate(F, G);
            S.acts(F, G);
            if (!G.dead) {
                vec3 h = S.hands(F, G, bt, g_bobA, g_lagY, g_lagP, g_hookF);
                S.rope(F, G, h);
            }
            S.motes(F, G, tmin(1.6f, g_fovK + 1.4f * G.gust));
            if (g_daily && G.run == RUN_CAMPAIGN) S.ghost(F, g_ghost, G.level, G.levelT);
            if (g_sc == SC_PLAY && !G.dead) hud();
            if (g_sc == SC_SHOP || g_sc == SC_NEXT)
                shop();
            else if (g_sc == SC_TREE)
                tree();
            else if (g_sc != SC_PLAY)
                menu();
        } else if (tour) { // three frames each, and a picture of the last
            tourView(frame / 3, frame % 3 == 0);
            if (G.worldDirty) {
                G.worldDirty = false;
                G.land.pack(packed);
                R.setLand(packed.data());
            }
            setSky(G.land.theme, 0);
            g_fade = 0;
            if (frame % 3 == 2) {
                size_t ni = 0;
                for (int q = 0; q < M_COUNT; q++) ni += F.inst[0][q].size();
                LOG("tour %02d: %u objects drawn", frame / 3, (u32)ni);
                snprintf(R.shotPath, sizeof R.shotPath, "%stest_results\\tour_%02d.bmp", g_dir, frame / 3);
            }
            if (frame + 1 >= TOUR * 3) g_quit = true;
        } else {
            const Land& l = G.land;
            float a = g_t * .035f + 1;
            vec3 c = l.start + V(0, 2, 0), cam = c;
            cam = c + V(sinf(a) * 46, -6 + sinf(g_t * .05f) * 10, cosf(a) * 46);
            for (int i = 0; i < 12 && !l.freeAt(cam, 3); i++) cam.y -= 6;
            static vec3 sm;
            if (len(delta(cam, sm)) > 60 || frame < 2) sm = cam;
            sm = canon(sm + delta(cam, sm) * (1 - expf(-dt * .8f)));
            vec3 to = delta(c + V(0, 6, 0), sm);
            buildView(sm, yawOf(to) - .45f, pitchOf(to) * .6f + .08f, 0, 68);
            S.world(F, l);
            if (g_sc == SC_PICK)
                pick();
            else if (g_sc == SC_TREE)
                tree();
            else
                menu();
        }
        g_fade = tmax(0.0f, g_fade - dt * 1.6f);
        F.fade = g_fade;
        if (g_stats) {
            Ui u = { &F.ui, R.W, R.H };
            size_t ni = 0;
            for (int q = 0; q < M_COUNT; q++) ni += F.inst[0][q].size();
            u.textf(14, R.H * .5f, LIP, 1, 0, "%.0f fps  gpu %.2f ms  %u objects  %s", g_fps, R.gpuMs, (u32)ni,
                    R.props.deviceName);
        }
        if (shotEvery && frame && frame % shotEvery == 0)
            snprintf(R.shotPath, sizeof R.shotPath, "%s%s_%04d.bmp", g_dir, shot, frame);
        if (g_hit[VK_F12]) {
            static int sn;
            snprintf(R.shotPath, sizeof R.shotPath, "%sscreenshot_%u_%d.bmp", g_dir, (u32)GetTickCount(), sn++);
        }
        LARGE_INTEGER t2;
        QueryPerformanceCounter(&t2);
        if (frame > 10) { // our own part of the frame, without waiting for the screen
            double w = (double)(t2.QuadPart - t1.QuadPart) / fq.QuadPart;
            work += w;
            workMax = tmax(workMax, w);
        }
        R.draw(F);
        frame++;
        if ((maxFrames && frame >= maxFrames) || (maxSecs > 0 && run >= maxSecs)) g_quit = true;
        if (IsIconic(g_wnd)) Sleep(15);
    }
    LOG("ran %d frames, average %.2f ms (%.0f fps), worst %.1f ms, gpu %.2f ms, validation errors %d", frame,
        total / tmax(1, frame - 11) * 1000, tmax(1, frame - 11) / tmax(total, 1e-9), worst * 1000, R.gpuMs, g_validationErrors);
    LOG("the game's own work: %.2f ms a frame, worst %.2f ms", work / tmax(1, frame - 11) * 1000, workMax * 1000);
    double ms = 1000.0 / fq.QuadPart / tmax(1, frame);
    LOG("own work in drawing: wait %.2f, record %.2f, submit %.2f, present %.2f ms a frame", R.spent[0] * ms, R.spent[1] * ms,
        R.spent[2] * ms, R.spent[3] * ms);
    leave();
    saveCfg();
    capture(false);
    A.shutdown();
    R.shutdown();
    DestroyWindow(g_wnd);
    timeEndPeriod(1);
    LOG("clean exit");
    if (g_log) fclose(g_log);
    return g_validationErrors ? 2 : 0;
}

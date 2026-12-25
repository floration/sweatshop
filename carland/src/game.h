// game.h - the game: save data, the player and the other cars, routes (races, GPS), traffic, events, effects,
// and turning all of it into a frame.
#pragma once
#include "car.h"
#include "ui.h"
#include "audio.h"
#include <queue>
#include <functional>

static Renderer R; static Audio A; static World WLD; static FrameDesc F; static Ui U;
static bool g_quiet;

// ------------------------------------------------------------------ settings
struct Config { int volume, music, fullscreen, vsync, res, units, blur, shake, traffic, timeMode, cops, peds, palette, light, gfx, weather; };
static Config cfg = { 80, 45, 1, 1, 0, 0, 1, 1, 1, 0, 1, 1, 0, 0, 0, 0 };   /* weather: 0 changing, 1 always clear. light: 0 per vertex (N64), 1 per pixel. gfx: 0 the retro look, 1 normal graphics (overrides res, palette and light) */
static const char* PALETTE_NAME[3] = { "FULL", "SOFT", "OFF" };
static const float PALETTE_K[3] = { 1.0f, 0.55f, 0.0f };
static bool g_cruise;   // CRUISE: free roam with no events, no career, just the city
static const char* TRAFFIC_NAME[3] = { "OFF", "NORMAL", "HEAVY" };
static const int RES_LINES[4] = { 360, 240, 480, 0 };   // the N64 look: the world draws at 360 lines and the VI scales it up
static int wantLines() { return cfg.gfx ? 0 : RES_LINES[cfg.res]; }
static const char* RES_NAME[4] = { "360 (N64)", "240 (CHUNKY)", "480 (HI-RES)", "NATIVE" };
static const char* TIME_NAME[4] = { "DAY AND NIGHT", "ALWAYS NOON", "ALWAYS SUNSET", "ALWAYS NIGHT" };
static char g_dir[MAX_PATH], g_data[MAX_PATH];
static FILE* openSafe(const char* path, char* tmp) { snprintf(tmp, MAX_PATH, "%s.tmp", path); return fopen(tmp, "w"); }
static void closeSafe(FILE* f, const char* path, const char* tmp) { bool ok = fflush(f) == 0 && !ferror(f); fclose(f); if (ok) MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH); else DeleteFileA(tmp); }
static void chooseDataDir() {
    snprintf(g_data, MAX_PATH, "%s", g_dir); char p[MAX_PATH]; snprintf(p, MAX_PATH, "%scarland.cfg", g_dir); FILE* f = fopen(p, "a"); if (f) { fclose(f); return; }
    const char* ad = getenv("APPDATA"); if (!ad || !*ad) return; snprintf(g_data, MAX_PATH, "%s\\Carland\\", ad); CreateDirectoryA(g_data, 0);
}
static void loadCfg() {
    char p[MAX_PATH]; snprintf(p, MAX_PATH, "%scarland.cfg", g_data); FILE* f = fopen(p, "r"); if (!f) return; char l[200], k[64]; int v;
    while (fgets(l, sizeof l, f)) if (sscanf(l, "%63s %d", k, &v) == 2) {
#define I(x) if (!strcmp(k, #x)) cfg.x = v;
        I(volume) I(music) I(fullscreen) I(vsync) I(res) I(units) I(blur) I(shake) I(traffic) I(timeMode) I(cops) I(peds) I(palette) I(light) I(gfx) I(weather)
#undef I
    }
    fclose(f); cfg.volume = (int)clampf((float)cfg.volume, 0, 100); cfg.music = (int)clampf((float)cfg.music, 0, 100); cfg.res = (int)clampf((float)cfg.res, 0, 3); cfg.timeMode = (int)clampf((float)cfg.timeMode, 0, 3); cfg.traffic = (int)clampf((float)cfg.traffic, 0, 2); cfg.palette = (int)clampf((float)cfg.palette, 0, 2); cfg.gfx = cfg.gfx != 0; cfg.weather = cfg.weather != 0;
}
static void saveCfg() { if (g_quiet) return; char p[MAX_PATH], tp[MAX_PATH]; snprintf(p, MAX_PATH, "%scarland.cfg", g_data); FILE* f = openSafe(p, tp); if (!f) return;
    fprintf(f, "volume %d\nmusic %d\nfullscreen %d\nvsync %d\nres %d\nunits %d\nblur %d\nshake %d\ntraffic %d\ntimeMode %d\ncops %d\npeds %d\npalette %d\nlight %d\ngfx %d\nweather %d\n",cfg.volume, cfg.music, cfg.fullscreen, cfg.vsync, cfg.res, cfg.units, cfg.blur, cfg.shake, cfg.traffic, cfg.timeMode, cfg.cops, cfg.peds, cfg.palette, cfg.light, cfg.gfx, cfg.weather); closeSafe(f, p, tp); }

// ------------------------------------------------------------------ the save
struct Cond { float part[PT_COUNT], hp, pull; double km; bool salv; int nd; vec3 dentP[8]; float dentK[8];   // how a car you own is holding up
    void fresh() { for (int i = 0; i < PT_COUNT; i++) part[i] = 1; hp = 100; pull = 0; km = 0; salv = false; nd = 0; }
    float shape() const { float k = 0; for (int i = 0; i < PT_COUNT; i++) k += part[i]; return k / PT_COUNT * 0.8f + hp * 0.002f; } };
struct Owned { bool own; Tune t; int paint; Cond c; };
struct Biz { int level; double from; };   // a place of yours: how built up it is, and the hour its till was last emptied
enum JobKind { JK_DELIVERY, JK_TRUCK, JK_TOW, JK_AMBO, JK_FIRE, NJOB };
struct RaceRec { int place; float time; double wonAt; };   // wonAt: distance driven (SV.driven) at the last win, for the repeat-win prize
struct Save {
    u32 seed; long long money; int car; Owned cars[NCARS]; double px, pz; float py, yaw, tod;   // py: height, so a car left up on a motorway is still up there
    std::unordered_set<u64> found; std::unordered_map<u64, RaceRec> races; std::unordered_map<u64, int> traps; std::unordered_set<u64> vistas;
    bool hasWp; double wpx, wpz; char wpName[64]; double driven; int wins, events;
    int rep, winK[3], escapes, busts, smashed, bestStars; u32 chal;   // the career
    std::unordered_map<u64, Biz> biz; std::unordered_set<u64> bought; double hours; int jobs[NJOB], restored;   // bought: wrecks already taken from the junkyards. hours: of the world's clock, since the start
};
static bool g_condLive;   // g_pc is a car out of this save, so its wear belongs in it
static void storeCond();
static bool g_guest; static void guestSave();   // net.h: in somebody else's world, so only the garage and the wallet are ours to save
static Save SV; static bool g_haveSave, g_rehome;   // g_rehome: start over from the home garage
static void newSave(u32 seed) {
    g_condLive = false; for (int i = 0; i < NCARS; i++) SV.cars[i].c.fresh(); SV.biz.clear(); SV.bought.clear(); SV.hours = 0; for (int& j : SV.jobs) j = 0; SV.restored = 0;
    SV.seed = seed; SV.money = 2500; SV.car = 0; for (int i = 0; i < NCARS; i++) { SV.cars[i].own = i == 0; memset(&SV.cars[i].t, 0, sizeof(Tune)); SV.cars[i].paint = -1; }
    SV.px = SV.pz = 0; SV.py = NOY; SV.yaw = 0; SV.tod = 9.5f; SV.found.clear(); SV.races.clear(); SV.traps.clear(); SV.vistas.clear(); SV.hasWp = false; SV.wpName[0] = 0; SV.driven = 0; SV.wins = 0; SV.events = 0;
    SV.rep = 0; SV.winK[0] = SV.winK[1] = SV.winK[2] = 0; SV.escapes = SV.busts = SV.smashed = SV.bestStars = 0; SV.chal = 0;
}
static void savPath(char* o) { snprintf(o, MAX_PATH, "%scarland.sav", g_data); }
// The save is built as text on the main thread, then written to disk on a worker so a big save never hitches a frame.
// Explored chunks are stored as runs along each row ("xr z x0 count"), which keeps the file small after hours of driving.
static std::thread g_saveTh;
static void appendf(std::string& o, const char* fmt, ...) { char b[512]; va_list a; va_start(a, fmt); int n = vsnprintf(b, sizeof b, fmt, a); va_end(a); if (n > 0) o.append(b, (size_t)tmin(n, (int)sizeof b - 1)); }
static void saveFlush() { if (g_saveTh.joinable()) g_saveTh.join(); }
static bool g_visit;   // looking round somebody else's world from a postcard: nothing there is saved
static void writeSave() {
    if (g_quiet || g_visit) return; if (g_guest) { guestSave(); return; } storeCond(); char p[MAX_PATH]; savPath(p); std::string o; o.reserve(64 * 1024);
    appendf(o, "carland 5\nseed %u\nmoney %lld\ncar %d\npos %.3f %.3f %.4f %.2f\ntod %.3f\ndriven %.3f\nwins %d %d\ncareer %d %d %d %d %d %d %d %d %u\n", SV.seed, SV.money, SV.car, SV.px, SV.pz, SV.yaw, SV.py, SV.tod, SV.driven, SV.wins, SV.events,
        SV.rep, SV.winK[0], SV.winK[1], SV.winK[2], SV.escapes, SV.busts, SV.smashed, SV.bestStars, SV.chal);
    for (int i = 0; i < NCARS; i++) if (SV.cars[i].own) appendf(o, "own %d %d %d %d %d %d %d\n", i, SV.cars[i].t.up[0], SV.cars[i].t.up[1], SV.cars[i].t.up[2], SV.cars[i].t.up[3], SV.cars[i].t.up[4], SV.cars[i].paint);
    appendf(o, "life %.3f %d %d %d %d %d %d\n", SV.hours, SV.jobs[0], SV.jobs[1], SV.jobs[2], SV.jobs[3], SV.jobs[4], SV.restored);
    for (int i = 0; i < NCARS; i++) if (SV.cars[i].own) { const Cond& c = SV.cars[i].c; appendf(o, "setup %d", i); for (int k = 0; k < ST_COUNT; k++) appendf(o, " %d", setOf(SV.cars[i].t, k)); appendf(o, "\ncond %d %.1f %.0f %.2f %d", i, c.hp, c.pull, c.km, c.salv ? 1 : 0); for (int k = 0; k < PT_COUNT; k++) appendf(o, " %.3f", c.part[k]); appendf(o, "\n");
        for (int k = 0; k < c.nd; k++) appendf(o, "dent %d %.2f %.2f %.2f %.3f\n", i, c.dentP[k].x, c.dentP[k].y, c.dentP[k].z, c.dentK[k]); }
    for (auto& kv : SV.biz) appendf(o, "biz %d %d %d %.3f\n", ckx(kv.first), ckz(kv.first), kv.second.level, kv.second.from);
    for (u64 k : SV.bought) appendf(o, "bought %llu\n", (unsigned long long)k);
    for (u64 k : SV.found) appendf(o, "found %d %d\n", ckx(k), ckz(k));
    for (auto& kv : SV.races) appendf(o, "race %d %d %d %.3f %.1f\n", ckx(kv.first), ckz(kv.first), kv.second.place, kv.second.time, kv.second.wonAt);
    for (auto& kv : SV.traps) appendf(o, "trap %d %d %d\n", ckx(kv.first), ckz(kv.first), kv.second);
    for (u64 k : SV.vistas) appendf(o, "vista %d %d\n", ckx(k), ckz(k));
    { std::vector<std::pair<int, int>> ex; ex.reserve(WLD.explored.size()); for (u64 k : WLD.explored) ex.push_back(std::make_pair(ckz(k), ckx(k))); std::sort(ex.begin(), ex.end());
      for (size_t i = 0; i < ex.size();) { size_t j = i + 1; while (j < ex.size() && ex[j].first == ex[i].first && ex[j].second == ex[j - 1].second + 1) j++; appendf(o, "xr %d %d %d\n", ex[i].first, ex[i].second, (int)(j - i)); i = j; } }
    if (SV.hasWp) appendf(o, "wp %.2f %.2f %s\n", SV.wpx, SV.wpz, SV.wpName);
    saveFlush(); std::string path = p;
    g_saveTh = std::thread([o, path]() { char tp[MAX_PATH]; FILE* f = openSafe(path.c_str(), tp); if (!f) return; fwrite(o.data(), 1, o.size(), f); closeSafe(f, path.c_str(), tp); });
}
static bool loadSave() {
    saveFlush(); char p[MAX_PATH]; savPath(p); FILE* f = fopen(p, "r"); if (!f) return false; newSave(1); char l[256]; bool ok = false; int ver = 0;
    while (fgets(l, sizeof l, f)) {
        char k[32]; if (sscanf(l, "%31s", k) != 1) continue; const char* r = l + strlen(k); int a, b, c, d, e, g, h; double x = 0, z; float y, t;
        if (!strcmp(k, "carland")) { ok = true; sscanf(r, "%d", &ver); }
        else if (!strcmp(k, "seed")) sscanf(r, "%u", &SV.seed);
        else if (!strcmp(k, "money")) sscanf(r, "%lld", &SV.money);
        else if (!strcmp(k, "car")) { sscanf(r, "%d", &a); SV.car = (int)clampf((float)a, 0, NCARS - 1); }
        else if (!strcmp(k, "pos") && (t = NOY, sscanf(r, "%lf %lf %f %f", &x, &z, &y, &t)) >= 3) { SV.px = x; SV.pz = z; SV.yaw = y; SV.py = t; }
        else if (!strcmp(k, "tod")) sscanf(r, "%f", &SV.tod);
        else if (!strcmp(k, "driven")) sscanf(r, "%lf", &SV.driven);
        else if (!strcmp(k, "wins")) sscanf(r, "%d %d", &SV.wins, &SV.events);
        else if (!strcmp(k, "career")) sscanf(r, "%d %d %d %d %d %d %d %d %u", &SV.rep, &SV.winK[0], &SV.winK[1], &SV.winK[2], &SV.escapes, &SV.busts, &SV.smashed, &SV.bestStars, &SV.chal);
        else if (!strcmp(k, "own") && sscanf(r, "%d %d %d %d %d %d %d", &a, &b, &c, &d, &e, &g, &h) == 7 && a >= 0 && a < NCARS) { SV.cars[a].own = true; int u[5] = { b, c, d, e, g }; for (int i = 0; i < 5; i++) SV.cars[a].t.up[i] = (int)clampf((float)u[i], 0, 3); SV.cars[a].paint = (int)clampf((float)h, -1, NPAINTS - 1); }
        else if (!strcmp(k, "life")) sscanf(r, "%lf %d %d %d %d %d %d", &SV.hours, &SV.jobs[0], &SV.jobs[1], &SV.jobs[2], &SV.jobs[3], &SV.jobs[4], &SV.restored);
        else if (!strcmp(k, "setup") || !strcmp(k, "cond") || !strcmp(k, "dent")) { char* en = 0; long i = strtol(r, &en, 10); if (i < 0 || i >= NCARS) continue; Cond& cd = SV.cars[i].c; auto num = [&]() { char* e0 = en; float v = strtof(en, &en); return en == e0 || !(v > -1e7f && v < 1e7f) ? 0.0f : v; };
            if (k[0] == 's') for (int q = 0; q < ST_COUNT; q++) SV.cars[i].t.set[q] = (int)clampf(num(), 0, (float)SETUP_N[q] - 1);
            else if (k[0] == 'c') { cd.hp = clampf(num(), 1, 100); cd.pull = clampf(num(), -1, 1); cd.km = tmax(0.0f, num()); cd.salv = num() > 0; for (int q = 0; q < PT_COUNT; q++) cd.part[q] = clampf(num(), 0, 1); }
            else if (cd.nd < 8) { float dx = num(), dy = num(), dz = num(); cd.dentP[cd.nd] = V(dx, dy, dz); cd.dentK[cd.nd++] = clampf(num(), 0, 0.38f); } }
        else if (!strcmp(k, "biz") && sscanf(r, "%d %d %d %lf", &a, &b, &c, &x) == 4) { Biz bz = { (int)clampf((float)c, 1, 3), x }; SV.biz[ckey(a, b)] = bz; }
        else if (!strcmp(k, "bought")) { unsigned long long q; if (sscanf(r, "%llu", &q) == 1) SV.bought.insert((u64)q); }
        else if (!strcmp(k, "found") && sscanf(r, "%d %d", &a, &b) == 2) SV.found.insert(ckey(a, b));
        else if (!strcmp(k, "race") && sscanf(r, "%d %d %d %f %lf", &a, &b, &c, &t, &x) >= 4) { RaceRec rr = { c, t, x }; SV.races[ckey(a, b)] = rr; }
        else if (!strcmp(k, "trap") && sscanf(r, "%d %d %d", &a, &b, &c) == 3) SV.traps[ckey(a, b)] = c;
        else if (!strcmp(k, "vista") && sscanf(r, "%d %d", &a, &b) == 2) SV.vistas.insert(ckey(a, b));
        else if (!strcmp(k, "x") && sscanf(r, "%d %d", &a, &b) == 2) WLD.explored.insert(ckey(a, b));
        else if (!strcmp(k, "xr") && sscanf(r, "%d %d %d", &b, &a, &c) == 3 && c > 0 && c < 1000000) { for (int q = 0; q < c; q++) WLD.explored.insert(ckey(a + q, b)); }
        else if (!strcmp(k, "wp") && sscanf(r, "%lf %lf", &x, &z) == 2) { SV.hasWp = true; SV.wpx = x; SV.wpz = z; const char* nm = r; int sp = 0; while (*nm && sp < 3) { if (*nm == ' ') { while (*nm == ' ') nm++; sp++; if (sp == 3) break; } else nm++; } snprintf(SV.wpName, sizeof SV.wpName, "%s", nm); size_t L = strlen(SV.wpName); while (L && (SV.wpName[L - 1] == '\n' || SV.wpName[L - 1] == '\r')) SV.wpName[--L] = 0; }
    }
    // a save from before the world was remapped: the cars, money and career carry over, but its places aren't there any more
    if (ver < 5) { g_rehome = true; SV.found.clear(); SV.races.clear(); SV.traps.clear(); SV.vistas.clear(); SV.biz.clear(); WLD.explored.clear(); SV.hasWp = false; }
    fclose(f); SV.cars[0].own = true; if (!SV.cars[SV.car].own) SV.car = 0; return ok;
}

// ------------------------------------------------------------------ input
struct PadState { bool ok; float lx, ly, lt, rt; WORD btn, prev; };
static PadState g_pad; static bool g_key[256], g_hit[256], g_mb[2], g_mbHit[2], g_focus = true, g_quit, g_resized; static int g_wheel; static POINT g_cursor; static bool g_cursorMoved;
static bool padHit(WORD b) { return g_pad.ok && (g_pad.btn & b) && !(g_pad.prev & b); }
static bool hitAny(int a, int b = 0, int c = 0) { return g_hit[a] || (b && g_hit[b]) || (c && g_hit[c]); }
static float g_stickRep; static int g_stickDir;
static bool menuUp() { return hitAny(VK_UP, 'W') || padHit(0x0001) || g_stickDir == -1; }
static bool menuDown() { return hitAny(VK_DOWN, 'S') || padHit(0x0002) || g_stickDir == 1; }
static bool menuLeft() { return hitAny(VK_LEFT, 'A') || padHit(0x0004) || g_stickDir == -2; }
static bool menuRight() { return hitAny(VK_RIGHT, 'D') || padHit(0x0008) || g_stickDir == 2; }
static bool menuOk() { return hitAny(VK_RETURN, VK_SPACE) || padHit(0x1000); }
static bool menuBack() { return hitAny(VK_ESCAPE, VK_BACK) || padHit(0x2000); }

// ------------------------------------------------------------------ world space helpers (floating origin)
static double g_ox, g_oz;
static inline vec3 toLocal(double x, double y, double z) { return V((float)(x - g_ox), (float)y, (float)(z - g_oz)); }
static inline double wX(float lx) { return g_ox + lx; } static inline double wZ(float lz) { return g_oz + lz; }
static float groundY(float lx, float lz, float y = NOY) { GroundHit g; groundAt(WLD, wX(lx), wZ(lz), g, y); return g.h; }   // y: the height of whatever is asking (see groundAt)

// ------------------------------------------------------------------ car models (built on demand, one per car and colour)
static std::vector<CarModel> g_models; static std::vector<u64> g_modelKeys;   // one per car, colour and set of visible upgrades
static int modelFor(int id, vec3 paint, const Tune& t) {
    bool share = !isSpecial(id) && t.up[UP_NITRO] == 0 && !(paint.x == COP_PAINT.x && paint.y == COP_PAINT.y && paint.z == COP_PAINT.z); if (share) paint = CARS[id].paint;   /* one model for every colour, painted as it's drawn */
    u64 k = (u64)id | (u64)((u32)(paint.x * 255) | (u32)(paint.y * 255) << 8 | (u32)(paint.z * 255) << 16) << 8; if (share) k |= 1ull << 50; for (int u = 0; u < UP_COUNT; u++) k |= (u64)(t.up[u] & 3) << (32 + u * 2);
    for (size_t i = 0; i < g_modelKeys.size(); i++) if (g_modelKeys[i] == k) return (int)i;
    g_models.push_back(CarModel()); buildCarModel(id, paint, t, g_models.back(), share); g_modelKeys.push_back(k); return (int)g_models.size() - 1; }
static vec3 paintOf(int id) { int p = SV.cars[id].paint; return p < 0 ? CARS[id].paint : PAINTS[p]; }

// ------------------------------------------------------------------ the cars on the road
enum Role { ROLE_RACER, ROLE_TRAFFIC, ROLE_COP, ROLE_PARKED, ROLE_NET };   // PARKED: broken down, crashed or waiting for a tow. NET: another player
struct Agent {
    Car car; int model; Driver drv; Path path; std::vector<float> lim; int role; char name[24];
    int cpN; bool chasing; float routeT; bool routed;   // free-route checkpoints passed; police: chasing, route refresh
    bool sees, searching; float seeT; int slot;         // police: has you in sight, looking for you, when it next looks, and its place in the pack
    // (agents are always made as Agent(), so these start at zero)
    bool finished; float finishT, prog, lastS; int lap, idx; NodeId node; GEdge edge; bool hasEdge; float nearT; bool nearMissed;
    std::vector<GEdge> edges; float stuckT, life; NodeId prevNode; float baseSkill;
    bool siren;    // an ambulance or fire engine on a call: lights, siren, and it doesn't stop for reds
    bool towed, respond, netRace; float dodgeT; int tag;   // on your hook; an emergency crew on its way to an accident; in your race; going round something; which job or player it belongs to
    float burnT;   // blown up from the debug menu: burning wreck, wheels off
};
static Car g_pc; static int g_pmodel; static std::vector<Agent> g_ag;
static bool g_noCond; static int g_hire = -1;   // g_noCond: the self test's cars stay new. g_hire: driving a company's vehicle, not one of yours
static void storeCond() { if (!g_condLive || g_noCond || g_hire >= 0 || !SV.cars[g_pc.id].own) return; Cond& c = SV.cars[g_pc.id].c; for (int i = 0; i < PT_COUNT; i++) c.part[i] = g_pc.part[i]; c.hp = tmax(g_pc.hp, 1.0f); c.pull = g_pc.pullDir; c.nd = g_pc.nd; for (int i = 0; i < c.nd; i++) { c.dentP[i] = g_pc.dentP[i]; c.dentK[i] = g_pc.dentK[i]; } }
static void loadCond(Car& k, const Cond& c) { for (int i = 0; i < PT_COUNT; i++) k.part[i] = c.part[i]; k.hp = c.hp; k.pullDir = c.pull; k.nd = c.nd; for (int i = 0; i < c.nd; i++) { k.dentP[i] = c.dentP[i]; k.dentK[i] = c.dentK[i]; } }
static float g_t, g_tod, g_dtGame; static bool g_noir = true;   // the jazz noir look: permanent night
static bool noirOn() { return g_noir && !cfg.gfx; }   // normal graphics get a real day and night

// ------------------------------------------------------------------ routes over the road graph
struct Visit { double d; NodeId n; u64 prev; GEdge via; bool hasVia; };
static inline u64 ekey(const GEdge& e) { return ckey(e.ei, e.ej) * 0x9E3779B97F4A7C15ull + (u64)(e.edir * 2 + (e.hwy ? 1 : 0)) * 0xC2B2AE3D27D4EB4Full; }
static float speedLimit(int kind) { static const float L[7] = { 0, 25, 31, 15, 13, 19, 17 }; return L[kind]; }   // m/s, by RD_ kind
// Dijkstra (or A* toward a target) from s, out to `limit` metres along the roads
static void search(NodeId s, double limit, std::unordered_map<u64, Visit>& vis, const std::unordered_set<u64>* banned, const NodeId* target, int maxNodes, bool byTime = false) {   // byTime: slower roads count as longer
    typedef std::pair<double, u64> QE; std::priority_queue<QE, std::vector<QE>, std::greater<QE> > pq; vis.clear();
    Visit v0; v0.d = 0; v0.n = s; v0.prev = 0; v0.hasVia = false; vis[nkey(s)] = v0; pq.push(QE(0, nkey(s)));
    DP tp = target ? nodePos(*target) : DP{ 0, 0 }; std::vector<GEdge> ed; int expanded = 0;
    while (!pq.empty() && expanded < maxNodes) {
        QE q = pq.top(); pq.pop(); Visit cur = vis[q.second]; double h0 = target ? sqrt((nodePos(cur.n).x - tp.x) * (nodePos(cur.n).x - tp.x) + (nodePos(cur.n).z - tp.z) * (nodePos(cur.n).z - tp.z)) : 0;
        if (q.first > cur.d + h0 + 1e-6) continue; expanded++;
        if (target && cur.n == *target) break;
        edgesOf(cur.n, ed);
        for (const GEdge& e : ed) {
            if (banned && banned->count(ekey(e))) continue; double nd = cur.d + e.len * (byTime ? 31.0f / speedLimit(e.kind) : 1.0f); if (nd > limit) continue; u64 tk = nkey(e.to);
            auto it = vis.find(tk); if (it != vis.end() && it->second.d <= nd) continue;
            Visit nv; nv.d = nd; nv.n = e.to; nv.prev = q.second; nv.via = e; nv.hasVia = true; vis[tk] = nv;
            double h = 0; if (target) { DP p = nodePos(e.to); h = sqrt((p.x - tp.x) * (p.x - tp.x) + (p.z - tp.z) * (p.z - tp.z)); }
            pq.push(QE(nd + h, tk));
        }
    }
}
static void edgesTo(const std::unordered_map<u64, Visit>& vis, u64 end, std::vector<GEdge>& out) {
    out.clear(); u64 k = end; int guard = 0; while (guard++ < 100000) { auto it = vis.find(k); if (it == vis.end() || !it->second.hasVia) break; out.push_back(it->second.via); k = it->second.prev; } std::reverse(out.begin(), out.end());
}
static void edgesToPath(const std::vector<GEdge>& es, Path& path, std::vector<float>* lim, bool closed = false) {
    std::vector<DP> raw; std::vector<int> who; std::vector<float> rl; routePts(es, raw, closed, &who);
    for (int k : who) rl.push_back(speedLimit(es[k].kind));
    fillY(raw);
    path.p.clear(); if (lim) lim->clear(); if (raw.size() < 2) { path.finish(); return; }
    // resample every 4 m
    path.p.push_back(raw[0]); if (lim) lim->push_back(rl[0]); double carry = 0;
    for (size_t i = 1; i < raw.size(); i++) { double dx = raw[i].x - raw[i - 1].x, dz = raw[i].z - raw[i - 1].z, L = sqrt(dx * dx + dz * dz); double t = 4 - carry;
        while (t <= L) { DP p = { raw[i - 1].x + dx * t / L, raw[i - 1].z + dz * t / L, lerpf(raw[i - 1].y, raw[i].y, (float)(t / L)) }; path.p.push_back(p); if (lim) lim->push_back(rl[i]); t += 4; } carry = L - (t - 4); }
    path.p.push_back(raw.back()); if (lim) lim->push_back(rl.back()); path.finish();
}

// ------------------------------------------------------------------ races
struct RaceDef {
    bool ok; u64 key; Poi poi; char name[64]; int kind, tier, laps, reward; float par; Path path; bool loop; double len;
    int oppCar[5]; Tune oppTune[5]; vec3 oppPaint[5]; char oppName[5][24]; int nopp, oppPI;
    std::vector<DP> cpts; std::vector<float> cpS;   // free-route modes: the checkpoints, and where the rivals' route passes each
};
// CHECKPOINT: race rivals through checkpoints, any way you like. CIRCUIT: laps of a set route against rivals.
// BLITZ: alone against a countdown, through checkpoints, any way you like.
static const char* RACE_KIND[3] = { "CHECKPOINT", "CIRCUIT", "BLITZ" };
static inline bool freeRoute(int kind) { return kind != RK_CIRCUIT; }
static int tierAt(double x, double z, u32 h) { double km = sqrt(x * x + z * z) / 1000.0; return (int)clampf((float)(1 + km / 1.8 + (int)(h % 3) - 1), 1, 10); }
static std::string personName(u32 h) { static const char* FN = "ABCDEFGHJKLMNPRSTVWZ"; std::string n; n += FN[h % 20]; n += ". "; std::string s = makeName(h * 2654435761u + 7); if (s.size() > 9) s = s.substr(0, 9); n += s; return n; }
static inline bool throughNode(NodeId n) { float R; return (n.t == 1 || n.t == 2) && !isRound(n, R); }   // on a main road, so there's always more than one way on, and not a roundabout, whose middle is an island
// ------------------------------------------------------------------ city circuits
// The city's street graph comes first; a circuit is then found in it, never drawn freehand. About 100 candidate closed
// loops are walked out over the town streets (no street used twice, no junction visited twice), each one is resampled,
// split into corners and straights, validated and scored, and the best one becomes the race.
struct TrackGenCfg {
    int candidates = 100, tries = 6;                // loops to score, and walk attempts per loop
    int cornersMin = 13, cornersMax = 22;          // the corner count to aim for
    float lenMin = 1400, lenMax = 2800;           // track length (m); the tier picks a target in between
    float cornerDeg = 20, cornerR = 110;           // a corner turns at least this much, tighter than this radius
    float maxStraight = 230, width = 16;          // the longest straight we like; road width (city streets are 16 m)
    float wCorner = 0.25f, wShape = 0.2f, wStraight = 0.2f, wLR = 0.15f, wRadius = 0.1f, wFlow = 0.1f;   // score weights
};
static TrackGenCfg g_tgc; static u32 g_trackSalt;   // the debug menu bumps the salt to reroll every circuit
struct TrackCorner { int v0, v1; float ang, radius; };
struct TrackEval {
    bool valid; const char* why; float score, sCorner, sShape, sStraight, sLR, sRadius, sFlow;
    int corners, lefts, rights, hairpins, over; float longest, len; std::vector<TrackCorner> cs; std::vector<DP> pts;
};
struct TrackDebug { bool on, has; std::vector<std::vector<DP>> cand; std::vector<char> candOk; TrackEval best; int tried, valid; DP start; std::map<std::string, int> why; };
static TrackDebug g_tdbg;
static void resampleDP(const std::vector<DP>& in, double step, std::vector<DP>& out) {
    out.clear(); if (in.size() < 2) return; out.push_back(in[0]); double carry = 0;
    for (size_t i = 1; i < in.size(); i++) { double dx = in[i].x - in[i - 1].x, dz = in[i].z - in[i - 1].z, L = sqrt(dx * dx + dz * dz); if (L < 1e-9) continue; double t = step - carry;
        while (t <= L) { DP p = { in[i - 1].x + dx * t / L, in[i - 1].z + dz * t / L }; out.push_back(p); t += step; } carry = L - (t - step); }
}
static float entropy01(const int* c, int k) { int n = 0; for (int i = 0; i < k; i++) n += c[i]; if (n == 0) return 0; double h = 0; for (int i = 0; i < k; i++) if (c[i]) { double p = c[i] / (double)n; h -= p * log(p); } return (float)(h / log((double)k)); }
static bool segX(DP a, DP b, DP c, DP d) {   // do segments ab and cd properly cross?
    auto o = [](DP p, DP q, DP r) { double v = (q.x - p.x) * (r.z - p.z) - (q.z - p.z) * (r.x - p.x); return v > 1e-9 ? 1 : v < -1e-9 ? -1 : 0; };
    return o(a, b, c) * o(a, b, d) < 0 && o(c, d, a) * o(c, d, b) < 0;
}
static TrackEval evalTrack(const std::vector<DP>& raw) {
    const TrackGenCfg& C = g_tgc; TrackEval ev; ev.valid = false; ev.why = ""; ev.score = -1; ev.sCorner = ev.sShape = ev.sStraight = ev.sLR = ev.sRadius = ev.sFlow = 0;
    ev.corners = ev.lefts = ev.rights = ev.hairpins = ev.over = 0; ev.longest = 0; ev.len = 0;
    const double STEP = 5; resampleDP(raw, STEP, ev.pts); std::vector<DP>& p = ev.pts;
    if (p.size() < 60) { ev.why = "too short"; return ev; }
    DP a = p.front(), b = raw.back(); if ((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z) > 15 * 15) { ev.why = "not closed"; return ev; }
    if ((p.back().x - a.x) * (p.back().x - a.x) + (p.back().z - a.z) * (p.back().z - a.z) < 1) p.pop_back();
    int m = (int)p.size(); ev.len = (float)(m * STEP);
    // headings and turns, round the loop
    std::vector<double> hd(m), d(m), k(m); for (int i = 0; i < m; i++) { DP q = p[(i + 1) % m]; hd[i] = atan2(q.z - p[i].z, q.x - p[i].x); }
    for (int i = 0; i < m; i++) { double t = hd[i] - hd[(i - 1 + m) % m]; while (t > PI) t -= 2 * PI; while (t < -PI) t += 2 * PI; d[i] = t; }
    for (int i = 0; i < m; i++) if (fabs(d[i]) > 2.6) { ev.why = "impossible turn"; return ev; }   // a near U-turn on the spot
    for (int i = 0; i < m; i++) { double s = 0; for (int w = -2; w <= 2; w++) s += d[(i + w + m) % m]; k[i] = s / (5 * STEP); }   // curvature, over 25 m
    // corners: runs of the same-handed curvature tighter than cornerR
    double kt = 1.0 / C.cornerR; int s0 = 0; while (s0 < m && fabs(k[s0]) > kt) s0++; if (s0 >= m) { ev.why = "all corner"; return ev; }
    std::vector<float> straights; float run = 0;
    for (int c = 0; c < m;) {
        int i = (s0 + c) % m; if (fabs(k[i]) <= kt) { run += (float)STEP; c++; continue; }
        int sg = k[i] > 0 ? 1 : -1, v0 = c; double ang = 0; while (c < m && fabs(k[(s0 + c) % m]) > kt && (k[(s0 + c) % m] > 0 ? 1 : -1) == sg) { ang += d[(s0 + c) % m]; c++; }
        float L = (float)((c - v0) * STEP);
        if (fabs(ang) * 180 / PI >= C.cornerDeg) { TrackCorner tc; tc.v0 = (s0 + v0) % m; tc.v1 = (s0 + c) % m; tc.ang = (float)ang; tc.radius = (float)(L / fabs(ang)); ev.cs.push_back(tc); straights.push_back(run); run = 0; }
        else run += L;
    }
    if (!straights.empty()) straights[0] += run; else straights.push_back(run);
    ev.corners = (int)ev.cs.size();
    // validation: crossings and overlapping sections (sampled every 10 m)
    for (int i = 0; i < m; i += 2) for (int j = i + 6; j < m; j += 2) {
        if (i == 0 && j >= m - 6) continue; DP p0 = p[i], p1 = p[(i + 2) % m], q0 = p[j], q1 = p[(j + 2) % m];
        if (segX(p0, p1, q0, q1)) { ev.why = "crosses itself"; return ev; }
        int gap = tmin(j - i, m - (j - i)); if (gap * STEP > 70 && (p0.x - q0.x) * (p0.x - q0.x) + (p0.z - q0.z) * (p0.z - q0.z) < C.width * C.width) { ev.why = "sections overlap"; return ev; }
    }
    if (ev.corners < 6) { ev.why = "too few corners"; return ev; }
    // scores
    int angB[4] = { 0 }, radB[3] = { 0 }, strB[3] = { 0 }; int repeats = 0;
    for (size_t i = 0; i < ev.cs.size(); i++) { const TrackCorner& c = ev.cs[i]; float da = fabsf(c.ang) * 180 / PI; if (c.ang > 0) ev.rights++; else ev.lefts++;
        angB[da < 60 ? 0 : da < 100 ? 1 : da < 140 ? 2 : 3]++; radB[c.radius < 20 ? 0 : c.radius < 45 ? 1 : 2]++; if (da > 150 && c.radius < 18) ev.hairpins++;
        if (i >= 2) { const TrackCorner& a1 = ev.cs[i - 1]; const TrackCorner& a2 = ev.cs[i - 2]; if ((a1.ang > 0) == (c.ang > 0) && (a2.ang > 0) == (c.ang > 0) && fabsf(fabsf(a1.ang) - fabsf(c.ang)) < 0.26f && fabsf(fabsf(a2.ang) - fabsf(c.ang)) < 0.26f) repeats++; } }
    for (float s : straights) { ev.longest = tmax(ev.longest, s); if (s >= 20) strB[s < 50 ? 0 : s < 120 ? 1 : 2]++; if (s > C.maxStraight) ev.over++; }
    float cn = (float)ev.corners, cnt = cn >= C.cornersMin && cn <= C.cornersMax ? 1.0f : clampf(1 - (cn < C.cornersMin ? C.cornersMin - cn : cn - C.cornersMax) / 10.0f, 0, 1);
    ev.sCorner = 0.55f * cnt + 0.45f * entropy01(angB, 4);
    double A = 0; double x0 = 1e18, x1 = -1e18, z0 = 1e18, z1 = -1e18; for (int i = 0; i < m; i++) { const DP& u = p[i]; const DP& v = p[(i + 1) % m]; A += u.x * v.z - v.x * u.z; x0 = tmin(x0, u.x); x1 = tmax(x1, u.x); z0 = tmin(z0, u.z); z1 = tmax(z1, u.z); }
    float q = (float)(4 * PI * fabs(A * 0.5) / ((double)ev.len * ev.len)), aspect = (float)(tmin(x1 - x0, z1 - z0) / tmax(tmax(x1 - x0, z1 - z0), 1.0));
    float spread = (float)(2 * ((x1 - x0) + (z1 - z0)) / ev.len);   // 1 for a plain rectangle, small for a tangled knot
    ev.sShape = 0.3f * (q < 0.12f ? q / 0.12f : q > 0.7f ? clampf(1 - (q - 0.7f) * 2, 0, 1) : 1.0f) + 0.2f * clampf(aspect / 0.45f, 0, 1) + 0.5f * clampf((spread - 0.3f) / 0.4f, 0, 1);
    ev.sStraight = clampf(0.4f + 0.6f * entropy01(strB, 3) - 0.25f * ev.over, 0, 1);
    ev.sLR = (ev.lefts + ev.rights) ? 1 - fabsf((float)(ev.lefts - ev.rights)) / (ev.lefts + ev.rights) : 0;
    ev.sRadius = entropy01(radB, 3);
    ev.sFlow = clampf(1 - 0.15f * ev.hairpins - 0.1f * repeats, 0, 1);
    ev.score = C.wCorner * ev.sCorner + C.wShape * ev.sShape + C.wStraight * ev.sStraight + C.wLR * ev.sLR + C.wRadius * ev.sRadius + C.wFlow * ev.sFlow;
    if (ev.longest > C.maxStraight * 1.6f) { ev.why = "straight too long"; ev.score = -1; return ev; }
    ev.valid = true; return ev;
}
// one random closed walk over the town streets from s, about `target` metres long
static bool walkLoop(NodeId s, u32 seed, double target, std::vector<GEdge>& out) {
    out.clear(); std::unordered_set<u64> used; used.insert(nkey(s)); NodeId cur = s; double L = 0, hx = 0, hz = 0; DP sp = nodePos(s); u32 r = seed | 1; int straightRun = 0;
    std::vector<GEdge> ed; std::vector<DP> pts; std::vector<double> w; std::vector<GEdge> opt; std::vector<double> ohx, ohz; std::vector<char> ostr;
    for (int step = 0; step < 160; step++) {
        edgesOf(cur, ed); w.clear(); opt.clear(); ohx.clear(); ohz.clear(); ostr.clear(); DP cp = nodePos(cur); double dNow = sqrt((cp.x - sp.x) * (cp.x - sp.x) + (cp.z - sp.z) * (cp.z - sp.z));
        double pull = clampf((float)((L - target * 0.45) / (target * 0.4)), 0, 1);
        for (const GEdge& e : ed) {
            if (e.hwy) continue; bool home = e.to == s; if (home && (L + e.len < target * 0.7 || out.size() < 8)) continue; if (!home && used.count(nkey(e.to))) continue;
            edgePts(e, pts); if (pts.size() < 4) continue; size_t k = tmin((size_t)3, pts.size() - 1); double dx = pts[k].x - pts[0].x, dz = pts[k].z - pts[0].z, l = sqrt(dx * dx + dz * dz); if (l < 1e-6) continue; dx /= l; dz /= l;
            double turn = out.empty() ? 0 : acos(clampf((float)(dx * hx + dz * hz), -1, 1)); if (turn > 2.05) continue;
            bool str = turn < 0.45; double wt = out.empty() ? 1 : str ? (straightRun >= 1 ? 0.3 : 0.9) : 1.4;
            DP q = nodePos(e.to); double dNext = sqrt((q.x - sp.x) * (q.x - sp.x) + (q.z - sp.z) * (q.z - sp.z)); wt *= exp(-(dNext - dNow) / 55.0 * pull * 2.2); if (home) wt *= 60;
            size_t n = pts.size(); double ex = pts[n - 1].x - pts[n - 4].x, ez = pts[n - 1].z - pts[n - 4].z, el = sqrt(ex * ex + ez * ez); if (el < 1e-6) continue;
            opt.push_back(e); w.push_back(wt); ohx.push_back(ex / el); ohz.push_back(ez / el); ostr.push_back(str);
        }
        if (opt.empty()) return false; double tot = 0; for (double x : w) tot += x; double pick = rnd01(r) * tot; size_t c = 0; for (; c + 1 < w.size(); c++) { pick -= w[c]; if (pick <= 0) break; }
        const GEdge& e = opt[c]; out.push_back(e); L += e.len; hx = ohx[c]; hz = ohz[c]; straightRun = ostr[c] ? straightRun + 1 : 0;
        if (e.to == s) return L >= target * 0.7 && L <= target * 1.6;
        cur = e.to; used.insert(nkey(cur)); if (L > target * 1.7) return false;
    }
    return false;
}
static bool cityCircuit(NodeId s, u32 h, int tier, std::vector<GEdge>& best, bool keepDebug) {
    if (!s.t) return false; const TrackGenCfg& C = g_tgc; double target = clampf(C.lenMin + (C.lenMax - C.lenMin) * (0.25f + 0.07f * tier) + (h % 5) * 90.0f, C.lenMin, C.lenMax);
    best.clear(); float bs = -1; std::vector<GEdge> es; std::vector<DP> raw, pts; int tried = 0, valid = 0;
    if (keepDebug) { g_tdbg.cand.clear(); g_tdbg.candOk.clear(); g_tdbg.has = false; g_tdbg.start = nodePos(s); g_tdbg.why.clear(); }
    for (int c = 0; c < C.candidates; c++) {
        bool ok = false; for (int t = 0; t < C.tries && !ok; t++) ok = walkLoop(s, hash2(c, t, h ^ g_trackSalt), target, es); if (!ok) continue; tried++;
        routePts(es, raw, true); TrackEval ev = evalTrack(raw); if (ev.valid) valid++;
        if (keepDebug) { std::vector<DP> lo; resampleDP(raw, 12, lo); g_tdbg.cand.push_back(lo); g_tdbg.candOk.push_back(ev.valid); if (!ev.valid) g_tdbg.why[ev.why]++; }
        if (ev.valid && ev.score > bs) { bs = ev.score; best = es; if (keepDebug) g_tdbg.best = ev; }
    }
    if (keepDebug) { g_tdbg.tried = tried; g_tdbg.valid = valid; g_tdbg.has = !best.empty(); }
    return !best.empty();
}
static bool buildRace(const Poi& p, RaceDef& rd) {
    GraphCache gc; rd.ok = false; rd.key = poiKey(p.ci, p.cj); rd.poi = p; rd.kind = p.raceKind; u32 h = hash2(p.ci, p.cj, g_seed + 501);
    rd.tier = tierAt(p.x, p.z, h); NodeId s; if (!poiNode(p.ci, p.cj, 0, s)) return false; std::unordered_map<u64, Visit> vis; std::vector<GEdge> es;
    std::string town = bioAt(p.x, p.z).urban > SUB_T ? townName(p.x, p.z) : regionName(p.x, p.z);
    if (rd.kind == RK_CIRCUIT) {
        double L = 1300 + rd.tier * 140 + (h % 5) * 100;
        if (cityCircuit(s, h, rd.tier, es, true)) { rd.loop = true; edgesToPath(es, rd.path, 0, true); rd.len = rd.path.length(); rd.laps = (int)clampf((float)(int)(5000 / rd.len + 0.5), 2, 4);
            static const char* SUF[4] = { "STREETS", "GRAND PRIX", "PARK LOOP", "RING" }; snprintf(rd.name, sizeof rd.name, "%s %s", town.c_str(), SUF[(h >> 3) % 4]); }
        else { es.clear(); search(s, L * 0.75, vis, 0, 0, 30000);
        u64 best = 0; double bs = -1; DP sp = nodePos(s);
        for (auto& kv : vis) { if (!throughNode(kv.second.n) || kv.second.d < L * 0.35 || kv.second.d > L * 0.62) continue; DP q = nodePos(kv.second.n); double e = sqrt((q.x - sp.x) * (q.x - sp.x) + (q.z - sp.z) * (q.z - sp.z)) + (hash2((int)kv.first, 3, h) % 100); if (e > bs) { bs = e; best = kv.first; } }
        if (best) {
            std::vector<GEdge> a, b; edgesTo(vis, best, a); std::unordered_set<u64> ban; for (auto& e : a) ban.insert(ekey(e));
            NodeId mid = vis[best].n; std::unordered_map<u64, Visit> v2;
            // first try to come back well away from the way out (a proper loop, not a thin out-and-back)
            std::unordered_set<u64> wide = ban; { double acc = 0, tot = vis[best].d; std::vector<GEdge> ed2; std::vector<DP> pts; std::unordered_set<u64> done;
                for (auto& e : a) { edgePts(e, pts);
                    for (size_t i = 1; i < pts.size(); i++) { acc += sqrt((pts[i].x - pts[i - 1].x) * (pts[i].x - pts[i - 1].x) + (pts[i].z - pts[i - 1].z) * (pts[i].z - pts[i - 1].z)); if (acc < 260 || acc > tot - 140) continue;
                        std::vector<NodeId> by; if (i % 4 == 0) nodesIn(pts[i].x - 90, pts[i].z - 90, pts[i].x + 90, pts[i].z + 90, by);
                        for (const NodeId& m : by) { if (!done.insert(nkey(m)).second) continue; edgesOf(m, ed2); for (auto& x : ed2) wide.insert(ekey(x)); } }
                    if (!e.to.t && acc >= 260 && acc <= tot - 140) { edgesOf(e.to, ed2); for (auto& x : ed2) wide.insert(ekey(x)); } } }
            search(mid, L * 1.2, v2, &wide, &s, 30000);
            if (!v2.count(nkey(s))) search(mid, L * 1.2, v2, &ban, &s, 30000);
            if (v2.count(nkey(s))) { edgesTo(v2, nkey(s), b); es = a; es.insert(es.end(), b.begin(), b.end()); rd.loop = true; }
        }
        if (es.empty()) rd.kind = RK_CHECKPOINT;
        else { edgesToPath(es, rd.path, 0, true); rd.len = rd.path.length(); rd.laps = rd.len < 2000 ? 3 : 2; snprintf(rd.name, sizeof rd.name, "%s LOOP", town.c_str()); } }
    }
    rd.cpts.clear(); rd.cpS.clear();
    if (rd.kind == RK_CHECKPOINT) {
        // a chain of checkpoints flung out across the map; the rivals take the shortest roads between them, you go
        // whichever way you think is quicker (alleys, parks, the wrong side of the road)
        rd.loop = false; rd.laps = 1; int N = 4 + rd.tier / 3; NodeId cur = s; std::vector<DP> picked; picked.push_back(nodePos(s));
        std::unordered_set<u64> used;   // no street twice, so no leg starts with a U-turn back down the last one
        for (int k = 0; k < N; k++) {
            used.clear(); for (const GEdge& e : es) used.insert(ekey(e));
            double reach = 1100, minLeg = 420; search(cur, reach, vis, &used, 0, 20000); u64 best = 0; double bs = -1;
            // out in the country the junctions are further apart, so look further
            auto any = [&]() { for (auto& kv : vis) if (throughNode(kv.second.n) && kv.second.d >= minLeg && kv.second.d <= reach * 0.8) return true; return false; };
            while (!any() && reach < 4500) { reach *= 1.7; search(cur, reach, vis, &used, 0, 20000); }
            for (auto& kv : vis) { if (!throughNode(kv.second.n) || kv.second.d < minLeg || kv.second.d > reach * 0.8) continue; DP q = nodePos(kv.second.n); double md = 1e30; for (const DP& o : picked) md = tmin(md, sqrt((q.x - o.x) * (q.x - o.x) + (q.z - o.z) * (q.z - o.z)));
                double e = md + (hash2((int)kv.first, 11 + k, h) % 250); if (e > bs) { bs = e; best = kv.first; } }
            if (!best) break; std::vector<GEdge> leg; edgesTo(vis, best, leg); es.insert(es.end(), leg.begin(), leg.end()); cur = vis[best].n; picked.push_back(nodePos(cur)); rd.cpts.push_back(nodePos(cur));
        }
        if (rd.cpts.size() < 3) return false;
        edgesToPath(es, rd.path, 0); rd.len = rd.path.length();
        int at = 0; for (const DP& c : rd.cpts) { int bi = at; double bd = 1e30; for (int i = at; i < (int)rd.path.p.size(); i++) { double d = rd.path.d2(i, c.x, c.z); if (d < bd) { bd = d; bi = i; } } at = bi; rd.cpS.push_back(rd.path.s[bi]); }
        static const char* SUF[4] = { "CHECKPOINT RUN", "CROSSTOWN", "SCRAMBLE", "NIGHT RUN" }; snprintf(rd.name, sizeof rd.name, "%s %s", town.c_str(), SUF[(h >> 5) % 4]);
    }
    else if (rd.kind != RK_CIRCUIT) {
        rd.loop = false; rd.laps = 1; double D = 1800 + rd.tier * 260 + (h % 7) * 120; search(s, D * 1.35, vis, 0, 0, 40000);
        u64 best = 0; double bs = -1, farD = -1; u64 farK = 0; DP sp = nodePos(s);
        for (auto& kv : vis) { if (!throughNode(kv.second.n)) continue; DP q = nodePos(kv.second.n); double e = sqrt((q.x - sp.x) * (q.x - sp.x) + (q.z - sp.z) * (q.z - sp.z)); if (kv.second.d > farD) { farD = kv.second.d; farK = kv.first; } if (kv.second.d < D * 0.85 || kv.second.d > D * 1.3) continue; e += (hash2((int)kv.first, 5, h) % 300); if (e > bs) { bs = e; best = kv.first; } }
        if (!best) best = farK; if (!best || farD < 600) return false;
        edgesTo(vis, best, es); edgesToPath(es, rd.path, 0); rd.len = rd.path.length();
        DP e = rd.path.p.back(); std::string to = bioAt(e.x, e.z).urban > SUB_T ? townName(e.x, e.z) : regionName(e.x, e.z);
        if (to == town) snprintf(rd.name, sizeof rd.name, "%s BLITZ", town.c_str()); else snprintf(rd.name, sizeof rd.name, "%s TO %s BLITZ", town.c_str(), to.c_str());
        int n = tmax(3, (int)(rd.len / 420 + 0.5)); for (int k = 0; k < n; k++) { float sk = (float)rd.len * (k + 1) / n - (k == n - 1 ? 10.0f : 0.0f); rd.cpts.push_back(rd.path.at(sk)); rd.cpS.push_back(sk); }
    }
    if (rd.path.p.size() < 20) return false;
    float total = (float)rd.len * rd.laps;
    rd.reward = (int)((700 + rd.tier * 650) * (rd.kind == RK_CIRCUIT ? 1.25f : rd.kind == RK_BLITZ ? 0.85f : 1.0f) * clampf(total / 3000.0f, 0.7f, 1.8f)) / 50 * 50;
    float vavg = 21 + rd.tier * 2.6f; rd.par = total / vavg;
    rd.nopp = rd.kind == RK_BLITZ ? 0 : 5; int target = 115 + rd.tier * 80; rd.oppPI = target;
    for (int i = 0; i < rd.nopp; i++) {
        u32 r = hash2(p.ci * 7 + i, p.cj, g_seed + 600 + i); int bestC = 0; for (int c = 0; c < NRACE; c++) { Tune z; memset(&z, 0, sizeof z); if (perfIndex(c, z) <= target + 40) bestC = c; }
        int c = bestC; if (r % 3 == 0 && c > 0) c--; Tune t; memset(&t, 0, sizeof t);
        for (int k = 0; k < 12 && perfIndex(c, t) < target - 30 + (int)(r % 60); k++) { int u = (r >> (k * 2)) % 4; if (t.up[u] < 3) t.up[u]++; else if (t.up[(u + 1) % 4] < 3) t.up[(u + 1) % 4]++; }
        rd.oppCar[i] = c; rd.oppTune[i] = t; rd.oppPaint[i] = PAINTS[(r >> 8) % NPAINTS]; snprintf(rd.oppName[i], 24, "%s", personName(r).c_str());
    }
    rd.ok = true; return true;
}

// ------------------------------------------------------------------ points of interest around the player
static std::vector<Poi> g_pois; static float g_poiT = 99;
static void refreshPois(double px, double pz) {
    g_pois.clear(); int ci = (int)floor(px / CELL), cj = (int)floor(pz / CELL); GraphCache gc;
    for (int dj = -4; dj <= 4; dj++) for (int di = -4; di <= 4; di++) { Poi p; if (poiAt(ci + di, cj + dj, p)) g_pois.push_back(p); }
}
static std::vector<Poi> g_known;   // every discovered point, for the map
static void rebuildKnown() { GraphCache gc; g_known.clear(); for (u64 k : SV.found) { Poi p; if (poiAt(ckx(k), ckz(k), p)) g_known.push_back(p); } }
// what kind of place a garage marker is. The one in the middle of the first town does everything; the rest have a trade
enum GarKind { GK_GARAGE, GK_DEALER, GK_REPAIR, GK_JUNK };
static int garKind(const Poi& p) { if (!p.ci && !p.cj) return GK_GARAGE; int h = (int)(hash2(p.ci, p.cj, g_seed + 9001) % 10); return h < 3 ? GK_GARAGE : h < 6 ? GK_DEALER : h < 8 ? GK_REPAIR : GK_JUNK; }
static const char* GAR_NAME[4] = { "GARAGE", "DEALERSHIP", "REPAIR SHOP", "JUNKYARD" };
static const char* GAR_SUB[4] = { "upgrades and repairs", "buy and sell cars", "cheap repairs, setup", "wrecks, used parts" };
static const char* poiName(const Poi& p) { if (p.type == POI_GARAGE) return GAR_NAME[garKind(p)]; static const char* N[5] = { "", "RACE", "GARAGE", "SPEED TRAP", "VISTA" }; return N[p.type]; }
static Col poiCol(int t) { return t == POI_RACE ? ORANGE : t == POI_GARAGE ? CYAN : t == POI_TRAP ? RED : LIME; }

// ------------------------------------------------------------------ effects
struct Part { vec3 p, v; float life, max, size; int kind; vec3 col; };   // kind 0 smoke, 1 dust, 2 spark, 3 splash, 4 nitro flame
static std::vector<Part> g_parts;
static void spawnPart(int kind, vec3 p, vec3 v, float life, float size, vec3 col) { if (g_parts.size() > 1500) return; Part q = { p, v, 0, life, size, kind, col }; g_parts.push_back(q); }
static void sparks(vec3 p, vec3 n, int k) { for (int i = 0; i < k; i++) spawnPart(2, p, n * rnd(2, 6) + V(rnd(-5, 5), rnd(1, 6), rnd(-5, 5)), rnd(0.2f, 0.6f), 0.06f, V(1, 0.7f, 0.3f)); }

// ------------------------------------------------------------------ messages and the skill chain
struct Toast { char text[96]; char sub[96]; Col col; float t, dur; int big; };
static std::vector<Toast> g_toasts;
static void toast(const char* t, const char* sub, Col c, int big = 0, float dur = 2.6f) { Toast x; snprintf(x.text, sizeof x.text, "%s", t); snprintf(x.sub, sizeof x.sub, "%s", sub ? sub : ""); x.col = c; x.t = 0; x.dur = dur; x.big = big; if (g_toasts.size() > 4) g_toasts.erase(g_toasts.begin()); g_toasts.push_back(x); }
static void earn(long long v, const char* why) { SV.money += v; char b[64]; snprintf(b, sizeof b, "+%s", money(v).c_str()); toast(b, why, GOLD, 0, 2.2f); A.ui(S_CASH, 0.45f); }
struct Chain { float pts, mult, idle; char last[32]; float flash; int kinds; u32 seen; };
static Chain g_chain;
enum { CH_DRIFT = 1, CH_AIR = 2, CH_NEAR = 4, CH_SPEED = 8, CH_TRAP = 16, CH_SMASH = 32 };
// every new kind of trick in a chain raises the multiplier; repeated near misses and jumps nudge it too
static void chainAdd(const char* what, float pts, u32 bit) {
    if (g_chain.pts <= 0) { g_chain.mult = 1; g_chain.kinds = 0; g_chain.seen = 0; }
    if (!(g_chain.seen & bit)) { g_chain.seen |= bit; g_chain.kinds++; g_chain.mult = tmin(g_chain.mult + (g_chain.kinds > 1 ? 0.5f : 0.0f), 6.0f); }
    else if (bit == CH_NEAR || bit == CH_AIR) g_chain.mult = tmin(g_chain.mult + 0.25f, 6.0f);
    if (strcmp(g_chain.last, what)) g_chain.flash = 1;
    snprintf(g_chain.last, sizeof g_chain.last, "%s", what); g_chain.pts += pts; g_chain.idle = 0;
}
static void chainBank(bool crashed) {
    if (g_chain.pts < 1) { g_chain.pts = 0; return; }
    if (crashed) { toast("CHAIN LOST", "you crashed", RED, 0, 1.6f); g_chain.pts = 0; return; }
    long long cash = (long long)(g_chain.pts * g_chain.mult / 3); if (cash >= 10) earn(cash, "skill chain"); g_chain.pts = 0;
}

// ------------------------------------------------------------------ camera and time
struct Cam { vec3 pos, look; float fov; int mode; float shake; vec3 vel; };
static Cam g_cam = { {0, 5, 10}, {0, 0, 0}, 1.1f, 0, 0, {0, 0, 0} };
static const char* CAM_NAME[4] = { "CHASE", "FAR CHASE", "HOOD", "BUMPER" };
struct Sky { vec3 sun, sunCol, top, fog, ground; float amb, night, exposure; };
// jazz noir: it's always night. An inky navy sky over a crimson glow on the horizon (the city's lights in the haze),
// a cool blue-teal moon throwing long soft shadows, warm amber windows and street lamps, and teal light on the stone.
static Sky noirSky() {
    Sky s; s.night = 1;
    s.top = V(0.004f, 0.01f, 0.035f); s.fog = V(0.2f, 0.03f, 0.018f);
    s.sun = norm(V(-0.55f, 0.42f, 0.6f)); s.sunCol = V(0.32f, 0.52f, 0.7f) * 0.55f;
    s.amb = 0.3f; s.ground = V(0.05f, 0.02f, 0.035f); s.exposure = 1.9f;
    return s;
}
static Sky skyAt(float tod) {
    if (noirOn()) return noirSky();
    Sky s; float a = (tod - 6) / 12 * PI; float el = sinf(a) * 0.95f, az = -cosf(a);
    vec3 sd = norm(V(az * 0.8f, el, 0.45f)); float dayK = smooth(-0.12f, 0.25f, el), setK = smooth(0.35f, 0.04f, fabsf(el)) * smooth(-0.15f, 0.02f, el);
    s.night = 1 - smooth(-0.18f, 0.02f, el);
    vec3 topD = V(0.16f, 0.36f, 0.75f), fogD = V(0.62f, 0.72f, 0.86f), topN = V(0.008f, 0.012f, 0.035f), fogN = V(0.025f, 0.035f, 0.065f);
    s.top = mix(topN, topD, dayK); s.fog = mix(fogN, fogD, dayK); s.fog = mix(s.fog, V(0.98f, 0.58f, 0.36f), setK * 0.85f); s.top = mix(s.top, V(0.22f, 0.24f, 0.48f), setK * 0.6f);
    if (el > -0.08f) { s.sun = sd; s.sunCol = mix(V(1.0f, 0.5f, 0.22f) * 2.2f, V(1.0f, 0.95f, 0.86f) * 3.3f, smooth(0.04f, 0.4f, el)) * smooth(-0.08f, 0.03f, el); }
    else { s.sun = norm(V(-az * 0.6f, -el * 0.8f + 0.25f, -0.4f)); s.sunCol = V(0.3f, 0.36f, 0.55f) * 0.45f * smooth(-0.08f, -0.2f, el); }
    s.amb = lerpf(0.22f, 0.62f, dayK); s.ground = mix(V(0.03f, 0.03f, 0.04f), V(0.36f, 0.33f, 0.27f), dayK); s.exposure = lerpf(1.7f, 1.0f, dayK);
    return s;
}
static float todNow() { if (noirOn()) { float t = 21 + g_tod / 4; return t >= 24 ? t - 24 : t; }   // the clock only runs 9 pm to 3 am
    return cfg.timeMode == 1 ? 12.5f : cfg.timeMode == 2 ? 18.25f : cfg.timeMode == 3 ? 23.0f : g_tod; }

// ------------------------------------------------------------------ drawing helpers (camera-relative, into F.dyn / F.glow)
static vec3 g_camL;   // the camera, local coordinates
static void pushV(std::vector<Vtx>& v, vec3 p, vec3 n, float r, float g, float b, u8 m) { Vtx x; x.x = p.x; x.y = p.y; x.z = p.z; x.nx = (i8)clampf(n.x * 127, -127, 127); x.ny = (i8)clampf(n.y * 127, -127, 127); x.nz = (i8)clampf(n.z * 127, -127, 127); x.pad = 0; x.r = (u8)clampf(r * 255, 0, 255); x.g = (u8)clampf(g * 255, 0, 255); x.b = (u8)clampf(b * 255, 0, 255); x.m = m; v.push_back(x); }
// a soft glowing disc facing the camera: bright middle, dark rim (additive)
static void glowDisc(vec3 pLocal, float r, vec3 col, int strength) {
    vec3 c = pLocal - g_camL; vec3 rr = F.r * r, uu = F.u * r; u8 m = (u8)clampf((float)strength, 1, 127); const int S = 10;
    for (int i = 0; i < S; i++) { float a0 = i * 2 * PI / S, a1 = (i + 1) * 2 * PI / S; vec3 p0 = c + rr * cosf(a0) + uu * sinf(a0), p1 = c + rr * cosf(a1) + uu * sinf(a1);
        pushV(F.glow, c, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, p0, V(0, 1, 0), 0, 0, 0, m); pushV(F.glow, p1, V(0, 1, 0), 0, 0, 0, m); }
}
// a vertical beam of light (POI markers)
static void glowBeam(vec3 baseLocal, float r, float h, vec3 col, int strength) {
    vec3 c = baseLocal - g_camL; vec3 side = norm(cross(V(0, 1, 0), c)); if (len(c) < 0.1f) side = V(1, 0, 0); u8 m = (u8)clampf((float)strength, 1, 127);
    vec3 a = c - side * r, b = c + side * r, top = V(0, h, 0);
    pushV(F.glow, a, V(0, 1, 0), 0, 0, 0, m); pushV(F.glow, c, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, c + top, V(0, 1, 0), 0, 0, 0, m);
    pushV(F.glow, a, V(0, 1, 0), 0, 0, 0, m); pushV(F.glow, c + top, V(0, 1, 0), 0, 0, 0, m); pushV(F.glow, a + top, V(0, 1, 0), 0, 0, 0, m);
    pushV(F.glow, c, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, b, V(0, 1, 0), 0, 0, 0, m); pushV(F.glow, b + top, V(0, 1, 0), 0, 0, 0, m);
    pushV(F.glow, c, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, b + top, V(0, 1, 0), 0, 0, 0, m); pushV(F.glow, c + top, V(0, 1, 0), 0, 0, 0, m);
}
// a ring lying on the ground
static void glowRing(vec3 cLocal, float r0, float r1, vec3 col, int strength, float spin) {
    vec3 c = cLocal - g_camL; u8 m = (u8)clampf((float)strength, 1, 127); const int S = 28;
    for (int i = 0; i < S; i++) { if ((i + (int)(spin * 4)) % 4 == 3) continue; float a0 = spin + i * 2 * PI / S, a1 = spin + (i + 1) * 2 * PI / S;
        vec3 i0 = c + V(cosf(a0) * r0, 0, sinf(a0) * r0), i1 = c + V(cosf(a1) * r0, 0, sinf(a1) * r0), o0 = c + V(cosf(a0) * r1, 0, sinf(a0) * r1), o1 = c + V(cosf(a1) * r1, 0, sinf(a1) * r1);
        pushV(F.glow, i0, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, o0, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, o1, V(0, 1, 0), col.x, col.y, col.z, m);
        pushV(F.glow, i0, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, o1, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, i1, V(0, 1, 0), col.x, col.y, col.z, m); }
}
// a checkpoint gate: two posts and a bar, glowing, across the road
static void glowGate(vec3 cLocal, vec3 dir, float hw, vec3 col, int strength) {
    vec3 side = norm(V(-dir.z, 0, dir.x)); vec3 c = cLocal - g_camL; u8 m = (u8)clampf((float)strength, 1, 127); float h = 6.5f;
    auto quad = [&](vec3 a, vec3 b, vec3 cc, vec3 d, float ka, float kb) { pushV(F.glow, a, V(0, 1, 0), col.x * ka, col.y * ka, col.z * ka, m); pushV(F.glow, b, V(0, 1, 0), col.x * kb, col.y * kb, col.z * kb, m); pushV(F.glow, cc, V(0, 1, 0), col.x * kb, col.y * kb, col.z * kb, m);
        pushV(F.glow, a, V(0, 1, 0), col.x * ka, col.y * ka, col.z * ka, m); pushV(F.glow, cc, V(0, 1, 0), col.x * kb, col.y * kb, col.z * kb, m); pushV(F.glow, d, V(0, 1, 0), col.x * ka, col.y * ka, col.z * ka, m); };
    for (int s = -1; s <= 1; s += 2) { vec3 b = c + side * (hw * s); vec3 fw = dir * 0.4f; quad(b - fw, b + fw, b + fw + V(0, h, 0), b - fw + V(0, h, 0), 1, 1); quad(b - side * 0.4f, b + side * 0.4f, b + side * 0.4f + V(0, h, 0), b - side * 0.4f + V(0, h, 0), 1, 1); }
    quad(c - side * hw + V(0, h - 0.8f, 0), c + side * hw + V(0, h - 0.8f, 0), c + side * hw + V(0, h, 0), c - side * hw + V(0, h, 0), 1, 1);
    quad(c - side * hw + V(0, 0.1f, 0), c + side * hw + V(0, 0.1f, 0), c + side * hw + V(0, 2.5f, 0), c - side * hw + V(0, 2.5f, 0), 0.35f, 0);
}

// wheels (and other bits) thrown off a wrecked car
struct Debris { vec3 p, v, w; quat q; int model; bool left; float life; vec3 paint; };
static std::vector<Debris> g_debris;
static bool g_noRider;   // the garage: the bike stands there on its own
static void drawCar(const Car& c, int model, bool night, bool player, float burnt = 0, bool noWheels = false) {
    if (model < 0 || model >= (int)g_models.size()) return;   /* no model yet (e.g. before the first car is placed) */
    float cg = c.st.cgH; vec3 base = c.p - g_camL; const CarModel& full = g_models[model]; float away = len(base) * g_cam.fov / 1.08f; const CarModel& m = full.lo.empty() || player || (away < 13 && F.dyn.size() < 400000) ? full : full.lo[away < 48 ? 0 : 1];   /* in a crowd the later ones go without the finest detail */
    const C3 tintP = colv(c.paint), tintG = col3(c.paint.x * 0.13f, c.paint.y * 0.13f, c.paint.z * 0.13f); auto tint = [&](Vtx& v) { if (v.pad && full.tint) { const C3& k = v.pad == 1 ? tintP : tintG; v.r = k.r; v.g = k.g; v.b = k.b; } };
    bool brake = (c.braking || (c.gear < 0)) && burnt <= 0; float keep = 1 - burnt * 0.88f;
    if (m.bike) base = base - c.up() * cg;   /* a bike leans about its tyres, not its middle */
    auto put = [&](const std::vector<Vtx>& vs, vec3 o, quat q, float y0, size_t tA, size_t tB) {   /* the undented bits: a rider, a trailer */
        for (size_t i = 0; i < vs.size(); i++) { Vtx v = vs[i]; vec3 p = o + qrot(q, V(v.x, v.y - y0, v.z)), n = qrot(q, V(v.nx / 127.0f, v.ny / 127.0f, v.nz / 127.0f)); v.x = p.x; v.y = p.y; v.z = p.z; v.nx = (i8)(n.x * 127); v.ny = (i8)(n.y * 127); v.nz = (i8)(n.z * 127);
            if (i >= tA && i < tB && (brake || night) && burnt <= 0) { v.r = brake ? 120 : 75; v.g = brake ? 12 : 5; v.b = brake ? 7 : 3; }
            if (burnt > 0) { v.r = (u8)(v.r * keep + 12 * burnt); v.g = (u8)(v.g * keep + 9 * burnt); v.b = (u8)(v.b * keep + 8 * burnt); if (v.m == 10 || v.m == 11 || v.m == 14) v.m = 13; } F.dyn.push_back(v); } };
    bool towing = !m.trailer.empty(); vec3 hitch = c.hitch() - g_camL; quat tq = towing ? c.trailerQ() : c.q; if (towing) put(m.trailer, hitch, tq, HITCH_Y, m.trTailA, m.trTailB);
    if (!m.rider.empty() && burnt <= 0 && !g_noRider) put(m.rider, base, c.vq, m.bike ? -c.heave * 0.5f : cg - c.heave, 0, 0);
    const vec3 bx = qrot(c.vq, V(1, 0, 0)), by = qrot(c.vq, V(0, 1, 0)), bz = qrot(c.vq, V(0, 0, 1)); size_t dynAt = F.dyn.size(); F.dyn.resize(dynAt + m.body.size()); Vtx* dst = F.dyn.data() + dynAt; const float lift = m.bike ? c.heave * 0.5f : c.heave - cg;
    for (size_t i = 0; i < m.body.size(); i++) {
        Vtx v = m.body[i]; vec3 mp = V(v.x, v.y, v.z); tint(v);
        vec3 bent = V(0, 0, 0); if (c.nd) { const vec3 o = mp; const float crease = sinf(o.x * 13 + o.y * 9) * sinf(o.z * 11 - o.y * 7 + o.x * 5);   /* metal folds, it doesn't just move over: ridges in the dent, and the light catches them */
            for (int k = 0; k < c.nd; k++) { vec3 e = mp - c.dentP[k]; float d2 = dot(e, e); if (d2 > 1.3f) continue; float f = 1 - d2 / 1.3f, g = c.dentK[k] * f * f; vec3 in = V(c.dentP[k].x, 0, c.dentP[k].z); float il = len(in); if (il > 0.01f) mp = mp - in * (g * (1 + 0.45f * crease) / il); mp.y -= g * (0.35f + 0.25f * crease); bent += V(crease, -0.5f * crease, cosf(o.x * 11 + o.z * 9)) * (g * 230); }
            if (v.pad == 1 && c.hp < 60 && burnt <= 0) { float r = clampf((60 - c.hp) / 45, 0, 1) * smooth(0.05f, 0.75f, 0.5f + 0.5f * sinf(o.x * 5.3f + 2 * sinf(o.z * 2.9f)) * sinf(o.z * 4.1f + o.y * 6.7f)) * 0.85f; v.r = (u8)lerpf(v.r, 58, r); v.g = (u8)lerpf(v.g, 30, r); v.b = (u8)lerpf(v.b, 16, r); } }   /* and the paint is gone in patches */
        vec3 p = base + bx * mp.x + by * (mp.y + lift) + bz * mp.z, n = bx * (v.nx + bent.x) + by * (v.ny + bent.y) + bz * (v.nz + bent.z);
        v.x = p.x; v.y = p.y; v.z = p.z; v.nx = (i8)clampf(n.x, -127, 127); v.ny = (i8)clampf(n.y, -127, 127); v.nz = (i8)clampf(n.z, -127, 127);
        if (i >= m.tailA && i < m.tailB && (brake || night) && burnt <= 0) { v.r = brake ? 120 : 75; v.g = brake ? 12 : 5; v.b = brake ? 7 : 3; }
        if (burnt > 0) { v.r = (u8)(v.r * keep + 12 * burnt); v.g = (u8)(v.g * keep + 9 * burnt); v.b = (u8)(v.b * keep + 8 * burnt); if (v.m == 10 || v.m == 11 || v.m == 14 || v.m == 27) v.m = 13; }
        dst[i] = v;
    }
    if (burnt > 0) {   // still burning
        vec3 u = c.up(); for (int k = 0; k < 3; k++) glowDisc(c.p + u * (0.4f + k * 0.5f) + V(rnd(-0.5f, 0.5f), rnd(0, 0.4f), rnd(-0.5f, 0.5f)), (1.4f - k * 0.3f) * (0.8f + rnd() * 0.4f) * burnt, V(1.0f, 0.45f + k * 0.1f, 0.1f), 40);
        return;
    }
    auto wheel = [&](vec3 o, quat q, vec3 ctr, bool left, int w, float st) {
        float ca = cosf(-c.wheelRot[w]), sa = sinf(-c.wheelRot[w]), cs = cosf(-st), ss = sinf(-st), f = left ? -1.0f : 1.0f; vec3 O = o + qrot(q, ctr);   /* rolled, then steered, then set on the car */
        vec3 X = qrot(q, V(cs, 0, -ss)) * f, Y = qrot(q, V(sa * ss, ca, sa * cs)), Z = qrot(q, V(ca * ss, -sa, ca * cs)); size_t at = F.dyn.size(); F.dyn.resize(at + m.wheel.size()); Vtx* d = F.dyn.data() + at;
        // the tyre gives where it stands: whatever would be under the flat of the contact patch is pushed up to it and out to the sides
        float sq = m.bike ? 0.0f : c.squash[w], low = -(m.wheelR - sq); vec3 U = qrot(q, V(0, 1, 0)), W = qrot(q, V(1, 0, 0)); O = O - U * sq;
        for (const Vtx& v0 : m.wheel) { vec3 r = X * v0.x + Y * v0.y + Z * v0.z; if (sq > 0) { float h = dot(r, U); if (h < low) { float d = low - h; r += U * d + W * ((v0.x * f < 0 ? -0.7f : 0.7f) * d); } } vec3 p = O + r, n = X * v0.nx + Y * v0.ny + Z * v0.nz; Vtx v = v0; tint(v); v.x = p.x; v.y = p.y; v.z = p.z; v.nx = (i8)clampf(n.x, -127, 127); v.ny = (i8)clampf(n.y, -127, 127); v.nz = (i8)clampf(n.z, -127, 127); *d++ = v; }
    };
    if (!noWheels && m.axles.empty()) for (int w = 0; w < 4; w++) { vec3 wl = c.wheelLocal(w); float cy = wl.y - (c.st.Ls - c.comp[w]); wheel(base, c.q, V(m.wheelX > 0 ? (wl.x < 0 ? -m.wheelX : m.wheelX) : wl.x, cy, wl.z), (w & 1) == 0, w, w < 2 ? c.steer : 0); }
    if (!noWheels) for (const Axle& a : m.axles) {   // the odd ones: two wheels in line, or a row of axles with pairs of tyres
        if (m.bike) { wheel(base, c.vq, V(0, m.wheelR, a.z), false, a.src, a.src < 2 ? c.steer * 0.6f : 0); continue; }
        for (int sd = 0; sd < 2; sd++) { int w = a.src + sd; float x = sd ? 1.0f : -1.0f, y = a.trailer ? m.wheelR - HITCH_Y : c.wheelLocal(w).y - (c.st.Ls - c.comp[w]);
            for (int k = 0; k < (a.dual ? 2 : 1); k++) wheel(a.trailer ? hitch : base, a.trailer ? tq : c.q, V(x * (m.wheelX - k * m.dualX), y, a.z), !sd, w, a.src < 2 ? c.steer : 0); } }
    // lights
    LampP L = lampsOf(c.id); float hl = m.len / 2; vec3 f = c.fwd(), r = c.right(), u = c.up(); if (m.bike) { u = qrot(c.vq, V(0, 1, 0)); r = qrot(c.vq, V(1, 0, 0)); }
    vec3 mid = m.bike ? c.p - c.up() * cg + u * cg : c.p, fl = mid + f * L.hz + u * (L.hy - cg), rl = mid - f * L.tz + u * (L.ty - cg), rr = r; if (towing) { rl = c.hitch() + qrot(tq, V(0, L.ty - HITCH_Y, L.tz)); rr = qrot(tq, V(1, 0, 0)); }
    int s0 = m.bike ? 1 : -1;   /* one lamp or two */
    if (night) {
        for (int s = s0; s <= 1; s += 2) { glowDisc(fl + r * (s * L.hx), 0.4f, V(1.0f, 0.88f, 0.68f), 14); glowDisc(rl + rr * (s * L.tx), brake ? 0.3f : 0.2f, V(0.8f, 0.06f, 0.03f), brake ? 9 : 4); }
        if (!player || g_cam.mode < 2) {   // the beams, as soft cones in the air
            for (int s = s0; s <= 1; s += 2) { vec3 o = fl + r * (s * L.hx) - g_camL; vec3 e = o + f * 22 - u * 1.2f; vec3 side = r * 3.5f; u8 m2 = 2;
                pushV(F.glow, o, V(0, 1, 0), 0.32f, 0.29f, 0.24f, m2); pushV(F.glow, e - side, V(0, 1, 0), 0, 0, 0, m2); pushV(F.glow, e + side, V(0, 1, 0), 0, 0, 0, m2);
                pushV(F.glow, o, V(0, 1, 0), 0.32f, 0.29f, 0.24f, m2); pushV(F.glow, e - u * 1.5f, V(0, 1, 0), 0, 0, 0, m2); pushV(F.glow, e + u * 1.5f, V(0, 1, 0), 0, 0, 0, m2); }
        }
    } else if (brake) for (int s = s0; s <= 1; s += 2) glowDisc(rl + rr * (s * L.tx), 0.22f, V(0.8f, 0.08f, 0.04f), 5);
    if (c.nitroOn || c.boostT > 0) for (int s = s0; s <= 1; s += 2) { vec3 ex = c.p - f * (hl + 0.1f) + r * (s * (m.bike ? 0.19f : 0.4f)) + u * (0.3f - cg); glowDisc(ex - f * 0.4f, 0.45f + rnd() * 0.2f, V(0.3f, 0.5f, 1.0f), 60); glowDisc(ex - f * 1.0f, 0.3f, V(0.6f, 0.4f, 1.0f), 30); }
}
// ------------------------------------------------------------------ skid marks: rubber (or ruts) laid down wherever a tyre slides
struct SkidQ { vec3 a, b, c, d, n; C3 col; };
static std::vector<SkidQ> g_skids; static size_t g_skidHead;
static void skidAdd(const SkidQ& q) { if (g_skids.size() < 3000) g_skids.push_back(q); else { g_skids[g_skidHead] = q; g_skidHead = (g_skidHead + 1) % g_skids.size(); } }
static void skidUpdate(Car& c) {
    for (int w = 0; w < 4; w++) {
        bool on = c.contact[w] && c.slip[w] > 0.36f && c.speed() > 3;
        if (!on) { c.skidOn[w] = false; continue; }
        vec3 wp = c.p + qrot(c.q, c.wheelLocal(w)); GroundHit g; groundAt(WLD, wX(wp.x), wZ(wp.z), g, c.p.y); vec3 cp = V(wp.x, g.h + 0.035f, wp.z);
        if (!c.skidOn[w] || len(cp - c.skidLast[w]) > 3) { c.skidOn[w] = true; c.skidLast[w] = cp; continue; }
        vec3 d = cp - c.skidLast[w]; float l = len(d); if (l < 0.4f) continue;
        vec3 s = norm(cross(d, g.n)) * (w < 2 ? 0.1f : 0.12f);
        C3 col = g.surf == SF_ROAD || g.surf == SF_CONCRETE ? col3(0.035f, 0.035f, 0.04f) : g.surf == SF_SNOW ? col3(0.5f, 0.53f, 0.57f) : g.surf == SF_SAND ? col3(0.55f, 0.43f, 0.28f) : col3(0.17f, 0.13f, 0.08f);
        SkidQ q = { c.skidLast[w] - s, c.skidLast[w] + s, cp + s, cp - s, g.n, col }; skidAdd(q); c.skidLast[w] = cp;
    }
}
static void drawSkids() {
    for (const SkidQ& q : g_skids) { vec3 a = q.a - g_camL; if (a.x * a.x + a.z * a.z > 160 * 160) continue; vec3 b = q.b - g_camL, c = q.c - g_camL, d = q.d - g_camL;
        pushV(F.dyn, a, q.n, q.col.r / 255.0f, q.col.g / 255.0f, q.col.b / 255.0f, 13); pushV(F.dyn, b, q.n, q.col.r / 255.0f, q.col.g / 255.0f, q.col.b / 255.0f, 13); pushV(F.dyn, c, q.n, q.col.r / 255.0f, q.col.g / 255.0f, q.col.b / 255.0f, 13);
        pushV(F.dyn, a, q.n, q.col.r / 255.0f, q.col.g / 255.0f, q.col.b / 255.0f, 13); pushV(F.dyn, c, q.n, q.col.r / 255.0f, q.col.g / 255.0f, q.col.b / 255.0f, 13); pushV(F.dyn, d, q.n, q.col.r / 255.0f, q.col.g / 255.0f, q.col.b / 255.0f, 13); }
}

// ------------------------------------------------------------------ knockable props: still in the chunk until a car hits them, then they fly
static const float PROP_R[PR_COUNT] = { 0.3f, 0.45f, 0.8f, 0.25f, 0.32f, 0.35f, 0.15f, 0.7f, 0.15f, 0.2f, 0.8f, 1.2f, 0.4f, 0.15f, 0.15f, 0.15f, 0.2f, 0.2f, 0.3f, 0.5f, 0.6f }, PROP_MASS[PR_COUNT] = { 0.012f, 0.05f, 0.12f, 0.07f, 0.025f, 0.07f, 0.03f, 0.05f, 0.03f, 0.015f, 0.015f, 0.025f, 0.02f, 0.03f, 0.03f, 0.03f, 0.02f, 0.02f, 0.04f, 0.02f, 0.02f },
    PROP_HC[PR_COUNT] = { 0.35f, 0.48f, 0.75f, 0.38f, 0.5f, 0.6f, 0.75f, 0.42f, 1.4f, 0.7f, 0.45f, 0.6f, 1.0f, 1.4f, 1.4f, 1.4f, 0.8f, 0.8f, 0.6f, 0.3f, 0.6f }, PROP_FAR[PR_COUNT] = { 220, 220, 220, 130, 150, 150, 120, 150, 200, 120, 170, 260, 220, 200, 200, 260, 260, 260, 130, 110, 220 };   // PROP_FAR: how far off each is still drawn
static std::vector<Vtx> g_propMesh[PR_COUNT];
static void buildPropMeshes() {
    for (int k = PR_HYDRANT; k < PR_COUNT; k++) propMesh(k, g_propMesh[k]);
    { MB mb; mb.v = &g_propMesh[PR_CONE]; C3 org = col3(1.0f, 0.38f, 0.05f), wht = col3(0.95f, 0.95f, 0.95f);
      mb.box(0, 0, 0, 0.05f, 0.24f, 0.24f, 0, col3(0.08f, 0.08f, 0.08f), 13, col3(0.08f, 0.08f, 0.08f), 13);
      mb.prism(V(0, 0.05f, 0), 0.22f, 0.2f, 0.145f, 8, org, 10, false); mb.prism(V(0, 0.27f, 0), 0.14f, 0.145f, 0.103f, 8, wht, 10, false); mb.prism(V(0, 0.41f, 0), 0.3f, 0.103f, 0.02f, 8, org, 10, false); }
    { MB mb; mb.v = &g_propMesh[PR_BARREL]; C3 red = col3(0.85f, 0.25f, 0.06f), wht = col3(0.95f, 0.95f, 0.92f);
      mb.prism(V(0, 0, 0), 0.3f, 0.42f, 0.42f, 12, red, 10, false); mb.prism(V(0, 0.3f, 0), 0.15f, 0.42f, 0.42f, 12, wht, 10, false); mb.prism(V(0, 0.45f, 0), 0.25f, 0.42f, 0.42f, 12, red, 10, false);
      mb.prism(V(0, 0.7f, 0), 0.12f, 0.42f, 0.42f, 12, wht, 10, false); mb.prism(V(0, 0.82f, 0), 0.14f, 0.42f, 0.36f, 12, red, 10, true); }
    { MB mb; mb.v = &g_propMesh[PR_HAY]; mb.prism(V(0, -0.65f, 0), 1.3f, 0.75f, 0.75f, 12, col3(0.86f, 0.72f, 0.36f), 16, true);
      mb.prism(V(0, -0.66f, 0), 0.001f, 0.74f, 0.0f, 12, col3(0.78f, 0.62f, 0.3f), 16, false); mb.prism(V(0, 0.66f, 0), 0.001f, 0.74f, 0.0f, 12, col3(0.78f, 0.62f, 0.3f), 16, false);   // the rolled ends
      for (Vtx& v : g_propMesh[PR_HAY]) { float x = v.x, y = v.y, nx = v.nx, ny = v.ny; v.x = -y; v.y = x + 0.75f; v.nx = (i8)-ny; v.ny = (i8)nx; } }
}
struct PropDyn { vec3 p, v, w; quat q; int kind; float t; vec3 home; };
static std::unordered_map<u64, PropDyn> g_pdyn;
static inline u64 propKey(int cx, int cz, int i) { return ckey(cx, cz) * 0x9E3779B97F4A7C15ull + (u64)(i + 1); }
static void drawPropMesh(int kind, vec3 centre, quat q) {   // centre = the prop's middle, in camera-relative space
    vec3 off = V(0, -PROP_HC[kind], 0);
    for (const Vtx& v0 : g_propMesh[kind]) { vec3 p = centre + qrot(q, V(v0.x, v0.y, v0.z) + off), n = qrot(q, V(v0.nx / 127.0f, v0.ny / 127.0f, v0.nz / 127.0f)); Vtx v = v0; v.x = p.x; v.y = p.y; v.z = p.z; v.nx = (i8)(n.x * 127); v.ny = (i8)(n.y * 127); v.nz = (i8)(n.z * 127); F.dyn.push_back(v); }
}
static void drawProps() {
    if (g_propMesh[0].empty()) buildPropMeshes();
    int pcx = (int)floor((g_ox + g_camL.x) / CHUNK), pcz = (int)floor((g_oz + g_camL.z) / CHUNK);
    for (int dz = -2; dz <= 2; dz++) for (int dx = -2; dx <= 2; dx++) {
        auto it = WLD.chunks.find(ckey(pcx + dx, pcz + dz)); if (it == WLD.chunks.end() || it->second.lod != 0 || !it->second.data) continue; const ChunkData* d = it->second.data;
        float ox = (float)((pcx + dx) * (double)CHUNK - g_ox), oz = (float)((pcz + dz) * (double)CHUNK - g_oz);
        for (size_t i = 0; i < d->props.size(); i++) { const Prop& p = d->props[i];
            vec3 c = V(ox + p.x, p.y + PROP_HC[p.kind], oz + p.z) - g_camL; float far_ = PROP_FAR[p.kind]; if (c.x * c.x + c.z * c.z > far_ * far_ || (dot(c, F.f) < -4 && dot(c, c) > 900)) continue; if (g_pdyn.count(propKey(pcx + dx, pcz + dz, (int)i))) continue; drawPropMesh(p.kind, c, qaxis(V(0, 1, 0), p.yaw)); }
    }
    for (auto& kv : g_pdyn) drawPropMesh(kv.second.kind, kv.second.p - g_camL, kv.second.q);
}
// windpump wheels turning, and boats and buoys riding the swell
static void drawMovers() {
    static std::vector<Vtx> mesh[MV_COUNT]; if (mesh[0].empty()) for (int k = 0; k < MV_COUNT; k++) moverMesh(k, mesh[k]);
    for (auto& kv : WLD.chunks) { const ChunkData* d = kv.second.data; if (!d || kv.second.lod != 0) continue;
        for (const Mover& m : d->movers) { vec3 c = toLocal(kv.second.cx * (double)CHUNK + m.x, m.y, kv.second.cz * (double)CHUNK + m.z) - g_camL; if (dot(c, c) > 480 * 480 || dot(c, F.f) < -10) continue; float ph = m.x * 0.7f + m.z; quat q = qaxis(V(0, 1, 0), -m.yaw);
            if (m.kind == MV_WHEEL) q = qmul(q, qaxis(V(0, 0, 1), g_t * 1.5f + ph)); else { c.y += sinf(g_t * 1.1f + ph) * 0.12f; q = qmul(q, qmul(qaxis(V(0, 0, 1), sinf(g_t * 0.8f + ph) * 0.07f), qaxis(V(1, 0, 0), sinf(g_t * 1.0f + ph * 2) * 0.04f))); }
            for (const Vtx& v0 : mesh[m.kind]) { vec3 p = c + qrot(q, V(v0.x, v0.y, v0.z)), n = qrot(q, V(v0.nx / 127.0f, v0.ny / 127.0f, v0.nz / 127.0f)); Vtx v = v0; v.x = p.x; v.y = p.y; v.z = p.z; v.nx = (i8)(n.x * 127); v.ny = (i8)(n.y * 127); v.nz = (i8)(n.z * 127); F.dyn.push_back(v); } } }
}
static void drawDebris() {
    for (const Debris& d : g_debris) {
        const CarModel& m = g_models[d.model]; vec3 base = d.p - g_camL;
        for (const Vtx& v0 : m.wheel) {
            vec3 p = V(d.left ? -v0.x : v0.x, v0.y, v0.z), n = V(d.left ? -v0.nx / 127.0f : v0.nx / 127.0f, v0.ny / 127.0f, v0.nz / 127.0f);
            vec3 wp = base + qrot(d.q, p), wn = qrot(d.q, n); Vtx v = v0; if (v.pad == 1 && m.tint) { C3 k = colv(d.paint); v.r = k.r; v.g = k.g; v.b = k.b; } v.x = wp.x; v.y = wp.y; v.z = wp.z; v.nx = (i8)(wn.x * 127); v.ny = (i8)(wn.y * 127); v.nz = (i8)(wn.z * 127); F.dyn.push_back(v);
        }
    }
}

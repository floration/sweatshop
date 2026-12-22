// career.h - the event list, levels, money, what you own and how it's set up, and the save file.
#pragma once
#include "sim.h"
#include "carmesh.h"

static const char* MODENAME[NMODE] = { "RACE", "DUEL", "TIME ATTACK", "HOT PURSUIT", "GETAWAY", "HOT PURSUIT", "INTERCEPTOR", "RAPID RESPONSE" };
static const char* MODEDESC[NMODE] = {
    "Point to point against the field, traffic and all. Top three pays.",
    "One rival, one road. First to the line.",
    "You, the road and a clock.",
    "A street race the police would like a word about. Finish in the top three and don't get wrecked.",
    "No rivals, just you and every unit in the county. Reach the line with the car in one piece.",
    "Wreck the racers before they reach the line. Ram them, spike them, call in a roadblock.",
    "One suspect in a very fast, very tough car. Take them out before they leave the county.",
    "Get to the call as fast as you can. Every crash costs three seconds, every tap one." };

// name, mode, region, light, seed, km, level, rivals' tier, rivals' upgrades, how many, heat, snow
static const Event EVENTS[] = {
 { "FIRST LIGHT",        M_RACE,    R_DESERT,   T_DAWN,   11, 5.2f, 1, 0, 0, 5, 0, false }, { "SEQUOIA SPRINT",     M_RACE,    R_FOREST,   T_NOON,   22, 5.0f, 1, 0, 0, 5, 0, false }, { "NOTHING TO DECLARE", M_HOT,     R_COAST,    T_SUNSET, 31, 6.0f, 2, 0, 1, 4, 0, false },
 { "SALT AND PEPPER",    M_DUEL,    R_DESERT,   T_NOON,   14, 5.6f, 4, 0, 2, 1, 0, false }, { "SWITCHBACK",         M_TRIAL,   R_MOUNTAIN, T_NOON,   41, 5.0f, 5, 0, 3, 0, 0, false }, { "DUST DEVILS",        M_HOT,     R_CANYON,   T_NOON,   51, 6.4f, 8, 1, 0, 4, 1, false },
 { "PALM READER",        M_RACE,    R_COAST,    T_NOON,   33, 6.6f, 9, 1, 1, 6, 0, false }, { "TIMBER",             M_GETAWAY, R_FOREST,   T_DAWN,   24, 6.4f, 11, 1, 2, 0, 2, false }, { "WET LEAVES",         M_RACE,    R_FOREST,   T_STORM,  26, 6.4f, 12, 1, 3, 6, 0, false },
 { "RED ROCK RUMBLE",    M_DUEL,    R_CANYON,   T_SUNSET, 53, 6.8f, 14, 2, 0, 1, 0, false }, { "WHITE KNUCKLES",     M_RACE,    R_MOUNTAIN, T_DAWN,   43, 6.2f, 15, 2, 1, 6, 0, true }, { "BLACKOUT",           M_HOT,     R_DESERT,   T_NIGHT,  17, 8.4f, 17, 2, 2, 5, 2, false },
 { "CLIFFHANGER",        M_TRIAL,   R_COAST,    T_DAWN,   35, 6.6f, 18, 2, 3, 0, 0, false }, { "ECHO CHAMBER",       M_GETAWAY, R_CANYON,   T_NIGHT,  56, 7.6f, 20, 3, 0, 0, 3, false }, { "BLACK ICE",          M_HOT,     R_MOUNTAIN, T_STORM,  46, 7.0f, 21, 3, 1, 5, 3, true },
 { "MIRAGE",             M_RACE,    R_DESERT,   T_SUNSET, 18, 9.4f, 23, 3, 2, 7, 0, false }, { "HIGH TIDE",          M_DUEL,    R_COAST,    T_STORM,  37, 7.4f, 24, 3, 3, 1, 0, false }, { "OLD GROWTH",         M_HOT,     R_FOREST,   T_NIGHT,  28, 8.0f, 26, 4, 0, 5, 4, false },
 { "ZERO EMISSIONS",     M_RACE,    R_CANYON,   T_DAWN,   58, 8.6f, 27, 4, 1, 7, 0, false }, { "LAST EXIT",          M_GETAWAY, R_COAST,    T_NIGHT,  38, 9.4f, 29, 4, 3, 0, 5, false }, { "VERANO FINAL",       M_HOT,     R_MOUNTAIN, T_SUNSET, 48, 10.0f, 30, 4, 4, 6, 5, false },

 { "FIRST SHIFT",        M_RAPID,   R_COAST,    T_DAWN,   32, 5.0f, 1, 0, 0, 0, 0, false }, { "ROUTINE STOP",       M_INTERCEPT, R_DESERT, T_NOON,   12, 7.0f, 1, 0, 0, 1, 0, false }, { "PARK RANGERS",       M_COPHOT,  R_FOREST,   T_NOON,   23, 7.0f, 3, 0, 1, 3, 1, false },
 { "ROCKFALL",           M_RAPID,   R_CANYON,   T_NOON,   52, 5.8f, 5, 0, 3, 0, 0, false }, { "HARD SHOULDER",      M_INTERCEPT, R_COAST,  T_SUNSET, 34, 7.8f, 8, 1, 0, 1, 1, false }, { "COLD CASE",          M_COPHOT,  R_MOUNTAIN, T_DAWN,   42, 7.6f, 11, 1, 1, 4, 1, true },
 { "HEAT HAZE",          M_COPHOT,  R_DESERT,   T_SUNSET, 15, 9.0f, 12, 1, 3, 4, 2, false }, { "FALLING TREES",      M_RAPID,   R_FOREST,   T_STORM,  25, 6.4f, 14, 2, 0, 0, 0, false }, { "NIGHT WATCH",        M_INTERCEPT, R_CANYON, T_NIGHT,  54, 8.4f, 17, 2, 1, 1, 2, false },
 { "BEACH PATROL",       M_COPHOT,  R_COAST,    T_NOON,   36, 9.0f, 18, 2, 2, 5, 2, false }, { "AVALANCHE",          M_RAPID,   R_MOUNTAIN, T_STORM,  45, 6.8f, 20, 3, 0, 0, 0, true }, { "RUST BELT",          M_COPHOT,  R_CANYON,   T_SUNSET, 57, 9.6f, 23, 3, 1, 5, 3, false },
 { "SILENT RUNNING",     M_INTERCEPT, R_FOREST, T_NIGHT,  27, 9.4f, 24, 3, 3, 1, 3, false }, { "LANDSPEED",          M_COPHOT,  R_DESERT,   T_NIGHT,  19, 11.f, 27, 4, 1, 5, 4, false }, { "END OF WATCH",       M_COPHOT,  R_COAST,    T_STORM,  39, 11.f, 30, 4, 3, 6, 5, false },

 // new events always go at the end: a save keeps its medals by position in this list
 { "RUSH HOUR",          M_RACE,    R_CITY,     T_NOON,   61, 5.2f, 3, 0, 1, 5, 0, false }, { "STILL WATER",        M_HOT,     R_SWAMP,    T_DAWN,   81, 5.6f, 6, 0, 3, 4, 1, false }, { "ASH WEDNESDAY",      M_TRIAL,   R_LAVA,     T_DAWN,   71, 5.4f, 7, 0, 4, 0, 0, false },
 { "NEON MILE",          M_HOT,     R_CITY,     T_NIGHT,  62, 6.6f, 10, 1, 1, 5, 2, false }, { "GATOR RUN",          M_RACE,    R_SWAMP,    T_NOON,   82, 6.4f, 13, 1, 3, 6, 0, false }, { "HOT FOOT",           M_RACE,    R_LAVA,     T_SUNSET, 72, 6.8f, 16, 2, 1, 6, 0, false },
 { "SIGNAL RED",         M_DUEL,    R_CITY,     T_SUNSET, 63, 7.0f, 19, 2, 3, 1, 0, false }, { "FOG LIGHTS",         M_GETAWAY, R_SWAMP,    T_NIGHT,  83, 7.2f, 19, 2, 3, 0, 3, false }, { "PRESSURE VENT",      M_HOT,     R_LAVA,     T_NIGHT,  73, 8.0f, 22, 3, 1, 5, 3, false },
 { "LOW ROAD",           M_DUEL,    R_SWAMP,    T_STORM,  84, 8.2f, 25, 3, 3, 1, 0, false }, { "DEAD OF NIGHT",      M_GETAWAY, R_CITY,     T_NIGHT,  64, 8.8f, 28, 4, 2, 0, 5, false }, { "ERUPTION",           M_RACE,    R_LAVA,     T_STORM,  74, 9.6f, 29, 4, 3, 7, 0, false },

 { "DOWNTOWN CALL",      M_RAPID,   R_CITY,     T_DAWN,   65, 5.2f, 2, 0, 1, 0, 0, false }, { "BOAT RAMP",          M_COPHOT,  R_SWAMP,    T_NOON,   85, 7.2f, 6, 0, 3, 3, 1, false }, { "SMOKE SIGNAL",       M_INTERCEPT, R_LAVA,   T_NOON,   75, 8.0f, 10, 1, 1, 1, 1, false },
 { "GRIDLOCK",           M_COPHOT,  R_CITY,     T_SUNSET, 66, 8.6f, 15, 2, 0, 4, 2, false }, { "EVACUATION",         M_RAPID,   R_LAVA,     T_NIGHT,  76, 6.8f, 19, 2, 3, 0, 0, false }, { "DEEP WATER",         M_INTERCEPT, R_SWAMP,  T_DAWN,   86, 8.8f, 21, 3, 0, 1, 3, false },
 { "WRONG TURN",         M_RAPID,   R_SWAMP,    T_STORM,  87, 7.0f, 25, 3, 3, 0, 0, false }, { "LAST CALL",          M_INTERCEPT, R_CITY,   T_NIGHT,  67, 9.6f, 26, 4, 0, 1, 4, false }, { "SCORCHED EARTH",     M_COPHOT,  R_LAVA,     T_SUNSET, 77, 10.4f, 29, 4, 2, 5, 5, false },
};
static const int NEVENTS = sizeof EVENTS / sizeof EVENTS[0], MAXLEVEL = 30;
static const char* RANKS[2][5] = { { "NOBODY", "NUISANCE", "WANTED", "NOTORIOUS", "MOST WANTED" }, { "CADET", "PATROL", "SERGEANT", "LIEUTENANT", "CHIEF" } };

static const char* PARTNAME[NPART] = { "ENGINE", "TURBO", "GEARBOX", "TIRES", "SUSPENSION", "NITRO", "ARMOR", "WEIGHT" };
static const char* PARTEV[NPART] = { "MOTORS", "BATTERY", "INVERTER", "TIRES", "SUSPENSION", "OVERBOOST", "ARMOR", "WEIGHT" };
static const char* PARTDESC[NPART] = { "Top speed and pull", "Pull, with some top speed", "Faster out of corners", "Cornering grip and braking", "Sharper turn-in, easier drifts", "Bigger tank, harder shove", "Takes more hits, hits harder", "Lighter: quicker and grippier" };
static const char* TUNENAME[NTUNE] = { "GEARING", "BALANCE", "WINGS", "STEERING", "NITRO JETS", "RIDE HEIGHT", "BRAKES" };
static const char* TUNEENDS[NTUNE][2] = { { "PULL", "TOP SPEED" }, { "GRIP", "DRIFT" }, { "SLIPPERY", "DOWNFORCE" }, { "CALM", "SHARP" }, { "LONG BURN", "BIG SHOVE" }, { "LOW", "HIGH" }, { "SOFT", "STRONG" } };
static const char* GEARNAME[2][4] = { { "SPIKE STRIP", "EMP", "JAMMER", "TURBO" }, { "SPIKE STRIP", "EMP", "ROADBLOCK", "HELICOPTER" } };
static const char* GEARDESC[2][4] = { { "Drops behind you", "Locks onto the car ahead", "Blinds the police and breaks locks", "Three seconds of nonsense" }, { "Drops behind you", "Locks onto the car ahead", "Cars across the road up ahead", "Drops strips in front of the suspect" } };
enum { NPAINT = 18, NFIN = 4, NRIM = 7, NRIMC = 5 };
static const float PAINTS[NPAINT][3] = { { .74f,.03f,.02f }, { .90f,.30f,.02f }, { .93f,.68f,.05f }, { .30f,.62f,.02f }, { .03f,.30f,.09f }, { .03f,.13f,.10f }, { .02f,.42f,.50f }, { .02f,.20f,.70f }, { .05f,.09f,.40f }, { .35f,.02f,.42f }, { .75f,.05f,.30f }, { .42f,.17f,.07f }, { .55f,.45f,.28f }, { .90f,.90f,.88f }, { .58f,.60f,.63f }, { .24f,.25f,.27f }, { .015f,.017f,.022f }, { .16f,.02f,.03f } };
static const char* FINNAME[NFIN] = { "GLOSS", "METALLIC", "SATIN", "CHROME" }; static const float RIMC[NRIMC][3] = { { .55f,.56f,.58f }, { .03f,.03f,.035f }, { .62f,.42f,.14f }, { .80f,.80f,.80f }, { .60f,.05f,.03f } }; static const char* RIMCN[NRIMC] = { "SILVER", "BLACK", "BRONZE", "WHITE", "RED" };
static const char* SPOILN[5] = { "NONE", "LIP", "DUCKTAIL", "GT WING", "TIME ATTACK" }; static const char* AERON[4] = { "STOCK", "SPLITTER", "TRACK PACK", "CARBON ROOF" }; static const char* WIDEN[3] = { "STOCK", "FLARED", "WIDEBODY" };

struct Own { u8 own, up[NPART], paint, fin, rim, rimc, spoiler, aero, wide, stripe, stripec, custom; i8 tune[NTUNE]; };
template <int N> struct SaveN { u32 magic, size; int cash; int xp[2]; Own car[2][NCARS]; int cur[2]; u8 gear[2][4]; u8 medal[N]; float best[N]; int races, wins, busts, wrecks; float dist; int side; u8 seenHelp; };
typedef SaveN<NEVENTS> Save; typedef SaveN<36> Save36;   // the first version had 36 events
static void upgradeSave(const Save36& o, Save& s) { s.cash = o.cash; memcpy(s.xp, o.xp, sizeof s.xp); memcpy(s.car, o.car, sizeof s.car); memcpy(s.cur, o.cur, sizeof s.cur); memcpy(s.gear, o.gear, sizeof s.gear); memcpy(s.medal, o.medal, sizeof o.medal); memcpy(s.best, o.best, sizeof o.best); s.races = o.races; s.wins = o.wins; s.busts = o.busts; s.wrecks = o.wrecks; s.dist = o.dist; s.side = o.side; s.seenHelp = o.seenHelp; }
struct Cfg { u32 magic; int vsync, msaa, scale, full, vol, mus, assist, autoThr, touch, mph, cam, shake, diff; };   // new settings go last: an older, shorter file still loads
static const char* DIFFNAME[3] = { "CASUAL", "PRO", "INSANE" }; static const float DIFFPAY[3] = { 1, 1.2f, 1.5f };

struct Career {
    Save s; Cfg cfg; u8 hard[NEVENTS];   // the hardest difficulty each event has a gold on. Kept after the settings, so saves from before it still load
    int hadFor(int id, int d, int medal) const { return id < 0 ? 3 : medal == 3 && s.medal[id] == 3 && d > hard[id] ? 0 : s.medal[id]; }   // the first gold on a harder setting pays in full again
    static int need(int l) { return 420 + l * 190; }                                  // to get from level l to l + 1
    int level(int side) const { int x = s.xp[side], l = 1; while (l < MAXLEVEL && x >= need(l)) { x -= need(l); l++; } return l; }
    float progress(int side) const { int x = s.xp[side], l = 1; while (l < MAXLEVEL && x >= need(l)) { x -= need(l); l++; } return l >= MAXLEVEL ? 1.0f : x / (float)need(l); }
    static int sideOf(const Event& e) { return Sim::copMode(e.mode) ? 1 : 0; }
    static const char* rank(int side, int lv) { return RANKS[side][tmin(4, (lv - 1) / 6)]; }
    // a better medal pays the difference from the one you had (never less than a replay would), so going straight to gold is the best deal
    static float share(const float* K, int medal, int had, float again) { if (medal <= had || !medal) return K[medal] * again; return had ? tmax(K[medal] - K[had], K[medal] * again) : K[medal]; }
    static int xpFor(const Event& e, int medal, int had) { static const float K[4] = { .16f, .62f, .80f, 1.0f }; return (int)(need(tmin(e.level, MAXLEVEL - 1)) * (sideOf(e) ? 1.32f : 1.04f) * share(K, medal, had, .45f)); }
    static int cashFor(const Event& e, int medal, int had) { static const float K[4] = { .12f, .55f, .75f, 1.0f }; float l = lv20(e.level); return (int)((5000 + l * 2700 + l * l * 60) * share(K, medal, had, .5f)) / 100 * 100; }
    void reset() { memset(hard, 0, sizeof hard); memset(&s, 0, sizeof s); s.magic = 0x48544C31; s.size = sizeof s; s.cash = 6000; for (int k = 0; k < 2; k++) { for (int i = 0; i < NCARS; i++) { Own& o = s.car[k][i]; o.rim = (u8)CARS[i].rim; o.paint = 255; o.fin = 1; o.stripec = 13; } for (int g = 0; g < 4; g++) s.gear[k][g] = g < 2 ? 2 : 1; s.car[k][0].own = 1; } }
    void refresh() { for (int i = 0; i < NCARS; i++) if (CARS[i].level <= level(1)) s.car[1][i].own = 1; }   // the force issues its cars by rank
    void load(const char* sv, const char* cf) { reset(); FILE* f = fopen(sv, "rb"); if (f) { static Save t; size_t n = fread(&t, 1, sizeof t, f); if (n == sizeof t && t.magic == s.magic && t.size == sizeof t) s = t; else if (n == sizeof(Save36) && t.magic == s.magic && t.size == sizeof(Save36)) { static Save36 o; memcpy(&o, &t, sizeof o); upgradeSave(o, s); } fclose(f); } refresh(); Cfg d = { 0x48544332, 1, 4, 100, 1, 80, 55, 1, 0, 0, 0, 0, 1, 1 }; cfg = d; f = fopen(cf, "rb"); if (f) { Cfg t = d; if (fread(&t, 1, sizeof t, f) >= sizeof t - sizeof(int) && t.magic == d.magic) { cfg = t; u8 q[NEVENTS]; int n = (int)fread(q, 1, sizeof q, f); for (int i = 0; i < n; i++) hard[i] = q[i] > 2 ? 0 : q[i]; } fclose(f); } cfg.diff = tmax(0, tmin(2, cfg.diff)); }
    void write(const char* sv, const char* cf) { FILE* f = fopen(sv, "wb"); if (f) { fwrite(&s, 1, sizeof s, f); fclose(f); } f = fopen(cf, "wb"); if (f) { fwrite(&cfg, 1, sizeof cfg, f); fwrite(hard, 1, sizeof hard, f); fclose(f); } }
    Perf perf(int side, int m) const { const Own& o = s.car[side][m]; int up[NPART], tn[NTUNE]; for (int i = 0; i < NPART; i++) up[i] = o.up[i]; for (int i = 0; i < NTUNE; i++) tn[i] = o.tune[i]; return makePerf(m, up, tn, side == 1); }
    static int partCost(int m, int part, int lv) { static const float K[NPART] = { 1.25f, 1.1f, .85f, 1.0f, .8f, .8f, .7f, .9f }; return (int)((1100 + CARS[m].price * .0155f) * K[part] * (1 + lv * .85f)) / 100 * 100; }
    int gearCost(int side, int g) const { return (s.gear[side][g] + 1) * (g < 2 ? 4000 : 7000); }
    Kit kit(int side, int m) const { const Own& o = s.car[side][m]; Kit k; k.spoiler = o.spoiler; k.aero = o.aero; k.wide = o.wide; k.stripe = o.stripe && side == 0; k.police = side == 1; return k; }
    void colours(int side, int m, float* p, float* p2, float& metal, float& matte) const { const Own& o = s.car[side][m]; const float* c = o.paint < NPAINT ? PAINTS[o.paint] : CARS[m].paint; for (int i = 0; i < 3; i++) { p[i] = c[i]; p2[i] = PAINTS[o.stripec % NPAINT][i]; } metal = o.fin == 0 ? .05f : o.fin == 1 ? .62f : o.fin == 2 ? .45f : 1; matte = o.fin == 2 ? .82f : 0; if (o.fin == 3) for (int i = 0; i < 3; i++) p[i] = lerpf(p[i], .85f, .35f); if (side == 1) { for (int i = 0; i < 3; i++) { p2[i] = .80f; if (o.paint >= NPAINT) p[i] = .014f; } if (o.paint >= NPAINT) metal = .1f; } }
};

// career.h - levels, money, what you own and how it's set up, and the save file. The events themselves are in events.h.
#pragma once
#include "events.h"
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
typedef SaveN<NEVENTS> Save; typedef SaveN<36> Save36; typedef SaveN<57> Save57;   // earlier versions had 36 and 57 events, over 30 levels
static int xpNeed(int l) { return 420 + l * 190; }                                     // to get from level l to l + 1
// the same place in the longer career: level 10 of 30 is level 19 of 60, so everything that was unlocked still is
static int stretchXp(int x) { int l = 1; while (l < 30 && x >= xpNeed(l)) { x -= xpNeed(l); l++; } int n = l >= 30 ? 60 : l * 2 - 1, t = 0; for (int i = 1; i < n; i++) t += xpNeed(i); return l >= 30 ? t : t + (int)(x / (float)xpNeed(l) * (xpNeed(n) + xpNeed(n + 1))); }
template <int N> static bool upgradeSave(const void* p, size_t n, Save& s) { static SaveN<N> o; if (n != sizeof o) return false; memcpy(&o, p, sizeof o); if (o.magic != s.magic || o.size != sizeof o) return false; s.cash = o.cash; for (int k = 0; k < 2; k++) s.xp[k] = stretchXp(o.xp[k]); memcpy(s.car, o.car, sizeof s.car); memcpy(s.cur, o.cur, sizeof s.cur); memcpy(s.gear, o.gear, sizeof s.gear); memcpy(s.medal, o.medal, sizeof o.medal); memcpy(s.best, o.best, sizeof o.best); s.races = o.races; s.wins = o.wins; s.busts = o.busts; s.wrecks = o.wrecks; s.dist = o.dist; s.side = o.side; s.seenHelp = o.seenHelp; return true; }
struct Cfg { u32 magic; int vsync, msaa, scale, full, vol, mus, assist, autoThr, touch, mph, cam, shake, diff; };   // new settings go last: an older, shorter file still loads
static const char* DIFFNAME[3] = { "CASUAL", "PRO", "INSANE" }; static const float DIFFPAY[3] = { 1, 1.2f, 1.5f };

struct Career {
    Save s; Cfg cfg; u8 hard[NEVENTS];   // the hardest difficulty each event has a gold on. Kept after the settings, so saves from before it still load
    int hadFor(int id, int d, int medal) const { return id < 0 ? 3 : medal == 3 && s.medal[id] == 3 && d > hard[id] ? 0 : s.medal[id]; }   // the first gold on a harder setting pays in full again
    static int need(int l) { return xpNeed(l); }
    int level(int side) const { int x = s.xp[side], l = 1; while (l < MAXLEVEL && x >= need(l)) { x -= need(l); l++; } return l; }
    float progress(int side) const { int x = s.xp[side], l = 1; while (l < MAXLEVEL && x >= need(l)) { x -= need(l); l++; } return l >= MAXLEVEL ? 1.0f : x / (float)need(l); }
    static int sideOf(const Event& e) { return Sim::copMode(e.mode) ? 1 : 0; }
    static const char* rank(int side, int lv) { return RANKS[side][tmin(4, (lv - 1) / 12)]; }
    // a better medal pays the difference from the one you had (never less than a replay would), so going straight to gold is the best deal
    static float share(const float* K, int medal, int had, float again) { if (medal <= had || !medal) return K[medal] * again; return had ? tmax(K[medal] - K[had], K[medal] * again) : K[medal]; }
    static int xpFor(const Event& e, int medal, int had) { static const float K[4] = { .16f, .62f, .80f, 1.0f }; return (int)(need(tmin(e.level, MAXLEVEL - 1)) * 1.06f * share(K, medal, had, .45f)); }
    static int cashFor(const Event& e, int medal, int had) { static const float K[4] = { .12f, .55f, .75f, 1.0f }; float l = lv20(e.level); return (int)((2600 + l * 2100 + l * l * 50) * share(K, medal, had, .5f)) / 100 * 100; }
    void reset() { memset(hard, 0, sizeof hard); memset(&s, 0, sizeof s); s.magic = 0x48544C31; s.size = sizeof s; s.cash = 6000; for (int k = 0; k < 2; k++) { for (int i = 0; i < NCARS; i++) { Own& o = s.car[k][i]; o.rim = (u8)CARS[i].rim; o.paint = 255; o.fin = 1; o.stripec = 13; } for (int g = 0; g < 4; g++) s.gear[k][g] = g < 2 ? 2 : 1; s.car[k][0].own = 1; } }
    void refresh() { for (int i = 0; i < NCARS; i++) if (CARS[i].level <= level(1)) s.car[1][i].own = 1; }   // the force issues its cars by rank
    void load(const char* sv, const char* cf) { reset(); FILE* f = fopen(sv, "rb"); if (f) { static Save t; size_t n = fread(&t, 1, sizeof t, f); if (n == sizeof t && t.magic == s.magic && t.size == sizeof t) s = t; else if (!upgradeSave<36>(&t, n, s)) upgradeSave<57>(&t, n, s); fclose(f); } refresh(); Cfg d = { 0x48544332, 1, 4, 100, 1, 80, 55, 1, 0, 0, 0, 0, 1, 1 }; cfg = d; f = fopen(cf, "rb"); if (f) { Cfg t = d; if (fread(&t, 1, sizeof t, f) >= sizeof t - sizeof(int) && t.magic == d.magic) { cfg = t; u8 q[NEVENTS]; int n = (int)fread(q, 1, sizeof q, f); for (int i = 0; i < n; i++) hard[i] = q[i] > 2 ? 0 : q[i]; } fclose(f); } cfg.diff = tmax(0, tmin(2, cfg.diff)); }
    void write(const char* sv, const char* cf) { FILE* f = fopen(sv, "wb"); if (f) { fwrite(&s, 1, sizeof s, f); fclose(f); } f = fopen(cf, "wb"); if (f) { fwrite(&cfg, 1, sizeof cfg, f); fwrite(hard, 1, sizeof hard, f); fclose(f); } }
    Perf perf(int side, int m) const { const Own& o = s.car[side][m]; int up[NPART], tn[NTUNE]; for (int i = 0; i < NPART; i++) up[i] = o.up[i]; for (int i = 0; i < NTUNE; i++) tn[i] = o.tune[i]; return makePerf(m, up, tn, side == 1); }
    static int partCost(int m, int part, int lv) { static const float K[NPART] = { 1.25f, 1.1f, .85f, 1.0f, .8f, .8f, .7f, .9f }; return (int)((1100 + CARS[m].price * .0155f) * K[part] * (1 + lv * .85f)) / 100 * 100; }
    int gearCost(int side, int g) const { return (s.gear[side][g] + 1) * (g < 2 ? 4000 : 7000); }
    Kit kit(int side, int m) const { const Own& o = s.car[side][m]; Kit k; k.spoiler = o.spoiler; k.aero = o.aero; k.wide = o.wide; k.stripe = o.stripe && side == 0; k.police = side == 1; return k; }
    void colours(int side, int m, float* p, float* p2, float& metal, float& matte) const { const Own& o = s.car[side][m]; const float* c = o.paint < NPAINT ? PAINTS[o.paint] : CARS[m].paint; for (int i = 0; i < 3; i++) { p[i] = c[i]; p2[i] = PAINTS[o.stripec % NPAINT][i]; } metal = o.fin == 0 ? .05f : o.fin == 1 ? .62f : o.fin == 2 ? .45f : 1; matte = o.fin == 2 ? .82f : 0; if (o.fin == 3) for (int i = 0; i < 3; i++) p[i] = lerpf(p[i], .85f, .35f); if (side == 1) { for (int i = 0; i < 3; i++) { p2[i] = .80f; if (o.paint >= NPAINT) p[i] = .014f; } if (o.paint >= NPAINT) metal = .1f; } }
};

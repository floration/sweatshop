// game.h - the whole simulation of ZORKFIRE, with no drawing in it.
// A fire burns in an endless dark. Its light has a radius; whatever falls inside the light is found and stays found.
// Zorks (small shadow creatures with lamp eyes) creep in from the dark: catch them and they work for the fire, miss
// them and they run off with your embers. Bigger fire, more light, more world. At the Sky Stair the fire can be
// thrown up into the sky to become a star, and the next fire starts again, warmer.
#pragma once
#include "base.h"
#include <time.h>

enum { S_CLICK, S_STOKE, S_TAME, S_CHOP, S_BUILD, S_IDEA, S_ERR, S_FIND, S_STEAL, S_LOFT, S_OBELISK, S_SHOO, S_COUNT };
void sfx(int id, float vol = 1, float pitch = 1);

enum { R_EMBER, R_WOOD, R_STONE, R_IRON, R_GLASS, N_RES };
static const char* RES_NAME[N_RES] = { "Embers", "Wood", "Stone", "Iron", "Glass" };
static const u32 RES_COL[N_RES] = { 0xffa040, 0xb98a5a, 0xa8a4a0, 0xc87a5a, 0x8ce8f0 };

enum { F_GROVE, F_BURROW, F_RUIN, F_POND, F_OUTCROP, F_VEIN, F_CRYSTAL, F_OBELISK, F_EDGE, N_FK };
static const char* FK_NAME[N_FK] = { "Grove", "Zork Burrow", "Ruin", "Black Pond", "Stone Outcrop", "Iron Vein", "Crystal Bed", "Obelisk", "The Rim of the World" };

enum { J_GATHER, J_STOKE, J_MASON, J_DELVE, J_GLAZE, N_JOB };
static const char* JOB_NAME[N_JOB] = { "Gatherers", "Stokers", "Masons", "Delvers", "Glaziers" };
static const char* JOB_DESC[N_JOB] = {
    "Walk out to the groves and drag back wood for the fire. Each grove has room for 4.",
    "Sit by the fire and fan it. Each stoker makes the fire give 8% more embers. Room for 3, plus 2 per Hearth Ring.",
    "Cut stone at the outcrops. Each outcrop has room for 3.",
    "Dig iron out of the veins. Each vein has room for 3.",
    "Grow glass from the crystal beds. Each bed has room for 2." };

enum { B_HUT, B_CACHE, B_LANTERN, B_BELLOWS, B_SNARE, B_HEARTH, B_FORGE, B_DRUM, B_LENS, B_BEACON, N_BLD };
struct BldDef { const char* name; const char* desc; double cost[N_RES]; double grow; };
static const BldDef BLDS[N_BLD] = {
    { "Hut",          "A heap of sticks and leaves. Houses 3 zorks.",                                       { 0, 8, 0, 0, 0 },          1.30 },
    { "Cache",        "A dry pit for supplies. Raises how much wood, stone, iron and glass you can keep.",  { 0, 15, 0, 0, 0 },         1.33 },
    { "Lantern Post", "A pole with a lamp on it. Light reaches 5% further.",                                { 40, 6, 0, 0, 0 },         1.32 },
    { "Bellows",      "Leather lungs for the fire. +25% embers each.",                                      { 150, 25, 0, 0, 0 },       1.33 },
    { "Snare",        "A soft net at the edge of the light. Catches arriving zorks for you, and catches more the more snares there are.", { 120, 30, 0, 0, 0 }, 1.45 },
    { "Hearth Ring",  "Stones around the fire: it burns 8% less wood and 2 more stokers fit around it.",      { 400, 0, 20, 0, 0 },       1.35 },
    { "Forge",        "Proper tools for everyone. All zork jobs +40% each.",                                 { 3000, 300, 120, 0, 0 },   1.60 },
    { "War Drum",     "The beat carries into the dark. Zorks arrive in bigger bands: +1 zork per arrival.",  { 10000, 500, 0, 25, 0 },   1.55 },
    { "Lens Tower",   "A tall glass eye that throws the light outward. Light reaches 15% further.",          { 100000, 0, 0, 60, 8 },    1.90 },
    { "Beacon",       "A second fire on a tower of iron and glass. Embers x2 and light reaches 50% further.", { 1e9, 0, 20000, 5000, 500 }, 3.0 },
};

enum { I_KINDLING, I_BUNDLES, I_WHISTLE, I_BASKETS, I_SHELTER, I_FOREMAN, I_COALBED, I_TONGS, I_SEEKERS, I_SONGS, I_STONEAXE, I_CHISEL,
       I_RING, I_CLAYPOTS, I_NETS, I_IRONGRATE, I_IRONAXE, I_PICKS, I_LEATHER, I_DEEPDRAW, I_BONFIRE, I_LENSPOLISH, I_GLASSLANT, I_CHOIR,
       I_SUNSTONE, I_EMBERRAIN, I_READING, I_HOODS, N_IDEA };
struct IdeaDef { const char* name; const char* desc; double cost[N_RES]; };
static const IdeaDef IDEAS[N_IDEA] = {
    { "Dry Kindling",     "Stoking the fire by hand gives twice the embers.",                         { 20, 0, 0, 0, 0 } },
    { "Stick Bundles",    "Gathering wood by hand at a grove brings back 3 instead of 1.",            { 30, 0, 0, 0, 0 } },
    { "Zork Whistle",     "A tune zorks can't resist. They come 50% more often.",                     { 60, 10, 0, 0, 0 } },
    { "Little Baskets",   "Gatherers carry 50% more.",                                                { 120, 25, 0, 0, 0 } },
    { "Sheltered Coals",  "A windbreak of sticks. The fire burns 25% less wood.",                     { 250, 40, 0, 0, 0 } },
    { "Zork Foreman",     "One zork in a paper hat. Idle zorks find themselves jobs (toggle it on the Zorks page).", { 400, 0, 0, 0, 0 } },
    { "Coal Bed",         "Rake the coals into a bed. Embers x1.5.",                                  { 800, 80, 0, 0, 0 } },
    { "Ember Tongs",      "Stoking by hand also grabs 5% of a second's worth of the fire's embers.",  { 1500, 0, 0, 0, 0 } },
    { "Seeker Zorks",     "Ruins are searched the moment the light finds them.",                      { 2500, 150, 0, 0, 0 } },
    { "Zork Songs",       "They sing while they work. All jobs +25%.",                                { 5000, 300, 0, 0, 0 } },
    { "Stone Axes",       "Gatherers x2.",                                                            { 4000, 0, 60, 0, 0 } },
    { "Chisels",          "Masons x1.6.",                                                             { 8000, 0, 120, 0, 0 } },
    { "Ring of Stones",   "Pale stones set in a ring catch the light. It reaches 10% further.",       { 12000, 0, 200, 0, 0 } },
    { "Clay Pots",        "Caches hold twice as much.",                                               { 20000, 500, 300, 0, 0 } },
    { "Snare Nets",       "Snares count double.",                                                     { 15000, 0, 80, 0, 0 } },
    { "Iron Grate",       "Lift the fire off the ground so it breathes. Embers x2.",                  { 100000, 0, 0, 40, 0 } },
    { "Iron Axes",        "Gatherers x2.",                                                            { 150000, 0, 0, 80, 0 } },
    { "Picks",            "Masons and delvers x1.75.",                                                { 300000, 0, 0, 150, 0 } },
    { "Tanned Leather",   "Bellows are twice as strong.",                                             { 500000, 0, 0, 200, 0 } },
    { "Deep Draw",        "A chimney of stacked stone. The fire burns 40% less wood.",                { 1e6, 0, 300, 100, 0 } },
    { "Bonfire Night",    "Every blaze level throws light 11% further instead of 9%.",               { 3e6, 0, 0, 400, 0 } },
    { "Polished Lenses",  "Lens towers throw light 22% further instead of 15%.",                      { 5e6, 0, 0, 0, 60 } },
    { "Glass Lanterns",   "Lantern posts reach 7.5% further.",                           { 4e6, 0, 0, 0, 100 } },
    { "Zork Choir",       "A hundred small voices. All jobs x1.5.",                                   { 2e7, 0, 0, 0, 0 } },
    { "Sunstone Hearth",  "A hearth of glass that holds the heat. Embers x3.",                        { 5e7, 0, 0, 2000, 300 } },
    { "Ember Rain",        "Every tamed zork carries a coal. +1% embers per zork.",                    { 1e8, 0, 0, 0, 0 } },
    { "Star Reading",     "Learn where the old fires went. Throwing the fire into the sky gives 25% more starlight.", { 1e9, 0, 0, 0, 1000 } },
    { "Iron Hoods",       "Hoods over the lanterns throw the light down and out. Lantern posts reach 6% further instead of 5%.", { 60000, 0, 0, 30, 0 } },
};

enum { RL_COMB, RL_BELLOWS, RL_HORN, RL_KNIFE, RL_MAP, RL_JAR, RL_PLUMB, RL_LANTERN, RL_KEY, RL_EYE, RL_DOLL, RL_CHART, N_RELIC };
static const char* RELIC_NAME[N_RELIC] = { "Soot-black Comb", "Cracked Bellows", "Hollow Horn", "Root Knife", "Chalk Map", "Ember Jar", "Mason's Plumb", "Old Lantern Glass", "Rust Key", "Glass Eye", "Zork Doll", "Star Chart" };
static const char* RELIC_DESC[N_RELIC] = { "zork jobs +25%", "embers +30%", "zorks come 40% more often", "gatherers +40%", "light +6%", "hand stoking +3% of embers/s", "masons +40%", "light +6%", "delvers +40%", "glaziers +40%", "huts hold 10% more", "starlight +15%" };

enum { SU_WARM, SU_FRIENDS, SU_MEMORY, SU_LIGHT, SU_PAWS, SU_CALLS, SU_SELF, SU_KEEP, N_SUP };
struct SupDef { const char* name; const char* desc; double cost, grow; int max; };
static const SupDef SUPS[N_SUP] = {
    { "Warm Ashes",     "Each new fire starts 3 blaze levels higher and with more embers.",   5, 2.5, 5 },
    { "Old Friends",    "Each new fire starts with 4 more tamed zorks and room for them.",     5, 2.2, 5 },
    { "Ember Memory",   "Embers x1.6.",                                                        4, 1.8, 40 },
    { "Long Light",     "Light reaches 12% further.",                                         4, 1.8, 40 },
    { "Busy Paws",      "All zork jobs x1.4.",                                                 4, 1.8, 30 },
    { "Night Calls",    "Zorks come 50% more often, and one more arrives each time.",          10, 2.5, 5 },
    { "Self-Stoking",   "The fire stokes itself twice a second.",                              8, 2.5, 5 },
    { "Keep the Ideas", "Ideas you've had stay had when the fire goes up.",                    40, 1, 1 },
};

static const double OB_R[6] = { 150, 700, 3000, 10000, 40000, 200000 };
static const char* OB_NAME[6] = { "The Warm Stone", "The Rust Tooth", "The Glass Tree", "The Sky Stair", "The Sleeping Zork", "The Last Hearth" };
static const char* OB_LORE[6] = {
    "A standing stone, warm as a hearth. Beyond it the dark is full of stone to cut. Masons, Hearth Rings and Forges.",
    "A pillar of rust, sharp as a tooth. Iron runs in veins out here. Delvers and War Drums.",
    "A tree made of glass, ringing faintly. Crystal beds grow in its shade. Glaziers and Lens Towers.",
    "A stair of black stone climbing up into nothing. From the top a fire could be thrown into the sky. Past it the dark is thick, and light pushes through it slowly. Beacons, and the Stars page.",
    "A zork the size of a hill, asleep, made of stone. Your zorks curl up closer: huts hold twice as many.",
    "An old fire pit, cold for a thousand years. Yours remembers it. Embers x3.",
};
static const double EDGE_R = 1e6;

static const int MAXF = 240;
struct Feature { float x, y, r, size; u8 kind, sub; u32 h; };

static const u32 SAVE_MAGIC = 0x4B524F5Au, SAVE_VER = 4;
struct Persist {
    u32 magic, ver, seed, pad0;
    double res[N_RES];
    double heat;
    i32 blaze, zorks, stars, lofts, tamedRun, tamedAll, searched, woodClicks;
    i32 bld[N_BLD];
    i32 job[N_JOB];
    u8 idea[N_IDEA];
    u8 seen[MAXF];
    u8 used[MAXF];
    u8 relic[N_RELIC];
    u8 sup[N_SUP];
    u8 sound, music, autoAssign, won, endSeen, everStone, everIron, everGlass;
    double starlight, lifeEmbers, allEmbers, runTime, playTime, clicks, bestR, saveTime, lastGain, bestEps;
};

struct Wild { float x, y, spd, wob, blink; double loot; int group; u8 state; };
struct Msg { std::string s, base; int n; u32 col; float t; };
enum { EV_REVEAL, EV_TAME, EV_STEAL, EV_CHOP, EV_SEARCH, EV_STOKE, EV_SNARE, EV_SHOO, EV_RECOVER };
struct Event { int type, idx; double v; float x, y; };

struct Game {
    Persist P; Feature F[MAXF]; int nF;
    double jmAll, eps, clickVal, R, Rbase, burn, rate[N_RES], cap[N_RES], jobMul[N_JOB], emberMul, arrive, snareP; int housing, slots[N_JOB], nk[N_FK], group; bool ob[7];
    std::vector<Wild> wild; double arriveAcc, autoAcc; float flare; bool quiet; double netWood;
    std::vector<Msg> log; std::vector<Event> ev;

    // ------------------------------------------------------------------ setup
    void genWorld() {
        u32 s = P.seed | 1; nF = 0; int obi = 0, ruins = 0; bool firstOut = false, firstVein = false, firstCry = false;
        for (int i = 0; i < MAXF; i++) {
            Feature& f = F[nF]; f.r = (float)(30.0 * pow(1.052, i)); f.h = rnd32(s); f.sub = 0;
            float a = i * 2.39996f + (rnd01(s) - 0.5f) * 0.9f; f.x = cosf(a) * f.r; f.y = sinf(a) * f.r; f.size = 7 + f.r * 0.075f;
            if (f.r > EDGE_R) { f.kind = F_EDGE; f.x = 0; f.y = -f.r; f.size = f.r * 0.2f; nF++; break; }
            if (obi < 6 && f.r >= OB_R[obi]) { f.kind = F_OBELISK; f.sub = (u8)obi; f.size *= 1.3f; obi++; nF++; continue; }
            if (i == 0 || i == 2) f.kind = F_GROVE; else if (i == 1) f.kind = F_BURROW; else if (i == 3) f.kind = F_RUIN;
            else if (!firstOut && obi >= 1) { f.kind = F_OUTCROP; firstOut = true; }
            else if (!firstVein && obi >= 2) { f.kind = F_VEIN; firstVein = true; }
            else if (!firstCry && obi >= 3) { f.kind = F_CRYSTAL; firstCry = true; }
            else {
                float w[N_FK] = { 4.0f, 1.4f, 1.5f, 0.8f, obi >= 1 ? 2.4f : 0, obi >= 2 ? 2.0f : 0, obi >= 3 ? 1.6f : 0, 0, 0 };
                float tot = 0; for (int k = 0; k < N_FK; k++) tot += w[k]; float x = rnd01(s) * tot; int k = 0; for (; k < N_FK - 1; k++) { if (x < w[k]) break; x -= w[k]; } f.kind = (u8)k;
            }
            if (f.kind == F_RUIN) { if (ruins % 2 == 1) f.sub = (u8)(1 + (ruins / 2) % N_RELIC); ruins++; }
            nF++;
        }
    }
    void startRun() {
        u32 keepIdeas[N_IDEA]; for (int i = 0; i < N_IDEA; i++) keepIdeas[i] = P.idea[i];
        for (int r = 0; r < N_RES; r++) P.res[r] = 0;
        P.heat = 1; P.blaze = 3 * P.sup[SU_WARM]; P.zorks = 4 * P.sup[SU_FRIENDS]; P.tamedRun = 0; P.searched = 0; P.woodClicks = 0;
        memset(P.bld, 0, sizeof P.bld); memset(P.job, 0, sizeof P.job); memset(P.idea, 0, sizeof P.idea); memset(P.seen, 0, sizeof P.seen); memset(P.used, 0, sizeof P.used); memset(P.relic, 0, sizeof P.relic);
        if (P.sup[SU_KEEP]) for (int i = 0; i < N_IDEA; i++) P.idea[i] = (u8)keepIdeas[i];
        P.res[R_EMBER] = P.sup[SU_WARM] ? 50 * pow(10.0, P.sup[SU_WARM]) : 0; P.res[R_WOOD] = P.sup[SU_WARM] ? 40 : 6;
        P.lifeEmbers = 0; P.runTime = 0; P.bestR = 0; P.bestEps = 0; P.seed = (u32)rnd32(g_rng) ^ (u32)(P.lofts * 7919 + 17);
        genWorld(); wild.clear(); arriveAcc = 0; autoAcc = 0; flare = 0;
        if (P.zorks) { P.job[J_GATHER] = tmin(P.zorks, 8); P.job[J_STOKE] = tmin(P.zorks - P.job[J_GATHER], 3); }
        compute(); reveal(true);
    }
    void reset() {
        memset(&P, 0, sizeof P); P.magic = SAVE_MAGIC; P.ver = SAVE_VER; P.sound = 1; P.music = 1; P.autoAssign = 1;
        quiet = false; log.clear(); ev.clear(); g_rng = (u32)time(0) * 2654435761u | 1; startRun();
    }

    void msg(u32 col, const char* fmt, ...) {
        if (quiet) return; char b[300]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
        if (!log.empty() && log.back().base == b && log.back().t < 12) { Msg& m = log.back(); m.n++; m.t = 0; m.s = m.base + " (x" + std::to_string(m.n) + ")"; return; }
        Msg m; m.s = b; m.base = b; m.n = 1; m.col = col; m.t = 0; log.push_back(m); if (log.size() > 40) log.erase(log.begin());
    }
    void event(int type, int idx, double v, float x, float y) { if (quiet) return; Event e = { type, idx, v, x, y }; ev.push_back(e); if (ev.size() > 400) ev.erase(ev.begin()); }

    // ------------------------------------------------------------------ derived numbers
    bool has(int i) const { return P.idea[i] != 0; }
    double lanternStep() const { return has(I_GLASSLANT) ? 1.075 : has(I_HOODS) ? 1.06 : 1.05; }
    // past the Sky Stair the dark is thicker: light beyond 10K paces only goes as far as the square root of what it would
    static double thick(double r) { return r <= 10000 ? r : 10000 * sqrt(r / 10000); }
    double lensStep() const { return has(I_LENSPOLISH) ? 1.22 : 1.15; }
    int idle() const { int n = P.zorks; for (int j = 0; j < N_JOB; j++) n -= P.job[j]; return n; }
    void compute() {
        memset(nk, 0, sizeof nk); for (int k = 0; k < 7; k++) ob[k] = false;
        for (int i = 0; i < nF; i++) if (P.seen[i]) { nk[F[i].kind]++; if (F[i].kind == F_OBELISK) ob[F[i].sub] = true; if (F[i].kind == F_EDGE) ob[6] = true; }
        const u8* rl = P.relic;
        housing = (int)((2 + 3 * P.bld[B_HUT] + 4 * P.sup[SU_FRIENDS]) * (ob[4] ? 2.0 : 1.0) * (1 + 0.1 * rl[RL_DOLL]));
        { int n = P.bld[B_CACHE]; double f = (1 + n) * pow(1.2, n) * (has(I_CLAYPOTS) ? 2 : 1); cap[R_EMBER] = 1e300; cap[R_WOOD] = 50 * f; cap[R_STONE] = 40 * f; cap[R_IRON] = 25 * f; cap[R_GLASS] = 10 * f; }
        slots[J_GATHER] = 4 * nk[F_GROVE]; slots[J_STOKE] = 3 + 2 * P.bld[B_HEARTH]; slots[J_MASON] = 3 * nk[F_OUTCROP]; slots[J_DELVE] = 3 * nk[F_VEIN]; slots[J_GLAZE] = 2 * nk[F_CRYSTAL];
        double jm = (1 + 0.4 * P.bld[B_FORGE]) * (has(I_SONGS) ? 1.25 : 1) * (has(I_CHOIR) ? 1.5 : 1) * pow(1.4, P.sup[SU_PAWS]) * pow(1.25, rl[RL_COMB]);
        jmAll = jm; jobMul[J_GATHER] = jm * (has(I_BASKETS) ? 1.5 : 1) * (has(I_STONEAXE) ? 2 : 1) * (has(I_IRONAXE) ? 2 : 1) * pow(1.4, rl[RL_KNIFE]);
        jobMul[J_STOKE] = 1;
        jobMul[J_MASON] = jm * (has(I_CHISEL) ? 1.6 : 1) * (has(I_PICKS) ? 1.75 : 1) * pow(1.4, rl[RL_PLUMB]);
        jobMul[J_DELVE] = jm * (has(I_PICKS) ? 1.75 : 1) * pow(1.4, rl[RL_KEY]);
        jobMul[J_GLAZE] = jm * pow(1.4, rl[RL_EYE]);
        for (int r = 0; r < N_RES; r++) rate[r] = 0;
        rate[R_WOOD] = P.job[J_GATHER] * 0.4 * jobMul[J_GATHER]; rate[R_STONE] = P.job[J_MASON] * 0.25 * jobMul[J_MASON]; rate[R_IRON] = P.job[J_DELVE] * 0.1 * jobMul[J_DELVE]; rate[R_GLASS] = P.job[J_GLAZE] * 0.04 * jobMul[J_GLAZE];
        double fb = 1 + P.blaze;
        burn = 0.06 * pow(fb, 1.45) * (has(I_SHELTER) ? 0.75 : 1) * (has(I_DEEPDRAW) ? 0.6 : 1) * pow(0.92, P.bld[B_HEARTH]);
        emberMul = (1 + 0.25 * P.bld[B_BELLOWS] * (has(I_LEATHER) ? 2 : 1)) * (1 + 0.08 * P.job[J_STOKE] * sqrt(jm)) * (has(I_COALBED) ? 1.5 : 1) * (has(I_IRONGRATE) ? 2 : 1) * (has(I_SUNSTONE) ? 3 : 1)
                 * pow(1.3, rl[RL_BELLOWS]) * pow(1.6, P.sup[SU_MEMORY]) * (1 + 0.02 * P.starlight) * pow(2.0, P.bld[B_BEACON]) * (ob[5] ? 3 : 1) * (P.stars >= 7 ? 3 : 1) * (has(I_EMBERRAIN) ? 1 + 0.01 * P.zorks : 1);
        double heatF = 0.25 + 0.75 * P.heat;
        eps = 0.5 * pow(fb, 1.5) * heatF * emberMul;
        clickVal = (1 + 0.6 * P.blaze) * (has(I_KINDLING) ? 2 : 1) * (1 + 0.1 * P.sup[SU_MEMORY]) + eps * (0.02 + (has(I_TONGS) ? 0.05 : 0) + 0.03 * rl[RL_JAR]);
        double rm = pow(has(I_BONFIRE) ? 1.11 : 1.09, P.blaze) * pow(lanternStep(), P.bld[B_LANTERN]) * pow(lensStep(), P.bld[B_LENS]) * pow(1.02, nk[F_POND])
                  * (has(I_RING) ? 1.1 : 1) * pow(1.06, rl[RL_MAP] + rl[RL_LANTERN]) * pow(1.12, P.sup[SU_LIGHT]) * pow(1.5, P.bld[B_BEACON]);
        Rbase = thick(36 * rm); R = thick(36 * rm * (0.6 + 0.4 * P.heat) * (1 + flare));
        arrive = (0.045 + 0.03 * nk[F_BURROW]) * (has(I_WHISTLE) ? 1.5 : 1) * pow(1.4, rl[RL_HORN]) * pow(1.5, P.sup[SU_CALLS]);
        group = 1 + P.bld[B_DRUM] + P.sup[SU_CALLS];
        { double s = P.bld[B_SNARE] * (has(I_NETS) ? 2 : 1); snareP = s / (s + 3); }
        netWood = rate[R_WOOD] - burn;
    }

    // ------------------------------------------------------------------ costs
    struct Cost { double c[N_RES]; };
    bool afford(const Cost& c) const { for (int r = 0; r < N_RES; r++) if (P.res[r] < c.c[r] - 1e-9) return false; return true; }
    bool fits(const Cost& c) const { for (int r = 1; r < N_RES; r++) if (c.c[r] > cap[r] + 1e-9) return false; return true; }
    void pay(const Cost& c) { for (int r = 0; r < N_RES; r++) P.res[r] = tmax(0.0, P.res[r] - c.c[r]); }
    Cost blazeCost() const { Cost c = {}; c.c[R_EMBER] = 10 * pow(1.62, P.blaze); c.c[R_WOOD] = 3 * pow(1.36, P.blaze); return c; }
    Cost bldCost(int b) const { Cost c = {}; double k = pow(BLDS[b].grow, P.bld[b]); for (int r = 0; r < N_RES; r++) c.c[r] = BLDS[b].cost[r] * k; return c; }
    Cost ideaCost(int i) const { Cost c = {}; for (int r = 0; r < N_RES; r++) c.c[r] = IDEAS[i].cost[r]; return c; }
    double supCost(int i) const { return floor(SUPS[i].cost * pow(SUPS[i].grow, P.sup[i])); }

    bool bldUnlocked(int b) const {
        switch (b) {
        case B_HUT: return true;
        case B_CACHE: return P.bld[B_HUT] > 0 || P.zorks > 0;
        case B_LANTERN: return P.blaze >= 2;
        case B_BELLOWS: return P.blaze >= 3;
        case B_SNARE: return P.tamedRun >= 3 || P.bld[B_SNARE] > 0;
        case B_HEARTH: case B_FORGE: return ob[0];
        case B_DRUM: return ob[1];
        case B_LENS: return ob[2];
        case B_BEACON: return ob[3];
        }
        return false;
    }
    bool ideaReady(int i) const {
        switch (i) {
        case I_KINDLING: return P.clicks >= 8;
        case I_BUNDLES: return P.woodClicks >= 4;
        case I_WHISTLE: return P.tamedRun >= 1;
        case I_BASKETS: return P.job[J_GATHER] >= 2;
        case I_SHELTER: return P.blaze >= 3;
        case I_FOREMAN: return P.tamedRun >= 6;
        case I_COALBED: return P.blaze >= 5;
        case I_TONGS: return P.clicks >= 120;
        case I_SEEKERS: return P.searched >= 3;
        case I_SONGS: return P.tamedRun >= 15;
        case I_STONEAXE: return nk[F_OUTCROP] > 0;
        case I_CHISEL: return P.job[J_MASON] >= 3;
        case I_RING: return ob[0];
        case I_CLAYPOTS: return P.bld[B_CACHE] >= 5;
        case I_NETS: return P.bld[B_SNARE] >= 3;
        case I_IRONGRATE: case I_IRONAXE: return nk[F_VEIN] > 0;
        case I_PICKS: return P.job[J_DELVE] >= 3;
        case I_LEATHER: return P.bld[B_BELLOWS] >= 8;
        case I_DEEPDRAW: return P.blaze >= 16;
        case I_BONFIRE: return P.blaze >= 18;
        case I_LENSPOLISH: return P.bld[B_LENS] >= 2;
        case I_GLASSLANT: return nk[F_CRYSTAL] > 0;
        case I_CHOIR: return P.tamedRun >= 60 || P.zorks >= 80;
        case I_SUNSTONE: return nk[F_CRYSTAL] >= 2;
        case I_EMBERRAIN: return P.zorks >= 80;
        case I_READING: return ob[3];
        case I_HOODS: return nk[F_VEIN] > 0 && P.bld[B_LANTERN] >= 10;
        }
        return false;
    }

    // ------------------------------------------------------------------ actions
    double stoke(bool manual) {
        double v = clickVal; P.res[R_EMBER] += v; P.lifeEmbers += v; P.allEmbers += v;
        if (manual) { P.clicks++; flare = tmin(0.25f, flare + 0.035f); sfx(S_STOKE, 0.5f, 0.9f + rnd() * 0.25f); event(EV_STOKE, 0, v, 0, 0); }
        return v;
    }
    void chop(int i) {
        if (i < 0 || i >= nF || !P.seen[i] || F[i].kind != F_GROVE) return; double w = has(I_BUNDLES) ? 3 : 1; w = tmin(w, cap[R_WOOD] - P.res[R_WOOD]);
        if (w <= 0) { msg(0xc0a080, "No room for more wood. Build a Cache."); sfx(S_ERR, 0.3f); return; }
        P.res[R_WOOD] += w; P.woodClicks++; sfx(S_CHOP, 0.5f, 0.9f + rnd() * 0.2f); event(EV_CHOP, i, w, F[i].x, F[i].y);
    }
    void search(int i) {
        if (i < 0 || i >= nF || !P.seen[i] || F[i].kind != F_RUIN || P.used[i]) return; P.used[i] = 1; P.searched++;
        double v = 15 + eps * 40; P.res[R_EMBER] += v; P.lifeEmbers += v; P.allEmbers += v;
        if (F[i].sub) { int r = F[i].sub - 1; P.relic[r]++; msg(0xffe080, "In the ruin: the %s! (%s)", RELIC_NAME[r], RELIC_DESC[r]); sfx(S_FIND, 0.8f); }
        else { msg(0xe0c8a0, "You search the ruin and find %s embers in the old ash.", fmtN(v)); sfx(S_FIND, 0.5f, 0.8f); }
        event(EV_SEARCH, i, v, F[i].x, F[i].y); compute();
    }
    bool tame(int w) {
        if (w < 0 || w >= (int)wild.size()) return false; Wild& z = wild[w]; if (z.state == 2) return false;
        int room = housing - P.zorks; double back = z.state == 1 ? z.loot * 2 : 0;
        if (back > 0) { P.res[R_EMBER] += back; P.lifeEmbers += back; P.allEmbers += back; event(EV_RECOVER, 0, back, z.x, z.y); msg(0xffd080, "Caught the thief! %s embers back, with interest.", fmtN(back)); }
        if (room <= 0) {
            double v = 3 + eps * 5; P.res[R_EMBER] += v; P.lifeEmbers += v; P.allEmbers += v;
            msg(0xc0a080, "No room in the huts. The zork drops %s embers and scampers off.", fmtN(v)); event(EV_SHOO, 0, v, z.x, z.y); sfx(S_SHOO, 0.6f);
        } else {
            int n = tmin(room, z.group); P.zorks += n; P.tamedRun += n; P.tamedAll += n; event(EV_TAME, n, 0, z.x, z.y); sfx(S_TAME, 0.7f, 0.9f + rnd() * 0.3f);
            if (P.tamedAll == n) msg(0xa0e8ff, "A zork! It blinks at the fire and decides to stay. Give it a job on the Zorks page.");
            autoAssign();
        }
        z.state = 2; z.blink = 0; return true;
    }
    bool buyBlaze() { Cost c = blazeCost(); if (!afford(c)) return false; pay(c); P.blaze++; sfx(S_BUILD, 0.6f, 1.2f); compute(); return true; }
    bool buyBld(int b) { if (!bldUnlocked(b)) return false; Cost c = bldCost(b); if (!afford(c)) return false; pay(c); P.bld[b]++; sfx(S_BUILD, 0.6f); compute(); return true; }
    bool buyIdea(int i) { if (P.idea[i] || !ideaReady(i)) return false; Cost c = ideaCost(i); if (!afford(c)) return false; pay(c); P.idea[i] = 1; sfx(S_IDEA, 0.7f); msg(0xffe8a0, "Idea: %s.", IDEAS[i].name); compute(); return true; }
    bool buySup(int i) { if (P.sup[i] >= SUPS[i].max) return false; double c = supCost(i); if (P.starlight < c) return false; P.starlight -= c; P.sup[i]++; sfx(S_IDEA, 0.7f, 1.3f); compute(); return true; }
    int assign(int j, int n) { compute(); int k = 0; while (k < n && idle() > 0 && P.job[j] < slots[j]) { P.job[j]++; k++; } compute(); return k; }
    int unassign(int j, int n) { int k = tmin(n, P.job[j]); P.job[j] -= k; compute(); return k; }
    void autoAssign() {
        if (!has(I_FOREMAN) || !P.autoAssign) return; compute();
        while (idle() > 0) {
            int best = -1; double bs = 1e9;
            for (int j = 0; j < N_JOB; j++) { if (P.job[j] >= slots[j]) continue; double w = j == J_GATHER ? 1.0 : j == J_STOKE ? 1.4 : j == J_MASON ? 1.2 : j == J_DELVE ? 1.3 : 1.5; double sc = (P.job[j] + 1) * w / tmax(1, slots[j]);
                if (j == J_GATHER && netWood < 0.05) sc *= 0.1; if (sc < bs) { bs = sc; best = j; } }
            if (best < 0) break; P.job[best]++; compute();
        }
    }

    // ------------------------------------------------------------------ the sky
    bool canLoft() const { return ob[3]; }
    double loftGain() const { if (!ob[3]) return 0; return floor(6 * pow(tmax(1.0, P.lifeEmbers / 1e6), 0.18) * pow(P.bestR / 10000.0, 0.6) * (has(I_READING) ? 1.25 : 1) * (1 + 0.15 * P.relic[RL_CHART])); }
    void loft() {
        double g = loftGain(); if (g < 1 || !canLoft()) return; P.starlight += g; P.lastGain = g; P.stars++; P.lofts++;
        sfx(S_LOFT, 1.0f); startRun();
        msg(0xfff0c0, "The fire goes up the Sky Stair and into the dark, and stays there: a star. %s starlight.", fmtN(g));
        msg(0xffc070, "A zork brings a coal from the old fire. A new fire. Warmer, this time.");
        if (P.stars == 7) msg(0xa0e8ff, "Seven stars. Look up: they make a zork. It looks pleased. Embers x3, always.");
    }

    // ------------------------------------------------------------------ time
    void reveal(bool silent) {
        for (int i = 0; i < nF; i++) {
            if (P.seen[i] || F[i].r > R) continue; P.seen[i] = 1; const Feature& f = F[i];
            if (!silent) event(EV_REVEAL, i, 0, f.x, f.y);
            if (f.kind == F_OBELISK) { msg(0xffe8b0, "%s. %s", OB_NAME[f.sub], OB_LORE[f.sub]); if (!silent) sfx(S_OBELISK, 0.9f); }
            else if (f.kind == F_EDGE) { msg(0xffffff, "The light touches the Rim of the World. There is nothing left in the dark that the fire hasn't seen."); if (!P.won) { P.won = 1; } }
            else if (!silent) {
                if (f.kind == F_OUTCROP && !P.everStone) { P.everStone = 1; msg(0xd0d0d0, "Stone! Masons can work it."); }
                if (f.kind == F_VEIN && !P.everIron) { P.everIron = 1; msg(0xe09070, "Iron! Delvers can dig it."); }
                if (f.kind == F_CRYSTAL && !P.everGlass) { P.everGlass = 1; msg(0x90f0ff, "A crystal bed. Glaziers can grow glass from it."); }
                if (f.kind == F_RUIN && has(I_SEEKERS)) search(i);
                if (f.kind == F_BURROW && nk[F_BURROW] == 0) msg(0xa0c0ff, "Eyes in a burrow at the edge of the light. Zorks live here.");
            }
            if (f.kind == F_OUTCROP) P.everStone = 1; if (f.kind == F_VEIN) P.everIron = 1; if (f.kind == F_CRYSTAL) P.everGlass = 1;
        }
    }
    void tick(double dt) {
        P.runTime += dt; P.playTime += dt; compute();
        for (int r = 1; r < N_RES; r++) P.res[r] = tmin(cap[r], P.res[r] + rate[r] * dt);
        double need = burn * dt;
        if (P.res[R_WOOD] >= need) { P.res[R_WOOD] -= need; P.heat += (1 - P.heat) * tmin(1.0, dt * 0.4); }
        else { P.res[R_WOOD] = 0; P.heat = tmax(0.0, P.heat - dt * 0.025); }
        double e = eps * dt; P.res[R_EMBER] += e; P.lifeEmbers += e; P.allEmbers += e; P.bestEps = tmax(P.bestEps, eps);
        if (P.sup[SU_SELF]) { autoAcc += dt * 2 * P.sup[SU_SELF]; while (autoAcc >= 1) { autoAcc -= 1; stoke(false); } }
        flare = (float)(flare * exp(-dt * 1.2));
        compute(); P.bestR = tmax(P.bestR, R); reveal(false);
        // zorks arriving from the dark
        arriveAcc += arrive * dt;
        while (arriveAcc >= 1) { arriveAcc -= 1;
            int room = housing - P.zorks;
            if (room > 0 && rnd() < snareP) { int n = tmin(room, group); P.zorks += n; P.tamedRun += n; P.tamedAll += n; float a = rnd(0, 2 * PI); event(EV_SNARE, n, 0, cosf(a) * (float)R, sinf(a) * (float)R); autoAssign(); continue; }
            if (wild.size() >= 12) continue;
            Wild z; float a = rnd(0, 2 * PI); float d = (float)R * rnd(1.15f, 1.35f); z.x = cosf(a) * d; z.y = sinf(a) * d; z.spd = rnd(0.035f, 0.055f); z.wob = rnd(0, 6.28f); z.blink = rnd(0, 3); z.loot = 0; z.group = group; z.state = 0; wild.push_back(z);
        }
        for (size_t k = 0; k < wild.size();) {
            Wild& z = wild[k]; float d = sqrtf(z.x * z.x + z.y * z.y) + 1e-3f; z.wob += (float)dt * 3; z.blink += (float)dt;
            if (z.state == 0) {
                float v = (float)R * z.spd * (float)dt; float nx = -z.x / d, ny = -z.y / d; float sx = -ny * sinf(z.wob) * 0.6f, sy = nx * sinf(z.wob) * 0.6f; z.x += (nx + sx) * v; z.y += (ny + sy) * v;
                if (d < R * 0.07) { double loot = tmin(P.res[R_EMBER] * 0.05, eps * 20 + 5); P.res[R_EMBER] -= loot; z.loot = loot; z.state = 1; if (loot > 0.5) { msg(0xff9070, "A zork snatched %s embers! Click it before it gets away.", fmtN(loot)); sfx(S_STEAL, 0.7f); event(EV_STEAL, 0, loot, z.x, z.y); } }
            } else if (z.state == 1) {
                float v = (float)R * 0.10f * (float)dt; z.x += z.x / d * v; z.y += z.y / d * v; if (d > R * 1.35) { wild.erase(wild.begin() + k); continue; }
            } else { if (z.blink > 0.6f) { wild.erase(wild.begin() + k); continue; } }
            k++;
        }
        for (size_t i = 0; i < log.size(); i++) log[i].t += (float)dt;
    }
    void catchUp(double secs) {
        bool q = quiet; quiet = true; double e0 = P.lifeEmbers; int z0 = P.zorks; secs = tmin(secs, 12.0 * 3600);
        double step = secs > 3600 ? 2.0 : 0.5; for (double t = 0; t < secs; t += step) tick(tmin(step, secs - t)); wild.clear(); quiet = q;
        msg(0xb0d8ff, "While you were away (%s): +%s embers%s.", fmtT(secs), fmtN(P.lifeEmbers - e0), P.zorks > z0 ? ", and the snares caught some zorks" : "");
    }

    // ------------------------------------------------------------------ save
    bool save(const char* path) { P.saveTime = (double)time(0); FILE* f = fopen(path, "wb"); if (!f) return false; bool ok = fwrite(&P, sizeof P, 1, f) == 1; fclose(f); return ok; }
    bool load(const char* path) {
        FILE* f = fopen(path, "rb"); if (!f) return false; Persist t; bool ok = fread(&t, sizeof t, 1, f) == 1; fclose(f);
        if (!ok || t.magic != SAVE_MAGIC || t.ver != SAVE_VER) return false; P = t; genWorld(); wild.clear(); flare = 0; compute(); return true;
    }
};

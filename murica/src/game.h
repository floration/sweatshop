// game.h - CASH & FREEDOM: Captain Murica holds the left edge, the mouse's height IS his height, and wave after wave
// of clipart menaces flies in from the right. Kills drop cash, cash buys upgrades in the Freedom Store between waves,
// and the stacking upgrades plus timed power-ups turn a sad bolt-action rifle into a screen-filling fireworks show.
#pragma once
#include "art.h"
#include "audio.h"

static const int CW = 800, CH = 560;
static const int PF_X = 4, PF_Y = 99, PF_W = 792, PF_H = 457;
static const float PF_R = (float)(PF_X + PF_W), PF_B = (float)(PF_Y + PF_H);
static const u32 C_FIELD = 0xff00aa00u;

enum { E_BALLOON, E_VULTURE, E_BEE, E_REDCOAT, E_DRONE, E_TAXMAN, E_UFO, E_BLIMP, E_MOTHER, E_KING, E_GOLDEAGLE, E_CARRIER,
       E_TRASH, E_CAMPOLE, E_TLIGHT, E_BURGER, E_CLOWN, E_SCOOTER, E_FRENCH, E_BEETLE,
       E_HOTDOG, E_COUCH, E_JELLO, E_SQUARE, E_MIL, E_CHICKEN,
       E_HAT, E_LONGHORN, E_FRIED, E_TEA, E_SODA, E_COP, E_STOCK, E_BULL, E_BEAR, E_DONKEY, E_ELEPHANT, E_CONST,
       E_WASH, E_LINCOLN, E_TEDDY, E_DOLLAR, E_ROCKET, E_LANDER, E_ASTRO, E_SNOWMAN, E_GINGER, E_SLEIGH, E_XTREE, E_TURKEY, E_PIE,
       E_CRACKER, E_BOTTLE, E_BELL, E_SAM,
       E_GOLD, E_SILVER, E_FLAG, E_BASEBALL, E_PITCHER, E_FOOTBALL, E_LINEBACKER, E_HOLLY, E_APIE, E_PICKUP,
       E_B2, E_F22, E_F35, E_CHINOOK, E_SR71, E_CART, E_CHICKSAND,
       E_GRILL, E_R66, E_SMORE, E_PBJ, E_RANCH, E_DOGCART, E_PYRAMID, E_BASS,
#define X(ID, ...) E_##ID,
       ROSTER(X)
#undef X
       E_TYPES };
static const int E_NEW0 = E_LUMBER;   // everything from here on is run by the generic roster code
// obstacle: slow, tough street furniture that drifts across and soaks up bullets. Ramming it hurts, but letting it
// drift past doesn't cost a feather (only real enemies that get past do).
struct EDef { int spr; float hp; int value; float hw, hh; bool hostile; bool obstacle; };
static const EDef EDEFS[E_TYPES] = {
    { SP_BALLOON_R, 1, 10, 10, 13, false }, { SP_VULTURE, 2, 15, 22, 11, true }, { SP_BEE, 1, 5, 8, 6, true }, { SP_REDCOAT, 9, 40, 24, 44, true },
    { SP_DRONE, 4, 20, 16, 8, true }, { SP_TAXMAN, 6, 35, 15, 26, true }, { SP_UFO, 6, 30, 26, 12, true }, { SP_BLIMP, 55, 150, 70, 26, true },
    { SP_MOTHER, 550, 1500, 92, 38, true }, { SP_KING, 800, 5000, 96, 74, true }, { SP_EAGLE, 3, 250, 20, 12, false }, { SP_BALLOON_B, 1, 10, 10, 13, false },
    { SP_TRASH, 12, 25, 13, 20, true, true }, { SP_CAMPOLE, 18, 45, 12, 76, true, true }, { SP_TLIGHT, 16, 40, 11, 56, true, true },
    { SP_BURGER, 4, 20, 17, 14, true }, { SP_CLOWN, 6, 35, 17, 26, true }, { SP_SCOOTER, 14, 60, 34, 26, true },
    { SP_FRENCH, 5, 30, 15, 28, true }, { SP_BEETLE, 10, 45, 34, 18, true },
    // the 1960s dad-joke division
    { SP_HOTDOG, 3, 20, 21, 9, true }, { SP_COUCH, 12, 50, 30, 20, true }, { SP_JELLO, 8, 30, 18, 16, true }, { SP_SQUARE, 16, 55, 17, 27, true },
    { SP_MIL, 10, 45, 16, 30, true }, { SP_CHICKEN, 2, 15, 16, 11, true },
    // the americana division
    { SP_HAT, 3, 15, 19, 8, true }, { SP_LONGHORN, 16, 60, 32, 17, true }, { SP_FRIED, 10, 40, 17, 21, true }, { SP_TEA, 8, 30, 13, 20, true },
    { SP_SODA, 6, 30, 10, 17, true }, { SP_COP, 18, 70, 38, 19, true }, { SP_STOCK, 8, 40, 25, 19, true }, { SP_BULL, 12, 45, 29, 18, true },
    { SP_BEAR, 12, 45, 27, 19, true }, { SP_DONKEY, 12, 45, 27, 21, true }, { SP_ELEPHANT, 30, 90, 36, 26, true }, { SP_CONST, 5, 200, 20, 25, false },
    // presidents, money, NASA and the holidays
    { SP_WASH, 14, 60, 15, 29, true }, { SP_LINCOLN, 14, 60, 14, 35, true }, { SP_TEDDY, 18, 70, 20, 27, true }, { SP_DOLLAR, 5, 120, 22, 10, true },
    { SP_ROCKETSHIP, 8, 50, 9, 30, true }, { SP_LANDER, 14, 55, 21, 20, true }, { SP_ASTRO, 6, 35, 13, 18, true }, { SP_SNOWMAN, 12, 45, 15, 26, true },
    { SP_GINGER, 4, 25, 11, 16, true }, { SP_SLEIGH, 6, 300, 42, 15, false }, { SP_XTREE, 20, 50, 19, 41, true, true }, { SP_TURKEY, 6, 35, 19, 17, true },
    { SP_PIE, 3, 20, 16, 6, true }, { SP_CRACKER, 4, 25, 8, 15, true }, { SP_BOTTLE, 3, 20, 15, 5, true }, { SP_BELL, 20, 70, 22, 24, true },
    { SP_SAM, 25, 100, 17, 37, true },
    // treasure, sports, Hollywood and the open road
    { SP_GOLD, 30, 400, 20, 9, false }, { SP_SILVER, 8, 120, 13, 13, false }, { SP_FLAG, 5, 150, 26, 18, false }, { SP_BASEBALL, 2, 15, 7, 7, true },
    { SP_PITCHER, 12, 50, 15, 28, true }, { SP_FOOTBALL, 3, 20, 13, 7, true }, { SP_LINEBACKER, 20, 70, 19, 26, true }, { SP_HOLLY, 40, 120, 98, 18, true, true },
    { SP_APIE, 10, 40, 19, 11, true }, { SP_PICKUP, 22, 80, 42, 22, true },
    // the air force, and lunch
    { SP_B2, 30, 150, 50, 10, true }, { SP_F22, 8, 60, 28, 8, true }, { SP_F35, 14, 70, 26, 9, true }, { SP_CHINOOK, 28, 110, 44, 15, true },
    { SP_SR71, 6, 400, 40, 6, false }, { SP_CART, 26, 90, 24, 22, true }, { SP_CHICKSAND, 8, 40, 18, 12, true },
    // the cookout and the open road
    { SP_GRILL, 24, 80, 20, 24, true }, { SP_R66, 10, 66, 16, 16, true }, { SP_SMORE, 9, 40, 10, 22, true }, { SP_PBJ, 10, 40, 17, 15, true },
    { SP_RANCH, 12, 50, 10, 22, true }, { SP_DOGCART, 26, 90, 30, 30, true },
    { SP_PYRAMID, 160, 600, 74, 54, true }, { SP_BASS, 3, 15, 14, 7, true },
#define X(ID, NM, HP, VAL, HW, HH, WV, WT, MV, SPD, AT, SH, RT, COL, FL, KILL, HURT, L1, L2, L3) { SP_##ID, HP, VAL, HW, HH, !((FL) & F_BONUS), ((FL) & F_OBST) != 0 },
    ROSTER(X)
#undef X
};
struct NDef { const char* name; int move; float speed; int atk, shot; float rate; int wave; float weight; u32 col; int flags; const char* kill; const char* hurt; };
static const NDef NDEFS[] = {
#define X(ID, NM, HP, VAL, HW, HH, WV, WT, MV, SPD, AT, SH, RT, COL, FL, KILL, HURT, L1, L2, L3) { NM, MV, (float)(SPD), AT, SH, RT, WV, WT, COL, FL, KILL, HURT },
    ROSTER(X)
#undef X
};
static const int NNEW = (int)(sizeof NDEFS / sizeof NDEFS[0]);
// shot kinds 30+ (the roster): 30 fireball, 31 popcorn, 32 note, 33 junk mail, 34 donut*, 35 toast*, 36 boulder*, 37 ketchup,
// 38 grass clippings, 39 cactus needle, 40 venom, 41 stink cloud, 42 hay bale*   (* = lobbed)
static bool isLob(int k) {
    if (k < 4) return false;
    switch (k) { case 10: case 13: case 15: case 16: case 17: case 22: case 24: case 26: case 28: case 29:
                 case 30: case 31: case 32: case 33: case 37: case 38: case 39: case 40: case 41: case 43: return false; }
    return true;
}
static const char* shotName(int k) {
    static const char* N[] = { "musket ball", "laser", "audit", "cannonball", "pie", "garbage", "baguette", "tv remote", "rolling pin", "drumstick",
        "ice", "horseshoe", "snowball", "penny", "hatchet", "star", "ornament", "fastball", "hot apple", "spare tire", "supply crate", "bomb", "heat-seeker",
        "bulk toilet paper", "waffle fry", "ribs", "flaming marshmallow", "grape jelly", "ranch", "fishing lure",
        "fireball", "popcorn", "musical note", "junk mail", "donut", "toast", "boulder", "ketchup", "grass clippings", "cactus needle", "venom", "stink cloud", "hay bale", "seed", "grease", "plunger", "basketball", "egg" };
    return k >= 0 && k < (int)(sizeof N / sizeof N[0]) ? N[k] : "musket ball";
}
static bool isSunday() { SYSTEMTIME st; GetLocalTime(&st); return st.wDayOfWeek == 0; }   // the chicken sandwich is closed on Sundays   // thrown things fall; bullets, ice, pennies, stars and ornaments fly straight
enum { PW_MINIGUN, PW_SPREAD, PW_FIREWORKS, PW_SLOWMO, PW_SHIELD, PW_DOUBLE, PW_EAGLE, PW_NUKE, PW_COUNT };
static const char* PW_NAME[PW_COUNT] = { "MINIGUN", "SPREAD SHOT", "FIREWORKS", "SLOW-MO", "STAR SHIELD", "DOUBLE CASH", "EAGLE SQUAD", "FREEDOM NUKE" };
static const char* PW_LET[PW_COUNT] = { "M", "S", "F", "T", "H", "2", "E", "N" };
static const float PW_DUR[PW_COUNT] = { 7, 9, 9, 6, 10, 12, 14, 0 };
enum { U_RAPID, U_MAG, U_RELOAD, U_BARREL, U_PIERCE, U_DMG, U_BOOM, U_EAGLE, U_FEATHER, U_MAGNET, U_BOUNCE, U_HOMING, U_MISSILE, U_FIREWORK,
       U_SINE, U_ZIGZAG, U_FRISBEE, U_SPIRAL, U_ORBIT, U_PINBALL, U_CRACKER, U_MORTAR, U_AIRRAID,
       U_SHOTGUN, U_SIXGUN, U_LASER, U_GATLING, U_BAZOOKA, U_CANDLE, U_HEAL, U_COUNT };
// the funky guns: each one fires on its own, in its own pattern, as soon as you own it (kind = how it flies and looks)
enum { K_SINE = 5, K_ZIG, K_FRIS, K_SPIRAL, K_ORBIT, K_PIN, K_CRACK, K_DOG, K_RAID, K_SHOT, K_LASER, K_CANDLE };
static bool isFunky(int u) { return u >= U_SINE && u <= U_CANDLE; }
struct UpDef { const char* name; const char* desc; int base, max; };
static const UpDef UPS[U_COUNT] = {
    { "Rapid Fire", "Shoot 20% faster", 60, 12 }, { "Extended Mag", "+3 rounds per clip", 40, 12 }, { "Speed Loader", "Reload 25% faster", 50, 7 },
    { "Extra Barrel", "+1 bullet every shot", 150, 9 }, { "Armor Piercing", "Bullets punch through +1", 100, 8 }, { "Hollow Points", "+1 damage per bullet", 120, 12 },
    { "Explosive Rounds", "Bullets go boom (bigger)", 180, 6 }, { "Bald Eagle", "A wingman that shoots too", 200, 5 },
    { "Thick Plumage", "+1 max feather and heal", 90, 6 }, { "Cash Magnet", "+25% cash from everything", 70, 8 }, { "Ricochet", "Bullets bounce off the edges", 90, 5 },
    { "Smart Rounds", "Bullets steer at targets", 160, 5 }, { "Patriot Missiles", "Homing rockets, automatic", 220, 6 }, { "Grand Finale", "Kills burst into fireworks", 160, 5 },
    { "Double Helix", "Twin shots weave around each other", 110, 6 }, { "Zig-Zag Rounds", "Shots that zig, then zag", 100, 6 },
    { "Freedom Frisbee", "Flies out, curves back, cuts both ways", 140, 6 }, { "Star Spiral", "A spinning spiral of stars", 150, 6 },
    { "Orbiting Stars", "Stars circle you and grind enemies", 160, 6 }, { "Pinball Wizard", "A ball that bounces off every wall", 130, 6 },
    { "Firecrackers", "Pops into a ring of sparks", 140, 6 }, { "Hot Dog Mortar", "Lobs explosive wieners in an arc", 150, 6 },
    { "Air Raid", "Bombs rain down from the sky", 180, 6 },
    { "Pump Shotgun", "A cone of buckshot every second", 120, 6 }, { "Six-Shooter", "Fans six shots in a quick spray", 110, 6 },
    { "Laser Rifle", "An instant beam through everything", 170, 6 }, { "Gatling Gun", "A sweeping stream of lead", 160, 6 },
    { "Bazooka", "One big rocket, one big boom", 190, 6 }, { "Roman Candle", "Arcing balls of colored fire", 130, 6 },
    { "First Aid", "Refill every feather", 40, 999 },
};
static const char* WAVE_NAMES[22] = { "Target Practice", "Bird Brains", "Buzz Off", "The Redcoats Are Coming", "Drone Strike", "Death & Taxes", "Close Encounters",
    "Blimp Season", "Fowl Play", "Red Tape", "THE MOTHERSHIP", "No Taxation", "Hive Mind", "Air Superiority", "Audit Season", "Total Chaos", "Hostile Skies",
    "Liberty or Death", "Bombs Bursting In Air", "Land of the Free", "Home of the Brave", "THE TAXMAN KING" };

enum { PK_COIN, PK_BILL, PK_BAG, PK_FEATHER, PK_AMMO, PK_POWER };
enum { P_DOT, P_PUFF, P_CONF, P_TEXT, P_SHELL, P_RING, P_FEATH, P_SPARK };
struct Enemy { int type, spr, state, uid; float x, y, vx, vy, hp, maxhp, t, shootT, stateT, flash, baseY, tx, ty, hw, hh, ph; bool dead; int value; };
struct Bullet { float x, y, vx, vy, dmg, life, splash, homing; int pierce, bounce, kind; int hit[6]; int nhit; bool dead; float t, ang, par, rehit; };
struct EShot { float x, y, vx, vy, life, rot; int kind; bool dead; };
struct Pickup { float x, y, vx, vy, t; int kind, sub; long long value; bool dead; };
struct Part { float x, y, vx, vy, life, max, size, rot; u32 col; int kind; char txt[28]; };
struct Eagle { float x, y, shootT, ph; };

struct Game {
    enum { ST_TITLE, ST_PLAY, ST_SHOP, ST_DEAD, ST_OVER };
    int state; double t;
    float px, py, aimY; int feathers; float invul, fireCd, reloadT, reloadMax, shootAnim, dieT, pressBuf, missileT; int ammo, shieldHits; bool reloadSnd; float reloadBase; bool reloadTried, reloadMissed;
    int lv[U_COUNT]; float pw[PW_COUNT];
    std::vector<Eagle> eagles;
    long long cash, score, hiscore; int wave, toSpawn, streak, kills, bestStreak; float spawnT, bannerT, clearT, bonusT, streakT, shake, flashT, overT, bossT; bool pendingBoss, cleared;
    char banner[64], banner2[64]; u32 flashCol;
    float beamWarn, beamT, beamY;
    std::vector<Enemy> en; std::vector<Bullet> bl; std::vector<EShot> es; std::vector<Pickup> pk; std::vector<Part> pt;
    int shopItems[4]; int rerollCost; bool newHigh; int nextUid;
    // leveling runs on its own track: kills give XP, every level opens the Freedom Store mid-fight (the fight is frozen)
    long long xp; int level; float levelT;
    long long xpNeed() const { return 90 + 80LL * level + 30LL * level * level; }
    Rng rr;

    // ---------------------------------------------------------------- derived stats
    float fireInterval() const { float f = 0.33f * powf(0.8f, (float)lv[U_RAPID]); if (pw[PW_MINIGUN] > 0) f = tmin(f, 0.045f); return tmax(f, 0.03f); }
    int magSize() const { return 6 + 3 * lv[U_MAG]; }
    float reloadTime() const { return 1.25f * powf(0.75f, (float)lv[U_RELOAD]); }
    int pellets() const { return 1 + lv[U_BARREL] + (pw[PW_SPREAD] > 0 ? 4 : 0); }
    float dmg() const { return 1.0f + lv[U_DMG]; }
    int maxFeathers() const { return 4 + lv[U_FEATHER]; }
    float cashMul() const { return (1 + 0.2f * lv[U_MAGNET]) * (pw[PW_DOUBLE] > 0 ? 2 : 1); }
    float comboMul() const { return 1 + tmin(2.0f, floorf(streak / 10.0f) * 0.25f); }
    float enemyTime() const { return pw[PW_SLOWMO] > 0 ? 0.35f : 1.0f; }
    float muzzleX() const { return px + g_cap.mx[CF_IDLE]; }
    bool hostileAlive() const { for (auto& e : en) if (!e.dead && EDEFS[e.type].hostile) return true; return false; }
    float bodyX0() const { return px + g_cap.hitX0; } float bodyX1() const { return px + g_cap.hitX1 + 6; }
    float bodyY0() const { return py + 8; } float bodyY1() const { return py + g_cap.h - 3; }
    bool touchesPlayer(float x, float y, float hw, float hh) const { return x + hw > bodyX0() && x - hw < bodyX1() && y + hh > bodyY0() && y - hh < bodyY1(); }

    // the arrays never reallocate (things spawn while they are being walked), so they get fixed capacities
    void init() { state = ST_TITLE; t = 0; hiscore = 0; nextUid = 1; rr.s = 0xC0FFEEu ^ (u32)GetTickCount(); en.reserve(3000); bl.reserve(6000); es.reserve(3000); pk.reserve(1200); pt.reserve(3200); resetRun(); state = ST_TITLE; }
    void resetRun() {
        memset(lv, 0, sizeof lv); memset(pw, 0, sizeof pw); eagles.clear(); en.clear(); bl.clear(); es.clear(); pk.clear(); pt.clear();
        px = PF_X + 4.0f; aimY = PF_Y + PF_H * 0.5f; py = aimY - g_cap.my[CF_IDLE]; feathers = maxFeathers(); invul = 0; fireCd = 0; reloadT = 0; reloadMax = 1; shootAnim = 0; dieT = 0; pressBuf = 0; missileT = 2;
        ammo = magSize(); shieldHits = 0; cash = 0; score = 0; wave = 0; toSpawn = 0; streak = 0; kills = 0; bestStreak = 0; spawnT = 0; bannerT = 0; clearT = 0; bonusT = 9; streakT = 0; shake = 0; flashT = 0; overT = 0;
        pendingBoss = false; cleared = false; banner[0] = banner2[0] = 0; flashCol = WHITE; beamWarn = beamT = 0; beamY = 0; bossT = 0; newHigh = false; reloadSnd = false; reloadBase = 1; reloadTried = reloadMissed = false;
        xp = 0; level = 0; levelT = 0; memset(gadT, 0, sizeof gadT); gadAng = 0; sixLeft = 0; sixT = 0;
    }
    void newGame() { resetRun(); state = ST_PLAY; startWave(1); }

    // ---------------------------------------------------------------- particles & popups
    Part* part(int kind, float x, float y, float vx, float vy, float life, u32 col, float size = 2) {
        if (pt.size() > 3000) return 0; Part p; memset(&p, 0, sizeof p); p.kind = kind; p.x = x; p.y = y; p.vx = vx; p.vy = vy; p.life = p.max = life; p.col = col; p.size = size; p.rot = rr.r(0, 6.28f); pt.push_back(p); return &pt.back(); }
    void popText(float x, float y, const char* s, u32 col, float life = 0.9f) { Part* p = part(P_TEXT, x, y, 0, -45, life, col); if (p) snprintf(p->txt, sizeof p->txt, "%s", s); }
    void burst(float x, float y, int n, u32 col, float sp, int kind = P_DOT, float life = 0.6f) { for (int i = 0; i < n; i++) { float a = rr.r(0, 6.283f), s = rr.r(0.2f, 1) * sp; part(kind, x, y, cosf(a) * s, sinf(a) * s, life * rr.r(0.6f, 1.2f), col, rr.r(1.5f, 3)); } }
    void puff(float x, float y, int n, float r) { r = tmin(r, 30.0f); for (int i = 0; i < n; i++) part(P_PUFF, x + rr.r(-r, r), y + rr.r(-r, r), rr.r(-30, 30), rr.r(-40, 10), rr.r(0.3f, 0.6f), i & 1 ? 0xff707070u : 0xff9a9a9au, rr.r(r * 0.3f, r * 0.6f)); }
    void fireworkBurst(float x, float y, float r) {
        static const u32 C[5] = { 0xffff3030u, 0xffffffffu, 0xff4060ffu, 0xffffe040u, 0xff40ff80u }; u32 c = C[rr.i(5)];
        int n = (int)(r * 0.9f) + 8; for (int i = 0; i < n; i++) { float a = i * 6.283f / n, s = r * rr.r(3.2f, 4.2f); part(P_SPARK, x, y, cosf(a) * s, sinf(a) * s, rr.r(0.5f, 0.8f), rr.chance(0.3f) ? WHITE : c, 2); }
        part(P_RING, x, y, 0, 0, 0.3f, c, r); g_au.play(S_FIREWORK, 0.5f, 0, rr.r(0.9f, 1.2f), 0.05f);
    }

    // ---------------------------------------------------------------- waves
    // wave 1 is a warm-up; from wave 2 it's a flood, and every wave is bigger, faster and tougher than the last
    // from wave 3 on the count multiplies: x1.5 at wave 3, +15% more on top of that every wave after
    int waveCount(int n) const { if (n == 1) return 16; float c = 30 + 14.0f * n + 0.6f * n * n; if (n >= 3) c *= 1.5f + 0.25f * (n - 3); int k = (int)c; return n % 11 == 0 ? k / 2 : k; }
    float spawnInterval() const { return wave <= 1 ? 1.3f : wave == 2 ? 0.95f : tmax(0.03f, 0.6f * powf(0.88f, (float)(wave - 3))); }
    // extra enemies per spawn tick: never capped, it just keeps climbing (wave 5 ~0.5, wave 10 ~1.2, wave 20 ~3.2, wave 30 ~6)
    static const int MAX_ALIVE = 260;   // a full screen; the rest of the wave queues up behind it (keeps the frame rate sane)
    float extraSpawns() const { return wave <= 1 ? 0 : 0.08f * wave + 0.003f * wave * wave; }
    // everything hostile moves (and acts) faster every wave: +5% per wave, up to 2.5x
    float waveSpeed() const { return tmin(2.5f, 1 + 0.05f * tmax(0, wave - 1)); }
    float waveCashK() const { return 1.0f / (1 + 0.06f * tmax(0, wave - 1)); }   // more enemies must not mean runaway cash
    float hpScale() const { float w = (float)tmax(0, wave - 2); return powf(1.55f, w) * (1 + 0.25f * w); }   // the player's damage grows multiplicatively, so must this
    float spd() const { return 1; }   // speed-up is waveSpeed(), applied to every enemy in update()
    void startWave(int n) {
        // whatever is still flying from the last wave stays; the new wave just piles in on top
        wave = n; toSpawn = waveCount(n); spawnT = 1.0f; bannerT = 2.6f; cleared = false; clearT = 0; bonusT = rr.r(6, 10);
        snprintf(banner, sizeof banner, "WAVE %d", n);
        if (n <= 22) snprintf(banner2, sizeof banner2, "%s", WAVE_NAMES[n - 1]); else if (n % 11 == 0) snprintf(banner2, sizeof banner2, "%s RETURNS", (n / 11) & 1 ? "THE MOTHERSHIP" : "THE TAXMAN KING"); else snprintf(banner2, sizeof banner2, "Freedom Forever #%d", n - 22);
        pendingBoss = n % 11 == 0; bossT = 2.2f; g_au.play(pendingBoss ? S_HORN : S_WAVE, 0.8f);
        g_au.tempo = 1 + tmin(0.6f, (n - 1) * 0.025f); g_au.musicK = 1;
    }
    bool bossAlive() const { for (auto& e : en) if (!e.dead && (e.type == E_MOTHER || e.type == E_KING)) return true; return false; }
    void gainXp(long long v) {
        if (state != ST_PLAY) return; xp += v;
        if (xp >= xpNeed()) { xp -= xpNeed(); level++; xp = tmin(xp, xpNeed() / 2); levelT = 0.6f;   // a boss kill can't skip three stores at once
            snprintf(banner, sizeof banner, "LEVEL %d!", level + 1); long long lb = 60 + 30LL * level; cash += lb; snprintf(banner2, sizeof banner2, "+$%lld level bonus - the store is open", lb); bannerT = 0.6f; g_au.play(S_POWER, 0.8f); flashT = 0.15f; flashCol = C_GOLD; }
    }
    Enemy& spawn(int type, float y) {
        Enemy e; memset(&e, 0, sizeof e); const EDef& d = EDEFS[type]; e.type = type; e.uid = nextUid++; e.spr = d.spr; e.hw = d.hw; e.hh = d.hh; e.value = d.value;
        e.hp = e.maxhp = d.hp * (type == E_BALLOON || type == E_CARRIER || type == E_BEE || type == E_CONST || type == E_SLEIGH || type == E_FLAG || (type >= E_NEW0 && (NDEFS[type - E_NEW0].flags & F_BONUS)) ? 1 : type == E_GOLD || type == E_SILVER ? 1 + 0.2f * wave : hpScale()) * (type == E_MOTHER || type == E_KING ? 1.0f + 0.25f * (wave / 11 - 1) : 1);
        e.x = PF_R + e.hw + 8; e.y = e.baseY = y; e.ph = rr.r(0, 6.28f); e.shootT = rr.r(1.0f, 2.5f);
        switch (type) {
            case E_BALLOON: { int c = rr.i(3); e.spr = SP_BALLOON_R + c; e.vx = -rr.r(40, 75) * spd(); e.vy = -rr.r(5, 25); break; }
            case E_CARRIER: e.vx = -55; e.vy = -8; break;
            case E_VULTURE: e.vx = -rr.r(110, 160) * spd(); break;
            case E_BEE: e.vx = -rr.r(150, 200) * spd(); break;
            case E_REDCOAT: e.vx = -90; e.tx = rr.r(540, 720); e.stateT = rr.r(10, 15); e.y = e.baseY = clampf(y, PF_Y + 50.0f, PF_B - 50); break;
            case E_DRONE: e.vx = -170; e.tx = rr.r(480, 700); e.stateT = rr.r(0.8f, 1.6f); break;
            case E_TAXMAN: e.vx = -70 * spd(); e.y = e.baseY = clampf(y, PF_Y + 60.0f, PF_B - 60); break;
            case E_UFO: e.vx = -200; e.tx = rr.r(520, 720); e.ty = y; e.stateT = rr.r(13, 18); break;
            case E_BLIMP: e.vx = -24; e.tx = rr.r(560, 640); e.y = e.baseY = clampf(y, PF_Y + 50.0f, PF_B - 60); break;
            case E_MOTHER: e.vx = -60; e.tx = 640; e.y = e.baseY = PF_Y + PF_H * 0.5f; e.shootT = 2; break;
            case E_KING: e.vx = -50; e.tx = 640; e.y = e.baseY = PF_Y + PF_H * 0.5f; e.shootT = 2; break;
            case E_GOLDEAGLE: e.vx = -420; e.y = e.baseY = rr.r(PF_Y + 30.0f, PF_Y + 140.0f); break;
            case E_TRASH: e.vx = -55; e.stateT = rr.r(1.5f, 3); break;
            case E_CAMPOLE: e.vx = -45; e.y = e.baseY = PF_B - e.hh - 2; break;                     // stands on the bottom edge
            case E_TLIGHT: e.vx = -50; e.y = e.baseY = PF_B - e.hh - 2 - rr.r(0, 150); e.state = rr.i(3); e.stateT = rr.r(1, 2.5f); break;
            case E_BURGER: e.vx = -rr.r(110, 150); e.vy = -rr.r(150, 260); break;
            case E_CLOWN: e.vx = -120; e.tx = rr.r(480, 680); e.stateT = rr.r(7, 10); break;
            case E_SCOOTER: e.vx = -40; e.y = e.baseY = clampf(y, PF_Y + 40.0f, PF_B - 40); break;
            case E_FRENCH: e.vx = -100; e.tx = rr.r(500, 700); e.stateT = rr.r(6, 9); break;
            case E_BEETLE: e.vx = -rr.r(170, 230); e.y = e.baseY = clampf(y, PF_Y + 30.0f, PF_B - 30); break;
            case E_HOTDOG: e.vx = -rr.r(210, 270); break;
            case E_COUCH: e.vx = -90; e.tx = rr.r(520, 700); e.stateT = rr.r(8, 11); break;
            case E_JELLO: e.vx = -rr.r(60, 80); break;
            case E_SQUARE: e.vx = -55; e.stateT = rr.r(0.8f, 1.4f); break;
            case E_MIL: e.vx = -85; e.tx = rr.r(480, 680); e.stateT = rr.r(8, 11); break;
            case E_CHICKEN: e.vx = -rr.r(160, 200); break;
            case E_HAT: e.vx = -rr.r(190, 250); break;
            case E_LONGHORN: e.vx = -70; e.tx = rr.r(520, 700); e.y = e.baseY = clampf(y, PF_Y + 30.0f, PF_B - 30); break;
            case E_FRIED: e.vx = -110; e.tx = rr.r(480, 680); e.stateT = rr.r(7, 10); break;
            case E_TEA: e.vx = -55; break;
            case E_SODA: e.vx = -70; e.stateT = rr.r(1.2f, 2.2f); break;
            case E_COP: e.vx = -90; e.tx = rr.r(520, 700); e.y = e.baseY = clampf(y, PF_Y + 30.0f, PF_B - 30); break;
            case E_STOCK: e.vx = -95; e.ty = y; e.stateT = 0.4f; break;
            case E_BULL: e.vx = -150; e.vy = -rr.r(90, 150); break;
            case E_BEAR: e.vx = -130; e.vy = rr.r(90, 150); break;
            case E_DONKEY: e.vx = -85; e.tx = rr.r(480, 680); e.stateT = rr.r(7, 10); e.y = e.baseY = clampf(y, PF_Y + 30.0f, PF_B - 30); break;
            case E_ELEPHANT: e.vx = -40; e.y = e.baseY = clampf(y, PF_Y + 40.0f, PF_B - 40); break;
            case E_CONST: e.vx = -110; break;
            case E_WASH: e.vx = -90; e.tx = rr.r(480, 680); e.stateT = rr.r(7, 10); break;
            case E_LINCOLN: e.vx = -80; e.tx = rr.r(500, 700); e.stateT = rr.r(7, 10); break;
            case E_TEDDY: e.vx = -55; e.tx = rr.r(520, 700); break;
            case E_DOLLAR: e.vx = -rr.r(130, 170); break;
            case E_ROCKET: e.x = rr.r(380, PF_R - 40); e.y = e.baseY = PF_B - e.hh - 2; e.vx = -rr.r(60, 120); e.vy = -40; g_au.play(S_BOOM, 0.3f, 0.5f, 0.5f); break;   // launches from the ground
            case E_LANDER: e.x = rr.r(420, PF_R - 40); e.y = e.baseY = PF_Y + e.hh + 2; e.vx = -25; break;                                                       // comes down from the sky
            case E_ASTRO: e.vx = -70; e.vy = -rr.r(60, 140); break;
            case E_SNOWMAN: e.vx = -70; e.tx = rr.r(480, 680); e.stateT = rr.r(7, 10); break;
            case E_GINGER: e.vx = -rr.r(240, 290); break;
            case E_SLEIGH: e.vx = -200; e.y = e.baseY = rr.r(PF_Y + 40.0f, PF_Y + 130.0f); break;
            case E_XTREE: e.vx = -45; e.y = e.baseY = PF_B - e.hh - 2; break;
            case E_TURKEY: e.vx = -rr.r(160, 200); break;
            case E_PIE: e.vx = -rr.r(240, 300); break;
            case E_CRACKER: e.vx = -150; e.stateT = rr.r(2.6f, 3.6f); break;
            case E_BOTTLE: e.vx = -310; e.vy = 200; e.stateT = rr.r(2.0f, 3.0f); e.tx = 0.3f; break;
            case E_BELL: e.vx = -45; e.shootT = rr.r(1.5f, 2.5f); break;
            case E_GOLD: e.vx = -90; break;
            case E_SILVER: e.vx = -150; break;
            case E_FLAG: e.vx = -120; e.y = e.baseY = rr.r(PF_Y + 50.0f, PF_B - 80); break;
            case E_BASEBALL: e.vx = -rr.r(330, 400); e.vy = rr.r(-60, 60); break;
            case E_PITCHER: e.vx = -90; e.tx = rr.r(500, 690); e.stateT = rr.r(8, 11); break;
            case E_FOOTBALL: e.vx = -rr.r(280, 340); break;
            case E_LINEBACKER: e.vx = -80; e.tx = rr.r(540, 700); break;
            case E_HOLLY: e.vx = -40; e.y = e.baseY = PF_B - e.hh - 2; break;
            case E_APIE: e.vx = -100; e.tx = rr.r(480, 680); e.stateT = rr.r(7, 10); break;
            case E_PICKUP: e.vx = -rr.r(130, 170); e.y = e.baseY = clampf(y, PF_Y + 40.0f, PF_B - 30); break;
            case E_B2: e.vx = -70; e.y = e.baseY = rr.r(PF_Y + 30.0f, PF_Y + 150.0f); e.stateT = 1.5f; break;
            case E_F22: e.vx = -400; e.shootT = rr.r(0.2f, 0.6f); break;
            case E_F35: e.vx = -420; e.tx = rr.r(520, 700); e.stateT = rr.r(3, 4.5f); break;
            case E_CHINOOK: e.vx = -70; e.tx = rr.r(480, 680); e.stateT = rr.r(8, 11); break;
            case E_SR71: e.vx = -950; e.y = e.baseY = rr.r(PF_Y + 40.0f, PF_B - 40); g_au.play(S_LASER, 0.5f, 0.6f, 0.3f); break;
            case E_CART: e.vx = -60; e.y = e.baseY = clampf(y, PF_Y + 40.0f, PF_B - 30); break;
            case E_CHICKSAND: e.vx = -130; break;
            case E_PYRAMID: e.vx = -60; e.y = e.baseY = PF_B - e.hh - 2; e.tx = rr.r(600, 680); e.stateT = 16; break;
            case E_BASS: e.vx = -rr.r(200, 260); e.vy = -rr.r(150, 300); break;
            case E_GRILL: e.vx = -55; e.y = e.baseY = clampf(y, PF_Y + 40.0f, PF_B - 30); break;
            case E_R66: e.vx = -230; e.tx = 0.5f; break;
            case E_SMORE: e.vx = -100; e.tx = rr.r(480, 680); e.stateT = rr.r(1.5f, 2.5f); break;
            case E_PBJ: e.vx = -110; break;
            case E_RANCH: e.vx = -95; e.tx = rr.r(500, 690); e.stateT = rr.r(8, 11); break;
            case E_DOGCART: e.vx = -70; e.tx = rr.r(560, 700); e.stateT = rr.r(9, 12); e.y = e.baseY = clampf(y, PF_Y + 50.0f, PF_B - 40); break;
            case E_SAM: e.vx = -75; e.tx = rr.r(500, 680); e.stateT = rr.r(9, 12); e.y = e.baseY = clampf(y, PF_Y + 50.0f, PF_B - 50); break;
        }
        if (type >= E_NEW0) initGeneric(e, y);
        if (en.size() + 1 >= en.capacity()) { static Enemy spare; spare = e; spare.dead = true; return spare; }
        en.push_back(e); return en.back();
    }
    void spawnTick() {
        float sh = tmin(2.0f, tmax(0, wave - 6) * 0.08f);   // the mix leans toward shooters as the waves climb
        struct W { int type, from; float w; }; const W TAB[] = { { E_BALLOON, 1, 2.2f }, { E_VULTURE, 2, 4 }, { E_BEE, 3, 2.6f }, { E_REDCOAT, 4, 1.6f + sh }, { E_DRONE, 5, 2.4f + sh * 0.5f }, { E_TAXMAN, 6, 1.8f }, { E_UFO, 7, 2 + sh }, { E_BLIMP, 8, 0.5f },
            { E_BURGER, 3, 2.4f }, { E_TRASH, 3, 0.9f }, { E_CLOWN, 4, 1.8f + sh * 0.5f }, { E_SCOOTER, 5, 1.2f }, { E_TLIGHT, 6, 0.7f }, { E_CAMPOLE, 7, 0.6f },
            { E_FRENCH, 5, 1.8f + sh * 0.4f }, { E_BEETLE, 6, 1.4f },
            { E_CHICKEN, 2, 1.5f }, { E_HOTDOG, 3, 1.8f }, { E_COUCH, 4, 1.4f + sh * 0.4f }, { E_JELLO, 5, 1.5f }, { E_MIL, 6, 1.3f + sh * 0.4f }, { E_SQUARE, 7, 1.0f + sh * 0.3f },
            { E_HAT, 4, 1.6f }, { E_TEA, 4, 1.4f }, { E_FRIED, 5, 1.4f + sh * 0.4f }, { E_SODA, 5, 1.5f }, { E_STOCK, 6, 1.3f }, { E_COP, 7, 1.1f + sh * 0.3f },
            { E_LONGHORN, 8, 1.2f }, { E_BULL, 9, 1.2f }, { E_BEAR, 9, 1.2f }, { E_DONKEY, 10, 1.2f + sh * 0.3f }, { E_ELEPHANT, 10, 0.8f + sh * 0.3f },
            { E_TURKEY, 3, 1.5f }, { E_PIE, 3, 1.3f }, { E_GINGER, 4, 1.4f }, { E_DOLLAR, 4, 0.9f }, { E_CRACKER, 5, 1.4f }, { E_SNOWMAN, 5, 1.3f + sh * 0.3f },
            { E_WASH, 6, 1.2f + sh * 0.3f }, { E_ASTRO, 6, 1.2f }, { E_BOTTLE, 7, 1.4f }, { E_LINCOLN, 8, 1.1f + sh * 0.3f }, { E_ROCKET, 8, 1.0f },
            { E_XTREE, 9, 0.6f }, { E_LANDER, 9, 1.0f + sh * 0.2f }, { E_BELL, 11, 0.8f + sh * 0.2f }, { E_TEDDY, 11, 1.0f }, { E_SAM, 13, 0.7f + sh * 0.2f },
            { E_SILVER, 3, 0.5f }, { E_GOLD, 5, 0.3f }, { E_BASEBALL, 3, 1.6f }, { E_FOOTBALL, 4, 1.4f }, { E_APIE, 5, 1.3f + sh * 0.3f }, { E_PITCHER, 6, 1.2f + sh * 0.3f },
            { E_PICKUP, 7, 1.1f }, { E_LINEBACKER, 8, 1.1f }, { E_HOLLY, 10, 0.4f },
            { E_CHICKSAND, 4, isSunday() ? 0.0f : 1.5f }, { E_F22, 6, 1.3f + sh * 0.3f }, { E_CART, 7, 1.0f }, { E_F35, 9, 1.1f + sh * 0.3f }, { E_CHINOOK, 10, 0.8f + sh * 0.2f }, { E_B2, 12, 0.6f + sh * 0.2f },
            { E_SMORE, 3, 1.4f }, { E_PBJ, 4, 1.4f }, { E_R66, 5, 1.3f }, { E_RANCH, 6, 1.1f + sh * 0.3f }, { E_GRILL, 7, 1.0f + sh * 0.2f }, { E_DOGCART, 9, 0.8f }, { E_PYRAMID, 11, pyramidUp() ? 0.0f : 0.25f } };
        int type = E_BALLOON;
        if (wave > 1) {   // the hand-made table plus the roster, weighted together (a newcomer gets a boost in its first wave)
            auto rw = [&](int i) { const NDef& n = NDEFS[i]; if (wave < n.wave || (n.flags & F_BONUS)) return 0.0f; return n.weight * 0.7f * (n.atk != A_NONE ? 1 + sh * 0.15f : 1); };
            float tot = 0; for (auto& w : TAB) if (wave >= w.from) tot += w.w * (w.from == wave ? 1.6f : 1); for (int i = 0; i < NNEW; i++) tot += rw(i); float r = rr.r(0, tot);
            bool got = false; for (auto& w : TAB) if (wave >= w.from) { r -= w.w * (w.from == wave ? 1.6f : 1); if (r <= 0) { type = w.type; got = true; break; } }
            if (!got) for (int i = 0; i < NNEW; i++) { r -= rw(i); if (r <= 0) { type = E_NEW0 + i; break; } } }
        if (type == E_BLIMP) { int n = 0; for (auto& e : en) if (!e.dead && e.type == E_BLIMP) n++; if (n >= 1 + wave / 12) type = E_VULTURE; }
        if (EDEFS[type].obstacle) { int n = 0; for (auto& e : en) if (!e.dead && EDEFS[e.type].obstacle) n++; if (n >= 2 + wave / 6) type = E_BURGER; }   // never a wall of them
        float y = rr.r(PF_Y + 28.0f, PF_B - 28);
        if (type == E_BEE) { int n = tmin(3 + wave / 3, 12); for (int i = 0; i < n; i++) { Enemy& e = spawn(E_BEE, clampf(y + rr.r(-40, 40), PF_Y + 15.0f, PF_B - 15)); e.x += i * 18; } toSpawn -= n / 2; }
        else if (type == E_VULTURE && wave >= 9 && rr.chance(0.4f)) { for (int i = 0; i < 3; i++) { Enemy& e = spawn(E_VULTURE, clampf(y + (i - 1) * 50.0f, PF_Y + 20.0f, PF_B - 20)); e.x += abs(i - 1) * 40; } toSpawn -= 2; }
        else if (type == E_CHICKEN && wave >= 4 && rr.chance(0.5f)) { int n = 3 + rr.i(3); for (int i = 0; i < n; i++) { Enemy& e = spawn(E_CHICKEN, clampf(y + (i & 1 ? 18.0f : -18.0f), PF_Y + 20.0f, PF_B - 20)); e.x += i * 30; e.ph = 0; } toSpawn -= n - 1; }   // a flock, flapping in step
        else if (type == E_HOTDOG && wave >= 6 && rr.chance(0.4f)) { for (int i = 0; i < 3; i++) { Enemy& e = spawn(E_HOTDOG, y); e.x += i * 50; } toSpawn -= 2; }                // a pack of wieners
        else if (type == E_BALLOON && rr.chance(wave == 1 ? 0.3f : 0.5f)) { int n = 2 + rr.i(3); for (int i = 0; i < n; i++) { Enemy& e = spawn(E_BALLOON, clampf(y + rr.r(-60, 60), PF_Y + 20.0f, PF_B - 20)); e.x += i * 30; } toSpawn -= n - 1; }
        else if (type >= E_NEW0 && (NDEFS[type - E_NEW0].flags & F_GROUP)) { int n = tmin(3 + wave / 4, 4 + rr.i(4)); for (int i = 0; i < n; i++) { Enemy& e = spawn(type, clampf(y + rr.r(-50, 50), PF_Y + 15.0f, PF_B - 15)); e.x += i * 22; } toSpawn -= n / 2; }   // a swarm
        else spawn(type, y);
        toSpawn--; if (toSpawn < 0) toSpawn = 0;
    }
    void bonusEvent() {
        float r = rr.f();
        if (r < 0.12f && wave >= 3) { spawn(E_SLEIGH, 0); popText(PF_R - 140, PF_Y + 40, "HO HO HO!", 0xffff2222u, 1.5f); g_au.play(S_HORN, 0.4f, 0.5f, 2.0f); return; }
        r -= 0.08f;
        if (r < 0.07f && wave >= 4) { bool p = wave >= 5 && rr.chance(0.5f); spawn(p ? E_PLUSH : E_RIBBON, rr.r(PF_Y + 60.0f, PF_B - 60)); popText(PF_R - 140, PF_Y + 40, p ? "STEP RIGHT UP!" : "BEST IN SHOW!", 0xff5555ffu, 1.3f); return; }
        r -= 0.07f;
        if (r < 0.08f && wave >= 4) { spawn(E_SR71, 0); shake = tmax(shake, 6.0f); popText(PF_R - 150, PF_Y + 40, "SONIC BOOM!", WHITE, 1.2f); g_au.play(S_BOOM, 0.6f, 0.5f, 0.4f); return; }
        r -= 0.06f;
        if (r < 0.1f && wave >= 2) { spawn(E_FLAG, 0); popText(PF_R - 140, PF_Y + 40, "OLD GLORY!", WHITE, 1.5f); return; }
        r -= 0.08f;
        if (r < 0.15f && wave >= 3) { spawn(E_CONST, rr.r(PF_Y + 60.0f, PF_B - 60)); popText(PF_R - 140, PF_Y + 40, "WE THE PEOPLE!", C_GOLD, 1.5f); }
        else if (r < 0.35f && wave >= 2) { spawn(E_GOLDEAGLE, 0); popText(PF_R - 120, PF_Y + 40, "GOLDEN EAGLE!", C_GOLD, 1.5f); g_au.play(S_SCREECH, 0.6f); }
        else if (r < 0.75f) spawn(E_CARRIER, rr.r(PF_Y + 80.0f, PF_B - 60));
        else { float y = rr.r(PF_Y + 60.0f, PF_B - 60); for (int i = 0; i < 6; i++) { Enemy& e = spawn(E_BALLOON, y + sinf(i * 1.3f) * 40); e.spr = SP_BALLOON_G; e.value = 40; e.x += i * 26; e.vx = -90; } }
    }

    // ---------------------------------------------------------------- shooting
    void startReload() { if (reloadT > 0 || pw[PW_MINIGUN] > 0) return; reloadBase = reloadMax = reloadT = reloadTime(); g_au.play(S_BOLT, 0.7f); reloadSnd = false; reloadTried = reloadMissed = false; }
    // quick reload: the marker sits at 50% of the normal reload. One try per reload with M2:
    // hit it and the clip is full right now, miss it and the reload gets 25% longer.
    static constexpr float QR_LO = 0.43f, QR_HI = 0.57f;
    float reloadElapsedFrac() const { return (reloadMax - reloadT) / reloadBase; }
    void tryQuickReload() {
        if (reloadT <= 0 || reloadTried) return; reloadTried = true; float p = reloadElapsedFrac();
        if (p >= QR_LO && p <= QR_HI) { reloadT = 0; ammo = magSize(); g_au.play(S_CLACK, 0.8f, 0, 1.4f); g_au.play(S_BOLT, 0.6f, 0, 1.5f); popText(px + 70, aimY - 40, "PERFECT RELOAD!", 0xff80ff80u, 1.0f); }
        else { reloadMissed = true; reloadT += reloadBase * 0.25f; reloadMax += reloadBase * 0.25f; g_au.play(S_DENY, 0.6f); popText(px + 70, aimY - 40, "JAMMED!", 0xffff6060u, 1.0f); }
    }
    Bullet* addBullet(float x, float y, float ang, float speed, int kind, float d) {
        if (bl.size() + 1 >= bl.capacity()) return 0;
        Bullet b; memset(&b, 0, sizeof b); b.x = x; b.y = y; b.vx = cosf(ang) * speed; b.vy = sinf(ang) * speed; b.kind = kind; b.dmg = d; b.life = 2.0f;
        b.pierce = lv[U_PIERCE]; b.bounce = lv[U_BOUNCE]; b.splash = lv[U_BOOM] ? 14.0f + 8 * lv[U_BOOM] : 0; b.homing = lv[U_HOMING] * 2.2f;
        if (pw[PW_FIREWORKS] > 0 && kind == 0) { b.kind = 1; b.splash = tmax(b.splash, 30.0f); }
        bl.push_back(b); return &bl.back();
    }
    // ---------------------------------------------------------------- the funky guns
    float gadT[U_COUNT]; float gadAng; int sixLeft; float sixT;
    Bullet* gadBullet(float x, float y, float ang, float speed, int kind, float d) {
        Bullet* b = addBullet(x, y, ang, speed, kind, d); if (!b) return 0; b->homing = 0; b->splash = 0; b->bounce = 0; b->pierce = 0; return b; }
    float gadEvery(int u, float base, float k = 0.86f) const { return base * powf(k, (float)(lv[u] - 1)); }
    void crackerPop(Bullet& b) {
        int n = 8 + 2 * lv[U_CRACKER]; float d = b.dmg * 0.6f, x = b.x, y = b.y, a0 = rr.r(0, 1);
        for (int i = 0; i < n; i++) { Bullet* s = gadBullet(x, y, a0 + i * 6.283f / n, 380, 4, d); if (!s) break; s->life = 0.32f; s->pierce = 1; }
        part(P_RING, x, y, 0, 0, 0.25f, 0xffffff44u, 16); g_au.play(S_POP, 0.35f, 0.3f, rr.r(1.6f, 2.0f), 0.05f);
    }
    void crackerBlast(Enemy& e) {   // a firecracker going off hurts everything around it (that's the point of shooting it early)
        float r = 80, d = tmax(10.0f, e.maxhp * 3);
        for (auto& o : en) if (&o != &e && !o.dead && EDEFS[o.type].hostile && fabsf(o.x - e.x) < r && fabsf(o.y - e.y) < r) damageEnemy(o, d);
        fireworkBurst(e.x, e.y, 26); puff(e.x, e.y, 6, 20); shake = tmax(shake, 5.0f); g_au.play(S_BOOM, 0.6f, 0.4f, 1.3f, 0.05f);
    }
    void boomAt(Bullet& b, float r) { explode(b.x, b.y, r, b.dmg, 0); fireworkBurst(b.x, b.y, r * 0.5f); puff(b.x, b.y, 4, r * 0.4f); b.dead = true; }
    void updateGadgets(float dt) {
        float d = dmg(), mx = muzzleX(), my = aimY, cx = px + 52, cy = aimY + 6;
        auto tick = [&](int u, float every) { if (!lv[u]) return false; gadT[u] -= dt; if (gadT[u] > 0) return false; gadT[u] += every; if (gadT[u] < 0) gadT[u] = every; return true; };
        if (tick(U_SINE, gadEvery(U_SINE, 0.5f))) for (int i = 0; i < 2; i++) { Bullet* b = gadBullet(mx, my, 0, 640, K_SINE, d); if (b) { b->par = i * PI; b->pierce = lv[U_SINE] / 2; } }
        if (tick(U_ZIGZAG, gadEvery(U_ZIGZAG, 0.45f))) { int n = 1 + lv[U_ZIGZAG] / 2; for (int i = 0; i < n; i++) { Bullet* b = gadBullet(mx, my + (i - (n - 1) * 0.5f) * 10, 0, 600, K_ZIG, d); if (b) { b->par = i & 1 ? -1.0f : 1.0f; b->pierce = 1; } } }
        if (tick(U_FRISBEE, gadEvery(U_FRISBEE, 1.6f))) { int n = lv[U_FRISBEE] >= 4 ? 2 : 1; for (int i = 0; i < n; i++) { Bullet* b = gadBullet(mx, my, 0, 760, K_FRIS, d * 1.5f); if (b) { b->par = i ? 1.0f : -1.0f; b->pierce = 9999; b->life = 4; } } g_au.play(S_PEW, 0.25f, -0.5f, 0.6f); }
        if (tick(U_SPIRAL, gadEvery(U_SPIRAL, 0.09f, 0.9f))) { int n = 1 + lv[U_SPIRAL] / 3; for (int i = 0; i < n; i++) { gadAng += 0.55f; Bullet* b = gadBullet(cx, cy, gadAng + i * 6.283f / n, 380, K_SPIRAL, d * 0.8f); if (b) b->life = 1.1f; } }
        if (lv[U_ORBIT]) {   // the orbiters are permanent: top them up, then park each one on its slot of the circle
            int want = 1 + lv[U_ORBIT], have = 0; for (auto& b : bl) if (!b.dead && b.kind == K_ORBIT) have++;
            for (; have < want; have++) { Bullet* b = gadBullet(cx, cy, 0, 0, K_ORBIT, d * 1.2f); if (!b) break; b->pierce = 1 << 30; b->bounce = 1 << 30; b->life = 1e9f; }
            gadAng += 0; float base = (float)t * 3.4f; int i = 0;
            for (auto& b : bl) if (!b.dead && b.kind == K_ORBIT) { float a = base + i * 6.283f / want; b.ang = cx + cosf(a) * 60; b.par = cy + sinf(a) * 60; b.dmg = d * 1.2f; i++; }
        }
        if (tick(U_PINBALL, gadEvery(U_PINBALL, 2.2f))) { int n = lv[U_PINBALL] >= 4 ? 2 : 1; for (int i = 0; i < n; i++) { Bullet* b = gadBullet(mx, my, rr.r(-0.7f, 0.7f), 540, K_PIN, d * 1.5f); if (b) { b->pierce = 1 << 30; b->bounce = 1 << 30; b->life = 5; } } g_au.play(S_CLACK, 0.3f, -0.5f, 1.8f); }
        if (tick(U_CRACKER, gadEvery(U_CRACKER, 1.3f))) { Bullet* b = gadBullet(mx, my, rr.r(-0.08f, 0.08f), 520, K_CRACK, d); if (b) b->life = 2; }
        if (tick(U_MORTAR, gadEvery(U_MORTAR, 1.5f))) { Bullet* b = gadBullet(mx - 10, my - 10, 0, 0, K_DOG, d * 2); if (b) { b->vx = rr.r(300, 460); b->vy = -rr.r(300, 420); b->bounce = 1; b->splash = 30.0f + 6 * lv[U_MORTAR]; b->life = 4; } g_au.play(S_PEW, 0.3f, -0.5f, 0.4f); }
        if (tick(U_AIRRAID, gadEvery(U_AIRRAID, 1.4f))) { int n = 2 + lv[U_AIRRAID]; for (int i = 0; i < n; i++) { Bullet* b = gadBullet(rr.r(260, PF_R - 20), PF_Y + 4.0f - i * 14, 0, 0, K_RAID, d * 2); if (b) { b->vx = -60; b->vy = 240; b->bounce = 1; b->splash = 26; b->life = 4; } } g_au.play(S_LASER, 0.25f, 0, 0.3f); }
        // the guns
        if (tick(U_SHOTGUN, gadEvery(U_SHOTGUN, 1.1f))) { int n = 6 + 2 * lv[U_SHOTGUN]; for (int i = 0; i < n; i++) { Bullet* b = gadBullet(mx, my, rr.r(-0.32f, 0.32f), rr.r(600, 820), K_SHOT, d * 0.8f); if (b) b->life = 0.5f; } g_au.play(S_RIFLE, 0.4f, -0.6f, 0.7f); part(P_PUFF, mx + 8, my, 60, -10, 0.4f, 0xffd0d0d0u, 7); }
        if (tick(U_SIXGUN, gadEvery(U_SIXGUN, 1.6f))) { sixLeft = 6; sixT = 0; }
        if (sixLeft > 0) { sixT -= dt; if (sixT <= 0) { float a = -0.28f + (6 - sixLeft) * 0.112f; for (int k = 0; k < 1 + lv[U_SIXGUN] / 3; k++) gadBullet(mx, my, a + k * 0.03f, 1000, 0, d * 1.2f); sixLeft--; sixT = 0.06f; g_au.play(S_RIFLE, 0.25f, -0.6f, 1.3f, 0.05f); } }
        if (tick(U_LASER, gadEvery(U_LASER, 1.4f))) { Bullet* b = gadBullet(mx, my, 0, 2600, K_LASER, d * 2.5f); if (b) { b->pierce = 1 << 20; b->life = 0.5f; } g_au.play(S_LASER, 0.35f, -0.5f, 1.6f); }
        if (tick(U_GATLING, gadEvery(U_GATLING, 0.08f, 0.9f))) { float a = sinf((float)t * 3) * 0.35f; gadBullet(mx, my + (((int)(t * 30)) & 1 ? 3.0f : -3.0f), a, 950, 3, d * 0.6f); }
        if (tick(U_BAZOOKA, gadEvery(U_BAZOOKA, 2.4f))) { Bullet* b = gadBullet(mx, my, 0, 430, 2, d * 4); if (b) { b->splash = 50.0f + 8 * lv[U_BAZOOKA]; b->life = 3; } g_au.play(S_BOOM, 0.3f, -0.6f, 1.8f); part(P_PUFF, px + 10, my, -80, -10, 0.5f, 0xffd0d0d0u, 9); }
        if (tick(U_CANDLE, gadEvery(U_CANDLE, 0.35f, 0.9f))) { Bullet* b = gadBullet(mx, my, -0.38f + rr.r(-0.06f, 0.06f), 540, K_CANDLE, d * 1.2f); if (b) { b->splash = 18; b->par = (float)rr.i(4); b->life = 3; } g_au.play(S_FIREWORK, 0.2f, -0.5f, 1.6f, 0.1f); }
    }
    // per-kind flight paths: they all work by steering the velocity, so the normal stepping/collision code still applies
    void moveFunky(Bullet& b, float dt) {
        b.t += dt;
        switch (b.kind) {
            case K_SINE: { const float A = 30, W = 12; b.vy = A * W * cosf(W * b.t + b.par); break; }
            case K_ZIG: b.vy = ((((int)((b.t + 0.07f) / 0.14f)) & 1) ? 1 : -1) * 380 * b.par; break;
            case K_FRIS: { float ovx = b.vx; b.vx -= 700 * dt; b.vy = b.par * 260 * sinf(b.t * 2.9f); if (ovx > 0 && b.vx <= 0) b.nhit = 0;   // on the way back it can hit them all again
                if (b.vx < 0 && b.x < px + 40) b.dead = true; break; }
            case K_SPIRAL: { float a = atan2f(b.vy, b.vx) + 1.5f * dt, s = sqrtf(b.vx * b.vx + b.vy * b.vy); b.vx = cosf(a) * s; b.vy = sinf(a) * s; break; }
            case K_ORBIT: b.vx = (b.ang - b.x) / tmax(dt, 1e-4f); b.vy = (b.par - b.y) / tmax(dt, 1e-4f); b.life = 1e9f;
                b.rehit -= dt; if (b.rehit <= 0) { b.nhit = 0; b.rehit = 0.3f; } break;
            case K_PIN: b.rehit -= dt; if (b.rehit <= 0) { b.nhit = 0; b.rehit = 0.4f; } break;
            case K_CRACK: if (b.t > 0.35f) { crackerPop(b); b.dead = true; } break;
            case K_DOG: b.vy += 700 * dt; if (b.bounce == 0) boomAt(b, b.splash); break;
            case K_RAID: b.vy += 500 * dt; if (b.bounce == 0) boomAt(b, b.splash); break;
            case K_CANDLE: b.vy += 420 * dt; break;
        }
    }
    void fire() {
        int n = pellets(); float mx = muzzleX(), my = aimY; float spread = n > 1 ? tmin(0.075f, 0.9f / n) : 0;
        for (int i = 0; i < n; i++) addBullet(mx, my + (n > 1 ? rr.r(-1.5f, 1.5f) : 0), (i - (n - 1) * 0.5f) * spread + rr.r(-0.01f, 0.01f), 950, 0, dmg());
        bool mini = pw[PW_MINIGUN] > 0; if (!mini) ammo--;
        fireCd = fireInterval(); shootAnim = 0.12f; g_au.play(mini ? S_PEW : S_RIFLE, mini ? 0.35f : 0.55f, -0.6f, rr.r(0.95f, 1.08f), mini ? 0.035f : 0.02f);
        part(P_SHELL, px + g_cap.waistX + 8, aimY + 6, rr.r(-60, -20), rr.r(-180, -120), 0.7f, 0, 0);
        part(P_PUFF, mx + 6, my, rr.r(20, 60), rr.r(-20, 5), 0.3f, 0xffd0d0d0u, 4);
        if (!mini && ammo <= 0) startReload();
    }
    void updateShooting(float dt, bool held, bool pressed) {
        if (pressed) pressBuf = 0.18f; else pressBuf -= dt;
        if (reloadT > 0) { if (pw[PW_MINIGUN] > 0) reloadT = 0;
            else { reloadT -= dt; if (!reloadSnd && reloadT < reloadMax * 0.35f) { g_au.play(S_CLACK, 0.6f); reloadSnd = true; } if (reloadT <= 0) { reloadT = 0; ammo = magSize(); g_au.play(S_BOLT, 0.5f, 0, 1.3f); } return; } }
        bool want = held || pressBuf > 0;   // full auto is standard issue: hold the button
        if (!want || fireCd > 0) return;
        if (ammo <= 0 && pw[PW_MINIGUN] <= 0) { startReload(); return; }
        pressBuf = 0; fire();
    }

    // ---------------------------------------------------------------- damage
    void hurtPlayer(const char* why) {
        if (state != ST_PLAY || invul > 0) return;
        if (shieldHits > 0) { shieldHits--; invul = 0.5f; g_au.play(S_CLACK, 0.8f, 0, 0.6f); popText(px + 40, py, "BLOCKED!", 0xff80c0ffu); if (!shieldHits) pw[PW_SHIELD] = 0; return; }
        feathers--; invul = 1.4f; shake = tmax(shake, 8.0f); flashT = 0.15f; flashCol = 0xffff2020u; g_au.play(S_HURT, 0.9f); streak = 0;
        for (int i = 0; i < 6; i++) part(P_FEATH, px + 40, py + 40, rr.r(-80, 80), rr.r(-160, -40), 1.4f, WHITE);
        if (g_test) LOG("  hurt: %s, wave %d, feathers left %d", why, wave, feathers);
        if (feathers <= 0) { feathers = 0; state = ST_DEAD; dieT = 0; g_au.play(S_DIE, 0.9f); g_au.musicK = 0; reloadT = 0; }
    }
    void killEnemy(Enemy& e) {
        if (e.dead) return; e.dead = true; kills++; streak++; streakT = 2.2f; bestStreak = tmax(bestStreak, streak);
        float k = comboMul() * cashMul() * waveCashK(); long long val = (long long)(e.value * k); gainXp((long long)(e.value * comboMul() * waveCashK() * 1.5f + 0.5f)); int nc = clampi((int)e.value / 5, 1, 14);
        for (int i = 0; i < nc; i++) { Pickup p; memset(&p, 0, sizeof p); p.kind = PK_COIN; p.x = e.x + rr.r(-e.hw, e.hw) * 0.5f; p.y = e.y + rr.r(-e.hh, e.hh) * 0.5f; p.vx = rr.r(-140, 140); p.vy = rr.r(-220, -40); p.value = tmax(1LL, val / nc); if (pk.size() < 700) pk.push_back(p); else cash += p.value, score += p.value; }
        switch (e.type) {
            case E_BALLOON: case E_CARRIER: { u32 c = g_spr[e.spr].f[0].at(13, 14); burst(e.x, e.y, 14, c ? c : C_RED, 180, P_CONF, 0.5f); g_au.play(S_POP, 0.6f, 0, rr.r(0.9f, 1.2f)); break; }
            case E_VULTURE: case E_GOLDEAGLE: for (int i = 0; i < 8; i++) part(P_FEATH, e.x, e.y, rr.r(-120, 120), rr.r(-160, 20), 1.2f, e.type == E_GOLDEAGLE ? C_GOLD : 0xff3c2a20u); g_au.play(S_HIT, 0.7f, 0, 0.7f); break;
            case E_BEE: burst(e.x, e.y, 6, 0xfff0d020u, 120); g_au.play(S_POP, 0.35f, 0, 1.8f); break;
            case E_BURGER: burst(e.x, e.y, 8, 0xffaa5500u, 160, P_CONF, 0.6f); burst(e.x, e.y, 6, 0xff33ff22u, 140, P_CONF, 0.6f); burst(e.x, e.y, 4, 0xffffbb22u, 120, P_CONF, 0.6f); g_au.play(S_POP, 0.5f, 0, 0.7f); break;
            case E_CLOWN: burst(e.x, e.y, 22, 0xffff2222u, 200, P_CONF, 0.8f); burst(e.x, e.y, 12, 0xff33ffffu, 180, P_CONF, 0.8f); g_au.play(S_HORN, 0.45f, 0.4f, 2.6f, 0.1f); break;
            case E_FRENCH: burst(e.x, e.y, 10, 0xff0000bbu, 160, P_CONF, 0.6f); burst(e.x, e.y, 10, WHITE, 160, P_CONF, 0.6f); burst(e.x, e.y - 20, 4, BLACK, 90, P_CONF, 0.9f); g_au.play(S_HIT, 0.6f, 0.3f, 1.2f); popText(e.x, e.y - 40, "SACRE BLEU!", WHITE, 1.0f); break;
            case E_HOTDOG: burst(e.x, e.y, 8, 0xffaa5500u, 150, P_CONF, 0.6f); burst(e.x, e.y, 8, 0xffffff44u, 150, P_CONF, 0.6f); g_au.play(S_POP, 0.45f, 0, 1.4f); if (rr.chance(0.3f)) popText(e.x, e.y - 20, "RELISH IT!", 0xffffff44u, 0.9f); break;
            case E_COUCH: puff(e.x, e.y, 8, 20); burst(e.x, e.y, 14, 0xffaa0000u, 180, P_CONF, 0.7f); burst(e.x, e.y, 8, 0xffaa5500u, 160, P_CONF, 0.7f); g_au.play(S_BOOM, 0.4f, 0.4f, 1.2f, 0.05f); popText(e.x, e.y - 30, "MASHED!", WHITE, 1.0f); break;
            case E_JELLO: burst(e.x, e.y, e.state ? 8 : 16, 0xff33ff22u, 170, P_CONF, 0.6f); burst(e.x, e.y, 4, 0xffaa0000u, 120, P_CONF, 0.6f); g_au.play(S_POP, 0.5f, 0, e.state ? 1.6f : 0.6f);
                if (!e.state) { popText(e.x, e.y - 26, "THERE'S ALWAYS ROOM!", 0xff33ff22u, 1.0f);   // a big one wobbles apart into two little ones
                    for (int i = 0; i < 2; i++) { float x = e.x, y = e.y + (i ? 14.0f : -14.0f), hp = e.maxhp * 0.4f; Enemy& j = spawn(E_JELLO, y); j.x = x; j.state = 1; j.hw = 10; j.hh = 9; j.hp = j.maxhp = hp; j.value = 10; j.vx = -rr.r(100, 130); } }
                break;
            case E_SQUARE: burst(e.x, e.y, 16, 0xff555555u, 170, P_CONF, 0.7f); burst(e.x, e.y, 6, WHITE, 140, P_CONF, 0.7f); g_au.play(S_CLACK, 0.6f, 0.4f, 0.8f); popText(e.x, e.y - 36, "BACK TO SQUARE ONE", WHITE, 1.1f); break;
            case E_MIL: burst(e.x, e.y, 14, 0xff5555ffu, 170, P_CONF, 0.7f); burst(e.x, e.y - 20, 6, 0xffaaaaaau, 120, P_CONF, 0.8f); g_au.play(S_HIT, 0.6f, 0.3f, 1.5f); popText(e.x, e.y - 40, "TAKE HER, PLEASE!", WHITE, 1.1f); break;
            case E_CHICKEN: for (int i = 0; i < 6; i++) part(P_FEATH, e.x, e.y, rr.r(-120, 120), rr.r(-160, 20), 1.0f, 0xffffff44u); g_au.play(S_HORN, 0.3f, 0.4f, 3.2f, 0.15f); if (rr.chance(0.25f)) popText(e.x, e.y - 20, "WHY'D IT CROSS?", WHITE, 0.9f); break;
            case E_HAT: burst(e.x, e.y, 10, 0xffaa5500u, 150, P_CONF, 0.6f); g_au.play(S_POP, 0.4f, 0, 0.9f); if (rr.chance(0.3f)) popText(e.x, e.y - 16, "YEEHAW!", WHITE, 0.9f); break;
            case E_TEA: burst(e.x, e.y, 10, 0xffaa5500u, 160, P_CONF, 0.6f); burst(e.x, e.y, 8, WHITE, 140, P_CONF, 0.6f); g_au.play(S_POP, 0.5f, 0, 1.3f); if (rr.chance(0.4f)) popText(e.x, e.y - 24, "BLESS YOUR HEART", 0xffffee99u, 1.0f); break;
            case E_SODA: for (int i = 0; i < 18; i++) part(P_DOT, e.x, e.y - 10, rr.r(-160, 160), rr.r(-320, -60), 0.7f, i & 1 ? 0xffaa0000u : WHITE); g_au.play(S_POP, 0.6f, 0, 0.6f); popText(e.x, e.y - 26, "FIZZ!", WHITE, 0.8f); break;
            case E_FRIED: burst(e.x, e.y, 12, 0xffaa5500u, 170, P_CONF, 0.7f); burst(e.x, e.y, 10, 0xffaa0000u, 150, P_CONF, 0.7f); burst(e.x, e.y, 6, WHITE, 150, P_CONF, 0.7f); g_au.play(S_HIT, 0.5f, 0.3f, 1.0f); popText(e.x, e.y - 28, "FINGER LICKIN'", WHITE, 1.0f); break;
            case E_STOCK: burst(e.x, e.y, 14, 0xff33ff22u, 170, P_CONF, 0.7f); burst(e.x, e.y, 10, 0xffaa0000u, 170, P_CONF, 0.7f); g_au.play(S_CASH, 0.4f, 0.3f, 0.7f); popText(e.x, e.y - 26, rr.chance(0.5f) ? "SELL! SELL!" : "MARKET CRASH!", 0xffff6060u, 1.1f); break;
            case E_DONKEY: puff(e.x, e.y, 6, 14); burst(e.x, e.y, 12, 0xff0000bbu, 170, P_CONF, 0.7f); burst(e.x, e.y, 8, WHITE, 150, P_CONF, 0.7f); g_au.play(S_HORN, 0.35f, 0.3f, 1.8f, 0.1f); popText(e.x, e.y - 30, "HEE-HAW!", WHITE, 1.0f); break;
            case E_ELEPHANT: puff(e.x, e.y, 10, 24); burst(e.x, e.y, 14, 0xffaa0000u, 190, P_CONF, 0.8f); burst(e.x, e.y, 10, WHITE, 170, P_CONF, 0.8f); g_au.play(S_HORN, 0.6f, 0.3f, 0.7f); popText(e.x, e.y - 36, "PFFRRRT!", WHITE, 1.1f); shake = tmax(shake, 6.0f); break;
            case E_WASH: case E_LINCOLN: case E_TEDDY: case E_SAM: { static const char* Q[4] = { "I CANNOT TELL A LIE!", "FOUR SCORE AND... OW", "BULLY... ugh", "UNCLE SAM WANTS OUT" };
                int k = e.type == E_WASH ? 0 : e.type == E_LINCOLN ? 1 : e.type == E_TEDDY ? 2 : 3;
                burst(e.x, e.y, 12, 0xff0000bbu, 180, P_CONF, 0.8f); burst(e.x, e.y, 10, WHITE, 170, P_CONF, 0.8f); burst(e.x, e.y, 8, 0xffaa0000u, 160, P_CONF, 0.8f);
                g_au.play(S_HIT, 0.6f, 0.3f, 0.9f); popText(e.x, e.y - 40, Q[k], WHITE, 1.2f); break; }
            case E_DOLLAR: for (int i = 0; i < 16; i++) part(P_CONF, e.x, e.y, rr.r(-160, 160), rr.r(-200, 40), 0.9f, i & 1 ? 0xff33ff22u : 0xff005500u); g_au.play(S_CASH, 0.7f); dropPickup(e.x, e.y, PK_BAG, 0); popText(e.x, e.y - 20, "CHA-CHING!", 0xff33ff22u, 1.0f); break;
            case E_TURKEY: for (int i = 0; i < 8; i++) part(P_FEATH, e.x, e.y, rr.r(-140, 140), rr.r(-180, 20), 1.2f, i & 1 ? 0xffaa5500u : 0xffff7722u); g_au.play(S_HIT, 0.5f, 0, 1.4f); popText(e.x, e.y - 24, "DINNER'S SERVED", WHITE, 1.0f); break;
            case E_PIE: case E_GINGER: burst(e.x, e.y, 12, e.type == E_PIE ? 0xffff7722u : 0xffaa5500u, 160, P_CONF, 0.6f); burst(e.x, e.y, 6, WHITE, 140, P_CONF, 0.6f); g_au.play(S_POP, 0.5f, 0, 1.1f); break;
            case E_SNOWMAN: burst(e.x, e.y, 22, WHITE, 190, P_CONF, 0.8f); burst(e.x, e.y, 4, 0xffff7722u, 120, P_CONF, 0.8f); g_au.play(S_POP, 0.5f, 0, 0.7f); popText(e.x, e.y - 30, "MELTED!", WHITE, 1.0f); break;
            case E_SLEIGH: fireworkBurst(e.x, e.y, 26); burst(e.x, e.y, 20, 0xffaa0000u, 200, P_CONF, 0.9f); burst(e.x, e.y, 14, 0xff33ff22u, 190, P_CONF, 0.9f); g_au.play(S_POWER, 0.7f); popText(e.x, e.y - 24, "PRESENTS!", 0xffff2222u, 1.4f); break;
            case E_CRACKER: crackerBlast(e); break;
            case E_B2: case E_F22: case E_F35: case E_CHINOOK: case E_SR71: for (int i = 0; i < 3; i++) fireworkBurst(e.x + rr.r(-e.hw, e.hw) * 0.6f, e.y + rr.r(-8, 8), 20); puff(e.x, e.y, 10, e.hw * 0.5f);
                g_au.play(S_BOOM, 0.7f, 0.4f, 0.7f); shake = tmax(shake, e.type == E_B2 || e.type == E_CHINOOK ? 10.0f : 5.0f);
                popText(e.x, e.y - 24, e.type == E_SR71 ? "MACH 3 KILL!" : e.type == E_B2 ? "STEALTH THIS!" : e.type == E_CHINOOK ? "CHOPPED!" : "SPLASH ONE!", e.type == E_SR71 ? C_GOLD : WHITE, 1.2f); break;
            case E_PYRAMID: for (int i = 0; i < 8; i++) fireworkBurst(e.x + rr.r(-60, 60), e.y + rr.r(-40, 30), 24); for (int i = 0; i < 30; i++) part(P_CONF, e.x + rr.r(-60, 60), e.y + rr.r(-40, 40), rr.r(-220, 220), rr.r(-260, 40), 1.0f, i & 1 ? 0xff33ffffu : WHITE);
                puff(e.x, e.y, 20, 60); g_au.play(S_BOOM, 1.0f, 0.4f, 0.5f); shake = tmax(shake, 14.0f); popText(e.x, e.y - 70, "CLEARANCE SALE!", C_GOLD, 1.8f); break;
            case E_BASS: burst(e.x, e.y, 8, 0xff00aa00u, 150, P_CONF, 0.5f); g_au.play(S_POP, 0.4f, 0, 1.3f); if (rr.chance(0.25f)) popText(e.x, e.y - 14, rr.chance(0.5f) ? "CATCH & RELEASE!" : "LUNKER!", WHITE, 0.8f); break;
            case E_GRILL: puff(e.x, e.y, 12, 26); burst(e.x, e.y, 14, 0xff550000u, 200, P_CONF, 0.8f); burst(e.x, e.y, 8, 0xffff7722u, 180, P_SPARK, 0.6f); g_au.play(S_BOOM, 0.6f, 0.4f, 0.9f); popText(e.x, e.y - 34, "WELL DONE!", WHITE, 1.1f); break;
            case E_R66: burst(e.x, e.y, 14, WHITE, 180, P_CONF, 0.7f); burst(e.x, e.y, 6, BLACK, 160, P_CONF, 0.7f); g_au.play(S_CLACK, 0.6f, 0.3f, 1.0f); popText(e.x, e.y - 22, "GET YOUR KICKS!", WHITE, 1.0f); break;
            case E_SMORE: burst(e.x, e.y, 10, WHITE, 150, P_CONF, 0.6f); burst(e.x, e.y, 6, 0xffaa5500u, 150, P_CONF, 0.6f); g_au.play(S_POP, 0.5f, 0, 1.1f); popText(e.x, e.y - 26, "SOME MORE!", WHITE, 1.0f); break;
            case E_PBJ: burst(e.x, e.y, 10, 0xffaa5500u, 160, P_CONF, 0.6f); burst(e.x, e.y, 8, 0xff550000u, 150, P_CONF, 0.6f); g_au.play(S_POP, 0.5f, 0, 0.9f); popText(e.x, e.y - 20, "CRUSTS OFF!", WHITE, 1.0f); break;
            case E_RANCH: burst(e.x, e.y, 16, WHITE, 200, P_CONF, 0.7f); g_au.play(S_POP, 0.6f, 0, 0.7f); popText(e.x, e.y - 30, "DRESSED DOWN!", WHITE, 1.0f); break;
            case E_DOGCART: puff(e.x, e.y, 12, 30); burst(e.x, e.y, 14, 0xffaa0000u, 200, P_CONF, 0.8f); burst(e.x, e.y, 10, 0xffffff44u, 200, P_CONF, 0.8f); g_au.play(S_BOOM, 0.6f, 0.4f, 0.9f); popText(e.x, e.y - 40, "EVERYTHING ON IT!", WHITE, 1.1f); break;
            case E_CART: burst(e.x, e.y, 16, WHITE, 200, P_CONF, 0.8f); burst(e.x, e.y, 10, 0xffaa0000u, 180, P_CONF, 0.8f); g_au.play(S_CLACK, 0.7f, 0.4f, 0.6f); popText(e.x, e.y - 30, "$1.50 HOT DOG COMBO!", C_GOLD, 1.2f); break;
            case E_CHICKSAND: burst(e.x, e.y, 12, 0xffffbb22u, 170, P_CONF, 0.7f); burst(e.x, e.y, 6, 0xff00aa00u, 140, P_CONF, 0.7f); g_au.play(S_POP, 0.5f, 0, 1.0f); popText(e.x, e.y - 22, "MY PLEASURE!", WHITE, 1.0f); break;
            case E_GOLD: case E_SILVER: { u32 c = e.type == E_GOLD ? 0xffffbb22u : 0xffaaaaaau; for (int i = 0; i < 20; i++) part(P_SPARK, e.x, e.y, rr.r(-200, 200), rr.r(-220, 80), 0.8f, i & 1 ? c : WHITE);
                g_au.play(S_CASH, 0.8f); popText(e.x, e.y - 20, e.type == E_GOLD ? "STRUCK GOLD!" : "HI-YO SILVER!", c, 1.3f); break; }
            case E_FLAG: fireworkBurst(e.x, e.y, 30); fireworkBurst(e.x + 20, e.y - 10, 24); g_au.play(S_POWER, 0.8f); popText(e.x, e.y - 30, "LAND OF THE FREE!", WHITE, 1.5f);
                pw[PW_SHIELD] = tmax(pw[PW_SHIELD], PW_DUR[PW_SHIELD]); shieldHits = tmax(shieldHits, 3); break;
            case E_BASEBALL: case E_FOOTBALL: burst(e.x, e.y, 10, e.type == E_BASEBALL ? WHITE : 0xffaa5500u, 160, P_CONF, 0.6f); g_au.play(S_CLACK, 0.6f, 0, 1.4f); if (rr.chance(0.3f)) popText(e.x, e.y - 16, e.type == E_BASEBALL ? "HOME RUN!" : "INTERCEPTED!", WHITE, 0.9f); break;
            case E_PITCHER: case E_LINEBACKER: burst(e.x, e.y, 12, e.type == E_PITCHER ? WHITE : 0xffaa0000u, 180, P_CONF, 0.8f); burst(e.x, e.y, 8, 0xff0000bbu, 170, P_CONF, 0.8f); g_au.play(S_HIT, 0.6f, 0.3f, 0.9f);
                popText(e.x, e.y - 36, e.type == E_PITCHER ? "YER OUT!" : "TOUCHDOWN!", WHITE, 1.1f); break;
            case E_APIE: burst(e.x, e.y, 12, 0xffaa5500u, 170, P_CONF, 0.7f); burst(e.x, e.y, 8, 0xffaa0000u, 150, P_CONF, 0.7f); g_au.play(S_POP, 0.5f, 0, 0.8f); popText(e.x, e.y - 22, "AS AMERICAN AS...", WHITE, 1.0f); break;
            case E_PICKUP: puff(e.x, e.y, 12, 26); burst(e.x, e.y, 18, 0xffaa0000u, 220, P_CONF, 0.8f); g_au.play(S_BOOM, 0.7f, 0.4f, 0.8f); shake = tmax(shake, 6.0f); popText(e.x, e.y - 30, "TOTALED!", WHITE, 1.0f); break;
            case E_HOLLY: puff(e.x, e.y, 16, 40); for (int i = 0; i < 5; i++) fireworkBurst(e.x + rr.r(-90, 90), e.y - 10, 20); g_au.play(S_BOOM, 0.8f, 0.4f, 0.7f); shake = tmax(shake, 10.0f); popText(e.x, e.y - 40, "THAT'S A WRAP!", C_GOLD, 1.4f); break;
            case E_BOTTLE: fireworkBurst(e.x, e.y, 22); break;
            case E_CONST: burst(e.x, e.y, 20, 0xffffee99u, 200, P_CONF, 0.9f); fireworkBurst(e.x, e.y, 24); g_au.play(S_POWER, 0.7f); popText(e.x, e.y - 34, "AMENDED!", C_GOLD, 1.4f); break;
            case E_TRASH: case E_CAMPOLE: case E_TLIGHT: puff(e.x, e.y, 10, e.hw); burst(e.x, e.y, 14, 0xffaaaaaau, 220, P_CONF, 0.6f); g_au.play(S_CLACK, 0.7f, 0.4f, 0.5f); g_au.play(S_BOOM, 0.4f, 0.4f, 1.3f, 0.05f); shake = tmax(shake, 3.0f); break;
#define X(ID, ...) case E_##ID:
            ROSTER(X)
#undef X
                genericKill(e); break;
            case E_MOTHER: case E_KING: for (int i = 0; i < 14; i++) fireworkBurst(e.x + rr.r(-90, 90), e.y + rr.r(-60, 60), rr.r(20, 40)); puff(e.x, e.y, 40, 60); shake = 20; flashT = 0.5f; flashCol = WHITE; g_au.play(S_BOOM, 1, 0, 0.6f, 0); break;
            default: puff(e.x, e.y, 8 + (int)e.hw / 4, e.hw * 0.5f); burst(e.x, e.y, 16, 0xffffa020u, 260); g_au.play(S_BOOM, 0.55f, 0.4f, rr.r(1.0f, 1.4f), 0.05f); shake = tmax(shake, e.type == E_BLIMP ? 10.0f : 3.0f); break;
        }
        if (val >= 30) { char b[24]; snprintf(b, sizeof b, "$%lld", val); popText(e.x, e.y - e.hh, b, C_GOLD); }
        // drops
        float r = rr.f();
        if (e.type == E_CARRIER) dropPickup(e.x, e.y, PK_POWER, rr.i(PW_COUNT));
        else if (e.type == E_SR71) { dropPickup(e.x + 120, e.y, PK_POWER, rr.i(PW_COUNT)); dropPickup(e.x + 150, e.y, PK_BAG, 0); }   // drops land behind it: it's already gone
        else if (e.type == E_CART || e.type == E_DOGCART) dropPickup(e.x, e.y, PK_BAG, 0);
        else if (e.type == E_PYRAMID) { for (int i = 0; i < 3; i++) dropPickup(e.x + (i - 1) * 30.0f, e.y - 20, PK_BAG, 0); dropPickup(e.x, e.y - 50, PK_POWER, rr.i(PW_COUNT)); }
        else if (e.type == E_GOLD) { for (int i = 0; i < 3; i++) dropPickup(e.x + (i - 1) * 24.0f, e.y, PK_BAG, 0); }
        else if (e.type == E_SILVER) dropPickup(e.x, e.y, PK_BAG, 0);
        else if (e.type == E_FLAG) dropPickup(e.x, e.y, PK_POWER, rr.i(PW_COUNT));
        else if (e.type >= E_NEW0 && (NDEFS[e.type - E_NEW0].flags & F_BAG)) dropPickup(e.x, e.y, PK_BAG, 0);
        else if (e.type == E_SLEIGH) { for (int i = 0; i < 2; i++) dropPickup(e.x + i * 30, e.y, PK_POWER, rr.i(PW_COUNT)); dropPickup(e.x - 30, e.y, PK_BAG, 0); }
        else if (e.type == E_TURKEY && r < 0.2f && feathers < maxFeathers()) dropPickup(e.x, e.y, PK_FEATHER, 0);
        else if (e.type == E_CONST) { dropPickup(e.x, e.y, PK_POWER, rr.i(PW_COUNT)); dropPickup(e.x + 20, e.y, PK_FEATHER, 0); dropPickup(e.x - 20, e.y, PK_BAG, 0); }
        else if (e.type == E_GOLDEAGLE) { dropPickup(e.x, e.y, PK_POWER, rr.i(PW_COUNT)); dropPickup(e.x + 20, e.y, PK_BAG, 0); }
        else if (e.type == E_BLIMP || e.type == E_MOTHER || e.type == E_KING) { dropPickup(e.x, e.y, PK_POWER, rr.i(PW_COUNT)); dropPickup(e.x - 30, e.y + 20, PK_FEATHER, 0); dropPickup(e.x + 30, e.y - 20, PK_BAG, 0); }
        else if (r < 0.035f) dropPickup(e.x, e.y, PK_POWER, rr.i(PW_COUNT));
        else if (r < 0.06f && feathers < maxFeathers()) dropPickup(e.x, e.y, PK_FEATHER, 0);
        else if (r < 0.085f) dropPickup(e.x, e.y, rr.chance(0.5f) ? PK_AMMO : PK_BILL, 0);
        if (lv[U_FIREWORK] && rr.chance(0.22f * lv[U_FIREWORK])) {
            int n = 8 + lv[U_FIREWORK] * 2; for (int i = 0; i < n; i++) { Bullet* b = addBullet(e.x, e.y, i * 6.283f / n, 420, 4, dmg()); if (!b) break; b->life = 0.3f; b->splash = 0; b->homing = 0; b->pierce = 0; b->bounce = 0; b->hit[0] = e.uid; b->nhit = 1; }
            fireworkBurst(e.x, e.y, 18);
        }
    }
    void dropPickup(float x, float y, int kind, int sub) {
        Pickup p; memset(&p, 0, sizeof p); p.kind = kind; p.sub = sub; p.x = x; p.y = clampf(y, PF_Y + 20.0f, PF_B - 20); p.vx = -55; p.t = rr.r(0, 6);
        p.value = kind == PK_BILL ? (long long)(25 * wave * cashMul()) : kind == PK_BAG ? (long long)(80 * (wave + 2) * cashMul()) : 0; if (pk.size() + 1 < pk.capacity()) pk.push_back(p);
    }
    void damageEnemy(Enemy& e, float d) { if (e.dead) return; e.hp -= d; e.flash = 0.06f; if (e.hp <= 0) killEnemy(e); else g_au.play(S_HIT, 0.3f, 0.3f, rr.r(0.9f, 1.3f), 0.05f); }
    // ---- spatial grid (columns of 32px); an enemy is listed in every column its box touches
    static const int GRID_N = 48; static constexpr float GRID_X0 = -192, GRID_W = 32;
    std::vector<int> grid[GRID_N]; std::vector<int> mark; int markStamp = 0; std::vector<int> shootPk, shootEs;
    static int gridIdx(float x) { return clampi((int)floorf((x - GRID_X0) / GRID_W), 0, GRID_N - 1); }
    const std::vector<int>& gridCol(float x) const { return grid[gridIdx(x)]; }
    void buildGrid() {
        for (auto& g2 : grid) g2.clear();
        for (size_t i = 0; i < en.size(); i++) { const Enemy& e = en[i]; if (e.dead) continue; int a = gridIdx(e.x - e.hw - 4), b = gridIdx(e.x + e.hw + 4); for (int c = a; c <= b; c++) grid[c].push_back((int)i); }
    }
    void explode(float x, float y, float r, float d, const Enemy* skip) {
        if (mark.size() < en.capacity()) mark.assign(en.capacity(), 0); markStamp++;
        int c0 = gridIdx(x - r), c1 = gridIdx(x + r);
        for (int c = c0; c <= c1; c++) for (int ei : grid[c]) { if (mark[ei] == markStamp) continue; mark[ei] = markStamp; Enemy& e = en[ei]; if (e.dead || &e == skip) continue; float dx = fabsf(e.x - x) - e.hw, dy = fabsf(e.y - y) - e.hh; if (dx < r && dy < r && dx * dx * (dx > 0) + dy * dy * (dy > 0) < r * r) damageEnemy(e, d); }
        part(P_RING, x, y, 0, 0, 0.22f, 0xffffe080u, r); burst(x, y, 6, 0xffffa020u, 160, P_DOT, 0.3f); if (r > 25) puff(x, y, 2, r * 0.4f);
        g_au.play(S_BOOM, 0.3f, 0.3f, rr.r(1.4f, 1.9f), 0.06f); shake = tmax(shake, 2.0f);
    }
    void collect(Pickup& p) {
        if (p.dead) return; p.dead = true; char b[40];
        switch (p.kind) {
            case PK_COIN: cash += p.value; score += p.value; g_au.play(S_COIN, 0.25f, -0.7f, rr.r(0.95f, 1.1f), 0.035f); break;
            case PK_BILL: case PK_BAG: cash += p.value; score += p.value; snprintf(b, sizeof b, "+$%lld", p.value); popText(p.x, p.y, b, 0xff33ff22u, 1.2f); g_au.play(S_CASH, 0.6f); break;
            case PK_FEATHER: if (feathers < maxFeathers()) { feathers++; popText(p.x, p.y, "+1 FEATHER", WHITE, 1.2f); } else { cash += 50 * wave; score += 50 * wave; popText(p.x, p.y, "FULL! +CASH", WHITE, 1.2f); } g_au.play(S_POWER, 0.6f); break;
            case PK_AMMO: ammo = tmax(ammo, magSize()); reloadT = 0; popText(p.x, p.y, "LOCKED & LOADED", 0xffffe080u, 1.2f); g_au.play(S_BOLT, 0.7f); break;
            case PK_POWER: {
                int k = p.sub; g_au.play(S_POWER, 0.8f);
                if (k == PW_NUKE) nuke();
                else { pw[k] = tmin(tmax(pw[k], 0.0f) + PW_DUR[k], PW_DUR[k] * 1.5f); if (k == PW_SHIELD) shieldHits = 3; if (k == PW_EAGLE) g_au.play(S_SCREECH, 0.6f); }
                snprintf(b, sizeof b, "%s!", PW_NAME[k]); popText(tmin(p.x, PF_R - 150), p.y, b, C_GOLD, 1.6f); flashT = 0.08f; flashCol = 0xffffffa0u; break; }
        }
    }
    void nuke() {
        for (auto& e : en) if (!e.dead) damageEnemy(e, (e.type == E_MOTHER || e.type == E_KING) ? 150.0f : 9999.0f);
        for (auto& s : es) s.dead = true; flashT = 0.7f; flashCol = WHITE; shake = 22; g_au.play(S_BOOM, 1, 0, 0.5f, 0);
        for (int i = 0; i < 10; i++) fireworkBurst(rr.r(200, PF_R - 40), rr.r(PF_Y + 40.0f, PF_B - 40), rr.r(20, 40));
    }
    void enemyShot(float x, float y, float tx, float ty, float speed, int kind, float spreadAng = 0) {
        EShot s; memset(&s, 0, sizeof s); float a = atan2f(ty - y, tx - x) + spreadAng; s.x = x; s.y = y; s.vx = cosf(a) * speed; s.vy = sinf(a) * speed; s.kind = kind; s.life = 6; es.push_back(s); }
    // a thrown thing (4 pie, 5 pickle/garbage) that falls under gravity: aimed so the arc lands on the target
    void lob(float x, float y, float tx, float ty, int kind) {
        EShot s; memset(&s, 0, sizeof s); float vx = -tmin(320.0f, 200 + wave * 6.0f) * tmin(1.8f, waveSpeed()); float T = tmax(0.4f, (x - tx) / -vx);
        s.x = x; s.y = y; s.vx = vx; s.vy = (ty - y) / T - 0.5f * LOB_G * T; s.kind = kind; s.life = 6; s.rot = rr.r(0, 6); es.push_back(s); }
    static constexpr float LOB_G = 300;

    // ---------------------------------------------------------------- enemy brains
    // ---- the roster: one mover + one attack per row of roster.h
    void initGeneric(Enemy& e, float y) {
        const NDef& n = NDEFS[e.type - E_NEW0];
        e.vx = -n.speed * rr.r(0.9f, 1.1f); e.tx = rr.r(480, 690); e.stateT = rr.r(8, 11); e.ty = 0;
        if (n.flags & F_FLOOR) e.y = e.baseY = PF_B - e.hh - 2;
        switch (n.move) {
            case M_HOVER: case M_CHARGE: e.y = e.baseY = clampf(y, PF_Y + e.hh + 10, PF_B - e.hh - 10); break;
            case M_BOUNCE: e.vy = -rr.r(150, 300); break;
            case M_ZIGZAG: e.tx = 0.3f; break;
            case M_DIVE: e.y = e.baseY = rr.r(PF_Y + e.hh + 10, PF_Y + 120.0f); break;
            case M_DIAG: e.vy = (rr.chance(0.5f) ? 1 : -1) * n.speed * 0.6f; break;
            case M_FAST: g_au.play(S_HORN, 0.35f, 0.6f, n.speed > 400 ? 0.5f : 1.2f); break;
        }
    }
    void genericThink(Enemy& e, float dt, float ax, float ay, float s) {
        const NDef& n = NDEFS[e.type - E_NEW0];
        bool canShoot = true;
        switch (n.move) {
            case M_DRIFT: e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 1.5f + e.ph) * 6; break;
            case M_SINE: e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * ((n.flags & F_BIGSINE) ? 3.0f : 2.2f) + e.ph) * ((n.flags & F_BIGSINE) ? 130 : 40); break;
            case M_FAST: case M_GROUND: e.x += e.vx * dt; if (n.move == M_GROUND && !(n.flags & F_FLOOR)) e.y = e.baseY + (((int)(e.t * 8)) & 1); break;
            case M_DIAG: e.x += e.vx * dt; e.y += e.vy * dt; break;
            case M_HOVER:   // fly in, park, follow your row for a while, then leave
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) e.state = 1; }
                else if (e.state == 1) { e.baseY += clampf(ay - e.baseY, -50 * dt, 50 * dt); e.y = e.baseY + sinf(e.t * 3) * 3; if (e.stateT <= 0) e.state = 2; }
                else { e.x += 110 * dt; canShoot = false; }
                break;
            case M_CHARGE:   // come in, line up on your row, then go for it
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) { e.state = 1; e.stateT = n.atk == A_LOB ? 3.5f : 0.9f; } }
                else if (e.state == 1) { e.baseY += clampf(ay - e.baseY, -150 * dt, 150 * dt); e.y = e.baseY + (((int)(e.t * 16)) & 1); if (e.stateT <= 0) { e.state = 2; g_au.play(S_HORN, 0.3f, 0.5f, 0.6f); } }
                else { e.x -= n.speed * 3.2f * dt; e.y += clampf(ay - e.y, -40 * dt, 40 * dt); canShoot = false; }
                break;
            case M_BOUNCE:   // big hops along the floor
                e.x += e.vx * dt; e.vy += 600 * dt; e.y += e.vy * dt;
                if (e.y > PF_B - e.hh - 2) { e.y = PF_B - e.hh - 2; e.vy = -rr.r(260, 420); }
                break;
            case M_ZIGZAG:   // sharp switchbacks
                e.x += e.vx * dt; e.tx -= dt; if (e.tx <= 0) { e.tx = rr.r(0.3f, 0.6f); e.vy = (e.vy > 0 ? -1 : 1) * n.speed * rr.r(0.7f, 1.1f); }
                e.y += e.vy * dt; break;
            case M_DIVE:   // glide along the top, then dive at you
                if (e.state == 0) { e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 3) * 6; if (e.x < ax + 330) { e.state = 1; float a = atan2f(ay - e.y, ax - e.x); e.vx = cosf(a) * n.speed * 2; e.vy = sinf(a) * n.speed * 2; } }
                else { e.x += e.vx * dt; e.y += e.vy * dt; canShoot = false; }
                break;
        }
        if (n.atk == A_EXPLODE) {   // the walking bomb: fizzing fuse, goes off when it reaches you
            if (rr.chance(dt * 30)) part(P_SPARK, e.x + 4, e.y - e.hh, rr.r(-30, 30), -60, 0.3f, 0xffffff44u);
            if (e.x < ax + 80) { e.dead = true; boomAt(e); if (state == ST_PLAY && fabsf(e.y - ay) < 70) hurtPlayer("walking bomb"); }
            return;
        }
        if (n.atk == A_NONE || !canShoot || e.x > PF_R - 20 || e.x < 220) return;
        if (n.atk == A_SPRAY && e.ty > 0) { if (e.shootT <= 0) { e.ty -= 1; e.ph += 1; enemyShot(e.x - e.hw * 0.6f, e.y - e.hh * 0.3f, ax, ay, 330 * s, n.shot, sinf(e.ph * 0.5f) * 0.22f); e.shootT = (e.ty > 0 ? 0.09f : rr.r(n.rate * 0.8f, n.rate * 1.2f)) / s; } return; }
        if (e.shootT > 0) return;
        float mx = e.x - e.hw * 0.6f, my = e.y - e.hh * 0.3f;
        switch (n.atk) {
            case A_AIM: enemyShot(mx, my, ax, ay, 300 * s, n.shot); break;
            case A_FAN3: for (int i = 0; i < 3; i++) enemyShot(mx, my, ax, ay, 280 * s, n.shot, (i - 1) * 0.2f); break;
            case A_LOB: lob(mx, my, ax, ay, n.shot); break;
            case A_LOB2: for (int i = 0; i < 2; i++) lob(mx, my, ax, ay + (i ? 45.0f : -45.0f), n.shot); break;
            case A_RING: { int k = 8 + wave / 6; float a0 = rr.r(0, 1); for (int i = 0; i < k; i++) { float a = a0 + i * 6.2832f / k; enemyShot(e.x, e.y, e.x + cosf(a) * 10, e.y + sinf(a) * 10, (n.shot == 41 ? 110 : 210) * s, n.shot); } break; }
            case A_SPRAY: e.ty = 6; break;
            case A_HEAL: {   // patch up every hurt hostile within reach
                int n = 0; for (auto& o : en) if (&o != &e && !o.dead && EDEFS[o.type].hostile && o.hp < o.maxhp && fabsf(o.x - e.x) < 170 && fabsf(o.y - e.y) < 170) {
                    o.hp = tmin(o.maxhp, o.hp + o.maxhp * 0.35f); n++; for (int i = 0; i < 4; i++) part(P_SPARK, o.x + rr.r(-10, 10), o.y + rr.r(-10, 10), 0, -50, 0.6f, 0xff33ff22u); }
                if (n) popText(e.x, e.y - e.hh - 8, "+HP", 0xff33ff22u, 0.6f);
                break; }
            case A_SPAWN: if ((int)en.size() < 2900) { Enemy& c = spawn(n.shot, e.y); c.x = e.x - 20; c.vx = -rr.r(150, 220); c.vy = rr.r(-160, 160); } break;
        }
        g_au.play(n.atk == A_LOB || n.atk == A_LOB2 ? S_PAPER : S_PEW, 0.3f, 0.6f, 0.6f + (e.type % 7) * 0.12f);
        e.shootT = rr.r(n.rate * 0.8f, n.rate * 1.2f) / s;
    }
    void boomAt(Enemy& e) {   // the walking bomb's blast: hurts every hostile thing nearby
        crackerBlast(e); puff(e.x, e.y, 14, 30); burst(e.x, e.y, 24, 0xffff7722u, 260, P_SPARK, 0.6f); g_au.play(S_BOOM, 0.8f, 0.4f, 0.9f); shake = tmax(shake, 8.0f); popText(e.x, e.y - 24, "KABOOM!", 0xffff7722u, 1.0f);
    }
    void genericKill(Enemy& e) {
        const NDef& n = NDEFS[e.type - E_NEW0];
        if (n.atk == A_EXPLODE) { boomAt(e); return; }
        bool big = e.hw >= 26 || e.hh >= 30;
        burst(e.x, e.y, big ? 22 : 12, n.col, big ? 220 : 170, P_CONF, 0.7f); burst(e.x, e.y, big ? 10 : 5, WHITE, 150, P_CONF, 0.6f);
        if (big) { puff(e.x, e.y, 10, e.hw * 0.5f); shake = tmax(shake, 5.0f); g_au.play(S_BOOM, 0.6f, 0.4f, 0.9f); } else g_au.play(S_POP, 0.5f, 0, 0.8f + (e.type % 5) * 0.15f);
        if (!(n.flags & F_SMALL) || rr.chance(0.35f)) popText(e.x, e.y - e.hh - 6, n.kill, (n.flags & F_BONUS) ? C_GOLD : WHITE, big ? 1.2f : 0.9f);
    }
    bool pyramidUp() const { for (auto& e : en) if (!e.dead && e.type == E_PYRAMID) return true; return false; }   // only one pyramid at a time
    void think(Enemy& e, float dt) {
        float s = spd(); e.t += dt; e.shootT -= dt; e.stateT -= dt; if (e.flash > 0) e.flash -= dt;
        float ax = px + 40, ay = aimY + 10;   // where the captain is
        switch (e.type) {
            case E_BALLOON: case E_CARRIER: e.x += e.vx * dt; e.y += (e.vy + sinf(e.t * 2 + e.ph) * 10) * dt; break;
            case E_GOLDEAGLE: e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 5) * 20; break;
            case E_VULTURE:
                if (e.state == 0 && e.x < 600 && e.x > 250 && rr.chance(dt * 0.8f)) e.state = 1;
                if (e.state == 1) e.baseY += clampf(ay - e.baseY, -150 * dt, 150 * dt);
                e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 3 + e.ph) * 22;
                if (wave >= 8 && e.shootT <= 0 && e.x < PF_R - 20 && e.x > 260) { enemyShot(e.x - 20, e.y, ax, ay, 230 * s, 0); e.shootT = rr.r(2.5f, 4.0f) / (1 + wave * 0.04f); }   // later vultures spit
                break;
            case E_BEE: e.x += e.vx * dt; e.vy += clampf(ay - e.y, -1, 1) * 380 * dt; e.vy *= 1 - 1.5f * dt; e.y += (e.vy + sinf(e.t * 12 + e.ph) * 70) * dt; break;
            case E_REDCOAT:
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) e.state = 1; if (wave >= 6 && e.x < PF_R - 30 && e.shootT <= 0) { enemyShot(e.x - 30, e.y + 25, ax, ay, 260 * s, 0); e.shootT = 1.5f; } }
                else if (e.state == 1) { e.y = e.baseY + sinf(e.t * 1.3f) * 14; if (e.shootT <= 0) { int n = 1 + wave / 7; for (int i = 0; i < n; i++) enemyShot(e.x - 30, e.y + 25, ax, ay, 260 * s, 0, (i - (n - 1) * 0.5f) * 0.13f); e.shootT = rr.r(1.8f, 2.6f) / s; g_au.play(S_MUSKET, 0.45f, 0.6f); part(P_PUFF, e.x - 30, e.y + 25, -30, -10, 0.5f, 0xffe0e0e0u, 5); } if (e.stateT <= 0) e.state = 2; }
                else e.x += 70 * dt;   // gives up and drifts back out to the right
                break;
            case E_DRONE:
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) { e.state = 1; e.stateT = rr.r(0.6f, 1.4f); } }
                else if (e.state == 1) { e.y += clampf(ay - e.y, -120 * dt, 120 * dt); if (e.stateT <= 0) { e.state = 2; e.stateT = 0.45f; if (wave >= 10) { enemyShot(e.x - 16, e.y, ax, ay, 300 * s, 0, -0.1f); enemyShot(e.x - 16, e.y, ax, ay, 300 * s, 0, 0.1f); } } }
                else if (e.state == 2) { if (e.stateT <= 0) { e.state = 3; g_au.play(S_LASER, 0.3f, 0.5f, 0.5f); } }
                else e.x -= 540 * s * dt;
                break;
            case E_TAXMAN:
                e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 1.7f + e.ph) * 45;
                if (e.shootT <= 0 && e.x < PF_R - 30) { enemyShot(e.x - 14, e.y + 6, ax, ay + rr.r(-30, 30), 220 * s, 2); if (wave >= 12) enemyShot(e.x - 14, e.y + 6, ax, ay, 300 * s, 0); e.shootT = rr.r(1.4f, 2.0f) / s; g_au.play(S_PAPER, 0.5f, 0.6f); }
                break;
            case E_UFO:
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) { e.state = 1; e.ty = rr.r(PF_Y + 40.0f, PF_B - 40); } }
                else if (e.state == 1) { e.y += clampf(e.ty - e.y, -260 * dt, 260 * dt); e.x += sinf(e.t * 2) * 40 * dt; if (fabsf(e.ty - e.y) < 3 && rr.chance(dt * 2)) e.ty = rr.chance(0.5f) ? ay : rr.r(PF_Y + 40.0f, PF_B - 40);
                    if (e.shootT <= 0) { int nl = tmin(8, 3 + wave / 6); for (int i = 0; i < nl; i++) { EShot sh; memset(&sh, 0, sizeof sh); sh.x = e.x - 26 - i * 22.0f; sh.y = e.y + 4; sh.vx = -480 * s; sh.kind = 1; sh.life = 4; es.push_back(sh); } e.shootT = rr.r(2.0f, 3.0f) / s; g_au.play(S_LASER, 0.45f, 0.6f); }
                    if (e.stateT <= 0) e.state = 2; }
                else e.x += 220 * dt;
                break;
            case E_BLIMP:
                e.x += (e.x > e.tx ? e.vx : -6) * dt; e.y = e.baseY + sinf(e.t * 0.7f) * 18;
                if (e.shootT <= 0) { if (rr.chance(0.5f)) { enemyShot(e.x - 50, e.y + 20, ax, ay, 200 * s, 3); g_au.play(S_MUSKET, 0.6f, 0.5f, 0.6f); }
                    else { for (int i = 0; i < 3; i++) { Enemy& b = spawn(E_BEE, e.y + 30); b.x = e.x - 10 + i * 14; } } e.shootT = rr.r(2.0f, 3.0f) / s; }
                break;
            case E_MOTHER: {
                if (e.x > e.tx) e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 0.9f) * 150;
                if (e.shootT <= 0) { int k = rr.i(3);
                    if (k == 0) { for (int i = -4; i <= 4; i++) { EShot sh; memset(&sh, 0, sizeof sh); float a = PI + i * 0.11f; sh.x = e.x - 60; sh.y = e.y + 10; sh.vx = cosf(a) * 380; sh.vy = sinf(a) * 380; sh.kind = 1; sh.life = 4; es.push_back(sh); } g_au.play(S_LASER, 0.7f, 0.6f, 0.8f); }
                    else if (k == 1) { for (int i = 0; i < 3; i++) spawn(E_DRONE, e.y + (i - 1) * 40.0f).x = e.x; }
                    else { for (int i = 0; i < 16; i++) { EShot sh; memset(&sh, 0, sizeof sh); float a = i * 6.283f / 16 + (float)e.t; sh.x = e.x; sh.y = e.y; sh.vx = cosf(a) * 200; sh.vy = sinf(a) * 200; sh.kind = 0; sh.life = 5; es.push_back(sh); } g_au.play(S_MUSKET, 0.6f, 0.6f, 1.5f); }
                    e.shootT = tmax(1.1f, 2.4f - (1 - e.hp / e.maxhp) * 1.2f); }
                break; }
            case E_KING: {
                if (e.x > e.tx) e.x += e.vx * dt; e.y += clampf(ay - e.y, -70 * dt, 70 * dt); e.y = clampf(e.y, PF_Y + 80.0f, PF_B - 80);
                if (e.state == 1 && e.stateT <= 0) e.state = 0;
                if (e.shootT <= 0 && beamWarn <= 0 && beamT <= 0) { int k = rr.i(4); e.state = 1; e.stateT = 0.6f;
                    if (k == 0) { for (int i = -4; i <= 4; i++) enemyShot(e.x - 60, e.y + 30, ax, ay, 240, 2, i * 0.09f); g_au.play(S_PAPER, 0.8f, 0.6f, 0.8f); }
                    else if (k == 1) { for (int i = 0; i < 2; i++) spawn(E_TAXMAN, e.y + (i ? 60.0f : -60.0f)).x = e.x; }
                    else if (k == 2) { beamWarn = 1.1f; beamY = ay; g_au.play(S_HORN, 0.7f, 0.5f, 1.4f); }
                    else { for (int i = 0; i < 5; i++) enemyShot(e.x - 60, e.y + 30, ax, ay, 170 + i * 30.0f, 3, rr.r(-0.2f, 0.2f)); g_au.play(S_MUSKET, 0.8f, 0.5f, 0.6f); }
                    e.shootT = tmax(1.0f, 2.3f - (1 - e.hp / e.maxhp) * 1.2f); }
                break; }
            case E_TRASH:   // trundles along; now and then the lid pops and it lobs garbage at you
                e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 6 + e.ph) * 2;
                if (e.state == 1 && e.stateT <= 0) { e.state = 0; e.stateT = rr.r(2, 3.5f) / s; }
                else if (e.state == 0 && e.stateT <= 0 && e.x < PF_R - 20) { e.state = 1; e.stateT = 0.5f; if (wave >= 4) { lob(e.x - 10, e.y - 16, ax, ay, 5); g_au.play(S_CLACK, 0.4f, 0.6f, 0.7f); } }
                break;
            case E_CAMPOLE: {   // the camera spots you and fires a tracer straight at you
                e.x += e.vx * dt; float cy = e.y - e.hh + 12;
                if (e.shootT <= 0 && e.x < PF_R - 20 && e.x > 200) { EShot sh; memset(&sh, 0, sizeof sh); float a = atan2f(ay - cy, ax - (e.x - 20)); sh.x = e.x - 20; sh.y = cy; sh.vx = cosf(a) * 430 * s; sh.vy = sinf(a) * 430 * s; sh.kind = 1; sh.life = 4; es.push_back(sh);
                    e.shootT = rr.r(2.2f, 3.2f) / s; g_au.play(S_LASER, 0.35f, 0.6f, 1.6f); }
                break; }
            case E_TLIGHT:   // green: rolls in quick, yellow: slows, red: stops dead and fires a red-light volley
                e.x += (e.state == 0 ? -95.0f : e.state == 1 ? -40.0f : 0.0f) * dt;
                if (e.stateT <= 0) { e.state = (e.state + 1) % 3; e.stateT = e.state == 0 ? 2.4f : e.state == 1 ? 0.8f : 1.6f;
                    if (e.state == 2 && e.x < PF_R - 20) { float lyy = e.y - e.hh + 13; int n = 2 + tmin(4, wave / 6); for (int i = 0; i < n; i++) enemyShot(e.x - 12, lyy, ax, ay, 250 * s, 0, (i - (n - 1) * 0.5f) * 0.12f); g_au.play(S_MUSKET, 0.45f, 0.6f, 1.3f); } }
                break;
            case E_BURGER:   // bounces across like it's on a trampoline; later ones spit pickles
                e.x += e.vx * dt; e.vy += 520 * dt; e.y += e.vy * dt;
                if (e.y > PF_B - e.hh - 3 && e.vy > 0) { e.vy = -rr.r(280, 380); }
                if (wave >= 6 && e.shootT <= 0 && e.x < PF_R - 20 && e.x > 240) { lob(e.x - 14, e.y, ax, ay, 5); e.shootT = rr.r(2.0f, 3.2f) / s; }
                break;
            case E_CLOWN:   // flies in on the beanie, hovers, and throws pies that arc down at you
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) e.state = 1; }
                else if (e.state == 1) { e.y += clampf(ay - e.y, -60 * dt, 60 * dt) + sinf(e.t * 3) * 30 * dt; if (e.stateT <= 0) e.state = 2; }
                else e.x += 160 * dt;
                if (e.shootT <= 0 && e.x < PF_R - 20) { lob(e.x - 16, e.y - 4, ax, ay, 4); e.shootT = rr.r(1.6f, 2.4f) / s; g_au.play(S_PAPER, 0.35f, 0.6f, 0.7f); }
                break;
            case E_SCOOTER:   // floors it: keeps accelerating at you, steering toward your row
                if (e.state == 0 && e.x < PF_R - 40) { e.state = 1; g_au.play(S_HORN, 0.35f, 0.6f, 2.2f); }
                e.vx = tmax(-280.0f, e.vx - 30 * dt); e.x += e.vx * dt; e.baseY += clampf(ay - e.baseY, -45 * dt, 45 * dt); e.y = e.baseY + sinf(e.t * 9) * 1.5f;
                break;
            case E_FRENCH:   // strolls in, stops to hurl spinning baguettes, then shrugs and wanders off
                if (e.state == 0) { e.x += e.vx * dt; e.y = e.baseY + fabsf(sinf(e.t * 7)) * -4; if (e.x <= e.tx) e.state = 1; }
                else if (e.state == 1) { e.y = e.baseY + sinf(e.t * 2) * 6; if (e.stateT <= 0) e.state = 2; }
                else e.x += 90 * dt;
                if (e.shootT <= 0 && e.x < PF_R - 20) { lob(e.x - 12, e.y - 20, ax, ay, 6); if (wave >= 12) lob(e.x - 12, e.y - 20, ax, ay - 50, 6); e.shootT = rr.r(1.5f, 2.3f) / s; g_au.play(S_PAPER, 0.35f, 0.6f, 0.6f); }
                break;
            case E_BEETLE:   // putters straight down its lane, honks, then guns it at the last stretch
                e.x += e.vx * (e.x < 420 ? 1.6f : 1.0f) * dt; e.y = e.baseY + (((int)(e.t * 12)) & 1);
                if (e.state == 0 && e.x < 430) { e.state = 1; g_au.play(S_HORN, 0.3f, 0.2f, 2.8f); }
                break;
            case E_HOTDOG:   // a wiener dog in a bun, scampering flat out with a little hop in its step
                e.x += e.vx * dt; e.baseY += clampf(ay - e.baseY, -30 * dt, 30 * dt); e.y = e.baseY - fabsf(sinf(e.t * 14)) * 5;
                break;
            case E_COUCH:   // floats in, parks, and flings the TV remote rather than get up
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) e.state = 1; }
                else if (e.state == 1) { e.y += clampf(ay - e.y, -40 * dt, 40 * dt); if (e.stateT <= 0) e.state = 2; }
                else e.x += 110 * dt;
                e.y += sinf(e.t * 2 + e.ph) * 12 * dt;
                if (e.shootT <= 0 && e.x < PF_R - 20) { lob(e.x - 18, e.y - 6, ax, ay, 7); if (wave >= 13) lob(e.x - 18, e.y - 6, ax, ay + 50, 7); e.shootT = rr.r(1.8f, 2.6f) / s; g_au.play(S_CLACK, 0.35f, 0.6f, 1.5f); }
                break;
            case E_JELLO:   // wobbles along; shoot a big one and you get two little ones
                e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 5 + e.ph) * (e.state ? 10 : 6); e.baseY += clampf(ay - e.baseY, -18 * dt, 18 * dt);
                break;
            case E_SQUARE:   // strictly by the book: only ever moves in straight lines, fires its bullets in a neat square
                if (e.state == 0) e.x += e.vx * dt; else e.y += e.vy * dt;
                if (e.stateT <= 0) { e.state ^= 1; e.stateT = e.state ? rr.r(0.5f, 0.9f) : rr.r(0.8f, 1.4f); e.vy = (ay > e.y ? 1 : -1) * 90.0f; }
                if (e.shootT <= 0 && e.x < PF_R - 20 && e.x > 230) { for (int i = 0; i < 4; i++) { float ox = (i & 1) * 14.0f, oy = (i >> 1) * 14.0f - 7; enemyShot(e.x - 20 + ox, e.y + oy, ax + ox, ay + oy, 220 * s, 0); }
                    if (wave >= 12) for (int i = 0; i < 4; i++) { float ox = (i & 1) * 14.0f, oy = (i >> 1) * 14.0f - 7; enemyShot(e.x - 20 + ox, e.y + oy, ax + ox, ay + oy, 220 * s, 0, 0.35f); }
                    e.shootT = rr.r(2.4f, 3.2f) / s; g_au.play(S_MUSKET, 0.4f, 0.6f, 1.6f); }
                break;
            case E_MIL:   // the mother-in-law: stomps in, nags, hurls rolling pins, stays far too long
                if (e.state == 0) { e.x += e.vx * dt; e.y = e.baseY + fabsf(sinf(e.t * 6)) * -3; if (e.x <= e.tx) { e.state = 1; if (rr.chance(0.5f)) popText(e.x, e.y - 44, rr.chance(0.5f) ? "GET A REAL JOB!" : "YOU CALL THAT A GUN?", WHITE, 1.4f); } }
                else if (e.state == 1) { e.y = e.baseY + sinf(e.t * 2) * 8; if (e.stateT <= 0) e.state = 2; }
                else e.x += 80 * dt;
                if (e.shootT <= 0 && e.x < PF_R - 20) { lob(e.x - 10, e.y - 24, ax, ay, 8); if (wave >= 14) lob(e.x - 10, e.y - 24, ax, ay + 60, 8); e.shootT = rr.r(1.4f, 2.1f) / s; g_au.play(S_PAPER, 0.35f, 0.6f, 0.5f); }
                break;
            case E_CHICKEN:   // a rubber chicken, flapping for its life
                e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 4 + e.ph) * 26;
                break;
            case E_HAT:   // a cowboy hat sailing in on the wind
                e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 3 + e.ph) * 40;
                break;
            case E_CONST:   // the Constitution drifts by: shoot it for a power-up, a feather and a bag of cash
                e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 1.5f) * 20;
                break;
            case E_LONGHORN:   // ambles in, paws the dirt, snorts, then charges straight down your row
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) { e.state = 1; e.stateT = 0.9f; g_au.play(S_HORN, 0.3f, 0.5f, 0.5f); } }
                else if (e.state == 1) { e.baseY += clampf(ay - e.baseY, -120 * dt, 120 * dt); e.y = e.baseY; if (rr.chance(dt * 12)) part(P_PUFF, e.x - 24, e.y + 6, -40, -20, 0.4f, 0xffaaaaaau, 4); if (e.stateT <= 0) { e.state = 2; e.vx = -520; } }
                else { e.x += e.vx * dt; if (rr.chance(dt * 20)) part(P_PUFF, e.x + 30, e.y + 14, 30, -10, 0.4f, 0xffaa5500u, 4); }
                break;
            case E_FRIED:   // a bucket of fried chicken: parks and pelts you with drumsticks
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) e.state = 1; }
                else if (e.state == 1) { e.y += clampf(ay - e.y, -50 * dt, 50 * dt) + sinf(e.t * 3) * 20 * dt; if (e.stateT <= 0) e.state = 2; }
                else e.x += 140 * dt;
                if (e.shootT <= 0 && e.x < PF_R - 20) { lob(e.x - 14, e.y - 16, ax, ay, 9); if (wave >= 12) lob(e.x - 14, e.y - 16, ax, ay - 50, 9); e.shootT = rr.r(1.5f, 2.2f) / s; g_au.play(S_PAPER, 0.3f, 0.6f, 0.8f); }
                break;
            case E_TEA:   // sweet tea: sips along firing ice cubes; hurt it and the sugar rush kicks in
                e.x += e.vx * (e.state ? 2.4f : 1.0f) * dt; e.y = e.baseY + sinf(e.t * (e.state ? 6.0f : 2.0f) + e.ph) * 30;
                if (!e.state && e.hp < e.maxhp * 0.5f) { e.state = 1; popText(e.x, e.y - 30, "SUGAR RUSH!", 0xffffff44u, 1.0f); }
                if (e.shootT <= 0 && e.x < PF_R - 20 && e.x > 230) { int n = 3; for (int i = 0; i < n; i++) enemyShot(e.x - 14, e.y, ax, ay, 240 * s, 10, (i - 1) * 0.15f); e.shootT = rr.r(1.8f, 2.4f) / s / (e.state ? 1.8f : 1.0f); g_au.play(S_CLACK, 0.3f, 0.6f, 2.0f); }
                break;
            case E_SODA:   // shaken can: rattles for a second or two, then blasts off at you on its own fizz
                if (e.state == 0) { e.x += e.vx * dt; if (e.stateT <= 0 && e.x < PF_R - 30) { e.state = 1; e.vx = -480; g_au.play(S_POP, 0.5f, 0.5f, 0.5f); } }
                else { e.x += e.vx * dt; e.baseY += clampf(ay - e.baseY, -90 * dt, 90 * dt); e.y = e.baseY; if (rr.chance(dt * 40)) part(P_DOT, e.x + 10, e.y - 8, rr.r(40, 120), rr.r(-60, 60), 0.4f, rr.chance(0.5f) ? WHITE : 0xffaa0000u); }
                break;
            case E_COP:   // pulls up, lights flashing, the officer fires a few rounds, then floors it past you
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) { e.state = 1; e.stateT = rr.r(3, 4.5f); g_au.play(S_HORN, 0.35f, 0.5f, 2.4f); } }
                else if (e.state == 1) { if (e.shootT <= 0) { int n = 2 + wave / 10; for (int i = 0; i < n; i++) enemyShot(e.x - 10, e.y - 10, ax, ay, 300 * s, 0, (i - (n - 1) * 0.5f) * 0.08f); e.shootT = rr.r(1.0f, 1.5f) / s; g_au.play(S_MUSKET, 0.4f, 0.6f, 1.4f); } if (e.stateT <= 0) { e.state = 2; e.vx = -330; } }
                else e.x += e.vx * dt;
                e.y = e.baseY + (((int)(e.t * 10)) & 1);
                break;
            case E_STOCK:   // the market: jumps up and down at random, and every so often crashes
                e.x += e.vx * dt; e.y += clampf(e.ty - e.y, -360 * dt, 360 * dt);
                if (e.stateT <= 0) { bool crash = rr.chance(0.2f); e.ty = crash ? PF_B - 30.0f : clampf(e.y + rr.r(-90, 90), PF_Y + 30.0f, PF_B - 30); e.state = e.ty > e.y ? 1 : 0; e.stateT = crash ? 0.9f : rr.r(0.3f, 0.6f); if (crash) popText(e.x, e.y - 26, "CRASH!", 0xffff6060u, 0.8f); }
                break;
            case E_BULL: case E_BEAR:   // bull markets go up, bear markets go down: both charge in on a diagonal, bouncing off the edges
                e.x += e.vx * dt; e.y += e.vy * dt;
                break;
            case E_DONKEY:   // trots in, turns round, and bucks horseshoes at you
                if (e.state == 0) { e.x += e.vx * dt; e.y = e.baseY + fabsf(sinf(e.t * 8)) * -3; if (e.x <= e.tx) e.state = 1; }
                else if (e.state == 1) { e.baseY += clampf(ay - e.baseY, -40 * dt, 40 * dt); e.y = e.baseY; if (e.stateT <= 0) e.state = 2; }
                else e.x += 100 * dt;
                if (e.shootT <= 0 && e.x < PF_R - 20) { lob(e.x - 10, e.y, ax, ay, 11); if (wave >= 14) lob(e.x - 10, e.y, ax, ay + 50, 11); e.shootT = rr.r(1.5f, 2.2f) / s; g_au.play(S_CLACK, 0.4f, 0.6f, 0.9f); }
                break;
            case E_WASH:   // George Washington: could not tell a lie, CAN throw a hatchet
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) e.state = 1; }
                else if (e.state == 1) { e.y = e.baseY + sinf(e.t * 2) * 8; if (e.stateT <= 0) e.state = 2; }
                else e.x += 90 * dt;
                if (e.shootT <= 0 && e.x < PF_R - 20) { lob(e.x - 12, e.y - 20, ax, ay, 14); if (wave >= 15) lob(e.x - 12, e.y - 20, ax, ay + 50, 14); e.shootT = rr.r(1.6f, 2.3f) / s; g_au.play(S_PAPER, 0.35f, 0.6f, 0.5f); }
                break;
            case E_LINCOLN:   // Abe Lincoln: fires pennies, honestly
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) e.state = 1; }
                else if (e.state == 1) { e.baseY += clampf(ay - e.baseY, -40 * dt, 40 * dt); e.y = e.baseY; if (e.stateT <= 0) e.state = 2; }
                else e.x += 90 * dt;
                if (e.shootT <= 0 && e.x < PF_R - 20 && e.x > 240) { int n = 3 + wave / 10; for (int i = 0; i < n; i++) enemyShot(e.x - 14, e.y - 6, ax, ay, 300 * s, 13, (i - (n - 1) * 0.5f) * 0.1f); e.shootT = rr.r(1.6f, 2.2f) / s; g_au.play(S_CASH, 0.3f, 0.6f, 1.6f); }
                break;
            case E_TEDDY:   // Teddy Roosevelt: speaks softly, then charges with the big stick
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) { e.state = 1; e.stateT = 1.0f; popText(e.x, e.y - 40, "BULLY!", WHITE, 1.0f); } }
                else if (e.state == 1) { e.baseY += clampf(ay - e.baseY, -140 * dt, 140 * dt); e.y = e.baseY; if (e.stateT <= 0) { e.state = 2; e.vx = -440; g_au.play(S_HORN, 0.35f, 0.5f, 1.2f); } }
                else e.x += e.vx * dt;
                break;
            case E_DOLLAR:   // a dollar bill, flapping like a bird. Kill it for a pile of cash.
                e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 3 + e.ph) * 34;
                break;
            case E_ROCKET:   // launches from the ground and climbs; if it reaches the top, the stage breaks up and rains debris
                e.vy -= 260 * dt; e.x += e.vx * dt; e.y += e.vy * dt;
                if (rr.chance(dt * 40)) part(P_PUFF, e.x, e.y + e.hh, rr.r(-20, 20), rr.r(20, 60), 0.5f, 0xffaaaaaau, 5);
                if (e.y < PF_Y + e.hh + 6) { e.dead = true; fireworkBurst(e.x, e.y, 20); for (int i = 0; i < 5; i++) enemyShot(e.x, e.y, e.x - 80.0f + i * 40, PF_B, 200 * s, 0); }
                break;
            case E_LANDER:   // the lunar lander sets down to your height, then hops along firing lasers
                if (e.state == 0) { e.y += clampf(ay - e.y, -50 * dt, 70 * dt); e.x += e.vx * dt; if (fabsf(ay - e.y) < 6 || e.t > 4) e.state = 1; }
                else { e.x += e.vx * dt; e.y = e.y + clampf(ay - e.y, -30 * dt, 30 * dt);
                    if (e.shootT <= 0 && e.x < PF_R - 20 && e.x > 240) { for (int i = 0; i < 3; i++) { EShot sh; memset(&sh, 0, sizeof sh); sh.x = e.x - 22 - i * 20.0f; sh.y = e.y; sh.vx = -440 * s; sh.kind = 1; sh.life = 4; es.push_back(sh); } e.shootT = rr.r(2.0f, 2.8f) / s; g_au.play(S_LASER, 0.35f, 0.6f, 1.2f); } }
                break;
            case E_ASTRO:   // an astronaut moon-bouncing in low gravity
                e.vy += 110 * dt; e.x += e.vx * dt; e.y += e.vy * dt;
                break;
            case E_SNOWMAN:   // slides in, then packs and lobs snowballs
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) e.state = 1; }
                else if (e.state == 1) { if (e.stateT <= 0) e.state = 2; }
                else e.x += 90 * dt;
                if (e.shootT <= 0 && e.x < PF_R - 20) { int n = wave >= 12 ? 3 : 1; for (int i = 0; i < n; i++) lob(e.x - 12, e.y - 10, ax, ay + (i - (n - 1) * 0.5f) * 50, 12); e.shootT = rr.r(1.4f, 2.0f) / s; g_au.play(S_PAPER, 0.3f, 0.6f, 0.4f); }
                break;
            case E_GINGER:   // run, run, as fast as you can
                e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 9 + e.ph) * 22 - fabsf(sinf(e.t * 16)) * 6;
                if (e.state == 0 && e.x < PF_R - 60) { e.state = 1; if (rr.chance(0.3f)) popText(e.x, e.y - 26, "CAN'T CATCH ME!", 0xffffee99u, 1.0f); }
                break;
            case E_SLEIGH:   // Santa crosses the sky: shoot him down for presents (power-ups) and cash
                e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 2) * 12;
                break;
            case E_XTREE: {   // a Christmas tree drifts by, firing ornaments from its branches
                e.x += e.vx * dt;
                if (e.shootT <= 0 && e.x < PF_R - 20 && e.x > 220) { float oy = e.y + rr.r(-20, 30); enemyShot(e.x - 10, oy, ax, ay, 240 * s, 16); if (wave >= 14) enemyShot(e.x - 10, oy - 20, ax, ay, 240 * s, 16, 0.12f); e.shootT = rr.r(1.6f, 2.4f) / s; g_au.play(S_CLACK, 0.3f, 0.6f, 2.2f); }
                break; }
            case E_TURKEY:   // the turkey legs it before Thanksgiving dinner
                e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 5 + e.ph) * 14 - fabsf(sinf(e.t * 12)) * 5;
                if (rr.chance(dt * 0.5f)) { popText(e.x, e.y - 24, "GOBBLE!", WHITE, 0.7f); }
                break;
            case E_PIE:   // a whole pumpkin pie, thrown like a discus
                e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 6 + e.ph) * 30;
                break;
            case E_CRACKER: {   // a lit firecracker running at you; when the fuse runs out, BANG (shoot it near its friends)
                e.x += e.vx * dt; e.baseY += clampf(ay - e.baseY, -60 * dt, 60 * dt); e.y = e.baseY - fabsf(sinf(e.t * 14)) * 4;
                if (rr.chance(dt * 30)) part(P_DOT, e.x + 2, e.y - e.hh, rr.r(-40, 40), rr.r(-80, -20), 0.3f, 0xffffff44u);
                if (e.stateT <= 0 || e.x < px + 170) { int n = 10; for (int i = 0; i < n; i++) enemyShot(e.x, e.y, e.x - 1, e.y, 210 * s, 0, i * 6.283f / n); crackerBlast(e); e.dead = true; }
                break; }
            case E_BOTTLE:   // a bottle rocket: zig-zags in screaming, then bursts into a shower of sparks
                e.x += e.vx * dt; e.y += e.vy * dt; e.tx -= dt; if (e.tx <= 0) { e.vy = -e.vy; e.tx = 0.3f; }
                if (rr.chance(dt * 40)) part(P_SPARK, e.x + 14, e.y, rr.r(20, 80), rr.r(-30, 30), 0.4f, rr.chance(0.5f) ? 0xffffff44u : 0xffff7722u);
                if (e.stateT <= 0 || e.x < px + 200) { int n = 8; for (int i = 0; i < n; i++) enemyShot(e.x, e.y, e.x - 1, e.y, 230 * s, 0, i * 6.283f / n); fireworkBurst(e.x, e.y, 22); e.dead = true; }
                break;
            case E_BELL:   // the Liberty Bell swings in and rings out a ring of shots
                e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 1.5f) * 10;
                if (e.shootT <= 0 && e.x < PF_R - 20 && e.x > 230) { int n = 10 + wave / 6; for (int i = 0; i < n; i++) enemyShot(e.x, e.y, e.x - 1, e.y, 190 * s, 0, i * 6.283f / n + e.t); part(P_RING, e.x, e.y, 0, 0, 0.4f, 0xffffbb22u, 40); popText(e.x, e.y - 40, "DONG!", 0xffffbb22u, 0.7f); g_au.play(S_HORN, 0.4f, 0.5f, 0.6f); e.shootT = rr.r(2.6f, 3.4f) / s; }
                break;
            case E_SAM:   // Uncle Sam wants YOU: stops, points, fires a fan of stars
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) { e.state = 1; popText(e.x, e.y - 50, "I WANT YOU!", WHITE, 1.4f); } }
                else if (e.state == 1) { e.baseY += clampf(ay - e.baseY, -35 * dt, 35 * dt); e.y = e.baseY; if (e.stateT <= 0) e.state = 2; }
                else e.x += 80 * dt;
                if (e.shootT <= 0 && e.state == 1) { int n = 5 + wave / 10; for (int i = 0; i < n; i++) enemyShot(e.x - 20, e.y - 14, ax, ay, 260 * s, 15, (i - (n - 1) * 0.5f) * 0.12f); e.shootT = rr.r(1.6f, 2.2f) / s; g_au.play(S_LASER, 0.35f, 0.6f, 1.6f); }
                break;
            case E_GOLD:   // a gold bar tumbling by: worth chasing down
                e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 2 + e.ph) * 26; if (rr.chance(dt * 6)) part(P_SPARK, e.x + rr.r(-18, 18), e.y + rr.r(-8, 8), 0, -20, 0.4f, WHITE);
                break;
            case E_SILVER:   // a silver dollar rolling through the air
                e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 4 + e.ph) * 30;
                break;
            case E_FLAG:   // Old Glory flies by: shoot it and the whole country has your back (shield + power-up)
                e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 1.6f) * 16;
                break;
            case E_BASEBALL:   // a curveball: comes in fast and breaks toward you
                e.vy += clampf(ay - e.y, -1, 1) * 420 * dt; e.x += e.vx * dt; e.y += e.vy * dt;
                break;
            case E_PITCHER:   // takes the mound, winds up, throws heat (curveballs later)
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) e.state = 1; }
                else if (e.state == 1) { e.baseY += clampf(ay - e.baseY, -40 * dt, 40 * dt); e.y = e.baseY; if (e.stateT <= 0) e.state = 2; }
                else e.x += 90 * dt;
                if (e.shootT <= 0 && e.state == 1) { enemyShot(e.x - 16, e.y - 14, ax, ay, 420 * s, 17); if (wave >= 12) { Enemy& b = spawn(E_BASEBALL, e.y - 14); b.x = e.x - 20; b.vy = -160; } e.shootT = rr.r(1.3f, 1.9f) / s; g_au.play(S_CLACK, 0.4f, 0.6f, 1.6f); popText(e.x, e.y - 40, "STEE-RIKE!", WHITE, 0.6f); }
                break;
            case E_FOOTBALL:   // a perfect spiral
                e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 2.5f + e.ph) * 40;
                break;
            case E_LINEBACKER:   // lines up, reads your row, then blitzes - and jukes on the way in
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) { e.state = 1; e.stateT = 0.8f; popText(e.x, e.y - 36, "HUT! HUT!", WHITE, 0.8f); } }
                else if (e.state == 1) { e.baseY += clampf(ay - e.baseY, -160 * dt, 160 * dt); e.y = e.baseY; if (e.stateT <= 0) { e.state = 2; e.vx = -380; e.tx = 0.35f; } }
                else { e.x += e.vx * dt; e.tx -= dt; if (e.tx <= 0) { e.tx = rr.r(0.3f, 0.5f); e.baseY = clampf(ay + rr.r(-50, 50), PF_Y + 30.0f, PF_B - 30); } e.y += clampf(e.baseY - e.y, -260 * dt, 260 * dt); }
                break;
            case E_HOLLY: {   // the Hollywood sign rolls along the bottom; its spotlights fire beams up at you
                e.x += e.vx * dt;
                if (e.shootT <= 0 && e.x < PF_R && e.x > 260) { float sx = e.x + rr.r(-80, 80), sy = e.y - e.hh; EShot sh; memset(&sh, 0, sizeof sh); float a = atan2f(ay - sy, ax - sx); sh.x = sx; sh.y = sy; sh.vx = cosf(a) * 420 * s; sh.vy = sinf(a) * 420 * s; sh.kind = 1; sh.life = 4; es.push_back(sh);
                    e.shootT = rr.r(1.0f, 1.6f) / s; g_au.play(S_LASER, 0.3f, 0.6f, 0.9f); }
                break; }
            case E_APIE:   // a fresh apple pie, steaming: hovers and lobs hot apples
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) e.state = 1; }
                else if (e.state == 1) { e.y += clampf(ay - e.y, -50 * dt, 50 * dt) + sinf(e.t * 2.5f) * 18 * dt; if (e.stateT <= 0) e.state = 2; }
                else e.x += 120 * dt;
                if (rr.chance(dt * 6)) part(P_PUFF, e.x + rr.r(-10, 10), e.y - 14, 0, -40, 0.6f, WHITE, 3);
                if (e.shootT <= 0 && e.x < PF_R - 20) { int n = wave >= 12 ? 3 : 2; for (int i = 0; i < n; i++) lob(e.x - 14, e.y - 8, ax, ay + (i - (n - 1) * 0.5f) * 45, 18); e.shootT = rr.r(1.5f, 2.2f) / s; g_au.play(S_PAPER, 0.3f, 0.6f, 0.7f); }
                break;
            case E_PICKUP:   // a lifted pickup roars down its lane, hitting bumps, the dog in the back chucking spare tires
                e.x += e.vx * dt; e.vy += 700 * dt; e.y += e.vy * dt; if (e.y >= e.baseY) { e.y = e.baseY; e.vy = rr.chance(0.02f) ? -rr.r(160, 240) : 0; }
                if (e.shootT <= 0 && e.x < PF_R - 30 && e.x > 280) { lob(e.x + 10, e.y - 20, ax, ay, 19); e.shootT = rr.r(1.8f, 2.6f) / s; g_au.play(S_HORN, 0.3f, 0.6f, 1.1f); }
                break;
            case E_B2: {   // the stealth bomber: fades in and out of sight, carpet-bombing as it goes
                e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 0.8f) * 8;
                if (e.stateT <= 0) { e.state ^= 1; e.stateT = e.state ? rr.r(1.2f, 2.0f) : rr.r(1.5f, 2.5f); }
                if (e.shootT <= 0 && e.x < PF_R - 30 && e.x > 160) { EShot sh; memset(&sh, 0, sizeof sh); sh.x = e.x + rr.r(-30, 30); sh.y = e.y + 8; sh.vx = e.vx * 0.6f; sh.vy = 40; sh.kind = 21; sh.life = 6; es.push_back(sh); e.shootT = rr.r(0.35f, 0.6f) / s; }
                break; }
            case E_F22:   // the Raptor screams through at full afterburner and fires a heat-seeker
                e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 1.5f + e.ph) * 10;
                if (e.shootT <= 0 && e.state == 0 && e.x < PF_R - 40) { enemyShot(e.x - 28, e.y + 2, ax, ay, 260 * s, 22); e.state = 1; g_au.play(S_PEW, 0.4f, 0.6f, 0.6f); }
                if (rr.chance(dt * 30)) part(P_PUFF, e.x + 28, e.y, 60, 0, 0.3f, 0xffff7722u, 3);
                break;
            case E_F35:   // the Lightning: comes in hot, hovers on its lift fan to line you up, fires, then blasts off
                if (e.state == 0) { e.x += e.vx * dt; e.vx = tmin(-60.0f, e.vx + 500 * dt); if (e.x <= e.tx) e.state = 1; }
                else if (e.state == 1) { e.baseY += clampf(ay - e.baseY, -110 * dt, 110 * dt); e.y = e.baseY + sinf(e.t * 4) * 2;
                    if (e.shootT <= 0) { for (int i = 0; i < 3; i++) enemyShot(e.x - 26, e.y + 2, ax, ay, (320 + i * 40.0f) * s, 0); e.shootT = rr.r(1.0f, 1.4f) / s; g_au.play(S_MUSKET, 0.35f, 0.6f, 1.7f); }
                    if (e.stateT <= 0) { e.state = 2; e.vx = -60; } }
                else { e.vx -= 900 * dt; e.x += e.vx * dt; }
                break;
            case E_CHINOOK:   // the twin-rotor workhorse: hovers in and drops supply crates on you
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) e.state = 1; }
                else if (e.state == 1) { e.baseY += clampf(ay - 90 - e.baseY, -40 * dt, 40 * dt); e.y = e.baseY + sinf(e.t * 2) * 4; if (e.stateT <= 0) e.state = 2; }
                else e.x += 100 * dt;
                if (e.shootT <= 0 && e.x < PF_R - 30) { lob(e.x - 10, e.y + 14, ax, ay, 20); if (wave >= 14) lob(e.x + 20, e.y + 14, ax, ay + 50, 20); e.shootT = rr.r(1.5f, 2.2f) / s; g_au.play(S_CLACK, 0.4f, 0.6f, 0.5f); }
                break;
            case E_SR71:   // the Blackbird: gone before you can blink. Hit it for a fortune.
                e.x += e.vx * dt; if (rr.chance(dt * 60)) part(P_PUFF, e.x + 40, e.y, 0, 0, 0.5f, 0xffaaaaaau, 3);
                break;
            case E_CART:   // a warehouse-club cart, piled high, flinging bulk toilet paper
                e.x += e.vx * dt; e.y = e.baseY + (((int)(e.t * 8)) & 1);
                if (e.shootT <= 0 && e.x < PF_R - 30 && e.x > 260) { int n = 2 + wave / 12; for (int i = 0; i < n; i++) lob(e.x - 10, e.y - 26, ax, ay + (i - (n - 1) * 0.5f) * 40, 23); e.shootT = rr.r(1.8f, 2.4f) / s; g_au.play(S_PAPER, 0.4f, 0.6f, 0.6f); }
                break;
            case E_CHICKSAND:   // a chicken sandwich flapping its bun, spraying waffle fries (closed Sundays)
                e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 3 + e.ph) * 28;
                if (e.shootT <= 0 && e.x < PF_R - 20 && e.x > 240) { for (int i = 0; i < 3; i++) enemyShot(e.x - 16, e.y, ax, ay, 250 * s, 24, (i - 1) * 0.16f); e.shootT = rr.r(1.6f, 2.2f) / s; g_au.play(S_PAPER, 0.3f, 0.6f, 1.4f); }
                break;
            case E_PYRAMID:   // the giant glass bait-shop pyramid slides in along the ground, casts lures from its apex and releases bass
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) { e.state = 1; popText(e.x, e.y - 80, "NOW OPEN!", C_GOLD, 1.4f); g_au.play(S_HORN, 0.6f, 0.4f, 0.6f); } }
                else if (e.state == 1) { if (e.stateT <= 0) e.state = 2;
                    if (e.shootT <= 0) { int n = 3 + wave / 10; for (int i = 0; i < n; i++) enemyShot(e.x, e.y - e.hh + 4, ax, ay, 260 * s, 29, (i - (n - 1) * 0.5f) * 0.14f);
                        if ((int)en.size() < 2900) { int m = 1 + wave / 14; for (int i = 0; i < m; i++) { Enemy& b = spawn(E_BASS, e.y + 20); b.x = e.x - 40 - i * 14.0f; } }
                        e.shootT = rr.r(1.8f, 2.4f) / s; g_au.play(S_PAPER, 0.4f, 0.6f, 0.5f); } }
                else e.x += 70 * dt;
                break;
            case E_BASS:   // a largemouth bass flopping across the floor in big leaps
                e.x += e.vx * dt; e.vy += 520 * dt; e.y += e.vy * dt;
                if (e.y > PF_B - e.hh - 2) { e.y = PF_B - e.hh - 2; e.vy = -rr.r(260, 380); }
                if (e.y < PF_Y + e.hh) { e.y = PF_Y + e.hh; e.vy = fabsf(e.vy); }
                break;
            case E_GRILL:   // a kettle grill on wheels, smoking, flinging racks of ribs
                e.x += e.vx * dt; e.y = e.baseY + (((int)(e.t * 6)) & 1);
                if (rr.chance(dt * 10)) part(P_PUFF, e.x + rr.r(-10, 10), e.y - 26, rr.r(-10, 10), -50, 1.0f, 0xffaaaaaau, 4);
                if (e.shootT <= 0 && e.x < PF_R - 30 && e.x > 240) { int n = wave >= 13 ? 3 : 2; for (int i = 0; i < n; i++) lob(e.x - 8, e.y - 24, ax, ay + (i - (n - 1) * 0.5f) * 50, 25); e.shootT = rr.r(1.6f, 2.3f) / s; g_au.play(S_PAPER, 0.4f, 0.6f, 0.5f); }
                break;
            case E_R66:   // a Route 66 shield cruising down a winding highway: zig-zags in sharp switchbacks
                e.x += e.vx * dt; e.tx -= dt; if (e.tx <= 0) { e.tx = rr.r(0.4f, 0.7f); e.vy = (e.vy > 0 ? -1 : 1) * rr.r(160, 240); }
                e.y += e.vy * dt;
                break;
            case E_SMORE:   // a marshmallow on a stick: hovers, catches fire, and flicks flaming goo
                if (e.state < 2) { if (e.x > e.tx) e.x += e.vx * dt; e.y += clampf(ay - e.y, -40 * dt, 40 * dt); }
                else e.x += 110 * dt;
                if (e.stateT <= 0 && e.state < 2) { e.state ^= 1; e.stateT = e.state ? 1.6f : rr.r(1.5f, 2.2f); if (e.t > 14) e.state = 2; }
                if (e.state == 1) { if (rr.chance(dt * 20)) part(P_SPARK, e.x + rr.r(-6, 6), e.y - 16, rr.r(-20, 20), -60, 0.4f, 0xffff7722u);
                    if (e.shootT <= 0) { enemyShot(e.x - 8, e.y - 14, ax, ay, 300 * s, 26); e.shootT = 0.5f / s; g_au.play(S_PEW, 0.25f, 0.6f, 0.5f); } }
                break;
            case E_PBJ:   // a PB&J floating by, lobbing globs of grape jelly
                e.x += e.vx * dt; e.y = e.baseY + sinf(e.t * 2.2f + e.ph) * 34;
                if (e.shootT <= 0 && e.x < PF_R - 20 && e.x > 240) { lob(e.x - 10, e.y, ax, ay, 27); e.shootT = rr.r(1.3f, 1.9f) / s; g_au.play(S_POP, 0.3f, 0.6f, 0.6f); }
                break;
            case E_RANCH:   // a ranch bottle: parks, then squirts a long stream of dressing that sweeps across your row
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) e.state = 1; }
                else if (e.state == 1) { e.baseY += clampf(ay - e.baseY, -45 * dt, 45 * dt); e.y = e.baseY; if (e.stateT <= 0) e.state = 2; }
                else e.x += 100 * dt;
                if (e.state == 1 && e.shootT <= 0) { e.ph += 1; enemyShot(e.x - 10, e.y - 18, ax, ay, 360 * s, 28, sinf(e.ph * 0.45f) * 0.25f); e.shootT = (fmodf(e.ph, 10) < 6 ? 0.09f : 0.9f) / s; if (fmodf(e.ph, 10) < 1) g_au.play(S_PAPER, 0.3f, 0.6f, 1.6f); }
                break;
            case E_DOGCART:   // a hot dog stand with an umbrella: parks and launches live hot dogs at you
                if (e.state == 0) { e.x += e.vx * dt; if (e.x <= e.tx) e.state = 1; }
                else if (e.state == 1) { if (e.stateT <= 0) e.state = 2; }
                else e.x += 80 * dt;
                if (e.state == 1 && e.shootT <= 0 && (int)en.size() < 2900) { int n = 1 + wave / 12; for (int i = 0; i < n; i++) { Enemy& d = spawn(E_HOTDOG, e.y - 20 + i * 12.0f); d.x = e.x - 20; } e.shootT = rr.r(1.6f, 2.2f) / s; g_au.play(S_POP, 0.4f, 0.6f, 0.8f); popText(e.x, e.y - 44, "GET 'EM WHILE THEY'RE HOT!", WHITE, 0.7f); }
                break;
            case E_ELEPHANT:   // big, slow, tough; hoses you down with a trunkful of water
                e.x += e.vx * dt; e.baseY += clampf(ay - e.baseY, -25 * dt, 25 * dt); e.y = e.baseY + sinf(e.t * 2) * 3;
                if (e.shootT <= 0 && e.x < PF_R - 20 && e.x > 240) { int n = 5 + wave / 8; for (int i = 0; i < n; i++) enemyShot(e.x - 34, e.y - 18, ax, ay, (200 + i * 25.0f) * s, 10, rr.r(-0.18f, 0.18f)); e.shootT = rr.r(2.2f, 3.0f) / s; g_au.play(S_HORN, 0.4f, 0.6f, 0.9f); }
                break;
        }
        if (e.type >= E_NEW0) genericThink(e, dt, ax, ay, s);
        if (e.dead) return;
        // nothing leaves through the top or bottom: clamp to the field (balloons bounce off the edges)
        float top = PF_Y + e.hh + (e.type == E_REDCOAT ? 6 : 2), bot = PF_B - e.hh - (e.type == E_BALLOON ? 20 : e.type == E_CARRIER ? 48 : e.type == E_REDCOAT ? 6 : 2);
        if (e.y < top) { e.y = top; if (e.vy < 0) e.vy = -e.vy; if (e.baseY < top) e.baseY = top; }
        if (e.y > bot) { e.y = bot; if (e.vy > 0) e.vy = -e.vy; if (e.baseY > bot) e.baseY = bot; }
        if (e.x < PF_X - 80 || e.x > PF_R + 300) e.dead = true;
    }

    // ---------------------------------------------------------------- update
    void update(float dt, float mouseY, bool held, bool pressed) {
        t += dt; float et = dt * enemyTime();
        for (int i = 0; i < PW_COUNT; i++) if (pw[i] > 0) { pw[i] -= dt; if (pw[i] <= 0) { pw[i] = 0; if (i == PW_SHIELD) shieldHits = 0; } }
        if (shake > 0) shake = tmax(0.0f, shake - dt * 30); if (flashT > 0) flashT -= dt; if (bannerT > 0) bannerT -= dt;
        if (streakT > 0) { streakT -= dt; if (streakT <= 0) streak = 0; }
        if (state == ST_TITLE) { updateParts(dt); if (rr.chance(dt * 1.2f)) { Enemy& e = spawn(E_BALLOON, rr.r(PF_Y + 100.0f, PF_B)); e.vy = -40; } for (auto& e : en) think(e, dt); cleanup(); return; }
        if (state == ST_PLAY) {
            aimY = clampf(mouseY, PF_Y + 6.0f, PF_B - 6); py = aimY - g_cap.my[CF_IDLE];
            if (invul > 0) invul -= dt; if (fireCd > 0) fireCd -= dt; if (shootAnim > 0) shootAnim -= dt;
            updateShooting(dt, held, pressed);
        } else if (state == ST_DEAD) { dieT += dt; if (dieT > 2.6f) { state = ST_OVER; overT = 0; if (score > hiscore) { hiscore = score; newHigh = true; } } }
        else if (state == ST_OVER) { overT += dt; }
        if (state == ST_SHOP) { updateParts(dt); return; }

        // spawning
        if (state == ST_PLAY && !cleared) {
            if (bossT > 0) { bossT -= dt; if (bossT <= 0 && pendingBoss) { pendingBoss = false; spawn(((wave / 11) & 1) ? E_MOTHER : E_KING, PF_Y + PF_H * 0.5f); } }
            int alive = 0; for (auto& e : en) if (!e.dead && EDEFS[e.type].hostile) alive++;
            if (toSpawn > 0 && alive < MAX_ALIVE) { spawnT -= et; if (spawnT <= 0) { spawnTick(); float k = extraSpawns(); int n = (int)k + (rr.chance(k - floorf(k)) ? 1 : 0); for (int i = 0; i < n && toSpawn > 0; i++) spawnTick(); spawnT = spawnInterval() * rr.r(0.6f, 1.4f); } }
            bonusT -= dt; if (bonusT <= 0) { bonusEvent(); bonusT = rr.r(7, 12); }
            // a wave is done once it has all spawned (and its boss is dead); the survivors stay and the next wave rolls in
            if (toSpawn <= 0 && !pendingBoss && !bossAlive()) { cleared = true; clearT = 2.5f; long long bonus = (long long)(50 * wave * cashMul()); cash += bonus; score += bonus;
                snprintf(banner, sizeof banner, "WAVE %d DONE!", wave); snprintf(banner2, sizeof banner2, "Bonus $%lld - more incoming", bonus); bannerT = 2.2f; g_au.play(S_CASH, 0.8f);
                if (wave == 22) { snprintf(banner, sizeof banner, "AMERICA IS SAVED!"); snprintf(banner2, sizeof banner2, "...but freedom never sleeps"); for (int i = 0; i < 12; i++) fireworkBurst(rr.r(150, PF_R - 50), rr.r(PF_Y + 50.0f, PF_B - 80), rr.r(20, 40)); } }
        }
        if (cleared && state == ST_PLAY) { clearT -= dt;
            spawnT -= et; if (spawnT <= 0 && wave >= 2 && en.size() < (size_t)MAX_ALIVE) { toSpawn = 1; spawnTick(); toSpawn = 0; spawnT = spawnInterval() * 2.5f; }   // it never goes quiet
            if (clearT <= 0) startWave(wave + 1); }
        if (levelT > 0 && state == ST_PLAY) { levelT -= dt; if (levelT <= 0) openShop(); }

        // allies: eagles + missiles
        if (state == ST_PLAY) {
            size_t ne = (size_t)(lv[U_EAGLE] + (pw[PW_EAGLE] > 0 ? 2 : 0)); while (eagles.size() < ne) { Eagle g = { px + 30, aimY, rr.r(0, 0.4f), rr.r(0, 6) }; eagles.push_back(g); } while (eagles.size() > ne) eagles.pop_back();
            static const float OX[6] = { 120, 120, 170, 170, 80, 80 }, OY[6] = { -60, 60, -105, 105, -120, 120 };
            for (size_t i = 0; i < eagles.size(); i++) { Eagle& g = eagles[i]; float tx = px + OX[i % 6], ty = aimY + OY[i % 6] + sinf((float)t * 3 + g.ph) * 10; g.x += (tx - g.x) * tmin(1.0f, dt * 7); g.y += (ty - g.y) * tmin(1.0f, dt * 7);
                g.shootT -= dt; if (g.shootT <= 0) { addBullet(g.x + 24, g.y - 2, 0, 900, 3, dmg()); g.shootT = tmax(0.12f, fireInterval() * 1.2f); } }
            updateGadgets(dt);
            if (lv[U_MISSILE]) { missileT -= dt; if (missileT <= 0) { Bullet* b = addBullet(px + 40, aimY - 20, -0.9f, 320, 2, 4.0f + 2 * lv[U_MISSILE]); if (b) { b->splash = 34; b->homing = 6; b->pierce = 0; b->bounce = 0; b->life = 3; }
                missileT = 3.0f * powf(0.72f, (float)(lv[U_MISSILE] - 1)); g_au.play(S_PEW, 0.35f, -0.5f, 0.5f); } }
        }

        // enemies
        { float ws = et * waveSpeed(); for (size_t i = 0; i < en.size(); i++) think(en[i], EDEFS[en[i].type].hostile ? ws : et); }
        // anything hostile that gets past the Captain costs a feather
        if (state == ST_PLAY) for (auto& e : en) if (!e.dead && EDEFS[e.type].hostile && !EDEFS[e.type].obstacle && e.x + e.hw < bodyX0()) {
            e.dead = true; bool hit = invul <= 0 && shieldHits == 0; hurtPlayer("got past"); if (hit) popText(px + 70, clampf(e.y, PF_Y + 20.0f, PF_B - 20), "GOT PAST!", 0xffff6060u, 1.2f); }
        if (state == ST_PLAY) for (auto& e : en) if (!e.dead && EDEFS[e.type].hostile && touchesPlayer(e.x, e.y, e.hw * 0.8f, e.hh * 0.8f)) {
            if (invul <= 0) { static const char* NM[E_TYPES] = { "balloon", "vulture", "bee", "redcoat", "drone", "taxman", "ufo", "blimp", "mothership", "king", "goldeagle", "carrier", "trash can", "camera pole", "traffic light", "burger", "clown", "scooter", "frenchman", "beetle",
                    "hot dog", "couch potato", "jell-o", "square", "mother-in-law", "rubber chicken",
                    "cowboy hat", "longhorn", "fried chicken", "sweet tea", "doc soda", "police car", "stock market", "bull", "bear", "donkey", "elephant", "constitution",
                    "washington", "lincoln", "teddy", "dollar", "rocket", "lander", "astronaut", "snowman", "gingerbread", "sleigh", "xmas tree", "turkey", "pie",
                    "firecracker", "bottle rocket", "liberty bell", "uncle sam",
                    "gold", "silver", "flag", "baseball", "pitcher", "football", "linebacker", "hollywood sign", "apple pie", "pickup truck",
                    "b-2", "f-22", "f-35", "chinook", "sr-71", "shopping cart", "chicken sandwich",
                    "grill", "route 66", "s'more", "pb&j", "ranch", "hot dog cart", "pyramid", "bass" };
                hurtPlayer(e.type >= E_NEW0 ? NDEFS[e.type - E_NEW0].hurt : NM[e.type]); if ((e.type >= E_NEW0 && (NDEFS[e.type - E_NEW0].flags & F_SMALL)) || e.type == E_BASEBALL || e.type == E_FOOTBALL || e.type == E_R66 || e.type == E_PBJ || e.type == E_BASS || e.type == E_SMORE ||e.type == E_DOLLAR || e.type == E_ROCKET || e.type == E_ASTRO || e.type == E_GINGER || e.type == E_TURKEY || e.type == E_PIE || e.type == E_CRACKER || e.type == E_BOTTLE || e.type == E_HAT || e.type == E_SODA || e.type == E_BULL || e.type == E_BEAR ||e.type == E_BEE || e.type == E_VULTURE || e.type == E_DRONE || e.type == E_BURGER || e.type == E_SCOOTER || e.type == E_BEETLE || e.type == E_HOTDOG || e.type == E_CHICKEN || e.type == E_JELLO) killEnemy(e); } }
        // the audit beam
        if (beamWarn > 0) { beamWarn -= et; if (beamWarn <= 0) { beamT = 0.6f; g_au.play(S_LASER, 1, 0.4f, 0.4f); shake = 10; } }
        if (beamT > 0) { beamT -= et; if (state == ST_PLAY && beamY + 14 > bodyY0() && beamY - 14 < bodyY1()) hurtPlayer("beam"); }
        // enemy shots
        for (auto& s : es) { if (s.dead) continue; if (isLob(s.kind)) s.vy += LOB_G * et;
            if (s.kind == 22 && s.life > 3.5f) { float a = atan2f(s.vy, s.vx), ta = atan2f(aimY + 10 - s.y, px + 40 - s.x), da = ta - a; while (da > PI) da -= 2 * PI; while (da < -PI) da += 2 * PI;   // the heat-seeker steers for 2.5s
                float sp = sqrtf(s.vx * s.vx + s.vy * s.vy); a += clampf(da, -1.6f * et, 1.6f * et); s.vx = cosf(a) * sp; s.vy = sinf(a) * sp; if (rr.chance(et * 30)) part(P_PUFF, s.x, s.y, 0, 0, 0.3f, 0xffaaaaaau, 2.5f); } s.x += s.vx * et; s.y += s.vy * et; s.life -= et; s.rot += et * 8;
            if (s.life <= 0 || s.x < PF_X - 20 || s.x > PF_R + 40 || s.y < PF_Y - 300 || s.y > PF_B + 30) { s.dead = true; continue; }
            float r = s.kind == 3 || s.kind == 4 || s.kind >= 6 ? 6.0f : s.kind == 2 ? 5.0f : 3.0f;
            if (state == ST_PLAY && touchesPlayer(s.x, s.y, r, r)) {
                if (s.kind == 2) { if (invul <= 0) { long long l = tmax(10LL, cash * 15 / 100); l = tmin(l, cash); cash -= l; char b[32]; snprintf(b, sizeof b, "AUDITED! -$%lld", l); popText(px + 60, aimY - 30, b, 0xffff6060u, 1.4f); g_au.play(S_DENY, 0.7f); invul = 0.4f; for (int i = 0; i < 5; i++) part(P_CONF, s.x, s.y, rr.r(-80, 80), rr.r(-120, 0), 0.8f, WHITE); } s.dead = true; }
                else if (invul <= 0) { hurtPlayer(shotName(s.kind)); if (s.kind == 4) { for (int i = 0; i < 10; i++) part(P_CONF, s.x, s.y, rr.r(-90, 90), rr.r(-140, 0), 0.6f, 0xffffee99u); popText(px + 60, aimY - 30, "PIED!", WHITE, 1.0f); } s.dead = true; } } }
        // bullets: enemies are bucketed into 32px columns first, so a bullet only tests what's in its own column
        buildGrid();
        shootPk.clear(); for (size_t i = 0; i < pk.size(); i++) if (!pk[i].dead && pk[i].kind != PK_COIN) shootPk.push_back((int)i);
        shootEs.clear(); for (size_t i = 0; i < es.size(); i++) { int k = es[i].kind; if (!es[i].dead && (k == 2 || k == 3 || k == 4 || k >= 6)) shootEs.push_back((int)i); }
        for (size_t i = 0; i < bl.size(); i++) {
            Bullet& b = bl[i]; if (b.dead) continue; b.life -= dt; if (b.life <= 0) { b.dead = true; continue; }
            if (b.homing > 0) { Enemy* best = 0; float bd = 1e9f; int c0 = gridIdx(b.x); for (int ci = c0; ci < tmin(GRID_N, c0 + 10) && !best; ci++) for (int ei : grid[ci]) { Enemy& e = en[ei]; if (e.dead || e.x < b.x - 20) continue; float dx = e.x - b.x, dy = e.y - b.y, d = dx * dx + dy * dy; if (d < bd) { bd = d; best = &e; } }
                if (best) { float sp = sqrtf(b.vx * b.vx + b.vy * b.vy), a = atan2f(b.vy, b.vx), ta = atan2f(best->y - b.y, best->x - b.x), da = ta - a; while (da > PI) da -= 2 * PI; while (da < -PI) da += 2 * PI;
                    a += clampf(da, -b.homing * dt, b.homing * dt); if (b.kind == 2) sp = tmin(sp + 900 * dt, 750.0f); b.vx = cosf(a) * sp; b.vy = sinf(a) * sp; } }
            if (b.kind == 2 && rr.chance(0.6f)) part(P_PUFF, b.x, b.y, 0, 0, 0.35f, 0xffd8d8d8u, 2.5f);
            if (b.kind >= K_SINE) { moveFunky(b, dt); if (b.dead) continue; }
            float sp = sqrtf(b.vx * b.vx + b.vy * b.vy) * dt; int steps = tmax(1, (int)(sp / 8));
            for (int k = 0; k < steps && !b.dead; k++) {
                b.x += b.vx * dt / steps; b.y += b.vy * dt / steps;
                if ((b.y < PF_Y + 2 && b.vy < 0) || (b.y > PF_B - 2 && b.vy > 0)) { if (b.bounce > 0) { b.bounce--; b.vy = -b.vy; } else { b.dead = true; break; } }
                if (b.kind == K_PIN && b.x > PF_R - 6 && b.vx > 0) b.vx = -b.vx;   // the pinball comes back off the right wall
                else if (b.kind != K_ORBIT && (b.x > PF_R + 10 || b.x < PF_X - 10)) { b.dead = true; break; }
                const std::vector<int>& col = gridCol(b.x);
                for (int ei : col) { Enemy& e = en[ei];
                    if (e.dead) continue; if (fabsf(b.x - e.x) > e.hw + 3 || fabsf(b.y - e.y) > e.hh + 3) continue;
                    bool seen = false; for (int h = 0; h < b.nhit; h++) if (b.hit[h] == e.uid) seen = true; if (seen) continue;
                    if (b.nhit < 6) b.hit[b.nhit++] = e.uid; else { for (int h = 0; h < 5; h++) b.hit[h] = b.hit[h + 1]; b.hit[5] = e.uid; }
                    float d = b.dmg; damageEnemy(e, d); part(P_DOT, b.x, b.y, rr.r(-80, 0), rr.r(-60, 60), 0.2f, 0xffffff80u);
                    if (b.splash > 0) { explode(b.x, b.y, b.splash, d * 0.6f, &e); if (b.kind == 1 || b.kind == K_DOG || b.kind == K_RAID || b.kind == K_CANDLE || b.kind == 2) fireworkBurst(b.x, b.y, b.kind == 2 ? 28.0f : 14.0f); }
                    if (b.kind == K_CRACK) { crackerPop(b); b.dead = true; break; }
                    if (b.pierce > 0) b.pierce--; else { b.dead = true; break; }
                }
                if (b.dead) break;
                for (int pi : shootPk) { Pickup& p = pk[pi]; if (p.dead) continue; if (fabsf(b.x - p.x) < 15 && fabsf(b.y - p.y) < 15) { collect(p); b.dead = true; break; } }
                if (b.dead) break;
                for (int si : shootEs) { EShot& s = es[si]; if (s.dead) continue; if (fabsf(b.x - s.x) < 8 && fabsf(b.y - s.y) < 8) { s.dead = true; puff(s.x, s.y, 2, 4); if (b.pierce > 0) b.pierce--; else { b.dead = true; break; } } }
            }
        }
        // pickups
        float cx = px + 40, cy = aimY + 10; float mag = 0.28f;
        for (auto& p : pk) { if (p.dead) continue; p.t += dt;
            if (p.kind == PK_COIN) { if (p.t > mag || state != ST_PLAY) { float dx = cx - p.x, dy = cy - p.y, d = sqrtf(dx * dx + dy * dy) + 0.01f; float a = 2600; p.vx += dx / d * a * dt; p.vy += dy / d * a * dt; p.vx *= 1 - 3 * dt; p.vy *= 1 - 3 * dt; if (d < 26 && state == ST_PLAY) collect(p); if (state != ST_PLAY && d < 26) p.dead = true; }
                else { p.vy += 500 * dt; } p.x += p.vx * dt; p.y += p.vy * dt; }
            else { p.x += p.vx * dt; p.y += sinf(p.t * 3) * 14 * dt; if (state == ST_PLAY && touchesPlayer(p.x, p.y, 10, 10)) collect(p); if (p.x < PF_X - 30) p.dead = true; } }
        updateParts(dt);
        cleanup();
    }
    void updateParts(float dt) {
        for (auto& p : pt) { p.life -= dt; p.x += p.vx * dt; p.y += p.vy * dt;
            switch (p.kind) { case P_DOT: case P_SPARK: p.vy += 300 * dt; p.vx *= 1 - 1.5f * dt; break; case P_CONF: p.vy += 260 * dt; p.vx *= 1 - 2 * dt; p.rot += dt * 10; break; case P_SHELL: p.vy += 900 * dt; p.rot += dt * 20; break;
                case P_FEATH: p.vy += 120 * dt; p.vy *= 1 - 2 * dt; p.vx *= 1 - 1.5f * dt; p.rot += dt * 3; break; case P_PUFF: p.size += dt * 10; break; default: break; } }
    }
    void cleanup() {
        en.erase(std::remove_if(en.begin(), en.end(), [](const Enemy& e) { return e.dead; }), en.end());
        bl.erase(std::remove_if(bl.begin(), bl.end(), [](const Bullet& b) { return b.dead; }), bl.end());
        es.erase(std::remove_if(es.begin(), es.end(), [](const EShot& s) { return s.dead; }), es.end());
        pk.erase(std::remove_if(pk.begin(), pk.end(), [](const Pickup& p) { return p.dead; }), pk.end());
        pt.erase(std::remove_if(pt.begin(), pt.end(), [](const Part& p) { return p.life <= 0; }), pt.end());
    }

    // ---------------------------------------------------------------- shop
    int price(int u) const { if (u == U_HEAL) return 40 + 15 * wave; int p = (int)(UPS[u].base * powf(1.5f, (float)lv[u])); return (p + 4) / 5 * 5; }
    void rollShop() {
        std::vector<int> c; for (int u = 0; u < U_COUNT; u++) { if (u == U_HEAL) { if (feathers < maxFeathers()) c.push_back(u); continue; } if (lv[u] < UPS[u].max) c.push_back(u); }
        for (int i = 0; i < 4; i++) shopItems[i] = -1;
        int n = 0, funky = 0;   // at most two funky guns per roll, so the basics (damage, barrels...) keep showing up
        while (n < 4 && !c.empty()) { int k = rr.i((int)c.size()); int u = c[k]; c.erase(c.begin() + k); bool f = isFunky(u); if (f && funky >= 2) continue; funky += f; shopItems[n++] = u; }
    }
    void openShop() { state = ST_SHOP; levelT = 0; rollShop(); rerollCost = 15 + level * 8; g_au.musicK = 0.5f; for (auto& p : pk) if (p.kind == PK_COIN) collect(p); }
    void closeShop() { state = ST_PLAY; g_au.musicK = 1; invul = tmax(invul, 0.8f); }   // the fight picks up right where it froze
    struct R { int x, y, w, h; bool in(int a, int b) const { return a >= x && b >= y && a < x + w && b < y + h; } };
    static R shopBox() { return { 150, PF_Y + 18, 500, 400 }; }
    static R shopItem(int i) { R b = shopBox(); return { b.x + 14, b.y + 58 + i * 64, b.w - 28, 56 }; }
    static R shopReroll() { R b = shopBox(); return { b.x + 14, b.y + b.h - 44, 160, 30 }; }
    static R shopNext() { R b = shopBox(); return { b.x + b.w - 174, b.y + b.h - 44, 160, 30 }; }
    void buy(int i) {
        int u = shopItems[i]; if (u < 0) return; int p = price(u); if (cash < p) { g_au.play(S_DENY, 0.6f); return; }
        cash -= p; g_au.play(S_BUY, 0.7f);
        if (u == U_HEAL) feathers = maxFeathers(); else { lv[u]++; if (u == U_FEATHER) feathers = maxFeathers(); if (u == U_MAG) ammo = magSize(); }
        shopItems[i] = -2;
    }
    void shopClick(int x, int y) {
        for (int i = 0; i < 4; i++) if (shopItem(i).in(x, y)) { buy(i); return; }
        if (shopReroll().in(x, y)) { if (cash >= rerollCost) { cash -= rerollCost; rerollCost += 10 + wave * 2; rollShop(); g_au.play(S_CLICK, 0.6f); } else g_au.play(S_DENY, 0.6f); return; }
        if (shopNext().in(x, y)) { g_au.play(S_CLICK, 0.6f); closeShop(); }
    }
};
static Game g;

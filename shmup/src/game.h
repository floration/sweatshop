// game.h - DEVIL'S GULCH: the danmaku. Playfield 384x448 (local pixels), 60 updates a second, fixed step.
// The stages, bosses, talk and story are in content.h; this is the machinery they run on.
#pragma once
#include "base.h"
#include "audio.h"
#include "sprites.h"

static const float PF_W = 384, PF_H = 448;
static const float PF_X = 32, PF_Y = 16;   // where the playfield sits in the 640x480 scene
static const float COLLECT_Y = 110;          // above this line every item flies to you
static const float MAX_POWER = 4.0f;

enum BShape { B_SMALL, B_ORB, B_BIG, B_RICE, B_STAR, B_SHELL };
static const Col RED = { 1, .22f, .16f, 1 }, ORANGE = { 1, .55f, .12f, 1 }, YELLOW = { 1, .88f, .3f, 1 }, GREEN = { .35f, 1, .45f, 1 },
    CYAN = { .35f, .9f, 1, 1 }, BLUE = { .35f, .5f, 1, 1 }, PURPLE = { .75f, .35f, 1, 1 }, PINK = { 1, .42f, .75f, 1 }, WHITE = { .96f, .96f, .96f, 1 },
    SAND = { .98f, .86f, .62f, 1 }, GOLD = { 1, .8f, .25f, 1 }, BONE = { .92f, .88f, .78f, 1 }, SILVER = { .9f, .87f, .8f, 1 }, PALE = { .7f, 1, .85f, 1 };

// ---- the run's settings
enum Mode { MODE_GAME, MODE_EXTRA, MODE_STAGE, MODE_SPELL };
static const int NSTAGE = 6;   // five in the main game, and the Extra stage
static const char* DIFF_NAME[5] = { "GREENHORN", "GUNSLINGER", "DESPERADO", "HELLBOUND", "EXTRA" };
static const char* DIFF_NOTE[5] = { "FOR FOLKS NEW TO THE TRAIL. SLOWER LEAD, FEWER BULLETS, AN EXTRA LIFE.",
    "THE WAY THE WEST WAS MEANT TO BE WON.", "FASTER AND THICKER. FOR THOSE WHO'VE SEEN A FEW DUELS.",
    "THE DEVIL'S OWN ODDS. TWO LIVES AND A SKY FULL OF LEAD.", "MIDNIGHT ON THE BONE FLATS." };
static const Col DIFF_COL[5] = { { .5f, 1, .5f, 1 }, { .5f, .8f, 1, 1 }, { 1, .6f, .3f, 1 }, { 1, .3f, .3f, 1 }, { .7f, 1, .85f, 1 } };
static const float DIFF_SPD[5] = { .78f, 1, 1.1f, 1.2f, 1.12f }, DIFF_DENS[5] = { .6f, 1, 1.25f, 1.5f, 1.3f }, DIFF_SCORE[5] = { .5f, 1, 1.5f, 2, 2 };
static const int DIFF_LIVES[5] = { 4, 3, 3, 2, 3 };

enum Weapon { W_PEACE, W_SCATTER, W_RIFLE, W_COUNT };
static const char* WEAPON_NAME[W_COUNT] = { "PEACEMAKER", "SCATTERGUN", "SHARPS RIFLE" };
static const char* WEAPON_NOTE[W_COUNT] = { "A TRUSTY SIX-GUN. A WIDE FAN OF LEAD, AND SPURS THAT HOME IN ON THE NEAREST VARMINT.",
    "A SAWN-OFF SHOTGUN. A HAIL OF PELLETS THAT FALLS SHORT, BUT HITS LIKE A MULE UP CLOSE.",
    "A BUFFALO RIFLE. FEW HEAVY ROUNDS STRAIGHT AHEAD THAT PUNCH CLEAN THROUGH THE SMALL FRY." };

// ---- the general store's stock (bought between stages with bounty cash)
enum Up { U_LIFE, U_BOMB, U_DMG, U_RATE, U_SPUR, U_MAGNET, U_LUCK, U_OIL, U_BADGE, U_SODA, U_COUNT };
struct UpInfo { const char* name; const char* note; int max; int price[4]; int sprite; Col tint; };
static const UpInfo UPS[U_COUNT] = {
    { "SHERIFF'S STAR", "ONE MORE LIFE.", 99, { 450, 650, 850, 1000 }, SP_LIFE, { 1, 1, 1, 1 } },
    { "DYNAMITE", "ONE MORE STICK OF DYNAMITE.", 99, { 150, 200, 250, 300 }, SP_DYNAMITE, { 1, 1, 1, 1 } },
    { "HOLLOW POINTS", "EVERY SHOT HITS 10% HARDER.", 3, { 300, 500, 750, 750 }, SP_I_HOLLOW, { 1, 1, 1, 1 } },
    { "OILED HAMMER", "YOU FIRE 12% FASTER.", 3, { 300, 500, 750, 750 }, SP_I_GUN, { 1, 1, 1, 1 } },
    { "SILVER SPURS", "YOUR SPURS HIT 30% HARDER.", 2, { 250, 450, 450, 450 }, SP_LIFE, { .8f, .88f, 1, 1 } },
    { "HORSESHOE MAGNET", "ITEMS JUMP TO YOU FROM FURTHER AWAY.", 2, { 200, 350, 350, 350 }, SP_I_SHOE, { 1, 1, 1, 1 } },
    { "LUCKY COIN", "25% MORE BOUNTY CASH FROM EVERYTHING.", 2, { 200, 400, 400, 400 }, SP_COIN, { 1, .75f, .4f, 1 } },
    { "SNAKE OIL", "MORE TIME TO LIGHT DYNAMITE WHEN YOU'RE HIT.", 2, { 250, 450, 450, 450 }, SP_I_BOTTLE, { .55f, 1, .55f, 1 } },
    { "TIN BADGE", "START EVERY STAGE WITH A SHIELD THAT STOPS ONE HIT.", 1, { 400, 400, 400, 400 }, SP_LIFE, { .7f, .7f, .75f, 1 } },
    { "SARSAPARILLA", "ONE WHOLE POWER LEVEL, RIGHT NOW.", 99, { 120, 160, 200, 240 }, SP_I_BOTTLE, { 1, .6f, .35f, 1 } },
};

// ---- what's kept on disk: records and unlocks (shmup.sav)
static const int CARD_MAX = 64;
struct Save {
    long long hi[5] = {};        // per difficulty; [4] is the Extra stage
    int clears[5] = {}, goodEnd = 0, reached = 0;
    int extra = 0, hell = 0, scatter = 0, rifle = 0;
    int heard[MU_COUNT] = {};
    int seen[CARD_MAX] = {}, tries[CARD_MAX] = {}, caps[CARD_MAX] = {};
    int lastDiff = 1, lastWeapon = 0;
};

struct Bullet {
    vec2 p; float ang, spd, acc, angv, minSpd, maxSpd, grav, gy; int shape; Col col; float r, size; int t, delay; bool grazed, alive;
    int evT, evType; float evSpd, evAng; int keep; float spin; int evN, evShape; Col evCol;
};
enum { EV_NONE, EV_AIM, EV_BURST, EV_EMIT };   // at evT: turn on you / burst into a ring / (from evT on) shed rings every evN frames
struct Shot { vec2 p, v; float dmg; int kind, life, lastHit; bool alive, pierce; };
struct Item { vec2 p, v; int type; bool magnet, alive; int t; };
enum ItemT { I_POWER, I_POINT, I_STAR, I_BIGPOWER, I_BOMB, I_LIFE, I_RAPID, I_SILVER, I_BADGE, I_LASSO, I_DEADEYE };
static const char* PICKUP_NAME[5] = { "RAPID FIRE", "SILVER BULLETS", "SHERIFF BADGE", "LASSO", "DEAD EYE" };
struct Part { vec2 p, v; float life, max, size, rot, vr; Col c; int mode; float grow; };
struct Popup { vec2 p; char txt[24]; int t; Col c; };
struct Lane { float pos; int t, dir; bool vert; Col col; };   // a warning stripe, then a stream of bullets: a ghost train, or lightning
struct Ring { vec2 p; int n; float a0, spd; int shape; Col col; };

struct Game;
struct Enemy {
    int type, sprite; vec2 p, v; float hp, maxhp, r, scale; int t; bool alive, big; int drops; float a, b, c; int flashT, uid, warn; Col tint;
    std::function<void(Game&, Enemy&)> ai;
};
struct Phase { const char* card; float hp; int time; long long bonus; std::function<void(Game&, int)> fn; };
struct Boss {
    bool active = false; int id = 0, sprite = 0, phase = 0, t = 0, timeLeft = 0, pause = 0, dying = 0; vec2 p, from, to; int mt = 0, mT = 1;
    float hp = 1, maxhp = 1; bool capture = true; const char* name = ""; const char* title = ""; Col col; std::vector<Phase> phases; float a = 0, b = 0; int k = 0, k2 = 0, hitT = 0;
    bool isCard() const { return active && phase < (int)phases.size() && phases[phase].card; }
};
struct DLine { int who; const char* t; };   // who: 0 you, 1 the boss
struct Input { bool up, down, left, right, shot, bomb, focus, pShot, pBomb, skip; };

// GS_TALK2: the words after the duel. GS_SHOP: the main loop opens the store. GS_END: a run is won. GS_DONE: practice over.
enum GState { GS_PLAY, GS_DIALOG, GS_BOSS, GS_AFTER, GS_TALK2, GS_CLEAR, GS_OVER, GS_END, GS_SHOP, GS_DONE };
static const char* STAGE_NAME[NSTAGE] = { "TUMBLEWEED TRAIL", "BITTERWELL GHOST TOWN", "SILVER CREEK MINE", "THUNDERHEAD PLAINS", "HELLFIRE MESA", "THE BONE FLATS" };
static const char* STAGE_SUB[NSTAGE] = { "DUST ON THE WIND, LEAD IN THE AIR", "WHERE THE BELL TOLLS FOR NOBODY", "DEEP DOWN WHERE THE CANARIES WON'T GO",
    "THE STORM THAT FOLLOWS A MAN", "THE CLOCK STRIKES TWELVE", "MIDNIGHT, NEW MOON, NO WITNESSES" };
static const int STAGE_MUS[NSTAGE] = { MU_DUST, MU_BITTER, MU_MINE, MU_THUNDER, MU_HELL, MU_TITLE };
static const int BOSS_MUS[NSTAGE] = { MU_NOON, MU_SUNDOWN, MU_NOON, MU_SUNDOWN, MU_DEVIL, MU_PALE };
static int cardId(int boss, int phase) { return boss * 8 + phase; }

struct Game {
    Audio* A = 0; Save* sv = 0; float now = 0;
    int mode = MODE_GAME, diff = 1, weapon = 0;   // diff 4 is the Extra stage's own level
    int stage = 0, frame = 0, state = GS_PLAY, stateT = 0;
    vec2 pp; int lives = 3, bombs = 3; float power = 1; int invuln = 0, dying = 0, bombT = 0, deathbombT = 0; bool focus = false; float lean = 0; int stageMisses = 0, stageBombs = 0;
    float shotAcc = 0; int volley = 0;
    int rapidT = 0, silverT = 0, deadT = 0, lassoT = 0, shield = 0, shieldFx = 0; float windX = 0; int pickupKills = 0, uidNext = 1;
    int cash = 0, cashTotal = 0, up[U_COUNT] = {};
    std::vector<Bullet> bu; std::vector<Shot> sh; std::vector<Enemy> en; std::vector<Item> it; std::vector<Part> pa; std::vector<Popup> pops; std::vector<Lane> lanes; std::vector<Ring> pend;
    Boss boss; long long score = 0, hiscore = 0; int graze = 0, points = 0, stageGraze = 0, stagePoints = 0, continues = 0, extendIdx = 0;
    float scroll = 0, stageVis = 0; float flash = 0, shake = 0; vec2 bombP; bool god = false; int hitsTaken = 0;
    std::vector<DLine> dlg; int dlgI = 0, dlgT = 0; char banner[64] = ""; char sub[64] = ""; int bannerT = 0; Col bannerCol = SAND;
    char cardMsg[48] = ""; int cardMsgT = 0; long long cardMsgBonus = 0; int titleT = 0; long long clearBonus = 0; int clearCash = 0;
    int spBoss = 0, spPhase = 0; bool spCaptured = false;
    bool gameOver = false, won = false;

    // ---------------------------------------------------------------- helpers
    void sfx(int id, float g, float x = PF_W * .5f, float rate = 1, float gap = 0) { if (A) A->play(id, g, (x / PF_W) * 1.4f - .7f, rate, now, gap); }
    void music(int id, bool restart = false) { if (A) A->music(id, restart); }
    float sm() const { return DIFF_SPD[diff]; }
    int dn(int n) const { return tmax(1, (int)lrintf(n * DIFF_DENS[diff])); }
    int tier() const { static const int T[NSTAGE] = { 0, 1, 1, 2, 2, 3 }; return T[stage]; }
    float aim(vec2 from) const { return angleOf(pp - from); }
    Bullet& shoot(vec2 p, float ang, float spd, int shape, Col col) {
        Bullet b; memset(&b, 0, sizeof b); b.p = p; b.ang = ang; b.spd = spd * sm(); b.minSpd = -100; b.maxSpd = 100; b.shape = shape; b.col = col; b.alive = true; b.delay = 8;
        static const float R[6] = { 2.4f, 4.2f, 9.5f, 2.8f, 3.6f, 2.8f }, S[6] = { 4.5f, 7.5f, 15, 7.5f, 8, 8 };
        b.r = R[shape]; b.size = S[shape]; b.spin = (shape == B_STAR) ? (rnd() < .5f ? .08f : -.08f) : 0;
        bu.push_back(b); return bu.back();
    }
    void ring(vec2 p, int n, float a0, float spd, int shape, Col col) { n = dn(n); for (int i = 0; i < n; i++) shoot(p, a0 + TAU * i / n, spd, shape, col); }
    void fan(vec2 p, int n, float spread, float a, float spd, int shape, Col col) { if (n > 1) n = tmax(2, dn(n)); for (int i = 0; i < n; i++) shoot(p, a + (n > 1 ? spread * (i / (float)(n - 1) - .5f) : 0), spd, shape, col); }
    // a stick of dynamite (or a boulder): flies, then bursts into a ring
    Bullet& lob(vec2 p, float ang, float spd, int fuse, int n, float bspd, Col c, Col bc, int bshape = B_SMALL) {
        Bullet& q = shoot(p, ang, spd, B_BIG, c); q.evT = fuse; q.evType = EV_BURST; q.evN = n; q.evSpd = bspd; q.evCol = bc; q.evShape = bshape; q.acc = -spd * sm() / (fuse * 1.4f); q.minSpd = .2f; return q;
    }
    void lane(float pos, int dir, bool vert, Col col) { Lane L; L.pos = pos; L.t = 0; L.dir = dir; L.vert = vert; L.col = col; lanes.push_back(L); sfx(vert ? S_UI : S_UI, .25f, vert ? pos : (dir > 0 ? 0.0f : PF_W), vert ? .7f : .5f); }
    void spark(vec2 p, int n, Col c, float spd = 3, float size = 3) { for (int i = 0; i < n; i++) { Part q; memset(&q, 0, sizeof q); q.p = p; q.v = dir(rnd(0, TAU)) * rnd(.3f, spd); q.life = q.max = rnd(14, 30); q.size = rnd(size * .5f, size); q.c = c; q.mode = 3; pa.push_back(q); } }
    void ringFx(vec2 p, Col c, float size, int life, float grow) { Part q; memset(&q, 0, sizeof q); q.p = p; q.life = q.max = (float)life; q.size = size; q.c = c; q.mode = 6; q.grow = grow; pa.push_back(q); }
    void boom(vec2 p, float s, Col c) { spark(p, (int)(10 * s), c, 3.5f * s, 4 * s); spark(p, (int)(6 * s), WHITE, 2 * s, 3 * s); ringFx(p, c, 6 * s, 22, 2.2f * s); Part q; memset(&q, 0, sizeof q); q.p = p; q.life = q.max = 18; q.size = 26 * s; q.c = c; q.mode = 3; pa.push_back(q); }
    void popup(vec2 p, Col c, const char* fmt, ...) { if (pops.size() > 10) return; Popup u; u.p = p; u.t = 50; u.c = c; va_list a; va_start(a, fmt); vsnprintf(u.txt, sizeof u.txt, fmt, a); va_end(a); pops.push_back(u); }
    void drop(vec2 p, int type, int n = 1) { for (int i = 0; i < n; i++) { Item k; k.p = p + V2(rnd(-14, 14), rnd(-10, 6)); k.v = V2(rnd(-.6f, .6f), -rnd(2.2f, 3.2f)); k.type = type; k.magnet = false; k.alive = true; k.t = 0; it.push_back(k); } }
    void dropPickup(vec2 p) { int t = I_RAPID + rndi(5); if (t == I_BADGE && shield >= 2) t = I_RAPID; drop(p, t); }
    void addScore(long long s) {
        score += s; if (score > hiscore) hiscore = score;
        static const long long EXT[4] = { 2000000, 6000000, 12000000, 20000000 };
        while (extendIdx < 4 && score >= EXT[extendIdx]) { extendIdx++; lives = tmin(lives + 1, 8); sfx(S_EXTEND, .5f); popup(pp + V2(0, -30), GOLD, "EXTEND!"); }
    }
    int addCash(int v) { if (mode != MODE_GAME) return 0; int g = (int)(v * (1 + .25f * up[U_LUCK]) + .5f); cash += g; cashTotal += g; return g; }
    // every bullet on screen turns into a little star that flies to you
    void cancelBullets(bool items) {
        for (Bullet& b : bu) if (b.alive) { if (items) { Item k; k.p = b.p; k.v = V2(0, 0); k.type = I_STAR; k.magnet = true; k.alive = true; k.t = 0; it.push_back(k); } Part q; memset(&q, 0, sizeof q); q.p = b.p; q.life = q.max = 14; q.size = b.size * 1.6f; q.c = b.col; q.mode = 3; pa.push_back(q); b.alive = false; }
        lanes.clear(); pend.clear();
    }

    // ---------------------------------------------------------------- enemies (content.h)
    Enemy& spawn(int sprite, vec2 p, float hp, std::function<void(Game&, Enemy&)> ai, float r = 10, float scale = 1, int drops = 1) {
        Enemy e; e.type = 0; e.sprite = sprite; e.p = p; e.v = V2(0, 0); e.hp = e.maxhp = hp; e.r = r; e.scale = scale; e.t = 0; e.alive = true; e.big = false; e.drops = drops; e.a = e.b = e.c = 0; e.flashT = 0; e.uid = uidNext++; e.warn = 0; e.tint = C(1, 1, 1); e.ai = ai;
        en.push_back(e); return en.back();
    }
    void bandit(vec2 from, vec2 to, int stay, int n, float spd, Col col, int every = 40, int sprite = SP_BANDIT);
    void vulture(vec2 from, float ang, float turn, Col col, int sprite = SP_VULTURE);
    void tumble(float y, int side);
    void cactus(float x);
    void ghost(float x, Col col);
    void imp(vec2 from, vec2 to);
    void wagon(int kind);
    void miner(vec2 from, vec2 to, int stay);
    void bat(float x, Col col);
    void cart(float y, int dir);
    void coil(float x, Col col);
    void buffalo(float x, Col tint);
    void killEnemy(Enemy& e);
    void stageScript();
    void setBanner(const char* a, const char* b, Col c) { snprintf(banner, sizeof banner, "%s", a); snprintf(sub, sizeof sub, "%s", b); bannerT = 150; bannerCol = c; }

    // ---------------------------------------------------------------- bosses (content.h)
    void bossMove(float x, float y, int frames) { boss.from = boss.p; boss.to = V2(x, y); boss.mt = 0; boss.mT = tmax(1, frames); }
    void bossWander(int frames) { bossMove(clampf(pp.x + rnd(-60, 60), 80, PF_W - 80), rnd(70, 130), frames); }
    void setupBoss(int id);
    std::vector<DLine> preTalk(int id);
    std::vector<DLine> postTalk(int id);
    void startDialog() {
        if (state != GS_PLAY) return;
        state = GS_DIALOG; stateT = 0; dlgI = 0; dlgT = 0; setupBoss(stage); dlg = preTalk(stage); music(BOSS_MUS[stage]);
    }
    void startPhase(int i) {
        Boss& b = boss; b.phase = i; b.t = 0; b.k = 0; b.k2 = 0; b.a = 0; b.b = 0; b.capture = true; b.pause = 60; b.hp = b.maxhp = b.phases[i].hp; b.timeLeft = b.phases[i].time; lanes.clear(); windX = 0;
        bossMove(PF_W * .5f, 110, 50);
        if (b.phases[i].card) { sfx(S_CARD, .5f); ringFx(b.p, b.col, 30, 40, 6); if (sv && mode != MODE_STAGE) { int c = cardId(b.id, i); if (c < CARD_MAX) { sv->seen[c] = 1; sv->tries[c]++; } } }
    }
    long long cardBonus(const Phase& ph) const { return (long long)(ph.bonus * (stage + 1) * DIFF_SCORE[diff]) / 10 * 10; }
    void endPhase(bool killed) {
        Boss& b = boss; const Phase& ph = b.phases[b.phase];
        cancelBullets(true); windX = 0;
        bool cap = killed && b.capture;
        if (ph.card) {
            if (cap) { long long bonus = cardBonus(ph); addScore(bonus); snprintf(cardMsg, sizeof cardMsg, "SPELL CARD BONUS!"); cardMsgBonus = bonus; sfx(S_EXTEND, .4f); int c = addCash(60 + 20 * stage); if (c) popup(b.p + V2(0, 30), GOLD, "+$%d", c);
                if (sv && mode != MODE_STAGE) { int id = cardId(b.id, b.phase); if (id < CARD_MAX) sv->caps[id]++; } }
            else { snprintf(cardMsg, sizeof cardMsg, killed ? "BONUS FAILED" : "TIME OUT"); cardMsgBonus = 0; }
            cardMsgT = 150;
        }
        if (mode == MODE_SPELL) { spCaptured = cap; boom(b.p, 3, b.col); sfx(S_BIGBOOM, .6f, b.p.x); b.active = false; state = GS_DONE; stateT = 0; return; }
        if (killed) { drop(b.p, I_POWER, 4); drop(b.p, I_POINT, 6); }
        boom(b.p, 1.5f, b.col); sfx(S_BOOM, .4f, b.p.x);
        if (b.phase + 1 < (int)b.phases.size()) startPhase(b.phase + 1);
        else { b.dying = 1; sfx(S_BIGBOOM, .7f, b.p.x); shake = 10; flash = .6f; addScore((long long)(1000000 * (stage + 1) * DIFF_SCORE[diff])); int c = addCash(120); if (c) popup(b.p + V2(0, 40), GOLD, "+$%d", c); }
    }
    void bossUpdate() {
        Boss& b = boss; if (!b.active) return;
        if (b.mt < b.mT) { b.mt++; float k = smooth(0, (float)b.mT, (float)b.mt); b.p = b.from + (b.to - b.from) * k; }
        if (b.dying) {
            b.dying++; if (b.dying % 6 == 0) boom(b.p + V2(rnd(-30, 30), rnd(-30, 30)), 1.2f, rnd() < .5f ? b.col : WHITE);
            if (b.dying % 12 == 0) sfx(S_BOOM, .3f, b.p.x, rnd(.8f, 1.2f));
            if (b.dying > 100) { boom(b.p, 4, b.col); b.active = false; flash = 1; shake = 14; state = GS_AFTER; stateT = 0; drop(b.p, I_LIFE); drop(b.p, I_POINT, 16); }
            return;
        }
        if (state != GS_BOSS) return;
        if (b.pause > 0) { b.pause--; return; }
        b.phases[b.phase].fn(*this, b.t); b.t++;
        if (--b.timeLeft <= 0) { endPhase(false); return; }
        if (b.timeLeft < 600 && b.timeLeft % 60 == 0) sfx(S_UI, .35f, PF_W * .5f, b.timeLeft < 300 ? 1.5f : 1.0f);
        if (b.hp <= 0) endPhase(true);
    }

    // ---------------------------------------------------------------- flow
    void newRun(int m, int d, int w, int s) {
        mode = m; diff = d; weapon = w; lives = DIFF_LIVES[d]; bombs = 3; power = 1; score = 0; graze = 0; points = 0; continues = 0; extendIdx = 0; gameOver = won = false;
        cash = cashTotal = 0; memset(up, 0, sizeof up); shield = 0; hitsTaken = 0;
        if (m == MODE_STAGE) power = tmin(MAX_POWER, 1.0f + s * .75f);
        if (m == MODE_EXTRA) power = MAX_POWER;
        startStage(s);
    }
    void clearField() { bu.clear(); sh.clear(); en.clear(); it.clear(); pa.clear(); pops.clear(); lanes.clear(); pend.clear(); boss = Boss(); }
    void startStage(int s) {
        stage = s; frame = 0; state = GS_PLAY; stateT = 0; clearField();
        pp = V2(PF_W * .5f, PF_H - 50); invuln = 120; dying = 0; bombT = 0; deathbombT = 0; stageMisses = stageBombs = 0; stageGraze = stagePoints = 0; bombs = tmax(bombs, 3); stageVis = (float)s;
        rapidT = silverT = deadT = lassoT = 0; windX = 0; pickupKills = 0; if (up[U_BADGE]) shield = tmax(shield, 1);
        setBanner(STAGE_NAME[s], STAGE_SUB[s], s == 5 ? PALE : SAND); bannerT = 240; titleT = 0; cardMsgT = 0;
        music(STAGE_MUS[s], true);
        if (sv && mode == MODE_GAME) sv->reached = tmax(sv->reached, s);
    }
    // the Wanted Board: one spell card on its own
    void startSpell(int bossId, int phase, int d, int w) {
        mode = MODE_SPELL; diff = d; weapon = w; spBoss = bossId; spPhase = phase; spCaptured = false;
        lives = 9; bombs = 3; power = MAX_POWER; score = 0; graze = 0; points = 0; continues = 0; extendIdx = 4; cash = 0; memset(up, 0, sizeof up); shield = 0; hitsTaken = 0;
        stage = bossId; frame = 0; stateT = 0; clearField(); stageVis = (float)stage; stageMisses = stageBombs = 0;
        pp = V2(PF_W * .5f, PF_H - 50); invuln = 120; dying = 0; bombT = 0; deathbombT = 0; rapidT = silverT = deadT = lassoT = 0; windX = 0;
        setupBoss(bossId); boss.p = V2(PF_W * .5f, 110); boss.mt = boss.mT; state = GS_BOSS; startPhase(phase); boss.pause = 70;
        music(BOSS_MUS[bossId], true); bannerT = 0;
    }
    void die() {
        dying = 0; lives--; stageMisses++; if (boss.active) boss.capture = false;
        boom(pp, 2.5f, RED); sfx(S_DEATH, .6f, pp.x); shake = 8; flash = .3f;
        float lost = tmin(power - 1, .5f); if (mode == MODE_SPELL) lost = 0; power -= lost; drop(pp + V2(0, -40), I_POWER, (int)(lost / .05f) > 0 ? tmin(5, (int)(lost / .05f)) : 0);
        rapidT = silverT = deadT = 0;
        for (Bullet& b : bu) if (b.alive && len(b.p - pp) < 120) { b.alive = false; spark(b.p, 2, b.col, 1.5f, 3); }
        if (mode == MODE_SPELL) lives = 9;
        if (lives < 0) { if (god) { lives = 3; } else { gameOver = true; state = GS_OVER; stateT = 0; lives = 0; return; } }
        bombs = tmax(bombs, 3); pp = V2(PF_W * .5f, PF_H - 40); invuln = 180;
    }
    void useBomb() {
        bombs--; stageBombs++; bombT = 150; invuln = tmax(invuln, 210); bombP = V2(pp.x, tmax(60.0f, pp.y - 130)); if (boss.active) boss.capture = false;
        sfx(S_DYNAMITE, .7f, pp.x); deathbombT = 0; dying = 0;
    }
    void hitPlayer() {
        if (invuln > 0 || dying || bombT > 0) return;
        hitsTaken++; if (god) { invuln = 30; popup(pp, RED, "HIT"); return; }
        if (shield > 0) {   // the badge takes the bullet
            shield--; invuln = 100; shieldFx = 40; sfx(S_SHIELD, .6f, pp.x); popup(pp + V2(0, -24), SILVER, "BADGE!"); ringFx(pp, SILVER, 10, 30, 4);
            for (Bullet& b : bu) if (b.alive && len(b.p - pp) < 70) { b.alive = false; spark(b.p, 2, b.col, 1.5f, 3); }
            if (boss.active) boss.capture = false;
            return;
        }
        dying = 1; deathbombT = 9 + 6 * up[U_OIL]; sfx(S_RICOCHET, .5f, pp.x);
    }
    void enterClear() {
        state = GS_CLEAR; stateT = 0; float m = DIFF_SCORE[diff];
        clearBonus = (long long)((2000000LL * (stage + 1) + (long long)stageGraze * 1000 + (long long)stagePoints * 2000 + (stageMisses == 0 ? 3000000 : 0)) * m) / 10 * 10;
        addScore(clearBonus); clearCash = addCash(100 + (stageMisses == 0 ? 80 : 0) + (stageBombs == 0 ? 40 : 0)); sfx(S_EXTEND, .5f);
    }

    void update(const Input& in) {
        now += 1 / 60.0f; frame++; stateT++;
        if (flash > 0) flash = tmax(0.0f, flash - .04f); if (shake > 0) shake = tmax(0.0f, shake - .5f);
        if (bannerT > 0) bannerT--; if (cardMsgT > 0) cardMsgT--; if (shieldFx > 0) shieldFx--;
        float sspd = state == GS_BOSS || state == GS_DIALOG ? .6f : 1.2f; scroll += sspd;
        stageVis += ((float)stage - stageVis) * .02f;
        if (state == GS_OVER || state == GS_END || state == GS_SHOP || (state == GS_DONE && mode != MODE_SPELL)) { updateFx(); return; }

        // ---- you
        bool canAct = !dying;
        focus = in.focus;
        if (canAct) {
            float sp = focus ? 2.0f : 4.4f; vec2 d = V2((in.right ? 1.0f : 0.0f) - (in.left ? 1.0f : 0.0f), (in.down ? 1.0f : 0.0f) - (in.up ? 1.0f : 0.0f));
            if (d.x && d.y) d *= .7071f; pp += d * sp; pp.x += windX; pp.x = clampf(pp.x, 8, PF_W - 8); pp.y = clampf(pp.y, 20, PF_H - 16);
            lean += (d.x - lean) * .2f;
        }
        if (invuln > 0) invuln--;
        if (rapidT > 0) rapidT--; if (silverT > 0) silverT--; if (deadT > 0) deadT--; if (lassoT > 0) lassoT--;
        if (dying) { if (in.pBomb && bombs > 0) useBomb(); else if (--deathbombT <= 0) die(); }
        else if (in.pBomb && bombs > 0 && bombT == 0 && state != GS_DIALOG && state != GS_TALK2 && state != GS_CLEAR && state != GS_DONE) useBomb();
        bool canShoot = !dying && in.shot && (state == GS_PLAY || state == GS_BOSS || state == GS_AFTER);
        if (canShoot) {
            shotAcc += (1 / 3.0f) * (1 + .12f * up[U_RATE]) * (rapidT > 0 ? 1.7f : 1.0f);
            int n = 0; while (shotAcc >= 1 && n++ < 2) { shotAcc -= 1; fire(); volley++; }
        } else shotAcc = tmin(shotAcc, .99f);
        if (bombT > 0) updateBomb();

        // ---- the script
        if (state == GS_PLAY) stageScript();
        if (state == GS_DIALOG || state == GS_TALK2) {
            dlgT++;
            if ((in.pShot && dlgT > 10) || in.skip || dlgT > 360) { dlgI++; dlgT = 0; sfx(S_UI, .2f); }
            if (dlgI >= (int)dlg.size()) {
                if (state == GS_DIALOG) { state = GS_BOSS; stateT = 0; startPhase(0); boss.pause = 30; }
                else enterClear();
            }
        }
        if (state == GS_AFTER && stateT > 150) { dlg = postTalk(stage); dlgI = 0; dlgT = 0; if (dlg.empty() || mode == MODE_STAGE) enterClear(); else { state = GS_TALK2; stateT = 0; } }
        if (state == GS_CLEAR && stateT > 300) {
            if (mode == MODE_GAME && stage < 4) { state = GS_SHOP; stateT = 0; }
            else if (mode == MODE_GAME || mode == MODE_EXTRA) { state = GS_END; stateT = 0; won = true; }
            else { state = GS_DONE; stateT = 0; }
            return;
        }
        bossUpdate();

        // ---- your shots
        if (boss.hitT > 0) boss.hitT--;
        for (Shot& s : sh) {
            if (!s.alive) continue;
            if (s.kind == 1) {   // the Peacemaker's spurs home in a little
                vec2 tgt; float bd = 1e9f; bool have = false;
                for (Enemy& e : en) if (e.alive && e.p.y > 0) { float d = len(e.p - s.p); if (d < bd) { bd = d; tgt = e.p; have = true; } }
                if (boss.active && !boss.dying) { float d = len(boss.p - s.p); if (d < bd) { tgt = boss.p; have = true; } }
                if (have) { vec2 want = norm(tgt - s.p) * 9.0f; s.v = s.v + (want - s.v) * .12f; }
            }
            s.p += s.v; if (s.life > 0 && --s.life == 0) { s.alive = false; continue; }
            if (s.p.y < -20 || s.p.x < -20 || s.p.x > PF_W + 20 || s.p.y > PF_H + 20) { s.alive = false; continue; }
            for (Enemy& e : en) if (e.alive && e.p.y > -8 && e.uid != s.lastHit && len(e.p - s.p) < e.r + 6) {
                e.hp -= s.dmg; e.flashT = 3; addScore(10); spark(s.p, 1, s.pierce ? SILVER : YELLOW, 2, 2);
                if (s.pierce) s.lastHit = e.uid; else s.alive = false;
                if (e.hp <= 0) killEnemy(e); break;
            }
            if (s.alive && boss.active && !boss.dying && state == GS_BOSS && boss.pause <= 0 && len(boss.p - s.p) < 22) {
                float dm = s.dmg * (bombT > 0 ? .3f : 1.0f); boss.hp -= dm; boss.hitT = 2; s.alive = false; addScore(20); spark(s.p, 1, YELLOW, 2, 2); sfx(S_HIT, .12f, s.p.x, 1, .06f);
            }
        }
        sh.erase(std::remove_if(sh.begin(), sh.end(), [](const Shot& s) { return !s.alive; }), sh.end());

        // ---- enemies
        for (size_t i = 0; i < en.size(); i++) {
            Enemy& e = en[i]; if (!e.alive) continue; e.t++; if (e.flashT > 0) e.flashT--;
            std::function<void(Game&, Enemy&)> ai = e.ai; ai(*this, en[i]);   // the ai may add enemies, so en[i] is looked up again
            Enemy& f = en[i];
            if (f.t > 60 && (f.p.y > PF_H + 40 || f.p.y < -60 || f.p.x < -50 || f.p.x > PF_W + 50)) f.alive = false;
            if (f.alive && !dying && invuln == 0 && bombT == 0 && len(f.p - pp) < f.r * .6f + 3) hitPlayer();
        }
        en.erase(std::remove_if(en.begin(), en.end(), [](const Enemy& e) { return !e.alive; }), en.end());

        // ---- lanes: a warning stripe, then the ghost train (across) or the lightning (down) comes through
        for (Lane& L : lanes) {
            L.t++;
            if (L.t == 50) { if (L.vert) { sfx(S_THUNDER, .35f, L.pos); flash = tmax(flash, .25f); } else sfx(S_RICOCHET, .3f, L.dir > 0 ? 0.0f : PF_W, .5f); }
            if (L.t >= 50 && L.t < 50 + 36 && L.t % 2 == 0) {
                if (L.vert) { Bullet& q = shoot(V2(L.pos + rnd(-4, 4), -8), PI * .5f, 7.5f, B_RICE, L.col); q.keep = 120; q.delay = 0; }
                else { Bullet& q = shoot(V2(L.dir > 0 ? -8.0f : PF_W + 8, L.pos + rnd(-3, 3)), L.dir > 0 ? 0.0f : PI, 6.5f, B_ORB, L.col); q.keep = 120; q.delay = 0; }
            }
        }
        lanes.erase(std::remove_if(lanes.begin(), lanes.end(), [](const Lane& L) { return L.t > 90; }), lanes.end());

        // ---- enemy bullets (Dead Eye slows them all to a crawl)
        bool vuln = !dying && invuln == 0 && bombT == 0; float slow = deadT > 0 ? .45f : 1.0f;
        for (Bullet& b : bu) {
            if (!b.alive) continue;
            b.t++; if (b.delay > 0) { b.delay--; if (b.delay > 0 && b.keep >= 400) continue; }
            if (b.evT && b.t == b.evT) {
                if (b.evType == EV_AIM) { b.ang = aim(b.p); b.spd = b.evSpd * sm(); b.acc = 0; b.col = PURPLE; }
                else if (b.evType == EV_BURST) { Ring g; g.p = b.p; g.n = b.evN; g.a0 = rnd(0, TAU); g.spd = b.evSpd; g.shape = b.evShape; g.col = b.evCol; pend.push_back(g); b.alive = false; spark(b.p, 6, b.col, 2.5f, 4); continue; }
            }
            if (b.evType == EV_EMIT && b.t >= b.evT && b.evN > 0 && (b.t - b.evT) % b.evN == 0) { Ring g; g.p = b.p; g.n = 5; g.a0 = b.t * .37f; g.spd = b.evSpd; g.shape = B_SMALL; g.col = b.evCol; pend.push_back(g); }
            b.spd = clampf(b.spd + b.acc, b.minSpd, b.maxSpd); b.ang += b.angv; b.gy += b.grav;
            b.p += dir(b.ang) * (b.spd * slow); b.p.y += b.gy * slow;
            if (b.keep > 0) b.keep--;
            if (b.keep <= 0 && (b.p.x < -24 || b.p.x > PF_W + 24 || b.p.y < -24 || b.p.y > PF_H + 24)) { b.alive = false; continue; }
            if (b.delay > 0) continue;
            float d = len(b.p - pp);
            if (vuln && d < b.r + 2.2f) { hitPlayer(); if (!god) b.alive = false; vuln = !dying && invuln == 0; continue; }
            if (!b.grazed && d < b.r + 18 && !dying) { b.grazed = true; graze++; stageGraze++; addScore(500); sfx(S_GRAZE, .18f, pp.x, 1, .03f); Part q; memset(&q, 0, sizeof q); q.p = pp + norm(b.p - pp) * 8; q.v = norm(pp - b.p) * -1.5f; q.life = q.max = 12; q.size = 3; q.c = WHITE; q.mode = 3; pa.push_back(q); }
        }
        bu.erase(std::remove_if(bu.begin(), bu.end(), [](const Bullet& b) { return !b.alive; }), bu.end());
        if (!pend.empty()) { std::vector<Ring> p2; p2.swap(pend); for (const Ring& g : p2) { ring(g.p, g.n, g.a0, g.spd, g.shape, g.col); } if (p2.size() < 4) sfx(S_EBIG, .2f, p2[0].p.x, 1.2f, .05f); }

        // ---- items
        bool all = pp.y < COLLECT_Y || bombT > 0 || lassoT > 0; float magR = 40.0f + 45.0f * up[U_MAGNET];
        for (Item& k : it) {
            if (!k.alive) continue; k.t++;
            if ((all || len(k.p - pp) < magR) && k.type != I_STAR) k.magnet = true;
            if (lassoT > 0 && k.type != I_STAR) k.magnet = true;
            if (k.magnet && !dying) { vec2 d = pp - k.p; float l = len(d); k.p += d * (tmin(l, 9.0f) / tmax(l, .01f)); }
            else { k.v.y = tmin(k.v.y + .06f, k.type >= I_RAPID ? 1.2f : 2.2f); k.v.x *= .96f; k.p += k.v; }
            if (k.p.y > PF_H + 16) { k.alive = false; continue; }
            if (!dying && len(k.p - pp) < (k.magnet ? 14 : 22)) { k.alive = false; collect(k, all && lassoT == 0); }
        }
        it.erase(std::remove_if(it.begin(), it.end(), [](const Item& k) { return !k.alive; }), it.end());
        updateFx();
    }
    void collect(const Item& k, bool top) {
        switch (k.type) {
        case I_POWER: case I_BIGPOWER: {
            float add = k.type == I_BIGPOWER ? 1.0f : .08f; float before = power; power = tmin(MAX_POWER, power + add);
            if (floorf(power) > floorf(before)) { sfx(S_POWER, .4f, pp.x); popup(pp + V2(0, -24), RED, power >= MAX_POWER ? "FULL POWER!" : "POWER UP"); }
            else sfx(S_ITEM, .12f, pp.x, .9f, .03f);
            if (before >= MAX_POWER) { addScore(5000); }
            break; }
        case I_POINT: { long long v = top ? 50000 : (long long)(50000 * clampf(1 - (k.p.y - COLLECT_Y) / (PF_H - COLLECT_Y), .2f, 1)) / 10 * 10; points++; stagePoints++; addScore(v); addCash(top ? 4 : 2); popup(k.p, top ? GOLD : WHITE, "%lld", v); sfx(S_ITEM, .12f, pp.x, 1, .03f); break; }
        case I_STAR: addScore(300); sfx(S_ITEM, .06f, pp.x, 1.4f, .03f); break;
        case I_BOMB: bombs = tmin(bombs + 1, 8); sfx(S_POWER, .4f, pp.x, .8f); popup(pp + V2(0, -24), ORANGE, "DYNAMITE!"); break;
        case I_LIFE: lives = tmin(lives + 1, 8); sfx(S_EXTEND, .5f, pp.x); popup(pp + V2(0, -24), GOLD, "EXTEND!"); break;
        case I_RAPID: rapidT = 600; break;
        case I_SILVER: silverT = 600; break;
        case I_BADGE: shield = tmin(shield + 1, 2); break;
        case I_LASSO: lassoT = 300; for (Item& o : it) if (o.alive && o.type != I_STAR) o.magnet = true; break;
        case I_DEADEYE: deadT = 420; break;
        }
        if (k.type >= I_RAPID) { sfx(S_PICKUP, .5f, pp.x); popup(pp + V2(0, -28), CYAN, "%s!", PICKUP_NAME[k.type - I_RAPID]); }
    }
    // ---- your guns
    void fire() {
        int lv = (int)floorf(power); float mul = (1 + .1f * up[U_DMG]) * (silverT > 0 ? 1.25f : 1.0f), smul = mul * (1 + .3f * up[U_SPUR]); bool pierce = silverT > 0; bool spurs = lv >= 2 && (volley & 1);
        auto add = [&](vec2 o, float ang, int kind, float d, float spd, int life, bool pr) { Shot s; s.p = pp + o; s.v = dir(-PI * .5f + ang) * spd; s.dmg = d; s.kind = kind; s.life = life; s.lastHit = 0; s.pierce = pr; s.alive = true; sh.push_back(s); };
        vec2 so[2]; spurPos(so);
        if (weapon == W_PEACE) {
            float dmg = 1.4f * mul;
            add(V2(-6, -8), 0, 0, dmg, 13, 0, pierce); add(V2(6, -8), 0, 0, dmg, 13, 0, pierce);
            float sp = focus ? .04f : .16f;
            if (lv >= 2) { add(V2(-10, -4), -sp, 0, dmg * .9f, 13, 0, pierce); add(V2(10, -4), sp, 0, dmg * .9f, 13, 0, pierce); }
            if (lv >= 3) { add(V2(-14, 0), -sp * 2, 0, dmg * .8f, 13, 0, pierce); add(V2(14, 0), sp * 2, 0, dmg * .8f, 13, 0, pierce); }
            if (spurs) for (int i = 0; i < 2; i++) add(so[i] - pp, focus ? 0 : (i ? .3f : -.3f), 1, (lv >= 4 ? 1.6f : 1.0f) * smul, 7, 0, pierce);
        } else if (weapon == W_SCATTER) {
            int n = 3 + 2 * lv; float spread = focus ? .26f : .8f;
            for (int i = 0; i < n; i++) { float a = spread * (i / (float)(n - 1) - .5f) + rnd(-.03f, .03f); add(V2(0, -8), a, 2, 1.0f * mul, rnd(9.5f, 11.0f), focus ? 30 : 22, pierce); }
            if (spurs) for (int i = 0; i < 2; i++) for (int k = -1; k <= 1; k++) add(so[i] - pp, k * .15f + (focus ? 0 : (i ? .2f : -.2f)), 2, .75f * smul, 9.5f, 20, pierce);
        } else {
            static const float D[5] = { 0, 3.0f, 4.7f, 3.1f, 3.8f };
            if (lv <= 2) add(V2(0, -10), 0, 3, D[lv] * mul, 17, 0, true);
            else { float gap = focus ? 4.0f : 9.0f; add(V2(-gap, -10), 0, 3, D[lv] * mul, 17, 0, true); add(V2(gap, -10), 0, 3, D[lv] * mul, 17, 0, true); }
            if (spurs) for (int i = 0; i < 2; i++) add(so[i] - pp, 0, 3, 1.3f * smul, 15, 0, true);
        }
        sfx(weapon == W_SCATTER ? S_EBIG : S_SHOT, weapon == W_SCATTER ? .05f : .07f, pp.x, weapon == W_RIFLE ? rnd(.75f, .8f) : rnd(.95f, 1.05f), weapon == W_SCATTER ? .1f : .05f);
    }
    // the two spinning spurs that ride beside you (from power 2): they swing in close when you focus
    void spurPos(vec2* o) const { float r = focus ? 16.0f : 30.0f; for (int i = 0; i < 2; i++) o[i] = pp + V2((i ? 1 : -1) * r, focus ? -14.0f : 4.0f); }
    void updateBomb() {
        bombT--; float t = 150.0f - bombT;
        if (t < 22) return;   // the stick flies out, fuse fizzing
        if (t == 22) { flash = .9f; shake = 12; boom(bombP, 3, ORANGE); }
        float rad = tmin(260.0f, (t - 22) * 7);
        for (Bullet& b : bu) if (b.alive && len(b.p - bombP) < rad) { Item k; k.p = b.p; k.v = V2(0, 0); k.type = I_STAR; k.magnet = true; k.alive = true; k.t = 0; it.push_back(k); b.alive = false; }
        lanes.clear(); pend.clear();
        for (Enemy& e : en) if (e.alive && len(e.p - bombP) < rad + e.r) { e.hp -= 3; e.flashT = 2; if (e.hp <= 0) killEnemy(e); }
        if (boss.active && !boss.dying && state == GS_BOSS && len(boss.p - bombP) < rad + 20) boss.hp -= .9f;
        if ((int)t % 6 == 0 && t < 110) { spark(bombP + V2(rnd(-rad, rad) * .5f, rnd(-rad, rad) * .5f), 6, (int)t % 12 ? ORANGE : YELLOW, 4, 6); }
    }
    void updateFx() {
        for (Part& q : pa) { q.life--; q.p += q.v; q.v *= .94f; q.rot += q.vr; q.size += q.grow; }
        pa.erase(std::remove_if(pa.begin(), pa.end(), [](const Part& q) { return q.life <= 0; }), pa.end());
        if (pa.size() > 3000) pa.erase(pa.begin(), pa.begin() + (pa.size() - 3000));
        for (Popup& u : pops) { u.t--; u.p.y -= .5f; }
        pops.erase(std::remove_if(pops.begin(), pops.end(), [](const Popup& u) { return u.t <= 0; }), pops.end());
    }
};

#include "content.h"

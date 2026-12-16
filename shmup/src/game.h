// game.h - DEVIL'S GULCH: the danmaku. Playfield 384x448 (local pixels), 60 updates a second, fixed step.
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
    SAND = { .98f, .86f, .62f, 1 }, GOLD = { 1, .8f, .25f, 1 }, BONE = { .92f, .88f, .78f, 1 };

struct Bullet {
    vec2 p; float ang, spd, acc, angv, minSpd, maxSpd, grav, gy; int shape; Col col; float r, size; int t, delay; bool grazed, alive;
    int evT, evType; float evSpd, evAng; int keep; float spin;
};
struct Shot { vec2 p, v; float dmg; int kind; bool alive; };
struct Item { vec2 p, v; int type; bool magnet, alive; int t; };
enum ItemT { I_POWER, I_POINT, I_STAR, I_BIGPOWER, I_BOMB, I_LIFE };
struct Part { vec2 p, v; float life, max, size, rot, vr; Col c; int mode; float grow; };
struct Prop { vec2 p; int sprite; float scale; bool flip; };
struct Popup { vec2 p; char txt[24]; int t; Col c; };
struct Lane { float y; int t, dir; Col col; };   // a ghost train's track: a warning, then the train

struct Game;
struct Enemy {
    int type, sprite; vec2 p, v; float hp, maxhp, r, scale; int t; bool alive, big; int drops; float a, b, c; int flashT;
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

enum GState { GS_PLAY, GS_DIALOG, GS_BOSS, GS_AFTER, GS_CLEAR, GS_OVER, GS_END };
static const char* STAGE_NAME[3] = { "TUMBLEWEED TRAIL", "BITTERWELL GHOST TOWN", "HELLFIRE MESA" };
static const char* STAGE_SUB[3] = { "DUST ON THE WIND, LEAD IN THE AIR", "WHERE THE BELL TOLLS FOR NOBODY", "THE CLOCK STRIKES TWELVE" };

struct Game {
    Audio* A = 0; float now = 0;
    int stage = 0, frame = 0, state = GS_PLAY, stateT = 0;
    vec2 pp; int lives = 3, bombs = 3; float power = 1; int invuln = 0, dying = 0, bombT = 0, shotT = 0, deathbombT = 0; bool focus = false; float lean = 0; int stageMisses = 0, stageBombs = 0;
    std::vector<Bullet> bu; std::vector<Shot> sh; std::vector<Enemy> en; std::vector<Item> it; std::vector<Part> pa; std::vector<Prop> props; std::vector<Popup> pops; std::vector<Lane> lanes;
    Boss boss; long long score = 0, hiscore = 0; int graze = 0, points = 0, continues = 0, extendIdx = 0;
    float scroll = 0, stageVis = 0; float flash = 0, shake = 0; vec2 bombP; bool god = false; int hitsTaken = 0;
    std::vector<DLine> dlg; int dlgI = 0, dlgT = 0; char banner[64] = ""; char sub[64] = ""; int bannerT = 0; Col bannerCol = SAND;
    char cardMsg[48] = ""; int cardMsgT = 0; long long cardMsgBonus = 0; int titleT = 0; int clearT = 0; long long clearBonus = 0;
    bool gameOver = false, won = false;

    // ---------------------------------------------------------------- helpers
    void sfx(int id, float g, float x = PF_W * .5f, float rate = 1, float gap = 0) { if (A) A->play(id, g, (x / PF_W) * 1.4f - .7f, rate, now, gap); }
    float aim(vec2 from) const { return angleOf(pp - from); }
    Bullet& shoot(vec2 p, float ang, float spd, int shape, Col col) {
        Bullet b; memset(&b, 0, sizeof b); b.p = p; b.ang = ang; b.spd = spd; b.minSpd = -100; b.maxSpd = 100; b.shape = shape; b.col = col; b.alive = true; b.delay = 8;
        static const float R[6] = { 2.4f, 4.2f, 9.5f, 2.8f, 3.6f, 2.8f }, S[6] = { 4.5f, 7.5f, 15, 7.5f, 8, 8 };
        b.r = R[shape]; b.size = S[shape]; b.spin = (shape == B_STAR) ? (rnd() < .5f ? .08f : -.08f) : 0;
        bu.push_back(b); return bu.back();
    }
    void ring(vec2 p, int n, float a0, float spd, int shape, Col col) { for (int i = 0; i < n; i++) shoot(p, a0 + TAU * i / n, spd, shape, col); }
    void fan(vec2 p, int n, float spread, float a, float spd, int shape, Col col) { for (int i = 0; i < n; i++) shoot(p, a + (n > 1 ? spread * (i / (float)(n - 1) - .5f) : 0), spd, shape, col); }
    void spark(vec2 p, int n, Col c, float spd = 3, float size = 3) { for (int i = 0; i < n; i++) { Part q; memset(&q, 0, sizeof q); q.p = p; q.v = dir(rnd(0, TAU)) * rnd(.3f, spd); q.life = q.max = rnd(14, 30); q.size = rnd(size * .5f, size); q.c = c; q.mode = 3; pa.push_back(q); } }
    void ringFx(vec2 p, Col c, float size, int life, float grow) { Part q; memset(&q, 0, sizeof q); q.p = p; q.life = q.max = (float)life; q.size = size; q.c = c; q.mode = 6; q.grow = grow; pa.push_back(q); }
    void boom(vec2 p, float s, Col c) { spark(p, (int)(10 * s), c, 3.5f * s, 4 * s); spark(p, (int)(6 * s), WHITE, 2 * s, 3 * s); ringFx(p, c, 6 * s, 22, 2.2f * s); Part q; memset(&q, 0, sizeof q); q.p = p; q.life = q.max = 18; q.size = 26 * s; q.c = c; q.mode = 3; pa.push_back(q); }
    void popup(vec2 p, Col c, const char* fmt, ...) { if (pops.size() > 10) return; Popup u; u.p = p; u.t = 50; u.c = c; va_list a; va_start(a, fmt); vsnprintf(u.txt, sizeof u.txt, fmt, a); va_end(a); pops.push_back(u); }
    void drop(vec2 p, int type, int n = 1) { for (int i = 0; i < n; i++) { Item k; k.p = p + V2(rnd(-14, 14), rnd(-10, 6)); k.v = V2(rnd(-.6f, .6f), -rnd(2.2f, 3.2f)); k.type = type; k.magnet = false; k.alive = true; k.t = 0; it.push_back(k); } }
    void addScore(long long s) {
        score += s; if (score > hiscore) hiscore = score;
        static const long long EXT[4] = { 2000000, 6000000, 12000000, 20000000 };
        while (extendIdx < 4 && score >= EXT[extendIdx]) { extendIdx++; lives = tmin(lives + 1, 8); sfx(S_EXTEND, .5f); popup(pp + V2(0, -30), GOLD, "EXTEND!"); }
    }
    // every bullet on screen turns into a little star that flies to you
    void cancelBullets(bool items) {
        for (Bullet& b : bu) if (b.alive) { if (items) { Item k; k.p = b.p; k.v = V2(0, 0); k.type = I_STAR; k.magnet = true; k.alive = true; k.t = 0; it.push_back(k); } Part q; memset(&q, 0, sizeof q); q.p = b.p; q.life = q.max = 14; q.size = b.size * 1.6f; q.c = b.col; q.mode = 3; pa.push_back(q); b.alive = false; }
        lanes.clear();
    }

    // ---------------------------------------------------------------- enemies
    Enemy& spawn(int sprite, vec2 p, float hp, std::function<void(Game&, Enemy&)> ai, float r = 10, float scale = 1, int drops = 1) {
        Enemy e; e.type = 0; e.sprite = sprite; e.p = p; e.v = V2(0, 0); e.hp = e.maxhp = hp; e.r = r; e.scale = scale; e.t = 0; e.alive = true; e.big = false; e.drops = drops; e.a = e.b = e.c = 0; e.flashT = 0; e.ai = ai;
        en.push_back(e); return en.back();
    }
    // a bandit rides in to (tx, ty), holds there for 'stay' frames shooting 'n'-way fans, then rides off
    void bandit(vec2 from, vec2 to, int stay, int n, float spd, Col col, int every = 40) {
        spawn(SP_BANDIT, from, 14 + stage * 6, [=](Game& g, Enemy& e) {
            if (e.t < 50) { float k = smooth(0, 50, (float)e.t); e.p = from + (to - from) * k; }
            else if (e.t < 50 + stay) { if ((e.t - 50) % every == 10) { g.fan(e.p, n, .55f, g.aim(e.p), spd, B_SHELL, col); g.sfx(S_ESHOT, .15f, e.p.x, 1, .05f); } }
            else { e.v.y += .06f; e.v.x += (to.x < PF_W * .5f ? -.05f : .05f); e.p += e.v; }
        }, 10, 1, 1);
    }
    void vulture(vec2 from, float ang, float turn, Col col) {
        spawn(SP_VULTURE, from, 6 + stage * 3, [=](Game& g, Enemy& e) {
            float a = ang + turn * e.t; e.p += dir(a) * 2.6f;
            if (e.t % 50 == 25 && e.p.y < PF_H * .6f) { g.shoot(e.p, g.aim(e.p), 2.6f + g.stage * .3f, B_ORB, col); g.sfx(S_ESHOT, .12f, e.p.x, 1.3f, .05f); }
        }, 9, 1, 1);
    }
    void tumble(float y, int side) {
        Enemy& ne = spawn(SP_TUMBLE, V2(side < 0 ? -16.0f : PF_W + 16, y), 20.0f + stage * 6, [=](Game& g, Enemy& e) {
            e.p.x += side < 0 ? 2.1f : -2.1f; e.p.y = y + fabsf(sinf(e.t * .08f)) * -26; e.a += side < 0 ? .12f : -.12f;
            if (e.t % 70 == 35 && g.stage > 0) g.fan(e.p, 3, .4f, g.aim(e.p), 2.2f, B_SMALL, ORANGE);
        }, 9, 1.4f, 1);
        ne.type = 1;   // tumbleweeds burst into a ring of slow seeds when shot
    }
    void cactus(float x) {
        spawn(SP_CACTUS, V2(x, -20), 40 + stage * 10, [=](Game& g, Enemy& e) {
            e.p.y += 1.2f;
            if (e.t % 75 == 40 && e.p.y < PF_H * .7f) { g.ring(e.p, 12 + g.stage * 4, g.aim(e.p), 1.9f, B_RICE, GREEN); g.sfx(S_ESHOT, .14f, e.p.x, .8f, .05f); }
        }, 11, 1.5f, 2);
    }
    void ghost(float x, Col col) {
        Enemy& ne = spawn(SP_GHOST, V2(x, -20), 22.0f + stage * 6, [=](Game& g, Enemy& e) {
            e.p.y += .9f; e.p.x = x + sinf(e.t * .03f) * 40;
            if (e.t % 80 == 50 && e.p.y < PF_H * .6f) { g.ring(e.p, 14, e.t * .1f, 1.6f, B_ORB, col); g.sfx(S_ESHOT, .14f, e.p.x, .7f, .05f); }
        }, 10, 1.4f, 1);
        ne.type = 2;
    }
    void imp(vec2 from, vec2 to) {
        spawn(SP_IMP, from, 30, [=](Game& g, Enemy& e) {
            if (e.t < 40) e.p = from + (to - from) * smooth(0, 40, (float)e.t);
            else if (e.t < 160) { if (e.t % 5 == 0) for (int k = 0; k < 3; k++) g.shoot(e.p, e.t * .09f + k * TAU / 3, 2.4f, B_STAR, ORANGE); if (e.t % 15 == 0) g.sfx(S_ESHOT, .1f, e.p.x, .9f, .05f); }
            else { e.v.y -= .08f; e.p += e.v; }
        }, 10, 1.4f, 2);
    }
    // the gatling wagon: a big one that holds the middle of the trail for a while
    void wagon() {
        Enemy& ne = spawn(SP_WAGON, V2(PF_W * .5f, -30), 500.0f + stage * 250, [=](Game& g, Enemy& e) {
            if (e.t < 80) e.p.y = -30 + 140 * smooth(0, 80, (float)e.t);
            else if (e.t < 720) {
                e.p.x = PF_W * .5f + sinf((e.t - 80) * .015f) * 110;
                if (e.t % 4 == 0) { float a = e.t * .11f; for (int k = 0; k < 2 + g.stage; k++) g.shoot(e.p + V2(0, 10), a + k * TAU / (2 + g.stage), 2.6f, B_SHELL, YELLOW); }
                if (e.t % 60 == 0) { g.fan(e.p, 5 + g.stage * 2, .8f, g.aim(e.p), 3.2f, B_BIG, RED); g.sfx(S_EBIG, .25f, e.p.x); }
                if (e.t % 12 == 0) g.sfx(S_ESHOT, .1f, e.p.x, 1.4f);
            } else { e.v.y -= .05f; e.p += e.v; }
        }, 26, 2, 0);
        ne.big = true; ne.type = 3;
    }
    void killEnemy(Enemy& e) {
        e.alive = false; boom(e.p, e.big ? 2.5f : 1, e.big ? ORANGE : SAND); sfx(e.big ? S_BIGBOOM : S_BOOM, e.big ? .5f : .25f, e.p.x, rnd(.9f, 1.1f), .04f);
        addScore(e.big ? 30000 : 1000 + stage * 500);
        if (e.big) { drop(e.p, I_BIGPOWER); drop(e.p, I_BOMB); drop(e.p, I_POINT, 10); shake = 6; cancelBullets(true); return; }
        if (e.type == 1) ring(e.p, 10 + stage * 4, rnd(0, TAU), 1.3f, B_SMALL, ORANGE);
        if (e.type == 2) ring(e.p, 8, aim(e.p), 2.0f, B_ORB, CYAN);
        for (int i = 0; i < e.drops; i++) drop(e.p, (rnd() < (power < MAX_POWER ? .55f : 0)) ? I_POWER : I_POINT);
    }

    // ---------------------------------------------------------------- the stages
    void stageScript() {
        int f = frame; float W = PF_W;
        auto every = [&](int a, int b, int step) { return f >= a && f < b && (f - a) % step == 0; };
        if (stage == 0) {
            if (every(60, 420, 36)) { int i = (f - 60) / 36; bool l = i % 2 == 0; bandit(V2(l ? -16 : W + 16, 40), V2(l ? 60.0f + i * 12 : W - 60 - i * 12, 70.0f + (i % 3) * 30), 120, 3, 2.6f, RED); }
            if (every(500, 900, 22)) { int i = (f - 500) / 22; vulture(V2(i % 2 ? W + 16 : -16, 30), i % 2 ? PI * .85f : PI * .15f, i % 2 ? -.004f : .004f, PINK); }
            if (every(960, 1260, 50)) tumble(rnd(120, 220), ((f / 50) % 2) ? 1 : -1);
            if (every(1300, 1900, 70)) cactus(rnd(80, W - 80));
            if (every(1320, 1880, 45)) { bool l = (f / 45) % 2; bandit(V2(l ? -16 : W + 16, 20), V2(rnd(90, W - 90), rnd(60, 130)), 100, 5, 2.4f, RED, 50); }
            if (f == 2000) { wagon(); setBanner("GATLING WAGON", "", ORANGE); }
            if (every(2900, 3500, 30)) { int i = (f - 2900) / 30; vulture(V2(i % 2 ? W + 16 : -16, 60 + (i % 4) * 20), i % 2 ? PI : 0, i % 2 ? -.006f : .006f, PINK); }
            if (every(3000, 3600, 60)) bandit(V2(rnd(60, W - 60), -16), V2(rnd(70, W - 70), rnd(60, 140)), 120, 5, 2.8f, RED);
            if (every(3200, 3500, 60)) tumble(rnd(140, 240), ((f / 60) % 2) ? 1 : -1);
            if (f >= 3700 && en.empty()) startDialog();
        } else if (stage == 1) {
            if (every(60, 500, 40)) ghost(rnd(60, W - 60), CYAN);
            if (every(300, 700, 30)) { int i = (f - 300) / 30; bool l = i % 2 == 0; bandit(V2(l ? -16 : W + 16, 40), V2(l ? 70.0f + (i % 4) * 30 : W - 70 - (i % 4) * 30, 60.0f + (i % 3) * 30), 110, 5, 3.0f, PURPLE); }
            if (every(800, 1300, 26)) tumble(rnd(110, 260), ((f / 26) % 2) ? 1 : -1);
            if (every(1000, 1500, 18)) { int i = (f - 1000) / 18; vulture(V2(i % 2 ? W + 16 : -16, 30 + (i % 3) * 30), i % 2 ? PI * .9f : PI * .1f, i % 2 ? -.005f : .005f, PURPLE); }
            if (every(1500, 2000, 50)) { ghost(rnd(50, W * .5f), BLUE); ghost(rnd(W * .5f, W - 50), CYAN); }
            if (f == 2100) { wagon(); setBanner("THE GHOST WAGON", "", PURPLE); }
            if (every(2950, 3700, 55)) { cactus(rnd(70, W - 70)); bandit(V2(rnd(60, W - 60), -16), V2(rnd(70, W - 70), rnd(50, 150)), 110, 7, 3.0f, PURPLE, 45); }
            if (every(3100, 3700, 70)) ghost(rnd(60, W - 60), CYAN);
            if (f >= 3800 && en.empty()) startDialog();
        } else {
            if (every(60, 600, 60)) { imp(V2(-16, 40), V2(rnd(60, W * .45f), rnd(60, 140))); imp(V2(W + 16, 40), V2(rnd(W * .55f, W - 60), rnd(60, 140))); }
            if (every(600, 1100, 16)) { int i = (f - 600) / 16; vulture(V2(i % 2 ? W + 16 : -16, 40 + (i % 4) * 25), i % 2 ? PI : 0, i % 2 ? -.007f : .007f, RED); }
            if (every(1100, 1700, 45)) { ghost(rnd(50, W - 50), ORANGE); tumble(rnd(120, 260), ((f / 45) % 2) ? 1 : -1); }
            if (every(1300, 1800, 40)) { bool l = (f / 40) % 2; bandit(V2(l ? -16 : W + 16, 20), V2(rnd(80, W - 80), rnd(50, 150)), 100, 7, 3.2f, ORANGE, 36); }
            if (f == 1950) { wagon(); setBanner("HELL'S OWN STAGECOACH", "", RED); }
            if (every(2800, 3600, 50)) { imp(V2(rnd(40, W - 40), -16), V2(rnd(60, W - 60), rnd(60, 160))); cactus(rnd(70, W - 70)); }
            if (every(3000, 3600, 24)) { int i = (f - 3000) / 24; vulture(V2(i % 2 ? W + 16 : -16, 30 + (i % 5) * 20), i % 2 ? PI * .95f : PI * .05f, i % 2 ? -.006f : .006f, RED); }
            if (f >= 3750 && en.empty()) startDialog();
        }
    }
    void setBanner(const char* a, const char* b, Col c) { snprintf(banner, sizeof banner, "%s", a); snprintf(sub, sizeof sub, "%s", b); bannerT = 150; bannerCol = c; }

    // ---------------------------------------------------------------- bosses
    void bossMove(float x, float y, int frames) { boss.from = boss.p; boss.to = V2(x, y); boss.mt = 0; boss.mT = tmax(1, frames); }
    void bossWander(int frames) { bossMove(clampf(pp.x + rnd(-60, 60), 80, PF_W - 80), rnd(70, 130), frames); }
    void setupBoss(int id) {
        Boss& b = boss; b = Boss(); b.active = true; b.id = id; b.p = V2(PF_W * .5f, -40); bossMove(PF_W * .5f, 110, 60); b.phase = 0;
        std::vector<Phase>& P = b.phases;
        if (id == 0) {
            b.sprite = SP_KATE; b.name = "CALAMITY KATE"; b.title = "QUEEN OF THE TUMBLEWEED TRAIL"; b.col = RED;
            P.push_back({ 0, 900, 40 * 60, 0, [](Game& g, int t) {
                Boss& b = g.boss;
                if (t % 50 == 20) { g.fan(b.p, 7, .7f, g.aim(b.p), 3.2f, B_SHELL, YELLOW); g.fan(b.p, 7, .7f, g.aim(b.p), 2.4f, B_SHELL, ORANGE); g.sfx(S_ESHOT, .25f, b.p.x); }
                if (t % 70 == 45) { float a = rnd(0, TAU); g.ring(b.p, 32, a, 2.0f, B_ORB, RED); g.ring(b.p, 32, a + PI / 32, 1.5f, B_SMALL, PINK); g.sfx(S_EBIG, .2f, b.p.x); }
                if (t % 150 == 149) g.bossWander(60);
            } });
            P.push_back({ "SIX-SHOOTER \"FAN THE HAMMER\"", 1300, 45 * 60, 600000, [](Game& g, int t) {
                Boss& b = g.boss; int c = t % 96, cyc = t / 96; float sgn = (cyc & 1) ? -1.0f : 1.0f;
                if (c < 36 && c % 6 == 0) { int k = c / 6; g.ring(b.p, 20, b.a + sgn * k * .09f, 3.4f, B_SHELL, YELLOW); g.ring(b.p, 20, b.a + sgn * k * .09f + PI / 20, 2.2f, B_SMALL, ORANGE); g.sfx(S_SHOT, .3f, b.p.x, .8f); }
                if (c == 60 || c == 76) { g.fan(b.p, 5, .9f, g.aim(b.p), 1.9f, B_BIG, RED); g.sfx(S_EBIG, .3f, b.p.x); }
                if (c == 95) { b.a = rnd(0, TAU); if (cyc % 3 == 2) g.bossWander(50); }
            } });
            P.push_back({ 0, 1000, 40 * 60, 0, [](Game& g, int t) {
                Boss& b = g.boss;
                if (t % 5 == 0) for (int k = 0; k < 4; k++) { Bullet& q = g.shoot(b.p, t * .17f + k * TAU / 4, 2.3f, B_ORB, (k & 1) ? ORANGE : YELLOW); q.angv = (k & 1 ? .005f : -.005f); }
                if (t % 90 == 60) { g.fan(b.p, 9, 1.0f, g.aim(b.p), 3.0f, B_RICE, RED); g.sfx(S_ESHOT, .25f, b.p.x); }
                if (t % 7 == 0 && t % 21 == 0) g.sfx(S_ESHOT, .1f, b.p.x, 1.2f);
                if (t % 200 == 199) g.bossWander(70);
            } });
            P.push_back({ "LASSO \"RODEO ROUND-UP\"", 1500, 50 * 60, 800000, [](Game& g, int t) {
                Boss& b = g.boss;
                if (t % 110 == 10) {   // a noose of bullets round you, with one way out
                    int n = 44, gap = rndi(n); vec2 c = g.pp;
                    for (int i = 0; i < n; i++) { int d = (i - gap + n) % n; if (d < 5) continue; float a = TAU * i / n; vec2 p = c + dir(a) * 150;
                        Bullet& q = g.shoot(p, a + PI, 0, B_ORB, YELLOW); q.delay = 40; q.acc = .03f; q.maxSpd = 1.25f; q.keep = 400; }
                    g.sfx(S_CARD, .15f, c.x, 1.6f);
                }
                if (t % 30 == 0) g.fan(b.p, 5, .35f, g.aim(b.p), 3.4f, B_SHELL, RED);
                if (t % 110 == 70) g.ring(b.p, 24, rnd(0, TAU), 1.6f, B_SMALL, ORANGE);
            } });
        } else if (id == 1) {
            b.sprite = SP_PADRE; b.name = "PADRE MORTIS"; b.title = "UNDERTAKER OF BITTERWELL"; b.col = PURPLE;
            P.push_back({ 0, 1300, 40 * 60, 0, [](Game& g, int t) {
                Boss& b = g.boss;
                if (t % 40 == 0) {   // tombstone rows falling, each with one gap
                    int n = 20; int gap = 1 + rndi(n - 4);
                    for (int i = 0; i < n; i++) if (i < gap || i > gap + 2) { Bullet& q = g.shoot(V2((i + .5f) * PF_W / n, -6), PI * .5f, 2.1f, B_RICE, BONE); q.keep = 60; }
                }
                if (t % 20 == 10) { g.fan(b.p, 5, .5f, g.aim(b.p), 3.0f, B_SMALL, PURPLE); g.sfx(S_ESHOT, .15f, b.p.x); }
                if (t % 180 == 179) g.bossWander(60);
            } });
            P.push_back({ "FUNERAL \"COFFIN NAILS\"", 1700, 50 * 60, 900000, [](Game& g, int t) {
                Boss& b = g.boss;
                if (t % 4 == 0) for (int k = 0; k < 3; k++) {   // nails fan out, stop dead, then all turn on you
                    Bullet& q = g.shoot(b.p, t * .31f + k * TAU / 3, 4.2f, B_RICE, WHITE); q.acc = -.11f; q.minSpd = 0; q.evT = 75; q.evType = 1; q.evSpd = 3.3f; }
                if (t % 16 == 0) g.sfx(S_HIT, .2f, b.p.x, .6f);
                if (t % 240 == 239) g.bossWander(80);
            } });
            P.push_back({ 0, 1400, 40 * 60, 0, [](Game& g, int t) {
                Boss& b = g.boss;
                if (t % 36 == 0) { int k = t / 36; g.ring(b.p, 40, (k & 1) ? PI / 40 : 0, 1.7f, B_ORB, (k & 1) ? CYAN : PURPLE); g.ring(b.p, 40, (k & 1) ? 0 : PI / 40, 1.25f, B_SMALL, WHITE); if (k % 2 == 0) g.sfx(S_BELL, .3f, b.p.x); }
                if (t % 72 == 54) g.ring(b.p, 10, g.aim(b.p), 1.2f, B_BIG, BLUE);
                if (t % 180 == 179) g.bossWander(60);
            } });
            P.push_back({ "GHOST TRAIN \"MIDNIGHT EXPRESS\"", 2000, 50 * 60, 1100000, [](Game& g, int t) {
                Boss& b = g.boss;
                if (t % 55 == 0) { Lane L; L.y = clampf(g.pp.y + rnd(-50, 50), 80, PF_H - 30); L.t = 0; L.dir = (t / 55) % 2 ? 1 : -1; L.col = CYAN; g.lanes.push_back(L); g.sfx(S_UI, .25f, L.dir > 0 ? 0.0f : PF_W, .5f); }
                if (t % 50 == 25) { g.ring(b.p, 22, rnd(0, TAU), 1.3f, B_ORB, PURPLE); g.sfx(S_ESHOT, .2f, b.p.x, .7f); }
                if (t % 50 == 0) g.fan(b.p, 5, .6f, g.aim(b.p), 2.6f, B_RICE, BONE);
            } });
        } else {
            b.sprite = SP_DIABLO; b.name = "EL DIABLO ROJO"; b.title = "THE DEVIL OF HELLFIRE MESA"; b.col = ORANGE;
            P.push_back({ 0, 1600, 40 * 60, 0, [](Game& g, int t) {
                Boss& b = g.boss;
                if (t % 4 == 0) for (int k = 0; k < 5; k++) { g.shoot(b.p, t * .1f + k * TAU / 5, 2.4f, B_STAR, ORANGE); g.shoot(b.p, -t * .1f + k * TAU / 5, 1.8f, B_SMALL, YELLOW); }
                if (t % 60 == 30) { g.fan(b.p, 5, .7f, g.aim(b.p), 3.0f, B_BIG, RED); g.sfx(S_EBIG, .25f, b.p.x); }
                if (t % 12 == 0) g.sfx(S_ESHOT, .08f, b.p.x, 1.3f);
                if (t % 200 == 199) g.bossWander(60);
            } });
            P.push_back({ "BRAND \"DEVIL'S BRANDING IRON\"", 2200, 50 * 60, 1300000, [](Game& g, int t) {
                Boss& b = g.boss;
                if (t % 80 == 0) {   // a sheriff's star made of bullets, growing as it flies
                    float rot = rnd(0, TAU); int per = 16; Col c = (t / 80) % 2 ? YELLOW : RED;
                    for (int s = 0; s < 5; s++) for (int i = 0; i < per; i++) {
                        float a0 = rot + s * TAU / 5, a1 = rot + (s + 2) * TAU / 5; float k = i / (float)per;
                        vec2 d = dir(a0) * (1 - k) + dir(a1) * k; g.shoot(b.p, angleOf(d), 2.6f * len(d), B_SMALL, c);
                    }
                    g.sfx(S_EBIG, .35f, b.p.x);
                }
                if (t % 30 == 15) g.shoot(b.p, g.aim(b.p), 3.5f, B_ORB, ORANGE);
                if (t % 240 == 239) g.bossWander(60);
            } });
            P.push_back({ 0, 1800, 40 * 60, 0, [](Game& g, int t) {
                Boss& b = g.boss;
                if (t % 2 == 0) { Bullet& q = g.shoot(b.p, -PI * .5f + rnd(-1.0f, 1.0f), rnd(2.5f, 3.8f), B_ORB, (t / 2) % 2 ? ORANGE : RED); q.grav = .045f; q.keep = 90; }
                if (t % 50 == 25) { g.fan(b.p, 5, .5f, g.aim(b.p), 3.3f, B_SHELL, YELLOW); g.sfx(S_ESHOT, .2f, b.p.x); }
                if (t % 9 == 0) g.sfx(S_HIT, .1f, b.p.x, .5f);
                if (t % 200 == 199) g.bossWander(60);
            } });
            P.push_back({ "SHOWDOWN \"HIGH NOON\"", 2400, 50 * 60, 1600000, [](Game& g, int t) {
                Boss& b = g.boss; int c = t % 150;
                if (c == 0) { b.k = 3; g.sfx(S_BELL, .5f, b.p.x, 1.2f); }
                if (c == 30 || c == 60) { b.k--; g.sfx(S_BELL, .5f, b.p.x, 1.2f); }
                if (c == 90) { b.k = 0; float a = g.aim(b.p); for (int r = 0; r < 3; r++) g.ring(b.p, 40, a + r * .06f, 5.2f - r * 1.1f, B_SHELL, r == 1 ? RED : YELLOW); g.sfx(S_SHOT, .6f, b.p.x, .6f); g.sfx(S_EBIG, .4f, b.p.x); g.shake = 4; }
                if (t % 10 == 0) { Bullet& q = g.shoot(V2(rnd(10, PF_W - 10), -6), PI * .5f, rnd(1.0f, 1.6f), B_SMALL, ORANGE); q.keep = 60; }
                if (c == 149 && (t / 150) % 2) g.bossWander(50);
            } });
            P.push_back({ "HELLFIRE \"STAMPEDE OF THE DAMNED\"", 3000, 60 * 60, 2500000, [](Game& g, int t) {
                Boss& b = g.boss;
                if (t % 4 == 0) for (int k = 0; k < 3; k++) { g.shoot(b.p, t * .07f + k * TAU / 3, 2.2f, B_STAR, RED); g.shoot(b.p, -t * .07f + k * TAU / 3 + PI / 3, 2.2f, B_STAR, YELLOW); }
                if (t % 90 == 45) {   // the stampede: a column of hooves comes down where you are
                    float x = clampf(g.pp.x + rnd(-30, 30), 20, PF_W - 20);
                    for (int i = 0; i < 9; i++) { Bullet& q = g.shoot(V2(x + rnd(-14, 14), -10 - i * 18), PI * .5f, 4.5f, B_ORB, ORANGE); q.keep = 120; q.delay = 20; }
                    g.sfx(S_EBIG, .3f, x);
                }
                if (t % 15 == 0) g.sfx(S_ESHOT, .08f, b.p.x, 1.4f);
            } });
        }
        b.hp = b.maxhp = P[0].hp; b.timeLeft = P[0].time; b.t = 0; b.pause = 90; b.capture = true;
    }
    void startDialog() {
        if (state != GS_PLAY) return;
        state = GS_DIALOG; stateT = 0; dlgI = 0; dlgT = 0; dlg.clear(); setupBoss(stage); if (A) A->want = 1;
        if (stage == 0) dlg = { {1, "WELL, WELL. A LONE RIDER ON MY TRAIL."}, {0, "JUST PASSIN' THROUGH, MA'AM."}, {1, "NOBODY PASSES THROUGH TUMBLEWEED TRAIL WITHOUT PAYIN' THE TOLL."},
                                {0, "THEN I RECKON I'LL PAY IN LEAD."}, {1, "HA! DRAW, STRANGER!"} };
        else if (stage == 1) dlg = { {1, "ANOTHER SOUL FOR MY LEDGER. WELCOME TO BITTERWELL, STRANGER."}, {0, "TOWN LOOKS A MITE EMPTY, PADRE."}, {1, "EVERYONE HERE IS RESTING. PERMANENTLY."},
                                     {0, "I AIN'T PLANNIN' ON STAYIN'."}, {1, "NOBODY EVER PLANS IT, SON. LET US BEGIN THE SERVICE."} };
        else dlg = { {1, "SO YOU'RE THE DRIFTER WHO'S BEEN SHOOTIN' UP MY GULCH."}, {0, "YOU MUST BE THE FELLA WHO OWNS IT."}, {1, "OWN IT? PARTNER, I MADE IT. EVERY CANYON, EVERY GRAVE."},
                     {0, "THEN YOU WON'T MIND ME BURNIN' IT DOWN."}, {1, "HA! THE SUN'S HIGH, THE CLOCK'S STRUCK TWELVE... IT'S HIGH NOON!"} };
    }
    void startPhase(int i) {
        Boss& b = boss; b.phase = i; b.t = 0; b.k = 0; b.a = 0; b.capture = true; b.pause = 60; b.hp = b.maxhp = b.phases[i].hp; b.timeLeft = b.phases[i].time; lanes.clear();
        bossMove(PF_W * .5f, 110, 50);
        if (b.phases[i].card) { sfx(S_CARD, .5f); ringFx(b.p, b.col, 30, 40, 6); }
    }
    void endPhase(bool killed) {
        Boss& b = boss; const Phase& ph = b.phases[b.phase];
        cancelBullets(true);
        if (ph.card) {
            if (killed && b.capture) { long long bonus = ph.bonus * (stage + 1) / 1; addScore(bonus); snprintf(cardMsg, sizeof cardMsg, "SPELL CARD BONUS!"); cardMsgBonus = bonus; sfx(S_EXTEND, .4f); }
            else { snprintf(cardMsg, sizeof cardMsg, killed ? "BONUS FAILED" : "TIME OUT"); cardMsgBonus = 0; }
            cardMsgT = 150;
        }
        if (killed) { drop(b.p, I_POWER, 4); drop(b.p, I_POINT, 6); }
        boom(b.p, 1.5f, b.col); sfx(S_BOOM, .4f, b.p.x);
        if (b.phase + 1 < (int)b.phases.size()) startPhase(b.phase + 1);
        else { b.dying = 1; sfx(S_BIGBOOM, .7f, b.p.x); shake = 10; flash = .6f; addScore(1000000 * (stage + 1)); }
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
    void reset() {
        lives = 3; bombs = 3; power = 1; score = 0; graze = 0; points = 0; continues = 0; extendIdx = 0; gameOver = won = false; startStage(0);
    }
    void startStage(int s) {
        stage = s; frame = 0; state = GS_PLAY; stateT = 0; bu.clear(); sh.clear(); en.clear(); it.clear(); pa.clear(); props.clear(); pops.clear(); lanes.clear(); boss = Boss();
        pp = V2(PF_W * .5f, PF_H - 50); invuln = 120; dying = 0; bombT = 0; deathbombT = 0; stageMisses = stageBombs = 0; bombs = tmax(bombs, 3); stageVis = (float)s;
        setBanner(STAGE_NAME[s], STAGE_SUB[s], SAND); bannerT = 240; titleT = 0;
        char b[16]; snprintf(b, sizeof b, "STAGE %d", s + 1); snprintf(cardMsg, sizeof cardMsg, "%s", b); cardMsgT = 0;
        if (A) { A->want = 0; A->restartMusic(0); }
        for (int i = 0; i < 14; i++) addProp(rnd(0, PF_H));
    }
    void addProp(float y) {
        Prop q; int pick = rndi(10); q.sprite = pick < 3 ? SP_CACTUS : pick < 6 ? SP_ROCK : pick < 8 ? SP_SKULL : SP_TUMBLE; if (stage == 2 && q.sprite == SP_CACTUS) q.sprite = SP_ROCK;
        q.p = V2(rnd(80, PF_W - 80), y); q.scale = q.sprite == SP_CACTUS ? 1.0f : 1.0f; q.flip = rnd() < .5f; props.push_back(q);
    }
    void die() {
        dying = 0; lives--; stageMisses++; if (boss.active) boss.capture = false;
        boom(pp, 2.5f, RED); sfx(S_DEATH, .6f, pp.x); shake = 8; flash = .3f;
        float lost = tmin(power - 1, .5f); power -= lost; drop(pp + V2(0, -40), I_POWER, (int)(lost / .05f) > 0 ? tmin(5, (int)(lost / .05f)) : 0);
        for (Bullet& b : bu) if (b.alive && len(b.p - pp) < 120) { b.alive = false; spark(b.p, 2, b.col, 1.5f, 3); }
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
        dying = 1; deathbombT = 9; sfx(S_RICOCHET, .5f, pp.x);
    }

    void update(const Input& in) {
        now += 1 / 60.0f; frame++; stateT++;
        if (flash > 0) flash = tmax(0.0f, flash - .04f); if (shake > 0) shake = tmax(0.0f, shake - .5f);
        if (bannerT > 0) bannerT--; if (cardMsgT > 0) cardMsgT--;
        float sspd = state == GS_BOSS || state == GS_DIALOG ? .6f : 1.2f; scroll += sspd;
        for (Prop& q : props) q.p.y += sspd;
        props.erase(std::remove_if(props.begin(), props.end(), [](const Prop& q) { return q.p.y > PF_H + 30; }), props.end());
        if (rnd() < .012f * sspd) addProp(-20);
        stageVis += ((float)stage - stageVis) * .02f;
        if (state == GS_OVER || state == GS_END) { updateFx(); return; }

        // ---- you
        bool canAct = !dying;
        focus = in.focus;
        if (canAct) {
            float sp = focus ? 2.0f : 4.4f; vec2 d = V2((in.right ? 1.0f : 0.0f) - (in.left ? 1.0f : 0.0f), (in.down ? 1.0f : 0.0f) - (in.up ? 1.0f : 0.0f));
            if (d.x && d.y) d *= .7071f; pp += d * sp; pp.x = clampf(pp.x, 8, PF_W - 8); pp.y = clampf(pp.y, 20, PF_H - 16);
            lean += (d.x - lean) * .2f;
        }
        if (invuln > 0) invuln--;
        if (dying) { if (in.pBomb && bombs > 0) useBomb(); else if (--deathbombT <= 0) die(); }
        else if (in.pBomb && bombs > 0 && bombT == 0 && state != GS_DIALOG && state != GS_CLEAR) useBomb();
        bool canShoot = !dying && in.shot && (state == GS_PLAY || state == GS_BOSS || state == GS_AFTER);
        if (shotT > 0) shotT--;
        if (canShoot && shotT == 0) { fire(); shotT = 3; }
        if (bombT > 0) updateBomb();

        // ---- the script
        if (state == GS_PLAY) stageScript();
        if (state == GS_DIALOG) {
            dlgT++;
            if ((in.pShot && dlgT > 10) || in.skip || dlgT > 360) { dlgI++; dlgT = 0; sfx(S_UI, .2f); }
            if (dlgI >= (int)dlg.size()) { state = GS_BOSS; stateT = 0; if (A) A->restartMusic(1); startPhase(0); boss.pause = 30; }
        }
        if (state == GS_AFTER && stateT > 150) { state = GS_CLEAR; stateT = 0; clearBonus = 2000000LL * (stage + 1) + (long long)graze * 1000 + (long long)points * 2000; if (stageMisses == 0) clearBonus += 3000000; addScore(clearBonus); sfx(S_EXTEND, .5f); }
        if (state == GS_CLEAR && stateT > 300) { if (stage < 2) startStage(stage + 1); else { state = GS_END; stateT = 0; won = true; } return; }
        bossUpdate();

        // ---- your shots
        if (boss.hitT > 0) boss.hitT--;
        for (Shot& s : sh) {
            if (!s.alive) continue;
            if (s.kind == 1) {   // the spurs' shots home in a little
                vec2 tgt; float bd = 1e9f; bool have = false;
                for (Enemy& e : en) if (e.alive && e.p.y > 0) { float d = len(e.p - s.p); if (d < bd) { bd = d; tgt = e.p; have = true; } }
                if (boss.active && !boss.dying) { float d = len(boss.p - s.p); if (d < bd) { tgt = boss.p; have = true; } }
                if (have) { vec2 want = norm(tgt - s.p) * 9.0f; s.v = s.v + (want - s.v) * .12f; }
            }
            s.p += s.v; if (s.p.y < -20 || s.p.x < -20 || s.p.x > PF_W + 20 || s.p.y > PF_H + 20) { s.alive = false; continue; }
            for (Enemy& e : en) if (e.alive && e.p.y > -8 && len(e.p - s.p) < e.r + 6) { e.hp -= s.dmg; e.flashT = 3; s.alive = false; addScore(10); spark(s.p, 1, YELLOW, 2, 2); if (e.hp <= 0) killEnemy(e); break; }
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

        // ---- ghost-train lanes: a warning stripe, then the train comes through
        for (Lane& L : lanes) {
            L.t++;
            if (L.t == 50) sfx(S_RICOCHET, .3f, L.dir > 0 ? 0.0f : PF_W, .5f);
            if (L.t >= 50 && L.t < 50 + 36 && L.t % 2 == 0) { Bullet& q = shoot(V2(L.dir > 0 ? -8.0f : PF_W + 8, L.y + rnd(-3, 3)), L.dir > 0 ? 0.0f : PI, 6.5f, B_ORB, L.col); q.keep = 120; q.delay = 0; }
        }
        lanes.erase(std::remove_if(lanes.begin(), lanes.end(), [](const Lane& L) { return L.t > 90; }), lanes.end());

        // ---- enemy bullets
        bool vuln = !dying && invuln == 0 && bombT == 0;
        for (Bullet& b : bu) {
            if (!b.alive) continue;
            b.t++; if (b.delay > 0) { b.delay--; if (b.delay > 0 && b.keep >= 400) continue; }
            if (b.evT && b.t == b.evT) { if (b.evType == 1) { b.ang = aim(b.p); b.spd = b.evSpd; b.acc = 0; b.col = PURPLE; } }
            b.spd = clampf(b.spd + b.acc, b.minSpd, b.maxSpd); b.ang += b.angv; b.gy += b.grav;
            b.p += dir(b.ang) * b.spd; b.p.y += b.gy;
            if (b.keep > 0) b.keep--;
            if (b.keep <= 0 && (b.p.x < -24 || b.p.x > PF_W + 24 || b.p.y < -24 || b.p.y > PF_H + 24)) { b.alive = false; continue; }
            if (b.delay > 0) continue;
            float d = len(b.p - pp);
            if (vuln && d < b.r + 2.2f) { hitPlayer(); if (!god) b.alive = false; vuln = !dying && invuln == 0; continue; }
            if (!b.grazed && d < b.r + 18 && !dying) { b.grazed = true; graze++; addScore(500); sfx(S_GRAZE, .18f, pp.x, 1, .03f); Part q; memset(&q, 0, sizeof q); q.p = pp + norm(b.p - pp) * 8; q.v = norm(pp - b.p) * -1.5f; q.life = q.max = 12; q.size = 3; q.c = WHITE; q.mode = 3; pa.push_back(q); }
        }
        bu.erase(std::remove_if(bu.begin(), bu.end(), [](const Bullet& b) { return !b.alive; }), bu.end());

        // ---- items
        bool all = pp.y < COLLECT_Y || bombT > 0;
        for (Item& k : it) {
            if (!k.alive) continue; k.t++;
            if (all && k.type != I_STAR) k.magnet = true;
            if (k.magnet && !dying) { vec2 d = pp - k.p; float l = len(d); k.p += d * (tmin(l, 9.0f) / tmax(l, .01f)); }
            else { k.v.y = tmin(k.v.y + .06f, 2.2f); k.v.x *= .96f; k.p += k.v; }
            if (k.p.y > PF_H + 16) { k.alive = false; continue; }
            if (!dying && len(k.p - pp) < (k.magnet ? 14 : 22)) { k.alive = false; collect(k, all); }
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
        case I_POINT: { long long v = top ? 50000 : (long long)(50000 * clampf(1 - (k.p.y - COLLECT_Y) / (PF_H - COLLECT_Y), .2f, 1)) / 10 * 10; points++; addScore(v); popup(k.p, top ? GOLD : WHITE, "%lld", v); sfx(S_ITEM, .12f, pp.x, 1, .03f); break; }
        case I_STAR: addScore(300); sfx(S_ITEM, .06f, pp.x, 1.4f, .03f); break;
        case I_BOMB: bombs = tmin(bombs + 1, 8); sfx(S_POWER, .4f, pp.x, .8f); popup(pp + V2(0, -24), ORANGE, "DYNAMITE!"); break;
        case I_LIFE: lives = tmin(lives + 1, 8); sfx(S_EXTEND, .5f, pp.x); popup(pp + V2(0, -24), GOLD, "EXTEND!"); break;
        }
    }
    void fire() {
        int lv = (int)floorf(power); float dmg = 1.4f;
        auto add = [&](vec2 o, float ang, int kind, float d) { Shot s; s.p = pp + o; s.v = dir(-PI * .5f + ang) * (kind ? 7.0f : 13.0f); s.dmg = d; s.kind = kind; s.alive = true; sh.push_back(s); };
        add(V2(-6, -8), 0, 0, dmg); add(V2(6, -8), 0, 0, dmg);
        float sp = focus ? .04f : .16f;
        if (lv >= 2) { add(V2(-10, -4), -sp, 0, dmg * .9f); add(V2(10, -4), sp, 0, dmg * .9f); }
        if (lv >= 3) { add(V2(-14, 0), -sp * 2, 0, dmg * .8f); add(V2(14, 0), sp * 2, 0, dmg * .8f); }
        if (lv >= 2 && shotT == 0 && (frame % 6) < 3) { vec2 so[2]; spurPos(so); for (int i = 0; i < 2; i++) add(so[i] - pp, focus ? 0 : (i ? .3f : -.3f), 1, lv >= 4 ? 1.6f : 1.0f); }
        sfx(S_SHOT, .07f, pp.x, rnd(.95f, 1.05f), .05f);
    }
    // the two spinning spurs that ride beside you (from power 2): they swing in close when you focus
    void spurPos(vec2* o) const { float r = focus ? 16.0f : 30.0f; for (int i = 0; i < 2; i++) o[i] = pp + V2((i ? 1 : -1) * r, focus ? -14.0f : 4.0f); }
    void updateBomb() {
        bombT--; float t = 150.0f - bombT;
        if (t < 22) return;   // the stick flies out, fuse fizzing
        if (t == 22) { flash = .9f; shake = 12; boom(bombP, 3, ORANGE); }
        float rad = tmin(260.0f, (t - 22) * 7);
        for (Bullet& b : bu) if (b.alive && len(b.p - bombP) < rad) { Item k; k.p = b.p; k.v = V2(0, 0); k.type = I_STAR; k.magnet = true; k.alive = true; k.t = 0; it.push_back(k); b.alive = false; }
        lanes.clear();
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

// game.h - MUSKISM. Fling the man, earn money from how far and how high he got, buy upgrades, fling him again.
// The career milestones run from a backpack in Canada to the Throne of the Universe, three million metres up,
// which only accepts an immortal. This file is the simulation and the flow; ui.h draws the screens.
#pragma once
#include <unordered_set>
#include "art.h"
#include "audio.h"

struct Input { bool down[256], pressed[256]; float mx, my; bool click, mdown; };
static bool kUp(const Input& in) { return in.down[VK_UP] || in.down['W']; }
static bool kDn(const Input& in) { return in.down[VK_DOWN] || in.down['S']; }
static bool kThrust(const Input& in) { return in.down[VK_SPACE] || in.down[VK_SHIFT] || in.mdown; }
static bool kGo(const Input& in) { return in.pressed[VK_SPACE] || in.pressed[VK_RETURN] || in.click; }

struct Particle { v2 p, v; float life, max, size, grow, drag, grav, rot, rv; Col c0, c1; int kind; };   // kind 0 blob, 1 spark, 2 debris, 3 shock ring
struct Popup { v2 s; std::string txt; float t, size; Col c; };
struct Flyer { v2 s; float t; int type; };   // loot sucked toward the money counter
struct UiBit { v2 p, v; float life, rot, rv, size; Col c; };   // confetti
enum State { ST_TITLE, ST_INTRO, ST_SHOP, ST_AIM, ST_FLY, ST_RESULT, ST_WIN };

struct SaveV1 { u32 magic, ver; double money, earned; int lvl[7]; int mile[15]; int runs, won; float bestDist, bestAlt; };
struct SaveData { u32 magic, ver; double money, earned; int lvl[U_COUNT]; int mile[NMILE]; int runs, won, introSeen, bestCombo, flips, spare; float bestDist, bestAlt, bestSpeed, pad[5]; };
static const u32 SAVE_MAGIC = 0x4B53554D;

static const Col GOLD = { 1.0f, .8f, .2f, 1 }, GREEN = { .35f, .95f, .45f, 1 }, RED = { 1.0f, .33f, .3f, 1 }, GREY = { .62f, .66f, .72f, 1 }, CYAN = { .4f, .9f, 1.0f, 1 }, BLUEB = { .11f, .61f, .94f, 1 };

struct Game {
    SaveData sv; Audio* au = 0; State st = ST_TITLE; float time = 0, stT = 0, VW = 1280, VH = 720; char savePath[MAX_PATH] = {}; bool quit = false, hasSave = false;
    v2 cam = { 0, 10 }, lead = { 0, 0 }, shakeOff = { 0, 0 }; float scale = 18, shake = 0, acc = 0, zoomPunch = 0;
    View vw;
    // player
    v2 pos = { 0, 0 }, vel = { 0, 0 }; float ang = 0, fuel = 0, fuelMax = 0, lifeUsed = 0, lifeMax = 0, lastAng = 0, flipAcc = 0;
    bool thrusting = false, warping = false, onGround = false, inWater = false, boomDone = false; float maxAlt = 0, maxDist = 0, maxSpeed = 0, groundT = 0, flyT = 0, thudT = 0, rejectT = 0;
    double runCoins = 0, runFines = 0, runBonus = 0; int runFlips = 0, skips = 0, combo = 0, bestComboRun = 0; float comboT = 0;
    std::vector<int> newMiles, toastQ; float toastT = 0; std::string endReason; u32 seed = 1; int biome = 0; float biomeT = 9;
    std::unordered_set<u64> taken; std::vector<Particle> parts; std::vector<Popup> pops; std::vector<Flyer> flyers; std::vector<UiBit> confetti;
    std::vector<v2> trail; float trailT = 0;
    std::string quip; float quipT = 9; float scream = 0, blinkT = 3;
    float aimAng = .6f, power = 0; bool perfect = false;
    float timeScale = 1, slowT = 0, hitstop = 0; Col flashC = { 1, 1, 1, 1 }; float flash = 0, aberr = 0;
    int sel = 8, hover = -1; bool paused = false; float wipeT = 0; double dispMoney = 0; float buyFlash[U_COUNT] = {}; int headline = 0; float tickerX = 0;
    double res[6] = {}, resTotal = 0, resShown = 0; int tallyRow = 0; float tallyT = 0, tickT = 0; bool recDist = false, recAlt = false, recSpeed = false; float prevBestDist = 0, prevBestAlt = 0, prevBestSpeed = 0;
    int introPage = 0; float introT = 0;
    Rng rng = { 777 };

    // ---------------------------------------------------------------- save
    void resetSave() { memset(&sv, 0, sizeof sv); sv.magic = SAVE_MAGIC; sv.ver = 2; }
    bool load() {
        FILE* f = fopen(savePath, "rb"); if (!f) return false; u8 raw[sizeof(SaveData) + 64]; size_t n = fread(raw, 1, sizeof raw, f); fclose(f);
        if (n >= 8) { u32 m, v; memcpy(&m, raw, 4); memcpy(&v, raw + 4, 4); if (m != SAVE_MAGIC) return false;
            if (v == 1 && n == sizeof(SaveV1)) {
                SaveV1 o; memcpy(&o, raw, sizeof o); resetSave(); sv.money = o.money; sv.earned = o.earned; for (int i = 0; i < 7; i++) sv.lvl[i] = o.lvl[i];
                for (int i = 0; i < 15; i++) sv.mile[i] = o.mile[i]; sv.runs = o.runs; sv.won = o.won; sv.bestDist = o.bestDist; sv.bestAlt = o.bestAlt; sv.introSeen = 1;
            } else if (v == 2 && n == sizeof(SaveData)) memcpy(&sv, raw, sizeof sv); else return false; }
        else return false;
        for (int i = 0; i < U_COUNT; i++) if (sv.lvl[i] < 0 || sv.lvl[i] >= UPS[i].n) { resetSave(); return false; }
        return true;
    }
    void save() { FILE* f = fopen(savePath, "wb"); if (f) { fwrite(&sv, sizeof sv, 1, f); fclose(f); } }
    void init(Audio* a, const char* path) { au = a; strncpy(savePath, path, MAX_PATH - 1); resetSave(); hasSave = load(); if (!hasSave) resetSave(); dispMoney = sv.money; headline = (int)(GetTickCount() % NHEAD); setState(ST_TITLE); }

    float val(int u) const { return UPS[u].val[sv.lvl[u]]; }
    int lvl(int u) const { return sv.lvl[u]; }
    bool immortal() const { return lvl(U_LIFE) == UPS[U_LIFE].n - 1; }
    void setState(State s) { st = s; stT = 0; paused = false; }
    void sfx(int id, float g = 1, float r = 1, float pan = 0) { if (au) au->play(id, g, r, pan); }
    int milesDone() const { int n = 0; for (int i = 0; i < NMILE; i++) n += sv.mile[i] != 0; return n; }

    // ---------------------------------------------------------------- camera
    v2 toS(v2 w) const { return vw.toS(w); }
    void frameAt(v2 w, v2 s, float viewH) { scale = VH / viewH; cam.x = w.x - (s.x - VW * .5f) / scale; cam.y = w.y - (VH * .5f - s.y) / scale; }

    // ---------------------------------------------------------------- launcher geometry
    v2 pivot() const { return V2(0, 1.2f + lvl(U_LAUNCH) * 1.0f); }
    float railLen() const { return 5 + lvl(U_LAUNCH) * 1.3f; }
    v2 launchTip() const { return pivot() + dir(aimAng) * railLen() + perp(dir(aimAng)) * .45f; }
    static float truckX(int k) { return 150.0f + k * 260.0f + h01(hash32(k * 31 + 7)) * 90.0f; }

    // ---------------------------------------------------------------- objects
    template<class F> void eachObj(float x0, float y0, float x1, float y1, int Lmin, int Lmax, float minCellPx, F f) {
        for (int L = Lmin; L <= Lmax; L++) {
            const Layer& ly = LAY[L]; if (ly.cell * scale < minCellPx) continue;
            float m = ly.cell + 60 / scale, a0 = tmax(y0 - m, ly.y0), a1 = tmin(y1 + m, ly.y1); if (a0 > a1) continue;
            int cx0 = (int)floorf((x0 - m) / ly.cell), cx1 = (int)floorf((x1 + m) / ly.cell), cy0 = (int)floorf((a0 - ly.y0) / ly.cell), cy1 = (int)floorf((a1 - ly.y0) / ly.cell);
            if ((double)(cx1 - cx0 + 1) * (double)(cy1 - cy0 + 1) > 60000) continue;
            for (int cy = tmax(cy0, 0); cy <= cy1; cy++) for (int cx = cx0; cx <= cx1; cx++) { Obj o; if (makeObj(L, cx, cy, seed, o) && !taken.count(o.id)) f(o); }
        }
    }
    float effR(const Obj& o) const { return tmax(o.r, o.minpx / scale); }
    float playerK() const { return tmax(scale, 15.0f); }

    void addP(v2 p, v2 v, float life, float size, Col a, Col b2, int kind = 0, float grow = 0, float drag = 1.5f, float grav = 0) {
        Particle q; q.p = p; q.v = v; q.life = q.max = life; q.size = size; q.grow = grow; q.drag = drag; q.grav = grav; q.rot = rng.r(0, 6.28f); q.rv = rng.r(-10, 10); q.c0 = a; q.c1 = b2; q.kind = kind; parts.push_back(q);
    }
    void burst(v2 p, int n, float speedPx, Col a, Col b2, float size, float life, int kind = 0, float grav = 0) {
        for (int i = 0; i < n; i++) addP(p, dir(rng.r(0, 2 * PI)) * (rng.r(.3f, 1.0f) * speedPx / scale), life * rng.r(.6f, 1.0f), size * rng.r(.6f, 1.2f), a, b2, kind, 0, 1.5f, grav);
    }
    void shock(v2 p, float px, Col c, float life = .45f) { addP(p, V2(0, 0), life, 4, c, fade(c, 0), 3, px / life, 0); }
    void popup(const std::string& s, Col c, float size = 22) { Popup p; p.s = toS(pos) + V2(rng.r(-30, 30), -60); p.txt = s; p.t = 0; p.size = size; p.c = c; pops.push_back(p); }
    void say(const char* const* list, int n, float chance = 1) { if (rng.f() > chance || quipT < 1.2f) return; quip = list[rng.next() % n]; quipT = 0; }
    void punch(float z, float sh) { zoomPunch = tmax(zoomPunch, z); shake = tmax(shake, sh); }

    void loot(const Obj& o, double v) {
        double mult = 1 + tmin(combo / 5, 6) * .5; combo++; comboT = 1.8f; bestComboRun = tmax(bestComboRun, combo);
        runCoins += v * mult; std::string s = "+" + fmtMoney(v * mult); if (mult > 1) s += fmt("  x%.1f", mult);
        popup(s, GOLD, o.type == OB_VAULT || o.type == OB_ROADSTER ? 30.0f : 22.0f);
        Flyer f; f.s = toS(o.p); f.t = 0; f.type = o.type; flyers.push_back(f);
        if (combo % 5 == 0 && combo > 0) { sfx(S_ZAP, .5f, 1 + combo * .02f); }
    }
    void hitObj(const Obj& o) {
        taken.insert(o.id); float arm = val(U_ARMOR); float pan = clampf((toS(o.p).x - VW * .5f) / (VW * .5f), -1, 1);
        switch (o.type) {
        case OB_COIN: case OB_SAT: case OB_VAULT:
            loot(o, o.val); sfx(S_COIN, .7f, (o.type == OB_COIN ? 1.0f : o.type == OB_SAT ? .85f : .7f) * (1 + tmin(combo, 24) * .015f), pan);
            burst(o.p, 10, 180, C4(2.4f, 1.8f, .4f, 1), fade(GOLD, 0), 4, .5f, 1); shock(o.p, 40, C4(2, 1.6f, .5f, .8f), .3f); break;
        case OB_ROADSTER: loot(o, o.val); popup("STARMAN SAYS HI", WHITE, 26); sfx(S_MILE, .6f, 1.3f, pan); burst(o.p, 20, 260, C4(2.4f, .6f, .6f, 1), fade(WHITE, 0), 5, .8f, 1); say(Q_GOOD, QN(Q_GOOD)); break;
        case OB_FUEL:
            if (fuelMax > 0) { fuel = tmin(fuelMax, fuel + fuelMax * .4f); popup("+FUEL", RED); } else { runCoins += 5; popup("+$5M (sold it)", GOLD); }
            sfx(S_FUEL, 1, 1, pan); burst(o.p, 8, 140, C4(2.4f, .8f, .3f, 1), fade(RED, 0), 4, .4f, 1); break;
        case OB_RING: vel *= 1.3f; popup("HYPERLOOP!", CYAN, 26); sfx(S_RING, 1, 1, pan); burst(o.p, 16, 260, C4(1, 2.6f, 3, 1), fade(WHITE, 0), 3, .5f, 1); shock(o.p, 120, C4(.8f, 2, 2.4f, 1)); punch(.06f, .2f); break;
        case OB_HOLE: vel *= (o.layer == 3 ? 1.6f : 1.4f); popup("WORMHOLE!", hexc(0xd58cff), 30); sfx(S_RING, 1, .7f, pan); sfx(S_WHOOSH); punch(.15f, .5f); flashC = hexc(0xc070ff); flash = .35f;
            burst(o.p, 24, 320, C4(2, 1, 3, 1), fade(BLACK, 0), 7, .7f); break;
        case OB_SHORT: vel *= arm; vel.y -= 12; popup("SHORTED!", RED, 28); sfx(S_HIT, 1, 1, pan); hitstop = .07f; punch(.1f, .7f); aberr = .02f; scream = 1; say(Q_HIT, QN(Q_HIT));
            burst(o.p, 14, 220, hexc(0xb3202a), fade(GREY, 0), 6, .8f, 2, -20); break;
        case OB_INVEST: vel.y = tmax(vel.y, 0.0f) + 30; loot(o, o.val); popup("FUNDED!", GREEN, 24); sfx(S_BOING, 1, 1, pan); burst(o.p, 14, 180, C4(.6f, 2.2f, .8f, 1), fade(WHITE, 0), 4, .6f, 1); say(Q_GOOD, QN(Q_GOOD), .5f); break;
        case OB_BIRD: vel *= (1 + arm) * .5f; popup("RATIO'D", BLUEB, 24); sfx(S_HIT, .6f, 1.4f, pan); hitstop = .04f; punch(.05f, .3f); burst(o.p, 12, 160, BLUEB, fade(WHITE, 0), 5, .9f, 2, -30); say(Q_HIT, QN(Q_HIT), .5f); break;
        case OB_ROCK: vel *= arm; popup("ASTEROID!", RED, 28); sfx(S_HIT, 1, .7f, pan); sfx(S_THUD); hitstop = .09f; punch(.14f, .9f); aberr = .03f; scream = 1; say(Q_HIT, QN(Q_HIT));
            burst(o.p, 20, 280, GREY, fade(hexc(0x404040), 0), 8, 1.0f, 2); break;
        case OB_UFO: { vel *= arm; double fine = runCoins * .1 + 20; runFines += fine; popup("SEC FINE -" + fmtMoney(fine), RED, 26); sfx(S_FINE, 1, 1, pan); hitstop = .06f; punch(.08f, .5f); flashC = hexc(0x60ff80); flash = .25f;
            burst(o.p, 14, 220, C4(.8f, 2.4f, 2.6f, 1), fade(WHITE, 0), 5, .6f, 1); say(Q_HIT, QN(Q_HIT)); } break;
        }
        if (o.type == OB_SHORT || o.type == OB_ROCK || o.type == OB_UFO || o.type == OB_BIRD) combo = 0;
    }
    void collide(v2 a, v2 b) {
        float pr = tmax(1.0f, 15.0f / scale), mag = val(U_MAGNET) / scale;
        eachObj(tmin(a.x, b.x) - pr - mag, tmin(a.y, b.y) - pr - mag, tmax(a.x, b.x) + pr + mag, tmax(a.y, b.y) + pr + mag, 0, 3, 0, [&](const Obj& o) {
            float r = effR(o) + pr + (isLoot(o.type) ? mag : 0.0f); if (segDist(o.p, a, b) < r) hitObj(o);
        });
    }

    // ---------------------------------------------------------------- run flow
    void startRun() {
        setState(ST_AIM); fuelMax = lvl(U_ENGINE) > 0 ? val(U_FUEL) : 0; fuel = fuelMax; lifeMax = val(U_LIFE); lifeUsed = 0;
        maxAlt = maxDist = maxSpeed = 0; runCoins = runFines = runBonus = 0; runFlips = skips = combo = bestComboRun = 0; comboT = 0; newMiles.clear(); taken.clear(); parts.clear(); pops.clear(); flyers.clear(); toastQ.clear(); toastT = 0;
        seed = hash32(sv.runs * 7919u + 12345u); groundT = flyT = 0; onGround = inWater = boomDone = false; thrusting = warping = false; vel = V2(0, 0); lead = V2(0, 0); rejectT = 0; acc = 0; trail.clear();
        flipAcc = 0; biome = 0; biomeT = 9; quipT = 9; scream = 0; timeScale = 1; slowT = 0; hitstop = 0;
        sfx(S_UI);
    }
    void launch() {
        perfect = power > .965f; float v = val(U_LAUNCH) * power * (perfect ? 1.12f : 1.0f); int t = lvl(U_LAUNCH);
        pos = launchTip(); vel = dir(aimAng) * v; ang = lastAng = aimAng; setState(ST_FLY); sfx(S_LAUNCH, 1, 1.15f - t * .07f); if (t >= 3) sfx(S_ZAP, .6f, .8f + t * .05f); if (t == 1) sfx(S_SPRING);
        punch(.18f + t * .02f, .7f); burst(pos, 30, 300, C4(2.2f, 2.0f, 1.6f, 1), fade(GREY, 0), 9, .9f); shock(pos, 90 + t * 20, C4(1.6f, 1.6f, 1.6f, .8f));
        say(Q_LAUNCH, QN(Q_LAUNCH)); scream = .6f;
        if (perfect) { popup("PERFECT LAUNCH!", GOLD, 30); slowT = .7f; flashC = WHITE; flash = .3f; sfx(S_STAMP, .7f, 1.2f); }
    }
    void endRun(const std::string& why) {
        endReason = why; prevBestDist = sv.bestDist; prevBestAlt = sv.bestAlt; prevBestSpeed = sv.bestSpeed;
        res[0] = maxDist * .5; res[1] = maxAlt * 1.0; res[2] = runCoins; res[3] = runBonus; res[4] = runFlips * 15.0 + skips * 10.0; res[5] = -runFines;
        resTotal = tmax(1.0, res[0] + res[1] + res[2] + res[3] + res[4] + res[5]);
        recDist = maxDist > prevBestDist + 1 && sv.runs > 0; recAlt = maxAlt > prevBestAlt + 1 && sv.runs > 0; recSpeed = maxSpeed > prevBestSpeed + 1 && sv.runs > 0;
        sv.money += resTotal; sv.earned += resTotal; sv.runs++; sv.bestDist = tmax(sv.bestDist, maxDist); sv.bestAlt = tmax(sv.bestAlt, maxAlt); sv.bestSpeed = tmax(sv.bestSpeed, maxSpeed);
        sv.flips += runFlips; sv.bestCombo = tmax(sv.bestCombo, bestComboRun); save(); hasSave = true;
        thrusting = warping = false; tallyRow = 0; tallyT = 0; resShown = 0; tickT = 0; setState(ST_RESULT);
        if (rng.f() < .7f) { quip = Q_LAND[rng.next() % QN(Q_LAND)]; quipT = 0; }
    }
    void win() { endRun("ASCENDED"); sv.won = 1; save(); setState(ST_WIN); sfx(S_WIN); flashC = WHITE; flash = 1; }
    void buy(int u) {
        const UpDef& d = UPS[u]; int l = sv.lvl[u];
        if (l + 1 >= d.n || sv.money < d.cost[l + 1]) { sfx(S_NO); buyFlash[u] = -.4f; return; }
        sv.money -= d.cost[l + 1]; sv.lvl[u]++; save(); sfx(S_BUY); sfx(S_STAMP, .5f); buyFlash[u] = 1;
        float x, y, w, h; card(u, x, y, w, h);
        for (int i = 0; i < 60; i++) { UiBit c; c.p = V2(x + w * .5f, y + h * .5f); c.v = dir(rng.r(0, 2 * PI)) * rng.r(150, 520) + V2(0, -200); c.life = rng.r(1.0f, 2.0f); c.rot = rng.r(0, 6); c.rv = rng.r(-12, 12); c.size = rng.r(4, 9);
            static const u32 cc[5] = { 0xffd040, 0xff4060, 0x40c0ff, 0x60e060, 0xffffff }; c.c = hexc(cc[rng.next() % 5]); confetti.push_back(c); }
    }

    // ---------------------------------------------------------------- physics
    void step(float h, const Input& in) {
        v2 prev = pos; float alt = tmax(pos.y, 0.0f), rho = alt < ATM ? sq(1 - alt / ATM) : 0.0f, g = G0 * sq(GR / (GR + alt));
        int rot = (kUp(in) ? 1 : 0) - (kDn(in) ? 1 : 0); float sp = len(vel), wingK = val(U_WINGS); bool th = kThrust(in);
        ang += rot * 2.8f * h;
        if (!rot && sp > 2 && wingK == 0 && rho > 0 && !onGround) ang += wrapA(atan2f(vel.y, vel.x) - ang) * tmin(1.0f, rho * sp * .05f * h);
        if (onGround && !rot && !th) ang += wrapA(0 - ang) * tmin(1.0f, 5 * h);
        v2 hd = dir(ang), a = V2(0, -g);
        if (sp > .5f && rho > 0) {
            v2 vd = vel * (1 / sp); float al = atan2f(cross(vd, hd), dot(vd, hd));
            if (wingK > 0) { float L = clampf(rho * wingK * sp * sp * sinf(2 * al), -G0 * 6, G0 * 6); a += perp(vd) * L; }
            float s2 = sq(sinf(al)), cd = .00035f + (wingK > 0 ? (.0015f + wingK * 1.2f) * s2 : .0006f * s2);
            a -= vd * (rho * cd * sp * sp);
        }
        thrusting = warping = false;
        float eng = val(U_ENGINE), wk = val(U_WARP);
        if (th && eng > 0 && fuel > 0) { a += hd * eng; fuel = tmax(0.0f, fuel - h); thrusting = true; }
        if (th && wk > 0 && alt > ATM) { a += hd * (wk * tmax(sp, 60.0f)); warping = true; }
        vel += a * h; pos += vel * h;
        onGround = false;
        bool water = pos.x > OCEAN_X;
        if (pos.y <= 0) {
            pos.y = 0;
            if (water) {
                if (!inWater && vel.y < -4) {
                    float sx = fabsf(vel.x), sy = -vel.y;
                    if (sx > 22 && sy < sx * .55f) { vel.y = sy * .62f; vel.x *= .86f; skips++; popup(skips == 1 ? "SKIP!" : fmt("SKIP x%d", skips), CYAN, 24); sfx(S_SPLASH, .6f, 1.4f); }
                    else { inWater = true; sfx(S_SPLASH); punch(.08f, .4f); }
                    for (int i = 0; i < 26; i++) addP(pos, V2(rng.r(-.4f, .4f) * sx * .3f + vel.x * .1f, rng.r(4, 14 + sy * .4f)), rng.r(.5f, 1.1f), rng.r(3, 8), hexc(0xe8f6ff), hexc(0x8ac4f0, 0), 0, 4, .5f, 1);
                } else inWater = true;
                if (inWater) { vel *= expf(-2.6f * h); vel.y = tmax(vel.y, 0.0f); onGround = true; }
            } else if (vel.y < -6) {
                float imp = -vel.y; vel.y = imp * .38f; vel.x *= .8f; if (thudT <= 0) { sfx(S_THUD, clampf(imp / 30, .3f, 1)); thudT = .15f; }
                punch(clampf(imp / 400, 0, .12f), clampf(imp / 60, 0, .6f)); Col dc = bcol(pos.x, 4);
                for (int i = 0; i < 14; i++) addP(pos, V2(rng.r(-1, 1) * (8 + imp * .3f) + vel.x * .2f, rng.r(2, 6 + imp * .3f)), rng.r(.4f, .9f), rng.r(3, 7), dc, fade(dc, 0), 2, 0, .8f, 1);
                if (imp > 25) scream = 1;
            } else { vel.y = tmax(vel.y, 0.0f); onGround = true; vel.x *= expf(-1.8f * h); }
        } else inWater = false;
        if (pos.y < 2.4f && vel.y < 0 && pos.x > 120 && pos.x < OCEAN_X) {
            int k = (int)floorf((pos.x - 150) / 260);
            for (int j = k - 1; j <= k; j++) if (j >= 0 && fabsf(pos.x - truckX(j)) < 3.6f) { pos.y = 2.4f; vel.y = tmax(-vel.y * 1.05f, 20.0f); vel.x = vel.x * 1.1f + 4; popup("CYBERBOUNCE!", GREY, 26); sfx(S_BOING); punch(.06f, .3f); break; }
        }
        // flips
        if (pos.y > 2.5f && !onGround) {
            flipAcc += wrapA(ang - lastAng);
            if (fabsf(flipAcc) >= 2 * PI) { flipAcc -= (flipAcc > 0 ? 2 : -2) * PI; runFlips++; popup(runFlips == 1 ? "FLIP!" : fmt("FLIP x%d", runFlips), hexc(0xff80ff), 26); sfx(S_FLIP, .8f, 1 + runFlips * .05f); }
        } else flipAcc = 0;
        lastAng = ang;
        sp = len(vel);
        if (!boomDone && sp > MACH && pos.y < ATM) {
            boomDone = true; popup("SONIC BOOM", WHITE, 34); sfx(S_BOOM); punch(.2f, 1.0f); flashC = WHITE; flash = .3f; aberr = .03f; runBonus += 50;
            shock(pos, 420, C4(1.6f, 1.7f, 2, .9f), .7f); shock(pos, 260, C4(1.6f, 1.7f, 2, .6f), .5f);
        }
        maxDist = tmax(maxDist, pos.x); maxAlt = tmax(maxAlt, pos.y); maxSpeed = tmax(maxSpeed, sp);
        if (pos.y > ATM) lifeUsed += h;
        collide(prev, pos);
    }

    // ---------------------------------------------------------------- per-state updates
    void updTitle(float dt, const Input& in) {
        (void)dt; float t = time * 26; float x = fmodf(t, 11000.0f) - 120;
        scale = VH / 70; cam = V2(x, 24);
        wipeT = tmax(0.0f, wipeT - dt);
        if (in.pressed[VK_ESCAPE]) quit = true;
        if (in.pressed[VK_DELETE]) { if (wipeT > 0) { resetSave(); save(); hasSave = false; wipeT = 0; dispMoney = 0; sfx(S_DIE); } else wipeT = 3; }
        if (stT > .3f && kGo(in)) { sfx(S_WHOOSH); if (!sv.introSeen) { introPage = 0; introT = 0; setState(ST_INTRO); } else setState(ST_SHOP); }
    }
    void updIntro(float dt, const Input& in) {
        scale = VH / 40; cam = V2(-28, 14); introT += dt; const int N = 5;
        if (introT > 2.6f || (kGo(in) && stT > .2f)) { introPage++; introT = 0; sfx(S_TICK, .6f); }
        if (in.pressed[VK_ESCAPE] || introPage >= N) { sv.introSeen = 1; save(); setState(ST_SHOP); sfx(S_MILE, .6f); }
    }
    void shopFrame() { v2 pv = pivot(); float vh = 30 + lvl(U_LAUNCH) * 5.0f; frameAt(pv + V2(4, 2), V2(VW * .32f, VH * .36f), vh); }
    // shop layout: 4x2 cards along the bottom, the launch button at the bottom right
    void card(int i, float& x, float& y, float& w, float& h) const {
        float gx = 24, gw = VW - 24 - 330, gap = 12; w = (gw - gx - gap * 3) / 4; h = 128;
        int col = i % 4, row = i / 4; x = gx + col * (w + gap); y = VH - 44 - 2 * h - gap + row * (h + gap);
        if (i == 8) { x = VW - 330 + 12; w = 330 - 36; y = VH - 44 - h; }
    }
    void updShop(float dt, const Input& in) {
        shopFrame(); aimAng = .6f;
        for (int i = 0; i < U_COUNT; i++) buyFlash[i] = buyFlash[i] > 0 ? tmax(0.0f, buyFlash[i] - dt * 1.5f) : tmin(0.0f, buyFlash[i] + dt);
        if (in.pressed[VK_ESCAPE]) { setState(ST_TITLE); sfx(S_UI); return; }
        int old = sel;
        if (in.pressed[VK_LEFT] || in.pressed['A']) sel = sel == 8 ? 3 : (sel % 4 == 0 ? sel : sel - 1);
        if (in.pressed[VK_RIGHT] || in.pressed['D']) sel = sel == 8 ? 8 : (sel % 4 == 3 ? 8 : sel + 1);
        if (in.pressed[VK_UP] || in.pressed['W']) sel = sel == 8 ? 3 : (sel >= 4 ? sel - 4 : sel);
        if (in.pressed[VK_DOWN] || in.pressed['S']) sel = sel == 8 ? 8 : (sel < 4 ? sel + 4 : sel);
        if (sel != old) sfx(S_UI, .4f);
        for (int i = 0; i < U_COUNT; i++) if (in.pressed['1' + i]) { sel = i; buy(i); }
        int hv = -1; for (int i = 0; i < 9; i++) { float x, y, w, h; card(i, x, y, w, h); if (in.mx >= x && in.mx < x + w && in.my >= y && in.my < y + h) hv = i; }
        if (hv != hover && hv >= 0) sfx(S_HOVER, .5f); hover = hv;
        if (in.click && hover >= 0) { sel = hover; if (sel == 8) { startRun(); return; } buy(sel); }
        if (in.pressed[VK_RETURN]) { if (sel == 8) { startRun(); return; } buy(sel); }
        if (in.pressed[VK_SPACE] && stT > .2f) startRun();
    }
    void updAim(float dt, const Input& in) {
        int t = lvl(U_LAUNCH); v2 pv = pivot(); float vh = 30 + t * 6.0f; frameAt(pv + V2(4, 2), V2(VW * .36f, VH * .5f), vh);
        if (kUp(in)) aimAng += .9f * dt; if (kDn(in)) aimAng -= .9f * dt; aimAng = clampf(aimAng, 5 * PI / 180, 80 * PI / 180);
        float prevP = power; power = .5f + .5f * (.5f - .5f * cosf(stT * 3.3f));
        if (prevP < .965f && power >= .965f) sfx(S_TICK, .5f, 1.5f);
        pos = launchTip(); ang = aimAng;
        if (in.pressed[VK_ESCAPE]) { setState(ST_SHOP); return; }
        if (stT > .3f && kGo(in)) launch();
    }
    void updFly(float dt, const Input& in) {
        if (paused) {
            if (in.pressed[VK_ESCAPE] || in.pressed['P']) paused = false;
            if (in.pressed['B']) endRun("BAILED OUT");
            if (in.pressed['Q']) { endRun("BAILED OUT"); setState(ST_TITLE); }
            return;
        }
        if (in.pressed[VK_ESCAPE] || in.pressed['P']) { paused = true; sfx(S_UI); return; }
        if (in.pressed['B']) { endRun("BAILED OUT"); return; }
        slowT = tmax(0.0f, slowT - dt); timeScale += ((slowT > 0 ? .3f : 1.0f) - timeScale) * damp(10, dt);
        float sdt = dt * timeScale;
        if (hitstop > 0) { hitstop -= dt; sdt = 0; }
        flyT += sdt; thudT -= sdt; rejectT -= sdt;
        acc += tmin(sdt, .1f); const float H = 1.0f / 120; int n = 0;
        while (acc >= H && n < 16) { step(H, in); acc -= H; n++; }
        if (comboT > 0) { comboT -= sdt; if (comboT <= 0) combo = 0; }
        // camera
        float sp = len(vel), viewH = tmin(34 + sp * 1.25f, 400000.0f), ls = logf(scale);
        ls += (logf(VH / viewH) - ls) * damp(2.2f, dt); scale = expf(ls);
        v2 vd = sp > 1 ? vel * (1 / sp) : V2(0, 0);
        lead += (vd * (VH / scale * .2f) - lead) * damp(2.5f, dt);
        cam = pos + lead; cam.y = tmax(cam.y, VH / scale * .12f);
        // trail
        trailT += sdt; if (trailT > .02f && sdt > 0) { trailT = 0; trail.push_back(pos); if (trail.size() > 50) trail.erase(trail.begin()); }
        // biome banner
        if (pos.y < 600) { int bi = biomeAt(pos.x); if (bi != biome) { biome = bi; biomeT = 0; sfx(S_WHOOSH, .5f); } }
        biomeT += dt;
        // career
        for (int i = 0; i < NMILE - 1; i++) if (!sv.mile[i]) {
            bool ok = MILES[i].kind == 0 ? maxDist >= MILES[i].need : maxAlt >= MILES[i].need;
            if (ok) { sv.mile[i] = 1; runBonus += MILES[i].bonus; newMiles.push_back(i); toastQ.push_back(i); sfx(S_MILE); save(); flashC = hexc(0xffe080); flash = .18f; say(Q_GOOD, QN(Q_GOOD), .6f); }
        }
        if (pos.y >= THRONE) {
            if (lifeMax < 0) { sv.mile[NMILE - 1] = 1; win(); return; }
            pos.y = THRONE - 1; vel.y = -fabsf(vel.y) * .3f; if (rejectT <= 0) { toastQ.push_back(-2); sfx(S_FINE); rejectT = 5; } punch(.2f, 1);
        }
        // exhaust
        if ((thrusting || warping) && sdt > 0) {
            v2 hd = dir(ang); float k = playerK() / scale;
            for (int i = 0; i < 3; i++) {
                v2 p = pos - hd * (.8f * k) + perp(hd) * (.44f * k);
                if (thrusting) addP(p, -hd * (rng.r(120, 220) / scale) + perp(hd) * (rng.r(-40, 40) / scale) + vel * .6f, rng.r(.35f, .8f), rng.r(6, 12), C4(1.4f, .9f, .5f, .7f), fade(hexc(0x606064), 0), 0, 30, 2.5f);
                else addP(p, -hd * (rng.r(80, 160) / scale) + vel * .7f, rng.r(.3f, .6f), rng.r(3, 6), C4(2.6f, 1.8f, .5f, 1), C4(1, .5f, .1f, 0), 1);
            }
        }
        if (au) { float alt = tmax(pos.y, 0.0f), rho = alt < ATM ? sq(1 - alt / ATM) : 0.0f; au->wind = sat(rho * sp / 110); au->rocket = thrusting ? 1.0f : 0.0f; au->rocketPitch = .8f + .1f * lvl(U_ENGINE); au->warp = warping ? 1.0f : 0.0f; }
        // run over?
        if (onGround && len(vel) < 1.5f && !thrusting) groundT += dt; else groundT = 0;
        if (groundT > .8f) { endRun(inWater ? "SLEEPS WITH THE DOLPHINS" : maxDist < 60 ? "FACEPLANTED" : "LANDED"); sfx(S_THUD); return; }
        if (lifeMax > 0 && lifeUsed >= lifeMax) { endRun("DIED OF OLD AGE IN SPACE"); sfx(S_DIE); return; }
        if (flyT > 900) { endRun("RAN OUT OF ATTENTION SPAN"); return; }
    }
    void updResult(float dt, const Input& in) {
        // camera rests on the landing spot
        float ls = logf(scale); ls += (logf(VH / 50) - ls) * damp(1.5f, dt); scale = expf(ls); cam += (pos + V2(0, 8) - cam) * damp(2, dt);
        // tally: one row at a time, ticking
        const int ROWS = 6;
        if (tallyRow < ROWS) {
            tallyT += dt * ((in.down[VK_SPACE] || in.mdown) && stT > .5f ? 6.0f : 1.0f);
            tickT -= dt; if (tickT <= 0 && fabs(res[tallyRow]) > .5) { sfx(S_TICK, .35f, 1 + tallyRow * .08f); tickT = .045f; }
            if (tallyT > (fabs(res[tallyRow]) > .5 ? .55f : .12f)) { tallyT = 0; tallyRow++; if (tallyRow == ROWS) { sfx(S_STAMP); punch(0, .3f); if (recDist || recAlt || recSpeed) sfx(S_MILE, .6f, 1.2f); } }
            return;
        }
        tallyT += dt;
        if (tallyT > .4f && (kGo(in) || in.pressed[VK_ESCAPE])) { sfx(S_UI); headline = (headline + 1 + (int)(rng.next() % 3)) % NHEAD; tickerX = 0; setState(ST_SHOP); }
    }
    void updWin(float dt, const Input& in) {
        (void)dt;
        if (stT > 1.0f && rng.f() < dt * 2.4f) {   // fireworks, in screen space (layer 0 for bloom)
            v2 c = V2(rng.r(VW * .1f, VW * .9f), rng.r(VH * .1f, VH * .45f)); static const u32 fc[5] = { 0xffd040, 0xff4060, 0x40c0ff, 0x60ff80, 0xff80ff }; Col k = hexc(fc[rng.next() % 5]);
            for (int i = 0; i < 70; i++) { UiBit b; b.p = c; b.v = dir(rng.r(0, 6.28f)) * rng.r(60, 260); b.life = rng.r(1.2f, 2.2f); b.rot = 0; b.rv = 0; b.size = rng.r(2, 4); b.c = k; confetti.push_back(b); }
            sfx(S_BOOM, .35f, rng.r(1.4f, 2.0f), rng.r(-.8f, .8f));
        }
        float creditsLen = 10 + NCREDITS * 1.1f;
        if ((stT > 4 && (kGo(in) || in.pressed[VK_ESCAPE])) || stT > creditsLen + 8) { sfx(S_UI); confetti.clear(); setState(ST_SHOP); }
    }

    void updFx(float dt) {
        float sdt = st == ST_FLY ? dt * timeScale * (hitstop > 0 ? 0 : 1) : dt;
        for (size_t i = 0; i < parts.size();) {
            Particle& q = parts[i]; q.life -= sdt; if (q.life <= 0) { parts[i] = parts.back(); parts.pop_back(); continue; }
            q.p += q.v * sdt; q.v *= expf(-q.drag * sdt); q.v.y -= q.grav * G0 * sdt; q.size += q.grow * sdt; q.rot += q.rv * sdt;
            if (q.kind == 2 && q.p.y < 0) { q.p.y = 0; q.v.y = -q.v.y * .4f; q.v.x *= .7f; }
            i++;
        }
        if (parts.size() > 4000) parts.erase(parts.begin(), parts.begin() + (parts.size() - 4000));
        for (size_t i = 0; i < pops.size();) { Popup& p = pops[i]; p.t += dt; p.s.y -= 40 * dt; if (p.t > 1.5f) { pops.erase(pops.begin() + i); continue; } i++; }
        for (size_t i = 0; i < flyers.size();) { flyers[i].t += dt * 1.6f; if (flyers[i].t >= 1) { flyers.erase(flyers.begin() + i); continue; } i++; }
        for (size_t i = 0; i < confetti.size();) { UiBit& c = confetti[i]; c.life -= dt; if (c.life <= 0) { confetti[i] = confetti.back(); confetti.pop_back(); continue; } c.p += c.v * dt; c.v *= expf(-1.6f * dt); c.v.y += (st == ST_WIN ? 60.0f : 500.0f) * dt; c.rot += c.rv * dt; i++; }
        if (!toastQ.empty()) { toastT += dt; if (toastT > 3.8f) { toastQ.erase(toastQ.begin()); toastT = 0; } }
        quipT += dt; scream = tmax(0.0f, scream - dt * 1.2f);
        blinkT -= dt; if (blinkT < -.12f) blinkT = rng.r(2, 5);
        flash = tmax(0.0f, flash - dt * 2.2f); aberr = tmax(0.0f, aberr - dt * .08f); zoomPunch *= expf(-6 * dt);
        dispMoney += (sv.money - dispMoney) * damp(6, dt); if (fabs(sv.money - dispMoney) < .5) dispMoney = sv.money;
        tickerX += dt * 90;
    }

    void frame(float dt, Input& in, Batch& b, PC16& sky, PC16& post);
    // drawing lives in ui.h
    Look look(bool flame) const;
    void drawWorld(Batch& b);
    void drawHud(Batch& b); void drawToast(Batch& b); void drawQuip(Batch& b); void drawTitle(Batch& b); void drawIntro(Batch& b);
    void drawShop(Batch& b, const Input& in); void drawAim(Batch& b); void drawResult(Batch& b); void drawWin(Batch& b); void drawFlyers(Batch& b);
    void panel(Batch& b, float x, float y, float w, float h, float r = 14, float a = .82f);
};

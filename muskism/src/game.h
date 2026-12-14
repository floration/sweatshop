// game.h - MUSKISM. Fling the man, earn money from how far and how high he got, buy upgrades, fling him again.
// The career milestones run from a backpack in Canada to the Throne of the Universe, three million metres up,
// which only accepts an immortal.
#pragma once
#include <unordered_set>
#include "draw.h"
#include "audio.h"

struct Input { bool down[256], pressed[256]; float mx, my; bool click, mdown; };
static bool kUp(const Input& in) { return in.down[VK_UP] || in.down['W']; }
static bool kDn(const Input& in) { return in.down[VK_DOWN] || in.down['S']; }
static bool kThrust(const Input& in) { return in.down[VK_SPACE] || in.down[VK_SHIFT] || in.mdown; }
static bool kGo(const Input& in) { return in.pressed[VK_SPACE] || in.pressed[VK_RETURN] || in.click; }

static const float ATM = 3000.0f, G0 = 18.0f, GR = 4000.0f, THRONE = 3000000.0f;

enum { U_LAUNCH, U_WINGS, U_ENGINE, U_FUEL, U_LIFE, U_WARP, U_ARMOR, U_COUNT };
struct UpDef { const char* cat; const char* what; int n; const char* names[6]; double cost[6]; float val[6]; };
static const UpDef UPS[U_COUNT] = {
    { "LAUNCHER", "launch speed", 6, { "Garage Ramp", "Zip2 Slingshot", "PayPal Catapult", "Ludicrous Mode Rail", "Mechazilla Chopsticks", "Hyperloop Mass Driver" }, { 0, 40, 160, 600, 2200, 8000 }, { 24, 36, 52, 72, 100, 140 } },
    { "WINGS", "lift: hold UP to pull up, DOWN to dive", 5, { "Bare Suit", "Cardboard Wings", "Roadster Spoiler", "Cybertruck Glider", "Starship Flaps" }, { 0, 60, 260, 1000, 3600 }, { 0, .006f, .011f, .016f, .022f } },
    { "ENGINE", "rocket thrust: hold SPACE in flight", 6, { "No Engine", "Hobby Rocket", "Merlin Engine", "Raptor Engine", "Raptor Cluster", "Super Heavy Booster" }, { 0, 90, 350, 1400, 5000, 16000 }, { 0, 22, 34, 52, 80, 130 } },
    { "FUEL", "seconds of rocket burn", 6, { "Soda Bottle", "Propane Tank", "Falcon Tank", "Methalox Tank", "Starship Tank", "Orbital Refilling" }, { 0, 50, 220, 900, 3200, 11000 }, { 1.5f, 3, 5, 8, 12, 18 } },
    { "LIFESPAN", "seconds you survive above the sky", 6, { "Mortal Body", "Kale Smoothies", "Young Blood Transfusions", "Robot Organs", "Neuralink Backup", "MIND UPLOAD (IMMORTAL)" }, { 0, 500, 2500, 9000, 30000, 120000 }, { 10, 16, 22, 30, 40, -1 } },
    { "WARP", "space acceleration, no fuel needed", 5, { "Newtonian Physics", "Dogecoin Drive", "Ego Drive", "Hyperdrive", "Reality Distortion Field" }, { 0, 3000, 12000, 40000, 120000 }, { 0, .035f, .06f, .09f, .13f } },
    { "ARMOR", "speed you keep when you hit things", 4, { "Soft Flesh", "Cybertruck Steel", "Stainless Exoskeleton", "Unbreakable Ego" }, { 0, 120, 900, 7000 }, { .45f, .62f, .78f, .92f } },
};

struct Mile { int kind; float need; const char* year; const char* title; const char* line; double bonus; const char* tag; };   // kind 0 distance, 1 altitude
static const Mile MILES[] = {
    { 0, 40, "1989", "NEW WORLD", "Moved to Canada with a backpack and a dream", 10, "" },
    { 0, 120, "1999", "ZIP2", "Sold his first company. Bought a McLaren. Crashed the McLaren.", 30, "" },
    { 0, 320, "2000", "PAYPAL", "Ousted as CEO while on honeymoon. Still got rich.", 80, "" },
    { 1, 40, "2002", "SPACEX", "Founded a rocket company to grow plants on Mars", 120, "SPACEX" },
    { 0, 800, "2004", "TESLA", "Joined a car company. Later legally became its founder.", 250, "" },
    { 1, 250, "2008", "FALCON 1", "Three rockets exploded. The fourth one didn't.", 500, "FALCON 1" },
    { 0, 2500, "2018", "BORING CO.", "Sold 20,000 flamethrowers. Totally normal.", 900, "" },
    { 1, 1000, "2019", "CYBERTRUCK", "Threw a steel ball at the bulletproof window. It broke.", 1500, "CYBERTRUCK" },
    { 1, 3000, "2022", "THE BIRD APP", "Bought it for $44B. Renamed it a letter.", 3000, "SPACE" },
    { 1, 10000, "2025", "STARLINK", "Owns the wifi of the entire sky", 6000, "STARLINK" },
    { 1, 40000, "2031", "THE MOON", "Annexed. Renamed Moon X. Moon stock up 400%.", 15000, "MOON" },
    { 1, 150000, "2040", "MARS", "Emperor of the Martian colony, as promised", 40000, "MARS" },
    { 1, 450000, "2077", "JUPITER", "Rebranded the gas giant as Xupiter", 100000, "JUPITER" },
    { 1, 1200000, "2500", "THE GALAXY", "Neuralink hivemind online. Everyone agrees with him.", 250000, "GALAXY" },
    { 1, 3000000, "FOREVER", "THE THRONE", "Immortal leader of the universe", 0, "THRONE" },
};
static const int NMILE = 15;

static std::string commas(double v) {
    char b[64]; snprintf(b, sizeof b, "%.0f", floor(v)); std::string s = b, o; int n = (int)s.size(); bool neg = s[0] == '-';
    for (int i = 0; i < n; i++) { o += s[i]; int r = n - 1 - i; if (r > 0 && r % 3 == 0 && !(neg && i == 0)) o += ','; }
    return o;
}
static std::string fmtDist(float m) { return m < 100000 ? commas(m) + " m" : commas(m / 1000) + " km"; }
static std::string fmtMoney(double M) {   // M is millions of dollars
    if (M < 0) return "-" + fmtMoney(-M);
    if (M < 1000) return "$" + commas(M) + "M";
    if (M < 1e6) return fmt("$%.2fB", M / 1e3);
    if (M < 1e9) return fmt("$%.2fT", M / 1e6);
    return fmt("$%.2fQ", M / 1e9);
}

enum { OB_COIN, OB_FUEL, OB_RING, OB_SHORT, OB_INVEST, OB_BIRD, OB_SAT, OB_ROCK, OB_HOLE, OB_UFO, OB_VAULT, OB_CLOUD };
struct Obj { int type, layer; v2 p; float r, minpx, val; u64 id; u32 h; };
struct Layer { float cell, y0, y1, p; };
static const Layer LAY[5] = { { 16, 2, 40, .36f }, { 45, 40, ATM, .2f }, { 380, ATM, 60000, .22f }, { 6500, 60000, 3.3e6f, .3f }, { 260, 150, 2900, .4f } };   // last one is clouds

static bool makeObj(int L, int cx, int cy, u32 seed, Obj& o) {
    const Layer& ly = LAY[L]; u32 h = hash3(seed + L * 7919u, (u32)cx, (u32)cy);
    if (h01(h) > ly.p) return false;
    float fx = h01(hash32(h + 1)), fy = h01(hash32(h + 2)), t = h01(hash32(h + 3));
    o.p = V2((cx + .1f + .8f * fx) * ly.cell, ly.y0 + (cy + .1f + .8f * fy) * ly.cell); o.h = h; o.layer = L;
    o.id = ((u64)L << 60) | ((u64)(u32)cx << 24) | (u64)(cy & 0xFFFFFF);
    float y = o.p.y; int ty;
    if (L == 0) { if (o.p.x < 25) return false; ty = t < .72f ? OB_COIN : t < .84f ? OB_FUEL : OB_RING; }
    else if (L == 1) { if (o.p.x < 40) return false; ty = t < .42f ? OB_COIN : t < .5f ? OB_FUEL : t < .6f ? OB_RING : t < .72f ? OB_SHORT : t < .82f ? OB_INVEST : (y > 90 ? OB_BIRD : OB_COIN); }
    else if (L == 2) { ty = t < .4f ? OB_SAT : t < .5f ? OB_FUEL : t < .62f ? OB_HOLE : t < .86f ? (y > 6000 ? OB_ROCK : OB_SAT) : (y > 15000 ? OB_UFO : OB_ROCK); }
    else if (L == 3) { ty = t < .38f ? OB_VAULT : t < .6f ? OB_HOLE : t < .85f ? OB_ROCK : OB_UFO; }
    else ty = OB_CLOUD;
    if (o.p.y > ly.y1) return false;
    static const float R[] = { 1.4f, 1.5f, 4.5f, 6.5f, 3.0f, 1.1f, 7, 40, 70, 50, 150, 50 };
    static const float MP[] = { 9, 10, 18, 18, 13, 9, 11, 15, 26, 15, 12, 0 };
    o.type = ty; o.r = R[ty]; o.minpx = MP[ty];
    if (L == 3) { if (ty == OB_ROCK) o.r = 260; if (ty == OB_UFO) o.r = 320; if (ty == OB_HOLE) o.r = 900; }
    if (ty == OB_CLOUD) o.r = 30 + 50 * t;
    if (ty == OB_ROCK) o.r *= .6f + .8f * h01(hash32(h + 9));
    o.val = ty == OB_COIN ? 2 + y * .02f : ty == OB_SAT ? 25 + y * .01f : ty == OB_VAULT ? 300 + y * .003f : ty == OB_INVEST ? 15 + y * .03f : 0;
    return true;
}

struct Particle { v2 p, v; float life, max, size, grow; Col c0, c1; };
struct Popup { v2 s; std::string txt; float t, size; Col c; };
enum State { ST_TITLE, ST_SHOP, ST_AIM, ST_FLY, ST_RESULT, ST_WIN };
struct SaveData { u32 magic, ver; double money, earned; int lvl[U_COUNT]; int mile[NMILE]; int runs, won; float bestDist, bestAlt; };
static const u32 SAVE_MAGIC = 0x4B53554D;

static const Col GOLD = { 1.0f, .8f, .2f, 1 }, GREEN = { .35f, .95f, .45f, 1 }, RED = { 1.0f, .33f, .3f, 1 }, GREY = { .62f, .66f, .72f, 1 }, CYAN = { .4f, .9f, 1.0f, 1 };

struct Game {
    SaveData sv; Audio* au = 0; State st = ST_TITLE; float time = 0, stT = 0, VW = 1280, VH = 720; char savePath[MAX_PATH] = {}; bool quit = false, hasSave = false;
    v2 cam = { 0, 10 }, lead = { 0, 0 }, shakeOff = { 0, 0 }; float scale = 18, shake = 0, acc = 0;
    v2 pos = { 0, 0 }, vel = { 0, 0 }; float ang = 0, fuel = 0, fuelMax = 0, lifeUsed = 0, lifeMax = 0;
    bool thrusting = false, warping = false, onGround = false; float maxAlt = 0, maxDist = 0, groundT = 0, flyT = 0, thudT = 0, rejectT = 0;
    double runCoins = 0, runFines = 0, runBonus = 0; std::vector<int> newMiles, toastQ; float toastT = 0; std::string endReason; u32 seed = 1;
    std::unordered_set<u64> taken; std::vector<Particle> parts; std::vector<Popup> pops;
    float aimAng = .6f, power = 0; bool perfect = false;
    int sel = 7; bool paused = false; float wipeT = 0;
    double res[5] = {}, resTotal = 0;
    Rng rng = { 777 };

    // ---------------------------------------------------------------- save
    void resetSave() { memset(&sv, 0, sizeof sv); sv.magic = SAVE_MAGIC; sv.ver = 1; }
    bool load() {
        FILE* f = fopen(savePath, "rb"); if (!f) return false; SaveData d; size_t n = fread(&d, 1, sizeof d, f); fclose(f);
        if (n != sizeof d || d.magic != SAVE_MAGIC || d.ver != 1) return false;
        for (int i = 0; i < U_COUNT; i++) if (d.lvl[i] < 0 || d.lvl[i] >= UPS[i].n) return false;
        sv = d; return true;
    }
    void save() { FILE* f = fopen(savePath, "wb"); if (f) { fwrite(&sv, sizeof sv, 1, f); fclose(f); } }
    void init(Audio* a, const char* path) { au = a; strncpy(savePath, path, MAX_PATH - 1); resetSave(); hasSave = load(); if (!hasSave) resetSave(); setState(ST_TITLE); }

    float val(int u) const { return UPS[u].val[sv.lvl[u]]; }
    int lvl(int u) const { return sv.lvl[u]; }
    void setState(State s) { st = s; stT = 0; paused = false; }
    void sfx(int id, float g = 1, float r = 1) { if (au) au->play(id, g, r); }

    // ---------------------------------------------------------------- camera
    v2 toS(v2 w) const { return V2(VW * .5f + (w.x - cam.x) * scale + shakeOff.x, VH * .5f - (w.y - cam.y) * scale + shakeOff.y); }
    void siteCam(float viewH, v2 c) { scale = VH / viewH; cam = c; }

    // ---------------------------------------------------------------- launcher
    v2 pivot() const { return V2(0, 1.2f + lvl(U_LAUNCH) * 1.0f); }
    float railLen() const { return 5 + lvl(U_LAUNCH) * 1.3f; }
    v2 launchTip() const { return pivot() + dir(aimAng) * railLen() + perp(dir(aimAng)) * .45f; }
    static float truckX(int k) { return 150.0f + k * 260.0f + h01(hash32(k * 31 + 7)) * 90.0f; }

    // ---------------------------------------------------------------- objects
    template<class F> void eachObj(float x0, float y0, float x1, float y1, int Lmin, int Lmax, float minCellPx, F f) {
        for (int L = Lmin; L <= Lmax; L++) {
            const Layer& ly = LAY[L]; if (ly.cell * scale < minCellPx) continue;
            float m = ly.cell + 40 / scale, a0 = tmax(y0 - m, ly.y0), a1 = tmin(y1 + m, ly.y1); if (a0 > a1) continue;
            int cx0 = (int)floorf((x0 - m) / ly.cell), cx1 = (int)floorf((x1 + m) / ly.cell), cy0 = (int)floorf((a0 - ly.y0) / ly.cell), cy1 = (int)floorf((a1 - ly.y0) / ly.cell);
            if ((double)(cx1 - cx0 + 1) * (double)(cy1 - cy0 + 1) > 60000) continue;
            for (int cy = tmax(cy0, 0); cy <= cy1; cy++) for (int cx = cx0; cx <= cx1; cx++) { Obj o; if (makeObj(L, cx, cy, seed, o) && !taken.count(o.id)) f(o); }
        }
    }
    float effR(const Obj& o) const { return tmax(o.r, o.minpx / scale); }
    float playerK() const { return tmax(scale, 15.0f); }

    void burst(v2 p, int n, float speedPx, Col a, Col b, float size, float life) {
        for (int i = 0; i < n; i++) { Particle q; q.p = p; q.v = dir(rng.r(0, 2 * PI)) * (rng.r(.3f, 1.0f) * speedPx / scale); q.life = q.max = life * rng.r(.6f, 1.0f); q.size = size * rng.r(.6f, 1.2f); q.grow = 0; q.c0 = a; q.c1 = b; parts.push_back(q); }
    }
    void popup(const std::string& s, Col c, float size = 22) { Popup p; p.s = toS(pos) + V2(rng.r(-20, 20), -50); p.txt = s; p.t = 0; p.size = size; p.c = c; pops.push_back(p); }

    void hitObj(const Obj& o) {
        taken.insert(o.id); float arm = val(U_ARMOR);
        switch (o.type) {
        case OB_COIN: case OB_SAT: case OB_VAULT:
            runCoins += o.val; popup("+" + fmtMoney(o.val), GOLD, o.type == OB_VAULT ? 30.0f : 22.0f); sfx(S_COIN, .8f, o.type == OB_COIN ? 1.0f : o.type == OB_SAT ? .85f : .7f);
            burst(o.p, 10, 160, GOLD, fade(GOLD, 0), 5, .6f); break;
        case OB_FUEL:
            if (fuelMax > 0) { fuel = tmin(fuelMax, fuel + fuelMax * .4f); popup("+FUEL", RED); } else { runCoins += 5; popup("+$5M (sold it)", GOLD); }
            sfx(S_FUEL); break;
        case OB_RING: vel *= 1.3f; popup("HYPERLOOP!", CYAN, 26); sfx(S_RING); burst(o.p, 14, 220, CYAN, fade(WHITE, 0), 6, .5f); break;
        case OB_HOLE: vel *= (o.layer == 3 ? 1.6f : 1.4f); popup("WORMHOLE!", hexc(0xd58cff), 30); sfx(S_RING, 1, .7f); shake = tmax(shake, .5f); burst(o.p, 20, 300, hexc(0xc070ff), fade(BLACK, 0), 8, .7f); break;
        case OB_SHORT: vel *= arm; vel.y -= 12; popup("SHORTED!", RED, 28); sfx(S_HIT); shake = tmax(shake, .6f); burst(o.p, 14, 200, hexc(0xb3202a), fade(GREY, 0), 6, .7f); break;
        case OB_INVEST: vel.y = tmax(vel.y, 0.0f) + 30; runCoins += o.val; popup("FUNDED! +" + fmtMoney(o.val), GREEN, 24); sfx(S_BOING); burst(o.p, 12, 160, GREEN, fade(WHITE, 0), 5, .6f); break;
        case OB_BIRD: vel *= (1 + arm) * .5f; popup("RATIO'D", hexc(0x1d9bf0), 24); sfx(S_HIT, .6f, 1.4f); burst(o.p, 10, 140, hexc(0x1d9bf0), fade(WHITE, 0), 4, .8f); break;
        case OB_ROCK: vel *= arm; popup("ASTEROID!", RED, 28); sfx(S_HIT, 1, .7f); shake = tmax(shake, .8f); burst(o.p, 18, 260, GREY, fade(hexc(0x404040), 0), 7, .9f); break;
        case OB_UFO: { vel *= arm; double fine = runCoins * .1 + 20; runFines += fine; popup("SEC FINE -" + fmtMoney(fine), RED, 26); sfx(S_FINE); shake = tmax(shake, .5f); burst(o.p, 12, 200, hexc(0x9fe8ff), fade(WHITE, 0), 5, .6f); } break;
        }
    }
    void collide(v2 a, v2 b) {
        float pr = tmax(1.0f, 15.0f / scale);
        eachObj(tmin(a.x, b.x) - pr, tmin(a.y, b.y) - pr, tmax(a.x, b.x) + pr, tmax(a.y, b.y) + pr, 0, 3, 0, [&](const Obj& o) { if (segDist(o.p, a, b) < effR(o) + pr) hitObj(o); });
    }

    // ---------------------------------------------------------------- run flow
    void startRun() {
        setState(ST_AIM); fuelMax = lvl(U_ENGINE) > 0 ? val(U_FUEL) : 0; fuel = fuelMax; lifeMax = val(U_LIFE); lifeUsed = 0;
        maxAlt = maxDist = 0; runCoins = runFines = runBonus = 0; newMiles.clear(); taken.clear(); parts.clear(); pops.clear(); toastQ.clear(); toastT = 0;
        seed = hash32(sv.runs * 7919u + 12345u); groundT = flyT = 0; onGround = false; thrusting = warping = false; vel = V2(0, 0); lead = V2(0, 0); rejectT = 0; acc = 0;
        sfx(S_UI);
    }
    void launch() {
        perfect = power > .965f; float v = val(U_LAUNCH) * power * (perfect ? 1.12f : 1.0f);
        pos = launchTip(); vel = dir(aimAng) * v; ang = aimAng; setState(ST_FLY); sfx(S_LAUNCH); shake = .7f;
        burst(pos, 26, 260, hexc(0xfff0c0), fade(GREY, 0), 9, .9f);
        if (perfect) popup("PERFECT LAUNCH!", GOLD, 30);
    }
    void endRun(const std::string& why) {
        endReason = why;
        res[0] = maxDist * .5; res[1] = maxAlt * 1.0; res[2] = runCoins; res[3] = runBonus; res[4] = -runFines;
        resTotal = tmax(1.0, res[0] + res[1] + res[2] + res[3] + res[4]);
        sv.money += resTotal; sv.earned += resTotal; sv.runs++; sv.bestDist = tmax(sv.bestDist, maxDist); sv.bestAlt = tmax(sv.bestAlt, maxAlt); save(); hasSave = true;
        thrusting = warping = false; setState(ST_RESULT);
    }
    void win() { endRun("ASCENDED"); sv.won = 1; save(); setState(ST_WIN); sfx(S_WIN); }
    void buy(int u) {
        const UpDef& d = UPS[u]; int l = sv.lvl[u];
        if (l + 1 >= d.n) { sfx(S_NO); return; }
        if (sv.money < d.cost[l + 1]) { sfx(S_NO); return; }
        sv.money -= d.cost[l + 1]; sv.lvl[u]++; save(); sfx(S_BUY);
    }

    // ---------------------------------------------------------------- physics
    void step(float h, const Input& in) {
        v2 prev = pos; float alt = tmax(pos.y, 0.0f), rho = alt < ATM ? sq(1 - alt / ATM) : 0.0f, g = G0 * sq(GR / (GR + alt));
        int rot = (kUp(in) ? 1 : 0) - (kDn(in) ? 1 : 0); float sp = len(vel), wingK = val(U_WINGS); bool th = kThrust(in);
        ang += rot * 2.6f * h;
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
        if (pos.y <= 0) {
            pos.y = 0;
            if (vel.y < -6) { float imp = -vel.y; vel.y = imp * .38f; vel.x *= .8f; if (thudT <= 0) { sfx(S_THUD, clampf(imp / 30, .3f, 1)); thudT = .15f; } shake = tmax(shake, clampf(imp / 60, 0, .6f)); burst(pos, 12, 120, hexc(0x9a7a50), fade(hexc(0x9a7a50), 0), 7, .7f); }
            else { vel.y = tmax(vel.y, 0.0f); onGround = true; vel.x *= expf(-1.8f * h); }
        }
        if (pos.y < 2.4f && vel.y < 0 && pos.x > 120) {
            int k = (int)floorf((pos.x - 150) / 260);
            for (int j = k - 1; j <= k; j++) if (j >= 0 && fabsf(pos.x - truckX(j)) < 3.6f) { pos.y = 2.4f; vel.y = tmax(-vel.y * 1.05f, 20.0f); vel.x = vel.x * 1.1f + 4; popup("CYBERBOUNCE!", GREY, 26); sfx(S_BOING); break; }
        }
        maxDist = tmax(maxDist, pos.x); maxAlt = tmax(maxAlt, pos.y);
        if (pos.y > ATM) lifeUsed += h;
        collide(prev, pos);
    }

    // ---------------------------------------------------------------- per-state updates
    void updTitle(const Input& in) {
        siteCam(40, V2(-4, 15));
        wipeT = tmax(0.0f, wipeT - .016f);
        if (in.pressed[VK_ESCAPE]) quit = true;
        if (in.pressed[VK_DELETE]) { if (wipeT > 0) { resetSave(); save(); hasSave = false; wipeT = 0; sfx(S_DIE); } else wipeT = 3; }
        if (stT > .2f && kGo(in)) { sfx(S_UI); setState(ST_SHOP); }
    }
    void shopRow(int i, float& x, float& y, float& w, float& h) const { x = 30; w = VW * .56f - 30; h = 60; y = 128 + i * 68.0f; if (i == 7) { y += 6; h = 58; } }
    void updShop(const Input& in) {
        siteCam(40, V2(-4, 15));
        if (in.pressed[VK_ESCAPE]) { setState(ST_TITLE); return; }
        if (in.pressed[VK_UP] || in.pressed['W']) { sel = (sel + 7) % 8; sfx(S_UI, .5f); }
        if (in.pressed[VK_DOWN] || in.pressed['S']) { sel = (sel + 1) % 8; sfx(S_UI, .5f); }
        for (int i = 0; i < 7; i++) if (in.pressed['1' + i]) { sel = i; buy(i); }
        int hover = -1; for (int i = 0; i < 8; i++) { float x, y, w, h; shopRow(i, x, y, w, h); if (in.mx >= x && in.mx < x + w && in.my >= y && in.my < y + h) hover = i; }
        if (in.click && hover >= 0) { sel = hover; if (sel == 7) { startRun(); return; } buy(sel); }
        if (in.pressed[VK_RETURN]) { if (sel == 7) { startRun(); return; } buy(sel); }
        if (in.pressed[VK_SPACE] && stT > .2f) startRun();
    }
    void updAim(float dt, const Input& in) {
        int t = lvl(U_LAUNCH); siteCam(30 + t * 6.0f, V2(5 + t * .8f, 9 + t * 1.5f));
        if (kUp(in)) aimAng += .9f * dt; if (kDn(in)) aimAng -= .9f * dt; aimAng = clampf(aimAng, 5 * PI / 180, 80 * PI / 180);
        power = .5f + .5f * (.5f - .5f * cosf(stT * 3.3f));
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
        if (in.pressed[VK_ESCAPE] || in.pressed['P']) { paused = true; return; }
        if (in.pressed['B']) { endRun("BAILED OUT"); return; }
        flyT += dt; thudT -= dt; rejectT -= dt;
        acc += tmin(dt, .1f); const float H = 1.0f / 120; int n = 0;
        while (acc >= H && n < 16) { step(H, in); acc -= H; n++; }
        // camera
        float sp = len(vel), viewH = tmin(34 + sp * 1.25f, 400000.0f), ls = logf(scale);
        ls += (logf(VH / viewH) - ls) * damp(2.2f, dt); scale = expf(ls);
        v2 vd = sp > 1 ? vel * (1 / sp) : V2(0, 0);
        lead += (vd * (VH / scale * .2f) - lead) * damp(2.5f, dt);
        cam = pos + lead; cam.y = tmax(cam.y, VH / scale * .12f);
        // career
        for (int i = 0; i < NMILE - 1; i++) if (!sv.mile[i]) {
            bool ok = MILES[i].kind == 0 ? maxDist >= MILES[i].need : maxAlt >= MILES[i].need;
            if (ok) { sv.mile[i] = 1; runBonus += MILES[i].bonus; newMiles.push_back(i); toastQ.push_back(i); sfx(S_MILE); save(); }
        }
        if (pos.y >= THRONE) {
            if (lifeMax < 0) { sv.mile[NMILE - 1] = 1; win(); return; }
            pos.y = THRONE - 1; vel.y = -fabsf(vel.y) * .3f; if (rejectT <= 0) { toastQ.push_back(-2); sfx(S_FINE); rejectT = 5; } shake = 1;
        }
        // effects
        if (thrusting || warping) {
            v2 hd = dir(ang); float k = playerK() / scale;
            for (int i = 0; i < 3; i++) {
                Particle q; q.p = pos - hd * (1.5f * k) + perp(hd) * (.4f * k); q.v = -hd * (rng.r(120, 200) / scale) + perp(hd) * (rng.r(-30, 30) / scale);
                q.life = q.max = rng.r(.35f, .7f); q.size = rng.r(5, 10) * (warping && !thrusting ? .7f : 1.0f); q.grow = 22;
                q.c0 = warping && !thrusting ? hexc(0xffd860) : hexc(0xffc040); q.c1 = fade(hexc(0x808080), 0); parts.push_back(q);
            }
        }
        if (au) { float alt = tmax(pos.y, 0.0f), rho = alt < ATM ? sq(1 - alt / ATM) : 0.0f; au->wind = sat(rho * sp / 110); au->rocket = thrusting ? 1.0f : 0.0f; au->warp = warping ? 1.0f : 0.0f; }
        // run over?
        if (onGround && len(vel) < 1.5f && !thrusting) groundT += dt; else groundT = 0;
        if (groundT > .8f) { endRun(maxDist < 60 ? "FACEPLANTED" : "LANDED"); sfx(S_THUD); return; }
        if (lifeMax > 0 && lifeUsed >= lifeMax) { endRun("DIED OF OLD AGE IN SPACE"); sfx(S_DIE); return; }
        if (flyT > 900) { endRun("RAN OUT OF ATTENTION SPAN"); return; }
    }
    void updResult(const Input& in) { if (stT > .7f && (kGo(in) || in.pressed[VK_ESCAPE])) { sfx(S_UI); setState(ST_SHOP); } }
    void updWin(const Input& in) { if (stT > 3 && (kGo(in) || in.pressed[VK_ESCAPE])) { sfx(S_UI); setState(ST_SHOP); } }

    void updFx(float dt) {
        for (size_t i = 0; i < parts.size();) { Particle& q = parts[i]; q.life -= dt; if (q.life <= 0) { parts[i] = parts.back(); parts.pop_back(); continue; } q.p += q.v * dt; q.v *= expf(-1.5f * dt); q.size += q.grow * dt; i++; }
        if (parts.size() > 3000) parts.erase(parts.begin(), parts.begin() + (parts.size() - 3000));
        for (size_t i = 0; i < pops.size();) { Popup& p = pops[i]; p.t += dt; p.s.y -= 45 * dt; if (p.t > 1.4f) { pops.erase(pops.begin() + i); continue; } i++; }
        if (!toastQ.empty()) { toastT += dt; if (toastT > 3.6f) { toastQ.erase(toastQ.begin()); toastT = 0; } }
    }

    void frame(float dt, Input& in, Batch& b, SkyPC& pc) {
        VW = b.VW; VH = b.VH; time += dt; stT += dt;
        shake = tmax(0.0f, shake - dt * 2.0f); float sh = shake * shake * 12; shakeOff = V2(rng.r(-sh, sh), rng.r(-sh, sh));
        if (in.pressed['M'] && au) au->music = au->music > 0 ? 0.0f : 1.0f;
        if (au) { au->drums = st == ST_FLY && !paused ? 1.0f : 0.0f; if (st != ST_FLY || paused) { au->wind = 0; au->rocket = 0; au->warp = 0; } }
        switch (st) {
        case ST_TITLE: updTitle(in); break;
        case ST_SHOP: updShop(in); break;
        case ST_AIM: updAim(dt, in); break;
        case ST_FLY: updFly(dt, in); break;
        case ST_RESULT: updResult(in); break;
        case ST_WIN: updWin(in); break;
        }
        updFx(dt);
        pc.vw = VW; pc.vh = VH; pc.time = time; pc.alt = tmax(cam.y, 1.0f); pc.camx = cam.x; pc.camy = cam.y; pc.scale = scale; pc.warp = warping && st == ST_FLY ? 1.0f : 0.0f;
        draw(b, in);
    }

    // ================================================================ drawing
    void drawElon(Batch& b, v2 c, float a, float k, bool flame, bool crown = false) {
        float cs = cosf(a), sn = sinf(a); int wings = lvl(U_WINGS), engine = lvl(U_ENGINE), armor = lvl(U_ARMOR);
        auto P = [&](float lx, float ly) { return V2(c.x + (lx * cs - ly * sn) * k, c.y - (lx * sn + ly * cs) * k); };
        auto Q = [&](float x0, float y0, float x1, float y1, Col col) { b.quad(P(x0, y0), P(x1, y0), P(x1, y1), P(x0, y1), col); };
        auto Ci = [&](float lx, float ly, float r, Col col) { b.circle(P(lx, ly), r * k, col); };
        Col suit = armor == 0 ? hexc(0x1d1f26) : armor == 1 ? hexc(0x8a9099) : armor == 2 ? hexc(0xc9ced6) : hexc(0xe8c860);
        Col skin = hexc(0xf0c8a0);
        if (wings > 0) {
            Col wc = wings == 1 ? hexc(0xb08850) : wings == 2 ? hexc(0xd8262f) : wings == 3 ? hexc(0x9aa3ad) : hexc(0xdfe3ea); float s = .8f + wings * .35f;
            b.tri(P(.35f, .15f), P(-.7f, .15f), P(-1.0f - s * .3f, .25f + s), wc); b.tri(P(.35f, .15f), P(-.2f, .15f), P(-1.0f - s * .3f, .25f + s), shade(wc, .8f));
        }
        if (engine > 0) {
            Q(-.6f, .22f, .15f, .58f, hexc(0x5b6270)); Q(-.8f, .28f, -.6f, .52f, hexc(0x30343c));
            if (engine >= 4) Q(-.5f, .58f, .05f, .7f, hexc(0x8a92a0));
            if (flame) { float fl = .9f + .45f * sinf(time * 61) + engine * .3f; b.tri(P(-.8f, .28f), P(-.8f, .52f), P(-.8f - fl, .4f), hexc(0xff8a20)); b.tri(P(-.8f, .33f), P(-.8f, .47f), P(-.8f - fl * .55f, .4f), hexc(0xfff3a0)); }
        }
        Q(-1.55f, -.2f, -.85f, -.02f, hexc(0x15161b)); Q(-1.5f, .02f, -.85f, .2f, hexc(0x23252d));
        Q(-1.78f, -.24f, -1.5f, -.02f, hexc(0x3a2a1a)); Q(-1.72f, .0f, -1.48f, .2f, hexc(0x3a2a1a));
        Q(-.9f, -.26f, .48f, .26f, suit);
        Q(.1f, -.26f, .48f, -.1f, hexc(0xf2f2f2)); Q(.2f, -.2f, .4f, -.14f, hexc(0x2b2b80));
        b.line(P(.3f, .06f), P(1.22f, .1f), .2f * k, suit); Ci(1.3f, .1f, .13f, skin);
        Ci(.64f, .1f, .3f, hexc(0x4a3424));
        Ci(.76f, -.02f, .28f, skin);
        Ci(.74f, .16f, .15f, hexc(0x4a3424));
        Ci(.93f, .06f, .045f, hexc(0x111111));
        b.line(P(.84f, -.14f), P(.98f, -.1f), .04f * k, hexc(0x7a3020));
        if (crown) { b.tri(P(.55f, .25f), P(.95f, .25f), P(.75f, .75f), GOLD); b.tri(P(.5f, .25f), P(.7f, .25f), P(.52f, .62f), GOLD); b.tri(P(.8f, .25f), P(1.0f, .25f), P(.98f, .62f), GOLD); }
    }

    void drawThrone(Batch& b, v2 c, float s) {
        Col g = hexc(0xf2c240), gd = hexc(0xb8861b), red = hexc(0xa0142a);
        b.glow(c, s * 2.4f, hexc(0xffe9a0, .5f));
        for (int i = 0; i < 16; i++) { float a = time * .2f + i * PI / 8; b.tri(c, c + dir(a) * s * 3.2f, c + dir(a + .09f) * s * 3.2f, hexc(0xfff0b0, .14f)); }
        b.rect(c.x - s * .55f, c.y - s * 1.2f, s * 1.1f, s * 1.3f, gd); b.rect(c.x - s * .45f, c.y - s * 1.1f, s * .9f, s * 1.15f, red);
        b.tri(V2(c.x - s * .55f, c.y - s * 1.2f), V2(c.x + s * .55f, c.y - s * 1.2f), V2(c.x, c.y - s * 1.75f), g);
        b.circle(V2(c.x, c.y - s * 1.35f), s * .12f, hexc(0x40c0ff));
        b.rect(c.x - s * .75f, c.y + s * .05f, s * 1.5f, s * .3f, g); b.rect(c.x - s * .6f, c.y - s * .05f, s * 1.2f, s * .14f, red);
        b.rect(c.x - s * .85f, c.y - s * .4f, s * .25f, s * .55f, g); b.rect(c.x + s * .6f, c.y - s * .4f, s * .25f, s * .55f, g);
        b.rect(c.x - s * .7f, c.y + s * .35f, s * .18f, s * .6f, gd); b.rect(c.x + s * .52f, c.y + s * .35f, s * .18f, s * .6f, gd);
        b.text(c.x, c.y - s * 1.0f, s * .5f, "X", g, 1);
    }

    void drawBodies(Batch& b) {
        float ca = tmax(cam.y, 10.0f);
        for (int m = 10; m < NMILE; m++) {
            float H = MILES[m].need, d = logf(H) - logf(ca), y = VH * .5f - d * VH * 1.8f, R = VH * (m == 14 ? .22f : m == 13 ? .45f : m == 12 ? .38f : .3f);
            if (y - R * 2 > VH || y + R * 2 < 0) continue;
            float x = VW * (m == 10 ? .74f : m == 11 ? .26f : m == 12 ? .72f : m == 13 ? .35f : .5f); v2 c = V2(x, y);
            if (m == 10) { b.glow(c, R * 1.4f, hexc(0xc8d0e0, .25f)); b.circle(c, R, hexc(0xb8bcc4)); for (int i = 0; i < 9; i++) { u32 h = hash32(i * 17 + 3); v2 o = V2(h01(h) * 2 - 1, h01(hash32(h)) * 2 - 1) * (R * .6f); b.circle(c + o, R * (.06f + .1f * h01(hash32(h + 5))), hexc(0x969aa3)); } }
            if (m == 11) { b.glow(c, R * 1.4f, hexc(0xff7040, .25f)); b.circle(c, R, hexc(0xc1502a)); b.ellipse(c + V2(-R * .2f, R * .1f), R * .5f, R * .2f, hexc(0x9a3a1c), .4f); b.ellipse(c + V2(R * .3f, -R * .35f), R * .3f, R * .12f, hexc(0x9a3a1c), -.3f); b.ellipse(c + V2(0, -R * .88f), R * .35f, R * .1f, hexc(0xf0e8e0)); }
            if (m == 12) {
                b.glow(c, R * 1.4f, hexc(0xffb060, .22f)); b.circle(c, R, hexc(0xd9a066));
                for (int i = -4; i <= 4; i++) { float yy = i * R * .2f, hw = sqrtf(tmax(0.0f, R * R - yy * yy)) * .98f; if (i % 2) b.rect(c.x - hw, c.y + yy - R * .06f, hw * 2, R * .1f, hexc(0xb07040)); }
                b.ellipse(c + V2(R * .3f, R * .3f), R * .16f, R * .09f, hexc(0xb03020));
                b.text(c.x, c.y - R * .2f, R * .5f, "X", hexc(0xffffff, .35f), 1);
            }
            if (m == 13) {
                b.glow(c, R * 1.2f, hexc(0xc080ff, .3f)); b.glow(c, R * .3f, hexc(0xfff0ff, .9f));
                for (int i = 0; i < 360; i++) { float t = i / 360.0f, arm = (i % 2) * PI, a = t * 9 + arm + time * .05f, rr = R * t; u32 h = hash32(i); v2 o = dir(a) * rr + V2(h01(h) - .5f, h01(hash32(h)) - .5f) * (R * .12f); b.circle(c + V2(o.x, o.y * .55f), 1.5f + 2.5f * (1 - t), mixc(hexc(0xffffff), hexc(0xb060ff), t)); }
            }
            if (m == 14) { drawThrone(b, c, R); if (lvl(U_LIFE) < UPS[U_LIFE].n - 1) b.textO(c.x, c.y + R * 1.1f, 20, "MORTALS NOT ADMITTED", RED, 1); }
        }
    }

    void hills(Batch& b, float baseY, float off, float amp, Col col, float freq, float sd) {
        for (float x = 0; x < VW; x += 8) {
            float u0 = x + off, u1 = x + 8 + off;
            float h0 = amp * (.55f + .25f * sinf(u0 * freq + sd) + .15f * sinf(u0 * freq * 2.7f + sd * 2) + .05f * sinf(u0 * freq * 7.1f));
            float h1 = amp * (.55f + .25f * sinf(u1 * freq + sd) + .15f * sinf(u1 * freq * 2.7f + sd * 2) + .05f * sinf(u1 * freq * 7.1f));
            b.quad(V2(x, baseY - h0), V2(x + 8, baseY - h1), V2(x + 8, baseY + 2), V2(x, baseY + 2), col);
        }
    }

    void drawLauncher(Batch& b) {
        int t = lvl(U_LAUNCH); v2 pv = pivot(), d = dir(aimAng); float L = railLen(), w = tmax(3.0f, .35f * scale);
        static const u32 cols[6] = { 0x8b5a2b, 0x6b4a2b, 0x1f5fbf, 0xcc2222, 0x9aa0a8, 0xe0e4ea };
        Col c = hexc(cols[t]), dk = shade(c, .6f);
        if (t == 4) { // the tower with chopsticks
            for (int i = 0; i < 8; i++) { float y0 = i * 4.0f; b.line(toS(V2(-7, y0)), toS(V2(-3, y0 + 4)), w * .5f, dk); b.line(toS(V2(-3, y0)), toS(V2(-7, y0 + 4)), w * .5f, dk); }
            b.line(toS(V2(-7, 0)), toS(V2(-7, 32)), w, c); b.line(toS(V2(-3, 0)), toS(V2(-3, 32)), w, c);
            b.line(toS(V2(-3, pv.y + 2)), toS(pv + d * L * .6f + V2(0, 2)), w * 1.2f, c);
        }
        b.line(toS(V2(pv.x - 1.6f, 0)), toS(pv), w * 1.2f, dk); b.line(toS(V2(pv.x + 1.4f, 0)), toS(pv), w * 1.2f, dk);
        if (t == 1) { v2 tip = pv + d * L; b.line(toS(tip), toS(tip + perp(d) * 1.6f + d * .3f), w, dk); b.line(toS(tip), toS(tip - perp(d) * .4f + d * .3f), w, dk); }
        if (t == 5) { b.line(toS(pv - d * 2), toS(pv + d * L), w * 3.4f, hexc(0xc0c6d0)); b.line(toS(pv - d * 2), toS(pv + d * L), w * 2.2f, hexc(0x404858)); }
        else b.line(toS(pv - d * 1), toS(pv + d * L), w * 1.4f, c);
        if (t == 3) for (int i = 0; i < 5; i++) b.circle(toS(pv + d * (L * i / 4.0f)), w * .5f, hexc(0xffdd40));
        b.circle(toS(pv), w * 1.2f, dk);
    }

    void drawScenery(Batch& b, bool site) {
        float gy = toS(V2(0, 0)).y;
        if (gy < VH + 400) {
            float z = clampf(scale / 10, .25f, 1.2f);
            hills(b, gy, cam.x * scale * .08f, VH * .3f * z, hexc(0x9ab8dc), .0021f, 11);
            hills(b, gy, cam.x * scale * .25f, VH * .15f * z, hexc(0x6aa865), .0055f, 23);
        }
        // clouds
        float x0 = cam.x - VW * .5f / scale, x1 = cam.x + VW * .5f / scale, y0 = cam.y - VH * .5f / scale, y1 = cam.y + VH * .5f / scale;
        eachObj(x0, y0, x1, y1, 4, 4, 3, [&](const Obj& o) {
            v2 s = toS(o.p); float R = o.r * scale; if (b.off(s, R * 2.5f)) return; float a = 1 - smooth01((o.p.y - 2200) / 700);
            for (int i = 0; i < 5; i++) { u32 h = hash32(o.h + i); v2 off = V2((h01(h) - .5f) * 2.4f, (h01(hash32(h)) - .5f) * .6f) * R; b.circle(s + off + V2(0, R * .12f), R * (.45f + .3f * h01(hash32(h + 1))), hexc(0xc8d8ec, .9f * a)); }
            for (int i = 0; i < 5; i++) { u32 h = hash32(o.h + i); v2 off = V2((h01(h) - .5f) * 2.4f, (h01(hash32(h)) - .5f) * .6f) * R; b.circle(s + off, R * (.42f + .3f * h01(hash32(h + 1))), hexc(0xffffff, .95f * a)); }
        });
        // altitude milestone lines
        for (int i = 0; i < NMILE; i++) if (MILES[i].kind == 1 && MILES[i].need < 30000) {
            float y = toS(V2(0, MILES[i].need)).y; if (y < -20 || y > VH + 20) continue; bool got = sv.mile[i] != 0;
            for (float x = 0; x < VW; x += 40) b.rect(x, y - 1, 22, 2, got ? hexc(0xffffff, .25f) : hexc(0xffd040, .6f));
            b.textO(16, y - 22, 14, fmt("%s  %s  %s", MILES[i].year, MILES[i].title, fmtDist(MILES[i].need).c_str()), got ? hexc(0xffffff, .5f) : GOLD);
        }
        if (gy > VH + 5) return;
        // ground
        float gs = tmax(4.0f, .5f * scale);
        b.rect(0, gy, VW, gs, hexc(0x4f9a3a)); b.rectV(0, gy + gs, VW, tmax(VH - gy - gs, 0.0f) + 4, hexc(0x8a6a44), hexc(0x4a3622));
        if (scale > 3) for (float wx = floorf(x0 / 3) * 3; wx < x1; wx += 3) { v2 s = toS(V2(wx, 0)); float hh = (1 + h01(hash32((u32)(int)wx + 99))) * .25f * scale; b.tri(V2(s.x - 2, s.y + 1), V2(s.x + 2, s.y + 1), V2(s.x + 1, s.y - hh), hexc(0x3f8a2e)); }
        // distance markers
        static const float steps[] = { 10, 25, 50, 100, 250, 500, 1000, 2500, 5000, 10000, 25000, 50000, 100000, 250000, 500000, 1e6f, 2.5e6f, 5e6f };
        float stp = 1e7f; for (float s : steps) if (s * scale >= 150) { stp = s; break; }
        for (float mx = floorf(tmax(x0, 0.0f) / stp) * stp; mx < x1 + stp; mx += stp) {
            if (mx <= 0) continue; v2 s = toS(V2(mx, 0)); float ph = tmax(28.0f, 3 * scale);
            b.rect(s.x - 2, s.y - ph, 4, ph, hexc(0x5a4630)); b.panel(s.x - 42, s.y - ph - 26, 84, 26, hexc(0xf4efe2), hexc(0x5a4630));
            b.text(s.x, s.y - ph - 19, 12, fmtDist(mx), hexc(0x302418), 1);
        }
        // career signs on the road
        for (int i = 0; i < NMILE; i++) if (MILES[i].kind == 0) {
            v2 s = toS(V2(MILES[i].need, 0)); if (s.x < -200 || s.x > VW + 200) continue; bool got = sv.mile[i] != 0; float ph = tmax(60.0f, 7 * scale);
            b.rect(s.x - 3, s.y - ph, 6, ph, hexc(0x333333)); b.panel(s.x - 80, s.y - ph - 50, 160, 50, got ? hexc(0x2a2f3a) : hexc(0x1c3d7a), got ? GREY : GOLD, 3);
            b.text(s.x, s.y - ph - 42, 12, MILES[i].year, got ? GREY : GOLD, 1); b.text(s.x, s.y - ph - 24, 15, MILES[i].title, WHITE, 1);
        }
        // best distance flag
        if (sv.bestDist > 20) { v2 s = toS(V2(sv.bestDist, 0)); if (s.x > -50 && s.x < VW + 50) { float ph = tmax(40.0f, 5 * scale); b.rect(s.x - 2, s.y - ph, 4, ph, hexc(0x222222)); b.tri(V2(s.x + 2, s.y - ph), V2(s.x + 40, s.y - ph + 10), V2(s.x + 2, s.y - ph + 20), RED); b.textO(s.x + 6, s.y - ph - 18, 12, "BEST", WHITE); } }
        // cybertrucks
        if (scale > 1.2f) {
            int k0 = tmax(0, (int)floorf((x0 - 150) / 260) - 1), k1 = (int)floorf((x1 - 150) / 260) + 1;
            for (int k = k0; k <= k1; k++) {
                float tx = truckX(k); v2 a = toS(V2(tx - 3.2f, .5f)), bb = toS(V2(tx + 3.2f, .5f)), top = toS(V2(tx - .3f, 2.3f)), fr = toS(V2(tx + 3.2f, 1.3f)), rr = toS(V2(tx - 3.2f, 1.5f));
                b.quad(a, bb, fr, top, hexc(0xaab2bc)); b.tri(a, top, rr, hexc(0x9aa2ac)); b.line(top, fr, tmax(2.0f, .15f * scale), hexc(0x30343a));
                b.circle(toS(V2(tx - 2, .45f)), .45f * scale, hexc(0x1a1a1a)); b.circle(toS(V2(tx + 2, .45f)), .45f * scale, hexc(0x1a1a1a));
            }
        }
        if (site) {
            // the gigafactory
            v2 a = toS(V2(-75, 0)), c = toS(V2(-18, 16)); b.rect(a.x, c.y, c.x - a.x, a.y - c.y, hexc(0xe8eaee)); b.rect(a.x, c.y + (a.y - c.y) * .3f, c.x - a.x, (a.y - c.y) * .18f, hexc(0x2a3040));
            b.rect(a.x, c.y, c.x - a.x, (a.y - c.y) * .06f, hexc(0xcc2222));
            if (scale > 4) b.text((a.x + c.x) * .5f, c.y + (a.y - c.y) * .55f, 2.2f * scale, "GIGAFACTORY", hexc(0x2a3040), 1);
            drawLauncher(b);
        }
    }

    void drawObj(Batch& b, const Obj& o) {
        v2 s = toS(o.p); float R = tmax(o.r * scale, o.minpx); if (b.off(s, R * 2.5f)) return; float ph = h01(o.h) * 6.28f;
        switch (o.type) {
        case OB_COIN: { float sx = fabsf(cosf(time * 3 + ph)); b.ellipse(s, R * tmax(sx, .12f), R, hexc(0xb8860b)); b.ellipse(s, R * .78f * tmax(sx, .1f), R * .78f, hexc(0xf5c542)); if (R > 7 && sx > .5f) b.text(s.x, s.y - R * .45f, R * 1.25f, "D", hexc(0xb8860b), 1); } break;
        case OB_FUEL: b.rect(s.x - R * .6f, s.y - R * .8f, R * 1.2f, R * 1.6f, hexc(0xd42a2a)); b.rect(s.x - R * .25f, s.y - R * 1.1f, R * .5f, R * .32f, hexc(0x333333)); if (R > 8) b.text(s.x, s.y - R * .35f, R * .9f, "F", WHITE, 1); break;
        case OB_RING: { float pu = 1 + .08f * sinf(time * 6 + ph); b.glow(s, R * 1.5f, hexc(0x40e0ff, .25f)); b.ringE(s, R * .5f * pu, R * pu, R * .2f, hexc(0x20b0e0)); b.ringE(s, R * .47f * pu, R * .97f * pu, R * .08f, hexc(0xe0ffff)); } break;
        case OB_SHORT:
            b.ellipse(s, R * 1.5f, R * .7f, hexc(0xb3202a)); b.ellipse(V2(s.x - R * .2f, s.y - R * .28f), R * 1.0f, R * .22f, hexc(0xe0454f));
            b.tri(V2(s.x + R * 1.2f, s.y), V2(s.x + R * 1.9f, s.y - R * .75f), V2(s.x + R * 1.75f, s.y), hexc(0x7a121a)); b.tri(V2(s.x + R * 1.2f, s.y), V2(s.x + R * 1.9f, s.y + R * .75f), V2(s.x + R * 1.75f, s.y), hexc(0x7a121a));
            b.rect(s.x - R * .4f, s.y + R * .62f, R * .8f, R * .25f, hexc(0x3a3a3a)); if (R > 9) b.text(s.x - R * .1f, s.y - R * .2f, R * .5f, "SHORT", WHITE, 1); break;
        case OB_INVEST: b.line(s, V2(s.x + R * .2f, s.y + R * 2.4f), 1.5f, hexc(0x555555)); b.ellipse(s, R * .9f, R, hexc(0x2fae4f)); b.ellipse(V2(s.x - R * .3f, s.y - R * .35f), R * .2f, R * .3f, hexc(0x9cf0b0)); if (R > 7) b.text(s.x, s.y - R * .45f, R * 1.2f, "$", WHITE, 1); break;
        case OB_BIRD: { float fl = sinf(time * 14 + ph); Col bc = hexc(0x1d9bf0);
            b.ellipse(s, R * 1.1f, R * .75f, bc); b.circle(V2(s.x - R * .9f, s.y - R * .45f), R * .52f, bc);
            b.tri(V2(s.x - R * 1.35f, s.y - R * .55f), V2(s.x - R * 1.95f, s.y - R * .38f), V2(s.x - R * 1.35f, s.y - R * .25f), hexc(0xffb000));
            b.tri(V2(s.x - R * .4f, s.y - R * .1f), V2(s.x + R * .6f, s.y - R * .1f), V2(s.x + R * .1f, s.y - R * (.2f + 1.3f * fl)), hexc(0x0f6db0)); b.circle(V2(s.x - R * 1.0f, s.y - R * .55f), R * .12f, BLACK); } break;
        case OB_SAT:
            b.rect(s.x - R * 1.7f, s.y - R * .28f, R * 1.2f, R * .56f, hexc(0x2a4fa8)); b.rect(s.x + R * .5f, s.y - R * .28f, R * 1.2f, R * .56f, hexc(0x2a4fa8));
            b.rect(s.x - R * .5f, s.y - R * .04f, R * 1.0f, R * .08f, hexc(0x888888)); b.rect(s.x - R * .38f, s.y - R * .38f, R * .76f, R * .76f, hexc(0xd9b24a));
            b.circle(V2(s.x, s.y - R * .55f), R * .22f, hexc(0xeeeeee)); break;
        case OB_ROCK: { v2 p[10]; p[0] = s; float rot = time * .3f + ph; for (int i = 0; i < 8; i++) { float rr = R * (.75f + .25f * h01(hash32(o.h + i))); p[i + 1] = s + dir(rot + i * 2 * PI / 8) * rr; } p[9] = p[1];
            b.fan(p, 10, hexc(0x7d7468)); b.circle(s + dir(rot + 1) * (R * .35f), R * .18f, hexc(0x5d554b)); b.circle(s + dir(rot + 3.5f) * (R * .4f), R * .12f, hexc(0x5d554b)); } break;
        case OB_HOLE: { b.glow(s, R * 1.6f, hexc(0xb060ff, .35f));
            for (int i = 0; i < 6; i++) { float rr = R * (1 - i * .15f); b.circle(s, rr, mixc(hexc(0x8030c0), hexc(0x05000a), i / 5.0f)); }
            for (int i = 0; i < 6; i++) { float a = time * 2.5f + i * PI / 3; b.line(s + dir(a) * (R * .2f), s + dir(a + .9f) * (R * .95f), tmax(2.0f, R * .06f), hexc(0xe0b0ff, .6f)); } } break;
        case OB_UFO: { b.ellipse(V2(s.x, s.y - R * .25f), R * .45f, R * .4f, hexc(0x9fe8ff, .85f)); b.ellipse(s, R, R * .32f, hexc(0x8a8f99)); b.ellipse(V2(s.x, s.y + R * .08f), R * .8f, R * .14f, hexc(0x5a5f69));
            for (int i = 0; i < 5; i++) { bool on = ((int)(time * 6) + i) % 2 == 0; b.circle(V2(s.x - R * .6f + i * R * .3f, s.y + R * .02f), R * .07f, on ? hexc(0x60ff60) : hexc(0x206020)); }
            if (R > 12) b.text(s.x, s.y - R * .45f, R * .32f, "SEC", hexc(0x103040), 1); } break;
        case OB_VAULT: { b.glow(s, R * 2, hexc(0xffd040, .3f)); b.circle(s, R, hexc(0xb8860b)); b.circle(s, R * .85f, hexc(0x1a1a1a)); float w = R * .16f; b.line(s + V2(-R * .45f, -R * .45f), s + V2(R * .45f, R * .45f), w, GOLD); b.line(s + V2(R * .45f, -R * .45f), s + V2(-R * .45f, R * .45f), w, GOLD); } break;
        }
    }

    void drawWorld(Batch& b, bool site) {
        drawBodies(b);
        drawScenery(b, site);
        float x0 = cam.x - VW * .5f / scale, x1 = cam.x + VW * .5f / scale, y0 = cam.y - VH * .5f / scale, y1 = cam.y + VH * .5f / scale;
        if (st == ST_FLY || st == ST_RESULT) eachObj(x0, y0, x1, y1, 0, 3, 2.5f, [&](const Obj& o) { drawObj(b, o); });
        for (const Particle& q : parts) { float t = 1 - q.life / q.max; b.circle(toS(q.p), q.size, mixc(q.c0, q.c1, t)); }
    }

    void bar(Batch& b, float x, float y, float w, float h, float f, Col c, const char* label) {
        b.rect(x, y, w, h, hexc(0x000000, .55f)); b.rect(x + 2, y + 2, (w - 4) * sat(f), h - 4, c); b.frame(x, y, w, h, 2, hexc(0xffffff, .5f));
        b.textO(x + 8, y + h * .5f - 5, 11, label, WHITE);
    }

    void drawHud(Batch& b) {
        float sp = len(vel);
        b.panel(16, 16, 290, 150, hexc(0x0a0c14, .6f), hexc(0xffffff, .2f));
        b.text(30, 28, 12, "DISTANCE", GREY); b.textO(296, 26, 20, fmtDist(tmax(pos.x, 0.0f)), WHITE, 2);
        b.text(30, 60, 12, "ALTITUDE", GREY); b.textO(296, 58, 20, fmtDist(pos.y), WHITE, 2);
        b.text(30, 92, 12, "SPEED", GREY); b.textO(296, 90, 20, commas(sp) + " m/s", WHITE, 2);
        b.text(30, 124, 12, "THIS RUN", GREY); b.textO(296, 122, 20, fmtMoney(maxDist * .5 + maxAlt + runCoins + runBonus - runFines), GOLD, 2);
        float y = 178;
        if (fuelMax > 0) { bar(b, 16, y, 290, 24, fuel / fuelMax, fuel > 0 ? hexc(0xff8a20) : hexc(0x553322), fuel > 0 ? "FUEL" : "FUEL - EMPTY"); y += 32; }
        if (lifeUsed > 0 || pos.y > ATM * .8f) {
            if (lifeMax > 0) { float age = 30 + lifeUsed * (70 / lifeMax); bar(b, 16, y, 290, 24, 1 - lifeUsed / lifeMax, lifeUsed / lifeMax > .75f ? RED : GREEN, fmt("AGE %d", (int)age).c_str()); }
            else bar(b, 16, y, 290, 24, 1, GOLD, fmt("AGE %s - IMMORTAL", commas(30 + lifeUsed * 40).c_str()).c_str());
            y += 32;
        }
        if (warping) b.textO(16, y + 4, 16, "REALITY DISTORTING", GOLD);
        // altitude ladder
        float lx = VW - 40, ly0 = 60, ly1 = VH - 60, top = log10f(1 + THRONE);
        auto LY = [&](float a) { return ly1 - (ly1 - ly0) * log10f(1 + tmax(a, 0.0f)) / top; };
        b.rect(lx - 2, ly0, 4, ly1 - ly0, hexc(0xffffff, .35f));
        b.rect(lx - 2, LY(ATM), 4, ly1 - LY(ATM), hexc(0x60a0ff, .6f));
        for (int i = 0; i < NMILE; i++) if (MILES[i].kind == 1) { float yy = LY(MILES[i].need); bool got = sv.mile[i] != 0; b.rect(lx - 8, yy - 1, 16, 2, got ? GREY : GOLD); b.textO(lx - 14, yy - 5, 10, MILES[i].tag, got ? GREY : GOLD, 2); }
        if (sv.bestAlt > 1) { float yy = LY(sv.bestAlt); b.rect(lx - 12, yy - 1, 24, 2, RED); }
        { float yy = LY(pos.y); b.tri(V2(lx + 6, yy), V2(lx + 22, yy - 9), V2(lx + 22, yy + 9), WHITE); }
        if (sv.runs < 4) b.textO(VW * .5f, VH - 34, 14, "UP/DOWN tilt    SPACE rocket    B bail out    ESC pause", hexc(0xffffff, .8f), 1);
        if (paused) {
            b.rect(0, 0, VW, VH, hexc(0x000000, .55f));
            b.textO(VW * .5f, VH * .5f - 80, 48, "PAUSED", WHITE, 1);
            b.textO(VW * .5f, VH * .5f, 20, "ESC  resume", WHITE, 1); b.textO(VW * .5f, VH * .5f + 34, 20, "B  bail out and cash in", WHITE, 1); b.textO(VW * .5f, VH * .5f + 68, 20, "Q  cash in and quit to title", WHITE, 1);
        }
    }

    void drawToast(Batch& b) {
        if (toastQ.empty()) return; int m = toastQ[0]; float t = toastT, a = sat(t * 4) * sat((3.6f - t) * 3), y = 70 + (1 - smooth01(t * 4)) * -30;
        if (m >= 0) {
            b.rect(0, y - 14, VW, 150, hexc(0x000000, .35f * a));
            b.textO(VW * .5f, y, 18, MILES[m].year, fade(GOLD, a), 1); b.textO(VW * .5f, y + 28, 46, MILES[m].title, fade(WHITE, a), 1);
            b.textO(VW * .5f, y + 88, 17, MILES[m].line, fade(hexc(0xdde6ff), a), 1);
            if (MILES[m].bonus > 0) b.textO(VW * .5f, y + 114, 15, "career bonus +" + fmtMoney(MILES[m].bonus), fade(GREEN, a), 1);
        } else {
            b.rect(0, y - 14, VW, 120, hexc(0x400000, .45f * a));
            b.textO(VW * .5f, y + 8, 40, "THE THRONE REJECTS MORTALS", fade(RED, a), 1); b.textO(VW * .5f, y + 62, 18, "Only a MIND UPLOAD may rule forever. Buy it under LIFESPAN.", fade(WHITE, a), 1);
        }
    }

    void drawTitle(Batch& b, const Input& in) {
        (void)in; float t = time;
        v2 p = V2(cam.x + 14 * sinf(t * .45f), cam.y + 2 + 3 * sinf(t * 1.1f)); float a = .35f * cosf(t * 1.1f) * .6f + (cosf(t * .45f) > 0 ? 0 : PI);
        float ca = cosf(t * .45f); a = ca > 0 ? .25f * cosf(t * 1.1f) : PI - .25f * cosf(t * 1.1f);
        drawElon(b, toS(p), a, scale * 1.4f, true);
        b.rect(0, 0, VW, VH, hexc(0x000814, .25f));
        float pulse = 1 + .03f * sinf(t * 3);
        b.textO(VW * .5f, 90, 120 * pulse, "MUSKISM", GOLD, 1);
        b.textO(VW * .5f, 200, 20, "A LAUNCH GAME ABOUT ONE MAN'S JOURNEY TO IMMORTAL GODHOOD", WHITE, 1);
        b.textO(VW * .5f, 232, 15, "From a backpack in Canada to the Throne of the Universe", hexc(0xdde6ff), 1);
        if (fmodf(t, 1.0f) < .7f) b.textO(VW * .5f, VH - 190, 28, hasSave ? "PRESS SPACE TO CONTINUE YOUR LEGACY" : "PRESS SPACE TO BEGIN", WHITE, 1);
        if (hasSave) b.textO(VW * .5f, VH - 140, 16, fmt("Net worth %s   -   %d launches   -   %d of %d career milestones", fmtMoney(sv.money).c_str(), sv.runs, milesDone(), NMILE).c_str(), GOLD, 1);
        b.textO(VW * .5f, VH - 50, 13, wipeT > 0 ? "PRESS DELETE AGAIN TO WIPE YOUR SAVE" : "F11 fullscreen    M music    ESC quit    DEL wipe save", wipeT > 0 ? RED : hexc(0xffffff, .7f), 1);
        b.textO(VW * .5f, VH - 28, 11, "A parody. Not affiliated with any real billionaire, rocket or bird.", hexc(0xffffff, .45f), 1);
    }
    int milesDone() const { int n = 0; for (int i = 0; i < NMILE; i++) n += sv.mile[i] != 0; return n; }

    void drawShop(Batch& b, const Input& in) {
        (void)in;
        b.rect(0, 0, VW, VH, hexc(0x050a18, .55f));
        b.textO(30, 26, 34, "MUSKISM", GOLD); b.textO(30, 72, 14, fmt("LAUNCH #%d   -   BEST %s FAR, %s HIGH", sv.runs + 1, fmtDist(sv.bestDist).c_str(), fmtDist(sv.bestAlt).c_str()), hexc(0xdde6ff));
        b.textO(VW - 30, 22, 13, "NET WORTH", GREY, 2); b.textO(VW - 30, 42, 40, fmtMoney(sv.money), GREEN, 2);
        for (int i = 0; i < 8; i++) {
            float x, y, w, h; shopRow(i, x, y, w, h); bool s = sel == i;
            if (i == 7) {
                float p = .5f + .5f * sinf(time * 5);
                b.panel(x, y, w, h, s ? mixc(hexc(0xc02020), hexc(0xff4030), p) : hexc(0x8a1818), s ? WHITE : hexc(0xffffff, .3f), 3);
                b.textO(x + w * .5f, y + 18, 26, "LAUNCH!  (SPACE)", WHITE, 1); continue;
            }
            const UpDef& d = UPS[i]; int l = sv.lvl[i]; bool maxed = l + 1 >= d.n; double cost = maxed ? 0 : d.cost[l + 1]; bool can = !maxed && sv.money >= cost;
            b.panel(x, y, w, h, s ? hexc(0x1e2c4a, .92f) : hexc(0x0e1424, .85f), s ? GOLD : hexc(0xffffff, .15f), s ? 3.0f : 2.0f);
            for (int k = 0; k < d.n; k++) b.rect(x + 10 + k * 12, y + h - 12, 9, 5, k <= l ? GOLD : hexc(0xffffff, .2f));
            b.text(x + 14, y + 10, 19, d.names[l], WHITE);
            b.text(x + 14, y + 36, 11, fmt("%d  %s  -  %s", i + 1, d.cat, d.what), GREY);
            if (maxed) b.text(x + w - 14, y + 12, 18, "MAXED", GOLD, 2);
            else { b.text(x + w - 14, y + 10, 19, fmtMoney(cost), can ? GREEN : RED, 2); b.text(x + w - 14, y + 36, 11, std::string("next: ") + d.names[l + 1], can ? WHITE : GREY, 2); }
        }
        // career
        float cx = VW * .56f + 20, cw = VW - cx - 30;
        b.panel(cx, 128, cw, VH - 150, hexc(0x0e1424, .85f), hexc(0xffffff, .15f));
        b.textO(cx + 16, 140, 18, "CAREER", GOLD); b.text(cx + cw - 16, 144, 12, fmt("%d / %d", milesDone(), NMILE), GREY, 2);
        int next = -1; for (int i = 0; i < NMILE && next < 0; i++) if (!sv.mile[i]) next = i;
        float rowH = (VH - 150 - 60) / (float)NMILE;
        for (int i = 0; i < NMILE; i++) {
            float y = 172 + i * rowH; bool got = sv.mile[i] != 0;
            if (i == next) b.rect(cx + 6, y - 5, cw - 12, rowH - 2, hexc(0xffd040, .14f));
            b.text(cx + 16, y, 12, MILES[i].year, got ? GOLD : hexc(0xffffff, .3f));
            b.text(cx + 90, y, 13, MILES[i].title, got ? WHITE : i == next ? hexc(0xffffff, .85f) : hexc(0xffffff, .3f));
            std::string req = got ? "DONE" : (MILES[i].kind == 0 ? "go " : "climb ") + fmtDist(MILES[i].need) + (i == NMILE - 1 ? " immortal" : "");
            b.text(cx + cw - 16, y + 1, 11, req, got ? GREEN : i == next ? GOLD : hexc(0xffffff, .3f), 2);
        }
        b.text(30, VH - 22, 11, "UP/DOWN pick   ENTER or 1-7 buy   SPACE launch   ESC title   M music", hexc(0xffffff, .55f));
    }

    void drawAim(Batch& b) {
        const UpDef& d = UPS[U_LAUNCH]; int t = lvl(U_LAUNCH);
        b.textO(VW * .5f, 40, 30, d.names[t], WHITE, 1); b.textO(VW * .5f, 82, 15, fmt("up to %d m/s", (int)d.val[t]).c_str(), GREY, 1);
        float x = 60, y0 = 180, h = 340; b.panel(x, y0, 40, h, hexc(0x000000, .5f), hexc(0xffffff, .6f));
        float f = (power - .5f) / .5f; Col pc = mixc(hexc(0x40c040), hexc(0xff3020), f); if (power > .965f) pc = GOLD;
        b.rect(x + 4, y0 + h - 4 - (h - 8) * f, 32, (h - 8) * f, pc); b.rect(x - 6, y0 + 4 + (h - 8) * .07f, 52, 2, GOLD);
        b.textO(x + 20, y0 - 30, 14, "POWER", WHITE, 1); b.textO(x + 20, y0 + h + 14, 14, fmt("%d%%", (int)(power * 100)).c_str(), WHITE, 1);
        b.textO(x + 70, y0 + h - 20, 14, fmt("ANGLE %d", (int)(aimAng * 180 / PI + .5f)).c_str(), WHITE);
        b.textO(VW * .5f, VH - 60, 18, "UP/DOWN aim    SPACE launch at the top of the bar", WHITE, 1);
    }

    void drawResult(Batch& b) {
        float w = 620, h = 440, x = (VW - w) * .5f, y = (VH - h) * .5f, t = stT;
        b.rect(0, 0, VW, VH, hexc(0x000000, .35f * sat(t * 3)));
        b.panel(x, y, w, h, hexc(0x0e1424, .94f), GOLD, 3);
        b.textO(x + w * .5f, y + 24, 30, endReason, WHITE, 1);
        static const char* lab[5] = { "Distance", "Altitude", "Coins & loot", "Career bonuses", "SEC fines" };
        std::string det[5] = { fmtDist(maxDist), fmtDist(maxAlt), "", fmt("%d milestones", (int)newMiles.size()), "" };
        for (int i = 0; i < 5; i++) {
            float a = sat((t - .25f - i * .15f) * 5); if (a <= 0) continue; float yy = y + 86 + i * 46;
            b.text(x + 30, yy, 18, lab[i], fade(WHITE, a)); b.text(x + 260, yy + 3, 13, det[i], fade(GREY, a));
            b.text(x + w - 30, yy, 18, fmtMoney(res[i]), fade(res[i] < 0 ? RED : GREEN, a), 2);
        }
        float a = sat((t - 1.1f) * 4);
        b.rect(x + 30, y + 322, w - 60, 2, fade(WHITE, .4f * a));
        b.textO(x + 30, y + 340, 22, "TOTAL", fade(WHITE, a)); b.textO(x + w - 30, y + 336, 30, fmtMoney(resTotal), fade(GOLD, a), 2);
        if (t > .7f && fmodf(t, 1) < .75f) b.text(x + w * .5f, y + h - 34, 14, "SPACE to go shopping", WHITE, 1);
    }

    void drawWin(Batch& b) {
        float t = stT;
        b.rectV(0, 0, VW, VH, hexc(0x2a1050), hexc(0x000000));
        v2 c = V2(VW * .5f, VH * .5f + 40);
        for (int i = 0; i < 24; i++) { float a = time * .15f + i * PI / 12; b.tri(c, c + dir(a) * VW, c + dir(a + .07f) * VW, hexc(0xffe080, .08f)); }
        drawThrone(b, c, 150);
        drawElon(b, c + V2(0, -40), PI * .5f, 70, false, true);
        float a = sat(t * .8f);
        b.textO(VW * .5f, 40, 22, "ALL HAIL", fade(WHITE, a), 1);
        b.textO(VW * .5f, 76, 56, "THE ETERNAL TECHNOKING", fade(GOLD, a), 1);
        b.textO(VW * .5f, 152, 18, "IMMORTAL LEADER OF THE UNIVERSE", fade(WHITE, a), 1);
        float a2 = sat((t - 1.5f) * 1.5f);
        b.textO(VW * .5f, VH - 120, 17, fmt("%d launches   -   lifetime earnings %s", sv.runs, fmtMoney(sv.earned).c_str()), fade(hexc(0xdde6ff), a2), 1);
        b.textO(VW * .5f, VH - 90, 14, "The universe has been renamed X. Everything is X now.", fade(hexc(0xdde6ff), a2), 1);
        if (t > 3 && fmodf(t, 1) < .75f) b.textO(VW * .5f, VH - 46, 16, "SPACE to keep flinging yourself anyway", WHITE, 1);
    }

    void draw(Batch& b, const Input& in) {
        if (st == ST_WIN) { drawWin(b); return; }
        bool site = true;
        drawWorld(b, site);
        if (st == ST_AIM || st == ST_SHOP) drawElon(b, toS(launchTip()), aimAng, playerK(), false);
        if (st == ST_FLY || st == ST_RESULT) drawElon(b, toS(pos), ang, playerK(), thrusting, false);
        if (st == ST_FLY && warping) { v2 vd = norm(vel); for (int i = 0; i < 40; i++) { u32 h = hash3(i, (u32)(time * 30), 5); v2 p = V2(h01(h) * VW, h01(hash32(h)) * VH); float l = 80 + 200 * h01(hash32(h + 1)); b.line(p, p - V2(vd.x, -vd.y) * l, 2, hexc(0xfff0c0, .35f)); } }
        for (const Popup& p : pops) { float a = sat((1.4f - p.t) * 3); b.textO(p.s.x, p.s.y, p.size, p.txt, fade(p.c, a), 1); }
        switch (st) {
        case ST_TITLE: drawTitle(b, in); break;
        case ST_SHOP: drawShop(b, in); break;
        case ST_AIM: drawAim(b); break;
        case ST_FLY: drawHud(b); break;
        case ST_RESULT: drawResult(b); break;
        default: break;
        }
        if (st == ST_FLY || st == ST_RESULT) drawToast(b);
    }
};

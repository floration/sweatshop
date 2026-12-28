// game.h - one night. No windows, no drawing: the test bots run exactly this.
#pragma once
#include "rules.h"

struct Meta { // what stays when the night is over
    int perk[K_COUNT];
    int coins;
    bool chore[H_COUNT], dawn[STAGES], person[CHARS], place[STAGES];
    int kills, nights, seen[E_COUNT], wave[STAGES]; // wave: the furthest one reached
    float best[STAGES];
    void reset() {
        memset(this, 0, sizeof *this);
        person[0] = place[0] = true;
    }
};
struct Input {
    float mx, my, yaw, pitch;
    bool jump, dash, slide, hook, use; // jump, dash and use: pressed just now. slide and hook: held
    bool fire, trigger, load, aim;     // fire and aim: held. trigger and load: pressed just now
    int pick, wheel;                   // pick: 1 to 4, 0 is none of them
};
struct Mob {
    int id, kind;
    vec3 p, v;
    float hp, max, yaw, t, st_t, cd, act, walk, size, flash, squash, stun, slow, haste, fat, recT, touchT, leapT, stuck;
    int st, n, pulse, look;
    bool elite, alt, up, dead;
    vec3 aim;
    float tip;       // how far it has fallen over
    bool rich, long_; // rich: payday. long_: it has a tail
    vec3 tail[TAIL];
};
enum ShotKind { SH_NAIL, SH_PLATE, SH_SHARD, SH_BALL, SH_ROCKET, SH_SPARK, SH_PAINT, SH_BEE, SH_PIN, SH_PEBBLE };
struct Shot {
    int kind;
    vec3 p, v;
    float dmg, r, life, age, spin, cd;
    int pierce, hit[6], nh;
    bool evo;
};
enum ZoneKind { ZN_BLAST, ZN_FIRE, ZN_ICE, ZN_PAINT, ZN_LIGHT, ZN_TEA, ZN_STRING }; // STRING: a line r to both sides of p, seed is its yaw. It snaps after delay
struct Zone {
    int kind;
    vec3 p;
    float r, t, delay, life, dmg, tick, seed;
    bool foes, me;
    int who = -1; // whose it is
};
struct Lob { // something in the air on its way to a circle on the ground
    int mesh;
    vec3 a, b, p;
    float t, T, r, dmg, h, spin;
    int then; // ZoneKind it leaves, or -1
    int who = -1;
};
struct Ring { // a shock wave along the ground
    vec3 p;
    float r, maxR, v, dmg;
    bool hit;
    int who = -1;
};
struct Pulse {
    float r, maxR, dmg;
    int id;
    vec3 p;
};
struct Bird {
    vec3 p, v;
    float life, cd, peck, yaw, dmg, r;
    bool evo;
};
enum PickKind { PK_GEM, PK_COIN, PK_BURGER, PK_BOX, PK_MAGNET, PK_CASE };
struct Pick {
    int kind, val;
    vec3 p, v;
    float age;
    bool pull, down;
};
struct Part {
    vec3 p, v, col;
    float age, life, size, grow, a, grav;
    int shape; // fx shape; -1: a streak along its way
};
struct Glow {
    vec3 p, col;
    float age, life, size;
};
struct Trail {
    vec3 a, b, col;
    float age, life, w;
    bool zig;
};
struct Num {
    vec3 p;
    float v, age;
    int kind; // 0 damage, 1 critical, 2 on me, 3 healed, 4 weak spot
};
struct Corpse {
    Mob m;
    vec3 v;
    float age, spin, tip;
};
enum SpotKind { SP_VEND, SP_PHONE, SP_HYDRANT, SP_TRAMP };
enum ToyKind { TY_CAN, TY_BOTTLE, TY_DUCK };
struct Toy { // stands somewhere waiting to be shot at
    int kind, stand;
    vec3 p, v;
    float yaw, age, spin;
    bool hit;
};
struct Hole {
    vec3 p, n;
    float age;
};
struct Shell {
    vec3 p, v;
    float age, yaw, spin, size;
    bool rest;
};
struct Alarm { // a car that got shot. everybody comes to look, and then it goes up
    vec3 p;
    float t, yaw;
    int thing;
};
struct Shout { // from a window
    vec3 p;
    const char* s;
    float age;
};
struct Hand { // the gun I fire myself
    int at, have, kills, step, weak, rank, aim; // have: how many of the four are mine. step: how far to the next one. aim: 0 nothing, 1 somebody, 2 a weak spot under the crosshair
    int mag[AR_COUNT];
    float cd, draw, kick, punch, load, loadT, swap, zoom, spin, bolt, flash, want, bloom, hit, good, style, styleT, sayT, frenzy;
    int hitKind; // 0 hit, 1 weak spot, 2 gone
    bool tried, sent, back;
};
struct Spot {
    int kind;
    vec3 p;
    float yaw, t;
    int state, thing; // vend: what is left. phone: 0 ringing, 1 busy, 2 done
};
struct Cue {
    int snd;
    vec3 p;
    float gain, rate;
    bool here;
};
struct WSlot {
    int id, lvl;
    bool evo;
    float cd, kick, active, spin, dealt;
};
struct WS {
    float dmg, cd, area, dur, speed;
    int n, pierce;
};
struct Card {
    int type, id; // 0 weapon, 1 junk, 2 coins, 3 burger, 4 overtime
};
enum Mode { MD_PLAY, MD_CARDS, MD_BOX, MD_DEAD };
struct BoxItem {
    int type, id;
    bool evo;
};

struct Game {
    Land land;
    Meta* meta = 0;
    u32 rs = 1;
    int stage = 0, person = 0;
    Mode mode = MD_PLAY;
    float now = 0, dt = 0;
    int suns = 0, lapWas = 0, boss2Min = -1; // suns: how many times it came up
    int over[OV_COUNT] = {};
    bool bank = false; // coins are safe, write it down
    float bestWas = 0;
    float hard = 1;
    // me
    struct Player {
        vec3 pos, vel;
        float yaw, pitch, hp, maxHp, iframe, coyote, dashT, dashCd, hookCd, hookT, bob, land, slowT, hurt, regenT, lastHit;
        int jumps, dashes, level, xp, need, coins, kills;
        bool ground, slide, slam, hooked, revived;
        vec3 dashDir, anchor;
    } me;
    struct Stats {
        float dmg, cd, area, dur, speed, jump, magnet, luck, greed, growth, regen, armor, hook;
        int amount, dashes;
    } st;
    std::vector<WSlot> guns;
    int pass[PS_COUNT];
    int rerolls, skips, banishes, owed, revives;
    bool banW[WP_COUNT], banP[PS_COUNT];
    std::vector<Card> cards;
    std::vector<BoxItem> box;
    int boxCoins = 0;
    // them
    std::vector<Mob> mobs;
    std::vector<Shot> shots;
    std::vector<Zone> zones;
    std::vector<Lob> lobs;
    std::vector<Ring> rings;
    std::vector<Pulse> pulses;
    std::vector<Bird> birds;
    std::vector<Pick> picks;
    std::vector<Part> parts;
    std::vector<Glow> glows;
    std::vector<Trail> trails;
    std::vector<Num> nums;
    std::vector<Corpse> corpses;
    std::vector<Spot> spots;
    std::vector<Cue> cues;
    Hand hand;
    WSlot handW;
    std::vector<Toy> toys;
    std::vector<Hole> holes;
    std::vector<Shell> shells;
    std::vector<Alarm> alarms;
    std::vector<Shout> shouts;
    std::vector<std::pair<int, vec3>> sooty; // things that got darker tonight, and what they were
    std::vector<vec3> lampsWere;
    int ducks = 0, ducksAll = 0;
    float bang = 0, shoutT = 0, idleT = 30, boltT = 12, skyFlash = 0; // bang: a gun went off, for the pigeons
    std::vector<int> smash; // land.things that can be broken
    int nextId = 1, nextPulse = 1;
    // the night
    // the wave
    int wave = 0, waveIx = 0, waveNeed = 1, waveKills = 0, waveSent = 0, twist = 0, clears = 0, crowns = 0, mimics = 0, clings = 0;
    bool waveDay = false;
    float waveT = 0, lull = 0, clearT = 0, mimicAt = 0;
    float spawnT = 0, eliteT = 60, event = 0, darkT = 0, sayT = 0, saySmallT = 0, flowT = 0, shake = 0, trailT = 0, nohitT = 0, slowmo = 0, meetT = 0;
    int planAt = 0, bossMin = -1, meet = -1;
    float metT[E_COUNT], calmT = 0; // when a kind was met for the first time ever (long ago, if it was another night); no strangers before calmT
    // What ends a night out: nobody comes to collect you, they just stop putting up with it. Every wave that is not cleared in time makes all of
    // them faster for good, every wave that is cleared takes it back. And a roof is somewhere to catch your breath, not to live.
    int grudge = 0, grudgeTop = 0;
    float grudgeT = 0, perchT = 0; // perchT: how long I have been up high
    bool deathless = false;        // for the tests: count the lives instead of ending
    int lives = 0;
    float fury(bool boss = false) const { return 1 + (boss ? .03f : .08f) * tmin(grudge, 30); }
    void anger() {
        grudgeTop = tmax(grudgeTop, ++grudge);
        grudgeT = 4;
        tell(grudge == 1 ? "THEY ARE TAKING THIS PERSONALLY" : grudge < 5 ? "THE GRUDGE GROWS" : "THEY ARE FURIOUS", 4);
        char b[96];
        snprintf(b, sizeof b, "wave not cleared: everybody is %d%% faster. clear one and they calm down", (int)(fury() * 100 - 99.5f));
        whisper(b, 5);
        cueHere(S_GRUDGE, 1);
    }
    int metWave = -1, debutId = -1, part = 1; // part: how many times in a row this wave has come by
    char say[96], saySmall[128];
    int dare = -1, dareNeed = 0, dareHave = 0; // a phone booth's dare
    float dareT = 0;
    vec3 dareP;
    int stomps = 0, gnomes = 0, walls = 0, pops = 0, dares = 0, evolved = 0;
    float dealtMe = 0;
    int killer = -1;
    bool newChore[H_COUNT];
    bool roll = false; // rain tonight?
    float rain = 0;

    float R() { return rnd01(rs); }
    float R(float a, float b) { return a + (b - a) * R(); }
    int RI(int n) { return (int)(R() * n) % tmax(1, n); }
    void cue(int s, vec3 p, float g = 1, float rate = 1) {
        if (cues.size() < 64) cues.push_back({ s, p, g, rate, false });
    }
    void cueHere(int s, float g = 1, float rate = 1) {
        if (cues.size() < 64) cues.push_back({ s, me.pos, g, rate, true });
    }
    void tell(const char* s, float T = 3.5f) {
        snprintf(say, sizeof say, "%s", s);
        sayT = T;
    }
    void whisper(const char* s, float T = 3) {
        snprintf(saySmall, sizeof saySmall, "%s", s);
        saySmallT = T;
    }
    vec3 eye() const { return me.pos + V(0, me.slide ? 1.05f : 1.62f, 0); }
    vec3 chest() const { return me.pos + V(0, 1.0f, 0); }
    float minute() const { return now / 60; }
    int lap() const { return (int)(now / LAP); }         // 0 is the first night
    float lapT() const { return now - lap() * LAP; }     // seconds since eight
    bool day() const { return lapT() >= NIGHT; }
    float nightT() const { return day() ? 1 + (lapT() - NIGHT) / DAY : lapT() / NIGHT; } // 0 eight, 1 six, 2 eight again
    float late() const { // every minute after the first night is worse than the one before, and by more than the last one was
        float m = (now - NIGHT) / 60;
        return m > 0 ? powf(LATE, m + m * m / 60) : 1;
    }
    float patience() const { return clampf(WAVE_LONG - 2 * (minute() - 18), 50, WAVE_LONG); } // how long a wave may take
    int overs() const {
        int n = 0;
        for (int k : over) n += k;
        return n;
    }

    // ---------------------------------------------------------------- setting out
    void begin(Meta* m, int stage_, int person_, u32 seed) {
        meta = m;
        stage = stage_;
        person = person_;
        rs = seed * 2654435761u + 12345;
        if (!rs) rs = 1;
        hard = PLACES[stage].hard;
        if (land.things.empty() || land.theme != stage || land.seed != seed) land.generate(seed, stage);
        else {
            for (const auto& q : sooty) land.things[q.first].tint = q.second;
            if (lampsWere.size() == land.lamps.size()) land.lamps = lampsWere;
        }
        sooty.clear();
        lampsWere = land.lamps;
        for (Thing& t : land.things) t.gone = false;
        toys.clear(), holes.clear(), shells.clear(), alarms.clear(), shouts.clear();
        hand = {};
        hand.have = tmin((int)AR_COUNT, 1 + m->perk[K_GUN]);
        hand.at = hand.have - 1;
        for (int i = 0; i < AR_COUNT; i++) hand.mag[i] = ARMS[i].mag;
        handW = {};
        handW.id = -1;
        ducks = ducksAll = 0;
        bang = shoutT = skyFlash = 0;
        idleT = 25;
        boltT = 12;
        mobs.clear(), shots.clear(), zones.clear(), lobs.clear(), rings.clear(), pulses.clear(), birds.clear(), picks.clear();
        parts.clear(), glows.clear(), trails.clear(), nums.clear(), corpses.clear(), spots.clear(), cues.clear(), smash.clear();
        guns.clear(), cards.clear(), box.clear();
        memset(pass, 0, sizeof pass);
        memset(banW, 0, sizeof banW);
        memset(banP, 0, sizeof banP);
        memset(newChore, 0, sizeof newChore);
        memset(flow, 255, sizeof flow);
        memset(flowBig, 255, sizeof flowBig);
        me = {};
        me.pos = land.start;
        me.level = 1;
        me.need = 5;
        me.yaw = 0;
        now = spawnT = event = darkT = sayT = saySmallT = flowT = shake = trailT = nohitT = slowmo = meetT = 0;
        eliteT = 75;
        planAt = 0;
        bossMin = meet = dare = killer = -1;
        settled = bank = false;
        suns = lapWas = 0;
        boss2Min = -1;
        wave = waveIx = waveKills = waveSent = twist = clears = crowns = mimics = clings = 0;
        waveNeed = 1;
        waveDay = false;
        waveT = clearT = 0;
        lull = 4;
        mimicAt = 0;
        for (float& q : metT) q = -1e6f;
        calmT = 0;
        metWave = debutId = -1;
        grudge = grudgeTop = lives = 0;
        grudgeT = perchT = 0;
        memset(over, 0, sizeof over);
        bestWas = m->best[stage];
        banked = 0;
        xpFrac = gemRun = dawnT = 0;
        extra.clear();
        summon.clear();
        stomps = gnomes = walls = pops = dares = evolved = 0;
        dealtMe = 0;
        mode = MD_PLAY;
        owed = 0;
        rerolls = 1 + m->perk[K_REROLL];
        skips = 1 + m->perk[K_SKIP];
        banishes = 1 + m->perk[K_BANISH];
        revives = m->perk[K_REVIVE];
        roll = R() < .3f;
        rain = 0;
        for (Stand& s : stands) s = {};
        addWeapon(PEOPLE[person].weapon);
        recalc();
        me.hp = me.maxHp;
        me.jumps = 1;
        me.dashes = st.dashes;
        for (size_t i = 0; i < land.things.size(); i++) {
            int k = land.things[i].mesh;
            if (k == M_CRATE || k == M_BIN || k == M_DRUMS || k == M_BENCH || k == M_POST || k == M_GRILL || k == M_CONES) smash.push_back((int)i);
        }
        placeSpots();
        // face down the road
        float best = 0;
        for (int k = 0; k < 16; k++) {
            float a = k * PI / 8;
            Hit h;
            float d = land.cast(eye(), dirFrom(a, .02f), 80, h) ? h.t : 80;
            if (d > best) best = d, me.yaw = a;
        }
        tell("EIGHT O'CLOCK", 4);
        whisper("everything is about to go zonkers", 4);
    }
    void placeSpots() {
        std::vector<vec3> road;
        for (const std::vector<vec3>& r : land.roads)
            for (size_t i = 2; i + 2 < r.size(); i += 3) {
                vec3 t = norm(r[i + 1] - r[i - 1]), n = V(-t.z, 0, t.x) * (i & 1 ? 1.0f : -1.0f);
                vec3 p = canon(r[i] + n * 5.0f);
                if (land.samp(land.road, p.x, p.z) < 4.4f || !land.walk(p.x, p.z)) continue;
                p.y = land.ground(p.x, p.z);
                bool ok = true;
                land.near_(p + V(0, 1, 0), 1.2f, [&](const Shape& s) {
                    vec3 q;
                    if (Land::dist(s, delta(p + V(0, 1, 0), s.c), q) < .9f) ok = false;
                });
                if (ok) road.push_back(p);
            }
        auto far_ = [&](vec3 p, float d) {
            for (const Spot& s : spots)
                if (len(delta(p, s.p)) < d) return false;
            return len(delta(p, land.start)) > 14;
        };
        const int want[2] = { 9, 7 };
        for (int k = 0; k < 2; k++)
            for (int tries = 0, n = 0; tries < 900 && n < want[k] && !road.empty(); tries++) {
                vec3 p = road[RI((int)road.size())];
                if (!far_(p, 46 - tries * .03f)) continue;
                // its back to the nearest wall: look toward the road
                float a = 0, best = -1;
                for (int q = 0; q < 16; q++) {
                    vec3 d = dirFrom(q * PI / 8, 0);
                    float s = -land.samp(land.road, p.x + d.x * 3, p.z + d.z * 3);
                    if (best == -1 || s > best) best = s, a = q * PI / 8;
                }
                Spot s = { k, p, a, R(0, 9), k == SP_VEND ? 3 : 0, -1 };
                spots.push_back(s);
                Shape b = {};
                b.c = p + V(0, 1.1f, 0);
                b.h = V(.5f, 1.1f, .45f);
                b.yaw = a;
                b.rad = .7f;
                b.up = true;
                land.addShape(b);
                n++;
            }
        for (size_t i = 0; i < land.things.size(); i++)
            if (land.things[i].mesh == M_HYDRANT) spots.push_back({ SP_HYDRANT, land.things[i].p, 0, R(0, 6), 0, (int)i });
        // trampolines, off the road
        auto apart = [&](vec3 p, float d) {
            for (const Spot& s : spots)
                if (s.kind != SP_HYDRANT && len(delta(p, s.p)) < d) return false;
            return true;
        };
        for (int n = 0, tries = 0; n < 10 && tries < 2500; tries++) {
            vec3 p = road.empty() ? V(R(0, WORLD), 0, R(0, WORLD)) : canon(road[RI((int)road.size())] + V(R(-14, 14), 0, R(-14, 14)));
            if (!land.openAt(p, 1.7f) || !apart(p, tries < 1500 ? 38.0f : 12.0f)) continue;
            p.y = land.ground(p.x, p.z);
            spots.push_back({ SP_TRAMP, p, R(0, 6), 0, 0, -1 });
            n++;
        }
        // shooting stands: a plank with five things on it
        for (int n = 0, tries = 0; n < 12 && tries < 2500 && !road.empty(); tries++) {
            vec3 p = canon(road[RI((int)road.size())] + V(R(-5, 5), 0, R(-5, 5)));
            if (!land.openAt(p, 1.0f) || !apart(p, n ? 26.0f : 5.0f) || (n == 0 && tries < 1200 && fabsf(len(delta(p, land.start)) - 16) > 8)) continue;
            bool near_ = false;
            for (const Toy& t : toys) near_ |= len(delta(t.p, p)) < 30;
            if (near_) continue;
            p.y = land.ground(p.x, p.z);
            float a = 0, best = -1e9f; // the front of it to the street
            for (int q = 0; q < 16; q++) {
                vec3 d = dirFrom(q * PI / 8, 0);
                float s = -land.samp(land.road, p.x + d.x * 3, p.z + d.z * 3);
                if (s > best) best = s, a = q * PI / 8;
            }
            stands[n] = { p, a, 0 };
            stock(n++);
            Shape b = {};
            b.c = p + V(0, .46f, 0);
            b.h = V(.90f, .45f, .22f);
            b.yaw = a;
            b.rad = .7f;
            b.up = true;
            land.addShape(b);
        }
        placeDucks();
    }
    void stock(int n) { // five things on a plank
        vec3 rt = V(cosf(stands[n].yaw), 0, sinf(stands[n].yaw));
        for (int k = 0; k < 5; k++) toys.push_back({ k == 2 || R() < .25f ? (int)TY_BOTTLE : (int)TY_CAN, n, canon(stands[n].p + rt * (-.68f + k * .34f + R(-.04f, .04f)) + V(0, .92f, 0)), V(0, 0, 0), R(0, 6), 0, 0, false });
        stands[n].left = 5;
    }
    void mend() { // every evening somebody has put the town back together, except for what you are standing next to
        for (size_t i = sooty.size(); i-- > 0;) land.things[sooty[i].first].tint = sooty[i].second;
        sooty.clear();
        if (lampsWere.size() == land.lamps.size()) land.lamps = lampsWere;
        for (int i : smash)
            if (len(delta(land.things[i].p, me.pos)) > 12) land.things[i].gone = false;
        for (Spot& s : spots) {
            if (s.kind == SP_VEND) s.state = 3;
            if (s.kind == SP_PHONE && s.state == 2) s.state = 0;
            if (s.kind == SP_HYDRANT && s.state == 2) s.state = 0, land.things[s.thing].gone = false;
        }
        for (int n = 0; n < 12; n++)
            if (stands[n].yaw + stands[n].p.x + stands[n].p.z != 0 && stands[n].left <= 0) stock(n);
        for (size_t i = 0; i < toys.size(); i++)
            if (toys[i].kind == TY_DUCK) toys.erase(toys.begin() + i), i--;
        ducks = ducksAll = 0;
        placeDucks();
    }
    void placeDucks() { // rubber ducks, up on the lamps
        for (int tries = 0; ducksAll < 20 && tries < 900 && !land.lamps.empty(); tries++) {
            vec3 p = land.lamps[RI((int)land.lamps.size())] + V(0, .28f, 0);
            float up = p.y - land.ground(p.x, p.z);
            if (up < 2 || up > 26) continue;
            bool near_ = false;
            for (const Toy& t : toys) near_ |= t.kind == TY_DUCK && len(delta(t.p, p)) < 32;
            if (near_) continue;
            toys.push_back({ TY_DUCK, -1, canon(p), V(0, 0, 0), R(0, 6), 0, 0, false });
            ducksAll++;
        }
    }
    struct Stand {
        vec3 p;
        float yaw;
        int left;
    } stands[12] = {};

    // ---------------------------------------------------------------- what I carry
    WSlot* gun(int id) {
        for (WSlot& g : guns)
            if (g.id == id) return &g;
        return 0;
    }
    void addWeapon(int id) {
        if (WSlot* g = gun(id))
            g->lvl = tmin(WMAX, g->lvl + 1);
        else if (guns.size() < (size_t)SLOTS)
            guns.push_back({ id, 1, false, .3f, 0, 0, 0, 0 });
    }
    int nPass() const {
        int n = 0;
        for (int k : pass) n += k > 0;
        return n;
    }
    void recalc() {
        const int* k = meta->perk;
        const CDef& c = PEOPLE[person];
        st.dmg = (1 + .05f * k[K_DMG]) * (1 + c.dmg) * (1 + PASSES[PS_SAUCE].per * pass[PS_SAUCE]);
        st.cd = (1 - .03f * k[K_CD]) * (1 - c.cd) * powf(1 - PASSES[PS_COFFEE].per, (float)pass[PS_COFFEE]);
        st.area = (1 + .05f * k[K_AREA]) * (1 + c.area) * (1 + .12f * pass[PS_LENS]);
        st.dur = (1 + .08f * k[K_DUR]) * (1 + .15f * pass[PS_BATTERY]);
        st.speed = (1 + .04f * k[K_SPEED]) * (1 + c.speed) * (1 + .08f * pass[PS_SHOES]);
        st.jump = 1 + .10f * pass[PS_SPRING];
        st.magnet = (1 + .2f * k[K_MAGNET]) * (1 + c.magnet) * (1 + .35f * pass[PS_MAGNET]);
        st.luck = .08f * k[K_LUCK] + c.luck + .12f * pass[PS_HORSESHOE];
        st.greed = (1 + .12f * k[K_GREED]) * PLACES[stage].pay;
        st.growth = (1 + .04f * k[K_GROWTH]) * (1 + c.growth);
        st.regen = .15f * k[K_REGEN] + .35f * pass[PS_BANDAID];
        st.armor = 1.0f * k[K_ARMOR] + 1.2f * pass[PS_TINHAT];
        st.hook = (float)k[K_ROPE];
        st.amount = k[K_AMOUNT] + c.amount + (pass[PS_BAG] >= 2) + (pass[PS_BAG] >= 5);
        st.dashes = 2 + k[K_DASH];
        st.dmg *= 1 + .10f * over[OV_DMG];
        st.area *= 1 + .04f * over[OV_REACH];
        st.regen += .4f * over[OV_REGEN];
        float old = me.maxHp;
        me.maxHp = floorf(100 * (1 + .10f * k[K_HP]) * (1 + c.hp) * (1 + .18f * pass[PS_SODA]) * (1 + .12f * over[OV_HP]));
        if (old > 0 && me.maxHp > old) me.hp += me.maxHp - old;
    }
    WS stat(const WSlot& g) const {
        const WDef& w = WEAPS[g.id];
        float d = 1, c = 1, r = 1, t = 1, v = 1;
        int n = w.n, p = w.pierce;
        for (int i = 0; i < g.lvl - 1; i++)
            for (int k = 0; k < 2; k++) {
                char a = k ? w.up[i].b : w.up[i].a;
                float x = k ? w.up[i].y : w.up[i].x;
                if (a == 'd') d += x;
                if (a == 'c') c *= 1 - x;
                if (a == 'r') r += x;
                if (a == 't') t += x;
                if (a == 'v') v += x;
                if (a == 'n') n += (int)x;
                if (a == 'p') p += (int)x;
            }
        if (g.evo) {
            d *= 1.5f;
            c *= g.id == WP_NAILER ? .45f : .75f;
            r *= 1.2f;
            n += g.id == WP_BEES ? 6 : g.id == WP_FLAMINGO ? 2 : g.id == WP_ZAPPER ? 10 : g.id == WP_PLATES ? 4 : 1;
            if (g.id == WP_NAILER) p = 99;
        }
        WS s = { w.dmg * d * st.dmg, w.cd * c * st.cd, w.area * r * st.area, w.dur * t * st.dur, w.speed * v, n + st.amount, p };
        if (g.id == WP_BOOMBOX) s.n = 1;
        return s;
    }
    bool canEvolve(const WSlot& g) const { return !g.evo && g.lvl >= WMAX && pass[WEAPS[g.id].pair] > 0; }

    // ---------------------------------------------------------------- finding each other
    int gh[128 * 128];
    std::vector<int> gn;
    std::vector<int> bosses;
    static int cellOf(vec3 p) { return ((int)(wrapPos(p.z) / 4) & 127) * 128 + ((int)(wrapPos(p.x) / 4) & 127); }
    void hash() {
        memset(gh, 255, sizeof gh);
        gn.assign(mobs.size(), -1);
        bosses.clear();
        for (size_t i = 0; i < mobs.size(); i++) {
            if (mobs[i].dead) continue;
            if (mobs[i].kind >= BOSS0) {
                bosses.push_back((int)i);
                continue;
            }
            int c = cellOf(mobs[i].p);
            gn[i] = gh[c];
            gh[c] = (int)i;
        }
    }
    static vec3 mid(const Mob& e) { return FOES[e.kind].fly > 0 ? e.p : e.p + V(0, FOES[e.kind].tall * e.size * (e.kind == E_HOUSE ? .55f : .5f), 0); }
    static float rad(const Mob& e) { return FOES[e.kind].rad * e.size; }
    static float gap(const Mob& e, vec3 p) { // from a point to its skin
        vec3 d = delta(p, e.p);
        float r = rad(e), h = FOES[e.kind].tall * e.size;
        if (FOES[e.kind].fly > 0) return len(d) - r;
        if (e.kind == E_TRAIN && e.long_ && d.x * d.x + d.z * d.z > 4) { // the wagons count too
            float g = 1e9f;
            for (int i = 0; i < 4; i++) g = tmin(g, len(delta(p, e.tail[i]) - V(0, 1.0f, 0)) - 1.15f);
            d.y -= clampf(d.y, tmin(r, h * .5f), tmax(h - r, h * .5f));
            return tmin(g, len(d) - r);
        }
        if (e.kind == E_HOUSE) { // a box on legs
            float y = d.y < 3.4f ? 3.4f - d.y : d.y > 12 ? d.y - 12 : 0, l = tmax(0.0f, sqrtf(d.x * d.x + d.z * d.z) - r);
            return sqrtf(l * l + y * y);
        }
        d.y -= clampf(d.y, tmin(r, h * .5f), tmax(h - r, h * .5f));
        return len(d) - r;
    }
    template <class F> void nearMobs(vec3 p, float r, F f) { // f(mob, gap); only the living
        float m = r + 1.3f;
        int x0 = (int)floorf((p.x - m) / 4), x1 = (int)floorf((p.x + m) / 4), z0 = (int)floorf((p.z - m) / 4), z1 = (int)floorf((p.z + m) / 4);
        for (int z = z0; z <= z1; z++)
            for (int x = x0; x <= x1; x++)
                for (int i = gh[(z & 127) * 128 + (x & 127)]; i >= 0; i = i < (int)gn.size() ? gn[i] : -1)
                    if (!mobs[i].dead) {
                        float g = gap(mobs[i], p);
                        if (g < r) f(mobs[i], g);
                    }
        for (int i : bosses)
            if (!mobs[i].dead) {
                float g = gap(mobs[i], p);
                if (g < r) f(mobs[i], g);
            }
    }
    Mob* nearest(vec3 p, float r, const int* skip = 0, int ns = 0) {
        Mob* b = 0;
        float bd = r;
        nearMobs(p, r, [&](Mob& e, float g) {
            for (int k = 0; k < ns; k++)
                if (skip[k] == e.id) return;
            if (e.kind == E_MIMIC && e.alt) return; // nothing to see here
            if (e.kind == E_GNOME && e.alt) g += 8;
            if (g < bd) bd = g, b = &e;
        });
        return b;
    }
    Mob* aimed(float range, float cone) { // whoever is closest to where I look
        vec3 o = eye(), d = dirFrom(me.yaw, me.pitch);
        Mob* b = 0;
        float bs = 1e9f;
        for (Mob& e : mobs) {
            if (e.dead || (e.kind == E_MIMIC && e.alt)) continue;
            vec3 t = delta(mid(e), o);
            float L = len(t);
            if (L > range || L < .1f) continue;
            float c = dot(t, d) / L;
            if (c < cone) continue;
            float s = (1 - c) * 60 + L * .05f + (e.kind == E_GNOME && e.alt ? 4 : 0);
            if (s < bs && land.sees(o, o + t)) bs = s, b = &e;
        }
        return b;
    }

    u16 flow[HN * HN], flowBig[HN * HN];
    static u8& wide(int i) { // cells with room for something as big as a van
        static u8 w[HN * HN];
        return w[i];
    }
    const Land* wideOf = 0;
    u32 wideSeed = 0;
    void makeFlow() {
        bool big = false;
        for (int i : bosses) big |= i < (int)mobs.size() && mobs[i].kind >= BOSS0;
        if (wideOf != &land || wideSeed != land.seed * 8 + land.theme) {
            wideOf = &land;
            wideSeed = land.seed * 8 + land.theme;
            for (int z = 0; z < HN; z++)
                for (int x = 0; x < HN; x++) {
                    u8 b = 0;
                    for (int q = -2; q <= 2 && !b; q++)
                        for (int p = -2; p <= 2; p++)
                            if (abs(p) + abs(q) < 4) b |= land.nav[Land::I(x + p, z + q)];
                    wide(Land::I(x, z)) = b;
                }
        }
        for (int pass_ = 0; pass_ < 1 + big; pass_++) {
            u16* f = pass_ ? flowBig : flow;
            const u8* block = pass_ ? &wide(0) : land.nav;
            memset(f, 255, sizeof flow);
            int cx = (int)floorf(me.pos.x / CELL), cz = (int)floorf(me.pos.z / CELL);
            for (int rr = 0; rr < 8 && block[Land::I(cx, cz)]; rr++) { // I may be on a roof: start beside the building
                bool got = false;
                for (int z = -rr; z <= rr && !got; z++)
                    for (int x = -rr; x <= rr && !got; x++)
                        if (!block[Land::I(cx + x, cz + z)]) cx += x, cz += z, got = true;
            }
            static std::vector<int> q;
            q.clear();
            q.push_back(Land::I(cx, cz));
            f[q[0]] = 0;
            for (size_t i = 0; i < q.size(); i++) {
                int c = q[i], x = c & (HN - 1), z = c >> 8;
                if (f[c] > 62) break;
                static const int DX[4] = { 1, -1, 0, 0 }, DZ[4] = { 0, 0, 1, -1 };
                for (int k = 0; k < 4; k++) {
                    int n = Land::I(x + DX[k], z + DZ[k]);
                    if (block[n] || f[n] != 65535) continue;
                    f[n] = f[c] + 1;
                    q.push_back(n);
                }
            }
        }
    }
    vec3 walkDir(vec3 p, bool big, bool& lost) {
        const u16* f = big ? flowBig : flow;
        const u8* block = big ? &wide(0) : land.nav;
        int x = (int)floorf(p.x / CELL), z = (int)floorf(p.z / CELL), x0 = x, z0 = z;
        lost = f[Land::I(x, z)] == 65535;
        for (int s = 0; s < (big ? 4 : 3); s++) {
            int bx = x, bz = z, b = f[Land::I(x, z)];
            for (int dz = -1; dz <= 1; dz++)
                for (int dx = -1; dx <= 1; dx++) {
                    int v = f[Land::I(x + dx, z + dz)];
                    if (v >= b) continue;
                    if (dx && dz && (block[Land::I(x + dx, z)] || block[Land::I(x, z + dz)])) continue;
                    b = v, bx = x + dx, bz = z + dz;
                }
            if (bx == x && bz == z) break;
            x = bx, z = bz;
        }
        vec3 d = x == x0 && z == z0 ? delta(me.pos, p) : V(x * CELL + 1 - p.x, 0, z * CELL + 1 - p.z);
        d.y = 0;
        return norm(d);
    }

    // ---------------------------------------------------------------- arrivals
    Mob& spawn(int kind, vec3 p, bool elite = false) {
        Mob e = {};
        e.id = nextId++;
        e.kind = kind;
        e.p = canon(p);
        float m = minute(), grow = (1 + .29f * m + .118f * m * m) * hard * late();
        if (kind >= BOSS0) grow = 1.25f * (now < NIGHT ? hard : BOSS_LATE[kind - BOSS0] * grow / 32);
        e.size = kind >= BOSS0 ? (kind == E_KING ? 3.6f : kind == E_HOUSE ? .8f : 1.0f) : R(.92f, 1.12f);
        if (kind == E_TROLLEY || kind == E_POPPER) e.size *= 1.2f;
        if (elite) e.size *= kind == E_LAMPER ? 1.2f : 1.55f;
        e.max = e.hp = FOES[kind].hp * grow * (elite ? 14 : 1);
        e.elite = elite;
        e.t = R(0, 10);
        e.yaw = yawOf(delta(me.pos, e.p));
        e.n = kind == E_CONE ? 3 : RI(6);
        e.cd = R(1, 3);
        e.leapT = R(0, 3);
        if (kind == E_MIMIC) e.alt = !elite;
        if (kind == E_IRON || kind == E_TRAIN) e.aim = dirFrom(e.yaw, 0);
        if (kind == E_FRIDGE || kind == E_TRAIN || kind == E_PIANO || kind == E_CHAND) e.n = 0;
        if (FOES[kind].fly == 0) e.p.y = land.ground(e.p.x, e.p.z);
        mobs.push_back(e);
        if (meta && !meta->seen[kind]) { // never met before, on any night
            meet = kind, meetT = 6;
            debutId = mobs.back().id;
            metT[kind] = now;
            metWave = wave;
            calmT = now + (kind >= BOSS0 ? 40 : 36);
        }
        if (meta) meta->seen[kind]++;
        return mobs.back();
    }
    bool spawnSpot(vec3& out, float r0 = 26, float r1 = 40, bool big = false) {
        for (int i = 0; i < 24; i++) {
            float a = R(0, 2 * PI), r = R(r0, r1);
            if (i < 12 && cosf(a - me.yaw) > .3f) a += PI; // rather behind my back
            vec3 p = canon(me.pos + V(sinf(a) * r, 0, -cosf(a) * r));
            int c = Land::I((int)(p.x / CELL), (int)(p.z / CELL));
            if ((big ? wide(c) : land.nav[c]) || (flow[c] == 65535 && i < 20)) continue;
            p.y = land.ground(p.x, p.z);
            out = p;
            return true;
        }
        return false;
    }
    // ---- strangers. Whoever you have never met comes alone, in front of you, one per wave; until then somebody you know comes instead
    bool known(int kind, float since = 0) const { return !meta || (meta->seen[kind] && now - metT[kind] >= since); }
    bool ready(int kind) const { // may another one of these come?
        if (!known(kind, 9)) return false;
        if (known(kind, 40)) return true;
        int n = 0;
        for (const Mob& e : mobs) n += !e.dead && e.kind == kind;
        return n < 4;
    }
    int familiar(int kind) {
        if (kind == E_GNASHER || ready(kind)) return kind;
        const Wave& w = waveNow();
        int n = 0;
        while (n < 5 && w.kinds[n] >= 0) n++;
        for (int i = 0; i < 6; i++) {
            int k = w.kinds[RI(n)];
            if (k == E_GNASHER || ready(k)) return k;
        }
        return E_GNASHER;
    }
    void debut() {
        if (!meta || lull > 0 || waveT < 3 || now < calmT || metWave == wave) return;
        const int m = (int)(lapT() / 60) + 1; // the next minute
        const bool bossy = m >= 15 ? m == 16 : lap() ? m % 2 == 0 : BOSS_AT[m] != -1;
        if (bossy && m * 60 - lapT() < 25) return; // a boss is about to come
        const Wave& w = waveNow();
        int kind = -1;
        for (int i = 0; i < 5 && w.kinds[i] >= 0 && kind < 0; i++)
            if (!meta->seen[w.kinds[i]]) kind = w.kinds[i];
        if (kind < 0) return;
        vec3 p, o = eye();
        bool ok = false;
        for (int i = 0; i < 40 && !ok; i++) {
            float a = me.yaw + R(-.5f, .5f), r = R(15, 23);
            p = canon(me.pos + V(sinf(a) * r, 0, -cosf(a) * r));
            int c = Land::I((int)(p.x / CELL), (int)(p.z / CELL));
            if (land.nav[c] || flow[c] == 65535) continue;
            p.y = land.ground(p.x, p.z);
            ok = land.sees(o, o + delta(p + V(0, 1.2f, 0), o));
        }
        if (!ok && waveT < 9) return; // facing a wall. try again in a moment
        if (!ok && !spawnSpot(p)) return;
        if (FOES[kind].fly > 0) p.y = tmax(p.y, me.pos.y) + FOES[kind].fly;
        puff(p + V(0, .6f, 0), V(.95f, .90f, .80f), 12, 2.2f, .45f);
        Mob& e = spawn(kind, p);
        if (FOES[kind].hp < 80) e.max *= 5, e.hp = e.max; // stays long enough to be looked at
        waveSent++;
        cueHere(S_PICK, .7f, .8f);
    }
    void arrive(int kind, bool elite = false) {
        vec3 p;
        if (!elite && perchT > 7 && R() < .55f) { // up on a roof? then it is those with wings
            static const int WINGS[4] = { E_BOOKBAT, E_BROLLY, E_SAUCER, E_BOOMLOON };
            int k = WINGS[RI(4)];
            if (known(k, 40)) kind = k;
        }
        const int meant = kind;
        kind = familiar(kind);
        if ((kind == E_MIMIC || kind == E_FIXIT) && !elite) { // a few of these are funny
            int n = 0;
            for (const Mob& e : mobs) n += !e.dead && e.kind == kind;
            if (n >= (kind == E_MIMIC ? 3 : 5) || (kind == E_MIMIC && now < mimicAt)) kind = E_GNASHER;
            if (kind == E_MIMIC) mimicAt = now + R(14, 24);
        }
        if (!spawnSpot(p, kind == E_MIMIC ? 18.0f : 26.0f)) return;
        if (FOES[kind].fly > 0) p.y = tmax(p.y, me.pos.y) + FOES[kind].fly;
        int n = elite ? 1 : kind == E_GNASHER ? 2 + RI(4) : (kind == E_BOOKBAT || kind == E_SOCK) && known(kind, 40) ? 1 + RI(3) : 1;
        if (twist == TW_SMALL && !elite) n += 1 + (n > 2);
        for (int i = 0; i < n; i++) {
            vec3 q = p + V(R(-1.6f, 1.6f), 0, R(-1.6f, 1.6f));
            if (!land.walk(q.x, q.z)) continue;
            Mob& e = spawn(kind, q, elite);
            waveSent++;
            if (elite) continue;
            if (kind != meant && now > 300 && FOES[meant].hp * .3f > FOES[kind].hp) // fills in for somebody much tougher: a big one of its kind
                e.max *= FOES[meant].hp * .3f / FOES[kind].hp, e.hp = e.max, e.size *= 1.3f;
            e.rich = twist == TW_PAY;
            if (twist == TW_BIG) e.size *= 1.38f, e.max *= 2, e.hp = e.max;
            if (twist == TW_SMALL) e.size *= .66f, e.max *= .5f, e.hp = e.max;
        }
    }
    // ---- waves: so many have to be stopped, then there is a moment of quiet and something in it for you
    const Wave& waveNow() const { return waveDay ? DAYWAVES[waveIx] : WAVES[waveIx]; }
    static float group(int kind) { return kind == E_GNASHER ? 3.5f : kind == E_BOOKBAT || kind == E_SOCK ? 2.0f : 1.0f; }
    void startWave() {
        const int L = lap(), m = (int)(lapT() / 60);
        const char* before = wave ? waveNow().name : "";
        wave++;
        waveDay = day();
        if (waveDay) waveIx = (wave + L) % 3;
        else if (L == 0) waveIx = tmin(14, tmax(m - 1, tmin(m, wave - 1))); // never ahead of the clock, and never far behind it
        else {
            int was = waveIx;
            while ((waveIx = 5 + RI(11)) == was) {}
        }
        twist = TW_NONE;
        if (wave >= 6 && (L ? wave % 2 == 0 : wave % 3 == 0)) twist = 1 + RI(TW_COUNT - 1);
        const Wave& w = waveNow();
        float g = 0;
        int n = 0;
        for (; n < 5 && w.kinds[n] >= 0; n++) g += group(w.kinds[n]);
        float alive = L && !waveDay ? tmax(w.alive, 150) : (float)w.alive, every = L && !waveDay ? tmin(w.every, .12f) : w.every;
        waveNeed = (int)tmax(12.0f, tmin(46 / every * (g / n), alive * 3.2f));
        if (L == 0 && !waveDay) waveNeed = (int)(waveNeed * FIRST_LONG);
        if (twist == TW_BIG) waveNeed = waveNeed * 2 / 3;
        if (twist == TW_SMALL) waveNeed = waveNeed * 3 / 2;
        waveKills = waveSent = 0;
        waveT = 0;
        spawnT = 0;
        char b[96];
        part = strcmp(before, w.name) ? 1 : part + 1;
        if (part > 1)
            snprintf(b, sizeof b, "WAVE %d: %s, PART %d", wave, w.name, part);
        else
            snprintf(b, sizeof b, "WAVE %d: %s", wave, w.name);
        tell(b, 4);
        if (twist) whisper(TWISTS[twist], 4.5f);
        if (twist == TW_CROWNS) crowns = 3;
        cueHere(S_HORN, .8f);
        if (meta) meta->wave[stage] = tmax(meta->wave[stage], wave);
    }
    void clearWave() {
        clears++;
        lull = LULL;
        clearT = 3;
        const bool first = lap() == 0 && !waveDay;
        bool quick = waveT < (first ? 52 : 42);
        int pay = (int)((3 + tmin(wave, 30) * .8f) * (quick ? 1.5f : 1) * (first ? FIRST_LONG : 1) * st.greed);
        me.coins += pay;
        heal(me.maxHp * .05f);
        for (Pick& p : picks)
            if (p.kind == PK_GEM || p.kind == PK_COIN) p.pull = true, p.age = tmax(p.age, 1.0f);
        tell(quick ? "WAVE CLEARED, AND QUICKLY" : "WAVE CLEARED", 3);
        char b[96];
        snprintf(b, sizeof b, clears % 5 ? "+%d coins in %d seconds" : "+%d coins in %d seconds, and somebody left a box", pay, (int)waveT);
        if (grudge) {
            grudge = tmax(0, grudge - (quick ? 2 : 1));
            if (grudge)
                snprintf(b, sizeof b, "+%d coins, and they calm down a little: only %d%% faster now", pay, (int)(fury() * 100 - 99.5f));
            else
                snprintf(b, sizeof b, "+%d coins, and the grudge is forgotten", pay);
            grudgeT = 4;
        }
        whisper(b, 3.5f);
        if (clears % 5 == 0) drop(PK_BOX, 1, me.pos + dirFrom(me.yaw, 0) * 4 + V(0, 1.5f, 0));
        if (clears == 10) chore(H_WAVES);
        cueHere(S_LEVEL, .6f, 1.25f);
    }
    void boss(int kind) {
        vec3 p;
        makeFlow();
        if (!spawnSpot(p, 26, 44, true) && !spawnSpot(p, 16, 50)) p = me.pos + V(20, 0, 0);
        spawn(kind, p);
        debutId = -1;
        tell(FOES[kind].name, 5);
        whisper(FOES[kind].about, 5);
        cueHere(kind == E_VAN ? S_JINGLE : kind == E_TRAIN ? S_HOOT : kind == E_PIANO ? S_CHORD : S_GONG, 1);
        shake = 1;
        meet = -1;
    }
    void director() {
        const int L = lap(), m = (int)(lapT() / 60), abs_ = (int)minute();
        if (L != lapWas) { // eight o'clock, again
            lapWas = L;
            planAt = 0;
            roll = R() < .4f;
            mend();
            tell("EIGHT O'CLOCK. AGAIN.", 5);
            char b[96];
            snprintf(b, sizeof b, "night %d. everything has been put back, and it is angrier", L + 1);
            whisper(b, 5);
            cueHere(S_GONG, 1);
        }
        if (day() && suns == L) sunrise();
        int big = -1;
        if (day()) big = m == 16 ? BOSS_NOON[L % 3] : -1;
        else if (L == 0) {
            big = BOSS_AT[m];
            if (big == -2) big = land.seed % 2 ? E_FRIDGE : E_TRAIN;
            if (big == -3) big = land.seed / 2 % 2 ? E_PIANO : E_CHAND;
        } else // from the second night on the bosses take turns
            big = m == 14 ? (int)E_HOUSE : m % 4 == 2 ? BOSS_TURNS[(m / 4 + (L - 1) * 3) % 7] : -1;
        auto about = [&](int kind) {
            for (const Mob& e : mobs)
                if (!e.dead && e.kind == kind) return true;
            return false;
        };
        // the waves
        clearT = tmax(0.0f, clearT - dt);
        if (wave && waveDay != day() && lull <= 0) lull = 5; // the sun does not wait for the end of a wave
        if (lull > 0) {
            if ((lull -= dt) <= 0) startWave();
        } else {
            waveT += dt;
            if (waveKills >= waveNeed) clearWave();
            else if (waveT > patience()) { // did not work out. the next one comes anyway
                lull = 1.0f;
                if (now > GRUDGE_FROM) anger();
            } else if (now > GRUDGE_FROM && waveT > patience() - 10 && (int)waveT != (int)(waveT - dt))
                cueHere(S_TICK, .6f, waveT > patience() - 4 ? 1.3f : 1);
        }
        Wave s = wave ? waveNow() : WAVES[0];
        if (L && !waveDay) { // and there is no quiet minute
            s.alive = tmax(s.alive, 150);
            s.every = tmin(s.every, .12f);
        }
        s.every *= L ? .75f : m >= 9 ? .80f : .87f; // makes up for the breathers
        if (twist == TW_SMALL) s.alive = s.alive * 3 / 2;
        if (big >= 0 && bossMin != abs_) {
            bossMin = abs_;
            if (!about(big)) boss(big);
        }
        if (L >= 2 && !day() && m % 4 == 0 && boss2Min != abs_) { // third night: they no longer wait for each other
            boss2Min = abs_;
            int k = BOSS_TURNS[RI(7)];
            if (!about(k)) boss(k);
        }
        int kinds = 0;
        while (kinds < 5 && s.kinds[kinds] >= 0) kinds++;
        if (now > 300) { // whoever fills in for somebody you do not know yet is easier to stop, so there are more of them (and arrive() makes them bigger)
            int away = 0;
            for (int i = 0; i < kinds; i++) away += !known(s.kinds[i], 40);
            s.every *= 1 - .45f * away / kinds;
            s.alive = (int)(s.alive * (1 + .5f * away / kinds));
        }
        int alive = 0;
        for (const Mob& e : mobs) alive += !e.dead;
        float want = s.alive * (.85f + .15f * hard);
        spawnT -= dt;
        while (spawnT <= 0) {
            spawnT += s.every / (.7f + .3f * hard) * (waveSent > waveNeed * 1.2f ? 3 : 1); // all sent: only stragglers now
            if (lull <= 0 && alive < want && mobs.size() < 270) arrive(s.kinds[RI(kinds)]);
        }
        debut();
        if (crowns > 0 && lull <= 0 && waveT > 3 + 5 * (3 - crowns)) crowns--, arrive(s.kinds[RI(kinds)], true);
        eliteT -= dt;
        if (eliteT <= 0) {
            eliteT = tmax(28.0f, 62 - 12.0f * L);
            int k = s.kinds[RI(kinds)];
            arrive(k, true);
            whisper(meta && meta->nights < 2 ? "the one with the crown is tough, and it carries a box" : "something with a crown is about", 4);
        }
        const int NP = sizeof PLANS / sizeof PLANS[0];
        if (planAt < NP && !day() && lapT() > PLANS[planAt].t) {
            const Plan& p = PLANS[planAt++];
            static const int WHO[] = { E_GNASHER, E_TROLLEY, E_BOOKBAT, E_GNOME, E_BROLLY, E_GNASHER, E_SOCK, E_MIMIC, E_SAUCER }; // goes by Event
            if (!known(WHO[p.ev], 40)) return; // a crowd of strangers is no fun. another night
            tell(p.say, 4);
            if (p.ev == EV_BLACKOUT) {
                darkT = 38;
                for (int i = 0; i < 12; i++) arrive(E_BOOKBAT);
            }
            if (p.ev == EV_STAMPEDE)
                for (int i = 0; i < 9; i++) arrive(E_TROLLEY);
            if (p.ev == EV_BROLLIES)
                for (int i = 0; i < 16; i++) arrive(E_BROLLY);
            if (p.ev == EV_SOCKS)
                for (int i = 0; i < 9 + 5 * L; i++) arrive(E_SOCK);
            if (p.ev == EV_TEA)
                for (int i = 0; i < 7 + 3 * L; i++) arrive(E_SAUCER);
            if (p.ev == EV_BOXES) { // one of them is real
                for (int i = 0; i < 9; i++) {
                    vec3 q;
                    if (!spawnSpot(q, 9, 24)) continue;
                    if (i) spawn(E_MIMIC, q);
                    else drop(PK_BOX, 1, q + V(0, 1, 0));
                }
                whisper("one of these is real", 5);
            }
            if (p.ev == EV_GNOMES || p.ev == EV_TEETH) { // a circle, all at once
                int n = p.ev == EV_GNOMES ? 14 : 44;
                for (int i = 0; i < n; i++) {
                    float a = 2 * PI * i / n;
                    for (float r = 17; r < 34; r += 2) {
                        vec3 q = me.pos + V(sinf(a) * r, 0, cosf(a) * r);
                        if (!land.walk(q.x, q.z)) continue;
                        spawn(p.ev == EV_GNOMES ? E_GNOME : E_GNASHER, q);
                        break;
                    }
                }
            }
        }
    }

    // ---------------------------------------------------------------- hits
    void puff(vec3 p, vec3 col, int n, float v, float size, float life = .5f) {
        for (int i = 0; i < n && parts.size() < 900; i++) {
            Part q = { p, V(R(-1, 1), R(-.2f, 1.2f), R(-1, 1)) * v, col, 0, life * R(.6f, 1.3f), size * R(.6f, 1.3f), size * 1.5f, .5f, 0, 5 };
            parts.push_back(q);
        }
    }
    void sparks(vec3 p, vec3 col, int n, float v, float size = .03f) {
        for (int i = 0; i < n && parts.size() < 900; i++) {
            Part q = { p, norm(V(R(-1, 1), R(-.4f, 1), R(-1, 1))) * (v * R(.4f, 1.2f)), col, 0, R(.25f, .6f), size, 0, 0, 14, -1 };
            parts.push_back(q);
        }
    }
    void bits(vec3 p, vec3 col, int n, float v, float size = .07f) {
        for (int i = 0; i < n && parts.size() < 900; i++) {
            Part q = { p, norm(V(R(-1, 1), R(.1f, 1.2f), R(-1, 1))) * (v * R(.4f, 1.2f)), col * R(.7f, 1.1f), 0, R(.5f, 1), size * R(.5f, 1.2f), 0, 1, 18, 2 };
            parts.push_back(q);
        }
    }
    void glow(vec3 p, vec3 col, float size, float life) { glows.push_back({ p, col, 0, life, size }); }
    void drop(int kind, int val, vec3 p) {
        if (kind == PK_GEM && picks.size() > 330) { // pour it into one that lies about already
            for (int i = 0; i < 40; i++) {
                Pick& q = picks[RI((int)picks.size())];
                if (q.kind == PK_GEM && !q.pull) {
                    q.val += val;
                    return;
                }
            }
        }
        picks.push_back({ kind, val, canon(p), V(R(-1.5f, 1.5f), R(3, 5), R(-1.5f, 1.5f)), 0, false, false });
    }
    void hurt(Mob& e, float d, vec3 push, float k, WSlot* by = 0) {
        if (e.dead) return;
        const FDef& f = FOES[e.kind];
        if (e.kind == E_GNOME && e.alt && !hitWeak) d *= .25f;
        if (e.kind == E_SLOUCH && e.stun <= 0 && !hitWeak && push.x * push.x + push.z * push.z > .02f) { // the cushions
            vec3 q = norm(V(push.x, 0, push.z));
            if (dot(q, dirFrom(e.yaw, 0)) < -.35f) {
                d *= .3f;
                if (R() < .3f) puff(e.p + V(0, .9f, 0) + dirFrom(e.yaw, 0) * .6f, V(.95f, .93f, .88f), 1, 1.2f, .12f);
            }
        }
        if (e.kind == E_MIMIC && e.alt) e.alt = false, e.st_t = 0, e.act = 1;
        if ((e.kind == E_BROLLY && e.st == 3) || e.stun > 0) d *= 1.6f;
        bool crit = R() < .04f + .13f * st.luck;
        if (crit) d *= 2 + .25f * over[OV_CRIT];
        d *= R(.92f, 1.08f);
        if (by) by->dealt += tmin(d, e.hp);
        e.hp -= d;
        e.flash = 1;
        e.squash = tmax(e.squash, .25f);
        if (nums.size() < 70) nums.push_back({ mid(e) + V(R(-.3f, .3f), f.tall * e.size * .5f, R(-.3f, .3f)), d, 0, hitWeak ? 4 : (int)crit });
        if (e.kind < BOSS0) {
            float q = k / (f.mass * (e.elite ? 3 : 1));
            e.v += push * q;
        }
        cue(S_HIT_BONE + MADE[e.kind].of, e.p, hitWeak ? .6f : .40f, MADE[e.kind].rate * R(.92f, 1.12f) / sqrtf(tmax(.5f, e.size)));
        if (e.hp <= 0) kill(e, push * k, by == &handW);
    }
    bool hitWeak = false;
    void kill(Mob& e, vec3 push, bool byHand = false) {
        const FDef& f = FOES[e.kind];
        e.dead = true;
        me.kills++;
        if (byHand) {
            hand.kills++;
            hand.step += e.kind >= BOSS0 ? 40 : e.elite ? 10 : 1;
            style(hitWeak ? 2.0f : 1.0f);
            if (R() < .035f) drop(PK_COIN, 1, mid(e));
        }
        if (meta) meta->kills++;
        if (dare == 0) dareHave++;
        vec3 c = mid(e);
        cue(S_KILL_BONE + MADE[e.kind].of, e.p, e.kind >= BOSS0 ? 1.4f : e.elite ? 1.0f : .62f, MADE[e.kind].rate * R(.9f, 1.12f) / sqrtf(tmax(.5f, e.size)));
        if (byHand) cueHere(S_KILL, .30f, R(.95f, 1.1f)); // that one was mine
        static const vec3 COL[E_COUNT] = { { .97f, .93f, .80f }, { .90f, .84f, .70f }, { .80f, .84f, .90f }, { 1, .40f, .08f }, { .60f, .60f, .58f }, { .66f, .10f, .16f }, { .75f, .78f, .84f }, { .90f, .66f, .26f }, { .10f, .50f, .52f }, { .95f, .30f, .32f }, { .46f, .25f, .14f }, { .95f, .95f, .95f }, { .30f, .34f, .36f },
                                              { .95f, .93f, .90f }, { .16f, .50f, .22f }, { .60f, .30f, .16f }, { .93f, .94f, .96f }, { .86f, .15f, .14f }, { .72f, .52f, .32f }, { .22f, .62f, .62f },
                                              { .96f, .50f, .62f }, { .40f, .17f, .10f }, { .86f, .24f, .30f }, { .86f, .80f, .66f }, { .50f, .56f, .30f }, { .82f, .16f, .13f }, { .14f, .11f, .12f }, { .90f, .68f, .28f } };
        if (e.kind < BOSS0) waveKills++;
        bits(c, COL[e.kind], e.kind >= BOSS0 ? 70 : 9, e.kind >= BOSS0 ? 14.0f : 6.0f, e.kind >= BOSS0 ? .22f : .08f);
        puff(c, V(.55f, .52f, .56f), e.kind >= BOSS0 ? 24 : 3, 1.6f, .35f * e.size);
        if (corpses.size() < 40 && e.kind != E_BOOMLOON) corpses.push_back({ e, push * .6f + V(0, 6, 0), 0, R(-9, 9), 0 });
        int xp = f.xp * (e.elite ? 12 : 1);
        if (e.kind == E_HOOVER) {
            for (int i = 0; i < tmin(12, e.n); i++) drop(PK_GEM, tmax(1, (int)e.fat / tmax(1, e.n)) + 1, c);
            if (e.n >= 25) chore(H_HOOVER);
        }
        if (xp) {
            if (e.kind >= BOSS0)
                for (int i = 0; i < 10; i++) drop(PK_GEM, xp / 10, c);
            else
                drop(PK_GEM, xp, c);
        }
        float lucky = 1 + st.luck;
        if (R() < .030f * lucky) drop(PK_COIN, 1, c);
        if (R() < .0035f * lucky) drop(PK_BURGER, 0, c);
        if (R() < .0016f * lucky) drop(PK_MAGNET, 0, c);
        if (e.elite) {
            drop(PK_BOX, 1, c);
            for (int i = 0; i < 4; i++) drop(PK_COIN, 1, c);
        }
        if (e.kind == E_CONE && e.n > 1)
            for (int i = 0; i < e.n; i++) {
                Mob q = {};
                q = e;
                q.dead = false;
                q.elite = false;
                q.n = 1;
                q.id = nextId++;
                q.size = e.size * (e.elite ? .65f : .92f);
                q.max = q.hp = e.max * (e.elite ? .10f : .4f);
                q.v = V(R(-5, 5), 5, R(-5, 5));
                q.up = true;
                q.flash = 0;
                extra.push_back(q);
            }
        if (e.kind == E_BOOMLOON) {
            glow(c, V(1.2f, .9f, .6f), 1.6f, .2f);
            if (!e.alt) dropBomb(e, true);
        }
        if (e.rich && R() < .4f) drop(PK_COIN, 1, c);
        if (e.kind == E_MIMIC) { // what other people lost
            for (int i = 0; i < 3; i++) drop(PK_COIN, 1, c);
            if (R() < .06f) drop(PK_BOX, 1, c);
            if (++mimics == 5) chore(H_MIMIC);
        }
        if (e.kind == E_GNOME && ++gnomes == 10) chore(H_GNOME);
        if (e.kind >= BOSS0) {
            drop(PK_BOX, 3, c);
            for (int i = 0; i < 25; i++) drop(PK_COIN, 1, c);
            drop(PK_BURGER, 0, c);
            glow(c, V(1.0f, .7f, .4f), 7, .7f);
            cueHere(S_BOOM, 1, .7f);
            shake = 1.6f;
            slowmo = 1.2f;
            if (e.kind == E_VAN) chore(H_VAN);
            if (e.kind == E_CLOCK) chore(H_CLOCK);
            if (e.kind == E_KING) chore(H_KING);
            if (e.kind == E_FRIDGE) chore(H_FRIDGE);
            if (e.kind == E_TRAIN) {
                chore(H_TRAIN);
                for (int i = 0; i < 4; i++) glow(e.tail[i] + V(0, 1, 0), V(1.2f, .7f, .3f), 3, .5f), bits(e.tail[i] + V(0, 1, 0), V(.85f, .6f, .3f), 24, 9, .16f);
            }
            if (e.kind == E_PIANO) chore(H_PIANO), cueHere(S_CHORD, 1, .5f);
            if (e.kind == E_CHAND) chore(H_CHAND), cueHere(S_GLASS, 1, .6f);
            if (e.kind == E_HOUSE) houseDown();
        }
        if (me.kills == 100) chore(H_KILL100);
        if (me.kills == 2000) chore(H_KILL2K);
    }
    std::vector<Mob> extra;
    void houseDown() { // takes everybody small with it
        for (Mob& m : mobs)
            if (!m.dead && m.kind < BOSS0) {
                m.dead = true;
                puff(mid(m), V(1, .9f, .7f), 3, 1.5f, .4f);
                bits(mid(m), V(.9f, .85f, .7f), 4, 5);
            }
        tell("HOUSE FOR SALE", 5);
        whisper("a moment of quiet. do not get used to it", 5);
    }
    void sunrise() { // worth something, but nobody goes home
        int pay = (int)(250 * (1 + .5f * suns) * st.greed);
        suns++;
        me.coins += pay;
        char b[96];
        snprintf(b, sizeof b, "GOOD MORNING  +%d", pay);
        tell(b, 6);
        whisper("nobody told them it is over", 6);
        chore(H_DAWN);
        dawnT = 5;
        cueHere(S_LEVEL, 1, .8f);
        settle();
        bank = true;
    }
    float dawnT = 0;
    void chore(int id) {
        if (!meta || meta->chore[id]) return;
        meta->chore[id] = true;
        newChore[id] = true;
        meta->coins += CHORES[id].pay;
        char b[120];
        snprintf(b, sizeof b, "chore done: %s  +%d", CHORES[id].name, CHORES[id].pay);
        whisper(b, 5);
        cueHere(S_LEVEL, .7f, 1.3f);
    }
    void hitMe(float d, vec3 from, int who) {
        if (me.iframe > 0 || me.dashT > 0 || mode != MD_PLAY) return;
        d = d * hard * (1 + .075f * minute()) * sqrtf(late()) - st.armor;
        d = tmax(1.0f, d);
        me.hp -= d;
        dealtMe += d;
        me.iframe = .38f;
        me.hurt = 1;
        me.lastHit = now;
        nohitT = 0;
        shake = tmax(shake, .45f);
        vec3 k = delta(me.pos, from);
        k.y = 0;
        me.vel += norm(k) * 5;
        cueHere(S_HURT, .9f, R(.9f, 1.1f));
        if (dare == 1) endDare(false);
        if (me.hp <= 0 && deathless) me.hp = me.maxHp, lives++;
        if (me.hp <= 0) {
            killer = who;
            if (revives > 0) {
                revives--;
                me.hp = me.maxHp * .6f;
                me.iframe = 3;
                tell("GET BACK UP", 3);
                cueHere(S_EVOLVE);
                blast(me.pos, 14, 200 * st.dmg, true, false, 14);
                return;
            }
            me.hp = 0;
            mode = MD_DEAD;
            cueHere(S_DEAD);
        }
    }
    void heal(float x) {
        float h = tmin(x, me.maxHp - me.hp);
        me.hp += h;
        if (h >= 1) nums.push_back({ eye() + dirFrom(me.yaw, 0) * 1.5f, h, 0, 3 });
    }
    void breakThings(vec3 p, float r) {
        for (size_t i = 0; i < toys.size(); i++)
            if (!toys[i].hit && len(delta(toys[i].p, p)) < r + .4f) hitToy(toys[i], norm(delta(toys[i].p, p) + V(0, .3f, 0)) * 7, false);
        for (int i : smash) {
            Thing& t = land.things[i];
            if (t.gone) continue;
            vec3 d = delta(t.p, p);
            if (fabsf(d.y) > r + 2 || d.x * d.x + d.z * d.z > (r + .6f) * (r + .6f)) continue;
            smashOne(t);
        }
    }
    void smashOne(Thing& t) {
        {
            t.gone = true;
            if (t.mesh == M_DRUMS || t.mesh == M_GRILL) { // these go off, and set off whatever stands next to them
                zones.push_back({ ZN_BLAST, t.p, t.mesh == M_DRUMS ? 5.0f : 4.4f, 0, R(.10f, .28f), 0, 0, 0, .2f, true, false });
                bits(t.p + V(0, .5f, 0), t.tint, 12, 9, .12f);
                cue(S_CRASH, t.p, .7f, .9f);
                return;
            }
            bits(t.p + V(0, .5f, 0), t.mesh == M_CRATE || t.mesh == M_BENCH ? V(.55f, .38f, .22f) : t.tint, 14, 6, .10f);
            puff(t.p + V(0, .4f, 0), V(.5f, .46f, .42f), 3, 1, .5f);
            cue(S_CRASH, t.p, .5f, R(1.1f, 1.4f));
            float q = R();
            if (q < .45f)
                for (int k = 0; k < 2 + RI(3); k++) drop(PK_COIN, 1, t.p + V(0, .6f, 0));
            else if (q < .58f)
                drop(PK_BURGER, 0, t.p + V(0, .6f, 0));
            else if (q < .63f)
                drop(PK_MAGNET, 0, t.p + V(0, .6f, 0));
            else
                for (int k = 0; k < 3; k++) drop(PK_GEM, 1 + (int)minute() / 2, t.p + V(0, .6f, 0));
        }
    }
    void blast(vec3 p, float r, float dmg, bool foes, bool mine, float push = 8, WSlot* by = 0, bool balloon = false) {
        glow(p, V(1.5f, .85f, .35f), r * 1.1f, .28f);
        puff(p, V(.40f, .36f, .38f), 5, r * .6f, r * .34f, .8f);
        sparks(p, V(1.6f, .9f, .3f), 12, r * 4.5f, .05f);
        cue(S_BOOM, p, .8f, clampf(1.5f - r * .1f, .6f, 1.4f));
        shake = tmax(shake, clampf(r * .22f - len(delta(p, me.pos)) * .03f, 0, .9f));
        if (foes) {
            int was = me.kills;
            nearMobs(p, r, [&](Mob& e, float) {
                vec3 d = delta(mid(e), p);
                d.y = tmax(d.y, .4f);
                hurt(e, dmg, norm(d), push, by);
            });
            if (balloon && (pops += me.kills - was) >= 40) chore(H_BALLOON);
        }
        if (mine) {
            vec3 d = delta(chest(), p);
            if (len(d) < r + .4f) hitMe(dmg, p, lastBlame);
        }
        breakThings(p, r);
    }
    int lastBlame = -1;

    // ---------------------------------------------------------------- moving me
    void movePlayer(const Input& in) {
        me.yaw = in.yaw;
        me.pitch = in.pitch;
        vec3 f = V(sinf(me.yaw), 0, -cosf(me.yaw)), r = V(cosf(me.yaw), 0, sinf(me.yaw)), wish = f * in.my + r * in.mx;
        if (len(wish) > 1) wish = norm(wish);
        float slow = me.slowT > 0 ? .55f : 1, top = 7.6f * st.speed * slow;
        me.slowT -= dt;
        me.iframe -= dt;
        me.hurt = tmax(0.0f, me.hurt - dt * 2.4f);
        me.land = tmax(0.0f, me.land - dt * 5);
        me.coyote = me.ground ? .13f : me.coyote - dt;
        me.dashCd -= dt;
        if (me.dashes < st.dashes && me.dashCd <= 0) {
            me.dashes++;
            me.dashCd = 1.5f;
        }
        me.hookCd -= dt;
        if (in.dash && me.dashes > 0 && me.dashT <= 0) {
            if (me.dashes == st.dashes) me.dashCd = 1.5f;
            me.dashes--;
            me.dashT = .17f;
            me.dashDir = len(wish) > .1f ? norm(wish) : f;
            me.hooked = false;
            me.slam = false;
            cueHere(S_DASH, .7f);
        }
        if (in.jump && !me.slam) {
            if (me.hooked) {
                me.hooked = false;
                me.vel.y = tmax(me.vel.y, 0.0f) + 6;
                cueHere(S_JUMP, .5f);
            } else if (me.coyote > 0 && me.vel.y < 4) {
                me.vel.y = 9.4f * sqrtf(st.jump);
                if (me.slide) me.vel += norm(V(me.vel.x, 0, me.vel.z)) * 3;
                me.ground = false;
                me.coyote = 0;
                cueHere(S_JUMP, .5f);
            } else if (me.jumps > 0) {
                me.jumps--;
                me.vel.y = 8.8f * sqrtf(st.jump);
                vec3 h = V(me.vel.x, 0, me.vel.z);
                if (len(wish) > .1f) h = wish * tmax(len(h), top);
                me.vel = V(h.x, me.vel.y, h.z);
                puff(me.pos, V(.8f, .8f, .85f), 4, 1, .3f, .3f);
                cueHere(S_JUMP, .6f, 1.25f);
            }
        }
        // the hook
        if (in.hook && !me.hooked && me.hookCd <= 0 && me.dashT <= 0) {
            Hit h;
            vec3 o = eye(), d = dirFrom(me.yaw, me.pitch);
            float reach = 40 * (1 + .2f * st.hook);
            if (land.cast(o, d, reach, h, true) && h.t > 2) {
                me.hooked = true;
                me.anchor = canon(o + d * h.t);
                me.hookT = 0;
                me.hookCd = 2.4f * (1 - .15f * st.hook);
                me.ground = false;
                me.vel.y = tmax(me.vel.y, 3.0f);
                cueHere(S_HOOK, .8f);
                sparks(me.anchor, V(1.3f, 1, .6f), 8, 5);
            }
        }
        vec3 h = V(me.vel.x, 0, me.vel.z);
        bool wasSlide = me.slide;
        me.slide = false;
        if (me.dashT > 0) {
            me.dashT -= dt;
            me.vel = me.dashDir * (25 * (.7f + .3f * st.speed));
            if (me.dashT <= 0) me.vel = me.dashDir * (top * 1.25f);
            nearMobs(chest(), 1.0f, [&](Mob& e, float) {
                if (e.touchT <= 0) {
                    e.touchT = .4f;
                    hurt(e, 8 * st.dmg, me.dashDir + V(0, .4f, 0), 13);
                }
            });
            breakThings(me.pos, .9f);
        } else if (me.hooked) {
            me.hookT += dt;
            vec3 d = delta(me.anchor, eye());
            float L = len(d);
            if (!in.hook || L < 2.4f || me.hookT > 2.2f) {
                me.hooked = false;
                me.vel.y = tmax(me.vel.y, 5.0f); // enough to get over the edge
            } else {
                vec3 u = d * (1 / L);
                me.vel += u * (85 * dt) + wish * (14 * dt);
                float along = dot(me.vel, u), max_ = 27;
                me.vel = u * tmin(along, max_) + (me.vel - u * along) * expf(-2.5f * dt);
            }
        } else if (me.ground) {
            if (in.slide && (len(h) > 5 || wasSlide)) { // slide: hills do the work
                me.slide = true;
                vec3 n = land.groundN(me.pos.x, me.pos.z);
                if (!wasSlide) h = h * 1.25f, cueHere(S_WHOOSH, .4f);
                h += V(n.x, 0, n.z) * (26 * dt);
                h = h * expf(-.55f * dt) + wish * (5 * dt);
                if (len(h) > 21) h = norm(h) * 21;
                if (len(h) < 3) me.slide = false;
            } else {
                vec3 w = wish * top;
                float k = len(w) > len(h) || dot(w, h) < 0 ? 11.0f : 9.0f;
                h = h + (w - h) * (1 - expf(-k * dt));
            }
            me.vel.x = h.x;
            me.vel.z = h.z;
        } else {
            float sp = tmax(len(h), top);
            h += wish * (34 * dt);
            if (len(h) > sp) h = norm(h) * sp;
            me.vel.x = h.x;
            me.vel.z = h.z;
            if (in.slide && !me.slam && me.pos.y - land.floorAt(me.pos) > 1.6f) {
                me.slam = true;
                me.vel = V(me.vel.x * .3f, -30, me.vel.z * .3f);
                cueHere(S_WHOOSH, .7f, .8f);
            }
        }
        if (!me.hooked && me.dashT <= 0) me.vel.y -= (me.slam ? 60 : 23) * dt;
        me.vel.y = tmax(me.vel.y, -45.0f);
        // heads are for stepping on
        if (me.vel.y < -2 && !me.ground) {
            Mob* on = 0;
            nearMobs(me.pos, .5f, [&](Mob& e, float) {
                float topY = FOES[e.kind].fly > 0 ? e.p.y + rad(e) * .5f : e.p.y + FOES[e.kind].tall * e.size * .55f;
                if (e.kind < BOSS0 && me.pos.y > topY - .25f) on = &e;
            });
            if (on && !me.slam) {
                Mob& e = *on;
                e.squash = .6f;
                hurt(e, 24 * st.dmg * (1 + .4f * pass[PS_SPRING]), V(0, -1, 0), 0);
                style(e.dead ? 2.0f : 1.0f);
                me.vel.y = 10.5f * sqrtf(st.jump);
                me.jumps = 1;
                me.iframe = tmax(me.iframe, .25f);
                if (me.dashes < st.dashes) me.dashes++;
                cueHere(S_STOMP, .8f, 1.3f);
                if (++stomps == 25) chore(H_STOMP);
            }
        }
        bool was = me.ground;
        float vy = me.vel.y;
        me.ground = false;
        int n = tmax(1, (int)ceilf(len(me.vel) * dt / .28f));
        for (int i = 0; i < n; i++) {
            me.pos += me.vel * (dt / n);
            for (int b = 0; b < 2; b++) {
                vec3 c = me.pos + V(0, b ? 1.35f : .42f, 0);
                vec3 o = c;
                land.push(c, .42f, [&](vec3 m) {
                    float into = dot(me.vel, m);
                    if (into < 0) me.vel = me.vel - m * into;
                    if (m.y > .55f && !b) me.ground = true;
                });
                me.pos += c - o;
            }
        }
        if (was && !me.ground && vy <= .1f && me.dashT <= 0 && !me.hooked) { // stay on the way down a hill
            float g = land.floorAt(me.pos);
            if (me.pos.y - g < .55f) me.pos.y = g, me.ground = true, me.vel.y = 0;
        }
        float g = land.ground(me.pos.x, me.pos.z);
        if (me.pos.y < g) me.pos.y = g, me.ground = true;
        me.pos = canon(me.pos);
        if (me.ground) {
            me.jumps = 1;
            if (!was) {
                me.land = clampf(-vy / 20, 0, 1);
                if (vy < -6) cueHere(S_LAND, clampf(-vy / 25, .2f, .8f));
                if (me.slam) {
                    float p = 1 + .4f * pass[PS_SPRING];
                    nearMobs(me.pos, 5.0f * sqrtf(p), [&](Mob& e, float) {
                        vec3 d = delta(e.p, me.pos);
                        d.y = 1;
                        hurt(e, 30 * st.dmg * p, norm(d), 12);
                        if (e.dead) style(1);
                    });
                    breakThings(me.pos, 4);
                    rings.push_back({ me.pos, .5f, 5.0f * sqrtf(p), 26, 0, true });
                    puff(me.pos, V(.6f, .56f, .5f), 9, 3, .5f);
                    cueHere(S_SLAM, 1);
                    shake = tmax(shake, .5f);
                    me.vel.y = 0;
                }
            }
            me.slam = false;
        }
        float hs = sqrtf(me.vel.x * me.vel.x + me.vel.z * me.vel.z);
        if (me.ground && !me.slide) {
            float o = me.bob;
            me.bob += hs * dt * 1.15f;
            if ((int)(o / PI) != (int)(me.bob / PI) && hs > 2) cueHere(me.pos.y - g > .5f ? S_STEP_ROOF : land.samp(land.road, me.pos.x, me.pos.z) < 4.2f ? S_STEP : S_STEP_GRASS, .26f, R(.9f, 1.1f));
        }
        if (me.pos.y - g > 20 && me.ground) chore(H_ROOF);
        float perchWas = perchT;
        perchT = me.pos.y - g > 4 ? tmin(perchT + dt, 40.0f) : tmax(0.0f, perchT - 4 * dt);
        if (perchWas <= 7 && perchT > 7 && now > 60) whisper("they have noticed that you live up here now", 3);
        // healing
        me.regenT += dt * st.regen;
        if (me.regenT >= 1 && me.hp < me.maxHp) me.hp = tmin(me.maxHp, me.hp + 1);
        if (me.regenT >= 1) me.regenT -= 1;
        // doors that want something: machines, phones, hydrants
        nearSpot = -1;
        for (size_t i = 0; i < spots.size(); i++) {
            Spot& s = spots[i];
            s.t += dt;
            vec3 d = delta(s.p, me.pos);
            float L = sqrtf(d.x * d.x + d.z * d.z);
            if (s.kind == SP_TRAMP) {
                float up = me.pos.y - s.p.y;
                if (L < 1.4f && up < .60f && up > -.4f && me.vel.y < 4) {
                    me.vel.y = 15.5f * sqrtf(st.jump);
                    me.pos.y = s.p.y + .62f;
                    me.ground = me.slam = me.slide = false;
                    me.jumps = 1;
                    s.t = 0;
                    cueHere(S_BOING, .8f, R(.95f, 1.05f));
                }
                if (L < 45) // it works for everybody
                    nearMobs(s.p + V(0, .5f, 0), .9f, [&](Mob& e, float) {
                        if (e.kind >= BOSS0 || FOES[e.kind].fly > 0 || e.up || R() > .05f) return;
                        e.up = true;
                        e.v = V(R(-3, 3), R(10, 14), R(-3, 3));
                        e.squash = -.4f;
                        s.t = 0;
                        cue(S_BOING, s.p, .7f, R(1.1f, 1.5f));
                    });
                continue;
            }
            if (s.kind == SP_HYDRANT) {
                if (s.state == 0 && L < 1.1f && fabsf(d.y) < 1.5f && (me.dashT > 0 || me.slide || me.slam)) burst(s);
                if (s.state == 1) {
                    if (L < 1.0f && me.pos.y - s.p.y < 3 && me.pos.y - s.p.y > -1) {
                        me.vel.y = 17.5f;
                        me.ground = false;
                        me.jumps = 1;
                        cueHere(S_GEYSER, .6f, 1.2f);
                    }
                    if (s.t > 14) s.state = 2;
                }
                continue;
            }
            if (L < 2.1f && fabsf(d.y) < 2 && ((s.kind == SP_VEND && s.state > 0) || (s.kind == SP_PHONE && s.state == 0 && dare < 0))) nearSpot = (int)i;
        }
        if (in.use && nearSpot >= 0) useSpot(spots[nearSpot]);
    }
    int nearSpot = -1;
    void burst(Spot& s) {
        s.state = 1;
        s.t = 0;
        land.things[s.thing].gone = true;
        bits(s.p + V(0, .5f, 0), V(.8f, .3f, .24f), 10, 6);
        cue(S_GEYSER, s.p, 1);
        nearMobs(s.p, 3, [&](Mob& e, float) { hurt(e, 15 * st.dmg, V(0, 1, 0), 14); });
    }
    int vendPrice() const { return 25 + 5 * (int)minute(); }
    void useSpot(Spot& s) {
        if (s.kind == SP_VEND) {
            int p = vendPrice();
            if (me.coins < p) {
                whisper("not enough coins");
                cueHere(S_NO, .6f);
                return;
            }
            me.coins -= p;
            s.state--;
            cueHere(S_BUY, .8f);
            float q = R();
            vec3 o = s.p + dirFrom(s.yaw, 0) * .9f + V(0, .6f, 0);
            if (q < .40f || me.hp < me.maxHp * .4f)
                drop(PK_BURGER, 0, o);
            else if (q < .70f)
                drop(PK_BOX, 1, o);
            else if (q < .85f)
                drop(PK_MAGNET, 0, o);
            else {
                rerolls += 2;
                whisper("two rerolls fell out");
            }
        } else {
            s.state = 1;
            dare = RI(3);
            dareHave = 0;
            const int dm = tmin(20, (int)minute());
            dareNeed = dare == 0 ? 25 + 4 * dm : dare == 1 ? 1 : 20 + 3 * dm;
            dareT = dare == 1 ? 25.0f : 30.0f;
            dareP = s.p;
            static const char* SAY[3] = { "\"STOP %d OF THEM. THIRTY SECONDS.\"", "\"DO NOT LET THEM TOUCH YOU. TWENTY-FIVE SECONDS.\"", "\"PICK UP %d GEMS. THIRTY SECONDS.\"" };
            char b[96];
            snprintf(b, sizeof b, SAY[dare], dareNeed);
            tell(b, 4);
            cueHere(S_PICK, .8f, .8f);
            for (int i = 0; i < tmin(22, 6 + (int)minute()); i++) arrive(waveNow().kinds[0]);
        }
    }
    void endDare(bool ok) {
        if (dare < 0) return;
        dare = -1;
        for (Spot& s : spots)
            if (s.kind == SP_PHONE && s.state == 1) s.state = 2;
        if (ok) {
            tell("\"NOT BAD.\"", 3);
            drop(PK_BOX, 1, me.pos + dirFrom(me.yaw, 0) * 2 + V(0, 1, 0));
            cueHere(S_LEVEL, .8f);
            if (++dares == 3) chore(H_PHONE);
        } else {
            tell("\"CLICK.\"", 2.5f);
            cueHere(S_NO, .8f);
        }
    }

    // ---------------------------------------------------------------- the gun I fire myself
    vec3 handDir() const { return dirFrom(me.yaw, clampf(me.pitch + hand.punch, -1.55f, 1.55f)); }
    vec3 handMuzzle() const {
        vec3 f = handDir(), r = V(cosf(me.yaw), 0, sinf(me.yaw)), u = cross(r, f);
        float z = 1 - hand.zoom;
        return eye() + r * (.20f * z) - u * (.05f + .10f * z) + f * .85f;
    }
    float handDmg() const { return ARMS[hand.at].dmg * st.dmg * (1 + .08f * meta->perk[K_HAND]) * (1 + .15f * over[OV_HAND]) * (1 + .03f * (me.level - 1)) * (1 + .0015f * hand.kills) * (hand.good > 0 ? 1.25f : 1); }
    // The part of each of them that does not like being shot, and how big it is.
    static vec3 weakAt(const Mob& e, float& r) {
        const float s = e.size;
        vec3 f = dirFrom(e.yaw, 0);
        r = .17f * s + .06f;
        switch (e.kind) {
        case E_BOOKBAT:
        case E_BROLLY:
        case E_BOOMLOON: r = rad(e) * .5f; return e.p;
        case E_LAMPER: r = .50f * s; return e.p + f * (.9f * s) + V(0, 4.1f * s, 0);
        case E_TV: r = .30f * s; return e.p + f * (.30f * s) + V(0, .80f * s, 0);
        case E_WASHER: r = .34f * s; return e.p + f * (.50f * s) + V(0, .70f * s, 0);
        case E_TROLLEY: r = .25f * s; return e.p + V(0, 1.0f * s, 0);
        case E_SOCK: r = .15f * s + .04f; return e.p + f * (.25f * s) + V(0, .14f * s, 0);
        case E_HOSER: r = .20f * s; return e.p + f * (.42f * s) + V(0, (.30f + .62f * e.act) * s, 0);
        case E_SLOUCH: r = .40f * s; return e.p - f * (.50f * s) + V(0, .92f * s, 0); // the springs, in its back
        case E_SAUCER: r = .33f * s; return e.p + V(0, .08f * s, 0);
        case E_FIXIT: r = .26f * s; return e.p + f * (.20f * s) + V(0, .46f * s, 0);
        case E_MIMIC: r = .24f * s; return e.p + V(0, (e.alt ? .3f : .95f) * s, 0);
        case E_IRON: r = .17f * s; return e.p + f * (.25f * s) + V(0, .27f * s, 0);
        case E_FRIDGE:
            if (e.tip > .5f) { r = 1.0f * s; return e.p + f * (2.2f * s) + V(0, 1.6f * s, 0); } // on its face: the back of it
            if (e.act > .5f) { r = .85f * s; return e.p + f * (.6f * s) + V(0, 1.8f * s, 0); }  // the door is open
            r = .50f * s;
            return e.p + f * (.9f * s) + V(0, 3.8f * s, 0);
        case E_TRAIN: r = .62f * s; return e.p + f * (1.5f * s) + V(0, 1.6f * s, 0);
        case E_PIANO: r = .75f * s; return e.p + f * (1.2f * s) + V(0, 2.3f * s, 0);
        case E_CHAND: r = .45f * s; return e.p + f * (.15f * s) - V(0, .35f * s, 0);
        case E_VAN: r = .75f * s; return e.p - f * (.5f * s) + V(0, 3.5f * s, 0);
        case E_CLOCK: r = .70f * s; return e.p + f * (.5f * s) + V(0, 4.2f * s, 0);
        case E_KING: r = .24f * s; return e.p + V(0, 1.12f * s, 0);
        case E_HOUSE: r = 2.0f * s; return e.p + f * (3.6f * s) + V(0, 5.6f * s, 0);
        }
        return e.p + V(0, FOES[e.kind].tall * s * .82f, 0);
    }
    struct Struck {
        float t;
        int i;
        bool weak;
    };
    std::vector<Struck> struck;
    void trace(vec3 o, vec3 d, float range, float slack) { // everybody on a line, nearest first. slack: nobody should miss by a hair
        struck.clear();
        for (size_t i = 0; i < mobs.size(); i++) {
            const Mob& e = mobs[i];
            if (e.dead) continue;
            vec3 c = delta(mid(e), o);
            float al = dot(c, d), B = FOES[e.kind].tall * e.size * .6f + rad(e) + (e.kind == E_TRAIN ? 14.0f : 1.2f);
            if (al < -B || al > range + B || len(c - d * al) > B) continue;
            float wr, t = tmax(0.0f, al - B), hit = -1;
            vec3 w = delta(weakAt(e, wr), o);
            float wa = dot(w, d);
            bool weak = wa > 0 && wa < range + wr && len(w - d * wa) < wr + slack * .5f + .003f * wa;
            if (e.kind == E_SLOUCH && dot(d, dirFrom(e.yaw, 0)) < .1f) weak = false; // not through the cushions
            for (int k = 0; k < 28 && t < tmin(range, al + B); k++) {
                float g = gap(e, o + d * t) - slack - .006f * t;
                if (g < .01f) {
                    hit = t;
                    break;
                }
                t += tmax(g, .04f);
            }
            if (hit < 0 && weak) hit = tmax(0.0f, wa - wr);
            if (hit >= 0) struck.push_back({ hit, (int)i, weak });
        }
        std::sort(struck.begin(), struck.end(), [](const Struck& a, const Struck& b) { return a.t < b.t; });
    }
    void style(float n) {
        Hand& h = hand;
        if (h.frenzy > 0) return;
        h.style += n;
        h.styleT = 3.6f;
        int r = rankOf();
        if (r <= h.rank) return;
        h.rank = r;
        h.sayT = 1.3f;
        if (r < RANKS) {
            cueHere(S_PICK, .6f, 1 + .14f * r);
            return;
        }
        h.frenzy = 9;
        h.style = 0;
        h.load = 0;
        for (int i = 0; i < AR_COUNT; i++) h.mag[i] = ARMS[i].mag;
        tell(RANK_SAY[RANKS], 3);
        whisper("shoot faster, never reload, gems count double", 4);
        cueHere(S_EVOLVE, 1, 1.25f);
        chore(H_ZONK);
    }
    float rankNeed(int r) const { return RANK_AT[r] * (1 + .22f * minute()); }
    int rankOf() const {
        int r = 0;
        while (r < RANKS && hand.style >= rankNeed(r)) r++;
        return r;
    }
    void handHurt(Mob& e, float d, bool weak, vec3 push, float k) {
        if (e.dead) return;
        hitWeak = weak;
        hurt(e, d * (weak ? WEAK_MUL : 1), push, k, &handW);
        hitWeak = false;
        hand.hit = 1;
        hand.hitKind = e.dead ? 2 : weak ? 1 : 0;
        if (!weak) return;
        cueHere(S_PING, .4f, R(.95f, 1.1f));
        sparks(mid(e), V(1.5f, .5f, .3f), 4, 6);
        if (++hand.weak == 60) chore(H_WEAK);
    }
    void soot(int i, float k) {
        Thing& t = land.things[i];
        sooty.push_back({ i, t.tint });
        t.tint = t.tint * k;
    }
    void hitToy(Toy& t, vec3 v, bool aimed_) {
        t.hit = true;
        t.v = v;
        if (aimed_) style(1);
        if (t.kind == TY_DUCK) {
            int pay = (int)(12 * st.greed);
            ducks++;
            me.coins += pay;
            char b[64];
            snprintf(b, sizeof b, "duck %d of %d  +%d", ducks, ducksAll, pay);
            whisper(b, 3);
            cueHere(S_QUACK, .9f);
            cueHere(S_COIN, .5f);
            sparks(t.p, V(1.4f, 1.1f, .3f), 12, 5);
            if (ducks == 8) chore(H_DUCKS);
            if (ducks == ducksAll) {
                tell("THAT WAS ALL OF THEM", 4);
                drop(PK_BOX, 3, me.pos + dirFrom(me.yaw, 0) * 2 + V(0, 1, 0));
            }
            return;
        }
        me.coins++;
        if (t.kind == TY_BOTTLE) {
            cue(S_GLASS, t.p, .8f, R(.9f, 1.2f));
            for (int k = 0; k < 10 && parts.size() < 900; k++) bits(t.p + V(0, .1f, 0), V(.30f, .75f, .42f), 1, 4, .035f);
            t.age = 9;
        } else
            cue(S_TINK, t.p, 1, R(.45f, .6f));
        if (t.stand >= 0 && --stands[t.stand].left == 0) {
            whisper("a clean plank", 2.5f);
            for (int k = 0; k < 6; k++) drop(PK_COIN, 1, stands[t.stand].p + V(0, 1.2f, 0));
            drop(minute() < 2 || R() < .5f ? PK_BURGER : PK_MAGNET, 0, stands[t.stand].p + V(0, 1.2f, 0));
            cueHere(S_LEVEL, .6f, 1.2f);
        }
    }
    void shootThings(vec3 o, vec3 d, float end) { // whatever a shot passes that is not alive
        auto off = [&](vec3 p, float& t) {
            vec3 q = delta(p, o);
            t = clampf(dot(q, d), 0, end);
            return len(q - d * t);
        };
        float t;
        for (size_t i = 0; i < toys.size(); i++)
            if (!toys[i].hit && off(toys[i].p + V(0, toys[i].kind == TY_DUCK ? .15f : .08f, 0), t) < (toys[i].kind == TY_DUCK ? .22f : .12f) + .004f * t) hitToy(toys[i], d * R(5, 9) + V(R(-1, 1), R(3, 5), R(-1, 1)), true);
        for (int i : smash) {
            Thing& q = land.things[i];
            if (!q.gone && off(q.p + V(q.mesh == M_DRUMS ? .3f * cosf(q.yaw) : 0, .55f, 0), t) < (q.mesh == M_DRUMS ? .70f : q.mesh == M_CONES ? .75f : .50f)) smashOne(q);
        }
        for (Spot& s : spots)
            if (s.kind == SP_HYDRANT && s.state == 0 && off(s.p + V(0, .4f, 0), t) < .32f) burst(s);
        for (size_t i = 0; i < land.lamps.size(); i++)
            if (land.lamps[i].y > -400 && off(land.lamps[i] + V(0, .02f, 0), t) < .20f) lampOut((int)i);
    }
    void lampOut(int i) { // the wire comes down with it
        vec3 p = land.lamps[i], g = V(p.x, land.ground(p.x, p.z), p.z);
        land.lamps[i].y = -500;
        for (size_t k = 0; k < land.things.size(); k++)
            if (land.things[k].mesh == M_LAMP && len(delta(V(p.x, land.things[k].p.y, p.z), land.things[k].p)) < 1.3f) {
                soot((int)k, .10f);
                break;
            }
        cue(S_GLASS, p, .8f, .8f);
        cue(S_ZAP, p, 1, .8f);
        sparks(p, V(1.5f, 1.1f, .5f), 26, 7);
        for (int k = 0; k < 2; k++) bolt(p, g, V(.7f, .8f, 1.5f), .08f, .35f);
        glow(g + V(0, .4f, 0), V(.6f, .7f, 1.4f), 3.2f, .35f);
        style(1);
        nearMobs(g + V(0, .5f, 0), 4.5f, [&](Mob& e, float) {
            if (e.kind < BOSS0) e.stun = tmax(e.stun, 2.0f);
            hurt(e, (26 + 7 * minute()) * st.dmg, V(0, 1, 0), 2, &handW);
        });
    }
    void alarmAt(vec3 p) { // did that hit a car?
        const Shape* car = 0;
        land.near_(p, .4f, [&](const Shape& s) {
            vec3 n;
            if (s.tag == TAG_CAR && Land::dist(s, delta(p, s.c), n) < .25f) car = &s;
        });
        if (!car || alarms.size() > 2) return;
        for (size_t i = 0; i < land.things.size(); i++) {
            const Thing& t = land.things[i];
            if ((t.mesh != M_CAR && t.mesh != M_VAN) || t.gone || len(delta(V(t.p.x, car->c.y, t.p.z), car->c)) > .6f) continue;
            for (const Alarm& a : alarms)
                if (a.thing == (int)i) return;
            for (const auto& q : sooty)
                if (q.first == (int)i) return; // that one is done
            alarms.push_back({ t.p, 0, t.yaw, (int)i });
            whisper("everybody heard that. stand back", 3);
            return;
        }
    }
    void shellOut(float size) {
        if (shells.size() > 70) shells.erase(shells.begin());
        vec3 f = dirFrom(me.yaw, me.pitch), r = V(cosf(me.yaw), 0, sinf(me.yaw));
        shells.push_back({ canon(eye() + r * .24f + f * .55f - V(0, .14f, 0)), me.vel * .8f + r * R(1.6f, 2.6f) + V(0, R(1.6f, 2.6f), 0) - f * R(0, .6f), 0, R(0, 6), R(0, 6), size, false });
    }
    void shootHand() {
        Hand& h = hand;
        const ADef& a = ARMS[h.at];
        vec3 o = eye(), d = handDir(), mz = handMuzzle();
        float sp = a.spread * (1 + 1.6f * h.bloom) * (h.zoom > .6f ? .35f : 1) * (1 + .05f * tmin(len(me.vel), 14.0f));
        d = norm(d + V(R(-1, 1), R(-1, 1), R(-1, 1)) * sp);
        Hit w;
        bool wall = land.cast(o, d, a.range, w);
        float end = wall ? w.t : a.range, dmg = handDmg();
        trace(o, d, end, h.at == AR_RIFLE ? .10f : .14f);
        const std::vector<Struck> all = struck;
        int n = 0;
        for (const Struck& s : all) {
            if (n > a.pierce) break;
            Mob& e = mobs[s.i];
            handHurt(e, dmg * powf(.88f, (float)n), s.weak, d + V(0, .15f, 0), a.push);
            sparks(o + d * s.t, V(1.3f, 1, .6f), 3, 5);
            if (n++ == a.pierce || (e.kind >= BOSS0 && h.at != AR_RIFLE)) end = s.t, wall = false;
            if (!wall && end == s.t) break;
        }
        shootThings(o, d, end);
        if (wall) {
            vec3 p = canon(o + d * end);
            if (holes.size() > 80) holes.erase(holes.begin());
            holes.push_back({ p + w.n * .012f, w.n, 0 });
            sparks(p, V(1.2f, .95f, .6f), h.at == AR_MP9 ? 3 : 6, 5, .022f);
            puff(p + w.n * .1f, V(.55f, .52f, .48f), 1, .8f, h.at == AR_RIFLE ? .32f : .18f, .45f);
            if (R() < .5f) cue(S_RICO, p, .5f, R(.8f, 1.3f));
            alarmAt(p);
        }
        if (trails.size() < 120) trails.push_back({ canon(mz), canon(o + d * end), h.frenzy > 0 ? V(1.6f, .5f, .9f) : V(1.4f, .95f, .45f), 0, h.at == AR_RIFLE ? .16f : .07f, h.at == AR_RIFLE ? .022f : .011f, false });
        h.kick = 1;
        h.punch += a.punch * (h.zoom > .6f ? .5f : 1);
        h.bloom = tmin(1.0f, h.bloom + (h.at == AR_MP9 ? .12f : .5f));
        h.flash = 1;
        bang = 1;
        shake = tmax(shake, h.at == AR_RIFLE ? .30f : h.at == AR_REVOLVER ? .16f : .07f);
        cueHere(a.snd, h.at == AR_MP9 ? .75f : 1, R(.95f, 1.05f));
        if (h.at == AR_MP9) shellOut(1);
        if (h.at == AR_RIFLE) {
            h.bolt = .62f;
            me.vel -= V(d.x, 0, d.z) * 2.2f;
            if (!me.ground) me.vel.y += -d.y * 5; // a very small rocket jump
        }
        if (h.at == AR_REVOLVER) h.spin += PI / 3;
        if (shoutT <= 0 && R() < .16f) {
            shoutT = R(14, 26);
            shout(SHOUT_LOUD[RI(sizeof SHOUT_LOUD / sizeof SHOUT_LOUD[0])]);
        }
    }
    void shout(const char* s) {
        for (int k = 0; k < 14; k++) {
            Hit h;
            vec3 o = eye(), d = dirFrom(me.yaw + R(-.6f, .6f), R(.03f, .40f));
            if (!land.cast(o, d, 48, h) || h.t < 8 || fabsf(h.n.y) > .3f) continue;
            shouts.push_back({ canon(o + d * (h.t - .4f)), s, 0 });
            return;
        }
    }
    void handGun(const Input& in) {
        Hand& h = hand;
        h.cd -= dt;
        h.swap = tmax(0.0f, h.swap - dt);
        h.kick = tmax(0.0f, h.kick - dt * (h.at == AR_MP9 ? 13.0f : h.at == AR_RIFLE ? 3.2f : 5.0f));
        h.punch *= expf(-(h.at == AR_MP9 ? 7.0f : 8.0f) * dt);
        h.flash = tmax(0.0f, h.flash - dt * 18);
        h.hit = tmax(0.0f, h.hit - dt * 5);
        h.bloom = tmax(0.0f, h.bloom - dt * 2.2f);
        h.want = in.trigger ? .16f : h.want - dt;
        h.good -= dt;
        h.sayT -= dt;
        h.frenzy -= dt;
        h.zoom = approach(h.zoom, in.aim && h.load <= 0 && h.swap <= 0 ? 1.0f : 0.0f, dt * 7);
        if ((h.styleT -= dt) <= 0 && h.style > 0) h.style = tmax(0.0f, h.style - dt * (5 + h.style * .35f)), h.rank = tmin(h.rank, rankOf());
        if (h.frenzy > 0) h.rank = 0;
        if (!h.sent && h.have < AR_COUNT && h.step >= ARMS[h.have - 1].need) sendCase();
        // another one of them
        int to = in.pick ? in.pick - 1 : in.wheel ? (h.at + in.wheel + h.have * 8) % h.have : h.at;
        if (to != h.at && to < h.have) {
            h.at = to;
            h.swap = .30f;
            h.load = h.draw = h.zoom = h.bolt = 0;
            h.back = false;
            cueHere(S_CLICK, .5f, .8f);
        }
        const ADef& a = ARMS[h.at];
        const bool mad = h.frenzy > 0;
        // under the crosshair
        {
            Hit w;
            vec3 o = eye(), d = handDir();
            float end = land.cast(o, d, a.range, w) ? w.t : a.range;
            trace(o, d, end, .12f);
            h.aim = struck.empty() ? 0 : struck[0].weak ? 2 : 1;
        }
        if (h.at == AR_SLING) {
            if (in.fire && h.cd <= 0 && h.swap <= 0) {
                if (h.draw == 0) cueHere(S_STRETCH, .4f, mad ? 1.6f : 1.0f);
                h.draw = tmin(1.0f, h.draw + dt / (mad ? .20f : .46f));
                h.back = true;
            }
            if (h.back && (!in.fire || (mad && h.draw >= 1))) { // let go
                h.back = false;
                float k = .25f + .75f * h.draw * h.draw;
                bool full = h.draw > .97f;
                vec3 o = eye(), d = handDir();
                for (int q = 0; q < (mad ? 3 : 1); q++) {
                    float a0 = q ? (q == 1 ? -.06f : .06f) : 0;
                    vec3 e = rotAxis(d, V(0, 1, 0), a0);
                    shoot(SH_PEBBLE, canon(o + e * .5f - V(0, .04f, 0)), e * (24 + 52 * h.draw) + V(0, .7f, 0), handDmg() * k, .22f, 3, full, false).cd = 2;
                }
                cueHere(S_TWANG, .5f + .4f * k, 1.25f - .3f * h.draw);
                h.kick = k;
                h.draw = 0;
                h.cd = a.gap;
            }
            return;
        }
        if (h.bolt > 0) {
            float was = h.bolt;
            h.bolt -= dt;
            if (was > .40f && h.bolt <= .40f) shellOut(1.7f), cueHere(S_BOLT, .55f);
        }
        if (h.load > 0) {
            h.load -= dt;
            float u = 1 - h.load / h.loadT;
            // the trigger does it too, but a finger that is still hammering away after the last round does not count yet
            const bool pulled = in.trigger && u > .30f;
            bool byTrigger = false;
            if (((in.load && u > .10f) || pulled) && !h.tried) {
                h.tried = true;
                byTrigger = pulled;
                h.want = 0; // that was for the reload, not for a shot
                if (u >= SWEET0 && u <= SWEET1) {
                    h.load = 0;
                    h.good = 5;
                    h.sayT = 0;
                    cueHere(S_PING, .7f, 1.3f);
                    style(1);
                } else {
                    h.load += .35f;
                    h.loadT += .35f;
                    cueHere(S_NO, .6f);
                }
            }
            if (h.load <= 0) {
                h.load = 0;
                h.mag[h.at] = a.mag;
                h.cd = byTrigger ? .22f : .06f; // time to let go again, so a tap only loads. keep holding and it fires
                cueHere(S_LOAD, .8f, 1.15f);
            }
            return;
        }
        if (h.mag[h.at] <= 0 || (in.load && h.mag[h.at] < a.mag)) {
            if (h.cd <= 0 && h.swap <= 0) {
                h.load = h.loadT = a.load * (1 - .10f * meta->perk[K_LOAD]) * (.6f + .4f * st.cd);
                h.tried = false;
                h.bolt = 0;
                cueHere(S_CLICK, .7f);
                if (h.at == AR_REVOLVER)
                    for (int k = h.mag[h.at]; k < 6; k++) shellOut(1.3f);
            }
            return;
        }
        if ((in.fire || h.want > 0) && h.cd <= 0 && h.swap <= 0) {
            h.want = 0;
            h.cd = tmax(h.cd, -dt) + a.gap * (mad ? .55f : 1);
            if (!mad) h.mag[h.at]--;
            shootHand();
        }
    }
    void sendCase() {
        vec3 p;
        if (!spawnSpot(p, 11, 20)) return;
        hand.sent = true;
        picks.push_back({ PK_CASE, 1, canon(p + V(0, 17, 0)), V(0, -3.6f, 0), 0, false, false });
        tell("SPECIAL DELIVERY", 3.5f);
        whisper("something is coming down on a balloon", 4);
        cueHere(S_CHEST, .6f, 1.1f);
    }
    // ---------------------------------------------------------------- the street has a life of its own
    void street() {
        shoutT -= dt;
        skyFlash = tmax(0.0f, skyFlash - dt * 3.5f);
        if ((idleT -= dt) <= 0) {
            idleT = R(28, 55);
            if (shoutT <= 0) shout(SHOUT_IDLE[RI(sizeof SHOUT_IDLE / sizeof SHOUT_IDLE[0])]);
        }
        for (size_t i = 0; i < alarms.size(); i++) {
            Alarm& a = alarms[i];
            float was = a.t;
            a.t += dt;
            if (fmodf(a.t, .5f) < dt) cue(S_ALARM, a.p, .8f, fmodf(a.t, 1.0f) < .5f ? 1.0f : .8f);
            if (was < 5.2f && a.t >= 5.2f) zones.push_back({ ZN_BLAST, a.p, 6.5f, 0, 1.3f, 0, 24, 0, .3f, true, true });
            if (a.t < 6.5f) continue;
            soot(a.thing, .14f);
            bits(a.p + V(0, 1, 0), V(.25f, .25f, .28f), 26, 12, .16f);
            alarms.erase(alarms.begin() + i);
            i--;
        }
        if (rain > .5f && (boltT -= dt) <= 0) {
            boltT = R(8, 17);
            Mob* t = 0;
            for (int k = 0; k < 12 && !mobs.empty(); k++) {
                Mob& e = mobs[RI((int)mobs.size())];
                float L = len(delta(e.p, me.pos));
                if (!e.dead && e.kind < BOSS0 && L > 8 && L < 42) t = &e;
            }
            vec3 p = t ? t->p : canon(me.pos + dirFrom(me.yaw + R(-.8f, .8f), 0) * R(25, 45));
            p.y = land.ground(p.x, p.z);
            vec3 top = p + V(R(-9, 9), 52, R(-9, 9));
            for (int k = 0; k < 3; k++) trails.push_back({ top, p, V(.8f, .9f, 1.7f), 0, .32f, .16f, true });
            skyFlash = 1;
            glow(p + V(0, 1, 0), V(1.0f, 1.2f, 1.8f), 5, .3f);
            blast(p + V(0, .4f, 0), 3.4f, (70 + 18 * minute()) * st.dmg, true, false, 12);
            cueHere(S_BOOM, .8f, .55f);
        }
    }

    // ---------------------------------------------------------------- weapons
    vec3 muzzle(int slot) const { // where in the world it hovers. scene.h draws it in the same place
        vec3 f = dirFrom(me.yaw, me.pitch), r = V(cosf(me.yaw), 0, sinf(me.yaw)), u = cross(r, f);
        vec3 o = slotAt(slot);
        return eye() + r * o.x + u * o.y - f * o.z;
    }
    static vec3 slotAt(int i) {
        static const vec3 S[SLOTS] = { { -.38f, -.31f, -.76f }, { .68f, -.30f, -.95f }, { -.66f, -.24f, -.92f }, { .92f, -.18f, -1.06f }, { -.90f, -.12f, -1.05f }, { 1.02f, .06f, -1.14f } }; // the middle right belongs to the gun
        return S[i];
    }
    Shot& shoot(int kind, vec3 p, vec3 v, float dmg, float r, float life, int pierce, bool evo) {
        Shot s = {};
        s.kind = kind;
        s.p = p;
        s.v = v;
        s.dmg = dmg;
        s.r = r;
        s.life = life;
        s.pierce = pierce;
        s.evo = evo;
        s.spin = R(0, 6);
        shots.push_back(s);
        return shots.back();
    }
    vec3 lookPoint(float d) {
        Hit h;
        vec3 o = eye(), f = dirFrom(me.yaw, me.pitch);
        return o + f * (land.cast(o, f, d, h) ? h.t : d);
    }
    void bolt(vec3 a, vec3 b, vec3 col, float w, float life) {
        if (trails.size() < 120) trails.push_back({ a, b, col, 0, life, w, true });
    }
    void fireAll() {
        for (size_t i = 0; i < guns.size(); i++) {
            WSlot& g = guns[i];
            WS w = stat(g);
            g.kick = tmax(0.0f, g.kick - dt * 5);
            g.spin += dt * 3.4f * w.speed;
            g.cd -= dt;
            if (g.id == WP_RECORD) {
                g.active -= dt;
                if (g.cd <= 0 && g.active <= 0) {
                    g.active = w.dur;
                    g.cd = w.dur + w.cd * .5f;
                    g.kick = 1;
                    cueHere(S_RECORD, .5f);
                }
                if (g.active > 0 || g.evo) {
                    for (int ring = 0; ring < 1 + g.evo; ring++)
                        for (int k = 0; k < w.n; k++) {
                            vec3 c = recordAt(g, w, k, ring);
                            nearMobs(c, .75f * w.area, [&](Mob& e, float) {
                                if (e.recT > 0) return;
                                e.recT = .33f;
                                vec3 d = delta(e.p, me.pos);
                                d.y = .3f;
                                hurt(e, w.dmg, norm(d), 7, &g);
                                sparks(c, V(1.2f, .8f, .4f), 2, 4);
                            });
                        }
                }
                continue;
            }
            if (g.cd > 0) continue;
            vec3 m = muzzle((int)i), look = dirFrom(me.yaw, me.pitch);
            bool any = !mobs.empty();
            switch (g.id) {
            case WP_NAILER: {
                Mob* t = aimed(55, .972f);
                if (!t) t = nearest(chest(), 13);
                vec3 to = t ? eye() + delta(mid(*t), eye()) + t->v * (len(delta(t->p, me.pos)) / w.speed * .7f) : lookPoint(60);
                g.cd = w.cd;
                for (int k = 0; k < w.n; k++) {
                    vec3 d = norm(norm(to - m) + V(R(-1, 1), R(-.6f, .6f), R(-1, 1)) * (w.n > 1 ? .035f : .004f));
                    shoot(SH_NAIL, m, d * w.speed, w.dmg, .16f, w.dur, w.pierce, g.evo);
                }
                g.kick = 1;
                glow(m + look * .3f, V(1, .8f, .4f), .3f, .06f);
                cueHere(S_NAIL, .32f, R(.92f, 1.1f));
                break;
            }
            case WP_PLATES: {
                if (!any) break;
                g.cd = w.cd;
                Mob* t = aimed(30, .5f);
                float yaw = t ? yawOf(delta(mid(*t), m)) : me.yaw, p = t ? pitchOf(delta(mid(*t), m)) : me.pitch * .5f, fan = tmin(2.4f, .20f * w.n);
                for (int k = 0; k < w.n; k++) {
                    float a = yaw + (w.n > 1 ? (k / (w.n - 1.0f) - .5f) * fan : 0);
                    shoot(SH_PLATE, m, dirFrom(a, p) * w.speed, w.dmg, .32f * w.area, w.dur, w.pierce, g.evo);
                }
                g.kick = 1;
                cueHere(S_PLATE, .6f);
                break;
            }
            case WP_ZAPPER: {
                Mob* t = aimed(26 * w.area, .8f);
                if (!t) t = nearest(chest(), 17 * w.area);
                if (!t) {
                    g.cd = .2f;
                    break;
                }
                g.cd = w.cd;
                g.kick = 1;
                vec3 from = m;
                int seen[48], ns = 0;
                for (int k = 0; k < w.n && t && ns < 47; k++) {
                    vec3 to = mid(*t);
                    bolt(from, from + delta(to, from), V(.75f, .55f, 1.4f), .07f, .22f);
                    glow(to, V(.6f, .4f, 1.2f), .9f, .15f);
                    seen[ns++] = t->id;
                    if (g.evo && t->kind < BOSS0) t->stun = tmax(t->stun, .8f);
                    hurt(*t, w.dmg * (g.evo ? 1 : powf(.92f, (float)k)), norm(delta(to, from)), 2, &g);
                    from = to;
                    t = nearest(from, 9 * w.area, seen, ns);
                }
                cueHere(S_ZAP, .6f, R(.9f, 1.1f));
                break;
            }
            case WP_BOWL: {
                if (!any) break;
                g.cd = w.cd;
                g.kick = 1;
                for (int k = 0; k < w.n; k++) {
                    float a = me.yaw + (k ? ((k & 1) ? 1 : -1) * .30f * ((k + 1) / 2) : 0);
                    shoot(SH_BALL, me.pos + V(sinf(a), .8f, -cosf(a)) * 1.2f, V(sinf(a), 0, -cosf(a)) * w.speed, w.dmg, tmin(1.05f, .5f * w.area), w.dur, 999, g.evo);
                }
                cueHere(S_BOWL, .8f);
                break;
            }
            case WP_ROCKET: {
                if (!any) break;
                g.cd = w.cd;
                g.kick = 1;
                for (int k = 0; k < w.n; k++) shoot(SH_ROCKET, m, V(R(-5, 5), 15 + R(0, 4), R(-5, 5)) + look * 6, w.dmg, 3.1f * w.area, 3, 0, g.evo).cd = R(.28f, .5f) + k * .06f;
                cueHere(S_ROCKET, .7f, R(.9f, 1.1f));
                break;
            }
            case WP_FLAMINGO: {
                if (!any) break;
                g.cd = w.cd;
                g.kick = 1;
                for (int k = 0; k < w.n; k++) {
                    float a = me.yaw + k * 2.4f, q = 2.2f + k * .4f;
                    Bird b = { canon(me.pos + V(sinf(a) * q, 1, -cosf(a) * q)), V(0, 4, 0), w.dur, R(0, .4f), 0, a, w.dmg, 1.7f * w.area, g.evo };
                    birds.push_back(b);
                }
                cueHere(S_PECK, .5f, .7f);
                break;
            }
            case WP_BOOMBOX: {
                g.cd = w.cd;
                g.kick = 1;
                for (int k = 0; k < 1 + g.evo; k++) pulses.push_back({ -k * 4.0f, 6.0f * w.area, w.dmg * (g.evo ? 2.0f : 1.0f), nextPulse++, me.pos });
                cueHere(S_THUMP, .7f);
                break;
            }
            case WP_PAINT: {
                if (!any) break;
                g.cd = w.cd;
                g.kick = 1;
                for (int k = 0; k < w.n; k++) {
                    Mob* t = 0;
                    if (k == 0) t = aimed(24, .85f);
                    for (int q = 0; q < 6 && !t; q++) {
                        Mob& e = mobs[RI((int)mobs.size())];
                        if (!e.dead && len(delta(e.p, me.pos)) < 18) t = &e;
                    }
                    vec3 to = t ? me.pos + delta(t->p, me.pos) : me.pos + dirFrom(me.yaw + R(-1, 1), 0) * R(5, 11);
                    to.y = land.ground(to.x, to.z);
                    float T = clampf(len(delta(to, m)) / w.speed, .4f, 1.4f);
                    vec3 v = (m + delta(to, m) - m) * (1 / T);
                    v.y += .5f * 18 * T;
                    shoot(SH_PAINT, m, v, w.dmg, 2.4f * w.area, 4, 0, g.evo).cd = w.dur;
                }
                cueHere(S_WHOOSH, .5f);
                break;
            }
            case WP_BEES: {
                g.cd = w.cd;
                int have = 0;
                for (const Shot& s : shots) have += s.kind == SH_BEE;
                if (have > 44 || !any) break;
                g.kick = 1;
                for (int k = 0; k < w.n; k++) shoot(SH_BEE, m, V(R(-1, 1), R(.2f, 1), R(-1, 1)) * 7 + look * 5, w.dmg, w.speed, g.evo ? 14.0f : w.dur, 999, g.evo);
                cueHere(S_BEES, .5f);
                break;
            }
            }
            if (g.cd <= 0) g.cd = .15f;
        }
        // WET PAINT runs behind me
        WSlot* p = gun(WP_PAINT);
        if (p && p->evo && me.ground && len(me.vel) > 3 && (trailT -= dt) <= 0) {
            trailT = .24f;
            WS w = stat(*p);
            zones.push_back({ ZN_PAINT, me.pos, 1.7f * w.area, 0, 0, w.dur * .7f, w.dmg, 0, R(0, .9f), true, false });
        }
    }
    vec3 recordAt(const WSlot& g, const WS& w, int k, int ring) const {
        float in = g.evo ? 1 : smooth(0, .3f, g.active) * smooth(0, .3f, w.dur - g.active);
        float a = g.spin * (ring ? -1.25f : 1) + 2 * PI * k / w.n, r = (ring ? 7.6f : 4.8f) * sqrtf(w.area) * (.25f + .75f * in) * (1 + .42f * sinf(g.spin * .45f + ring * 2)); // the ring breathes, so it sweeps
        return me.pos + V(cosf(a) * r, .95f, sinf(a) * r);
    }
    bool hitOnce(Shot& s, Mob& e) { // true if this shot had not touched it yet
        for (int k = 0; k < tmin(s.nh, 6); k++)
            if (s.hit[k] == e.id) return false;
        s.hit[s.nh % 6] = e.id;
        s.nh++;
        return true;
    }
    WSlot* owner(const Shot& s) {
        if (s.kind == SH_PEBBLE) return &handW;
        static const int W[] = { WP_NAILER, WP_PLATES, WP_PLATES, WP_BOWL, WP_ROCKET, WP_ROCKET, WP_PAINT, WP_BEES, WP_BOWL };
        return gun(W[s.kind]);
    }
    void moveShots() {
        std::vector<Shot> born;
        for (size_t i = 0; i < shots.size(); i++) {
            Shot& s = shots[i];
            s.age += dt;
            s.life -= dt;
            WSlot* g = owner(s);
            vec3 was = s.p;
            bool gone = s.life <= 0;
            switch (s.kind) {
            case SH_NAIL:
            case SH_PLATE:
            case SH_SHARD: {
                if (s.kind == SH_SHARD) {
                    s.v.y -= (s.evo ? 3 : 12) * dt;
                    if (s.evo)
                        if (Mob* t = nearest(s.p, 9)) s.v = s.v + (norm(delta(mid(*t), s.p)) * 18 - s.v) * tmin(1.0f, 9 * dt);
                }
                float L = len(s.v) * dt;
                vec3 d = norm(s.v);
                Hit h;
                bool wall = land.cast(s.p, d, L + .05f, h);
                float go = wall ? h.t : L;
                int n = tmax(1, (int)ceilf(go / .7f));
                for (int k = 0; k < n && !gone; k++) {
                    s.p += d * (go / n);
                    nearMobs(s.p, s.r, [&](Mob& e, float) {
                        if (gone || !hitOnce(s, e)) return;
                        hurt(e, s.dmg, d + V(0, .15f, 0), s.kind == SH_NAIL ? 4.0f : 5.0f, g);
                        sparks(s.p, V(1.2f, 1, .6f), 2, 4);
                        if (s.kind == SH_PLATE) shards(born, s, 2);
                        if (s.pierce-- <= 0) gone = true;
                    });
                }
                if (wall && !gone) {
                    if (s.kind == SH_NAIL && s.evo && s.nh < 90) {
                        s.v = s.v - h.n * (2 * dot(s.v, h.n));
                        s.p += h.n * .05f;
                        s.life -= .25f;
                        sparks(s.p, V(1.2f, 1, .6f), 3, 5);
                    } else {
                        gone = true;
                        if (s.kind == SH_PLATE)
                            shards(born, s, 4);
                        else
                            sparks(s.p, V(1.1f, .9f, .6f), 3, 4, .02f);
                    }
                }
                if (gone && s.kind == SH_PLATE) cue(S_SMASH, s.p, .35f, R(.9f, 1.3f));
                break;
            }
            case SH_BALL: {
                float gy = land.ground(s.p.x, s.p.z);
                vec3 n = land.groundN(s.p.x, s.p.z);
                s.v += V(n.x, 0, n.z) * (12 * dt);
                float hs = sqrtf(s.v.x * s.v.x + s.v.z * s.v.z);
                if (s.p.y > gy + s.r + .1f)
                    s.v.y -= 22 * dt;
                else {
                    s.p.y = gy + s.r;
                    if (s.v.y < -4) cue(S_BOWL, s.p, .5f);
                    s.v.y = 0;
                }
                s.p += s.v * dt;
                s.spin += hs * dt / s.r;
                vec3 c = s.p + V(0, .1f, 0), o = c;
                land.near_(c, s.r, [&](const Shape& b) {
                    vec3 q;
                    float d = Land::dist(b, delta(c, b.c), q);
                    if (d < s.r && fabsf(q.y) < .7f) {
                        c += q * (s.r - d);
                        float into = dot(s.v, q);
                        if (into < 0) {
                            s.v = s.v - q * (1.8f * into);
                            cue(S_CRASH, s.p, .3f, 1.4f);
                        }
                    }
                });
                s.p += c - o;
                nearMobs(s.p, s.r * .9f, [&](Mob& e, float) {
                    if (e.touchT > 0) return;
                    e.touchT = .45f;
                    float before = e.hp;
                    vec3 d = norm(s.v) + V(0, .5f, 0);
                    hurt(e, s.dmg, d, 16, g);
                    cue(S_PINS, e.p, .5f, R(.9f, 1.2f));
                    if (s.evo && before > 0 && e.dead)
                        for (int k = 0; k < 3; k++) {
                            Shot q = {};
                            q.kind = SH_PIN;
                            q.p = e.p + V(R(-.8f, .8f), .1f, R(-.8f, .8f));
                            q.v = V(R(-4, 4), 7, R(-4, 4));
                            q.dmg = s.dmg * .7f;
                            q.r = 2.6f;
                            q.life = 1.1f + R(0, .3f);
                            q.evo = true;
                            q.spin = R(0, 6);
                            born.push_back(q);
                        }
                });
                breakThings(s.p, s.r);
                break;
            }
            case SH_PEBBLE: { // cd: how many bounces are left
                s.v.y -= 9 * dt;
                float L = len(s.v) * dt;
                vec3 d = norm(s.v);
                Hit h;
                bool wall = land.cast(s.p, d, L + .03f, h);
                float go = wall ? h.t : L;
                shootThings(s.p, d, go);
                int n = tmax(1, (int)ceilf(go / .4f));
                for (int k = 0; k < n && !gone; k++) {
                    s.p += d * (go / n);
                    nearMobs(s.p, s.r, [&](Mob& e, float) {
                        if (gone || !hitOnce(s, e)) return;
                        float wr;
                        vec3 w = delta(weakAt(e, wr), s.p);
                        float al = tmax(0.0f, dot(w, d));
                        handHurt(e, s.dmg, len(w - d * al) < wr + .10f, d + V(0, .2f, 0), 7);
                        sparks(s.p, V(1.2f, 1, .6f), 3, 4);
                        if (s.pierce-- <= 0) gone = true;
                    });
                }
                if (wall && !gone) {
                    alarmAt(s.p);
                    if (s.cd >= 1 && len(s.v) > 9) {
                        s.cd -= 1;
                        s.nh = 0;
                        s.v = (s.v - h.n * (2 * dot(s.v, h.n))) * .82f;
                        s.p += h.n * .05f;
                        if (Mob* t = nearest(s.p, 12)) { // the good bounces are the ones you planned
                            vec3 to = delta(mid(*t), s.p);
                            if (dot(to, h.n) > 0) s.v = norm(norm(s.v) * .35f + norm(to)) * len(s.v);
                        }
                        sparks(s.p, V(1.1f, .9f, .6f), 2, 4, .02f);
                        cue(S_RICO, s.p, .35f, R(1.2f, 1.6f));
                    } else
                        gone = true, puff(s.p, V(.5f, .48f, .45f), 1, .5f, .12f, .3f);
                }
                break;
            }
            case SH_PIN:
                s.v.y -= 20 * dt;
                s.p += s.v * dt;
                s.spin += dt * 9;
                if (s.p.y < land.ground(s.p.x, s.p.z)) s.p.y = land.ground(s.p.x, s.p.z), s.v = V(0, 0, 0);
                if (gone) blast(s.p, s.r, s.dmg, true, false, 9, g);
                break;
            case SH_ROCKET:
            case SH_SPARK: {
                if (s.kind == SH_ROCKET && s.age < s.cd) {
                    s.v.y -= 4 * dt;
                } else {
                    Mob* t = 0;
                    if (s.nh == 0) { // pick a crowd
                        float bs = 0;
                        for (int k = 0; k < 14 && !mobs.empty(); k++) {
                            Mob& e = mobs[RI((int)mobs.size())];
                            if (e.dead || len(delta(e.p, s.p)) > 38) continue;
                            float n = 1 + (e.kind >= BOSS0 ? 6 : 0);
                            nearMobs(e.p, s.r, [&](Mob&, float) { n++; });
                            if (n > bs) bs = n, s.hit[0] = e.id;
                        }
                        s.nh = 1;
                    }
                    for (Mob& e : mobs)
                        if (e.id == s.hit[0] && !e.dead) t = &e;
                    if (t) {
                        vec3 want = norm(delta(mid(*t), s.p)) * 26;
                        s.v = s.v + (want - s.v) * tmin(1.0f, 6 * dt);
                    } else
                        s.nh = 0, s.v.y -= 14 * dt;
                }
                s.p += s.v * dt;
                if (parts.size() < 700) parts.push_back({ s.p, V(R(-1, 1), R(-1, 1), R(-1, 1)) * .5f, V(1.3f, .7f, .3f), 0, .3f, .10f, .2f, 0, 0, 0 });
                bool boom = gone || s.p.y < land.ground(s.p.x, s.p.z) + .1f;
                if (s.age > .3f) nearMobs(s.p, .4f, [&](Mob&, float) { boom = true; });
                if (boom) {
                    gone = true;
                    blast(s.p, s.r, s.dmg, true, false, 9, g);
                    static const vec3 FC[5] = { { 1.4f, .4f, .4f }, { .4f, 1.0f, 1.4f }, { 1.4f, 1.1f, .3f }, { 1.2f, .5f, 1.4f }, { .5f, 1.4f, .5f } };
                    sparks(s.p, FC[RI(5)], 26, 13, .06f);
                    if (s.evo && s.kind == SH_ROCKET)
                        for (int k = 0; k < 5; k++) {
                            Shot q = {};
                            q.kind = SH_SPARK;
                            q.p = s.p + V(0, .5f, 0);
                            q.v = V(R(-8, 8), R(9, 14), R(-8, 8));
                            q.dmg = s.dmg * .35f;
                            q.r = s.r * .6f;
                            q.life = 2;
                            born.push_back(q);
                        }
                }
                break;
            }
            case SH_PAINT:
                s.v.y -= 18 * dt;
                s.p += s.v * dt;
                s.spin += dt * 8;
                if (s.p.y < land.ground(s.p.x, s.p.z) + .15f || s.life < 2) {
                    gone = true;
                    vec3 q = s.p;
                    q.y = land.ground(q.x, q.z);
                    zones.push_back({ ZN_PAINT, q, s.r, 0, 0, s.cd, s.dmg, 0, R(0, .9f), true, false });
                    bits(s.p + V(0, .3f, 0), V(.30f, .78f, .42f), 16, 6, .09f);
                    cue(S_SPLAT, s.p, .7f, R(.85f, 1.15f));
                }
                break;
            case SH_BEE: {
                s.cd -= dt;
                Mob* t = s.cd <= 0 ? nearest(s.p, 16) : 0;
                vec3 want = t ? norm(delta(mid(*t), s.p)) * s.r : norm(delta(eye() + V(sinf(now * 3 + i) * 1.8f, .6f, cosf(now * 3 + i) * 1.8f), s.p)) * (s.r * .8f);
                s.v = s.v + (want - s.v) * tmin(1.0f, 7 * dt) + V(R(-1, 1), R(-1, 1), R(-1, 1)) * (30 * dt);
                s.p += s.v * dt;
                float gy = land.ground(s.p.x, s.p.z) + .3f;
                if (s.p.y < gy) s.p.y = gy;
                if (t && gap(*t, s.p) < .35f) {
                    hurt(*t, s.dmg, norm(s.v), 1, g);
                    s.cd = .38f;
                    s.v = V(R(-1, 1), R(.3f, 1), R(-1, 1)) * 8;
                }
                break;
            }
            }
            s.p = canon(s.p);
            (void)was;
            if (gone) {
                shots[i] = shots.back();
                shots.pop_back();
                i--;
            }
        }
        for (Shot& s : born)
            if (shots.size() < 420) shots.push_back(s);
    }
    void shards(std::vector<Shot>& born, const Shot& s, int n) {
        if (s.evo) n *= 2;
        for (int k = 0; k < n; k++) {
            Shot q = {};
            q.kind = SH_SHARD;
            q.p = s.p;
            q.v = norm(V(R(-1, 1), R(.1f, .8f), R(-1, 1))) * 11;
            q.dmg = s.dmg * .4f;
            q.r = .22f;
            q.life = s.evo ? 1.2f : .5f;
            q.evo = s.evo;
            q.spin = R(0, 6);
            q.nh = 1;
            q.hit[0] = s.nh ? s.hit[(s.nh - 1) % 6] : -1;
            born.push_back(q);
        }
    }
    void moveBirds() {
        WSlot* g = gun(WP_FLAMINGO);
        for (size_t i = 0; i < birds.size(); i++) {
            Bird& b = birds[i];
            b.life -= dt;
            b.cd -= dt;
            b.peck = tmax(0.0f, b.peck - dt * 4);
            Mob* t = nearest(b.p + V(0, .6f, 0), 13);
            float fl = land.ground(b.p.x, b.p.z);
            bool on = b.p.y <= fl + .02f;
            if (t) b.yaw = yawOf(delta(t->p, b.p));
            if (on) {
                b.p.y = fl;
                b.v = V(0, 0, 0);
                if (t && gap(*t, b.p + V(0, .6f, 0)) > b.r * .7f && b.cd < .25f) { // hop closer: the wires do not bend
                    vec3 d = delta(t->p, b.p);
                    d.y = 0;
                    b.v = norm(d) * tmin(9.0f, len(d) * 2.2f) + V(0, 4.6f, 0);
                }
            } else
                b.v.y -= 18 * dt;
            vec3 n = b.p + b.v * dt;
            if (!land.walk(n.x, n.z)) n.x = b.p.x, n.z = b.p.z;
            b.p = canon(n);
            if (b.cd <= 0 && t && gap(*t, b.p + V(0, .6f, 0)) < b.r) {
                b.cd = .55f;
                b.peck = 1;
                nearMobs(b.p + V(0, .6f, 0), b.r, [&](Mob& e, float) {
                    vec3 d = delta(e.p, b.p);
                    d.y = .5f;
                    hurt(e, b.dmg, norm(d), 5, g);
                });
                cue(S_PECK, b.p, .5f, R(.9f, 1.2f));
            }
            if (b.life <= 0) {
                puff(b.p + V(0, .6f, 0), V(1, .55f, .66f), 5, 1.2f, .3f);
                birds[i] = birds.back();
                birds.pop_back();
                i--;
            }
        }
    }

    // ---------------------------------------------------------------- what they do
    void lob(int mesh, vec3 a, vec3 b, float T, float r, float dmg, int then, float h = 5, int who = -1) {
        b.y = perchT > 3 ? land.floorAt(V(b.x, me.pos.y + .5f, b.z)) : land.ground(b.x, b.z);
        lobs.push_back({ mesh, a, b, a, 0, T, r, dmg, h, R(0, 6), then, who });
    }
    void dropBomb(Mob& e, bool popped) {
        vec3 b = e.p - V(0, 1.6f, 0);
        float g = land.ground(b.x, b.z), T = sqrtf(2 * tmax(.2f, b.y - g) / 18);
        lobs.push_back({ Z_BOMB, b, V(b.x, g, b.z), b, 0, T + .05f, 4.2f, popped ? 70 * st.dmg + 20 : 26.0f, -1, 0, popped ? -3 : -2 });
        e.alt = true;
    }
    void face(Mob& e, vec3 d, float k) {
        if (d.x * d.x + d.z * d.z < 1e-4f) return;
        e.yaw += wrapAngle(yawOf(d) - e.yaw) * tmin(1.0f, k * dt);
    }
    void think() {
        const float hard2 = 1 + .012f * minute();
        for (size_t i = 0; i < mobs.size(); i++) {
            Mob& e = mobs[i];
            if (e.dead) continue;
            const FDef& f = FOES[e.kind];
            e.t += dt;
            e.st_t += dt;
            e.cd -= dt;
            e.leapT -= dt;
            e.recT -= dt;
            e.touchT -= dt;
            e.flash = tmax(0.0f, e.flash - dt * 7);
            e.squash *= expf(-9 * dt);
            e.haste -= dt;
            e.slow -= dt;
            vec3 to = delta(me.pos, e.p), flat = V(to.x, 0, to.z);
            float L = len(flat), D = len(to);
            vec3 dir = L > .01f ? flat * (1 / L) : V(0, 0, 1);
            bool bigOne = e.kind >= BOSS0;
            if (e.kind != E_GNOME) e.stuck = D > 20 && !e.up && !(e.kind == E_MIMIC && e.alt) && e.kind != E_CHAND && len(e.v) < .8f && e.st == 0 ? e.stuck + dt : 0;
            if (D > (bigOne ? 58 : 66) || (e.kind != E_GNOME && e.stuck > 4)) { // left behind: come back in from closer by
                vec3 p;
                e.stuck = 0;
                if (spawnSpot(p, bigOne ? 22.0f : 26.0f, 40, bigOne)) {
                    if (f.fly > 0) p.y += f.fly;
                    e.p = p;
                    e.up = e.long_ = false;
                    e.v = V(0, 0, 0);
                }
                continue;
            }
            if (e.kind == E_SOCK && e.st == 1) { // around my ankle
                cling(e, i);
                continue;
            }
            float sp = f.speed * hard2 * (e.haste > 0 ? 1.55f : twist == TW_FAST && !bigOne ? 1.25f : 1) * (e.slow > 0 ? .5f : 1) * (e.elite ? .92f : 1) * fury(bigOne);
            if (e.stun > 0) {
                e.stun -= dt;
                sp = 0;
            }
            bool act = e.stun <= 0, big = e.kind >= BOSS0, lost = false;
            vec3 want = V(0, 0, 0);
            if (f.fly > 0) {
                fly(e, to, dir, L, sp, act);
                touch(e, D);
                continue;
            }
            bool direct = L < 6 && fabsf(to.y) < 3 && !big;
            vec3 go = direct ? dir : walkDir(e.p, big && e.kind != E_KING, lost);
            want = go * sp;
            float turn = 9;
            switch (e.kind) {
            case E_GNASHER:
                e.act = tmax(0.0f, e.act - dt * 3);
                if (act && L < 3.4f && e.cd <= 0 && !e.up && fabsf(to.y) < 2.5f) { // a hop and a bite
                    e.cd = R(1.2f, 2.2f);
                    e.act = 1;
                    e.v = dir * 8.5f + V(0, 4.2f, 0);
                    e.up = true;
                    cue(S_CHOMP, e.p, .35f, R(1.2f, 1.6f));
                }
                break;
            case E_CONE: {
                float h = fmodf(e.t * 1.7f, 1.0f); // hops: moves only while off the ground
                e.squash = h < .15f ? .3f : 0;
                want = go * (h > .2f ? sp * 1.35f : 0);
                break;
            }
            case E_GNOME: {
                vec3 o = delta(mid(e), eye()), v = dirFrom(me.yaw, me.pitch);
                float d = len(o);
                bool seen = false;
                if (d < 60 && dot(o, v) > d * .52f && (e.look = (e.look + 1) % 4) == 0) e.stuck = land.sees(eye(), eye() + o) ? 1.0f : 0.0f;
                if (d < 60 && dot(o, v) > d * .52f) seen = e.stuck > 0;
                if (seen && !e.alt) cue(S_STEP, e.p, .8f, .6f);
                e.alt = seen;
                if (seen) want = V(0, 0, 0), turn = 0;
                break;
            }
            case E_POPPER:
                if (L < 15 && L > 8 && fabsf(to.y) < 14)
                    want = V(-dir.z, 0, dir.x) * (sinf(e.t * .6f) * sp * .6f);
                else if (L <= 8)
                    want = dir * -sp;
                e.act = e.st == 1 ? tmin(1.0f, e.st_t / .8f) : 0;
                if (e.st == 1) want = V(0, 0, 0);
                if (act && e.st == 0 && e.cd <= 0 && L < 19) e.st = 1, e.st_t = 0;
                if (act && e.st == 1 && e.st_t > .8f) {
                    e.st = 0;
                    e.cd = R(3.4f, 5);
                    e.squash = -.5f;
                    for (int k = 0; k < (e.elite ? 5 : 2); k++) lob(Z_TOAST, e.p + V(0, 1, 0), me.pos + me.vel * (.8f * (k & 1)) + V(R(-1.5f, 1.5f) * k, 0, R(-1.5f, 1.5f) * k), 1.25f + k * .1f, 1.9f, f.dmg, ZN_FIRE);
                    cue(S_TOAST, e.p, .8f, R(.9f, 1.1f));
                }
                break;
            case E_TROLLEY:
                if (e.st == 0) {
                    e.act = 0;
                    if (act && L < 19 && L > 4 && e.cd <= 0 && fabsf(to.y) < 3 && land.sees(e.p + V(0, .8f, 0), chest())) e.st = 1, e.st_t = 0, cue(S_WHOOSH, e.p, .8f, .7f);
                } else if (e.st == 1) {
                    e.act = e.st_t / .75f;
                    want = dir * -1.4f;
                    turn = 14;
                    e.aim = dir;
                    if (e.st_t > .75f) e.st = 2, e.st_t = 0;
                } else if (e.st == 2) {
                    turn = 0;
                    want = e.aim * 17.5f;
                    vec3 n = e.p + e.aim * 1.3f;
                    if (!land.walk(n.x, n.z)) {
                        e.st = 0;
                        e.cd = R(2.5f, 4);
                        e.stun = 2.0f;
                        e.v = e.aim * -5.0f;
                        want = V(0, 0, 0);
                        hurt(e, e.max * .2f, V(0, 0, 0), 0);
                        sparks(n + V(0, .7f, 0), V(1.4f, 1, .5f), 14, 8);
                        cue(S_CRASH, e.p, 1, R(.8f, 1));
                        if (++walls == 10) chore(H_WALL);
                    }
                    if (e.st_t > 1.7f) e.st = 0, e.cd = R(2.5f, 4);
                }
                break;
            case E_RINGER:
                if (L < 13) want = dir * -sp;
                e.act = tmax(0.0f, e.act - dt * .7f);
                if (act && e.cd <= 0 && L < 40) {
                    e.cd = 6;
                    e.act = 1;
                    cue(S_RING, e.p, 1);
                    rings.push_back({ e.p, .5f, 18, 24, 0, true });
                    nearMobs(e.p, 18, [&](Mob& o, float) {
                        if (o.kind != E_RINGER) o.haste = 3.2f;
                    });
                    for (int k = 0; k < 3; k++) {
                        vec3 q = e.p + V(R(-3, 3), 0, R(-3, 3));
                        if (land.walk(q.x, q.z)) summon.push_back({ E_GNASHER, q });
                    }
                }
                break;
            case E_HOOVER: {
                bool on = act && L < 12 && fabsf(to.y) < 4 && dot(dirFrom(e.yaw, 0), dir) > .7f;
                e.act = approach(e.act, on ? 1.0f : 0.0f, dt * 3);
                if (on) {
                    me.vel += dir * (-(13 - L) * 2.6f * dt * (me.ground ? 2.2f : 1.3f));
                    if (fmodf(e.t, 1.2f) < dt) cue(S_SUCK, e.p, .8f);
                }
                for (Pick& q : picks)
                    if (q.kind == PK_GEM && !q.pull) {
                        vec3 d = delta(e.p, q.p);
                        float l = len(d);
                        if (l < 7) q.p += d * (tmin(1.0f, 9 * dt / tmax(l, .3f)));
                        if (l < .9f) {
                            e.fat += q.val;
                            e.n++;
                            q.val = -1;
                            e.max += 3;
                            e.hp += 3;
                        }
                    }
                turn = 4;
                break;
            }
            case E_TV:
                e.alt = e.st == 2;
                if (e.st == 0) {
                    e.act = 0;
                    if (act && e.cd <= 0 && L < 24) {
                        if (L < 19 && land.sees(e.p + V(0, .8f, 0), chest()))
                            e.st = 1, e.st_t = 0, cue(S_STATIC, e.p, .8f);
                        else
                            e.st = 2, e.st_t = 0;
                    }
                    if (L < 6) want = dir * -sp;
                } else if (e.st == 1) { // lights up, draws its line, zaps along it
                    want = V(0, 0, 0);
                    e.act = e.st_t / 1.05f;
                    if (e.st_t < .75f)
                        e.aim = norm(delta(chest(), e.p + V(0, .8f, 0)));
                    else
                        turn = 0;
                    if (e.st_t > 1.05f) {
                        vec3 a = e.p + V(0, .75f * e.size, 0), b = a + e.aim * 24;
                        for (int k = 0; k < 3; k++) bolt(a, b, V(.5f, 1.0f, 1.4f), .10f, .25f);
                        vec3 q = delta(chest(), a);
                        float u = clampf(dot(q, e.aim), 0, 24);
                        if (len(q - e.aim * u) < .85f) hitMe(f.dmg, e.p, e.kind);
                        cue(S_ZAP, e.p, 1, .7f);
                        e.st = 2;
                        e.st_t = 0;
                    }
                } else if (e.st_t > .35f) { // gone, and somewhere else
                    vec3 p;
                    glow(mid(e), V(.5f, .9f, 1.2f), 1.5f, .3f);
                    if (spawnSpot(p, 7, 15)) e.p = p;
                    glow(mid(e), V(.5f, .9f, 1.2f), 1.5f, .3f);
                    e.st = 0;
                    e.cd = R(1.6f, 2.8f);
                    e.act = 0;
                    cue(S_STATIC, e.p, .6f, 1.5f);
                }
                break;
            case E_WASHER:
                if (e.st == 0) {
                    e.act = 0;
                    if (act && e.cd <= 0 && L < 13 && fabsf(to.y) < 4) e.st = 1, e.st_t = 0;
                } else {
                    want = V(0, 0, 0);
                    e.act = tmin(1.0f, e.st_t / .8f);
                    e.squash = .35f * e.act;
                    if (e.st_t > .8f && !e.up) {
                        e.st = 2;
                        e.up = true;
                        e.squash = -.4f;
                        e.v = dir * tmin(L * 1.0f, 8.0f) + V(0, 9, 0);
                        cue(S_WHOOSH, e.p, .7f, .7f);
                    }
                }
                break;
            case E_LAMPER:
                if (e.st == 0) {
                    e.aim = e.p + dirFrom(e.yaw, 0) * 3;
                    e.act = 0;
                    if (act && L < 17) e.st = 1, e.st_t = 0;
                } else { // the light walks after me
                    want = L < 9 ? V(0, 0, 0) : want * .5f;
                    vec3 d = delta(me.pos, e.aim);
                    d.y = 0;
                    float l = len(d);
                    e.aim = canon(e.aim + d * (tmin(1.0f, (4.4f + .05f * minute()) * dt / tmax(l, .01f))));
                    e.aim.y = land.ground(e.aim.x, e.aim.z);
                    if (perchT > 3) e.aim.y = land.floorAt(V(e.aim.x, me.pos.y + .5f, e.aim.z));
                    e.act = tmin(1.0f, e.st_t * 2);
                    if (l < 1.7f && fabsf(me.pos.y - e.aim.y) < 5 && e.st_t > .6f && act) hitMe(f.dmg, e.aim, e.kind);
                    if (L > 24) e.st = 0;
                }
                break;
            case E_SOCK:
                want = go * (sp * (.25f + 1.4f * tmax(0.0f, cosf(e.walk)))); // forward only while it stretches
                e.act = tmax(0.0f, e.act - dt * 2);
                if (act && L < 3.2f && e.cd <= 0 && !e.up && fabsf(to.y) < 2) {
                    e.cd = R(1.6f, 3);
                    e.act = 1;
                    e.v = dir * 6.5f + V(0, 4.0f, 0);
                    e.up = true;
                }
                break;
            case E_HOSER: { // comes in a wavy line, stands up, and sweeps the street with it
                vec3 side = V(-dir.z, 0, dir.x);
                if (e.st == 0) {
                    e.act = approach(e.act, 0, dt * 3);
                    want = go * sp + side * (sinf(e.t * 3.2f) * sp * .55f);
                    if (L < 6) want = side * (sinf(e.t * .7f + e.id) > 0 ? sp : -sp);
                    if (act && e.cd <= 0 && L < 12 && L > 2 && fabsf(to.y) < 4 && land.sees(e.p + V(0, .9f, 0), chest())) {
                        e.st = 1, e.st_t = 0;
                        e.n = R() < .5f ? -1 : 1;
                        cue(S_STRETCH, e.p, .7f, .8f);
                    }
                } else {
                    want = V(0, 0, 0);
                    turn = 0;
                    if (e.st == 1) {
                        e.act = tmin(1.0f, e.st_t / .75f);
                        e.fat = yawOf(dir) + .75f * e.n; // starts beside me and swings across
                        e.yaw += wrapAngle(e.fat - e.yaw) * tmin(1.0f, 9 * dt);
                        if (e.st_t > .85f) e.st = 2, e.st_t = 0, e.look = 0, cue(S_SPRAY, e.p, 1);
                    } else {
                        e.yaw -= e.n * .85f * dt * hard2;
                        vec3 j = dirFrom(e.yaw, 0);
                        float u = to.x * j.x + to.z * j.z, w = fabsf(to.x * j.z - to.z * j.x);
                        if (act && u > .3f && u < 12.5f && w < .65f && to.y > -1.5f && to.y < 1.4f) {
                            me.vel += j * (46 * dt) + V(0, me.ground ? 0 : 6 * dt, 0);
                            if (e.look++ % 26 == 0) hitMe(f.dmg * .7f, e.p, e.kind);
                        }
                        if (e.st_t > 1.75f || !act) e.st = 0, e.cd = R(2.8f, 4.2f);
                    }
                }
                e.aim = dirFrom(e.yaw, 0);
                break;
            }
            case E_SLOUCH: // turns slowly, and that is your chance
                turn = 1.9f;
                if (e.st == 0) {
                    e.act = approach(e.act, 0, dt * 2);
                    e.alt = false;
                    if (act && e.cd <= 0 && L < 3.3f && fabsf(to.y) < 2.5f && dot(dirFrom(e.yaw, 0), dir) > .6f) e.st = 1, e.st_t = 0, cue(S_STRETCH, e.p, .8f, .6f);
                } else {
                    want = V(0, 0, 0);
                    turn = e.st == 1 ? .8f : 0;
                    if (e.st == 1) {
                        e.act = tmin(1.0f, e.st_t / .6f);
                        if (e.st_t > .65f && act) { // out comes the footrest
                            e.st = 2, e.st_t = 0;
                            e.alt = true;
                            cue(S_BOING, e.p, 1, .8f);
                            vec3 w = dirFrom(e.yaw, 0);
                            if (L < 3.6f * e.size && dot(w, dir) > .45f && to.y > -1 && to.y < 2) {
                                hitMe(f.dmg, e.p, e.kind);
                                me.vel = w * 15 + V(0, 11, 0);
                                me.ground = false;
                            }
                        }
                    } else {
                        e.act = approach(e.act, 0, dt * 3);
                        if (e.st_t > 1.5f) e.st = 0, e.cd = R(1.2f, 2.2f);
                    }
                }
                break;
            case E_FIXIT: { // stays out of it, and undoes your work
                if (L < 11) want = dir * -sp;
                else if (L < 17) want = V(-dir.z, 0, dir.x) * (sinf(e.t * .5f + e.id) * sp * .7f);
                Mob* p = 0;
                if (act && fmodf(e.t, .25f) < dt) { // who looks worst
                    float worst = .93f;
                    e.look = -1;
                    nearMobs(e.p, 12, [&](Mob& o, float) {
                        if (o.id == e.id || o.kind == E_FIXIT || o.hp / o.max > worst) return;
                        worst = o.hp / o.max, e.look = o.id;
                    });
                }
                if (act && e.look >= 0)
                    for (Mob& o : mobs)
                        if (o.id == e.look && !o.dead) p = &o;
                e.act = approach(e.act, p ? 1.0f : 0.0f, dt * 4);
                if (p) {
                    want = want * .4f;
                    p->hp = tmin(p->max, p->hp + p->max * (p->kind >= BOSS0 ? .006f : p->elite ? .03f : .22f) * dt * (e.elite ? 2 : 1));
                    e.aim = mid(*p);
                    if (fmodf(e.t, .5f) < dt) cue(S_TINK, e.p, .5f, R(.8f, 1.3f)), sparks(e.aim, V(.5f, 1.5f, .6f), 3, 3);
                }
                break;
            }
            case E_MIMIC:
                if (e.alt) { // a perfectly normal box
                    want = V(0, 0, 0);
                    turn = 0;
                    e.act = 0;
                    e.v = V(0, 0, 0);
                    e.yaw += .6f * dt;
                    if ((L < 3.4f && fabsf(to.y) < 2.5f) || e.st_t > 70) {
                        e.alt = false;
                        e.act = 1;
                        e.cd = .45f;
                        e.squash = -.4f;
                        cue(S_CHOMP, e.p, 1, .8f);
                        cue(S_BOING, e.p, .6f, 1.3f);
                    }
                    break;
                }
                e.act = tmax(0.0f, e.act - dt * 2);
                if (act && L < 5.5f && e.cd <= 0 && !e.up && fabsf(to.y) < 2.5f) {
                    e.cd = R(1.1f, 1.9f);
                    e.act = 1;
                    e.v = dir * 10.5f + V(0, 5.0f, 0);
                    e.up = true;
                    cue(S_CHOMP, e.p, .7f, .9f);
                }
                break;
            case E_IRON:
                if (e.st == 0) { // lines itself up, hissing
                    want = V(0, 0, 0);
                    e.act = tmin(1.0f, e.st_t / .7f);
                    if (e.st_t < .5f) e.aim = L < 24 ? dir : go;
                    turn = 14;
                    if (fmodf(e.t, .12f) < dt) puff(e.p + V(0, .2f, 0), V(.9f, .92f, .95f), 1, 1.0f, .14f);
                    if (e.st_t > .7f && act) e.st = 1, e.st_t = 0, e.cd = 0, cue(S_WHOOSH, e.p, .6f, 1.5f);
                } else {
                    e.act = 0;
                    want = e.aim * sp;
                    vec3 n = e.p + e.aim * (.9f * e.size);
                    bool wx = !land.walk(n.x, e.p.z), wz = !land.walk(e.p.x, n.z);
                    if (!wx && !wz && !land.walk(n.x, n.z)) wx = wz = true;
                    if (wx || wz) { // off the wall, a little in my direction
                        if (wx) e.aim.x = -e.aim.x;
                        if (wz) e.aim.z = -e.aim.z;
                        vec3 a = norm(e.aim + dir * .5f);
                        if (land.walk(e.p.x + a.x * 1.4f, e.p.z + a.z * 1.4f)) e.aim = a;
                        want = e.aim * sp;
                        e.v = want;
                        e.squash = .25f;
                        cue(S_TINK, e.p, .6f, .6f);
                        sparks(n + V(0, .2f, 0), V(1.5f, .9f, .3f), 6, 5);
                    }
                    if (e.cd <= 0 && zones.size() < 150) e.cd = .24f, zones.push_back({ ZN_FIRE, e.p - e.aim * .5f, .75f * e.size, 0, 0, 1.5f, 5, 0, R(0, .9f), false, true, E_IRON });
                    if (e.st_t > 2.4f) e.st = 0, e.st_t = 0;
                }
                break;
            case E_FRIDGE: fridge(e, to, dir, L, want, turn, act); break;
            case E_TRAIN: train(e, to, dir, L, want, turn, act); break;
            case E_PIANO: piano(e, to, dir, L, want, turn, act); break;
            case E_VAN: van(e, to, dir, L, want, turn, act); break;
            case E_CLOCK: clock(e, to, dir, L, want, turn); break;
            case E_KING: king(e, to, dir, L, want, turn); break;
            case E_HOUSE: house(e, to, dir, L, want, turn); break;
            }
            if (!big && e.kind != E_GNOME && !(e.kind == E_MIMIC && e.alt) && e.kind != E_IRON && !(e.kind == E_HOSER && e.st) && D > 5 && !e.up)
                for (const Alarm& a : alarms) { // what is that noise?
                    vec3 d = delta(a.p, e.p);
                    d.y = 0;
                    float l = len(d);
                    if (l > 26) continue;
                    want = l < 2.7f ? V(0, 0, 0) : d * (sp * 1.25f / l);
                    lost = false;
                    break;
                }
            // climbing after someone who is up high
            if (act && !e.up && to.y > 2.6f && L < 17 + tmin(perchT, 20.0f) && e.leapT <= 0 && (e.kind == E_GNASHER || e.kind == E_GNOME || e.kind == E_CONE || e.kind == E_WASHER || e.kind == E_POPPER || e.kind == E_SOCK || e.kind == E_MIMIC) && !e.alt) {
                float hgt = tmin(to.y, 26.0f + perchT) + 1.6f, vy = sqrtf(2 * 20 * hgt), T = vy / 20 + sqrtf(2 * 1.6f / 20);
                e.v = flat * (1 / T) + V(0, vy, 0);
                e.up = true;
                e.leapT = R(2.5f, 5) / (1 + .08f * tmin(perchT, 20.0f));
                e.squash = -.4f;
            }
            walk(e, want, act, big);
            if (e.kind == E_HOSER || e.kind == E_TRAIN) drag(e);
            if (e.kind == E_WASHER && e.st == 2 && !e.up) {
                e.st = 0;
                e.cd = R(3, 4.5f);
                e.squash = .5f;
                rings.push_back({ e.p, .8f, 10.0f, 10.5f, f.dmg, false });
                puff(e.p, V(.6f, .56f, .52f), 8, 3, .5f);
                cue(S_STOMP, e.p, 1);
                shake = tmax(shake, clampf(.5f - L * .03f, 0, .5f));
            }
            if (turn > 0) face(e, e.kind == E_IRON || e.kind == E_TRAIN ? e.aim : e.kind == E_FRIDGE || e.kind == E_FIXIT || e.kind == E_POPPER || e.kind == E_LAMPER || e.kind == E_TV || e.kind == E_HOOVER || e.kind == E_RINGER || L < 5 ? dir * (e.kind == E_RINGER && L < 13 ? -1.0f : 1.0f) : want, turn);
            touch(e, D);
        }
    }
    struct Call {
        int kind;
        vec3 p;
    };
    std::vector<Call> summon;
    void drag(Mob& e) { // everything behind the head follows whatever is in front of it
        const bool rail = e.kind == E_TRAIN;
        const int n = rail ? 4 : TAIL;
        const float gap0 = (rail ? 3.9f : .38f) * e.size, gap1 = (rail ? 3.2f : .30f) * e.size;
        vec3 f = dirFrom(e.yaw, 0);
        if (!e.long_)
            for (int i = 0; i < TAIL; i++) e.tail[i] = canon(e.p - f * (gap0 + gap1 * i));
        e.long_ = true;
        vec3 at = rail ? e.p : e.p - f * (.08f * e.size);
        for (int i = 0; i < n; i++) {
            float want = i ? gap1 : rail ? gap0 : .30f * e.size;
            vec3 d = delta(at, e.tail[i]);
            d.y = 0;
            float l = len(d);
            if (l > want) e.tail[i] = canon(e.tail[i] + d * ((l - want) / l));
            e.tail[i].y = land.ground(e.tail[i].x, e.tail[i].z);
            at = e.tail[i];
        }
    }
    void cling(Mob& e, size_t i) {
        float a = e.id * 2.4f;
        e.p = canon(me.pos + V(sinf(a) * .42f, .02f, cosf(a) * .42f));
        e.yaw = yawOf(V(-sinf(a), 0, -cosf(a)));
        e.walk += dt * 9;
        e.v = V(0, 0, 0);
        e.act = 1;
        me.slowT = tmax(me.slowT, .12f);
        if (e.touchT <= 0) e.touchT = 1.0f, hitMe(FOES[E_SOCK].dmg * (e.elite ? 2 : 1), e.p, E_SOCK);
        bool off = me.dashT > 0 || e.stun > 0;
        if (off || e.st_t > 6) {
            e.st = 0;
            e.cd = 2.5f;
            e.up = true;
            vec3 d = V(sinf(a), 0, cosf(a));
            e.v = d * (off ? 9.0f : 4.0f) + V(0, 6, 0);
            if (off) e.stun = tmax(e.stun, 1.6f), cue(S_TWANG, e.p, .6f, 1.4f);
        }
        (void)i;
    }
    void touch(Mob& e, float D) {
        if (e.kind == E_MIMIC && e.alt) return;
        if (e.kind == E_SOCK && e.stun <= 0 && D < 1.25f && me.dashT <= 0 && me.iframe < .2f) { // got one
            int n = 0;
            for (const Mob& o : mobs) n += !o.dead && o.kind == E_SOCK && o.st == 1;
            if (n < 4) {
                e.st = 1;
                e.st_t = 0;
                e.up = false;
                e.touchT = .5f;
                cue(S_STRETCH, e.p, .7f, 1.4f);
                if (clings++ < 2) whisper("a sock has you by the ankle. dash!", 2.5f);
            }
            return;
        }
        if (e.kind == E_TRAIN && e.touchT <= 0)
            for (int i = 0; i < 4; i++) {
                vec3 d = delta(me.pos, e.tail[i]);
                if (d.x * d.x + d.z * d.z < 1.6f * 1.6f && d.y < 1.7f && d.y > -1.5f) {
                    hitMe(FOES[E_TRAIN].dmg * .7f, e.tail[i], E_TRAIN);
                    e.touchT = .5f;
                }
            }
        if (e.kind != E_HOUSE && D < 7) { // nobody gets to stand inside my head
            vec3 d = delta(e.p, me.pos);
            float low = FOES[e.kind].fly > 0 ? d.y - rad(e) : d.y, high = d.y + (FOES[e.kind].fly > 0 ? rad(e) : FOES[e.kind].tall * e.size);
            d.y = 0;
            float l = len(d), m = rad(e) * (e.elite ? 1.25f : 1.05f) + .62f;
            if (l < m && l > .01f && low < 2.0f && high > .2f) {
                vec3 q = e.p + d * ((m - l) / l);
                if (land.walk(q.x, q.z)) e.p = canon(q);
            }
        }
        if (D > 7 || e.stun > 0 || e.touchT > .0f || (e.kind == E_BROLLY && e.st == 3)) return;
        float g = tmin(gap(e, me.pos + V(0, .5f, 0)), gap(e, me.pos + V(0, 1.3f, 0)));
        if (e.kind == E_HOUSE) return;
        float reach = e.kind == E_TROLLEY && e.st == 2 ? .85f : .66f + (e.elite ? .22f * rad(e) : 0);
        if (g < reach) {
            hitMe(FOES[e.kind].dmg * (e.elite ? 1.35f : 1) * (e.kind == E_KING && !e.up ? .5f : 1), e.p, e.kind);
            e.touchT = .5f;
            if (e.kind == E_GNASHER || e.kind == E_KING) e.act = 1, cue(S_CHOMP, e.p, .6f, e.kind == E_KING ? .6f : 1.2f);
        }
    }
    void walk(Mob& e, vec3 want, bool act, bool big) {
        const FDef& f = FOES[e.kind];
        if (e.up) { // in the air, or standing on something that is not the ground
            e.v.y -= 20 * dt;
            e.p += e.v * dt;
            float fl = land.floorAt(e.p + V(0, .4f, 0));
            if (e.p.y <= fl && e.v.y <= 0) {
                e.p.y = fl;
                float g = land.ground(e.p.x, e.p.z);
                if (fl - g < .1f) {
                    e.up = false;
                    e.v = V(0, 0, 0);
                } else { // up on a roof with me
                    vec3 d = delta(me.pos, e.p);
                    d.y = 0;
                    e.v = act && len(d) > .3f ? norm(d) * (f.speed * .9f * fury()) : V(0, 0, 0);
                    if (e.leapT <= 0 && len(d) > 3 && e.kind != E_WASHER) e.leapT = R(1.5f, 3), e.v = e.v * 1.6f + V(0, 7, 0);
                }
            }
            e.walk += dt * 9;
            e.p = canon(e.p);
            return;
        }
        // keep out of each other's way
        vec3 sep = V(0, 0, 0);
        if (!big) {
            int c = cellOf(e.p), n = 0;
            for (int i = gh[c]; i >= 0 && n < 14; i = i < (int)gn.size() ? gn[i] : -1, n++) {
                const Mob& o = mobs[i];
                if (o.id == e.id || o.dead) continue;
                vec3 d = delta(e.p, o.p);
                d.y = 0;
                float l = len(d), m = rad(e) + rad(o) + .12f;
                if (l < m && l > .001f) sep += d * ((m - l) / l);
            }
        }
        if (e.kind == E_MIMIC && e.alt) sep = V(0, 0, 0);
        float k = tmin(1.0f, ((e.kind == E_TROLLEY && e.st == 2) || e.kind == E_IRON ? 14 : 7) * dt);
        vec3 h = V(e.v.x, 0, e.v.z);
        h = h + (want - h) * k;
        vec3 step = h * dt + sep * tmin(1.0f, 9 * dt);
        const u8* block = big ? &wide(0) : land.nav;
        auto open = [&](float x, float z) { return !block[Land::I((int)floorf(x / CELL), (int)floorf(z / CELL))]; };
        if (!open(e.p.x, e.p.z) || open(e.p.x + step.x, e.p.z + step.z))
            e.p.x += step.x, e.p.z += step.z;
        else if (open(e.p.x + step.x, e.p.z))
            e.p.x += step.x, h.z = 0;
        else if (open(e.p.x, e.p.z + step.z))
            e.p.z += step.z, h.x = 0;
        else
            h = V(0, 0, 0);
        e.v = V(h.x, 0, h.z);
        e.p.y = land.ground(e.p.x, e.p.z);
        if (e.kind == E_CONE) {
            float q = fmodf(e.t * 1.7f, 1.0f);
            e.p.y += q > .2f ? sinf((q - .2f) / .8f * PI) * .35f : 0;
        }
        float sp = len(h);
        e.walk += dt * (e.kind == E_VAN ? sp / .46f * (dot(h, dirFrom(e.yaw, 0)) < 0 ? -1 : 1) : e.kind == E_HOUSE ? .35f + sp * .38f : e.kind == E_LAMPER ? 1 + sp * 1.7f : e.kind == E_CLOCK ? sp * 1.1f : e.kind == E_KING ? 2 + sp * .9f : e.kind == E_SOCK ? 9.0f : e.kind == E_TRAIN ? sp / .45f : e.kind == E_FRIDGE ? sp * 1.5f : e.kind == E_PIANO ? .6f + sp * 1.5f : e.kind == E_HOSER ? 1 + sp * 1.3f : sp * 2.6f);
        e.p = canon(e.p);
    }
    void fly(Mob& e, vec3 to, vec3 dir, float L, float sp, bool act) {
        vec3 want = V(0, 0, 0);
        float g = land.ground(e.p.x, e.p.z);
        switch (e.kind) {
        case E_BOOKBAT:
            want = norm(to + V(0, 1.3f + sinf(e.t * 2.3f) * .8f + tmin(L * .25f, 3.0f), 0)) * sp + V(-dir.z, 0, dir.x) * (sinf(e.t * 1.9f + e.n) * 2.6f);
            e.walk += dt * 13;
            break;
        case E_BROLLY:
            if (e.st == 0) { // drift over me
                vec3 o = V(sinf(e.t * .9f + e.n) * 4, 8.5f, cosf(e.t * .8f + e.n) * 4);
                want = norm(to + o) * tmin(sp, len(to + o) * 2);
                e.act = 0;
                if (act && e.cd <= 0 && L < 9 && e.p.y > me.pos.y + 5) {
                    e.st = 1;
                    e.st_t = 0;
                    vec3 q = me.pos + V(me.vel.x, 0, me.vel.z) * .55f;
                    q.y = land.floorAt(q + V(0, .5f, 0));
                    e.aim = canon(q);
                    cue(S_WHOOSH, e.p, .5f, 1.4f);
                }
            } else if (e.st == 1) {
                e.act = tmin(1.0f, e.st_t / .75f);
                if (e.st_t > .75f) e.st = 2, e.st_t = 0;
            } else if (e.st == 2) {
                vec3 d = delta(e.aim, e.p);
                float l = len(d);
                e.v = d * (31 / tmax(l, .1f));
                e.p += e.v * tmin(dt, l / 31);
                if (l < .8f || e.st_t > 1) {
                    e.p = e.aim + V(0, .42f * e.size, 0);
                    e.st = 3;
                    e.st_t = 0;
                    e.v = V(0, 0, 0);
                    if (len(delta(me.pos, e.aim)) < 1.5f) hitMe(FOES[e.kind].dmg, e.p, e.kind);
                    puff(e.aim, V(.55f, .5f, .45f), 5, 2, .3f);
                    cue(S_PECK, e.p, 1, .5f);
                }
                e.p = canon(e.p);
                return;
            } else {
                if (e.st_t > 2.6f) e.st = 0, e.cd = R(2.5f, 4), e.v = V(0, 7, 0);
                return;
            }
            break;
        case E_CHAND: chand(e, to, dir, L, sp, act); return;
        case E_SAUCER:
            if (e.st == 0) { // looks for a run-up
                e.act = approach(e.act, 0, dt * 2);
                vec3 o = to - dir * 15 + V(-dir.z, 0, dir.x) * (sinf(e.n * 2.1f) * 5) + V(0, 6.2f + sinf(e.t * 1.3f) * .5f, 0);
                want = norm(o) * tmin(sp, len(o) * 2);
                if (act && e.cd <= 0 && L > 9 && L < 21) {
                    e.st = 1, e.st_t = 0;
                    e.aim = norm(V(to.x, 0, to.z) + V(me.vel.x, 0, me.vel.z) * .5f);
                    cue(S_POUR, e.p, .8f, 1.3f);
                }
            } else if (e.st == 1) { // and tips the cup
                e.act = tmin(1.0f, e.st_t / .9f);
                want = e.aim * -1.5f;
                if (e.st_t > .9f) e.st = 2, e.st_t = 0, e.leapT = 0;
            } else {
                want = e.aim * 17;
                e.v = e.v + (want - e.v) * tmin(1.0f, 6 * dt);
                if (e.leapT <= 0 && act) {
                    e.leapT = .12f;
                    vec3 q = ground_(e.p + e.aim * .4f);
                    if (zones.size() < 150) zones.push_back({ ZN_TEA, q, 1.35f * e.size, 0, 0, 3.2f, f_(e), 0, R(0, .9f), false, true, E_SAUCER });
                    if (len(delta(me.pos + V(0, .5f, 0), q)) < 1.5f) hitMe(f_(e), q, E_SAUCER);
                    if (fmodf(e.st_t, .4f) < .13f) cue(S_POUR, q, .5f, R(.9f, 1.2f));
                }
                if (e.st_t > 1.7f) e.st = 0, e.cd = R(3, 5), e.n = RI(6);
            }
            break;
        case E_BOOMLOON:
            if (!e.alt) {
                vec3 o = to + V(0, 5.4f, 0);
                want = norm(o) * tmin(sp, len(o) * 1.5f);
                e.act = clampf(1 - L / 6, 0, 1);
                if (act && L < 2.2f && e.cd <= 0) {
                    lastBlame = e.kind;
                    dropBomb(e, false);
                    e.cd = 4;
                }
            } else {
                want = dir * -sp + V(0, 3, 0);
                if (e.cd <= 0) e.alt = false;
            }
            break;
        }
        e.v = e.v + (want - e.v) * tmin(1.0f, 3.2f * dt);
        vec3 n = e.p + e.v * dt;
        if (n.y < g + .7f) n.y = g + .7f;
        // bump along walls rather than through them
        vec3 q = n;
        land.near_(q, .5f, [&](const Shape& s) {
            vec3 m;
            float d = Land::dist(s, delta(q, s.c), m);
            if (d < .5f) n += m * (.5f - d) + V(0, 2.5f * dt, 0);
        });
        e.p = canon(n);
        face(e, e.kind == E_SAUCER && e.st ? e.aim : dir, 6);
    }
    static float f_(const Mob& e) { return FOES[e.kind].dmg; }

    // ---- bosses, the second batch
    static bool inFall(const Mob& e, vec3 p) { // under the fridge when it comes down
        vec3 d = delta(p, e.p), f = dirFrom(e.yaw, 0);
        float u = dot(d, f), w = fabsf(d.x * f.z - d.z * f.x);
        return u > -.5f && u < 6.2f && w < 1.75f && d.y < 1.9f;
    }
    void fridge(Mob& e, vec3 to, vec3 dir, float L, vec3& want, float& turn, bool act) {
        float rage = 1 + .6f * (1 - e.hp / e.max);
        turn = 3;
        if (!act && e.st != 5) {
            want = V(0, 0, 0);
            turn = 0;
            return;
        }
        if (e.st == 0) {
            e.act = approach(e.act, 0, dt * 2);
            e.tip = approach(e.tip, 0, dt * 1.6f);
            if (L < 7) want = want * .3f;
            if (e.tip > .1f) want = V(0, 0, 0);
            if (e.st_t > 2.4f / rage && L < 30) {
                e.n = (e.n + 1) % 3;
                e.st = L < 6.5f ? 4 : 1 + (e.n == 0 ? 2 : e.n - 1); // 1 breath, 2 cubes, 3 leftovers, 4 falls on you
                if (e.st == 1 && L > 17) e.st = 2;
                e.st_t = 0, e.cd = 0, e.look = 0;
                e.aim = dir;
                cue(e.st == 4 ? S_STRETCH : S_WHOOSH, e.p, 1.2f, .5f);
            }
        } else if (e.st == 1) { // leaves the door open
            want = V(0, 0, 0);
            e.act = approach(e.act, 1, dt * 1.7f);
            turn = e.st_t < .8f ? 4.0f : 0;
            if (e.st_t > .8f) {
                e.yaw += clampf(wrapAngle(yawOf(dir) - e.yaw), -.62f * rage * dt, .62f * rage * dt); // slower than you can run
                vec3 f = dirFrom(e.yaw, 0);
                if (e.cd <= 0) {
                    e.cd = .55f;
                    cue(S_SUCK, e.p, 1, 1.5f);
                    float a = e.yaw + R(-.4f, .4f), q = R(5, 15);
                    zones.push_back({ ZN_ICE, ground_(e.p + V(sinf(a) * q, 0, -cosf(a) * q)), 1.9f, 0, 0, 6, 5, 0, R(0, .9f), false, true, E_FRIDGE });
                }
                if (L < 16.5f && dot(dir, f) > .87f && to.y < 5) {
                    me.slowT = .3f;
                    if (e.look++ % 30 == 0) hitMe(12, e.p, E_FRIDGE);
                }
            }
            if (e.st_t > 3.4f) e.st = 0, e.st_t = 0;
        } else if (e.st == 2) { // two trays of ice
            want = V(0, 0, 0);
            e.act = approach(e.act, .8f, dt * 3);
            if (e.st_t > .5f && e.cd <= 0) {
                e.cd = .9f / rage;
                int N = 9;
                float r = 3.4f + 3.4f * (e.look % 3);
                for (int k = 0; k < N; k++) {
                    float a = (k + .5f * (e.look & 1)) * 2 * PI / N;
                    lob(Z_CUBE, e.p + V(0, 3.2f, 0), me.pos + me.vel * .3f + V(sinf(a), 0, cosf(a)) * (e.look % 3 == 0 && k == 0 ? 0.0f : r), 1.25f + k * .03f, 1.8f, 17, ZN_ICE, 5, E_FRIDGE);
                }
                e.look++;
                e.squash = -.1f;
                cue(S_TOAST, e.p, 1, .6f);
            }
            if (e.st_t > 3.1f) e.st = 0, e.st_t = 0;
        } else if (e.st == 3) { // leftovers. some of them are still good
            want = V(0, 0, 0);
            e.act = approach(e.act, 1, dt * 3);
            if (e.st_t > .5f && e.cd <= 0) {
                e.cd = .22f;
                summon.push_back({ -(e.look % 3 ? E_GNASHER : E_SOCK) - 1, e.p + dir * 1.5f });
                if (e.look++ == 4) drop(PK_BURGER, 0, e.p + dir * 2 + V(0, 2, 0));
                cue(S_CHOMP, e.p, .7f, .7f);
            }
            if (e.st_t > 2.0f) e.st = 0, e.st_t = 0;
        } else if (e.st == 4) { // leans, and lets go
            want = V(0, 0, 0);
            turn = e.st_t < .45f ? 5.0f : 0;
            e.act = 0;
            if (e.st_t < .95f)
                e.tip = -.10f * smooth(0, .6f, e.st_t);
            else {
                float u = (e.st_t - .95f) / .30f;
                e.tip = u * u;
                if (u >= 1) {
                    e.tip = 1;
                    e.st = 5, e.st_t = 0;
                    if (inFall(e, me.pos)) hitMe(34, e.p, E_FRIDGE);
                    vec3 c = ground_(e.p + dirFrom(e.yaw, 0) * 3);
                    rings.push_back({ c, 1.5f, 13, 11, 18, false, E_FRIDGE });
                    puff(c, V(.7f, .75f, .8f), 18, 6, 1.0f);
                    breakThings(c, 4);
                    shake = tmax(shake, 1.1f);
                    cue(S_STOMP, c, 1.6f, .6f), cue(S_GLASS, c, 1, .7f);
                    e.stun = 2.6f; // nobody helps it up
                }
            }
        } else {
            want = V(0, 0, 0);
            turn = 0;
            e.tip = 1;
            if (e.stun <= 0) e.st = 0, e.st_t = 0;
        }
    }
    void train(Mob& e, vec3 to, vec3 dir, float L, vec3& want, float& turn, bool act) {
        (void)to;
        float rage = 1 + .5f * (1 - e.hp / e.max);
        vec3 go = norm(V(want.x, 0, want.z) + dir * .01f);
        turn = 9;
        if (!act) {
            want = V(0, 0, 0);
            return;
        }
        auto steer = [&](vec3 t, float k) { // it is a train: it goes round corners, not on the spot
            float a = yawOf(e.aim), b = wrapAngle(yawOf(t) - a);
            e.aim = dirFrom(a + clampf(b, -k * dt, k * dt), 0);
        };
        auto wall = [&](float q) {
            vec3 n = e.p + e.aim * q;
            return wide(Land::I((int)floorf(n.x / CELL), (int)floorf(n.z / CELL))) != 0;
        };
        if (fmodf(e.t, .16f) < dt) puff(e.p + dirFrom(e.yaw, 0) + V(0, 3.2f, 0), V(.75f, .74f, .78f), 1, .8f, .45f, 1.1f);
        if (e.st == 0) { // rolls past, close
            e.act = 0;
            steer(L > 9 ? go : norm(dir + V(-dir.z, 0, dir.x) * 1.2f), wall(4) ? 4.5f : 1.7f);
            want = e.aim * (FOES[E_TRAIN].speed * .8f * sqrtf(rage));
            if (e.st_t > 3.0f / rage && L < 30) {
                e.n = (e.n + 1) % 3;
                e.st = 1 + e.n; // 1 express, 2 circle line, 3 everybody out
                e.st_t = 0, e.cd = 0, e.look = 0;
                cue(S_HOOT, e.p, 1.2f, e.st == 1 ? 1.15f : e.st == 2 ? .9f : 1);
            }
        } else if (e.st == 1) {
            e.act = tmin(1.0f, e.st_t / 1.0f);
            steer(dir, 5);
            want = e.aim * 1.5f;
            if (e.st_t > 1.0f) e.st = 4, e.st_t = 0;
        } else if (e.st == 4) { // does not stop at this station
            turn = 0;
            steer(dir, .45f);
            e.yaw = yawOf(e.aim);
            want = e.aim * (23 * sqrtf(rage));
            vec3 n = e.p + e.aim * 3.0f;
            if (wall(3.0f) && !land.walk(n.x + e.aim.x, n.z + e.aim.z)) {
                e.st = 0, e.st_t = 0;
                e.stun = 2.4f;
                want = V(0, 0, 0);
                e.v = e.aim * -5;
                cue(S_CRASH, e.p, 1.4f, .5f);
                shake = tmax(shake, .8f);
                sparks(n + V(0, 1, 0), V(1.4f, 1, .5f), 30, 12, .06f);
            }
            if (e.st_t > 1.8f) e.st = 0, e.st_t = 0;
        } else if (e.st == 2) { // round and round you, dropping coals
            float R0 = lerpf(13, 6.5f, clampf(e.st_t / 5, 0, 1));
            vec3 t = V(-dir.z, 0, dir.x) * (dot(V(-dir.z, 0, dir.x), e.aim) < 0 ? -1.0f : 1.0f);
            steer(norm(t + dir * clampf((L - R0) * .22f, -.9f, 1.2f)), wall(3) ? 6.0f : 2.8f);
            want = e.aim * (14.5f * sqrtf(rage));
            if (e.cd <= 0 && zones.size() < 170) e.cd = .13f, zones.push_back({ ZN_FIRE, e.long_ ? e.tail[3] : e.p, 1.3f, 0, 0, 2.6f, 5, 0, R(0, .9f), false, true, E_TRAIN });
            if (e.st_t > 5.5f) e.st = 0, e.st_t = 0;
        } else { // all change
            steer(go, 1.2f);
            want = e.aim * 3;
            e.act = .5f + .5f * sinf(e.t * 12);
            if (e.cd <= 0) {
                e.cd = .28f / rage;
                vec3 c = e.long_ ? e.tail[e.look % 4] : e.p;
                if (e.look % 2 == 0) summon.push_back({ -E_GNASHER - 1, c });
                lob(Z_TOASTER, c + V(0, 1.5f, 0), me.pos + me.vel * R(0, 1) + V(R(-5, 5), 0, R(-5, 5)), 1.3f, 2.2f, 17, -1, 5, E_TRAIN);
                e.look++;
                cue(S_TOAST, c, .7f, .6f);
            }
            if (e.st_t > 2.2f) e.st = 0, e.st_t = 0;
        }
    }
    void piano(Mob& e, vec3 to, vec3 dir, float L, vec3& want, float& turn, bool act) {
        (void)to;
        float rage = 1 + .6f * (1 - e.hp / e.max);
        turn = 4;
        if (!act) {
            want = V(0, 0, 0);
            return;
        }
        if (e.st == 0) {
            want = want * rage;
            e.act = approach(e.act, 0, dt * 2);
            if (e.st_t > 2.5f / rage && L < 32) {
                e.n = (e.n + 1) % 3;
                e.st = 1 + e.n; // 1 scales, 2 strings, 3 gallop
                e.st_t = 0, e.cd = .5f, e.look = 0;
                cue(S_CHORD, e.p, 1.2f, e.st == 1 ? 1.2f : e.st == 2 ? .9f : .7f);
            }
        } else if (e.st == 1) { // scales: each key runs down the street
            want = V(0, 0, 0);
            e.act = approach(e.act, .7f, dt * 3);
            if (e.cd <= 0 && e.look < 4) {
                e.cd = 1.05f / rage;
                float a0 = yawOf(dir) + (e.look & 1 ? .24f : 0);
                for (int j = -2; j <= 2; j++)
                    for (int k = 0; k < 8; k++) {
                        float a = a0 + j * .48f, q = 3.5f + k * 2.7f;
                        zones.push_back({ ZN_BLAST, ground_(e.p + V(sinf(a) * q, 0, -cosf(a) * q)), 1.35f + k * .10f, 0, .70f + k * .085f, 0, 19, 0, 0, false, true, E_PIANO });
                    }
                for (int k = 0; k < 4; k++) cue(S_KEY, e.p, .8f, powf(2, ((e.look * 5 + k * 4) % 12) / 12.0f));
                e.look++;
                e.squash = -.08f;
            }
            if (e.look >= 4 && e.st_t > 4.6f / rage) e.st = 0, e.st_t = 0;
        } else if (e.st == 2) { // its strings go across the street, and then they snap
            want = V(0, 0, 0);
            e.act = approach(e.act, 1, dt * 3);
            if (e.cd <= 0 && e.look < 3) {
                e.cd = 1.45f / rage;
                float a = R(0, PI);
                int N = 4 + e.look;
                for (int k = 0; k < N; k++) {
                    vec3 s = V(cosf(a), 0, sinf(a)) * ((k - (N - 1) * .5f) * 3.1f + (k ? R(-.5f, .5f) : 0));
                    zones.push_back({ ZN_STRING, ground_(me.pos + V(me.vel.x, 0, me.vel.z) * .3f + s), 17, 0, 1.05f, .2f, 22, 0, a + (e.look == 2 ? (k & 1 ? .5f : -.5f) : 0), false, true, E_PIANO });
                }
                cue(S_STRETCH, me.pos, .8f, 1.3f);
                e.look++;
            }
            if (e.look >= 3 && e.st_t > 5.0f / rage) e.st = 0, e.st_t = 0;
        } else { // three bars of gallop
            want = V(0, 0, 0);
            e.act = .3f + .5f * fabsf(sinf(e.t * 9));
            if (e.up && e.leapT <= 0) e.up = false, e.p = ground_(e.p); // caught on something
            if (!e.up) {
                if (e.look & 1) { // just came down
                    e.look++;
                    e.cd = .42f / rage;
                    e.squash = .3f;
                    if (L < 4.4f && me.pos.y - e.p.y < 3) hitMe(FOES[E_PIANO].dmg, e.p, E_PIANO);
                    rings.push_back({ e.p, 1.5f, 11, 11, 18, false, E_PIANO });
                    puff(e.p, V(.6f, .55f, .5f), 10, 5, .8f);
                    breakThings(e.p, 4);
                    shake = tmax(shake, .7f);
                    cue(S_CHORD, e.p, 1.1f, R(.6f, .8f)), cue(S_STOMP, e.p, 1, .8f);
                } else if (e.look >= 6)
                    e.st = 0, e.st_t = 0;
                else if (e.cd <= 0) {
                    vec3 d = delta(landing(me.pos + V(me.vel.x, 0, me.vel.z) * .4f), e.p);
                    float l = sqrtf(d.x * d.x + d.z * d.z), T = .85f;
                    if (l > 15) d = d * (15 / l), d.y = land.ground(e.p.x + d.x, e.p.z + d.z) - e.p.y;
                    zones.push_back({ ZN_BLAST, ground_(e.p + d), 4.4f, 0, T, -1, 0, 0, 0, false, false, E_PIANO });
                    e.v = V(d.x / T, (d.y + .5f * 20 * T * T) / T, d.z / T);
                    e.up = true;
                    e.leapT = 1.6f;
                    e.look++;
                    e.squash = -.3f;
                }
            }
        }
    }
    vec3 landing(vec3 q) { // the nearest spot with room for something big
        int bx = (int)floorf(q.x / CELL), bz = (int)floorf(q.z / CELL);
        for (int rr = 0; rr < 14; rr++)
            for (int k = 0; k < (rr ? rr * 8 : 1); k++) {
                float a = 2 * PI * k / tmax(1, rr * 8);
                int c = Land::I(bx + (int)roundf(cosf(a) * rr), bz + (int)roundf(sinf(a) * rr));
                if (!wide(c)) return rr ? ground_(V((c & 255) * CELL + 1, 0, (c >> 8) * CELL + 1)) : ground_(q);
            }
        return ground_(q);
    }
    static const int WALTZ = 6;
    static vec3 waltzAt(const Mob& e, int k) { // six lights that dance around where you stood
        float q = e.st_t * .9f, a = q * (k & 1 ? 1.0f : -1.0f) + k * PI / 3, r = 2.2f + 8.5f * fabsf(sinf(q * .8f + (k & 1) * .7f));
        return canon(e.aim + V(sinf(a) * r, 0, cosf(a) * r));
    }
    void chand(Mob& e, vec3 to, vec3 dir, float L, float sp, bool act) { // hangs from nothing at all
        float rage = 1 + .6f * (1 - e.hp / e.max), g = land.ground(e.p.x, e.p.z), sky = tmax(g, me.pos.y) + 7.5f;
        vec3 want = V(0, 0, 0);
        if (e.st == 0) {
            e.act = approach(e.act, 0, dt * 2);
            vec3 o = to - dir * 6.5f + V(-dir.z, 0, dir.x) * (sinf(e.t * .5f) * 5);
            o.y = sky - e.p.y;
            want = norm(o) * tmin(sp, len(o) * 1.6f);
            if (act && e.st_t > 2.4f / rage && L < 24) {
                e.n = (e.n + 1) % 4;
                e.st = e.n == 0 ? 4 : e.n; // 1 crystals, 2 comes down, 3 waltz, 4 guests
                e.st_t = 0, e.cd = .4f, e.look = 0;
                e.aim = ground_(me.pos);
                cue(e.st == 3 ? S_CHORD : S_GLASS, e.p, 1.1f, e.st == 3 ? 1.5f : .8f);
            }
        } else if (e.st == 1) {
            e.act = 1;
            want = V(0, (sky - e.p.y) * 2, 0);
            if (e.cd <= 0) {
                e.cd = .15f / rage;
                vec3 q = me.pos + me.vel * R(0, 1.2f) + V(R(-6, 6), 0, R(-6, 6));
                lob(Z_CRYSTAL, e.p + V(R(-1.4f, 1.4f), -.4f, R(-1.4f, 1.4f)), q, 1.15f, 1.8f, 18, -1, 2.5f, E_CHAND);
                if (e.look++ % 3 == 0) cue(S_GLASS, e.p, .4f, R(1.4f, 1.9f));
            }
            if (e.st_t > 3) e.st = 0, e.st_t = 0;
        } else if (e.st == 2) { // finds the spot above your head
            e.act = tmin(1.0f, e.st_t / 1.4f);
            if (e.st_t < 1.15f) e.aim = ground_(me.pos + V(me.vel.x, 0, me.vel.z) * .25f);
            vec3 o = delta(e.aim + V(0, 9, 0), e.p);
            want = o * 3.2f;
            if (len(want) > 24) want = norm(want) * 24;
            if (e.st_t > 1.6f && act) e.st = 5, e.st_t = 0, cue(S_WHOOSH, e.p, 1.2f, .6f);
        } else if (e.st == 5) { // and is dropped
            e.v = V(0, e.v.y - 60 * dt, 0);
            e.p += e.v * dt;
            if (e.p.y < g + 1.15f) {
                e.p.y = g + 1.15f;
                e.st = 6, e.st_t = 0;
                e.stun = 2.6f;
                e.v = V(0, 0, 0);
                vec3 c = ground_(e.p);
                if (L < 4.4f && me.pos.y - g < 3) hitMe(34, c, E_CHAND);
                rings.push_back({ c, 1.5f, 15, 12, 20, false, E_CHAND });
                for (int k = 0; k < 9; k++) {
                    float a = k * 2 * PI / 9;
                    lob(Z_CRYSTAL, c + V(0, 1.5f, 0), c + V(sinf(a), 0, cosf(a)) * 9.5f, .95f, 1.6f, 15, -1, 3.5f, E_CHAND);
                }
                breakThings(c, 4.5f);
                puff(c, V(.7f, .68f, .7f), 16, 6, .9f);
                sparks(c + V(0, 1, 0), V(1.2f, 1.4f, 1.6f), 34, 12, .05f);
                shake = tmax(shake, 1.1f);
                cue(S_GLASS, c, 1.4f, .5f), cue(S_CRASH, c, 1.2f, .6f);
            }
            e.p = canon(e.p);
            return;
        } else if (e.st == 6) {
            e.act = 0;
            if (e.stun <= 0) e.st = 0, e.st_t = 0;
            return;
        } else if (e.st == 3) {
            e.act = tmin(1.0f, e.st_t);
            vec3 o = delta(e.aim + V(0, sky - e.aim.y, 0), e.p);
            want = o * 1.5f;
            if (act && e.st_t > .9f)
                for (int k = 0; k < WALTZ; k++) {
                    vec3 d = delta(me.pos, waltzAt(e, k));
                    if (d.x * d.x + d.z * d.z < 1.5f * 1.5f && fabsf(me.pos.y - e.aim.y) < 5) hitMe(17, e.aim, E_CHAND);
                }
            if (fmodf(e.st_t, .62f) < dt) cue(S_KEY, e.aim, .7f, (int)(e.st_t / .62f) % 3 ? 1.5f : 1);
            if (e.st_t > 6) e.st = 0, e.st_t = 0;
        } else { // some friends of hers
            e.act = .6f;
            if (e.cd <= 0 && e.look < 8) {
                e.cd = .14f, e.look++;
                summon.push_back({ e.look % 4 ? E_BOOKBAT : E_BROLLY, e.p + V(R(-2, 2), 0, R(-2, 2)) });
            }
            if (e.st_t > 1.8f) e.st = 0, e.st_t = 0;
        }
        if (!act) want = V(0, 0, 0);
        e.v = e.v + (want - e.v) * tmin(1.0f, (e.st == 2 ? 8 : 2.6f) * dt);
        vec3 n = e.p + e.v * dt;
        n.y = tmax(n.y, g + 1.8f);
        const vec3 at = n;
        land.near_(at, 1.7f, [&](const Shape& s) {
            vec3 m;
            float d = Land::dist(s, delta(at, s.c), m);
            if (d < 1.7f) n += m * ((1.7f - d) * .4f) + V(0, 5 * dt, 0);
        });
        e.p = canon(n);
        face(e, dir, 4);
    }

    // ---- bosses
    void van(Mob& e, vec3 to, vec3 dir, float L, vec3& want, float& turn, bool act) {
        (void)to;
        if (!act) {
            want = V(0, 0, 0);
            return;
        }
        float rage = 1 + .5f * (1 - e.hp / e.max);
        if (e.st == 0) {
            e.act = 0;
            if (e.st_t > 2.8f / rage && L < 34) e.st = (e.n = (e.n + 1) % 3) == 2 ? 3 : 1, e.st_t = 0, cue(S_JINGLE, e.p, .9f, e.st == 1 ? 1.2f : .9f);
        } else if (e.st == 1) {
            want = dir * -2.0f;
            turn = 12;
            e.act = tmin(1.0f, e.st_t / .8f);
            e.aim = dir;
            if (e.st_t > .8f) e.st = 2, e.st_t = 0, e.cd = 0;
        } else if (e.st == 2) {
            turn = 0;
            e.aim = norm(e.aim + dir * (.7f * dt));
            e.yaw = yawOf(e.aim);
            want = e.aim * (21 * sqrtf(rage));
            if (e.cd <= 0) e.cd = .11f, zones.push_back({ ZN_ICE, e.p - e.aim * 2, 1.9f, 0, 0, 7, 5, 0, R(0, .9f), false, true });
            vec3 n = e.p + e.aim * 2.6f;
            bool wall = wide(Land::I((int)floorf(n.x / CELL), (int)floorf(n.z / CELL))) && !land.walk(n.x + e.aim.x, n.z + e.aim.z);
            if (wall) {
                e.st = 0;
                e.st_t = 0;
                e.stun = 2.6f;
                e.v = e.aim * -6;
                want = V(0, 0, 0);
                cue(S_CRASH, e.p, 1.4f, .6f);
                shake = tmax(shake, .7f);
                sparks(n + V(0, 1, 0), V(1.4f, 1, .5f), 30, 12, .06f);
            }
            if (e.st_t > 1.7f) e.st = 0, e.st_t = 0;
        } else {
            want = V(0, 0, 0);
            if (e.cd <= 0) {
                e.cd = .16f / rage;
                e.squash = -.12f;
                vec3 q = me.pos + me.vel * R(0, 1) + V(R(-6, 6), 0, R(-6, 6));
                lob(I_GEM, e.p + V(0, 4.4f, 0), q, 1.35f, 2.3f, 17, ZN_ICE, 7);
                cue(S_TOAST, e.p, .6f, .7f);
            }
            if (e.st_t > 1.8f) e.st = 0, e.st_t = 0;
        }
    }
    void clock(Mob& e, vec3 to, vec3 dir, float L, vec3& want, float& turn) {
        (void)to;
        float rage = 1 + .6f * (1 - e.hp / e.max);
        turn = 4;
        if (e.st == 0) {
            e.act = 0;
            if (e.st_t > 3.0f / rage && L < 26) {
                e.n = (e.n + 1) % 3;
                e.st = 1 + e.n;
                e.st_t = 0;
                e.cd = 0;
                if (e.st == 1) e.aim.x = yawOf(dir) + PI * .5f, cue(S_GONG, e.p, 1);
            }
        } else if (e.st == 1) { // the hands come round. they lie knee-high: jump
            want = V(0, 0, 0);
            float w = .95f * rage;
            if (e.st_t > .9f) e.aim.x += w * dt;
            e.act = tmin(1.0f, e.st_t / .9f);
            if (e.st_t > .9f && me.pos.y - e.p.y < 1.15f)
                for (int k = 0; k < 2; k++) {
                    vec3 h = dirFrom(k ? -e.aim.x * .6f + 1 : e.aim.x, 0), d = delta(me.pos, e.p);
                    float u = dot(d, h), len_ = k ? 11.0f : 17.0f;
                    if (u > 0 && u < len_ && fabsf(d.x * h.z - d.z * h.x) < .6f) hitMe(FOES[E_CLOCK].dmg, e.p, E_CLOCK);
                }
            if (e.st_t > 7.5f) e.st = 0, e.st_t = 0;
        } else if (e.st == 2) { // strikes: three waves
            want = V(0, 0, 0);
            if (e.cd <= 0) {
                e.cd = .95f / rage;
                e.squash = .22f;
                rings.push_back({ e.p, 1, 19, 11.5f, 22, false });
                cue(S_GONG, e.p, 1.2f, .8f);
                cue(S_STOMP, e.p, 1);
                shake = tmax(shake, .4f);
            }
            if (e.st_t > 3.2f) e.st = 0, e.st_t = 0;
        } else {
            want = V(0, 0, 0);
            if (e.cd <= 0) {
                e.cd = 9;
                cue(S_RING, e.p, 1.2f, .7f);
                for (int k = 0; k < 3; k++) summon.push_back({ E_RINGER, e.p + dirFrom(k * 2.1f, 0) * 3 });
                for (int k = 0; k < 12; k++) {
                    float a = k * PI / 6;
                    zones.push_back({ ZN_BLAST, ground_(me.pos + V(sinf(a), 0, cosf(a)) * (k % 3 == 0 ? 2.5f : 6.5f)), 2.4f, 0, 1.0f + k * .11f, 0, 22, 0, 0, false, true });
                }
            }
            if (e.st_t > 1.6f) e.st = 0, e.st_t = 0;
        }
    }
    vec3 ground_(vec3 p) {
        p.y = land.ground(p.x, p.z);
        return canon(p);
    }
    void king(Mob& e, vec3 to, vec3 dir, float L, vec3& want, float& turn) {
        float rage = 1 + .7f * (1 - e.hp / e.max);
        turn = 5;
        e.act = tmax(0.0f, e.act - dt * 1.5f);
        if (e.st == 0) {
            want = want * rage;
            if (e.st_t > 2.2f / rage) {
                e.n = (e.n + 1) % 4;
                e.st = e.n == 3 ? 3 : 1;
                e.st_t = 0;
                e.cd = 0;
                e.aim = ground_(me.pos + V(me.vel.x, 0, me.vel.z) * .8f);
                if (e.st == 1) zones.push_back({ ZN_BLAST, e.aim, 5.2f, 0, 1.45f, -1, 0, 0, 0, false, false });
            }
        } else if (e.st == 1) { // up it goes; the circle shows where it comes down
            want = V(0, 0, 0);
            e.squash = .4f;
            if (e.st_t > .55f) {
                vec3 d = delta(e.aim, e.p);
                float T = .9f;
                e.v = V(d.x / T, (d.y + .5f * 20 * T * T) / T, d.z / T);
                e.up = true;
                e.st = 2;
                e.st_t = 0;
                e.squash = -.4f;
                cue(S_WHOOSH, e.p, 1.2f, .5f);
            }
        } else if (e.st == 2) {
            e.act = 1;
            if (!e.up || e.st_t > 2.5f) {
                e.up = false;
                e.p.y = land.ground(e.p.x, e.p.z);
                e.st = 0;
                e.st_t = 0;
                e.squash = .5f;
                if (L < 6 && me.pos.y - e.p.y < 3) hitMe(FOES[E_KING].dmg, e.p, E_KING);
                rings.push_back({ e.p, 2, 15, 12.5f, 20, false });
                puff(e.p, V(.6f, .55f, .5f), 16, 6, 1.0f);
                breakThings(e.p, 6);
                shake = tmax(shake, 1.0f);
                cue(S_STOMP, e.p, 1.5f, .7f);
                cue(S_CHOMP, e.p, 1.2f, .5f);
            }
        } else { // spits out the children
            want = V(0, 0, 0);
            e.act = .7f + .3f * sinf(e.t * 20);
            if (e.cd <= 0) {
                e.cd = .16f;
                summon.push_back({ -E_GNASHER - 1, e.p });
                cue(S_CHOMP, e.p, .7f, 1.4f);
            }
            if (e.st_t > 1.7f) e.st = 0, e.st_t = 0;
        }
        (void)to;
        (void)dir;
    }
    void house(Mob& e, vec3 to, vec3 dir, float L, vec3& want, float& turn) {
        (void)to;
        float rage = 1 + .8f * (1 - e.hp / e.max);
        turn = 2.2f;
        bool lost;
        vec3 w = walkDir(e.p, true, lost);
        want = L > 9 ? w * (FOES[E_HOUSE].speed * rage) : V(0, 0, 0);
        int step = (int)(e.walk / PI);
        if (step != e.look) { // every step shakes the street
            e.look = step;
            cue(S_STOMP, e.p, 1.2f, .55f);
            shake = tmax(shake, clampf(.7f - L * .015f, 0, .6f));
            if (e.st == 0 && L < 24) rings.push_back({ e.p + V(-dir.z, 0, dir.x) * (step & 1 ? 3.5f : -3.5f), .8f, 11, 10, 20, false });
        }
        if (e.st == 0) {
            e.act = approach(e.act, 0, dt * 2);
            if (lost && e.st_t > 4) e.st = 4, e.st_t = 0;
            if (e.st_t > 2.6f / rage && L < 40) {
                e.n = (e.n + 1) % 4;
                e.st = e.n == 3 ? 4 : 1 + e.n;
                e.st_t = 0;
                e.cd = 0;
            }
        } else if (e.st == 1) { // breathes in
            want = V(0, 0, 0);
            e.act = approach(e.act, 1, dt * 2);
            if (e.st_t > .5f && L < 30) {
                me.vel += dir * (-24.0f * dt * (me.ground ? 1.7f : 1.0f));
                if (e.cd <= 0) e.cd = 1.1f, cue(S_SUCK, e.p, 1.3f, .6f);
                if (L < 6.5f && fabsf(me.pos.y - e.p.y) < 7) {
                    hitMe(38, e.p, E_HOUSE);
                    me.vel = dir * 24 + V(0, 8, 0);
                    e.st = 0, e.st_t = 0;
                    cue(S_CHOMP, e.p, 1.4f, .4f);
                }
            }
            if (e.st_t > 4.2f) e.st = 0, e.st_t = 0;
        } else if (e.st == 2) { // throws out the furniture
            want = V(0, 0, 0);
            e.act = 1;
            if (e.cd <= 0) {
                e.cd = .17f / rage;
                static const int M[4] = { Z_TOASTER, Z_TV, Z_CONE, I_BOX };
                vec3 q = me.pos + me.vel * R(0, 1.2f) + V(R(-8, 8), 0, R(-8, 8));
                lob(M[RI(4)], e.p + dirFrom(e.yaw, 0) * 3 + V(0, 5, 0), q, 1.4f, 2.9f, 22, -1, 6);
                cue(S_TOAST, e.p, .8f, .5f);
            }
            if (e.st_t > 2.6f) e.st = 0, e.st_t = 0;
        } else if (e.st == 3) { // the chimney
            want = want * .5f;
            if (e.cd <= 0) {
                e.cd = .26f / rage;
                vec3 q = me.pos + V(R(-13, 13), 0, R(-13, 13));
                if (R() < .35f) q = me.pos;
                lob(I_COIN, e.p + V(2, 12, 0), q, 2.0f, 2.3f, 18, ZN_FIRE, 12);
                puff(e.p + V(2, 12.5f, 1), V(.2f, .17f, .18f), 2, 2, .9f, 1.2f);
            }
            if (e.st_t > 4) e.st = 0, e.st_t = 0;
        } else if (e.st == 4) { // jumps the block
            want = V(0, 0, 0);
            e.squash = tmin(.5f, e.st_t);
            if (e.st_t > .9f) {
                vec3 q = me.pos;
                int bx = (int)floorf(q.x / CELL), bz = (int)floorf(q.z / CELL), got = -1;
                for (int rr = 0; rr < 14 && got < 0; rr++)
                    for (int k = 0; k < (rr ? rr * 8 : 1) && got < 0; k++) {
                        float a = 2 * PI * k / tmax(1, rr * 8);
                        int c = Land::I(bx + (int)roundf(cosf(a) * rr), bz + (int)roundf(sinf(a) * rr));
                        if (!wide(c)) got = c;
                    }
                if (got >= 0) q = V((got & 255) * CELL + 1, 0, (got >> 8) * CELL + 1);
                e.aim = ground_(q);
                vec3 d = delta(e.aim, e.p);
                float T = 1.7f;
                e.v = V(d.x / T, (d.y + 10 * T * T) / T, d.z / T);
                e.up = true;
                e.st = 5;
                e.st_t = 0;
                zones.push_back({ ZN_BLAST, e.aim, 8.5f, 0, T, -1, 0, 0, 0, false, false });
                cue(S_WHOOSH, e.p, 1.4f, .4f);
            }
        } else if (e.st == 5) {
            if (!e.up || e.st_t > 3) {
                e.up = false;
                e.p = e.aim;
                e.st = 0;
                e.st_t = 0;
                e.squash = .5f;
                if (L < 8.5f && me.pos.y - e.p.y < 6) hitMe(42, e.p, E_HOUSE);
                for (int k = 0; k < 2; k++) rings.push_back({ e.p, 4.0f - k * 5, 24, 13, 24, false });
                puff(e.p, V(.6f, .55f, .5f), 24, 9, 1.6f);
                breakThings(e.p, 9);
                shake = 1.5f;
                cue(S_STOMP, e.p, 2, .4f);
            }
        }
    }

    // ---------------------------------------------------------------- things on the ground and in the air
    void hazards() {
        for (size_t i = 0; i < lobs.size(); i++) {
            Lob& l = lobs[i];
            l.t += dt;
            l.spin += dt * 7;
            float u = clampf(l.t / l.T, 0, 1);
            vec3 d = delta(l.b, l.a);
            l.p = canon(l.a + (l.h < 0 ? V(d.x * u, d.y * u * u, d.z * u) : V(d.x * u, d.y * u + 4 * l.h * u * (1 - u), d.z * u)));
            if (l.t < l.T) continue;
            Lob q = l;
            lobs[i] = lobs.back();
            lobs.pop_back();
            i--;
            if (q.then == -3) // popped by me: hurts only them
                blast(q.b + V(0, .5f, 0), q.r, q.dmg, true, false, 12, 0, true);
            else if (q.then == -2)
                zones.push_back({ ZN_BLAST, q.b, q.r, 0, .75f, 0, q.dmg, 0, 1, true, true });
            else {
                if (len(delta(chest(), q.b + V(0, .6f, 0))) < q.r + .2f) hitMe(q.dmg, q.b, q.who >= 0 ? q.who : q.mesh == Z_TOAST ? (int)E_POPPER : q.then == ZN_ICE ? (int)E_VAN : (int)E_HOUSE);
                puff(q.b, V(.5f, .45f, .42f), 4, 2, .4f);
                if (q.mesh == Z_CRYSTAL || q.mesh == Z_CUBE) sparks(q.b + V(0, .3f, 0), V(1.0f, 1.3f, 1.5f), 6, 6), cue(S_GLASS, q.b, .35f, R(1.2f, 1.7f));
                bits(q.b + V(0, .2f, 0), q.mesh == Z_CRYSTAL || q.mesh == Z_CUBE ? V(.75f, .88f, 1.0f) : q.mesh == Z_TOAST ? V(.6f, .36f, .16f) : q.then == ZN_ICE ? V(.98f, .8f, .86f) : V(.6f, .5f, .4f), 7, 5);
                cue(S_SPLAT, q.b, .5f, R(.8f, 1.2f));
                if (q.then >= 0) zones.push_back({ q.then, q.b, q.r * .85f, 0, 0, q.then == ZN_FIRE ? 2.6f : 6.0f, 5, 0, R(0, .9f), false, true, q.who });
            }
        }
        for (size_t i = 0; i < zones.size(); i++) {
            Zone& z = zones[i];
            z.t += dt;
            z.tick -= dt;
            bool gone = false;
            vec3 d = delta(me.pos, z.p);
            bool in = d.x * d.x + d.z * d.z < z.r * z.r && d.y < 1.2f && d.y > -1;
            if (z.kind == ZN_BLAST) {
                if (z.t >= z.delay) {
                    gone = true;
                    if (z.life >= 0) {
                        const Zone q = z; // a blast can add zones, and then z is somewhere else
                        bool balloon = q.seed > .5f, mineToo = q.seed > .1f && !balloon, car = mineToo && q.seed > .25f;
                        lastBlame = q.who >= 0 ? q.who : balloon ? (int)E_BOOMLOON : mineToo ? -1 : (int)E_CLOCK;
                        if (q.foes) blast(q.p + V(0, .4f, 0), q.r, (60 + 15 * minute()) * (car ? 2.4f : 1) * (mineToo ? st.dmg : 1), true, false, car ? 17.0f : 12.0f, mineToo ? &handW : 0, balloon);
                        else if (q.who == E_PIANO) { // a note, and not a bomb
                            glow(q.p + V(0, .5f, 0), V(1.4f, .8f, .4f), q.r * .75f, .22f);
                            sparks(q.p + V(0, .2f, 0), V(1.5f, .9f, .4f), 3, 7);
                            shake = tmax(shake, .15f);
                            if (R() < .3f) cue(S_KEY, q.p, .35f, R(.5f, 2));
                        } else blast(q.p + V(0, .4f, 0), q.r, 0, false, false);
                        if (q.me && len(delta(chest(), q.p + V(0, .4f, 0))) < q.r + .3f) hitMe(q.dmg, q.p, lastBlame);
                    }
                }
            } else if (z.kind == ZN_STRING) {
                if (z.t >= z.delay && z.tick > -900) { // twang. once
                    z.tick = -1000;
                    vec3 a = dirFrom(z.seed, 0), h = V(0, .9f, 0);
                    float u = dot(d, a), w = fabsf(d.x * a.z - d.z * a.x);
                    if (fabsf(u) < z.r && w < .62f && d.y < 1.3f && d.y > -1.6f) hitMe(z.dmg, z.p, z.who);
                    bolt(z.p + h - a * z.r, z.p + h + a * z.r, V(1.5f, .95f, .4f), .05f, .22f);
                    cue(S_TWANG, z.p, .8f, R(.5f, .9f));
                }
                gone = z.t > z.delay + z.life;
            } else {
                gone = z.t > z.life;
                if (z.kind == ZN_TEA && in) hitMe(6, z.p, z.who);
                if (z.kind == ZN_PAINT && z.tick <= 0) {
                    z.tick = .32f;
                    WSlot* g = gun(WP_PAINT);
                    nearMobs(z.p + V(0, .4f, 0), z.r, [&](Mob& e, float) {
                        if (FOES[e.kind].fly > 0 && e.p.y - z.p.y > 1.4f) return;
                        e.slow = .5f;
                        hurt(e, z.dmg, V(0, 0, 0), 0, g);
                    });
                }
                if (z.kind == ZN_FIRE && in) hitMe(6, z.p, z.who >= 0 ? z.who : E_POPPER);
                if (z.kind == ZN_ICE && in) {
                    me.slowT = .25f;
                    if (z.tick <= 0) z.tick = .9f, hitMe(5, z.p, z.who >= 0 ? z.who : E_VAN);
                }
            }
            if (gone) {
                zones[i] = zones.back();
                zones.pop_back();
                i--;
            }
        }
        for (size_t i = 0; i < rings.size(); i++) {
            Ring& r = rings[i];
            r.r += r.v * dt;
            if (!r.hit && r.dmg > 0) {
                vec3 d = delta(me.pos, r.p);
                float l = sqrtf(d.x * d.x + d.z * d.z);
                if (fabsf(l - r.r) < .55f + r.v * dt && d.y < .75f && d.y > -2.5f && r.r < r.maxR) {
                    r.hit = true;
                    hitMe(r.dmg, r.p, r.who >= 0 ? r.who : E_WASHER);
                }
            }
            if (r.r > r.maxR) rings[i] = rings.back(), rings.pop_back(), i--;
        }
        for (size_t i = 0; i < pulses.size(); i++) {
            Pulse& p = pulses[i];
            float was = p.r;
            p.r += 21 * dt;
            p.p = me.pos;
            if (p.r > 0) {
                WSlot* g = gun(WP_BOOMBOX);
                int n = 0;
                nearMobs(chest(), tmin(p.r, p.maxR), [&](Mob& e, float) {
                    if (e.pulse >= p.id) return; // each beat once: the later one has the higher number
                    e.pulse = p.id;
                    vec3 d = delta(e.p, me.pos);
                    d.y = .6f;
                    hurt(e, p.dmg, norm(d), 9, g);
                    n++;
                });
                if (g && g->evo && n) me.hp = tmin(me.maxHp, me.hp + .25f * n);
            }
            (void)was;
            if (p.r > p.maxR) pulses[i] = pulses.back(), pulses.pop_back(), i--;
        }
    }
    void addXp(int v) {
        me.xp += v;
        while (me.xp >= me.need) {
            me.xp -= me.need;
            me.level++;
            me.need += me.level < 10 ? 6 : me.level < 20 ? 10 : me.level < 40 ? 20 : 34;
            owed++;
            if (me.level == 50) chore(H_LEVEL50);
        }
    }
    float gemRun = 0;
    void pickUp() {
        float R0 = 3.6f * st.magnet;
        gemRun = tmax(0.0f, gemRun - dt * 2);
        for (size_t i = 0; i < picks.size(); i++) {
            Pick& q = picks[i];
            q.age += dt;
            bool gone = q.val < 0;
            vec3 d = delta(chest() - V(0, .3f, 0), q.p);
            float l = len(d);
            if (!q.pull && q.age > .35f && l < (q.kind == PK_BOX ? 1.6f : q.kind == PK_CASE ? 2.2f : R0)) q.pull = true;
            if (q.pull) {
                q.v = q.v + (norm(d) * (13 + q.age * 3 + len(me.vel)) - q.v) * tmin(1.0f, 10 * dt);
                q.p += q.v * dt;
                if (l < .75f) {
                    gone = true;
                    take(q);
                }
            } else if (!q.down) {
                q.v.y -= 16 * dt;
                if (q.kind == PK_CASE) q.v = V(sinf(q.age * 1.3f) * .5f, -3.6f, cosf(q.age * 1.1f) * .5f);
                q.p += q.v * dt;
                float g = land.floorAt(q.p + V(0, .5f, 0)) + .30f;
                if (q.p.y < g) q.p.y = g, q.down = true;
            }
            q.p = canon(q.p);
            if (gone) {
                picks[i] = picks.back();
                picks.pop_back();
                i--;
                if (mode != MD_PLAY) break;
            }
        }
    }
    float xpFrac = 0;
    void take(const Pick& q) {
        switch (q.kind) {
        case PK_GEM: {
            xpFrac += q.val * st.growth * (1 + .08f * hand.rank + (hand.frenzy > 0 ? 1 : 0));
            int v = (int)xpFrac;
            xpFrac -= v;
            addXp(v);
            gemRun = tmin(gemRun + 1, 14.0f);
            if (dare == 2) dareHave++;
            cueHere(S_GEM, .22f, .9f + gemRun * .05f);
            break;
        }
        case PK_COIN: {
            float c = q.val * st.greed;
            int n = (int)c;
            if (R() < c - n) n++;
            me.coins += n;
            cueHere(S_COIN, .4f, R(.95f, 1.1f));
            break;
        }
        case PK_BURGER:
            heal(me.maxHp * .3f);
            cueHere(S_EAT, .7f);
            break;
        case PK_MAGNET:
            for (Pick& p : picks)
                if (p.kind == PK_GEM || p.kind == PK_COIN) p.pull = true, p.age = 2;
            whisper("everything comes to you", 2);
            cueHere(S_EVOLVE, .5f, 1.4f);
            break;
        case PK_BOX: openBox(q.val); break;
        case PK_CASE:
            if (hand.have >= AR_COUNT) break;
            hand.at = hand.have++;
            hand.mag[hand.at] = ARMS[hand.at].mag;
            hand.load = hand.draw = hand.zoom = 0;
            hand.swap = .7f;
            hand.step = 0;
            hand.sent = false;
            tell(ARMS[hand.at].name, 4);
            whisper(ARMS[hand.at].what, 6);
            cueHere(S_EVOLVE, .9f);
            cueHere(S_BOLT, .9f);
            slowmo = tmax(slowmo, .7f);
            glow(q.p, V(1.2f, .8f, .3f), 1.6f, .4f);
            sparks(q.p, V(1.4f, 1, .4f), 24, 7);
            blast(me.pos + V(0, .3f, 0), 6, 20 * st.dmg, true, false, 15); // make some room to look at it
            if (hand.at == AR_MP9) chore(H_ARMED);
            break;
        }
    }
    void openBox(int size) {
        box.clear();
        int n = size;
        if (size == 1 && R() < .12f + .2f * st.luck) n = 3;
        for (WSlot& g : guns)
            if ((int)box.size() < n && canEvolve(g)) {
                g.evo = true;
                box.push_back({ 0, g.id, true });
                evolved++;
                chore(H_EVOLVE);
            }
        for (int tries = 0; tries < 60 && (int)box.size() < n; tries++) {
            std::vector<BoxItem> o;
            for (const WSlot& g : guns)
                if (g.lvl < WMAX) o.push_back({ 0, g.id, false });
            for (int k = 0; k < PS_COUNT; k++)
                if (pass[k] && pass[k] < PMAX) o.push_back({ 1, k, false });
            if (o.empty()) break;
            BoxItem b = o[RI((int)o.size())];
            if (b.type)
                pass[b.id]++;
            else
                addWeapon(b.id);
            box.push_back(b);
        }
        boxCoins = (int)((8 + RI(12) + (box.empty() ? 25 : 0)) * size * st.greed);
        me.coins += boxCoins;
        recalc();
        mode = MD_BOX;
        cueHere(S_CHEST, .9f);
    }
    void closeBox() { mode = MD_PLAY; }

    // ---------------------------------------------------------------- level up
    void deal() {
        std::vector<Card> o;
        std::vector<float> w;
        auto add = [&](int t, int id, float x) {
            o.push_back({ t, id });
            w.push_back(x);
        };
        for (int k = 0; k < WP_COUNT; k++) {
            if (banW[k]) continue;
            WSlot* g = gun(k);
            if (g ? g->lvl < WMAX : guns.size() < (size_t)SLOTS) add(0, k, g ? 1.5f : 1.0f);
        }
        for (int k = 0; k < PS_COUNT; k++) {
            if (banP[k]) continue;
            bool pair = false;
            for (const WSlot& g : guns) pair |= WEAPS[g.id].pair == k;
            if (pass[k] ? pass[k] < PMAX : nPass() < SLOTS) add(1, k, (pass[k] ? 1.1f : .8f) * (pair ? 1.35f : 1));
        }
        cards.clear();
        int n = 3 + (R() < .15f + .5f * st.luck);
        while ((int)cards.size() < n && !o.empty()) {
            float s = 0;
            for (float x : w) s += x;
            float r = R() * s;
            size_t k = 0;
            while (k + 1 < o.size() && (r -= w[k]) > 0) k++;
            cards.push_back(o[k]);
            o.erase(o.begin() + k);
            w.erase(w.begin() + k);
        }
        for (int tries = 0; tries < 80 && (int)cards.size() < 3; tries++) { // learned everything? then it goes on like this
            int k = RI(OV_COUNT);
            bool there = over[k] >= OVERS[k].max;
            for (const Card& c : cards) there |= c.type == 4 && c.id == k;
            if (!there) cards.push_back({ 4, k });
        }
    }
    void choose(int i) {
        if (i < 0 || i >= (int)cards.size()) return;
        Card c = cards[i];
        if (c.type == 0) addWeapon(c.id);
        if (c.type == 1) pass[c.id]++;
        if (c.type == 2) me.coins += (int)(25 * st.greed);
        if (c.type == 3 || (c.type == 4 && c.id == OV_HP)) heal(me.maxHp * .3f);
        if (c.type == 4) over[c.id]++;
        recalc();
        if (guns.size() == (size_t)SLOTS && nPass() == SLOTS) chore(H_FULL);
        next();
    }
    void next() {
        owed--;
        if (owed > 0)
            deal();
        else {
            mode = MD_PLAY;
            me.iframe = tmax(me.iframe, .5f);
        }
    }
    bool reroll() {
        if (rerolls <= 0) return false;
        rerolls--;
        deal();
        return true;
    }
    bool skip() {
        if (skips <= 0) return false;
        skips--;
        addXp(me.need / 4);
        next();
        return true;
    }
    bool banish(int i) {
        if (banishes <= 0 || i < 0 || i >= (int)cards.size() || cards[i].type > 1) return false;
        banishes--;
        (cards[i].type ? banP : banW)[cards[i].id] = true;
        deal();
        return true;
    }

    // ---------------------------------------------------------------- one step
    void update(float dt_, const Input& in) {
        if (mode != MD_PLAY) return;
        dt = dt_;
        if (slowmo > 0) slowmo -= dt, dt *= .35f;
        now += dt;
        dawnT = tmax(0.0f, dawnT - dt);
        sayT -= dt;
        saySmallT -= dt;
        darkT -= dt;
        nohitT += dt;
        if (nohitT > 180) chore(H_NOHIT);
        grudgeT -= dt;
        if (meetT > 0 && (meetT -= dt) <= 0) meet = -1;
        rain = approach(rain, roll && lapT() > 240 && lapT() < 640 ? 1.0f : 0.0f, dt * .03f);
        shake = tmax(0.0f, shake - dt * 2.2f);
        if (now > 300) chore(H_FIVE);
        if (now > 600) chore(H_TEN);
        hash();
        if ((flowT -= dt) <= 0) flowT = .3f, makeFlow();
        director();
        hash();
        movePlayer(in);
        handGun(in);
        street();
        fireAll();
        moveShots();
        moveBirds();
        think();
        hazards();
        for (Mob& q : extra) mobs.push_back(q);
        extra.clear();
        for (const Call& c : summon) {
            if (mobs.size() > 280) break;
            if (c.kind < 0) { // spat out in an arc
                Mob& m = spawn(known(-c.kind - 1) ? -c.kind - 1 : (int)E_GNASHER, c.p);
                float a = R(0, 2 * PI);
                m.p.y += 2;
                m.v = V(sinf(a) * R(4, 9), R(6, 10), cosf(a) * R(4, 9));
                m.up = true;
            } else
                spawn(known(c.kind) ? c.kind : (int)E_GNASHER, c.p);
        }
        summon.clear();
        pickUp();
        if (dare >= 0) {
            dareT -= dt;
            if (dare != 1 && dareHave >= dareNeed)
                endDare(true);
            else if (dareT <= 0)
                endDare(dare == 1);
        }
        for (size_t i = 0; i < mobs.size(); i++)
            if (mobs[i].dead) mobs[i] = mobs.back(), mobs.pop_back(), i--;
        effects(dt);
        if (owed > 0 && mode == MD_PLAY) {
            deal();
            mode = MD_CARDS;
            cueHere(S_LEVEL, .8f);
        }
    }
    void effects(float d) {
        for (size_t i = 0; i < parts.size(); i++) {
            Part& p = parts[i];
            p.age += d;
            p.v.y -= p.grav * d;
            p.p += p.v * d;
            if (p.grav > 0 && p.p.y < land.ground(p.p.x, p.p.z) + .03f) p.v = V(p.v.x * .5f, fabsf(p.v.y) * .35f, p.v.z * .5f), p.p.y += .03f;
            if (p.shape == 5) p.v = p.v * expf(-2.5f * d);
            if (p.age > p.life) parts[i] = parts.back(), parts.pop_back(), i--;
        }
        for (size_t i = 0; i < glows.size(); i++)
            if ((glows[i].age += d) > glows[i].life) glows[i] = glows.back(), glows.pop_back(), i--;
        for (size_t i = 0; i < trails.size(); i++)
            if ((trails[i].age += d) > trails[i].life) trails[i] = trails.back(), trails.pop_back(), i--;
        for (size_t i = 0; i < nums.size(); i++)
            if ((nums[i].age += d) > .7f) nums[i] = nums.back(), nums.pop_back(), i--;
        for (size_t i = 0; i < holes.size(); i++)
            if ((holes[i].age += d) > 25) holes.erase(holes.begin() + i), i--;
        for (size_t i = 0; i < shouts.size(); i++)
            if ((shouts[i].age += d) > 4.2f) shouts.erase(shouts.begin() + i), i--;
        for (size_t i = 0; i < shells.size(); i++) {
            Shell& s = shells[i];
            s.age += d;
            if (!s.rest) {
                s.v.y -= 15 * d;
                s.p += s.v * d;
                s.spin += d * 23;
                float g = land.floorAt(s.p + V(0, .4f, 0)) + .012f;
                if (s.p.y < g) {
                    s.p.y = g;
                    if (s.v.y < -1.2f) cue(S_TINK, s.p, .3f, R(.85f, 1.25f));
                    s.v = V(s.v.x * .55f, -s.v.y * .38f, s.v.z * .55f);
                    if (fabsf(s.v.y) < .5f) s.rest = true;
                }
            }
            if (s.age > 9) shells.erase(shells.begin() + i), i--;
        }
        for (size_t i = 0; i < toys.size(); i++) {
            Toy& t = toys[i];
            if (!t.hit) continue;
            t.age += d;
            t.v.y -= 13 * d;
            t.p += t.v * d;
            t.spin += d * 14;
            float g = land.ground(t.p.x, t.p.z) + .04f;
            if (t.p.y < g) {
                t.p.y = g;
                if (t.v.y < -2) cue(t.kind == TY_DUCK ? S_QUACK : S_TINK, t.p, .3f, t.kind == TY_DUCK ? 1.5f : .5f);
                t.v = V(t.v.x * .6f, -t.v.y * .45f, t.v.z * .6f);
            }
            if (t.age > 3.5f) {
                puff(t.p, V(.7f, .7f, .7f), 1, .4f, .15f);
                toys.erase(toys.begin() + i);
                i--;
            }
        }
        for (size_t i = 0; i < corpses.size(); i++) {
            Corpse& c = corpses[i];
            c.age += d;
            c.v.y -= 20 * d;
            c.m.p += c.v * d;
            c.tip += c.spin * d;
            float g = land.ground(c.m.p.x, c.m.p.z);
            if (c.m.p.y < g) c.m.p.y = g, c.v = V(c.v.x * .6f, -c.v.y * .4f, c.v.z * .6f);
            float T = c.m.kind >= BOSS0 ? 1.6f : .7f;
            if (c.age > T) {
                puff(mid(c.m), V(.6f, .57f, .6f), c.m.kind >= BOSS0 ? 20 : 3, 1.5f, .35f * c.m.size * (c.m.kind >= BOSS0 ? 3 : 1));
                corpses[i] = corpses.back();
                corpses.pop_back();
                i--;
            }
        }
    }
    // how the night went
    int banked = 0;
    bool settled = false;
    void settle() {
        if (!meta) return;
        if (me.coins > banked) meta->coins += me.coins - banked; // every sunrise comes through here, and the end
        if (!settled) meta->nights++;
        banked = me.coins;
        settled = true;
        meta->best[stage] = tmax(meta->best[stage], now);
        if (suns) {
            meta->dawn[stage] = true;
            bool all = true;
            for (bool b : meta->dawn) all &= b;
            if (all) chore(H_ALLDAWN);
        }
        unlock();
    }
    void unlock() {
        Meta& m = *meta;
        if (m.best[0] >= 480) m.place[1] = true;
        if (m.chore[H_CLOCK]) m.place[2] = true;
        if (m.dawn[1]) m.place[3] = true;
        if (m.dawn[2]) m.place[4] = true;
        if (m.dawn[4]) m.place[5] = true;
        if (m.chore[H_VAN]) m.person[3] = true;
        if (m.chore[H_TEN]) m.person[4] = true;
        if (m.chore[H_KILL2K]) m.person[5] = true;
        if (m.chore[H_DAWN]) m.person[6] = true;
    }

    static Puppet pose(const Mob& e) {
        Puppet p = {};
        p.kind = e.kind;
        p.pos = e.p;
        p.yaw = e.yaw;
        p.size = e.size;
        p.walk = e.walk;
        p.act = clampf(e.act, 0, 1);
        p.fat = clampf(e.fat / 60, 0, 1.4f);
        p.flash = e.flash * (e.kind >= BOSS0 ? .14f : e.elite ? .35f : .75f);
        p.t = e.t + (e.kind == E_TV ? 0 : e.id * .37f);
        p.squash = e.squash;
        p.n = e.n;
        p.alt = e.alt;
        p.elite = e.elite;
        if (e.kind == E_BROLLY) {
            p.alt = e.st >= 2;
            vec3 d = delta(e.aim, e.p);
            p.aim = e.st == 2 && len(d) > .1f ? norm(d) : V(.12f, -1, .08f);
        }
        if (e.kind == E_HOSER || e.kind == E_TRAIN) p.tail = e.long_ ? e.tail : 0;
        if (e.kind == E_FRIDGE) p.pitch = -PI * .5f * e.tip;
        if (e.kind == E_HOOVER) p.n = 0;
        if (e.stun > 0 && e.kind < BOSS0) p.pos.y += fabsf(sinf(e.t * 25)) * .04f;
        return p;
    }
};

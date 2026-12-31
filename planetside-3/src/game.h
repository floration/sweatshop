// game.h - the war: fighters, machines, shots, beacons, and the heads of everyone who is not you. Runs 60 times a second, with or without a picture.
#pragma once
#include "models.h"
#include "gang.h"

static const float DT = 1 / 60.0f, TIDE = 30 * 60; // a tide ends when somebody holds WIN strongholds, or after TIDE seconds
static const int WIN = 7;
static const char* const CREW[CREWS] = { "KILNGUARD", "WRACKBORN", "ROSE LANTERN" };
static const char* const CREWTEXT[CREWS] = { "Potters and stokers. Slow heavy guns that hit like a brick.", "Divers with no sea left. Fast guns, deep magazines.", "Lamplighters of the old coast. Straight, clean shots." };
static const vec3 CREWCOL[CREWS] = { { 1.0f, .56f, .10f }, { .16f, .80f, .42f }, { .96f, .26f, .44f } };
enum { J_SKIMMER, J_KITE, J_MENDER, J_RIGGER, J_BREAKER, JOBS };
static const char* const JOB[JOBS] = { "SKIMMER", "KITE", "MENDER", "RIGGER", "BREAKER" };
static const char* const JOBTEXT[JOBS] = { "Scoped long gun. Ability: fade from sight.", "Burner pack: hold jump to fly. Ability: a dash through the air.", "Tool heals and revives. Ability: a wave of brine that mends everyone near.", "Tool repairs machines. Ability: put down a sentry gun.", "Heavy gun and a rocket tube. Ability: a second skin of shield." };

enum { G_BRICK, G_REED, G_FILAMENT, G_LONG, G_HEAVY, G_SCATTER, G_PISTOL, G_TUBE, G_TOOL, G_CRAB, G_SKIFF, G_RAY, G_RAYROCKET, G_SHELL, G_SENTRY, G_NADE, GUNS };
struct Gun {
    const char* name;
    int mesh;
    float dmg, rate, mag, reload, speed, fall, hip, aim, kick, zoom;
    int pellets;
    bool hold;                       // keeps firing while the button is down
    float splash, blast, keep;       // radius, damage in its middle; share of the damage left at long range
    float armor;                     // against machines
};
static const Gun GUN[GUNS] = {
    { "FIREBRICK", M_G_RIFLE, 23, 8.4f, 30, 2.1f, 430, 6, 2.0f, .22f, .62f, 1.35f, 1, true, 0, 0, .62f, .05f },
    { "REED", M_G_RIFLE, 15.5f, 13.2f, 48, 2.0f, 470, 6, 2.2f, .28f, .42f, 1.35f, 1, true, 0, 0, .55f, .05f },
    { "FILAMENT", M_G_RIFLE, 18.5f, 10.4f, 36, 1.8f, 560, 0, 2.1f, .18f, .48f, 1.35f, 1, true, 0, 0, .60f, .05f },
    { "LONGSHORE", M_G_LONG, 84, 1.05f, 6, 2.6f, 720, 5, 4.5f, .0f, 2.6f, 5.0f, 1, false, 0, 0, .95f, .08f },
    { "BALLAST", M_G_HEAVY, 17.5f, 12, 90, 3.9f, 430, 6, 2.8f, .42f, .50f, 1.25f, 1, true, 0, 0, .60f, .06f },
    { "SPLITTER", M_G_SCATTER, 13.5f, 2.6f, 8, 2.4f, 300, 6, 3.4f, 2.4f, 2.0f, 1.15f, 9, false, 0, 0, .25f, .05f },
    { "TIDEWATCH", M_G_PISTOL, 27, 5.2f, 14, 1.4f, 380, 6, 1.4f, .3f, 1.0f, 1.25f, 1, false, 0, 0, .5f, .05f },
    { "BELLOWS TUBE", M_G_TUBE, 420, 1, 1, 3.4f, 95, 3, 1.6f, .1f, 3, 1.4f, 1, false, 4.5f, 85, 1, 1 },
    { "TUNING FORK", M_G_TOOL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1.1f, 0, true, 0, 0, 1, 0 },
    { "CRAB CANNON", 0, 480, .42f, 1, 0, 210, 6, 0, 0, 0, 1.8f, 1, true, 6.0f, 110, 1, 1 },
    { "SKIFF TWINS", 0, 19, 11, 1, 0, 420, 5, .5f, .5f, 0, 1.4f, 1, true, 0, 0, .7f, .22f },
    { "RAY HORNS", 0, 24, 11, 1, 0, 480, 3, .45f, .45f, 0, 1.4f, 1, true, 1.2f, 6, .8f, .30f },
    { "RAY ROCKETS", 0, 150, 1.6f, 1, 0, 130, 2, .5f, .5f, 0, 1.4f, 1, true, 4.0f, 70, 1, .8f },
    { "SHELL POPGUN", 0, 24, 6, 1, 0, 380, 6, .7f, .7f, 0, 1.3f, 1, true, 0, 0, .7f, .15f },
    { "SENTRY", 0, 11, 8, 1, 0, 380, 6, 1.0f, 1.0f, 0, 1, 1, true, 0, 0, .7f, .10f },
    { "SEA URCHIN", 0, 0, 0, 0, 0, 24, 16, 0, 0, 0, 1, 1, false, 6.5f, 125, 1, .6f },
};
enum { C_CRAB, C_SKIFF, C_RAY, C_SHELL, CRAFTS };
struct Craft {
    const char* name;
    const char* text;
    float hp, cost, speed, rad, mid; // rad and mid: a ball that stops shots, and how high its middle is
    int gun;
};
static const Craft CRAFT[CRAFTS] = {
    { "CRAB", "Walking cannon. Climbs almost anything.", 1900, 350, 8.5f, 2.35f, 1.75f, G_CRAB },
    { "SKIFF", "Four fans and two guns. Fast, thin skin.", 560, 100, 27, 1.7f, .8f, G_SKIFF },
    { "RAY", "Flies. Horns, and rockets on the other button.", 720, 300, 46, 2.3f, 0, G_RAY },
    { "NAUTILUS", "Parked, it lets your crew spawn at it.", 1700, 250, 11, 2.7f, 2.3f, G_SHELL },
};
enum { U_MAG, U_HANDS, U_SKIN, U_LEGS, U_FUEL, U_CHEAP, U_TOOL, U_POCKETS, UPS };
struct Up {
    const char* name;
    const char* text;
    int cost;
};
static const Up UP[UPS] = { { "DEEP MAGAZINES", "A quarter more in every magazine", 150 }, { "QUICK HANDS", "Reload a quarter faster", 200 }, { "THICK SKIN", "20 more shield", 250 }, { "LONG LEGS", "Sprint a tenth faster", 200 }, { "SPARE FUEL", "Abilities come back a third faster", 250 }, { "DOCK FRIENDS", "Machines cost a quarter less", 300 }, { "WARM FORK", "Heal and repair half as fast again", 150 }, { "BIG POCKETS", "Two more sea urchins", 200 } };

struct Ctl { // what somebody wants to do this moment, person or not
    float fwd = 0, side = 0, up = 0, yaw = 0, pitch = 0; // side: + is to the right
    bool fire = false, alt = false, aim = false, jump = false, sprint = false, reload = false, power = false, nade = false, use = false, crouch = false;
    int slot = -1;
};
struct Fighter {
    bool alive = false, person = false, ground = true;
    int crew = 0, job = 0, squad = 0, ride = -1, slot = 0, name = 0, killer = -1;
    vec3 p = { 0, 0, 0 }, v = { 0, 0, 0 }, old = { 0, 0, 0 };
    float yaw = 0, pitch = 0, oldYaw = 0, hp = 0, shield = 0, calm = 0, cool = 0, reload = 0, ammo[3] = {}, bloom = 0, flash = 0, stride = 0, pace = 0, crouch = 0;
    float power = 0, active = 0, fuel = 1, body = 0, wait = 0, revive = 0, loud = 0, nadeCool = 0, swap = 0;
    int nades = 2, primary = 0, kills = 0, deaths = 0;
    float score = 0;
    bool fired = false, was = false; // trigger held on the last tick
    // the head of a bot
    float think = 0, seen = 0, wander = 0, stuck = 0, jig = 0, skill = .5f;
    int foe = -1, foeCraft = -1, goal = -1, friend_ = -1;
    vec3 spot = { 0, 0, 0 }, mark = { 0, 0, 0 }; // where to stand by the beacon; the next place to walk to
    Ctl c;
    // several helpers work on the fighters at once: each fighter has its own dice, and what would touch others waits in here
    u32 dice = 1;
    int at = -1;      // the stronghold it stands in
    float fall = 0;   // damage from a landing
    int markAge = 0;
    bool wedged = false, bail = false, jammed = false;
};
struct Machine {
    bool alive = false, parked = false;
    int kind = 0, crew = 0, driver = -1;
    vec3 p = { 0, 0, 0 }, v = { 0, 0, 0 }, old = { 0, 0, 0 };
    float yaw = 0, pitch = 0, roll = 0, oldYaw = 0, tyaw = 0, tpitch = 0, hp = 0, cool = 0, cool2 = 0, walk = 0, empty = 0, flash = 0, age = 0, boost = 1, stuck = 0, back = 0;
};
struct Sentry {
    bool alive = false;
    int crew = 0, owner = -1, foe = -1;
    vec3 p = { 0, 0, 0 };
    float yaw = 0, pitch = 0, hp = 0, cool = 0, think = 0, age = 0;
};
struct Shot {
    vec3 p, v;
    int gun, crew, owner, craft; // craft: the machine it came from, which it cannot hit
    float life, gone;
    bool near_;
};
struct Post { // a beacon
    int owner = -1, who = -1;
    float hold = 0; // 0..1, how firmly
    int count[CREWS] = {};
};
struct Hold { // a stronghold
    int owner = -1;
    float timer[CREWS] = {};
    int count[CREWS] = {};
    float hot = 0; // how much fighting there is
};
struct Puff {
    vec3 p, v;
    float t, life, s0, s1, r, g, b, a;
    int shape;
    float glow, drag, rise;
};
struct Cue {
    int id;
    vec3 p;
    float gain, rate;
    bool here;
};
struct Feed {
    int a, b, gun; // fighters
    float t;
    bool head;
};
struct News {
    char s[80];
    int crew;
    float t;
};
struct Pop {
    char s[48];
    float t;
    int n;
};
enum { S_RIFLE, S_LONG, S_HEAVY, S_SCATTER, S_PISTOL, S_TUBE, S_CANNON, S_BOOM, S_BIGBOOM, S_HIT, S_HEAD, S_KILL, S_HURT, S_STEP, S_JUMP, S_LAND, S_RELOAD, S_RELOADED, S_EMPTY, S_BURN, S_MEND, S_FADE, S_SKIN, S_CLANG, S_DIRT, S_WALK, S_HUM, S_FLY, S_CLICK, S_NO, S_BUY, S_TAKEN, S_LOST, S_BEACON, S_TICK, S_WIN, S_DOWN, S_SPAWN, S_WHIZ, S_COUNT };

struct Game {
    const World* w = 0;
    static const int HASH = 256, SQUADS = 24, HUNTERS = 6; // no more than HUNTERS bots aim at a person at once
    static constexpr float HC = 12.0f, FLIGHT = 260.0f;
    std::vector<Fighter> f;
    std::vector<Machine> m;
    std::vector<Sentry> s;
    std::vector<Shot> shot;
    std::vector<Post> post;
    std::vector<Puff> puff;
    std::vector<Cue> cue;
    std::vector<Feed> feed;
    std::vector<News> news;
    std::vector<Pop> pop;
    Hold hold[SITES];
    int me = -1, myRow = 0;
    float brine = 0, clock = 0, respawn = 0, over = 0, marks = 0, hitMark = 0, killMark = 0, headMark = 0, hurt = 0, shake = 0, kickP = 0, kickY = 0;
    vec3 hurtFrom = { 0, 0, 0 }, ear = { 0, 0, 0 };
    int winner = -1, wins[CREWS] = {};
    bool ups[UPS] = {}, quiet = false;
    int aim_[CREWS][3] = {}; // sites: first choice, second, the one to defend
    int front[CREWS][SQUADS] = {}; // the stronghold each squad is sent to
    float aimAge[CREWS] = {};
    u32 r = 12345;
    struct Body { // a fighter as the others see it: where it was when the tick began
        vec3 p;
        int k;
    };
    struct Crowd { // one crew on foot (and its fallen), sorted by squares of the land
        std::vector<int> first;
        std::vector<Body> b;
    } crowd[CREWS];
    std::vector<int> hunted, fill;
    std::mutex pen; // sounds and sparks may come from several helpers
    int stat[8] = {}, per = 0, wars = 0;
    long long tick = 0;

    static u32*& dice() { // the dice in use: a fighter's own while many think at once, else the war's
        static thread_local u32* d = 0;
        return d;
    }
    struct Roll {
        Roll(u32& d) { dice() = &d; }
        ~Roll() { dice() = 0; }
    };
    float R() {
        u32* d = dice();
        return rnd01(d ? *d : r);
    }
    float R(float a, float b) { return a + (b - a) * R(); }
    float Gs() { return (R() + R() + R() - 1.5f) * 1.15f; }
    void sound(int id, vec3 p, float gain = 1, float rate = 1) {
        if (quiet) return;
        float d = len(p - ear);
        if (d > 420 || gain * 13 / (13 + d) < .012f) return;
        std::lock_guard<std::mutex> l(pen);
        if (cue.size() < 1500) cue.push_back({ id, p, gain, rate, false }); // the loudest are picked later
    }
    void tell(int id, float gain = 1, float rate = 1) {
        if (!quiet) cue.push_back({ id, V(0, 0, 0), gain, rate, true });
    }
    void announce(int crew, const char* fmt, ...) {
        News n;
        va_list a;
        va_start(a, fmt);
        vsnprintf(n.s, sizeof n.s, fmt, a);
        va_end(a);
        n.crew = crew, n.t = 0;
        news.push_back(n);
        if (news.size() > 4) news.erase(news.begin());
    }
    void earn(int i, float n, const char* why) {
        f[i].score += n;
        if (i != me) return;
        marks += n * .1f;
        Pop p;
        snprintf(p.s, sizeof p.s, "%s", why);
        p.t = 0, p.n = (int)n;
        pop.push_back(p);
        if (pop.size() > 6) pop.erase(pop.begin());
    }
    void spark(vec3 p, vec3 v, float life, float s0, float s1, vec3 c, float a, int shape, float glow, float drag = 1, float rise = 0) {
        if (quiet) return;
        float d = len(p - ear);
        if (d > 700 || (d > 160 && s1 < .6f)) return;
        std::lock_guard<std::mutex> l(pen);
        if (puff.size() > (d < 60 ? 5000u : d < 160 ? 3500u : 2200u)) return; // what is close always finds room
        puff.push_back({ p, v, 0, life, s0, s1, c.x, c.y, c.z, a, shape, glow, drag, rise });
    }

    // ---- the lay of the war
    bool reach(int crew, int site) const { // may this crew take it? Only next to ground it already holds
        if (w->site[site].home >= 0) return false;
        for (int k : w->site[site].link)
            if (hold[k].owner == crew) return true;
        return false;
    }
    int owned(int crew) const {
        int n = 0;
        for (int i = 0; i < SITES; i++) n += w->site[i].home < 0 && hold[i].owner == crew;
        return n;
    }
    float costOf(int kind, int crew, bool mine) const { return CRAFT[kind].cost * (hold[0].owner == crew ? .5f : 1) * (mine && ups[U_CHEAP] ? .75f : 1); }
    void deal() { // a fresh map: everyone holds a front and the strongholds beside it, the middle belongs to nobody
        for (int i = 0; i < SITES; i++) hold[i] = Hold();
        for (int k = 0; k < 3; k++) hold[10 + k].owner = k, hold[4 + k].owner = k, hold[7 + k].owner = k;
        for (size_t b = 0; b < post.size(); b++) post[b] = Post(), post[b].owner = hold[w->beaconSite[b]].owner, post[b].hold = post[b].owner >= 0 ? 1.0f : 0;
        for (int c = 0; c < CREWS; c++) aimAge[c] = 1e9f;
        clock = 0, over = 0, winner = -1;
    }
    int many() const { return 1 + per / 750; } // machines and sentries grow slower than the crews
    void start(const World& world, u32 seed, int per_, int crew) { // crew: yours, or -1 to only watch
        w = &world, r = seed | 1, per = per_, wars++;
        for (Crowd& c : crowd) c.first.clear(), c.b.clear(); // they point at people of the last war
        f.assign((size_t)per * CREWS, Fighter()), m.assign(48 * many(), Machine()), s.assign(64 * many(), Sentry());
        shot.clear(), puff.clear(), cue.clear(), feed.clear(), news.clear(), pop.clear(), nade.clear();
        post.assign(world.beacon.size(), Post());
        hunted.assign(f.size(), 0);
        deal();
        me = -1;
        for (size_t i = 0; i < f.size(); i++) {
            Fighter& q = f[i];
            q.crew = (int)i / per, q.squad = (int)(i % per) * SQUADS / per, q.name = (int)(hash2((int)i, 3, seed) % (4096 * 24)), q.dice = hash2((int)i, 7, seed) | 1;
            q.skill = R(.15f, .95f), q.think = R() * .4f, q.wait = R(0, 9);
        }
        if (crew >= 0) me = crew * per, f[me].person = true, f[me].wait = 0;
        brine = 300, respawn = 0;
        for (int i = 0; i < 40; i++) command(DT * 60);
        for (size_t i = 0; i < f.size(); i++)
            if ((int)i != me) spawnBot((int)i);
        gang().run((int)f.size(), 32, [&](int i) { // the war was already going when you arrived
            Fighter& q = f[i];
            if (i == me || !q.alive || q.ride >= 0) return;
            Roll own(q.dice);
            if (R() > .7f) return;
            vec3 p = q.p;
            int n = (int)R(5, 85);
            for (int k = 0; k < n && flat(p - world.beacon[q.goal]) > 55; k++) p = world.toward(p, q.goal, 2);
            p += V(R(-1.4f, 1.4f), 0, R(-1.4f, 1.4f));
            p.y = world.heightAt(p.x, p.z);
            q.p = q.old = p;
        });
    }
    const char* nameOf(int i) const {
        static const char* const A[64] = { "Bram", "Odile", "Tuck", "Ferro", "Maud", "Pike", "Sorrel", "Hob", "Ines", "Garrick", "Wren", "Dov", "Lotte", "Crane", "Mirek", "Tansy", "Oskar", "Nell", "Quill", "Bastian", "Ruth", "Fenn", "Ilka", "Moss", "Teodor", "Greer", "Anselm", "Pim", "Vesna", "Corwin", "Dilly", "Ash", "Juno", "Harl", "Sabine", "Rook", "Etta", "Lorne", "Zeb", "Marguerite", "Finch", "Ode", "Kasper", "Bea", "Tomas", "Lark", "Iver", "Queenie", "Silas", "Petra", "Gant", "Noor", "Emeric", "Dot", "Voss", "Hilde", "Clem", "Rasmus", "Thea", "Burr", "Olwen", "Jory", "Saffi", "Knut" };
        static const char* const B[64] = { "Saltmarsh", "Pail", "Underhill", "Crank", "Oyster", "Dredge", "Holloway", "Net", "Barnacle", "Coil", "Fathom", "Grubb", "Lantern", "Spindle", "Mudlark", "Tarr", "Weir", "Cinder", "Shoal", "Buckle", "Eel", "Harrow", "Kettle", "Lowe", "Mizzen", "Nettle", "Plank", "Quay", "Rudder", "Silt", "Tallow", "Urchin", "Vane", "Wick", "Bellows", "Cork", "Drift", "Ember", "Flint", "Gull", "Hatch", "Inkwell", "Jetty", "Keel", "Limpet", "Marl", "Nail", "Oar", "Pitch", "Rivet", "Sluice", "Thole", "Vetch", "Whelk", "Yarrow", "Anvil", "Brine", "Clay", "Dune", "Fennel", "Gasket", "Hemp", "Iron", "Joist" };
        static char s[4][40];
        static int k = 0;
        if (i < 0) return "";
        if (i == me) return "You";
        k = (k + 1) & 3;
        const int n = f[i].name, mid = n >> 12; // thousands of people: most need a letter in the middle
        if (mid) snprintf(s[k], sizeof s[k], "%s %c. %s", A[n & 63], 'A' + mid, B[n >> 6 & 63]);
        else snprintf(s[k], sizeof s[k], "%s %s", A[n & 63], B[n >> 6 & 63]);
        return s[k];
    }
    int gunOf(const Fighter& q, int slot) const {
        if (slot == 0) {
            if (q.job == J_SKIMMER && q.primary == 0) return G_LONG;
            if (q.job == J_RIGGER && q.primary == 0) return G_SCATTER;
            if (q.job == J_BREAKER && q.primary == 0) return G_HEAVY;
            return G_BRICK + q.crew;
        }
        if (slot == 1) return q.job == J_BREAKER ? G_TUBE : G_PISTOL;
        return q.job == J_MENDER || q.job == J_RIGGER ? G_TOOL : G_PISTOL;
    }
    int slots(const Fighter& q) const { return q.job == J_MENDER || q.job == J_RIGGER ? 3 : 2; }
    float magOf(const Fighter& q, int slot) const {
        float n = GUN[gunOf(q, slot)].mag;
        return q.person && ups[U_MAG] && n > 1 ? floorf(n * 1.25f) : n;
    }
    float maxShield(const Fighter& q) const { return 60 + (q.person && ups[U_SKIN] ? 20.0f : 0); }
    void rise(int i, vec3 p, float yaw, int job) {
        Fighter& q = f[i];
        q.alive = true, q.p = q.old = p, q.v = V(0, 0, 0), q.yaw = q.oldYaw = yaw, q.pitch = 0, q.job = job, q.hp = 100, q.shield = maxShield(q), q.ride = -1, q.slot = 0;
        q.calm = 9, q.cool = .4f, q.reload = 0, q.power = 0, q.active = 0, q.fuel = 1, q.body = 0, q.revive = 0, q.bloom = 0, q.flash = 0, q.foe = q.foeCraft = q.friend_ = -1, q.stuck = 0, q.goal = -1, q.markAge = 0, q.fall = 0, q.wedged = q.bail = q.jammed = false, q.killer = -1, q.swap = .3f;
        q.nades = q.person && ups[U_POCKETS] ? 4 : 2;
        for (int k = 0; k < 3; k++) q.ammo[k] = magOf(q, k);
        if (i == me) tell(S_SPAWN), hurt = 0;
    }
    int buildAt(int kind, int crew, int site, vec3 near_) { // a machine on a free pad
        const Site& st = w->site[site];
        int slot = -1;
        for (size_t i = 0; i < m.size(); i++)
            if (!m[i].alive) { slot = (int)i; break; }
        if (slot < 0) return -1;
        float best = 1e9f;
        vec3 at = st.p;
        for (vec3 p : st.pad) {
            bool busy = false;
            for (const Machine& o : m) busy = busy || (o.alive && flat(o.p - p) < 6.5f);
            if (!busy && flat(p - near_) < best) best = flat(p - near_), at = p;
        }
        if (best > 1e8f) return -1;
        Machine& o = m[slot];
        o = Machine();
        o.alive = true, o.kind = kind, o.crew = crew, o.hp = CRAFT[kind].hp, o.p = at + V(0, kind == C_RAY ? 1.6f : .1f, 0), o.old = o.p;
        o.yaw = o.oldYaw = o.tyaw = aimYaw(at - st.p);
        return slot;
    }
    int countCraft(int crew, int kind) const {
        int n = 0;
        for (const Machine& o : m) n += o.alive && o.crew == crew && o.kind == kind;
        return n;
    }
    void board(int i, int k) {
        f[i].ride = k, m[k].driver = i, m[k].empty = 0;
        f[i].yaw = m[k].tyaw = m[k].yaw;
        f[i].v = V(0, 0, 0);
    }
    void leave(int i) {
        Fighter& q = f[i];
        if (q.ride < 0) return;
        Machine& o = m[q.ride];
        vec3 side = V(-cosf(o.yaw), 0, sinf(o.yaw)) * (CRAFT[o.kind].rad + .9f);
        if (!w->clear(o.p + V(0, 1.6f, 0), o.p + V(0, 1.6f, 0) + side)) side = -side;
        q.p = o.p + side;
        q.p.y = tmax(o.kind == C_RAY ? o.p.y - 1 : o.p.y, w->heightAt(q.p.x, q.p.z));
        q.old = q.p, q.v = o.v, q.ground = false;
        if (o.driver == i) o.driver = -1;
        q.ride = -1;
    }
    int nearestSpawn(int crew, vec3 to, vec3& p, float& yaw) { // the closest own ground: a stronghold, or a parked nautilus
        float best = 1e9f;
        int at = 10 + crew;
        for (int i = 0; i < SITES; i++)
            if (hold[i].owner == crew && flat(w->site[i].p - to) < best) best = flat(w->site[i].p - to), at = i;
        const std::vector<vec3>& sp = w->site[at].spawn;
        p = sp[(size_t)(R() * sp.size()) % sp.size()];
        yaw = aimYaw(w->site[at].p - p);
        for (const Machine& o : m)
            if (o.alive && o.crew == crew && o.kind == C_SHELL && o.parked && flat(o.p - to) + 25 < best) {
                float a = R() * 2 * PI;
                best = flat(o.p - to), p = o.p + V(sinf(a) * 5, 0, cosf(a) * 5), yaw = aimYaw(to - p), at = -1;
                p.y = w->floorAt(p + V(0, 1, 0), .4f);
            }
        return at;
    }
    int goalFor(const Fighter& q) {
        int site = front[q.crew][q.squad];
        const Site& st = w->site[site];
        int b = st.beacon0 + (int)(R() * st.beacons) % st.beacons;
        for (int k = 0; k < 2; k++) // rather one that is not theirs yet
            if (post[b].owner == q.crew && post[b].hold >= 1) b = st.beacon0 + (int)(R() * st.beacons) % st.beacons;
        return b;
    }
    void spawnBot(int i) {
        Fighter& q = f[i];
        int b = goalFor(q);
        vec3 p, to = w->beacon[b];
        float yaw, x = R();
        int site = nearestSpawn(q.crew, to, p, yaw);
        int job = x < .13f ? J_SKIMMER : x < .34f ? J_KITE : x < .56f ? J_MENDER : x < .72f ? J_RIGGER : J_BREAKER;
        q.primary = R() < (job == J_SKIMMER ? .35f : .3f);
        for (int k = 0; k < 4; k++) { // nobody appears inside somebody else
            vec3 t = p + V(R(-3, 3), 0, R(-3, 3));
            t.y = w->floorAt(t + V(0, .3f, 0), .36f);
            if (w->solidAt(t.x, t.z, .5f) || fabsf(t.y - p.y) > .6f) continue;
            p = t;
            break;
        }
        rise(i, p, yaw, job);
        q.goal = b;
        if (site >= 0 && R() < .22f) {
            static const int CAP[CRAFTS] = { 4, 4, 3, 2 };
            int k = (int)(R() * CRAFTS) % CRAFTS;
            if (countCraft(q.crew, k) < CAP[k] * many()) {
                int o = buildAt(k, q.crew, site, p);
                if (o >= 0) board(i, o);
            }
        }
    }
    void command(float dt) { // each crew's own mind: where to push, where to hold
        for (int c = 0; c < CREWS; c++) {
            aimAge[c] += dt;
            bool bad = hold[aim_[c][0]].owner == c || !reach(c, aim_[c][0]);
            if (!bad && aimAge[c] < 150) continue;
            aimAge[c] = 0;
            float best[2] = { -1e9f, -1e9f };
            int at[2] = { -1, -1 };
            for (int i = 0; i < SITES; i++) {
                if (hold[i].owner == c || !reach(c, i)) continue;
                float v = R() * 1.6f + hold[i].timer[c] * 2 + (hold[i].owner < 0 ? .5f : 0) + (i == 0 ? .5f : 0) + (hold[i].owner >= 0 ? .16f * (owned(hold[i].owner) - 3) : 0) + (i == aim_[c][0] ? -.5f : 0);
                if (v > best[0]) best[1] = best[0], at[1] = at[0], best[0] = v, at[0] = i;
                else if (v > best[1]) best[1] = v, at[1] = i;
            }
            if (at[0] < 0) at[0] = 10 + c;
            if (at[1] < 0) at[1] = at[0];
            aim_[c][0] = at[0], aim_[c][1] = at[1];
            if (me >= 0 && f[me].crew == c && hold[at[0]].owner != c) announce(c, "ORDERS: TAKE %s", w->site[at[0]].name);
        }
        for (int c = 0; c < CREWS; c++) {
            float best = 0;
            int at = aim_[c][0];
            for (int i = 0; i < SITES; i++) {
                if (hold[i].owner != c) continue;
                float v = 0;
                for (int e = 0; e < CREWS; e++)
                    if (e != c) v += hold[i].timer[e] * 20 + hold[i].count[e];
                if (v > best + 2) best = v, at = i;
            }
            aim_[c][2] = at;
            // a third push where the orders say, some take the second choice, some hold; the rest keep every other front alive
            int more[SITES], n = 0;
            for (int i = 0; i < SITES; i++) {
                if (w->site[i].home >= 0 || i == aim_[c][0]) continue;
                bool edge = hold[i].owner != c && reach(c, i);
                if (hold[i].owner == c)
                    for (int e = 0; e < CREWS; e++) edge = edge || (e != c && reach(e, i));
                if (edge) more[n++] = i;
            }
            for (int q = 0; q < SQUADS; q++) front[c][q] = q < 8 ? aim_[c][0] : q < 13 ? aim_[c][1] : q < 16 || !n ? at : more[q % n];
        }
    }

    // ---- getting hurt
    void die(int i, int by, int gun, bool head_) {
        Fighter& q = f[i];
        if (!q.alive) return;
        if (q.ride >= 0) {
            Machine& o = m[q.ride];
            q.p = o.p;
            if (o.driver == i) o.driver = -1;
            q.ride = -1;
        }
        q.alive = false, q.body = 14, q.wait = R(5, 10), q.deaths++, q.killer = by, q.active = 0, q.revive = 0;
        sound(S_DOWN, q.p + V(0, 1, 0), .7f, R(.9f, 1.1f));
        spark(q.p + V(0, 1.1f, 0), V(0, .6f, 0), .7f, .2f, 1.1f, CREWCOL[q.crew], .5f, 3, 0, 3);
        stat[0]++;
        if (by >= 0 && by != i && f[by].crew != q.crew) {
            f[by].kills++;
            earn(by, head_ ? 150.0f : 100.0f, head_ ? "HEAD SHOT" : "KILL");
            if (by == me) killMark = .5f, tell(S_KILL, .7f);
        }
        if (feed.size() > 5) feed.erase(feed.begin());
        if (by == me || i == me || (by >= 0 && !quiet && flat(q.p - ear) < 140)) feed.push_back({ by, i, gun, 0, head_ });
        if (i == me) respawn = 5, shake = .6f, tell(S_LOST, .5f);
    }
    void wound(int i, float dmg, int by, int gun, vec3 from, bool head_ = false) {
        Fighter& q = f[i];
        if (!q.alive || q.ride >= 0) return;
        if (by >= 0 && by != i && f[by].crew == q.crew) return;
        if (q.person && by >= 0 && !f[by].person) dmg *= .62f; // you are one of thousands, but it is your evening
        q.calm = 0, q.flash = .12f;
        if (q.job == J_SKIMMER && q.active > 0) q.active = tmin(q.active, .3f);
        float a = tmin(q.shield, dmg);
        q.shield -= a, q.hp -= dmg - a;
        if (by == me && i != me) hitMark = .18f, headMark = head_ ? .25f : headMark, tell(head_ ? S_HEAD : S_HIT, .5f);
        if (i == me) hurt = tmin(1.0f, hurt + dmg * .012f), hurtFrom = from, shake = tmax(shake, tmin(.5f, dmg * .008f)), tell(S_HURT, .5f, R(.9f, 1.1f));
        if (by >= 0 && !q.person && q.foe < 0 && f[by].alive && R() < .7f && !(f[by].person && hunted[by] >= HUNTERS)) q.foe = by, q.seen = 0, hunted[by]++;
        if (q.hp <= 0) die(i, by, gun, head_);
    }
    void wreckIt(int k, int by, int gun) {
        Machine& o = m[k];
        if (!o.alive) return;
        o.alive = false;
        int d = o.driver;
        vec3 c = o.p + V(0, CRAFT[o.kind].mid, 0);
        boom(c, 2.2f);
        if (d >= 0) o.driver = -1, f[d].ride = -1, f[d].p = o.p, f[d].hp = 0, die(d, by, gun, false);
        for (int i = 0; i < 10; i++) spark(c, V(R(-9, 9), R(5, 16), R(-9, 9)), R(1, 2.2f), .35f, .2f, V(.12f, .10f, .09f), 1, 7, 0, .2f, -14);
        for (Fighter& q : f)
            if (q.alive && q.ride < 0 && len(q.p - o.p) < 5) wound((int)(&q - f.data()), 70, by, gun, c);
        if (by >= 0 && f[by].crew != o.crew) earn(by, 250, "MACHINE DOWN");
    }
    void dent(int k, float dmg, int by, int gun, vec3 at) {
        Machine& o = m[k];
        if (!o.alive || (by >= 0 && f[by].crew == o.crew)) return;
        o.hp -= dmg, o.flash = .10f;
        if (by == me && dmg > 1) hitMark = .18f, tell(S_HIT, .35f, .7f);
        if (o.driver == me && me >= 0) hurt = tmin(.6f, hurt + dmg * .0012f), hurtFrom = at;
        if (dmg > 60) sound(S_CLANG, at, 1, R(.8f, 1));
        if (o.driver >= 0 && !f[o.driver].person && by >= 0 && f[o.driver].foe < 0) f[o.driver].foe = by;
        if (o.hp <= 0) wreckIt(k, by, gun);
    }
    void boom(vec3 p, float k) {
        sound(k > 1.6f ? S_BIGBOOM : S_BOOM, p, tmin(1.6f, .6f + k * .4f), R(.88f, 1.12f));
        spark(p, V(0, 0, 0), .13f, 1.2f * k, 3.4f * k, V(1, .75f, .38f), 1, 0, 3.0f);
        for (int i = 0; i < 9; i++) spark(p, V(R(-1, 1), R(-.2f, 1.2f), R(-1, 1)) * (4.5f * k), R(.25f, .5f), .5f * k, 1.2f * k, V(1, R(.35f, .6f), .12f), .9f, 3, 1.6f, 5);
        for (int i = 0; i < 9; i++) spark(p + V(R(-1, 1), R(0, 1), R(-1, 1)) * (.6f * k), V(R(-1, 1), R(.2f, 1.4f), R(-1, 1)) * (2.8f * k), R(1.2f, 2.8f), .8f * k, 2.9f * k, V(.30f, .26f, .23f) * R(.7f, 1.2f), .55f, 3, 0, 2, .9f);
        for (int i = 0; i < 10; i++) spark(p, V(R(-1, 1), R(.3f, 1.5f), R(-1, 1)) * (9 * k), R(.4f, .9f), .05f, .02f, V(1, .7f, .3f), 1, 0, 2.5f, .6f, -14);
        if (me >= 0) {
            float d = len(p - ear);
            shake = tmax(shake, clampf(.7f * k / (1 + d * .16f), 0, .8f));
        }
    }
    void blast(vec3 p, float rad, float dmg, int by, int crew, int gun) {
        const float reach_ = rad + 1.2f;
        each(p, reach_ + 1, [&](int i) {
            Fighter& q = f[i];
            if (!q.alive || q.ride >= 0 || (q.crew == crew && i != by)) return;
            vec3 c = q.p + V(0, .95f, 0);
            float d = len(c - p);
            if (d > reach_) return;
            if (d > 1.2f && w->cast(p + V(0, .15f, 0), c - p) < .97f) return;
            float k = 1 - clampf((d - 1) / reach_, 0, .85f);
            wound(i, dmg * k * (i == by ? .5f : 1), by, gun, p);
            q.v += norm(c - p) * (4 * k);
        });
        for (size_t i = 0; i < m.size(); i++)
            if (m[i].alive && m[i].crew != crew) {
                float d = len(m[i].p + V(0, CRAFT[m[i].kind].mid, 0) - p) - CRAFT[m[i].kind].rad;
                if (d < rad) dent((int)i, dmg * .6f * (1 - clampf(d / rad, 0, 1)), by, gun, p);
            }
        for (Sentry& q : s)
            if (q.alive && q.crew != crew && len(q.p - p) < rad) q.hp -= dmg;
    }

    // ---- who is near
    static int hashAt(float x) { return tmin(HASH - 1, tmax(0, (int)((x + World::HALF) / HC))); }
    void rehash() { // each crew on its own, so looking for enemies never wades through friends
        fill.resize(f.size());
        for (int c = 0; c < CREWS; c++) {
            Crowd& q = crowd[c];
            q.first.assign(HASH * HASH + 1, 0);
            const int lo = c * per, hi = lo + per;
            int n = 0;
            for (int i = lo; i < hi; i++) {
                const Fighter& e = f[i];
                fill[i] = (e.alive ? e.ride < 0 : e.body > 0) ? hashAt(e.p.z) * HASH + hashAt(e.p.x) : -1;
                if (fill[i] >= 0) q.first[fill[i] + 1]++, n++;
            }
            for (int k = 0; k < HASH * HASH; k++) q.first[k + 1] += q.first[k];
            q.b.resize(n);
            for (int i = hi - 1; i >= lo; i--)
                if (fill[i] >= 0) q.b[--q.first[fill[i] + 1]] = { f[i].p, i }; // the ends slide down and become the beginnings
            for (int k = 0; k < HASH * HASH; k++) q.first[k] = q.first[k + 1];
            q.first[HASH * HASH] = n;
        }
        std::fill(hunted.begin(), hunted.end(), 0);
        for (const Fighter& e : f)
            if (e.alive && !e.person && e.foe >= 0) hunted[e.foe]++;
    }
    template <class F> void eachOf(int c, vec3 p, float rad, F fn) const { // one crew's bodies in the squares around p
        const Crowd& q = crowd[c];
        const int i0 = hashAt(p.x - rad), i1 = hashAt(p.x + rad);
        for (int j = hashAt(p.z - rad); j <= hashAt(p.z + rad); j++)
            for (int k = q.first[j * HASH + i0], e = q.first[j * HASH + i1 + 1]; k < e; k++)
                if (fabsf(q.b[k].p.x - p.x) < rad + 1 && fabsf(q.b[k].p.z - p.z) < rad + 1) fn(q.b[k]);
    }
    template <class F> void each(vec3 p, float rad, F fn) const {
        if (crowd[0].first.empty()) return; // before the first tick
        for (int c = 0; c < CREWS; c++) eachOf(c, p, rad, [&](const Body& b) { fn(b.k); });
    }

    struct Near4 {
        float v[4] = { 1e9f, 1e9f, 1e9f, 1e9f };
        int k[4] = { -1, -1, -1, -1 }, c[4] = { -1, -1, -1, -1 };
        void put(float x, int who, int craft) {
            for (int j = 0; j < 4; j++)
                if (x < v[j]) {
                    for (int l = 3; l > j; l--) v[l] = v[l - 1], k[l] = k[l - 1], c[l] = c[l - 1];
                    v[j] = x, k[j] = who, c[j] = craft;
                    return;
                }
        }
    };
    // the best four enemies on foot, square ring by square ring outward, until nothing further out can be better.
    // worth(k, distance) must not be less than half the distance
    template <class F> void nearest(Near4& o, vec3 p, float see, int crew, F worth) const {
        const int ci = hashAt(p.x), cj = hashAt(p.z), top = (int)ceilf(see / HC);
        for (int r = 0; r <= top; r++) {
            if ((r - 1) * HC * .5f > o.v[3]) return;
            for (int j = tmax(0, cj - r); j <= tmin(HASH - 1, cj + r); j++) {
                const bool edge = j == cj - r || j == cj + r;
                for (int i = ci - r; i <= ci + r; i += edge ? 1 : tmax(1, 2 * r)) {
                    if (i < 0 || i >= HASH) continue;
                    for (int c = 0; c < CREWS; c++) {
                        if (c == crew) continue;
                        const Crowd& q = crowd[c];
                        for (int k = q.first[j * HASH + i], e = q.first[j * HASH + i + 1]; k < e; k++) {
                            float d = len(q.b[k].p - p);
                            if (d >= see || d * .5f >= o.v[3] || !f[q.b[k].k].alive) continue;
                            float v = worth(q.b[k].k, d);
                            if (v < 1e8f) o.put(v, q.b[k].k, -1);
                        }
                    }
                }
            }
        }
    }

    // ---- shooting
    void fire(int gun, vec3 p, vec3 d, int by, int crew, int craft, float spread) {
        const Gun& g = GUN[gun];
        vec3 x = norm(cross(d, fabsf(d.y) > .95f ? V(1, 0, 0) : V(0, 1, 0))), y = cross(x, d);
        for (int i = 0; i < g.pellets; i++) {
            float a = R() * 2 * PI, q = sqrtf(R()) * spread * PI / 180;
            vec3 e = norm(d + x * (cosf(a) * q) + y * (sinf(a) * q));
            shot.push_back({ p, e * g.speed, gun, crew, by, craft, gun == G_TUBE || gun == G_CRAB || gun == G_RAYROCKET ? 5.0f : tmin(2.0f, 650 / g.speed), 0, false });
        }
        int id = gun <= G_FILAMENT ? S_RIFLE : gun == G_LONG ? S_LONG : gun == G_HEAVY || gun == G_SKIFF || gun == G_RAY ? S_HEAVY : gun == G_SCATTER ? S_SCATTER : gun == G_CRAB ? S_CANNON : gun == G_TUBE || gun == G_RAYROCKET ? S_TUBE : S_PISTOL;
        float rate = gun == G_BRICK ? .86f : gun == G_REED ? 1.14f : gun == G_FILAMENT ? 1.32f : gun == G_SENTRY ? 1.5f : 1;
        if (by == me && me >= 0) tell(id, .75f, rate * R(.97f, 1.03f));
        else sound(id, p, gun == G_CRAB ? 1.7f : .75f, rate * R(.94f, 1.06f));
        if (by != me || craft >= 0) spark(p + d * .1f, V(0, 0, 0), .05f, gun == G_CRAB ? 1.4f : .22f, gun == G_CRAB ? 2.4f : .34f, V(1, .8f, .45f), 1, 0, 2.5f);
        if (by >= 0) f[by].loud = 2.5f;
    }
    void hitDust(vec3 p, vec3 n, bool dirt) {
        for (int i = 0; i < 2; i++) spark(p, n * R(1, 3) + V(R(-1, 1), R(0, 1), R(-1, 1)), R(.3f, .7f), .06f, R(.3f, .6f), dirt ? V(.62f, .52f, .40f) : V(.55f, .52f, .48f), .5f, 3, 0, 3);
        spark(p, n * 3 + V(R(-2, 2), R(0, 2), R(-2, 2)), .25f, .035f, .01f, V(1, .8f, .4f), 1, 0, 2.5f, 1, -9);
    }
    struct Way { // what a shot runs into during this tick
        vec3 n;
        float t;
        int who, mach, sen;
    };
    std::vector<Way> ways;
    void trace(int i) { // looks at everything and changes only the shot, so many can be done at once
        Shot& q = shot[i];
        const Gun& g = GUN[q.gun];
        q.v.y -= g.fall * DT;
        vec3 d = q.v * DT, n = V(0, 1, 0);
        float t = w->cast(q.p, d, &n);
        int who = -1, mach = -1, sen = -1;
        const float dd = dot(d, d), half = sqrtf(dd) * .5f + 1;
        const vec3 mid = q.p + d * .5f;
        for (int crew = 0; crew < CREWS; crew++) {
            if (crew == q.crew) continue;
            eachOf(crew, mid, half, [&](const Body& b) {
                const Fighter& e = f[b.k];
                if (!e.alive || e.ride >= 0) return;
                float a = clampf(dot(e.p + V(0, 1, 0) - q.p, d) / dd, 0, 1); // nearest to the upright axis
                vec3 h = q.p + d * a;
                float dy = clampf(h.y, e.p.y + .15f, e.p.y + 1.72f - e.crouch * .5f) - h.y;
                float dx = e.p.x - h.x, dz = e.p.z - h.z;
                if (dx * dx + dz * dz + dy * dy < .36f * .36f && a < t) t = a, who = b.k;
                if (b.k == me && !q.near_ && dx * dx + dz * dz < 9 && q.owner != me) q.near_ = true, sound(S_WHIZ, h, .5f, .8f + .5f * ((i * 37) % 64) / 64);
            });
        }
        for (size_t k = 0; k < m.size(); k++) {
            const Machine& e = m[k];
            if (!e.alive || (int)k == q.craft || e.crew == q.crew || fabsf(e.p.x - mid.x) > 26 || fabsf(e.p.z - mid.z) > 26) continue;
            vec3 c = e.p + V(0, CRAFT[e.kind].mid, 0) - q.p;
            float R2 = CRAFT[e.kind].rad, a = clampf(dot(c, d) / dd, 0, 1);
            vec3 o = c - d * a;
            if (dot(o, o) < R2 * R2) {
                float back = sqrtf(R2 * R2 - dot(o, o)) / sqrtf(dd);
                a = tmax(0.0f, a - back);
                if (a < t) t = a, mach = (int)k, who = -1;
            }
        }
        for (size_t k = 0; k < s.size(); k++)
            if (s[k].alive && s[k].crew != q.crew && fabsf(s[k].p.x - mid.x) < half && fabsf(s[k].p.z - mid.z) < half) {
                vec3 c = s[k].p + V(0, .6f, 0) - q.p;
                float a = clampf(dot(c, d) / dd, 0, 1);
                if (len(c - d * a) < .5f && a < t) t = a, sen = (int)k, mach = who = -1;
            }
        ways[i] = { n, t, who, mach, sen };
    }
    void moveShots() {
        ways.resize(shot.size());
        gang().run((int)shot.size(), 48, [&](int i) { trace(i); });
        for (size_t i = 0; i < shot.size(); i++) {
            Shot& q = shot[i];
            const Gun& g = GUN[q.gun];
            const vec3 d = q.v * DT, n = ways[i].n;
            const int who = ways[i].who, mach = ways[i].mach, sen = ways[i].sen;
            float t = ways[i].t;
            if ((who >= 0 && !f[who].alive) || (mach >= 0 && !m[mach].alive) || (sen >= 0 && !s[sen].alive)) t = 1; // another shot was first
            q.gone += len(d) * t;
            vec3 at = q.p + d * t;
            const float far_ = lerpf(1, g.keep, smooth(25, 130, q.gone));
            if (t < 1) {
                if (who >= 0) {
                    bool hd = at.y > f[who].p.y + 1.48f - f[who].crouch * .5f && !g.splash;
                    wound(who, g.dmg * (g.splash ? .4f : 1) * far_ * (hd ? 1.75f : 1), q.owner, q.gun, at - d, hd);
                    spark(at, -norm(d) * 2, .22f, .10f, .28f, mix(V(1, 1, 1), CREWCOL[f[who].crew], .6f), .9f, 0, 1.6f);
                } else if (mach >= 0) {
                    dent(mach, g.dmg * g.armor * far_ * (f.empty() || q.owner != me ? 1 : 1.1f), q.owner, q.gun, at);
                    hitDust(at, -norm(d), false);
                } else if (sen >= 0) s[sen].hp -= g.dmg * far_, hitDust(at, -norm(d), false);
                else {
                    hitDust(at + n * .03f, n, at.y < w->heightAt(at.x, at.z) + .1f);
                    if (!g.splash && R() < .25f) sound(S_DIRT, at, .4f, R(.8f, 1.2f));
                }
                if (g.splash > 0) {
                    vec3 e = at - norm(d) * .15f;
                    if (g.splash > 2) boom(e, g.splash * .22f);
                    blast(e, g.splash, g.blast, q.owner, q.crew, q.gun);
                }
                shot[i] = shot.back(), shot.pop_back(), ways[i] = ways[shot.size()], i--;
                continue;
            }
            q.p = q.p + d, q.life -= DT;
            if ((q.gun == G_TUBE || q.gun == G_RAYROCKET) && !quiet) spark(q.p, V(R(-.4f, .4f), R(-.2f, .5f), R(-.4f, .4f)), .8f, .12f, .55f, V(.7f, .66f, .6f), .45f, 3, 0, 1);
            if (q.life <= 0) shot[i] = shot.back(), shot.pop_back(), ways[i] = ways[shot.size()], i--;
        }
    }
    vec3 eye(const Fighter& q) const { return q.p + V(0, 1.62f - q.crouch * .55f, 0); }

    // ---- on foot
    static bool sprints(const Fighter& q) { return q.c.sprint && q.c.fwd > .3f && !q.c.aim && !q.c.fire && q.crouch < .3f; }
    void walk(int i) { // changes nobody but the walker
        Fighter& q = f[i];
        const Ctl& c = q.c;
        const bool person = q.person;
        q.yaw = c.yaw, q.pitch = clampf(c.pitch, -1.5f, 1.5f);
        q.crouch = approach(q.crouch, c.crouch && q.ground ? 1.0f : 0.0f, DT * 7);
        vec3 fw = aimDir(q.yaw, 0), rt = V(-fw.z, 0, fw.x), want = fw * c.fwd + rt * c.side;
        float l = len(want);
        if (l > 1) want = want * (1 / l);
        const bool sprint = sprints(q);
        float sp = sprint ? 7.7f * (person && ups[U_LEGS] ? 1.1f : 1) : c.aim ? 3.1f : 5.2f;
        sp *= 1 - .5f * q.crouch;
        if (q.job == J_BREAKER) sp *= .94f;
        if (q.p.y < World::WATER - .7f) sp *= .55f;
        want = want * sp;
        float grip = q.ground ? 13.0f : 2.6f;
        q.v.x += (want.x - q.v.x) * tmin(1.0f, grip * DT), q.v.z += (want.z - q.v.z) * tmin(1.0f, grip * DT);
        if (c.jump && q.ground && !q.was) q.v.y = 5.6f, q.ground = false, sound(S_JUMP, q.p, .35f);
        else if (q.job == J_KITE && c.jump && !q.ground && q.fuel > 0 && q.v.y < 5.5f) {
            q.v.y += (16 + 9) * DT, q.fuel -= DT / (person && ups[U_FUEL] ? 2.4f : 1.8f);
            q.v.x += want.x * .8f * DT, q.v.z += want.z * .8f * DT;
            if (tick % 3 == 0) spark(q.p + V(0, 1.1f, 0) - fw * .25f, V(R(-.5f, .5f), -5, R(-.5f, .5f)), .28f, .13f, .05f, V(.5f, .85f, 1), 1, 0, 2);
            if (tick % 9 == 0) sound(S_BURN, q.p, .45f, R(.9f, 1.1f));
        }
        if (q.ground) q.fuel = tmin(1.0f, q.fuel + DT * .55f);
        q.was = c.jump;
        q.v.y -= 16 * DT;
        vec3 n = w->normalAt(q.p.x, q.p.z);
        vec3 p = q.p + q.v * DT;
        if (!person) { // bodies keep out of each other; people are not pushed about, bots make room for them
            const float room = .85f;
            vec3 out = V(0, 0, 0);
            for (int e = 0; e < CREWS; e++)
                eachOf(e, q.old, 0, [&](const Body& b) {
                    vec3 a = q.old - b.p;
                    float z = a.x * a.x + a.z * a.z;
                    if (b.k == i || z > room * room || fabsf(a.y) > 1.5f || !f[b.k].alive) return;
                    if (z < 1e-4f) a = V(sinf(i * 2.4f), 0, cosf(i * 2.4f)), z = 1; // exactly on top of each other
                    float l = sqrtf(z);
                    out += V(a.x, 0, a.z) * ((room - tmin(l, room * .8f)) / l);
                });
            float l = flat(out);
            if (l > .01f) p += out * (tmin(l * 5, 3.0f) / l * DT);
        }
        w->shove(p, .36f, 1.8f);
        if (q.v.y > 0) {
            float top = w->ceilAt(q.p, 1.8f);
            if (p.y + 1.8f > top) p.y = tmin(p.y, tmax(q.p.y, top - 1.8f)), q.v.y = 0;
        }
        float fl = w->floorAt(V(p.x, tmax(p.y, q.p.y), p.z), .36f), land = w->heightAt(p.x, p.z);
        if (fl <= land + .02f && n.y < .60f && land > q.p.y + .002f && q.ground) { // too steep to walk up
            vec3 dn = norm(V(n.x, 0, n.z));
            float up = q.v.x * dn.x + q.v.z * dn.z;
            if (up < 0) q.v.x -= dn.x * up, q.v.z -= dn.z * up;
            p = q.p + V(dn.x, 0, dn.z) * (2 * DT);
            fl = w->floorAt(V(p.x, q.p.y, p.z), .36f);
        }
        const float vy = q.v.y;
        if (p.y <= fl || (q.ground && vy <= 0 && p.y < fl + .45f)) {
            if (!q.ground && vy < -14) q.fall = (-vy - 14) * 11, sound(S_LAND, p, .8f, .8f);
            else if (!q.ground && vy < -4) sound(S_LAND, p, .4f);
            p.y = q.ground && fl > p.y && fl - q.p.y > .15f ? tmin(fl, q.p.y + 5 * DT) : fl;
            q.v.y = 0, q.ground = true;
        } else q.ground = false;
        const float gone = flat(p - q.p);
        q.p = p;
        q.pace = lerpf(q.pace, gone / DT, .2f);
        float was = q.stride;
        q.stride += gone * (sprint ? 1.75f : 2.1f);
        if (q.ground && (int)(q.stride / PI) != (int)(was / PI) && q.pace > 1.5f && (i == me || len(q.p - ear) < 30)) sound(S_STEP, q.p, i == me ? .28f : .22f, R(.8f, 1.2f));
    }
    void hands_(int i, bool sprint) {
        Fighter& q = f[i];
        const Ctl& c = q.c;
        int gun = gunOf(q, q.slot);
        if (c.slot >= 0 && c.slot < slots(q) && c.slot != q.slot) q.slot = c.slot, q.swap = .38f, q.reload = 0, q.fired = true, gun = gunOf(q, q.slot);
        const Gun& g = GUN[gun];
        const bool person = q.person;
        q.cool -= DT, q.swap -= DT, q.nadeCool -= DT;
        q.bloom = approach(q.bloom, 0, DT * 3.2f);
        if (q.reload > 0) {
            q.reload -= DT;
            if (q.reload <= 0) {
                q.ammo[q.slot] = magOf(q, q.slot);
                if (i == me) tell(S_RELOADED, .4f);
            }
        }
        if (gun == G_TOOL) {
            if (c.fire && q.swap <= 0) tool(i);
        } else {
            if ((c.reload && q.ammo[q.slot] < magOf(q, q.slot)) || q.ammo[q.slot] <= 0)
                if (q.reload <= 0 && q.cool <= 0) {
                    q.reload = g.reload * (person && ups[U_HANDS] ? .75f : 1);
                    if (i == me) tell(S_RELOAD, .5f);
                }
            const bool pull = c.fire && (g.hold || !q.fired);
            if (pull && q.cool <= 0 && q.reload <= 0 && q.swap <= 0 && !sprint && q.ammo[q.slot] > 0) {
                q.cool = 1 / g.rate, q.ammo[q.slot] -= 1;
                vec3 d = aimDir(q.yaw, q.pitch), from = eye(q) + d * .45f;
                float move = q.pace > 2 ? .45f : 0, air = q.ground ? 0 : .8f;
                float sp = c.aim ? g.aim + (move + air) * .35f + q.bloom * .35f : (g.hip * (1 - .3f * q.crouch) + move + air + q.bloom);
                fire(gun, from, d, i, q.crew, -1, sp);
                q.bloom = tmin(q.bloom + .28f, 2.0f);
                if (q.job == J_SKIMMER && q.active > 0) q.active = tmin(q.active, .2f);
                if (i == me) {
                    float k = g.kick * (c.aim ? .8f : 1);
                    kickP += k * .012f * R(.8f, 1.2f), kickY += k * .006f * R(-1, 1);
                }
            } else if (c.fire && !q.fired && i == me && (q.reload > 0 || sprint)) tell(S_EMPTY, .25f);
        }
        q.fired = c.fire;
        // sea urchins
        if (c.nade && q.nades > 0 && q.nadeCool <= 0) {
            q.nades--, q.nadeCool = 1.2f;
            vec3 d = aimDir(q.yaw, clampf(q.pitch + .18f, -1.4f, 1.4f));
            nade.push_back({ eye(q) + d * .6f, d * 19 + q.v * .6f, i, q.crew, 2.2f });
            sound(S_JUMP, q.p, .4f, 1.5f);
        }
        // the ability of each trade
        q.power = tmax(0.0f, q.power - DT * (person && ups[U_FUEL] ? 1.33f : 1));
        if (q.active > 0) q.active -= DT;
        if (c.power && q.power <= 0) {
            if (q.job == J_SKIMMER) q.active = 9, q.power = 22, sound(S_FADE, q.p, .6f);
            if (q.job == J_KITE) q.v = aimDir(q.yaw, tmax(.12f, q.pitch)) * 15 + V(0, 2, 0), q.ground = false, q.p.y += .1f, q.power = 9, sound(S_BURN, q.p, 1, .7f);
            if (q.job == J_BREAKER) q.shield = maxShield(q) + 90, q.active = 8, q.power = 26, sound(S_SKIN, q.p, .7f);
            if (q.job == J_MENDER) {
                q.power = 20, sound(S_MEND, q.p, .9f, .8f);
                spark(q.p + V(0, .3f, 0), V(0, 0, 0), .6f, 1, 9, V(.35f, 1, .8f), .7f, 1, 1.4f);
                eachOf(q.crew, q.p, 9, [&](const Body& b) {
                    const int k = b.k;
                    Fighter& e = f[k];
                    if (e.crew != q.crew || len(e.p - q.p) > 9 || !e.alive) return;
                    if (e.hp < 70 && k != i) earn(i, 15, "MENDED");
                    e.hp = tmin(100.0f, e.hp + 55);
                });
            }
            if (q.job == J_RIGGER) {
                vec3 at = q.p + aimDir(q.yaw, 0) * 1.6f;
                at.y = w->floorAt(at + V(0, .6f, 0), .3f);
                if (fabsf(at.y - q.p.y) < 1.2f && w->clear(q.p + V(0, .9f, 0), at + V(0, .9f, 0))) {
                    int k = -1;
                    for (size_t j = 0; j < s.size(); j++)
                        if (s[j].alive && s[j].owner == i) k = (int)j; // the old one is packed up
                    for (size_t j = 0; j < s.size() && k < 0; j++)
                        if (!s[j].alive) k = (int)j;
                    if (k >= 0) s[k] = Sentry(), s[k].alive = true, s[k].crew = q.crew, s[k].owner = i, s[k].p = at, s[k].yaw = q.yaw, s[k].hp = 260, q.power = 30, sound(S_SKIN, at, .7f, 1.4f);
                }
            }
        }
    }
    struct Nade {
        vec3 p, v;
        int by, crew;
        float t;
    };
    std::vector<Nade> nade;
    void tool(int i) {
        Fighter& q = f[i];
        const float k = (q.person && ups[U_TOOL] ? 1.5f : 1) * DT;
        vec3 e = eye(q), d = aimDir(q.yaw, q.pitch), at = e + d * 2;
        bool did = false;
        if (q.job == J_MENDER) {
            int best = -1;
            float b = .80f;
            eachOf(q.crew, q.p, 8, [&](const Body& z) {
                const int j = z.k;
                const Fighter& o = f[j];
                if (j == i || o.crew != q.crew || o.ride >= 0 || (o.alive ? o.hp >= 100 : o.body < 1)) return;
                vec3 to = o.p + V(0, o.alive ? 1.0f : .3f, 0) - e;
                float l = len(to), a = dot(to, d) / tmax(l, .1f) + (o.alive ? 0 : .1f) + (l < 2.5f ? .1f : 0);
                if (l < 7 && a > b) b = a, best = j;
            });
            if (best >= 0) {
                Fighter& o = f[best];
                at = o.p + V(0, o.alive ? 1.0f : .3f, 0), did = true;
                if (o.alive) {
                    float was = o.hp;
                    o.hp = tmin(100.0f, o.hp + 34 * k);
                    if (floorf(was / 34) != floorf(o.hp / 34)) earn(i, 10, "MENDED");
                } else {
                    o.revive += k * .75f;
                    if (o.revive >= 1) {
                        vec3 p = o.p;
                        int job = o.job, pr = o.primary;
                        rise(best, p, o.yaw, job);
                        o.primary = pr, o.hp = 70, o.shield = 0;
                        earn(i, 75, "REVIVED"), sound(S_MEND, p, .8f, 1.3f), stat[1]++;
                    }
                }
            } else if (q.hp < 100) q.hp = tmin(100.0f, q.hp + 12 * k), did = true, at = e + d * .7f - V(0, .3f, 0);
        } else {
            int best = -1;
            float b = 6.5f;
            for (size_t j = 0; j < m.size(); j++) {
                const Machine& o = m[j];
                if (!o.alive || o.crew != q.crew || o.hp >= CRAFT[o.kind].hp) continue;
                float l = len(o.p + V(0, CRAFT[o.kind].mid, 0) - e) - CRAFT[o.kind].rad;
                if (l < b && l < 4) b = l, best = (int)j;
            }
            if (best >= 0) {
                Machine& o = m[best];
                float was = o.hp;
                o.hp = tmin(CRAFT[o.kind].hp, o.hp + 75 * k), did = true, at = mix(e, o.p + V(0, CRAFT[o.kind].mid, 0), .6f);
                if (floorf(was / 150) != floorf(o.hp / 150)) earn(i, 10, "REPAIRED");
            }
            for (Sentry& o : s)
                if (!did && o.alive && o.crew == q.crew && len(o.p - q.p) < 4 && o.hp < 260) o.hp = tmin(260.0f, o.hp + 60 * k), did = true, at = o.p + V(0, .6f, 0);
        }
        if (did && !quiet) {
            vec3 a = e + d * .7f + V(-d.z, 0, d.x) * .18f - V(0, .22f, 0);
            for (int j = 0; j < 2; j++) spark(mix(a, at, R()), V(R(-.3f, .3f), R(-.1f, .5f), R(-.3f, .3f)), .25f, .06f, .02f, q.job == J_MENDER ? V(.4f, 1, .8f) : V(1, .75f, .3f), 1, 0, 2);
            if (tick % 16 == 0) sound(S_MEND, q.p, .3f, R(.95f, 1.05f));
        }
    }
    void moveNades() {
        for (size_t i = 0; i < nade.size(); i++) {
            Nade& q = nade[i];
            q.t -= DT, q.v.y -= 16 * DT;
            vec3 d = q.v * DT, n;
            float t = w->cast(q.p, d, &n);
            if (t < 1) {
                q.p = q.p + d * tmax(0.0f, t - .05f) + n * .03f;
                float a = dot(q.v, n);
                q.v = (q.v - n * a) * .62f - n * (a * .38f);
            } else q.p = q.p + d;
            if (q.t <= 0) {
                boom(q.p, 1.3f);
                blast(q.p, GUN[G_NADE].splash, GUN[G_NADE].blast, q.by, q.crew, G_NADE);
                nade[i] = nade.back(), nade.pop_back(), i--;
            }
        }
    }

    // ---- machines
    vec3 muzzle(const Machine& o, bool other = false) const {
        vec3 d = aimDir(o.tyaw, o.tpitch);
        if (o.kind == C_CRAB) return o.p + V(0, 3.1f, 0) + aimDir(o.tyaw, 0) * .85f + d * 3.1f;
        if (o.kind == C_SKIFF) return o.p + V(0, 1.5f, 0) - aimDir(o.yaw, 0) * 1.25f + d * 1.2f;
        if (o.kind == C_SHELL) return o.p + V(0, 4.9f, 0) + d * 1.4f;
        Xf x = aimXf(o.p, o.yaw, o.pitch, o.roll);
        return mul(x, V(((tick / 5) & 1) == (other ? 1 : 0) ? .62f : -.62f, -.14f, 3.5f));
    }
    void drive(int k) {
        Machine& o = m[k];
        const Craft& K = CRAFT[o.kind];
        o.age += DT, o.cool -= DT, o.cool2 -= DT, o.boost = tmin(1.0f, o.boost + DT * .2f);
        Ctl c;
        if (o.driver >= 0) c = f[o.driver].c, o.empty = 0;
        else {
            c.yaw = o.tyaw, c.pitch = o.tpitch;
            if ((o.empty += DT) > 75) { o.alive = false; return; }
        }
        const float turn = o.kind == C_CRAB ? 1.7f : 4.0f;
        o.tyaw += clampf(wrapAngle(c.yaw - o.tyaw), -turn * DT, turn * DT);
        o.tpitch = clampf(approach(o.tpitch, c.pitch, turn * DT), o.kind == C_RAY ? -1.3f : -.35f, o.kind == C_RAY ? 1.2f : .9f);
        vec3 fw = aimDir(c.yaw, 0), rt = V(-fw.z, 0, fw.x), g = w->normalAt(o.p.x, o.p.z);
        if (o.kind == C_RAY) {
            o.yaw += clampf(wrapAngle(c.yaw - o.yaw), -2.2f * DT, 2.2f * DT);
            o.pitch = approach(o.pitch, clampf(c.pitch, -1.2f, 1.1f), 1.8f * DT);
            vec3 d = aimDir(o.yaw, o.pitch * (c.fwd > .1f ? 1 : .2f)), want = d * (c.fwd * (c.fwd > 0 ? K.speed * (c.sprint ? 1.35f : 1) : 16)) + rt * (c.side * 17) + V(0, c.up * 14, 0);
            if (o.driver < 0) want = V(0, -5, 0);
            o.v += (want - o.v) * tmin(1.0f, 1.5f * DT);
            float bank = clampf(wrapAngle(c.yaw - o.yaw) * 1.4f, -.7f, .7f) * -1 + c.side * .30f;
            o.roll += (bank - o.roll) * tmin(1.0f, 4 * DT);
            vec3 p = o.p + o.v * DT;
            float hit_ = len(o.v);
            if (w->shove(p, 1.9f, 1.4f, -1.0f) && hit_ > 14) dent(k, hit_ * 6, -1, -1, p), o.v = o.v * .3f;
            float land = w->heightAt(p.x, p.z) + 1.35f;
            if (p.y < land) {
                if (o.v.y < -16) dent(k, -o.v.y * 14, -1, -1, p);
                p.y = land, o.v.y = tmax(0.0f, o.v.y);
            }
            if (p.y > FLIGHT) p.y = FLIGHT, o.v.y = tmin(0.0f, o.v.y);
            o.p = p, o.walk += DT * (1.6f + len(o.v) * .05f);
        } else {
            vec3 want = fw * c.fwd + rt * c.side;
            float l = len(want);
            if (l > 1) want = want * (1 / l);
            if (o.kind == C_SKIFF) {
                o.yaw += clampf(wrapAngle(c.yaw - o.yaw), -2.6f * DT, 2.6f * DT);
                vec3 hd = aimDir(o.yaw, 0), hr = V(-hd.z, 0, hd.x);
                want = hd * (c.fwd * K.speed * (c.sprint && o.boost > .05f && c.fwd > 0 ? 1.4f : 1)) + hr * (c.side * 12);
                if (c.sprint && c.fwd > 0) o.boost = tmax(0.0f, o.boost - DT * .5f);
                if (c.fwd < 0) want = want * .5f;
                o.roll = lerpf(o.roll, clampf(wrapAngle(c.yaw - o.yaw) * -.5f + c.side * .18f, -.4f, .4f), .1f);
            } else {
                if (l > .1f) {
                    float to = atan2f(want.x, want.z), e = wrapAngle(to - o.yaw);
                    if (o.kind == C_CRAB && fabsf(e) > PI / 2) e = wrapAngle(e + PI); // a crab does not mind walking backwards
                    o.yaw += clampf(e, -1.5f * DT, 1.5f * DT);
                }
                want = want * (K.speed * (c.sprint ? 1.25f : 1));
                if (o.kind == C_SHELL) {
                    vec3 hd = aimDir(o.yaw, 0);
                    want = hd * dot(want, hd);
                }
            }
            const float grip = o.kind == C_SKIFF ? 1.6f : 5;
            const float steep = o.kind == C_CRAB ? .45f : .66f;
            o.v.x += (want.x - o.v.x) * tmin(1.0f, grip * DT), o.v.z += (want.z - o.v.z) * tmin(1.0f, grip * DT);
            vec3 p = o.p + V(o.v.x, 0, o.v.z) * DT;
            w->shove(p, K.rad * .82f, 3, o.kind == C_CRAB ? 1.3f : .7f);
            for (size_t j = 0; j < m.size(); j++)
                if ((int)j != k && m[j].alive && m[j].kind != C_RAY) {
                    vec3 d = p - m[j].p;
                    float a = (K.rad + CRAFT[m[j].kind].rad) * .85f, q = flat(d);
                    if (q < a && q > .01f && fabsf(d.y) < 3) p.x += d.x / q * (a - q) * .5f, p.z += d.z / q * (a - q) * .5f;
                }
            vec3 n = w->normalAt(p.x, p.z);
            float land = w->floorAt(V(p.x, o.p.y, p.z), .3f, o.kind == C_CRAB ? 1.3f : .7f), hover = o.kind == C_SKIFF ? .25f : 0;
            if (o.kind == C_SKIFF) land = tmax(land, World::WATER);
            if (n.y < steep && land > o.p.y) p.x = o.p.x, p.z = o.p.z, o.v.x *= .5f, o.v.z *= .5f, land = tmin(land, o.p.y);
            if (c.jump && o.kind == C_SKIFF && o.p.y < land + .5f && o.boost > .3f) o.v.y = 8, o.boost -= .3f, sound(S_BURN, o.p, .8f, .8f);
            o.v.y -= 16 * DT;
            p.y = o.p.y + o.v.y * DT;
            if (p.y < land + hover) p.y = lerpf(p.y, land + hover, o.kind == C_SKIFF ? .25f : .5f), o.v.y = tmax(o.v.y, 0.0f);
            else if (p.y < land + hover + .5f && o.v.y <= 0 && o.kind != C_SKIFF) p.y = lerpf(p.y, land, .3f), o.v.y = 0;
            o.walk += flat(p - o.p);
            o.p = p;
            vec3 hd = aimDir(o.yaw, 0);
            o.pitch = lerpf(o.pitch, atan2f(-dot(g, hd), g.y) * (o.kind == C_CRAB ? .6f : 1), .10f);
            if (o.kind != C_SKIFF) o.roll = lerpf(o.roll, atan2f(dot(g, V(hd.z, 0, -hd.x)), g.y) * -(o.kind == C_CRAB ? .6f : 1), .10f);
        }
        if (o.kind == C_SHELL) {
            bool now = flat(o.v) < .8f && o.age > 4;
            if (now && !o.parked && o.driver == me && me >= 0) announce(o.crew, "NAUTILUS OPEN: YOUR CREW CAN SPAWN HERE");
            o.parked = now;
        }
        if (o.driver >= 0) {
            Fighter& q = f[o.driver];
            q.p = q.old = o.p, q.yaw = c.yaw, q.pitch = c.pitch, q.v = o.v;
            if (o.kind == C_CRAB && (int)(o.walk / 2.2f) != (int)((o.walk - flat(o.v) * DT) / 2.2f)) sound(S_WALK, o.p, .8f, R(.9f, 1.1f));
            if (o.kind != C_CRAB && tick % 20 == k % 20) sound(o.kind == C_RAY ? S_FLY : S_HUM, o.p, .55f, .8f + len(o.v) * .012f);
            if (c.fire && o.cool <= 0) {
                const Gun& G = GUN[K.gun];
                o.cool = 1 / G.rate;
                vec3 d = o.kind == C_RAY ? aimDir(lerpf(o.yaw, o.yaw + wrapAngle(o.tyaw - o.yaw), 1), o.tpitch) : aimDir(o.tyaw, o.tpitch);
                fire(K.gun, muzzle(o), d, o.driver, o.crew, k, G.aim);
                if (o.kind == C_CRAB) {
                    o.v -= aimDir(o.tyaw, 0) * 2.2f;
                    if (o.driver == me) shake = tmax(shake, .35f);
                }
            }
            if (c.alt && o.kind == C_RAY && o.cool2 <= 0) o.cool2 = 1 / GUN[G_RAYROCKET].rate, fire(G_RAYROCKET, muzzle(o, true), aimDir(o.tyaw, o.tpitch), o.driver, o.crew, k, .4f);
        }
        if (o.flash > 0) o.flash -= DT;
        if (o.hp < K.hp * .35f && tick % 7 == 0) spark(o.p + V(R(-.6f, .6f), K.mid + .6f, R(-.6f, .6f)), V(R(-.5f, .5f), 2, R(-.5f, .5f)), 1.6f, .3f, 1.5f, V(.10f, .09f, .09f), .5f, 3, 0, 1, .5f);
    }
    void sentries() {
        for (Sentry& q : s) {
            if (!q.alive) continue;
            q.age += DT, q.cool -= DT;
            if (q.hp <= 0 || q.age > 150 || q.owner < 0) {
                q.alive = false;
                if (q.hp <= 0) boom(q.p + V(0, .5f, 0), .6f);
                continue;
            }
            vec3 e = q.p + V(0, .85f, 0);
            if ((q.think -= DT) <= 0) {
                q.think = .3f, q.foe = -1;
                Near4 best;
                nearest(best, q.p, 46, q.crew, [&](int k, float d) { return f[k].job == J_SKIMMER && f[k].active > 0 ? 1e9f : d; });
                for (int j = 0; j < 4 && q.foe < 0 && best.k[j] >= 0; j++)
                    if (w->clear(e, f[best.k[j]].p + V(0, 1.1f, 0))) q.foe = best.k[j];
            }
            if (q.foe < 0 || !f[q.foe].alive) {
                q.yaw += .5f * DT;
                continue;
            }
            vec3 d = f[q.foe].p + V(0, 1.0f, 0) + f[q.foe].v * (len(f[q.foe].p - q.p) / 380) - e;
            float ty = aimYaw(d), er = wrapAngle(ty - q.yaw);
            q.yaw += clampf(er, -3.5f * DT, 3.5f * DT), q.pitch = lerpf(q.pitch, asinf(clampf(d.y / len(d), -1, 1)), .2f);
            if (fabsf(er) < .08f && q.cool <= 0) {
                q.cool = 1 / GUN[G_SENTRY].rate;
                fire(G_SENTRY, e + aimDir(q.yaw, q.pitch) * .75f, aimDir(q.yaw, q.pitch), q.owner, q.crew, -1, 1.1f);
            }
        }
    }

    // ---- everyone who is not you
    void look(int i) { // choose somebody to shoot at
        Fighter& q = f[i];
        const bool up = q.ride >= 0;
        const float see = q.job == J_SKIMMER && !up ? 170.0f : up ? 150.0f : 95.0f;
        vec3 e = up ? m[q.ride].p + V(0, 2.8f, 0) : eye(q);
        Near4 best;
        nearest(best, q.p, see, q.crew, [&](int k, float d) {
            const Fighter& o = f[k];
            if (o.job == J_SKIMMER && o.active > 0 && d > 7) return 1e9f;
            if (o.person && k != q.foe && hunted[k] >= HUNTERS) return 1e9f; // enough of them are after this one
            return d * (k == q.foe ? .6f : 1 + .06f * tmin(hunted[k], 20)) * (1 + .15f * fabsf(wrapAngle(aimYaw(o.p - q.p) - q.yaw)));
        });
        const bool tube = !up && q.job == J_BREAKER;
        const bool heavy = up && (m[q.ride].kind == C_CRAB || m[q.ride].kind == C_RAY);
        for (size_t k = 0; k < m.size(); k++) {
            const Machine& o = m[k];
            if (!o.alive || o.crew == q.crew || o.driver < 0) continue;
            float d = len(o.p - q.p);
            bool soft = o.kind == C_SKIFF || o.kind == C_RAY;
            if (d > see * 1.4f || !(soft || tube || heavy)) continue;
            best.put(d * (tube || heavy ? .45f : 1.5f), -1, (int)k);
        }
        int foe = -1, craft = -1;
        for (int j = 0; j < 4 && foe < 0 && craft < 0; j++) {
            if (best.v[j] > 1e8f) break;
            vec3 to = best.k[j] >= 0 ? f[best.k[j]].p + V(0, 1.2f, 0) : m[best.c[j]].p + V(0, CRAFT[m[best.c[j]].kind].mid + .4f, 0);
            if (w->clear(e, to)) foe = best.k[j], craft = best.c[j];
        }
        if (foe != q.foe || craft != q.foeCraft) q.seen = 0;
        q.foe = foe, q.foeCraft = craft;
    }
    void mind(int i) { // a few times a second: goals and who to look after
        Fighter& q = f[i];
        q.think = R(.28f, .46f);
        look(i);
        if (q.goal < 0 || R() < .03f || (w->beaconSite[q.goal] != front[q.crew][q.squad] && R() < .06f)) q.goal = goalFor(q), q.wander = 0;
        else if (post[q.goal].owner == q.crew && post[q.goal].hold >= 1 && flat(q.p - w->beacon[q.goal]) < 14 && R() < .10f) q.goal = goalFor(q), q.wander = 0;
        if (q.wander <= 0) {
            float a = R() * 2 * PI, d = R(1.5f, 9), wide = tmin(34.0f, 6 + sqrtf((float)per) * .6f); // a big crowd needs more ground than the ring round the beacon
            q.spot = V(sinf(a) * d, 0, cosf(a) * d), q.wander = R(2, 6);
            if (wide > 14 && R() < .6f) {
                d = R(9, wide);
                vec3 o = V(sinf(a) * d, 0, cosf(a) * d), b = w->beacon[q.goal];
                if (!w->shut[(size_t)World::navAt(b.z + o.z) * World::NAV + World::navAt(b.x + o.x)] && w->openLine(b, b + o) && w->lane(b, b + o)) q.spot = o, q.wander = R(5, 14);
            }
        }
        q.friend_ = -1;
        if (q.ride < 0 && q.job == J_MENDER) {
            float b = 24;
            eachOf(q.crew, q.p, 24, [&](const Body& e) {
                const int k = e.k;
                const Fighter& o = f[k];
                if (k == i || o.ride >= 0) return;
                bool need = o.alive ? o.hp < 60 : o.body > 4;
                float d = len(o.p - q.p) * (o.alive ? 1.2f : 1);
                if (need && d < b && fabsf(o.p.y - q.p.y) < 3) b = d, q.friend_ = k;
            });
            if (q.friend_ >= 0 && len(f[q.friend_].p - q.p) > 6 && !w->clear(eye(q), f[q.friend_].p + V(0, .8f, 0))) q.friend_ = -1;
        }
    }
    void botFoot(int i) {
        Fighter& q = f[i];
        Ctl& c = q.c;
        Ctl z;
        z.yaw = q.yaw, z.pitch = q.pitch;
        c = z;
        vec3 goal = w->beacon[q.goal];
        const float away = flat(goal - q.p);
        if (--q.markAge <= 0 || flat(q.mark - q.p) < 1.2f) { // finding the way is the dear part: a few times a second is enough
            const float sr = flat(q.spot);
            const bool there = away < 15 || (away < sr + 8 && w->lane(q.p, goal + q.spot));
            vec3 to = there ? goal + q.spot : w->toward(q.p, q.goal);
            if (there && flat(to - q.p) > 1 && w->shut[(size_t)World::navAt(to.z) * World::NAV + World::navAt(to.x)]) q.wander = 0, to = w->toward(q.p, q.goal);
            q.mark = to, q.markAge = 5 + (i & 3);
        }
        vec3 to = q.mark;
        q.wander -= DT, q.jig -= DT;
        if (q.friend_ >= 0) to = f[q.friend_].p;
        vec3 d = to - q.p;
        float l = flat(d), face = l > .5f ? aimYaw(d) : q.yaw, look_ = 0;
        vec3 mv = l > (q.friend_ >= 0 ? 2.6f : 1.2f) ? V(d.x / l, 0, d.z / l) : V(0, 0, 0);
        const int gun = gunOf(q, q.slot);
        bool fight = q.foe >= 0 && f[q.foe].alive;
        const bool hunt = q.foeCraft >= 0 && m[q.foeCraft].alive;
        c.slot = 0;
        if (q.friend_ >= 0 && l < 6 && (!fight || !f[q.friend_].alive)) {
            c.slot = 2, face = aimYaw(d), look_ = atan2f(-1.2f, tmax(l, .5f)), c.fire = gun == G_TOOL;
        } else if (fight || hunt) {
            vec3 at, v;
            if (fight) at = f[q.foe].p + V(0, 1.12f, 0), v = f[q.foe].v;
            else at = m[q.foeCraft].p + V(0, CRAFT[m[q.foeCraft].kind].mid, 0), v = m[q.foeCraft].v;
            if (hunt && !fight && q.job == J_BREAKER) c.slot = 1;
            const Gun& g = GUN[gun];
            vec3 e = eye(q);
            float dist = len(at - e), fly = g.speed > 0 ? dist / g.speed : 0;
            q.seen += DT;
            // the aim wanders less the longer the target stays in sight
            float miss = (.052f - .030f * q.skill) * (1 + 1.6f * expf(-q.seen * 1.4f)) * (1 + len(v) * .035f);
            float tt = tick * DT * 1.7f + i * 2.4f;
            at += v * fly + V(0, .5f * g.fall * fly * fly, 0);
            at += V(sinf(tt * 1.3f), .6f * sinf(tt * 1.9f + 1), sinf(tt * 1.1f + 2)) * (miss * dist);
            vec3 a = at - e;
            face = aimYaw(a), look_ = asinf(clampf(a.y / tmax(len(a), .1f), -1, 1));
            float off = fabsf(wrapAngle(face - q.yaw)), range = q.job == J_SKIMMER ? 170.0f : gun == G_SCATTER ? 24.0f : 95.0f;
            bool ready = q.seen > .55f - .35f * q.skill;
            // short bursts from far away
            bool burst = dist < 25 || fmodf(tick * DT + i * .37f, 1.3f) < .75f || !g.hold;
            c.fire = ready && off < .07f && dist < range && burst && (g.hold || !q.fired);
            c.aim = dist > 18;
            if (gun == G_TUBE && fight) c.fire = false;
            if (dist < 60) { // side steps while still pressing on
                vec3 s1 = V(-a.z, 0, a.x) * (1 / tmax(flat(a), .1f));
                float k = sinf(tick * DT * 1.1f + i * 1.7f) > 0 ? 1.0f : -1.0f;
                vec3 step = s1 * (k * .8f) + mv * (away > 13 ? .75f : .35f) + (gun == G_SCATTER && dist > 9 ? norm(V(a.x, 0, a.z)) * .7f : V(0, 0, 0));
                vec3 nx = q.p + step * 2.2f;
                if (!w->shut[(size_t)World::navAt(nx.z) * World::NAV + World::navAt(nx.x)]) mv = step;
                if (q.jig <= 0) q.jig = R(1.5f, 5), c.jump = R() < .35f;
            }
            if (dist < 26 && dist > 9 && q.nades > 0 && R() < .0016f) c.nade = true;
        } else {
            c.sprint = l > 6 || away > 15;
            if (R() < .003f && away < 40 && q.job == J_RIGGER) c.power = true;
        }
        if (q.job == J_KITE && !q.ground && q.fuel > .1f && q.jig > .8f && fight) c.jump = true;
        if (fight && R() < .004f) c.power = q.job != J_SKIMMER;
        if (q.job == J_SKIMMER && away < 160 && !fight && R() < .004f) c.power = true;
        if (q.job == J_MENDER && q.hp < 55 && q.power <= 0) c.power = true;
        // stuck against something: step aside, hop
        if (flat(mv) > .3f && q.pace < .7f) q.stuck += DT;
        else q.stuck = tmax(0.0f, q.stuck - DT * 2);
        if (q.stuck > .6f) {
            float a = (i & 1 ? 1 : -1) * (q.stuck > 2 ? 1.9f : 1.0f);
            mv = V(mv.x * cosf(a) + mv.z * sinf(a), 0, -mv.x * sinf(a) + mv.z * cosf(a));
            c.jump = fmodf(q.stuck, .7f) < .05f;
            if (q.stuck > 4) {
                q.stuck = 0, q.wedged = true;
            }
        }
        if (q.ammo[q.slot] < magOf(q, q.slot) * .4f && !fight) c.reload = true;
        float turn = (fight || hunt ? 5.5f + 4 * q.skill : 6.0f) * DT;
        c.yaw = q.yaw + clampf(wrapAngle(face - q.yaw), -turn, turn);
        c.pitch = q.pitch + clampf(look_ - q.pitch, -turn, turn);
        vec3 fw = aimDir(c.yaw, 0), rt = V(-fw.z, 0, fw.x);
        c.fwd = dot(mv, fw), c.side = dot(mv, rt);
    }
    void botCraft(int i) {
        Fighter& q = f[i];
        Machine& o = m[q.ride];
        Ctl& c = q.c;
        Ctl z;
        z.yaw = q.yaw, z.pitch = q.pitch;
        c = z;
        const Site& st = w->site[w->beaconSite[q.goal]];
        vec3 goal = st.p;
        float away = flat(goal - o.p), t = tick * DT;
        vec3 to = goal, mv = V(0, 0, 0);
        bool fight = q.foe >= 0 && f[q.foe].alive, hunt = q.foeCraft >= 0 && m[q.foeCraft].alive;
        vec3 at = goal, v = V(0, 0, 0);
        if (hunt) at = m[q.foeCraft].p + V(0, CRAFT[m[q.foeCraft].kind].mid, 0), v = m[q.foeCraft].v;
        else if (fight) at = f[q.foe].p + V(0, o.kind == C_CRAB ? .3f : 1.0f, 0), v = f[q.foe].v;
        float face = q.yaw, look_ = 0;
        const Gun& g = GUN[CRAFT[o.kind].gun];
        if (fight || hunt) {
            vec3 e = o.kind == C_RAY ? o.p : muzzle(o) - aimDir(o.tyaw, o.tpitch);
            float dist = len(at - e), fly = dist / g.speed, tt = t * 1.9f + i;
            q.seen += DT;
            at += v * fly + V(0, .5f * g.fall * fly * fly, 0) + V(sinf(tt), .4f * sinf(tt * 1.4f), sinf(tt * .8f + 2)) * (dist * (.030f - .016f * q.skill));
            vec3 a = at - e;
            face = aimYaw(a), look_ = asinf(clampf(a.y / tmax(len(a), .1f), -1, 1));
            c.fire = q.seen > .6f && fabsf(wrapAngle(face - o.tyaw)) < .06f && fabsf(look_ - o.tpitch) < .08f && dist < 190 && fmodf(t + i, 2.6f) < 1.7f + (o.kind == C_CRAB ? 1 : 0);
        }
        if (o.kind == C_RAY) {
            float a = t * .16f + i * 1.3f, rad = 62 + 26 * sinf(t * .21f + i);
            bool dive = (fight || hunt) && fmodf(t * .11f + i * .37f, 1.0f) < .62f;
            to = away > 170 ? goal : goal + V(sinf(a) * rad, 0, cosf(a) * rad);
            float hgt = w->heightAt(o.p.x, o.p.z), ahead = w->heightAt(o.p.x + o.v.x * 1.6f, o.p.z + o.v.z * 1.6f);
            float want = tmax(hgt, ahead) + 34 + 12 * sinf(t * .3f + i * 2) + (st.kind == K_LIGHT && away < 150 ? 14 : 0);
            vec3 d = to - o.p;
            float side = 0;
            if (dive) {
                c.fwd = len(at - o.p) > 55 ? .55f : -.1f, side = sinf(t * .5f + i) > 0 ? .9f : -.9f;
                c.alt = c.fire && len(at - o.p) < 120;
            } else {
                face = aimYaw(d), look_ = 0, c.fwd = away > 170 ? 1 : .55f, c.fire = false;
            }
            c.side = side, c.up = clampf((want - o.p.y) * .12f, -1, 1);
            vec3 no = V(0, 0, 0); // keep clear of towers and the chain
            if (flat(o.p) < 60) no = norm(V(o.p.x, 0, o.p.z));
            if (len(no) > .1f && !dive) face = aimYaw(no);
        } else {
            float halt = o.kind == C_CRAB ? (fight || hunt ? 82.0f : 46.0f) : o.kind == C_SHELL ? 112.0f : 0;
            if (hold[w->beaconSite[q.goal]].owner == q.crew && o.kind != C_SHELL) halt = tmin(halt, 50.0f);
            if (o.kind == C_SKIFF && away < 125) {
                float a = t * .17f * (i & 1 ? 1 : -1) + i;
                to = goal + V(sinf(a), 0, cosf(a)) * (96 + 12 * sinf(t * .4f + i));
            } else to = w->toward(o.p, q.goal, 7);
            vec3 d = to - o.p;
            if (away > halt && flat(d) > 1) mv = V(d.x, 0, d.z) * (1 / flat(d));
            if (flat(mv) > .3f && flat(o.v) < 1.2f) o.stuck += DT;
            else o.stuck = tmax(0.0f, o.stuck - DT);
            if (o.stuck > 2.2f) o.back = 1.6f, o.stuck = 0, q.jammed = true;
            if (o.back > 0) o.back -= DT, mv = V(-mv.z * (i & 1 ? 1 : -1) - mv.x, 0, mv.x * (i & 1 ? 1 : -1) - mv.z) * .7f;
            if (!fight && !hunt) face = flat(mv) > .1f ? aimYaw(mv) : aimYaw(goal - o.p);
            if (o.kind == C_SKIFF && flat(mv) > .1f && !(fight && away < 125)) face = aimYaw(mv), c.fire = false;
            c.sprint = !fight && away > 160;
        }
        float turn = 3.2f * DT;
        c.yaw = q.yaw + clampf(wrapAngle(face - q.yaw), -turn, turn), c.pitch = q.pitch + clampf(look_ - q.pitch, -turn, turn);
        if (o.kind != C_RAY) {
            vec3 fw = aimDir(c.yaw, 0), rt = V(-fw.z, 0, fw.x);
            c.fwd = dot(mv, fw), c.side = dot(mv, rt);
        }
        if (o.hp < CRAFT[o.kind].hp * .12f && o.kind != C_RAY) q.bail = true;
    }

    // ---- beacons and strongholds
    void ground() {
        for (Post& q : post) q.count[0] = q.count[1] = q.count[2] = 0;
        for (Hold& q : hold) q.count[0] = q.count[1] = q.count[2] = 0;
        gang().run((int)f.size(), 256, [&](int k) {
            Fighter& q = f[k];
            q.at = -1;
            if (!q.alive) return;
            for (int i = 0; i < SITES && q.at < 0; i++)
                if (flat(q.p - w->site[i].p) < 110) q.at = i;
        });
        for (const Fighter& q : f) {
            if (q.at < 0) continue;
            const Site& st = w->site[q.at];
            hold[q.at].count[q.crew]++;
            if (q.ride < 0)
                for (int b = st.beacon0; b < st.beacon0 + st.beacons; b++)
                    if (flat(q.p - w->beacon[b]) < 10.5f && fabsf(q.p.y - w->beacon[b].y) < 5) post[b].count[q.crew]++;
        }
        for (size_t b = 0; b < post.size(); b++) {
            Post& q = post[b];
            const int at = w->beaconSite[b];
            if (w->site[at].home >= 0) continue;
            int best = -1, n = 0, second = 0;
            for (int c = 0; c < CREWS; c++) {
                int k = hold[at].owner == c || reach(c, at) ? q.count[c] : 0;
                if (k > n) second = n, n = k, best = c;
                else second = tmax(second, k);
            }
            q.who = n > second ? best : -1;
            if (q.who < 0) continue;
            float d = tmin(5, n - second) * DT * .075f + DT * .05f;
            if (q.owner == q.who) q.hold = tmin(1.0f, q.hold + d);
            else {
                q.hold -= d;
                if (q.hold <= 0) {
                    q.owner = q.who, q.hold = .02f;
                    if (hold[at].owner != q.who || true)
                        each(w->beacon[b], 11, [&](int k) {
                            if (f[k].alive && f[k].ride < 0 && f[k].crew == q.who && flat(f[k].p - w->beacon[b]) < 10.5f) earn(k, 50, "BEACON TURNED");
                        });
                    sound(S_BEACON, w->beacon[b] + V(0, 3, 0), 1.2f, q.who == (me >= 0 ? f[me].crew : 0) ? 1.0f : .75f);
                }
            }
        }
        for (int i = 0; i < SITES; i++) {
            const Site& st = w->site[i];
            Hold& h = hold[i];
            if (st.home >= 0 || winner >= 0) continue;
            int n[CREWS] = {};
            for (int b = st.beacon0; b < st.beacon0 + st.beacons; b++)
                if (post[b].owner >= 0) n[post[b].owner]++;
            for (int c = 0; c < CREWS; c++) {
                bool run = c != h.owner && n[c] * 2 > st.beacons && reach(c, i);
                h.timer[c] = run ? h.timer[c] + DT / (n[c] == st.beacons ? 40.0f : 65.0f) : tmax(0.0f, h.timer[c] - DT / 30);
                if (h.timer[c] < 1) continue;
                int was = h.owner;
                h.owner = c;
                for (float& t : h.timer) t = 0;
                for (int b = st.beacon0; b < st.beacon0 + st.beacons; b++) post[b].owner = c, post[b].hold = 1;
                stat[4]++;
                announce(c, "%s TAKES %s", CREW[c], st.name);
                for (size_t k = 0; k < f.size(); k++)
                    if (f[k].alive && f[k].crew == c && flat(f[k].p - st.p) < 120) earn((int)k, 300, "STRONGHOLD TAKEN");
                if (me >= 0 && f[me].crew == c) tell(S_TAKEN, .8f);
                else if (me >= 0 && f[me].crew == was) tell(S_LOST, .8f);
                break;
            }
        }
        for (const Fighter& q : f) { // the shore battery keeps strangers out of a home
            if (!q.alive || q.at < 10) continue;
            for (int k = 0; k < 3; k++)
                if (k != q.crew && flat(q.p - w->site[10 + k].p) < 92) {
                    int i = (int)(&q - f.data());
                    if (q.ride >= 0) dent(q.ride, 260 * DT, -1, -1, w->site[10 + k].p);
                    else wound(i, 45 * DT, -1, -1, w->site[10 + k].p);
                }
        }
        if (winner < 0) {
            clock += DT;
            int lead = 0;
            for (int c = 1; c < CREWS; c++)
                if (owned(c) > owned(lead)) lead = c;
            if (owned(lead) >= WIN || clock > TIDE) {
                winner = lead, over = 16, wins[lead]++;
                announce(lead, "%s WINS THE TIDE", CREW[lead]);
                if (me >= 0) {
                    tell(f[me].crew == lead ? S_WIN : S_LOST, 1);
                    earn(me, f[me].crew == lead ? 1500.0f : 500.0f, f[me].crew == lead ? "TIDE WON" : "TIDE SERVED");
                }
            }
        } else if ((over -= DT) <= 0) deal(), announce(-1, "THE TIDE TURNS. THE MAP IS OPEN AGAIN");
    }

    // ---- one sixtieth of a second. `my` is what you want to do
    void step(const Ctl& my) {
        tick++;
        for (Fighter& q : f) q.old = q.p, q.oldYaw = q.yaw;
        for (Machine& o : m) o.old = o.p, o.oldYaw = o.yaw;
        rehash();
        if (tick % 60 == 0) command(1);
        for (size_t i = 0; i < f.size(); i++) {
            Fighter& q = f[i];
            if (!q.alive) {
                q.body -= DT;
                q.revive = tmax(0.0f, q.revive - DT * .1f);
                if ((int)i == me) {
                    respawn -= DT;
                    continue;
                }
                if ((q.wait -= DT) <= 0) spawnBot((int)i);
                continue;
            }
            q.calm += DT, q.loud -= DT;
            if (q.flash > 0) q.flash -= DT;
            if (q.calm > 5 && q.shield < maxShield(q)) q.shield = tmin(maxShield(q), q.shield + 22 * DT);
            if (q.shield > maxShield(q) && q.active <= 0) q.shield = tmax(maxShield(q), q.shield - 40 * DT);
            if (q.calm > 11 && q.hp < 100) q.hp = tmin(100.0f, q.hp + 6 * DT);
            if ((int)i == me) q.c = my;
        }
        // First everybody thinks at once: they look at each other and change only themselves. Then everybody walks at once.
        // What touches others (shooting, healing, climbing out) follows one after the other, always in the same order.
        gang().run((int)f.size(), 24, [&](int i) {
            Fighter& q = f[i];
            if (!q.alive || i == me) return;
            Roll own(q.dice);
            if ((q.think -= DT) <= 0 || q.goal < 0) mind(i);
            if (q.ride >= 0) botCraft(i);
            else botFoot(i);
        });
        for (size_t i = 0; i < f.size(); i++) {
            Fighter& q = f[i];
            if (q.bail) q.bail = false, leave((int)i);
            if (q.jammed) q.jammed = false, stat[3]++;
            if (!q.wedged) continue;
            q.wedged = false, stat[2]++, q.markAge = 0;
            if (me < 0 || flat(q.p - ear) > 70) { // only where you cannot see it
                if (q.alive && q.ride < 0 && w->freed(q.p, q.goal)) q.old = q.p, q.v = V(0, 0, 0);
            } else q.goal = goalFor(q);
        }
        gang().run((int)f.size(), 24, [&](int i) {
            Fighter& q = f[i];
            if (!q.alive || q.ride >= 0) return;
            Roll own(q.dice);
            walk(i);
        });
        for (size_t i = 0; i < f.size(); i++) {
            Fighter& q = f[i];
            if (q.fall > 0) {
                float d = q.fall;
                q.fall = 0, wound((int)i, d, -1, -1, q.p);
            }
            if (q.alive && q.ride < 0) hands_((int)i, sprints(q));
        }
        for (size_t k = 0; k < m.size(); k++)
            if (m[k].alive) drive((int)k);
        sentries();
        moveShots();
        moveNades();
        ground();
        if (me >= 0) {
            const Fighter& q = f[me];
            brine = tmin(750.0f, brine + DT * (.8f + .45f * owned(q.crew)));
            hitMark -= DT, killMark -= DT, headMark -= DT, hurt = tmax(0.0f, hurt - DT * .5f), shake = tmax(0.0f, shake - DT * 1.4f);
            (void)q;
        }
        for (size_t i = 0; i < puff.size(); i++) {
            Puff& q = puff[i];
            q.t += DT;
            if (q.t >= q.life) {
                puff[i] = puff.back(), puff.pop_back(), i--;
                continue;
            }
            q.v = q.v * (1 - tmin(1.0f, q.drag * DT)), q.v.y += q.rise * DT, q.p += q.v * DT;
        }
        for (size_t i = 0; i < feed.size(); i++)
            if ((feed[i].t += DT) > 6) feed.erase(feed.begin() + i), i--;
        for (size_t i = 0; i < news.size(); i++)
            if ((news[i].t += DT) > 6) news.erase(news.begin() + i), i--;
        for (size_t i = 0; i < pop.size(); i++)
            if ((pop[i].t += DT) > 3) pop.erase(pop.begin() + i), i--;
    }
    // the machine you could climb into from here
    int within(int i) const {
        const Fighter& q = f[i];
        int at = -1;
        float b = 3.2f;
        for (size_t k = 0; k < m.size(); k++)
            if (m[k].alive && m[k].driver < 0 && m[k].crew == q.crew) {
                float d = len(m[k].p - q.p) - CRAFT[m[k].kind].rad;
                if (d < b) b = d, at = (int)k;
            }
        return at;
    }
};

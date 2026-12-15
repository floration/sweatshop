// sim.h - the station simulation: grid, mag tubes, routers and sorters, crafting, power (substation network, solar in
// orbit, batteries through the eclipse), crew (beds, oxygen, food, water, morale, staffing), research, satellites and
// outposts on other worlds. Everything here is deterministic and independent of rendering.
#pragma once
#include "defs.h"
#include "skybake.h"

static const int GW = 80, GH = 80;
static const int DX[4] = { 1, 0, -1, 0 }, DZ[4] = { 0, 1, 0, -1 };
static const float SPACING = 0.34f;
static const float ORBIT_PERIOD = 480.0f;
static const int CORE_CAP = 500, SILO_CAP = 600;

enum Status { ST_OK, ST_IDLE, ST_NOPOWER, ST_NOINPUT, ST_BLOCKED, ST_NOCREW, ST_NOLINK, ST_NORECIPE, ST_UNREACHABLE, ST_DAMAGED, ST_COUNT };
static const char* STATUS_TXT[ST_COUNT] = { "Working", "Idle", "No power", "Waiting for input", "Output blocked", "No crew", "No power link", "Pick a recipe", "Not connected to the core", "Damaged by debris" };

struct Bld {
    int type, x, z, rot, w, h; bool alive;
    int recipe; float prog; bool crafting; int status; float workAnim, buildT, act;
    short buf[I_COUNT], out[I_COUNT];
    int crew, prio, filter, level;                // level: 0 normal, 1 Mk II
    bool powered, linked, reach;
    int n; int it[4]; float pos[4]; int src[4];   // tube contents / router buffer
    int rr; float cd, fusOut, fuelT, launchT; int launchKind; float dmgT;   // fusOut: fusion output in kW; dmgT: repair time left
    int dmg;                                      // 1 = knocked out by a debris storm until repaired
    // Everything above dmg is the layout of version 3 saves, which simply lack dmg (see Sim::load). Add new fields after it.
};
#include <stddef.h>
static const size_t BLD_V3_SIZE = offsetof(Bld, dmg);

struct Msg { std::string text; vec3 col; float t; };
struct SimEvent { int kind; int bld; float t; int a; };   // kind: 0 shuttle arrives, 1 rocket launch, 2 freighter arrives, 3 research done, 4 debris hit
enum { EV_SHUTTLE, EV_LAUNCH, EV_FREIGHT, EV_RESEARCH, EV_DEBRIS };
static const int STORM_WARN = 45, STORM_LEN = 25, RICH_LEN = 90, PHIST = 120;   // seconds; power history samples (one every 4 s = one orbit)
static const float DEFLECT_R = 6.5f;

static inline int opp(int d) { return (d + 2) & 3; }
static inline void footprint(int type, int rot, int& w, int& h) { w = BLD[type].w; h = BLD[type].h; if (rot & 1) { int t = w; w = h; h = t; } }
static inline vec3 cellPos(float x, float z) { return V(x - GW * 0.5f + 0.5f, 0, z - GH * 0.5f + 0.5f); }

struct Sim {
    std::vector<Bld> b; std::vector<int> grid;
    int inv[I_COUNT]; int capacity; long long produced[I_COUNT];
    float time; bool dirty;
    float gen, demand, satisfaction, batE, batCap, solarFactor, prevDemand;
    int crew, beds; float morale; float o2Debt, foodDebt, waterDebt; bool shortO2, shortFood, shortWater; float shortO2T, arriveT, leaveT, lowMoraleT; int crewNeeded;
    bool techDone[T_COUNT]; float techProg[T_COUNT]; int curTech; float surveyT;
    int sats[S_COUNT]; int outpost[NPLANETS], outRes[NPLANETS]; float outT[NPLANETS]; bool revealed[NPLANETS];
    int warpCores; bool won; float wonT;
    float orbitT; vec3 sunDir, sunNoon, sunSide; float sunVis, nightW;
    std::vector<Msg> msgs; std::vector<SimEvent> events;
    bool cheat; int vented = 0;
    bool relaxed = false; int tutStep = -1;          // Relaxed rules (slow life support, nobody leaves); tutorial step or -1
    long long delivered[I_COUNT];                    // items that reached storage (the tutorial watches these)
    float rateHist[60][I_COUNT]; int rateAt = 0; float rateT = 0; long long rateLast[I_COUNT];   // production per minute, sampled every second
    float perMin(int item) const { float s = 0; for (int k = 0; k < 60; k++) s += rateHist[k][item]; return s; }
    std::vector<int> techQueue;                      // queued research, started in order as each one finishes
    int outCargo[NPLANETS]; float freightWarnT = 0;  // cargo a freighter still has to unload (it waits when the docks are full)
    float richT = 0, richNext = 0; int richItem = 0; // rich asteroid flyby: time left, time to the next one, its ore
    int stormPhase = 0; float stormT = 0, stormNext = 0; int stormHits = 0, stormMax = 0;   // debris storms: 0 calm, 1 warning, 2 storm
    u32 rng = 1;
    float pHist[PHIST][3]; int pAt = 0; float pT = 0;   // power history: generation, demand, battery fraction
    std::string loadErr;
    float rnd() { return rnd01(rng); }

    void msg(const std::string& s, vec3 c = V(0.8f, 0.9f, 1.0f)) { Msg m; m.text = s; m.col = c; m.t = time; msgs.push_back(m); if (msgs.size() > 40) msgs.erase(msgs.begin()); LOG("msg: %s", s.c_str()); }

    void reset() {
        b.clear(); grid.assign(GW * GH, -1);
        memset(inv, 0, sizeof inv); memset(produced, 0, sizeof produced); memset(delivered, 0, sizeof delivered); memset(rateHist, 0, sizeof rateHist); memset(rateLast, 0, sizeof rateLast); rateAt = 0; rateT = 0; vented = 0; relaxed = false; tutStep = -1;
        time = 0; dirty = true; gen = demand = 0; satisfaction = 1; batE = batCap = 0; solarFactor = 1; prevDemand = 0;
        crew = 4; beds = 4; morale = 75; o2Debt = foodDebt = waterDebt = 0; shortO2 = shortFood = shortWater = false; shortO2T = 0; arriveT = 0; leaveT = 0; lowMoraleT = 0; crewNeeded = 0;
        memset(techDone, 0, sizeof techDone); memset(techProg, 0, sizeof techProg); curTech = -1; surveyT = 0;
        memset(sats, 0, sizeof sats); memset(outpost, 0, sizeof outpost); memset(outT, 0, sizeof outT); memset(revealed, 0, sizeof revealed); revealed[0] = true;
        for (int i = 0; i < NPLANETS; i++) outRes[i] = PLANETS[i].res[0];
        warpCores = 0; won = false; wonT = 0; orbitT = ORBIT_PERIOD * 0.1f; msgs.clear(); events.clear(); cheat = false;
        techQueue.clear(); memset(outCargo, 0, sizeof outCargo); freightWarnT = 0;
        richT = 0; richNext = 240; richItem = I_IRON_ORE; stormPhase = 0; stormT = 0; stormNext = 1200; stormHits = stormMax = 0; rng = 0x9e3779b9u;
        memset(pHist, 0, sizeof pHist); pAt = 0; pT = 0; loadErr.clear();
        float el = SKY_SUN_EL_DEG * PI / 180, az = SKY_SUN_AZ_DEG * PI / 180;
        sunNoon = V(sinf(az) * cosf(el), sinf(el), -cosf(az) * cosf(el)); sunSide = norm(cross(V(0, 1, 0), sunNoon));
        int cx = GW / 2 - 1, cz = GH / 2 - 1; place(B_CORE, cx, cz, 0, true);
        inv[I_IRON] = 60; inv[I_BEAM] = 50; inv[I_CIRCUIT] = 40; inv[I_COPPER] = 24; inv[I_SILICON] = 24; inv[I_HULL] = 12;
        inv[I_OXYGEN] = 80; inv[I_FOOD] = 60; inv[I_WATER] = 40;
        updateOrbit(0);
    }

    // ---------- grid ----------
    bool inGrid(int x, int z) const { return x >= 0 && z >= 0 && x < GW && z < GH; }
    int at(int x, int z) const { return inGrid(x, z) ? grid[z * GW + x] : -1; }
    bool unlocked(int type) const { return BLD[type].tech < 0 || techDone[BLD[type].tech]; }
    bool recipeUnlocked(int r) const { return RECIPES[r].tech < 0 || techDone[RECIPES[r].tech]; }
    bool affordable(int type) const { if (cheat) return true; for (int k = 0; k < 4; k++) { const Cost& c = BLD[type].cost[k]; if (c.item && inv[c.item] < c.n) return false; } return true; }
    int affordCount(int type) const { if (cheat) return 1 << 20; int n = 1 << 20; for (int k = 0; k < 4; k++) { const Cost& c = BLD[type].cost[k]; if (c.item && c.n > 0) n = tmin(n, inv[c.item] / c.n); } return n; }
    bool fits(int type, int x, int z, int rot) const { int w, h; footprint(type, rot, w, h); for (int i = 0; i < w; i++) for (int j = 0; j < h; j++) { if (!inGrid(x + i, z + j) || grid[(z + j) * GW + x + i] >= 0) return false; } return true; }
    int place(int type, int x, int z, int rot, bool free = false) {
        if (!fits(type, x, z, rot)) return -1;
        if (!free) { if (!affordable(type)) return -1; if (!cheat) for (int k = 0; k < 4; k++) { const Cost& c = BLD[type].cost[k]; if (c.item) inv[c.item] -= c.n; } }
        Bld n; memset(&n, 0, sizeof n); n.type = type; n.x = x; n.z = z; n.rot = rot; footprint(type, rot, n.w, n.h); n.alive = true; n.recipe = -1; n.prio = 1; n.buildT = free ? 1.0f : 0.0f;
        if (type == B_DRONEBAY) n.recipe = 0;
        if (type == B_ELECTRO) n.recipe = 8;
        if (type == B_HYDRO) n.recipe = 9;
        int id = -1; for (size_t i = 0; i < b.size(); i++) if (!b[i].alive) { id = (int)i; break; }
        if (id < 0) { id = (int)b.size(); b.push_back(n); } else b[id] = n;
        for (int i = 0; i < n.w; i++) for (int j = 0; j < n.h; j++) grid[(z + j) * GW + x + i] = id;
        dirty = true; return id;
    }
    void remove(int id, bool refund = true) {
        Bld& o = b[id]; if (!o.alive || o.type == B_CORE) return;
        if (refund) { for (int k = 0; k < 4; k++) { const Cost& c = BLD[o.type].cost[k]; if (c.item) inv[c.item] += c.n; } for (int i = 0; i < o.n; i++) inv[o.it[i]]++; for (int i = 0; i < I_COUNT; i++) inv[i] += o.buf[i] + o.out[i]; refundCraft(o);
            if (o.level > 0) for (const Cost& c : UPGRADE_COST) inv[c.item] += c.n;
            if (o.type == B_LAUNCH && o.launchT > 0) { if (o.launchKind >= 100) { inv[I_LANDER]++; inv[I_FUEL] += 4; } else { inv[I_SATELLITE]++; inv[I_FUEL] += 2; } o.launchT = 0; }   // scrubbed: payload back to storage
            for (size_t i = 0; i < events.size();) { const SimEvent& e = events[i]; if (e.bld == id && (e.kind == EV_LAUNCH || e.kind == EV_FREIGHT || e.kind == EV_DEBRIS)) events.erase(events.begin() + i); else i++; } }
        for (int i = 0; i < o.w; i++) for (int j = 0; j < o.h; j++) grid[(o.z + j) * GW + o.x + i] = -1;
        o.alive = false; dirty = true;
    }
    // give back the inputs a crafter already consumed for the craft in progress (recipe change, removal)
    void refundCraft(Bld& o) {
        if (o.crafting && o.type != B_LAB && o.recipe >= 0 && o.recipe < NRECIPES && RECIPES[o.recipe].bt == o.type) { const Recipe& r = RECIPES[o.recipe]; for (int k = 0; k < 3; k++) if (r.in[k].item) inv[r.in[k].item] += r.in[k].n; }
        if (o.crafting && o.type == B_LAB && o.recipe >= 0 && o.recipe < T_COUNT) { int p = TECHS[o.recipe].packs; if (p & 1) inv[I_DATA_A]++; if (p & 2) inv[I_DATA_B]++; if (p & 4) inv[I_DATA_C]++; }   // a lab's recipe is the tech it started on
        o.crafting = false; o.prog = 0;
    }
    vec3 center(const Bld& o) const { return cellPos(o.x + (o.w - 1) * 0.5f, o.z + (o.h - 1) * 0.5f); }
    void portCell(const Bld& o, int& px, int& pz) const {
        switch (o.rot) { case 0: px = o.x + o.w; pz = o.z + (o.h - 1) / 2; break; case 1: px = o.x + (o.w - 1) / 2; pz = o.z + o.h; break;
                         case 2: px = o.x - 1; pz = o.z + (o.h - 1) / 2; break; default: px = o.x + (o.w - 1) / 2; pz = o.z - 1; break; }
    }
    int invTotal() const { int s = 0; for (int i = 1; i < I_COUNT; i++) s += inv[i]; return s; }
    bool canUpgrade(const Bld& o) const { if (!o.alive || o.level > 0 || !upgradable(o.type) || !techDone[T_UPGRADE]) return false; if (cheat) return true; for (const Cost& c : UPGRADE_COST) if (inv[c.item] < c.n) return false; return true; }
    bool upgrade(int id) { Bld& o = b[id]; if (!canUpgrade(o)) return false; if (!cheat) for (const Cost& c : UPGRADE_COST) inv[c.item] -= c.n; o.level = 1; return true; }
    float powerOf(const Bld& o) const { return BLD[o.type].power * (o.level > 0 ? 1.3f : 1.0f); }

    // ---------- links: power network and crew reachability ----------
    void recompute() {
        dirty = false; capacity = 0; beds = 4;
        std::vector<int> nodes; int core = -1;
        for (size_t i = 0; i < b.size(); i++) { Bld& o = b[i]; if (!o.alive) continue; o.linked = false; o.reach = false;
            if (o.type == B_CORE) { core = (int)i; nodes.push_back((int)i); } if (o.type == B_SUBSTATION) nodes.push_back((int)i); }
        std::vector<char> on(b.size(), 0);
        if (core >= 0) { on[core] = 1; bool grew = true;
            while (grew) { grew = false;
                for (int a : nodes) if (on[a]) for (int c : nodes) if (!on[c]) { vec3 d = center(b[a]) - center(b[c]); if (fabsf(d.x) <= 9.5f && fabsf(d.z) <= 9.5f) { on[c] = 1; grew = true; } } } }
        // coverage
        std::vector<char> cov(GW * GH, 0);
        for (int a : nodes) if (on[a]) { const Bld& o = b[a]; int r = o.type == B_CORE ? 7 : 4; int cx = o.x + o.w / 2, cz = o.z + o.h / 2;
            for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) if (inGrid(cx + i, cz + j)) cov[(cz + j) * GW + cx + i] = 1; }
        for (size_t i = 0; i < b.size(); i++) { Bld& o = b[i]; if (!o.alive) continue;
            for (int u = 0; u < o.w && !o.linked; u++) for (int v = 0; v < o.h; v++) if (cov[(o.z + v) * GW + o.x + u]) { o.linked = true; break; }
            if (o.type == B_SUBSTATION) o.linked = on[i] != 0; }
        // reachability: flood fill through occupied cells from the core
        if (core >= 0) { std::vector<char> seen(GW * GH, 0); std::vector<int> st; st.push_back(b[core].z * GW + b[core].x); seen[st[0]] = 1;
            while (!st.empty()) { int c = st.back(); st.pop_back(); int x = c % GW, z = c / GW; int id = grid[c]; if (id >= 0) b[id].reach = true;
                for (int d = 0; d < 4; d++) { int nx = x + DX[d], nz = z + DZ[d]; if (!inGrid(nx, nz)) continue; int k = nz * GW + nx; if (seen[k] || grid[k] < 0) continue; seen[k] = 1; st.push_back(k); } } }
        for (size_t i = 0; i < b.size(); i++) { Bld& o = b[i]; if (!o.alive) continue;
            if (o.type == B_CORE) capacity += CORE_CAP; if (o.type == B_STORAGE) capacity += SILO_CAP; }
    }

    // ---------- item movement ----------
    float tubeSpeed() const { return techDone[T_MAGTUBE] ? 2.0f : 1.0f; }
    bool needsItem(const Bld& o, int item) const {
        if (o.dmg) return false;
        switch (o.type) {
        case B_CORE: case B_STORAGE: return ventCap(item) > 0 && inv[item] >= ventCap(item) ? true : invTotal() < capacity;
        case B_LAB: if (curTech < 0) return false; { int p = TECHS[curTech].packs; return ((item == I_DATA_A && (p & 1)) || (item == I_DATA_B && (p & 2)) || (item == I_DATA_C && (p & 4))) && o.buf[item] < 6; }
        case B_LAUNCH: return (item == I_SATELLITE || item == I_LANDER) ? o.buf[item] < 3 : item == I_FUEL ? o.buf[item] < 16 : false;
        case B_FUSION: return item == I_HE3 && o.buf[item] < 20;
        case B_GATE: return item == I_WARPCORE && warpCores + o.buf[item] < 50;
        case B_REFINERY: { for (int r = 0; r < NRECIPES; r++) if (RECIPES[r].bt == B_REFINERY && RECIPES[r].in[0].item == item) {
                  int tot = 0; for (int k = 0; k < I_COUNT; k++) tot += o.buf[k]; return tot < 6 && (o.buf[item] > 0 || tot < 3); } return false; }
        default:
            if (o.recipe >= 0 && RECIPES[o.recipe].bt == o.type) { const Recipe& r = RECIPES[o.recipe]; for (int k = 0; k < 3; k++) if (r.in[k].item == item) return o.buf[item] < tmax(4, r.in[k].n * 4 + 2); }
            return false;
        }
    }
    bool accept(Bld& o, int item) {
        if (!o.alive || o.buildT < 1.0f || !needsItem(o, item)) return false;
        if (o.type == B_CORE || o.type == B_STORAGE) { delivered[item]++; if (ventCap(item) > 0 && inv[item] >= ventCap(item)) { vented++; return true; } inv[item]++; return true; }
        o.buf[item]++; return true;
    }
    // gases above these amounts are vented to space instead of clogging storage (electrolyzers make hydrogen long before you need it)
    static int ventCap(int item) { return item == I_HYDROGEN ? 200 : item == I_OXYGEN ? 400 : 0; }
    bool isConveyor(int t) const { return t == B_TUBE || t == B_ROUTER || t == B_SORTER; }
    // push one item into cell (x,z) travelling in direction dir
    bool push(int x, int z, int dir, int item) {
        int id = at(x, z); if (id < 0) return false; Bld& t = b[id]; if (t.buildT < 1.0f) return false;
        if (t.type == B_TUBE) {
            if (t.rot == opp(dir)) return false;
            if (t.n >= 4 || (t.n > 0 && t.pos[t.n - 1] < SPACING)) return false;
            t.it[t.n] = item; t.pos[t.n] = (t.rot == dir) ? 0.0f : 0.5f * 0.0f; t.n++; return true;
        }
        if (t.type == B_ROUTER || t.type == B_SORTER) { if (t.n >= 2) return false; t.it[t.n] = item; t.src[t.n] = opp(dir); t.pos[t.n] = 0; t.n++; return true; }
        if (t.type == B_TRUSS || t.type == B_SUBSTATION) return false;
        return accept(t, item);
    }
    void updateTube(Bld& o, float dt) {
        float v = tubeSpeed() * dt;
        for (int i = 0; i < o.n; i++) { float lim = i == 0 ? 1.0f : o.pos[i - 1] - SPACING; o.pos[i] = tmin(o.pos[i] + v, tmax(lim, o.pos[i])); }
        if (o.n > 0 && o.pos[0] >= 1.0f) {
            if (push(o.x + DX[o.rot], o.z + DZ[o.rot], o.rot, o.it[0])) { for (int i = 1; i < o.n; i++) { o.it[i - 1] = o.it[i]; o.pos[i - 1] = o.pos[i]; } o.n--; }
        }
        o.act = o.n > 0 && o.pos[0] < 1.0f ? 1.0f : 0.0f;
    }
    void popFront(Bld& o) { for (int i = 1; i < o.n; i++) { o.it[i - 1] = o.it[i]; o.pos[i - 1] = o.pos[i]; o.src[i - 1] = o.src[i]; } o.n--; }
    // does whatever sits at (nx,nz) push items into cell (x,z)?
    bool feeds(int nx, int nz, int x, int z) const {
        int id = at(nx, nz); if (id < 0) return false; const Bld& t = b[id];
        if (t.type == B_TUBE) return nx + DX[t.rot] == x && nz + DZ[t.rot] == z;
        if (t.type == B_ROUTER || t.type == B_SORTER) return true;
        if (t.type == B_TRUSS || t.type == B_SUBSTATION || t.type == B_SOLAR || t.type == B_BATTERY || t.type == B_HAB || t.type == B_LAB || t.type == B_LAUNCH || t.type == B_FUSION || t.type == B_GATE) return false;
        int px, pz; portCell(t, px, pz); return px == x && pz == z;
    }
    // a tube fed only from one side (nothing behind it) is drawn as a curved corner; returns that side's direction or -1
    int tubeIn(const Bld& t) const {
        int r = t.rot; if (feeds(t.x - DX[r], t.z - DZ[r], t.x, t.z)) return -1;
        int side = -1, n = 0; for (int k = 1; k <= 3; k += 2) { int s = (r + k) & 3; if (feeds(t.x + DX[s], t.z + DZ[s], t.x, t.z)) { side = s; n++; } }
        return n == 1 ? side : -1;
    }
    bool pointsInto(int x, int z, int dir) { int id = at(x, z); if (id < 0) return false; const Bld& t = b[id]; return t.type == B_TUBE && t.rot == opp(dir); }
    void updateRouter(Bld& o, float dt) {
        o.cd -= dt; if (o.n == 0 || o.cd > 0) return;
        int item = o.it[0], s = o.src[0];
        if (o.type == B_ROUTER) {
            for (int k = 1; k <= 4; k++) { int d = (o.rr + k) & 3; if (d == s) continue; int nx = o.x + DX[d], nz = o.z + DZ[d]; if (pointsInto(nx, nz, d)) continue;
                if (push(nx, nz, d, item)) { o.rr = d; popFront(o); o.cd = 0.3f / tubeSpeed(); return; } }
        } else {
            int f = o.rot;
            if (item == o.filter) { if (f != s && push(o.x + DX[f], o.z + DZ[f], f, item)) { popFront(o); o.cd = 0.3f / tubeSpeed(); } return; }
            for (int k = 0; k < 2; k++) { int d = (f + ((o.rr + k) & 1 ? 1 : 3)) & 3; if (d == s) continue; int nx = o.x + DX[d], nz = o.z + DZ[d]; if (pointsInto(nx, nz, d)) continue;
                if (push(nx, nz, d, item)) { o.rr = (o.rr + k + 1) & 1; popFront(o); o.cd = 0.3f / tubeSpeed(); return; } }
        }
    }
    void pushOutputs(Bld& o, float dt) {
        o.cd -= dt; if (o.cd > 0) return;
        int px, pz; portCell(o, px, pz);
        if (o.type == B_CORE || o.type == B_STORAGE) {
            if (o.filter > 0 && inv[o.filter] > 0 && push(px, pz, o.rot, o.filter)) { inv[o.filter]--; o.cd = 0.3f; o.act = 1; }
            return;
        }
        for (int k = 1; k <= I_COUNT; k++) { int it = (o.rr + k) % I_COUNT; if (it == 0 || o.out[it] <= 0) continue;
            if (push(px, pz, o.rot, it)) { o.out[it]--; o.rr = it; o.cd = 0.25f; return; } }
    }

    // ---------- production ----------
    float crewMult() const { return (0.55f + 0.6f * morale / 100.0f) * (techDone[T_CREW] ? 1.25f : 1.0f); }
    float speedOf(const Bld& o) const {
        const BDef& d = BLD[o.type]; float s = 1;
        if (d.power > 0) s *= o.linked ? satisfaction : 0.0f;
        if (d.crew > 0) s *= o.crew > 0 ? crewMult() : 0.0f;
        if (o.type == B_REFINERY && techDone[T_REFINE]) s *= 1.5f;
        if (o.type == B_DRONEBAY && techDone[T_DRONES]) s *= 1.6f;
        if (o.type == B_FAB && techDone[T_FAB2]) s *= 1.5f;
        if (o.level > 0) s *= 1.5f;
        if (o.type == B_DRONEBAY && richT > 0 && o.recipe >= 0 && o.recipe < NRECIPES && RECIPES[o.recipe].out[0].item == richItem) s *= 3.0f;
        return s;
    }
    int baseStatus(const Bld& o) const {
        const BDef& d = BLD[o.type];
        if (d.crew > 0 && !o.reach) return ST_UNREACHABLE;
        if (d.power > 0 && !o.linked) return ST_NOLINK;
        if (d.crew > 0 && o.crew == 0) return ST_NOCREW;
        if (d.power > 0 && satisfaction < 0.05f) return ST_NOPOWER;
        return ST_OK;
    }
    void updateCrafter(Bld& o, float dt) {
        if (o.type == B_REFINERY && !o.crafting) {   // auto recipe from whatever is buffered
            int best = -1; for (int r = 0; r < NRECIPES; r++) if (RECIPES[r].bt == B_REFINERY && o.buf[RECIPES[r].in[0].item] > 0) { if (best < 0 || r == o.recipe) best = r; }
            if (best >= 0) o.recipe = best;
        }
        if (o.recipe < 0 || RECIPES[o.recipe].bt != o.type) { o.status = ST_NORECIPE; o.workAnim = damp(o.workAnim, 0, 3, dt); return; }
        const Recipe& r = RECIPES[o.recipe];
        int st = baseStatus(o);
        if (!o.crafting) {
            bool room = true; for (int k = 0; k < 2; k++) if (r.out[k].item && o.out[r.out[k].item] + r.out[k].n > tmax(4, r.out[k].n * 3)) room = false;
            bool have = true; for (int k = 0; k < 3; k++) if (r.in[k].item && o.buf[r.in[k].item] < r.in[k].n) have = false;
            if (!room) st = ST_BLOCKED; else if (!have) st = st == ST_OK ? ST_NOINPUT : st;
            else if (st == ST_OK) { for (int k = 0; k < 3; k++) if (r.in[k].item) o.buf[r.in[k].item] -= r.in[k].n; o.crafting = true; o.prog = 0; }
        }
        float sp = 0;
        if (o.crafting && st == ST_OK) {
            sp = speedOf(o); o.prog += dt * sp / r.time;
            if (o.prog >= 1) { o.prog = 0; o.crafting = false; for (int k = 0; k < 2; k++) if (r.out[k].item) { o.out[r.out[k].item] += r.out[k].n; produced[r.out[k].item] += r.out[k].n; } }
        }
        o.status = (o.crafting && st == ST_OK) ? ST_OK : (st == ST_OK && !o.crafting ? ST_IDLE : st);
        if (o.crafting && st == ST_OK) o.status = ST_OK;
        o.workAnim = damp(o.workAnim, (o.crafting && st == ST_OK) ? 1.0f : 0.0f, 3, dt);
    }
    void updateLab(Bld& o, float dt) {
        int st = baseStatus(o);
        if (curTech < 0 || techDone[curTech]) { o.status = ST_IDLE; o.workAnim = damp(o.workAnim, 0, 3, dt); return; }
        const TechDef& T = TECHS[curTech];
        if (!o.crafting) {
            bool have = (!(T.packs & 1) || o.buf[I_DATA_A] > 0) && (!(T.packs & 2) || o.buf[I_DATA_B] > 0) && (!(T.packs & 4) || o.buf[I_DATA_C] > 0);
            if (!have) st = st == ST_OK ? ST_NOINPUT : st;
            else if (st == ST_OK) { if (T.packs & 1) o.buf[I_DATA_A]--; if (T.packs & 2) o.buf[I_DATA_B]--; if (T.packs & 4) o.buf[I_DATA_C]--; o.crafting = true; o.prog = 0; o.recipe = curTech; }
        }
        if (o.crafting && st == ST_OK) {
            float mult = 1 + 0.15f * tmin(sats[S_COMMS], 4);
            o.prog += dt * speedOf(o) * mult / T.unitTime;
            if (o.prog >= 1) { o.crafting = false; o.prog = 0; addResearch(1.0f); }   // a unit started for another tech still counts for the current one
        }
        o.status = (o.crafting && st == ST_OK) ? ST_OK : st;
        o.workAnim = damp(o.workAnim, (o.crafting && st == ST_OK) ? 1.0f : 0.0f, 3, dt);
    }
    void addResearch(float u) {
        if (curTech < 0 || techDone[curTech]) return;
        techProg[curTech] += u;
        if (techProg[curTech] >= TECHS[curTech].units) { techDone[curTech] = true; msg(strf("Research complete: %s", TECHS[curTech].name), V(0.8f, 0.6f, 1.0f)); events.push_back(SimEvent{ EV_RESEARCH, -1, time, curTech }); curTech = -1; dirty = true; nextQueued(); }
    }
    // start the first queued tech whose prerequisites are done
    void nextQueued() {
        for (size_t k = 0; k < techQueue.size();) { if (techDone[techQueue[k]]) techQueue.erase(techQueue.begin() + k); else k++; }
        if (curTech >= 0) return;
        for (size_t k = 0; k < techQueue.size(); k++) if (techAvailable(techQueue[k])) { curTech = techQueue[k]; techQueue.erase(techQueue.begin() + k); msg(strf("Next research: %s", TECHS[curTech].name), V(0.8f, 0.6f, 1)); return; }
    }
    bool techAvailable(int t) const { if (techDone[t]) return false; for (int k = 0; k < 2; k++) if (TECHS[t].pre[k] >= 0 && !techDone[TECHS[t].pre[k]]) return false; return true; }

    // ---------- crew ----------
    void updateCrew(float dt) {
        // staffing: highest priority first, then by distance from the core (build order)
        std::vector<int> jobs; crewNeeded = 0;
        for (size_t i = 0; i < b.size(); i++) { Bld& o = b[i]; if (!o.alive) continue; o.crew = 0; if (BLD[o.type].crew > 0 && o.reach && o.prio > 0 && o.buildT >= 1 && !o.dmg) { jobs.push_back((int)i); crewNeeded += BLD[o.type].crew; } }
        for (size_t i = 1; i < jobs.size(); i++) for (size_t j = i; j > 0 && b[jobs[j]].prio > b[jobs[j - 1]].prio; j--) std::swap(jobs[j], jobs[j - 1]);
        int left = crew; for (int id : jobs) { int need = BLD[b[id].type].crew; if (left >= need) { b[id].crew = need; left -= need; } }
        // life support
        float use = (techDone[T_LIFE] ? 0.65f : 1.0f) * (relaxed ? 0.5f : 1.0f) * crew * dt / 60.0f;
        o2Debt += use * 0.6f; foodDebt += use * 0.3f; waterDebt += use * 0.25f;
        auto eat = [&](float& debt, int item, bool& shortf) { while (debt >= 1) { if (inv[item] > 0) { inv[item]--; debt -= 1; shortf = false; } else { shortf = true; debt = 1; break; } } };
        eat(o2Debt, I_OXYGEN, shortO2); eat(foodDebt, I_FOOD, shortFood); eat(waterDebt, I_WATER, shortWater);
        if (crew == 0) shortO2 = shortFood = shortWater = false;
        float target = 72;
        if (shortO2) target -= 55; if (shortFood) target -= 30; if (shortWater) target -= 20;
        if (crew > beds) target -= 25; else if (beds - crew >= 4) target += 8;
        if (satisfaction < 0.5f) target -= 12;
        int habs = 0; for (const Bld& o : b) if (o.alive && o.type == B_HAB && o.linked && !o.dmg && satisfaction > 0.3f) habs++;
        target += tmin(habs, 3) * 4.0f;
        morale = damp(morale, clampf(target, 0, 100), 0.05f, dt);
        // arrivals and departures
        arriveT += dt;
        int incoming = 0; for (const SimEvent& e : events) if (e.kind == EV_SHUTTLE && e.a == 0) incoming++;
        if (arriveT > 45 && crew + incoming < beds && morale > 40 && inv[I_OXYGEN] > 3 && inv[I_FOOD] > 3) { arriveT = 0; events.push_back(SimEvent{ EV_SHUTTLE, -1, time, 0 }); }
        if (relaxed) { morale = tmax(morale, 45.0f); shortO2T = lowMoraleT = 0; if (crew <= beds) leaveT = 0; }
        if (shortO2 && crew > 0) { shortO2T += dt; if (shortO2T > 25) { shortO2T = 0; crew--; msg("A crew member evacuated: no oxygen!", V(1, 0.35f, 0.3f)); } } else shortO2T = 0;
        if (morale < 22 && crew > 0) { lowMoraleT += dt; if (lowMoraleT > 40) { lowMoraleT = 0; crew--; msg("A crew member quit. Morale is too low.", V(1, 0.5f, 0.3f)); } } else lowMoraleT = 0;
        if (crew > beds) { leaveT += dt; if (leaveT > 30) { leaveT = 0; crew--; msg("A crew member left: not enough beds.", V(1, 0.6f, 0.3f)); } } else leaveT = 0;
    }

    // ---------- orbit ----------
    void updateOrbit(float dt) {
        orbitT = fmodf(orbitT + dt, ORBIT_PERIOD);
        float ph = orbitT / ORBIT_PERIOD * 2 * PI;
        sunDir = norm(sunNoon * cosf(ph) + sunSide * sinf(ph));
        float R = SKY_PLANET_R_KM, h = SKY_ALT_KM; float sinDip = sqrtf(1 - (R / (R + h)) * (R / (R + h)));
        sunVis = smooth(-sinDip - 0.015f, -sinDip + 0.03f, sunDir.y);
        nightW = smooth(0.25f, -0.6f, cosf(ph));
    }
    float eclipseIn() const {   // seconds until the next eclipse begins (or ends, if in it)
        float step = 1.0f; float t = 0; bool now = sunVis > 0.5f;
        Sim tmp; tmp.sunNoon = sunNoon; tmp.sunSide = sunSide; tmp.orbitT = orbitT;
        while (t < ORBIT_PERIOD) { tmp.updateOrbit(step); t += step; if ((tmp.sunVis > 0.5f) != now) return t; }
        return 0;
    }

    // ---------- the tick ----------
    void update(float dt) {
        time += dt;
        rateT += dt; if (rateT >= 1) { rateT -= 1; rateAt = (rateAt + 1) % 60; for (int i = 0; i < I_COUNT; i++) { long long tot = produced[i]; rateHist[rateAt][i] = (float)(tot - rateLast[i]); rateLast[i] = tot; } }
        updateOrbit(dt);
        if (dirty) recompute();
        // power
        solarFactor = sunVis;
        gen = 0; float need = 0; batCap = 0; int banks = 0; std::vector<int> reactors;
        for (size_t i = 0; i < b.size(); i++) { Bld& o = b[i]; if (!o.alive || o.buildT < 1) continue; const BDef& d = BLD[o.type];
            if (o.dmg) { o.fusOut = 0; continue; }   // knocked-out modules neither make nor use power
            if (o.type == B_CORE) gen += d.gen;
            else if (o.type == B_SOLAR && o.linked) gen += d.gen * solarFactor;
            else if (o.type == B_FUSION && o.linked) reactors.push_back((int)i);
            if (o.type == B_BATTERY && o.linked) { batCap += 40000; banks++; }
            if (d.power > 0 && o.linked) { bool busy = o.crafting || o.type == B_HAB || o.type == B_LAUNCH || o.type == B_DOCK || (o.type == B_GATE && !won) || (o.type == B_DEFLECTOR && stormPhase > 0);
                need += powerOf(o) * (busy ? 1.0f : 0.15f); }
        }
        gen += sats[S_SOLAR] * 100.0f;
        // fusion follows the load: reactors only burn Helium-3 for power the station would otherwise lack (or to top up the batteries)
        { float want = need - gen; if (batCap > batE) want += tmin(300.0f * banks, (batCap - batE) / tmax(dt, 1e-6f)); const float full = BLD[B_FUSION].gen;
          for (int id : reactors) { Bld& o = b[id]; o.fusOut = 0;
            if (o.crew <= 0) o.status = o.reach ? ST_NOCREW : ST_UNREACHABLE;
            else if (want <= 1) o.status = ST_IDLE;
            else { if (o.fuelT <= 0 && o.buf[I_HE3] > 0) { o.buf[I_HE3]--; o.fuelT = 12; }
                if (o.fuelT > 0) { float out = tmin(full, want); o.fusOut = out; o.fuelT -= dt * out / full; gen += out; want -= out; o.status = ST_OK; } else o.status = ST_NOINPUT; }
            o.workAnim = damp(o.workAnim, o.status == ST_OK ? 0.3f + 0.7f * o.fusOut / full : o.status == ST_IDLE && o.fuelT > 0 ? 0.12f : 0.0f, 1.5f, dt); } }
        demand = need; batE = tmin(batE, batCap);
        float avail = gen;
        if (gen >= need) { float surplus = gen - need; float charge = tmin(surplus, 300.0f * banks) * dt; batE = tmin(batCap, batE + charge); satisfaction = 1; }
        else { float deficit = (need - gen) * dt; float take = tmin(deficit, batE); batE -= take; avail = gen + take / tmax(dt, 1e-6f); satisfaction = need > 0 ? clampf(avail / need, 0, 1) : 1; }
        pT += dt; if (pT >= ORBIT_PERIOD / PHIST) { pT -= ORBIT_PERIOD / PHIST; pAt = (pAt + 1) % PHIST; pHist[pAt][0] = gen; pHist[pAt][1] = need; pHist[pAt][2] = batCap > 0 ? batE / batCap : 0; }
        updateHazards(dt);
        // buildings
        for (size_t i = 0; i < b.size(); i++) {
            Bld& o = b[i]; if (!o.alive) continue;
            if (o.buildT < 1) { o.buildT = tmin(1.0f, o.buildT + dt * 1.6f); continue; }
            o.act = damp(o.act, 0, 4, dt);
            if (o.dmg) { repair(o, dt); continue; }
            switch (o.type) {
            case B_TUBE: updateTube(o, dt); break;
            case B_ROUTER: case B_SORTER: updateRouter(o, dt); break;
            case B_DRONEBAY: case B_REFINERY: case B_FAB: case B_ELECTRO: case B_HYDRO: updateCrafter(o, dt); pushOutputs(o, dt); break;
            case B_CORE: case B_STORAGE: pushOutputs(o, dt); o.status = ST_OK; break;
            case B_LAB: updateLab(o, dt); break;
            case B_HAB: o.status = !o.reach ? ST_UNREACHABLE : o.linked ? (satisfaction > 0.3f ? ST_OK : ST_NOPOWER) : ST_NOLINK; o.workAnim = damp(o.workAnim, o.status == ST_OK ? 1.0f : 0.15f, 0.5f, dt); break;
            case B_LAUNCH: o.status = baseStatus(o); if (o.launchT > 0) { o.launchT -= dt; if (o.launchT <= 0) finishLaunch(o); } break;
            case B_DOCK: o.status = baseStatus(o); pushOutputs(o, dt); break;
            case B_GATE: o.status = baseStatus(o); if (o.buf[I_WARPCORE] > 0 && o.status == ST_OK) { warpCores += o.buf[I_WARPCORE]; o.buf[I_WARPCORE] = 0; if (warpCores >= 50 && !won) { won = true; wonT = time; msg("THE WARP GATE IS OPEN.", V(0.5f, 1, 1)); } } o.workAnim = damp(o.workAnim, warpCores / 50.0f, 1, dt); break;
            case B_SOLAR: o.status = o.linked ? (solarFactor > 0.1f ? ST_OK : ST_IDLE) : ST_NOLINK; break;
            case B_FUSION: if (!o.linked) o.status = ST_NOLINK; break;
            case B_BATTERY: o.status = o.linked ? ST_OK : ST_NOLINK; break;
            case B_DEFLECTOR: o.status = !o.linked ? ST_NOLINK : satisfaction < 0.3f ? ST_NOPOWER : ST_OK; o.workAnim = damp(o.workAnim, o.status == ST_OK ? (stormPhase == 2 ? 1.0f : stormPhase == 1 ? 0.6f : 0.25f) : 0.0f, 2, dt); break;
            default: o.status = ST_OK; break;
            }
        }
        // beds
        beds = 4; for (const Bld& o : b) if (o.alive && o.type == B_HAB && o.buildT >= 1 && o.linked && o.reach && !o.dmg) beds += 6;
        updateCrew(dt);
        // events become crew
        for (size_t i = 0; i < events.size();) { SimEvent& e = events[i];
            if (e.kind == EV_SHUTTLE && e.a == 0 && time - e.t > 9.0f) { e.a = 1; crew++; msg(strf("Shuttle docked: a new crew member arrived (%d aboard).", crew), V(0.5f, 1, 0.6f)); }
            if (time - e.t > 30 || (e.kind == EV_DEBRIS && time - e.t > 6)) { events.erase(events.begin() + i); continue; }
            i++; }
        // satellites
        if (sats[S_SURVEY] > 0) { surveyT += dt; if (surveyT > 60) { surveyT = 0; addResearch(0.5f * sats[S_SURVEY]); } }
        for (int p = 1; p < NPLANETS; p++) if (!revealed[p] && sats[S_SURVEY] >= PLANETS[p].survey && (!PLANETS[p].deep || techDone[T_DEEP])) { revealed[p] = true; msg(strf("Survey found %s.", PLANETS[p].name), V(1, 0.85f, 0.4f)); }
        // outposts send freighters; a freighter that finds every docking port full waits in orbit instead of dumping its cargo
        freightWarnT -= dt;
        for (int p = 1; p < NPLANETS; p++) if (outpost[p] > 0) {
            float period = 60.0f / (1 + 0.15f * tmin(sats[S_COMMS], 4));
            outT[p] += dt; if (outT[p] < period) continue;
            if (outCargo[p] <= 0) outCargo[p] = 8 * outpost[p];
            int dock = -1, room = 0; for (size_t i = 0; i < b.size(); i++) { const Bld& o = b[i]; if (o.alive && o.type == B_DOCK && o.status == ST_OK) { int s = 0; for (int k = 0; k < I_COUNT; k++) s += o.out[k]; if (60 - s > room) { room = 60 - s; dock = (int)i; } } }
            if (dock < 0) { outT[p] = period - 5;
                if (freightWarnT <= 0) { freightWarnT = 60; bool any = false; for (const Bld& o : b) if (o.alive && o.type == B_DOCK) any = true;
                    msg(strf("A freighter from %s is holding in orbit: %s.", PLANETS[p].name, any ? "every Docking Port is full or offline" : "build a Docking Port"), V(1, 0.75f, 0.35f)); }
                continue; }
            int n = tmin(outCargo[p], room); Bld& d = b[dock];
            d.out[outRes[p]] += n; produced[outRes[p]] += n; outCargo[p] -= n; events.push_back(SimEvent{ EV_FREIGHT, dock, time, p });
            outT[p] = outCargo[p] > 0 ? period - 12 : 0;   // the rest comes down on the next shuttle run
        }
    }

    // ---------- hazards and windfalls: rich asteroids, debris storms ----------
    static bool exposed(int type) { return type == B_SOLAR || type == B_BATTERY || type == B_DRONEBAY || type == B_REFINERY || type == B_FAB || type == B_ELECTRO || type == B_HYDRO || type == B_HAB || type == B_LAB || type == B_LAUNCH || type == B_DOCK; }
    bool shielded(const Bld& o) const {
        vec3 c = center(o);
        for (const Bld& d : b) if (d.alive && d.type == B_DEFLECTOR && d.buildT >= 1 && d.linked && !d.dmg && satisfaction >= 0.3f) { vec3 k = center(d) - c; if (fabsf(k.x) <= DEFLECT_R && fabsf(k.z) <= DEFLECT_R) return true; }
        return false;
    }
    int stationSize() const { int n = 0; for (const Bld& o : b) if (o.alive && exposed(o.type)) n++; return n; }
    void updateHazards(float dt) {
        static const int ORES[4] = { I_IRON_ORE, I_COPPER_ORE, I_SILICATE, I_ICE };
        if (richT > 0) { richT -= dt; if (richT <= 0) { richT = 0; msg("The rich asteroid has drifted out of reach."); } }
        else { richNext -= dt; if (richNext <= 0) { richItem = ORES[(int)(rnd() * 4) & 3]; richT = RICH_LEN; richNext = 360 + rnd() * 300;
            msg(strf("A rich %s asteroid is passing! Drone Bays mining %s work 3x faster for %d s.", ITEMS[richItem].name, ITEMS[richItem].name, RICH_LEN), V(1, 0.85f, 0.4f)); } }
        if (relaxed) { stormPhase = 0; return; }   // relaxed rules: no storms
        if (stormPhase == 0) { stormNext -= dt;
            if (stormNext <= 0) { if (stationSize() >= 12) { stormPhase = 1; stormT = STORM_WARN; msg(strf("Debris storm in %d s! Modules outside a Deflector's field can be knocked out.", STORM_WARN), V(1, 0.45f, 0.3f)); } else stormNext = 60; } }
        else if (stormPhase == 1) { stormT -= dt; if (stormT <= 0) { stormPhase = 2; stormT = STORM_LEN; stormHits = 0; stormMax = clampi(2 + stationSize() / 10, 2, 6); } }
        else { stormT -= dt;
            if (stormHits < stormMax && rnd() < dt * stormMax / (float)STORM_LEN) {   // a hit, on a random unshielded module
                std::vector<int> c; for (size_t i = 0; i < b.size(); i++) { const Bld& o = b[i]; if (o.alive && o.buildT >= 1 && !o.dmg && exposed(o.type) && !shielded(o)) c.push_back((int)i); }
                stormHits++;
                if (!c.empty()) { int id = c[(size_t)(rnd() * c.size()) % c.size()]; Bld& o = b[id]; refundCraft(o); o.dmg = 1; o.dmgT = 0; o.workAnim = 0; o.status = ST_DAMAGED; events.push_back(SimEvent{ EV_DEBRIS, id, time, 0 });
                    msg(strf("Debris hit a %s!", BLD[o.type].name), V(1, 0.4f, 0.3f)); } }
            if (stormT <= 0) { stormPhase = 0; stormNext = 720 + rnd() * 480; int broken = 0; for (const Bld& o : b) if (o.alive && o.dmg) broken++;
                msg(broken ? strf("The storm has passed. %d module%s need repairs (2 Hull Panels each).", broken, broken > 1 ? "s" : "") : std::string("The storm has passed with no damage."), V(0.6f, 0.9f, 1)); } }
    }
    // crews patch up knocked-out modules with hull panels from storage
    void repair(Bld& o, float dt) {
        o.status = ST_DAMAGED; o.workAnim = damp(o.workAnim, 0, 3, dt);
        if (o.dmgT <= 0) { if (crew > 0 && inv[I_HULL] >= 2) { inv[I_HULL] -= 2; o.dmgT = 20; } return; }
        o.dmgT -= dt; if (o.dmgT <= 0) { o.dmg = 0; o.dmgT = 0; dirty = true; }
    }

    // ---------- space program ----------
    int findLaunchBay(int payload, int fuel) const {
        for (size_t i = 0; i < b.size(); i++) { const Bld& o = b[i]; if (o.alive && o.type == B_LAUNCH && o.status == ST_OK && o.launchT <= 0 && o.buf[payload] > 0 && o.buf[I_FUEL] >= fuel) return (int)i; }
        return -1;
    }
    bool launchSat(int kind) {
        int id = findLaunchBay(I_SATELLITE, 2); if (id < 0) return false;
        Bld& o = b[id]; o.buf[I_SATELLITE]--; o.buf[I_FUEL] -= 2; o.launchT = 6; o.launchKind = kind; events.push_back(SimEvent{ EV_LAUNCH, id, time, kind }); return true;
    }
    bool launchLander(int planet) {
        int id = findLaunchBay(I_LANDER, 4); if (id < 0) return false;
        Bld& o = b[id]; o.buf[I_LANDER]--; o.buf[I_FUEL] -= 4; o.launchT = 6; o.launchKind = 100 + planet; events.push_back(SimEvent{ EV_LAUNCH, id, time, 100 + planet }); return true;
    }
    void finishLaunch(Bld& o) {
        if (o.launchKind >= 100) { int p = o.launchKind - 100; outpost[p] = tmin(outpost[p] + 1, 3); msg(strf("Lander touched down on %s: outpost level %d.", PLANETS[p].name, outpost[p]), V(1, 0.7f, 0.4f)); }
        else { sats[o.launchKind]++; msg(strf("%s reached orbit.", SAT_NAMES[o.launchKind]), V(1, 0.9f, 0.5f)); }
    }

    // ---------- save / load ----------
    // Version 4 starts with a layout fingerprint (struct size and array lengths), so a save from a build with a different
    // layout is refused with a clear message instead of loading garbage. Version 3 saves (before hazards, upgrades and the
    // saved research queue) still load. Change Bld, I_COUNT, T_COUNT, NPLANETS or S_COUNT and the fingerprint changes:
    // then bump SAVE_VER and keep a reader for the old one, like loadV3 below.
    static const u32 SAVE_V3 = 0x5350414bu + 3, SAVE_VER = 0x5350414bu + 4;
    static void layout(int* l) { l[0] = (int)sizeof(Bld); l[1] = I_COUNT; l[2] = T_COUNT; l[3] = NPLANETS; l[4] = S_COUNT; l[5] = (int)sizeof(SimEvent); }
    bool save(const char* path) {
        std::string tmp = std::string(path) + ".tmp";   // write to the side, then swap, so a crash mid-save never eats the old save
        FILE* f = fopen(tmp.c_str(), "wb"); if (!f) return false;
        u32 ver = SAVE_VER; fwrite(&ver, 4, 1, f); int lay[6]; layout(lay); fwrite(lay, sizeof lay, 1, f);
        fwrite(inv, sizeof inv, 1, f); fwrite(produced, sizeof produced, 1, f);
        float fl[] = { time, morale, o2Debt, foodDebt, waterDebt, arriveT, surveyT, orbitT, batE, wonT, richT, richNext, stormT, stormNext }; fwrite(fl, sizeof fl, 1, f);
        int in[] = { crew, curTech, warpCores, won ? 1 : 0, richItem, stormPhase, stormHits, stormMax, (int)rng, relaxed ? 1 : 0, tutStep }; fwrite(in, sizeof in, 1, f);
        fwrite(techDone, sizeof techDone, 1, f); fwrite(techProg, sizeof techProg, 1, f); fwrite(sats, sizeof sats, 1, f);
        fwrite(outpost, sizeof outpost, 1, f); fwrite(outRes, sizeof outRes, 1, f); fwrite(outT, sizeof outT, 1, f); fwrite(revealed, sizeof revealed, 1, f); fwrite(outCargo, sizeof outCargo, 1, f);
        u32 n = (u32)b.size(); fwrite(&n, 4, 1, f); if (n) fwrite(b.data(), sizeof(Bld), n, f);
        n = (u32)techQueue.size(); fwrite(&n, 4, 1, f); if (n) fwrite(techQueue.data(), sizeof(int), n, f);
        n = (u32)events.size(); fwrite(&n, 4, 1, f); if (n) fwrite(events.data(), sizeof(SimEvent), n, f);   // shuttles, launches and freighters in flight
        bool ok = !ferror(f); fclose(f);
        if (!ok) { ::remove(tmp.c_str()); return false; }
        std::string bak = std::string(path) + ".bak"; ::remove(bak.c_str()); ::rename(path, bak.c_str());   // Windows' rename won't overwrite
        if (::rename(tmp.c_str(), path) != 0) { ::rename(bak.c_str(), path); return false; }
        ::remove(bak.c_str()); return true;
    }
    bool load(const char* path) {
        loadErr.clear();
        FILE* f = fopen(path, "rb"); if (!f) { loadErr = "No save to load."; return false; }
        u32 ver = 0; if (fread(&ver, 4, 1, f) != 1 || (ver != SAVE_VER && ver != SAVE_V3)) { fclose(f); loadErr = "That save is from a different version of SPAK and can't be loaded."; return false; }
        if (ver == SAVE_VER) { int lay[6], want[6]; layout(want); if (fread(lay, sizeof lay, 1, f) != 1 || memcmp(lay, want, sizeof lay) != 0) { fclose(f); loadErr = "That save is from a different build of SPAK and can't be loaded."; return false; } }
        reset(); b.clear();
        auto rd = [&](void* p, size_t sz) { return fread(p, sz, 1, f) == 1; };
        bool ok = rd(inv, sizeof inv) && rd(produced, sizeof produced);
        float fl[14] = {}; int in[11] = { 0, -1, 0, 0, I_IRON_ORE, 0, 0, 0, 1, 0, -1 };
        if (ver == SAVE_V3) {   // version 3: shorter tech arrays, no hazards, no queue, buildings without dmg, an optional trailer
            static_assert(I_COUNT == 26 && NPLANETS == 6 && S_COUNT == 3, "version 3 saves assume these array lengths");
            const int T3 = 16; bool td[T3]; float tp[T3]; int in3[4];
            ok = ok && rd(fl, 10 * sizeof(float)) && rd(in3, sizeof in3) && rd(td, sizeof td) && rd(tp, sizeof tp) && rd(sats, sizeof sats);
            ok = ok && rd(outpost, sizeof outpost) && rd(outRes, sizeof outRes) && rd(outT, sizeof outT) && rd(revealed, sizeof revealed);
            for (int k = 0; k < 4; k++) in[k] = in3[k]; for (int t = 0; t < T3; t++) { techDone[t] = td[t]; techProg[t] = tp[t]; }
            fl[10] = 0; fl[11] = richNext; fl[12] = 0; fl[13] = stormNext;
            u32 n = 0; ok = ok && rd(&n, 4) && n < 100000;
            if (ok) { b.resize(n); for (u32 i = 0; i < n && ok; i++) { memset(&b[i], 0, sizeof(Bld)); ok = fread(&b[i], BLD_V3_SIZE, 1, f) == 1; b[i].level = 0; b[i].fusOut = 0; b[i].dmgT = 0; } }   // level / fusOut / dmgT were unused fields in v3
            int ex[3] = { 0, 0, -1 }; if (ok && fread(ex, sizeof ex, 1, f) == 1 && ex[0] == 0x58544531) { in[9] = ex[1]; in[10] = ex[2]; }
        } else {
            ok = ok && rd(fl, sizeof fl) && rd(in, sizeof in) && rd(techDone, sizeof techDone) && rd(techProg, sizeof techProg) && rd(sats, sizeof sats);
            ok = ok && rd(outpost, sizeof outpost) && rd(outRes, sizeof outRes) && rd(outT, sizeof outT) && rd(revealed, sizeof revealed) && rd(outCargo, sizeof outCargo);
            u32 n = 0; ok = ok && rd(&n, 4) && n < 100000; if (ok) { b.resize(n); if (n) ok = fread(b.data(), sizeof(Bld), n, f) == n; }
            ok = ok && rd(&n, 4) && n <= T_COUNT; if (ok) { techQueue.resize(n); if (n) ok = fread(techQueue.data(), sizeof(int), n, f) == n; }
            ok = ok && rd(&n, 4) && n < 10000; if (ok) { events.resize(n); if (n) ok = fread(events.data(), sizeof(SimEvent), n, f) == n; }
        }
        fclose(f);
        if (!ok) { reset(); loadErr = "The save file is damaged."; return false; }
        for (int t : techQueue) if (t < 0 || t >= T_COUNT) { techQueue.clear(); break; }
        memcpy(rateLast, produced, sizeof rateLast);
        time = fl[0]; morale = fl[1]; o2Debt = fl[2]; foodDebt = fl[3]; waterDebt = fl[4]; arriveT = fl[5]; surveyT = fl[6]; orbitT = fl[7]; batE = fl[8]; wonT = fl[9];
        richT = fl[10]; richNext = fl[11]; stormT = fl[12]; stormNext = fl[13];
        crew = in[0]; curTech = in[1]; warpCores = in[2]; won = in[3] != 0; richItem = in[4]; stormPhase = in[5]; stormHits = in[6]; stormMax = in[7]; rng = (u32)in[8] ? (u32)in[8] : 1; relaxed = in[9] != 0; tutStep = in[10];
        grid.assign(GW * GH, -1); for (size_t i = 0; i < b.size(); i++) { const Bld& o = b[i]; if (!o.alive) continue; for (int u = 0; u < o.w; u++) for (int v = 0; v < o.h; v++) grid[(o.z + v) * GW + o.x + u] = (int)i; }
        dirty = true; updateOrbit(0); msgs.clear(); msg("Station loaded."); return true;
    }
};

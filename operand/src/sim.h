// sim.h - the match itself, without any drawing. It moves in ticks of 1/16 s and only ever changes through commands, so two PCs that
// feed it the same commands in the same ticks have the same match (online play sends nothing else).
#pragma once
#include "world.h"

enum { O_NONE, O_MOVE, O_AMOVE, O_ATTACK, O_HOLD, O_PATROL, O_GATHER, O_BUILD, O_MAKE, O_REPAIR };
struct Order {
    u8 type, k;
    vec3 p;   // my own place in the group
    int cell; // where the whole group goes
    u32 t;
};
enum { C_NONE, C_MOVE, C_AMOVE, C_ATTACK, C_STOP, C_HOLD, C_PATROL, C_GATHER, C_BUILD, C_REPAIR, C_TRAIN, C_UNQUEUE, C_RALLY, C_HARVEST, C_DEPLOY, C_POWER, C_SCRAP, C_LEAVE, C_CAM, C_TOBOT, C_COUNT };
struct Cmd {
    u8 player, type, k, more; // more: after what they are doing, not instead
    vec3 p;
    u32 t;
    std::vector<u32> ids;
};
static Cmd mkCmd(int player, int type) {
    Cmd c;
    c.player = (u8)player, c.type = (u8)type, c.k = c.more = 0;
    c.p = V(0, 0, 0);
    c.t = 0;
    return c;
}

static const int MAXE = 2048, MAXQ = 10, QLEN = 6;
struct Ent {
    u32 id;
    u8 kind, owner, nq, nqueue;
    vec3 p, f, a, v; // place, facing, where the gun points, speed
    vec3 was;        // a tick ago, for drawing in between
    vec3 wasF, wasA;
    float hp, build, cd, recoil;
    Order q[MAXQ];
    u32 tgt, last; // what it shoots at; who hurt it last
    int hurtAt;
    // haulers
    int carry, carryK;
    float timer;
    bool digging;
    // ore, refineries
    int amount, busyAt;
    u32 busyBy, link;
    // buildings
    u8 queue[QLEN];
    float prog, clock; // clock: seconds of overclock left
    vec3 rally;
    u32 rallyT;
    bool hasRally;
    float grow, ripe, fert;
    float deploy;
    bool wantDeploy;
    // walking
    bool direct;
    float stuck;
    int chase;
    u8 seenBy; // players who know of it
    float walked;
};
struct Shot {
    int shot, owner, kind;
    vec3 from, to;
    u32 by, at;
    int born, lands;
    float dmg, bonus, splash;
    int bonusCls, hits;
};
struct Area { // a scan or shells on their way
    int kind, player, until;
    vec3 p;
};
enum { E_SHOT, E_HIT, E_DIE, E_DONE, E_PLACED, E_TRAINED, E_POOR, E_HUNGRY, E_FULL, E_HURT, E_HARVEST, E_POWER, E_BOOM, E_UPGRADE, E_DROP, E_BADPLACE, E_OUT, E_COLLAPSE, E_NOCHARGE };
struct Event {
    int type, player, kind;
    vec3 p, q;
    u32 id;
};
struct Player {
    bool in, bot, alive;
    int team, skill; // of the bot
    bool tuned;      // a bot from the lab: these three instead of the skill
    int apm, wit, craft; // orders a minute at most; how good its decisions are and how far from the textbook it strays, 0 to 100
    int ore, grain, flux, used, cap;
    float charge;
    int up[UP_COUNT];
    vec3 cam, camF;
    int kills, lost, cmds, worth, mined, made;
    int alarmAt;
    vec3 alarm;
    int curve[32], ncurve; // army and buildings, once a minute
};
struct Setup {
    int theme;
    u32 seed;
    bool in[PLAYERS], bot[PLAYERS];
    int team[PLAYERS], skill[PLAYERS], place[PLAYERS];
    bool tuned[PLAYERS];
    int apm[PLAYERS], wit[PLAYERS], craft[PLAYERS];
};

struct Sim {
    World w;
    std::vector<Ent> e;
    std::vector<u32> gen;
    std::vector<int> freeE;
    std::vector<Shot> shots;
    std::vector<Area> areas;
    std::vector<Event> events;
    Player pl[PLAYERS];
    u32 rng;
    int tick, winner; // winner: a team, or -1
    bool over, collapse;
    std::vector<u8> vis, seen; // a bit for every player, for every cell
    std::vector<int> refund;

    float now() const { return tick * DT; }
    Ent* get(u32 id) {
        if (!id) return 0;
        u32 i = id & (MAXE - 1);
        return i < e.size() && e[i].id == id ? &e[i] : 0;
    }
    const Def& def(const Ent& u) const { return DEF[u.kind]; }
    bool foe(int a, int b) const { return a < PLAYERS && b < PLAYERS && pl[a].team != pl[b].team; }
    int teamMask(int p) const {
        int m = 0;
        for (int i = 0; i < PLAYERS; i++)
            if (pl[i].in && pl[i].team == pl[p].team) m |= 1 << i;
        return m;
    }
    bool sees(int p, const Ent& u) const { return u.owner == p || (vis[w.cellAt(u.p)] & teamMask(p)); }
    bool air(const Ent& u) const { return (DEF[u.kind].cls & A_AIR) != 0; }
    bool done(const Ent& u) const { return u.build >= 1; }
    void say(int type, int player, int kind, vec3 p, u32 id = 0, vec3 q = V(0, 0, 0)) {
        if (events.size() < 4000) events.push_back({ type, player, kind, p, q, id });
    }
    vec3 middle(const Ent& u) const {
        float h = isBuilding(u.kind) ? DEF[u.kind].radius * .5f : air(u) ? AIR_HIGH : u.kind == U_STILT ? 4.4f : 1.1f;
        return (air(u) ? w.surface(u.p) : u.p) + w.upAt(u.p) * h;
    }

    Ent& spawn(int kind, int owner, vec3 p, vec3 f, bool ready) {
        int i;
        if (!freeE.empty()) i = freeE.back(), freeE.pop_back();
        else {
            i = (int)e.size();
            if (i >= MAXE - 1) i = MAXE - 1, LOG("too many things");
            if (i >= (int)e.size()) e.push_back(Ent()), gen.push_back(0);
        }
        Ent& u = e[i];
        memset((void*)&u, 0, sizeof u);
        gen[i]++;
        u.id = gen[i] << 11 | (u32)i;
        u.kind = (u8)kind, u.owner = (u8)owner;
        vec3 up = w.upAt(p);
        u.p = u.was = w.ground(p);
        u.f = u.a = u.wasF = u.wasA = norm(World::flat(f, up));
        u.build = ready ? 1.0f : 0.0f;
        u.hp = ready ? DEF[kind].hp : DEF[kind].hp * .1f;
        u.hurtAt = -9999;
        u.busyAt = -9;
        u.chase = -1;
        if (isBuilding(kind)) {
            w.blockRound(u.p, DEF[kind].radius - .4f, 1);
            u.fert = w.fert[w.cellAt(u.p)];
            u.rally = u.p;
        }
        if (kind == R_ORE) w.blockRound(u.p, 1.2f, 1);
        return u;
    }
    void remove(Ent& u) {
        int i = (int)(u.id & (MAXE - 1));
        if (isBuilding(u.kind)) w.blockRound(u.p, DEF[u.kind].radius - .4f, -1);
        if (u.kind == R_ORE) w.blockRound(u.p, 1.2f, -1);
        u.id = 0, u.kind = K_NONE;
        freeE.push_back(i);
    }

    void init(const Setup& s) {
        w.init(s.theme, s.seed);
        e.clear(), gen.clear(), freeE.clear(), shots.clear(), areas.clear(), events.clear();
        e.reserve(MAXE);
        rng = s.seed * 2654435761u | 1;
        tick = 0, winner = -1, over = collapse = false;
        vis.assign(w.n, 0), seen.assign(w.n, 0);
        memset((void*)pl, 0, sizeof pl);
        e.push_back(Ent()), gen.push_back(0); // number 0 is nobody
        memset((void*)&e[0], 0, sizeof(Ent));
        for (const Spot& sp : w.spots) {
            vec3 up = w.upAt(sp.p), side = cross(up, sp.ore);
            for (int i = 0; i < 8; i++) {
                float a = (i - 3.5f) * .285f, d = 12.6f + (i & 1) * 1.7f;
                Ent& o = spawn(R_ORE, 9, sp.p + (sp.ore * cosf(a) + side * sinf(a)) * d, rotAxis(sp.ore, up, i * 2.4f), true);
                o.amount = sp.kind == 2 ? ORE_RICH : ORE_FIELD;
            }
            for (int k = -1; k <= 1; k += 2) {
                Ent& o = spawn(R_VENT, 9, sp.p + (sp.ore * cosf(1.72f) + side * (sinf(1.72f) * k)) * 13.8f, sp.ore, true);
                o.amount = FLUX_VENT;
            }
        }
        std::vector<int> starts;
        for (size_t i = 0; i < w.spots.size(); i++)
            if (w.spots[i].kind == 0) starts.push_back((int)i);
        for (int i = 0; i < PLAYERS; i++) {
            Player& P = pl[i];
            P.in = P.alive = s.in[i];
            P.bot = s.bot[i], P.team = s.team[i], P.skill = s.skill[i];
            P.tuned = s.tuned[i], P.apm = s.apm[i], P.wit = s.wit[i], P.craft = s.craft[i];
            P.alarmAt = -9999;
            if (!P.in) continue;
            const Spot& sp = w.spots[starts[s.place[i] & 3]];
            P.ore = 100, P.grain = 20, P.charge = 40;
            P.cam = sp.p, P.camF = sp.ore;
            Ent& h = spawn(B_HALL, i, sp.p, -sp.ore, true);
            u32 hall = h.id;
            vec3 up = w.upAt(sp.p), side = cross(up, sp.ore);
            for (int k = 0; k < 10; k++) {
                Ent& u = spawn(U_HAULER, i, sp.p + sp.ore * 8.6f + side * ((k - 4.5f) * 1.7f), sp.ore, true);
                Order o = { O_GATHER, 0, u.p, w.cellAt(u.p), 0 };
                o.t = nearestOre(u.p, k);
                u.q[0] = o, u.nq = 1;
            }
            get(hall)->rally = sp.p + sp.ore * 12, get(hall)->hasRally = true, get(hall)->rallyT = nearestOre(sp.p, 0);
        }
        look();
        count();
    }
    u32 nearestOre(vec3 p, int nth = 0, float far_ = 1e9f) {
        std::vector<std::pair<float, u32>> l;
        for (Ent& u : e)
            if (u.kind == R_ORE && u.amount > 0) {
                float d = len(u.p - p);
                if (d < far_) l.push_back({ d, u.id });
            }
        if (l.empty()) return 0;
        std::sort(l.begin(), l.end());
        int k = 1;
        while (k < (int)l.size() && k < 8 && l[k].first < l[0].first + 14) k++;
        return l[nth % k].second;
    }
    Ent* hallNear(const Ent& u) {
        Ent* b = 0;
        float bd = 1e9f;
        for (Ent& h : e)
            if (h.kind == B_HALL && h.owner == u.owner && done(h)) {
                float d = len(h.p - u.p);
                if (d < bd) bd = d, b = &h;
            }
        return b;
    }

    // ---- building
    // 0: fine. Otherwise why not
    enum { PLACE_OK, PLACE_ROUGH, PLACE_TAKEN, PLACE_VENT, PLACE_ORE, PLACE_DARK };
    int canPlace(int kind, vec3 p, int player, u32* vent = 0) {
        float R = DEF[kind].radius;
        if (kind == B_REFINERY) {
            for (Ent& u : e)
                if (u.kind == R_VENT && len(u.p - p) < 3.5f) {
                    if (u.link && get(u.link)) return PLACE_TAKEN;
                    if (vent) *vent = u.id;
                    return PLACE_OK;
                }
            return PLACE_VENT;
        }
        int bad = PLACE_OK;
        vec3 b = w.baseAt(p);
        int tm = teamMask(player);
        w.around(p, R + .3f, [&](int c) {
            if (len(w.baseAt(w.cpos[c]) - b) > R + .3f) return;
            if (w.block[c]) bad = PLACE_TAKEN;
            else if (!bad && (w.wetc[c] || w.cslope[c] > .62f || !w.land[c])) bad = PLACE_ROUGH;
            if (!bad && !(seen[c] & tm)) bad = PLACE_DARK;
        });
        if (bad) return bad;
        for (Ent& u : e) {
            if (u.kind == R_VENT && len(u.p - p) < R + 3.2f) return PLACE_ORE;
            if (kind == B_HALL && isRes(u.kind) && len(u.p - p) < R + 4) return PLACE_ORE;
            if (kind != B_HALL && kind != B_TURRET && u.kind == R_ORE && len(u.p - p) < R + 2.5f) return PLACE_ORE;
            if (isBuilding(u.kind) && len(u.p - p) < R + DEF[u.kind].radius + (kind == B_FARM && u.kind == B_FARM ? .2f : 1.5f)) return PLACE_TAKEN;
        }
        return PLACE_OK;
    }
    vec3 snap(int kind, vec3 p) { // onto the middle of a cell, a vent, or the best place at an ore field
        float bd = 7;
        vec3 o = w.ground(w.cpos[w.cellAt(p)]);
        if (kind == B_REFINERY) {
            for (Ent& u : e)
                if (u.kind == R_VENT && len(u.p - p) < bd) bd = len(u.p - p), o = u.p;
        } else if (kind == B_HALL) {
            for (const Spot& s : w.spots) {
                vec3 g = w.ground(s.p);
                if (len(g - p) < bd) bd = len(g - p), o = g;
            }
        }
        return o;
    }
    bool has(int p, int kind) {
        if (!kind) return true;
        for (Ent& u : e)
            if (u.kind == kind && u.owner == p && done(u)) return true;
        return false;
    }
    bool pay(int p, int ore, int grain, int flux) {
        Player& P = pl[p];
        if (P.ore < ore || P.grain < grain || P.flux < flux) {
            say(E_POOR, p, P.ore < ore ? 0 : P.grain < grain ? 1 : 2, P.cam);
            return false;
        }
        P.ore -= ore, P.grain -= grain, P.flux -= flux;
        return true;
    }
    static void itemCost(const Player& P, int item, int& o, int& g, int& f, float& t) {
        if (item >= Q_UP) {
            const UpDef& u = UPS[item - Q_UP];
            int l = P.up[item - Q_UP] + 1;
            o = u.ore * l, g = u.grain * l, f = u.flux * l, t = u.time * (1 + .25f * (l - 1));
        } else
            o = DEF[item].ore, g = DEF[item].grain, f = DEF[item].flux, t = DEF[item].time;
    }
    bool researching(int p, int up) {
        for (Ent& u : e)
            if (u.kind == B_LAB && u.owner == p)
                for (int i = 0; i < u.nqueue; i++)
                    if (u.queue[i] == Q_UP + up) return true;
        return false;
    }

    // ---- commands
    void slots(std::vector<Ent*>& us, vec3 p, std::vector<vec3>& out) { // a place for each around the click, nearest first
        float big = 0;
        for (Ent* u : us) big = tmax(big, DEF[u->kind].radius);
        float gap = us.size() == 1 ? 0 : big * 2 + .35f;
        vec3 up = w.upAt(p), mid = V(0, 0, 0);
        for (Ent* u : us) mid += u->p;
        mid = mid * (1.0f / us.size());
        vec3 f = World::flat(p - mid, up);
        f = dot(f, f) > .01f ? norm(f) : w.east(p);
        vec3 s = cross(up, f);
        std::vector<vec3> spot;
        for (int ring = 0; spot.size() < us.size() && ring < 24; ring++)
            for (int k = 0; k < (ring ? ring * 6 : 1) && spot.size() < us.size(); k++) {
                float a = ring ? k * 2 * PI / (ring * 6) : 0;
                vec3 q = w.ground(p + (f * cosf(a) + s * sinf(a)) * (ring * gap));
                if (air(*us[0]) || (w.open(w.cellAt(q)) && len(q - p) < ring * gap + 4)) spot.push_back(q);
            }
        while (spot.size() < us.size()) spot.push_back(p);
        out.assign(us.size(), p);
        std::vector<u8> taken(us.size(), 0);
        std::vector<std::pair<float, int>> by;
        for (size_t i = 0; i < us.size(); i++) by.push_back({ len(us[i]->p - p), (int)i });
        std::sort(by.begin(), by.end());
        for (auto& b : by) {
            vec3 rel = us[b.second]->p - mid;
            int best = 0;
            float bd = 1e18f;
            for (size_t k = 0; k < spot.size(); k++) {
                if (taken[k]) continue;
                vec3 d = spot[k] - p - rel;
                float q = dot(d, d);
                if (q < bd) bd = q, best = (int)k;
            }
            taken[best] = 1;
            out[b.second] = spot[best];
        }
    }
    void give(Ent& u, const Order& o, bool more) {
        if (!more) {
            u.nq = 0, u.tgt = 0, u.timer = 0, u.digging = false;
            if (o.type != O_AMOVE && o.type != O_ATTACK && o.type != O_HOLD) u.wantDeploy = false;
        }
        u.stuck = 0;
        u.chase = -1;
        if (u.nq < MAXQ) u.q[u.nq++] = o;
        if (u.nq == 1) u.direct = false;
    }
    void pop(Ent& u) {
        for (int i = 1; i < u.nq; i++) u.q[i - 1] = u.q[i];
        if (u.nq) u.nq--;
        u.stuck = 0, u.timer = 0, u.digging = false, u.chase = -1, u.direct = false;
    }
    void apply(const Cmd& c) {
        if (c.player >= PLAYERS || !pl[c.player].in) return;
        Player& P = pl[c.player];
        if (c.type == C_CAM) {
            P.cam = c.p;
            return;
        }
        if (c.type == C_TOBOT) {
            P.bot = true, P.skill = 1;
            return;
        }
        if (!P.alive || over) return;
        P.cmds++;
        if (!(c.p.x == c.p.x) || dot(c.p, c.p) > 1e7f) return;
        std::vector<Ent*> us;
        for (u32 id : c.ids) {
            Ent* u = get(id);
            if (u && u->owner == c.player) us.push_back(u);
        }
        Ent* t = get(c.t);
        vec3 p = c.p;
        if (dot(p, p) > 1) p = w.ground(p);
        switch (c.type) {
        case C_LEAVE:
            for (Ent& u : e)
                if (u.owner == c.player && isBuilding(u.kind)) u.hp = -1;
            break;
        case C_MOVE:
        case C_AMOVE:
        case C_PATROL:
            for (int fly = 0; fly < 2; fly++) {
                std::vector<Ent*> g;
                for (Ent* u : us)
                    if (isUnit(u->kind) && air(*u) == (fly == 1)) g.push_back(u);
                if (g.empty()) continue;
                vec3 q = p;
                if (!fly) {
                    int o = w.nearestOpen(p, 20);
                    if (o < 0) continue;
                    if (o != w.cellAt(p)) q = w.cpos[o];
                }
                std::vector<vec3> s;
                slots(g, q, s);
                for (size_t i = 0; i < g.size(); i++) {
                    Order o = { (u8)(c.type == C_MOVE ? O_MOVE : c.type == C_AMOVE ? O_AMOVE : O_PATROL), 0, s[i], w.cellAt(q), 0 };
                    if (c.type == C_PATROL && !c.more) {
                        Order back = { O_PATROL, 0, g[i]->p, w.cellAt(g[i]->p), 0 };
                        give(*g[i], o, false);
                        give(*g[i], back, true);
                    } else
                        give(*g[i], o, c.more != 0);
                }
            }
            break;
        case C_ATTACK:
            if (!t) break;
            for (Ent* u : us)
                if (isUnit(u->kind) && DEF[u->kind].hits) {
                    Order o = { O_ATTACK, 0, t->p, w.cellAt(t->p), t->id };
                    give(*u, o, c.more != 0);
                }
            break;
        case C_STOP:
            for (Ent* u : us)
                if (isUnit(u->kind)) u->nq = 0, u->tgt = 0, u->digging = false;
            break;
        case C_HOLD:
            for (Ent* u : us)
                if (isUnit(u->kind)) {
                    Order o = { O_HOLD, 0, u->p, 0, 0 };
                    give(*u, o, c.more != 0);
                }
            break;
        case C_GATHER: {
            if (!t) break;
            int k = 0;
            for (Ent* u : us)
                if (u->kind == U_HAULER) {
                    Order o = { O_GATHER, 0, t->p, w.cellAt(t->p), t->id };
                    if (t->kind == R_ORE && k) { // a whole crew spreads over the field by itself
                        u32 other = nearestOre(t->p, k);
                        if (other) o.t = other, o.p = get(other)->p, o.cell = w.cellAt(o.p);
                    }
                    k++;
                    give(*u, o, c.more != 0);
                }
            break;
        }
        case C_REPAIR:
            if (!t || t->owner >= PLAYERS || foe(t->owner, c.player)) break;
            for (Ent* u : us)
                if (u->kind == U_HAULER && u != t) {
                    Order o = { (u8)(done(*t) ? O_REPAIR : O_MAKE), 0, t->p, w.cellAt(t->p), t->id };
                    give(*u, o, c.more != 0);
                }
            break;
        case C_BUILD: {
            if (!isBuilding(c.k)) break;
            if (!has(c.player, DEF[c.k].needs)) break;
            if (P.ore < DEF[c.k].ore && !c.more) {
                pay(c.player, DEF[c.k].ore, DEF[c.k].grain, DEF[c.k].flux);
                break;
            }
            Ent* best = 0;
            float bd = 1e9f;
            for (Ent* u : us)
                if (u->kind == U_HAULER) {
                    float d = len(u->p - p) + (c.more ? u->nq * 6 : 0);
                    if (u->nq && (u->q[0].type == O_BUILD || u->q[0].type == O_MAKE)) d += c.more ? 0 : 60;
                    if (u->carry) d += 5;
                    if (d < bd) bd = d, best = u;
                }
            if (!best) break;
            Order o = { O_BUILD, c.k, p, w.cellAt(p), 0 };
            bool keep = c.more && best->nq && (best->q[0].type == O_BUILD || best->q[0].type == O_MAKE);
            give(*best, o, keep);
            break;
        }
        case C_TRAIN: {
            bool up = c.k >= Q_UP;
            if (up ? c.k - Q_UP >= UP_COUNT : !isUnit(c.k)) break;
            int from = up ? (int)B_LAB : DEF[c.k].from;
            Ent* best = 0;
            float bl = 1e9f;
            for (Ent* u : us)
                if (u->kind == from && done(*u) && u->nqueue < QLEN) {
                    float l = u->nqueue - (u->nqueue ? u->prog : 0) - (u->clock > 0 ? .3f : 0);
                    if (l < bl) bl = l, best = u;
                }
            if (!best) {
                say(E_FULL, c.player, 0, P.cam);
                break;
            }
            if (up && (P.up[c.k - Q_UP] >= UPS[c.k - Q_UP].max || researching(c.player, c.k - Q_UP))) break;
            if (!up && !has(c.player, DEF[c.k].needs)) break;
            int o, g, f;
            float tm;
            itemCost(P, c.k, o, g, f, tm);
            if (!pay(c.player, o, g, f)) break;
            best->queue[best->nqueue++] = c.k;
            break;
        }
        case C_UNQUEUE:
            for (Ent* u : us)
                if (isBuilding(u->kind) && u->nqueue) {
                    int i = c.k < u->nqueue ? c.k : u->nqueue - 1, o, g, f;
                    float tm;
                    itemCost(P, u->queue[i], o, g, f, tm);
                    P.ore += o, P.grain += g, P.flux += f;
                    for (int j = i + 1; j < u->nqueue; j++) u->queue[j - 1] = u->queue[j];
                    u->nqueue--;
                    if (i == 0) u->prog = 0;
                    break;
                }
            break;
        case C_RALLY:
            for (Ent* u : us)
                if (isBuilding(u->kind)) u->rally = p, u->rallyT = c.t, u->hasRally = true;
            break;
        case C_HARVEST:
            for (Ent* u : us)
                if (u->kind == B_FARM && done(*u) && u->grow >= 1) harvest(*u, true);
            break;
        case C_DEPLOY: {
            bool any = false;
            for (Ent* u : us)
                if (u->kind == U_LONGBOW && !u->wantDeploy) any = true;
            for (Ent* u : us)
                if (u->kind == U_LONGBOW) {
                    if (any && !u->wantDeploy) {
                        Order o = { O_HOLD, 0, u->p, 0, 0 };
                        give(*u, o, false);
                    }
                    u->wantDeploy = any;
                }
            break;
        }
        case C_SCRAP:
            for (Ent* u : us)
                if (isBuilding(u->kind) && !done(*u)) {
                    P.ore += DEF[u->kind].ore * 3 / 4, P.flux += DEF[u->kind].flux * 3 / 4;
                    u->hp = -2;
                }
            break;
        case C_POWER: {
            if (c.k >= P_COUNT) break;
            if (P.charge < POW[c.k].cost) {
                say(E_NOCHARGE, c.player, c.k, p);
                break;
            }
            if (c.k == P_OVERCLOCK && (!t || t->owner != c.player || !isBuilding(t->kind) || !done(*t))) break;
            if (c.k == P_BARRAGE && !(vis[w.cellAt(p)] & teamMask(c.player))) break;
            P.charge -= POW[c.k].cost;
            say(E_POWER, c.player, c.k, c.k == P_OVERCLOCK ? t->p : p, t ? t->id : 0);
            if (c.k == P_OVERCLOCK) t->clock = 20;
            if (c.k == P_SCAN) areas.push_back({ P_SCAN, c.player, tick + 10 * TPS, p }), look();
            if (c.k == P_BARRAGE) areas.push_back({ P_BARRAGE, c.player, tick + 2 * TPS, p });
            if (c.k == P_MEND)
                for (Ent& u : e)
                    if (u.owner < PLAYERS && !foe(u.owner, c.player) && u.kind && u.hp > 0 && done(u) && len(u.p - p) < POW[P_MEND].radius + DEF[u.kind].radius) u.hp = tmin(DEF[u.kind].hp, u.hp + tmin(140.0f, DEF[u.kind].hp * .45f));
            break;
        }
        }
    }
    void harvest(Ent& u, bool byHand) {
        int g = (int)(FARM_YIELD * u.fert * (byHand ? 1.5f : 1) + .5f);
        pl[u.owner].grain += g;
        u.grow = 0, u.ripe = 0;
        say(E_HARVEST, u.owner, g, u.p, u.id, V(byHand ? 1.0f : 0.0f, 0, 0));
    }

    // ---- walking
    float speedOf(const Ent& u) const { return DEF[u.kind].speed * (u.owner < PLAYERS && pl[u.owner].up[UP_MOTORS] ? 1.12f : 1); }
    bool mayPass(const Ent& u, int c) { // a building is in the way and there is no way round: our own people let us through
        const vec3 b = w.baseAt(w.cpos[c]);
        for (Ent& t : e)
            if (isBuilding(t.kind) && foe(u.owner, t.owner) && len(w.baseAt(t.p) - b) <= DEF[t.kind].radius) return false;
        return true;
    }
    bool step(Ent& u, vec3 dir, float speed, bool through = false) { // turn toward dir and go. false: there was no way
        const Def& d = DEF[u.kind];
        vec3 up = w.upAt(u.p);
        dir = norm(World::flat(dir, up));
        float turn = d.turn * DT, c = clampf(dot(u.f, dir), -1, 1), ang = acosf(c);
        if (ang > 1e-3f) {
            vec3 ax = up;
            float s = dot(cross(u.f, dir), up) < 0 ? -1.0f : 1.0f;
            u.f = norm(World::flat(rotAxis(u.f, ax, s * tmin(ang, turn)), up));
        }
        bool heavy = (d.cls & (A_ARMORED | A_AIR)) || u.kind == U_WHIPPET;
        float k = heavy ? smooth(-.2f, .85f, dot(u.f, dir)) : 1;
        vec3 go = heavy ? norm(u.f * .6f + dir * .4f) : dir;
        speed *= k;
        if (!air(u)) speed *= 1 - .35f * smooth(.25f, .8f, w.cslope[w.cellAt(u.p)]);
        static const float SW[5] = { 0, .8f, -.8f, 1.5f, -1.5f };
        bool wasOpen = w.open(w.cellAt(u.p)), wasLand = w.land[w.cellAt(u.p)] != 0;
        for (int i = 0; i < 5; i++) {
            vec3 v = i ? rotAxis(go, up, SW[i]) : go;
            vec3 q = u.p + v * (speed * DT);
            if (!w.inside(q)) continue;
            if (!air(u) && wasOpen && !through && !w.open(w.cellAt(q))) continue;
            if (!air(u) && wasLand && !w.land[w.cellAt(q)]) continue;
            q = w.ground(q);
            u.v = (q - u.p) * (float)TPS;
            u.p = q;
            u.walked += speed * DT;
            return true;
        }
        return false;
    }
    bool walk(Ent& u, vec3 goal, int cell, float stop) { // true: there
        vec3 d = goal - u.p;
        float l = len(World::flat(d, w.upAt(u.p)));
        float full = len(d);
        if (full <= stop || (l <= stop && full < stop + 6)) return true;
        bool fly = air(u);
        if (!u.direct || ((tick + (int)(u.id & 7)) & 7) == 0) u.direct = fly ? full < 55 : w.straight(u.p, goal);
        vec3 dir = d;
        int c = w.cellAt(u.p);
        bool through = false;
        if (!u.direct) {
            Field* f = w.field(cell, fly, (u32)tick);
            if (!fly && !w.open(c) && !(f && w.land[c] && f->dir[c] < 8)) {
                int o = w.nearestOpen(u.p, 12);
                if (o >= 0) dir = w.cpos[o] - u.p;
            } else {
                if (f) {
                    if (!fly && w.open(c) && f->dir[c] < 8) {
                        const int nx = w.nb[c * 8 + f->dir[c]];
                        through = nx >= 0 && !w.open(nx) && w.land[nx] && len(w.cpos[nx] - goal) > 9 && mayPass(u, nx);
                    }
                    int g = c;
                    for (int i = 0; i < 3 && f->dir[g] < 8; i++) {
                        int nx = w.nb[g * 8 + f->dir[g]];
                        if (nx < 0) break;
                        g = nx;
                    }
                    if (g != c) dir = w.cpos[g] - u.p;
                    if (g != c && !fly && !w.straight(u.p, w.cpos[g])) dir = w.cpos[w.nb[c * 8 + f->dir[c]]] - u.p;
                }
            }
        }
        vec3 before = u.p;
        float sp = speedOf(u);
        if (l < 2.5f && (DEF[u.kind].cls & A_ARMORED)) sp *= .6f;
        step(u, dir, tmin(sp, l * TPS), through);
        float made = len(goal - before) - len(goal - u.p);
        if (l < 9 && made < sp * DT * .25f) u.stuck += DT;
        else u.stuck = tmax(0.0f, u.stuck - DT);
        return u.stuck > 1.2f && l < 9 && stop < 2; // everybody wants to stand there: near enough
    }
    void walkTo(Ent& u, Ent& t, float stop) {
        int c = w.cellAt(t.p);
        if (u.chase < 0 || len(w.cpos[u.chase] - t.p) > 10) u.chase = c;
        walk(u, t.p, u.chase, stop);
    }

    // ---- fighting
    float reach(const Ent& u, const Ent& t) const { return DEF[u.kind].range + DEF[t.kind].radius + DEF[u.kind].radius * .5f; }
    bool canHit(const Ent& u, const Ent& t) const { return DEF[u.kind].hits & (air(t) ? HIT_AIR : HIT_GROUND); }
    u32 find(Ent& u, float far_) {
        int tm = teamMask(u.owner);
        u32 best = 0;
        float bs = 1e9f;
        for (Ent& t : e) {
            if (!t.kind || t.owner >= PLAYERS || !foe(u.owner, t.owner) || !canHit(u, t)) continue;
            vec3 dv = t.p - u.p;
            float d2 = dot(dv, dv), lim = far_ + DEF[t.kind].radius;
            if (d2 > lim * lim) continue;
            if (!(vis[w.cellAt(t.p)] & tm)) continue;
            float s = sqrtf(d2) - DEF[t.kind].radius;
            if (u.kind == U_LONGBOW && s < 8) continue;
            const Def& td = DEF[t.kind];
            if (isBuilding(t.kind) && t.kind != B_TURRET) s += 16;
            else if (t.kind == U_HAULER) s += 5;
            if (DEF[u.kind].bonusCls & td.cls) s -= 3;
            if (t.id == u.tgt) s -= 2.5f;
            if (s < bs) bs = s, best = t.id;
        }
        return best;
    }
    bool aim(Ent& u, vec3 at, float rate) {
        vec3 up = w.upAt(u.p), d = norm(World::flat(at - u.p, up));
        float ang = acosf(clampf(dot(u.a, d), -1, 1));
        if (ang > 1e-3f) {
            float s = dot(cross(u.a, d), up) < 0 ? -1.0f : 1.0f;
            u.a = norm(World::flat(rotAxis(u.a, up, s * tmin(ang, rate * DT)), up));
        }
        return ang < .22f;
    }
    void hurt(Ent& t, float dmg, float bonus, int bonusCls, int by, u32 from) {
        const Def& d = DEF[t.kind];
        if (!t.kind || t.hp <= 0 || t.owner >= PLAYERS) return;
        if (d.cls & bonusCls) dmg += bonus;
        if (by < PLAYERS) dmg *= 1 + .12f * pl[by].up[UP_WEAPONS];
        dmg = tmax(.5f, dmg - d.armor - pl[t.owner].up[UP_PLATING]);
        t.hp -= dmg;
        t.last = from;
        if (by != t.owner) {
            Player& P = pl[t.owner];
            if (tick - P.alarmAt > 10 * TPS || len(P.alarm - t.p) > 45) {
                if (tick - P.alarmAt > 3 * TPS) say(E_HURT, t.owner, t.kind, t.p, t.id), P.alarmAt = tick, P.alarm = t.p;
            }
        }
        t.hurtAt = tick;
        if (t.hp <= 0 && by < PLAYERS) {
            int v = d.ore + d.grain + d.flux;
            if (by != t.owner) pl[by].kills += v;
        }
    }
    void blast(vec3 p, float rad, float dmg, float bonus, int cls, int by, int hits, u32 from, bool all) {
        for (Ent& t : e) {
            if (!t.kind || t.owner >= PLAYERS) continue;
            if (!all && !foe(by, t.owner)) continue;
            if (!(hits & (air(t) ? HIT_AIR : HIT_GROUND))) continue;
            float d = len(t.p - p) - DEF[t.kind].radius;
            if (d > rad) continue;
            hurt(t, dmg * (1 - .55f * clampf(d / rad, 0, 1)), bonus, cls, by, from);
        }
    }
    void fire(Ent& u, Ent& t) {
        const Def& d = DEF[u.kind];
        u.cd = d.cd;
        u.recoil = 1;
        vec3 from = middle(u) + u.a * (d.radius * .8f), to = middle(t);
        float l = len(to - from);
        static const float FLY[7] = { 0, 34, 70, 22, 0, 13, 80 };
        int lag = FLY[d.shot] > 0 ? tmax(1, (int)(l / FLY[d.shot] * TPS)) : 0;
        if (d.shot == SHOT_BOMB) lag = TPS * 3 / 4, to = w.ground(t.p);
        Shot s = { d.shot, u.owner, u.kind, from, to, u.id, t.id, tick, tick + lag, d.dmg, d.bonus, d.splash, d.bonusCls, d.hits };
        say(E_SHOT, u.owner, u.kind, from, u.id, to);
        if (lag) shots.push_back(s);
        else land(s);
    }
    void land(Shot& s) {
        Ent* t = get(s.at);
        if (t && s.shot != SHOT_ARC && s.shot != SHOT_BOMB) s.to = middle(*t);
        if (s.splash > 0) {
            if (t && s.shot != SHOT_ARC && s.shot != SHOT_BOMB) {
                hurt(*t, s.dmg, s.bonus, s.bonusCls, s.owner, s.by);
                for (Ent& o : e)
                    if (&o != t && o.kind && o.owner < PLAYERS && foe(s.owner, o.owner) && air(o) == air(*t) && len(o.p - t->p) - DEF[o.kind].radius < s.splash) hurt(o, s.dmg * .45f, 0, 0, s.owner, s.by);
            } else
                blast(s.to, s.splash, s.dmg, s.bonus, s.bonusCls, s.owner, HIT_GROUND, s.by, false);
        } else if (t)
            hurt(*t, s.dmg, s.bonus, s.bonusCls, s.owner, s.by);
        say(E_HIT, s.owner, s.kind, s.to, s.at);
    }
    // 0 nobody there, 1 shooting, 2 on the way
    int fight(Ent& u, bool chase) {
        Ent* t = get(u.tgt);
        if (t && (!foe(u.owner, t->owner) || !canHit(u, *t) || !sees(u.owner, *t))) t = 0;
        if (!t) {
            u.tgt = 0;
            return 0;
        }
        float d = len(t->p - u.p), R = reach(u, *t);
        if (u.kind == U_LONGBOW) {
            if (d <= R) u.wantDeploy = true;
            else if (chase && d > R + 3) u.wantDeploy = false;
            if (d < 8 + DEF[t->kind].radius) {
                u.tgt = 0;
                return 0;
            }
            if (u.deploy > 0 && u.deploy < 1) return 1;
        }
        if (d <= R) {
            bool on = aim(u, t->p, tmax(DEF[u.kind].turn, 4.0f));
            if (DEF[u.kind].cls & A_BIO || u.kind == U_SHRIKE || u.kind == U_PELICAN) u.f = u.a;
            if (on && u.cd <= 0 && (u.kind != U_LONGBOW || u.deploy >= 1)) fire(u, *t);
            return 1;
        }
        if (chase) {
            walkTo(u, *t, R - .5f);
            u.a = norm(World::flat(u.a * .8f + u.f * .2f, w.upAt(u.p)));
            return 2;
        }
        return 0;
    }

    // ---- one tick of one unit
    void unit(Ent& u) {
        const Def& d = DEF[u.kind];
        u.v = V(0, 0, 0);
        if (u.kind == U_LONGBOW) {
            u.deploy = approach(u.deploy, u.wantDeploy ? 1.0f : 0.0f, DT / 1.5f);
            if (u.deploy > 0 && !(u.nq && (u.q[0].type == O_ATTACK || u.q[0].type == O_AMOVE || u.q[0].type == O_HOLD || u.q[0].type == O_PATROL)) && u.nq) {
                u.wantDeploy = false;
                return;
            }
        }
        bool look4 = ((tick + (int)(u.id & 3)) & 3) == 0;
        Order* o = u.nq ? &u.q[0] : 0;
        int type = o ? o->type : O_NONE;
        if (u.kind == U_MENDER && (type == O_NONE || type == O_AMOVE || type == O_HOLD || type == O_PATROL)) {
            if (look4 || !get(u.tgt)) {
                u.tgt = 0;
                float worst = 1e9f;
                for (Ent& t : e)
                    if (t.owner < PLAYERS && !foe(t.owner, u.owner) && &t != &u && (DEF[t.kind].cls & A_BIO) && t.hp < DEF[t.kind].hp - .5f) {
                        float q = len(t.p - u.p);
                        if (q < d.range + 9 && q + t.hp * .1f < worst) worst = q + t.hp * .1f, u.tgt = t.id;
                    }
            }
            Ent* t = get(u.tgt);
            if (t && t->hp > 0) {
                float q = len(t->p - u.p);
                aim(u, t->p, 9);
                u.f = u.a;
                if (q < d.range) {
                    t->hp = tmin(DEF[t->kind].hp, t->hp + 10 * DT);
                    if (u.cd <= 0) u.cd = d.cd, say(E_SHOT, u.owner, u.kind, middle(u), u.id, middle(*t));
                } else if (type != O_HOLD)
                    walkTo(u, *t, d.range - 1);
                return;
            }
        }
        bool armed = d.dmg > 0 && u.kind != U_HAULER;
        switch (type) {
        case O_NONE:
            if (!armed) break;
            if (look4 && !get(u.tgt)) {
                u.tgt = find(u, tmax(d.range, d.sight * .75f));
                Ent* h = get(u.last); // shot at from further away: go and see
                if (!u.tgt && h && tick - u.hurtAt < TPS && foe(u.owner, h->owner) && canHit(u, *h) && sees(u.owner, *h)) u.tgt = h->id;
            } else if (look4) {
                Ent* t = get(u.tgt);
                if (t && len(t->p - u.p) > reach(u, *t)) {
                    u32 n2 = find(u, d.range);
                    if (n2) u.tgt = n2;
                }
            }
            fight(u, true);
            break;
        case O_HOLD:
            if (armed) {
                Ent* t = get(u.tgt);
                if (look4 && (!t || len(t->p - u.p) > reach(u, *t))) u.tgt = find(u, d.range);
                fight(u, false);
            }
            break;
        case O_MOVE:
            u.tgt = 0;
            if (walk(u, o->p, o->cell, .25f)) pop(u);
            else u.a = norm(World::flat(u.a * .8f + u.f * .2f, w.upAt(u.p)));
            break;
        case O_AMOVE:
        case O_PATROL:
            if (armed) {
                Ent* t = get(u.tgt);
                if (look4 && (!t || len(t->p - u.p) > reach(u, *t) || (isBuilding(t->kind) && t->kind != B_TURRET))) u.tgt = find(u, tmax(d.range, d.sight * .72f));
                if (fight(u, true)) break;
                if (u.kind == U_LONGBOW) {
                    u.wantDeploy = false;
                    if (u.deploy > 0) break;
                }
            }
            u.a = norm(World::flat(u.a * .8f + u.f * .2f, w.upAt(u.p)));
            if (walk(u, o->p, o->cell, .25f)) {
                Order k = *o;
                pop(u);
                if (k.type == O_PATROL) give(u, k, true);
            }
            break;
        case O_ATTACK: {
            Ent* t = get(o->t);
            if (!t || !sees(u.owner, *t) || !canHit(u, *t) || !foe(u.owner, t->owner)) {
                if (t && foe(u.owner, t->owner) && canHit(u, *t)) { // it got away into the dark: have a look
                    o->type = O_AMOVE;
                } else
                    pop(u);
                break;
            }
            o->p = t->p, o->cell = w.cellAt(t->p);
            u.tgt = t->id;
            fight(u, true);
            break;
        }
        case O_GATHER: gather(u); break;
        case O_BUILD: {
            if (!walk(u, o->p, o->cell, DEF[o->k].radius + 1.4f)) {
                if ((u.timer += DT) < 50) break;
                say(E_BADPLACE, u.owner, PLACE_TAKEN, o->p); // no way there: back to work, or the site is waited for forever
                pop(u);
                if (!u.nq) back(u);
                break;
            }
            u32 vent = 0;
            int why = canPlace(o->k, o->p, u.owner, &vent), k = o->k;
            vec3 p = o->p;
            if (why) {
                say(E_BADPLACE, u.owner, why, p);
                pop(u);
                if (!u.nq) back(u);
                break;
            }
            if (!pay(u.owner, DEF[k].ore, DEF[k].grain, DEF[k].flux)) {
                pop(u);
                back(u);
                break;
            }
            u32 me = u.id;
            vec3 f = w.east(p);
            if (dot(f, u.p - p) < 0) f = -f;
            Ent& b = spawn(k, u.owner, vent ? get(vent)->p : p, f, false);
            if (vent) b.link = vent, get(vent)->link = b.id;
            say(E_PLACED, b.owner, k, b.p, b.id);
            for (Ent& x : e) // out of the way
                if (isUnit(x.kind) && !air(x) && len(x.p - b.p) < DEF[k].radius + .3f) {
                    int c = w.nearestOpen(x.p, 16);
                    if (c >= 0) x.p = w.cpos[c];
                }
            Ent& m = *get(me);
            m.q[0].type = O_MAKE, m.q[0].t = b.id;
            break;
        }
        case O_MAKE:
        case O_REPAIR: {
            Ent* t = get(o->t);
            if (t && t->hp <= 0) t = 0; // dead is dead: it is taken away at the end of this tick
            if (!t || t->hp >= DEF[t->kind].hp - .01f) {
                if (!t || done(*t)) {
                    u32 id = t && t->kind == B_REFINERY ? t->id : 0;
                    vec3 at = u.p;
                    bool made = type == O_MAKE;
                    pop(u);
                    if (!u.nq && id && made) {
                        Order g = { O_GATHER, 0, at, w.cellAt(at), id };
                        give(u, g, false);
                    } else if (!u.nq)
                        back(u);
                    break;
                }
            }
            o->p = t->p;
            if (len(t->p - u.p) > DEF[t->kind].radius + 2.2f) {
                walkTo(u, *t, DEF[t->kind].radius + 1.5f);
                break;
            }
            aim(u, t->p, 9);
            u.f = u.a, u.digging = true;
            const Def& td = DEF[t->kind];
            if (!done(*t)) {
                float k = DT / td.time * (t->busyAt == tick ? .5f : 1);
                t->busyAt = tick;
                t->build += k;
                t->hp = tmin(td.hp, t->hp + td.hp * .9f * k);
                if (t->build >= 1) {
                    t->build = 1;
                    say(E_DONE, t->owner, t->kind, t->p, t->id);
                    pl[t->owner].made++;
                }
            } else if (((tick + (int)u.id) & 7) == 0) {
                if (pl[u.owner].ore < 1) break;
                pl[u.owner].ore--;
                t->hp = tmin(td.hp, t->hp + 9);
            }
            break;
        }
        }
    }
    void back(Ent& u) { // nothing more to build: dig again
        u32 t = nearestOre(u.p, (int)(u.id & 7), 40);
        if (!t) {
            Ent* h = hallNear(u);
            if (h) t = nearestOre(h->p, (int)(u.id & 7), 30);
        }
        if (!t) return;
        Order g = { O_GATHER, 0, get(t)->p, w.cellAt(get(t)->p), t };
        give(u, g, false);
    }
    void gather(Ent& u) {
        Order& o = u.q[0];
        u.digging = false;
        if (u.carry) {
            Ent* h = hallNear(u);
            if (!h) return;
            if (len(h->p - u.p) > DEF[B_HALL].radius + 1.6f) {
                walk(u, h->p, w.cellAt(h->p), DEF[B_HALL].radius + 1.2f);
                return;
            }
            Player& P = pl[u.owner];
            if (P.bot && P.skill == 4) u.carry += 2;
            if (u.carryK) P.flux += u.carry;
            else P.ore += u.carry;
            P.mined += u.carry;
            u.carry = 0, u.direct = false;
            say(E_DROP, u.owner, u.carryK, u.p, u.id);
            if (u.nq > 1) {
                pop(u);
                return;
            }
        }
        Ent* t = get(o.t);
        if (!t || (t->kind == R_ORE && t->amount <= 0) || (t->kind != R_ORE && t->kind != B_REFINERY)) {
            u32 n2 = nearestOre(o.p, (int)(u.id & 7), 26);
            if (!n2) { // this field is empty: any other one with a hall
                for (Ent& h : e)
                    if (!n2 && h.kind == B_HALL && h.owner == u.owner && done(h)) n2 = nearestOre(h.p, (int)(u.id & 7), 22);
            }
            if (!n2) {
                pop(u);
                return;
            }
            o.t = n2, o.p = get(n2)->p, o.cell = w.cellAt(o.p);
            t = get(n2);
        }
        const bool ore = t->kind == R_ORE;
        if (!ore && (!done(*t) || t->owner != u.owner)) {
            if (t->owner != u.owner) pop(u);
            return;
        }
        float stop = DEF[t->kind].radius + 1.25f;
        if (len(t->p - u.p) > stop + .5f) {
            walk(u, t->p, w.cellAt(t->p), stop);
            return;
        }
        if (t->busyBy != u.id && t->busyAt >= tick - 1) { // somebody is at it
            u.timer = 0;
            if (ore && ((tick + (int)u.id) & 7) == 0)
                for (Ent& p : e)
                    if (p.kind == R_ORE && p.amount > 0 && p.busyAt < tick - 1 && len(p.p - t->p) < 11) {
                        o.t = p.id, o.p = p.p, o.cell = w.cellAt(p.p);
                        break;
                    }
            return;
        }
        t->busyBy = u.id, t->busyAt = tick;
        aim(u, t->p, 9);
        u.f = u.a, u.digging = true;
        u.timer += DT;
        if (u.timer < (ore ? DIG_TIME : PUMP_TIME)) return;
        u.timer = 0;
        t->busyAt = tick - 9;
        u.digging = false;
        u.direct = false;
        if (ore) {
            u.carry = tmin(ORE_LOAD, t->amount), u.carryK = 0;
            t->amount -= u.carry;
            if (t->amount <= 0) t->hp = -1;
        } else {
            Ent* v = get(t->link);
            int g = v ? tmin(FLUX_LOAD, v->amount) : 0;
            if (v) v->amount -= g;
            u.carry = tmax(2, g), u.carryK = 1;
        }
    }

    void building(Ent& b) {
        if (!done(b)) return;
        Player& P = pl[b.owner];
        float rate = 1;
        if (b.clock > 0) b.clock -= DT, rate = 1.6f;
        if (b.kind == B_FARM) {
            if (b.grow < 1) b.grow = tmin(1.0f, b.grow + DT / RIPE_TIME * rate * (P.up[UP_SEED] ? 1.33f : 1));
            else {
                b.ripe += DT;
                if (b.ripe > RIPE_WINDOW) harvest(b, false);
            }
        }
        if (b.kind == B_TURRET) {
            Ent* t = get(b.tgt);
            if (((tick + (int)b.id) & 3) == 0 && (!t || len(t->p - b.p) > reach(b, *t))) b.tgt = find(b, DEF[b.kind].range);
            fight(b, false);
        }
        if (!b.nqueue) return;
        int it = b.queue[0], o, g, f;
        float time;
        itemCost(P, it, o, g, f, time);
        if (it < Q_UP && b.prog <= 0 && (P.used + DEF[it].supply > P.cap)) {
            if ((tick & 127) == (int)(b.id & 127)) say(E_HUNGRY, b.owner, 0, b.p);
            return;
        }
        if (it < Q_UP && b.prog <= 0) P.used += DEF[it].supply;
        b.prog += DT / time * rate;
        if (b.prog < 1) return;
        b.prog = 0;
        for (int i = 1; i < b.nqueue; i++) b.queue[i - 1] = b.queue[i];
        b.nqueue--;
        if (it >= Q_UP) {
            P.up[it - Q_UP]++;
            say(E_UPGRADE, b.owner, it - Q_UP, b.p, b.id);
            return;
        }
        vec3 dir = b.hasRally && len(b.rally - b.p) > 2 ? World::flat(b.rally - b.p, w.upAt(b.p)) : b.f;
        vec3 at = b.p + norm(dir) * (DEF[b.kind].radius + DEF[it].radius + .3f);
        if (!(DEF[it].cls & A_AIR)) {
            int c = w.nearestOpen(at, 18);
            if (c >= 0 && c != w.cellAt(at)) at = w.cpos[c];
        }
        u32 bid = b.id;
        Ent& u = spawn(it, b.owner, at, dir, true); // the list never moves: it was given room for everybody
        Ent& bb = *get(bid);
        P.made++;
        say(E_TRAINED, u.owner, it, u.p, u.id);
        if (bb.hasRally) {
            Ent* t = get(bb.rallyT);
            Order r = { O_MOVE, 0, bb.rally, w.cellAt(bb.rally), 0 };
            if (t && it == U_HAULER && (t->kind == R_ORE || (t->kind == B_REFINERY && t->owner == u.owner))) {
                r.type = O_GATHER, r.t = t->id;
                if (t->kind == R_ORE) r.t = nearestOre(t->p, (int)(rnd32(rng) & 7), 14);
            } else {
                if (t && t->owner < PLAYERS) r.p = t->p, r.cell = w.cellAt(r.p);
                r.p = w.ground(r.p + w.east(r.p) * ((rnd01(rng) - .5f) * 5) + V(0, (rnd01(rng) - .5f) * 5, 0));
                if (!air(u)) {
                    int c = w.nearestOpen(r.p, 16);
                    if (c >= 0) r.p = w.cpos[c], r.cell = c;
                }
                if (it != U_HAULER) r.type = O_AMOVE;
            }
            give(u, r, false);
        } else if (it == U_HAULER)
            back(u);
    }

    void apart() { // nobody stands in anybody
        static std::vector<int> l;
        l.clear();
        for (size_t i = 1; i < e.size(); i++)
            if (isUnit(e[i].kind)) l.push_back((int)i);
        for (size_t i = 0; i < l.size(); i++)
            for (size_t j = i + 1; j < l.size(); j++) {
                Ent &a = e[l[i]], &b = e[l[j]];
                if (air(a) != air(b)) continue;
                float r = DEF[a.kind].radius + DEF[b.kind].radius;
                vec3 d = b.p - a.p;
                float q = dot(d, d);
                if (q >= r * r) continue;
                bool ga = a.nq && a.q[0].type == O_GATHER, gb = b.nq && b.q[0].type == O_GATHER;
                if (ga || gb) continue; // haulers at work slip past
                if (q < 1e-4f) d = w.east(a.p) * .1f, q = .01f;
                float m = sqrtf(q);
                vec3 push = d * ((r - m) / m * .35f);
                float wa = DEF[b.kind].radius / r, wb = 1 - wa;
                bool fa = a.deploy > 0 || (a.nq && a.q[0].type == O_HOLD), fb = b.deploy > 0 || (b.nq && b.q[0].type == O_HOLD);
                if (fa && !fb) wa = 0, wb = 1;
                if (fb && !fa) wb = 0, wa = 1;
                shove(a, push * -wa);
                shove(b, push * wb);
            }
    }
    void shove(Ent& u, vec3 by) {
        vec3 q = u.p + by;
        if (!w.inside(q)) return;
        if (!air(u) && !w.open(w.cellAt(q))) return;
        u.p = w.ground(q);
    }
    void look() {
        for (u8& v : vis) v = 0;
        for (Ent& u : e) {
            if (u.owner >= PLAYERS || !u.kind) continue;
            float s = done(u) ? DEF[u.kind].sight : 9;
            u8 bit = (u8)(1 << u.owner);
            w.around(u.p, s, [&](int c) { vis[c] |= bit; });
        }
        for (Area& a : areas)
            if (a.kind == P_SCAN) w.around(a.p, POW[P_SCAN].radius, [&](int c) { vis[c] |= (u8)(1 << a.player); });
        // whoever has no Hall left cannot hide the rest: a beaten enemy is not to be searched for with a lamp
        bool hall[PLAYERS] = {};
        for (Ent& u : e)
            if (u.kind == B_HALL && u.owner < PLAYERS) hall[u.owner] = true;
        for (Ent& u : e)
            if (isBuilding(u.kind) && u.owner < PLAYERS && !hall[u.owner]) w.around(u.p, 7, [&](int c) { vis[c] = 0xff; });
        for (int c = 0; c < w.n; c++) seen[c] |= vis[c];
        for (Ent& u : e)
            if (u.kind) u.seenBy |= vis[w.cellAt(u.p)] | (u.owner < PLAYERS ? 1 << u.owner : 0);
    }
    void count() {
        for (int i = 0; i < PLAYERS; i++) pl[i].used = pl[i].cap = 0, pl[i].worth = 0;
        for (Ent& u : e) {
            if (!u.kind || u.owner >= PLAYERS) continue;
            Player& P = pl[u.owner];
            const Def& d = DEF[u.kind];
            P.used += d.supply;
            if (u.nqueue && u.queue[0] < Q_UP && u.prog > 0) P.used += DEF[u.queue[0]].supply;
            if (done(u)) P.cap += u.kind == B_HALL ? HALL_FEEDS : u.kind == B_FARM ? FARM_FEEDS : 0;
            P.worth += (int)((d.ore + d.grain + d.flux) * clampf(u.hp / d.hp, 0, 1));
        }
        for (int i = 0; i < PLAYERS; i++) pl[i].cap = tmin(pl[i].cap, SUPPLY_MAX);
    }
    void check() {
        bool has_[PLAYERS] = {};
        for (Ent& u : e)
            if (u.owner < PLAYERS && isBuilding(u.kind)) has_[u.owner] = true;
        int left = -1;
        bool more = false;
        for (int i = 0; i < PLAYERS; i++) {
            if (!pl[i].in) continue;
            if (pl[i].alive && !has_[i]) {
                pl[i].alive = false;
                say(E_OUT, i, 0, pl[i].cam);
                for (Ent& u : e)
                    if (u.owner == i) u.hp = -1;
            }
            if (!pl[i].alive) continue;
            if (left < 0) left = pl[i].team;
            else if (left != pl[i].team) more = true;
        }
        if (!more) over = true, winner = left;
        if (!over && now() >= MATCH_END) { // out of time: whoever has more standing
            int best = -1, sum[PLAYERS] = {};
            for (int i = 0; i < PLAYERS; i++)
                if (pl[i].alive) sum[pl[i].team & 3] += pl[i].worth;
            for (int i = 0; i < PLAYERS; i++)
                if (sum[i] > 0 && (best < 0 || sum[i] > sum[best])) best = i;
            over = true, winner = best;
        }
    }
    void run(const std::vector<Cmd>& cmds) {
        events.clear();
        for (Ent& u : e) u.was = u.p, u.wasF = u.f, u.wasA = u.a;
        for (const Cmd& c : cmds) apply(c);
        w.budget = 3;
        tick++;
        for (int i = 0; i < PLAYERS; i++)
            if (pl[i].alive) pl[i].charge = tmin(100.0f, pl[i].charge + CHARGE_RATE * DT);
        const size_t many = e.size();
        for (size_t i = 1; i < many; i++) {
            Ent& u = e[i];
            if (!u.kind || u.owner >= PLAYERS || u.hp <= 0) continue;
            u.cd = tmax(0.0f, u.cd - DT), u.recoil = tmax(0.0f, u.recoil - DT * 5);
            if (isUnit(u.kind)) unit(u);
            else if (isBuilding(u.kind)) building(u);
        }
        apart();
        for (size_t i = 0; i < shots.size();) {
            if (shots[i].lands <= tick) {
                Shot s = shots[i];
                shots.erase(shots.begin() + i);
                land(s);
            } else
                i++;
        }
        for (size_t i = 0; i < areas.size();) {
            Area& a = areas[i];
            if (a.until <= tick) {
                if (a.kind == P_BARRAGE) {
                    blast(a.p, POW[P_BARRAGE].radius, 130, 60, A_STRUCT, a.player, HIT_GROUND, 0, true);
                    say(E_BOOM, a.player, 0, a.p);
                }
                areas.erase(areas.begin() + i);
            } else
                i++;
        }
        if (now() > COLLAPSE_AT) {
            if (!collapse) collapse = true, say(E_COLLAPSE, 0, 0, V(0, 0, 0));
            float k = (.10f + .55f * smooth(COLLAPSE_AT, MATCH_END, now())) * .01f * DT;
            for (Ent& u : e)
                if (isBuilding(u.kind)) { // down to a sliver: the last blow is for somebody to strike
                    const float full = DEF[u.kind].hp;
                    if (u.hp > full * .05f) u.hp = tmax(full * .05f, u.hp - full * k);
                }
        }
        for (size_t i = 1; i < e.size(); i++) {
            Ent& u = e[i];
            if (!u.kind || u.hp > 0) continue;
            if (u.owner < PLAYERS) {
                say(E_DIE, u.owner, u.kind, u.p, u.id, u.f);
                pl[u.owner].lost += DEF[u.kind].ore + DEF[u.kind].grain + DEF[u.kind].flux;
                for (int k = 0; k < u.nqueue; k++) { // what was not built yet is paid back
                    int o, g, f;
                    float t;
                    itemCost(pl[u.owner], u.queue[k], o, g, f, t);
                    pl[u.owner].ore += o, pl[u.owner].grain += g, pl[u.owner].flux += f;
                }
            }
            remove(u);
        }
        if ((tick & 3) == 0) look();
        count();
        if (tick % (60 * TPS) == 1)
            for (int i = 0; i < PLAYERS; i++)
                if (pl[i].ncurve < 32) pl[i].curve[pl[i].ncurve++] = pl[i].alive ? pl[i].worth : 0;
        if (!over && (tick & 15) == 0) check();
    }
    u32 sum() const { // to tell whether two PCs still agree
        u32 h = 2166136261u;
        auto eat = [&](const void* p, size_t k) {
            const u8* b = (const u8*)p;
            for (size_t i = 0; i < k; i++) h = (h ^ b[i]) * 16777619u;
        };
        for (const Ent& u : e)
            if (u.kind) eat(&u.id, 4), eat(&u.p, 12), eat(&u.hp, 4);
        for (const Player& P : pl) eat(&P.ore, 12);
        return h;
    }
};

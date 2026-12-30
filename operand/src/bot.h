// bot.h - a computer player. It has no more information than a person, and gives the same commands. Better ones look more often,
// do more at a time, cut their grain by hand, use their charge and know when to turn back. Every PC in an online match runs all bots itself.
#pragma once
#include "plans.h"

static const int SKILLS = 5;
static const char* const SKILL[SKILLS] = { "Easy", "Normal", "Hard", "Brutal", "Unfair" }; // the last one also gets more for every load

struct Bot {
    int me;
    u32 r;
    int style; // 0 soldiers, 1 armor, 2 air, 3 a bit of everything
    int wave, lastSite;
    bool out; // the army is on its way
    vec3 home, front, goal;
    int regroup, held; // when the army was last told something, and how often in a row it has waited for the slow ones
    int hunt;                  // the ore field being searched when no enemy building is known
    std::vector<int> lookedAt; // when we last saw each of them
    int owed; // ore for buildings whose hauler is still on the way: it is paid on arrival
    std::vector<Cmd>* o;
    Sim* s;
    struct Mood {
        float mine, field, his, need, threat;
        bool trouble, out;
        int gone, stay;
        vec3 foe, mid, front, alarm;
    } mood = {};

    // ---- bots from the lab (Player::tuned) only
    struct Squad { // some of the army on business of their own
        int kind, phase, born, told; // kind 0: a raid, 1: round the side while the others come from the front. phase 0: to the way point, 1: to the goal
        std::vector<u32> ids;
        vec3 way, goal;
    };
    struct News { // for whoever is looking on
        int tick;
        char text[90];
    };
    std::vector<Squad> squads;
    std::vector<News> news;
    std::vector<int> played;   // the plans so far
    int plan = PL_BOOK, planAt = 0, failed = 0, tries = 0, dodged = 0;
    float known[K_COUNT] = {}; // what the enemy was seen to have lately
    int off = 0;               // for tests.h: habits to do without. 1 all at one, 4 answers to what the enemy has, 8 Mend, 16 patience, 32 turning back when outnumbered
    int launched = 0;         // when the last attack began, and how strong it was
    float strongest = 0;
    bool dark = false;         // place() may take ground nobody has seen
    void tell(const char* fmt, ...) {
        News q;
        q.tick = s->tick;
        va_list a;
        va_start(a, fmt);
        vsnprintf(q.text, sizeof q.text, fmt, a);
        va_end(a);
        news.push_back(q);
    }
    const char* doing() const {
        if (mood.trouble) return "defending";
        for (const Squad& q : squads)
            if (q.kind == 0 && !out) return "raiding";
        for (const Squad& q : squads)
            if (q.kind == 1) return "attacking from two sides";
        return out ? "attacking" : "building up";
    }

    void init(int player, u32 seed) {
        me = player;
        r = (seed * 7919u + player * 104729u) * 2654435761u | 1;
        rnd32(r), rnd32(r);
        style = (int)(rnd32(r) >> 8) % 4;
        wave = 0, lastSite = -9999, out = false, regroup = 0, held = 0, owed = 0, hunt = -1;
        lookedAt.clear(), mood = Mood();
        home = front = goal = V(0, 0, 0);
        squads.clear(), news.clear(), played.clear();
        plan = PL_BOOK, planAt = failed = tries = dodged = 0, dark = false, purse = 0;
        memset(known, 0, sizeof known);
    }
    float R(float a, float b) { return a + (b - a) * rnd01(r); }
    Cmd& cmd(int type) {
        o->push_back(mkCmd(me, type));
        return o->back();
    }
    bool afford(int k, int spareOre = 0) const {
        const Player& P = s->pl[me];
        return P.ore >= DEF[k].ore + spareOre + owed && P.grain >= DEF[k].grain && P.flux >= DEF[k].flux;
    }
    bool place(int kind, vec3 round, float near_, float far_, vec3& out_) {
        World& w = s->w;
        vec3 up = w.upAt(round), a = w.east(round), b = cross(up, a);
        const Spot* sp = 0;
        for (const Spot& q : w.spots)
            if (len(q.p - w.baseAt(round)) < 9) sp = &q;
        float best = -1e9f;
        for (int i = 0; i < 64; i++) {
            if (i >= 24 && best > -1e8f) break; // crowded or rough: keep looking, and further out
            float an = R(0, 2 * PI), d = R(near_, i < 24 ? far_ : far_ * 1.6f);
            vec3 dir = a * cosf(an) + b * sinf(an);
            if (sp && dot(dir, sp->ore) > .15f && d < 24) continue; // keep the way to the ore free
            vec3 p = s->snap(kind, w.ground(round + dir * d));
            const int no = s->canPlace(kind, p, me);
            if (no && !(dark && no == Sim::PLACE_DARK)) continue;
            float sc = -d * .05f + R(0, .3f);
            if (kind == B_FARM) sc += w.fert[w.cellAt(p)] * 1.6f;
            if (kind == B_TURRET) sc += dot(dir, norm(World::flat(front - round, up))) * 1.5f;
            if (sc > best) best = sc, out_ = p;
        }
        return best > -1e8f;
    }
    // for the checks in tests.h only: the same head with slower hands. Whatever there is no time for is lost, and wanted again later
    float cpm = 0, purse = 0; // commands a minute, 0: as many as it likes
    u32 dice = 1;
    // ---- the lab: plans, hands and small fights
    static int paceOf(const Player& P) { return P.apm < 40 ? 12 : P.apm < 120 ? 8 : 4; } // ticks between two looks
    float fits(int k, float t) const { // how good an idea this is at the moment, as far as anybody can know
        float all = 0, flak = 0, tanks = 0;
        for (int i = U_RIFLE; i <= U_PELICAN; i++) {
            const float v = known[i] * DEF[i].supply;
            all += v;
            if (DEF[i].hits & HIT_AIR) flak += v;
            if (DEF[i].cls & A_ARMORED) tanks += v;
        }
        flak += known[B_TURRET] * 2;
        const float q = 1 / tmax(1.0f, all);
        switch (k) {
        case PL_RUSH: return t < 60 ? .55f : -.8f;
        case PL_FORWARD: return t < 60 ? .5f : -.8f;
        case PL_GREED: return t < 60 ? .5f : t < 300 ? .2f : -.5f;
        case PL_AIR: return all < 6 ? .25f : clampf(1.1f - 1.6f * flak * q, -.6f, 1.1f);
        case PL_SIEGE: return .1f + tmin(.8f, known[B_TURRET] * .16f);
        case PL_RAID: return known[B_HALL] > 1 ? .55f : .2f;
        case PL_SWARM: return all < 6 ? .15f : .5f - tanks * q;
        case PL_GIANTS: return t > 360 ? .5f : -.1f;
        }
        return .35f;
    }
    void choosePlan(float wit, float craft, float t) {
        const bool first = played.empty();
        int best = plan;
        float bs = -1e9f;
        if (R(0, 1) < craft) // time for an idea. A clear head takes the one that fits, the others the one they like
            for (int k = 0; k < PLANS; k++) {
                if ((first && k == PL_BOOK) || (failed && k == plan)) continue;
                const float sc = wit * fits(k, t) + (1.3f - .6f * wit) * R(0, 1) + (k == plan ? .15f : 0);
                if (sc > bs) bs = sc, best = k;
            }
        planAt = s->tick, failed = 0;
        if (!first && best == plan) return;
        plan = best, tries = 0;
        played.push_back(best);
        tell(first ? "%s: %s" : "New plan. %s: %s", PLAN[best].name, PLAN[best].how);
    }
    int pick(int from, float wit, float craft, bool lab) { // what a building should train: the plan, corrected by what the enemy has
        float w[U_PELICAN + 1] = {}, all = 0, sum = 0;
        for (int i = U_RIFLE; i <= U_PELICAN; i++) all += known[i] * DEF[i].supply;
        for (int k = U_RIFLE; k <= U_PELICAN; k++) {
            if (DEF[k].from != from || (DEF[k].needs == B_LAB && !lab)) continue;
            float m = 0;
            for (int i = U_RIFLE; i <= U_PELICAN && all > 4; i++) m += known[i] * DEF[i].supply / all * matchup(k, i);
            if ((k == U_LONGBOW || k == U_PELICAN) && known[B_TURRET] > 3) m += .5f;
            if (k == U_MENDER || (off & 4)) m = 0;
            w[k] = (PLAN[plan].w[k] + .04f * (wit + craft)) * expf(1.1f * wit * m) * (1 + craft * R(-.5f, 1.0f));
            sum += w[k];
        }
        float x = R(0, 1) * sum;
        int last = 0;
        for (int k = U_RIFLE; k <= U_PELICAN; k++)
            if (w[k] > 0) {
                last = k;
                if ((x -= w[k]) <= 0) break;
            }
        return last;
    }
    static float worthOf(const Cmd& c) { // which orders a clear head gives first
        switch (c.type) {
        case C_BUILD: return 6;
        case C_TRAIN: return 5;
        case C_GATHER: return 4.4f;
        case C_POWER: return 4;
        case C_MOVE:
        case C_AMOVE: return 3 + tmin(2.6f, c.ids.size() * .25f);
        case C_REPAIR: return 3;
        case C_HARVEST: return 2.6f;
        }
        return 2;
    }
    void lab(Sim& sim, std::vector<Cmd>& out_) {
        const Player& P = sim.pl[me];
        const float rate = P.apm / 60.0f, wit = P.wit * .01f;
        purse = tmin(purse + rate * DT, tmax(1.0f, rate * 1.5f));
        if ((sim.tick + me * 3) % paceOf(P) || purse < 1) return;
        std::vector<Cmd> l;
        mind(sim, l);
        const size_t can = (size_t)purse;
        if (l.size() > can) { // more than two hands can do: the clever drop what matters least, the others whatever comes
            std::vector<std::pair<float, int>> by;
            for (size_t i = 0; i < l.size(); i++) by.push_back({ l[i].type == C_LEAVE ? -99.0f : -(wit * worthOf(l[i]) + (1.2f - wit) * R(0, 6)), (int)i });
            std::sort(by.begin(), by.end());
            std::vector<u8> keep(l.size(), 0);
            for (size_t i = 0; i < can; i++) keep[by[i].second] = 1;
            std::vector<Cmd> k;
            for (size_t i = 0; i < l.size(); i++)
                if (keep[i]) k.push_back(l[i]);
                else if (l[i].type == C_AMOVE || l[i].type == C_MOVE) regroup = -9999; // not forgotten: said again as soon as there is time
            l.swap(k);
        }
        if (l.size() < can && P.alive && !sim.over) fightWell(sim, l, can, wit);
        purse -= (float)l.size();
        out_.insert(out_.end(), l.begin(), l.end());
    }
    void fightWell(Sim& sim, std::vector<Cmd>& l, size_t can, float wit) { // what is left of the hands goes into the fight
        World& w = sim.w;
        std::vector<Ent*> us, foes;
        for (Ent& u : sim.e) {
            if (!isUnit(u.kind) || u.owner >= PLAYERS) continue;
            if (u.owner == me && u.kind != U_HAULER) us.push_back(&u);
            else if (sim.foe(me, u.owner) && sim.sees(me, u)) foes.push_back(&u);
        }
        if (us.empty()) return;
        if (wit > .3f) // shells on their way: out of there
            for (const Area& a : sim.areas) {
                if (a.kind != P_BARRAGE || !sim.foe(me, a.player) || a.until == dodged || l.size() >= can) continue;
                std::vector<u32> ids;
                vec3 mid = V(0, 0, 0);
                for (Ent* u : us)
                    if (!sim.air(*u) && len(u->p - a.p) < POW[P_BARRAGE].radius + 2) ids.push_back(u->id), mid += u->p;
                if (ids.empty()) continue;
                const vec3 up = w.upAt(a.p);
                vec3 d = World::flat(mid * (1.0f / ids.size()) - a.p, up);
                d = dot(d, d) > .5f ? norm(d) : norm(World::flat(front - a.p, up));
                l.push_back(mkCmd(me, C_MOVE));
                l.back().p = w.ground(a.p + d * (POW[P_BARRAGE].radius + 6)), l.back().ids = ids;
                dodged = a.until;
            }
        if (foes.empty()) return;
        // (the badly hurt stepping back was tried: a gun that walks away does not shoot, and it lost two matches out of three)
        if (off & 1) return;
        // everybody at one: whoever is dead does not shoot back. First those that hurt most for the shots they take
        std::vector<std::pair<float, Ent*>> by;
        for (Ent* f : foes) {
            const Def& d = DEF[f->kind];
            const float v = (f->kind == U_MENDER ? 12 : f->kind == U_HAULER ? 1 : d.dmg / tmax(.2f, d.cd)) / tmax(8.0f, f->hp);
            by.push_back({ -(wit * v * 10 + (1 - wit) * R(0, 4)), f });
        }
        std::sort(by.begin(), by.end(), [](const std::pair<float, Ent*>& a, const std::pair<float, Ent*>& b) { return a.first != b.first ? a.first < b.first : a.second->id < b.second->id; });
        std::vector<u8> used(us.size(), 0);
        for (auto& b : by) {
            if (l.size() >= can) return;
            Ent* f = b.second;
            float need = f->hp * 1.15f;
            std::vector<u32> ids;
            for (size_t i = 0; i < us.size() && need > 0; i++) {
                Ent* u = us[i];
                if (used[i] || !sim.canHit(*u, *f) || DEF[u->kind].dmg <= 0 || len(u->p - f->p) > sim.reach(*u, *f)) continue;
                const Def& d = DEF[u->kind];
                const bool busy = u->nq && u->q[0].type == O_ATTACK && sim.get(u->q[0].t);
                if (busy && u->q[0].t != f->id) continue;
                if (u->nq && u->q[0].type == O_MOVE) continue;
                need -= tmax(.5f, d.dmg + (DEF[f->kind].cls & d.bonusCls ? d.bonus : 0) - DEF[f->kind].armor) * (d.cd < 1 ? 2 : 1);
                used[i] = 1;
                if (!busy) ids.push_back(u->id);
            }
            if (ids.size() < 2) continue;
            l.push_back(mkCmd(me, C_ATTACK));
            l.back().p = f->p, l.back().t = f->id, l.back().ids = ids;
        }
    }
    // those who are away on their own are taken out of the army; raids are thought up here
    void parties(std::vector<Ent*>& army, vec3 foe, float t, float wit, float craft, bool trouble, int every) {
        Sim& sim = *s;
        World& w = sim.w;
        const int tm = sim.teamMask(me);
        for (size_t i = 0; i < squads.size();) {
            Squad& q = squads[i];
            q.ids.erase(std::remove_if(q.ids.begin(), q.ids.end(), [&](u32 id) { return !sim.get(id); }), q.ids.end());
            vec3 mid = V(0, 0, 0);
            float mine = 0, his = 0;
            for (u32 id : q.ids) mid += sim.get(id)->p, mine += DEF[sim.get(id)->kind].supply;
            if (!q.ids.empty()) mid = mid * (1.0f / q.ids.size());
            for (Ent& u : sim.e)
                if (u.kind && u.owner < PLAYERS && sim.foe(me, u.owner) && sim.sees(me, u) && len(u.p - mid) < 30) his += u.kind == B_TURRET ? 3 : isUnit(u.kind) && u.kind != U_HAULER ? DEF[u.kind].supply : 0;
            const float age = (float)(sim.tick - q.born) / TPS;
            bool done_ = q.ids.empty() || age > (q.kind ? 150 : 110) || (q.kind == 1 && !out && age > 8);
            if (q.kind == 0 && his > mine * 1.4f && R(0, 1) < wit) done_ = true;
            if (q.phase == 0 && !done_ && (len(mid - q.way) < 15 || age > 60)) q.phase = 1, q.told = -9999;
            if (q.kind == 0 && q.phase == 1 && len(mid - q.goal) < 12 && his == 0) { // here is nothing left
                bool more = false;
                for (Ent& u : sim.e) more |= u.kind && u.owner < PLAYERS && sim.foe(me, u.owner) && sim.sees(me, u) && len(u.p - mid) < 26;
                done_ |= !more;
            }
            if (done_) {
                if (!q.ids.empty()) {
                    Cmd& c = cmd(C_MOVE);
                    c.p = front, c.ids = q.ids;
                }
                squads.erase(squads.begin() + i);
                continue;
            }
            if (sim.tick - q.told > 3 * TPS) {
                q.told = sim.tick;
                const vec3 to = q.phase ? q.goal : q.way;
                std::vector<u32> go;
                for (u32 id : q.ids) {
                    const Ent* u = sim.get(id);
                    if (!(u->nq && (u->q[0].type == O_ATTACK || (u->q[0].type == O_AMOVE && len(u->q[0].p - to) < 12)))) go.push_back(id);
                }
                if (!go.empty()) {
                    Cmd& c = cmd(C_AMOVE);
                    c.p = to, c.ids = go;
                }
            }
            army.erase(std::remove_if(army.begin(), army.end(), [&](const Ent* u) { return std::find(q.ids.begin(), q.ids.end(), u->id) != q.ids.end(); }), army.end());
            i++;
        }
        const float often = craft * .8f + PLAN[plan].raid * (.4f + .6f * craft); // a minute
        if (trouble || t < 200 || squads.size() > 1 || R(0, 1) > often * every / (60 * TPS)) return;
        std::vector<Ent*> fast;
        for (Ent* u : army)
            if (DEF[u->kind].speed > 6.5f && DEF[u->kind].dmg > 0) fast.push_back(u);
        if (fast.size() < 3 || army.size() < 7) return;
        std::sort(fast.begin(), fast.end(), [](const Ent* a, const Ent* b) { return DEF[a->kind].speed != DEF[b->kind].speed ? DEF[a->kind].speed > DEF[b->kind].speed : a->id < b->id; });
        const Ent* goal_ = 0;
        float bs = -1e9f;
        for (Ent& u : sim.e) {
            if ((u.kind != B_HALL && u.kind != B_REFINERY && u.kind != B_FARM) || u.owner >= PLAYERS || !sim.foe(me, u.owner) || !(u.seenBy & tm)) continue;
            float guns = 0;
            for (Ent& g : sim.e)
                if (g.kind == B_TURRET && sim.foe(me, g.owner) && (g.seenBy & tm) && len(g.p - u.p) < 24) guns++;
            const float sc = (u.kind == B_HALL ? 14 : u.kind == B_REFINERY ? 8 : 0) - guns * 14 * wit + tmin(60.0f, len(u.p - foe)) * .3f + R(0, 24) * craft;
            if (sc > bs) bs = sc, goal_ = &u;
        }
        if (!goal_) return;
        Squad q;
        q.kind = 0, q.phase = 0, q.born = sim.tick, q.told = -9999, q.goal = goal_->p;
        const size_t n = tmin(fast.size(), (size_t)(3 + army.size() / 8));
        for (size_t i = 0; i < n && i < 7; i++) q.ids.push_back(fast[i]->id);
        q.way = beside(goal_->p, home, 34);
        tell("%d of them set out to raid %s's %s", (int)q.ids.size(), COLNAME[goal_->owner], DEF[goal_->kind].name);
        squads.push_back(q);
    }
    vec3 beside(vec3 at, vec3 from, float far_) { // a place to one side of it, seen from there
        World& w = s->w;
        const vec3 up = w.upAt(at);
        vec3 d = World::flat(from - at, up);
        d = dot(d, d) > .01f ? norm(d) : w.east(at);
        const int c = w.nearestOpen(w.ground(at + cross(up, d) * (R(0, 1) < .5f ? far_ : -far_) + d * (far_ * .2f)), 20);
        return c >= 0 ? w.cpos[c] : at;
    }
    const char* nearName(vec3 p) const { // whose place that is
        const char* n = "the enemy";
        float bd = 1e9f;
        for (Ent& u : s->e)
            if (u.kind == B_HALL && u.owner < PLAYERS && s->foe(me, u.owner) && len(u.p - p) < bd) bd = len(u.p - p), n = COLNAME[u.owner];
        return n;
    }
    bool doorstep(vec3 foe, vec3& at) { // on the way to the enemy, short of what they can see
        World& w = s->w;
        const int g = w.nearestOpen(foe, 20), from = w.nearestOpen(home, 20);
        if (g < 0 || from < 0) return false;
        Field* f = w.field(g, false, (u32)s->tick);
        if (!f) return false;
        int c = from;
        for (int i = 0; i < 2000 && f->dir[c] < 8; i++) {
            const int n = w.nb[c * 8 + f->dir[c]];
            if (n < 0) return false;
            c = n;
            if (len(w.cpos[c] - foe) < 48) {
                at = w.cpos[c];
                return len(at - home) > 40;
            }
        }
        return false;
    }

    void think(Sim& sim, std::vector<Cmd>& out_) {
        if (sim.pl[me].tuned) return lab(sim, out_);
        const size_t from = out_.size();
        mind(sim, out_);
        if (cpm <= 0) return;
        purse = tmin(purse + cpm / 60 * DT, tmax(1.0f, cpm / 60 * 1.5f));
        while (out_.size() > from && out_.size() - from > (size_t)purse) {
            const size_t k = from + (rnd32(dice) >> 8) % (out_.size() - from);
            if (out_[k].type == C_LEAVE) return;
            out_.erase(out_.begin() + k);
        }
        purse -= (float)(out_.size() - from);
    }
    void mind(Sim& sim, std::vector<Cmd>& out_) {
        s = &sim, o = &out_;
        Player& P = sim.pl[me];
        if (!P.alive || sim.over) return;
        // a bot from the lab has a brain anywhere between Easy and Brutal: in between it has its better and its worse moments
        const bool T = P.tuned;
        const float wit = P.wit * .01f, craft = P.craft * .01f, brain = T ? wit * 3 : (float)tmin(P.skill, 3);
        int skill = (int)brain;
        if (T && skill < 3) {
            u32 h = (u32)(sim.tick / (15 * TPS) * 7919 + me * 104729 + 13) * 2654435761u;
            if ((h >> 16) * (1 / 65536.0f) < brain - skill) skill++;
        }
        auto by = [&](const auto* v) { // a number for this brain, out of the four
            const int i = tmin((int)brain, 2);
            return T ? v[i] + (v[i + 1] - v[i]) * (brain - i) : (float)v[skill];
        };
        static const int EVERY[4] = { 28, 14, 6, 4 }, ACTS[4] = { 1, 2, 5, 7 }, CREW[4] = { 14, 26, 46, 64 };
        const int every = T ? paceOf(P) : EVERY[skill];
        const float slow = T ? (float)every / EVERY[skill] : 1; // chances are meant for every look
        if ((sim.tick + me * 3) % every) return;
        World& w = sim.w;
        int acts = T ? tmin(8, (int)purse + 1) : ACTS[skill];
        const Plan& G = PLAN[plan];

        // ---- what there is
        int n[K_COUNT] = {}, coming[K_COUNT] = {};
        owed = 0;
        std::vector<Ent*> halls, crew, idle, army, makers, farms, refs;
        for (Ent& u : sim.e) {
            if (!u.kind || u.owner != me) continue;
            if (sim.done(u)) n[u.kind]++;
            else coming[u.kind]++;
            for (int i = 0; i < u.nqueue; i++)
                if (u.queue[i] < Q_UP) coming[u.queue[i]]++;
            if (u.kind == U_HAULER) {
                crew.push_back(&u);
                if (!u.nq) idle.push_back(&u);
                for (int i = 0; i < u.nq; i++)
                    if (u.q[i].type == O_BUILD) coming[u.q[i].k]++, owed += DEF[u.q[i].k].ore;
            } else if (isUnit(u.kind))
                army.push_back(&u);
            if (u.kind == B_HALL && sim.done(u)) halls.push_back(&u);
            if (u.kind == B_FARM && sim.done(u)) farms.push_back(&u);
            if (u.kind == B_REFINERY && sim.done(u)) refs.push_back(&u);
            if ((u.kind == B_BARRACKS || u.kind == B_FACTORY || u.kind == B_AIRFIELD) && sim.done(u)) makers.push_back(&u);
        }
        auto total = [&](int k) { return n[k] + coming[k]; };
        if (halls.empty() && crew.empty() && army.size() < 4) { // that was it
            cmd(C_LEAVE);
            return;
        }
        if (!halls.empty()) home = halls[0]->p;
        // the closest enemy place we know of, or where one has to be
        vec3 foe = V(0, 0, 0);
        float fd = 1e9f;
        const int tm = sim.teamMask(me);
        lookedAt.resize(w.spots.size(), 0);
        for (size_t i = 0; i < w.spots.size(); i++)
            if (sim.vis[w.cellAt(w.spots[i].p)] & tm) lookedAt[i] = sim.tick;
        for (Ent& u : sim.e)
            if (isBuilding(u.kind) && u.owner < PLAYERS && sim.foe(me, u.owner) && (u.seenBy & tm)) {
                float d = len(u.p - home) + (u.kind == B_TURRET ? 15 : 0);
                if (d < fd) fd = d, foe = u.p;
            }
        if (fd > 1e8f) {
            std::vector<vec3> cand;
            for (const Spot& q : w.spots)
                if (q.kind == 0 && len(q.p - home) > 40) cand.push_back(q.p);
            for (Ent& u : sim.e) // everybody can see how many start places there are; only ask at those in use
                if (u.kind == B_HALL && u.owner < PLAYERS && sim.foe(me, u.owner))
                    for (vec3 c : cand)
                        if (len(c - u.p) < 12 && len(c - home) < fd) fd = len(c - home), foe = w.ground(c);
            if (fd > 1e8f && !w.spots.empty()) { // they have moved. Go through the ore fields, those not looked at for longest first
                const vec3 from = dot(mood.mid, mood.mid) > 1 ? mood.mid : home;
                if (hunt < 0 || lookedAt[hunt] == sim.tick) {
                    float bs = -1e9f;
                    for (size_t i = 0; i < w.spots.size(); i++) {
                        const float sc = (float)(sim.tick - lookedAt[i]) / TPS - len(w.spots[i].p - from) * .5f;
                        if (lookedAt[i] != sim.tick && sc > bs) bs = sc, hunt = (int)i;
                    }
                }
                foe = w.ground(w.spots[tmax(0, hunt)].p);
            }
        } else
            hunt = -1;
        if (!halls.empty()) { // the army waits at the hall nearest to them
            Ent* h = halls[0];
            for (Ent* q : halls)
                if (len(q->p - foe) < len(h->p - foe)) h = q;
            vec3 d = norm(World::flat(foe - h->p, w.upAt(h->p)));
            int c = w.nearestOpen(w.ground(h->p + d * 15), 20);
            front = c >= 0 ? w.cpos[c] : h->p;
        }
        if (T) {
            float cnt[K_COUNT] = {};
            for (Ent& u : sim.e)
                if (u.kind && u.owner < PLAYERS && sim.foe(me, u.owner) && (isUnit(u.kind) ? sim.sees(me, u) : (u.seenBy & tm) != 0)) cnt[u.kind]++;
            for (int k = 1; k < K_COUNT; k++) known[k] = isUnit(k) ? tmax(cnt[k], known[k] * (1 - .0006f * every)) : cnt[k];
            const float since = (float)(sim.tick - planAt) / TPS;
            if (played.empty() || (failed && since > 60) || since > 260 - 140 * craft) choosePlan(wit, craft, sim.now());
            if (plan == PL_FORWARD)
                for (Ent* m : makers)
                    if (len(m->p - home) > 40 && len(m->p - foe) < 75) { // everybody gathers out there
                        const int c = w.nearestOpen(w.ground(m->p + norm(World::flat(home - m->p, w.upAt(m->p))) * 9.0f), 20);
                        if (c >= 0) front = w.cpos[c];
                        break;
                    }
        }

        // ---- work
        for (Ent* u : idle) {
            if (acts <= 0) break;
            u32 t = 0;
            for (Ent* h : halls)
                if (!t) t = sim.nearestOre(h->p, (int)(u->id & 7), 22);
            if (!t) break;
            Cmd& c = cmd(C_GATHER);
            c.t = t, c.ids.push_back(u->id);
            acts--;
        }
        if ((sim.tick / every) % 5 == 0) {
            for (Ent* f : refs) { // three at every refinery
                int at = 0;
                for (Ent* u : crew)
                    if (u->nq && u->q[0].type == O_GATHER && u->q[0].t == f->id) at++;
                if (P.flux > 900 && P.ore < 600) { // more than we can use: back to the ore
                    for (Ent* u : crew)
                        if (u->nq && u->q[0].type == O_GATHER && u->q[0].t == f->id && !u->carry) {
                            const u32 ot = sim.nearestOre(f->p, (int)(u->id & 7), 30);
                            if (!ot) break;
                            Cmd& c = cmd(C_GATHER);
                            c.t = ot, c.ids.push_back(u->id);
                            break;
                        }
                } else if (at < 3 && P.flux < 500)
                    for (Ent* u : crew)
                        if (u->nq == 1 && u->q[0].type == O_GATHER && !u->carry && sim.get(u->q[0].t) && sim.get(u->q[0].t)->kind == R_ORE && len(u->p - f->p) < 45) {
                            Cmd& c = cmd(C_GATHER);
                            c.t = f->id, c.ids.push_back(u->id);
                            break;
                        }
            }
            if (halls.size() > 1) { // even the halls out
                std::vector<int> at(halls.size(), 0);
                std::vector<Ent*> any(halls.size(), (Ent*)0);
                for (Ent* u : crew)
                    if (u->nq && u->q[0].type == O_GATHER)
                        for (size_t h = 0; h < halls.size(); h++)
                            if (len(u->q[0].p - halls[h]->p) < 20) {
                                Ent* t = sim.get(u->q[0].t);
                                if (t && t->kind == R_ORE) at[h]++, any[h] = u;
                                break;
                            }
                size_t lo = 0, hi = 0;
                for (size_t h = 0; h < halls.size(); h++) {
                    if (at[h] > at[hi]) hi = h;
                    if (at[h] < at[lo] && sim.nearestOre(halls[h]->p, 0, 20)) lo = h;
                }
                if (at[hi] > at[lo] + 3 && any[hi]) {
                    u32 t = sim.nearestOre(halls[lo]->p, 0, 20);
                    if (t) {
                        Cmd& c = cmd(C_GATHER);
                        c.t = t, c.ids.push_back(any[hi]->id);
                    }
                }
            }
        }
        if (skill >= 1)
            for (Ent* f : farms)
                if (f->grow >= 1 && acts > 0 && R(0, 1) < .25f * skill * slow) {
                    cmd(C_HARVEST).ids.push_back(f->id);
                    acts--;
                }

        // ---- trouble at home
        vec3 alarm = V(0, 0, 0);
        bool trouble = false;
        float threat = 0;
        for (Ent& u : sim.e)
            if (isUnit(u.kind) && u.owner < PLAYERS && sim.foe(me, u.owner) && sim.sees(me, u) && u.kind != U_HAULER)
                for (Ent& b : sim.e)
                    if (isBuilding(b.kind) && b.owner == me && len(b.p - u.p) < 26) {
                        trouble = true, alarm = u.p, threat += DEF[u.kind].supply;
                        break;
                    }

        // ---- build. The first thing on the list that costs too much is saved for
        const float t = sim.now();
        const int nCrew = (int)crew.size();
        int spare = 0;
        auto want = [&](int kind, vec3 round, float a, float b) {
            if (acts <= 0 || spare) return;
            if (kind != B_HALL && !sim.has(me, DEF[kind].needs)) return;
            if (!afford(kind)) {
                if (P.grain >= DEF[kind].grain && P.flux >= DEF[kind].flux) spare = DEF[kind].ore;
                return;
            }
            vec3 p;
            if (kind == B_HALL) p = round;
            else if (kind == B_REFINERY) {
                bool ok = false;
                for (Ent& v : sim.e)
                    if (v.kind == R_VENT && !(v.link && sim.get(v.link)) && len(v.p - round) < 20) p = v.p, ok = true;
                if (!ok) return;
            } else if (!place(kind, round, a, b, p)) return;
            Ent* best = 0;
            float bd = 1e9f;
            for (Ent* u : crew) {
                if (u->nq && (u->q[0].type == O_BUILD || u->q[0].type == O_MAKE)) continue;
                float d = len(u->p - p) + (u->carry ? 4 : 0);
                if (d < bd) bd = d, best = u;
            }
            if (!best) return;
            Cmd& c = cmd(C_BUILD);
            c.k = (u8)kind, c.p = p;
            c.ids.push_back(best->id);
            acts--;
            spare = 0;
            owed += DEF[kind].ore;
        };
        const vec3 base = halls.empty() ? home : halls[(sim.tick / 160) % halls.size()]->p;
        // finish what somebody died over
        for (Ent& b : sim.e)
            if (acts > 0 && isBuilding(b.kind) && b.owner == me && !sim.done(b) && b.busyAt < sim.tick - 60 && !crew.empty()) {
                Ent* u = crew[(sim.tick / 7) % crew.size()];
                Cmd& c = cmd(C_REPAIR);
                c.t = b.id, c.ids.push_back(u->id);
                acts--;
                break;
            }
        int rate = 2 + n[B_BARRACKS] * 2 + n[B_FACTORY] * 3 + n[B_AIRFIELD] * 3 + n[B_HALL];
        if (halls.empty() && coming[B_HALL] == 0) want(B_HALL, w.ground(home), 0, 0);
        if (P.cap < SUPPLY_MAX && P.cap + coming[B_FARM] * FARM_FEEDS - P.used < rate + (t > 240 ? 4 : 0) && coming[B_FARM] < (t > 300 ? (skill >= 2 ? 5 : 3) : skill >= 2 && t > 150 ? 2 : 1)) want(B_FARM, base, 12, P.ore > 300 ? 50 : 30); // money but no room: look further away
        if (T && plan == PL_FORWARD && total(B_BARRACKS) < 1 && nCrew >= 12 && tries < 3 && P.ore - owed >= 150) {
            vec3 at;
            if (doorstep(foe, at)) {
                const int was = acts;
                dark = true;
                want(B_BARRACKS, at, 0, 16);
                dark = false;
                if (acts < was) tries++, tell("A hauler sneaks off to build a Barracks near %s", nearName(foe));
            }
        }
        if (nCrew >= (T && plan == PL_RUSH ? 11 : 13) && total(B_BARRACKS) < 1 && !(T && plan == PL_FORWARD && tries < 3 && t < 150)) want(B_BARRACKS, base, 14, 26);
        if (nCrew >= 14 && total(B_BARRACKS) >= 1 && total(B_REFINERY) < 1) want(B_REFINERY, home, 0, 0);
        if (n[B_BARRACKS] && total(B_FACTORY) < 1 && nCrew >= (skill ? 15 : 14) && t > (skill ? 110 : 300)) want(B_FACTORY, base, 15, 28);
        // another hall
        const float th = T ? t * G.hall : t;
        int halls_ = total(B_HALL), wantHalls = skill == 0 ? (th < 540 ? 1 : 2) : skill == 1 ? (th < 270 ? 1 : th < 720 ? 2 : 3) : th < 165 ? 1 : th < 420 ? 2 : th < 720 ? 3 : 4;
        bool dry = !halls.empty();
        for (Ent* h : halls)
            if (sim.nearestOre(h->p, 0, 20)) {
                int left = 0;
                for (Ent& q : sim.e)
                    if (q.kind == R_ORE && len(q.p - h->p) < 20) left += q.amount;
                if (left > 1800) dry = false;
            }
        if ((halls_ < wantHalls || (dry && coming[B_HALL] == 0)) && !trouble && acts > 0 && !halls.empty()) {
            const Spot* b = 0;
            float bd = 1e9f;
            for (const Spot& q : w.spots) {
                vec3 g = w.ground(q.p);
                float d = len(g - home) - (q.kind == 2 ? 20 : 0);
                bool taken = false;
                for (Ent& u : sim.e)
                    if (isBuilding(u.kind) && len(u.p - g) < 20) taken = true;
                if (taken || !sim.nearestOre(g, 0, 20)) continue;
                d += len(g - foe) < 60 ? 80 : 0;
                if (d < bd) bd = d, b = &q;
            }
            if (b) {
                vec3 g = w.ground(b->p);
                if (sim.canPlace(B_HALL, g, me) == Sim::PLACE_DARK) { // nobody has been there: send one hauler to look
                    if (sim.tick - lastSite > 20 * TPS) {
                        lastSite = sim.tick;
                        Cmd& c = cmd(C_MOVE);
                        c.p = g, c.ids.push_back(crew.empty() ? 0 : crew[0]->id);
                        acts--;
                    }
                    if (P.ore < 400) spare = 400;
                } else
                    want(B_HALL, g, 0, 0);
            }
        }
        int hs = tmax(1, (int)halls.size());
        if (n[B_FACTORY] && P.flux < 400 && total(B_REFINERY) < tmin(2 * hs, 6)) want(B_REFINERY, base, 0, 0);
        if (t > 260 && n[B_FACTORY] && total(B_LAB) < 1) want(B_LAB, base, 14, 28);
        static const int BAR[4] = { 3, 1, 1, 2 }, FAC[4] = { 1, 3, 1, 2 }, AIRF[4] = { 0, 0, 2, 1 };
        int extra = P.ore > 700 ? 2 : P.ore > 420 ? 1 : 0;
        if (skill == 0) extra = 0;
        const int bar = T ? G.bar : BAR[style], fac = T ? G.fac : FAC[style], airf = T ? G.air : AIRF[style];
        if (total(B_BARRACKS) < tmin(bar * hs, skill ? 6 : 2) + extra && nCrew >= (skill ? 18 : 14) && t > (skill ? 150 : 230)) want(B_BARRACKS, base, 14, 30);
        if (skill && total(B_FACTORY) < tmin(fac * hs, 5) + (extra > 1) && nCrew >= 22 && t > 230) want(B_FACTORY, base, 15, 30);
        if (total(B_AIRFIELD) < tmin(airf * hs, skill ? 4 : 1) && nCrew >= (skill ? 24 : 14) && t > (skill ? 280 : 480)) want(B_AIRFIELD, base, 15, 30);
        if (total(B_TURRET) < (int)halls.size() * (skill == 1 ? 2 : 3) - 1 + (skill == 0 && P.ore > 700 ? 2 : 0) + (T ? G.turrets : 0) && t > (skill ? 200 : 170)) want(B_TURRET, base, 11, 20);
        if (P.grain < 60 && total(B_FARM) < (skill ? 4 + hs * 3 : 4) && t > 240 && P.ore > 250) want(B_FARM, base, 12, 32);

        // ---- train
        int wantCrew = tmin((int)by(CREW), tmax(14, hs * 17 + (int)refs.size() * 3));
        if (T) wantCrew = tmax(12, (int)(wantCrew * G.crew));
        for (Ent* h : halls)
            if (nCrew + coming[U_HAULER] < wantCrew && h->nqueue < 1 + (skill >= 2) && acts > 0 && P.ore - owed >= 50) {
                Cmd& c = cmd(C_TRAIN);
                c.k = U_HAULER, c.ids.push_back(h->id);
                coming[U_HAULER]++;
                acts--;
                if (!h->hasRally || !sim.get(h->rallyT)) {
                    u32 ot = sim.nearestOre(h->p, 0, 22);
                    if (ot) {
                        Cmd& q = cmd(C_RALLY);
                        q.t = ot, q.p = sim.get(ot)->p, q.ids.push_back(h->id);
                    }
                }
            }
        bool airFoe = false;
        for (Ent& u : sim.e)
            if ((u.kind == U_SHRIKE || u.kind == U_PELICAN) && u.owner < PLAYERS && sim.foe(me, u.owner) && (u.seenBy & tm)) airFoe = true;
        for (Ent* m : makers) {
            if (acts <= 0 || m->nqueue >= 1 + (skill >= 2 && P.ore > 500)) continue;
            if (skill < 2 && R(0, 1) > (skill ? .10f : .26f) * slow) continue; // slow hands leave a barracks standing idle for a while
            int k = 0;
            float x = R(0, 1);
            if (m->kind == B_BARRACKS) k = x < (airFoe ? .3f : .5f) ? U_RIFLE : x < .85f || n[U_MENDER] > (int)army.size() / 6 ? U_LANCER : U_MENDER;
            if (m->kind == B_FACTORY) k = n[B_LAB] && x < .16f ? U_STILT : n[B_LAB] && x < .34f ? U_LONGBOW : x < .5f && t < 420 ? U_WHIPPET : U_ANVIL;
            if (m->kind == B_AIRFIELD) k = n[B_LAB] && x < .3f && !airFoe ? U_PELICAN : U_SHRIKE;
            if (T) k = pick(m->kind, wit, craft, n[B_LAB] > 0);
            if (!k) continue;
            if (!afford(k, spare)) {
                if (k == U_LANCER || k == U_MENDER) k = U_RIFLE;
                else if (m->kind == B_FACTORY && P.flux < 75) k = U_WHIPPET;
                if (!afford(k, spare)) continue;
            }
            Cmd& c = cmd(C_TRAIN);
            c.k = (u8)k, c.ids.push_back(m->id);
            acts--;
            if (len(m->rally - front) > 12) {
                Cmd& q = cmd(C_RALLY);
                q.p = front, q.ids.push_back(m->id);
            }
        }
        if (n[B_LAB] && !spare && acts > 0 && skill >= 1)
            for (Ent& u : sim.e)
                if (u.kind == B_LAB && u.owner == me && sim.done(u) && !u.nqueue) {
                    static const int ORDER[8] = { UP_SEED, UP_WEAPONS, UP_PLATING, UP_MOTORS, UP_WEAPONS, UP_PLATING, UP_WEAPONS, UP_PLATING };
                    int lv[UP_COUNT] = {};
                    for (int k : ORDER) {
                        if (P.up[k] > lv[k]++) continue;
                        if (sim.researching(me, k)) continue;
                        int a, g, f;
                        float tt;
                        Sim::itemCost(P, Q_UP + k, a, g, f, tt);
                        if (P.ore - owed >= a && P.grain >= g && P.flux >= f) {
                            Cmd& c = cmd(C_TRAIN);
                            c.k = (u8)(Q_UP + k), c.ids.push_back(u.id);
                            acts--;
                        }
                        break;
                    }
                }

        // ---- charge
        if (skill >= 1 && P.charge > (skill >= 2 ? 72 : 90) && army.size() > 5) {
            vec3 bp = V(0, 0, 0);
            int bn = 0;
            for (Ent& u : sim.e)
                if (u.kind && u.owner < PLAYERS && sim.foe(me, u.owner) && !sim.air(u) && sim.sees(me, u)) {
                    int k = 0;
                    bool mine = false;
                    for (Ent& v : sim.e)
                        if (v.kind && v.owner < PLAYERS && !sim.air(v) && len(v.p - u.p) < 7) {
                            if (sim.foe(me, v.owner)) k += isBuilding(v.kind) ? 2 : DEF[v.kind].supply;
                            else mine = true;
                        }
                    if (!mine && k > bn) bn = k, bp = u.p;
                }
            if (bn >= 5) {
                Cmd& c = cmd(C_POWER);
                c.k = P_BARRAGE, c.p = bp;
            }
        }
        if (skill >= 1 && (P.charge > 95 || (t < 300 && P.charge > 26))) {
            for (Ent* h : halls)
                if (h->nqueue && h->clock <= 0) {
                    Cmd& c = cmd(C_POWER);
                    c.k = P_OVERCLOCK, c.t = h->id, c.p = h->p;
                    break;
                }
        }

        if (T && !(off & 8) && wit > .45f && P.charge > POW[P_MEND].cost && !(P.charge > 60 && wit > .8f)) { // the clever save up for a Barrage once they are close to it
            vec3 mp = V(0, 0, 0);
            float most = 420;
            for (Ent* u : army) {
                if (sim.tick - u->hurtAt > 2 * TPS) continue;
                float sum = 0;
                for (Ent* v : army)
                    if (len(v->p - u->p) < POW[P_MEND].radius) sum += tmin(140.0f, tmin(DEF[v->kind].hp * .45f, DEF[v->kind].hp - v->hp));
                if (sum > most) most = sum, mp = u->p;
            }
            if (most > 420) {
                Cmd& c = cmd(C_POWER);
                c.k = P_MEND, c.p = mp;
            }
        }

        // ---- the army
        if (T) parties(army, foe, t, wit, craft, trouble, every);
        float strong = 0;
        for (Ent* u : army) strong += DEF[u->kind].supply;
        if (trouble && threat * 4 < strong && strong > 16) { // a few stragglers: some go and see to it, the others carry on
            std::sort(army.begin(), army.end(), [&](const Ent* a, const Ent* b) {
                const float x = len(a->p - alarm), y = len(b->p - alarm);
                return x != y ? x < y : a->id < b->id;
            });
            std::vector<u32> guard;
            size_t k = 0;
            for (float g = 0; k < army.size() && g < threat * 2 + 2; k++) {
                g += DEF[army[k]->kind].supply;
                if (!(army[k]->nq && army[k]->q[0].type == O_AMOVE && len(army[k]->q[0].p - alarm) < 10)) guard.push_back(army[k]->id);
            }
            army.erase(army.begin(), army.begin() + k);
            if (!guard.empty()) {
                Cmd& c = cmd(C_AMOVE);
                c.p = alarm, c.ids = guard;
            }
            trouble = false;
        }
        // those in the field fight together. Whoever is still at home waits there until there are enough for a second group
        float mine = 0, his = 0, field = 0;
        vec3 mid = V(0, 0, 0);
        std::vector<Ent*> gone, stay;
        for (Ent* u : army) {
            const float k = DEF[u->kind].supply * (.4f + .6f * u->hp / DEF[u->kind].hp);
            mine += k;
            if (out && len(u->p - front) > 34) gone.push_back(u), mid += u->p, field += k;
            else stay.push_back(u);
        }
        if (gone.empty()) {
            for (Ent* u : army) mid += u->p;
            if (!army.empty()) mid = mid * (1.0f / army.size());
            field = mine;
        } else
            mid = mid * (1.0f / gone.size());
        for (Ent& u : sim.e)
            if (u.kind && u.owner < PLAYERS && sim.foe(me, u.owner) && sim.sees(me, u) && len(u.p - mid) < 45) his += u.kind == B_TURRET ? 3 : isUnit(u.kind) && u.kind != U_HAULER ? DEF[u.kind].supply : 0;
        static const float FIRST[4] = { 9, 22, 40, 48 }, GROW[4] = { 3, 8, 12, 16 }, MOST[4] = { 30, 48, 70, 82 }; // never wait for more than the food allows
        float need = tmin(by(FIRST) + wave * by(GROW), by(MOST)) * (T ? G.need : 1);
        if (off & 16) need *= .65f;
        bool late = t > 16 * 60;
        mood = { mine, field, his, need, threat, trouble, out, (int)gone.size(), (int)stay.size(), foe, mid, front, alarm }; // for the checks in tests.h
        std::vector<u32> fly, foot;
        for (Ent* u : army) foot.push_back(u->id);
        if (foot.empty()) {
            out = false;
            return;
        }
        if (trouble && (!out || len(mid - alarm) < 90)) {
            if (sim.tick - regroup > 2 * TPS) {
                regroup = sim.tick;
                out = false;
                Cmd& c = cmd(C_AMOVE);
                c.p = alarm, c.ids = foot;
                if (mine < threat * .5f && skill >= 2) // everybody helps
                    for (size_t i = 0; i < crew.size() && i < 8; i++)
                        if (len(crew[i]->p - alarm) < 30 && threat < 4) {
                            Cmd& a = cmd(C_AMOVE);
                            a.p = alarm, a.ids.push_back(crew[i]->id);
                        }
            }
            return;
        }
        static const int EARLY[4] = { 420, 360, 270, 210 }; // nobody is run over before their first tank is out
        if (!out && t > by(EARLY) * (T ? G.early : 1) && (mine >= need || P.used > SUPPLY_MAX - 12 || (late && mine > 24))) {
            out = true, wave++;
            regroup = 0;
            launched = sim.tick, strongest = mine;
            if (T) {
                if (army.size() > 11 && R(0, 1) < craft * .75f) { // a third of them goes round the side
                    Squad q;
                    q.kind = 1, q.phase = 0, q.born = sim.tick, q.told = -9999, q.goal = foe, q.way = beside(foe, front, 44);
                    for (size_t i = 0; i < army.size(); i += 3) q.ids.push_back(army[i]->id);
                    squads.push_back(q);
                    tell("Attack on %s, from two sides", nearName(foe));
                    return;
                }
                tell("Attack on %s, %d strong", nearName(foe), (int)army.size());
            }
        }
        if (out) {
            if (skill >= 1 && !(off & 32) && his > field * (skill >= 2 ? 1.5f : 2.0f) && his * 1.6f > mine && !late) { // this is not going to work
                out = false;
                if (T) failed++, tell("Outnumbered: everybody back");
                Cmd& c = cmd(C_MOVE);
                c.p = front, c.ids = foot;
                return;
            }
            if (sim.tick - regroup > (skill >= 2 ? 3 : 6) * TPS) {
                regroup = sim.tick;
                goal = foe;
                // wait for the slow ones
                std::vector<Ent*> band = gone.empty() ? army : gone;
                float spread = 0;
                for (Ent* u : band) spread += len(u->p - mid);
                spread /= band.size();
                foot.clear();
                for (Ent* u : band) foot.push_back(u->id);
                bool fighting = his > 0;
                if (!gone.empty() && (skill == 0 || late || mine - field > tmax(8.0f, need * .35f))) band.insert(band.end(), stay.begin(), stay.end()); // enough for a second group
                std::vector<u32> go;
                for (Ent* u : band) {
                    if (u->nq && u->q[0].type == O_AMOVE && len(u->q[0].p - goal) < 14) continue; // already on it
                    go.push_back(u->id);
                }
                if (spread <= 26 || ++held > 30) held = 0;
                if (spread > 26 && !fighting && skill >= 1 && !late && held < 6) { // but not for ever: some may never get here
                    int c0 = w.nearestOpen(w.ground(mid), 20);
                    if (c0 >= 0) {
                        Cmd& c = cmd(C_AMOVE);
                        c.p = w.cpos[c0], c.ids = foot;
                        return;
                    }
                }
                if (!go.empty()) {
                    Cmd& c = cmd(C_AMOVE);
                    c.p = goal, c.ids = go;
                }
            }
            // the lab counts everybody it has: right after setting out only a handful is far from home, and that is not a defeat
            if (T ? mine < strongest * .4f && sim.tick - launched > 12 * TPS && !late : field < need * .3f && !late) {
                out = false;
                if (T) failed++, tell("The attack on %s has failed", nearName(foe));
            }
        } else if (sim.tick - regroup > 5 * TPS) {
            regroup = sim.tick;
            std::vector<u32> go;
            for (Ent* u : army)
                if (len(u->p - front) > 14 && !u->nq) go.push_back(u->id);
            if (!go.empty()) {
                Cmd& c = cmd(C_AMOVE);
                c.p = front, c.ids = go;
            }
        }
    }
};

struct Match { // a simulation and its bots
    Sim s;
    Bot bot[PLAYERS];
    std::vector<Cmd> own; // what the bots want
    void init(const Setup& u) {
        s.init(u);
        for (int i = 0; i < PLAYERS; i++) bot[i].init(i, u.seed + i * 31);
    }
    void run(std::vector<Cmd> cmds) {
        own.clear();
        for (int i = 0; i < PLAYERS; i++)
            if (s.pl[i].in && s.pl[i].bot) {
                std::vector<Cmd> c;
                bot[i].think(s, c);
                own.insert(own.end(), c.begin(), c.end());
            }
        cmds.insert(cmds.end(), own.begin(), own.end());
        s.run(cmds);
    }
};

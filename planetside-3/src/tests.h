// tests.h - checks without a window, sound or input. "war <seconds> <seed>" plays the war fast and counts, "shots" takes pictures of real play,
// "models" puts everything in the studio, "menus" draws every page.
#pragma once
#include "app.h"

struct Lab {
    World w;
    models::Builder b;
    Renderer R;
    App a;
    void open(int W, int H, bool gpu = true, bool check = true) {
        w.make(3);
        if (!gpu) return;
        models::all(b);
        LOG("models: %d triangles", (int)b.v.size() / 3);
        R.W = W, R.H = H;
        R.init(0, 0, check, false);
        a.init(&R, &w, &b);
    }
    void snap(const char* n) {
        snprintf(R.shotPath, sizeof R.shotPath, "shots\\%s.png", n);
        a.draw();
    }
};
static double nowMs() {
    LARGE_INTEGER f, t;
    QueryPerformanceFrequency(&f), QueryPerformanceCounter(&t);
    return t.QuadPart * 1000.0 / f.QuadPart;
}
static int testCampaign(int wars) { // the war over ten maps, only the numbers: how long until one army is alone
    static App a;
    a.warDice = 99;
    double all = 0;
    int won[3] = {};
    for (int k = 0; k < wars; k++) {
        a.newWar();
        int n = 0;
        double first = 0;
        for (; n < 20000 && a.armies() > 1; n++) {
            a.warStep(-1);
            if (!first && a.armies() < 3) first = n / 360.0;
            if (k == 0 && n % 180 == 0) LOG("  %4.1f h: maps %d %d %d", n / 360.0, a.mapsOf(0), a.mapsOf(1), a.mapsOf(2));
        }
        int c = 0;
        while (c < 2 && a.outOf(c)) c++;
        won[c]++, all += n / 360.0;
        LOG("war %d: first army out after %.1f h, over after %.1f h, won by %s", k, first, n / 360.0, a.armies() == 1 ? CREW[c] : "NOBODY");
    }
    LOG("campaign: %.1f h on average, won %d %d %d", all / wars, won[0], won[1], won[2]);
    return 0;
}
static int testWar(int secs, u32 seed, int per, int map) {
    static World w;
    static models::Builder mb;
    models::all(mb), makeShapes(mb); // shots cost what they cost in the game
    double t0 = nowMs();
    w.make(map);
    LOG("war %d %u: world in %.0f ms, %d blocks, %d props, %d beacons", secs, seed, nowMs() - t0, (int)w.box.size(), (int)w.prop.size(), (int)w.beacon.size());
    for (size_t b = 0; b < w.beacon.size(); b++) { // every beacon has to be reachable from every place anybody spawns
        int bad = 0, n = 0;
        for (int i = 0; i < w.sites; i++)
            for (size_t z = 0; z < w.site[i].spawn.size(); z += 5) {
                const vec3 p = w.site[i].spawn[z];
                n++;
                vec3 q = p;
                bool ok = false;
                for (int k = 0; k < 9000 && !ok; k++) q = w.toward(q, (int)b, 1), ok = flat(q - w.beacon[b]) < 6;
                bad += !ok;
            }
        if (bad) LOG("UNREACHABLE beacon %d (%s): from %d of %d spawns", (int)b, w.site[w.beaconSite[b]].name, bad, n);
    }
    for (int i = 0; i < w.sites; i++) // and every dock from every landing
        for (int k = w.bases; k < w.sites; k++)
            if (w.way[w.dockWay(i)][(size_t)World::navAt(w.site[k].pad[0].z) * World::NAV + World::navAt(w.site[k].pad[0].x)] == 255) LOG("NO WAY from %s to the dock of %s", w.site[k].name, w.site[i].name);
    static Game g;
    g.quiet = true;
    t0 = nowMs();
    g.start(w, seed, per, -1);
    LOG("%d in every crew, ready in %.0f ms, %d helpers", per, nowMs() - t0, (int)gang().t.size());
    double worst = 0, all = 0;
    size_t most = 0;
    long long tick_ = -1;
    double jetT = 0, jetWay = 0;
    for (int s = 0; s < secs * 60; s++) {
        double a = nowMs();
        g.step(Ctl());
        double d = nowMs() - a;
        worst = tmax(worst, d), all += d, most = tmax(most, g.shot.size());
        for (const Machine& o : g.m)
            if (o.alive && o.kind == C_INTER && o.driver >= 0 && o.age > 8) jetT += DT, jetWay += flat(o.v) * DT;
        static int jams = 0;
        for (const Machine& o : g.m)
            if (o.alive && o.back > 1.575f && ++jams < 400 && jams % 40 == 1) {
                int at = 0;
                for (int i = 1; i < w.sites; i++) if (flat(o.p - w.site[i].p) < flat(o.p - w.site[at].p)) at = i;
                int beside = 0;
                for (const Machine& e : g.m) beside += e.alive && &e != &o && flat(e.p - o.p) < 9;
                LOG("  jam %d (%d machines beside it): machine kind %d run %d to %s at %.0f %.0f, %.0f m from %s, ground %.2f, wall %d, shut %d", jams, beside, o.kind, o.run, o.dest >= 0 ? w.site[o.dest].name : "-", o.p.x, o.p.z, flat(o.p - w.site[at].p), w.site[at].name, w.normalAt(o.p.x, o.p.z).y, w.solidAt(o.p.x, o.p.z, 2.5f), w.closed(o.p));
            }
        for (const Fighter& q : g.f)
            if (q.stuck > 3.98f && q.ride < 0 && secs < 300) { // where people get stuck, as the stronghold sees it
                int at = 0;
                for (int i = 1; i < w.sites; i++)
                    if (flat(q.p - w.site[i].p) < flat(q.p - w.site[at].p)) at = i;
                vec3 d = q.p - w.site[at].p, l = World::toBox({ V(0, 0, 0), V(0, 0, 0), 0, cosf(w.site[at].yaw), sinf(w.site[at].yaw), false }, d);
                static int said = 0;
                if (tick_ != g.tick && said++ < 6) {
                    int c = World::navAt(q.p.z) * World::NAV + World::navAt(q.p.x);
                    vec3 t = w.toward(q.p, q.goal) - q.p;
                    LOG("  cell shut %d gates %d way %d, wants %.1f %.1f", w.shut[c], w.gate[c], w.way[q.goal][c], t.x, t.z);
                    vec3 gn = w.normalAt(q.p.x, q.p.z), far_ = q.p;
                    bool push = w.shove(far_, .36f, 1.8f);
                    LOG("  at %.2f %.2f %.2f speed %.2f %.2f %.2f pace %.2f wish %.2f %.2f yaw %.2f stuck %.2f, land %.2f floor %.2f slope %.2f, touches %d, roof %.1f", q.p.x, q.p.y, q.p.z, q.v.x, q.v.y, q.v.z, q.pace, q.c.fwd, q.c.side, q.yaw, q.stuck, w.heightAt(q.p.x, q.p.z), w.floorAt(q.p, .36f), gn.y, push, w.ceilAt(q.p, 1.8f));
                    for (int a = 0; a < 8; a++) {
                        float ax = q.p.x + World::dx(a), az = q.p.z + World::dz(a);
                        LOG("    way %d: land %+.2f slope %.2f wall %d", a, w.heightAt(ax, az) - w.heightAt(q.p.x, q.p.z), w.normalAt(ax, az).y, w.solidAt(ax, az, .4f));
                    }
                    for (int id : w.cell(q.p.x, q.p.z)) {
                        const Box& b = w.box[id];
                        vec3 e = World::toBox(b, q.p - b.c);
                        if (fabsf(e.x) < b.h.x + 1 && fabsf(e.z) < b.h.z + 1) LOG("  beside a block %.1f %.1f %.1f, top %.1f above the feet", b.h.x, b.h.y, b.h.z, b.c.y + b.h.y - q.p.y);
                    }
                }
                if (tick_ != g.tick && said < 24) LOG("stuck: kind %d at %.0f %.1f %.0f, away %.0f, going to %d of %s, friend %d foe %d ground %d", w.site[at].kind, l.x, l.y, l.z, flat(q.p - w.beacon[q.goal]), q.goal - w.site[w.beaconSite[q.goal]].beacon0, w.site[w.beaconSite[q.goal]].name, q.friend_ >= 0, q.foe >= 0, q.ground), tick_ = g.tick;
            }
        for (const Fighter& q : g.f)
            if (q.alive && !(fabsf(q.p.x) < World::HALF + 50 && fabsf(q.p.z) < World::HALF + 50 && fabsf(q.p.y) < 1500)) {
                LOG("LOST FIGHTER at %.1f %.1f %.1f", q.p.x, q.p.y, q.p.z);
                return 2;
            }
        if (s % (60 * 120) == 0) {
            int al = 0, near_ = 0, mach = 0, still = 0;
            for (const Fighter& q : g.f) {
                al += q.alive;
                if (!q.alive) continue;
                for (vec3 b : w.beacon) near_ += flat(q.p - b) < 60;
                still += q.ride < 0 && q.stuck > .6f;
            }
            for (const Machine& m : g.m) mach += m.alive;
            static std::vector<vec3> was;
            was.resize(g.f.size(), V(1e9f, 0, 0));
            struct Clump { vec3 p; int n, who; };
            std::vector<Clump> clump;
            int idle = 0;
            for (size_t i = 0; i < g.f.size(); i++) { // who stands where it stood two minutes ago, although there is somewhere to go
                const Fighter& q = g.f[i];
                if (q.alive && q.ride < 0 && q.goal >= 0 && flat(q.p - was[i]) < 4 && flat(w.beacon[q.goal] - q.p) > 60) {
                    idle++;
                    bool got_ = false;
                    for (Clump& c : clump) if (flat(c.p - q.p) < 12) { c.n++, got_ = true; break; }
                    if (!got_) clump.push_back({ q.p, 1, (int)i });
                }
                was[i] = q.alive && q.ride < 0 ? q.p : V(1e9f, 0, 0);
            }
            std::sort(clump.begin(), clump.end(), [](const Clump& x, const Clump& y) { return x.n > y.n; });
            LOG("   %d do not get on, at %d places", idle, (int)clump.size());
            for (size_t k = 0; k < clump.size() && k < 3; k++)
                for (size_t i = clump[k].who, n = 0; i < g.f.size() && n < 2; i++) {
                    const Fighter& q = g.f[i];
                    if (!q.alive || q.ride >= 0 || q.goal < 0 || flat(q.p - clump[k].p) > 12 || flat(w.beacon[q.goal] - q.p) < 60) continue;
                    n++;
                    int at = 0;
                    for (int j = 1; j < w.sites; j++) if (flat(q.p - w.site[j].p) < flat(q.p - w.site[at].p)) at = j;
                    const vec3 d = q.p - w.site[at].p, l = World::toBox({ V(0, 0, 0), V(0, 0, 0), 0, cosf(w.site[at].yaw), sinf(w.site[at].yaw), false }, d);
                    const int goes = q.via ? g.viaWay(q) : q.errand ? w.powerWay(w.beaconSite[q.goal]) : q.goal, c = World::navAt(q.p.z) * World::NAV + World::navAt(q.p.x);
                    const vec3 t = w.toward(q.p, goes) - q.p;
                    vec3 sh = q.p;
                    const bool touch = w.shove(sh, .36f, 1.8f);
                    LOG("   %d at %s (kind %d) %.1f %.1f %.1f: fighter %d of %d wants %.1f %.1f, mark %.1f %.1f, wishes %.2f %.2f, pace %.2f stuck %.1f, ground %d, land %.1f under it, touches %d, shut %d way %d gates %d, via %d errand %d friend %d foe %d craft %d wall %.1f job %d slot %d safe %.1f", clump[k].n, w.site[at].name, w.site[at].kind, l.x, l.y, l.z, (int)i, q.crew, t.x, t.z, q.mark.x - q.p.x, q.mark.z - q.p.z, q.c.fwd, q.c.side, q.pace, q.stuck, q.ground, q.p.y - w.heightAt(q.p.x, q.p.z), touch, w.shut[c], w.way[goes][c], w.gate[c], q.via, q.errand, q.friend_, q.foe, q.foeCraft, q.wall, q.job, q.slot, q.safe);
                }
            LOG("%4ds alive %d near beacons %d machines %d stuck %d | held %d %d %d | deaths %d revives %d captures %d gave up %d machine jams %d | wins %d %d %d", s / 60, al, near_, mach, still, g.owned(0), g.owned(1), g.owned(2), g.stat[0], g.stat[1], g.stat[4], g.stat[2], g.stat[3], g.wins[0], g.wins[1], g.wins[2]);
        }
    }
    for (int c = 0; c < 3; c++) {
        int k = 0, d = 0;
        for (const Fighter& q : g.f)
            if (q.crew == c) k += q.kills, d += q.deaths;
        LOG("%s: kills %d deaths %d", CREW[c], k, d);
    }
    int jets = 0, flown = 0; // a slot counts how often it was used
    for (const Machine& o : g.m) jets += o.alive && o.kind == C_INTER;
    for (const Fighter& q : g.f) flown += q.alive && q.ride >= 0 && g.m[q.ride].kind == C_INTER;
    LOG("interceptors: %.0f s in the air, %.0f m/s on average, %d there at the end, %d with a pilot", jetT, jetWay / tmax(1.0, jetT), jets, flown);
    LOG("step %.2f ms on average, %.2f worst, %d shots at most", all / (secs * 60), worst, (int)most);
    return 0;
}
static int testModels() {
    static Lab L;
    L.open(1500, 900);
    App& a = L.a;
    auto studio = [&](const char* n, vec3 at, float dist, float yaw, float pitch, auto put) {
        a.f.clear();
        a.f.shape = 3, a.f.time = 1;
        a.f.sun = norm(V(.5f, .7f, .6f)), a.f.sunCol = V(1.2f, 1.1f, 1);
        View& v = a.f.view;
        v.f = aimDir(yaw, pitch), v.cam = at - v.f * dist, v.r = norm(cross(v.f, V(0, 1, 0))), v.u = cross(v.r, v.f);
        v.x = v.y = 0, v.w = L.R.W, v.h = L.R.H, v.tx = .45f, v.ty = v.tx * v.h / v.w, v.zn = .02f, v.zf = 400;
        Stage st;
        st.v = &v, st.time = 1, st.list = v.lod[0];
        put(st);
        L.snap(n);
    };
    for (int view = 0; view < 3; view++) {
        char n[32];
        snprintf(n, sizeof n, "fighters%d", view);
        studio(n, V(0, .95f, 0), view == 2 ? 4.0f : 6.6f, view == 0 ? PI + .5f : view == 1 ? .5f : PI - .6f, -.12f, [&](Stage& s) {
            for (int i = 0; i < (view == 2 ? 3 : 5); i++) {
                Fighter q;
                q.crew = i % 3, q.job = i + (view == 1 ? 5 : 0), q.alive = true, q.v = V(0, 0, i * 1.8f), q.pace = i * 1.8f, q.stride = i * 1.1f, q.primary = 0;
                static Game g;
                s.fighter(q, V((i - (view == 2 ? 1 : 2)) * 1.1f, 0, 0), 0, GUN[g.gunOf(q, 0)].mesh, 0);
            }
        });
    }
    for (int k = 0; k < CRAFTS; k++) // the three armies' versions side by side
        for (int side = 0; side < 2; side++) {
            char n[32];
            snprintf(n, sizeof n, "vehicle%d_%d", k, side);
            const Craft& K = CRAFT[k];
            const float wide = K.half.x * 2 + 2.2f + (k == C_INTER || k == C_SHIP || k == C_DROP ? 3 : 0);
            studio(n, V(0, K.mid, 0), wide * 3.0f + 4, side ? .5f : PI + .6f, -.24f, [&](Stage& s) {
                for (int c = 0; c < CREWS; c++) {
                    Machine m;
                    m.kind = k, m.crew = m.make = c, m.alive = true, m.hp = K.hp, m.tyaw = side ? 0 : .3f, m.steer = side ? 0 : .3f, m.ramp = (float)side, m.age = 1, m.back_ = (c + side) % BACKS;
                    s.machine(m, V((c - 1) * wide, 0, 0), 0);
                }
            });
        }
    for (int k = C_GIANT; k < MACHINES; k++)
        for (int side = 0; side < 2; side++) {
            char n[32];
            snprintf(n, sizeof n, "giant%d_%d", k - C_GIANT, side);
            studio(n, V(0, isAir(k) ? 0 : 10, 0), 78, side ? .6f : PI + .7f, side ? -.1f : -.3f, [&](Stage& s) {
                Machine m;
                m.kind = k, m.crew = m.make = giantArmy(k);
                for (float& q : m.part) q = 1;
                static Game wg;
                wg.w = &L.w, s.w = &L.w, m.aim = V(0, 0, 200), m.alive = true, m.hp = CRAFT[k].hp, m.age = 40;
                s.machine(m, V(0, 0, 0), 0);
            });
        }
    for (int c = 0; c < CREWS; c++) // the ten classes of every army, from the front and from behind
        for (int v = 0; v < 2; v++) {
            char n[32];
            snprintf(n, sizeof n, "class%d_%d", c, v);
            studio(n, V(0, .95f, 0), 9.6f, v ? .35f : PI + .35f, -.10f, [&](Stage& s) {
                for (int i = 0; i < JOBS; i++) {
                    Fighter q;
                    q.crew = c, q.job = i, q.alive = true;
                    s.fighter(q, V((i - 4.5f) * .92f, 0, 0), 0, GUN[G_KIT0 + i * 3 + c].mesh, 0);
                }
            });
        }
    studio("works", V(0, 2, 0), 34, PI + .4f, -.25f, [&](Stage& s) {
        for (int i = 0; i < WORKS; i++) s.put(M_WORK0 + i, aimXf(V((i - 3) * 6.4f, 0, 0), .3f), paintCol(i % 3));
    });
    for (int k = M_KIT0; k < M_PROP0; k++) {
        const int n = (int)L.b.range[k].count / 3;
        if (k < M_PART0 && n > 3000) LOG("TOO MANY triangles: %s has %d", GUN[G_KIT0 + k - M_KIT0].name, n);
        if (k >= M_SPEC0 && k < M_HURDLE0 && n + (int)L.b.range[M_KIT0 + (k - M_SPEC0) / 2].count / 3 > 3000) LOG("big add-on: %s %s, army %d, %d triangles", KIND[(k - M_SPEC0) / 6].name, SPECIAL[(k - M_SPEC0) / 6][(k - M_SPEC0) % 2].name, (k - M_SPEC0) % 6 / 2, n);
        if (k >= M_PART0 && k < M_SPEC0) LOG("piece %d: %d triangles", k - M_PART0, n);
    }
    for (int ar = 0; ar < 3; ar++) {
        std::string s;
        char c[48];
        for (int k = 0; k < KINDS; k++) snprintf(c, sizeof c, "%s %d, ", KIND[k].gun[ar], (int)L.b.range[M_KIT0 + k * 3 + ar].count / 3), s += c;
        LOG("%s: %s", CREW[ar], s.c_str());
    }
    for (int ar = 0; ar < 3; ar++) // every new gun: each army from both sides, the left one bare, then with every part at 5
        for (int page = 0; page < 3; page++)
            for (int v = 0; v < 2; v++) {
                char n[32];
                snprintf(n, sizeof n, "kit%d_%d%s", ar, page, v ? "_up" : "");
                studio(n, V(0, -.03f, .15f), 3.35f, v ? PI / 2 - .25f : -PI / 2 + .25f, -.10f, [&](Stage& s) {
                    for (int i = 0; i < 9; i++) {
                        const int kind = page * 9 + i, gun = G_KIT0 + kind * 3 + ar;
                        const u8 up[TUNES] = { 5, 5, 5, 5, 5, 5, 5 };
                        Hold1::gear(s, aimXf(V(0, .50f - (i / 3) * .50f, (i % 3 - 1) * 1.02f * (v ? -1 : 1)), 0), gun, kind == KD_MARKSMAN, 0, false, paintCol(ar), 0, v ? up : 0, v != 0);
                    }
                });
            }
    for (int page = 0; page < 2; page++) // every skin on one rifle
        studio(page ? "skins1" : "skins0", V(0, -.03f, .15f), 3.0f, -PI / 2 + .25f, -.10f, [&](Stage& s) {
            for (int i = 0; i < 9; i++) Hold1::gear(s, aimXf(V(0, .46f - (i / 3) * .44f, (i % 3 - 1) * .95f), 0), G_KIT0 + (page ? KD_MACHINE : KD_ASSAULT) * 3 + i % 3, false, 0, false, paintCol(i % 3), 0, 0, false, page * 9 + i);
        });
    for (int n_ = 0; n_ < SPECIALS; n_++) // and every special one, from both sides
        for (int page = 0; page < 5; page++)
            for (int v = 0; v < 2; v++) {
                char n[32];
                snprintf(n, sizeof n, "spec%d_%d%s", n_, page, v ? "b" : "");
                studio(n, V(0, 0, .15f), 2.15f, v ? PI / 2 - .25f : -PI / 2 + .25f, -.10f, [&](Stage& s) {
                    for (int i = 0; i < 6 && page * 6 + i < KINDS; i++) {
                        const int kind = page * 6 + i, ar = (kind + n_) % 3;
                        Hold1::gear(s, aimXf(V(0, .36f - (i / 2) * .36f, (i % 2 - .5f) * .98f * (v ? -1 : 1)), 0), G_KIT0 + kind * 3 + ar, false, 0, false, paintCol(ar), 0, 0, false, LOOKS + n_);
                    }
                });
            }
    for (int part = 0; part < 3; part++) { // in a soldier's hands
        char n[32];
        snprintf(n, sizeof n, "kithold%d", part);
        studio(n, V(0, 1.30f, .2f), 5.2f, -PI / 2 - .5f, -.05f, [&](Stage& s) {
            static const int WHO[3][5] = { { KD_ASSAULT, KD_MACHINE, KD_TWINS, KD_ROCKET, KD_CROSSBOW }, { KD_SNIPER, KD_REVOLVER, KD_FLAME, KD_BATON, KD_GRENADES }, { KD_HEAVY, KD_GUIDED, KD_NAIL, KD_SHOTGUN, KD_MPISTOL } };
            for (int i = 0; i < 5; i++) {
                Fighter q;
                q.crew = part, q.job = i, q.alive = true;
                s.fighter(q, V(0, 0, (i - 2) * 1.05f), -.5f, GUN[G_KIT0 + WHO[part][i] * 3 + part].mesh, 0);
            }
        });
    }
    for (int v = 0; v < 2; v++) studio(v ? "guns1" : "guns0", V(0, 0, .15f), 2.0f, v ? PI / 2 - .3f : -PI / 2 + .3f, -.12f, [&](Stage& s) {
        for (int k = M_G_RIFLE0; k <= M_G_TOOL; k++) {
            const int i = k - M_G_RIFLE0;
            const Xf x = aimXf(V(0, .38f - (i / 3) * .25f, (i % 3 - 1) * 1.0f * (v ? -1 : 1)), 0);
            s.put(k, x, paintCol(i % 3));
            if (railed(k)) s.put(k == M_G_DMR ? M_A_SCOPE : M_A_DOT, mul(x, aimXf(V(0, RAIL, .040f), 0)), paintCol(i % 3));
        }
    });
    for (int v = 0; v < 4; v++) { // the gloves on a weapon as you see them, from both sides, from your eye and from below
        static const float YAW[4] = { PI / 2, -PI / 2, .25f, PI - .5f }, PIT[4] = { -.1f, -.1f, -.55f, .5f };
        char n[32];
        snprintf(n, sizeof n, "hands%d", v);
        studio(n, V(0, 0, .12f), .66f, YAW[v], PIT[v], [&](Stage& s) {
            Xf x = aimXf(V(0, 0, 0), 0);
            s.put(M_G_RIFLE1, x, paintCol(1)), s.put(M_HANDR, x, models::CLOTHES[1]), s.put(M_HANDL, aimXf(FOREGRIP + V(0, .010f, 0), 0), models::CLOTHES[1]), s.put(M_A_DOT, aimXf(V(0, RAIL, .040f), 0), paintCol(1));
        });
    }
    for (int v = 0; v < 6; v++) { // a soldier's upper half close by, each with another weapon, seen from left and right
        char n[32];
        snprintf(n, sizeof n, "grip%d", v);
        studio(n, V(0, 1.42f, .2f), 1.75f, (v & 1 ? 1 : -1) * (PI / 2 + .35f), -.05f, [&](Stage& s) {
            static Game g;
            Fighter q;
            q.crew = v / 2, q.job = v / 2 == 0 ? J_HEAVY : v / 2 == 1 ? J_MEDIC : J_JUMP, q.alive = true, q.slot = v / 2 == 1 ? 1 : 0, q.primary = v / 2 == 2 ? 1 : 0;
            s.fighter(q, V(0, 0, 0), 0, GUN[g.gunOf(q, q.slot)].mesh, 0);
        });
    }
    studio("props", V(0, 3, 0), 42, PI + .3f, -.15f, [&](Stage& s) {
        for (int k = 0; k < P_KINDS; k++) if (k != P_TOWER) s.put(M_PROP0 + k, aimXf(V((k - 3.5f) * 5.2f, 0, 0), .4f), NOBODY, 1);
    });
    studio("small", V(0, 1.4f, 0), 13, PI + .3f, -.15f, [&](Stage& s) {
        s.put(M_POINT, aimXf(V(-3.5f, 0, 0), 0), paintCol(0)), s.put(M_POD, aimXf(V(0, 0, 0), .4f), paintCol(1));
        s.put(M_SENTRY, aimXf(V(3, 0, 0), 0), paintCol(2)), s.put(M_SENTRYGUN, aimXf(V(3, .75f, 0), .3f), paintCol(2));
    });
    LOG("models done, %d validation errors", g_validationErrors);
    return g_validationErrors ? 4 : 0;
}
static int testShots(int part) {
    static Lab L;
    L.open(part == 11 ? 2560 : 1600, part == 11 ? 1440 : 900);
    App& a = L.a;
    Keys k;
    a.title();
    auto run = [&](float secs, auto each) {
        for (int i = 0; i < (int)(secs * 60); i++) k.next(), each(i), a.frame(DT, k, L.R.W, L.R.H);
    };
    auto nop = [](int) {};
    if (part == 0) { // menus
        run(2, nop), L.snap("title");
        { // the slider has to reach both ends and the middle
            const float rx = App::EDGE + tmin(940.0f, a.u.H - App::TOP - 100) + 40, x0 = (rx + 28) * a.u.s, x1 = (a.u.W - App::EDGE - 28) * a.u.s;
            for (int i = 0; i < 4; i++) {
                k.cx = x0 + (x1 - x0) * i / 3, k.cy = (App::TOP + 26 + 190 + 148 + 210 + 98 + 10 + 60) * a.u.s;
                k.next(), k.mb[0] = k.mbHit[0] = true, a.frame(DT, k, L.R.W, L.R.H), k.next(), a.frame(DT, k, L.R.W, L.R.H);
                LOG("slider at %d thirds: %d", i, a.cfg.army);
                k.mb[0] = false, k.next(), a.frame(DT, k, L.R.W, L.R.H);
            }
            L.snap("title_full"), a.cfg.army = 3000, k.cx = k.cy = 0;
        }
        { // a quiet map you attack stays a battle when you leave, with the bases as they were; and a war that is over while you were away ends
            const Cfg keep = a.cfg;
            const int m = a.w->map;
            for (const auto& l : MAPLINK) for (int e = 0; e < 2; e++) if (l[e] == m && l[1 - e] > 2) a.settle(l[1 - e], 1); // the Verdant Line comes from next door
            a.settle(m, 0), a.play(1);
            const int n0 = a.g.owned(1);
            a.bank(), a.title();
            const bool on = a.fought(m);
            a.play(1);
            LOG("attack, leave, come back: fought over %d (1 is right), your bases %d then %d (the same is right)", on, n0, a.g.owned(1));
            a.bank();
            for (int i = 0; i < MAPS; i++) a.settle(i, 0);
            a.title(), run(.1f, nop), LOG("no map left and leaving: note %d (2 is right), maps now %d %d %d", a.warNote, a.mapsOf(0), a.mapsOf(1), a.mapsOf(2)), L.snap("title_lost");
            a.cfg = keep, a.warNote = 0, a.title(), run(.1f, nop);
        }
        a.cfg.credits = 1240, a.cfg.xp = 5200, a.cfg.parts = 1 << A_SCOPE | 1 << A_COMP | 1 << PARTS, a.cfg.ammo = AM_PIERCE;
        a.from = PG_TITLE, a.page = PG_UPGRADES;
        auto click = [&](float x, float y) { k.cx = x * a.u.s, k.cy = y * a.u.s, k.next(), k.mbHit[0] = true, a.frame(DT, k, L.R.W, L.R.H), k.next(), k.cx = k.cy = 0, run(.05f, nop); };
        { // rank 6, fights for the Verdant Line: the burst rifle is open and free, the submachine gun is not
            const int id = KD_ASSAULT * 3 + 1;
            a.cfg.xp = 10200, a.cfg.arms[id] = 3 + 6 * 2 + 36 * 5;
            a.lay(KD_ASSAULT, 1), run(.1f, nop), L.snap("armory_parts");
            LOG("rank %d: burst rifle %d %d %d, submachine gun %d (0 1 0, 0 is right)", rankOf(a.cfg.xp), a.owns(KD_BURST * 3), a.owns(KD_BURST * 3 + 1), a.owns(KD_BURST * 3 + 2), a.owns(KD_SMG * 3 + 1));
            a.lay(KD_SMG, 1), run(.1f, nop), L.snap("armory_locked");
            a.lay(KD_BURST, 2), a.cfg.credits = 30, run(.1f, nop), click(a.u.W / 2 - 85, 677), LOG("too poor: %d credits left, %d missing", a.cfg.credits, a.poor), L.snap("armory_poor");
            a.cfg.credits = 30000, a.poorT = 0, click(a.u.W / 2 - 85, 677), LOG("bought the Accord's: %d, %d credits left (28000 is right)", a.owns(KD_BURST * 3 + 2), a.cfg.credits);
            a.lay(KD_ASSAULT, 1), run(.1f, nop), click(a.u.W - 50 - 84, 116 + 58 + 128 + 40), LOG("bought a bolt: level %d, %d credits left (3, 27810), the war has %d", a.levelOf(id, UP_BOLT), a.cfg.credits, a.g.lvl[G_KIT0 + id][T_RATE]);
            click(a.u.W - 50 - 120, 138), click(a.u.W - 50 - 400, 116 + 58 + 2 * 74 + 30), LOG("looking at skin %d, wears %d, paid nothing: %d", a.trying, a.wornIn(a.cfg.looks[id]), a.cfg.credits), L.snap("armory_skins");
            click(a.u.W / 2 - 85, 677), LOG("bought it: wears %d, %d credits left, the war shows %d", a.wornIn(a.cfg.looks[id]), a.cfg.credits, a.g.skinOf[G_KIT0 + id]);
            click(a.u.W - 50 - 400, 116 + 552 + 30), L.snap("armory_special0"), click(a.u.W / 2 - 85, 677), LOG("the special one: wears %d, %d credits left", a.wornIn(a.cfg.looks[id]), a.cfg.credits);
            a.trying = LOOKS + 1, run(.1f, nop), L.snap("armory_special1");
            a.lay(KINDS, 1), run(.1f, nop), L.snap("armory_gear"), a.lay(0, 1), a.benchPage = 0;
        }
        { // ammo: buy the fire, and it is in the gun
            a.page = PG_UPGRADES, a.lay(KD_ASSAULT, 1), run(.1f, nop);
            const float lw = 380, mw = a.u.W - 50 - 500 - 30 - (50 + 330 + 30);
            const int had = a.cfg.credits;
            click(lw + 30 + mw / 2, 940), LOG("ammo bought: %d (4), %d credits paid (300), the war has %d (4)", a.cfg.ammo, had - a.cfg.credits, a.g.ammoType);
            k.cx = (lw + 30 + mw / 2) * a.u.s, k.cy = 940 * a.u.s, run(.1f, nop), L.snap("armory_ammo"), k.cx = k.cy = 0, a.lay(0, 1);
        }
        a.page = PG_SETTINGS, run(.1f, nop), L.snap("settings");
        a.keys_ = true, a.asking = KB_RELOAD, run(.1f, nop), L.snap("keys");
        k.next(), k.hit['G'] = true, a.frame(DT, k, L.R.W, L.R.H);
        LOG("keys: reload on %s, grenade on %s (G and R are right)", a.key(KB_RELOAD), a.key(KB_NADE));
        { // where the reset button used to lie is a key now, and the reset asks first
            click(a.u.W - 400, 196 + 14 + 13 * 47 + 20), a.asking = -1, LOG("keys after a click on the last row: reload still on %s (G)", a.key(KB_RELOAD));
            a.cfg.key[KB_RELOAD] = BIND[KB_RELOAD].key, a.cfg.key[KB_NADE] = BIND[KB_NADE].key;
        }
        for (int i = 0; i < KB_COUNT; i++) a.cfg.key[i] = BIND[i].key;
        a.keys_ = false;
        { // the way back: war, loadout, a gun that is not yours, and ESC twice. Then the button that hands a gun over
            const Cfg keep = a.cfg;
            auto esc = [&] { k.next(), k.hit[VK_ESCAPE] = true, a.frame(DT, k, L.R.W, L.R.H), k.next(), run(.05f, nop); };
            a.from = PG_TITLE, a.back = PG_BARRACKS, a.page = PG_UPGRADES, a.benchPage = 0, a.lay(KD_BURST, 1), run(.1f, nop), L.snap("armory_back");
            esc();
            const int p0 = a.page;
            esc(), LOG("ESC from the armory: page %d (%d), then %d (%d)", p0, PG_BARRACKS, a.page, PG_TITLE);
            a.page = PG_UPGRADES, a.cfg.xp = xpFor(30), a.cfg.job = J_RIFLE, a.grant(1), a.lay(KD_SMG, 1), run(.1f, nop), L.snap("armory_give"), click(a.u.W - 50 - 250, 824 + 36);
            LOG("handed over: the rifleman's second is kind %d (%d)", a.chosen(J_RIFLE, 1), KD_SMG), L.snap("armory_carried");
            for (int i = 0; i < 6; i++) k.next(), a.frame(DT, k, L.R.H * 4 / 3, L.R.H); // a narrow window: the tabs make room
            L.snap("narrow");
            a.cfg = keep, a.back = -1, a.benchPage = 0, a.lay(0, 1), run(.1f, nop);
        }
        for (int i = 0; i < 4; i++) { char n[32]; a.recordPage = i, a.cfg.prestige = i == 2 ? 3 : 0, a.page = PG_RECORD, run(.1f, nop), snprintf(n, sizeof n, "record%d", i), L.snap(n); }
        a.cfg.prestige = 0;
        { // the trophy hall, with something in it, and then out of it again
            const Cfg keep = a.cfg;
            a.cfg.prestige = 4, a.cfg.tagCount = 11, a.cfg.counts[N_KILL] = 640, a.cfg.counts[N_HEAD] = 2100, a.cfg.counts[N_POINT] = 31, a.cfg.counts[N_GIANT] = 9, a.cfg.counts[N_WIN] = 3;
            for (int i = 0; i < 9; i++) a.cfg.wrecks[i] = i != 2;
            for (int i = 0; i < 11; i++) a.cfg.tagN[i] = (i * 977 % 90000) * 4 + i % 3 + 1, a.cfg.tagT[i] = 11 - i;
            for (int i = 0; i < 7; i++) a.cfg.looks[i * 11] |= 1 << 26;
            a.leaveFor(a.cfg.crew, 2), run(.5f, nop), L.snap("hall0");
            auto look = [&](vec3 from, vec3 at, const char* n) {
                Fighter& q = a.g.f[a.g.me];
                const vec3 p = mul(a.hallX, from), d = mul(a.hallX, at) - p - V(0, 1.6f, 0);
                q.p = q.old = p, a.yaw = aimYaw(d), a.pitch = atan2f(d.y, flat(d)), run(.3f, nop), L.snap(n);
                LOG("hall: %.2f m above its floor, %.1f m off", a.g.f[a.g.me].p.y - p.y, flat(a.g.f[a.g.me].p - p));
            };
            look(V(-2.9f, .05f, -11.5f), V(-6.2f, 1.6f, -8), "hall1"), look(V(-9.8f, .05f, -2), V(-12.8f, 2.4f, 1), "hall2"), look(V(9.8f, .05f, -2), V(12.8f, 2.3f, 1), "hall3"), look(V(0, .05f, -18), V(0, 2.5f, -22), "hall4"), look(V(1, .05f, 13.5f), V(2.5f, 1.5f, 18), "hall5");
            a.title(), a.cfg = keep, run(.2f, nop);
        }
        { // the loadout: picks for one class, and whether you arrive with them
            const Cfg keep = a.cfg;
            a.cfg.xp = a.g.xp = xpFor(30), a.cfg.crew = 1, a.grant(1), a.cfg.call0 = B_SCAN, a.benchPage = 0, a.trying = -1, a.page = PG_BARRACKS, a.bunk = J_HEAVY, run(.1f, nop);
            const float x0 = a.u.W - App::EDGE - 500 + 80, y0 = 116 + 58 + 31 + 27;
            for (int s = 0; s < 3; s++) click(x0 + 169, y0 + s * 95); // the second of each
            click(x0 + 338, y0 + 3 * 95), click(x0 + 169, y0 + 3 * 95 + 62 + 62 + 41 + 18 - 1), click((a.u.W - 200 + App::EDGE * 0 + 30) / 2, a.u.H - 82 + 29);
            k.cx = x0 * a.u.s, k.cy = (y0 + 3 * 95 + 62) * a.u.s, run(.1f, nop), L.snap("loadout"), k.cx = k.cy = 0;
            a.benchPage = 1, run(.1f, nop), L.snap("loadout_skins"), a.benchPage = 0;
            LOG("heavy: kinds %d %d %d (%d %d %d), gadget %d (%d), the rifleman's %d (%d), support %d (%d), starts as %d (%d)", a.chosen(J_HEAVY, 0), a.chosen(J_HEAVY, 1), a.chosen(J_HEAVY, 2), KD_TUBED + J_HEAVY, KD_SMG, KD_REVOLVER, a.gadOf(J_HEAVY, 0), GD_ROCKET, a.gadOf(J_RIFLE, 0), GD_FRAG, a.callOf(0), B_POD, a.cfg.job, J_HEAVY);
            a.play(1), run(1.5f, nop), L.snap("loadout_deploy"), a.deploy(), run(4, nop);
            const Fighter& q = a.g.f[a.g.me];
            LOG("and in the war: class %d, %s, %s, %s, gadget %d, support %d (4 is right)", q.job, GUN[a.g.gunOf(q, 0)].name, GUN[a.g.gunOf(q, 1)].name, GUN[a.g.gunOf(q, 2)].name, q.gad, a.g.calls);
            a.pickCall(B_SCAN), a.arm(), LOG("picking another support while alive: still %d (4)", a.g.calls);
            { // the ability: explained, running, coming back
                Fighter& q_ = a.g.f[a.g.me];
                auto live = [&](int) { q_.hp = 85; };
                L.snap("ability_told");
                k.next(), k.hit['F'] = true, a.frame(DT, k, L.R.W, L.R.H), run(1, live), L.snap("ability_on");
                const float on = q_.active, had = q_.shield;
                run(9, live), L.snap("ability_wait"), LOG("extra shield: %.1f s left and %.0f shield after 1 s, %.1f s left after 10 s (5.8, over 60, below 0), ready in %.1f", on, had, q_.active, q_.power);
                for (int j : { J_MEDIC, J_SABO, J_MASON }) { char n[32]; snprintf(n, sizeof n, "loadout_class%d", j), a.page = PG_BARRACKS, a.bunk = j, run(.1f, nop), L.snap(n); }
                a.page = PG_PLAY;
            }
            a.cfg = keep, a.title(), a.g.xp = keep.xp, run(.1f, nop);
        }
        a.page = PG_BARRACKS, run(.1f, nop), L.snap("barracks"), a.bunk = J_HEAVY, run(.1f, nop), L.snap("barracks_locked");
        a.page = PG_GARAGE, run(.1f, nop), L.snap("garage"), a.hangar = C_TANK, run(.1f, nop), L.snap("garage_tank"), a.hangar = giantOf(1, 0), run(.1f, nop), L.snap("garage_giant");
        a.play(1), run(1.5f, nop), L.snap("deploy");
        { // support: bit 0 artillery, 1 scan, 2 supply pod
            const Cfg keep = a.cfg;
            const int xp = a.g.xp;
            auto at = [&](int prestige, int rank) { a.cfg.prestige = prestige, a.cfg.xp = a.g.xp = xpFor(rank), a.cfg.call0 = B_SCAN, a.cfg.call1 = B_POD, a.arm(); return a.g.calls; };
            LOG("support at ranks 3 4 10 20: %d %d %d %d (0 2 2 2 is right)", at(0, 3), at(0, 4), at(0, 10), at(0, 20));
            at(0, 20), a.pickCall(B_SHELLS), LOG("artillery picked: %d (1)", a.g.calls), run(.1f, nop), L.snap("deploy_support0");
            at(0, 4), a.pickCall(B_SHELLS), LOG("artillery picked at rank 4: %d (2)", a.g.calls);
            LOG("prestige 1, ranks 3 4 9 18: %d %d %d %d (0 2 6 6)", at(1, 3), at(1, 4), at(1, 9), at(1, 18));
            at(1, 18), a.pickCall(B_SHELLS), LOG("artillery picked: %d (3)", a.g.calls), a.pick = a.w->bases + 1, run(.1f, nop), L.snap("deploy_support1"), a.pick = -1;
            LOG("prestige 4 and 5 at rank 20: %d %d (6 7)", at(4, 20), at(5, 20));
            a.cfg = keep, a.g.xp = xp, a.arm(), run(.1f, nop);
        }
        a.deploy(), run(4, nop);
        LOG("in the war you hold %s and %s, skin %d", GUN[a.g.gunOf(a.g.f[a.g.me], 0)].name, GUN[a.g.gunOf(a.g.f[a.g.me], 1)].name, a.g.skinOf[a.g.gunOf(a.g.f[a.g.me], 0)]), L.snap("war_skin");
        { // two ranks at once, one of them opens a gun
            const int had = a.cfg.credits;
            a.g.earn(a.g.me, (float)(xpFor(8) - a.g.xp), "TEST"), run(.1f, nop), L.snap("rankup");
            LOG("rank %d: submachine gun %d, %d credits more, %s", rankOf(a.cfg.xp), a.owns(KD_SMG * 3 + 1), a.cfg.credits - had, a.g.news.size() ? a.g.news[0].s : "NO NEWS");
        }
        a.g.winner = 1, a.g.over = 14, run(.1f, nop), L.snap("end"), a.g.winner = -1;
        a.paused = true, run(.1f, nop), L.snap("pause"), a.paused = false;
        a.mapOpen = true, run(.1f, nop), L.snap("map"), a.mapOpen = false;
        k.down[VK_TAB] = true, run(.1f, nop), L.snap("scores"), k.down[VK_TAB] = false;
        {
            int by = a.g.me + 1;
            while (a.g.f[by].crew == 1 || !a.g.f[by].alive) by = (by + 1) % (int)a.g.f.size();
            a.cfg.fps = 1, run(.1f, nop), L.snap("hud");
            a.g.f[by].p = a.g.f[by].old = a.g.f[a.g.me].p + V(14, 0, 9);
            a.g.die(a.g.me, by, G_RIFLE0, true), a.g.f[a.g.me].body = 0; // no medic gets to you this time
            run(.9f, nop), L.snap("death");
            LOG("dead: mouse %s, map %s", a.captured() ? "held" : "FREE", a.dying() ? "not yet" : "ALREADY");
            run(.8f, nop), k.next(), k.hit[VK_RETURN] = true, a.frame(DT, k, L.R.W, L.R.H), L.snap("ready");
            LOG("map up: %s, waiting to go: %d", a.deploying() && !a.dying() ? "yes" : "NO", a.eager);
            run(4, nop), LOG("asked for early: %s", a.alive() && !a.eager ? "went by itself" : "STILL WAITING");
            { // a medic reaches you: nothing happens before you say so, and not at all after REDEPLOY
                Game& g = a.g;
                int med = g.me + 1;
                while (g.f[med].crew != g.f[g.me].crew || !g.f[med].alive || g.f[med].ride >= 0) med++;
                auto treat = [&] {
                    for (int i = 0; i < 180; i++) {
                        Fighter &o = g.f[med], &q = g.f[g.me];
                        o.job = J_MEDIC, o.p = o.old = q.p + V(0, 0, 1.5f), o.ride = -1;
                        const vec3 d = q.p + V(0, .3f, 0) - g.eye(o);
                        o.yaw = aimYaw(d), o.pitch = atan2f(d.y, flat(d)), g.tool(med);
                    }
                };
                const int lay = g.f[g.me].deaths;
                g.die(g.me, by, G_RIFLE0, false), run(1.8f, nop), g.f[g.me].body = 20, treat(), run(.1f, nop);
                LOG("medic was there: still on the map %d, offered %d (1 1 is right)", a.deploying(), g.getUp), L.snap("deploy_getup");
                k.next(), k.hit[a.cfg.key[KB_USE]] = true, a.frame(DT, k, L.R.W, L.R.H), k.next();
                LOG("said yes: up %d with %.0f health, deaths %d (1 70 1)", a.alive(), g.f[g.me].hp, g.f[g.me].deaths - lay);
                g.die(g.me, -1, -1, false), g.respawn = 3, g.getUp = 2, run(.2f, nop), treat(), run(.1f, nop);
                LOG("redeploying: medic ignored %d (1)", a.deploying() && g.getUp == 2);
                g.respawn = 0, a.pick = -1, run(.1f, nop), a.deploy(), run(.1f, nop), LOG("deployed: %d (1)", a.alive());
            }
            // reset the save in the middle of a war: one click only asks, the second does it, and a new war starts from nothing
            a.g.bestStreak = 9, a.g.tally[0] = 12, run(.1f, nop), a.cfg.volume = 33, a.cfg.key[KB_RELOAD] = 'T';
            a.from = PG_PLAY, a.page = PG_SETTINGS, run(.1f, nop);
            auto press = [&] { k.cx = (a.u.W / 2 - 500) * a.u.s, k.cy = (196 + 690 + 50) * a.u.s, k.next(), k.mbHit[0] = true, a.frame(DT, k, L.R.W, L.R.H), k.next(), k.cx = k.cy = 0; };
            press(), run(.1f, nop), L.snap("reset"), LOG("reset, one click: %d points, %d kills (still there is right)", a.cfg.xp, a.cfg.all[0]);
            press(), run(.1f, nop), L.snap("reset_done");
            a.play(1), run(1, nop), a.deploy(), run(1, nop);
            int left = a.cfg.credits + a.cfg.xp + a.cfg.ups + a.cfg.parts + a.cfg.best + a.cfg.minutes + a.cfg.sight + a.cfg.barrel + a.g.xp;
            for (int v : a.cfg.all) left += v;
            for (int i = 0; i < KITS; i++) left += a.cfg.arms[i] + a.cfg.looks[i];
            LOG("reset, two clicks and a new war: %d left over (0 is right), volume %d, reload on %s (33 and T are right)", left, a.cfg.volume, a.key(KB_RELOAD));
        }
    } else if (part == 1) { // on foot: each trade, standing where the fighting is
        a.play(1);
        run(25, nop);
        for (int j = 0; j < JOBS; j++) {
            a.job = j, a.g.respawn = 0;
            if (a.alive()) a.g.die(a.g.me, -1, -1, false), a.g.respawn = 0;
            a.pick = -1, run(.1f, nop), a.deploy();
            Fighter& q = a.g.f[a.g.me];
            int b = a.w->site[a.g.aim_[q.crew][0]].beacon0;
            for (int n = 0; n < 400 && flat(q.p - a.w->beacon[b]) > 48; n++) q.p = a.w->toward(q.p, b, 1);
            q.p.y = a.w->heightAt(q.p.x, q.p.z), q.old = q.p;
            a.yaw = aimYaw(a.w->beacon[b] - q.p), a.pitch = 0;
            k.down['W'] = j == 1, k.down[VK_SHIFT] = j == 1;
            run(.8f, [&](int) { q.hp = 100, q.shield = 60; });
            k.down['W'] = k.down[VK_SHIFT] = false;
            if (j) { // the sight without firing: its dot has to sit in the middle of the picture
                k.mb[1] = true;
                run(.8f, [&](int) { q.hp = 100, q.shield = 60; });
                char n[32];
                snprintf(n, sizeof n, "aim%d", j);
                L.snap(n);
            }
            k.mb[0] = j != 2, k.mb[1] = j == 0 || j == 4;
            run(.6f, [&](int) { q.hp = 100, q.shield = 60; });
            char n[32];
            snprintf(n, sizeof n, "foot%d", j);
            L.snap(n);
            k.mb[0] = k.mb[1] = false;
        }
        // your fireteam on the march, a scan, a supply pod and a shelling; then the sights and barrels
        a.cfg.taught = 5, a.job = J_RIFLE, a.g.xp = 30000;
        a.g.die(a.g.me, -1, -1, false), a.g.respawn = 0, a.pick = -1, run(.1f, nop), a.deploy();
        Fighter& q = a.g.f[a.g.me];
        a.yaw = aimYaw(a.w->site[a.g.aim_[q.crew][0]].p - q.p), k.down['W'] = true;
        const vec3 from = q.p;
        run(9, [&](int i) { q.hp = 100, k.down[VK_SPACE] = i % 40 < 3; if (i % 12 == 0) a.yaw = aimYaw(a.w->toward(q.p, a.w->site[a.g.aim_[q.crew][0]].beacon0) - q.p); });
        k.down['W'] = false, L.snap("team0");
        a.yaw += PI, run(.4f, nop), L.snap("team1"), a.yaw -= PI;
        int with = 0;
        for (int i = 1; i <= MATES; i++) with += a.g.f[a.g.me + i].alive && flat(a.g.f[a.g.me + i].p - q.p) < 40;
        LOG("fireteam: %d of %d still with you after 9 s and %.0f m", with, MATES, flat(q.p - from));
        a.pitch = -.12f, a.g.calls = 7, a.g.call(B_POD), a.g.callWait = 0, run(3, [&](int) { q.hp = 100; }), L.snap("pod");
        a.g.scan = 20, a.pitch = 0, a.g.order_(0), run(3, [&](int) { q.hp = 100; }), L.snap("order");
        for (int j = 0; j < 4; j++) {
            a.g.sight = j == 1, a.g.barrel = j ? j + 1 : 0, k.mb[1] = j == 1, run(.6f, [&](int) { q.hp = 100; });
            char n[32];
            snprintf(n, sizeof n, "parts%d", j);
            L.snap(n), k.mb[1] = false;
        }
        // your hands at work: a reload in six pictures, hip fire with a laser, and the pistol. Then what the recoil does and gives back
        a.g.sight = a.g.barrel = 0, a.g.lvl[a.g.gunOf(q, 0)][T_SPREAD] = 3;
        k.down['R'] = false, q.ammo[0] = 5, k.next(), k.hit['R'] = true, a.frame(DT, k, L.R.W, L.R.H);
        const float all = a.g.reloadOf(q, a.g.gunOf(q, 0));
        for (int j = 0; j < 6; j++) {
            char n[32];
            run(all / 6.5f, [&](int) { q.hp = 100, q.shield = 60; }), snprintf(n, sizeof n, "reload%d", j), L.snap(n);
        }
        run(1, [&](int) { q.hp = 100, q.shield = 60; });
        const float p0 = a.pitch;
        float p1 = p0;
        k.next(), k.mb[0] = k.mbHit[0] = true, a.frame(DT, k, L.R.W, L.R.H), run(1, [&](int) { q.hp = 100, q.shield = 60, k.mb[0] = true, p1 = tmax(p1, a.pitch); }), L.snap("hip");
        k.mb[0] = false, run(1, [&](int) { q.hp = 100, q.shield = 60; });
        LOG("recoil: one second of fire climbs %.1f degrees, %.1f are left a second later", (p1 - p0) * 180 / PI, (a.pitch - p0) * 180 / PI);
        k.next(), k.hit['2'] = true, a.frame(DT, k, L.R.W, L.R.H), run(1, [&](int) { q.hp = 100, q.shield = 60; }), L.snap("pistol");
    } else if (part == 2) { // machines
        a.play(0);
        run(15, nop);
        char n_[32];
        for (int j = 0; j < CRAFTS; j++) {
            a.g.respawn = 0;
            if (a.alive()) a.g.die(a.g.me, -1, -1, false), a.g.respawn = 0;
            a.pick = -1, run(.1f, nop), a.pick = a.w->bases, a.g.hold[a.pick].store = 9000, a.ride = j, a.deploy();
            Fighter& q = a.g.f[a.g.me];
            if (q.ride < 0) { LOG("machine %d: NOT BUILT", j); continue; }
            vec3 from = a.g.m[q.ride].p; // the machine, not the room you came out of
            a.yaw = aimYaw(a.w->site[a.g.aim_[0][0]].p - q.p);
            k.down['W'] = true, k.down[VK_SPACE] = j == C_SHIP;
            const bool air = j == C_SHIP || j == C_DROP || j == C_INTER; // the engines take 2 to 3 s; the dropship only gets W
            run(air ? 8.0f : 4.0f, [&](int i) { if (q.ride >= 0) a.g.m[q.ride].hp = CRAFT[j].hp; if (i > 200) k.down[VK_SPACE] = false; if (j == C_SHIP) a.pitch = -.08f; if (j == C_INTER) a.pitch = .15f; });
            LOG("machine %d went %.0f m in %d s, %.0f m up", j, flat(q.p - from), air ? 8 : 4, q.p.y - a.w->heightAt(q.p.x, q.p.z));
            k.mb[0] = true, run(.3f, nop);
            char n[32];
            snprintf(n, sizeof n, "ride%d", j);
            L.snap(n);
            k.mb[0] = k.down['W'] = k.down[VK_SPACE] = false;
            if (j == C_TRUCK || j == C_TANK) { // other seats, with the keys: bots get in, one of them drives on
                const int o = q.ride, n = a.g.seatsOf(a.g.m[o]);
                for (int c = 1, i = a.g.me + 20; c < n - (j == C_TRUCK ? 3 : 0); i++) if (a.g.f[i].alive && a.g.f[i].ride < 0) a.g.sit(i, o, c++);
                run(.1f, nop);
                auto press = [&](const char* what) {
                    a.frame(DT, k, L.R.W, L.R.H), k.next();
                    LOG("%s: seat %d, at the wheel %s, %d on board", what, q.chair + 1, a.g.m[o].driver < 0 ? "nobody" : a.g.m[o].driver == a.g.me ? "you" : "a bot", a.g.m[o].riders());
                };
                k.next(), k.hit[a.cfg.key[KB_GUN1 + (j == C_TANK ? 1 : 3)]] = true, press("a number");
                run(.8f, nop);
                snprintf(n_, sizeof n_, "seat%d", j), L.snap(n_);
                k.next(), k.wheel = -1, press("the mouse wheel");
                k.next(), k.hit[a.cfg.key[KB_GUN1]] = true, press("1");
            }
        }
    } else if (part == 3) { // the strongholds and the land, from the air
        run(40, nop);
        for (int i = 0; i < a.w->sites; i++)
            for (int v = 0; v < 2; v++) {
                run(.05f, nop);
                const Site& s = a.w->site[i];
                a.f.ui.clear();
                View& c0 = a.f.view;
                c0.clear();
                a.f.time = a.time;
                float yaw = s.yaw + (v ? 2.4f : .6f), d = v ? 46.0f : 125.0f;
                View& c = a.f.view;
                c.cam = s.p + V(sinf(yaw) * d, v ? 7.0f : 52.0f, cosf(yaw) * d);
                c.cam.y = tmax(c.cam.y, a.w->heightAt(c.cam.x, c.cam.z) + 3);
                c.f = norm(s.p + V(0, v ? 5.0f : 6.0f, 0) - c.cam), c.r = norm(cross(c.f, V(0, 1, 0))), c.u = cross(c.r, c.f);
                c.x = c.y = 0, c.w = L.R.W, c.h = L.R.H, c.tx = 1, c.ty = c.tx * c.h / c.w, c.zn = .05f, c.zf = 14000;
                a.g.ear = c.cam;
                Stage st;
                st.v = &c, st.time = a.time;
                a.crowd(1, -1);
                st.war(a.g, 1, -1);
                char n[32];
                snprintf(n, sizeof n, "site%d_%d", i, v);
                L.snap(n);
            }
    } else if (part == 6) { // what hitting looks like: somebody close, far, through the sight, a miss, a kill, a machine
        a.cfg.army = 100, a.cfg.taught = 5, a.job = J_MEDIC;
        a.play(0), run(1, nop), a.g.respawn = 0, a.pick = -1, run(.1f, nop), a.deploy();
        Game& g = a.g;
        const int me = g.me, foe = 100;
        vec3 p = g.f[me].p;
        for (int i = 0; i < 4000; i++) { // flat ground with a free view of 75 m
            p = V(g.R(-700, 700), 0, g.R(-700, 700)), p.y = a.w->heightAt(p.x, p.z);
            const vec3 e = V(p.x, 0, p.z + 75);
            if (a.w->normalAt(p.x, p.z).y > .98f && fabsf(a.w->heightAt(e.x, e.z) - p.y) < 2 && !a.w->solidAt(p.x, p.z, 3) && a.w->clear(p + V(0, 1.2f, 0), V(e.x, a.w->heightAt(e.x, e.z) + .5f, e.z))) break;
        }
        for (int j = 0; j < 7; j++) {
            for (size_t i = 0; i < g.f.size(); i++)
                if ((int)i != me) g.f[i].alive = false, g.f[i].body = 0, g.f[i].wait = 1e9f, g.f[i].ride = -1;
            for (Machine& o : g.m) o.alive = false;
            for (float& t : g.shellT) t = 1e9f;
            g.shot.clear(), g.mark.clear(), g.trail.clear(), g.pop.clear(), g.news.clear();
            const float away = j == 1 || j == 2 ? 70.0f : j == 5 ? 30.0f : 16.0f;
            vec3 at = p + V(0, 0, away);
            at.y = a.w->heightAt(at.x, at.z);
            Fighter& q = g.f[me];
            if (j == 5) { Machine& o = g.m[0]; o = Machine(), o.alive = true, o.crew = 1, o.kind = C_TANK, o.hp = 1900, o.p = o.old = at; }
            else if (j != 3) g.rise(foe, at, PI, J_HEAVY), g.f[foe].safe = 0;
            g.sight = 0, q.ammo[0] = 30, q.reload = 0;
            k.mb[1] = j == 2;
            auto hold = [&](int) {
                q.p = q.old = p, q.v = V(0, 0, 0), q.hp = 100, q.shield = 60;
                const vec3 to = at + V(0, j == 3 ? .1f : j == 6 ? 1.62f : 1.15f, 0) - g.eye(q);
                a.yaw = aimYaw(to), a.pitch = asinf(to.y / len(to));
                if (g.f[foe].alive) g.f[foe].p = g.f[foe].old = at, g.f[foe].v = V(0, 0, 0), g.f[foe].c = Ctl(), g.f[foe].think = 9, g.f[foe].foe = -1, g.f[foe].goal = 0, g.f[foe].yaw = PI;
                if (g.f[foe].alive && j == 4) g.f[foe].shield = 0;
            };
            run(.6f, hold), k.mb[0] = true;
            for (int i = 0; i < 90; i++) { // until something has been struck, a moment later
                run(1.01f / 60, hold);
                if (j == 3 ? i > 22 : j == 4 ? g.killMark > .44f : j == 6 ? g.headMark > .22f && i > 12 : g.mark.size() && g.mark[0].n > (j == 5 ? 3 : 50) && g.mark[0].t < .03f) break;
            }
            char n[32];
            if (j == 0) for (int t = AM_HOLLOW; t < AMMOS; t++) { // the lines and effects of the special ammo
                g.ammoType = t, q.ammo[0] = 30, g.trail.clear();
                run(.3f, [&](int i_) { hold(i_), g.f[foe].hp = 100, g.f[foe].shield = 60; }), snprintf(n, sizeof n, "ammo%d", t), L.snap(n);
                if (t == AM_FIRE) k.mb[0] = false, run(.7f, hold), L.snap("ammo_burning"), k.mb[0] = true;
            }
            g.ammoType = 0;
            snprintf(n, sizeof n, "hit%d", j), L.snap(n);
            LOG("hit%d: %d marks, %.0f damage, %d lines, %d in the air", j, (int)g.mark.size(), g.mark.size() ? g.mark[0].n : 0, (int)g.trail.size(), (int)g.shot.size());
            k.mb[0] = k.mb[1] = false, run(.5f, hold);
        }
    } else if (part == 7) { // the testing range: its panel, then firing at the nearest without it
        a.openRange(), run(1.5f, nop), L.snap("range_feel_old");
        { // every new gun once: in the hand, aimed, fired; a picture of each
            Fighter& q = a.g.f[a.g.me];
            a.rack = true, a.rackArmy = 1, a.grabGun(G_KIT0 + KD_ASSAULT * 3 + 1);
            for (int t = 0; t < TUNES; t++) a.g.lvl[a.g.rangeGun][t] = 3;
            run(1, nop), L.snap("rack");
            a.rack = false, run(.1f, nop), L.snap("feelpage"), a.rack = true, a.panel = false;
            for (int j = 0; j < KINDS; j++) {
                const int id = G_KIT0 + j * 3 + j % 3;
                char n[32];
                a.g.calmDown(), q.p = q.old = a.g.lastAt = a.g.rangeSpot(0, 0), q.v = V(0, 0, 0), a.grabGun(id), a.yaw = a.g.rangeYaw + .29f, a.pitch = 0;
                if (j % 2 && j != KD_BATON) for (int t = 0; t < TUNES; t++) a.g.lvl[id][t] = 5;
                a.g.skinOf[id] = LOOKS; // with each of its special pieces: they may not hide the sight or run through a hand
                run(1, nop), snprintf(n, sizeof n, "k%02d_hip", j), L.snap(n), a.g.skinOf[id]++, run(.1f, nop), snprintf(n, sizeof n, "k%02d_hipb", j), L.snap(n);
                k.mb[1] = true, run(.9f, nop), snprintf(n, sizeof n, "k%02d_aimb", j), L.snap(n), a.g.skinOf[id]--, run(.1f, nop), snprintf(n, sizeof n, "k%02d_aim", j), L.snap(n);
                const float had = q.ammo[0];
                float most = 0;
                k.mb[0] = k.mbHit[0] = true, run(.6f, [&](int) { for (const Mark& e : a.g.mark) most = tmax(most, e.n); }), snprintf(n, sizeof n, "k%02d_fire", j), L.snap(n);
                k.mb[0] = k.mb[1] = false, run(1.2f, [&](int) { for (const Mark& e : a.g.mark) most = tmax(most, e.n); });
                LOG("%-20s %-16s fired %.0f, %.0f damage", KIND[j].name, GUN[id].name, had - q.ammo[0], most);
            }
            a.grabGun(G_KIT0 + KD_ASSAULT * 3), q.ammo[0] = 3, run(.6f, nop), k.next(), k.hit['R'] = true, a.frame(DT, k, L.R.W, L.R.H), run(a.g.reloadOf(q, a.g.rangeGun) * .45f, nop), L.snap("kit_reload"), run(2, nop);
            a.grabGun(G_KIT0 + KD_TUBED * 3), run(.8f, nop), k.next(), k.hit['X'] = true, a.frame(DT, k, L.R.W, L.R.H), run(.1f, nop), LOG("grenade tube: %.1f s until the next, %d in the air", q.tube, (int)(a.g.nade.size() + a.g.shot.size())), run(2, nop);
            for (int t = 0; t < THROWS; t++) {
                char n[32];
                q.nades = 2, a.g.toss = t, a.yaw = a.g.rangeYaw + .29f, a.pitch = .05f, run(1, nop), k.next(), k.hit['G'] = true, a.frame(DT, k, L.R.W, L.R.H), run(t == TH_FLASH ? 2.2f : 2.6f, nop);
                LOG("%s: %d nades, %d clouds, %d traps, blind %.2f", THROW[t].name, (int)a.g.nade.size(), (int)a.g.cloud.size(), (int)a.g.trap.size(), a.g.blind), snprintf(n, sizeof n, "throw%d", t), L.snap(n);
            }
            a.g.toss = 0, run(4, nop);
            LOG("guns on the ground: %d", (int)a.g.drop.size());
            if (a.g.drop.size()) {
                q.p = q.old = a.g.lastAt = a.g.drop[0].p + V(.3f, 0, -.9f), a.pitch = -.7f, a.yaw = 0, run(.2f, nop), L.snap("drop");
                const int want = a.g.drop[0].gun;
                k.next(), k.hit['E'] = k.hit['F'] = true, a.frame(DT, k, L.R.W, L.R.H), run(.1f, nop), LOG("picked up: %s (%s was there)", GUN[a.g.gunOf(q, 0)].name, GUN[want].name);
            }
            a.g.ammoType = 0, a.openRange(), a.rack = true, a.grabGun(G_RIFLE0 + a.cfg.crew), run(1.5f, nop);
        }
        k.cx = 300, k.cy = 300, k.mb[0] = true, run(.4f, nop), k.mb[0] = false, k.cx = k.cy = 0;
        LOG("beside the panel: %.0f shots left of %.0f", a.g.f[a.g.me].ammo[0], a.g.magOf(a.g.f[a.g.me], 0));
        k.next(), k.hit[VK_F1 + FP_STANDARD] = true, a.frame(DT, k, L.R.W, L.R.H);
        k.next(), k.hit[VK_TAB] = true, a.frame(DT, k, L.R.W, L.R.H);
        run(3, nop), a.yaw = a.g.rangeYaw + .29f, k.mb[1] = true, run(.6f, nop), k.mb[0] = true;
        float most = 0;
        run(.5f, [&](int) { for (const Mark& e : a.g.mark) most = tmax(most, e.n); });
        L.snap("range_fire"), k.mb[0] = k.mb[1] = false;
        LOG("range: preset %d (%d is right), %.0f damage done, mouse %s, credits %.0f", a.presetNow(), FP_STANDARD, most, a.captured() ? "held" : "FREE", a.g.credits);
        Fighter& q = a.g.f[a.g.me];
        auto put = [&](float d, float s) { a.g.calmDown(), q.p = q.old = a.g.lastAt = a.g.rangeSpot(d, s), q.v = V(0, 0, 0), q.ground = true, a.yaw = a.g.rangeYaw, a.pitch = 0, run(.5f, nop); };
        const vec3 fw = aimDir(a.g.rangeYaw, 0);
        put(3, -12), a.pitch = -.05f, run(.2f, nop), L.snap("range_walls");
        for (int j = 0; j < HURDLES; j++) { // run at each wall and press jump once
            const float d = HURDLE[j].far_ - HURDLE[j].b[0].d / 2 - 3;
            put(d, -12), k.down['W'] = true;
            const float y0 = q.p.y;
            int began = -1, took = 0;
            float high = 0;
            run(1.5f, [&](int n) {
                const bool near_ = dot(q.p - a.g.rangeSpot(d, -12), fw) > 2.3f;
                k.down[VK_SPACE] = near_ && began < 0, k.hit[VK_SPACE] = near_ && began < 0;
                if (near_ && began < 0) began = n;
                took += a.g.climbT > 0, high = tmax(high, q.p.y - y0);
                if (a.g.climbT > 0 && took == 12) { char s[32]; snprintf(s, sizeof s, "range_climb%d", j), L.snap(s); }
                if (began >= 0 && n > began + 45) k.down['W'] = false;
            });
            k.down['W'] = k.down[VK_SPACE] = false;
            LOG("wall %d: %d ticks of climbing, %.2f m up at most, ended %.1f m past its front and %.2f m up, crouch %.1f", j, took, high, dot(q.p - a.g.rangeSpot(d + 3, -12), fw), q.p.y - a.w->heightAt(q.p.x, q.p.z), q.crouch);
        }
        put(0, 0), k.down['W'] = k.down[VK_SHIFT] = true, run(1, nop);
        const vec3 s0 = q.p;
        int ticks = 0;
        k.down[VK_CONTROL] = true;
        run(2, [&](int n) { ticks += a.g.slideT > 0; if (n == 20) L.snap("range_slide"); if (ticks && a.g.slideT <= 0) k.down['W'] = false; });
        LOG("slide: %d ticks, %.1f m in 2 s", ticks, flat(q.p - s0));
        k.down['W'] = k.down[VK_SHIFT] = k.down[VK_CONTROL] = false, run(.5f, nop);
        auto loaded = [&](float have, int cut) { // ticks until it is full; the butt comes down in between after `cut` ticks
            a.g.calmDown(), q.reload = 0, q.ammo[0] = have, run(.3f, nop), q.ammo[0] = have, q.reload = 0;
            const float full = a.g.magOf(q, 0);
            int n = 0;
            k.next(), k.hit['R'] = true, a.frame(DT, k, L.R.W, L.R.H);
            for (; n < 600 && (q.ammo[0] < full || q.reload > 0); n++) k.next(), k.hit['V'] = n == cut, a.frame(DT, k, L.R.W, L.R.H);
            return n;
        };
        for (int z : { (int)G_RIFLE0, (int)G_SCATTER }) {
            a.g.rangeGun = z;
            const float full = a.g.magOf(q, 0);
            const int e = loaded(0, -1), t = loaded(full - 2, -1), c = loaded(0, (int)(e * .7f));
            LOG("%s: %d ticks from empty, %d with shots left, %d from empty with a stab at 7 tenths", GUN[z].name, e, t, c);
        }
        a.g.rangeShoot = true;
        int fell = 0, back = 0;
        bool up = true;
        run(40, [&](int) { const bool now = a.alive(); fell += up && !now, back += now && !up, up = now; });
        LOG("standing still and shot at for 40 s: fell %d times, came back %d times", fell, back);
    } else if (part == 8) { // the first mission from its start to its end, played with the keys; only the walks inside the base are skipped
        a.leaveFor(a.cfg.crew, 1), run(.5f, nop);
        Game& g = a.g;
        const int me = g.me, crew = a.cfg.crew, had = a.cfg.credits;
        int step = -2;
        float since = 0, t = 0;
        LOG("mission: map %s, base %s", MAPDEF[a.w->map].name, a.w->site[a.tutorSite].name);
        for (; t < 900 && g.tutor >= 0; t += DT) {
            if (g.tutor != step) {
                char n[32];
                step = g.tutor, since = 0, snprintf(n, sizeof n, "tutor%d", step);
                LOG("mission: step %d begins at %.0f s", step, t);
                k.next(), a.frame(DT, k, L.R.W, L.R.H), L.snap(n);
            }
            Fighter& q = g.f[me];
            const Site& s = a.w->site[a.tutorSite];
            auto jumpTo = [&](vec3 p) { q.p = q.old = p, q.v = V(0, 0, 0); };
            k.next(), k.down['W'] = k.mb[0] = false;
            since += DT;
            const int tick = (int)(since * 60), use = a.cfg.key[KB_USE];
            if (q.alive) q.hp = g.hpMax(q);
            else if (tick % 60 == 5 && a.deploying() && !a.dying()) a.pick = g.spawnsAt(crew, a.tutorSite) ? a.tutorSite : a.w->bases + crew, g.respawn = 0, a.deploy(), LOG("mission: back into it at %.0f s", t);
            if (step == 5 && tick % (60 * 20) == 30) {
                LOG("mission: store %.0f, at the landing %.0f", g.hold[a.tutorSite].store, g.hold[a.w->bases + crew].store);
                for (const Machine& o : g.m) if (o.alive && o.crew == crew && o.back_ == BK_SUPPLY) LOG("    supply truck run %d, %.0f m from the base, %.0f from its dock, %.1f m/s, hp %.0f, stuck %.1f, driver %d", o.run, flat(o.p - s.p), flat(o.p - s.dock), flat(o.v), o.hp, o.stuck, o.driver);
            }
            if (step == 0 && a.tutorRide >= 0 && since > 1) {
                const Machine& o = g.m[a.tutorRide];
                if (tick % 60 == 1) { vec3 p; if (g.beside(o, p)) jumpTo(mix(p, o.p, .3f)); }
                if (tick % 60 == 30) k.hit[use] = true;
            } else if (step == 1 && q.ride >= 0) a.yaw = aimYaw(a.w->toward(g.m[q.ride].p, s.beacon0) - g.m[q.ride].p), k.down['W'] = true, g.m[q.ride].hp = CRAFT[C_TRUCK].hp;
            else if (step == 2) {
                if (q.ride >= 0) { if (tick % 60 == 30) k.hit[use] = true; }
                else if (flat(q.p - s.power) > 1.5f) jumpTo(s.power);
            } else if (step == 3 || step == 4) {
                if (q.ride < 0 && tick % (60 * 20) == 1) jumpTo(a.w->beacon[s.beacon0 + (tick / (60 * 20)) % tmax(1, s.beacons)] + V(1.5f, .1f, 0));
            } else if (step == 6 && a.tutorRide >= 0 && since > 1) {
                if (tick % 60 == 1) { vec3 p; if (g.beside(g.m[a.tutorRide], p)) jumpTo(mix(p, g.m[a.tutorRide].p, .3f)); }
                if (tick % 60 == 30) k.hit[use] = true;
            } else if (step == 7 && a.tutorRide >= 0 && q.ride >= 0) {
                Machine& o = g.m[q.ride];
                o.hp = CRAFT[C_TANK].hp;
                const vec3 d = g.m[a.tutorRide].p + V(0, 1.5f, 0) - g.eye(q);
                a.yaw = aimYaw(d), a.pitch = atan2f(d.y, flat(d)) + .004f * (tick / 120 % 8), k.mb[0] = true;
            }
            a.frame(DT, k, L.R.W, L.R.H);
            if (step == 8 && since > 6 && since < 6.02f) L.snap("tutor_end");
        }
        LOG("mission: over after %.0f s at step %d, taught %d (5 is right), %d credits more, back at the title: %d", t, step, a.cfg.taught, a.cfg.credits - had, g.me < 0);
        if (g.tutor >= 0) LOG("MISSION NEVER ENDED"), g_validationErrors++;
    } else if (part == 9) { // all ten maps, each in two kinds of weather and at two hours
        static const struct { int w; float h; } SKY[MAPS][2] = { { { W_RIPPLES, 18.2f }, { W_DUST, 13 } }, { { W_RAIN, 11 }, { W_FOG, 6.8f } }, { { W_SNOW, 10 }, { W_WISPS, 23 } }, { { W_CLEAR, 12 }, { W_CLEAR, 1 } }, { { W_PUFFS, 9 }, { W_STORM, 20.5f } },
            { { W_BLIZZARD, 14 }, { W_PUFFS, 7 } }, { { W_ASH, 13 }, { W_WISPS, 19 } }, { { W_PUFFS, 16 }, { W_BLANKET, 12 } }, { { W_PUFFS, 13 }, { W_CLEAR, 18.6f } }, { { W_ASH, 22 }, { W_RIPPLES, 11 } } };
        a.cfg.army = 600;
        for (int m = 0; m < MAPS; m++) {
            a.leaveFor(m), run(.5f, nop);
            LOG("map %d %s: %d sites, bases held %d %d %d", m, MAPDEF[a.w->map].name, a.w->sites, a.g.owned(0), a.g.owned(1), a.g.owned(2));
            for (int v = 0; v < 2; v++) {
                a.g.weather = SKY[m][v].w, a.g.dayClock = SKY[m][v].h * 60, run(12, nop);
                const Site& s = a.w->site[v ? 3 : 0];
                View& c = a.f.view;
                a.f.ui.clear(), c.clear(), a.f.time = a.time;
                const float yaw = s.yaw + (v ? 2.1f : .5f), d = v ? 90.0f : 190.0f;
                c.cam = s.p + V(sinf(yaw) * d, v ? 6.0f : 45.0f, cosf(yaw) * d), c.cam.y = tmax(c.cam.y, a.w->heightAt(c.cam.x, c.cam.z) + 2.2f);
                c.f = norm(s.p + V(0, v ? 9.0f : 20.0f, 0) - c.cam), c.r = norm(cross(c.f, V(0, 1, 0))), c.u = cross(c.r, c.f);
                c.x = c.y = 0, c.w = L.R.W, c.h = L.R.H, c.tx = 1, c.ty = c.tx * c.h / c.w, c.zn = .05f, c.zf = 14000, a.g.ear = c.cam;
                Stage st;
                st.v = &c, st.time = a.time, a.crowd(1, -1), st.war(a.g, 1, -1);
                char n[32];
                snprintf(n, sizeof n, "map%d_%d", m, v), L.snap(n);
            }
            a.g.weather = -1;
        }
    } else if (part == 11) { // a whole battle of 9,000 on THE ASCENT as the map sees it, everybody shown
        a.cfg.army = 3000, a.leaveFor(MAP_CORE), run(.5f, nop);
        const int AT[3] = { 2, 5, 30 }; // the last one is the moment somebody wins
        int t = 0;
        for (int j = 0; j < 3; j++) {
            for (; t < AT[j] * 3600 && a.g.winner < 0; t++) a.g.step(Ctl());
            run(.2f, nop);
            auto& u = a.u;
            a.f.ui.clear(), u.rect(0, 0, u.W, u.H, { .02f, .035f, .045f, 1 });
            const float S = u.H - 60, tx = S + 90;
            a.mapAll = true, a.pick = -1, a.drawMap(30, 30, S, true), a.mapAll = false;
            char b[64];
            u.text(T_TITLE, tx, 40, "THE ASCENT", INK), snprintf(b, sizeof b, "%d minutes in", t / 3600), u.text(T_HEAD, tx, 124, b, GOLD);
            float yy = 210;
            for (int c = 0; c < CREWS; c++, yy += 170) {
                int men = 0, mach = 0;
                for (const Fighter& q : a.g.f) men += q.alive && q.crew == c;
                for (const Machine& m : a.g.m) mach += m.alive && m.crew == c;
                u.text(T_HEAD, tx, yy, CREW[c], rgba(CREWCOL[c]));
                snprintf(b, sizeof b, "%d bases", a.g.owned(c)), u.text(T_TEXT, tx, yy + 46, b, INK);
                snprintf(b, sizeof b, "%d fighters alive", men), u.text(T_TEXT, tx, yy + 78, b, INK);
                snprintf(b, sizeof b, "%d vehicles", mach), u.text(T_TEXT, tx, yy + 110, b, INK);
                int way[7] = {}, at[SITES] = {};
                for (const Fighter& q : a.g.f) if (q.alive && q.crew == c && q.goal >= 0) way[q.route]++, at[a.w->beaconSite[q.goal]]++;
                std::string go;
                for (int i = 0; i < a.w->bases; i++) if (at[i] > 20) go += a.w->site[i].name, go += " " + std::to_string(at[i]) + ", ";
                LOG("  straight in %d, by the flanks %d %d %d %d %d %d; to %s", way[0], way[1], way[2], way[3], way[4], way[5], way[6], go.c_str());
                LOG("map at %d min: %s %d bases, %d alive, %d vehicles, winner %d", t / 3600, CREW[c], a.g.owned(c), men, mach, a.g.winner);
            }
            char n[32];
            snprintf(n, sizeof n, "battlemap%d", j), L.snap(n);
        }
    } else if (part == 12) { // how somebody falls: five ways to die in a row, film of it, then a blast, a tank and a wall; and whether the bones hold together
        a.cfg.army = 100, a.cfg.taught = 5, a.play(0), run(1, nop);
        Game& g = a.g;
        g.weather = W_CLEAR, g.dayClock = 11 * 60;
        auto clear = [&] {
            for (Fighter& q : g.f) q.alive = false, q.body = 0, q.wait = 1e9f, q.ride = -1;
            for (Machine& o : g.m) o = Machine(), o.back = -1e9f;
            for (float& t : g.shellT) t = 1e9f;
            g.shot.clear(), g.sup.clear(), g.nade.clear(), g.bits.clear(), g.respawn = 1e9f;
        };
        clear();
        vec3 p = V(0, 0, 0);
        for (int i = 0; i < 20000; i++) {
            p = V(g.R(-900, 900), 0, g.R(-900, 900)), p.y = a.w->heightAt(p.x, p.z);
            if (a.w->normalAt(p.x, p.z).y > .995f && !a.w->solidAt(p.x, p.z, 12)) break;
        }
        vec3 cam = V(0, 0, 0), look = V(0, 0, 0);
        auto shoot = [&](const char* n) {
            View& c = a.f.view;
            a.f.ui.clear(), c.clear(), a.f.time = a.time, a.acc = 0;
            c.cam = cam, c.f = norm(look - cam), c.r = norm(cross(c.f, V(0, 1, 0))), c.u = cross(c.r, c.f);
            c.x = c.y = 0, c.w = L.R.W, c.h = L.R.H, c.tx = .8f, c.ty = c.tx * c.h / c.w, c.zn = .05f, c.zf = 14000;
            Stage st;
            st.v = &c, st.time = a.time, a.crowd(1, -1), st.war(g, 1, -1), L.snap(n);
        };
        auto state = [&](const char* when) { // stretched bones, points under the ground or in a wall, who still moves
            float stretch = 0, deep = 0;
            int in = 0, awake = 0, n = 0;
            for (const Game::Doll& d : g.doll) {
                if (d.who < 0) continue;
                n++, awake += !d.still;
                if (d.still) { // does it lie on something
                    int on = 0;
                    for (int k = 0; k < Game::DOLLS; k++) on += d.p[k].y - Game::dollRad(k) - a.w->floorAt(d.p[k], .1f, .1f) < .03f;
                    if (on < 8) LOG("    body %d rests on %d points only", d.who, on);
                }
                for (const Game::Tie& t : Game::ties()) if (t.lo == t.hi) stretch = tmax(stretch, fabsf(len(d.p[t.a] - d.p[t.b]) - t.lo));
                for (int k = 0; k < Game::DOLLS; k++) {
                    deep = tmax(deep, a.w->heightAt(d.p[k].x, d.p[k].z) - d.p[k].y);
                    for (int id : a.w->cell(d.p[k].x, d.p[k].z)) in += World::inside(a.w->box[id], d.p[k], -.03f);
                }
            }
            LOG("%-22s %d bodies, %d moving, bones off by %.3f m, %.3f m under the ground, %d points in walls", when, n, awake, stretch, deep, in);
        };
        auto steps = [&](int n) { for (int i = 0; i < n; i++) g.ear = cam, g.step(Ctl()); };
        for (int i = 0; i < 6; i++) {
            const int who = 100 * (1 + i % 2) + 5 + i;
            static const int JOB[6] = { J_RIFLE, J_HEAVY, J_MEDIC, J_RECON, J_ENGI, J_JUMP };
            vec3 at = p + V((i - 2.5f) * 1.7f, 0, 0);
            at.y = a.w->heightAt(at.x, at.z);
            g.rise(who, at, PI, JOB[i]);
            Fighter& q = g.f[who];
            q.safe = 0, q.shield = 0, q.hp = 5, q.ground = true;
            if (i == 1) q.v = V(-6, 0, -2), q.pace = 6.4f, q.stride = 1;
            if (i == 4) q.crouch = 1;
        }
        cam = p + V(1.5f, 1.9f, -8.5f), look = p + V(0, .6f, 0), g.ear = cam;
        const vec3 from = p + V(0, 1.4f, -20);
        g.gore = false;
        g.wound(105, 30, -1, G_RIFLE0, from), g.f[105].push = V(0, 0, 0);
        g.wound(206, 30, 3, G_RIFLE0, from), g.wound(107, 130, 3, G_LONG, from, true), g.wound(208, 90, 3, G_SCATTER, from + V(-25, 0, 20)), g.wound(109, 30, 3, G_RIFLE0, from), g.wound(210, 110, 3, G_LONG, p + V(4, 1, 20));
        static const int AT[6] = { 8, 20, 36, 60, 110, 300 };
        for (int j = 0, t = 0; j < 6; j++) {
            steps(AT[j] - t), t = AT[j];
            char n[32];
            snprintf(n, sizeof n, "fall%d", j), shoot(n), state(n);
        }
        auto close_ = [&](const char* what) {
            for (int j = 0; j < (int)g.doll.size() && j < 6; j++) {
                if (g.doll[j].who < 0) continue;
                char n[32];
                look = g.doll[j].p[0], cam = look + V(sinf(j * 1.2f + 2.6f) * 2.1f, 1.3f, cosf(j * 1.2f + 2.6f) * 2.1f), snprintf(n, sizeof n, "%s%d", what, j), shoot(n);
            }
            cam = p + V(1.5f, 1.9f, -8.5f), look = p + V(0, .6f, 0);
        };
        for (Fighter& q : g.f) q.wait = 1e9f, q.body = q.body > 0 ? 60.0f : 0;
        close_("lie");
        g.boom(p + V(-1, .2f, .4f), 1), g.blast(p + V(-1, .2f, .4f), 6, 90, -1, 0, G_NADE), cam = p + V(1, 3.2f, -13), look = p + V(-1, .6f, 0), steps(18), shoot("fall_blast"), state("blast"), steps(400), shoot("fall_after"), state("after the blast");
        { // a tank drives through them
            Machine& o = g.m[0];
            o = Machine(), o.alive = true, o.kind = C_TANK, o.hp = 1900, o.p = o.old = p + V(-7, .1f, 0), o.yaw = o.oldYaw = o.tyaw = PI / 2;
            for (int i = 0; i < 90; i++) o.p.x += .1f, o.v = V(6, 0, 0), g.ear = cam, g.tick++, g.dolls();
            shoot("fall_tank"), state("tank"), o.alive = false;
        }
        for (int s = 0; s < 2; s++) { // at a base: between walls, on steps, off a roof
            clear(), g.doll.clear();
            const Site& S = a.w->site[s ? 3 : 1];
            int n = 0;
            for (int i = 0; i < 4000 && n < 24; i++) {
                vec3 at = S.p + V(g.R(-28, 28), g.R(0, 9), g.R(-28, 28));
                at.y = a.w->floorAt(at, .36f);
                vec3 o = at;
                if (a.w->shove(o, .36f, 1.8f) || !a.w->solidAt(at.x, at.z, 1.5f)) continue;
                const int who = 100 + n++;
                g.rise(who, at, g.R(-PI, PI), n % 10), g.f[who].safe = g.f[who].shield = 0, g.f[who].hp = 5;
                const vec3 hit_ = at + V(g.R(-9, 9), 1.2f, g.R(-9, 9));
                cam = at + V(6, 4, 6), g.ear = cam, g.wound(who, 120, who < 200 ? 3 : 103, G_LONG, hit_);
            }
            for (Fighter& q : g.f) q.wait = 1e9f, q.body = q.body > 0 ? 60.0f : 0;
            steps(30), state("base, falling"), steps(480), state("base, at rest");
            for (int j = 0, k = 0; k < 3 && j < (int)g.doll.size(); j += 5) {
                const Game::Doll& d = g.doll[j];
                if (d.who < 0) continue;
                const float y = j * 1.3f;
                look = d.p[0], cam = look + V(sinf(y) * 3.6f, 1.9f, cosf(y) * 3.6f);
                const float t = a.w->cast(look + V(0, .4f, 0), cam - look);
                cam = look + V(0, .4f, 0) + (cam - look) * tmax(.25f, t - .08f);
                char m[32];
                snprintf(m, sizeof m, "fall_base%d_%d", s, k++), shoot(m);
            }
            const double t0 = nowMs();
            for (Game::Doll& d : g.doll) d.still = false, d.t = 0;
            for (int i = 0; i < 20; i++) { for (Game::Doll& d : g.doll) d.still = false, d.calm = 0; g.dolls(); }
            LOG("  %.3f ms a tick for %d moving bodies", (nowMs() - t0) / 20, (int)g.doll.size());
        }
    } else if (part == 13) { // light in the dark: flashlight, muzzles, explosions, headlights. At night, in a storm, and once by day
        a.cfg.army = 1500, a.cfg.taught = 5, a.play(0);
        Game& g = a.g;
        static const struct { int w; float h; const char* n; } AT[3] = { { W_CLEAR, 23.5f, "night" }, { W_STORM, 20.6f, "storm" }, { W_CLEAR, 12, "noon" } };
        g.weather = W_CLEAR, g.dayClock = 23 * 60, run(25, nop);
        for (const auto& e : AT) {
            auto shot = [&](const char* what) { char n[40]; snprintf(n, sizeof n, "light_%s_%s", e.n, what), L.snap(n), LOG("light %s %s: dark %.2f, %d lamps, %d flares", e.n, what, g.dark(), (int)a.f.view.lights.size(), (int)g.flare.size()); };
            g.weather = e.w, g.dayClock = e.h * 60, a.torch = a.torchKnown = false;
            if (a.alive()) g.die(g.me, -1, -1, false);
            g.respawn = 0, a.pick = -1, a.job = J_RIFLE, run(.1f, nop), a.deploy();
            Fighter& q = g.f[g.me];
            auto live = [&](int) { q.hp = 100, q.shield = 60; };
            const int b = a.w->site[g.aim_[q.crew][0]].beacon0;
            for (int n = 0; n < 400 && flat(q.p - a.w->beacon[b]) > 48; n++) q.p = a.w->toward(q.p, b, 1);
            q.p.y = a.w->heightAt(q.p.x, q.p.z), q.old = q.p, a.yaw = aimYaw(a.w->beacon[b] - q.p), a.pitch = -.03f;
            run(.8f, live), shot("off");
            k.next(), k.hit[a.cfg.key[KB_TORCH]] = true, a.frame(DT, k, L.R.W, L.R.H), run(.3f, live), shot("torch");
            a.torch = false, k.mb[0] = true, run(.25f, live);
            for (int i = 0; i < 30 && a.held.flash <= 0; i++) run(.017f, live);
            shot("muzzle"), k.mb[0] = false, run(.4f, live);
            const vec3 d = aimDir(a.yaw, 0), at = q.p + d * 16.0f;
            g.boom(V(at.x, a.w->heightAt(at.x, at.z) + .3f, at.z), 1.2f), run(.05f, live), shot("boom"), run(.15f, live), shot("boom_later"), run(.8f, live);
            for (int i = 0; i < 5; i++) { const vec3 z = q.p + aimDir(a.yaw - .3f + .15f * i, 0) * 13.0f; g.flareUp(V(z.x, a.w->heightAt(z.x, z.z) + .3f, z.z), 7.5f, V(1, .66f, .30f) * 4, .16f); } // five explosive rounds strike
            run(.04f, live), shot("rounds");
            if (e.w == W_STORM) continue;
            for (int kind : { (int)C_TANK, (int)C_SHIP }) { // and what you drive
                int j = 0;
                while (j < (int)g.m.size() && g.m[j].alive) j++;
                if (j >= (int)g.m.size()) break;
                Machine& o = g.m[j];
                o = Machine(), o.alive = true, o.kind = kind, o.crew = o.make = q.crew, o.driver = -1, o.p = o.old = q.p + V(0, kind == C_SHIP ? 26.0f : .3f, 0), o.yaw = o.oldYaw = o.tyaw = a.yaw, o.hp = g.hpOf(o);
                const bool got = g.climbIn(g.me, j);
                a.camD = 0, a.torch = true, run(.7f, live), LOG("seat %d in %s: %d", q.chair, craftName(kind, o.make), got), shot(kind == C_TANK ? "tank" : "ship");
                if (q.ride >= 0) g.leave(g.me);
                o.alive = false, a.torch = false;
            }
        }
    } else if (part == 10) { // the map in the middle, from several places
        a.cfg.army = 1500, a.leaveFor(MAP_CORE), run(.5f, nop);
        static const struct { int w; float h, yaw, d, up, look, wide; } AT[6] = { { W_PUFFS, 16.5f, .5f, 1500, 70, 420, 1.0f }, { W_WISPS, 18.3f, 1.05f, 260, 30, 60, 1.1f }, { W_PUFFS, 10, .52f, 75, 3, 22, 1.1f },
            { W_CLEAR, 12, .2f, 60, 3, 330, 1.25f }, { W_RIPPLES, 17, 2.3f, 420, 190, 20, 1.0f }, { W_CLEAR, 18.7f, 3.8f, 700, 25, 190, 1.0f } };
        a.g.weather = AT[0].w, a.g.dayClock = AT[0].h * 60, run(75, nop);
        for (int j = 0; j < 6; j++) {
            a.g.weather = AT[j].w, a.g.dayClock = AT[j].h * 60, run(14, nop);
            const vec3 p = a.w->site[0].p;
            View& c = a.f.view;
            a.f.ui.clear(), c.clear(), a.f.time = a.time;
            c.cam = p + V(sinf(AT[j].yaw) * AT[j].d, AT[j].up, cosf(AT[j].yaw) * AT[j].d), c.cam.y = tmax(c.cam.y, a.w->heightAt(c.cam.x, c.cam.z) + 2.2f);
            c.f = norm(p + V(0, AT[j].look, 0) - c.cam), c.r = norm(cross(c.f, V(0, 1, 0))), c.u = cross(c.r, c.f);
            c.x = c.y = 0, c.w = L.R.W, c.h = L.R.H, c.tx = AT[j].wide, c.ty = c.tx * c.h / c.w, c.zn = .05f, c.zf = 14000, a.g.ear = c.cam;
            Stage st;
            st.v = &c, st.time = a.time, a.crowd(1, -1), st.war(a.g, 1, -1);
            char n[32];
            snprintf(n, sizeof n, "core%d", j), L.snap(n);
        }
    } else { // speed: how long a crowded picture takes
        if (part == 5) a.cfg.army = 10000; // the same with a bigger war
        a.play(2);
        run(30, nop);
        for (int j = 0; j < 2; j++) { // from above the deck, then in the thick of it
        if (j) {
            a.pick = -1, run(.1f, nop), a.deploy();
            Fighter& q = a.g.f[a.g.me];
            int b = a.w->site[a.g.aim_[q.crew][0]].beacon0;
            for (int n = 0; n < 400 && flat(q.p - a.w->beacon[b]) > 60; n++) q.p = a.w->toward(q.p, b, 1);
            q.p.y = a.w->heightAt(q.p.x, q.p.z), q.old = q.p, a.yaw = aimYaw(a.w->beacon[b] - q.p), a.pitch = 0;
            run(.5f, [&](int) { q.hp = 100, q.shield = 60; });
        }
        double t = nowMs(), sim = 0;
        for (int i = 0; i < 120; i++) {
            if (j) a.g.f[a.g.me].hp = 100;
            double s = nowMs();
            k.next(), a.frame(DT, k, L.R.W, L.R.H);
            sim += nowMs() - s;
            L.R.draw(a.f);
        }
        LOG("speed: %.2f ms a frame, %.2f of it on the processor before drawing", (nowMs() - t) / 120, sim / 120);
        L.snap(j ? "speed1" : "speed0");
        }
    }
    LOG("shots %d done, %d validation errors", part, g_validationErrors);
    return g_validationErrors ? 4 : 0;
}
// "perf": pictures as fast as they come, without the checking layer, while the war runs in real time: what a player without vsync gets.
// The same three places each time: over the front, on foot in the crowd, and looking across the basin
static int testPerf(int W, int H) {
    static Lab L;
    L.open(W, H, true, false);
    App& a = L.a;
    Renderer& R = L.R;
    Keys k;
    a.title();
    a.play(2);
    for (int i = 0; i < 60 * 60; i++) a.g.step(Ctl());
    R.openTiming();
    static const char* const WHERE[3] = { "over the front", "in the crowd", "across the basin" };
    for (int j = 0; j < 3; j++) {
        Fighter& q = a.g.f[a.g.me];
        if (j == 1) {
            a.pick = -1, a.g.respawn = 0, k.next(), a.frame(DT, k, W, H), a.deploy();
            int b = a.w->site[a.g.aim_[q.crew][0]].beacon0;
            for (int n = 0; n < 400 && flat(q.p - a.w->beacon[b]) > 60; n++) q.p = a.w->toward(q.p, b, 1);
            q.p.y = a.w->heightAt(q.p.x, q.p.z), q.old = q.p, a.yaw = aimYaw(a.w->beacon[b] - q.p), a.pitch = 0;
        } else if (j == 2) {
            int b = a.w->site[a.g.aim_[q.crew][0]].beacon0;
            vec3 to = a.w->beacon[b], away = norm(V(q.p.x - to.x, 0, q.p.z - to.z));
            q.p = to + away * 170.0f, q.p.y = a.w->heightAt(q.p.x, q.p.z), q.old = q.p, a.yaw = aimYaw(to - q.p), a.pitch = .02f;
        }
        const vec3 stay = q.p;
        for (int warm = 0; warm < 2; warm++) {
            for (double& c : a.cost) c = 0;
            for (double& c : R.spent) c = 0;
            for (double& c : R.hand) c = 0;
            for (auto& c : R.part) c.clear();
            R.each.clear(), R.whole = 0, R.counted = 0, a.ticks = 0;
            std::vector<double> all;
            double draw = 0, t0 = clockMs(), last = t0;
            float dt = .004f;
            while (last - t0 < (warm ? 5000 : 1000)) {
                if (j) q.hp = 100, q.shield = 60, q.p = stay, q.v = V(0, 0, 0);
                k.next(), a.frame(clampf(dt, .0001f, .1f), k, W, H), a.g.cue.clear();
                double d = clockMs();
                a.draw();
                double e = clockMs();
                draw += e - d, all.push_back(e - last), dt = (float)((e - last) / 1000), last = e;
            }
            if (!warm) continue;
            const double n = (double)all.size(), g_ = tmax(1, R.counted);
            double sum = 0;
            for (double x : all) sum += x;
            std::sort(all.begin(), all.end());
            LOG("%-16s %4.0f fps, slowest hundredth %.2f ms, %.2f ms a frame", WHERE[j], 1000 * n / sum, all[(size_t)(n * .99)], sum / n);
            std::sort(R.each.begin(), R.each.end());
            auto at = [](const std::vector<double>& v, double k) { return v.empty() ? 0 : v[(size_t)((v.size() - 1) * k)]; };
            LOG("    a frame: fastest tenth %.2f ms, middle %.2f; the card on one frame: fastest tenth %.2f, middle %.2f, nine of ten under %.2f (other programs on the card get in between)", at(all, .1), at(all, .5), at(R.each, .1), at(R.each, .5), at(R.each, .9));
            LOG("    processor: %.2f a tick of the war (%.0f a second), a frame: %.2f posing, %.2f interface, %.2f drawing (%.2f waiting for the card, %.2f writing, %.2f handing over)", a.cost[0] / tmax(1, a.ticks), a.ticks * 1000 / sum, a.cost[1] / n, a.cost[2] / n, draw / n, R.hand[0] / n, R.hand[1] / n, R.hand[2] / n);
            LOG("    card: %.2f = shadow %.2f, models %.2f, land %.2f, sky %.2f, sparks %.2f, mips %.2f, tone %.2f, smooth %.2f, interface %.2f", R.whole / g_, R.spent[0] / g_, R.spent[1] / g_, R.spent[2] / g_, R.spent[3] / g_, R.spent[4] / g_, R.spent[5] / g_, R.spent[6] / g_, R.spent[7] / g_, R.spent[8] / g_);
            double own[Renderer::Q_PARTS], sumOwn = 0; // the middle frame of each part: a turn another program takes on the card does not count
            for (int i = 0; i < Renderer::Q_PARTS; i++) std::sort(R.part[i].begin(), R.part[i].end()), own[i] = at(R.part[i], .5), sumOwn += own[i];
            LOG("    card, undisturbed: %.2f = %.2f + %.2f + %.2f + %.2f + %.2f + %.2f + %.2f + %.2f + %.2f", sumOwn, own[0], own[1], own[2], own[3], own[4], own[5], own[6], own[7], own[8]);
            const View& v = a.f.view;
            size_t men[3] = {}, tris[3] = {}, parts = 0;
            for (int l = 0; l < 3; l++)
                for (int m = 0; m < M_COUNT; m++) {
                    if (m <= M_SOLDIER2) men[l] += v.lod[l][m].size();
                    tris[l] += v.lod[l][m].size() * R.range[l][m].count / 3, parts += v.lod[l][m].size();
                }
            LOG("    close by: %d + %d + %d fighters, %d pieces, %d + %d + %d thousand triangles; %d sparks, %d marks", (int)men[0], (int)men[1], (int)men[2], (int)parts, (int)(tris[0] / 1000), (int)(tris[1] / 1000), (int)(tris[2] / 1000), (int)v.fx.size() / 6, (int)a.f.ui.size() / 6);
            { // the same picture again and again, so the card never runs dry: how much it can do
                for (auto& c : R.part) c.clear();
                R.each.clear(), all.clear();
                for (double b0 = clockMs(), l0 = b0; l0 - b0 < 2000;) {
                    a.draw();
                    double e = clockMs();
                    all.push_back(e - l0), l0 = e;
                }
                std::sort(all.begin(), all.end()), std::sort(R.each.begin(), R.each.end());
                LOG("    only drawing: fastest tenth %.2f ms, middle %.2f; the card on one: fastest tenth %.2f, middle %.2f", at(all, .1), at(all, .5), at(R.each, .1), at(R.each, .5));
                for (int i = 0; i < Renderer::Q_PARTS; i++) std::sort(R.part[i].begin(), R.part[i].end()), own[i] = at(R.part[i], .3);
                LOG("    its passes: %.2f + %.2f + %.2f + %.2f + %.2f + %.2f + %.2f + %.2f + %.2f", own[0], own[1], own[2], own[3], own[4], own[5], own[6], own[7], own[8]);
            }
            char s[32];
            snprintf(s, sizeof s, "perf%d", j);
            L.snap(s);
        }
    }
    { // the same with next to nothing in the picture: what is left is not the game's doing
        a.f.view.clear(), a.f.ui.clear(), a.f.men = 0, a.f.map = 0, a.f.shape = 3, R.each.clear();
        std::vector<double> all;
        for (double t0 = clockMs(), last = t0; last - t0 < 3000;) {
            a.draw();
            double e = clockMs();
            all.push_back(e - last), last = e;
        }
        std::sort(all.begin(), all.end()), std::sort(R.each.begin(), R.each.end());
        LOG("empty frames      fastest tenth %.2f ms, middle %.2f, nine of ten under %.2f; the card on one: %.2f, %.2f, %.2f", all[all.size() / 10], all[all.size() / 2], all[all.size() * 9 / 10], R.each[R.each.size() / 10], R.each[R.each.size() / 2], R.each[R.each.size() * 9 / 10]);
    }
    return 0;
}
// vehicles: do shots end where the drawn triangles are, can nobody walk through them, and does everybody end up in a seat of their own?
template <class C, class E, class S> static void testHulls(World& w, Game& g, vec3 at, C check, E empty, S stand) {
    static models::Builder mb;
    double t0 = nowMs();
    models::all(mb);
    const double t1 = nowMs();
    makeShapes(mb);
    LOG("models in %.0f ms, their shapes in %.0f ms", t1 - t0, nowMs() - t1);
    const int me = g.me;
    char s[96];
    for (int kind : { 0, 1, 2, 3, 4, 5, 6, 7, 8, (int)C_GIANT, C_GIANT + 1, C_GIANT + 4, C_GIANT + 6 }) {
        Machine o;
        const bool big = isGiant(kind);
        o.alive = true, o.kind = kind, o.crew = o.make = big ? giantArmy(kind) : 1, o.hp = 1000, o.p = at + V(0, isAir(kind) ? 40.0f : 0, 0), o.yaw = .7f, o.aim = at + V(90, 10, 40);
        if (big) g.fit(o);
        else o.pitch = .2f, o.roll = -.15f, o.tyaw = 1.6f, o.tpitch = .1f, o.gyaw = 2.2f, o.steer = .3f;
        static std::vector<Inst> parts[M_COUNT];
        for (auto& p : parts) p.clear();
        Stage st;
        st.list = parts, st.w = &w, st.time = 0, g.tick = 0;
        st.machine(o, o.p, o.yaw);
        std::vector<vec3> tri;
        for (int m = 0; m < M_COUNT; m++) {
            if (m == M_ROTOR) continue;
            for (const Inst& i : parts[m])
                for (u32 n = mb.range[m].first; n < mb.range[m].first + mb.range[m].count; n++) {
                    const float *p = mb.v[n].p, *r = i.r;
                    tri.push_back(V(r[0] * p[0] + r[4] * p[1] + r[8] * p[2] + r[3], r[1] * p[0] + r[5] * p[1] + r[9] * p[2] + r[7], r[2] * p[0] + r[6] * p[1] + r[10] * p[2] + r[11]));
                }
        }
        vec3 lo = V(1e9f, 1e9f, 1e9f), hi = lo * -1.0f;
        const Xf x = Game::frameOf(o);
        for (vec3 p : tri) { const vec3 l = Game::toHull(x, p); for (int k = 0; k < 3; k++) (&lo.x)[k] = tmin((&lo.x)[k], (&l.x)[k]), (&hi.x)[k] = tmax((&hi.x)[k], (&l.x)[k]); }
        const Craft& K = CRAFT[kind];
        LOG("  %s: model %.2f..%.2f, %.2f..%.2f, %.2f..%.2f; block %.2f, %.2f..%.2f, %.2f", K.name[o.make][0] ? K.name[o.make] : K.name[0], lo.x, hi.x, lo.y, hi.y, lo.z, hi.z, K.half.x, K.mid - K.half.y, K.mid + K.half.y, K.half.z);
        int wrong = 0, hits = 0, old = 0;
        const int rays = big ? 60 : 200;
        for (int i = 0; i < rays; i++) { // from all around at some place in or near it
            const vec3 to = mul(x, V(g.R(lo.x, hi.x), g.R(lo.y, hi.y), g.R(lo.z, hi.z))), d = norm(V(g.R(-1, 1), g.R(-.3f, .6f), g.R(-1, 1))) * (big ? 120.0f : 30.0f), from = to - d * .5f;
            float real = 1, got = 1, box = 1;
            for (size_t n = 0; n + 2 < tri.size(); n += 3) {
                const vec3 e1 = tri[n + 1] - tri[n], e2 = tri[n + 2] - tri[n], h = cross(d, e2);
                const float det = dot(e1, h);
                if (fabsf(det) < 1e-9f) continue;
                const vec3 q = from - tri[n], z = cross(q, e1);
                const float u = dot(q, h) / det, v = dot(d, z) / det, t = dot(e2, z) / det;
                if (u >= 0 && v >= 0 && u + v <= 1 && t > 0 && t < real) real = t;
            }
            g.hitCraft(o, from, d, got);
            vec3 no;
            World::hitBox({ o.p + V(0, K.mid, 0), K.half, o.yaw, cosf(o.yaw), sinf(o.yaw), false }, from, d, box, no);
            // wrong: it goes through something drawn, or ends where nothing is drawn. Just brushing past an edge may count as a hit
            auto fails = [&](float t) {
                const float L = len(d), slack = big ? .8f : .25f;
                if ((real - t) * L < -slack) return true;
                if (t >= 1 || fabsf(real - t) * L < slack) return false;
                const vec3 p = from + d * t;
                float b = 1e9f;
                for (size_t n = 0; n + 2 < tri.size() && b > slack; n += 3) {
                    const vec3 e1 = tri[n + 1] - tri[n], e2 = tri[n + 2] - tri[n], q = p - tri[n];
                    const float a = dot(e1, e1), c = dot(e1, e2), f = dot(e2, e2), g1 = dot(q, e1), g2 = dot(q, e2), D = a * f - c * c;
                    if (D > 1e-12f) { const float u = (f * g1 - c * g2) / D, v = (a * g2 - c * g1) / D; if (u >= 0 && v >= 0 && u + v <= 1) b = tmin(b, len(q - e1 * u - e2 * v)); }
                    for (int k = 0; k < 3; k++) { const vec3 A = tri[n + k], B = tri[n + (k + 1) % 3] - A; b = tmin(b, len(p - A - B * clampf(dot(p - A, B) / tmax(dot(B, B), 1e-9f), 0, 1))); }
                }
                return b > slack;
            };
            hits += real < 1, wrong += fails(got), old += fails(box);
        }
        snprintf(s, sizeof s, "shots at %s: %d of %d meet the model, wrong (the old block: %d)", K.name[o.make], hits, rays, old);
        check(wrong == 0, s, (float)wrong);
    }
    for (int kind : { (int)C_TANK, (int)C_TRUCK, (int)C_BUGGY }) // on foot against it from the side and from the front, and on its roof
        for (int side = 0; side < 3; side++) {
            empty();
            Machine& o = g.m[0];
            o = Machine(), o.alive = true, o.kind = kind, o.crew = o.make = 0, o.hp = 1000, o.p = at, o.yaw = o.tyaw = .4f;
            const float a = o.yaw + (side ? 0 : PI / 2);
            const vec3 from = at + V(sinf(a), 0, cosf(a)) * (side == 2 ? 0.0f : 7.0f) + V(0, side == 2 ? 5.0f : 0, 0);
            stand(me, from, a + PI, J_ENGI);
            Ctl z;
            z.yaw = a + PI, z.fwd = side == 2 ? 0.0f : 1.0f;
            float least = 1e9f;
            for (int i = 0; i < 110; i++) g.step(z), least = tmin(least, Game::boxGap(Game::toHull(Game::frameOf(o), g.f[me].p + V(0, 1, 0)), V(0, CRAFT[kind].mid, 0), CRAFT[kind].half));
            if (side < 2) snprintf(s, sizeof s, "walking into the %s from the %s stops, meters from it", CRAFT[kind].name[0], side ? "front" : "side"), check(least > .2f && least < .5f, s, least);
            else snprintf(s, sizeof s, "standing on top of the %s, meters up", CRAFT[kind].name[0]), check(g.f[me].ground && g.f[me].p.y - at.y > 1, s, g.f[me].p.y - at.y);
        }
    { // seats
        empty();
        Machine& o = g.m[0];
        o = Machine(), o.alive = true, o.kind = C_TRUCK, o.crew = o.make = 0, o.hp = 1000, o.p = at, o.run = 1, o.dest = 1;
        stand(me, at + V(3, 0, 0), 0, J_ENGI);
        for (int c = 0; c < g.seatsOf(o); c++) stand(20 + c, at, 0, J_RIFLE), g.f[20 + c].goal = 0, g.sit(20 + c, 0, c);
        auto right = [&] { // everybody sits where the machine says, nobody twice
            int bad = 0;
            for (int c = 0; c < g.seatsOf(o); c++) { const int i = g.inSeat(o, c); bad += i >= 0 && (g.f[i].ride != 0 || g.f[i].chair != c); }
            int n = 0;
            for (const Fighter& q : g.f) n += q.ride == 0;
            return bad == 0 && n == o.riders();
        };
        check(g.within(me) < 0 ? false : g.climbIn(me, 0), "climbing into a full truck: a bot makes room, seat", (float)g.f[me].chair);
        check(right() && o.riders() == 12, "nobody lost, on board", (float)o.riders());
        check(g.swapTo(me, 0) && o.driver == me && right() && o.riders() == 12 && o.run == 0, "the wheel from a bot, driver", (float)o.driver);
        check(g.swapTo(me, 5) && o.seat[5] == me && o.driver >= 0 && right(), "a bot takes the wheel you leave, driver", (float)o.driver);
        const int out = o.seat[3];
        g.leave(out);
        check(g.swapTo(me, 3) && o.seat[5] < 0 && o.seat[3] == me && right(), "an empty seat, on board", (float)o.riders());
        check(!g.swapTo(me, 12) && !g.swapTo(me, 3), "no seat there", 0);
        for (int i = 0; i < 300; i++) g.step(Ctl());
        check(right() && g.f[me].ride == 0, "5 s later all is well, meters gone", flat(o.p - at));
    }
}
static int testRules() { // things that once went wrong: nothing passes through a wall, bodies fall, a reload is never lost, a tie is fair
    static World w;
    w.make(8);
    static Game g;
    g.quiet = true;
    g.start(w, 5, 100, 0);
    const int me = g.me, foe = 100, pal = 40;
    int bad = 0;
    auto check = [&](bool ok, const char* what, float n) { LOG("%s  %s (%.2f)", ok ? "ok   " : "WRONG", what, n), bad += !ok; };
    auto empty = [&] {
        for (Fighter& q : g.f) q.alive = false, q.body = 0, q.wait = 1e9f, q.ride = -1;
        for (Machine& o : g.m) o.alive = false;
        for (Sentry& q : g.s) q.alive = false;
        g.shot.clear(), g.sup.clear(), g.nade.clear();
        for (float& t : g.shellT) t = 1e9f;
    };
    auto stand = [&](int i, vec3 p, float yaw, int job) {
        g.rise(i, p, yaw, job);
        for (int k = 1; k <= MATES; k++) g.f[me + k].wait = 1e9f;
        g.f[i].shield = 0, g.f[i].safe = 0;
    };
    vec3 a[2], b[2]; // two places to stand: with a thin wall between them, and the same out in the open
    bool found = false;
    for (const Box& x : w.box) {
        const float thin = tmin(x.h.x, x.h.z);
        if (found || x.floor || thin > .35f || tmax(x.h.x, x.h.z) < 1.5f) continue;
        const vec3 n = World::fromBox(x, x.h.x < x.h.z ? V(1, 0, 0) : V(0, 0, 1));
        a[0] = x.c - n * (thin + .40f), b[0] = x.c + n * (thin + .50f);
        a[0].y = w.heightAt(a[0].x, a[0].z), b[0].y = w.heightAt(b[0].x, b[0].z);
        vec3 s = a[0], t = b[0];
        if (x.c.y + x.h.y < a[0].y + 2.2f || x.c.y - x.h.y > a[0].y + .3f || fabsf(a[0].y - b[0].y) > .2f || w.shove(s, .36f, 1.8f) || w.shove(t, .36f, 1.8f)) continue;
        found = true;
    }
    if (!found) { LOG("WRONG  no thin wall found"); return 7; }
    for (int i = 0; i < 400; i++) { // a flat open spot for the other half
        const vec3 p = w.site[0].p + V(g.R(-400, 400), 0, g.R(-400, 400)), q = p + (b[0] - a[0]);
        a[1] = p, b[1] = q, a[1].y = w.heightAt(p.x, p.z), b[1].y = w.heightAt(q.x, q.z);
        if (fabsf(a[1].y - b[1].y) < .05f &&w.normalAt(p.x, p.z).y > .98f && !w.solidAt(p.x, p.z, 4)) break;
    }
    for (int j = 0; j < AMMOS; j++) { // one hit in the chest with each ammo, a second enemy 1 m beside, and four seconds of waiting for the fire
        const int gun = G_KIT0 + KD_ASSAULT * 3;
        const float D = GUN[gun].dmg;
        for (int hurt = 0; hurt < 2; hurt++) { // with the shield up, and without
            const vec3 to = norm(b[1] - a[1]), side = V(to.z, 0, -to.x);
            empty(), g.burns.clear(), stand(me, a[1], aimYaw(to), J_RIFLE), stand(foe, b[1], 0, J_RIFLE), stand(foe + 1, b[1] + side, 0, J_RIFLE);
            g.f[foe].shield = g.f[foe + 1].shield = hurt ? 0.0f : 60.0f;
            const float h0 = g.f[foe].hp + g.f[foe].shield, h1 = g.f[foe + 1].hp + g.f[foe + 1].shield;
            g.rehash(), g.ammoType = j, g.fire(gun, a[1] + V(0, 1.1f, 0), to, me, g.f[me].crew, -1, 0);
            for (int t = 0; t < 240; t++) g.moveShots(), g.burning();
            const float l0 = h0 - g.f[foe].hp - g.f[foe].shield, l1 = h1 - g.f[foe + 1].hp - g.f[foe + 1].shield;
            const float want = D * AMMO[j].people * (hurt ? AMMO[j].flesh : AMMO[j].shield) + (j == AM_FIRE ? 24 : 0), beside = j == AM_BURST ? D * .4f : 0;
            char s[96];
            snprintf(s, sizeof s, "%s on %s does %.1f, beside it %.1f", AMMO[j].name, hurt ? "health" : "a shield", want, beside);
            check(fabsf(l0 - want) < .1f && fabsf(l1 - beside) < .1f, s, l0);
        }
    }
    g.ammoType = 0, g.burns.clear();
    for (int k = 0; k < 2; k++) { // k = 1: in the open all of it has to work
        const char* where = k ? "in the open" : "through a wall";
        const float yaw = aimYaw(b[k] - a[k]);
        char s[96];
        auto judge = [&](float n, const char* what) { snprintf(s, sizeof s, "%s %s", what, where), check(k ? n > 0 : n == 0, s, n); };
        empty(), stand(me, a[k], yaw, J_ENGI), stand(foe, b[k], yaw + PI, J_ENGI), g.rehash(), g.stab(me);
        judge(g.hpMax(g.f[foe]) - g.f[foe].hp, "rifle butt");
        empty(), stand(me, a[k], yaw, J_ENGI), stand(foe, b[k], yaw + PI, J_ENGI), g.rehash();
        const vec3 d = aimDir(yaw, -.15f);
        g.fire(G_RIFLE0, g.ahead(g.f[me], d, .45f), d, me, 0, -1, 0);
        for (int i = 0; i < 5; i++) g.moveShots();
        judge(g.hpMax(g.f[foe]) - g.f[foe].hp, "a shot from close up");
        empty(), stand(me, a[k], yaw, J_ENGI);
        g.s[0] = Sentry(), g.s[0].alive = true, g.s[0].crew = 1, g.s[0].owner = foe, g.s[0].p = b[k], g.s[0].hp = 260, g.rehash();
        g.blast(a[k] + V(0, .7f, 0) - aimDir(yaw, 0) * .3f, 6, 100, me, 0, G_NADE);
        judge(260 - g.s[0].hp, "a blast on a sentry");
        empty(), stand(me, a[k], yaw, J_MEDIC), stand(pal, b[k], yaw, J_ENGI), g.f[pal].hp = 30, g.f[me].pitch = -.4f, g.rehash();
        for (int i = 0; i < 30; i++) g.tool(me);
        judge(g.f[pal].hp - 30, "healing");
    }
    empty(), stand(me, a[1], 0, J_ENGI), stand(foe, a[1] + V(0, 25, 6), 0, J_ENGI), g.f[foe].ground = false, g.die(foe, me, G_RIFLE0, false), g.f[foe].wait = 1e9f;
    for (int i = 0; i < 200; i++) g.step(Ctl());
    check(fabsf(g.f[foe].p.y - w.floorAt(g.f[foe].p, .36f)) < .05f, "somebody shot in the air falls down, meters left", g.f[foe].p.y - w.heightAt(g.f[foe].p.x, g.f[foe].p.z));
    empty(), stand(me, a[1], 0, J_MEDIC); // a rifle that keeps firing
    Ctl c;
    c.fire = true;
    for (int i = 0; i < 60; i++) g.step(c);
    const Fighter& I = g.f[me];
    LOG("before R: alive %d, slot %d, gun %d, %.0f of %.0f shots, cool %.3f, swap %.3f, reload %.3f", I.alive, I.slot, g.gunOf(I, I.slot), I.ammo[I.slot], g.magOf(I, I.slot), I.cool, I.swap, I.reload);
    c.reload = true, g.step(c), c.reload = false; // R for a single tick, in the middle of a burst
    int wait = 0;
    while (wait < 60 && g.f[me].reload <= 0) g.step(c), wait++;
    check(wait < 15, "reload in the middle of a burst starts, ticks later", (float)wait);
    { // how it feels, in ticks of 1/60 s
        auto land = [&](int job) { empty(), stand(me, a[1], 0, job); for (int i = 0; i < 60; i++) g.step(Ctl()); };
        Fighter& q = g.f[me];
        Ctl z;
        land(J_MEDIC), z.fwd = 1, z.sprint = true;
        int n = 0;
        while (n < 200 && flat(q.v) < 7.7f * .9f) g.step(z), n++;
        LOG("      to nine tenths of running speed: %d ticks", n), z = Ctl(), n = 0;
        while (n < 200 && flat(q.v) > .8f) g.step(z), n++;
        LOG("      to a stop: %d ticks", n);
        for (int early = 2; early <= 12; early += 5) { // the key goes down so many ticks before the feet do
            int air = 0;
            land(J_MEDIC), z = Ctl(), z.jump = true, g.step(z), z.jump = false;
            while (!q.ground && air < 200) g.step(z), air++;
            land(J_MEDIC), z.jump = true, g.step(z), z.jump = false;
            for (int i = 0; i < air - early; i++) g.step(z);
            z.jump = true, g.step(z), z.jump = false;
            bool up = false;
            for (int i = 0; i < early + 4; i++) g.step(z), up = up || q.v.y > 3;
            check(up == (early < 8), "jump asked for before landing, ticks early", (float)early);
        }
        for (int late = 3; late <= 9; late += 6) { // the key goes down so many ticks after an edge
            land(J_MEDIC), z = Ctl(), q.p.y += 3, q.old = q.p, q.ground = false, g.airT = 0, g.leapt = false;
            for (int i = 0; i < late; i++) g.step(z);
            z.jump = true, g.step(z);
            check((q.v.y > 3) == (late < 6), "jump after walking off an edge, ticks late", (float)late);
        }
        land(J_MEDIC), z = Ctl(), z.slot = SL_PISTOL, g.step(z), z.slot = -1;
        for (int i = 0; i < 2; i++) g.step(z);
        const float had = q.ammo[SL_PISTOL];
        z.fire = true, g.step(z), z.fire = false;
        for (int i = 0; i < 30; i++) g.step(z);
        check(q.ammo[SL_PISTOL] == had - 1, "a click while the pistol comes up fires once it is there, shots", had - q.ammo[SL_PISTOL]);
        land(J_RECON), z = Ctl(), z.aim = true, n = 0;
        while (n < 100 && g.eyeT < 1) g.step(z), n++;
        check(n > 3 && n < 15, "the long rifle is accurate once the sight is up, ticks", (float)n);
    }
    testHulls(w, g, a[1], check, empty, stand);
    int spots = 0, lost = 0, walls = 0;
    for (int i = 0; i < w.sites; i++)
        for (vec3 p : w.site[i].pad)
            for (int k = 0; k < 20; k++) {
                Machine o;
                o.kind = C_APC, o.p = p;
                vec3 q;
                if (!g.beside(o, q)) { lost++; continue; }
                vec3 t = q;
                spots++, walls += w.shove(t, .3f, 1.8f);
            }
    LOG("beside an APC: %d spots, %d in a wall, %d times no room", spots, walls, lost), bad += walls > 0 || !spots;
    empty(), stand(me, a[1], 0, J_ENGI), g.deal();
    for (int i = 0; i < 2; i++) g.hold[i].owner = 2;
    g.clock = TIDE + 1, g.step(Ctl());
    check(g.winner == 2, "when the time is over the army with the most bases wins, winner", (float)g.winner);
    LOG("rules: %d wrong", bad);
    return bad ? 7 : 0;
}
#include "played.h"
static int runTests(const char* cmd) {
    const char* p = strstr(cmd, "--") + 2;
    int a = 0, b = 1, c = 3000;
    int m = 3;
    if (sscanf(p, "war %d %d %d %d", &a, &b, &c, &m) >= 1) return testWar(a, (u32)b, c, m);
    if (sscanf(p, "campaign %d", &a) == 1) return testCampaign(a);
    if (!strncmp(p, "rules", 5)) return testRules();
    if (!strncmp(p, "models", 6)) return testModels();
    if (!strncmp(p, "perf", 4)) return a = 1600, b = 900, sscanf(p, "perf %d %d", &a, &b), testPerf(a, b);
    if (sscanf(p, "shots %d", &a) == 1) return testShots(a);
    if (sscanf(p, "play %d", &a) == 1) return testPlay(a, 330);
    LOG("unknown test: %s", p);
    return 5;
}

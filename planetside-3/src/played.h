// played.h - "play 0", "play 1", "play 2": somebody new, somebody of rank 30 and somebody of rank 50 with five prestiges play a battle with the keys, not
// too well. Pictures of what they see (shots\play<who>_<n>.png), what they were told, where they got stuck, and what is wrong with everybody else.
#pragma once

static int testPlay(int who, double wall) {
    static Lab L;
    L.open(1600, 900);
    App& a = L.a;
    Game& g = a.g;
    Keys k;
    const double t0 = nowMs();
    a.title();
    auto frame = [&] { a.frame(DT, k, L.R.W, L.R.H); };
    auto run = [&](float secs) { for (int i = 0; i < (int)(secs * 60); i++) k.next(), frame(); };
    int shots = 0;
    float t = 0;
    auto snap = [&](const char* why) {
        if (shots >= 75) return;
        char n[40];
        snprintf(n, sizeof n, "play%d_%02d", who, shots++), L.snap(n);
        if (g.me < 0) { LOG("[%02d] %5.0f s  %s", shots - 1, t, why); return; }
        const Fighter& q = g.f[g.me];
        int at = 0;
        for (int i = 0; i < a.w->sites; i++) if (flat(a.w->site[i].p - q.p) < flat(a.w->site[at].p - q.p)) at = i;
        LOG("[%02d] %5.0f s  %s. %s, %s, %.0f m from %s, hp %.0f, at %.0f %.0f", shots - 1, t, why, q.alive ? TRADE[q.job].name : "dead", q.ride >= 0 ? craftName(g.m[q.ride].kind, g.m[q.ride].make) : "on foot", flat(a.w->site[at].p - q.p), a.w->site[at].name, q.hp, q.p.x, q.p.z);
    };
    // ---- who it is
    Cfg& c = a.cfg;
    int map = 3;
    std::vector<int> plan, jobs;
    if (who == 0) jobs = { J_MEDIC, J_RIFLE, J_MEDIC, J_RIFLE }, plan = { -1, -1, C_QUAD, C_BUGGY };
    if (who == 1) {
        map = 4, c.crew = 0, c.taught = 5, c.xp = xpFor(30) + 500, c.credits = 4200, c.parts = 1 | 2 | 1 << PARTS, c.sight = 1, c.job = J_HEAVY;
        jobs = { J_HEAVY, J_CREWMAN, J_RECON, J_ENGI, J_JUMP, J_SABO, J_SHIELD }, plan = { -1, C_TANK, C_DROP, C_APC, -1, C_TRUCK, -1 };
        for (int i = 0; i < KITS; i++) c.arms[i] = i % 3 == 0 ? 2 + 6 * 2 + 36 * 3 + 216 : 0;
        for (int i = 0; i < CRAFTS; i++) c.vparts[i] = 1 + 6 * 2 + 36 * 2;
        c.counts[N_KILL] = 900, c.counts[N_BATTLE] = 22, c.counts[N_WIN] = 8;
    }
    if (who == 2) {
        map = MAP_CORE, c.crew = 2, c.taught = 5, c.prestige = 5, c.goldLeft = 3, c.xp = xpFor(50) + 100, c.credits = 260000, c.parts = (1 << (PARTS + AMMOS - 1)) - 1, c.ammo = AM_BURST, c.barrel = 4, c.job = J_SABO;
        jobs = { J_SABO, J_CREWMAN, J_CREWMAN, J_CREWMAN, J_MASON, J_JUMP, J_CREWMAN, J_MEDIC }, plan = { -1, C_SHIP, C_INTER, C_GIANT, -1, -1, C_ARTY, -1 };
        for (int& v : c.arms) v = 7775;
        for (int& v : c.vparts) v = 7775;
        for (int i = 0; i < 5; i++) c.perk[i * 2 % PICKS]++;
        c.finals = 15 << (2 * FINALS), c.finalOn = c.finals, c.ups = (1 << UPS) - 1;
        c.counts[N_KILL] = 21000, c.counts[N_BATTLE] = 320, c.counts[N_WIN] = 130;
    }
    g.xp = c.xp, a.grant(c.crew), a.arm(), a.title(), run(2), snap("the first page");
    for (int p : { (int)PG_BARRACKS, (int)PG_UPGRADES, (int)PG_GARAGE, (int)PG_RECORD }) {
        a.page = p, a.bunk = c.job, a.benchPage = 0, a.hangar = who ? C_TANK : C_QUAD;
        if (p == PG_UPGRADES) a.lay(c.job, c.crew);
        if (p == PG_RECORD) a.recordPage = who == 2 ? 2 : 1;
        run(.1f), snap("a page of the menu");
    }
    a.page = PG_TITLE, run(.1f), a.leaveFor(map), run(.5f);
    // ---- the battle
    World& w = *a.w;
    const int me = g.me;
    std::vector<vec3> was(g.f.size()), wasM;
    std::string told_;
    int life = -1, foe = -1, foeM = -1, hurtBy = 0, kills = 0, lastRide = -1, stucks = 0, under = 0;
    float shown = 0, since = 0, still = 0, aside = 0, side = 1, sick = 0, deadT = 0, lastShot = -99, nade = 0, call = 20, shotT = -99, rideT = 0, flew = 0;
    vec3 mark = V(0, 0, 0);
    bool sawFoe = false, tried = false, mapSeen = false;
    (void)hurtBy, (void)flew;
    for (; t < 900 && nowMs() - t0 < wall * 1000 && a.page == PG_PLAY && g.winner < 0; t += DT) {
        Fighter& q = g.f[me];
        k.next();
        for (bool& b : k.down) b = false;
        k.mb[0] = k.mb[1] = false;
        const int tick = (int)(t * 60);
        for (size_t i = 0; i < g.news.size() && i < 1; i++) if (told_ != g.news[i].s) told_ = g.news[i].s, LOG("      %5.0f s  told: %s", t, told_.c_str());
        if (!q.alive) {
            if (deadT == 0 && life >= 0) LOG("      %5.0f s  fell after %.0f s, by %s of %s from %.0f m, %d kills so far", t, since, q.killer >= 0 ? TRADE[g.f[q.killer].job].name : "nobody", q.killer >= 0 ? CREW[g.f[q.killer].crew] : "-", q.killer >= 0 ? len(g.f[q.killer].p - q.p) : 0, q.kills);
            deadT += DT;
            if (life >= 0 && deadT > .5f && deadT < .5f + DT * 1.01f && life < 5) snap("just fallen");
            if (!a.dying()) {
                const int n = (life + 1) % (int)plan.size();
                if (!tried) tried = true, mapSeen = false, shown = 0, a.job = a.jobOpen(jobs[n]) ? jobs[n] : J_RIFLE, a.pick = -1, a.ride = -1;
                shown += DT;
                if (plan[n] >= 0 && shown < .6f) {
                    a.ride = plan[n] >= C_GIANT ? giantOf(q.crew, life / 8 % 3) : plan[n];
                    if (a.ride >= C_GIANT || isAir(a.ride)) a.pick = w.bases + q.crew;
                }
                if (shown > .8f && !mapSeen) mapSeen = true, snap("the deploy screen");
                if (shown > 1.5f && tick % 60 == 0) {
                    const float S = tmin(900.0f, a.u.H - App::TOP - 104), px = App::EDGE + S + 24;
                    k.cx = (px + a.u.W - App::EDGE) / 2 * a.u.s, k.cy = (App::TOP + 30 + S - 50) * a.u.s, k.mbHit[0] = true;
                    if (shown > 14) LOG("      THE BUTTON DOES NOTHING: respawn %.1f pick %d ride %d store %.0f", g.respawn, a.pick, a.ride, a.pick >= 0 && a.pick < SITES ? g.hold[a.pick].store : -1), a.ride = -1, a.pick = -1, shown = 2;
                }
            }
            frame(), k.cx = k.cy = 0;
            continue;
        }
        if (deadT > 0 || life < 0) { // up again
            life++, deadT = since = still = rideT = 0, tried = false, mark = q.p, foe = foeM = -1;
            LOG("      %5.0f s  life %d: %s %s at %s", t, life, TRADE[q.job].name, q.ride >= 0 ? craftName(g.m[q.ride].kind, g.m[q.ride].make) : "on foot", w.site[tmax(0, q.at)].name);
            if (plan[life % plan.size()] >= 0 && q.ride < 0) LOG("      NO VEHICLE although one was picked");
        }
        since += DT;
        if (since > 1 && since < 1 + DT * 1.01f) snap("just arrived");
        if (a.f.view.cam.y < w.heightAt(a.f.view.cam.x, a.f.view.cam.z)) under++;
        // ---- who is there?
        const bool in = q.ride >= 0;
        const int kind = in ? g.m[q.ride].kind : -1;
        const bool air = in && isAir(kind);
        const vec3 e = in ? g.m[q.ride].p + V(0, 2.2f, 0) : g.eye(q);
        if (tick % 8 == 0) {
            foe = foeM = -1;
            float best = in ? 220.0f : q.job == J_RECON ? 160.0f : 90.0f;
            g.each(e, best, [&](int i) {
                const Fighter& o = g.f[i];
                const float d = len(o.p - e);
                if (o.crew == q.crew || !o.alive || o.ride >= 0 || d >= best || !w.clear(e, o.p + V(0, 1.2f, 0))) return;
                best = d, foe = i;
            });
            if (in) for (size_t i = 0; i < g.m.size(); i++) {
                const Machine& o = g.m[i];
                if (o.alive && o.crew != q.crew && len(o.p - e) < 350 && w.clear(e, o.p + V(0, CRAFT[o.kind].mid, 0))) { foeM = (int)i; break; }
            }
        }
        // ---- where to?
        const int go = g.aim_[q.crew][0];
        const Site& s = w.site[go];
        int b = s.beacon0;
        for (int i = 0; i < s.beacons; i++) if (g.post[s.beacon0 + i].owner != q.crew) { b = s.beacon0 + i; break; }
        const vec3 to = w.beacon[b];
        vec3 way = norm(w.toward(in ? g.m[q.ride].p : q.p, b, in ? 8 : 4) - q.p);
        if (air) way = norm(V(to.x - q.p.x, 0, to.z - q.p.z));
        float wantY = aimYaw(way), wantP = 0;
        const bool fight = foe >= 0 || foeM >= 0;
        if (fight) {
            const bool mach = foeM >= 0 && (foe < 0 || kind == C_TANK || kind == C_INTER);
            const vec3 at = mach ? g.m[foeM].p + V(0, CRAFT[g.m[foeM].kind].mid, 0) : g.f[foe].p + V(0, 1.15f - g.f[foe].crouch * .4f, 0), d = at - e;
            const float l = len(d);
            wantY = aimYaw(d) + .022f * sinf(t * 2.3f), wantP = asinf(clampf(d.y / tmax(l, .1f), -1, 1)) + .016f * sinf(t * 3.1f);
            const bool on = fabsf(wrapAngle(wantY - a.yaw)) < .05f && fabsf(wantP - a.pitch) < .06f;
            k.mb[1] = !in && l > 18 && q.reload <= 0, k.mb[0] = on && fmodf(t, 1.1f) < .8f;
            if (!in && GUN[g.gunOf(q, q.slot)].rate < 4) k.mb[0] = on && tick % 20 < 3, k.mbHit[0] = on && tick % 20 == 0;
            if (k.mb[0]) { lastShot = t; if (!sawFoe || t - shotT > 25) sawFoe = true, shotT = t + .25f; }
            if (!in) k.down[fmodf(t, 1.7f) < .85f ? 'A' : 'D'] = true, k.down['W'] = l > 35;
            else k.down['W'] = air || l > 60;
            if ((nade -= DT) < 0 && !in && l > 8 && l < 35) k.hit['G'] = true, nade = 12;
            if (tick % 120 == 0) k.hit['F'] = true;
            if (tick % 200 == 0) k.hit['T'] = true;
        } else {
            k.down['W'] = flat(to - q.p) > 3, k.down[VK_SHIFT] = true;
            if (!in && q.ammo[q.slot] < g.magOf(q, q.slot) * .4f) k.hit['R'] = true;
            if (tick % 900 == 0) k.hit['F'] = true;
        }
        if (fabsf(t - shotT) < DT * .6f) snap("firing"), lastShot = t;
        if (air) { // keep above the ground, and do not fly past it for ever
            const float h = g.m[q.ride].p.y - w.heightAt(q.p.x + way.x * 60, q.p.z + way.z * 60), high = kind == C_INTER ? 130.0f : 55.0f;
            k.down[VK_SPACE] = h < high && kind != C_INTER, k.down['W'] = kind == C_INTER || flat(to - q.p) > 90;
            if (kind == C_INTER) wantP = h < 60 ? .5f : fight ? wantP : clampf((high - h) * .01f, -.3f, .4f);
            else if (!fight) wantP = -.05f;
        }
        const float turn = (in ? 2.2f : 5.0f) * DT;
        a.yaw = wrapAngle(a.yaw + clampf(wrapAngle(wantY - a.yaw), -turn, turn)), a.pitch += clampf(wantP - a.pitch, -turn, turn);
        // ---- stuck?
        if (flat(q.p - mark) > 2.5f || fight || !k.down['W']) mark = q.p, still = 0;
        else if ((still += DT) > 1.2f) {
            if (!in) k.hit[VK_SPACE] = tick % 30 == 0, k.down[VK_SPACE] = tick % 30 < 4;
            k.down[side > 0 ? 'A' : 'D'] = true;
            if (still > 4) {
                if (stucks++ < 8) snap("STUCK for 4 seconds");
                LOG("      stuck at %.1f %.1f %.1f, wants %.2f %.2f, %.0f m to go", q.p.x, q.p.y, q.p.z, way.x, way.z, flat(to - q.p));
                still = 1.3f, side = -side, aside = 1.5f;
            }
        }
        if (aside > 0) aside -= DT, k.down['W'] = false, k.down['S'] = in, k.down[side > 0 ? 'A' : 'D'] = true;
        if (in) {
            rideT += DT;
            if (lastRide != q.ride) lastRide = q.ride;
            if (rideT > 3 && rideT < 3 + DT * 1.01f) snap("in the vehicle");
            if (kind < C_GIANT && !air && flat(to - q.p) < 22) k.hit['E'] = true, LOG("      %5.0f s  getting out near the point", t);
            if (rideT > 100) { LOG("      %5.0f s  enough of this vehicle", t); k.down[VK_SPACE] = false; if (air) g.m[q.ride].p.y = w.heightAt(q.p.x, q.p.z) + 3; k.hit['E'] = true, rideT = 0; }
        } else lastRide = -1;
        if ((call -= DT) < 0) { // everything that can be called
            static int n = 0;
            call = who == 2 ? 14.0f : 30.0f;
            const int key[5] = { '6', '7', '8', 'Q', '9' };
            k.hit[key[n % 5]] = true, k.down[key[n % 5]] = true, LOG("      %5.0f s  presses %c", t, key[n % 5]), n++;
        }
        if (tick % (60 * 15) == 60 * 7) snap("walking about");
        frame();
        if (q.kills > kills) { kills = q.kills; if (kills == 1 || kills % 8 == 0) run(.15f), snap("a kill"); }
        // ---- everybody else, every 30 seconds
        if (tick % 1800 == 1799) {
            int sunk = 0, high = 0, wall_ = 0, idle = 0, alive = 0, nan = 0, ride = 0;
            std::vector<std::pair<int, vec3>> where; // places with many who do not get on
            for (size_t i = 0; i < g.f.size(); i++) {
                const Fighter& o = g.f[i];
                if (!o.alive) { was[i] = V(1e9f, 0, 0); continue; }
                alive++, nan += !(o.p.x == o.p.x && o.p.y == o.p.y);
                if (o.ride >= 0) { ride++, was[i] = V(1e9f, 0, 0); continue; }
                if (o.p.y < w.heightAt(o.p.x, o.p.z) - .5f && sunk++ < 2) LOG("      SUNK: fighter %d at %.1f %.1f %.1f, ground %.1f", (int)i, o.p.x, o.p.y, o.p.z, w.heightAt(o.p.x, o.p.z));
                if (o.ground && o.p.y > w.floorAt(o.p + V(0, .5f, 0), .36f) + .5f && high++ < 2) LOG("      ON AIR: fighter %d at %.1f %.1f %.1f, floor %.1f", (int)i, o.p.x, o.p.y, o.p.z, w.floorAt(o.p + V(0, .5f, 0), .36f));
                vec3 x = o.p;
                if (w.shove(x, .15f, 1.7f) && wall_++ < 2) LOG("      IN A WALL: fighter %d at %.1f %.1f %.1f", (int)i, o.p.x, o.p.y, o.p.z);
                if (o.goal >= 0 && o.foe < 0 && flat(o.p - was[i]) < 2 && flat(w.beacon[o.goal] - o.p) > 60 && o.job != J_MASON && !o.errand) {
                    idle++;
                    bool got = false;
                    for (auto& e_ : where) if (flat(e_.second - o.p) < 12) { e_.first++, got = true; break; }
                    if (!got) where.push_back({ 1, o.p });
                }
                was[i] = o.p;
            }
            std::sort(where.begin(), where.end(), [](auto& x, auto& y) { return x.first > y.first; });
            int mach = 0, parked = 0, low = 0, fly = 0, over_ = 0;
            wasM.resize(g.m.size(), V(1e9f, 0, 0));
            for (size_t i = 0; i < g.m.size(); i++) {
                const Machine& o = g.m[i];
                if (!o.alive) { wasM[i] = V(1e9f, 0, 0); continue; }
                mach++;
                const float h = o.p.y - w.heightAt(o.p.x, o.p.z);
                low += h < -1.0f;
                if (!isAir(o.kind) && !isGiant(o.kind) && h > 3 && fly++ < 2) LOG("      HIGH: %s %.1f m over the land at %.0f %.0f", craftName(o.kind, o.make), h, o.p.x, o.p.z);
                if (o.driver >= 0 && !o.parked && flat(o.p - wasM[i]) < 2 && !isGiant(o.kind)) parked++;
                for (size_t j = 0; j < i; j++) if (g.m[j].alive && !isGiant(o.kind) && !isGiant(g.m[j].kind) && len(g.m[j].p - o.p) < 2.2f && over_++ < 2) LOG("      TWO IN ONE: %s and %s at %.0f %.0f", craftName(o.kind, o.make), craftName(g.m[j].kind, g.m[j].make), o.p.x, o.p.z);
                wasM[i] = o.p;
            }
            LOG("      %5.0f s  everybody: %d alive, %d riding, %d not getting on, %d sunk, %d on air, %d in walls, %d nan; %d machines, %d do not move, %d low, %d high, %d in another; bases %d %d %d", t, alive, ride, idle, sunk, high, wall_, nan, mach, parked, low, fly, over_, g.owned(0), g.owned(1), g.owned(2));
            for (size_t i = 0; i < where.size() && i < 3; i++) if (where[i].first > 5) LOG("          %d stand around at %.0f %.0f", where[i].first, where[i].second.x, where[i].second.z);
        }
    }
    LOG("play %d: %.0f s in %.0f s of computing, %d lives, %d kills, %d times stuck, %d pictures from under the ground, credits %.0f, points %d, accuracy %d of %d", who, t, (nowMs() - t0) / 1000, life + 1, g.f[me].kills, stucks, under, g.credits, g.xp - a.xp0, g.f[me].hits, g.f[me].shots);
    if (a.page == PG_PLAY) a.mapOpen = true, run(.1f), snap("the map"), a.mapOpen = false;
    k.down[VK_TAB] = true, run(.1f), snap("the scores"), k.down[VK_TAB] = false;
    g.winner = c.crew, g.over = 14, run(.1f), snap("the report");
    a.bank(), a.title(), run(.3f), snap("back at the first page");
    LOG("play %d done, %d validation errors", who, g_validationErrors);
    return g_validationErrors ? 4 : 0;
}

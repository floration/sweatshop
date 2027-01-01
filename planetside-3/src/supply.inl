// supply.inl - part of struct Game: what a base has in store, who brings more, who drives whom to the front, the lights of a base, stealing, and when a
// battle is decided.
    std::vector<int> rideAt;  // machines that wait for people, by number
    float truckT[CREWS] = { 5, 8, 11 };
    // ---- your fireteam gets in with you
    void callRide() {
        if (me < 0 || command_ <= 0) return;
        const Fighter& a = f[me];
        for (int k = 1; k <= MATES && k < per; k++) {
            Fighter& e = f[me + k];
            if (!e.alive || e.ride >= 0 || flat(e.p - a.p) > (a.ride >= 0 ? 25 : 60)) continue;
            int at = a.ride;
            if (at < 0) for (size_t j = 0; j < m.size() && at < 0; j++) if (m[j].alive && m[j].crew == a.crew && !m[j].run && flat(m[j].p - a.p) < 60 && freeSeat(m[j]) > 0) at = (int)j;
            const int s_ = at >= 0 && len(m[at].v) < 6 ? freeSeat(m[at]) : -1;
            if (s_ > 0) sit(me + k, at, s_);
        }
    }
    vec3 landingAt(int site, vec3 from) const { // the flattest place on the near side of a base
        const vec3 c = w->site[site].p;
        const float a0 = aimYaw(from - c);
        vec3 best = c;
        float b = 1e9f;
        for (int k = -4; k <= 4; k++)
            for (float r_ : { 128.0f, 150.0f }) {
                vec3 p = c + V(sinf(a0 + k * .22f), 0, cosf(a0 + k * .22f)) * r_;
                p.y = w->heightAt(p.x, p.z);
                const float v = (1 - w->normalAt(p.x, p.z).y) * 60 + fabsf((float)k) * .7f + (w->solidAt(p.x, p.z, 7) ? 30 : 0);
                if (v < b) b = v, best = p;
            }
        return best;
    }
    // somebody has just come out of a spawn room and the fight is far away: a seat, a machine of its own, or a head start nobody sees
    void transport(int i, int site, vec3 p) {
        Fighter& q = f[i];
        const int to = w->beaconSite[q.goal], n = many();
        const vec3 goal = w->beacon[q.goal];
        const float far_ = flat(goal - p);
        Hold& h = hold[site];
        const float x = R();
        auto afford = [&](int kind, int most, float keep) { return h.store >= costOf(kind, q.crew, false) + keep && countCraft(q.crew, kind) < most; };
        auto take_ = [&](int kind) {
            const int o = buildAt(kind, q.crew, site, p);
            if (o < 0) return -1;
            h.store -= costOf(kind, q.crew, false), board(i, o);
            return o;
        };
        // a fighting machine
        if (q.job == J_CREWMAN || x < .05f) {
            static const struct { int kind, most; float share; } M_[6] = { { C_TANK, 5, .32f }, { C_BUGGY, 4, .22f }, { C_SHIP, 3, .16f }, { C_ARTY, 2, .09f }, { C_INTER, 2, .09f }, { C_APC, 3, .12f } };
            float y = R();
            int k = 0;
            while (k < 5 && (y -= M_[k].share) > 0) k++;
            if (afford(M_[k].kind, M_[k].most * n, 120) && take_(M_[k].kind) >= 0) return;
        }
        if (far_ < 450) return;
        for (size_t k = 0; k < rideAt.size(); k++) {
            Machine& o = m[rideAt[k]];
            const int s_ = o.dest == to && o.leaveT > 0 && flat(o.p - p) < 160 ? freeSeat(o) : -1;
            if (s_ > 0) { sit(i, rideAt[k], s_); return; }
        }
        const int kind = far_ > 800 && R() < .35f ? C_DROP : C_TRUCK;
        if (rideAt.size() < (size_t)(6 * n) && afford(kind, (kind == C_DROP ? 2 : 5) * n, 60)) {
            const int o = take_(kind);
            if (o >= 0) { m[o].run = 1, m[o].dest = to, m[o].leaveT = 30, m[o].aim = landingAt(to, p), rideAt.push_back(o); return; }
        }
        if (R() < .12f && afford(C_QUAD, 4 * n, 200)) {
            const int o = take_(C_QUAD);
            if (o >= 0) { m[o].run = 1, m[o].dest = to; return; }
        }
        vec3 a = p; // on foot, and already a good part of the way: nobody walks across the map
        const int way_ = q.via ? viaWay(q) : q.goal;
        for (int k = 0; k < 170 && flat(a - goal) > 420 && !(q.via && flat(a - w->target[way_]) < 110); k++) {
            const vec3 b = w->toward(a, way_, 4);
            if (flat(b - a) < .5f) break;
            a = b;
        }
        a.y = w->heightAt(a.x, a.z);
        bool seen = me >= 0 && flat(a - ear) < 230;
        if (!seen && !crowd[0].first.empty()) for (int c = 0; c < CREWS; c++) if (c != q.crew) eachOf(c, a, 90, [&](const Body&) { seen = true; });
        if (!seen) q.p = q.old = a, q.markAge = 0;
    }
    int anybody(int crew) { // somebody of this side who waits to come back
        for (int k = 0; k < 40; k++) {
            const int i = crew * per + (int)(R() * per) % per;
            if (!f[i].alive && i != me && !f[i].mate && !(me >= 0 && groupOf(i) >= 0 && groupOf(i) < 2)) return i;
        }
        return -1;
    }
    void sendTruck(int c) { // 500 from the landing to the base that needs it most
        const int from = camp(c);
        int best = -1, out = 0;
        float b = 1500;
        for (int i = 0; i < w->bases; i++) {
            if (hold[i].owner != c) continue;
            float v = hold[i].store;
            for (const Machine& o : m) if (o.alive && o.crew == c && o.kind == C_TRUCK && o.back_ == BK_SUPPLY && o.run == 1 && o.dest == i) v += o.load;
            if (v < b) b = v, best = i;
        }
        for (const Machine& o : m) out += o.alive && o.crew == c && o.kind == C_TRUCK && o.back_ == BK_SUPPLY;
        if (best < 0 || out >= 3 * many() || hold[from].store < 700) return;
        const int i = anybody(c);
        if (i < 0) return;
        const int k = buildAt(C_TRUCK, c, from, w->site[best].p);
        if (k < 0) return;
        rise(i, m[k].p, m[k].yaw, J_CREWMAN), f[i].goal = w->site[best].beacon0, board(i, k);
        m[k].back_ = BK_SUPPLY, m[k].load = 500, m[k].run = 1, m[k].dest = best, hold[from].store -= 500;
    }
    // ---- bots at the wheel of everything that is not for fighting, and in the other seats
    void botSeat(int i) {
        Fighter& q = f[i];
        const Machine& o = m[q.ride];
        Ctl& c = q.c;
        c.yaw = o.yaw, c.pitch = 0;
        if (q.chair != 1 || !hasGun2(o)) return;
        c.yaw = q.yaw, c.pitch = q.pitch;
        const bool fight = q.foe >= 0 && f[q.foe].alive, hunt = q.foeCraft >= 0 && m[q.foeCraft].alive;
        if (!fight && !hunt) { c.yaw = q.yaw + clampf(wrapAngle(o.yaw + (o.kind == C_DROP ? PI / 2 : 0) - q.yaw), -DT, DT), c.pitch = approach(q.pitch, 0, DT); return; }
        const Gun& g = GUN[CRAFT[o.kind].gun2];
        vec3 at = hunt ? m[q.foeCraft].p + V(0, CRAFT[m[q.foeCraft].kind].mid, 0) : f[q.foe].p + V(0, 1, 0);
        const vec3 v = hunt ? m[q.foeCraft].v : f[q.foe].v, e = muzzle2(o);
        const float dist = len(at - e), fly_ = dist / g.speed, tt = tick * DT * 1.9f + i;
        q.seen += DT;
        at += v * fly_ - o.v * 0 + V(0, .5f * g.fall * fly_ * fly_, 0) + V(sinf(tt), .4f * sinf(tt * 1.4f), sinf(tt * .8f + 2)) * (dist * (.034f - .016f * q.skill));
        const vec3 a = at - e;
        const float face = aimYaw(a), look_ = asinf(clampf(a.y / tmax(len(a), .1f), -1, 1)), turn_ = 3 * DT;
        c.yaw = q.yaw + clampf(wrapAngle(face - q.yaw), -turn_, turn_), c.pitch = q.pitch + clampf(look_ - q.pitch, -turn_, turn_);
        c.fire = q.seen > .5f && fabsf(wrapAngle(face - o.gyaw)) < .08f && fabsf(look_ - o.gpitch) < .09f && dist < 210 && fmodf(tick * DT + i * .7f, 2.4f) < 1.6f;
    }
    vec3 around(const Machine& o, vec3 mv, int i) const { // something solid right ahead: the nearest direction that is free, the same side first for the same driver
        if (flat(mv) < .1f) return mv;
        const float a0 = aimYaw(mv), rad = CRAFT[o.kind].rad * .82f;
        for (int k = 0; k < 11; k++) {
            const float a = a0 + ((k + 1) / 2) * .35f * ((k ^ i) & 1 ? 1 : -1);
            const vec3 d = V(sinf(a), 0, cosf(a));
            bool free = true;
            for (float l : { rad + .9f, rad + 2.4f }) free = free && !w->solidAt(o.p.x + d.x * l, o.p.z + d.z * l, rad * .9f);
            if (free) return d * flat(mv);
        }
        return mv;
    }
    void trip(int i) { // thinks for its driver, changes only the two of them
        Fighter& q = f[i];
        Machine& o = m[q.ride];
        Ctl& c = q.c;
        const int to_ = o.run && o.dest >= 0 ? (o.run == 2 ? o.from : o.dest) : w->beaconSite[q.goal];
        const Site& st = w->site[to_];
        const float t = tick * DT;
        if (isAir(o.kind)) {
            const float hgt = w->heightAt(o.p.x, o.p.z), ah = tmax(w->heightAt(o.p.x + o.v.x * 2, o.p.z + o.v.z * 2), w->heightAt(o.p.x + o.v.x * 4.5f, o.p.z + o.v.z * 4.5f)), ground_ = tmax(hgt, ah);
            if (o.kind == C_DROP) {
                const vec3 at = o.run == 2 ? w->site[o.from].pad[0] : o.run ? o.aim : st.p, d = V(at.x - o.p.x, 0, at.z - o.p.z);
                const float l = flat(d);
                if (o.run == 1 && o.leaveT > 0) { c.yaw = o.yaw; return; }
                const vec3 fw = aimDir(o.yaw, 0), rt = V(-fw.z, 0, fw.x), v = d * (tmin(34.0f, l * .22f) / tmax(l, .1f)) - V(o.v.x, 0, o.v.z);
                c.yaw = l > 25 ? aimYaw(d) : o.yaw, c.fwd = clampf(dot(v, fw) * .14f, -1, 1), c.side = clampf(dot(v, rt) * .12f, -1, 1), c.sprint = l > 260;
                const float want = l < 14 ? -1e3f : ground_ + tmin(60.0f, 16 + l * .25f);
                c.up = l < 14 ? (flat(o.v) < 5 ? -.45f : 0) : clampf((want - o.p.y) * .1f - o.v.y * .04f, -1, 1);
                if (o.parked && l < 24 && o.run) o.run = o.run == 1 ? 3 : 4;
                return;
            }
            // the interceptor: always moving, after aircraft only
            const bool hunt = q.foeCraft >= 0 && m[q.foeCraft].alive && isAir(m[q.foeCraft].kind);
            const float a = t * .12f + i, high = o.p.y - hgt;
            vec3 at = st.p + V(sinf(a) * 420, 130, cosf(a) * 420);
            if (hunt) { const Machine& e = m[q.foeCraft]; at = e.p + e.v * (len(e.p - o.p) / GUN[G_AIRGUN].speed); }
            const vec3 d = at - o.p;
            float look_ = atan2f(d.y, flat(d));
            if (o.p.y + o.v.y * 1.5f < ground_ + 32) look_ = .55f;
            if (high < 26) look_ = .5f;
            c.yaw = q.yaw + clampf(wrapAngle(aimYaw(d) - q.yaw), -2.4f * DT, 2.4f * DT), c.pitch = q.pitch + clampf(look_ - q.pitch, -2 * DT, 2 * DT);
            c.fwd = 1, c.up = 1, c.sprint = hunt && len(d) > 300;
            q.seen += DT;
            c.fire = hunt && len(d) < 330 && dot(norm(d), aimDir(o.yaw, o.pitch)) > .9975f - .004f * (1 - q.skill) && q.seen > .4f;
            return;
        }
        const vec3 goal = st.p;
        const float away = flat(goal - o.p);
        const bool own_ = hold[to_].owner == o.crew;
        float halt = o.kind == C_ARTY ? 480.0f : o.kind == C_QUAD ? 45.0f : own_ ? 0 : 145.0f;
        const int way_ = own_ || o.run == 2 ? w->dockWay(to_) : st.beacon0;
        const vec3 dock = st.dock;
        c.yaw = q.yaw;
        if (o.run == 3 || (o.run == 1 && o.leaveT > 0)) { o.stuck = o.back = o.wasT = 0, o.was = o.p; return; } // unloading, or waiting for people
        vec3 mv = V(0, 0, 0);
        const bool there = own_ || o.run == 2 ? flat(dock - o.p) < 9 : away < halt;
        if (!there && !(o.kind == C_ARTY && o.ammo > 0 && away < 560)) {
            if ((tick + i) % 5 == 0 || flat(o.beam - o.p) < 3) o.beam = own_ && flat(dock - o.p) < 16 ? dock : w->toward(o.p, way_, 7); // finding the way is the dear part
            const vec3 d = o.beam - o.p;
            if (flat(d) > .5f) mv = V(d.x, 0, d.z) * (1 / flat(d));
            if (flat(dock - o.p) > 14) mv = around(o, mv, i);
            if (flat(o.v) < 1.2f) o.stuck += DT;
            else o.stuck = tmax(0.0f, o.stuck - DT);
            if ((o.wasT += DT) > 7) { // rocking to and fro on one spot is not getting anywhere either
                if (flat(o.p - o.was) < 6) o.stuck = 9;
                o.was = o.p, o.wasT = 0;
            }
            if (o.stuck > 2.2f) o.back = 1.6f, o.stuck = 0, q.jammed = true;
            if (o.back > 0) o.back -= DT, mv = V(-mv.z * (i & 1 ? 1 : -1) - mv.x, 0, mv.x * (i & 1 ? 1 : -1) - mv.z) * .7f;
            c.yaw = q.yaw + clampf(wrapAngle(aimYaw(mv) - q.yaw), -3.2f * DT, 3.2f * DT), c.sprint = away > 160;
            const vec3 fw = aimDir(c.yaw, 0), rt = V(-fw.z, 0, fw.x);
            c.fwd = dot(mv, fw), c.side = dot(mv, rt);
        } else if (o.kind == C_ARTY) {
            if (o.cool2 <= 0 && st.beacons) { // a new place to hit, not always the same
                const float a = R() * 2 * PI, l = R(4, 34);
                o.aim = w->beacon[st.beacon0 + (int)(R() * st.beacons) % st.beacons] + V(sinf(a) * l, 0, cosf(a) * l), o.cool2 = 7;
            }
            c.fire = !own_;
        } else if (o.kind == C_QUAD) q.bail = true;
        else if (o.run == 1 && flat(o.v) < 2.5f) o.run = 3; // supplies() lets them out
        else if (o.run == 2 && flat(o.v) < 2.5f) o.run = 4;
        else if (!o.run) q.bail = true;
        if (o.hp < hpOf(o) * .12f) q.bail = true;
    }
    // ---- the lights of a base: ten seconds to cut, fifteen to repair, five for an engineer
    void lights() {
        if (winner >= 0) return;
        float ram[SITES] = {};
        for (const Machine& o : m) // the siege ram does it from outside
            if (o.alive && o.kind == C_GIANT + 1 && left(o, GP_OWN) > 0)
                for (int i = 0; i < w->bases; i++) if (hold[i].owner >= 0 && hold[i].owner != o.crew && flat(o.p - w->site[i].p) < 170) ram[i] = 1.0f + o.crew;
        int who[SITES], own_[SITES];
        float fast[SITES] = {};
        for (int i = 0; i < SITES; i++) who[i] = own_[i] = -1;
        for (size_t k = 0; k < f.size(); k++) {
            const Fighter& q = f[k];
            if (!q.alive || q.at < 0 || q.at >= w->bases || q.ride >= 0 || !w->site[q.at].lit || len(q.p - w->site[q.at].power) > 3.6f || hold[q.at].owner < 0) continue;
            if (hold[q.at].owner == q.crew) { fast[q.at] = tmax(fast[q.at], q.job == J_ENGI ? 1 / 5.0f : 1 / 15.0f); if (own_[q.at] < 0 || (int)k == me) own_[q.at] = (int)k; }
            else if (who[q.at] < 0 || (int)k == me) who[q.at] = (int)k;
        }
        for (int i = 0; i < w->bases; i++) {
            Hold& h = hold[i];
            const Site& st = w->site[i];
            if (h.owner < 0 || !st.lit) { h.cut = h.work = 0, h.alarm = 0; continue; }
            const bool mine_ = me >= 0 && h.owner == f[me].crew;
            if (h.cut < 1) {
                const float by = who[i] >= 0 && own_[i] < 0 ? 1 / 10.0f : ram[i] > 0 ? 1 / 20.0f : 0;
                if (by > 0) {
                    if (h.work <= 0) { h.alarm = who[i] + 1; if (mine_) announce(h.owner, "ALARM: %s, SOMEBODY IS AT THE POWER", st.name), tell(S_LOCK, .6f, .6f); }
                    if (tick % 50 == 0) sound(S_LOCK, st.power + V(0, 2, 0), 1.2f, .7f);
                    if ((h.work += DT * by) >= 1) {
                        h.cut = 1, h.work = 0, sound(S_ZAP, st.power, 1.5f, .5f), sound(S_BOOM, st.power, .8f, .6f);
                        announce(h.owner, "%s: THE POWER IS OFF", st.name);
                        if (who[i] >= 0) { earn(who[i], 250, "POWER CUT"); if (who[i] == me) tally_(N_CUT), turn("YOU CUT THE POWER OF %s", st.name); }
                    }
                } else h.work = tmax(0.0f, h.work - DT * .1f);
            } else if (fast[i] > 0 && who[i] < 0) {
                if (tick % 30 == 0) sound(S_MEND, st.power, .7f, .8f);
                if ((h.work += DT * fast[i]) >= 1) {
                    h.cut = h.work = 0, h.alarm = 0, sound(S_SKIN, st.power, 1.2f, .7f), announce(h.owner, "%s: THE POWER IS BACK", st.name);
                    if (own_[i] >= 0) { earn(own_[i], 250, "POWER REPAIRED"); if (own_[i] == me) tally_(N_POWER); }
                }
            }
        }
    }
    int decided() { // has somebody won? A ring: 7 bases. The middle: the core for five minutes. A home: its fortress
        const int design = MAPDEF[w->map].design;
        if (design == D_HOME) return hold[0].owner != keeper && hold[0].owner >= 0 ? hold[0].owner : -1;
        if (design == D_CORE) {
            const int c = hold[0].owner;
            if (c != coreBy) { coreBy = c, coreT = 0; if (c >= 0) announce(-1, "%s HOLDS THE CORE. FIVE MINUTES", CREW[c]); }
            else if (c >= 0) coreT += DT;
            return c >= 0 && coreT >= COREHOLD ? c : -1;
        }
        for (int c = 0; c < CREWS; c++) if (owned(c) >= WIN) return c;
        return -1;
    }
    void letOut(int k) {
        Machine& o = m[k];
        for (int& s_ : o.seat) {
            if (s_ < 0) continue;
            const int i = s_;
            leave(i), f[i].safe = 2, f[i].goal = -1, f[i].markAge = 0;
            if (o.driver == me && me >= 0) tally_(N_RIDE), earn(me, 15, "DROPPED OFF");
        }
    }
    void supplies() {
        const float n = (float)many();
        for (int c = 0; c < CREWS; c++) {
            if (out[c]) continue;
            Hold& h = hold[camp(c)];
            h.store = tmin(6000.0f, h.store + DT * 11 * n * (noHome[c] ? .5f : 1));
            for (int i = 0; i < w->bases; i++) if (hold[i].owner == c) hold[i].store = tmin(tmax(2000.0f, hold[i].store), hold[i].store + DT * .5f * n);
            if ((truckT[c] -= DT) < 0) truckT[c] = R(20, 30) / n, sendTruck(c);
            // the generals save up for a giant; yours leaves the first one to you for a while, if you may have one
            fund[c] += DT * 3000 / (7 * 60.0f) * (noHome[c] ? 0 : 1);
            const bool waits = me >= 0 && f[me].crew == c && opensAt(40, prestige) <= rankOf(xp) && clock < 11 * 60;
            if (fund[c] >= 3000 && !waits && tick % 300 == c * 60 && giantUsed[c] < giantsMay(c) && !giantsOut(c)) {
                const int i = anybody(c);
                if (i >= 0) {
                    rise(i, w->site[camp(c)].spawn[0], 0, J_CREWMAN), f[i].goal = w->site[aim_[c][0]].beacon0;
                    if (callGiant(c, giantOf(c, (int)(R() * 3) % 3), i) >= 0) fund[c] = 0;
                }
            }
        }
        for (size_t k = 0; k < rideAt.size(); k++) { // who waits for passengers
            Machine& o = m[rideAt[k]];
            if (o.leaveT > 0) o.leaveT -= DT;
            if (!o.alive || o.run != 1 || o.leaveT <= 0 || o.driver < 0 || freeSeat(o) < 0) o.leaveT = 0, rideAt[k] = rideAt.back(), rideAt.pop_back(), k--;
        }
        for (size_t k = 0; k < m.size(); k++) {
            Machine& o = m[k];
            if (!o.alive || isGiant(o.kind) || (o.kind != C_TRUCK && o.kind != C_DROP)) continue;
            const bool carry_ = o.load > 0 || (o.owner == me && me >= 0 && o.back_ == BK_SUPPLY);
            if (o.run == 3) { // there: everybody out, everything out
                if (o.back_ == BK_SUPPLY && o.load > 0) {
                    const float by = tmin(o.load, 60 * DT);
                    if (o.dest >= 0 && hold[o.dest].owner == o.crew) hold[o.dest].store = tmin(3000.0f, hold[o.dest].store + by), o.load -= by;
                    else o.load = 0;
                    if (o.load > 0) continue;
                }
                letOut((int)k), o.run = 2;
                if (o.from < 0 || flat(w->site[o.from].p - o.p) > 2600) o.run = 4;
            } else if (o.run == 4) { // home: the machine goes back into the store, its driver back into the war
                for (int c = 1; c < SEATS; c++) if (o.seat[c] >= 0) { const int i = o.seat[c]; leave(i), f[i].goal = -1, f[i].markAge = 0; } // whoever rode back with it gets out first
                if (o.driver == me && me >= 0) leave(me);
                if (o.driver >= 0 && o.driver != me) {
                    const int d = o.driver;
                    unseat(d), f[d].alive = false, f[d].body = 0, f[d].wait = 1;
                }
                o.alive = false;
                if (o.from >= 0 && hold[o.from].owner == o.crew) hold[o.from].store += CRAFT[o.kind].cost * .5f;
            } else if (o.driver == me && me >= 0 && !o.run) { // yours: it loads where it came from and unloads anywhere else
                if (flat(o.v) < 2.5f && o.riders() > 1 && o.parked + (o.kind == C_TRUCK) > 0) {
                    int at = -1;
                    for (int i = 0; i < w->bases; i++) if (hold[i].owner != o.crew && flat(w->site[i].p - o.p) < 230) at = i;
                    if (at >= 0) for (int& s_ : o.seat) if (s_ >= 0 && !f[s_].mate) { const int i = s_; leave(i), f[i].safe = 2, f[i].goal = -1, tally_(N_RIDE), earn(me, 15, "DROPPED OFF"); }
                }
                if (!carry_ && o.back_ != BK_SUPPLY) continue;
                for (int i = 0; i < w->sites; i++) {
                    if (hold[i].owner != o.crew || flat(w->site[i].dock - o.p) > 13 || flat(o.v) > 3) continue;
                    const float full = o.kind == C_DROP ? 250 : 500 * upg(o, V_OWN);
                    if ((i == o.from || i >= w->bases) && o.load < full && hold[i].store > 300) { const float by = tmin(full - o.load, 120 * DT); o.load += by, hold[i].store -= by; }
                    else if (i != o.from && i < w->bases && o.load > 0) {
                        const float by = tmin(o.load, 90 * DT);
                        o.load -= by, hold[i].store = tmin(3500.0f, hold[i].store + by);
                        if (o.load <= 0) earn(me, 350, "SUPPLY BROUGHT"), tally_(N_SUPPLY), o.load = 0;
                    }
                }
            }
        }
        // orders that have worked out
        if (me >= 0) {
            for (int g = 0; g < command_; g++) {
                Cmd& q = cmd[g];
                if (q.kind < 0) continue;
                q.t += DT;
                if (q.kind == OR_HOLD && q.site >= 0) {
                    if (hold[q.site].owner != f[me].crew) q = Cmd();
                    else if ((q.held += DT) > 180) workedOut(g);
                }
                if (q.kind == OR_TAKE && q.t > 600) q = Cmd();
            }
        }
    }
    // ---- somebody else's vehicle: three seconds at an empty one. A saboteur throws the driver out, in five
    int stealable() const {
        const Fighter& q = f[me];
        int at = -1;
        float b = 2.6f;
        for (size_t k = 0; k < m.size(); k++) {
            const Machine& o = m[k];
            if (!o.alive || o.crew == q.crew || isGiant(o.kind) || (o.riders() > 0 && (q.job != J_SABO || len(o.v) > 5)) || fabsf(o.p.y - q.p.y) > 4) continue;
            const float d = flat(o.p - q.p) - CRAFT[o.kind].rad;
            if (d < b) b = d, at = (int)k;
        }
        return at;
    }
    void steal() {
        if (me < 0) return;
        Fighter& q = f[me];
        const int at = q.alive && q.ride < 0 ? stealable() : -1;
        if (at < 0 || !q.c.hold) { stealAt = at, stealT = 0; return; }
        if (at != stealAt) stealT = 0;
        stealAt = at;
        Machine& o = m[at];
        const bool full = o.riders() > 0;
        if (tick % 30 == 0) sound(S_LOCK, o.p, full ? 1.5f : .8f, .8f);
        if ((stealT += DT / (full ? 5.0f : 3.0f)) < 1) return;
        stealT = 0;
        if (o.driver >= 0) { const int d = o.driver; leave(d), f[d].safe = 0, f[d].stun = 1; }
        for (int& s_ : o.seat) if (s_ >= 0) { const int i = s_; leave(i), f[i].safe = 0, f[i].stun = 1; }
        o.crew = q.crew, o.owner = -1, o.run = 0, o.dest = -1, o.leaveT = 0, board(me, at);
        earn(me, 300, "VEHICLE STOLEN"), tally_(N_STEAL), tell(S_MAGIN, .8f);
        announce(q.crew, "YOU STOLE A %s", craftName(o.kind, o.make));
    }
    void strikeTower() { // the fourth prestige: once a battle a piece of the tower comes down where you point
        if (me < 0 || prestige < 4 || struck) { tell(S_NO, .5f); return; }
        struck = true, sup.push_back({ B_TOWER, me, f[me].crew, 1, pointed(900), 7 });
        announce(-1, "SOMETHING FALLS FROM THE TOWER"), tell(S_LOST, 1, .5f);
    }

// giants.inl - part of struct Game: the nine giants. Each is made of pieces (PIECE in trades.h) with their own health; what a piece did is gone with it,
// and the heart can only be hurt when nothing else is left.
    bool war() const { return !range; }
    int officer(int i) const { // 1 the commander of a hundred, 2 the general of an army
        const int j = i % per;
        return i == me ? 0 : j == per - 1 ? 2 : j % 100 == 50 ? 1 : 0;
    }
    void turn(const char* fmt, ...) { // the last great thing that happened before a battle was over is what turned it
        if (winner >= 0) return;
        va_list a;
        va_start(a, fmt);
        vsnprintf(turning, sizeof turning, fmt, a);
        va_end(a);
        turnT = 5;
    }
    static constexpr float DOME = 34;
    static const Piece* pieces(int kind) { return PIECE[kind - C_GIANT]; }
    bool under(const Machine& o) const { return isGiant(o.kind) && o.lean > .7f; } // the drilling machine, below the ground
    void fit(Machine& o) { // new: every piece whole
        for (int j = 0; j < GPARTS; j++) o.part[j] = pieces(o.kind)[j].name ? o.hp * pieces(o.kind)[j].share : 0;
    }
    float left(const Machine& o, int what) const { // how much of its guns, its legs, ... still works: 0..1
        float n = 0, all = 0;
        for (int j = 0; j < GPARTS; j++)
            if (pieces(o.kind)[j].name && pieces(o.kind)[j].what == what) all++, n += o.part[j] > 0;
        return all > 0 ? n / all : 0;
    }
    bool bare(const Machine& o) const { return left(o, GP_GUN) + left(o, GP_MOVE) + left(o, GP_OWN) <= 0; } // only the heart is left
    void mendGiant(Machine& o, float n) { // only what still stands can be repaired
        for (int j = 0; j < GPARTS; j++) {
            const float full = CRAFT[o.kind].hp * pieces(o.kind)[j].share;
            if (o.part[j] > 0 && o.part[j] < full) { o.part[j] = tmin(full, o.part[j] + n); break; }
        }
    }
    bool giantHit(const Machine& e, vec3 p, vec3 d, float& t, vec3& n) const {
        if (under(e)) return false;
        bool any = false;
        const Xf x = aimXf(e.p, e.yaw);
        const float co = cosf(e.yaw), si = sinf(e.yaw);
        for (int j = 0; j < GPARTS; j++) {
            const Piece& P = pieces(e.kind)[j];
            if (P.name && e.part[j] > 0 && World::hitBox({ mul(x, P.c), P.h, e.yaw, co, si, false }, p, d, t, n)) any = true;
        }
        const Craft& K = CRAFT[e.kind];
        if (World::hitBox({ e.p + V(0, K.mid, 0), K.half * .70f, e.yaw, co, si, false }, p, d, t, n)) any = true;
        if (e.kind == C_GIANT + 7 && left(e, GP_OWN) > 0) { // the dome: from outside nothing gets in
            const vec3 o = p - e.p;
            const float c = dot(o, o) - DOME * DOME, b = dot(o, d), a = dot(d, d), q = b * b - a * c;
            if (c > 0 && b < 0 && q > 0) {
                const float s_ = (-b - sqrtf(q)) / a;
                if (s_ < t) t = s_, n = norm(o + d * s_), any = true;
            }
        }
        return any;
    }
    void hurtGiant(int k, float dmg, int by, int gun, vec3 at) {
        Machine& o = m[k];
        if (under(o)) return;
        const vec3 r_ = at - o.p;
        const vec3 l = V(r_.x * cosf(o.yaw) - r_.z * sinf(o.yaw), r_.y, r_.x * sinf(o.yaw) + r_.z * cosf(o.yaw));
        const bool open_ = bare(o), dome = o.kind == C_GIANT + 7 && left(o, GP_OWN) > 0 && len(r_) > DOME - 2;
        int best = -1;
        float b = 1e9f;
        for (int j = 0; j < GPARTS; j++) {
            const Piece& P = pieces(o.kind)[j];
            if (!P.name || o.part[j] <= 0 || (P.what == GP_HEART && !open_) || (dome && P.what != GP_OWN)) continue;
            const vec3 a = V(tmax(0.0f, fabsf(l.x - P.c.x) - P.h.x), tmax(0.0f, fabsf(l.y - P.c.y) - P.h.y), tmax(0.0f, fabsf(l.z - P.c.z) - P.h.z));
            if (len(a) < b) b = len(a), best = j;
        }
        if (best < 0) return;
        if (!dome) dmg *= lerpf(1, .35f, smooth(.5f, 5, b)); // plates between the pieces hold a lot
        o.part[best] -= dmg, o.flash = .1f;
        float sum = 0;
        for (float q : o.part) sum += tmax(0.0f, q);
        o.hp = tmax(1.0f, sum);
        if (by == me && me >= 0 && dmg >= .5f) landed(1, k, at, dmg, false, o.part[best] <= 0);
        if (dmg > 60) sound(dome ? S_ZAP : S_CLANG, at, 1, R(.6f, .8f));
        if (o.part[best] > 0) return;
        const Piece& P = pieces(o.kind)[best];
        const vec3 c = mul(aimXf(o.p, o.yaw), P.c);
        boom(c, 3.2f);
        for (int j = 0; j < 14; j++) spark(c, V(R(-12, 12), R(4, 18), R(-12, 12)), R(1.2f, 2.6f), .5f, .3f, V(.12f, .10f, .09f), 1, 7, 0, .2f, -14);
        if (P.what == GP_HEART) { o.hp = 0, wreckIt(k, by, gun); return; }
        if (by >= 0) earn(by, 400, "PIECE DESTROYED");
        if (by == me && me >= 0) tally_(N_PIECE);
        announce(o.crew, "%s: %s LOST", craftName(o.kind, o.make), P.name);
        if (bare(o)) announce(-1, "THE HEART OF %s LIES OPEN", craftName(o.kind, o.make));
    }
    void fallen(int k, int by) {
        const Machine& o = m[k];
        for (int j = 0; j < 7; j++) boom(o.p + V(R(-1, 1) * CRAFT[o.kind].half.x, CRAFT[o.kind].mid + R(-4, 6), R(-1, 1) * CRAFT[o.kind].half.z), R(2, 5));
        announce(-1, "%s OF THE %s IS DOWN", craftName(o.kind, o.make), CREW[o.crew]);
        turn("%s BROUGHT DOWN %s", by >= 0 ? CREW[f[by].crew] : "THE LAND", craftName(o.kind, o.make));
        if (me >= 0 && f[me].crew != o.crew && flat(f[me].p - o.p) < 600) wrecks.push_back(o.kind), tally_(N_GIANT), earn(me, 500, "GIANT DOWN");
        shake = tmax(shake, clampf(1.2f - flat(o.p - ear) / 500, 0, 1));
    }
    int giantsOut(int crew) const { int n = 0; for (const Machine& o : m) n += o.alive && isGiant(o.kind) && o.crew == crew; return n; }
    int giantsMay(int crew) const { return noHome[crew] ? 0 : me >= 0 && f[me].crew == crew && prestige >= 8 ? 2 : 1; }
    int callGiant(int crew, int kind, int driver) { // it rolls out of the landing toward the front
        int k = -1;
        for (size_t j = 0; j < m.size() && k < 0; j++) if (!m[j].alive) k = (int)j;
        if (k < 0) return -1;
        const vec3 c = w->site[camp(crew)].p, go = w->site[aim_[crew][0]].p - c;
        Machine& o = m[k];
        o = Machine(), o.alive = true, o.kind = kind, o.crew = o.make = crew, o.p = c + norm(V(go.x, 0, go.z)) * (SITE_R + 50);
        o.p.y = w->heightAt(o.p.x, o.p.z) + (isAir(kind) ? 30.0f : 0), o.old = o.p, o.yaw = o.oldYaw = o.tyaw = aimYaw(go), o.from = camp(crew), o.cool = 6;
        if (driver == me && me >= 0) o.owner = me, memcpy(o.lvl, vlvl[kind], sizeof o.lvl), o.skin = vskin[crew][kind];
        o.hp = hpOf(o), o.aim = o.beam = o.p + go, fit(o);
        giantUsed[crew]++;
        announce(crew, "%s IS IN THE FIELD", craftName(kind, crew));
        for (int e = 0; e < CREWS; e++) if (e != crew && me >= 0 && f[me].crew == e) announce(e, "ENEMY GIANT: %s", craftName(kind, crew)), tell(S_LOST, .8f, .6f);
        if (driver >= 0) { if (f[driver].ride >= 0) unseat(driver); board(driver, k); }
        return k;
    }
    void driveGiant(int k, const Ctl& c) {
        Machine& o = m[k];
        const Craft& K = CRAFT[o.kind];
        const int n = o.kind - C_GIANT;
        const bool air = isAir(o.kind), digs = n == 3;
        const float legs = left(o, GP_MOVE), deep = o.lean;
        if (o.driver >= 0 && o.driver == me) o.aim = pointed(900);
        o.act = tmax(0.0f, o.act - DT);
        // the way it goes: it turns slowly and never stops at once
        const float top = K.speed * upg(o, V_ENGINE) * (digs && deep > .5f ? 3.4f : 1) * tmax(air ? .35f : 0.0f, legs);
        o.yaw -= c.side * (n == 4 ? .34f : .20f) * (legs > 0 || air ? 1 : 0) * DT;
        vec3 want = aimDir(o.yaw, 0) * (clampf(c.fwd, -.5f, 1) * top);
        o.v.x = approach(o.v.x, want.x, 1.6f * DT), o.v.z = approach(o.v.z, want.z, 1.6f * DT);
        vec3 p = o.p + V(o.v.x, 0, o.v.z) * DT;
        const float edge = World::HALF - 90;
        p.x = clampf(p.x, -edge, edge), p.z = clampf(p.z, -edge, edge);
        if (!air && deep < .7f)
            for (int i = 0; i < w->sites; i++) { // the ground ones stay outside the walls
                const float no = w->map == MAP_CORE && i == 0 ? 215.0f : SITE_R + K.rad * (n == 4 ? .2f : .7f);
                const vec3 a = V(p.x - w->site[i].p.x, 0, p.z - w->site[i].p.z);
                if (flat(a) < no && flat(a) > .1f) p.x = w->site[i].p.x + a.x / flat(a) * no, p.z = w->site[i].p.z + a.z / flat(a) * no;
            }
        float y = 0;
        for (int i = 0; i < 5; i++) {
            const float a = o.yaw + i * PI / 2, r_ = i ? K.half.z * .7f : 0;
            y += w->heightAt(p.x + sinf(a) * r_, p.z + cosf(a) * r_) / 5;
        }
        if (air) y += (n == 6 ? 58.0f : n == 5 ? 46.0f : 42.0f) * (.35f + .65f * legs) + 2 * sinf(o.age * .3f);
        if (digs) {
            if (c.power && o.heat <= 0 && legs > 0) o.ramp = o.ramp > .5f ? 0.0f : 1.0f, o.heat = 4, sound(S_BIGBOOM, o.p, 1.4f, .5f);
            o.lean = approach(o.lean, o.ramp, DT * .4f), y -= 15 * o.lean;
            if (o.lean > .05f && o.lean < .95f && tick % 2 == 0) spark(V(p.x + R(-7, 7), w->heightAt(p.x, p.z), p.z + R(-9, 9)), V(R(-3, 3), R(3, 9), R(-3, 3)), 1.6f, 1, 4, V(sky.pal[0][3], sky.pal[1][3], sky.pal[2][3]) * .8f, .7f, 3, 0, 1, -4);
            if (o.lean > .9f && tick % 6 == 0) spark(V(p.x, w->heightAt(p.x, p.z) + .2f, p.z), V(R(-2, 2), 2, R(-2, 2)), 1.2f, .8f, 2.6f, V(sky.pal[0][3], sky.pal[1][3], sky.pal[2][3]), .5f, 3, 0, 1); // a furrow gives it away
        }
        p.y = o.age < .1f ? y : approach(o.p.y, y, (air ? 5.0f : 7.0f) * DT);
        const float gone = flat(p - o.p);
        o.p = p, o.walk += gone, o.parked = flat(o.v) < .7f && o.age > 5 && o.lean < .1f;
        if (n == 4 ? fabsf(o.walk - o.trod) > 5 : fabsf(o.walk - o.trod) > 2.5f && !air) { // you hear and feel it long before you see it
            o.trod = o.walk, sound(S_WALK, o.p, n == 4 ? 3.5f : 2.2f, n == 4 ? .42f : .55f, o.v);
            shake = tmax(shake, clampf(.35f - len(o.p - ear) * .003f, 0, .35f));
        }
        if (tick % 40 == k % 40) sound(air ? S_FLY : S_HUM, o.p, 3, .3f + .04f * n, o.v);
        if (deep < .5f && !air) {
            int what;
            land()->crush(p, K.rad * 1.05f, &what), runOver(k, 0);
            for (Made& q : made) if (flat(q.p - p) < K.rad) q.hp = 0;
            for (size_t j = 0; j < m.size(); j++) // small things are pushed aside, and do not like it
                if ((int)j != k && m[j].alive && !isGiant(m[j].kind) && !isAir(m[j].kind) && flat(m[j].p - p) < K.rad) {
                    const vec3 a = norm(V(m[j].p.x - p.x, 0, m[j].p.z - p.z) + V(.01f, 0, 0));
                    m[j].p.x += a.x * 6 * DT, m[j].p.z += a.z * 6 * DT;
                    if (m[j].crew != o.crew) dent((int)j, 500 * DT, o.driver, G_RAMMED, p);
                }
        }
        // ---- what it does
        const int boss = o.driver;
        const bool can = boss >= 0 && o.lean < .1f;
        const float sharp = power(o, V_GUN), guns = left(o, GP_GUN);
        const Xf x = aimXf(o.p, o.yaw);
        if (c.power && n == 0 && o.heat <= 0 && can) o.act = 8 * upg(o, V_OWN), o.heat = 45, sound(S_MAGIN, o.p, 2, .4f); // every gun at once
        if (c.power && n == 4 && o.heat <= 0 && can && legs > 0) o.heat = 10, boom(o.p + V(0, 1, 0), 3), blast(o.p + V(0, 1, 0), 18, 260, boss, o.crew, G_RAMMED);
        if (K.gun == G_BROAD && can && c.fire && o.cool <= 0 && guns > 0) {
            int j = o.run;
            for (int tries = 0; tries < GPARTS; tries++) { j = (j + 1) % GPARTS; if (pieces(o.kind)[j].name && pieces(o.kind)[j].what == GP_GUN && o.part[j] > 0) break; }
            o.run = j;
            const Piece& P = pieces(o.kind)[j];
            const Gun& G = GUN[G_BROAD];
            vec3 from = mul(x, P.c), to = o.aim - from;
            const float fly_ = len(to) / G.speed;
            vec3 d = norm(to + V(0, .5f * G.fall * fly_ * fly_, 0));
            from = from + d * (tmax(P.h.x, P.h.z) + 2.5f);
            float many_ = 0;
            for (int q = 0; q < GPARTS; q++) many_ += pieces(o.kind)[q].name && pieces(o.kind)[q].what == GP_GUN && o.part[q] > 0;
            o.cool = 1 / (G.rate * 2 * many_ * (o.act > 0 && n == 0 ? 2 : 1));
            o.gcool = .35f, o.back_ = j;
            fire(G_BROAD, from, d, boss, o.crew, k, G.aim, sharp), boom(from, .8f);
            if (boss == me && me >= 0) shake = tmax(shake, .25f);
        }
        if (n == 2 && guns > 0) { // the long arm: it has to stand, and then it takes its time
            const bool still = flat(o.v) < .3f && can;
            o.phase = still && o.cool <= 0 ? tmin(1.0f, o.phase + DT / 5 * upg(o, V_OWN) * (.4f + .6f * left(o, GP_OWN))) : tmax(0.0f, o.phase - DT);
            if (o.phase > .05f && o.phase < 1 && tick % 30 == 0) sound(S_LOCK, o.p, 2.4f, .4f + o.phase * .6f);
            if (o.phase >= 1 && c.fire) {
                const vec3 from = mul(x, V(0, 15, 34)), d = norm(o.aim - from);
                o.phase = 0, o.cool = 14;
                fire(G_RAIL, from, d, boss, o.crew, k, 0, sharp), boom(from, 3.5f);
                for (int j = 0; j < 40; j++) spark(from + d * (j * 9.0f), V(R(-.4f, .4f), R(-.2f, .6f), R(-.4f, .4f)), R(.8f, 1.6f), .5f, 1.4f, V(1, .7f, .45f), .7f, 3, 1.5f, 1);
                shake = tmax(shake, clampf(.9f - len(from - ear) * .002f, 0, .9f));
            }
        }
        if (n == 5 && can && c.fire && o.cool <= 0 && guns > 0) { // the hive lets one go
            Near4 best;
            nearest(best, o.aim, 95, o.crew, [&](int e, float d) { return unseen(f[e], d) ? 1e9f : d; });
            o.cool = .9f / (guns * 3) / upg(o, V_OWN);
            if (best.k[0] >= 0) {
                int j = (int)(R() * 3) % 3;
                while (o.part[j] <= 0) j = (j + 1) % 3;
                fire(G_DRONE, mul(x, pieces(o.kind)[j].c + V(0, -4, 0)), norm(V(R(-1, 1), -.3f, R(-1, 1))), boss, o.crew, k, 0, sharp);
                shot.back().prey = best.k[(int)(R() * 4) % 4], sound(S_JUMP, o.p, 1.2f, .5f);
                if (shot.back().prey < 0) shot.back().prey = best.k[0];
            }
        }
        if (n == 8) { // one slow beam
            vec3 to = o.aim - o.beam;
            const float far_ = flat(to), stepp = 15 * upg(o, V_OWN) * DT;
            if (far_ > .1f) o.beam += V(to.x, 0, to.z) * tmin(1.0f, stepp / far_);
            const vec3 a = V(o.beam.x - o.p.x, 0, o.beam.z - o.p.z);
            if (flat(a) > 260) o.beam = o.p + a * (260 / flat(a));
            const vec3 lens_ = mul(x, V(0, -13.5f, 0)), d = V(o.beam.x, w->heightAt(o.beam.x, o.beam.z), o.beam.z) - lens_;
            o.phase = approach(o.phase, can && c.fire && guns > 0 ? 1.0f : 0.0f, DT * .8f);
            o.beam.y = (lens_ + d * w->cast(lens_, d * .999f)).y;
            const vec3 hit_ = lens_ + d * w->cast(lens_, d * .999f);
            if (o.phase > .6f) {
                if (tick % 6 == 0) {
                    each(hit_, 5, [&](int i) { if (f[i].crew != o.crew && f[i].alive && f[i].ride < 0 && len(f[i].p - hit_) < 4.5f) wound(i, 17 * sharp * (1 + left(o, GP_OWN)) * .7f, boss, G_BEAM, hit_ + V(0, 3, 0)); });
                    for (size_t j = 0; j < m.size(); j++) if (m[j].alive && m[j].crew != o.crew && flat(m[j].p - hit_) < CRAFT[m[j].kind].rad + 4 && m[j].p.y - hit_.y < 30) dent((int)j, 42 * sharp, boss, G_BEAM, hit_);
                    sound(S_BURN, hit_, 1.5f, .4f);
                }
                if (!quiet) spark(hit_, V(R(-5, 5), R(2, 11), R(-5, 5)), R(.3f, .8f), .3f, .05f, V(.7f, .88f, 1), 1, 0, 5, 1, -9), spark(hit_, V(R(-1, 1), 3, R(-1, 1)), 1.4f, .8f, 2.6f, V(.2f, .19f, .18f), .5f, 3, 0, 1);
            }
        }
        // what is broken burns
        for (int j = 0; j < GPARTS; j++)
            if (pieces(o.kind)[j].name && o.part[j] <= 0 && o.lean < .3f && (tick + j * 3) % 9 == 0) spark(mul(x, pieces(o.kind)[j].c), V(R(-1, 1), 3, R(-1, 1)), 2.4f, 1, 4.5f, V(.07f, .065f, .06f), .6f, 3, 0, .8f, .7f);
        o.gcool = tmax(-1.0f, o.gcool);
        ends(k);
    }
    void botGiant(int i) { // whoever steers one of them: to the base that is to be taken, and from there at whatever moves
        Fighter& q = f[i];
        Machine& o = m[q.ride];
        Ctl& c = q.c;
        const int n = o.kind - C_GIANT, at = aim_[o.crew][0];
        const vec3 goal = w->site[at].p, to = goal - o.p;
        const float away = flat(to), halt = n == 2 ? 640.0f : n == 6 ? 40.0f : n == 5 || n == 8 ? 120.0f : 165.0f;
        const float e = wrapAngle(aimYaw(to) - o.yaw);
        c.side = clampf(-e * 2.5f, -1, 1);
        c.fwd = away > halt ? clampf(1.3f - fabsf(e), 0, 1) : 0;
        if (n == 3) {
            const bool down = o.ramp > .5f;
            if ((!down && away > 420 && o.age > 12 && o.heat <= 0) || (down && away < 185)) c.power = tick % 30 == i % 30;
            if (down) c.fwd = clampf(1.3f - fabsf(e), 0, 1);
        }
        if ((n == 0 || n == 4) && away < 300 && R() < .002f) c.power = true;
        vec3 want = goal;
        const bool enemy = hold[at].owner != o.crew;
        if (q.foeCraft >= 0 && m[q.foeCraft].alive) want = m[q.foeCraft].p + V(0, CRAFT[m[q.foeCraft].kind].mid, 0);
        else if (q.foe >= 0 && f[q.foe].alive) want = f[q.foe].p + V(0, .5f, 0);
        else if (w->site[at].beacons) want = w->beacon[w->site[at].beacon0 + (tick / 400) % w->site[at].beacons] + V(0, 2, 0);
        const float far_ = flat(want - o.p);
        o.aim = o.aim + (want - o.aim) * tmin(1.0f, 1.2f * DT);
        c.fire = far_ < (n == 2 ? 900.0f : 300.0f) && (enemy || q.foe >= 0 || q.foeCraft >= 0);
    }

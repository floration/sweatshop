// drive.inl - part of struct Game: who sits where, what flies, and the rocket artillery. What rolls is in Game::drive.
    bool hasGun2(const Machine& o) const { return CRAFT[o.kind].gun2 >= 0 && (o.kind != C_TRUCK || o.back_ == BK_FLAK); }
    void seats_(int k) { // everybody on board goes where the machine goes; the second seat has a gun of its own
        Machine& o = m[k];
        for (int s_ = 0; s_ < SEATS; s_++) {
            const int i = s_ ? o.seat[s_] : o.driver;
            if (i < 0) continue;
            Fighter& q = f[i];
            q.p = o.p, q.yaw = q.c.yaw, q.pitch = q.c.pitch, q.v = o.v, q.ground = false;
            q.power = tmax(0.0f, q.power - DT);
            if (q.active > 0) q.active -= DT;
            if (q.job == J_CREWMAN) { // repairs it while it drives
                if (q.power <= 0 && (q.person ? q.c.power : o.hp < hpOf(o) * .6f)) q.active = TRADE[J_CREWMAN].last * ARMY[q.crew].last, q.power = TRADE[J_CREWMAN].wait * ARMY[q.crew].wait, sound(S_MEND, o.p, .8f, .7f);
                if (q.active > 0 && !isGiant(o.kind)) o.hp = tmin(hpOf(o), o.hp + 45 * DT);
            }
        }
        const int i = o.seat[1];
        if (i < 0 || !hasGun2(o)) { o.gyaw = lerpf(o.gyaw, o.gyaw + wrapAngle(o.yaw - o.gyaw), .05f), o.gpitch *= .95f; return; }
        const Ctl& c = f[i].c;
        o.gyaw += clampf(wrapAngle(c.yaw - o.gyaw), -4 * DT, 4 * DT);
        o.gpitch = clampf(approach(o.gpitch, c.pitch, 4 * DT), o.kind == C_SHIP || o.kind == C_DROP ? -1.35f : -.25f, o.kind == C_SHIP ? .15f : 1.3f);
        if (o.kind == C_DROP && fabsf(wrapAngle(o.gyaw - o.yaw)) < .5f) return; // not through the cockpit
        if (!c.fire || o.gcool > 0) return;
        const Gun& G = GUN[CRAFT[o.kind].gun2];
        o.gcool = 1 / G.rate;
        fire(CRAFT[o.kind].gun2, outside(o, muzzle2(o)), aimDir(o.gyaw, o.gpitch), i, o.crew, k, G.aim, power(o, V_GUN2));
    }
    void runOver(int k, float from) { // whoever stands in the way of something fast and heavy
        Machine& o = m[k];
        const float s_ = flat(o.v);
        if (s_ < from && !isGiant(o.kind)) return;
        const Craft& K = CRAFT[o.kind];
        const bool round_ = o.kind == C_GIANT + 4; // on legs: whoever is under it
        const float near_ = .5f + s_ * DT * 2;
        for (int c = 0; c < CREWS; c++)
            if (c != o.crew) eachOf(c, o.p, K.half.z + K.half.x + 1, [&](const Body& b) {
                Fighter& q = f[b.k];
                if (!q.alive || q.ride >= 0 || fabsf(q.p.y - o.p.y) > 3 || q.calm < .3f) return;
                if (round_ ? flat(q.p - o.p) > K.rad * .8f : boxGap(toHull(aimXf(o.p, o.yaw), V(q.p.x, o.p.y, q.p.z)), V(0, 0, 0), K.half) > near_) return;
                wound(b.k, isGiant(o.kind) ? 400 : s_ * 11, o.driver, G_RAMMED, o.p - norm(o.v) * 3);
            });
    }
    // ---- in the air. You control tilt, turn and power, not where it goes: it has weight, and the pilot's guns point where the nose points
    void fly(int k, const Ctl& c) {
        Machine& o = m[k];
        const Craft& K = CRAFT[o.kind];
        const bool wing = o.kind == C_INTER, drop_ = o.kind == C_DROP, has = o.driver >= 0;
        const float motor = upg(o, V_ENGINE) * ARMY[o.make].speed, sick = clampf(1 - o.hp / (hpOf(o) * .4f), 0, 1);
        o.power = approach(o.power, has ? 1.0f : 0.0f, DT / (has ? drop_ ? 3.0f : 2.0f : 6.0f));
        const float under = w->floorAt(V(o.p.x, o.p.y - K.half.y, o.p.z), .6f, 1.2f), land_ = under + K.half.y + .35f;
        const bool down = o.p.y < land_ + .25f;
        const float off = wrapAngle(c.yaw - o.yaw) + sick * .5f * sinf(o.age * 1.7f);
        const bool burn = c.sprint && o.boost > .05f;
        if (!wing) {
            const float rate = (drop_ ? .85f : 1.5f) * o.power;
            const float turn = has && !(down && c.up <= 0) ? clampf(off * 2.5f, -rate, rate) : 0;
            o.yaw += turn * DT;
            const float push = has && !down ? c.fwd * (c.sprint ? .36f : .27f) : 0;
            const float nose = has && !down ? clampf(c.pitch, -.62f, .42f) * (drop_ ? .35f : .85f) - push : 0, lean = has && !down ? -turn * .32f + c.side * .34f : 0;
            o.pitch = approach(o.pitch, nose, (drop_ ? .7f : 1.15f) * DT), o.roll += (lean - o.roll) * tmin(1.0f, (drop_ ? 1.6f : 2.6f) * DT);
            const vec3 fw = aimDir(o.yaw, 0), rt = V(-fw.z, 0, fw.x);
            const float gain = K.speed * .031f * motor * o.power;
            o.v += (fw * (-o.pitch * 27 + c.fwd * 7) + rt * (c.side * 10)) * ((down ? 0 : gain) * DT);
            const float drag = down ? 3.0f : .52f;
            o.v.x *= 1 - drag * DT, o.v.z *= 1 - drag * DT;
            const float tilt = fabsf(o.pitch) + fabsf(o.roll);
            float up = o.power > .95f ? c.up * (drop_ ? 9.0f : 12.0f) - tmax(0.0f, tilt - .40f) * 15 : down ? 0.0f : -10.0f; // steep means sinking
            if (has && down && o.power > .95f && c.fwd > .1f && c.up == 0 && f[o.driver].person) up = 5; // forward on the ground lifts it off as well
            if (!has) up = -9;
            o.v.y = approach(o.v.y, up, (o.power > .95f ? 9.0f : 14.0f) * DT);
        } else { // wings: no speed, no lift
            const vec3 n = aimDir(o.yaw, o.pitch);
            float s_ = dot(o.v, n);
            const float lift = smooth(14, 38, s_), high = o.p.y - w->heightAt(o.p.x, o.p.z), rate = (.35f + .85f * lift) * o.power;
            const float turn = has && !down ? clampf(off * 2.2f, -rate, rate) : 0;
            o.yaw += turn * DT, o.pitch = approach(o.pitch, down ? .06f : clampf(c.pitch, -1.1f, 1.0f) * (.3f + .7f * lift), (.3f + .9f * lift) * DT);
            o.roll += (clampf(-turn * 1.1f, -1.2f, 1.2f) - o.roll) * tmin(1.0f, 3.5f * DT);
            if (burn && c.fwd > 0) o.boost = tmax(0.0f, o.boost - DT * .45f);
            const float gas = !has || o.power < 1 ? 0 : c.fwd > .1f ? burn ? 1.35f : 1.0f : c.fwd < -.1f ? .22f : down ? 0 : .62f, top = K.speed * motor * gas;
            const float had = s_;
            s_ = approach(s_, top, (top > s_ ? 17.0f : 11.0f) * DT) - sinf(o.pitch) * 7 * DT;
            o.v += n * (s_ - had); // the engine pushes at full strength. Only the sideways part has to wait for the wings below
            vec3 want = aimDir(o.yaw, o.pitch) * tmax(0.0f, s_);
            if (lift < 1) { // near the ground the jets hold it up for a moment, higher up nothing does
                const float jets = has && o.power >= 1 && high < 30 ? (c.fwd > .1f || c.up > 0 ? 9.0f : -4.5f) : down ? 0 : -18;
                want.y += jets * (1 - lift);
            }
            o.v += (want - o.v) * tmin(1.0f, (1.2f + 2.4f * lift) * DT);
        }
        vec3 p = o.p + o.v * DT;
        const float was = len(o.v);
        bool wall_ = false;
        const vec3 nose_ = aimDir(o.yaw, o.pitch);
        rounds(o, [&](float ahead_, float r_) {
            const vec3 c0 = p + nose_ * ahead_ - V(0, K.half.y, 0);
            vec3 c1 = c0;
            if (w->shove(c1, tmin(r_, K.rad * .75f), K.half.y * 2, .4f)) p.x += c1.x - c0.x, p.z += c1.z - c0.z, wall_ = true;
        });
        if (wall_) {
            if (was > 11) dent(k, (was - 8) * (wing ? 11.0f : 7.0f), -1, -1, p), o.v = o.v * .25f;
        }
        if (!down) for (size_t j = 0; j < m.size(); j++) { // and out of each other
            const Machine& e = m[j];
            if ((int)j == k || !e.alive || !isAir(e.kind) || isGiant(e.kind)) continue;
            const vec3 d = p - e.p;
            const float l = len(d), room = (K.rad + CRAFT[e.kind].rad) * .9f;
            if (l < room) p += (l > .1f ? d * (1 / l) : V((int)j < k ? 1.0f : -1.0f, 0, 0)) * tmin(room - l, 6 * DT);
        }
        if (p.y < land_) {
            const float hard = -o.v.y - 7, fast = flat(o.v) - (wing ? 40 : 15);
            if (hard > 0 || fast > 0) dent(k, (tmax(0.0f, hard) * 24 + tmax(0.0f, fast) * 14) / (drop_ ? upg(o, V_OWN) : 1), -1, -1, p);
            p.y = lerpf(p.y, land_, .5f), o.v.y = tmax(0.0f, o.v.y);
            o.pitch *= .9f, o.roll *= .9f;
            if (wing) o.v.x *= 1 - 1.5f * DT, o.v.z *= 1 - 1.5f * DT;
        }
        const float top = w->heightAt(p.x, p.z) + FLIGHT;
        if (p.y > top) p.y = top, o.v.y = tmin(0.0f, o.v.y);
        o.p = p, o.walk += DT * (.3f + 1.6f * o.power + was * .03f), o.parked = down && was < 1;
        o.tyaw = o.yaw, o.tpitch = o.pitch;
        if (has) {
            if (tick % 20 == k % 20) sound(S_FLY, o.p, drop_ ? .75f : .55f, (drop_ ? .55f : wing ? 1.25f : .8f) * (.6f + .4f * o.power) + was * .006f, o.v);
            if (o.kind == C_SHIP && c.power && o.heat <= 0 && f[o.driver].job != J_CREWMAN) { // flares: whatever follows it follows them
                o.heat = 18, sound(S_FIZZ, o.p, 1);
                for (Shot& q : shot) if (q.lock == k) q.lock = -1;
                if (lockOn == k) lockT = 0;
                for (int j = 0; j < 14; j++) spark(o.p, o.v * .5f + V(R(-12, 12), R(-4, 6), R(-12, 12)), R(1.5f, 2.6f), .35f, .1f, V(1, .8f, .5f), 1, 0, 6, .8f, -6);
            }
            if (c.fire && o.cool <= 0 && K.gun >= 0) {
                const Gun& G = GUN[K.gun];
                o.cool = 1 / G.rate, o.pitch += .0035f; // and it pushes the nose up
                fire(K.gun, outside(o, muzzle(o)), aimDir(o.yaw, o.pitch), o.driver, o.crew, k, G.aim, power(o, V_GUN));
            }
            if (c.alt && o.kind == C_SHIP && o.cool2 <= 0) o.cool2 = 1 / GUN[G_ROCKETS].rate, fire(G_ROCKETS, outside(o, muzzle(o, true)), aimDir(o.yaw, o.pitch), o.driver, o.crew, k, .4f, power(o, V_GUN));
        }
        if (wing && burn && !down && !quiet) spark(o.p - aimDir(o.yaw, o.pitch) * 3.6f, o.v * .6f, .12f, .5f, .15f, V(1, .6f, .25f), 1, 0, 4);
        if (!quiet && !down && o.p.y - under < 12 && tick % 4 == 0) { // it blows up what lies about
            const float a = R(-PI, PI);
            spark(V(o.p.x + sinf(a) * 3, under + .3f, o.p.z + cosf(a) * 3), V(sinf(a) * 9, .6f, cosf(a) * 9), 1, .6f, 2, V(sky.pal[0][3], sky.pal[1][3], sky.pal[2][3]), .25f, 3, 0, 2);
        }
        ends(k);
    }
    // ---- rocket artillery: 120 to 900 m, standing still, over whatever lies between
    static constexpr float LOB = 1.02f; // it always throws at this angle and changes the charge
    static float charge(float d, float dy, float fall) { return sqrtf(tmax(200.0f, fall * d * d / (2 * cosf(LOB) * cosf(LOB) * tmax(d * .2f, d * tanf(LOB) - dy)))); }
    void salvo(int k, const Ctl& c) {
        Machine& o = m[k];
        o.act = flat(o.v) < .6f && fabsf(c.fwd) + fabsf(c.side) < .1f ? o.act + DT : 0;
        if (o.ammo <= 0) {
            if (o.cool <= 0) o.ammo = 12, sound(S_MAGIN, o.p, 1, .6f);
            return;
        }
        if (o.act < 1.2f) return;
        if (o.driver == me && me >= 0) o.aim = pointed(900);
        const vec3 to = o.aim - o.p;
        const float d = flat(to);
        if (d < 120 || d > 930) return;
        const float off = wrapAngle(aimYaw(to) - o.tyaw);
        o.tyaw += clampf(off, -2 * DT, 2 * DT), o.tpitch = approach(o.tpitch, LOB, 2.5f * DT);
        if (!c.fire || o.cool > 0 || fabsf(off) > .04f || o.tpitch < LOB - .1f) return;
        const Gun& G = GUN[G_ARTY];
        o.cool = 1 / G.rate;
        if (--o.ammo <= 0) o.cool = 17 / upg(o, V_OWN);
        fire(G_ARTY, muzzle(o), aimDir(o.tyaw, LOB), o.driver, o.crew, k, G.aim, power(o, V_GUN), charge(d, to.y, G.fall) / G.speed);
        if (o.driver == me) shake = tmax(shake, .2f);
    }

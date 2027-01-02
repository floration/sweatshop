// works.inl - part of struct Game: gadgets, what a mason builds, walls of light, sensors, marking, blood.
    // ---- gore
    void bleed(const Fighter& q, vec3 from, float dmg) {
        if (!gore || quiet || flat(q.p - ear) > 90) return;
        const vec3 d = norm(q.p + V(0, 1.1f, 0) - from), c = q.p + V(0, 1.15f, 0);
        for (int k = 0; k < tmin(9, 2 + (int)(dmg / 12)); k++) spark(c, d * R(1, 5) + V(R(-1.4f, 1.4f), R(-.4f, 2.4f), R(-1.4f, 1.4f)), R(.35f, .7f), .05f, R(.10f, .26f), V(.30f, .012f, .010f), .9f, 3, 0, 2, -9);
        if (R() < tmin(1.0f, dmg / 40)) {
            vec3 n, p = c + d * R(.1f, 1.5f) + V(R(-.5f, .5f), 0, R(-.5f, .5f));
            const float t = w->cast(p, V(0, -3, 0), &n);
            if (t < 1) { if (stain.size() >= 260) stain.erase(stain.begin()); stain.push_back({ p + V(0, -3 * t + .015f, 0), n, R(.14f, .34f) + tmin(.35f, dmg * .004f), 0 }); }
        }
    }
    void torn(int i, int by, int gun, bool head_) { // big guns take something off
        Fighter& q = f[i];
        q.gone_ = 0;
        if (!gore || quiet || range || flat(q.p - ear) > 140) return;
        if (gun < 0) return;
        const Gun& g = GUN[gun];
        const bool burst_ = g.splash > 2 || gun == G_RAMMED;
        if (head_ && g.dmg >= 60) q.gone_ |= 1;
        if (burst_) { for (int k = 0; k < 5; k++) if (R() < (k ? .34f : .15f)) q.gone_ |= 1 << k; }
        else if (g.dmg * g.pellets >= 90 && !head_ && R() < .5f) q.gone_ |= 2 << ((int)(R() * 4) & 3);
        const vec3 away = by >= 0 && by != i ? norm(q.p - f[by].p + V(0, .3f, 0)) : V(0, 1, 0);
        for (int k = 0; k < 5; k++) {
            if (!(q.gone_ >> k & 1)) continue;
            const float side = k == 1 || k == 3 ? .25f : -.25f;
            const vec3 c = q.p + aimDir(q.yaw + PI / 2, 0) * (k ? side : 0) + V(0, k == 0 ? 1.6f : k < 3 ? 1.2f : .6f, 0);
            if (bits.size() >= 70) bits.erase(bits.begin());
            bits.push_back({ c, away * R(2, 6) + V(R(-2, 2), R(3, 7), R(-2, 2)) + q.v * .5f, R(-PI, PI), R(-9, 9), 0, k, q.crew });
            for (int j = 0; j < 7; j++) spark(c, away * R(0, 3) + V(R(-2, 2), R(1, 4), R(-2, 2)), R(.4f, .8f), .07f, R(.15f, .35f), V(.28f, .01f, .01f), .9f, 3, 0, 1.5f, -9);
        }
        vec3 n;
        const float t = w->cast(q.p + V(0, .8f, 0), V(0, -2.5f, 0), &n);
        if (t < 1) { if (stain.size() >= 260) stain.erase(stain.begin()); stain.push_back({ q.p + V(0, .8f - 2.5f * t + .018f, 0), n, R(.5f, .8f) + .1f * (q.gone_ != 0), 0 }); }
    }
    void mended(int by, int n) {
        earn(by, (float)n, "MENDED");
        if (by == me && me >= 0) tally_(N_MEND);
    }
    // ---- the gadgets
    void gadget(int i, int which) {
        Fighter& q = f[i];
        const int kind = which ? q.gad2 : q.gad;
        int& n = which ? q.nades2 : q.nades;
        if (kind < 0) return;
        if (kind == GD_ROCKET) { // that one is a weapon of its own
            if (q.slot != SL_TUBE) q.slot = SL_TUBE, q.swap = .34f * weight(gunOf(q, SL_TUBE)), q.reload = 0, q.nadeCool = .4f, q.fired = true;
            if (i == me) press = 0, load = false, tell(S_SWAP, .6f);
            return;
        }
        if (n <= 0) { if (i == me) tell(S_NO, .4f), q.nadeCool = .4f; return; }
        const vec3 e = eye(q), d = aimDir(q.yaw, q.pitch);
        if (kind == GD_HOOK) {
            vec3 to = e + d * 60;
            const float t = w->cast(e, to - e);
            q.nadeCool = .5f;
            if (t >= 1 || i != me) { if (i == me) tell(S_NO, .4f); return; }
            n--, hookAt = e + (to - e) * (t - .006f), hookT = 3.2f, tell(S_BOLT, .9f, 1.3f), sound(S_CLANG, hookAt, .6f, 1.6f);
            return;
        }
        n--, q.nadeCool = 1.2f;
        const vec3 up = norm(d + V(0, .18f, 0));
        nade.push_back({ ahead(q, up, .6f), up * 19.0f + q.v * .6f, i, q.crew, kind == GD_FRAG ? 2.2f : kind == GD_SMOKE ? 1.3f : 6.0f, kind == GD_FRAG ? (int)TH_FRAG : kind == GD_SMOKE ? (int)TH_SMOKE : TH_SENSOR });
        sound(S_JUMP, q.p, .4f, 1.5f);
    }
    static bool lends(int job) { return job == J_JUMP || job == J_MEDIC || job == J_HEAVY || job == J_SHIELD; } // these abilities can be borrowed
    void borrowed(const Ctl& c) { // the ninth prestige: while your own ability is not ready yet, the key does the second one
        Fighter& q = f[me];
        power2 = tmax(0.0f, power2 - DT * (ups[U_FUEL] ? 1.33f : 1));
        const Army& A = ARMY[q.crew];
        if (prestige < 9 || second < 0 || second == q.job || !lends(second) || !c.power || power2 > 0) return;
        if (q.power <= 0 || q.power > TRADE[q.job].wait * A.wait - .3f) return;
        const Trade& T = TRADE[second];
        if (second == J_JUMP) q.v = aimDir(q.yaw, tmax(.12f, q.pitch)) * 15 + V(0, 2, 0), q.ground = false, q.p.y += .1f, sound(S_BURN, q.p, 1, .7f);
        if (second == J_HEAVY) q.shield = maxShield(q) + 90, q.active = tmax(q.active, T.last * A.last), sound(S_SKIN, q.p, .7f);
        if (second == J_SHIELD && !plant(me, T.last * A.last)) return;
        if (second == J_MEDIC) {
            sound(S_MEND, q.p, .9f, .8f);
            eachOf(q.crew, q.p, 9, [&](const Body& b) { if (f[b.k].alive) f[b.k].hp = tmin((float)hpMax(f[b.k]), f[b.k].hp + 55); });
        }
        power2 = T.wait * A.wait;
    }
    // ---- mark what you look at
    void point_() {
        const Fighter& q = f[me];
        const vec3 e = q.ride >= 0 ? m[q.ride].p + V(0, 3, 0) : eye(q), d = aimDir(q.yaw, q.pitch);
        int who = -1, what = -1;
        float b = .9975f;
        for (int c = 0; c < CREWS; c++)
            if (c != q.crew) eachOf(c, q.p, 260, [&](const Body& z) {
                if (!f[z.k].alive || unseen(f[z.k], len(z.p - q.p))) return;
                const vec3 to = z.p + V(0, 1.1f, 0) - e;
                const float a = dot(to, d) / tmax(len(to), .1f) + (len(to) < 30 ? .002f : 0);
                if (a > b && w->clear(e, e + to)) b = a, who = z.k;
            });
        b = .992f;
        for (size_t k = 0; k < m.size() && who < 0; k++) {
            if (!m[k].alive || m[k].crew == q.crew || flat(m[k].p - q.p) > 900) continue;
            const vec3 to = m[k].p + V(0, CRAFT[m[k].kind].mid, 0) - e;
            const float a = dot(to, d) / tmax(len(to), .1f);
            if (a > b) b = a, what = (int)k;
        }
        if (who < 0 && what < 0) { tell(S_NO, .25f); return; }
        tell(S_TICK, .8f, 1.3f);
        if (who >= 0) { f[who].shown = 10, f[who].marked = me; return; }
        m[what].shown = 15;
        for (size_t k = 0; k < f.size(); k++) // whoever is near and has something against it goes for it
            if (f[k].alive && !f[k].person && f[k].crew == q.crew && f[k].foe < 0 && has(f[k], SL_TUBE) && flat(f[k].p - m[what].p) < 200) f[k].foeCraft = what, f[k].seen = 0;
    }
    // ---- the mason
    static int workBoxes(int kind, Box* o) { // the blocks of each, in its own space, standing on the ground
        int n = 0;
        auto b = [&](vec3 c, vec3 h, bool floor_ = false) { o[n++] = { c, h, 0, 1, 0, floor_ }; };
        if (kind == W_LOW) b(V(0, .55f, 0), V(1.6f, .55f, .22f));
        if (kind == W_HIGH) b(V(0, .62f, 0), V(1.8f, .62f, .24f)), b(V(0, 2.2f, 0), V(1.8f, .4f, .24f)), b(V(1.55f, 1.5f, 0), V(.25f, .35f, .24f)), b(V(-1.55f, 1.5f, 0), V(.25f, .35f, .24f));
        if (kind == W_RAMP) for (int k = 0; k < 6; k++) b(V(0, .2f * (k + 1), -2 + .8f * k), V(1.2f, .2f * (k + 1), .4f));
        if (kind == W_NEST) b(V(0, .6f, 1.4f), V(2, .6f, .25f)), b(V(1.8f, .6f, 0), V(.25f, .6f, 1.4f)), b(V(-1.8f, .6f, 0), V(.25f, .6f, 1.4f));
        if (kind == W_TOWER) {
            b(V(0, 4.9f, 0), V(1.9f, .12f, 1.9f), true), b(V(0, 5.45f, 1.8f), V(1.9f, .43f, .1f)), b(V(1.8f, 5.45f, 0), V(.1f, .43f, 1.9f)), b(V(-1.8f, 5.45f, 0), V(.1f, .43f, 1.9f));
            for (int k = 0; k < 4; k++) b(V(k & 1 ? 1.7f : -1.7f, 2.4f, k & 2 ? 1.7f : -1.7f), V(.13f, 2.4f, .13f));
            for (int k = 0; k < 9; k++) b(V(0, .5f * (k + 1) - .06f, -6.4f + .5f * k), V(.55f, .06f, .26f));
        }
        if (kind == W_BUNKER) {
            b(V(0, .6f, 2), V(2.6f, .6f, .25f)), b(V(0, 2.35f, 2), V(2.6f, .35f, .25f)), b(V(2.4f, 1.35f, 0), V(.25f, 1.35f, 2.2f)), b(V(-2.4f, 1.35f, 0), V(.25f, 1.35f, 2.2f));
            b(V(1.6f, 1.35f, -2), V(1, 1.35f, .25f)), b(V(-1.6f, 1.35f, -2), V(1, 1.35f, .25f)), b(V(0, 2.82f, 0), V(2.7f, .14f, 2.3f), true);
        }
        if (kind == W_TRAPS) b(V(0, .8f, 0), V(2.6f, .8f, .7f));
        return n;
    }
    bool fitsAt(int kind, vec3 p, float yaw) const { // is there room for it?
        Box b[20];
        const int n = workBoxes(kind, b);
        for (int i = 0; i < w->sites; i++) if (World::inside(w->site[i].room, p + V(0, 1, 0), 4.5f) || flat(p - w->site[i].power) < 3 || flat(p - w->site[i].dock) < 6) return false;
        for (int i = 0; i < n; i++) {
            const vec3 q = p + V(b[i].c.x * cosf(yaw) + b[i].c.z * sinf(yaw), 0, -b[i].c.x * sinf(yaw) + b[i].c.z * cosf(yaw));
            if (fabsf(w->heightAt(q.x, q.z) - p.y) > 1.3f && fabsf(w->floorAt(q + V(0, .5f, 0), .2f) - p.y) > 1.3f) return false;
            if (!w->room(q, .3f, p.y + .7f, p.y + 2)) return false;
        }
        for (const Machine& o : m) if (o.alive && flat(o.p - p) < CRAFT[o.kind].rad + 2.5f && fabsf(o.p.y - p.y) < 5) return false;
        return true;
    }
    void stand_(Made& q) { // done: its blocks stand in the world from now on
        Box b[20];
        const int n = workBoxes(q.kind, b);
        const float co = cosf(q.yaw), si = sinf(q.yaw);
        for (int i = 0; i < n; i++) q.box.push_back(land()->raise({ q.p + V(b[i].c.x * co + b[i].c.z * si, b[i].c.y, -b[i].c.x * si + b[i].c.z * co), b[i].h, q.yaw, co, si, b[i].floor }));
        q.done = 1, sound(S_CLANG, q.p, .9f, .8f);
        for (int i = 0; i < 12; i++) spark(q.p + V(R(-2, 2), .2f, R(-2, 2)), V(R(-1, 1), R(.5f, 1.5f), R(-1, 1)), 1, .4f, 1.3f, V(sky.pal[0][3], sky.pal[1][3], sky.pal[2][3]), .5f, 3, 0, 2);
        if (q.by == me && me >= 0) earn(me, 15 + WORK[q.kind].secs * 2, "BUILT"), tally_(N_BUILT);
    }
    bool raised = false; // the trigger is still down from the last thing you began
    bool raise_(int i, float k, vec3& at) { // the tool in the hands of a mason
        Fighter& q = f[i];
        const float fast = q.active > 0 ? 3.0f : 1.0f;
        for (Made& o : made) {
            const Work& W = WORK[o.kind];
            if (o.crew != q.crew || len(o.p - q.p) > 6.5f || (o.done >= 1 && o.hp >= W.hp)) continue;
            at = o.p + V(0, W.half.y * tmin(1.0f, o.done + .2f), 0);
            if (q.person && dot(norm(at - eye(q)), aimDir(q.yaw, q.pitch)) < .45f) continue;
            if (o.done < 1) {
                o.done += k * fast / W.secs, o.hp = W.hp * tmin(1.0f, .2f + o.done);
                if (o.done >= 1) o.hp = W.hp, stand_(o);
            } else o.hp = tmin(W.hp, o.hp + W.hp * .12f * k);
            return true;
        }
        if (i != me || raised) return false;
        raised = true;
        if (!workOk || stuff < WORK[work].stuff) { tell(S_NO, .5f); return false; }
        stuff -= WORK[work].stuff;
        int mine_ = 0;
        for (size_t j = 0; j < made.size(); j++) mine_ += made[j].by == me;
        if (mine_ >= 24) for (Made& o : made) if (o.by == me && o.done >= 1) { o.hp = 0; break; } // the oldest goes
        made.push_back({ work, q.crew, me, workAt, workYaw, WORK[work].hp * .2f, 0, {}, 0 }), tell(S_BOLT, .6f);
        return true;
    }
    void botWall(int i) { f[i].wall = 5; } // it is put down in works_, one after the other
    void works_(int i) { // everybody on foot, each tick
        Fighter& q = f[i];
        if (q.job == J_CREWMAN && q.active > 0) {
            for (Machine& o : m)
                if (o.alive && o.crew == q.crew && !isGiant(o.kind) && o.hp < hpOf(o) && len(o.p - q.p) < CRAFT[o.kind].rad + 4) {
                    o.hp = tmin(hpOf(o), o.hp + 45 * DT);
                    if (tick % 8 == 0) spark(mix(eye(q), o.p + V(0, 1, 0), R(.3f, .8f)), V(0, .6f, 0), .3f, .07f, .02f, V(1, .8f, .4f), 1, 0, 3);
                    break;
                }
        }
        if (i == me) {
            const Ctl& c = q.c;
            stuff = tmin(100.0f, stuff + DT * (q.at >= 0 && hold[q.at].owner == q.crew ? 2.4f : .8f));
            if (!c.fire) raised = false;
            if (c.spot) point_();
            if (q.job == J_MASON && q.slot == SL_TOOL) {
                const vec3 e = eye(q), d = aimDir(q.yaw, clampf(q.pitch, -1.2f, .1f)), to = d * 7;
                vec3 p = e + to * (w->cast(e, to) * .97f);
                const float far_ = flat(p - q.p), least = WORK[work].half.z + 1.1f;
                if (far_ < least) p = q.p + aimDir(q.yaw, 0) * least;
                p.y = w->floorAt(V(p.x, q.p.y + .8f, p.z), .2f);
                workAt = p, workYaw = q.yaw, workOk = fabsf(p.y - q.p.y) < 3 && fitsAt(work, p, workYaw);
            }
            return;
        }
        if (q.wall <= 0 || q.job != J_MASON) return;
        for (const Made& o : made) if (o.by == i && o.done < 1) return;
        int n = 0;
        for (const Made& o : made) n += o.crew == q.crew && !(me >= 0 && o.by == me);
        const int kind = R() < .6f ? W_LOW : W_NEST;
        const vec3 p0 = q.p + aimDir(q.yaw, 0) * (WORK[kind].half.z + 1.2f), p = V(p0.x, w->heightAt(p0.x, p0.z), p0.z);
        if (n >= 30 || !fitsAt(kind, p, q.yaw)) { q.wall = 0; return; }
        q.wall = WORK[kind].secs + .5f, made.push_back({ kind, q.crew, i, p, q.yaw, WORK[kind].hp * .2f, 0, {}, 0 });
    }
    void chipMade(vec3 at, int crew, float dmg) {
        for (Made& q : made) {
            if (q.done < 1 || q.crew == crew || len(q.p - at) > 9) continue;
            for (int b : q.box) if (World::inside(w->box[b], at, .12f)) { q.hp -= dmg, q.flash = .12f; return; }
        }
    }
    bool throughOwn(const Fighter& q, vec3& p) const { // as World::shove, but what its own side has built does not stand in its way
        const Made* near_[6];
        int n = 0;
        for (const Made& o : made) if (o.done >= 1 && n < 6 && (o.crew == q.crew || q.stuck > 2) && flat(o.p - p) < 9) near_[n++] = &o;
        if (!n) return false;
        for (int id : w->cell(p.x, p.z)) {
            bool own_ = false;
            for (int k = 0; k < n; k++) for (int b : near_[k]->box) own_ = own_ || b == id;
            const Box& b = w->box[id];
            if (own_ || b.c.y + b.h.y <= p.y + .62f || b.c.y - b.h.y >= p.y + 1.8f) continue;
            vec3 a = World::toBox(b, p - b.c);
            const float dx = b.h.x + .36f - fabsf(a.x), dz = b.h.z + .36f - fabsf(a.z);
            if (dx <= 0 || dz <= 0) continue;
            if (dx < dz) a.x += a.x < 0 ? -dx : dx;
            else a.z += a.z < 0 ? -dz : dz;
            const vec3 o = World::fromBox(b, V(a.x, 0, a.z));
            p.x = b.c.x + o.x, p.z = b.c.z + o.z;
        }
        return true;
    }
    void works() { // what has been put up, thrown down or torn off
        for (size_t i = 0; i < screen.size(); i++) {
            Screen& q = screen[i];
            q.t -= DT, q.flash = tmax(0.0f, q.flash - DT);
            if (q.t > 0 && q.hp > 0) continue;
            if (q.hp <= 0) for (int k = 0; k < 20; k++) spark(q.p + V(R(-2, 2), R(.3f, 2.4f), R(-2, 2)), V(R(-3, 3), R(-1, 3), R(-3, 3)), R(.3f, .7f), .1f, .02f, CREWCOL[q.crew], 1, 0, 3, 1);
            sound(S_FIZZ, q.p, .7f, 1.4f), screen[i] = screen.back(), screen.pop_back(), i--;
        }
        for (size_t i = 0; i < sensor.size(); i++) {
            if ((sensor[i].t -= DT) <= 0) { sensor[i] = sensor.back(), sensor.pop_back(), i--; continue; }
            if (tick % 40 == 0 && me >= 0 && sensor[i].crew == f[me].crew) {
                each(sensor[i].p, 45, [&](int k) { if (f[k].alive && f[k].crew != sensor[i].crew && len(f[k].p - sensor[i].p) < 45) { f[k].shown = tmax(f[k].shown, 1.0f); if (sensor[i].by == me) f[k].marked = me; } });
                sound(S_TICK, sensor[i].p, .4f, 1.6f);
            }
        }
        if (me >= 0 && !range && tick % 60 == 0) // a relay of yours sees everybody around it
            for (int i = 0; i < w->bases; i++)
                if (w->site[i].kind == K_LIGHT && hold[i].owner == f[me].crew && hold[i].cut < 1) each(w->site[i].p, 180, [&](int k) { if (f[k].alive && f[k].crew != f[me].crew) f[k].shown = tmax(f[k].shown, 1.3f); });
        for (size_t i = 0; i < made.size(); i++) {
            Made& q = made[i];
            q.flash = tmax(0.0f, q.flash - DT);
            if (q.done < 1 && (q.by < 0 || !f[q.by].alive)) q.hp -= 20 * DT; // nobody goes on with it
            if (q.hp > 0) continue;
            for (int b : q.box) land()->fell(b);
            if (q.done >= 1) {
                sound(S_BOOM, q.p, .7f, .7f);
                for (int k = 0; k < 16; k++) spark(q.p + V(R(-2, 2), R(.2f, 1.6f), R(-2, 2)), V(R(-4, 4), R(1, 6), R(-4, 4)), R(.7f, 1.6f), R(.1f, .28f), .1f, V(.30f, .28f, .25f), 1, 7, 0, .3f, -14);
                for (int k = 0; k < 8; k++) spark(q.p + V(R(-2, 2), .5f, R(-2, 2)), V(R(-1, 1), R(.5f, 2), R(-1, 1)), 1.8f, .8f, 2.5f, V(.45f, .42f, .38f), .5f, 3, 0, 1.5f);
            }
            made.erase(made.begin() + i), i--;
        }
        for (size_t i = 0; i < stain.size(); i++) if ((stain[i].t += DT) > 60) stain.erase(stain.begin() + i), i--;
        for (size_t i = 0; i < bits.size(); i++) {
            Chunk_& q = bits[i];
            if ((q.t += DT) > 24) { bits.erase(bits.begin() + i), i--; continue; }
            if (q.spin == 0) continue;
            q.v.y -= 16 * DT, q.yaw += q.spin * DT;
            vec3 n;
            const float t = w->cast(q.p, q.v * DT, &n);
            if (t < 1) {
                const float a = dot(q.v, n);
                q.v = (q.v - n * a) * .6f - n * (a * .25f), q.spin *= .6f;
                if (len(q.v) < 1.2f) q.spin = 0, q.n = w->normalAt(q.p.x, q.p.z),q.p.y = w->floorAt(q.p + V(0, .2f, 0), .1f) + .07f;
            } else q.p += q.v * DT;
            if (tick % 3 == 0 && q.t < 1) spark(q.p, V(0, 0, 0), .5f, .04f, .09f, V(.28f, .01f, .01f), .8f, 3, 0, 1, -6);
        }
        World* l = land();
        for (size_t i = 0; i < l->falling.size(); i++) { // trees take two seconds to come down
            Prop& q = l->prop[l->falling[i]];
            q.fall = tmin(1.0f, q.fall + DT * (.12f + 1.4f * q.fall));
            if (q.fall >= 1) sound(S_DIRT, q.p, 1.2f, .4f), l->falling[i] = l->falling.back(), l->falling.pop_back(), i--;
        }
    }

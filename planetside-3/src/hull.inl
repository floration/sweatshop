// hull.inl - part of struct Game: the body of a vehicle for everything that touches it. Shots hit the model itself, tilted and turned as you see it;
// explosions, hands and feet measure from its block (CRAFT half and mid). And who takes which seat.
    static Xf frameOf(const Machine& o) { return aimXf(o.p, o.yaw, o.pitch, o.roll); }
    static vec3 toHull(const Xf& x, vec3 p) { const vec3 d = p - x.t; return V(dot(d, x.x), dot(d, x.y), dot(d, x.z)); }
    template <class F> void hullParts(const Machine& o, F put) const { // put(mesh, where): the same places as in Stage::machine and Stage::giant
        const Xf x = frameOf(o);
        if (isGiant(o.kind)) {
            const int n = o.kind - C_GIANT, base = M_GIANT0 + n * (GPARTS + 1);
            const float time = tick * DT;
            put(base, x);
            for (int j = 0; j < GPARTS; j++) {
                const Piece& P = PIECE[n][j];
                if (!P.name || o.part[j] <= 0) continue;
                Xf a = aimXf(P.c, 0);
                if (P.what == GP_GUN && (n == 0 || n == 1 || n == 3 || n == 4 || n == 6 || n == 7)) {
                    const vec3 l = toHull(x, o.aim - (mul(x, P.c) - x.t));
                    const float limit = n == 0 && j != 2 ? 2.2f : n == 0 ? 3.2f : n == 7 ? .6f : 1.5f;
                    a = aimXf(P.c, clampf(n == 0 && j == 2 && o.driver < 0 ? PI : aimYaw(l), -limit, limit), clampf(atan2f(l.y, tmax(1.0f, flat(l))) + .05f, -.7f, .5f));
                }
                if (n == 8 && P.what == GP_MOVE) a = aimXf(P.c, time * (j == 1 ? .25f : -.35f));
                if (n == 8 && P.what == GP_OWN) a = aimXf(P.c, time * .12f);
                put(base + 1 + j, mul(x, a));
            }
            if (n == 4)
                for (int i = 0; i < 6; i++) { // its legs, as they stand
                    const int s = i & 1 ? 1 : -1, r_ = i / 2;
                    if (o.part[2 + r_] <= 0) continue;
                    const float go = clampf(flat(o.v) / 1.2f, 0, 1);
                    float ph = o.walk / 11 + ((r_ + (s > 0)) & 1) * .5f;
                    ph -= floorf(ph);
                    const float off = ph < .6f ? lerpf(3.3f, -3.3f, ph / .6f) : lerpf(-3.3f, 3.3f, smooth(.6f, 1, ph)), up = ph < .6f ? 0 : sinf((ph - .6f) / .4f * PI) * 5 * go;
                    const vec3 h = mul(x, V(s * 5.9f, 15.5f, (1 - r_) * 6.5f));
                    vec3 foot = mul(x, V(s * 14.0f, 0, (1 - r_) * 9.5f + off));
                    foot.y = w->heightAt(foot.x, foot.z) + up;
                    const vec3 b = V(foot.x - h.x, 0, foot.z - h.z), k = models::joint(h, foot, models::STILT_A, models::STILT_B, norm(b) + V(0, 1.4f, 0)), e = k + norm(foot - k) * models::STILT_B;
                    put(M_STILT0, models::hang(h, k, x.z)), put(M_STILT0 + 1, models::hang(k, e, x.z));
                }
            return;
        }
        static const int ADD[CRAFTS] = { -1, 0, -1, 1, -1, 2, 3, -1, -1 };
        if (ADD[o.kind] >= 0) put(M_ADD0 + ADD[o.kind] * 3 + o.make, x);
        auto wheels = [&](int mesh, float side, float y, const float* z, int n, int turning) {
            for (int i = 0; i < n * 2; i++) put(mesh, mul(x, aimXf(V(i & 1 ? side : -side, y, z[i / 2]), i / 2 < turning ? o.steer * (i / 2 ? .55f : 1) : 0)));
        };
        if (hasGun2(o)) put(o.kind == C_TRUCK ? M_FLAKGUN : o.kind == C_DROP ? M_DOORGUN : M_TOPGUN, aimXf(mul(x, mount2(o)), o.gyaw, o.gpitch));
        static const float QUAD[2] = { .84f, -.84f }, BUGGY_[2] = { 1.42f, -1.42f }, APC_[4] = { 2.25f, .75f, -.75f, -2.25f };
        float gp;
        switch (o.kind) {
        case C_QUAD: put(M_HULL0 + models::X_QUAD * 3 + o.make, x), wheels(M_WHEELQ, .58f, .36f, QUAD, 2, 1); break;
        case C_TRUCK: put(M_HULL0 + models::X_TRUCK * 3 + o.make, x), put(M_BACK0 + o.back_, x), wheels(M_WHEELB, 1.02f, .56f, models::TRUCKAXLE, 3, 1); break;
        case C_ARTY:
            put(M_HULL0 + models::X_ARTY * 3 + o.make, x), wheels(M_WHEELB, 1.04f, .56f, models::ARTYAXLE, 4, 2);
            put(M_ROCKETS0 + o.make, mul(x, aimXf(V(0, 2.3f, -1.4f), wrapAngle(o.tyaw - o.yaw), o.tpitch)));
            break;
        case C_DROP: put(M_HULL0 + models::X_DROP * 3 + o.make, x); break;
        case C_INTER: put(M_HULL0 + models::X_INTER * 3 + o.make, x); break;
        case C_SHIP: {
            const float lean = clampf(dot(o.v, x.z) * .016f, -.35f, .75f);
            put(M_SHIP, x);
            for (int s_ = -1; s_ <= 1; s_ += 2) put(M_FAN, mul(x, aimXf(V(s_ * 3.36f, .28f, -.02f), 0, -lean)));
            break;
        }
        case C_TANK: {
            const Xf u = onHull(o, gp);
            put(M_TANK, x), put(M_TANKTUR, u), put(M_ADD0 + 4 * 3 + o.make, u), put(M_TANKGUN, mul(u, aimXf(V(0, .42f, 1.15f), 0, gp)));
            break;
        }
        case C_BUGGY: {
            const Xf u = onHull(o, gp);
            put(M_BUGGY, x), put(M_BUGGYGUN, mul(u, aimXf(V(0, 0, 0), 0, gp))), wheels(M_WHEELS, .87f, .47f, BUGGY_, 2, 1);
            break;
        }
        default: {
            const Xf u = onHull(o, gp);
            const float a = o.ramp * 2.15f;
            put(M_APC, x), put(M_APCGUN, mul(u, aimXf(V(0, 0, 0), 0, gp))), wheels(M_WHEELB, 1.22f, .56f, APC_, 4, 2);
            put(M_RAMP, mul(x, Xf{ V(1, 0, 0), V(0, cosf(a), -sinf(a)), V(0, sinf(a), cosf(a)), V(0, .84f, -3.45f) }));
        }
        }
    }
    static bool hitTilted(const Xf& x, vec3 c, vec3 h, vec3 p, vec3 d, float& t) {
        vec3 n;
        return World::hitBox({ c, h, 0, 1, 0, false }, toHull(x, p), V(dot(d, x.x), dot(d, x.y), dot(d, x.z)), t, n);
    }
    bool hitCraft(const Machine& o, vec3 p, vec3 d, float& t) const { // the nearest place where this way of a shot meets it
        bool any = false;
        if (SHAPED) hullParts(o, [&](int mesh, const Xf& x) { any = SHAPE[mesh].hit(x, p, d, t) || any; });
        else {
            const Xf x = frameOf(o);
            const Craft& K = CRAFT[o.kind];
            any = hitTilted(x, V(0, K.mid, 0), K.half * (isGiant(o.kind) ? .7f : 1.0f), p, d, t);
            if (isGiant(o.kind)) for (int j = 0; j < GPARTS; j++) if (PIECE[o.kind - C_GIANT][j].name && o.part[j] > 0) any = hitTilted(x, PIECE[o.kind - C_GIANT][j].c, PIECE[o.kind - C_GIANT][j].h, p, d, t) || any;
        }
        return any;
    }
    static float boxGap(vec3 l, vec3 c, vec3 h) { return len(V(tmax(0.0f, fabsf(l.x - c.x) - h.x), tmax(0.0f, fabsf(l.y - c.y) - h.y), tmax(0.0f, fabsf(l.z - c.z) - h.z))); }
    float gapTo(const Machine& o, vec3 p) const { // meters from here to its side, 0 inside
        const vec3 l = toHull(frameOf(o), p);
        const Craft& K = CRAFT[o.kind];
        if (!isGiant(o.kind)) return boxGap(l, V(0, K.mid, 0), K.half);
        float b = boxGap(l, V(0, K.mid, 0), K.half * .7f);
        for (int j = 0; j < GPARTS; j++) if (PIECE[o.kind - C_GIANT][j].name && o.part[j] > 0) b = tmin(b, boxGap(l, PIECE[o.kind - C_GIANT][j].c, PIECE[o.kind - C_GIANT][j].h));
        return b;
    }
    static float edge(const Machine& o, float yaw) { // from its middle to its side, in that direction of the map
        const float a = yaw - o.yaw, s_ = fabsf(sinf(a)), c = fabsf(cosf(a));
        return tmin(CRAFT[o.kind].half.x / tmax(s_, .001f), CRAFT[o.kind].half.z / tmax(c, .001f));
    }
    template <class F> static void rounds(const Machine& o, F f_) { // the block from above as two or three circles in a row: f_(how far ahead of the middle, radius)
        const vec3 h = CRAFT[o.kind].half;
        const float r_ = tmin(h.x, h.z), off = h.z - r_;
        const int n = off < .1f ? 1 : off < r_ * 1.2f ? 2 : 3;
        for (int i = 0; i < n; i++) f_(n == 1 ? 0 : off - 2 * off * i / (n - 1), r_);
    }
    bool solid(const Machine& o) const { return o.alive && !under(o) && !(isGiant(o.kind) && (isAir(o.kind) || o.kind == C_GIANT + 4)); } // people cannot walk through it
    // somebody on foot at p comes up against vehicles: pushed out of their sides, carried on their roofs. Returns the height of the roof under the feet
    float bump(int i, vec3& p, vec3& carried) {
        Fighter& q = f[i];
        float roof = -1e9f;
        auto one = [&](const Machine& o) {
            const Craft& K = CRAFT[o.kind];
            const float far_ = K.half.z + K.half.x + 1;
            if (fabsf(o.p.x - p.x) > far_ || fabsf(o.p.z - p.z) > far_ || !solid(o)) return;
            const Xf x = frameOf(o);
            const vec3 l = toHull(x, p + V(0, .9f, 0));
            const float dx = K.half.x + .36f - fabsf(l.x), dz = K.half.z + .36f - fabsf(l.z), top = K.mid + K.half.y;
            if (dx <= 0 || dz <= 0 || l.y + .8f < K.mid - K.half.y || l.y - .9f > top + 4) return;
            auto deck = [&](vec3 at) { // the highest thing above or below this point
                const float y0 = o.p.y + top + 3.5f;
                float t = 1;
                const float down = top + K.half.y + 6;
                if (!SHAPED || !q.person || isGiant(o.kind)) return o.p.y + top;
                return hitCraft(o, V(at.x, y0, at.z), V(0, -down, 0), t) ? y0 - down * t : -1e9f;
            };
            const float h = deck(p);
            if (h > -1e8f && p.y > h - .5f) { // over it or on it
                roof = tmax(roof, h);
                if (p.y < h + .15f) carried = V(o.v.x, 0, o.v.z) * DT;
                return;
            }
            if (q.person && q.ground) { // on its roof already, and something higher stands in the way
                const float was = deck(q.p);
                if (was > -1e8f && fabsf(q.p.y - was) < .5f) { p.x = q.p.x, p.z = q.p.z, roof = tmax(roof, was), carried = V(o.v.x, 0, o.v.z) * DT; return; }
            }
            if (l.y - .9f > top - .3f) return; // above its edge, and nothing there
            const float most = .22f + flat(o.v) * DT * 1.5f, aside = q.person ? 0 : 2.6f * DT; // bots go round it
            const vec3 v = q.v;
            vec3 by;
            if (dx < dz) {
                const float along = dot(v, x.z);
                by = x.x * ((l.x < 0 ? -1.0f : 1.0f) * tmin(dx, most)) + x.z * ((fabsf(along) > .6f ? along : l.z) < 0 ? -aside : aside);
            } else {
                const float along = dot(v, x.x);
                by = x.z * ((l.z < 0 ? -1.0f : 1.0f) * tmin(dz, most)) + x.x * ((fabsf(along) > .6f ? along : l.x) < 0 ? -aside : aside);
            }
            p.x += by.x, p.z += by.z;
        };
        if (q.person) for (const Machine& o : m) one(o);
        else {
            if ((tick + i) % 8 == 0) { // bots only mind the nearest one, and look for it now and then
                float b = 14;
                q.beside_ = -1;
                for (size_t k = 0; k < m.size(); k++)
                    if (m[k].alive) { const float d = tmax(fabsf(m[k].p.x - p.x), fabsf(m[k].p.z - p.z)) - CRAFT[m[k].kind].half.z; if (d < b) b = d, q.beside_ = (int)k; }
            }
            if (q.beside_ >= 0) one(m[q.beside_]);
        }
        p += carried;
        return roof;
    }
    // ---- seats: 0 is the wheel, 1 the gun if it has one. Yours is whichever you like: an empty one, or a bot's, who then takes the one you leave
    int inSeat(const Machine& o, int chair) const { return chair ? o.seat[chair] : o.driver; }
    bool mayTake(const Machine& o, int chair) const { return chair >= 0 && chair < seatsOf(o) && (inSeat(o, chair) < 0 || !f[inSeat(o, chair)].person); }
    bool swapTo(int i, int chair) {
        Fighter& q = f[i];
        if (q.ride < 0) return false;
        const int k = q.ride, was = q.chair;
        Machine& o = m[k];
        if (chair == was || !mayTake(o, chair)) return false;
        const int other = inSeat(o, chair);
        const float yaw = o.tyaw, pitch = o.tpitch;
        if (o.driver == i || o.driver == other) o.driver = -1;
        for (int& s_ : o.seat) if (s_ == i || (other >= 0 && s_ == other)) s_ = -1;
        sit(i, k, chair);
        if (other >= 0) {
            Fighter& e = f[other];
            sit(other, k, was), e.foe = e.foeCraft = -1, e.seen = 0, e.think = 0;
            if (e.goal < 0) e.goal = goalFor(e);
        }
        o.tyaw = yaw, o.tpitch = pitch; // the turret stays where it pointed
        for (int j : { i, other }) if (j >= 0) f[j].yaw = f[j].chair == 1 && hasGun2(o) ? o.gyaw : yaw, f[j].pitch = f[j].chair == 1 && hasGun2(o) ? o.gpitch : pitch;
        return true;
    }
    int seatFor(int i, const Machine& o) const { // where somebody who climbs in sits down: a free seat, or for a person a bot's. -1 none
        const int s_ = freeSeat(o);
        if (s_ >= 0 || !f[i].person) return s_;
        for (int c = seatsOf(o) - 1; c >= 0; c--) if (mayTake(o, c)) return c;
        return -1;
    }
    bool climbIn(int i, int k) {
        const int s_ = seatFor(i, m[k]);
        if (s_ < 0) return false;
        const int other = inSeat(m[k], s_);
        if (other >= 0) leave(other), f[other].goal = -1;
        return sit(i, k, s_);
    }

    // strike.inc - part of struct Game: going for a strike. Letting go of the button is a decision, not a hit: you keep running after the ball, the
    // standing foot comes down beside it while the other leg is drawn back, and then the leg swings at where the ball is going to be. From there on
    // the swing can hardly be corrected. If somebody gets a foot to the ball first it is hit badly, or missed.
    static constexpr float PRE = 0.085f, STEP = 0.15f, STANCE = 0.62f;      // the swing, the last step, how far ahead the ball is when the boot meets it
    struct Plan { bool on = false; float t = 0, T = 0; int kicker = 1; vec3 at = { 0, 0, 0 }; } plan; bool chase = false; float waited = 0, pace = 0; int strikes = 0, misses = 0;
    void dropStrike() { plan = Plan(); chase = false; buffer = waited = 0; }

    // a ball on the ground that is not coming at you, and you are not running away from it
    bool canChase(const Ball& b) const {
        const vec3 r = flat(F(b.p) - pos); const float d = len(r), ws = len(wish); if (b.p.y - pos.y > 0.40 || b.p.y < pos.y - 0.4 || d > 4.5f || fabs(b.v.y) > 2) return false; if (d < 0.05f) return true;
        return dot(F(b.v), r) > -1.0f * d && (ws < 0.3f ? d < 2 || mine > 0 || own > 0 : dot(wish, r) > -0.3f * ws * d);
    }
    // the way to the ball, slowing down as you get there. The stick only says whether you still want it
    // It is run at a little to one side, so that it ends up in front of the stronger foot
    vec3 runUp(const Ball& b) const {
        const vec3 r = flat(F(b.p) - pos) - right() * (strong() ? 0.13f : -0.13f), u = len(r) > 0.05f ? norm(r) : fwd(), bv = F(W.rollSpeed(b)); const float e = len(r) - STANCE, lim = tmax(tmax(pace, (float)K.jog * 0.75f), len(wish)); vec3 g = bv + u * (plan.on ? e * 4 : tmax(e * 6, tmin(1.5f, len(wish)))); const float l = len(g); return l > lim ? g * (lim / l) : g;
    }
    vec3 willBe(const Ball& b, float t) const { return pos + vel * t + later(b, t); }
    static void follow_(vec3& at, vec3 to, float most) { const vec3 d = to - at; const float l = len(d); at = l > most ? at + d * (most / l) : to; }      // how quickly a leg that is on its way can still be corrected

    int footFor(float side) const { const int s = strong(); return (s ? side : -side) < -0.20f ? 1 - s : s; }      // the stronger foot, unless the ball is well over on the other side
    void letGo() {      // the button came up
        Ball& b = ball(); const float c = closing(b), d = ballDist(b); buffer = c > 2 ? clampf((d - (float)K.reach) / c + 0.2f, 0.4f, 0.8f) : 0.4f; bufPower = force(); waited = 0; plan = Plan(); chase = canChase(b); if (chase) buffer = 1.6f;
    }
    void swingAt(vec3 at, float pre, int foot_) { const int k = foot_ >= 0 ? foot_ : footFor(dot(at - pos, right())); if (!aimed && (type || mod)) { const Spec q = spec(k); aimX = q.x; aimY = q.y; } slipUp(k, at - pos); d3 vf, c = kickAim(vf, bufPower); spoil(c, vf, bufPower); startSwing(KICK, pre, c); sw.foot = lastFoot = k; sw.power = bufPower; sw.at = at; sw.v = ball().v; sw.vf = vf; dropStrike(); }      // a ball that somebody touches after this still gets the swing that was meant for the old one
    void tryStrike(float dt) {      // between letting go and the swing
        Ball& b = ball(); buffer -= dt; if (sw.kind) return;
        if (plan.on) { plan.t += dt; const float left = tmax(plan.T - plan.t, 0.0f) + PRE; follow_(plan.at, willBe(b, left), 5 * dt); if (plan.t >= plan.T) swingAt(plan.at, PRE, plan.kicker); else buffer = tmax(buffer, 0.1f); return; }
        const bool was_ = chase; chase = canChase(b); if (was_ && !chase) buffer = tmin(buffer, 0.5f);
        if (chase) {
            waited += dt; const vec3 r = flat(F(b.p) - pos); const float d = len(r), c = closing(b); if (d - tmax(c, 0.0f) * (STEP + PRE) > STANCE + 0.03f && !(d < 0.90f && waited > 0.35f)) return;
            // which foot stands and which one hits
            const float side = dot(willBe(b, STEP + PRE) - pos - vel * (STEP + PRE), right()); const int k = footFor(side); plan = Plan(); plan.on = true; plan.T = STEP; plan.kicker = k; plan.at = willBe(b, STEP + PRE); return;
        }
        // one that is flying or coming: the swing starts so that boot and ball meet. The longest one that finds it still in front of you, a hurried one if it is nearly past
        float pre = 0; const bool calm_ = len(F(b.v) - vel) < 3; for (float t : { 0.085f, 0.070f, 0.055f, 0.040f, 0.025f, 0.010f }) { vec3 r = later(b, t); if (meets(r) && (calm_ ? t > 0.05f || dot(r, fwd()) > -0.25f : dot(r, fwd()) > 0.15f)) { pre = t; break; } } if (pre == 0 && meets(later(b, 0.010f)) && dot(later(b, 0), fwd()) > -0.25f) pre = 0.010f;      // no leg gets round behind a ball that is behind you in no time
        if (pre > 0) swingAt(willBe(b, pre), pre, -1);
    }
    // the boot goes where the ball was expected. How far off that was moves the contact point, or leaves nothing to hit
    bool meetBall(const Ball& b, d3& c, const d3& vf) const {
        const vec3 r = F(b.p) - pos; if (!meets(r, 0.15f) || binned(b)) return false; d3 off = b.p - D(sw.at); const double l = len(off), slack = 0.07; if (l <= slack) return true; off = off * ((l - slack) / l);
        const d3 dir = norm(vf); const double along = dot(off, dir); if (along > 0.35) return false; const double R = W.P.radius; d3 q = (c - dir * dot(c, dir)) - (off - dir * along) * (1 / R); const double m = len(q); if (m > 1.35) return false; if (m > 0.95) q = q * (0.95 / m); c = q - dir * sqrt(tmax(0.0, 1 - dot(q, q))); return true;
    }

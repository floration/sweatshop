    // swing.inc - part of struct Game: what the boots do in a strike, the poses of art\strike_sheet.png in motion. The back foot pushes off its bent toes, the
    // leg is drawn back, whips through low over the grass, meets the ball with the stretched foot and follows through; the other boot stays where it stands and
    // rolls up on its toes. How high, how long, how far round and which way depends on the power, the running speed, the spot on the ball and the way it is sent.
    // All of this is only for the eye: when and where the ball is hit is settled in strike.inc.
    struct Blow { float x = 0, y = 0, pw = 0, run = 0; vec3 d = { 0, 0, -1 }, ball = { 0, 0, 0 }; bool miss = false; } blow;      // the spot on the ball in radii, how hard, how fast you run (1: sprinting), which way it goes, where the ball is
    enum Stage { REST, WIND, WHIP, AFTER, COCK };
    struct Leg { int stage = REST, foot = 0; float t = 0, T = 0, t0 = 0, a0 = 0, b0 = 0, y0 = 0; vec3 from = { 0, 0, 0 }, plant = { 0, 0, 0 }; bool push = false; } leg;
    struct Pose { vec3 at; float pitch, toe, yaw; };
    float roll[2] = { 0, 0 }, proll[2] = { 0, 0 }, tiptoe[2] = { 0, 0 };      // roll: the inner edge of the boot lifted, so that the sole faces inwards

    Blow blowOf(const d3& c, const d3& vf, float pw, vec3 at) const { Blow q; const d3 dir = norm(vf), r = norm(cross(dir, D(0, 1, 0)), D(right())), u = cross(r, dir); q.x = (float)dot(c, r); q.y = (float)dot(c, u); q.pw = clampf(pw, 0, 1); q.run = clampf(len(vel) / (float)K.sprint, 0, 1); const vec3 way = flat(F(vf)); q.d = len(way) > 1e-3f ? norm(way) : fwd(); q.ball = at; return q; }
    // how far behind the middle of the ball, along d, a boot has to stay that is off to the side of it by e
    float clear(vec3 e, vec3 d, float pitch_, float toe_, float yaw_) const {
        static const float S[26][3] = { { 0, 0, 0.177f }, { 0.030f, 0, 0.169f }, { -0.030f, 0, 0.169f }, { 0.043f, 0, 0.144f }, { -0.043f, 0, 0.144f }, { 0.047f, 0, 0.109f }, { -0.047f, 0, 0.109f }, { 0.044f, 0, 0.070f }, { -0.044f, 0, 0.070f }, { 0.039f, 0, 0.030f }, { -0.039f, 0, 0.030f }, { 0.034f, 0, -0.010f }, { -0.034f, 0, -0.010f }, { 0, 0.068f, 0.028f }, { 0, 0.066f, 0.045f }, { 0, 0.050f, 0.065f }, { 0, 0.040f, 0.090f }, { 0, 0.030f, 0.120f }, { 0, 0.020f, 0.150f }, { 0.036f, 0.022f, 0.110f }, { -0.036f, 0.022f, 0.110f }, { 0.036f, 0.028f, 0.070f }, { -0.036f, 0.028f, 0.070f }, { 0.030f, 0.036f, 0.025f }, { -0.030f, 0.036f, 0.025f }, { 0, -0.028f, 0.150f } };
        const float R = (float)W.P.radius; const vec3 rb = V(cosf(yaw_), 0, sinf(yaw_)); float D_ = -9; for (auto& s : S) { const vec3 w = e + bootPoint(V(0, 0, 0), yaw_, pitch_, toe_, s[1], s[2]) + rb * s[0]; const float k = dot(w, d), q = k * k - dot(w, w) + R * R; if (q > 0) D_ = tmax(D_, k + sqrtf(q)); } return D_ - 0.006f;
    }
    // the boot as it touches the ball: which part of it that is, and how far behind the ball it has to be so that leather meets leather
    Pose hitPose(int i, const Blow& B) const {
        const float side = i ? 1.0f : -1.0f, R = (float)W.P.radius, ax = B.x * side, in = smooth(0.10f, 0.60f, ax), out = smooth(0.10f, 0.60f, -ax), tip = (1 - smooth(0.10f, 0.32f, sqrtf(B.x * B.x + B.y * B.y))) * smooth(0.25f, 0.60f, B.pw), up = smooth(0.10f, 0.95f, B.ball.y - R - pos.y);
        Pose p; const float turn = side * (0.25f + 0.60f * in - 0.65f * out) * (1 - tip); p.pitch = lerpf(lerpf(-0.32f, -0.78f, smooth(0.05f, 0.50f, B.pw)) + 0.40f * in, -0.12f, tip) + 0.85f * up * (1 - 0.6f * tip); p.toe = lerpf(-0.21f, 0.30f, tip) * B.pw; p.yaw = yawOf(B.d) + turn;
        const vec3 r = V(-B.d.z, 0, B.d.x); vec3 e = r * (B.x * R * 0.85f - sinf(turn) * 0.06f); e.y = tmax(B.ball.y + B.y * R * 0.5f + 0.02f, pos.y - lowest(p.pitch, p.toe) + 0.006f) - B.ball.y;
        const float D_ = clear(e, B.d, p.pitch, p.toe, p.yaw); p.at = B.ball + e - B.d * (D_ < 0.05f ? R + 0.10f : D_); return p;
    }
    static vec3 bow3(vec3 a, vec3 b, vec3 c, float u) { return a * ((1 - u) * (1 - u)) + b * (2 * u * (1 - u)) + c * (u * u); }

    void letLeg() {      // the leg goes back to walking from wherever it is
        const int i = leg.foot; Step& s = st[i]; s.up = true; s.u = 0; s.p0 = 0.5f; s.from = flat(foot[i] - pos); s.yaw = s.yaw0 = footYaw[i]; s.pitch0 = footPitch[i] - s.slope; s.toe0 = toe[i]; s.offP = s.offT = s.offY = 0; s.off = V(0, tmax(0.0f, foot[i].y - (s.gnd - lowest(footPitch[i], toe[i]))), 0); leg.stage = REST;
    }
    bool cocked(int& f) {      // a ball comes flying at you and you mean to hit it: the leg is drawn back before it is there
        const Ball& b = ball(); if (!(charging || buffer > 0) || chase || plan.on || sw.kind || keeps(b)) return false; const float c = closing(b); if (c < 2 || (ballDist(b) - (float)K.reach) > 0.28f * c || b.p.y - pos.y > 1.6) return false; f = leg.stage == COCK ? leg.foot : footFor(dot(later(b, 0.15f), right())); return true;
    }
    void legStage() {
        int want = REST, f = leg.foot; if (plan.on) { want = WIND; f = plan.kicker; } else if (sw.kind == KICK && !sw.done) { want = WHIP; f = sw.foot; } else if (sw.kind == KICK && leg.stage == WHIP && leg.foot == sw.foot) want = AFTER; else if (leg.stage == AFTER && !(sw.kind && sw.kind != KICK && sw.foot == f) && !soling) want = AFTER; else if (cocked(f)) want = COCK;
        if (want == leg.stage && f == leg.foot) return; if (leg.stage && (want == REST || f != leg.foot)) letLeg(); if (want == REST) { leg.stage = REST; return; }
        const bool down = !st[f].up; leg.stage = want; leg.foot = f; leg.t = leg.t0 = 0; leg.from = foot[f] - pos; leg.a0 = footPitch[f]; leg.b0 = toe[f]; leg.y0 = footYaw[f]; leg.push = false;
        if (want == WIND || want == COCK) { leg.T = want == WIND ? plan.T : 0.20f; leg.push = down; leg.plant = flat(foot[f]) - V(sinf(leg.y0), 0, -cosf(leg.y0)) * rolled(leg.a0 - st[f].slope, leg.b0); }
        if (want == AFTER) { const Pose p = hitPose(f, blow); leg.from = p.at - pos; leg.a0 = p.pitch; leg.b0 = p.toe; leg.y0 = p.yaw; const float tp = 0.13f + 0.05f * blow.pw; leg.t0 = tp; leg.t = -1; leg.T = (tp + 0.17f + 0.13f * blow.pw) * (1 - 0.22f * blow.run) + 0.08f * smooth(0.2f, 0.9f, blow.ball.y - pos.y); }
    }
    // to: where the next step would come down, seen from you; land: how the boot is tipped then; hy: which way the hips point
    void kickLeg(int i, float dt, vec3 to, float land, float hy, float still) {
        Step& s = st[i]; const float side = i ? 1.0f : -1.0f; vec3 at = leg.from; float a = leg.a0, t = leg.b0, y = leg.y0, r = 0; bool landed = false; const float land0 = land, toe0 = clampf(-land0, 0, 0.72f); land += still * (0.10f + 0.20f * blow.pw);      // heel first, standing too
        if (leg.stage == WIND || leg.stage == COCK) {
            leg.t += dt; const float raw = buffer > 0 ? bufPower : 0.04f + 0.96f * powf(power, 1.25f), pw = clampf(raw, 0, 1), k = (0.12f + 0.88f * pw) * (leg.stage == COCK ? 0.8f : 1), open = smooth(0.10f, 0.60f, aimX * side), back = 0.22f + 0.40f * k, high = 0.13f + 0.49f * k;
            if (leg.push) {      // first the toes push off, the heel comes up over them
                const float e = 0.33f * leg.T, u = smooth(0, 1, leg.t / e); a = lerpf(leg.a0, -0.45f - 0.40f * k, u); t = clampf(-a, 0, 0.80f); at = leg.plant + V(sinf(y), 0, -cosf(y)) * rolled(a, t) - flat(pos); at.y = s.gnd - lowest(a, t) - pos.y; if (leg.t >= e || len(flat(at)) > 0.70f) { leg.push = false; leg.t0 = leg.t; leg.from = at; leg.a0 = a; leg.b0 = t; } }
            else { float u = clampf((leg.t - leg.t0) / tmax(leg.T - leg.t0, 0.01f), 0, 1); u = 1 - (1 - u) * (1 - u); const vec3 w = fwd() * -back + right() * (side * (0.12f + 0.10f * open)) + V(0, high, 0); at = bow3(leg.from, w + fwd() * -0.05f + V(0, -0.6f * high, 0), w, u); a = lerpf(leg.a0, -0.70f - 1.05f * k, u); t = lerpf(leg.b0, 0.28f, u); y = leg.y0 + wrapAngle(yaw + side * (0.15f + 0.35f * open) - leg.y0) * u; }
        } else if (leg.stage == WHIP) {      // the knee leads, the foot comes after it low over the grass, faster and faster
            const float u = clampf(sw.t / tmax(sw.pre, 0.001f), 0, 1), e = powf(u, 1.5f); const Pose p = hitPose(i, blowOf(sw.c, sw.vf, sw.power, sw.at)); const vec3 end = p.at - pos - flat(vel) * tmax(sw.pre - sw.t, 0.0f); vec3 mid = flat(leg.from) * 0.55f + flat(end) * 0.20f; mid.y = tmin(leg.from.y, end.y * 0.6f + 0.04f); at = bow3(leg.from, mid, end, e); a = lerpf(leg.a0, p.pitch, powf(u, 1.3f)); t = lerpf(leg.b0, p.toe, u); y = leg.y0 + wrapAngle(p.yaw - leg.y0) * u;
        } else {      // the follow-through
            leg.t = leg.t < 0 ? 0 : leg.t + dt; const Blow& B = blow; const float pw = B.pw, ax = B.x * side, in = smooth(0.10f, 0.60f, ax), out = smooth(0.10f, 0.60f, -ax), low = smooth(0.05f, 0.60f, -B.y), top = smooth(0.05f, 0.60f, B.y), tip = (1 - smooth(0.10f, 0.32f, sqrtf(B.x * B.x + B.y * B.y))) * smooth(0.25f, 0.60f, pw), tp = leg.t0, th = tp + (0.02f + 0.04f * pw) * (1 - 0.5f * tip), T = leg.T, toeL = clampf(-land, 0, 0.72f); const vec3 d = B.d;
            const float f0 = dot(leg.from, d), h0 = leg.from.y; float H = (0.16f + 0.66f * pw) * (1 + 0.18f * low - 0.40f * top) * (1 - 0.38f * tip) * (1 - 0.22f * B.run) + (B.miss ? 0.06f : 0); H = tmax(tmin(H, 0.95f), h0 + 0.04f + 0.06f * pw);      // hit low it swings up, hit high or with the tip of the foot it stays down
            const float Fw = 0.44f + 0.30f * pw + 0.08f * B.run - 0.04f * tip, L = side * (0.10f - 0.10f * pw - 0.36f * in * (0.4f + 0.6f * pw) + 0.28f * out * (0.4f + 0.6f * pw)); if (still > 0) to += d * (still * (0.08f + 0.34f * pw));      // standing you step into it
            const vec3 k1 = leg.from + d * (0.10f + 0.12f * pw), k2 = norm(mix(fwd(), d, 0.4f)) * Fw + right() * L, k3 = k2 - d * 0.02f; const float P[5][2] = { { 0, leg.from.x }, { 0.04f, k1.x }, { tp, k2.x }, { th, k3.x }, { T, to.x } }, Q[5][2] = { { 0, leg.from.z }, { 0.04f, k1.z }, { tp, k2.z }, { th, k3.z }, { T, to.z } }, Y[5][2] = { { 0, h0 }, { 0.04f, lerpf(h0, H, 0.20f) }, { tp, H }, { th, H * 0.94f }, { T, s.gnd - pos.y - lowest(land, toeL) } };
            const float h = through(Y, 5, leg.t), swung = smooth(0, tp, leg.t), down = smooth(th, T, leg.t); at = V(through(P, 5, leg.t), h, through(Q, 5, leg.t)); const float f = dot(at, d);
            { const vec3 hip = V(0, 0.90f, 0) + right() * (side * 0.095f), v = at - hip; const float l = len(v); if (l > 0.93f) at = mix(at, hip + v * (0.93f / l), swung); }
            const float lean0 = atan2f(f0, 0.90f - h0), lean = atan2f(f, 0.90f - h); a = lerpf(lean - lerpf(lean0 - leg.a0, lerpf(lerpf(0.55f, 0.35f, pw), 0.15f, tip), swung), land, down); t = lerpf(lerpf(leg.b0, 0.16f, swung), toeL, down); const float yt = yawOf(d) + side * (0.12f - 0.45f * in - 0.25f * out); y = leg.y0 + wrapAngle(yt - leg.y0) * swung; y += wrapAngle(hy - y) * down; r = (0.60f * in - 0.35f * out + 0.10f) * (0.4f + 0.6f * pw) * swung * (1 - smooth(th, lerpf(th, T, 0.85f), leg.t));
            if (leg.t > 0 && leg.t < 0.15f && !B.miss) { const vec3 c = F(ball().p), e = pos + at - c; if (dot(e, d) < 0.05f) { const float push = dot(e, d) + clear(e - d * dot(e, d), d, a, t, y); if (push > 0) at = at - d * tmin(push, 0.25f); } }      // a soft one is still at the boot: it does not go through it
            if (leg.t >= T) { landed = true; a = land; t = toeL; y = hy; at = to; at.y = s.gnd - pos.y - lowest(a, t); r = 0; }
        }
        foot[i] = pos + at; { const vec3 q = V(sinf(y), 0, -cosf(y)); auto floor_ = [&](float z) { const vec3 k = foot[i] + q * z; return clampf(Yard::floorAt(W, V(k.x, pos.y, k.z), 0.42f), pos.y - 0.15f, pos.y + 0.25f); }; s.gnd += clampf(floor_(0.03f) - s.gnd, -3 * dt, 3 * dt); const float rise = floor_(0.12f) - floor_(-0.06f); s.slope = damp(s.slope, fabsf(rise) < 0.09f ? atan2f(rise, 0.18f) : 0, 30, dt); }
        const float near_ = 1 - smooth(0.05f, 0.20f, foot[i].y - s.gnd); foot[i].y = tmax(foot[i].y, s.gnd - lowest(a, t)); footPitch[i] = a + s.slope * near_; toe[i] = t; footYaw[i] = y; roll[i] = r; s.up = true; s.busy = true; s.yaw = y; s.off = V(0, 0, 0); s.offP = s.offT = s.offY = 0;
        if (landed) {      // and the run goes on from this foot
            leg.stage = REST; s.up = s.busy = false; s.u = 1; { const vec3 q = V(sinf(y), 0, -cosf(y)); s.plant = flat(foot[i]) - q * rolled(a, t); s.off = q * (rolled(a, t) - rolled(land0, toe0)); s.offP = a - land0; s.offT = t - toe0; } phase = i * 0.5f + 1.0f; steps++; if (A) A->play(S_STEP, 0.07f + 0.027f * len(vel), 0.95f); Step& o = st[1 - i]; if (!o.up && footPitch[1 - i] - o.slope < -0.15f) { o.up = true; o.u = 0; o.p0 = 0.5f; o.from = flat(foot[1 - i] - o.off - pos); o.yaw0 = o.yaw; o.pitch0 = footPitch[1 - i] - o.offP - o.slope; o.toe0 = toe[1 - i] - o.offT; }
        }
    }

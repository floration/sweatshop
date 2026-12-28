    // swing.inc - part of struct Game: what the boots do in a strike, the poses of art\strike_sheet.png in motion. The back foot pushes off its bent toes, the
    // leg is drawn back, whips through low over the grass and meets the ball with the stretched foot. From there on it is a leg and not a path: a thigh that
    // swings about the hip and a shin that swings about the knee. The boot leaves the ball at the speed it had, the knee stretches, the hip carries the leg up
    // until it has used up its swing, and then the knee bends, the thigh sinks and the foot is put down as the next step.
    // How high, how long, how far round and which way depends on the power, the running speed, the spot on the ball and the way it is sent.
    // All of this is only for the eye: when and where the ball is hit is settled in strike.inc.
    struct Blow { float x = 0, y = 0, pw = 0, run = 0; vec3 d = { 0, 0, -1 }, ball = { 0, 0, 0 }; bool miss = false; } blow;      // the spot on the ball in radii, how hard, how fast you run (1: sprinting), which way it goes, where the ball is
    enum Stage { REST, WIND, WHIP, AFTER, COCK };
    struct Leg { int stage = REST, foot = 0; float t = 0, T = 0, t0 = 0, a0 = 0, b0 = 0, y0 = 0, r0 = 0, back = 0, past = 0; vec3 from = { 0, 0, 0 }, plant = { 0, 0, 0 }; bool push = false; float j[5] = { 0, 0, 0, 0, 0 }, w[5] = { 0, 0, 0, 0, 0 }; } leg;      // j: the joints as the ball is hit, w: how fast they turn
    float roll[2] = { 0, 0 }, proll[2] = { 0, 0 }, tiptoe[2] = { 0, 0 };      // roll: the inner edge of the boot lifted, so that the sole faces inwards

    Blow blowOf(const d3& c, const d3& vf, float pw, vec3 at) const { Blow q; const d3 dir = norm(vf), r = norm(cross(dir, D(0, 1, 0)), D(right())), u = cross(r, dir); q.x = (float)dot(c, r); q.y = (float)dot(c, u); q.pw = clampf(pw, 0, 1); q.run = clampf(len(vel) / (float)K.sprint, 0, 1); const vec3 way = flat(F(vf)); q.d = len(way) > 1e-3f ? norm(way) : fwd(); q.ball = at; return q; }
    // how far behind the middle of the ball, along d, a boot has to stay that is off to the side of it by e
    // how deep a boot is in a ball, and which way out is shortest
    float inBall(int i, vec3 c, vec3& out_, float room = 0) const {
        const float R = (float)W.P.radius + room; const vec3 rb = V(cosf(footYaw[i]), 0, sinf(footYaw[i])); float most = 0; if (len(foot[i] - c) > 0.35f) return 0; for (auto& s : skin()) { const vec3 w = bootPoint(foot[i], footYaw[i], footPitch[i], toe[i], s[1], s[2]) + rb * s[0] - c; const float l = len(w), k = R - l; if (k > most) { most = k; out_ = l > 1e-3f ? w * (1 / l) : V(0, 1, 0); } } return most;
    }
    void keepOff(int i, float dt) {      // a boot that swings past the ball goes round it or over it, not through it
        Step& s = st[i]; const vec3 base = foot[i], c0 = F(W.balls[cur].p), c1 = c0 + flat(F(W.balls[cur].v) - vel - footV[i]) * 0.025f, c = glue[i].src >= 1000 && len(base - c1) < len(base - c0) ? c1 : c0; vec3 want = V(0, 0, 0); if (s.up) for (int n = 0; n < 3; n++) { vec3 o; const float k = inBall(i, c, o, glue[i].src >= 1000 ? 0.014f : 0.0f); if (k < 0.004f) break; if (o.y < 0) o.y = 0; want += norm(o + V(0, 0.25f, 0)) * k; foot[i] = base + want; }
        const float W_ = len(want) > len(s.shove) ? 80.0f : 22.0f, e = expf(-W_ * dt); const vec3 x = s.shove - want, q = (s.shoveV + x * W_) * dt; s.shoveV = (s.shoveV - q * W_) * e; s.shove = want + (x + q) * e; if (len(want) == 0 && len(s.shove) < 1e-4f) s.shove = s.shoveV = V(0, 0, 0); foot[i] = base + s.shove; foot[i].y = tmax(foot[i].y, tmin(base.y, s.gnd - lowest(footPitch[i] - s.slope, toe[i])));
    }
    typedef float Skin[26][3];
    static const Skin& skin() {
        static const Skin S = { { 0, 0, 0.177f }, { 0.030f, 0, 0.169f }, { -0.030f, 0, 0.169f }, { 0.043f, 0, 0.144f }, { -0.043f, 0, 0.144f }, { 0.047f, 0, 0.109f }, { -0.047f, 0, 0.109f }, { 0.044f, 0, 0.070f }, { -0.044f, 0, 0.070f }, { 0.039f, 0, 0.030f }, { -0.039f, 0, 0.030f }, { 0.034f, 0, -0.010f }, { -0.034f, 0, -0.010f }, { 0, 0.068f, 0.028f }, { 0, 0.066f, 0.045f }, { 0, 0.050f, 0.065f }, { 0, 0.040f, 0.090f }, { 0, 0.030f, 0.120f }, { 0, 0.020f, 0.150f }, { 0.036f, 0.022f, 0.110f }, { -0.036f, 0.022f, 0.110f }, { 0.036f, 0.028f, 0.070f }, { -0.036f, 0.028f, 0.070f }, { 0.030f, 0.036f, 0.025f }, { -0.030f, 0.036f, 0.025f }, { 0, -0.028f, 0.150f } }; return S;
    }
    float clear(vec3 e, vec3 d, float pitch_, float toe_, float yaw_) const {
        const float R = (float)W.P.radius; const vec3 rb = V(cosf(yaw_), 0, sinf(yaw_)); float D_ = -9; for (auto& s : skin()) { const vec3 w = e + bootPoint(V(0, 0, 0), yaw_, pitch_, toe_, s[1], s[2]) + rb * s[0]; const float k = dot(w, d), q = k * k - dot(w, w) + R * R; if (q > 0) D_ = tmax(D_, k + sqrtf(q)); } return D_ - 0.006f;
    }
    // the boot as it touches the ball: which part of it that is, and how far behind the ball it has to be so that leather meets leather
    Pose hitPose(int i, const Blow& B) const {
        const float side = i ? 1.0f : -1.0f, R = (float)W.P.radius, ax = B.x * side, in = smooth(0.10f, 0.60f, ax), out = smooth(0.10f, 0.60f, -ax), tip = (1 - smooth(0.10f, 0.32f, sqrtf(B.x * B.x + B.y * B.y))) * smooth(0.25f, 0.60f, B.pw), up = smooth(0.10f, 0.95f, B.ball.y - R - pos.y);
        Pose p; const float turn = side * (0.25f + 0.60f * in - 0.65f * out) * (1 - tip); p.pitch = lerpf(lerpf(-0.32f, -0.78f, smooth(0.05f, 0.50f, B.pw)) + 0.40f * in, -0.12f, tip) + 0.85f * up * (1 - 0.6f * tip); p.toe = lerpf(-0.21f, 0.30f, tip) * B.pw; p.yaw = yawOf(B.d) + turn;
        const vec3 r = V(-B.d.z, 0, B.d.x); vec3 e = r * (B.x * R * 0.85f - sinf(turn) * 0.06f); e.y = tmax(B.ball.y + B.y * R * 0.5f + 0.02f, pos.y - lowest(p.pitch, p.toe) + 0.006f) - B.ball.y;
        const float D_ = clear(e, B.d, p.pitch, p.toe, p.yaw); p.at = B.ball + e - B.d * (D_ < 0.05f ? R + 0.10f : D_); return p;
    }
    static vec3 bow3(vec3 a, vec3 b, vec3 c, float u) { return a * ((1 - u) * (1 - u)) + b * (2 * u * (1 - u)) + c * (u * u); }

    // ---- the leg as thigh and shin. Joints: 0 how far the leg swings forward of straight down, 1 the bend of the knee, 2 how far it reaches further
    // than its length (the hips give way), 3 how far off to the side of the hip, 4 the ankle, against a foot at right angles to the shin
    static constexpr float LEG = 0.93f, HIP = 0.90f;      // thigh and shin together; how high the hip is
    vec3 hipOf(int i) const { return right() * (i ? 0.095f : -0.095f) + V(0, HIP, 0); }
    static void joints(vec3 v, vec3 d, float pitch_, float* j) { const float x = dot(v, d), l = sqrtf(x * x + v.y * v.y); j[0] = atan2f(x, -v.y); j[1] = 2 * acosf(clampf(l / LEG, 0.05f, 0.995f)); j[2] = l - LEG * cosf(j[1] * 0.5f); j[3] = dot(v, V(-d.z, 0, d.x)); j[4] = pitch_ - (j[0] - j[1] * 0.5f); }
    static vec3 ankleAt(const float* j, vec3 d) { const float l = LEG * cosf(j[1] * 0.5f) + j[2]; return d * (l * sinf(j[0])) + V(0, -l * cosf(j[0]), 0) + V(-d.z, 0, d.x) * j[3]; }
    static float ease(float a, float va, float b, float vb, float T, float t) { const float u = clampf(t / T, 0, 1), u2 = u * u, u3 = u2 * u; return a * (2 * u3 - 3 * u2 + 1) + b * (3 * u2 - 2 * u3) + T * (va * (u3 - 2 * u2 + u) + vb * (u3 - u2)); }      // from a at speed va to b at speed vb
    static float toward(float v, float d, float T) { const float a = d / T; return a >= 0 ? clampf(v, 1.0f * a, 2.9f * a) : clampf(v, 2.9f * a, 1.0f * a); }      // the speed a joint starts with, so that it gets there without going past it

    void letLeg() {      // the leg goes back to walking from wherever it is
        stepFrom(leg.foot, 0.20f); leg.stage = REST;
    }
    bool cocked(int& f) {      // a ball comes flying at you and you mean to hit it: the leg is drawn back before it is there
        const Ball& b = ball(); if (!(charging || buffer > 0) || chase || plan.on || sw.kind || keeps(b) || (b.touch && dot(F(b.v), flat(F(b.p) - pos)) > -1.5f * ballDist(b))) return false;      // it has to come by itself. One that lies there while you run up to it is no reason to stop stepping
 const float c = closing(b); if (c < 2 || (ballDist(b) - (float)K.reach) > 0.28f * c || b.p.y - pos.y > 1.6) return false; f = leg.stage == COCK ? leg.foot : footFor(dot(later(b, 0.15f), right())); return true;
    }
    void legStage() {
        int want = REST, f = leg.foot; if (plan.on) { want = WIND; f = plan.kicker; } else if (sw.kind == KICK && !sw.done) { want = WHIP; f = sw.foot; } else if (sw.kind == KICK && leg.stage == WHIP && leg.foot == sw.foot) want = AFTER; else if (leg.stage == AFTER && !(sw.kind && sw.kind != KICK && sw.foot == f) && !(soling && lastFoot == f)) want = AFTER; else if (cocked(f)) want = COCK;
        if (want == leg.stage && f == leg.foot) return; if (leg.stage && (want == REST || f != leg.foot)) letLeg(); if (want == REST) { leg.stage = REST; return; }
        const bool down = !st[f].up; leg.stage = want; leg.foot = f; leg.t = leg.t0 = leg.back = leg.past = 0; leg.from = foot[f] - pos; leg.a0 = footPitch[f]; leg.b0 = toe[f]; leg.y0 = footYaw[f]; leg.r0 = roll[f]; leg.push = false;
        if (want == WIND || want == COCK) { leg.T = want == WIND ? plan.T : 0.20f; leg.push = down; leg.plant = flat(foot[f]) - V(sinf(leg.y0), 0, -cosf(leg.y0)) * rolled(leg.a0 - st[f].slope, leg.b0); }
        if (want == AFTER) {
            Pose p = { foot[f], footPitch[f], toe[f], footYaw[f] }; if (!blow.miss) p = hitPose(f, blow); leg.from = p.at - pos; leg.a0 = p.pitch; leg.b0 = p.toe; leg.y0 = p.yaw; joints(leg.from - hipOf(f), blow.d, p.pitch, leg.j);
            // the ball takes a good part of the foot's speed with it. What is left turns the joints
            const vec3 v = footV[f] * (blow.miss ? 1.0f : 0.75f); const float l = LEG * cosf(leg.j[1] * 0.5f) + leg.j[2], s = sinf(leg.j[0]), c = cosf(leg.j[0]), x = dot(v, blow.d); leg.w[0] = (x * c + v.y * s) / l; leg.w[1] = -(x * s - v.y * c) / tmax(LEG * 0.5f * sinf(leg.j[1] * 0.5f), 0.12f); leg.w[3] = dot(v, V(-blow.d.z, 0, blow.d.x)); leg.w[4] = footW[f][0] - (leg.w[0] - leg.w[1] * 0.5f);
            const float pw = blow.pw, hop = 1 - 0.18f * blow.run; leg.t0 = 0.13f + 0.07f * pw; leg.t = -1; leg.T = leg.t0 + (0.20f + 0.14f * pw) * hop + 0.06f * smooth(0.2f, 0.9f, blow.ball.y - pos.y);
        }
    }
    // to: where the next step would come down, seen from you; land: how the boot is tipped then; hy: which way the hips point
    void kickLeg(int i, float dt, vec3 to, float land, float hy, float still) {
        Step& s = st[i]; const float side = i ? 1.0f : -1.0f; vec3 at = leg.from; float a = leg.a0, t = leg.b0, y = leg.y0, r = 0, soft = 0.09f; bool landed = false; int src = leg.stage * 2 + 10; land += still * (0.10f + 0.20f * blow.pw);      // heel first, standing too
        if (leg.stage == WIND || leg.stage == COCK) {
            leg.t += dt; const float raw = buffer > 0 ? bufPower : force(), pw = clampf(raw, 0, 1), k = (0.12f + 0.88f * pw) * (leg.stage == COCK ? 0.8f : 1), open = smooth(0.10f, 0.60f, aimX * side), back = 0.22f + 0.40f * k, high = 0.13f + 0.49f * k;
            if (leg.push) {      // first the toes push off, the heel comes up over them
                src++; const float e = 0.33f * leg.T, u = smooth(0, 1, leg.t / e); a = lerpf(leg.a0, -0.45f - 0.40f * k, u); t = clampf(-a, 0, 0.80f); at = leg.plant + V(sinf(y), 0, -cosf(y)) * rolled(a, t) - flat(pos); at.y = s.gnd - lowest(a, t) - pos.y; if (leg.t >= e || len(flat(at)) > 0.70f) { leg.push = false; leg.t0 = leg.t; leg.from = at; leg.a0 = a; leg.b0 = t; } }
            else { const float u = smooth(0, 1, (leg.t - leg.t0) / tmax(leg.T - leg.t0, 0.01f)); const vec3 w = fwd() * -back + right() * (side * (0.12f + 0.10f * open)) + V(0, high, 0); at = bow3(leg.from, w + fwd() * -0.05f + V(0, -0.6f * high, 0), w, u); a = lerpf(leg.a0, -0.70f - 1.05f * k, u); t = lerpf(leg.b0, 0.28f, u); y = leg.y0 + wrapAngle(yaw + side * (0.15f + 0.35f * open) - leg.y0) * u; }
        } else if (leg.stage == WHIP) {      // the knee leads, the foot comes after it low over the grass, faster and faster
            const float u = clampf(sw.t / tmax(sw.pre, 0.001f), 0, 1), e = powf(u, lerpf(1.1f, 1.6f, sw.power)); const Pose p = hitPose(i, blowOf(sw.c, sw.vf, sw.power, sw.at)); const vec3 end = p.at - pos - flat(vel) * tmax(sw.pre - sw.t, 0.0f); vec3 mid = flat(leg.from) * 0.55f + flat(end) * 0.20f; mid.y = tmin(leg.from.y, end.y * 0.6f + 0.04f); at = bow3(leg.from, mid, end, e); a = lerpf(leg.a0, p.pitch, powf(u, 1.4f)); t = lerpf(leg.b0, p.toe, smooth(0, 1, u)); y = leg.y0 + wrapAngle(p.yaw - leg.y0) * smooth(0, 1, u); r = leg.r0 * (1 - u); soft = tmin(0.06f, sw.pre * 0.8f);
        } else {      // the follow-through
            leg.t = leg.t < 0 ? 0 : leg.t + dt; src = -1; const Blow& B = blow; const float pw = B.pw, ax = B.x * side, in = smooth(0.10f, 0.60f, ax), out = smooth(0.10f, 0.60f, -ax), low = smooth(0.05f, 0.60f, -B.y), top = smooth(0.05f, 0.60f, B.y), tip = (1 - smooth(0.10f, 0.32f, sqrtf(B.x * B.x + B.y * B.y))) * smooth(0.25f, 0.60f, pw), tp = leg.t0, T = leg.T, toeL = clampf(-land, 0, 0.72f); const vec3 d = B.d, hip = hipOf(i);
            float H = (0.16f + 0.66f * pw) * (1 + 0.18f * low - 0.40f * top) * (1 - 0.38f * tip) * (1 - 0.22f * B.run) + (B.miss ? 0.06f : 0); H = tmax(tmin(H, 0.95f), leg.from.y + 0.04f + 0.06f * pw);      // hit low it swings up, hit high or with the tip of the foot it stays down
            const float bend = lerpf(0.75f, 0.30f, smooth(0.1f, 0.7f, pw)), reach_ = LEG * cosf(bend * 0.5f), across = side * (0.10f - 0.10f * pw - 0.78f * in * (0.4f + 0.6f * pw) + 0.42f * out * (0.4f + 0.6f * pw)) - side * 0.095f;
            const float up_ = tmax(acosf(clampf((HIP - H) / reach_, -0.4f, 0.98f)), leg.j[0] + 0.12f), P[5] = { up_, tmin(bend, leg.j[1]), 0, across - 0.6f * sinf(wrapAngle(yawOf(d) - yaw)) * reach_ * sinf(up_), lerpf(-0.42f, -0.62f, pw) + 0.30f * in };      // the joints when the swing is used up
            if (still > 0) to += d * (still * (0.08f + 0.34f * pw)); to.y = s.gnd - pos.y - lowest(land, toeL); float L[5], j[5]; joints(to - hip, d, land, L);      // and as the foot comes down. Standing you step into it
            const float v = tmax(leg.t - tp, 0.0f), u = clampf(v / (T - tp), 0, 1), fold = (lerpf(0.55f, 1.0f, B.run) * (0.35f + 0.65f * pw)) * sinf(PI * u) * sinf(PI * u);
            for (int q = 0; q < 5; q++) { const float w0 = q == 0 || q == 1 ? toward(leg.w[q], P[q] - leg.j[q], tp) : clampf(leg.w[q], -6, 6) * (q == 2 ? 0 : 0.5f), wl = q == 0 ? -(0.55f * len(vel) + 0.7f * still) / LEG : 0; j[q] = leg.t < tp ? ease(leg.j[q], w0, P[q], 0, tp, leg.t) : ease(P[q], 0, L[q], wl, T - tp, v); } j[1] += fold; j[4] -= 0.15f * fold;
            { vec3 v3 = ankleAt(j, d); const float l3 = len(v3), most = LEG + tmax(j[2], 0.0f) + 0.02f; if (l3 > most) v3 = v3 * (most / l3); at = hip + v3; } a = j[0] - j[1] * 0.5f + j[4]; const float swung = smooth(0, 1, leg.t / tp), down = smooth(0, 1, u), yt = yawOf(d) + side * (0.12f - 0.45f * in - 0.25f * out); t = lerpf(lerpf(leg.b0, 0.12f, swung), toeL, smooth(0.5f, 1, u)); y = leg.y0 + wrapAngle(yt - leg.y0) * swung; y += wrapAngle(hy - y) * down; r = lerpf(leg.r0, (0.60f * in - 0.35f * out + 0.10f) * (0.4f + 0.6f * pw), swung) * (1 - down);
            { const vec3 o = at - (foot[1 - i] - pos); const float have = dot(o, right()) * side; const float want = have < 0.15f ? tmin(0.15f - have, 0.30f) * (1 - smooth(0.20f, 0.36f, fabsf(dot(o, fwd())))) * (1 - smooth(0.12f, 0.35f, fabsf(o.y))) * smooth(0, 0.06f, leg.t) : 0; leg.past += clampf(want - leg.past, -3.5f * dt, 3.5f * dt); at += right() * (side * leg.past); }      // past the other boot, but not in one jump
            leg.back = tmax(0.0f, leg.back - 3 * dt); if (leg.t > 0 && !B.miss) { const vec3 c = F(ball().p), e = pos + at - c; if (dot(e, d) < 0.05f) leg.back = tmax(leg.back, tmin(dot(e, d) + clear(e - d * dot(e, d), d, a, t, y), 0.25f)); } at = at - d * (leg.back * (1 - smooth(0.6f, 1, u)));      // a soft one is still at the boot: it does not go through it
            if (leg.t >= T) { landed = true; a = land; t = toeL; y = hy; at = to + right() * (side * leg.past); r = 0; }
        }
        foot[i] = pos + at; { const vec3 q = V(sinf(y), 0, -cosf(y)); auto floor_ = [&](float z) { const vec3 k = foot[i] + q * z; return clampf(Yard::floorAt(W, V(k.x, pos.y, k.z), 0.42f), pos.y - 0.15f, pos.y + 0.25f); }; s.gnd += clampf(floor_(0.03f) - s.gnd, -3 * dt, 3 * dt); const float rise = floor_(0.12f) - floor_(-0.06f); s.slope = damp(s.slope, fabsf(rise) < 0.09f ? atan2f(rise, 0.18f) : 0, 30, dt); }
        const float near_ = 1 - smooth(0.05f, 0.20f, foot[i].y - s.gnd); foot[i].y = tmax(foot[i].y, s.gnd - lowest(a, t)); footPitch[i] = a + s.slope * near_; toe[i] = t; footYaw[i] = y; roll[i] = r; s.up = true; s.busy = true; s.yaw = y; carry(i, src, soft, dt); foot[i].y = tmax(foot[i].y, s.gnd - lowest(footPitch[i] - s.slope * near_, toe[i]));
        if (landed) {      // and the run goes on from this foot
            leg.stage = REST; s.up = s.busy = false; s.u = 1; s.n++; s.soft = 0.05f; s.tip = a; s.wait = s.late = false; s.plant = flat(foot[i]) - V(sinf(y), 0, -cosf(y)) * rolled(a, t); phase = i * 0.5f + 1.0f; steps++; if (A) A->play(S_STEP, 0.07f + 0.027f * len(vel), 0.95f); const int o = 1 - i; if (!st[o].up && footPitch[o] - st[o].slope < -0.15f) stepFrom(o, 0);        }
    }

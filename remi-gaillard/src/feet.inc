    // feet.inc - part of struct Game: how the boots step. A boot that is down stays where it is on the ground and rolls over it: the heel lands,
    // the sole comes down flat, then the heel lifts off again while the toes are still on the turf, and the boot bends at the ball of the foot.
    // Then it swings through and reaches for the next place. A boot that has something to do with the ball leaves all that and steps on from there.
    struct Step { bool up = false; float p0 = 0, u = 0, yaw = 0, yaw0 = 0, gnd = 0, slope = 0, pitch0 = 0, toe0 = 0; vec3 plant = { 0, 0, 0 }, from = { 0, 0, 0 }, off = { 0, 0, 0 }; float offP = 0, offT = 0, offY = 0, soft = 0.18f, tip = 0; vec3 cutV = { 0, 0, 0 }; bool busy = false, ball = false, hit = false, late = false, wait = false, beside = false; vec3 aside = { 0, 0, 0 }, shove = { 0, 0, 0 }, shoveV = { 0, 0, 0 }; int n = 0; } st[2];      // n: how often it started over from wherever the boot was, soft: how long that may take
    struct Pose { vec3 at; float pitch, toe, yaw; };
    float toe[2] = { 0, 0 }, footYaw[2] = { 0, 0 }, pfootPitch[2] = { 0, 0 }, ptoe[2] = { 0, 0 }, pfootYaw[2] = { 0, 0 }, hipTurn = 0, stride = 0; bool stepping = false, backward = false, planted = false, early = false; int steps = 0;

    // A leg has weight. Whenever a boot is given something else to do - a touch, a strike, the next step - it goes on from the place and at the speed it has, and
    // what is left between that and the new motion dies away without a kink. footV and footW: how fast it moves, seen from the body, and how fast it tips, bends, turns and rolls
    struct Glue { int src = 0; float t = 1, T = 0; bool fresh = false; vec3 x = { 0, 0, 0 }, v = { 0, 0, 0 }, at = { 0, 0, 0 }; float a[4] = { 0, 0, 0, 0 }, b[4] = { 0, 0, 0, 0 }, was[4] = { 0, 0, 0, 0 }; } glue[2];
    vec3 footV[2] = { { 0, 0, 0 }, { 0, 0, 0 } }, footAt[2] = { { 0, 0, 0 }, { 0, 0, 0 } }; float footW[2][4] = {}, footA[2][4] = {}, landT = 0; int landF = 0;
    void poseOf(int i, float* a) const { a[0] = footPitch[i]; a[1] = toe[i]; a[2] = footYaw[i]; a[3] = roll[i]; }
    void carry(int i, int src, float T, float dt) {      // src: which motion this is. Below 0: one that starts at the right speed by itself
        Glue& g = glue[i]; Step& s = st[i]; const vec3 rel = foot[i] - pos; float now_[4]; poseOf(i, now_); if (src < 0) { g.src = src; g.t = 1; g.T = 0; }
        else if (src != g.src) { g.src = src; g.t = 0; g.T = T; g.fresh = true; s.shove = s.shoveV = V(0, 0, 0); g.x = footAt[i] + footV[i] * dt - rel; g.v = footV[i]; for (int q = 0; q < 4; q++) { g.a[q] = footA[i][q] + footW[i][q] * dt - now_[q]; if (q == 2) g.a[q] = wrapAngle(g.a[q]); g.b[q] = footW[i][q]; } }
        else { g.t += dt; if (g.fresh) { g.fresh = false; g.v = g.v - (rel - g.at) * (1 / dt); const float l = len(g.v); if (l > 14) g.v = g.v * (14 / l); if (!s.up) g.v = V(0, 0, 0); if (src >= 1000 && s.hit) { s.hit = false; const vec3 d = flat(F(ball().p) - foot[i]); const float l = len(d), over = l > 0.05f ? tmin(dot(g.v, d) / l - 1.25f, 11.0f) : 0; if (over > 0 && l < 0.6f) g.v = g.v - d * (over / l); } if (src == 4 || src == 5) { const float d = len(g.x); if (d > 1e-3f) { const vec3 to = g.x * (-1 / d); const float over = dot(g.v, to) - 3.5f * d / T; if (over > 0) g.v = g.v - to * over; } } for (int q = 0; q < 4; q++) { float w = now_[q] - g.was[q]; if (q == 2) w = wrapAngle(w); g.b[q] = clampf(g.b[q] - w / dt, -25, 25); } } }
        g.at = rel; memcpy(g.was, now_, sizeof now_); s.off = V(0, 0, 0); s.offP = s.offT = s.offY = 0; if (g.t >= g.T) return;
        const float u = g.t / g.T, k = (1 - u) * (1 - u) * (1 + 2 * u), m = g.t * (1 - u) * (1 - u); s.off = g.x * k + g.v * m; s.offP = g.a[0] * k + g.b[0] * m; s.offT = g.a[1] * k + g.b[1] * m; s.offY = g.a[2] * k + g.b[2] * m; foot[i] = foot[i] + s.off; footPitch[i] += s.offP; toe[i] += s.offT; footYaw[i] += s.offY; roll[i] += g.a[3] * k + g.b[3] * m;
    }
    static constexpr float QUICK = 0.18f;      // no leg swings through faster than this, in seconds
    // At a sprint the run goes on as it is, left, right, left, right, and the favorite foot taps the ball ahead once in every stride, as it comes forward.
    // TAP: where in its step that is. The touch is dosed so that the ball is there again a whole number of strides later (tapTime), tempo does the rest
    static constexpr float TAP = 0.80f; float tempo = 1;
    bool running() const { return mode == RUN || mode == STRIKE; }      // winding up for a strike the legs go on as they were
    bool fast() const { return running() && len(vel) > 6.3f && len(wish) > 6.3f && buffer <= 0 && !leg.stage; }
    float tapPhase() const { float p = phase + strong() * 0.5f; return p - floorf(p); }
    bool waits(float off, float side) const { if (!fast() || off > 0.6f || side > 0.42f) return false; float p = tapPhase() + 0.06f * cadence(); p -= floorf(p); return p < 0.58f || p > 0.96f; }      // a ball that drifts off a little is left until the favorite foot comes through
    bool sooner(float along, float in_) const {      // the ball would ask for its touch just after the favorite foot has landed: that foot takes it now, while it is coming through
        if (!fast() || along > (float)K.touchLine + 0.14f) return false; float p = tapPhase() + in_ * cadence(); p -= floorf(p); if (p < TAP - 0.02f || p > 0.93f) return false; const float tt = untilTouch(); return tt >= 0 && p + (tt + 0.06f - in_) * cadence() < 1.45f; }
    float tapTime(float lead) const { float x = TAP - tapPhase(); x -= floorf(x); if (x < 0.55f) x += 1; const float c = cadence() / tempo; return (x + tmax(0.0f, floorf(lead * 0.7f * c + 0.5f) - 1)) / c; }
    // when a ball x meters past the place of the touch, g m/s faster than you, will ask for the next one; and how much faster it has to be to do that after t seconds
    static float comesBack(float x, float g, float dec, float most) { float t = 0; for (; t < most; t += 0.01f) { if (x < 0 && g < 0.25f) break; x += g * 0.01f; g -= dec * 0.01f; } return t; }
    static float ahead_(float x, float dec, float t) { float lo = -1, hi = 6; for (int i = 0; i < 14; i++) { const float m = (lo + hi) / 2; if (comesBack(x, m, dec, 2) < t) lo = m; else hi = m; } return hi; }
    void keepTime(float dt) { float want = 1; const float tt = fast() ? untilTouch() : -1; if (tt >= 0) { const float s = (tt + 0.06f) * cadence() / tempo; float x = TAP - tapPhase(); x -= floorf(x + 0.5f); if (x < s - 0.5f) x += 1; if (s > 0.12f) want = clampf(x / s, 0.86f, 1.16f); else want = tempo; } tempo = damp(tempo, want, 14, dt); }
    float cadence() const { const float sp = len(vel); return (0.95f + 0.15f * sp + 0.5f * (1 - clampf(sp / 1.2f, 0, 1))) * tempo; }
    void stepFrom(int i, float least) {      // the boot takes a step from wherever it is, and is down again after this long or more
        Step& s = st[i]; const float cad = cadence(); float p = phase + i * 0.5f; p -= floorf(p); s.p0 = tmin(p < 0.5f ? 0.5f : p, 1 - QUICK * cad); if (least > 0 && fast()) { s.p0 = clampf(p, 0.5f, 1 - (0.10f + 0.10f * smooth(0.35f, 0.70f, fabsf(footPitch[i]))) * cad); landT = 0; } else if (least > 0) { s.p0 = clampf(tmin(s.p0, 1 - least * cad), 0.3f, 0.96f); landF = i; landT = (1 - s.p0) / cad; }
        s.up = true; s.u = 0; s.aside = s.cutV = V(0, 0, 0); s.from = flat(foot[i] - pos); s.yaw = s.yaw0 = footYaw[i]; s.pitch0 = footPitch[i] - s.slope; s.toe0 = toe[i]; s.n++; s.soft = 0.20f;
    }
    // Which foot takes the ball: running, the one that is swinging forward anyway. Slowly, the one that has the shorter way and did not have the last touch
    int touchFoot(vec3 at_, float in_ = 0.06f) const {      // in_: how long until it is hit
        for (int i = 0; i < 2; i++) if (reaching == i) return i;      // one is on its way there already
        if (len(vel) > 3.5f && running() && !leg.stage) { float p = phase + in_ * cadence(); p -= floorf(p); return p >= 0.55f || p < 0.05f ? 0 : 1; }      // the one in the air: the other one carries you
        const float run = smooth(1.5f, 3.5f, len(vel)); float best = 99; int f = 0; for (int i = 0; i < 2; i++) { float p = phase + i * 0.5f; p -= floorf(p); const float side = i ? 1.0f : -1.0f, c = len(flat(foot[i] - pos + footV[i] * 0.04f) - flat(at_)) + (i == lastFoot ? 0.14f * (1 - run) : 0) + 0.5f * tmax(0.0f, -side * dot(at_, right()) - 0.05f) + (p < 0.5f ? 0.35f * run : 0) - (fast() && i == strong() ? 0.30f : 0) + (leg.stage && leg.foot == i ? 0.5f : 0); if (c < best) { best = c; f = i; } } return f;
    }
    // Will the ball be touched within the next moments? A player sees that coming and the foot is on its way before it is time. c: the side of the ball it will be on
    int reaching = -1; vec3 touchC = { 0, 0, 1 };
    bool soon(vec3& c) const {
        const Ball& b = W.balls[cur]; if (sw.kind || soling || loose || (charging && !keeps(b)) || buffer > 0 || leg.stage || cool > (mode == CLOSE ? 0.12f : 0.075f) || !reachable(b, (float)K.reach + 0.15f) || (!running() && mode != CLOSE)) return false; const vec3 rel = flat(F(b.p) - pos), bv = F(W.rollSpeed(b)); vec3 want;
        if (mode == CLOSE) { const vec3 e = flat(pos + closeSpot(0.45f, 0.30f)) - flat(F(b.p)); if (len(e) < 0.12f || (len(wish) < 0.2f && len(e) < 0.18f)) return false; want = F(wantClose(b)) - bv; }
        else { if (len(wish) < 0.3f) return false; const vec3 dir = norm(wish); const float along = dot(rel, dir), side = len(rel - dir * along), gain = dot(bv - vel, dir), l = len(bv), off = l > 0.5f ? acosf(clampf(dot(bv, dir) / l, -1, 1)) : 0; const bool stray = ((off > 0.40f && l > 0.8f) || (side > 0.26f && along < 0.9f && gain < 1.0f)) && !waits(off, side); const float tt = untilTouch(); if (!stray && !(tt >= 0 && tt < 0.075f) && !sooner(along, 0.13f) && !sooner(along, 0.06f)) return false; want = F(wantRun(b, off > 0.7f)) - bv; }
        if (len(flat(want)) < 0.05f) return false; c = norm(flat(want)) * -1.0f; return true;
    }
    // the boot at the ball in a touch: straight on with the laces, the toes down and turned in a little; outwards with the outside of the foot, across with
    // the inside, and back with the sole on top
    Pose touchPose(int i, vec3 c) const {
        const float side = i ? 1.0f : -1.0f, R = (float)W.P.radius; const vec3 b = F(W.balls[cur].p), d = len(flat(c)) > 0.05f ? norm(flat(c)) * -1.0f : fwd(); const float turn = wrapAngle(yawOf(d) - yaw), own_ = turn * side, out = smooth(0.2f, 1.0f, own_), in = smooth(0.15f, 1.0f, -own_), back = smooth(1.7f, 2.2f, fabsf(turn));
        Pose p; p.pitch = -0.30f + 0.18f * tmax(in, out); p.toe = 0; p.yaw = yaw + clampf(turn, -0.8f, 0.8f) * 0.3f * (1 - in) + side * (0.75f * in - (0.22f + 0.25f * out) * (1 - in)); const vec3 e = V(0, tmax(b.y - 0.02f, pos.y - lowest(p.pitch, 0) + 0.012f) - b.y, 0); const float D_ = clear(e, d, p.pitch, 0, p.yaw); p.at = b + e - d * (D_ < 0.05f ? R + 0.10f : D_);
        if (back > 0) { p.at = mix(p.at, b + V(0, R + 0.045f, 0) - d * 0.03f, back); p.pitch = lerpf(p.pitch, 0.22f, back); p.yaw += wrapAngle(yaw - p.yaw) * back; } return p;
    }
    float slowsBy(vec3 p, float v) const { return (float)(W.rollDecel(W.groundSurf(p.x, p.z), v) + 0.5 * W.P.airDensity * W.P.dragSlow * PI * W.P.radius * W.P.radius / W.P.mass * v * v / (1 + W.rollK())); }      // a rolling ball: the grass and the air
    // How long until the ball will want its next touch, on the run. The stride is made a little longer or shorter so that a foot is on its way forward just then
    float untilTouch() const {
        const Ball& b = W.balls[cur]; if (!running() || (charging && !keeps(b)) || loose || (sw.kind && !sw.done) || len(wish) < 2 || !reachable(b, 1.8f) || len(vel) < 2) return -1; const vec3 dir = norm(wish), rel = flat(F(b.p) - pos), bv = F(W.rollSpeed(b)); float x = dot(rel, dir) - (float)K.touchLine - 0.04f, g = dot(bv - vel, dir); if (len(rel - dir * dot(rel, dir)) > 0.4f) return -1;
        x += dot(F(b.v) - bv, dir) * 0.05f - dot(vel, dir) / 120; const float dec = slowsBy(F(b.p), len(bv)), most = fast() ? 1.2f : 0.6f; const float t = comesBack(x, g, dec, most); return t >= most ? -1 : tmax(t, cool);
    }

    // where a place on the boot's middle line goes when the toes are bent up by b. The same sums as in shaders/bend.glsl
    static void bent(float& y, float& z, float b) { const float Z0 = 0.040f, BW = 0.060f, Y0 = -0.012f; const float s = z - Z0; if (fabsf(b) < 1e-3f || s <= 0) return; const float a = b * tmin(s / BW, 1.0f), r = BW / b, h = y - Y0, e = tmax(s - BW, 0.0f); z = Z0 + r * sinf(a) - h * sinf(a) + e * cosf(a); y = Y0 + r * (1 - cosf(a)) + h * cosf(a) + e * sinf(a); }
    static vec3 bootPoint(vec3 at, float yw, float pitch_, float toe_, float y, float z) { bent(y, z, toe_); const float c = cosf(pitch_), s = sinf(pitch_), a = z * c - y * s; return at + V(sinf(yw) * a, z * s + y * c, -cosf(yw) * a); }
    static constexpr float HEEL = -0.070f, BALL = 0.124f, TIP = -0.040f;      // the studs it rolls over
    static float lowest(float pitch_, float toe_) {      // how far the lowest stud is below the middle of the boot
        static const float S[11][2] = { { -0.0165f, -0.097f }, { TIP, -0.076f }, { TIP, -0.026f }, { TIP, 0.047f }, { TIP, 0.058f }, { TIP, 0.084f }, { TIP, 0.094f }, { TIP, 0.119f }, { -0.0385f, 0.133f }, { -0.0325f, 0.158f }, { -0.0170f, 0.177f } };
        float lo = 1; for (auto& k : S) { float y = k[0], z = k[1]; bent(y, z, toe_); lo = tmin(lo, z * sinf(pitch_) + y * cosf(pitch_)); } return lo;
    }
    static float rolled(float pitch_, float toe_) { const float z0 = pitch_ < 0 ? BALL : HEEL; float y = TIP, z = z0; bent(y, z, toe_); return z0 - (z * cosf(pitch_) - y * sinf(pitch_)); }      // how far the middle moves along when the boot rolls over that stud
    static float through(const float (*k)[2], int n, float u) {      // a smooth curve through n points
        int i = 0; while (i < n - 2 && u > k[i + 1][0]) i++; auto slope_ = [&](int j) { const int a = tmax(j - 1, 0), b = tmin(j + 1, n - 1); return (k[b][1] - k[a][1]) / (k[b][0] - k[a][0]); };
        const float h = k[i + 1][0] - k[i][0], t = clampf((u - k[i][0]) / h, 0, 1), t2 = t * t, t3 = t2 * t; return k[i][1] * (2 * t3 - 3 * t2 + 1) + k[i + 1][1] * (3 * t2 - 2 * t3) + h * (slope_(i) * (t3 - 2 * t2 + t) + (i == n - 2 ? 0 : slope_(i + 1)) * (t3 - t2));
    }
    void standStill() {      // both boots flat beside each other
        leg = Leg(); landT = 0; reaching = -1; stepping = false; stride = hipTurn = 0; for (int i = 0; i < 2; i++) { st[i] = Step(); Step& s = st[i]; s.yaw = yaw; s.plant = flat(pos + right() * (i ? 0.12f : -0.12f)); s.gnd = pos.y; foot[i] = pfoot[i] = s.plant + V(0, pos.y - TIP, 0); footPitch[i] = pfootPitch[i] = toe[i] = ptoe[i] = 0; footYaw[i] = pfootYaw[i] = yaw; roll[i] = proll[i] = tiptoe[i] = 0; glue[i] = Glue(); footV[i] = V(0, 0, 0); footAt[i] = foot[i] - pos; memset(footW[i], 0, sizeof footW[i]); poseOf(i, footA[i]); }
    }

    void feet(float dt) {
        if (len(flat(foot[0] - pos)) > 2.5f || len(flat(foot[1] - pos)) > 2.5f) standStill(); legStage(); keepTime(dt);
        const float sp = len(vel), go_ = clampf(sp / 1.2f, 0, 1), cad = cadence(), duty = tmin(lerpf(0.62f, 0.38f, clampf(sp / 7, 0, 1)), 0.92f * cad / tmax(sp, 0.1f)), half = sp * duty / cad * 0.5f, R = (float)W.P.radius; const vec3 md = sp > 0.1f ? vel * (1 / sp) : fwd();
        // the hips turn part of the way into the run, or away from it when you go backwards
        { float a = wrapAngle(yawOf(md) - yaw); if (fabsf(a) > 1.9f) backward = true; else if (fabsf(a) < 1.4f) backward = false; const float t = backward ? -(a > 0 ? PI - a : -PI - a) * 0.6f : a * 0.6f; hipTurn = damp(hipTurn, clampf(t, -1.0f, 1.0f) * clampf(sp / 2, 0, 1), 9, dt); }
        const float hy = yaw + hipTurn; const vec3 hf = V(sinf(hy), 0, -cosf(hy)), hr = V(cosf(hy), 0, sinf(hy)); vec3 home[2]; for (int i = 0; i < 2; i++) home[i] = flat(pos) + hr * (i ? 0.12f : -0.12f) + md * (0.06f * go_);
        { bool up = st[0].up || st[1].up, out = false; for (int i = 0; i < 2; i++) { const float d = len(st[i].plant - home[i]), a = fabsf(wrapAngle(st[i].yaw - hy)); if (d > (stepping ? 0.05f : 0.13f) || a > (stepping ? 0.15f : 0.55f)) out = true; } stepping = sp > 0.3f || up || out; }
        // the last step before a strike: this foot comes down beside the ball and stands there until it is hit
        const int stand = plan.on ? 1 - plan.kicker : sw.kind == KICK && !sw.done && planted ? 1 - sw.foot : -1; if (plan.on) { stepping = planted = true; } else if (stand < 0) planted = false;
        if (plan.on && plan.t <= dt * 0.5f) { landT = 0; if (st[stand].up) { stepFrom(stand, 0); st[stand].p0 = 0.5f; st[stand].soft = 0.14f; } else early = true; }
        const int prop = leg.stage == AFTER ? 1 - leg.foot : -1; const float left_ = tmax(leg.T - leg.t, dt);      // prop: the foot that stands while the other one follows through. The run waits for that one to come down
        if (prop >= 0) { float d = leg.foot * 0.5f - phase; d -= floorf(d); phase += d * tmin(1.0f, dt / left_); landT = 0; }
        else if (landT > 0) { float d = landF * 0.5f - phase; d -= floorf(d + 0.5f); phase += d * tmin(1.0f, dt / landT); landT -= dt; }      // after a touch: the stride waits for the foot that had it
        else if (stepping) { phase += cad * dt; const float tt = fast() ? -1 : untilTouch(); if (tt >= 0) { float e = 2 * (0.78f - phase - cad * (tt + 0.06f)); e -= floorf(e + 0.5f); phase += clampf(e * 0.5f * dt / (tt + 0.06f), -0.3f * cad * dt, 0.3f * cad * dt); } }
        bobT += stepping ? cad * dt : 0; { float e = phase - bobT; e -= floorf(e + 0.5f); bobT += e * (1 - expf(-5 * dt)); } stride = damp(stride, stepping ? 1.0f : 0.0f, 14, dt);
        const float effort = clampf(0.45f + sp / 4, 0, 1);
        vec3 due = V(0, 0, 0); if (sw.kind && !sw.done) { if (sw.kind == KICK) reaching = -1; } else if (!soon(due)) reaching = -1; else if (reaching < 0) reaching = touchFoot(flat(F(ball().p) - pos) + due * R, 0.13f);
        for (int i = 0; i < 2; i++) {
            Step& s = st[i]; const float side = i ? 1.0f : -1.0f; float p = phase + i * 0.5f; p -= floorf(p); const vec3 dir = V(sinf(s.yaw), 0, -cosf(s.yaw)); const float b = dot(md, V(sinf(hy), 0, -cosf(hy))) * go_, ahead = tmax(b, 0.0f);
            const float off = -effort * (b > 0 ? 0.50f + 0.40f * b : 0.50f + 0.25f * b), land = b > 0 ? 0.30f * b * (1 - 1.25f * smooth(6, 8, sp)) : 0.35f * b, kick = tmin(0.12f + 0.15f * sp * ahead, tmax(0.12f, 1.9f + tmin(s.pitch0, 0.0f)));      // the pitch when it leaves the ground, when it lands, and how much further the heel flies up behind
            float a = 0, t = 0, clear = 0; vec3 g; if (leg.stage && leg.foot == i) { const float toeL = clampf(-land, 0, 0.72f); s.ball = false; kickLeg(i, dt, home[i] - flat(pos) + md * half + hf * rolled(land, toeL), land, hy, 1 - go_); continue; }
            const bool sole = soling && i == lastFoot, touch = !sole && sw.kind && sw.kind != KICK && sw.foot == i && !sw.done, near_ = !sole && !touch && reaching == i;
            if (sole || touch || near_) {      // at the ball. It arrives moving, and goes on from there
                // the ball is taken on the side the foot can get to: it does not cut through the ball to be right behind it
                if (near_ || (touch && glue[i].src != 4)) { const vec3 had = touchC; touchC = flat(near_ ? due : F(sw.c)); const vec3 r = flat(foot[i] - F(ball().p)); if (len(touchC) > 0.05f && len(r) > 0.03f) { const float a0 = yawOf(norm(r)), far_ = wrapAngle(yawOf(norm(touchC)) - a0), a1 = a0 + clampf(far_, -1.1f, 1.1f); touchC = V(sinf(a1), 0, -cosf(a1)); } if (near_ && glue[i].src == 5) { const vec3 m_ = mix(touchC, had, expf(-18 * dt)); if (len(m_) > 0.1f) touchC = norm(m_); } }
                s.up = s.busy = s.ball = true; Pose q; if (sole) q = { F(ball().p) + V(0, R + 0.045f, 0) - fwd() * 0.05f, 0.25f, 0.12f, yaw }; else if (sw.kind == SCOOP) q = { F(ball().p) + F(sw.c) * (R + 0.08f), -0.15f, 0.15f, yaw }; else q = touchPose(i, touchC);
                if (touch) q.at = q.at + touchC * (2.5f * tmax(sw.pre - sw.t, 0.0f)); if (near_) q.at = q.at + touchC * 0.16f; const float fl = clampf(Yard::floorAt(W, V(q.at.x, pos.y, q.at.z), 0.42f), pos.y - 0.15f, pos.y + 0.25f); s.gnd += clampf(fl - s.gnd, -3 * dt, 3 * dt); s.slope = damp(s.slope, 0, 30, dt); s.yaw = q.yaw;
                { const vec3 o = q.at - pos; const float l = len(o); if (l > 1.0f) q.at = pos + o * (1 / l); }      // a leg is only so long
                foot[i] = q.at; footPitch[i] = q.pitch; toe[i] = q.toe; footYaw[i] = q.yaw; roll[i] = 0; carry(i, sole ? 3 : near_ ? 5 : 4, sole ? 0.14f : near_ ? 0.13f : sw.pre, dt); foot[i].y = tmax(foot[i].y, s.gnd - lowest(footPitch[i], toe[i])); keepOff(i, dt); tiptoe[i] = 0; continue; }
            if (s.ball) { s.ball = false; stepFrom(i, 0.15f); s.hit = true; } s.busy = false;
            if (stepping && !s.up && (i == stand ? early : (i != prop && p >= duty && p < 0.97f && !s.wait) || len(s.plant - flat(pos)) > (i == prop ? 0.64f : 0.80f))) { if (i == stand) early = false; s.up = true; s.u = 0; s.aside = s.cutV = V(0, 0, 0); s.p0 = i == prop ? 0.5f - cad * left_ : tmin(p, 1 - QUICK * cad); s.from = flat(footAt[i] - s.off - s.shove); s.yaw0 = s.yaw; s.pitch0 = footPitch[i] - s.offP - s.slope; s.toe0 = toe[i] - s.offT; if (i == stand || len(s.from) > 0.60f) { s.n++; s.soft = 0.12f; } }
            if (s.beside && i != stand) { s.beside = false; if (s.up) stepFrom(i, 0.15f); }      // the strike was called off while this foot was on its way to the ball's side: it goes on as a new step, or it would jump
            if (s.up) {
                const bool last = plan.on && i == stand; s.beside = last; const float left = plan.T - plan.t; s.u = tmin(1.0f, s.u + (last ? (left > dt ? (1 - s.u) * dt / left : 1.0f) : cad * dt / (1 - s.p0))); const float u = s.u, T = last ? 0.0f : (1 - s.p0) / cad, toeL = clampf(-land, 0, 0.72f), low = last ? 1.0f : (1 - 0.75f * smooth(0.15f, 0.45f, dot(s.from, md))) * smooth(0.05f, 0.20f, T); const float P[5][2] = { { 0, s.pitch0 }, { 0.28f, s.pitch0 - kick * low }, { 0.72f, -0.05f }, { 0.90f, land + 0.06f * ahead }, { 1, land } }, Q[5][2] = { { 0, s.toe0 }, { 0.25f, 0.10f }, { 0.70f, 0.04f }, { 0.90f, 0.10f }, { 1, toeL } }; a = through(P, 5, u); t = through(Q, 5, u);
                s.yaw = s.yaw0 + wrapAngle(hy - s.yaw0) * smooth(0, 0.9f, u); vec3 to = home[i] - flat(pos) + md * half + hf * rolled(land, toeL); if (last) { to = flat(plan.at - pos) + hr * (side * (0.21f + 0.08f * smooth(0.10f, 0.60f, aimX * side))) - hf * 0.08f + hf * rolled(land, toeL); const float l = len(to); const float most = lerpf(0.95f, 0.75f, smooth(0.35f, 0.70f, fabsf(dot(to, hr)))); if (l > most) to = to * (most / l); }
                auto behind = [&]() {      // a player does not tread on the ball: with the ball in the way the step is a shorter one
                    if (last) return; const Ball& bl_ = ball(); const vec3 q = flat(F(bl_.p) - pos) + (flat(F(bl_.v)) - flat(vel)) * tmin((1 - u) * T, 0.04f), o = g - flat(pos); const float far_ = dot(q, md), over = dot(o, md) + 0.30f - far_, lat = fabsf(dot(o - q, V(-md.z, 0, md.x))); float want = 0; if (over > 0 && far_ > 0.05f && F(bl_.p).y - pos.y < 0.45f && sp > 0.3f) want = tmin(over, 0.45f) * (1 - smooth(0.17f, 0.25f, lat)) * (1 - smooth(0.45f, 0.65f, over)) * smooth(0.3f, 1.2f, sp); s.cutV = mix(md * want, s.cutV, expf(-28 * dt)); g = g - s.cutV; };
                const vec3 m0 = flat(vel) * (-0.8f * (1 - 0.8f * smooth(0.46f, 0.64f, len(s.from))) * tmin(T, 0.30f)), m1 = flat(vel) * (-0.7f * tmin(T, 0.30f)); const float u2 = u * u, u3 = u2 * u; g = flat(pos) + s.from * (2 * u3 - 3 * u2 + 1) + to * (3 * u2 - 2 * u3) + m0 * (u3 - 2 * u2 + u) + m1 * (u3 - u2); behind();
                clear = sinf(PI * u * (1.45f - 0.45f * u)); clear *= clear * low * (0.032f + 0.022f * sp + 0.018f * tmax(sp - 2, 0.0f) * ahead);      // the heel comes up behind early in the swing
                vec3 by = V(0, 0, 0); { const vec3 d = g - flat(foot[1 - i]); const float l = fabsf(dot(d, hf)), need = 0.12f, have = dot(d, hr) * side; if (have < need) by = hr * (side * tmin(need - have, 0.25f) * (1 - smooth(0.20f, 0.36f, l)) * smooth(0, 0.45f, u)); }      // round the other boot, not through it
                if (go_ < 1) { const float oy = footYaw[1 - i]; const vec3 od = V(sinf(oy), 0, -cosf(oy)), o = flat(foot[1 - i]), c = g + by + V(sinf(s.yaw), 0, -cosf(s.yaw)) * 0.035f, d = c - o - od * clampf(dot(c - o, od), -0.07f, 0.14f); const float l = len(d), need = 0.20f * (1 - go_) * smooth(0, 0.35f, u); if (l < need) by += (l > 0.02f ? d * (1 / l) : hr * side) * (need - l); }      // turning on the spot the other boot may lie across the way
                s.aside = mix(by, s.aside, expf(-28 * dt)); g += s.aside;
                if (u >= 1) { s.up = false; if (last) { phase = i * 0.5f + 1.0f; p = 0; } s.wait = p >= duty && p < 0.97f; s.late = p > 0.03f && p < duty; s.plant = g - V(sinf(s.yaw), 0, -cosf(s.yaw)) * rolled(a, t); steps++; if (A) A->play(S_STEP, (0.05f + 0.027f * sp), 0.9f + 0.2f * hashf(steps, 3, 5)); }
            } else {
                if (s.late) { s.late = false; s.n++; s.soft = 0.10f; }      // it came down later than the stride wanted
                if (p < duty) s.wait = false; const float w = p >= 0.97f || s.wait ? 0 : clampf(p / duty, 0, 1); if (w < 0.2f) a = land * (1 - w / 0.2f) * (1 - w / 0.2f); else if (w > 0.46f) a = off * powf((w - 0.46f) / 0.54f, 1.6f); a *= stride; s.tip += clampf(a - s.tip, -30 * dt, 30 * dt); a = s.tip; if (i == prop) { tiptoe[i] = damp(tiptoe[i], -0.07f - (0.22f + 0.53f * blow.pw) * smooth(0, leg.t0 + 0.04f, leg.t), 40, dt); a = tiptoe[i]; } t = clampf(-a, 0, i == prop ? 0.80f : 0.72f); g = s.plant + dir * rolled(a, t);
            }
            s.tip = a; if (i != prop || s.up) tiptoe[i] = s.up ? 0 : a;
            // the ground under it, and which way that slopes
            const vec3 d_ = V(sinf(s.yaw), 0, -cosf(s.yaw)); auto floor_ = [&](float z) { const vec3 q = g + d_ * z; return clampf(Yard::floorAt(W, V(q.x, pos.y, q.z), 0.42f), pos.y - 0.15f, pos.y + 0.25f); }; const float h0 = floor_(-0.06f), h1 = floor_(0.12f), hm = floor_(0.03f), rise = h1 - h0;
            s.gnd += clampf(hm - s.gnd, -3 * dt, 3 * dt); s.slope = damp(s.slope, fabsf(rise) < 0.09f ? atan2f(rise, 0.18f) : 0, 30, dt); g.y = s.gnd - 0.03f * tanf(s.slope) + clear - lowest(a, t); a += s.slope;

            { const vec3 o = g - pos; const float l = len(o); if (l > 1.15f) g = pos + o * (1.15f / l); } foot[i] = g; footPitch[i] = a; toe[i] = t; footYaw[i] = s.yaw; roll[i] = 0; carry(i, 1000 + s.n, s.soft, dt); if (len(s.off) > 0) foot[i].y = tmax(foot[i].y, s.gnd - lowest(footPitch[i] - s.slope, toe[i])); if (s.up || len(s.shove) > 0) keepOff(i, dt);
        }
        for (int i = 0; i < 2; i++) { const float dw = (footPitch[i] - footA[i][0]) / dt - footW[i][0]; if (fabsf(dw) > 40) { footPitch[i] -= (dw - (dw > 0 ? 40 : -40)) * dt; foot[i].y = tmax(foot[i].y, st[i].gnd - lowest(footPitch[i] - st[i].slope, toe[i])); }      // whatever the feet were asked to do, a boot has weight: it does not start or stop tipping all at once
            const vec3 r = foot[i] - pos; float a[4]; poseOf(i, a); footV[i] = (r - footAt[i]) * (1 / dt); footAt[i] = r; for (int q = 0; q < 4; q++) { const float w = a[q] - footA[i][q]; footW[i][q] = (q == 2 ? wrapAngle(w) : w) / dt; footA[i][q] = a[q]; } }
    }

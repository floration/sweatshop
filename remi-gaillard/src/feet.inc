    // feet.inc - part of struct Game: how the boots step. A boot that is down stays where it is on the ground and rolls over it: the heel lands,
    // the sole comes down flat, then the heel lifts off again while the toes are still on the turf, and the boot bends at the ball of the foot.
    // Then it swings through and reaches for the next place. A boot that has something to do with the ball leaves all that and comes back to it.
    struct Step { bool up = false; float p0 = 0, u = 0, yaw = 0, yaw0 = 0, gnd = 0, slope = 0, pitch0 = 0, toe0 = 0; vec3 plant = { 0, 0, 0 }, from = { 0, 0, 0 }, off = { 0, 0, 0 }; float offP = 0, offT = 0, offY = 0; bool busy = false; } st[2];
    float toe[2] = { 0, 0 }, footYaw[2] = { 0, 0 }, pfootPitch[2] = { 0, 0 }, ptoe[2] = { 0, 0 }, pfootYaw[2] = { 0, 0 }, hipTurn = 0, stride = 0; bool stepping = false, backward = false, planted = false, early = false; int steps = 0;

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
        leg = Leg(); stepping = false; stride = hipTurn = 0; for (int i = 0; i < 2; i++) { st[i] = Step(); Step& s = st[i]; s.yaw = yaw; s.plant = flat(pos + right() * (i ? 0.12f : -0.12f)); s.gnd = pos.y; foot[i] = pfoot[i] = s.plant + V(0, pos.y - TIP, 0); footPitch[i] = pfootPitch[i] = toe[i] = ptoe[i] = 0; footYaw[i] = pfootYaw[i] = yaw; roll[i] = proll[i] = tiptoe[i] = 0; }
    }

    void feet(float dt) {
        if (len(flat(foot[0] - pos)) > 2.5f || len(flat(foot[1] - pos)) > 2.5f) standStill(); legStage();
        const float sp = len(vel), go_ = clampf(sp / 1.2f, 0, 1), cad = 0.95f + 0.15f * sp + 0.5f * (1 - go_), duty = tmin(lerpf(0.62f, 0.38f, clampf(sp / 7, 0, 1)), 0.92f * cad / tmax(sp, 0.1f)), half = sp * duty / cad * 0.5f, R = (float)W.P.radius; const vec3 md = sp > 0.1f ? vel * (1 / sp) : fwd();
        // the hips turn part of the way into the run, or away from it when you go backwards
        { float a = wrapAngle(yawOf(md) - yaw); if (fabsf(a) > 1.9f) backward = true; else if (fabsf(a) < 1.4f) backward = false; const float t = backward ? -(a > 0 ? PI - a : -PI - a) * 0.6f : a * 0.6f; hipTurn = damp(hipTurn, clampf(t, -1.0f, 1.0f) * clampf(sp / 2, 0, 1), 9, dt); }
        const float hy = yaw + hipTurn; const vec3 hf = V(sinf(hy), 0, -cosf(hy)), hr = V(cosf(hy), 0, sinf(hy)); vec3 home[2]; for (int i = 0; i < 2; i++) home[i] = flat(pos) + hr * (i ? 0.12f : -0.12f) + md * (0.06f * go_);
        { bool up = st[0].up || st[1].up, out = false; for (int i = 0; i < 2; i++) { const float d = len(st[i].plant - home[i]), a = fabsf(wrapAngle(st[i].yaw - hy)); if (d > (stepping ? 0.05f : 0.13f) || a > (stepping ? 0.15f : 0.55f)) out = true; } stepping = sp > 0.3f || up || out; }
        // the last step before a strike: this foot comes down beside the ball and stands there until it is hit
        const int stand = plan.on ? 1 - plan.kicker : sw.kind == KICK && !sw.done && planted ? 1 - sw.foot : -1; if (plan.on) { stepping = planted = true; } else if (stand < 0) planted = false;
        if (plan.on && plan.t <= dt * 0.5f) { Step& s = st[stand]; if (s.up) { s.pitch0 = footPitch[stand] - s.offP - s.slope; s.toe0 = toe[stand] - s.offT; s.from = flat(foot[stand] - s.off - pos); s.yaw0 = s.yaw; s.u = 0; s.p0 = 0.5f; } else early = true; }
        const int prop = leg.stage == AFTER ? 1 - leg.foot : -1; const float left_ = tmax(leg.T - leg.t, dt);      // prop: the foot that stands while the other one follows through. The run waits for that one to come down
        if (prop >= 0) { float d = leg.foot * 0.5f - phase; d -= floorf(d); phase += d * tmin(1.0f, dt / left_); } else if (stepping) phase += cad * dt; bobT += stepping ? cad * dt : 0; { float e = phase - bobT; e -= floorf(e + 0.5f); bobT += e * (1 - expf(-5 * dt)); } stride = damp(stride, stepping ? 1.0f : 0.0f, 14, dt);
        const float effort = clampf(0.45f + sp / 4, 0, 1);
        for (int i = 0; i < 2; i++) {
            Step& s = st[i]; const float side = i ? 1.0f : -1.0f; float p = phase + i * 0.5f; p -= floorf(p); const vec3 dir = V(sinf(s.yaw), 0, -cosf(s.yaw)); const float b = dot(md, V(sinf(hy), 0, -cosf(hy))) * go_, ahead = tmax(b, 0.0f);
            const float off = -effort * (b > 0 ? 0.50f + 0.40f * b : 0.50f + 0.25f * b), land = b > 0 ? 0.30f * b * (1 - 1.25f * smooth(6, 8, sp)) : 0.35f * b, kick = 0.12f + 0.11f * sp * ahead;      // the pitch when it leaves the ground, when it lands, and how much further the heel flies up behind
            float a = 0, t = 0, clear = 0; vec3 g; if (leg.stage && leg.foot == i) { const float toeL = clampf(-land, 0, 0.72f); kickLeg(i, dt, home[i] - flat(pos) + md * half + hf * rolled(land, toeL), land, hy, 1 - go_); continue; } roll[i] = damp(roll[i], 0, 20, dt);
            if (stepping && !s.up && (i == stand ? early : (i != prop && p >= duty && p < 0.97f) || len(s.plant - flat(pos)) > (i == prop ? 0.74f : 0.80f))) { if (i == stand) early = false; s.up = true; s.u = 0; s.p0 = i == prop ? 0.5f - cad * left_ : tmin(p, 0.96f); s.from = flat(foot[i] - s.off - pos); s.yaw0 = s.yaw; s.pitch0 = footPitch[i] - s.offP - s.slope; s.toe0 = toe[i] - s.offT; }
            if (s.up) {
                const bool last = plan.on && i == stand; const float left = plan.T - plan.t; s.u = tmin(1.0f, s.u + (last ? (left > dt ? (1 - s.u) * dt / left : 1.0f) : cad * dt / (1 - s.p0))); const float u = s.u, T = last ? 0.0f : (1 - s.p0) / cad, toeL = clampf(-land, 0, 0.72f); const float P[5][2] = { { 0, s.pitch0 }, { 0.28f, s.pitch0 - kick }, { 0.72f, -0.05f }, { 0.90f, land + 0.06f * ahead }, { 1, land } }, Q[5][2] = { { 0, s.toe0 }, { 0.25f, 0.10f }, { 0.70f, 0.04f }, { 0.90f, 0.10f }, { 1, toeL } }; a = through(P, 5, u); t = through(Q, 5, u);
                s.yaw = s.yaw0 + wrapAngle(hy - s.yaw0) * smooth(0, 0.9f, u); vec3 to = home[i] - flat(pos) + md * half + hf * rolled(land, toeL); if (last) { to = flat(plan.at - pos) + hr * (side * (0.21f + 0.08f * smooth(0.10f, 0.60f, aimX * side))) - hf * 0.08f + hf * rolled(land, toeL); const float l = len(to); if (l > 0.95f) to = to * (0.95f / l); } const vec3 m0 = flat(vel) * (-0.5f * T), m1 = flat(vel) * (-0.6f * T); const float u2 = u * u, u3 = u2 * u; g = flat(pos) + s.from * (2 * u3 - 3 * u2 + 1) + to * (3 * u2 - 2 * u3) + m0 * (u3 - 2 * u2 + u) + m1 * (u3 - u2);
                clear = sinf(PI * powf(u, 0.8f)) * (0.035f + 0.022f * sp);
                { const vec3 d = g - flat(foot[1 - i]); const float l = fabsf(dot(d, hf)), need = 0.12f * (1 - smooth(0.20f, 0.36f, l)) * smooth(0, 0.15f, u) , have = dot(d, hr) * side; if (have < need) g += hr * (side * (need - have)); }      // round the other boot, not through it
                if (go_ < 1) { const float oy = footYaw[1 - i]; const vec3 od = V(sinf(oy), 0, -cosf(oy)), o = flat(foot[1 - i]), c = g + V(sinf(s.yaw), 0, -cosf(s.yaw)) * 0.035f, d = c - o - od * clampf(dot(c - o, od), -0.07f, 0.14f); const float l = len(d), need = 0.20f * (1 - go_) * smooth(0, 0.15f, u); if (l < need) g += (l > 0.02f ? d * (1 / l) : hr * side) * (need - l); }      // turning on the spot the other boot may lie across the way
                if (u >= 1) { s.up = false; if (last) { phase = i * 0.5f + 1.0f; p = 0; } s.plant = g - V(sinf(s.yaw), 0, -cosf(s.yaw)) * rolled(a, t); steps++; if (A) A->play(S_STEP, (0.05f + 0.027f * sp), 0.9f + 0.2f * hashf(steps, 3, 5)); }
            } else {
                const float w = p >= 0.97f ? 0 : clampf(p / duty, 0, 1); if (w < 0.2f) a = land * (1 - w / 0.2f) * (1 - w / 0.2f); else if (w > 0.46f) a = off * powf((w - 0.46f) / 0.54f, 1.6f); a *= stride; if (i == prop) { tiptoe[i] = damp(tiptoe[i], -0.07f - (0.22f + 0.53f * blow.pw) * smooth(0, leg.t0 + 0.04f, leg.t), 40, dt); a = tiptoe[i]; } t = clampf(-a, 0, i == prop ? 0.80f : 0.72f); g = s.plant + dir * rolled(a, t);
            }
            if (i != prop || s.up) tiptoe[i] = s.up ? 0 : a;
            // the ground under it, and which way that slopes
            const vec3 d_ = V(sinf(s.yaw), 0, -cosf(s.yaw)); auto floor_ = [&](float z) { const vec3 q = g + d_ * z; return clampf(Yard::floorAt(W, V(q.x, pos.y, q.z), 0.42f), pos.y - 0.15f, pos.y + 0.25f); }; const float h0 = floor_(-0.06f), h1 = floor_(0.12f), hm = floor_(0.03f), rise = h1 - h0;
            s.gnd += clampf(hm - s.gnd, -3 * dt, 3 * dt); s.slope = damp(s.slope, fabsf(rise) < 0.09f ? atan2f(rise, 0.18f) : 0, 30, dt); g.y = s.gnd - 0.03f * tanf(s.slope) + clear - lowest(a, t); a += s.slope;

            float k = 30, fp = 0.12f, tb = 0.10f; vec3 at = g; bool busy = false;
            if (soling && i == lastFoot) { busy = true; at = F(ball().p) + V(0, R + 0.045f, 0) - fwd() * 0.05f; k = 45; fp = 0.25f; tb = 0.12f; }
            if (sw.kind && sw.kind != KICK && sw.foot == i) { busy = true; const vec3 c = F(sw.c); const float ext = fabsf(dot(c, fwd())) * 0.14f + fabsf(dot(c, right())) * 0.05f; vec3 hit_ = F(ball().p) + c * (R + ext); hit_.y = tmax(hit_.y, pos.y + 0.05f); if (sw.kind == SCOOP) { fp = sw.done ? 0.35f : -0.15f; tb = 0.15f; }
                if (!sw.done) { at = mix(pfoot[i], hit_, smooth(0, 1, sw.t / sw.pre)); k = 200; } else { const float u = (sw.t - sw.pre) / sw.post; const vec3 thr = pos + flat(foot[i] - pos) - c * 0.008f + V(0, 0.1f + (sw.kind == PUSH ? 0 : 0.35f * sinf(PI * clampf(u, 0, 1))), 0); at = mix(thr, g, smooth(0.4f, 1, u)); k = 40; } }
            if (busy) {
                foot[i] = foot[i] + vel * dt; foot[i] = mix(at, foot[i], expf(-k * dt)); footPitch[i] = damp(footPitch[i], fp, 40, dt); toe[i] = damp(toe[i], tb, 30, dt); footYaw[i] += wrapAngle(yaw - footYaw[i]) * (1 - expf(-30 * dt)); s.off = foot[i] - g; s.offP = footPitch[i] - a; s.offT = toe[i] - t; s.offY = wrapAngle(footYaw[i] - s.yaw);
            } else { const float e = expf(-16 * dt); s.off = s.off * e; s.offP *= e; s.offT *= e; s.offY *= e; if (len(s.off) < 1e-4f) s.off = V(0, 0, 0); foot[i] = g + s.off; footPitch[i] = a + s.offP; toe[i] = t + s.offT; footYaw[i] = s.yaw + s.offY; }
            s.busy = busy; const vec3 o = foot[i] - pos; if (len(o) > 1.15f) foot[i] = pos + o * (1.15f / len(o)); if (busy || len(s.off) > 0) foot[i].y = tmax(foot[i].y, s.gnd - lowest(footPitch[i] - s.slope, toe[i]));
        }
    }

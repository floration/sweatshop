    // headcam.inc - part of struct Game: the head. It hangs on springs from the body, like the camera of touch-grass (camrig.h there, the numbers of its
    // "handheld" one), and gets pushed around by what the body really does: steps when a boot really lands, starting and stopping, the breath, and
    // everything done to the ball. Only for the eye: you still aim exactly where `yaw` and `pitch` point.
    struct Head {
        float ang[3] = { 0, 0, 0 }, angV[3] = { 0, 0, 0 }; vec3 off = { 0, 0, 0 }, offV = { 0, 0, 0 }, vel = { 0, 0, 0 }; float yaw = 0, gait = 0, run = 0, amp = 1, bank = 0, lean = 0, tired = 0, breath = 0, wind = 0, low = 0, accT = 1, accK = 0, accS = 1, fall = 0, jolt = 0, t = 0;
        bool up[2] = { false, false }, first = true; int strikes = 0, misses = 0, touches = 0, n = 0; float out[6] = { 0, 0, 0, 0, 0, 0 }, was[6] = { 0, 0, 0, 0, 0, 0 };      // out: right, up, forward in meters, then yaw, pitch, lean to the right. was: a tick ago
    } head; vec3 joltD = { 0, 0, 0 };
    void moveHead(float dt) {
        Head& H = head; memcpy(H.was, H.out, sizeof H.was); H.t += dt; const float mo = (float)K.bob, ac = (float)K.act, sp = len(vel), D2 = PI / 180, WR = 2 * PI * 9, ZR = 0.6f, WP = 2 * PI * 6, ZP = 0.5f; const vec3 R = right(), F_ = fwd();
        if (H.first) { H.first = false; H.vel = vel; H.yaw = yaw; H.strikes = strikes; H.misses = misses; H.touches = touches; for (int i = 0; i < 2; i++) H.up[i] = st[i].up; }
        float A[3] = { 0, 0, 0 }; vec3 P = V(0, 0, 0); const auto wob = [&](float a, float b, float c, float ph) { return sinf(H.t * a + ph) * 0.5f + sinf(H.t * b + ph * 1.7f) * 0.3f + sinf(H.t * c + ph * 2.9f) * 0.2f; };

        // ---- running. Walking the head goes up and over the standing leg, running it sinks into every step and flies in between
        const bool moving = stepping && sp > 0.4f; H.run = damp(H.run, smooth(1.8f, 2.8f, sp), 4, dt); H.gait = damp(H.gait, moving ? 1.0f : 0.0f, moving ? 4.0f : 6.0f, dt); const float rw = H.run;
        H.tired = clampf(H.tired + ((pad.lb && sp > 6 ? 0.09f : sp > 0.5f ? 0.02f : 0) - H.tired * 0.1f) * dt, 0, 1); const float ex = H.tired;
        for (int i = 0; i < 2; i++) {      // a boot comes down
            const bool land = H.up[i] && !st[i].up; H.up[i] = st[i].up; if (!land || sp < 0.4f) continue; const float side = i ? 1.0f : -1.0f; H.n++; H.amp = 1 + 0.18f * (hashf(H.n, 1, 7) - 0.5f);
            const float k = mo * (0.3f + 0.7f * rw) * clampf(sp / 6, 0.25f, 1.6f) * H.amp * (1 + 0.5f * ex); H.offV.y -= 0.30f * k; H.angV[2] += side * 0.7f * D2 * k * WR * 0.15f; H.angV[0] += side * 0.3f * D2 * k * WR * 0.15f; H.angV[1] -= 0.65f * D2 * k * WR * 0.15f; H.accT = 0; H.accS = side; H.accK = 0.3f * mo * (0.25f + 0.75f * rw) * clampf(sp / 5, 0.3f, 1.5f) * H.amp; }
        if (H.gait > 0.003f) {
            const float S = bobT - floorf(bobT), s = S * 2 - floorf(S * 2), a = H.gait * mo * H.amp, sn = sinf(2 * PI * S), c = clampf(0.45f - 0.02f * sp, 0.26f, 0.45f), dn = clampf(0.038f - 0.0015f * sp, 0.02f, 0.035f), hi = clampf(0.03f - 0.0012f * sp, 0.015f, 0.027f), q = (s - c) / (1 - c);
            const float yW = clampf(0.02f + 0.015f * sp, 0, 0.055f) * (sinf(PI * s) - 0.6366f), yR = (s < c ? -dn * sinf(PI * s / c) : hi * 4 * q * (1 - q)) + dn * c * 0.6366f - hi * (1 - c) * 0.6667f, y = lerpf(yW, yR, rw) * a, on = (sn < 0 ? -1.0f : 1.0f) * powf(fabsf(sn), 0.35f) * 0.3f * rw * a, heave = sinf(bobT * PI) * 0.3f * rw * a;
            P += V(-(lerpf(0.025f, 0.010f, rw) * sn * 0.5f * a + on * 0.015f), y + heave * 0.012f, -lerpf(0.008f, 0.006f, rw) * sinf(2 * PI * s) * a);
            A[0] += -(0.5f + 0.6f * rw) * D2 * 0.75f * sinf(2 * PI * S + 0.6f) * a - on * 0.6f * D2; A[1] += -0.5f * y / 4 - 0.17f * D2 * sinf(2 * PI * s) * a + heave * 0.8f * D2; A[2] += -(0.3f + 0.15f * rw) * D2 * sn * a - on * D2;
        }
        const vec3 acc = (vel - H.vel) * (1 / dt); H.vel = vel; const vec3 la = V(dot(acc, R), 0, dot(acc, F_)); H.lean = damp(H.lean, (clampf(-la.z * 0.0016f, -0.05f, 0.05f) - (0.5f + 0.15f * sp) * D2 * rw * H.gait) * mo, 5, dt); A[1] += H.lean;
        const float turn = wrapAngle(yaw - H.yaw) / dt; H.yaw = yaw; H.bank = damp(H.bank, clampf(turn * 0.012f, -0.07f, 0.07f) * mo, 6, dt); A[2] += H.bank;
        H.breath += 2 * PI * 14 * (1 + 1.6f * ex) / 60 * dt; if (H.breath > 200 * PI) H.breath -= 200 * PI; { const float b = (sinf(H.breath) + 0.3f * sinf(2 * H.breath - 0.6f)) * 0.25f * (1 + 2 * ex) * D2 * mo; A[1] += b * 0.5f; P.y += b * 0.35f; }
        { const float k = mo * 0.10f * D2; A[0] += k * wob(1.3f, 2.1f, 0.7f, 1.1f); A[1] += k * wob(0.83f, 1.61f, 2.71f, 6.3f); A[2] += k * wob(0.57f, 1.19f, 1.93f, 7.7f); }
        if (pos.y > Yard::floorAt(W, pos, 0.42f) + 0.05f) H.fall = tmin(H.fall, vy); else { if (H.fall < -1.5f) { const float k = clampf(-H.fall / 6, 0, 2) * mo; H.offV.y -= 0.6f * k; H.angV[1] -= 6 * D2 * k * WR * 0.15f; } H.fall = 0; }

        // ---- what you do with the ball. Winding up you sink into the standing leg and lean away from the kicking one, the hips open, and with the
        // swing all of that goes forward and across
        const bool ready = charging || buffer > 0; const int k_ = leg.stage ? leg.foot : ready ? strong() : sw.kind == KICK ? sw.foot : strong(); const float s_ = k_ ? 1.0f : -1.0f, in = clampf(aimX * s_, -1, 1); H.wind = damp(H.wind, ready ? 0.3f + 0.7f * (charging ? power : clampf(bufPower, 0, 1)) : 0, ready ? 7.0f : 10.0f, dt); H.low = damp(H.low, mode == CLOSE ? 0.050f : mode == SOLE ? 0.035f : 0, 7, dt);
        { const float w = H.wind * ac; P += V(-s_ * 0.012f * w, -0.030f * w, -0.012f * w); A[1] -= 0.018f * w; A[2] -= s_ * 0.012f * w; } P.y -= H.low * ac; if (soling) { P.x -= (lastFoot ? 1 : -1) * 0.025f * ac; A[2] -= (lastFoot ? 1 : -1) * 0.012f * ac; }
        if (leg.stage == WIND || leg.stage == COCK) { const float w = ac * (0.35f + 0.65f * H.wind); P += V(-s_ * 0.035f, -0.022f, 0.02f) * w; A[0] += s_ * 0.022f * w; A[1] -= 0.015f * w; A[2] -= s_ * (0.030f + 0.020f * tmax(in, 0.0f)) * w; if (mod == CHIP) { P.z -= 0.05f * w; A[1] += 0.03f * w; } }
        if (leg.stage == WHIP) { const float w = ac * (0.25f + 0.75f * sw.power); P += V(-s_ * 0.045f, -0.030f, 0.05f) * w; A[0] -= s_ * 0.030f * w; A[1] -= 0.030f * w; A[2] -= s_ * (0.040f + 0.025f * tmax(in, 0.0f)) * w; }
        if (leg.stage == AFTER) { const float u = clampf(leg.t / tmax(leg.T, 0.01f), 0, 1), w = ac * (0.2f + 0.8f * blow.pw); P += V(-s_ * 0.030f * (1 - u), 0.035f * sinf(PI * u), 0.045f * (1 - u)) * w; A[0] -= s_ * 0.030f * (1 - u) * w; A[1] += 0.030f * sinf(PI * u) * w; A[2] -= s_ * 0.035f * (1 - u) * w; }
        if (sw.kind == PUSH && !sw.done) { const float o = sw.foot ? 1.0f : -1.0f; P.x -= o * 0.010f * ac; A[2] -= o * 0.010f * ac; } if (sw.kind == SCOOP && !sw.done) { P.y -= 0.02f * ac; }
        if (strikes > H.strikes) { const float w = ac * (0.15f + 0.85f * blow.pw); H.offV += V(0, -0.45f, 1.1f) * w; H.angV[1] -= 2.4f * w; H.angV[2] -= s_ * 1.6f * w; H.angV[0] -= s_ * 0.8f * w; }      // the ball is heavy
        else if (misses > H.misses) { H.offV += V(-s_ * 0.5f, -0.3f, 1.3f) * ac; H.angV[0] -= s_ * 2.2f * ac; H.angV[2] -= s_ * 2.8f * ac; }      // and one that is not there pulls you round
        else if (touches > H.touches) { const float o = sw.foot ? 1.0f : -1.0f, w = ac * clampf(0.5f + sp * 0.08f, 0, 1.2f); if (sw.kind == SCOOP) { H.offV.y += 0.7f * ac; H.angV[1] += 1.0f * ac; } else { H.angV[1] -= 0.45f * w; H.angV[2] += o * 0.45f * w; H.offV.y -= 0.10f * w; } }
        H.strikes = strikes; H.misses = misses; H.touches = touches; if (H.jolt > 0) { H.offV += V(dot(joltD, R), 0.1f, dot(joltD, F_)) * (0.09f * H.jolt * ac); H.angV[1] += dot(joltD, F_) * -0.16f * H.jolt * ac; H.angV[2] += dot(joltD, R) * 0.16f * H.jolt * ac; H.jolt = 0; }      // the ball hits you

        for (int n = 0; n < 4; n++) { const float h = dt / 4; for (int i = 0; i < 3; i++) { H.angV[i] += (WR * WR * (A[i] - H.ang[i]) - 2 * ZR * WR * H.angV[i]) * h; H.ang[i] += H.angV[i] * h; } H.offV += ((P - H.off) * (WP * WP) - H.offV * (2 * ZP * WP) - la * (0.25f * mo)) * h; H.off += H.offV * h; }
        H.off = V(clampf(H.off.x, -0.15f, 0.15f), clampf(H.off.y, -0.18f, 0.12f), clampf(H.off.z, -0.15f, 0.15f)); H.accT += dt; const float x = H.accT / 0.02f, hit_ = H.accT < 0.25f ? H.accK * x * expf(1 - x) : 0;      // the knock of the heel, too quick for the springs
        const float o[6] = { H.off.x + hit_ * H.accS * 0.004f, H.off.y - hit_ * 0.012f, H.off.z, H.ang[0] + hit_ * H.accS * 0.25f * D2, H.ang[1] - hit_ * 0.7f * D2, H.ang[2] + hit_ * H.accS * 0.5f * D2 }; memcpy(H.out, o, sizeof o);
    }

    // ---- L3: you turn round to the ball and look at it. The way a head and a body do it: they get going, are fastest halfway and settle, and further round takes
    // longer. The ball may move meanwhile, you follow it. The smoothest way there is worked out again every tick from where you are and how fast you turn
    struct Seek { bool on = false; float t = 0, T = 0, e = 0, v = 0, a = 0, pv = 0, pa = 0, last = 0; } seek;
    static float seekTime(float a) { return 0.20f + 0.21f * fabsf(a); }
    float gazeAt() const { const vec3 b = F(W.balls[cur].p); return clampf(atan2f(b.y - pos.y - 1.68f, tmax(len(flat(b - pos)) + 0.12f, 0.2f)), -1.0f, 0.7f); }
    void lookAtBall() { const vec3 r = flat(F(ball().p) - pos); if (len(r) < 0.05f) return; seek = Seek(); seek.on = true; seek.last = yawOf(r); seek.e = wrapAngle(seek.last - yaw); seek.v = lookVx; seek.pv = lookVy; seek.T = tmax(seekTime(seek.e), seekTime((gazeAt() - pitch) * 0.8f)); }
    void seekOn(float dt) {
        Seek& s = seek; s.t += dt; const vec3 r = flat(F(ball().p) - pos); const float tau = tmax(s.T - s.t, 0.12f); float vt = 0; if (len(r) > 0.3f) { const float g = yawOf(r), d = wrapAngle(g - s.last); s.last = g; s.e += d; vt = clampf(d / dt, -4, 4); }
        s.a += (60 * s.e / (tau * tau * tau) - 36 * (s.v - vt) / (tau * tau) - 9 * s.a / tau) * dt; s.v += s.a * dt; yaw += s.v * dt; s.e -= s.v * dt;
        s.pa += (60 * (gazeAt() - pitch) / (tau * tau * tau) - 36 * s.pv / (tau * tau) - 9 * s.pa / tau) * dt; s.pv += s.pa * dt; pitch += s.pv * dt; lookVx = s.v; lookVy = s.pv; if (s.t > s.T + 0.45f) s.on = false;
    }

    // ---- after a strike or a pass you watch the ball: up with a chip, down again with it, and round to where it goes. Until you look somewhere yourself, wind up
    // again, or it comes back to you or stops. One that is thrown back or put at your feet meanwhile you look at the way L3 does
    struct Watching { bool on = false, away = false; int ball = 0; float t = 0, still = 0, ly = 0, lp = 0; vec3 last = { 0, 0, 0 }; } eyes;
    vec3 eyesAim(const Ball& b) const { const vec3 e = F(b.p) - pos - V(0, 1.68f, 0); const float d = len(flat(e)); return V(d > 0.8f ? yawOf(flat(e)) : eyes.ly, clampf(atan2f(e.y, tmax(d, 0.2f)), -0.58f, 1.2f), d); }
    void watchBall() { if (K.watch < 0.5) return; eyes = Watching(); eyes.on = true; eyes.ball = cur; eyes.last = F(ball().p); eyes.ly = yaw; const vec3 a = eyesAim(ball()); eyes.ly = a.x; eyes.lp = a.y; seek.on = false; }
    void watchOn(float dt) {
        Watching& s = eyes; const Ball& b = W.balls[s.ball]; const vec3 p = F(b.p); if (s.ball != cur) { s.on = false; return; } if (len(p - s.last) > 1.5f) { s.on = false; lookAtBall(); return; } s.last = p; s.t += dt; const vec3 a = eyesAim(b); const float w = 7.5f * smooth(0, 0.26f, s.t), ry = clampf(wrapAngle(a.x - s.ly) / dt, -4, 4), rp = clampf((a.y - s.lp) / dt, -4, 4); s.ly = a.x; s.lp = a.y;
        lookVx = clampf(lookVx + (w * w * wrapAngle(a.x - yaw) + 2 * w * (ry - lookVx)) * dt, -5, 5); lookVy = clampf(lookVy + (w * w * (a.y - pitch) + 2 * w * (rp - lookVy)) * dt, -5, 5); yaw += lookVx * dt; pitch += lookVy * dt;
        s.away |= a.z > 2.5f; s.still = len(F(b.v)) < 0.8f ? s.still + dt : 0; if (s.still > 0.35f || (s.away && a.z < 1.6f && p.y < pos.y + 1.2f)) s.on = false;
    }

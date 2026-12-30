// body.h - the falling diver as a real body: the air pushes on every part of him where that part is and as fast as that part
// moves, which carries him along and twists him. His own hands and legs only add a limited twist on top of that, and only as
// long as the air reaches them the right way. Lose it and he tumbles until his arch brings him back belly down.
#pragma once
#include "poses.h"

struct Body {
    vec3 pos, vel, F, U, R, w;                                    // F, U, R: his head, his back, his right. w: how he is turning, rad/s
    float yaw, pitch, roll;                                       // read off F, U and R
    float pose, brake, aimYaw, aimPitch, course, lean, t;                     // pose: 0 the box, 1 the track
    float daze, over; float control, wild;                                          // over: 1 once he flies on his back. How much say he has over his body right now, and how lost he has been lately, 0..1
    Walk walk; float was[3];                                                  // which position he is in, and what his turning weight was a moment ago
    bool wound, catching, turning, wasTuck, wasBack; int stunt; bool stuntEnd; float stuntDir, stuntBy, stuntLeft, stuntT, missX, missY, offX, offY, boxT, fresh, spill, shaky; float turnDir, dodgeT, dodgeCool, coil, swoop, held; int dodgeS;      // aerials: held: how long he keeps the heading he had before a trick
    vec3 air, drag, lift, torque; float strength, terminal;       // last step's forces in newtons, and what the air twists him with, for the debug display
    void reset(vec3 p, vec3 v, float y) { memset(this, 0, sizeof *this); pos = p; vel = v; yaw = course = y; control = 1; F = dirFrom(y, 0); U = V(0, 1, 0); R = cross(F, U); }
    // off the edge: 1 the gainer, over backward laid out, 2 the standing twist, around his own length while he is still upright. He always finishes the turn he is in
    void begin(int k, float dir) { stunt = k; stuntDir = dir; stuntBy = stuntT = 0; stuntLeft = 6; stuntEnd = false; }
    // what a bad push off the edge does to the trick he is going into, -1..1. x: off to the right, y: leaning back, or with less than 0 head low. off: what of it has got to him so far
    // fresh: just out of a clean twist, slow air under him but not lost. boxT: how long he still catches himself in the box after a standing twist. spill: how much of his lift a dodge has just cost him. shaky: how far reaching for the handle has brought him out of balance
    void botched(float x, float y) { missX = x; missY = y; }
    void face(float y) { spinBy(V(0, -wrapAngle(y - yaw), 0)); angles(); course = yaw; }
    float ease() const { return walk.w(K_TRACK); }
    float onBack() const { return tmin(1.0f, walk.w(K_BACK) + over * ease()); }      // flying on his back: in the back position when he skydives, still in the track when he tracks
    float small1() const { return walk.w(K_TUCK); }      // how far he is rolled up
    static vec3 turned(vec3 v, vec3 k, float c, float s) { return v * c + cross(k, v) * s + k * (dot(k, v) * (1 - c)); }
    void spinBy(vec3 r) { float a = len(r); if (a < 1e-7f) return; vec3 k = r * (1 / a); float c = cosf(a), s = sinf(a); F = norm(turned(F, k, c, s)); U = turned(U, k, c, s); U = norm(U - F * dot(U, F)); R = cross(F, U); }
    void angles() {
        pitch = asinf(clampf(F.y, -1, 1)); vec3 h = flat(F) * tmax(fabsf(U.y), 0.15f) - flat(U) * (onBack() > 0.5f && U.y < 0 ? -F.y : F.y); if (len(h) > 0.12f) yaw = yawOf(h);       // head down his back shows the heading, not his head
        vec3 r0 = V(cosf(yaw), 0, sinf(yaw)); r0 = r0 - F * dot(r0, F); if (len(r0) > 0.1f) { r0 = norm(r0); roll = atan2f(dot(U, r0), dot(U, cross(r0, F))); }
    }
    void step(const Phys& P, const Fly& in, vec3 wind, float dt) { int n = (int)ceilf(dt * 100 - 0.01f); Fly f = in; for (int i = 0; i < n; i++) { tick(P, f, wind, dt / n); f.mx = f.my = 0; f.dodge = 0; } }
    void tick(const Phys& P, const Fly& in, vec3 wind, float dt) {
        const float D = PI / 180; t += dt; if (boxT > 0 && (walk.at(K_BOX) || in.tuck || in.pull)) boxT = in.tuck || in.pull ? 0 : boxT - dt; const bool settling = stunt == 2 || boxT > 0; bool lean_in = (in.track || in.dive > 0.15f) && !settling; over = approach(over, in.back ? 1.0f : 0.0f, dt / 0.4f);      // tracking on his back is the same track after half a roll
        daze = tmax(0.0f, daze - dt); float loose = 0.94f * smooth(0, 0.5f, daze);      // after a bad push off the edge it takes him a moment before he does anything about the way he turns
        // how much air he has to work with, 0 just off the edge to 1 near his terminal speed in the box. Without it he goes into the track slowly, and slower still while he is already swinging
        float calm = smooth(0.2f, 0.92f, len(vel - wind) / sqrtf(2 * P.mass * P.gravity / tmax(P.air_density * P.drag_coefficient * P.neutral_belly, 1e-3f)));
        float swing = clampf((sqrtf(dot(w, R) * dot(w, R) + dot(w, F) * dot(w, F)) - 0.5f) / 1.5f, 0, 1) * (1 - calm), entry = lerpf(tmax(P.track_time_slow, P.track_time), P.track_time, calm) / (1 - 0.6f * swing);
        // which position he goes for. A flip starts with a throw of the arms, a fast spin ends with everything out
        dodgeT -= dt; dodgeCool -= dt; held = tmax(0.0f, held - dt); float spinning = len(w); const vec3 hc = dirFrom(course, 0), rc = V(cosf(course), 0, sinf(course)); bool opening = false;
        if (!stunt && !in.tuck && !catching) missX = missY = 0; offX = approach(offX, missX, 2.4f * dt); offY = approach(offY, missY, 2.4f * dt);
        // the line he twists around: straight up from a good exit. Head low it goes over forward, until he spins head down, leaning back it goes the other way, and to the side he pushed off to
        const float fore = 0.18f - offY * (offY < 0 ? 2.65f : 1.55f), over1 = 0.95f * offX; const vec3 upT = turned(V(0, 1, 0) * cosf(fore) + hc * sinf(fore), hc, cosf(over1), sinf(over1)), backT = turned(V(0, 1, 0) * sinf(fore) - hc * cosf(fore), hc, cosf(over1), sinf(over1));
        const vec3 sideT = turned(turned(rc, hc, cosf(over1), sinf(over1)), V(0, 1, 0), cosf(0.7f * offX), -sinf(0.7f * offX)); const float layRate = P.lay_rate * clampf(1 + 0.45f * offY, 0.5f, 1.4f);      // the gainer goes over his shoulder instead, and head low it hardly gets around
        if (stunt) { const vec3 k = stunt == 1 ? R : F * stuntDir, to = stunt == 1 ? V(0, 1, 0) : backT, flatTo = to - k * dot(to, k); stuntBy += dot(w, k) * dt; held = 1.1f; float left = len(flatTo) > 0.05f ? atan2f(dot(k, cross(U, flatTo)), dot(U, flatTo)) : stuntLeft; if (left < 0 && !stuntEnd) left += 2 * PI;
            // he brakes over the last part of a turn. Is there not enough of it left when the keys come up, he goes around once more. Then he holds still for a moment before he flies on
            stuntLeft = left; const float brakeAt = (stunt == 1 ? layRate : P.stand_rate) * 0.27f; if (!in.air && stuntBy > 2.8f && left < brakeAt && left > brakeAt * 0.7f) stuntEnd = true; if (stuntEnd) { stuntT += dt; opening = left < 0.9f; } if ((stuntEnd && ((fabsf(left) < 0.14f && len(w) < 0.9f) || stuntT > 1.5f)) || in.tuck || in.pull) { boxT = stunt == 2 && !in.tuck && !in.pull ? 0.38f : 0; fresh = boxT > 0 && fabsf(missX) + fabsf(missY) < 0.25f ? 2.2f : 0; stunt = 0; opening = false; } }
        if (in.dodge && dodgeCool <= 0 && !in.tuck && !in.pull && !turning && !stunt && small1() < 0.3f) { dodgeS = in.dodge > 0 ? 1 : -1; dodgeT = P.dodge_time; dodgeCool = P.dodge_time + P.dodge_rest; }
        if (in.tuck) { catching = false; dodgeT = 0; held = 1.1f; if (walk.at(K_START) || small1() > 0.5f) wound = true; } else { if (wasTuck && spinning > 1.8f) catching = true; wound = false; if (walk.at(K_CATCH)) catching = false; } wasTuck = in.tuck;
        if (in.back != wasBack) { wasBack = in.back; turning = true; turnDir = in.roll != 0 ? (in.roll > 0 ? 1.0f : -1.0f) : in.spin < -0.3f ? -1.0f : 1.0f; held = 1.1f; }
        int open = lean_in ? K_TRACK : in.back ? K_BACK : K_BOX, goalKey = in.pull ? K_PULL : stunt && !opening ? (stunt == 1 ? K_LAY : K_TWIST) : in.tuck ? (!wound && (in.flip != 0 || in.roll != 0 || walk.a == K_PUSH) ? K_START : K_TUCK) : catching ? K_CATCH : dodgeT > 0 ? (dodgeS > 0 ? K_DODGER : K_DODGEL) : open;
        walk.go(goalKey, dt, lean_in ? entry : P.track_time); pose = walk.between(K_BOX, K_TRACK) ? (walk.a == K_BOX ? walk.t : 1 - walk.t) : ease(); const float wT = walk.w(K_TUCK), wK = walk.w(K_BACK), wU = over * ease(), wB = tmax(wK, wU), wS = walk.w(K_START), wD = walk.w(K_DODGEL) + walk.w(K_DODGER);
        brake = approach(brake, lean_in ? 0 : clampf(in.brake, 0, 1), 3.5f * dt); float e = ease();
        air = vel - wind; float s = len(air), grip = clampf(s / 55, 0.35f, 1.3f); vec3 a = s > 0.5f ? air * (1 / s) : V(0, -1, 0); float nose = dot(F, a), front = -dot(U, a);

        // the air on each part of him
        const float sb = lerpf(P.neutral_belly, P.brake_belly, brake), sa = lerpf(P.neutral_along, P.brake_along, brake), sd = lerpf(P.neutral_side, P.brake_side, brake);
        const float AREA[K_N][3] = { { sb, sa, sd }, { P.track_belly, P.track_along, P.track_side }, { P.tuck_area, P.tuck_area, P.tuck_area }, { P.back_belly, P.back_along, P.back_side }, { P.neutral_belly, P.neutral_along * 0.8f, P.neutral_side * 0.8f },
            { P.brake_belly, P.brake_along, P.brake_side }, { P.track_belly * 1.1f, 0.35f, 0.7f }, { P.track_belly * 1.1f, 0.35f, 0.7f }, { sb, sa, sd }, { P.neutral_belly, P.neutral_along, P.neutral_side }, { P.neutral_belly * 1.1f, P.neutral_along, P.neutral_side }, { P.neutral_belly * 0.85f, P.neutral_along * 0.6f, P.neutral_side * 0.7f } };
        const int ka = walk.a, kb = walk.b; const float mixT = ka == kb ? 0.0f : walk.w(kb); auto area = [&](int i) { return lerpf(AREA[ka][i], AREA[kb][i], mixT); };
        const Shape &A0 = SHAPES[ka], &A1 = SHAPES[kb]; float belly = area(0), along = area(1), side = area(2);
        // drawing arms and legs in or out changes how his weight is spread, not how much turning is in him: small and he spins faster, long and he slows down
        const float I[3] = { P.inertia_pitch * lerpf(A0.I[0], A1.I[0], mixT), P.inertia_yaw * lerpf(A0.I[1], A1.I[1], mixT), P.inertia_roll * lerpf(A0.I[2], A1.I[2], mixT) };
        if (was[0] > 0) { const vec3 ax[3] = { R, U, F }; float q[3]; for (int i = 0; i < 3; i++) q[i] = dot(w, ax[i]) * (was[i] / I[i]); if (was[0] != I[0] || was[1] != I[1] || was[2] != I[2]) w = R * q[0] + U * q[1] + F * q[2]; } for (int i = 0; i < 3; i++) was[i] = I[i];
        float part[5][4], mid = 0; for (int i = 0; i < 5; i++) { for (int j = 0; j < 4; j++) part[i][j] = lerpf(A0.part[i][j], A1.part[i][j], mixT); mid += lerpf(A0.part[i][0] * A0.part[i][3], A1.part[i][0] * A1.part[i][3], mixT); }
        float k = 0.5f * P.air_density * P.drag_coefficient * s, tail = lerpf(0.04f, P.tail, e); vec3 all = V(0, 0, 0); torque = V(0, 0, 0);
        for (const auto& p : part) for (int m = p[1] > 0 ? -1 : 1; m <= 1; m += 2) {
            float weight = p[0] * (p[1] > 0 ? 0.5f : 1.0f); vec3 r = R * (p[1] * m) + U * p[2] + F * (p[3] - mid), v = air + cross(w, r);
            vec3 fs = R * (-k * side * weight * dot(v, R)), fb = U * (-k * belly * weight * dot(v, U)) + F * (-k * along * weight * dot(v, F));
            all += fs + fb; torque += (cross(r, fb) + cross(r - F * tail, fs)) * P.tumble;      // from the side his long legs win, and that end swings downwind
        }
        lift = V(0, 0, 0); strength = 0;
        if (s > 0.5f) { vec3 to = F - a * nose; float l = len(to); drag = a * dot(all, a); lift = all - drag;
            // out of a steep dive with the nose coming up, the air he has built up under him carries him flat for a moment
            if (s > 58 && F.y < -0.67f) coil = tmin(1.0f, coil + dt / 0.7f); else { if (coil > 0.25f && e > 0.5f && over < 0.5f && dot(w, R) > 0.45f && s > 56) { swoop = tmax(swoop, coil * smooth(54, 74, s)); if (F.y > -0.55f) coil = 0; } else coil = tmax(0.0f, coil - dt * 0.7f); } swoop = tmax(0.0f, swoop - dt / P.swoop_time);
            if (front > 0 && nose > 0 && l > 1e-3f) { strength = e * 2 * nose * front * (1 + P.swoop_force * swoop); lift += to * (0.5f * P.air_density * s * s * P.track_force * strength / l); }
            else if (front < 0 && nose > 0 && wB > 0 && l > 1e-3f) { strength = 2 * nose * -front * (wK * P.back_force + wU * P.back_track); lift += to * (0.5f * P.air_density * s * s * P.track_force * strength / l); }
            spill = tmax(spill - dt * 0.75f, wD); lift = lift * (1 - P.dodge_cost * tmin(spill, 1.0f)); if (wD > 0) { vec3 out1 = V(cosf(yaw), 0, sinf(yaw)) * (float)dodgeS; out1 = out1 - a * dot(out1, a); lift += out1 * (0.5f * P.air_density * s * s * P.dodge_area * wD); } }
        else drag = all;

        // what he does about it. On his belly or head first the air reaches his hands and legs, on his side or back it mostly doesn't
        control = tmax(clampf(front + tmax(nose, 0.0f), P.lost_control, 1), 1 - s / 25);
        control = lerpf(control, tmax(clampf(-front + tmax(nose, 0.0f), P.lost_control, 1) * (wU > wK ? 0.85f : P.back_control), 1 - s / 25), wB);
        float lost = tmax(tmax(clampf(1.25f - control * 1.6f, 0, 1) * (1 - wB * smooth(0.3f, 0.6f, -front)), clampf(len(w) / 4 - 0.8f, 0, 1)), clampf((fabsf(R.y) - 0.6f) * 3, 0, 1)) * (1 - tmax(wT, wS)) * (turning || catching || stunt ? 0.0f : 1.0f); fresh = tmax(0.0f, fresh - dt); if (len(w) < 3) lost *= 1 - smooth(0, 0.6f, fresh); wild = damp(wild, lost, lost > wild ? 10.0f : 1.8f, dt);
        float base = (in.track ? lerpf(in.brake > 0 ? lerpf(P.track_pitch, 4, in.brake) : P.track_pitch, P.steep_pitch, clampf(in.dive, 0, 1)) : in.dive > 0 ? P.dive_pitch * smooth(0, 1, in.dive) : 0) * D;
        if (in.back && !lean_in) base = lerpf(in.brake > 0 ? lerpf(P.back_pitch, 2, in.brake) : P.back_pitch, -50, clampf(in.dive, 0, 1)) * D; const float ey = tmax(e, wB);
        if (lean_in || in.back) { aimPitch = clampf(base + aimPitch + in.my, P.pitch_down * D, P.pitch_up * D) - base; aimYaw = clampf(aimYaw + in.mx, -0.7f, 0.7f); } else { aimPitch = damp(aimPitch, 0, 4, dt); aimYaw = damp(aimYaw, 0, 6, dt); }
        float asked = clampf(aimYaw * 4, -P.track_turn, P.track_turn); aimYaw -= asked * dt; float turn = clampf(in.spin, -1, 1) * lerpf(P.spin_rate, P.track_turn, ey) + asked, wob = P.wobble * D * grip * (1 + 1.5f * wK + 0.5f * wU);
        const bool trick = in.tuck || catching || turning || held > 0; if (trick) course = wrapAngle(course + (wT + wS < 0.2f ? asked * dt : 0)); else if (in.roll != 0 || loose > 0.3f || control < 0.6f - 0.25f * wB || U.y * (in.back ? -1 : 1) < 0.05f || wild > 0.3f) course = yaw; else course = wrapAngle(course + turn * dt);      // the heading he keeps, until the air takes it from him
        lean = damp(lean, turn * tmax(in.back ? -U.y : U.y, 0.0f), 7, dt);      // he banks for the turn he means to make. Banking for how fast he happens to turn feeds itself when the nose is far down
        turn += clampf(wrapAngle(course - yaw) * 3, -1.2f, 1.2f);
        float level = clampf(lean * P.lean * (0.3f + 0.7f * ey), -0.6f, 0.6f) + 0.75f * dodgeS * wD + wob * (sinf(t * 1.7f + 2) + 0.5f * sinf(t * 4.3f)), want = (base + aimPitch) * ey + wob * (sinf(t * 2.3f) + 0.5f * sinf(t * 5.1f + 1));
        vec3 r0 = V(cosf(yaw), 0, sinf(yaw)), up = (cross(r0, dirFrom(yaw, want)) * cosf(level) + r0 * sinf(level)) * (in.back ? -1.0f : 1.0f), err = cross(U, up); float l = len(err);
        err = (l > 0.02f ? err * (1 / l) : F) * (atan2f(l, dot(U, up)) * tmin(3.5f, P.response * grip * 0.6f));                 // the shortest way from how his back points to how he wants it
        // the half twist: he throws himself around his own length and slows down as he gets there
        float rollBy = clampf(in.roll, -1, 1) * P.roll_rate; if (turning) { vec3 upF = up - F * dot(up, F); float left = atan2f(dot(F, cross(U, upF)), dot(U, upF)) * turnDir; if (left < -1.2f) left += 2 * PI; if (left < 0.45f || in.tuck) turning = false; else rollBy = turnDir * clampf(left * 4, 1.4f, P.twist_rate); }
        const bool flipping = in.tuck && in.flip != 0, tuckRoll = in.tuck && in.roll != 0; const float tucked = tmax(wT, in.tuck ? wS : 0.0f);
        bool rolling = in.roll != 0 || turning; float mine = (turning ? tmax(P.roll_hold, 0.6f) : rolling ? P.roll_hold : 1.0f) * (1 - loose), hold = control * control * mine; const vec3 ax[3] = { R, U, F };
        float nod = P.pitch_rate * (lean_in && wild < 0.3f ? lerpf(0.35f, 1, calm) : 1.0f);      // how fast he lets the nose go
        const float goal[3] = { clampf(dot(err, R), -nod, nod) - turn * R.y, -turn * U.y, rolling ? rollBy : clampf(dot(err, F), -P.roll_rate, P.roll_rate) - turn * F.y };
        float W[3], A[3]; for (int i = 0; i < 3; i++) W[i] = dot(w, ax[i]);
        const float gyro[3] = { (I[2] - I[1]) * W[1] * W[2], (I[0] - I[2]) * W[2] * W[0], (I[1] - I[0]) * W[0] * W[1] };      // a spin about one axis leaks into the others
        for (int i = 0; i < 3; i++) {
            bool own = i == 2 && rolling; float fromAir = (dot(torque, ax[i]) + gyro[i]) / I[i], most = (own ? P.roll_strength : i == 2 ? 24.0f * control * (1 - loose) : 9.0f * control * mine) * grip;
            A[i] = fromAir + clampf((goal[i] - W[i]) * P.response * grip * (own ? 1.0f : mine) - fromAir * (own ? 0.8f : hold), -most, most);
            if (tucked > 0) {   // rolled up he can't hold himself any way. He can throw himself over, and keep the spin from wandering off to another axis
                float say = 0; if (i == 0 && flipping) { float m = lerpf(P.flip_tuck, P.flip_throw, wS) / I[0] * grip; say = clampf((-in.flip * P.flip_rate * lerpf(0.62f, 1, calm) * clampf(1 - 0.35f * offY * in.flip, 0.6f, 1.4f) - W[0]) * 8, -m, m); } else if (i == 2 && tuckRoll) say = clampf((in.roll * P.tuck_roll_rate - W[2]) * 8, -P.tuck_roll * grip, P.tuck_roll * grip);
                else if (flipping || tuckRoll) say = clampf(((i == 2 ? 3.4f : -1.4f) * offX * (flipping ? 1 : 0) - W[i]) * 5, -7 - 12 * fabsf(offX), 7 + 12 * fabsf(offX)); A[i] = lerpf(A[i], fromAir * (flipping || tuckRoll ? 0.35f : 1.0f) + say, tucked); }
            if (stunt) {   // he keeps one axis turning and holds the other two: his shoulders level in the gainer, himself upright in the twist
                const int own1 = stunt == 1 ? 0 : 2; float say; if (i == own1) { float full = stunt == 1 ? layRate : P.stand_rate, r1 = stuntEnd ? clampf(stuntLeft * 4, -full * 0.4f, full) : full; say = (r1 * (stunt == 1 ? 1.0f : stuntDir) - W[i]) * 7; }
                else { vec3 e2 = stunt == 1 ? cross(R, sideT) : cross(F, upT); say = (dot(e2, ax[i]) * 5 - W[i]) * 6; } A[i] = fromAir * 0.25f + clampf(say, -16, 16) * (1 - 0.65f * loose); }
            if (shaky > 0) { const float q = t * (2.3f + 0.7f * i); A[i] += shaky * shaky * (i == 1 ? 7.0f : i ? 30.0f : 15.0f) * (0.6f * sinf(q + i * 2) + 0.4f * sinf(q * 2.7f + i)) + shaky * (i == 1 ? 1.5f : 5.0f) * sinf(q * 3.9f + i); }
        }
        w += (R * A[0] + U * A[1] + F * A[2]) * dt; float wl = len(w); if (wl > 14) w = w * (14 / wl);
        spinBy(w * dt); angles();

        // and where that takes him
        vel += ((drag + lift) * (1 / P.mass) + V(0, -P.gravity, 0)) * dt;
        float h = len2d(vel); if (h > P.max_horizontal) { vel.x *= P.max_horizontal / h; vel.z *= P.max_horizontal / h; } vel.y = clampf(vel.y, -P.max_vertical, P.max_vertical);
        terminal = sqrtf(2 * P.mass * P.gravity / tmax(P.air_density * P.drag_coefficient * (belly * U.y * U.y + along * F.y * F.y + side * R.y * R.y), 1e-3f));
        pos = pos + vel * dt;
    }
};

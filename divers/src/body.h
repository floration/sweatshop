// body.h - the falling diver as a real body: the air pushes on every part of him where that part is and as fast as that part
// moves, which carries him along and twists him. His own hands and legs only add a limited twist on top of that, and only as
// long as the air reaches them the right way. Lose it and he tumbles until his arch brings him back belly down.
#pragma once
#include "physics.h"

struct Body {
    vec3 pos, vel, F, U, R, w;                                    // F, U, R: his head, his back, his right. w: how he is turning, rad/s
    float yaw, pitch, roll;                                       // read off F, U and R
    float pose, brake, aimYaw, aimPitch, course, lean, t;                     // pose: 0 the box, 1 the track
    float daze; float control, wild;                                          // how much say he has over his body right now, and how lost he has been lately, 0..1
    vec3 air, drag, lift, torque; float strength, terminal;       // last step's forces in newtons, and what the air twists him with, for the debug display
    void reset(vec3 p, vec3 v, float y) { memset(this, 0, sizeof *this); pos = p; vel = v; yaw = course = y; control = 1; F = dirFrom(y, 0); U = V(0, 1, 0); R = cross(F, U); }
    void face(float y) { spinBy(V(0, -wrapAngle(y - yaw), 0)); angles(); course = yaw; }
    float ease() const { return pose * pose * (3 - 2 * pose); }
    static vec3 turned(vec3 v, vec3 k, float c, float s) { return v * c + cross(k, v) * s + k * (dot(k, v) * (1 - c)); }
    void spinBy(vec3 r) { float a = len(r); if (a < 1e-7f) return; vec3 k = r * (1 / a); float c = cosf(a), s = sinf(a); F = norm(turned(F, k, c, s)); U = turned(U, k, c, s); U = norm(U - F * dot(U, F)); R = cross(F, U); }
    void angles() {
        pitch = asinf(clampf(F.y, -1, 1)); vec3 h = flat(F) * tmax(fabsf(U.y), 0.15f) - flat(U) * F.y; if (len(h) > 0.12f) yaw = yawOf(h);       // head down his back shows the heading, not his head
        vec3 r0 = V(cosf(yaw), 0, sinf(yaw)); r0 = r0 - F * dot(r0, F); if (len(r0) > 0.1f) { r0 = norm(r0); roll = atan2f(dot(U, r0), dot(U, cross(r0, F))); }
    }
    // his parts: how much of him each one is, and where it sits from his middle (right, up his back, toward his head) in the box and in a track. Sides are mirrored
    struct Part { float w0, x0, y0, z0, w1, x1, y1, z1; };
    void step(const Phys& P, const Fly& in, vec3 wind, float dt) { int n = (int)ceilf(dt * 100 - 0.01f); Fly f = in; for (int i = 0; i < n; i++) { tick(P, f, wind, dt / n); f.mx = f.my = 0; } }
    void tick(const Phys& P, const Fly& in, vec3 wind, float dt) {
        const float D = PI / 180; t += dt; bool lean_in = in.track || in.dive > 0.15f;
        daze = tmax(0.0f, daze - dt); float loose = 0.94f * smooth(0, 0.5f, daze);      // after a bad push off the edge it takes him a moment before he does anything about the way he turns
        // how much air he has to work with, 0 just off the edge to 1 near his terminal speed in the box. Without it he goes into the track slowly, and slower still while he is already swinging
        float calm = smooth(0.2f, 0.92f, len(vel - wind) / sqrtf(2 * P.mass * P.gravity / tmax(P.air_density * P.drag_coefficient * P.neutral_belly, 1e-3f)));
        float swing = clampf((sqrtf(dot(w, R) * dot(w, R) + dot(w, F) * dot(w, F)) - 0.5f) / 1.5f, 0, 1) * (1 - calm), entry = lerpf(tmax(P.track_time_slow, P.track_time), P.track_time, calm) / (1 - 0.6f * swing);
        pose = approach(pose, lean_in ? 1.0f : 0.0f, dt / (lean_in ? entry : P.track_time)); brake = approach(brake, lean_in ? 0 : clampf(in.brake, 0, 1), 3.5f * dt); float e = ease();
        air = vel - wind; float s = len(air), grip = clampf(s / 55, 0.35f, 1.3f); vec3 a = s > 0.5f ? air * (1 / s) : V(0, -1, 0); float nose = dot(F, a), front = -dot(U, a);

        // the air on each part of him
        float belly = lerpf(lerpf(P.neutral_belly, P.brake_belly, brake), P.track_belly, e), along = lerpf(lerpf(P.neutral_along, P.brake_along, brake), P.track_along, e), side = lerpf(lerpf(P.neutral_side, P.brake_side, brake), P.track_side, e);
        static const Part PARTS[] = {
            { 0.30f, 0, -0.05f, 0.10f,      0.34f, 0, -0.01f, 0.15f },          // torso and rig
            { 0.06f, 0, 0.07f, 0.60f,       0.08f, 0, 0.02f, 0.65f },           // head
            { 0.26f, 0.50f, 0.07f, 0.42f,   0.14f, 0.32f, 0.03f, 0.05f },       // arms
            { 0.20f, 0.15f, 0.04f, -0.40f,  0.26f, 0.10f, 0.01f, -0.40f },      // thighs
            { 0.18f, 0.20f, 0.24f, -0.75f,  0.18f, 0.10f, 0.03f, -0.85f } };    // shins
        float mid = 0; for (const Part& p : PARTS) mid += lerpf(p.w0 * p.z0, p.w1 * p.z1, e);
        float k = 0.5f * P.air_density * P.drag_coefficient * s, tail = lerpf(0.04f, P.tail, e); vec3 all = V(0, 0, 0); torque = V(0, 0, 0);
        for (const Part& p : PARTS) for (int m = p.x0 > 0 ? -1 : 1; m <= 1; m += 2) {
            float weight = lerpf(p.w0, p.w1, e) * (p.x0 > 0 ? 0.5f : 1.0f); vec3 r = R * (lerpf(p.x0, p.x1, e) * m) + U * lerpf(p.y0, p.y1, e) + F * (lerpf(p.z0, p.z1, e) - mid), v = air + cross(w, r);
            vec3 fs = R * (-k * side * weight * dot(v, R)), fb = U * (-k * belly * weight * dot(v, U)) + F * (-k * along * weight * dot(v, F));
            all += fs + fb; torque += (cross(r, fb) + cross(r - F * tail, fs)) * P.tumble;      // from the side his long legs win, and that end swings downwind
        }
        lift = V(0, 0, 0); strength = 0;
        if (s > 0.5f) { vec3 to = F - a * nose; float l = len(to); drag = a * dot(all, a); lift = all - drag;
            if (front > 0 && nose > 0 && l > 1e-3f) { strength = e * 2 * nose * front; lift += to * (0.5f * P.air_density * s * s * P.track_force * strength / l); } }
        else drag = all;

        // what he does about it. On his belly or head first the air reaches his hands and legs, on his side or back it mostly doesn't
        control = tmax(clampf(front + tmax(nose, 0.0f), P.lost_control, 1), 1 - s / 25);
        float lost = tmax(tmax(clampf(1.25f - control * 1.6f, 0, 1), clampf(len(w) / 4 - 0.8f, 0, 1)), clampf((fabsf(R.y) - 0.6f) * 3, 0, 1)); wild = damp(wild, lost, lost > wild ? 10.0f : 1.8f, dt);
        float base = (in.track ? lerpf(in.brake > 0 ? lerpf(P.track_pitch, 4, in.brake) : P.track_pitch, P.steep_pitch, clampf(in.dive, 0, 1)) : in.dive > 0 ? P.dive_pitch * smooth(0, 1, in.dive) : 0) * D;
        if (lean_in) { aimPitch = clampf(base + aimPitch + in.my, P.pitch_down * D, P.pitch_up * D) - base; aimYaw = clampf(aimYaw + in.mx, -0.7f, 0.7f); } else { aimPitch = damp(aimPitch, 0, 4, dt); aimYaw = damp(aimYaw, 0, 6, dt); }
        float asked = clampf(aimYaw * 4, -P.track_turn, P.track_turn); aimYaw -= asked * dt; float turn = clampf(in.spin, -1, 1) * lerpf(P.spin_rate, P.track_turn, e) + asked, wob = P.wobble * D * grip;
        if (in.roll != 0 || loose > 0.3f || control < 0.6f || U.y < 0.05f || wild > 0.3f) course = yaw; else course = wrapAngle(course + turn * dt);      // the heading he keeps, until the air takes it from him
        lean = damp(lean, turn * tmax(U.y, 0.0f), 7, dt);      // he banks for the turn he means to make. Banking for how fast he happens to turn feeds itself when the nose is far down
        turn += clampf(wrapAngle(course - yaw) * 3, -1.2f, 1.2f);
        float level = clampf(lean * P.lean * (0.3f + 0.7f * e), -0.6f, 0.6f) + wob * (sinf(t * 1.7f + 2) + 0.5f * sinf(t * 4.3f)), want = (base + aimPitch) * e + wob * (sinf(t * 2.3f) + 0.5f * sinf(t * 5.1f + 1));
        vec3 r0 = V(cosf(yaw), 0, sinf(yaw)), up = cross(r0, dirFrom(yaw, want)) * cosf(level) + r0 * sinf(level), err = cross(U, up); float l = len(err);
        err = (l > 0.02f ? err * (1 / l) : F) * (atan2f(l, dot(U, up)) * tmin(3.5f, P.response * grip * 0.6f));                 // the shortest way from how his back points to how he wants it
        bool rolling = in.roll != 0; float mine = (rolling ? P.roll_hold : 1.0f) * (1 - loose), hold = control * control * mine; const vec3 ax[3] = { R, U, F }; const float I[3] = { P.inertia_pitch, P.inertia_yaw, P.inertia_roll };
        float nod = P.pitch_rate * (lean_in && wild < 0.3f ? lerpf(0.35f, 1, calm) : 1.0f);      // how fast he lets the nose go
        const float goal[3] = { clampf(dot(err, R), -nod, nod) - turn * R.y, -turn * U.y, rolling ? clampf(in.roll, -1, 1) * P.roll_rate : clampf(dot(err, F), -P.roll_rate, P.roll_rate) - turn * F.y };
        float W[3], A[3]; for (int i = 0; i < 3; i++) W[i] = dot(w, ax[i]);
        const float gyro[3] = { (I[2] - I[1]) * W[1] * W[2], (I[0] - I[2]) * W[2] * W[0], (I[1] - I[0]) * W[0] * W[1] };      // a spin about one axis leaks into the others
        for (int i = 0; i < 3; i++) {
            bool own = i == 2 && rolling; float fromAir = (dot(torque, ax[i]) + gyro[i]) / I[i], most = (own ? P.roll_strength : i == 2 ? 24.0f * control * (1 - loose) : 9.0f * control * mine) * grip;
            A[i] = fromAir + clampf((goal[i] - W[i]) * P.response * grip * (own ? 1.0f : mine) - fromAir * (own ? 0.8f : hold), -most, most);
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

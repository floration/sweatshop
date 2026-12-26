// craft.h - how the coin moves. This file is the prototype.
// You steer where the coin points; where it goes follows at the speed of its grip, so it slides. Space lays it down on its edge:
// it turns much harder and slides much further, and winds up. Letting go stands it up, it bites, and shoots off where it points.
// (The tether pod, marble and wing that were tried before are in git, commit bbbd0d61.)
#pragma once
#include "track.h"

struct Input { float x = 0, gas = 0, brake = 0; bool low = false; };
enum Ev { E_SHOOT, E_LAY, E_HIT, E_RATTLE, E_LAND, E_GATE, E_RESET };
struct Event { int e; float k; vec3 p; };

// turn: radians a second at full steer. grip: how fast sideways speed is turned into forward speed, per second. The l ones are for lying down
// most: the furthest it slides sideways, in radians. The nose stops there and waits, so it never spins out
struct Feel { const char *name, *about; float turn, grip, lturn, lgrip, most; };
static const int MODES = 3;
static const Feel FEELS[MODES] = {
    { "Carve", "Goes where you point it.", 1.70f, 9.0f, 2.70f, 4.2f, 0.72f },
    { "Slide", "Drifts a little, bites when you let it.", 1.85f, 4.0f, 2.80f, 3.0f, 0.90f },
    { "Ice", "Hardly any grip. Turn long before the bend.", 2.10f, 2.0f, 2.90f, 2.1f, 1.08f } };

struct Craft {
    int mode = 1, idx = 0; vec3 pos, vel, f, u; float s = 0, prog = 0, t = 0; int gate = 0, hits = 0, resets = 0; std::vector<Event> ev;
    float yaw = 0, steer = 0, lean = 0, wob = 0, wobV = 0, v = 0, roll = 0; bool air = false;      // lean: 0 upright, + to the right. wob is only for show
    float low = 0, side = 1, charge = 0, over = 0, snap = 0, slip = 0; bool laid = false, spent = false;

    void say(int e, float k) { if (ev.size() < 32) { Event x = { e, k, pos }; ev.push_back(x); } if (e == E_HIT) hits++; }
    void place(const Track& T, float at, bool moving) { Frame w = T.at(at); s = T.wrap(at); idx = (int)(s / T.ds) % T.n; pos = w.p; yaw = yawOf(w.t); vel = flat(w.t) * (moving ? 12.0f : 0.0f); v = len(vel); steer = lean = wob = wobV = low = charge = over = snap = slip = 0; laid = air = false; pose(); }
    void start(const Track& T, int m) { *this = Craft(); mode = m; place(T, 0, false); }
    void respawn(const Track& T) { prog = gate * T.L / T.gates; place(T, prog, true); resets++; say(E_RESET, 1); }

    void tick(const Track& T, const Input& in, float dt) {
        t += dt; float s0 = s; move(T, in, dt); s = T.locate(pos, idx); prog += T.diff(s, s0); while (prog >= (gate + 1) * T.L / T.gates) { gate++; say(E_GATE, 1); } if (prog < gate * T.L / T.gates - 60) respawn(T);
    }
    void move(const Track& T, const Input& in, float dt) {
        const float DRIVE = 17.0f, DRAG = 0.0095f, ROLL = 0.08f, BRAKE = 26.0f, HILL = 16.0f, KEEP = 0.93f, SHOOT = 9.0f, WIND = 0.85f, HOLD = 0.9f, GRAV = 24.0f; const Feel& F = FEELS[mode];
        vec3 h = dirFrom(yaw, 0), rt = cross(h, UP), fl = flat(vel); float sp = len(fl);
        steer = damp(steer, in.x, fabsf(in.x) < fabsf(steer) || in.x * steer < 0 ? 16.0f : 11.0f, dt);

        // laying it down: hold the button and steer. Held too long after it is wound up, it rattles and the charge is gone
        if (!in.low) spent = false; snap = tmax(0.0f, snap - dt);
        if (!laid) { if (in.low && !spent && !air && sp > 9 && fabsf(in.x) > 0.3f) { laid = true; side = in.x > 0 ? 1.f : -1.f; charge = over = 0; say(E_LAY, 1); } }
        else if (!in.low || sp < 6) { laid = false; snap = 0.30f; if (charge > 0.2f) { fl += h * (SHOOT * charge); say(E_SHOOT, charge); } charge = 0; }
        else { charge = tmin(1.0f, charge + dt / WIND * clampf(fabsf(slip) * 1.6f + 0.35f, 0, 1.2f)); if (charge >= 1) over += dt; if (over > HOLD) { laid = false; spent = true; charge = 0; wobV += side * 5; fl = fl * 0.85f; say(E_RATTLE, 1); } }
        low = damp(low, laid ? 1.f : 0.f, laid ? 11.f : 14.f, dt);

        float rate = lerpf(steer * F.turn, side * F.lturn * (0.74f + 0.44f * steer * side), low) * clampf(0.5f + sp / 16, 0.5f, 1) * (air ? 0.6f : 1.0f); if (rate * slip < 0) rate *= 1 - smooth(F.most * 0.7f, F.most * 1.1f, fabsf(slip)); yaw += rate * dt; h = dirFrom(yaw, 0); rt = cross(h, UP);
        float want = lerpf(steer * 0.72f * clampf(sp / 14, 0.25f, 1), side * (1.12f + 0.12f * steer * side), low); lean = damp(lean, want, 13, dt); wobV += (-196 * wob - 7 * wobV) * dt; wob += wobV * dt;

        if (!air) {
            sp = len(fl); float a = dot(fl, h), l = dot(fl, rt), g = lerpf(F.grip, F.lgrip, low) + (snap > 0 ? 7.0f : 0.0f); l *= expf(-g * dt); vec3 q = h * a + rt * l; float b = len(q); if (b > 0.1f && a > 0) q = q * (lerpf(b, sp, KEEP) / b); fl = q;      // sliding turns the speed instead of eating it
            Frame w = T.at(s); fl += h * (DRIVE * in.gas * dt); fl -= flat(w.t) * (HILL * clampf(w.t.y, -0.3f, 0.3f) * dt); fl -= fl * ((DRAG * sp + ROLL) * dt); if (sp > 0.2f) fl -= fl * (tmin(BRAKE * in.brake * dt, sp) / sp);
        }
        vel.x = fl.x; vel.z = fl.z; pos += flat(vel) * dt; ground(T, dt, GRAV); walls(T, dt); fl = flat(vel); v = len(fl); roll += dot(fl, h) / RAD * dt; float a = dot(fl, h), l = dot(fl, rt); slip = v > 3 ? atan2f(l, tmax(a, 0.1f)) : 0; pose();
    }
    static constexpr float RAD = 1.5f;
    void ground(const Track& T, float dt, float g) {
        s = T.locate(pos, idx); Frame w = T.at(s); float gy = w.p.y, sl = clampf((T.at(s + 0.7f).p.y - T.at(s - 0.7f).p.y) / 1.4f, -0.3f, 0.3f); vel.y -= g * dt; float y = pos.y + vel.y * dt;
        if (y > gy + 0.04f) { air = true; pos.y = y; } else { if (air) { float k = clampf(-vel.y / 14, 0, 1); if (k > 0.15f) { say(E_LAND, k); wobV += (lean >= 0 ? 1 : -1) * k * 2.5f; } } air = false; pos.y = gy; vel.y = dot(flat(vel), w.t) * sl; }
    }
    void walls(const Track& T, float dt) {      // a glancing touch costs little; straight in costs most of it. Either way it comes off pointing along the road
        Frame w = T.at(s); vec3 r = w.r; float x = dot(flat(pos - w.p), r), lim = T.hw - 0.8f; if (fabsf(x) < lim - 0.1f) return; vec3 n = r * (x > 0 ? 1.f : -1.f), h = dirFrom(yaw, 0), fl = flat(vel); fl -= fl * (0.8f * dt);
        float hn = dot(h, n); if (hn > 0) yaw += wrapAngle(yawOf(h - n * hn) - yaw) * (1 - expf(-9 * dt)); if (fabsf(x) > lim) { pos -= n * (fabsf(x) - lim); float vn = dot(fl, n), sp = len(fl); if (vn > 0) { fl -= n * (vn * 1.3f); fl = fl * (1 - 0.55f * vn / tmax(sp, 1.0f)); if (vn > 2) { say(E_HIT, clampf(vn / 20, 0.1f, 1)); wobV += (x > 0 ? -1 : 1) * clampf(vn * 0.3f, 0, 4); if (vn > 6) charge = 0; } } }
        vel.x = fl.x; vel.z = fl.z;
    }
    void pose() { f = dirFrom(yaw, 0); vec3 rt = cross(f, UP); float a = clampf(lean + wob, -1.5f, 1.5f); u = UP * cosf(a) + rt * sinf(a); }
};

// The bot: the ghost until you have a time of your own, and the test of every feel
static Input botDrive(const Craft& c, const Track& T, float late = 0) {      // late: seconds its hands lag behind its eyes
    Input in; const Feel& F = FEELS[c.mode]; float sp = c.v; vec3 go = sp > 3 ? norm(flat(c.vel)) : c.f, to = flat(T.at(c.s + 8 + sp * (0.36f + 0.55f / F.grip + late)).p - c.pos);
    float err = atan2f(dot(to, cross(go, UP)), dot(to, go)), aim = yawOf(go) + err * (1 + 2.2f / F.grip), off = wrapAngle(aim - c.yaw); in.x = clampf(off * 3.5f, -1, 1);
    float bend = 0, safe = 60; for (float a = 0; a < 60; a += 4) { vec3 t0 = norm(flat(T.at(c.s + a).t)), t1 = norm(flat(T.at(c.s + a + 5).t)); float k = acosf(clampf(dot(t0, t1), -1, 1)) / 5; if (k > 0.004f) { float g = tmin(F.lgrip * 1.0f, 2.2f), q = g / k, vm = (q + sqrtf(q * q + 4 * 8 / k)) / 2; safe = tmin(safe, sqrtf(vm * vm + 2 * 20 * a)); if (a < 12) bend = tmax(bend, k); } }
    in.gas = sp < safe; in.brake = sp > safe + 2 ? 1.f : 0.f; in.low = c.laid ? c.over < 0.5f && off * c.side > -0.02f : bend * sp > F.turn * 0.55f && fabsf(off) > 0.12f; return in;
}

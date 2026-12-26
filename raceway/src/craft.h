// craft.h - how the four things move. This file is the prototype; the numbers to play with are at the top of each tick function.
#pragma once
#include "track.h"

struct Input { float x = 0, y = 0, mx = 0, my = 0; bool l = false, r = false; float gas = 0, brake = 0; };      // mx, my: radians of look this tick, from the mouse
enum Ev { E_HOOK, E_LET, E_HIT, E_FALL, E_LAND, E_SPLASH, E_MISS, E_GATE, E_RESET };
struct Event { int e; float k; vec3 p; };

struct Craft {
    int kind = 0, idx = 0; vec3 pos, vel, f, u; float s = 0, prog = 0, best = 0, penalty = 0, t = 0; int gate = 0, hits = 0, resets = 0; std::vector<Event> ev;
    bool lost = false;
    // tether
    int post = -1, side = 0, want[2] = { -1, -1 }; float rope = 0; bool reel = false, taut = false, spent[2] = { false, false };
    // coin. lean: 0 upright, + to the right
    float yaw = 0, lean = 0, leanV = 0, wob = 0, wobV = 0, v = 0, roll = 0, down = 0; bool air = false;
    // marble. f and u above are where its gravity points and the head-up of the view; sa, sb, sc are the painted ball's axes
    vec3 sa, sb, sc, wallN; float outT = 0, touch = 0;
    // wing
    float pitch = 0, bank = 0, stall = 0, jet = 0, lift = 0;

    vec3 r() const { return cross(f, u); }
    float speed() const { return kind == COIN ? fabsf(v) : len(vel); }
    void say(int e, float k) { if (ev.size() < 32) { Event x = { e, k, pos }; ev.push_back(x); } if (e == E_HIT || e == E_FALL) hits++; }
    void place(const Track& T, float at, bool moving) {
        Frame w = T.at(at); s = T.wrap(at); idx = (int)(s / T.ds) % T.n; pos = w.p; f = w.t; u = w.u; vel = V(0, 0, 0); post = -1; reel = taut = false; yaw = yawOf(w.t); lean = leanV = wob = wobV = v = down = 0; air = false; outT = 0; pitch = asinf(clampf(w.t.y, -1, 1)); bank = 0; stall = 0; sa = V(1, 0, 0); sb = V(0, 1, 0); sc = V(0, 0, 1);
        if (kind == TETHER && moving) vel = w.t * 14; if (kind == COIN && moving) v = 8; if (kind == MARBLE) { pos = w.p - UP * 4; if (moving) vel = w.t * 14; } if (kind == WING) vel = w.t * 36;
    }
    void start(const Track& T) { *this = Craft(); kind = T.kind; place(T, 0, false); }
    void respawn(const Track& T) { float g = T.L / T.gates; prog = gate * g; place(T, prog, true); resets++; say(E_RESET, 1); }

    void tick(const Track& T, const Input& in, float dt) {
        t += dt; float s0 = s;
        if (kind == TETHER) tether(T, in, dt); else if (kind == COIN) coin(T, in, dt); else if (kind == MARBLE) marble(T, in, dt); else wing(T, in, dt);
        if (lost) { lost = false; respawn(T); return; }
        s = T.locate(pos, idx); prog += T.diff(s, s0);
        while (prog >= (gate + 1) * T.L / T.gates) { gate++; if (kind == WING) { Frame w = T.at(gate * T.L / T.gates); vec3 o = pos - w.p; if (len(o - w.t * dot(o, w.t)) > T.hw) { penalty += 2; say(E_MISS, 1); } else say(E_GATE, 1); } else say(E_GATE, 0.4f); }
        if (prog < gate * T.L / T.gates - 60) respawn(T);
    }

    // ---------------------------------------------------------------- 3: the tether pod. No steering, two cables
    int pick(const Track& T, int sd) const {      // the post a cable on this side would catch
        vec3 d = norm(flat(vel)); if (len(vel) < 1) d = T.at(s).t; vec3 rt = cross(d, UP); int b = -1; float bs = 1e9f;
        for (size_t i = 0; i < T.posts.size(); i++) { vec3 o = T.posts[i].p - pos; float l = len(o), a = T.diff(T.posts[i].s, s); if (l > 58 || a < -26 || a > 75 || dot(o, rt) * sd < 0.12f * l || dot(o, d) < -0.45f * l) continue; float k = l - (T.posts[i].corner ? 14 : 0); if (k < bs) { bs = k; b = (int)i; } } return b;
    }
    void tether(const Track& T, const Input& in, float dt) {
        const float THRUST = 5.0f, DRAG = 0.0052f, REEL = 11.0f, SHORT = 8.0f, KEEP = 0.7f;
        bool b[2] = { in.l, in.r }; want[0] = pick(T, -1); want[1] = pick(T, 1);
        if (post >= 0 && !b[side > 0]) { post = -1; say(E_LET, clampf(len(vel) / 40, 0.2f, 1)); }
        for (int i = 0; i < 2; i++) { if (!b[i]) spent[i] = false; else if (post >= 0 && i != (side > 0)) spent[i] = true; }      // a button that was reeling has to come up before it can hook, or letting go would grab the other side
        if (post < 0) for (int i = 0; i < 2; i++) if (b[i] && !spent[i] && want[i] >= 0) { post = want[i]; side = i ? 1 : -1; rope = len(flat(pos - T.posts[post].p)); say(E_HOOK, 1); break; }
        reel = post >= 0 && b[0] && b[1]; taut = false; Frame w = T.at(s); float sp = len(vel); vec3 d = sp > 0.5f ? vel * (1 / sp) : w.t;
        vel += d * (THRUST * dt); vel -= vel * (DRAG * sp * dt); if (sp < 13) vel += w.t * (16 * dt); pos += vel * dt;      // a pod that has lost its way is nudged down the road
        if (post >= 0) {
            vec3 o = flat(pos - T.posts[post].p); float l = len(o); vec3 n = o * (1 / tmax(l, 0.01f)); rope = tmin(rope, l); if (reel && rope > SHORT) rope -= REEL * dt; float out = reel && rope > SHORT ? -REEL : 0, vr = dot(vel, n);
            if (l >= rope - 1e-3f && vr > out) {      // the cable only ever pulls along itself, so reeling in keeps the swing and shortens it: that is where the speed comes from
                float a = len(vel); vel += n * (out - vr); if (vr > 0) { vec3 q = vel - n * dot(vel, n); float b2 = len(q), full = sqrtf(tmax(0.0f, a * a - out * out)); if (b2 > 1) vel += q * ((lerpf(b2, tmax(b2, full), KEEP) - b2) / b2); }
                pos -= n * (l - rope); taut = true;
            }
        }
        s = T.locate(pos, idx); w = T.at(s); float x = dot(pos - w.p, w.r), lim = T.hw - 1.2f; if (fabsf(x) > lim) { float sg = x > 0 ? 1.f : -1.f; vec3 n = w.r * sg; pos -= n * (fabsf(x) - lim); float vn = dot(vel, n); if (vn > 0) { float a = len(vel); vel -= n * (vn * 1.4f); vel = vel * (1 - 0.45f * vn / tmax(a, 1.0f)); if (vn > 2.5f) say(E_HIT, clampf(vn / 25, 0.1f, 1)); } vel -= vel * (0.7f * dt); }
        pos.y = vel.y = 0; if (len(vel) > 1) f = norm(vel); u = UP;
    }

    // ---------------------------------------------------------------- 4: the coin. Leaning is the only way to turn, and slow means wobbly
    void coin(const Track& T, const Input& in, float dt) {
        const float DRIVE = 13.0f, DRAG = 0.0115f, BRAKE = 20.0f, TURN = 38.0f, LEAN = 2.9f, FALL = 1.40f, GRAV = 24.0f;
        if (down > 0) {      // lying there, rattling
            down -= dt; v = damp(v, 0, 3, dt); pos += dirFrom(yaw, 0) * (v * dt); ground(T, dt, GRAV); walls(T); if (down <= 0) { down = 0; lean = leanV = wob = wobV = 0; v = 7; yaw = yawOf(T.at(s).t); } pose(); return;
        }
        float a = fabsf(lean), sg = lean > 0 ? 1.f : -1.f, sp = fabsf(v);
        // a rolling coin keeps the lean it has. Leaning in is easy, getting back up from nearly flat is not, and speed is what holds it up
        float auth = in.x * lean < 0 ? lerpf(1.35f, 0.40f, powf(clampf(a / FALL, 0, 1), 3)) : 1; float goal = in.x * LEAN * auth; goal += sinf(lean) * (0.12f + 2.0f * powf(1 - clampf(sp / 15, 0, 1), 1.5f)); if (in.gas > 0 && a < 1.25f) goal -= sinf(lean) * 0.55f * in.gas;
        leanV = damp(leanV, goal, 9, dt); lean += leanV * dt;
        // wobble: a spring that is well damped at speed and feeds itself when slow
        float z = lerpf(-0.10f, 0.22f, clampf((sp - 5) / 13, 0, 1)); if (fabsf(wob) > 0.28f) z = 0.2f; const float wq = 11; wobV += (-wq * wq * wob - 2 * z * wq * wobV) * dt; wob += wobV * dt; if (sp < 12 && fabsf(wob) < 0.01f) wobV += in.x * 0.6f * dt;
        float all = lean + wob; float g = T.at(s).t.y;
        if (!air) { v += (DRIVE * in.gas - DRAG * v * sp - BRAKE * in.brake * (v > 0) - 5.5f * powf(sinf(a), 4) - 9.0f * clampf(g, -0.3f, 0.3f)) * dt; if (sp < 6 && in.brake <= 0) v += 6 * dt; if (v < 0) v = 0; yaw += TURN * tanf(clampf(all, -1.36f, 1.36f)) / (1.5f * v + 5) * dt; }
        pos += dirFrom(yaw, 0) * (v * dt); roll += v / RAD * dt; ground(T, dt, GRAV); walls(T);
        if (fabsf(lean) > FALL) { lean = sg * 1.5f; wob = wobV = 0; down = 1.3f; say(E_FALL, 1); } pose();
    }
    static constexpr float RAD = 1.5f, TICK_ = 1.0f / 240;
    void ground(const Track& T, float dt, float g) {
        s = T.locate(pos, idx); float gy = T.at(s).p.y, sl = clampf((T.at(s + 0.7f).p.y - T.at(s - 0.7f).p.y) / 1.4f, -0.3f, 0.3f); vel.y -= g * dt; float y = pos.y + vel.y * dt;
        if (y > gy + 0.04f) { air = true; pos.y = y; } else { if (air) { float k = clampf(-vel.y / 14, 0, 1); if (k > 0.15f) { say(E_LAND, k); wobV += (lean >= 0 ? 1 : -1) * k * 2.2f; } } air = false; pos.y = gy; vel.y = v * sl; }
    }
    void walls(const Track& T) {
        Frame w = T.at(s); float x = dot(flat(pos - w.p), w.r), lim = T.hw - 0.9f; if (fabsf(x) > lim - 0.12f) v -= v * 1.1f * TICK_; if (fabsf(x) <= lim) return; vec3 n = w.r * (x > 0 ? 1.f : -1.f), d = dirFrom(yaw, 0) * v; pos -= n * (fabsf(x) - lim); float vn = dot(d, n); if (vn <= 0) return;
        d -= n * (vn * 1.45f); float nv = len(d); if (nv > 0.5f) yaw = yawOf(d); v = nv * (1 - 0.7f * vn / tmax(v, 1.0f)); if (vn > 2) { say(E_HIT, clampf(vn / 18, 0.1f, 1)); wobV += (x > 0 ? -1 : 1) * clampf(vn * 0.35f, 0, 3.5f); lean *= 1 - 0.5f * clampf(vn / 12, 0, 1); }
    }
    void pose() { float y = vel.y; vec3 h = dirFrom(yaw, 0), rt = cross(h, UP); vel = h * v; vel.y = y; f = h; float a = lean + wob; u = UP * cosf(a) + rt * sinf(a); }

    // ---------------------------------------------------------------- 9: the marble. You look, and that way is down
    void marble(const Track& T, const Input& in, float dt) {
        const float G = 24.0f, DRAG = 0.0098f, KEYS = 2.7f, FOLLOW = 0.45f, BR = 1.0f, BOUNCE = 0.35f, GRIP = 0.16f;
        vec3 rt = r(); float a = in.x * KEYS * dt + in.mx, b = in.y * KEYS * dt + in.my; f = norm(f + rt * tanf(clampf(a, -0.5f, 0.5f)) + u * tanf(clampf(b, -0.5f, 0.5f))); u = norm(u - f * dot(u, f));
        vel += f * (G * dt); float sp = len(vel); vel -= vel * (DRAG * sp * dt); pos += vel * dt; float s0 = s; s = T.locate(pos, idx);
        { vec3 t0 = T.at(s0).t, t1 = T.at(s).t, ax = cross(t0, t1); float l = len(ax); if (l > 1e-6f) { float an = asinf(clampf(l, 0, 1)) * FOLLOW; ax = ax * (1 / l); f = rotAbout(f, ax, an); u = rotAbout(u, ax, an); u = norm(u - f * dot(u, f)); } }      // the view leans into the bends a little by itself
        Frame w = T.at(s); vec3 o = pos - w.p; o -= w.t * dot(o, w.t); float d = len(o); vec3 n = o * (1 / tmax(d, 0.001f)); touch = tmax(0.0f, touch - dt * 6); float R = T.hw;
        if (d > R - BR && d < R + BR && T.wallAt(s, atan2f(dot(o, w.u), dot(o, w.r)))) {
            float sg = d < R ? 1.f : -1.f; pos -= n * (d - (R - BR * sg)); vec3 m = n * sg; float vn = dot(vel, m); wallN = m; touch = 1;
            if (vn > 0) { vel -= m * (vn * (1 + (vn > 3 ? BOUNCE : 0))); vec3 q = vel - m * dot(vel, m); float ql = len(q); if (ql > 0.1f) vel -= q * (tmin(GRIP * vn, ql * 0.5f) / ql); if (vn > 7) say(E_HIT, clampf(vn / 35, 0.1f, 1)); }
        }
        vec3 ax = cross(touch > 0 ? -wallN : -f, vel); float al = len(ax); if (al > 0.1f) { ax = ax * (1 / al); float an = sp / BR * dt; sa = rotAbout(sa, ax, an); sb = rotAbout(sb, ax, an); sb = norm(sb - sa * dot(sa, sb)); sa = norm(sa); sc = cross(sa, sb); }
        outT = d > R + 0.5f ? outT + dt : 0; if (outT > 1.4f || d > R + 40) lost = true;
    }

    // ---------------------------------------------------------------- 10: the wing. No engine: height, wind and other people's air
    vec3 wind(const Track& T, float dt) {
        Frame w = T.at(s); vec3 o = pos - w.p; o -= w.t * dot(o, w.t); jet = T.rail(s, len(o)); lift = 0; vec3 air_ = V(0, 0, 0);
        for (int i = 0; i < Track::PACERS; i++) { float ps = T.pacerS(i, t), age = T.wrap(ps - s) / 42; if (age > 5 || age < 0.12f) continue; vec3 d = pos - T.pacerPos(i, s), rt = norm(cross(flat(w.t), UP)); float x = fabsf(dot(d, rt)), y = fabsf(d.y); if (y > 8 || x > 15) continue; float k = (1 - y / 8) * (1 - age / 5); lift += x < 4 ? -8 * k : 15 * k * (1 - fabsf(x - 7.5f) / 7.5f); }      // air sinks behind a wing and rises beside it: geese know this
        air_.y = lift; vel += w.t * (jet * 10.5f * dt); return air_;
    }
    void wing(const Track& T, const Input& in, float dt) {
        const float G = 13.0f, DRAG = 0.00135f, TURN = 1.55f, PITCH = 1.35f, STALL = 17.0f, BLEED = 0.085f;
        vec3 w = wind(T, dt), va = vel - w; float a = tmax(len(va), 0.1f), auth = clampf(a / 27, 0.25f, 1);
        bank = damp(bank, clampf(in.x, -1, 1) * 1.25f, 4.2f, dt); yaw += TURN * sinf(bank) * auth * dt; if (fabsf(in.y) > 0.05f) pitch += in.y * PITCH * auth * dt; else pitch = damp(pitch, clampf(pitch, -0.5f, 0.3f) * 0.6f - 0.05f, 0.5f, dt);
        stall = clampf((STALL - a) / 7, 0, 1); pitch = damp(pitch, -0.95f, 2.6f * stall, dt); pitch = clampf(pitch, -1.25f, 1.15f); f = dirFrom(yaw, pitch);
        vec3 d = va * (1 / a), ax = cross(d, f); float sn = len(ax), an = atan2f(sn, dot(d, f)); if (sn > 1e-5f) { float tn = tmin(an * (1 - expf(-7 * auth * dt)), a * 0.09f * dt); d = rotAbout(d, ax * (1 / sn), tn); a *= 1 - tn * BLEED; }      // the wing bends its path towards its nose, and every bend costs a little speed
        a -= DRAG * a * a * dt; vel = d * a + w; vel.y -= G * dt; pos += vel * dt;
        vec3 rt = norm(cross(f, UP)), up = cross(rt, f); u = up * cosf(bank) + rt * sinf(bank);
        if (pos.y < 1.5f) { if (vel.y < -4) say(E_SPLASH, clampf(-vel.y / 25, 0.2f, 1)); pos.y = 1.5f; vel.y = fabsf(vel.y) * 0.35f; vel -= vel * (0.9f * dt); pitch = tmax(pitch, 0.12f); if (len(vel) < 15) lost = true; }
        for (const Rock& o : T.rocks) { float r = o.r * (1 - 0.55f * pos.y / o.h); if (pos.y < o.h && Track::len2(pos, o.p) < r + 1) { say(E_HIT, 1); lost = true; } }
        Frame c = T.at(s); if (len(pos - c.p) > 170) lost = true;
    }
};

// ==================================================================== bots: they race as the ghost until you have a time of your own, and they test the courses
static Input botDrive(const Craft& c, const Track& T) {
    Input in; float sp = c.speed();
    if (c.kind == TETHER) {
        const Post* best = 0; float bd = 1e9f; for (const Post& o : T.posts) if (o.corner) { float d = T.diff(o.s1, c.s); if (d > -6 && d < bd) { bd = d; best = &o; } } if (!best) return in;
        vec3 d = norm(flat(c.vel)), to = flat(T.at(c.s + 24 + sp * 0.25f).p - c.pos); float err = atan2f(dot(to, cross(d, UP)), dot(to, d)); bool hooked = c.post >= 0; float toArc = T.diff(best->s0, c.s);
        if (hooked) { const Post& o = T.posts[c.post]; bool go = o.corner ? T.diff(o.s0, c.s) > 0 || err * c.side > 0.02f : err * c.side > 0.02f; if (go) (c.side > 0 ? in.r : in.l) = true; float l = len(flat(c.pos - o.p)); if (go && c.taut && o.corner && l > tmax(o.rad - 6.5f, 10.f)) in.l = in.r = true; return in; }
        int k = best->side > 0; if (toArc < 14 && err * best->side > 0.05f && c.want[k] >= 0 && T.posts[c.want[k]].corner) { (k ? in.r : in.l) = true; return in; }
        if (toArc > 14 && fabsf(err) > 0.10f) { int q = err > 0; if (c.want[q] >= 0) (q ? in.r : in.l) = true; } return in;
    }
    if (c.kind == COIN) {
        float look = 7 + sp * 0.42f; vec3 h = dirFrom(c.yaw, 0), to = flat(T.at(c.s + look).p - c.pos); float err = atan2f(dot(to, cross(h, UP)), dot(to, h)), om = 2 * sp * sinf(clampf(err, -1.5f, 1.5f)) / tmax(len(to), 1.f), ld = atanf(om * (1.5f * sp + 5) / 38); ld = clampf(ld, -1.24f, 1.24f);
        in.x = clampf((ld - c.lean) * 5 - c.leanV * 0.35f, -1, 1); float safe = 40; for (float a = 0; a < 46; a += 4) { vec3 t0 = T.at(c.s + a).t, t1 = T.at(c.s + a + 5).t; float k = acosf(clampf(dot(norm(flat(t0)), norm(flat(t1))), -1, 1)) / 5; if (k > 0.004f) { float vmax = sqrtf(38 * tanf(1.12f) / 1.5f / k); safe = tmin(safe, sqrtf(vmax * vmax + 2 * 16 * a)); } }
        in.gas = sp < safe - 1; in.brake = sp > safe + 1; return in;
    }
    if (c.kind == MARBLE) {
        vec3 to = norm(T.at(c.s + 12 + sp * 0.40f).p - c.pos), g = norm(to * (sp + 9) - c.vel); float x = dot(g, c.r()), y = dot(g, c.u), z = dot(g, c.f); float ax = atan2f(x, z), ay = atan2f(y, sqrtf(x * x + z * z)); in.mx = clampf(ax * 0.05f, -0.02f, 0.02f); in.my = clampf(ay * 0.05f, -0.02f, 0.02f); return in;
    }
    vec3 to = T.at(c.s + 26 + sp * 0.5f).p + UP * 1.0f - c.pos; float ey = wrapAngle(yawOf(to) - c.yaw), ep = atan2f(to.y, len(flat(to))) - c.pitch; in.x = clampf(ey * 2.4f, -1, 1); in.y = clampf(ep * 4, -1, 1); return in;
}

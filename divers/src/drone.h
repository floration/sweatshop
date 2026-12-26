// drone.h - the camera drone. It circles the exit point, hangs there for a moment when he jumps, throws itself down after him,
// and then flies along, trading places every few seconds: behind him, ahead looking back at his face, beside, below, on top, around. Now and then it
// backs far away for a wide picture of him in the mountains and comes flying in again until he fills the window.
// Its picture is the window in the corner of the HUD, and it can be seen flying in the main view.
#pragma once
#include "world.h"

struct Drone {
    enum Stage { CIRCLE, HANG, DIVE, FOLLOW, CRASH };      // CRASH: he hit something. It stays in front of him or beside him, never between him and the game's own camera
    struct Spot { float az, rad, ht, spin, sec, radTo, htTo, fov, fovTo; };      // az: 0 ahead of him, half a turn behind, to the right in between. spin: keeps going around, rad/s. With a radTo it travels to radTo and htTo during the shot, zooming from fov to fovTo and not by itself
    Stage st; float t, spin, yaw, tilt, fov, pull; int shot; bool under;
    vec3 rel, v, at, last, F, U, R, eye;                 // rel: from him to it. v: its speed, in the world while it circles and hangs, against him after that
    vec3 lvl; float side, vside, sideWait;      // lvl: its right before it tilts. side: how far around him it is from the game's camera (half a turn: opposite), and where it wants to be there
    float az, rad, ht, vaz, vrad, vht, azT; float close;  // where it is around him, how fast that changes, and where it wants to be

    void reset(vec3 exit, float face) { memset(this, 0, sizeof *this); st = CIRCLE; spin = face + 0.9f; yaw = face; fov = 0.6f; at = eye = exit + dirFrom(spin, 0) * 6.5f + V(0, 3.4f, 0); last = exit; aim(exit + V(0, 1, 0), 1); }
    // points it at p. Looking straight down there is no upright to go by, so it keeps the one it had and only comes back level as fast as a drone can turn
    void aim(vec3 p, float k, float dt = 0) { vec3 f = norm(p - eye); bool fresh = st == CIRCLE && t == 0; if (!fresh) { float a = acosf(clampf(dot(F, f), -1, 1)); k = tmin(k, a > 1e-4f ? 4.0f * dt / a : 1.0f); } F = fresh ? f : norm(F + (f - F) * k);
        vec3 want = cross(F, V(0, 1, 0)), r1 = lvl - F * dot(lvl, F); float m = len(want); if (fresh || len(r1) < 0.05f) r1 = m > 0.05f ? want : V(cosf(yaw), 0, sinf(yaw)); r1 = norm(r1 - F * dot(r1, F));
        if (m > 0.02f) { want = want * (1 / m); float a = atan2f(dot(cross(r1, want), F), dot(r1, want)), q = a * (1 - expf(-9 * smooth(0.02f, 0.45f, m) * dt)); q = clampf(q, -3.2f * dt, 3.2f * dt); r1 = r1 * cosf(q) + cross(F, r1) * sinf(q); } R = lvl = norm(r1); U = cross(R, F); vec3 r = R; R = R * cosf(tilt) + U * sinf(tilt); U = U * cosf(tilt) - r * sinf(tilt); }
    // full throttle toward a point and hard on the brakes just in time
    static void chase(vec3& x, vec3& v, vec3 to, float a, float top, float dt) {
        vec3 d = to - x; float l = len(d); vec3 want = l > 1e-3f ? d * (tmin(tmin(top, sqrtf(1.3f * a * l)), l * 7) / l) : V(0, 0, 0), dv = want - v; float m = len(dv); if (m > a * dt) dv = dv * (a * dt / m); v = v + dv; x = x + v * dt; }
    static void ease(float& x, float& v, float to, float w, float dt) { v += (w * w * (to - x) - 2 * w * v) * dt; x += v * dt; }
    static Spot spotFor(bool canopy, int i) {
        static const Spot A[] = { { 3.14f, 5.0f, 1.7f, 0, 4.5f }, { 0.30f, 6.2f, 1.3f, 0, 5 }, { 0.45f, 4.0f, 1.2f, 0, 5.0f, 14, 3.5f, 0.36f, 0.42f }, { 0.75f, 14, 3.5f, 0, 6, 1.6f, 0.25f, 0.42f, 0.36f }, { 1.65f, 4.6f, 0.4f, 0, 5 }, { 3.6f, 5.6f, 1.6f, 0.95f, 8 }, { -0.55f, 4.4f, -1.5f, 0, 5.5f }, { -1.75f, 4.5f, 1.8f, 0, 5.0f, 15, 5, 0.36f, 0.42f }, { -1.2f, 15, 5, 0, 6, 1.7f, 0.4f, 0.42f, 0.36f }, { 3.14f, 1.6f, 6.2f, 0, 4.5f }, { -1.35f, 3.4f, 0.9f, 0, 5 }, { 3.0f, 7.5f, 2.6f, 0, 5 } };
        static const Spot B[] = { { 2.7f, 17, 6, 0, 5 }, { 0.35f, 17, 3, 0, 5 }, { 0.6f, 17, 4, 0, 6, 32, 9, 0.42f, 0.46f }, { 0.2f, 32, 9, 0, 7, 5.5f, 1.2f, 0.46f, 0.36f }, { 1.6f, 16, 5, -0.45f, 9 }, { -1.5f, 15, 1, 0, 6 } };
        return canopy ? B[i % 6] : A[i % 12]; }
    // how far along a traveling shot is. The last second and a half it holds still
    static float travel(const Spot& s, float t) { return s.radTo > 0 ? smooth(0, s.sec - 1.6f, t) : 0; }
    // is there rock or a tree between it and him
    static bool hidden(const World& w, vec3 from, vec3 him) { vec3 d = him - from; int n = (int)(len(d) / 1.2f); for (int i = 1; i < n - 1; i++) { vec3 q = from + d * (i / (float)n); if (q.y < w.ground(q.x, q.z) || w.hitTree(q, 0.2f)) return true; } return false; }
    static bool blocked(const World& w, vec3 p) { return p.y < w.ground(p.x, p.z) + 1.0f || w.hitTree(p, 0.7f); }

    // phase: 0 on the edge, 1 falling, 2 under the canopy, 3 on the ground
    void tick(const World& w, int phase, vec3 pos, vec3 vel, float face, float pitch, float jumpT, float dt, bool wild = false, bool crash = false, vec3 cam = V(0, 0, 0)) {      // wild: he is turning over, don't go by where his head is
        const vec3 up = V(0, 1, 0); if (dt <= 0) return; dt = tmin(dt, 0.1f); t += dt; float fovT = 0.6f, bend = 0;
        yaw = wrapAngle(yaw + wrapAngle(face - yaw) * (1 - expf(-2.5f * dt))); float dip = st == FOLLOW && phase == 1 && !wild ? clampf(pitch, -0.8f, 0) : 0; if (crash && st != CRASH) { rel = eye - pos; st = CRASH; t = 0; vside = vrad = vht = sideWait = 0; side = PI; pull = 0; } if (!crash && st == CRASH) begin(rel);
        if (phase == 1 && st == CIRCLE) { st = HANG; t = 0; } if (phase == 3 && st != FOLLOW && st != CRASH) begin(rel = eye - pos);
        if (st == CIRCLE) { spin += 0.75f * dt; vec3 to = pos + dirFrom(spin, 0) * 6.5f + up * (3.4f + 0.8f * sinf(t * 0.8f)); v = (to - at) * (1 / dt); at = to; last = pos; bend = 0.12f; }
        else if (st == HANG) {   // out over the drop, watching him fall away
            chase(at, v, last + w.out * 6.0f + up * 3.0f, 32, 16, dt); fovT = 0.5f; if (t > 1.5f || phase != 1) { st = DIVE; t = 0; rel = at - pos; v = v - vel; } }
        else if (st == DIVE) {   // straight down after him
            vec3 d = len(vel) > 1 ? norm(vel) : -up; vec3 to = d * -4.6f + up * 1.7f; chase(rel, v, to, 46, 60, dt); at = pos + rel; fovT = 0.62f + 0.4f * smooth(4, 26, len(v)); bend = 0.35f * sinf(t * 2.6f) * smooth(3, 14, len(rel - to)); if (len(rel - to) < 0.5f || t > 6 || phase != 1) begin(rel); }
        if (st == FOLLOW) {
            if (under != (phase >= 2)) { under = phase >= 2; shot = 0; t = 0; } Spot s = spotFor(under, shot); if (phase == 3) { s.az = azT; s.rad = 8; s.ht = 2.6f; s.spin = 0.4f; s.sec = 1e9f; s.radTo = 0; }
            if (t > s.sec) { shot++; t = 0; s = spotFor(under, shot); }
            if (s.spin) azT += s.spin * dt; else azT = az + wrapAngle(s.az - az); if (s.spin && t < dt * 1.5f) azT = az;
            float go = travel(s, t); if (s.radTo > 0) { s.rad = lerpf(s.rad, s.radTo, go); s.ht = lerpf(s.ht, s.htTo, go); fovFix = lerpf(s.fov, s.fovTo, go); } else fovFix = 0;
            float q = under ? 1.5f : 2.0f; ease(az, vaz, azT, q, dt); ease(rad, vrad, s.rad, q, dt); ease(ht, vht, s.ht, q, dt); bend = clampf(vaz * 0.16f, -0.35f, 0.35f);
            vec3 f, r, u; frame(dip, f, r, u); vec3 was = rel; rel = f * (cosf(az) * rad) + r * (sinf(az) * rad) + u * ht; v = (rel - was) * (1 / dt); at = pos + rel; }
        if (st == CRASH) around(w, pos, vel, cam, dt); else {
        // keep out of the rock and the trees: come closer to him until there is room
        vec3 safe = pos + up * 1.0f; float need = 0, soon = 0; while (need < 0.95f && blocked(w, at + (safe - at) * need)) need += 0.03f;
        vec3 on = vel * 0.45f; auto bad = [&](vec3 q) { return blocked(w, q - V(0, phase == 1 ? 2.0f : 0.0f, 0)) || (phase == 1 && st == FOLLOW && hidden(w, q, pos + on)); }; while (soon < 0.95f && bad(at + on + (safe - at) * soon)) soon += 0.03f;      // where it will be in half a second, so it makes room in time
        pull = tmax(need, soon > pull ? damp(pull, soon, 7, dt) : damp(pull, tmax(soon, need), 1.5f, dt)); eye = at + (safe - at) * pull; }
        close = len(eye - pos);   // the zoom keeps him a good size in the little window, however far off it is
        if (st == CIRCLE) fovT = 0.40f; else if (st == HANG) fovT = clampf(2.3f / close, 0.24f, 0.5f); else if (st == DIVE) fovT = clampf(2.3f / close, 0.24f, 0.5f) + 0.12f * smooth(4, 26, len(v)); else if (st == CRASH) fovT = clampf(1.75f / close, 0.24f, 0.55f); else if (fovFix > 0) fovT = fovFix; else fovT = phase == 1 ? clampf(1.75f / close, 0.24f, 0.55f) : phase == 2 ? 0.42f : 0.36f;
        tilt = damp(tilt, bend, 4, dt); fov = damp(fov, fovT, 5, dt);
        float nearK = phase == 1 && st != CRASH && !wild ? 1 - smooth(2.2f, 5, close) : 0; vec3 face3 = dirFrom(face, pitch) * (0.45f * nearK);      // up close it looks at his head and shoulders
        aim(pos + face3 + up * (phase == 2 ? 3.6f * smooth(5, 14, close) : phase == 1 || st == CRASH ? 0.0f : 0.9f), 1 - expf(-(st == DIVE ? 9 : 14) * dt), dt); }
    // after a crash: the game's camera is on one side of him, so it takes the other one, or a flank when there is rock in front of him
    void around(const World& w, vec3 pos, vec3 vel, vec3 cam, float dt) {
        const vec3 up = V(0, 1, 0); vec3 c = cam - pos; float c0 = yawOf(flat(c) + V(1e-4f, 0, 0)), h = len2d(rel), now = wrapAngle(yawOf(flat(rel) + V(1e-4f, 0, 0)) - c0); if (now < 0) now += 2 * PI;      // counted so that the camera is at 0: going from one place to the other never leads past it
        auto lift = [&](vec3 p) { return tmax(p.y, w.ground(p.x, p.z) + 1.1f); };
        if ((sideWait -= dt) <= 0) { sideWait = 0.3f; float best = 1e9f; static const float S[7] = { 180, 145, 215, 115, 245, 90, 270 };
            for (float d : S) { float s = d * PI / 180; vec3 a = pos + vel * 0.35f, q = a + dirFrom(c0 + s, 0) * 4.6f + up * 1.7f; float y = lift(q), cost = (y - q.y) * 1.2f + fabsf(s - PI) * 0.5f + fabsf(s - now) * 0.35f + (fabsf(s - side) > 0.05f ? 0.9f : 0); q.y = y; if (w.hitTree(q, 0.6f)) cost += 6; if (hidden(w, q, a + up * 0.5f)) cost += 5; if (cost < best) { best = cost; azT = s; } } side = azT; }
        vside = damp(vside, clampf((side - now) * 3.5f, -3.4f, 3.4f), 9, dt); float s = clampf(now + vside * dt, 0.02f, 2 * PI - 0.02f); ease(h, vrad, 4.6f, h > 12 ? 5.0f : 3.0f, dt); ht = rel.y; float wantH = 1.7f; for (float q = 0.12f; q < 0.65f; q += 0.12f) { vec3 a = pos + vel * q, e = a + dirFrom(c0 + s, 0) * h; e.y = a.y; wantH = tmax(wantH, tmin(lift(e) - a.y + 0.4f, 14.0f)); } ease(ht, vht, wantH, wantH > ht ? 9.0f : 2.5f, dt);      // climbs before the rock is there
        if (h < 1.6f) h = tmin(1.6f, h + 5 * dt); vec3 was = rel; rel = dirFrom(c0 + s, 0) * h + up * ht; at = pos + rel; float y = lift(at); if (y > at.y) { at.y = y; rel.y = y - pos.y; vht = tmax(vht, 0.0f); }
        float need = 0; vec3 safe = pos + up * 1.2f, on = vel * 0.15f; while (need < 0.6f && (w.hitTree(at + (safe - at) * need, 0.35f) || w.hitTree(at + on + (safe - at) * need, 0.35f))) need += 0.05f; pull = damp(pull, need, need > pull ? 12.0f : 2.0f, dt); eye = at + (safe - at) * pull; eye.y = tmax(eye.y, w.ground(eye.x, eye.z) + 0.6f); v = (rel - was) * (1 / dt); }
    float dipNow = 0, fovFix = 0;
    void frame(float dip, vec3& f, vec3& r, vec3& u) { dipNow = dipNow + (dip - dipNow) * 0.03f; vec3 h = dirFrom(yaw, 0); f = h * cosf(dipNow) + V(0, sinf(dipNow), 0); r = V(cosf(yaw), 0, sinf(yaw)); u = cross(r, f); }
    void begin(vec3 from) { st = FOLLOW; t = 0; shot = 0; rel = from; vec3 f, r, u; frame(0, f, r, u); float x = dot(rel, f), y = dot(rel, r); az = azT = atan2f(y, x); rad = sqrtf(x * x + y * y); ht = dot(rel, u); vrad = tmin(rad, 1.0f) > 0.5f ? (dot(v, f) * x + dot(v, r) * y) / rad : 0; vht = dot(v, u); vaz = 0; }

    void model(Mesh& M, float now) const {   // four arms with a blade each, a camera under the nose, a red and a green light
        vec3 f = norm(flat(F) + V(1e-4f, 0, 0)), up = norm(V(0, 1, 0) + f * clampf(0.02f * len(v), 0, st == DIVE ? 0.9f : 0.25f) + R * tilt); vec3 r = norm(cross(f, up)); f = cross(up, r); vec3 c = eye; vec3 dark = V(0.13f, 0.14f, 0.17f);
        M.box(c, f * 0.17f, up * 0.05f, r * 0.10f, V(0.88f, 0.89f, 0.92f), M_FLAT); M.box(c + up * 0.055f, f * 0.11f, up * 0.02f, r * 0.06f, V(1, 0.5f, 0.1f), M_FLAT); M.box(c + f * 0.16f - up * 0.07f, f * 0.045f, up * 0.045f, r * 0.045f, dark, M_FLAT);
        for (int i = 0; i < 4; i++) { float a = i & 1 ? 1.0f : -1.0f, b = i & 2 ? 1.0f : -1.0f; vec3 e = c + f * (0.24f * b) + r * (0.26f * a); M.stick(c, e, 0.022f, dark, M_FLAT); float s = now * 41 * a + i; vec3 q = f * cosf(s) + r * sinf(s), p = cross(up, q); M.box(e + up * 0.05f, q * 0.17f, up * 0.006f, p * 0.018f, V(0.3f, 0.32f, 0.36f), M_FLAT); }
        bool on = fmodf(now, 0.9f) < 0.5f; M.box(c - f * 0.18f - r * 0.07f, f * 0.02f, up * 0.02f, r * 0.02f, on ? V(1, 0.15f, 0.1f) : V(0.35f, 0.05f, 0.05f), M_FLAT | M_UNLIT); M.box(c - f * 0.18f + r * 0.07f, f * 0.02f, up * 0.02f, r * 0.02f, V(0.2f, 1, 0.35f), M_FLAT | M_UNLIT);
    }
};

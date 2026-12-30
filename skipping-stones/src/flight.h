// flight.h - a stone in the air, on the water and under it. One rigid body in steps of 1/7680 s. Every triangle that is wet pushes back
// according to its angle and speed against the moving water; whatever comes out of the sum is the skip. Nothing here knows what a skip is
// except the counter at the end, which only watches.
#pragma once
#include "stone.h"
#include "water.h"

struct Tuning {
    float press = 1.75f;   // how hard water pushes on a plate that is dragged through it, times half density speed squared sine of the angle
    float lead = .62f;     // water piles up at the front of the wet part: how much more it pushes there than at the back
    float skin = .013f;    // friction along the surface and the spray it throws up: what every touch costs. At .0045 a decent throw went 15 times
    float flood = .06f, slow = 2.5f,fast = 4.5f;   // a slow stone doesn't plane: the water closes over it from behind. How much of the push is left then, below slow m/s; above fast all of it
    float lie0 = .05f, lie1 = .16f;  // nor does one that lies on the water instead of leaving it: after so many seconds the hollow behind it has fallen in
    float air = 1.5f, airSkin = .012f;
    float hop = .07f;      // only for the counter: seconds off the water that make it a skip, a hop of 6 mm
};
static Tuning TU;

struct Hit { float t; vec3 x; float speed, down, force; bool last; };   // for the sounds, the splashes and the notebook

struct Flight {
    static const int RATE = 7680, PER = 64;   // steps a second, steps in one tick of 1/120 s
    const Shape* s = 0; vec3 x, v, L; quat q; vec3 airF, airT, wind; float wetG[4][4]; vec3 wetV; float gx0 = 0, gz0 = 0; bool hasWet = false; int n = 0;
    bool done = false, touching = false, sunk = false, ground_ = false; float t = 0, dry = 1, wet = 0, still = 0, maxDepth = 0; int skips = 0; vec3 start, lastWet; float dist = 0; std::vector<Hit> hits; float hitF = 0; vec3 pushAt; float pushN = 0; float knock = 0; vec3 knockAt;
    float tiltAt = 0, hop = TU.hop, lie = 0; vec3 from;

    // dir: where it goes. tilt: front edge raised, roll: right edge raised, spin: turns a second x 2 pi, wobble: radians/s across the spin
    void launch(const Shape* sh, vec3 p, vec3 vel, float tilt, float roll, float spin, float wobble, vec3 w) {
        *this = Flight(); s = sh; x = start = from = lastWet = p; v = vel; wind = w; vec3 f = norm(V(vel.x, 0, vel.z)), r = cross(f, V(0, 1, 0)); mat3 A = rotAxis(r, tilt) * rotAxis(f, -roll); vec3 up = A * V(0, 1, 0), fw = A * f; q = qfrom(transpose(M3(cross(up, fw), up, fw)));
        mat3 R = qmat(q); vec3 om = up * spin + fw * wobble; L = R * (s->I * tmul(R, om));
    }
    vec3 omega(const mat3& R) const { return R * (s->Ii * tmul(R, L)); }
    template<class W> void soak(const W& W_, double time) {   // the water around the stone, looked up a thousand times a second
        float r = s->radius * 1.15f; gx0 = x.x - r; gz0 = x.z - r; for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) wetG[j][i] = W_(gx0 + r * 2 * i / 3, gz0 + r * 2 * j / 3, time).h; wetV = W_(x.x, x.z, time).v; hasWet = true;
    }
    float waterAt(float px, float pz) const { float k = 3 / (s->radius * 2.3f), a = clampf((px - gx0) * k, 0, 2.999f), b = clampf((pz - gz0) * k, 0, 2.999f); int i = (int)a, j = (int)b; a -= i; b -= j; return lerpf(lerpf(wetG[j][i], wetG[j][i + 1], a), lerpf(wetG[j + 1][i], wetG[j + 1][i + 1], a), b); }

    void airForce(const mat3& R, vec3 om) {
        airF = airT = V(0, 0, 0); vec3 vr = v - wind; const float rho = .5f * 1.2f; for (size_t i = 0; i < s->t.size(); i += 3) { vec3 a = R * s->v[s->t[i]], b = R * s->v[s->t[i + 1]], c = R * s->v[s->t[i + 2]], An = cross(b - a, c - a) * .5f, m = (a + b + c) * (1 / 3.f), u = vr + cross(om, m); float U = len(u), un = dot(u, An), A = len(An); vec3 f = u * (-rho * TU.airSkin * U * A); if (un > 0) f -= An * (rho * TU.air * un / tmax(A, 1e-9f) * U); airF += f; airT += cross(m, f); }
    }
    struct Patch { vec3 c, u, n; float A, un, U, s, d; };
    void waterForce(const mat3& R, vec3 om, vec3& F, vec3& Tq) {
        static thread_local std::vector<vec3> w; static thread_local std::vector<float> dp; static thread_local std::vector<Patch> P; size_t nv = s->v.size(); w.resize(nv); dp.resize(nv); P.clear(); bool any = false;
        for (size_t i = 0; i < nv; i++) { w[i] = R * s->v[i]; dp[i] = waterAt(x.x + w[i].x, x.z + w[i].z) - (x.y + w[i].y); any |= dp[i] > 0; } if (!any) return;
        vec3 rel = v - wetV, dir = norm(rel); float lo = 1e9f, hi = -1e9f; const float rho = 1000;
        for (size_t i = 0; i < s->t.size(); i += 3) {
            int id[3] = { s->t[i], s->t[i + 1], s->t[i + 2] }; float d[3] = { dp[id[0]], dp[id[1]], dp[id[2]] }; if (d[0] <= 0 && d[1] <= 0 && d[2] <= 0) continue; vec3 p[4]; float e[4]; int k = 0;
            for (int j = 0; j < 3; j++) { int j2 = (j + 1) % 3; if (d[j] > 0) { p[k] = w[id[j]]; e[k++] = d[j]; } if ((d[j] > 0) != (d[j2] > 0)) { float f = d[j] / (d[j] - d[j2]); p[k] = w[id[j]] + (w[id[j2]] - w[id[j]]) * f; e[k++] = 0; } }
            for (int j = 2; j < k; j++) { vec3 An = cross(p[j - 1] - p[0], p[j] - p[0]) * .5f; float A = len(An); if (A < 1e-10f) continue; Patch q; q.A = A; q.n = An * (1 / A); q.c = (p[0] + p[j - 1] + p[j]) * (1 / 3.f); q.d = (e[0] + e[j - 1] + e[j]) * (1 / 3.f); q.u = rel + cross(om, q.c); q.U = len(q.u); q.un = dot(q.u, q.n); q.s = dot(q.c, dir); if (q.un > 0) { lo = tmin(lo, q.s); hi = tmax(hi, q.s); } P.push_back(q); }
        }
        float span = tmax(hi - lo, 1e-4f), mean = 0, wt = 0; for (Patch& q : P) if (q.un > 0) { float a = q.A * q.un; mean += a * (2 * (q.s - lo) / span - 1); wt += a; } mean = wt > 0 ? mean / wt : 0;   // moves the push to the front without adding to it
        const float press = TU.press * lerpf(TU.flood, 1, smooth(TU.slow, TU.fast, len(rel)) * (1 - smooth(TU.lie0, TU.lie1, lie)));
        for (Patch& q : P) { vec3 f = q.n * (-rho * 9.81f * q.d * q.A); if (q.un > 0) f -= q.n * (.5f * rho * press * q.un * q.U * q.A * tmax(0.f, 1 + TU.lead * (2 * (q.s - lo) / span - 1 - mean))); vec3 ut = q.u - q.n * q.un; f -= ut * (.5f * rho * TU.skin * ROCK[s->rock].grain * len(ut) * q.A); F += f; Tq += cross(q.c, f); }
    }
    // ground: height of the land. Only the lowest corner touches, which is enough for a stone
    template<class Gd> void land(const Gd& gd, const mat3& R, float dt) {
        if (x.y - s->radius > gd(x.x, x.z) + .02f) { ground_ = false; return; } vec3 c = V(0, 0, 0); float deep = 0; for (vec3 p : s->v) { vec3 q_ = R * p; float d = gd(x.x + q_.x, x.z + q_.z) - (x.y + q_.y); if (d > deep) { deep = d; c = q_; } } ground_ = deep > 0; if (!ground_) return;
        float e = .1f; vec3 nn = norm(V(gd(x.x - e, x.z) - gd(x.x + e, x.z), 2 * e, gd(x.x, x.z - e) - gd(x.x, x.z + e))), u = v + cross(omega(R), c); float un = dot(u, nn); x += nn * tmin(deep * .2f, .002f); if (un >= 0) return; auto invM = [&](vec3 d) { vec3 a = cross(c, d); return 1 / s->mass + dot(a, R * (s->Ii * tmul(R, a))); };
        float jn = -un * (un < -.4f ? 1.32f : 1.f) / invM(nn); vec3 ut = u - nn * un; float us = len(ut); vec3 J = nn * jn; if (us > 1e-4f) { vec3 td = ut * (1 / us); J -= td * tmin(us / invM(td), .55f * jn); } v += J * (1 / s->mass); L += cross(c, J); L *= .9985f; if (jn / s->mass > knock) { knock = jn / s->mass; knockAt = x + c; } (void)dt;
    }
    // one tick of 1/120 s. W_(x, z, time) gives the water
    template<class W, class Gd> void tick(const W& W_, const Gd& gd, double time) {
        const float dt = 1.f / RATE; pushN = 0; pushAt = V(0, 0, 0); knock = 0; if (done) return;
        for (int k = 0; k < PER; k++, n++) {
            mat3 R = qmat(q); vec3 om = omega(R); if (n % 16 == 0) airForce(R, om); bool near_ = x.y - s->radius < .45f; if (near_ && (n % 8 == 0 || !hasWet)) soak(W_, time + (double)k * dt); vec3 F = V(0, -9.81f * s->mass, 0), Tq = V(0, 0, 0); vec3 Fw = V(0, 0, 0), Tw = V(0, 0, 0); if (near_ && hasWet) waterForce(R, om, Fw, Tw);
            bool under = near_ && hasWet && x.y + s->radius < waterAt(x.x, x.z); if (!under) { F += airF; Tq += airT; } F += Fw; Tq += Tw; v += F * (dt / s->mass); L += Tq * dt; x += v * dt; om = omega(R); float a = len(om); if (a > 1e-4f) { om = omega(qmat(qnorm(qaxis(om * (1 / a), a * dt * .5f) * q))); a = len(om); q = qnorm(qaxis(om * (1 / tmax(a, 1e-6f)), a * dt) * q); }   // turned from the middle of the step: anything simpler pumps spin into wobble
            float f = len(Fw); lie = f > 0 ? lie + dt : tmax(0.f, lie - dt * 1.5f); if (f > 0) { pushN += Fw.y / PER; pushAt += V(x.x, 0, x.z) * (1.f / PER); wet += dt; } else pushAt += V(x.x, 0, x.z) * (1.f / PER);
            // the counter: off the water long enough to be seen (TU.hop) is a skip. Less is the rim ticking as it turns, or sliding over ripples
            if (f > .02f * s->mass) { if (!touching) { touching = true; hitF = 0; hits.push_back({ t, x, len(v), -v.y, 0, false }); tiltAt = R.r[1].y; } hitF = tmax(hitF, f); hits.back().force = hitF; dry = 0; lastWet = x; }
            else { dry += dt; if (touching && dry > hop) { touching = false; skips++; } }
            t += dt; if (near_) land(gd, R, dt); else if (gd(x.x, x.z) > x.y - s->radius) land(gd, R, dt);
        }
        float sp = len(v); if (hasWet && x.y < waterAt(x.x, x.z) - .25f) sunk = true; still = sp < .03f || (ground_ && sp < .06f) ? still + 1 / 120.f : 0; if (touching) dist = tmax(dist, sqrtf((lastWet.x - start.x) * (lastWet.x - start.x) + (lastWet.z - start.z) * (lastWet.z - start.z)));
        if (still > .5f || t > 45 || !(len2(x) < 1e7f)) { done = true; if (!hits.empty()) hits.back().last = true; }
    }
    bool over() const { return done || sunk || (touching && len(v) < .8f) || (ground_ && len(v) < .5f); }   // nothing more will happen that counts
    float spin() const { mat3 R = qmat(q); return dot(omega(R), R * V(0, 1, 0)); }
    float lean() const { return acosf(clampf(fabsf(qmat(q).r[1].y), 0, 1)); }
};

// arm.h - the throwing arm. Hips and chest, upper arm, forearm and hand hang on each other like in a real body, seen from above, each with
// its weight, and are moved 2000 times a second by muscles that can only pull so hard. The mouse says where the hand should be; the arm tries
// to get there. Nothing is judged: the stone leaves with the speed, the direction and the turning the hand has when the fingers open.
// The same movement always gives the same throw.
#pragma once
#include "stone.h"

struct MouseEv { double t; int dx, dy, btn, key; };   // btn: 1 left down, 2 left up, 4 right down, 8 right up. key: 1 back, 2 forward, 3 hips, minus when it comes up
struct Swing { float speed, spin, right, down, tilt, roll, wobble; bool ok; float psi, loose, rough, step, hips; vec3 at; };   // m/s, rad/s, degrees x4, rad/s; how it came about; where the stone was, from the eye: left, up, forward

struct ArmTuning {
    float hip = 112, hipLazy = 40, shoulder = 54, elbow = 35, wrist = 9;   // the most each one can pull, Nm
    float roll = 2.1f;     // the stone rolls off the index finger: how much faster than the hand it then turns
    float aim = .40f;      // the fingers steer a little: how much of a wrong moment is left in the direction
};
static ArmTuning AT;

struct ArmSim {
    static constexpr int HZ = 2000; static constexpr double H = 1. / HZ; static constexpr float COUNTS = 1500, S0 = .45f, PHI0 = -.30f;   // counts from all the way back to all the way round; where it starts; how low the hand is
    static constexpr float LEN[4] = { .19f, .265f, .27f, .13f }, WEIGHT[4] = { 0, 2.1f, 1.25f, .45f }, MID[4] = { 0, .13f, .115f, .07f }, TURN[4] = { .75f, .018f, .007f, .0008f };
    bool live = false, held = false, open = false, thrown = false; int result = 0;   // 1: thrown, out holds how. 2: nothing came of it, the stone is still in the hand
    double t0 = 0; long long n = 0; float s = S0, sf = S0, y = 0, th[4] = {}, om[4] = {}, xb = 0, vb = 0, phi = PHI0, phiV = 0, wait = 0, after = 0, mass = .1f, rad = .04f, grip = 16, rho = 0, lean = 0, stepAt = -1, hipAt = -1; bool back = false, step = false, hips = false; Swing out;
    struct P { double t; float s, y; }; std::vector<P> path;

    double time() const { return t0 + n * H; }
    static vec3 dir(float a) { return V(sinf(a), 0, cosf(a)); }   // x left, z forward
    static vec3 across(float a) { return V(cosf(a), 0, -sinf(a)); }
    static void pose(float q, float* o) { o[0] = lerpf(-.22f, .14f, q); o[1] = lerpf(-.30f, 1.25f, q); o[2] = lerpf(-.80f, 1.15f, q); o[3] = lerpf(-.62f, .60f, q); }
    void begin(double t, float m, float r, float g) {
        *this = ArmSim(); live = held = true; t0 = t; mass = m; rad = r; grip = g; float q[4]; pose(S0, q); th[0] = q[0] - PI / 2; for (int i = 1; i < 4; i++) th[i] = th[i - 1] + q[i]; rho = reach(); path.push_back({ t, s, y });
    }
    vec3 joint(int k) const { vec3 p = V(0, 0, 0); for (int i = 0; i < k; i++) p += dir(th[i]) * LEN[i]; return p; }   // 1 shoulder, 2 elbow, 3 wrist, 4 stone; flat, from the middle of the body
    float reach() const { return len(joint(4) - joint(1)); }
    float tall(int k) const { float a = -.20f, b = -.24f + phi * rho; return k == 1 ? a : k == 2 ? lerpf(a, b, .55f) - .04f : k == 3 ? lerpf(a, b, .92f) : b; }   // from the eye
    // For the eyes: a real wind-up goes behind the back, where nobody sees it. So the joints are drawn bent back less than they are. Straight is
    // straight, so when the stone leaves the picture and the physics agree. Fills four absolute angles
    void shown(float* o) const { static const float B[4] = { 0, .15f, .45f, .6f }, F[4] = { .35f, .80f, .85f, 1 }; for (int i = 0; i < 4; i++) { float g = i ? th[i] - th[i - 1] : th[0] + PI / 2; o[i] = (i ? o[i - 1] : -PI / 2) + g * (g < 0 ? B[i] : F[i]); } }
    void move(double t, int dx, int dy, float feel) { s = clampf(s - dx * feel / COUNTS, 0, 1.08f); y = clampf(y - dy * feel * .00075f, -.45f, .5f); if (held) path.push_back({ t, s, y }); }
    void key(int k) { if (k == 1) { back = true; if (!thrown) { step = hips = false; stepAt = hipAt = -1; } } else if (k == -1) back = false; else if (k == 2 && !step) { step = true; stepAt = (float)(n * H); } else if (k == 3 && !hips) { hips = true; hipAt = (float)(n * H); } }
    void letGo() { if (held) open = true; }

    // what is left of a row of numbers when the smoothest curve through them (a cubic) is taken away
    static float leftOver(const std::vector<float>& y) {
        int n = (int)y.size(); if (n < 6) return 0; double m[4][5] = {}; auto u = [&](int i) { return 2. * i / (n - 1) - 1; }; for (int i = 0; i < n; i++) { double p[4] = { 1, u(i), u(i) * u(i), u(i) * u(i) * u(i) }; for (int a = 0; a < 4; a++) { for (int b = 0; b < 4; b++) m[a][b] += p[a] * p[b]; m[a][4] += p[a] * y[i]; } }
        for (int c = 0; c < 4; c++) { int q = c; for (int r = c + 1; r < 4; r++) if (fabs(m[r][c]) > fabs(m[q][c])) q = r; for (int k = 0; k < 5; k++) std::swap(m[c][k], m[q][k]); if (fabs(m[c][c]) < 1e-12) return 0; for (int r = 0; r < 4; r++) if (r != c) { double f = m[r][c] / m[c][c]; for (int k = c; k < 5; k++) m[r][k] -= f * m[c][k]; } }
        double s = 0; for (int i = 0; i < n; i++) { double v = y[i], p = 1; for (int c = 0; c < 4; c++) { v -= m[c][4] / m[c][c] * p; p *= u(i); } s += v * v; } return (float)sqrt(s / n);
    }
    // A trembling hand has tense muscles, and a tense hand holds the stone badly. Hitches in the pull and shaking up and down are what a smooth
    // curve can't explain; the pace is taken over stretches of at least .03 s, so a mouse that reports seldom isn't taken for a shaking hand
    float jitter() const {
        size_t a = 0; for (size_t i = 0; i < path.size(); i++) if (path[i].s <= path[a].s) a = i; std::vector<P> p(path.begin() + a, path.end()); if (p.size() < 6) return 0; float from = p[0].s, far_ = p.back().s - from; if (far_ < .15f) return 0;
        for (size_t i = 1; i < p.size(); i++) p[i].s = tmax(p[i].s, p[i - 1].s + 1e-6f); auto at = [&](float q, float& y_) { q = from + far_ * q; for (size_t i = 1; i < p.size(); i++) if (p[i].s >= q) { float f = clampf((q - p[i - 1].s) / tmax(p[i].s - p[i - 1].s, 1e-6f), 0, 1); y_ = lerpf(p[i - 1].y, p[i].y, f); return p[i - 1].t + (p[i].t - p[i - 1].t) * f; } y_ = p.back().y; return p.back().t; };
        float z; double dur = at(.86f, z) - at(.10f, z); float wide = clampf(.030f * .76f / (float)tmax(dur, .004), .14f, .45f), q0 = .10f + wide * .5f, q1 = .86f - wide * .5f; std::vector<float> pace, up; if (q1 > q0 + .05f) for (int i = 0; i < 25; i++) { float q = lerpf(q0, q1, i / 24.f); pace.push_back(logf(wide / (float)tmax(at(q + wide * .5f, z) - at(q - wide * .5f, z), .0005))); }
        for (int i = 0; i < 40; i++) { at(.05f + .85f * i / 39.f, z); up.push_back(z); } return 1 - expf(-(tmax(0.f, leftOver(pace) - .07f) / .30f + tmax(0.f, leftOver(up) - .004f) / .022f));
    }
    void leave(float psi, float speed, float up) {
        float r = jitter(), l = smooth(.07f, .24f, wait); Swing w; memset(&w, 0, sizeof w); w.ok = true; w.psi = psi * 180 / PI; w.loose = l; w.rough = r; w.step = vb; w.hips = om[0]; w.speed = speed * (1 - .10f * l) * (1 - .45f * r); w.spin = tmax(3.f, (4 + AT.roll * om[3]) * (1 - .40f * l) * (1 - .50f * r)); w.wobble = tmin(80.f, 1 + 90 * r + 9 * l + 2.2f * tmax(0.f, fabsf(phiV + 1.2f) - .5f) + tmax(0.f, fabsf(w.psi) - 15) * .25f);
        w.right = clampf(-w.psi * AT.aim, -35, 35); w.down = clampf(atan2f(-up, speed) * 180 / PI, -25, 40); w.roll = clampf((phi - PHI0) * 180 / PI * .55f, -25, 25); w.tilt = grip; vec3 p = joint(4); w.at = V(p.x, tall(4), p.z); out = w; held = false; thrown = true; result = 1; rad = 0; after = 0;
    }
    void tick() {
        const float h = (float)H; sf += (s - sf) * (1 - expf(-h / .006f)); float want = sf; if (!held) { after += h; want = lerpf(sf, 1, smooth(0, .1f, after)); }
        // the body: weight back, a step, and the front leg stops it again
        lean += ((back && !step ? 1.f : 0.f) - lean) * (1 - expf(-h / .13f)); float xt = !held && after > .5f ? 0 : step ? .42f : -.13f * lean, a = clampf(300 * (xt - xb) - 30 * vb, after > .5f ? -3.f : -26.f, 22.f); vb += a * h; xb += vb * h;
        float q[4]; pose(want, q); if (hips) q[0] = .80f; else q[0] -= .50f * lean; float ms = held ? mass : 0;
        // weights of the chain: every part carries the ones after it
        float m[4], c1[4]; for (int i = 0; i < 4; i++) { m[i] = WEIGHT[i] + (i == 3 ? ms : 0); c1[i] = WEIGHT[i] * MID[i] + (i == 3 ? ms * LEN[3] : 0); } float I[4]; for (int i = 0; i < 4; i++) I[i] = TURN[i] + WEIGHT[i] * MID[i] * MID[i] + (i == 3 ? ms * LEN[3] * LEN[3] + .5f * ms * rad * rad : 0); float B[4]; for (int i = 0; i < 4; i++) { float past = 0; for (int k = i + 1; k < 4; k++) past += m[k]; I[i] += LEN[i] * LEN[i] * past; B[i] = LEN[i] * past * (i < 3) + c1[i]; }
        float T[5] = {}; static const float lo[4] = { -1.1f, -.55f, -1.15f, -.95f }, hi[4] = { 1.0f, 1.95f, 1.75f, .95f }, stiff[4] = { 170, 420, 230, 38 }, damp[4] = { 9, 11, 5, .55f }, quick[4] = { 15, 24, 34, 60 }; const float top[4] = { hips ? AT.hip : AT.hipLazy, AT.shoulder, AT.elbow, AT.wrist };
        for (int i = 0; i < 4; i++) { float g = i ? th[i] - th[i - 1] : th[0] + PI / 2, w = i ? om[i] - om[i - 1] : om[0], u = stiff[i] * (q[i] - g) - damp[i] * w, k = top[i] * clampf(1 - (u > 0 ? w : -w) / quick[i], 0, 1.25f); T[i] = clampf(u, -k, k); if (g < lo[i]) T[i] += (lo[i] - g) * 400 * (i == 3 ? .1f : 1) - w * 2 * (i == 3 ? .1f : 1); if (g > hi[i]) T[i] -= (g - hi[i]) * 400 * (i == 3 ? .1f : 1) + w * 2 * (i == 3 ? .1f : 1); }
        double M[4][5]; for (int i = 0; i < 4; i++) { double r = T[i] - T[i + 1] - B[i] * a * -sinf(th[i]); for (int j = 0; j < 4; j++) { if (i == j) { M[i][j] = I[i]; continue; } int lo_ = tmin(i, j), hi_ = tmax(i, j); float A = LEN[lo_] * B[hi_]; M[i][j] = A * cosf(th[i] - th[j]); r -= A * sinf(th[i] - th[j]) * om[j] * om[j]; } M[i][4] = r; }
        for (int c = 0; c < 4; c++) { for (int r = c + 1; r < 4; r++) { double f = M[r][c] / M[c][c]; for (int k = c; k < 5; k++) M[r][k] -= f * M[c][k]; } } double x[4]; for (int c = 3; c >= 0; c--) { double v = M[c][4]; for (int k = c + 1; k < 4; k++) v -= M[c][k] * x[k]; x[c] = v / M[c][c]; } for (int i = 0; i < 4; i++) { om[i] += (float)x[i] * h; th[i] += om[i] * h; }
        // up and down goes by the shoulder alone
        phiV += (260 * (PHI0 + y + .22f * (.55f - want) - phi) - 29 * phiV) * h; phi += phiV * h; float r0 = rho; rho = reach(); n++;
        if (open && held) { wait += h; vec3 v = V(0, 0, vb); for (int i = 0; i < 4; i++) v += across(th[i]) * (LEN[i] * om[i]); float sp = len(v), psi = atan2f(v.x, v.z), up = phiV * rho + phi * (rho - r0) / h; if (om[2] > 0 && sp > 1.8f && psi >= 0 && psi < 3.0f) leave(psi, sp, up); else if (wait > .40f) { if (om[2] > 0 && sp > 4 && psi > -.9f) leave(psi, sp, up); else { open = false; result = 2; } } }
    }
    void run(double to) { if (!live) return; if (to - time() > .5) { t0 += to - time() - .5; } while (n * H < to - t0) tick(); }
};

// A person at the mouse, for the tests: wind up, wait a moment, pull through and let go. sloppy 0 is a machine, 1 is somebody who never did
// this. shaky: a hand that hitches and trembles. body: how well the keys are timed, less than 0 for none
struct Person { float pace = 1, sloppy = 0, shaky = 0, body = -1, every = .002f, stepAt = -.20f, hipAt = -.10f, letAt = -.015f; u32 seed = 1; };   // the times: from the start of the pull, and from the moment the stone would fly straight
static Swing playArm(const std::vector<MouseEv>& ev, float mass, float rad, float grip, float feel = 1, ArmSim* keep = 0) {
    ArmSim a; bool on = false; for (const MouseEv& e : ev) { if (on) a.run(e.t); if (a.result) break; if (e.btn & 1) { a.begin(e.t, mass, rad, grip); on = true; } if (!on) continue; if (e.key) a.key(e.key); if (e.dx || e.dy) a.move(e.t, e.dx, e.dy, feel); if (e.btn & 2) a.letGo(); } for (int i = 0; i < 1200 && !a.result; i++) a.tick(); if (keep) *keep = a; if (a.result != 1) memset(&a.out, 0, sizeof a.out); return a.out;
}
static std::vector<MouseEv> personThrows(const Person& q, float mass, float rad) {
    u32 r = q.seed * 7919 + 13; auto f = [&]() { float s = 0; for (int i = 0; i < 4; i++) s += (rndu(r) >> 8) / 16777216.f - .5f; return s * 1.2f; }; f(); std::vector<MouseEv> ev; const float S = q.sloppy; float back = 760 * (1 - .35f * S * fabsf(f())), far_ = 1650 * (1 + .30f * S * f()), T = .17f / q.pace * (1 + .25f * S * f()), slope = .22f * S * f(), bow = 110 * S * f(), jit = q.shaky + .12f * S, q1 = f() * 3, q2 = f() * 3, bs = f(), bh = f(), bl = f(); double t = 2; ev.push_back({ t, 0, 0, 1, 0 }); int px = 0, py = 0;
    auto to = [&](double at, float x, float y) { int X = (int)floorf(x + .5f), Y = (int)floorf(y + .5f); if (X != px || Y != py) ev.push_back({ at, X - px, Y - py, 0, 0 }); px = X; py = Y; }; auto ease = [](float u) { u = clampf(u, 0, 1); return u * u * u * (10 - 15 * u + 6 * u * u); };
    for (float u = 0; u < .36f; u += q.every) to(t + u, back * ease(u / .35f), 0); double pull = t + .36 + .17; float s = 0; for (float u = 0; u < T * 1.6f && s < 1; u += q.every) { s += (ease((u + q.every) / T) - ease(u / T)) * expf(.75f * jit * sinf(u * 190 + q2)); if (u > T) s = 1; float x = back - far_ * s, y = far_ * slope * s + bow * sinf(PI * s) + 26 * jit * sinf(u * 230 + q1); to(pull + u, x, y); }
    if (q.body >= 0) { double st = pull + q.stepAt + bs * .16 * q.body, hp = pull + q.hipAt + bh * .13 * q.body; ev.push_back({ st - .42, 0, 0, 0, 1 }); ev.push_back({ st - .01, 0, 0, 0, -1 }); ev.push_back({ st, 0, 0, 0, 2 }); ev.push_back({ hp, 0, 0, 0, 3 }); std::stable_sort(ev.begin(), ev.end(), [](const MouseEv& a, const MouseEv& b) { return a.t < b.t; }); if (ev[0].btn != 1) { for (size_t i = 0; i < ev.size(); i++) if (ev[i].btn == 1) { MouseEv e = ev[i]; e.t = ev[0].t - .05; ev.erase(ev.begin() + i); ev.insert(ev.begin(), e); break; } } }
    // when would it fly straight? Then let go around that
    std::vector<MouseEv> tr = ev; tr.push_back({ pull + .03, 0, 0, 2, 0 }); std::stable_sort(tr.begin(), tr.end(), [](const MouseEv& a, const MouseEv& b) { return a.t < b.t; }); ArmSim a; playArm(tr, mass, rad, 16, 1, &a); double ok = a.time(); double let = tmax(pull + .02, ok + q.letAt + bl * .20 * S); ev.push_back({ let, 0, 0, 2, 0 }); std::stable_sort(ev.begin(), ev.end(), [](const MouseEv& x, const MouseEv& y) { return x.t < y.t; }); return ev;
}
static Swing personSwing(const Person& q, float mass, float rad, float grip = 16) { return playArm(personThrows(q, mass, rad), mass, rad, grip); }

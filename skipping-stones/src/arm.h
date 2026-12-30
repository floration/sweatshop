// arm.h - the throwing arm. Hips and chest, upper arm, forearm and hand hang on each other like in a real body, in the plane they swing in:
// level for a sidearm throw, upright for overhand and underhand, or anything between, as you wind up. Each has its weight, and they are moved 2000 times a second by muscles that can only pull so hard. The mouse says where the hand should be; the arm tries
// to get there. Nothing is judged: the stone leaves with the speed, the direction and the turning the hand has when the fingers open.
// The same movement always gives the same throw.
#pragma once
#include "stone.h"

struct MouseEv { double t; int dx, dy, btn, key; };   // btn: 1 left down, 2 left up, 4 right down, 8 right up. key: 1 back, 2 forward, 3 hips, minus when it comes up
struct Swing { float speed, spin, right, down, tilt, roll, wobble; bool ok; float slot, high, psi, loose, rough, step, hips; vec3 at; };   // m/s, rad/s, degrees x4, rad/s; the plane of the swing, 0 sidearm, 90 overhand, -90 underhand; how high above the feet it left; how it came about; where the stone was, from the eye: left, up, forward

struct ArmTuning {
    float hip = 112, hipLazy = 40, shoulder = 54, elbow = 35, wrist = 9;   // the most each one can pull, Nm
    float roll = 2.1f;     // the stone rolls off the index finger: how much faster than the hand it then turns
    float aim = .40f;      // the fingers steer a little: how much of a wrong moment is left in the direction
    float lift = .45f;     // the same up and down, for a swing that isn't level
    float flatOver = .80f, flatUnder = 1.15f;   // the forearm turns the hand so that the stone stays flat, as far as it can turn, rad. Beyond that it leaves on edge
};
static ArmTuning AT;

struct ArmSim {
    static constexpr int HZ = 2000; static constexpr double H = 1. / HZ; static constexpr float COUNTS = 1500, S0 = .45f, PHI0 = -.30f;   // counts from all the way back to all the way round; where it starts; how low the hand is
    static constexpr float LEN[4] = { .19f, .265f, .27f, .13f }, WEIGHT[4] = { 0, 2.1f, 1.25f, .45f }, MID[4] = { 0, .13f, .115f, .07f }, TURN[4] = { .75f, .018f, .007f, .0008f };
    bool live = false, held = false, open = false, thrown = false; int result = 0;   // 1: thrown, out holds how. 2: nothing came of it, the stone is still in the hand
    double t0 = 0; long long n = 0; float s = S0, sf = S0, y = 0, th[4] = {}, om[4] = {}, xb = 0, vb = 0, phi = PHI0, phiV = 0, wait = 0, after = 0, mass = .1f, rad = .04f, grip = 16, rho = 0, lean = 0, stepAt = -1, hipAt = -1; bool back = false, step = false, hips = false; Swing out;
    // the wind-up: where the mouse went from the start, how far and which way. pull: how far the arm has gone over to coming forward
    float slot = 0, slotT = 0, mx = 0, my = 0, far_ = 0, farIn = 0, farSide = 0, ux = 1, uy = 0, outw = 0, pull = 0; bool pulled = false, strict = false;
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
    float crouch() const { return lerpf(.30f, .05f, smooth(0, 1.2f, slot)); }   // a flat throw is made from bent knees, an overhand one standing up
    // how far around the arm is, 0 to 1, from its joints
    float around() const { float a[4], b[4]; pose(0, a); pose(1, b); float q = 0; static const float W[4] = { 0, .40f, .40f, .20f }; for (int i = 1; i < 4; i++) q += W[i] * (th[i] - th[i - 1] - a[i]) / (b[i] - a[i]); return clampf(q, -.08f, 1.2f); }
    // For the eyes: where the hand with the stone is, and where its fingers point. The wind-up goes behind the back, out of sight: a thrower
    // looks at the water and not at the hand. How far along it is comes from the muscles, and the stone starts from there
    // The body begins, and every part follows the one it hangs on: chest, upper arm, forearm, hand
    struct Seen { vec3 at, shoulder, elbow, wrist, fw, up; float look, roll; };   // all right, up, forward from the eye. at: the stone. fw, up: fingers and thumb. look: how far the head goes along, to the right
    struct Limb { vec3 S, u, v, h; float turn, cock, look, lean; };   // the shoulder, which way upper arm and forearm go, where the thumb is, the chest turned to the right, the hand bent back, the head turned and tilted to the right
    static Limb mixL(const Limb& a, const Limb& b, float t) { return { mix(a.S, b.S, t), norm(mix(a.u, b.u, t)), norm(mix(a.v, b.v, t)), norm(mix(a.h, b.h, t)), lerpf(a.turn, b.turn, t), lerpf(a.cock, b.cock, t), lerpf(a.look, b.look, t), lerpf(a.lean, b.lean, t) }; }
    // After photos of real throws. 0 wound up. 1 the elbow is ahead and the forearm lies back behind it. 2 a straight throw leaves: sidearm out to
    // the side with the body leaning over it, overhand high with the body leaning away, underhand beside the hip. 3 the arm is long. 4 swung out:
    // sidearm around the body, overhand down to the other hip, underhand with the forearm folded up
    static Limb along(int i, float slot) {
        static const Limb SIDE[5] = {
            { V(.13f, -.29f, -.17f), V(.62f, -.14f, -.77f), V(.22f, .30f, -.93f), V(-.10f, .95f, .28f), .80f, .50f, .09f, .02f },
            { V(.20f, -.33f, -.03f), V(.88f, -.42f, .22f), V(.78f, .02f, -.62f), V(0, .99f, .05f), .20f, .70f, .05f, .06f },
            { V(.21f, -.31f, .06f), V(.74f, -.38f, .55f), V(.24f, .22f, .94f), V(0, 1, 0), -.08f, 0, .01f, .07f },
            { V(.14f, -.31f, .14f), V(.05f, -.32f, .95f), V(-.72f, .14f, .68f), V(-.30f, .95f, .05f), -.42f, -.40f, -.07f, .02f },
            { V(.08f, -.30f, .16f), V(-.62f, -.22f, .75f), V(-.94f, .33f, .08f), V(-.30f, .92f, -.25f), -.65f, -.50f, -.13f, -.03f } };
        static const Limb OVER[5] = {
            { V(.13f, -.25f, -.16f), V(.70f, .08f, -.71f), V(.12f, .62f, -.78f), V(-.05f, -.78f, -.62f), .70f, .35f, .08f, .02f },
            { V(.20f, -.21f, -.01f), V(.86f, .20f, .46f), V(.14f, .55f, -.82f), V(-.05f, -.83f, -.55f), .15f, .45f, .04f, -.04f },
            { V(.19f, -.20f, .08f), V(.38f, .42f, .82f), V(-.03f, .40f, .92f), V(0, 1, 0), -.08f, 0, .02f, -.07f },
            { V(.14f, -.28f, .15f), V(.12f, -.28f, .95f), V(-.25f, -.25f, .93f), V(-.35f, .88f, .30f), -.35f, -.15f, -.06f, -.03f },
            { V(.10f, -.34f, .16f), V(-.25f, -.72f, .64f), V(-.70f, -.62f, .35f), V(-.45f, .55f, .70f), -.55f, -.25f, -.10f, 0 } };
        static const Limb UNDER[5] = {
            { V(.15f, -.28f, -.15f), V(.36f, -.58f, -.73f), V(.14f, -.18f, -.97f), V(0, -.97f, .20f), .55f, .30f, .07f, .02f },
            { V(.20f, -.32f, -.02f), V(.32f, -.94f, .08f), V(.12f, -.82f, -.56f), V(0, -.56f, .82f), .16f, .30f, .04f, .03f },
            { V(.20f, -.30f, .05f), V(.25f, -.72f, .65f), V(-.05f, .12f, .99f), V(0, 1, 0), 0, 0, .02f, .03f },
            { V(.18f, -.28f, .11f), V(.10f, -.26f, .96f), V(-.15f, .52f, .84f), V(-.12f, .82f, -.56f), -.14f, -.10f, -.03f, 0 },
            { V(.17f, -.27f, .11f), V(-.02f, -.20f, .98f), V(-.50f, .80f, .33f), V(-.30f, .25f, -.92f), -.26f, -.20f, -.06f, 0 } };
        float t = clampf(slot / (PI / 2), -1, 1); return mixL(SIDE[i], t > 0 ? OVER[i] : UNDER[i], fabsf(t));
    }
    // halfway back: a sidearm wind-up goes around the side, an overhand one past the ear, an underhand one past the hip
    static Limb halfway(float slot) {
        static const Limb M[3] = { { V(.19f, -.29f, -.08f), V(.90f, -.32f, .10f), V(.88f, .28f, .30f), V(-.10f, .98f, 0), .40f, .30f, .04f, .01f }, { V(.18f, -.25f, -.08f), V(.92f, -.10f, .22f), V(.20f, .95f, .12f), V(-.10f, .12f, -.98f), .35f, .20f, .04f, .01f }, { V(.19f, -.28f, -.07f), V(.42f, -.88f, .08f), V(.24f, -.80f, .50f), V(0, .50f, .85f), .28f, .15f, .04f, .01f } };
        float t = clampf(slot / (PI / 2), -1, 1); return mixL(M[0], t > 0 ? M[1] : M[2], fabsf(t));
    }
    // the way through all five without a stop. K: how far, in keys
    static Limb swingAt(float q, float slot, float& K) {
        static const float T[5] = { 0, .20f, .43f, .72f, 1.06f }; q = clampf(q, 0, T[4]); int i = 0; while (i < 3 && q > T[i + 1]) i++; const float h = T[i + 1] - T[i], t = (q - T[i]) / h, t2 = t * t, t3 = t2 * t; K = i + t; Limb k[5]; for (int j = 0; j < 5; j++) k[j] = along(j, slot);
        float w[5] = {}; auto slope = [&](int j, float f) { if (j == 0 || j == 4) return; float d = f * h / (T[j + 1] - T[j - 1]); w[j + 1] += d; w[j - 1] -= d; }; w[i] += 2 * t3 - 3 * t2 + 1; w[i + 1] += 3 * t2 - 2 * t3; slope(i, t3 - 2 * t2 + t); slope(i + 1, t3 - t2);
        Limb o = { V(0, 0, 0), V(0, 0, 0), V(0, 0, 0), V(0, 0, 0), 0, 0, 0, 0 }; for (int j = 0; j < 5; j++) { o.S += k[j].S * w[j]; o.u += k[j].u * w[j]; o.v += k[j].v * w[j]; o.h += k[j].h * w[j]; o.turn += k[j].turn * w[j]; o.cock += k[j].cock * w[j]; o.look += k[j].look * w[j]; o.lean += k[j].lean * w[j]; } o.u = norm(o.u); o.v = norm(o.v); o.h = norm(o.h); return o;
    }
    float edge() const { return slot - clampf(slot, -AT.flatUnder, AT.flatOver); }
    Seen seen() const {
        static const Limb START = { V(.215f, -.27f, -.05f), V(.50f, -.25f, .83f), V(-.38f, .505f, .77f), V(0, 1, 0), 0, 0, 0, 0 }; const float q = around(), C = cosf(slot), N = sinf(slot), pl = smooth(0, 1, pull); const Limb k0 = along(0, slot);
        // winding up: the chest turns first and takes the arm along
        const float back_ = clampf((S0 - q) / S0, 0, 1), wa = smooth(0, .92f, back_), wt = smooth(0, .8f, back_), w0 = 2 * (wa - .5f) * (wa - 1), w1 = 4 * wa * (1 - wa), w2 = 2 * wa * (wa - .5f); const Limb m = halfway(slot); Limb a = START; a.u = norm(START.u * w0 + m.u * w1 + k0.u * w2); a.v = norm(START.v * w0 + m.v * w1 + k0.v * w2); a.h = norm(START.h * w0 + m.h * w1 + k0.h * w2); a.cock = m.cock * w1 + k0.cock * w2; a.lean = k0.lean * wt; a.turn = k0.turn * wt; a.S = mix(START.S, k0.S, wt); a.look = k0.look * wt;
        float K; const Limb b = swingAt(q, slot, K);
        Limb e = mixL(a, b, pl); e.turn += .25f * clampf(-(th[0] + PI / 2) - .35f, -.8f, .8f) * smooth(0, .3f, tmax(back_, pull)); const float off = clampf(y, -.4f, .4f) * .25f, roll = (clampf((phi - PHI0) * .55f * C, -.44f, .44f) + edge() * smooth(1.2f, 2, K)) * pl * (1 - smooth(2.1f, 2.8f, K));
        Seen o; const float t = e.turn * .5f, ct = cosf(t), st = sinf(t); o.shoulder = V(e.S.x * ct + (e.S.z + .06f) * st, e.S.y, -e.S.x * st + (e.S.z + .06f) * ct - .06f) * 1.f; if (t > 0) o.shoulder = mix(e.S, o.shoulder, .35f); o.shoulder += V(-N * off, C * off, 0) * .4f; o.elbow = o.shoulder + e.u * .30f; o.wrist = o.elbow + e.v * .27f + V(-N * off, C * off, 0) * .6f;
        // the hand: along the forearm, bent back or forward, and level when the stone leaves
        vec3 up = norm(e.h - V(1, 0, 0) * tanf(clampf(roll, -1.2f, 1.2f))), side = norm(cross(up, e.v)); vec3 fw = e.v * cosf(e.cock) + side * sinf(e.cock); const float level = lerpf(.85f * (1 - wa), smooth(1.3f, 2, K) * (1 - smooth(2, 2.6f, K)), pl); fw.y *= 1 - level; fw = norm(fw); up = norm(up - fw * dot(up, fw)); o.fw = fw; o.up = up; vec3 left = cross(fw, up); o.at = o.wrist + left * .045f + up * .032f + fw * .112f;
        o.look = e.look; o.roll = e.lean; return o;
    }
    // The mouse is the hand. A throw begins by going back, and the way it goes back is the plane of the swing: right is sidearm, up overhand,
    // down underhand. Whatever then goes against it is the pull
    void move(double t, int dx, int dy, float feel) {
        if (!held) return; const float x = dx * feel, up = -dy * feel, RIM = S0 * COUNTS, D = .10f;
        if (!pulled) {
            mx += x; my += up; float R = sqrtf(mx * mx + my * my); if (R > RIM) { mx *= RIM / R; my *= RIM / R; R = RIM; }
            if (far_ < 90 && mx < -40 && fabsf(my) < -mx * 1.2f) { pulled = true; ux = 1; uy = slotT = outw = 0; s = S0 - mx / COUNTS; y = my * .00075f; }   // straight to the left without winding up
            else {
                if (R >= far_ - .01f && R > 1) { float a = mx < 0 ? (my > 0 ? PI / 2 : -PI / 2) : atan2f(my, mx); a = a > D ? (a - D) * (PI / 2) / (PI / 2 - D) : a < -D ? (a + D) * (PI / 2) / (PI / 2 - D) : 0; far_ = R; ux = cosf(a); uy = sinf(a); slotT = a * smooth(15, 90, R); farIn = mx * ux + my * uy; farSide = my * ux - mx * uy; }
                float in_ = mx * ux + my * uy; s = clampf(S0 - in_ / COUNTS, 0, 1.08f); y = 0; if (far_ > 60 && farIn - in_ > 60) { pulled = true; outw = 0; y = clampf((my * ux - mx * uy - farSide) * .00075f, -.45f, .5f); }
            }
        } else {
            float in_ = -(x * ux + up * uy); s = clampf(s + in_ / COUNTS, 0, 1.08f); y = clampf(y + (up * ux - x * uy) * .00075f, -.45f, .5f); outw = tmax(0.f, outw - in_);
            if (outw > 80 && s < .30f) { float R = (S0 - s) * COUNTS; pulled = false; mx = ux * R; my = uy * R; far_ = farIn = R; farSide = y = outw = 0; }   // back again: a new wind-up
        }
        path.push_back({ t, s, y });
    }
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
        const float C = cosf(slot), N = sinf(slot), G_ = 180 / PI; float r = jitter(), l = smooth(.07f, .24f, wait); Swing w; memset(&w, 0, sizeof w); w.ok = true; w.psi = psi * 180 / PI; w.loose = l; w.rough = r; w.step = vb; w.hips = om[0]; w.speed = speed * (1 - .10f * l) * (1 - .45f * r); w.spin = tmax(3.f, (4 + AT.roll * om[3]) * (1 - .40f * l) * (1 - .50f * r)); w.wobble = tmin(80.f, 1 + 90 * r + 9 * l + 2.2f * tmax(0.f, fabsf(phiV + 1.2f * C) - .5f) + tmax(0.f, fabsf(w.psi) - 15) * .25f * C);
        w.right = clampf(-w.psi * AT.aim * C - atan2f(phiV * rho, speed) * G_ * .5f * N, -35, 35); w.down = clampf(atan2f(-up, speed) * G_ * C * C + w.psi * N * AT.lift + (N > 0 ? 3.f * N : -1.5f * N), -50, 50); w.roll = clampf((phi - PHI0) * G_ * .55f * C, -25, 25) + edge() * G_; w.tilt = grip; w.slot = slot * G_; Seen e = seen(); w.at = V(-e.at.x, e.at.y, e.at.z); w.high = 1.62f - crouch() + e.at.y; out = w; held = false; thrown = true; result = 1; rad = 0; after = 0;
    }
    void tick() {
        const float h = (float)H; sf += (s - sf) * (1 - expf(-h / .006f)); if (held) slot += (slotT - slot) * (1 - expf(-h / .05f)); pull += ((pulled ? 1.f : 0.f) - pull) * (1 - expf(-h / .03f)); const float C = cosf(slot), weak = 1 - .20f * tmax(0.f, -sinf(slot)); float want = sf; if (!held) { after += h; want = lerpf(sf, 1, smooth(0, .1f, after)); }
        // the body: weight back, a step, and the front leg stops it again
        lean += ((back && !step ? 1.f : 0.f) - lean) * (1 - expf(-h / .13f)); float xt = !held && after > .5f ? 0 : step ? .42f : -.13f * lean, a = clampf(300 * (xt - xb) - 30 * vb, after > .5f ? -3.f : -26.f, 22.f); vb += a * h; xb += vb * h;
        float q[4]; pose(want, q); if (hips) q[0] = .80f; else q[0] -= .50f * lean; float ms = held ? mass : 0;
        // weights of the chain: every part carries the ones after it
        float m[4], c1[4]; for (int i = 0; i < 4; i++) { m[i] = WEIGHT[i] + (i == 3 ? ms : 0); c1[i] = WEIGHT[i] * MID[i] + (i == 3 ? ms * LEN[3] : 0); } float I[4]; for (int i = 0; i < 4; i++) I[i] = TURN[i] + WEIGHT[i] * MID[i] * MID[i] + (i == 3 ? ms * LEN[3] * LEN[3] + .5f * ms * rad * rad : 0); float B[4]; for (int i = 0; i < 4; i++) { float past = 0; for (int k = i + 1; k < 4; k++) past += m[k]; I[i] += LEN[i] * LEN[i] * past; B[i] = LEN[i] * past * (i < 3) + c1[i]; }
        float T[5] = {}; static const float lo[4] = { -1.1f, -.55f, -1.15f, -.95f }, hi[4] = { 1.0f, 1.95f, 1.75f, .95f }, stiff[4] = { 170, 420, 230, 38 }, damp[4] = { 9, 11, 5, .55f }, quick[4] = { 15, 24, 34, 60 }; const float top[4] = { hips ? AT.hip : AT.hipLazy, AT.shoulder * weak, AT.elbow * weak, AT.wrist };
        for (int i = 0; i < 4; i++) { float g = i ? th[i] - th[i - 1] : th[0] + PI / 2, w = i ? om[i] - om[i - 1] : om[0], u = stiff[i] * (q[i] - g) - damp[i] * w, k = top[i] * clampf(1 - (u > 0 ? w : -w) / quick[i], 0, 1.25f); T[i] = clampf(u, -k, k); if (g < lo[i]) T[i] += (lo[i] - g) * 400 * (i == 3 ? .1f : 1) - w * 2 * (i == 3 ? .1f : 1); if (g > hi[i]) T[i] -= (g - hi[i]) * 400 * (i == 3 ? .1f : 1) + w * 2 * (i == 3 ? .1f : 1); }
        double M[4][5]; for (int i = 0; i < 4; i++) { double r = T[i] - T[i + 1] - B[i] * a * -sinf(th[i]); for (int j = 0; j < 4; j++) { if (i == j) { M[i][j] = I[i]; continue; } int lo_ = tmin(i, j), hi_ = tmax(i, j); float A = LEN[lo_] * B[hi_]; M[i][j] = A * cosf(th[i] - th[j]); r -= A * sinf(th[i] - th[j]) * om[j] * om[j]; } M[i][4] = r; }
        for (int c = 0; c < 4; c++) { for (int r = c + 1; r < 4; r++) { double f = M[r][c] / M[c][c]; for (int k = c; k < 5; k++) M[r][k] -= f * M[c][k]; } } double x[4]; for (int c = 3; c >= 0; c--) { double v = M[c][4]; for (int k = c + 1; k < 4; k++) v -= M[c][k] * x[k]; x[c] = v / M[c][c]; } for (int i = 0; i < 4; i++) { om[i] += (float)x[i] * h; th[i] += om[i] * h; }
        // up and down goes by the shoulder alone
        phiV += (260 * (PHI0 + y + .22f * C * (.55f - want) - phi) - 29 * phiV) * h; phi += phiV * h; float r0 = rho; rho = reach(); n++;
        if (open && held) { wait += h; vec3 v = V(0, 0, vb); for (int i = 0; i < 4; i++) v += across(th[i]) * (LEN[i] * om[i]); float sp = len(v), psi = atan2f(v.x, v.z), up = phiV * rho + phi * (rho - r0) / h; if (om[2] > 0 && sp > 1.8f && psi >= (strict ? 0.f : -.6f * (1 - C * C)) && psi < 3.0f) leave(psi, sp, up); else if (wait > .40f) { if (om[2] > 0 && sp > 4 && psi > -.9f) leave(psi, sp, up); else { open = false; result = 2; } } }
    }
    void run(double to) { if (!live) return; if (to - time() > .5) { t0 += to - time() - .5; } while (n * H < to - t0) tick(); }
};

// A person at the mouse, for the tests: wind up, wait a moment, pull through and let go. sloppy 0 is a machine, 1 is somebody who never did
// this. shaky: a hand that hitches and trembles. body: how well the keys are timed, less than 0 for none
struct Person { float pace = 1, sloppy = 0, shaky = 0, body = -1, every = .002f, stepAt = -.20f, hipAt = -.10f, letAt = -.015f; u32 seed = 1; float slot = 0; };   // the times: from the start of the pull, and from the moment the stone would fly straight. slot: 1 overhand, -1 underhand
static Swing playArm(const std::vector<MouseEv>& ev, float mass, float rad, float grip, float feel = 1, ArmSim* keep = 0, bool strict = false) {
    ArmSim a; bool on = false; for (const MouseEv& e : ev) { if (on) a.run(e.t); if (a.result) break; if (e.btn & 1) { a.begin(e.t, mass, rad, grip); a.strict = strict; on = true; } if (!on) continue; if (e.key) a.key(e.key); if (e.dx || e.dy) a.move(e.t, e.dx, e.dy, feel); if (e.btn & 2) a.letGo(); } for (int i = 0; i < 1200 && !a.result; i++) a.tick(); if (keep) *keep = a; if (a.result != 1) memset(&a.out, 0, sizeof a.out); return a.out;
}
static std::vector<MouseEv> personThrows(const Person& q, float mass, float rad) {
    u32 r = q.seed * 7919 + 13; auto f = [&]() { float s = 0; for (int i = 0; i < 4; i++) s += (rndu(r) >> 8) / 16777216.f - .5f; return s * 1.2f; }; f(); std::vector<MouseEv> ev; const float S = q.sloppy; float back = 760 * (1 - .35f * S * fabsf(f())), far_ = 1650 * (1 + .30f * S * f()), T = .17f / q.pace * (1 + .25f * S * f()), slope = .22f * S * f(), bow = 110 * S * f(), jit = q.shaky + .12f * S, q1 = f() * 3, q2 = f() * 3, bs = f(), bh = f(), bl = f(); double t = 2; ev.push_back({ t, 0, 0, 1, 0 }); int px = 0, py = 0;
    const float sc = cosf(q.slot * PI / 2), ss = sinf(q.slot * PI / 2); auto to = [&](double at, float x_, float y_) { float x = x_ * sc + y_ * ss, y = y_ * sc - x_ * ss; int X = (int)floorf(x + .5f), Y = (int)floorf(y + .5f); if (X != px || Y != py) ev.push_back({ at, X - px, Y - py, 0, 0 }); px = X; py = Y; }; auto ease = [](float u) { u = clampf(u, 0, 1); return u * u * u * (10 - 15 * u + 6 * u * u); };
    for (float u = 0; u < .36f; u += q.every) to(t + u, back * ease(u / .35f), 0); double pull = t + .36 + .17; float s = 0; for (float u = 0; u < T * 1.6f && s < 1; u += q.every) { s += (ease((u + q.every) / T) - ease(u / T)) * expf(.75f * jit * sinf(u * 190 + q2)); if (u > T) s = 1; float x = back - far_ * s, y = far_ * slope * s + bow * sinf(PI * s) + 26 * jit * sinf(u * 230 + q1); to(pull + u, x, y); }
    if (q.body >= 0) { double st = pull + q.stepAt + bs * .16 * q.body, hp = pull + q.hipAt + bh * .13 * q.body; ev.push_back({ st - .42, 0, 0, 0, 1 }); ev.push_back({ st - .01, 0, 0, 0, -1 }); ev.push_back({ st, 0, 0, 0, 2 }); ev.push_back({ hp, 0, 0, 0, 3 }); std::stable_sort(ev.begin(), ev.end(), [](const MouseEv& a, const MouseEv& b) { return a.t < b.t; }); if (ev[0].btn != 1) { for (size_t i = 0; i < ev.size(); i++) if (ev[i].btn == 1) { MouseEv e = ev[i]; e.t = ev[0].t - .05; ev.erase(ev.begin() + i); ev.insert(ev.begin(), e); break; } } }
    // when would it fly straight? Then let go around that
    std::vector<MouseEv> tr = ev; tr.push_back({ pull + .03, 0, 0, 2, 0 }); std::stable_sort(tr.begin(), tr.end(), [](const MouseEv& a, const MouseEv& b) { return a.t < b.t; }); ArmSim a; playArm(tr, mass, rad, 16, 1, &a, true); double ok = a.time(); double let = tmax(pull + .02, ok + q.letAt + bl * .20 * S); ev.push_back({ let, 0, 0, 2, 0 }); std::stable_sort(ev.begin(), ev.end(), [](const MouseEv& x, const MouseEv& y) { return x.t < y.t; }); return ev;
}
static Swing personSwing(const Person& q, float mass, float rad, float grip = 16) { return playArm(personThrows(q, mass, rad), mass, rad, grip); }

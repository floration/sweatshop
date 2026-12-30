// arm.h - the throw. A line is laid out like the path of a sidearm swing; the hand (the mouse) follows it, the body (three keys) goes with
// it, and how that was done is the throw. The same movement always gives the same throw: there is no luck in here.
#pragma once
#include "stone.h"

struct TraceP { double t; float x, y; };   // seconds, and line lengths: x to the left along the swing, y up
// When the body did what. back: weight onto the back foot, step: the front foot goes forward, turn: the hips come round. -1: not at all
struct Body { double back = -1, backEnd = -1, step = -1, turn = -1; };
struct Swing { float speed, spin, right, down, tilt, roll, wobble; bool ok; float err, lift, early, pace, flick, uneven, shake, rough, load, step, turn, drive, stepE, turnE, fwd; };   // m/s, rad/s, degrees x4, rad/s; and what was judged

struct ArmLine {
    static const int N = 96; float px[N + 1], py[N + 1], at[N + 1], len, want;   // want: line lengths a second that feel right for this weight
    // A body pushes for a moment: a step does the most for the arm this long after it began, and the hips this long after they turned
    static constexpr float STEP = .30f, TURN = .15f, STEP_W = .12f, TURN_W = .075f, LOAD = .40f;
    void lay(float mass) {
        float heavy = clampf(mass, .03f, .9f); len = clampf(.78f + heavy * .75f, .78f, 1.35f); float dip = .15f + .10f * heavy; want = 3.1f / (1 + heavy * 1.15f); at[0] = 0;
        for (int i = 0; i <= N; i++) { float s = i / (float)N; px[i] = s * len; py[i] = -dip * sinf(PI * powf(s, .82f)) + .10f * smooth(.70f, 1.f, s) * (s - .70f) / .30f; if (i) at[i] = at[i - 1] + sqrtf((px[i] - px[i - 1]) * (px[i] - px[i - 1]) + (py[i] - py[i - 1]) * (py[i] - py[i - 1])); }
    }
    void point(float s, float& x, float& y) const { float f = clampf(s, 0, 1) * N; int i = tmin((int)f, N - 1); f -= i; x = lerpf(px[i], px[i + 1], f); y = lerpf(py[i], py[i + 1], f); if (s > 1) { x += (s - 1) * len * .97f; y += (s - 1) * len * .24f; } }
    // how far along a point is, looking onward from where the hand was. off: beside the line, + above
    float along(float x, float y, float from, float& off) const {
        float best = 1e9f, bs = from; for (int i = 0; i <= 130; i++) { float s = clampf(from - .04f, 0, 2) + i * .004f; float a, b; point(s, a, b); float d = (a - x) * (a - x) + (b - y) * (b - y); if (d < best) { best = d; bs = s; } if (s > 1.6f) break; }
        float a, b, c, d; point(bs, a, b); point(bs + .01f, c, d); float l = sqrtf((c - a) * (c - a) + (d - b) * (d - b)) + 1e-6f; off = ((c - a) * (y - b) - (d - b) * (x - a)) / l; return bs;
    }
    // What is left of a row of numbers when the smoothest curve through them (a cubic) is taken away
    static float leftOver(const std::vector<float>& y) {
        int n = (int)y.size(); if (n < 6) return 0; double m[4][5] = {}; auto u = [&](int i) { return 2. * i / (n - 1) - 1; }; for (int i = 0; i < n; i++) { double p[4] = { 1, u(i), u(i) * u(i), u(i) * u(i) * u(i) }; for (int a = 0; a < 4; a++) { for (int b = 0; b < 4; b++) m[a][b] += p[a] * p[b]; m[a][4] += p[a] * y[i]; } }
        for (int c = 0; c < 4; c++) { int q = c; for (int r = c + 1; r < 4; r++) if (fabs(m[r][c]) > fabs(m[q][c])) q = r; for (int k = 0; k < 5; k++) std::swap(m[c][k], m[q][k]); if (fabs(m[c][c]) < 1e-12) return 0; for (int r = 0; r < 4; r++) if (r != c) { double f = m[r][c] / m[c][c]; for (int k = c; k < 5; k++) m[r][k] -= f * m[c][k]; } }
        double s = 0; for (int i = 0; i < n; i++) { double v = y[i], p = 1; for (int c = 0; c < 4; c++) { v -= m[c][4] / m[c][c] * p; p *= u(i); } s += v * v; } return (float)sqrt(s / n);
    }
    static void bodyOf(const Body& b, double let, Swing& w) {
        auto hump = [](float e) { return expf(-.5f * e * e); }; if (b.back >= 0) { double e = b.step >= 0 ? b.step : let, h = b.backEnd >= 0 ? tmin(b.backEnd, e) : e; w.load = clampf((float)(h - b.back) / LOAD, 0, 1) * (1 - smooth(.12f, .5f, (float)(e - h))); }
        if (b.step >= 0) { w.stepE = ((float)(let - b.step) - STEP) / STEP_W; w.step = hump(w.stepE); } if (b.turn >= 0) { w.turnE = ((float)(let - b.turn) - TURN) / TURN_W; w.turn = hump(w.turnE); }
        w.drive = .5f * w.step * (.5f + .5f * w.load) + .5f * w.turn * (.45f + .55f * w.step); w.fwd = b.step >= 0 ? .42f * smooth(0, STEP, (float)(let - b.step)) : 0;
    }
    Swing judge(const std::vector<TraceP>& p, float mass, float grip, const Body& body = Body()) const {
        Swing w; memset(&w, 0, sizeof w); w.tilt = grip; if (p.size() < 3) return w; std::vector<float> S(p.size()), O(p.size()); float s = 0; for (size_t i = 0; i < p.size(); i++) { float o; s = S[i] = along(p[i].x, p[i].y, s, o); O[i] = o; } float end = S.back(); if (end < .55f) return w;
        auto when = [&](float q) { for (size_t i = 1; i < S.size(); i++) if (S[i] >= q) { float f = clampf((q - S[i - 1]) / tmax(S[i] - S[i - 1], 1e-5f), 0, 1); return p[i - 1].t + (p[i].t - p[i - 1].t) * f; } return p.back().t; };
        float a0 = .25f, a1 = tmin(.80f, end - .05f), b0 = tmin(.78f, end - .15f); float mid = (a1 - a0) / (float)tmax(when(a1) - when(a0), .004), fl = (end - b0) / (float)tmax(when(end) - when(b0), .004); mid *= at[N]; fl *= at[N];
        // straying counts by distance, not by time: resampled along the line
        float sq = 0, sum = 0; int n = 0; size_t k = 1; std::vector<float> side, pace; for (float q = .08f; q < tmin(end, 1.f); q += .02f, n++) { while (k + 1 < S.size() && S[k] < q) k++; float f = clampf((q - S[k - 1]) / tmax(S[k] - S[k - 1], 1e-5f), 0, 1), o = lerpf(O[k - 1], O[k], f); sq += o * o; sum += o; side.push_back(o); } w.err = sqrtf(sq / tmax(1, n)); float lean = sum / tmax(1, n);
        // smoothness: a good arm speeds up in one long pull. Hitches in the pace and trembling beside the line are what a smooth curve can't
        // explain. Pace is measured over stretches of at least .03 s, so a mouse that reports seldom isn't taken for a shaking hand.
        float dur = (float)tmax(when(end) - when(.12f), .004), wide = clampf(.030f * (end - .12f) / dur, .12f, .45f), q0 = .12f + wide * .5f, q1 = end - wide * .5f; for (int i = 0; i < 25; i++) { float q = lerpf(q0, q1, i / 24.f); pace.push_back(logf(wide / (float)tmax(when(q + wide * .5f) - when(q - wide * .5f), .0005))); }
        w.uneven = leftOver(pace); w.shake = leftOver(side); w.rough = 1 - expf(-(tmax(0.f, w.uneven - .07f) / .30f + tmax(0.f, w.shake - .005f) / .030f)); bodyOf(body, p.back().t, w);
        float ex, ey; point(tmin(end, 1.f), ex, ey); w.lift = p.back().y - ey; w.early = 1 - end; w.pace = mid / want; w.flick = fl / want;
        float strong = 1 / (1 + tmax(0.f, mass - .10f) * 1.05f); 
        // A mouse is quick: anybody can flick it several times faster than the line asks for. So a quick hand alone gives a stone 12 m/s at most,
        // the other half comes from the body, and a hand that strays loses speed and spin fast.
        w.speed = 3 + 23 * (1 - expf(-.60f * w.pace)) * strong * expf(-14 * w.err) * (.45f + .55f * w.drive * w.drive) * (1 - .30f * w.rough); w.spin = (8 + 167 * (1 - expf(-.42f * w.flick))) * sqrtf(strong) * expf(-15 * w.err) * (.66f + .36f * w.turn) * (1 - .50f * w.rough);
        w.wobble = tmin(80.f, 20000 * w.err * w.err + 330 * w.err + 24 * w.rough); w.roll = clampf(lean * 420, -32, 32); w.tilt = grip + clampf(-lean * 200, -14, 16); w.down = 4 + w.lift * 135; w.right = w.early * 80;
        // a body at the wrong moment pulls the arm along: falling forward after the hand throws it down, hips too soon drag it to the left, too late leave it to the right
        if (body.step >= 0) w.down += tmin(8.f, 2.5f * tmax(0.f, -w.stepE - .4f)); if (body.turn >= 0) { float e = clampf(w.turnE, -3, 3); w.right -= 3.f * (e > 0 ? tmax(0.f, e - .4f) : tmin(0.f, e + .4f)); w.wobble += 2.f * tmax(0.f, fabsf(e) - 1); }
        w.down = clampf(w.down, -10, 40); w.right = clampf(w.right, -32, 32); w.ok = true; return w;
    }
};
// The way a person of some skill does it, for the tests: sloppy 0 is a machine, 1 is somebody who never did this. shaky: a hand that hitches and trembles
static std::vector<TraceP> fakeSwing(const ArmLine& a, float pace, float sloppy, u32 seed, float shaky = 0, float every = .002f) {
    sloppy *= 1.35f; u32 r = seed * 7919 + 13; auto f = [&]() { float s = 0; for (int i = 0; i < 4; i++) s += (rndu(r) >> 8) / 16777216.f - .5f; return s * 1.2f; }; std::vector<TraceP> p; float end = 1 + f() * .16f * sloppy, bias = f() * .045f * sloppy, a1 = f() * .05f * sloppy, a2 = f() * .035f * sloppy, p1 = f() * 3, p2 = f() * 3, fl = tmax(.3f, 1.15f + f() * .5f * sloppy); double t = 2; float s = 0, q1 = f() * 3, q2 = f() * 3, jit = shaky + .15f * sloppy; double said = -1;
    while (s < end) { float x, y; a.point(s, x, y); y += (bias + a1 * sinf(3.1f * s + p1) + a2 * sinf(9 * s + p2) + .016f * jit * sinf(31 * s + q1)) * smooth(0, .15f, s); if (t - said >= every - 1e-6) { p.push_back({ t, x, y }); said = t; } float v = a.want * pace * lerpf(.35f + .65f * smooth(0, .35f, s), fl, smooth(.6f, .9f, s)) * expf(.55f * jit * sinf(24 * s + q2)) / a.at[a.N]; t += .0005; s += v * .0005f; } return p;
}
static Body fakeBody(double let, float sloppy, u32 seed) {   // let: when the hand lets go
    u32 r = seed * 104729 + 7; auto f = [&]() { float s = 0; for (int i = 0; i < 4; i++) s += (rndu(r) >> 8) / 16777216.f - .5f; return s * 1.2f; }; f(); Body b; b.step = let - ArmLine::STEP + f() * .155f * sloppy; b.turn = let - ArmLine::TURN + f() * .155f * sloppy; b.back = b.step - .5; b.backEnd = b.step - .02; if (b.step > let) b.step = -1; if (b.turn > let) b.turn = -1; return b;
}

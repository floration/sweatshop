// arm.h - the throw. A line is laid out like the path of a sidearm swing; the hand (the mouse) follows it, and how it was followed is the
// throw. The same movement always gives the same throw: there is no luck in here.
#pragma once
#include "stone.h"

struct TraceP { double t; float x, y; };   // seconds, and line lengths: x to the left along the swing, y up
struct Swing { float speed, spin, right, down, tilt, roll, wobble; bool ok; float err, lift, early, pace, flick; };   // m/s, rad/s, degrees x4, rad/s; and what was judged

struct ArmLine {
    static const int N = 96; float px[N + 1], py[N + 1], at[N + 1], len, want;   // want: line lengths a second that feel right for this weight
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
    Swing judge(const std::vector<TraceP>& p, float mass, float grip) const {
        Swing w; memset(&w, 0, sizeof w); w.tilt = grip; if (p.size() < 3) return w; std::vector<float> S(p.size()), O(p.size()); float s = 0; for (size_t i = 0; i < p.size(); i++) { float o; s = S[i] = along(p[i].x, p[i].y, s, o); O[i] = o; } float end = S.back(); if (end < .55f) return w;
        auto when = [&](float q) { for (size_t i = 1; i < S.size(); i++) if (S[i] >= q) { float f = clampf((q - S[i - 1]) / tmax(S[i] - S[i - 1], 1e-5f), 0, 1); return p[i - 1].t + (p[i].t - p[i - 1].t) * f; } return p.back().t; };
        float a0 = .25f, a1 = tmin(.80f, end - .05f), b0 = tmin(.78f, end - .15f); float mid = (a1 - a0) / (float)tmax(when(a1) - when(a0), .004), fl = (end - b0) / (float)tmax(when(end) - when(b0), .004); mid *= at[N]; fl *= at[N];
        // straying counts by distance, not by time: resampled along the line
        float sq = 0, sum = 0; int n = 0; size_t k = 1; for (float q = .08f; q < tmin(end, 1.f); q += .02f, n++) { while (k + 1 < S.size() && S[k] < q) k++; float f = clampf((q - S[k - 1]) / tmax(S[k] - S[k - 1], 1e-5f), 0, 1), o = lerpf(O[k - 1], O[k], f); sq += o * o; sum += o; } w.err = sqrtf(sq / tmax(1, n)); float lean = sum / tmax(1, n);
        float ex, ey; point(tmin(end, 1.f), ex, ey); w.lift = p.back().y - ey; w.early = 1 - end; w.pace = mid / want; w.flick = fl / want;
        float strong = 1 / (1 + tmax(0.f, mass - .10f) * 1.05f); w.speed = 3 + 24 * (1 - expf(-.88f * w.pace)) * strong * (1 - tmin(.30f, w.err * 2.5f)); w.spin = (10 + 165 * (1 - expf(-.62f * w.flick))) * sqrtf(strong) * (1 - tmin(.55f, w.err * 8));
        w.wobble = tmin(70.f, 11000 * w.err * w.err + 170 * w.err); w.roll = clampf(lean * 420, -32, 32); w.tilt = grip + clampf(-lean * 200, -14, 16); w.down = clampf(4 + w.lift * 135, -10, 40); w.right = clampf(w.early * 80, -32, 32); w.ok = true; return w;
    }
};
// The way a person of some skill does it, for the tests: sloppy 0 is a machine, 1 is somebody who never did this
static std::vector<TraceP> fakeSwing(const ArmLine& a, float pace, float sloppy, u32 seed) {
    sloppy *= 1.35f; u32 r = seed * 7919 + 13; auto f = [&]() { float s = 0; for (int i = 0; i < 4; i++) s += (rndu(r) >> 8) / 16777216.f - .5f; return s * 1.2f; }; std::vector<TraceP> p; float end = 1 + f() * .16f * sloppy, bias = f() * .045f * sloppy, a1 = f() * .05f * sloppy, a2 = f() * .035f * sloppy, p1 = f() * 3, p2 = f() * 3, fl = 1.15f + f() * .5f * sloppy; double t = 0; float s = 0;
    while (s < end) { float x, y; a.point(s, x, y); y += (bias + a1 * sinf(3.1f * s + p1) + a2 * sinf(9 * s + p2)) * smooth(0, .15f, s); p.push_back({ t, x, y }); float v = a.want * pace * (s < .75f ? .35f + .65f * smooth(0, .35f, s) : fl) / a.at[a.N]; t += .002; s += v * .002f; } return p;
}

// smooth.h - drags the brush behind the hand, so that a shaky hand draws a calm line.
#pragma once
#include "app.h"

// The hand pulls a point along, and that point pulls the brush. Each closes in on what pulls it a little at a time, so trembling cancels
// out before it gets to the brush, corners become curves, and the brush always arrives where the hand stops. It goes by time: a fast hand
// gets further ahead. Pen pressure takes the same way, so it still belongs to the spot it was pressed at.
struct Smooth {
    float amount = 0; bool on = false; v2 hand = {}, was = {}, mid = {}, at = {}; float press = 0, midP = 0, P = 0; double t = 0;
    static constexpr float STEP = 1 / 240.0f;
    // seconds each of the two lags behind
    float lag() const { return .004f + .22f * powf(amount, 1.4f); }
    void begin(v2 c, float p, double now) { on = true; hand = was = mid = at = c; press = midP = P = p; t = now; }
    void step(v2 h, float dt) { const float k = 1 - expf(-dt / lag()); mid = mid + (h - mid) * k; at = at + (mid - at) * k; midP += (press - midP) * k; P += (midP - P) * k; }
    // On to the time now. out(where, pressure, seconds) is called for every short step of the brush.
    template <class F> void go(double now, F out) {
        const float dt = (float)clampv(now - t, 0.0, .25); t = now; if (!on || dt <= 0) return;
        const int n = tmax(1, (int)ceilf(dt / STEP)); for (int i = 1; i <= n; i++) { step(was + (hand - was) * ((float)i / n), dt / n); out(at, P, dt / n); } was = hand;
    }
    // The hand let go: the brush goes the rest of the way at once
    template <class F> void finish(F out) { for (int i = 0; i < 1500 && len(hand - at) > .4f; i++) { step(hand, STEP); out(at, P, STEP); } on = false; }
};

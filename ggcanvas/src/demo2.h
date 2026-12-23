// demo2.h - a second landscape, painted the way a person with a mouse would. Nothing here moves the brush directly. Each mark
// starts as an intention (a few points to pass through) and Hand turns it into pointer samples: whole screen pixels, about 125 a
// second at uneven intervals, with missed aims, arcs from the wrist, slowing in curves, tremor and flicks. Those go through the
// same calls the window makes for a mouse, at one pressure setting, because a mouse has no pressure. Runs with --test=22.
#pragma once
#include "demo.h"

struct Hand {
    typedef std::vector<v2> Path; App& a; UI& ui; unsigned rs = 9001; float fit = 1; double time = 0; int strokes = 0, clicks = 0; long long events = 0;
    std::vector<v2> track; std::vector<size_t> starts; // every sample, in canvas units, for the picture of the mouse's path
    float taper = 0; // how far the hand lifts toward the end of a stroke, so that it runs out in a point. 0: not at all
    float steady = 0; // the Smooth slider of the program, 0 to 1: the brush is dragged behind the hand, which takes the trembling out of it
    Hand(App& x, UI& u) : a(x), ui(u) {}
    float rnd(float lo, float hi) { rs = rs * 1664525u + 1013904223u; return lo + (hi - lo) * ((rs >> 8) & 0xffff) / 65535.0f; }
    float gauss() { return rnd(-1, 1) + rnd(-1, 1) + rnd(-1, 1); }
    // Zooms in for small brushes, as anyone would, and brings the spot to the middle of the window
    void look(const Path& p) {
        v2 lo = p[0], hi = p[0]; for (v2 q : p) { lo = { tmin(lo.x, q.x), tmin(lo.y, q.y) }; hi = { tmax(hi.x, q.x), tmax(hi.y, q.y) }; }
        ui.fit(); fit = ui.zoom; float z = fit; for (float k : { 1.6f, 2.5f, 4.0f }) { if (a.radius() * z >= 5 || (hi.x - lo.x) * fit * k > 900 || (hi.y - lo.y) * fit * k > 700) break; z = fit * k; }
        if (z > fit) { ui.zoom = z; v2 c = (lo + hi) * .5f; ui.pan = v2{ 735, 402 } - c * z; }
    }
    v2 px(v2 u) const { return ui.pan + u * ui.zoom; }
    // P: the pressure slider. flick: how fast the mouse still is when the button comes up, 0 to 1. brisk: 1 is an easy pace
    void stroke(const Path& in, float P, float flick = .35f, float brisk = 1) {
        look(in); Path w; for (v2 q : in) w.push_back(px(q));
        // aiming is off by a pixel or so, and by more after a long move
        for (size_t i = 0; i < w.size(); i++) { float d = i ? len(w[i] - w[i - 1]) : 0, e = .7f + tmin(.013f * d, 9.0f); w[i] = w[i] + v2{ gauss() * e, gauss() * e }; }
        // the hand swings round the wrist or elbow, so a "straight" pull is an arc: sideways ones rise in the middle
        if (w.size() == 2) { v2 d = w[1] - w[0]; float L = len(d); if (L > 6) { v2 n = { d.y / L, -d.x / L }; if (n.y > 0) n = n * -1.0f; float k = L * (.022f * fabsf(d.x) / L + .012f * gauss()); w.insert(w.begin() + 1, w[0] + d * rnd(.42f, .58f) + n * k); } }
        a.press = P; a.hand = 1; v2 p0 = { clampv(floorf(w[0].x + .5f), 228.0f, 1242.0f), clampv(floorf(w[0].y + .5f), 0.0f, 800.0f) }, c; ui.m = p0; ui.overPanel = false; if (ui.pick(p0, c) != 0) return;
        strokes++; starts.push_back(track.size()); track.push_back(c); events++; a.strokeBegin(c, a.press, 0);
        if (w.size() == 1) { clicks++; float t = rnd(.05f, .13f); time += t + rnd(.08f, .2f); a.strokeEnd(a.press, t); return; }
        // a smooth curve through the points
        Path q; std::vector<float> s; float T = 0; for (size_t i = 0; i + 1 < w.size(); i++) {
            v2 A = w[i ? i - 1 : 0], B = w[i], C = w[i + 1], D = w[tmin(i + 2, w.size() - 1)]; float l = len(C - B); T += .05f + .022f * sqrtf(l); int n = tmax(2, (int)(l / 1.5f));
            for (int k = 0; k < n; k++) { float t = (float)k / n, t2 = t * t, t3 = t2 * t; q.push_back((B * 2.0f + (C - A) * t + (A * 2.0f - B * 5.0f + C * 4.0f - D) * t2 + (B * 3.0f - A - C * 3.0f + D) * t3) * .5f); } } q.push_back(w.back());
        s.push_back(0); for (size_t i = 1; i < q.size(); i++) s.push_back(s.back() + len(q[i] - q[i - 1])); const float L = tmax(s.back(), .01f); T /= brisk;
        // speed along it: from rest up to pace, slower where it bends sharply (the two-thirds power law), and down again at the end
        std::vector<float> at(q.size(), 0); for (size_t i = 1; i < q.size(); i++) {
            size_t l = i > 4 ? i - 4 : 0, r = tmin(i + 4, q.size() - 1); v2 u = q[i] - q[l], v = q[r] - q[i]; float bend = fabsf(atan2f(u.x * v.y - u.y * v.x, u.x * v.x + u.y * v.y)) / tmax(.5f * (len(u) + len(v)), .5f), ramp = tmin(.35f * L, 90.0f);
            float sp = clampv(powf(1 / tmax(bend * 45, .02f), .333f), .3f, 1.0f) * tmax(.10f, powf(tmin(1.0f, s[i] / ramp), .6f)) * tmax(tmax(.10f, flick), powf(clampv((L - s[i]) / ramp, 0.0f, 1.0f), .6f)); at[i] = at[i - 1] + (s[i] - s[i - 1]) / sp; }
        const float k = T / tmax(at.back(), 1e-4f); for (float& x : at) x *= k;
        const float f1 = rnd(8, 11), f2 = rnd(2, 3.5f), h1 = rnd(0, 6), h2 = rnd(0, 6), h3 = rnd(0, 6), h4 = rnd(0, 6), shake = rnd(.25f, .7f), sway = tmin(rnd(.5f, 1.8f), L * .03f); float t = 0, sent = 0; size_t i = 0; v2 last = p0;
        Smooth drag; drag.amount = steady; drag.begin(c, a.press, 0); v2 put = c; float owed = 0; auto pull = [&](v2 q, float P_, float dt) { owed += dt; if (len(q - put) < .8f) return; a.strokeMove(q, P_, clampv(owed, .001f, .1f)); put = q; owed = 0; };
        while (t < T) {
            t += rnd(.0065f, .0095f) + (rnd(0, 1) < .06f ? .008f : 0); float tt = tmin(t, T); while (i + 1 < at.size() && at[i + 1] < tt) i++; size_t j = tmin(i + 1, at.size() - 1); float g = at[j] > at[i] ? clampv((tt - at[i]) / (at[j] - at[i]), 0.0f, 1.0f) : 1; v2 p = q[i] + (q[j] - q[i]) * g;
            float in_ = tmin(1.0f, t * 8); p = p + v2{ shake * sinf(6.283f * f1 * t + h1) + sway * sinf(6.283f * f2 * t + h2), shake * sinf(6.283f * f1 * 1.13f * t + h3) + sway * sinf(6.283f * f2 * .87f * t + h4) } * in_;
            p = { clampv(floorf(p.x + .5f), 0.0f, 1599.0f), clampv(floorf(p.y + .5f), 0.0f, 899.0f) }; if (p.x == last.x && p.y == last.y) continue; last = p; ui.m = p; v2 u = ui.toCellLocked(p, 0); if (taper > 0) { const float f = (s[i] + (s[j] - s[i]) * g) / L; a.press = P * (1 - taper * f * f); } if (steady > 0) { drag.hand = u; drag.press = a.press; drag.go(t, pull); } else a.strokeMove(u, a.press, clampv(t - sent, .001f, .1f)); sent = t; track.push_back(u); events++;
        }
        if (steady > 0) drag.finish(pull);
        a.strokeEnd(a.press, flick > .15f ? rnd(.002f, .012f) : rnd(.03f, .10f)); time += T + rnd(.15f, .4f);
    }
    // where the mouse went with the button down: dark lines, a red dot at every press
    void picture(const char* path) {
        const int W = (int)PALX, H = UH; std::vector<u8> o((size_t)W * H * 3, 250); auto dot = [&](int x, int y, int r, int g, int b, int k) { if (x < 0 || y < 0 || x >= W || y >= H) return; u8* p = &o[((size_t)y * W + x) * 3]; p[0] += (r - p[0]) * k / 100; p[1] += (g - p[1]) * k / 100; p[2] += (b - p[2]) * k / 100; };
        for (size_t n = 0; n < starts.size(); n++) { size_t e = n + 1 < starts.size() ? starts[n + 1] : track.size(); for (size_t i = starts[n] + 1; i < e; i++) { v2 d = track[i] - track[i - 1]; int k = tmax(1, (int)len(d)); for (int j = 0; j < k; j++) dot((int)(track[i - 1].x + d.x * j / k), (int)(track[i - 1].y + d.y * j / k), 30, 40, 70, 45); } }
        for (size_t n : starts) for (int y = -1; y < 2; y++) for (int x = -1; x < 2; x++) dot((int)track[n].x + x, (int)track[n].y + y, 220, 40, 30, 60); writePng(path, o.data(), W, H);
    }
};

struct Evening : Demo {
    Hand h; Evening(Test& t) : Demo(t), h(t.a, t.ui) { rs = 4711; }
    void s(const Path& p, float P = .6f, float flick = .35f, float brisk = 1) { h.stroke(p, P, flick, brisk); go1(); }
    void dab(v2 p, float P) { s({ p }, P); }
    // now a click, now a little squiggle, as a hand does when it fills in leaves
    void tap(v2 p, float P, float r) { if (rnd(0, 1) < .55f) dab(p, P); else s({ p, p + v2{ rnd(-r, r), rnd(-r, r) }, p + v2{ rnd(-r, r), rnd(-r, r) } }, P, .3f); }
    // back and forth between two edges without lifting; a new dip every `most` units
    template<class F, class G> void hatch(float x0, float x1, float step, F top, G bot, float P, float most = 900, float lean = 0) {
        Path p; float L = 0; bool up = false; const float d = x1 > x0 ? 1.0f : -1.0f; for (float x = x0; (x1 - x) * d > 0; x += d * step * rnd(.7f, 1.3f)) { float y = up ? top(x) : bot(x); v2 q = { x + (up ? lean : -lean), y + rnd(-4, 4) }; if (!p.empty()) L += len(q - p.back()); p.push_back(q); up = !up; if (L > most) { s(p, P, .2f, 1.25f); v2 e = p.back(); p = { e }; L = 0; } } if (p.size() > 1) s(p, P, .2f, 1.25f);
    }
    // round and round while drifting along, the way soft clouds are scrubbed in
    void loops(v2 A, v2 B, float r, float P) { Path p; float L = len(B - A), n = tmax(5.0f, L / (r * .55f)) * 1.0f; float q = rnd(0, 6.28f); for (int i = 0; i <= (int)n; i++) { float t = i / n, k = r * rnd(.6f, 1.15f) * (.45f + .55f * sinf(3.14f * clampv(t, .08f, .92f))); p.push_back(A + (B - A) * t + v2{ cosf(q) * k * 1.25f, sinf(q) * k * .7f }); q += 1.35f; } s(p, P, .4f, 1.3f); }
    void quad(v2 A, v2 B, v2 C, v2 D, int n, float P) { for (int i = 0; i < n; i++) { float t = (i + .5f) / n; v2 p = A + (B - A) * t, q = D + (C - D) * t; if (i & 1) { v2 e = p; p = q; q = e; } s({ p, q }, P, 0); } }
    // an evergreen in a few zigzags from the tip down
    void pine(float x, float base, float hh, float wide, const Parts& m, float mm, bool lit) {
        if (!lit) { mix(m, T_ROUND, tmax(1.1f, mm * .3f), 1, .15f); s({ { x + rnd(-3, 3), base }, { x + rnd(-4, 4), base - hh * .5f }, { x, base - hh * .97f } }, .6f, .9f); mix(m, T_ROUND, mm, 1, .12f); int sd = 1; Path p; bool fine = true; mix(m, T_ROUND, mm * .5f, 1, .12f); for (float y = base - hh * .95f; y < base; ) { float t = (y - base + hh) / hh; if (fine && t > .2f) { if (p.size() > 1) s(p, .6f, .25f, 1.3f); p.clear(); mix(m, T_ROUND, mm, 1, .12f); fine = false; } float w = wide * (.07f + .93f * powf(t, .95f)) * rnd(.62f, 1.12f); p.push_back({ x + sd * w, y + w * .30f }); p.push_back({ x + rnd(-3, 3), y + mm * .6f }); sd = -sd; y += mm * (fine ? .7f : 1) * rnd(.75f, 1.35f) * (1 + .2f * t); if (p.size() > 11) { s(p, .5f + .4f * t, .25f, 1.35f); p.clear(); } } if (p.size() > 1) s(p, .9f, .2f, 1.3f); return; }
        // light from the left: short flicks along the boughs
        mix(m, T_ROUND, mm * .55f, .5f); for (float y = base - hh * .9f; y < base - 6; y += mm * rnd(1.0f, 2.1f)) { float t = (y - base + hh) / hh, w = wide * (.07f + .93f * t); int k = rnd(0, 1) < .72f ? -1 : 1; float in = rnd(.15f, .5f), out = in + rnd(.25f, .45f); s({ { x + k * w * in, y + w * in * .3f }, { x + k * w * (in + out) * .5f, y + w * (in + out) * .19f }, { x + k * w * out, y + w * out * .36f } }, .55f, .7f); }
    }
    // a bare tree: every limb is one pull that thins out as the mouse flicks away
    void limb(v2 p, float ang, float L, float mm, int deep, const Parts& m, std::vector<v2>& tips) {
        float bend = rnd(-.28f, .28f); v2 q = p + v2{ sinf(ang), -cosf(ang) } * (L * .5f), e = q + v2{ sinf(ang + bend), -cosf(ang + bend) } * (L * .5f); mix(m, mm > 2.4f ? T_ROUND : T_RIGGER, tmax(1.0f, mm), 1, .15f); s({ p, q, e }, .8f, deep ? .4f : .8f); tips.push_back(e); if (!deep) return;
        int n = deep > 1 ? 3 : 2; for (int i = 0; i < n; i++) { float t = rnd(.45f, 1); v2 o = t < .5f ? p + (q - p) * (t * 2) : q + (e - q) * (t * 2 - 1); limb(o, ang + (i & 1 ? 1 : -1) * rnd(.35f, .85f), L * rnd(.45f, .68f), mm * .58f, deep - 1, m, tips); }
    }
    void leaves(const std::vector<v2>& at, float r, int each, const Parts& m, float mm, float P, v2 off = {}) { mix(m, T_STIPPLER, mm, .85f, .08f); for (v2 c : at) for (int i = 0; i < each; i++) tap(c + off + v2{ gauss2() * r, gauss2() * r * .75f }, P * rnd(.75f, 1.15f), mm * 1.6f); }
    float gauss2() { return (rnd(-1, 1) + rnd(-1, 1)) * .8f; }
    // tufts flicked upwards
    void grass(const Parts& m, int tool, float mm, int n, const Path& edge, float x0, float x1, float P, float tall, float load) { mix(m, tool, mm, load, .15f); for (int i = 0; i < n; i++) { float x = rnd(x0, x1), y0 = line(edge, x), y = y0 + 4 + powf(rnd(0, 1), .85f) * (1160 - y0), k = tall * (.45f + .75f * (y - 830) / 320), b = rnd(-.35f, .45f); s({ { x, y }, { x + k * b * .3f, y - k * .55f }, { x + k * b, y - k * rnd(.85f, 1.2f) } }, P, .8f, 1.2f); } }

    void paint() {
        T.fresh(1, 0); T.ui.W = 1600; T.ui.H = 900; T.ui.s = 1; a.vk.setScreen(1600, 900); a.redip = true; const double t0 = nowSec(); auto stage = [&](const char* n) { T.png(n); LOG("       %s at %.0f s, %d strokes", n, nowSec() - t0, h.strokes); };
        // ---- an evening sky, in loose crossed strokes, warmest where the sun went down
        const Parts SK[5] = { { { 0, 10 }, { 10, 2.4f }, { 22, .22f } }, { { 0, 10 }, { 10, .9f }, { 23, .8f }, { 21, .08f } }, { { 0, 10 }, { 21, .16f }, { 19, .22f }, { 23, .3f } }, { { 0, 10 }, { 19, .5f }, { 18, .2f } }, { { 0, 10 }, { 18, .5f }, { 3, .12f } } };
        for (float y = -10; y < 740; y += 44) for (float x = -30; x < 1560; x += 190) { float gx = (x + 60 - 560) / 900, t = clampv(y / 640 * 3.6f + .7f * expf(-gx * gx * 5) * clampv(y / 400, 0.0f, 1.0f) - .25f + rnd(-.22f, .22f), 0.0f, 3.99f); int i = (int)t; mix(blend(SK[i], SK[i + 1], t - i), T_FLAT, 22, .9f); float d = rnd(14, 34) * (rnd(0, 1) < .5f ? 1 : -1); s({ { x + rnd(-20, 20), y - d }, { x + 215 + rnd(-20, 20), y + d } }, .75f); s({ { x + 205 + rnd(-20, 20), y - d * .8f + 12 }, { x + rnd(-20, 20), y + d * .8f + 16 } }, .7f); }
        a.redip = false; for (int j = 0; j < 2; j++) for (int i = 0; i < 17; i++) { if (i % 6 == 0) mix({ { 0, 1 } }, T_MOP, 34, .04f, 0); float y = 8 + i * 45.0f, sw = rnd(-16, 16); Path p = { { -28, y }, { 380, y + sw }, { 800, y - sw * .6f }, { 1190, y + sw * .7f }, { 1560, y } }; if (i & 1) std::reverse(p.begin(), p.end()); s(p, .5f); } a.redip = true; dry(); stage("evening_1_sky");
        // ---- clouds: scrubbed in with small circles, violet first, then the light caught from below
        struct Cl { float x0, y0, x1, y1, r; }; const Cl CS[] = { { 60, 190, 520, 150, 40 }, { 200, 235, 640, 205, 30 }, { 1080, 95, 1530, 130, 42 }, { 1180, 160, 1500, 185, 26 }, { 560, 70, 860, 52, 26 }, { 330, 345, 700, 335, 20 }, { 20, 330, 230, 318, 24 } };
        for (int k = 0; k < 3; k++) for (auto& c : CS) { if (k == 0) mix({ { 0, 10 }, { 23, 1.0f }, { 10, .7f }, { 21, .1f } }, T_SPONGE, c.r * .22f, .22f, .1f); else if (k == 1) mix({ { 0, 10 }, { 19, .4f }, { 7, .16f } }, T_SPONGE, c.r * .17f, .3f, .05f); else mix({ { 0, 10 }, { 18, .5f }, { 19, .12f } }, T_FILBERT, c.r * .12f, .5f);
            float dy = k * c.r * .42f, in = k * .06f; v2 A = { lerpf(c.x0, c.x1, in), c.y0 + dy }, B = { lerpf(c.x0, c.x1, 1 - in), c.y1 + dy }; int n = k == 2 ? 0 : 3; if (k == 2) for (int i = 0; i < 6; i++) { float u = rnd(0, .62f), w = rnd(.22f, .4f), y = rnd(-.30f, .12f) * c.r; v2 p = A + (B - A) * u + v2{ 0, y }, q = A + (B - A) * tmin(u + w, 1.0f) + v2{ 0, y + rnd(-5, 5) }; s({ p, p + (q - p) * .35f + v2{ 0, rnd(-6, 3) }, p + (q - p) * .7f + v2{ 0, rnd(-4, 5) }, q }, .5f, .7f); } for (int i = 0; i < n; i++) { v2 p = A + (B - A) * ((float)i / n), q = A + (B - A) * ((i + 1.12f) / n); loops(p + v2{ 0, rnd(-6, 6) }, q + v2{ 0, rnd(-6, 6) }, c.r * (k == 0 ? 1 : k == 1 ? .62f : .3f), k == 0 ? .3f : k == 1 ? .4f : .5f); }
            // a clean soft brush smears the edges out sideways
            if (k) { a.redip = false; mix({ { 0, 1 } }, T_MOP, c.r * .3f, .02f, 0); for (int i = 0; i < 3; i++) { float y = c.r * (i * .4f - .1f); s({ v2{ c.x0 - 25, c.y0 + y }, v2{ (c.x0 + c.x1) / 2, (c.y0 + c.y1) / 2 + y + rnd(-9, 9) }, v2{ c.x1 + 35, c.y1 + y } }, .22f, .8f); } a.redip = true; } } dry(); stage("evening_2_clouds");
        // ---- the mountain
        const Path ridge = { { 330, 700 }, { 430, 628 }, { 520, 580 }, { 585, 520 }, { 640, 498 }, { 700, 430 }, { 760, 392 }, { 820, 318 }, { 880, 262 }, { 930, 186 }, { 968, 150 }, { 1000, 196 }, { 1050, 250 }, { 1100, 330 }, { 1160, 368 }, { 1215, 330 }, { 1262, 296 }, { 1310, 350 }, { 1380, 418 }, { 1450, 452 }, { 1560, 530 } };
        const Parts rock = { { 10, 3 }, { 22, .25f }, { 9, 1.4f }, { 30, .4f }, { 0, 2.4f } }; auto top = [&](float x) { return line(ridge, x) + 16; };
        mix(rock, T_FLAT, 11, 1); hatch(385, 1556, 17, top, [&](float x) { return tmin(line(ridge, x) + 190, 712.0f); }, .8f, 800); hatch(1556, 640, 19, [&](float x) { return tmin(line(ridge, x) + 170, 690.0f); }, [&](float) { return 716.0f; }, .8f, 800);
        mix(rock, T_ROUND, 3.6f, 1, .12f); for (int k = 0; k < 2; k++) for (size_t i = 0; i + 1 < ridge.size(); i += 4) { Path e; for (size_t j = i; j <= tmin(i + 4, ridge.size() - 1); j++) { e.push_back(ridge[j] + v2{ 0, 5 + k * 9.0f }); if (j < ridge.size() - 1) e.push_back((ridge[j] + ridge[j + 1]) * .5f + v2{ rnd(-4, 4), 5 + k * 9.0f + rnd(-7, 7) }); } s(e, .9f, 0); } dry();
        // snow, pulled down the slopes with the knife. The light comes from the left.
        struct Sp { Path p; float l, r; }; const Sp SP[] = { { { { 968, 152 }, { 978, 230 }, { 960, 300 }, { 985, 390 }, { 970, 480 }, { 1000, 600 } }, 1, 1 }, { { { 1262, 298 }, { 1256, 360 }, { 1272, 430 }, { 1262, 520 }, { 1280, 620 } }, .8f, .9f }, { { { 820, 318 }, { 832, 390 }, { 815, 460 }, { 838, 550 }, { 830, 630 } }, .8f, .7f }, { { { 640, 498 }, { 650, 550 }, { 640, 600 }, { 655, 650 } }, .7f, .7f }, { { { 1100, 332 }, { 1112, 410 }, { 1100, 490 }, { 1120, 600 } }, .6f, .7f }, { { { 1400, 428 }, { 1396, 490 }, { 1412, 560 }, { 1405, 640 } }, .7f, .8f }, { { { 890, 400 }, { 902, 470 }, { 890, 560 }, { 905, 640 } }, .5f, .5f }, { { { 735, 440 }, { 745, 510 }, { 735, 580 }, { 750, 640 } }, .6f, .6f } };
        auto spine = [](const Path& p, float y) { for (size_t i = 1; i < p.size(); i++) if (y <= p[i].y) return lerpf(p[i - 1].x, p[i].x, clampv((y - p[i - 1].y) / (p[i].y - p[i - 1].y), 0.0f, 1.0f)); return p.back().x; };
        for (int sd = 0; sd < 2; sd++) { const float sg = sd ? 1.0f : -1.0f; for (auto& S : SP) { float n = 0; for (float y = S.p[0].y + 4; y < 655; y += rnd(5, 11)) {
            if (n <= 0) { float mm = rnd(2.2f, 5.0f); if (sd) mix({ { 0, 8 }, { 10, 1.7f }, { 22, .14f }, { 23, .8f } }, T_KNIFE, mm, .75f); else mix({ { 0, 12 }, { 19, .22f }, { 7, .10f } }, T_KNIFE, mm, .8f); n = 5; } n--;
            float down = y - S.p[0].y, room = (10 + down * .5f) * (sd ? S.r : S.l), x = spine(S.p, y), u = powf(rnd(0, 1), 1.2f) * room, len_ = rnd(24, 60) + down * .08f, sl = rnd(.45f, .8f); if (rnd(0, 1) < .05f + .5f * u / tmax(room, 1.0f)) continue;
            v2 A = { x + sg * u, y + u * .7f }, B = A + v2{ sg * len_ * sl, len_ }; if (A.y < line(ridge, A.x) + 3 || B.y < line(ridge, B.x) + 8 || B.y > 700) continue; v2 M = (A + B) * .5f + v2{ rnd(-4, 4), rnd(-3, 3) }; s({ A, M, B }, sd ? .42f : .46f, .6f); } } } dry();
        // mist at its foot
        for (int k = 0; k < 4; k++) { mix({ { 1, 10 }, { 0, 1.2f }, { 19, .16f }, { 23, .35f }, { 10, .06f } }, T_SPONGE, k ? 9.0f : 13.0f, k ? .16f : .3f, .4f); for (float x = 400 + k * 30; x < 1520; x += 190) loops({ x + rnd(-40, 40), 716 - k * 21.0f }, { x + 230 + rnd(-40, 40), 712 - k * 21.0f + rnd(-16, 16) }, 26, .24f - k * .03f); dry(); } stage("evening_3_mountain");
        // ---- far shore: two rows of trees tapped in with an up and down scribble
        for (int k = 0; k < 2; k++) { if (k) mix({ { 0, 3 }, { 30, .8f }, { 4, 2.4f }, { 23, 1.2f }, { 10, .5f } }, T_ROUND, 3.0f, .9f, .08f); else mix({ { 0, 6 }, { 23, 2 }, { 10, 1.3f }, { 30, .4f } }, T_ROUND, 3.6f, .9f, .08f); hatch(-8, 1545, k ? 6.5f : 8.5f, [&](float x) { float sd = fabsf(x - 760) / 760; return 726 - (k ? 9 : 24) - (k ? 34 : 38) * sd - rnd(0, k ? 20 : 24) - 9 * sinf(x * .017f + k); }, [&](float) { return 739.0f; }, .6f, 520); dry(); }
        // ---- the lake: the sky upside down, reflections pulled down, then stroked level
        for (int i = 0; i < 11; i++) for (int j = 0; j < 3; j++) { float y = 776 + i * 37.0f, gx = (j * 530 + 200 - 560) / 900.0f, t = clampv(2.7f - i * .27f + .6f * expf(-gx * gx * 5) + rnd(-.15f, .15f), 0.0f, 3.99f); int q = (int)t; Parts c = blend(SK[q], SK[q + 1], t - q); c.push_back({ 10, .35f }); c.push_back({ 29, .15f }); mix(c, T_FLAT, 16, .95f); float x0 = j * 520.0f - 30; Path p = { { x0, y }, { x0 + 280, y + rnd(-7, 7) }, { x0 + 580, y + rnd(-5, 5) } }; if (i & 1) std::reverse(p.begin(), p.end()); s(p, .8f); s({ p[2] + v2{ 0, 14 }, p[1] + v2{ 0, 16 }, p[0] + v2{ 0, 14 } }, .75f); }
        mix({ { 0, 6 }, { 10, 2 }, { 22, .16f }, { 9, .5f } }, T_FLAT, 8, .7f); hatch(620, 1500, 24, [&](float) { return 742.0f; }, [&](float x) { return 748 + tmax(12.0f, (690 - line(ridge, x)) * .42f) * rnd(.8f, 1.05f); }, .55f, 520); mix({ { 0, 3 }, { 30, .7f }, { 4, 2 }, { 23, 1 }, { 10, .8f } }, T_FLAT, 5, .7f); hatch(-8, 1545, 13, [&](float) { return 738.0f; }, [&](float x) { return 754 + 52 * fabsf(x - 760) / 760 + rnd(0, 26); }, .55f, 420);
        a.redip = false; mix({ { 0, 1 } }, T_MOP, 15, .03f, 0); for (int i = 0; i < 9; i++) { float y = 762 + i * 24.0f; Path p = { { -28, y }, { 500, y + rnd(-6, 6) }, { 1000, y + rnd(-6, 6) }, { 1560, y } }; if (i & 1) std::reverse(p.begin(), p.end()); s(p, .35f); } a.redip = true; dry();
        for (int i = 0; i < 95; i++) { if (i % 6 == 0) mix({ { 0, 10 }, { 18, i < 60 ? .45f : .08f }, { 19, i < 60 ? .16f : .04f } }, T_RIGGER, rnd(1.0f, 1.7f), .9f, .25f); float u = powf(rnd(0, 1), 1.5f), x = i < 60 ? 610 + gauss2() * (70 + 90 * u) : rnd(420, 1300), y = 738 + u * 270, l = rnd(16, 58) * (1 + u); s({ { x, y }, { x + l * .5f, y + rnd(-2, 2) }, { x + l, y + rnd(-1, 1) } }, .6f, .5f); }
        mix({ { 0, 10 }, { 18, .4f }, { 19, .1f } }, T_RIGGER, 1.3f, 1, .25f); for (float x = -10; x < 1500; x += 300) s({ { x, 740 }, { x + 150, 739 + rnd(-1, 2) }, { x + 320, 740 } }, .55f, .3f); dry(); stage("evening_4_lake");
        // ---- banks
        const Path left = { { -40, 846 }, { 120, 862 }, { 300, 886 }, { 470, 900 }, { 600, 930 }, { 700, 972 }, { 790, 1024 }, { 900, 1056 }, { 1030, 1062 }, { 1140, 1046 }, { 1230, 1010 }, { 1330, 975 }, { 1450, 950 }, { 1580, 930 } };
        const Parts earth = { { 9, 5 }, { 30, 1 }, { 22, .35f }, { 4, 1.2f }, { 0, .3f } }; mix(earth, T_FLAT, 13, 1); hatch(-10, 1556, 19, [&](float x) { return line(left, x) + 18; }, [&](float x) { return tmin(line(left, x) + 190, 1160.0f); }, .85f, 760); hatch(1556, -10, 21, [&](float x) { return line(left, x) + tmin(150.0f, 1100 - line(left, x)); }, [&](float) { return 1160.0f; }, .85f, 760); mix(earth, T_ROUND, 5, 1, .1f); for (size_t i = 0; i + 1 < left.size(); i += 4) { Path e; for (size_t j = i; j <= tmin(i + 4, left.size() - 1); j++) e.push_back(left[j] + v2{ rnd(-4, 4), 7 + rnd(-4, 4) }); s(e, .9f, 0); } dry();
        // ---- evergreens on the right, back to front
        const Parts dk = { { 26, 1.5f }, { 9, 3 }, { 28, 1.4f }, { 15, .8f }, { 0, .3f } }, md = { { 27, 3 }, { 28, 1.6f }, { 4, .8f }, { 0, .8f }, { 10, .3f } }, warm = { { 28, 1.6f }, { 4, 2 }, { 18, 1.2f }, { 0, 1.8f }, { 27, .6f } };
        const float FS[5][5] = { { 1215, 985, 300, 58, 3.4f }, { 1318, 990, 440, 82, 4.4f }, { 1545, 975, 520, 100, 5 }, { 1262, 1010, 210, 46, 2.8f }, { 1428, 1035, 690, 128, 6 } }; for (auto& f : FS) { pine(f[0], f[1], f[2], f[3], dk, f[4], false); pine(f[0] + 2, f[1], f[2] * .97f, f[3] * .75f, dk, f[4], false); dry(); pine(f[0], f[1], f[2], f[3], md, f[4], true); pine(f[0], f[1], f[2], f[3], warm, f[4] * .8f, true); dry(); } stage("evening_5_pines");
        // ---- the cabin
        const v2 F0 = { 305, 905 }, F1 = { 390, 918 }, F2 = { 390, 812 }, F3 = { 305, 806 }, S1 = { 540, 902 }, S2 = { 540, 808 }; mix({ { 9, 5 }, { 30, 1.6f }, { 15, .6f }, { 0, 1.2f }, { 19, .5f } }, T_FLAT, 4.4f, 1); quad(F3, F2, F1, F0, 7, .75f); quad({ 347, 752 }, { 386, 808 }, { 386, 826 }, { 347, 826 }, 4, .75f); quad({ 347, 752 }, { 309, 802 }, { 309, 826 }, { 347, 826 }, 4, .75f); mix({ { 9, 5 }, { 30, 1 }, { 22, .3f }, { 0, 1.2f } }, T_FLAT, 4.4f, 1); quad(F2, F1, S1, S2, 9, .75f); dry();
        mix({ { 9, 4 }, { 15, 3 } }, T_RIGGER, 1.2f, 1, .2f); for (int i = 1; i < 8; i++) { float t = i / 8.0f; s({ F2 + (F1 - F2) * t, S2 + (S1 - S2) * t }, .55f, .2f); } for (int i = 1; i < 6; i++) { float x = 305 + 85 * i / 6.0f; s({ { x, 790.0f }, { x, 908 } }, .5f, .2f); }
        mix({ { 15, 4 }, { 9, 2 }, { 10, 1 } }, T_FLAT, 4, 1); quad({ 332, 840 }, { 364, 842 }, { 364, 913 }, { 332, 909 }, 3, .75f); quad({ 440, 836 }, { 486, 834 }, { 486, 868 }, { 440, 871 }, 3, .75f); dry(); mix({ { 18, 4 }, { 0, 4 }, { 19, .4f } }, T_FLAT, 3.4f, 1); quad({ 446, 842 }, { 480, 840 }, { 480, 862 }, { 446, 864 }, 3, .65f); dry(); mix({ { 9, 4 }, { 15, 3 } }, T_RIGGER, 1.2f, 1, .2f); s({ { 463, 836 }, { 463, 868 } }, .6f, .1f); s({ { 441, 853 }, { 485, 851 } }, .6f, .1f);
        mix({ { 0, 5 }, { 23, 1.6f }, { 9, 1.6f }, { 10, .8f } }, T_FLAT, 5.5f, 1); quad({ 344, 738 }, { 396, 824 }, { 556, 816 }, { 506, 734 }, 8, .75f); dry(); mix({ { 0, 10 }, { 19, .5f }, { 7, .16f } }, T_KNIFE, 4.4f, .8f); quad({ 352, 744 }, { 384, 796 }, { 528, 790 }, { 498, 740 }, 5, .42f); mix({ { 9, 5 }, { 15, 3 } }, T_ROUND, 2.4f, 1, .12f); s({ { 347, 736 }, { 292, 816 } }, .8f, .1f); s({ { 347, 736 }, { 399, 826 } }, .8f, .1f);
        mix({ { 30, 3 }, { 9, 2.4f }, { 15, .8f }, { 0, 1 } }, T_FLAT, 4, 1); quad({ 460, 696 }, { 484, 696 }, { 484, 752 }, { 460, 756 }, 3, .8f); dry();
        // smoke, drawn as one long curl
        for (int k = 0; k < 2; k++) { mix({ { 1, 10 }, { 0, 2 }, { 23, .5f }, { 19, .1f } }, T_MOP, 4.5f + k * 3, .22f, .4f); s({ { 472, 690 }, { 486, 650 }, { 470, 610 }, { 492, 565 }, { 520, 530 }, { 508, 480 }, { 540, 440 } }, .3f, .7f); dry(); } stage("evening_6_cabin");
        // ---- grass, gone gold
        const Parts gd = { { 9, 2.4f }, { 28, 2 }, { 30, .8f }, { 4, 2 }, { 0, .3f } }, gm = { { 4, 4 }, { 18, 1.2f }, { 28, 1 }, { 8, .8f }, { 0, .8f } }, gl = { { 17, 4 }, { 18, 1.4f }, { 0, 2 }, { 19, .3f } };
        auto ground = [&](float x0, float x1, int n) { grass(gd, T_FAN, 11, n * 3 / 2, left, x0, x1, .7f, 40, 1); dry(); grass(gm, T_ROUND, 2.4f, n * 2, left, x0, x1, .75f, 40, .9f); dry(); grass(gl, T_RIGGER, 1.5f, n * 3 / 2, left, x0, x1, .7f, 42, .9f); dry(); }; ground(-5, 292, 75); ground(560, 1545, 190); { const Path low = { { 280, 935 }, { 580, 945 } }; for (int k = 0; k < 3; k++) grass(k == 0 ? gd : k == 1 ? gm : gl, k == 0 ? T_FAN : k == 1 ? T_ROUND : T_RIGGER, k == 0 ? 9 : k == 1 ? 2.4f : 1.5f, k ? 120 : 80, low, 285, 575, .72f, 32, .9f); dry(); }
        // ---- bushes
        struct B { float x, y, w, h; int c; }; const B BS[] = { { 575, 935, 62, 48, 0 }, { 262, 925, 44, 34, 1 }, { 1175, 1062, 80, 58, 1 }, { 1340, 1080, 96, 74, 0 }, { 1480, 1110, 100, 84, 2 }, { 860, 1105, 82, 48, 2 }, { 1010, 1125, 74, 44, 0 } }; const Parts LF[3] = { { { 20, 1.6f }, { 19, 1.2f }, { 8, .8f }, { 0, .4f } }, { { 19, 2.4f }, { 18, 1.4f }, { 0, .8f } }, { { 28, 1.6f }, { 18, 1.8f }, { 4, 1.4f }, { 0, 1.2f } } }, HL[3] = { { { 19, 2.4f }, { 0, 1.2f }, { 5, .4f } }, { { 18, 2.4f }, { 0, 2.6f } }, { { 3, 1.2f }, { 17, 2 }, { 0, 1.6f } } };
        for (auto& b : BS) { mix({ { 9, 3 }, { 30, 1.4f }, { 22, .5f }, { 15, .6f }, { 0, .2f } }, T_STIPPLER, 8, 1); for (int i = 0; i < (int)(b.w * .42f); i++) { float q = rnd(0, 3.14f), r = sqrtf(rnd(0, 1)); tap({ b.x + cosf(q) * r * b.w, b.y - sinf(q) * r * b.h }, .7f, 12); } dry(); for (int k = 0; k < 2; k++) { mix(k ? HL[b.c] : LF[b.c], T_STIPPLER, k ? 3.2f : 5, .8f); for (int i = 0; i < (int)(b.w * (k ? .32f : .45f)); i++) { float q = rnd(.5f, 3.0f), r = rnd(.25f, .95f) * (k ? 1 : .95f); tap({ b.x + cosf(q) * r * b.w * .92f - k * 5, b.y - sinf(q) * r * b.h - k * 3 }, .5f, k ? 5.0f : 8.0f); } dry(); } } stage("evening_7_ground");
        // ---- the big maple on the left: limbs first, then leaves, dark to light
        std::vector<v2> tp; const Parts bark = { { 9, 5 }, { 15, 1.6f }, { 22, .3f }, { 0, .5f } }; mix(bark, T_FLAT, 8, 1); s({ { 118, 1050 }, { 108, 900 }, { 122, 760 }, { 112, 620 } }, .9f, .2f); s({ { 134, 1050 }, { 126, 900 }, { 132, 770 }, { 124, 640 } }, .85f, .2f); for (int i = 0; i < 4; i++) s({ { 116 + i * 7.0f, 1000 }, { 100 + i * 17.0f, 1044 }, { 74 + i * 34.0f, 1066 } }, .7f, .6f);
        limb({ 118, 700 }, -.75f, 210, 5, 2, bark, tp); limb({ 122, 660 }, .62f, 250, 5.4f, 2, bark, tp); limb({ 120, 640 }, -.12f, 260, 5.4f, 2, bark, tp); limb({ 122, 740 }, .95f, 180, 3.8f, 1, bark, tp); dry();
        leaves(tp, 48, 13, { { 30, 3 }, { 6, 1.4f }, { 9, 1.4f }, { 22, .2f }, { 0, .3f } }, 6.5f, .7f, { 0, 8 }); dry(); leaves(tp, 48, 14, { { 20, 1.4f }, { 19, 1.6f }, { 8, 1 }, { 0, .4f } }, 4.6f, .6f); dry(); leaves(tp, 42, 11, { { 19, 3 }, { 18, .8f }, { 0, .9f } }, 3.6f, .55f, { -4, -5 }); dry(); leaves(tp, 38, 7, { { 18, 2.4f }, { 0, 2.6f }, { 19, .3f } }, 2.7f, .5f, { -7, -10 }); dry(); mix(bark, T_ROUND, 2.6f, 1, .12f); s({ { 121, 690 }, { 150, 600 }, { 200, 520 } }, .7f, .7f); s({ { 119, 700 }, { 96, 610 }, { 100, 510 } }, .7f, .7f); dry(); stage("evening_8_maple");
        // ---- two birches by the water
        for (int k = 0; k < 2; k++) { float x = k ? 742.0f : 690.0f, b = k ? 1080.0f : 1060.0f, hh = k ? 560.0f : 640.0f, ln = k ? 30.0f : -22.0f; std::vector<v2> bt; const Parts tw = { { 9, 4 }, { 15, 2 }, { 0, .5f } };
            for (int i = 0; i < 7; i++) { float t = rnd(.42f, .97f); limb({ x + ln * t, b - hh * t }, (i & 1 ? 1 : -1) * rnd(.35f, .8f), hh * .24f * (1.25f - t), 1.5f, 1, tw, bt); } for (int i = 0; i < 3; i++) bt.push_back({ x + ln + rnd(-14, 14), b - hh + 8 + i * 22.0f }); dry();
            Path trunk = { { x, b }, { x + ln * .3f + 4, b - hh * .33f }, { x + ln * .66f - 3, b - hh * .66f }, { x + ln, b - hh } }; mix({ { 9, 1.4f }, { 23, 1.6f }, { 0, 6 }, { 10, .5f } }, T_ROUND, 5.6f, 1, .08f); s(trunk, .9f, .7f); s(trunk, .9f, .7f); dry(); for (v2& p : trunk) p.x -= 3; mix({ { 0, 10 }, { 19, .22f }, { 17, .6f } }, T_ROUND, 3.2f, 1); s(trunk, .7f, .7f); dry();
            mix(tw, T_RIGGER, 1.3f, 1, .15f); for (int i = 0; i < 19; i++) { float t = .08f + powf(rnd(0, 1), 1.1f) * .78f, w = 9 * (1 - t * .7f), cx = line({ { 0, trunk[0].x }, { .33f, trunk[1].x }, { .66f, trunk[2].x }, { 1, trunk[3].x } }, t) + 3, y = b - hh * t; bool lf = rnd(0, 1) < .4f; s({ { cx + (lf ? -w : w), y }, { cx + (lf ? -w * .2f : w * .1f), y + rnd(1, 4) } }, .6f, .6f); } dry();
            leaves(bt, 24, 6, { { 18, 2 }, { 4, 2 }, { 8, .5f }, { 0, .5f } }, 3.8f, .55f); dry(); leaves(bt, 24, 5, { { 18, 2 }, { 3, 1 }, { 0, 2.4f } }, 2.8f, .5f, { -4, -5 }); dry(); }
        // their feet in the grass, and a few fallen leaves
        { const Path ft = { { -10, 1030 }, { 250, 1040 }, { 620, 1045 }, { 820, 1070 } }; grass(gd, T_FAN, 9, 90, ft, -5, 800, .7f, 38, 1); dry(); grass(gm, T_ROUND, 2.4f, 150, ft, -5, 800, .75f, 40, .9f); dry(); grass(gl, T_RIGGER, 1.5f, 120, ft, -5, 800, .7f, 42, .9f); dry(); mix({ { 20, 1.4f }, { 19, 2 }, { 0, .8f } }, T_ROUND, 2, .9f); for (int i = 0; i < 45; i++) dab({ rnd(10, 560), rnd(1000, 1140) }, .5f); dry(); }
        // signed, in one go
        mix({ { 5, 5 }, { 0, .3f } }, T_RIGGER, 1.1f, 1, .2f); for (int i = 0; i < 2; i++) { float x = 1180 + i * 42.0f, y = 1112; const float q[9][2] = { { 9, -7 }, { 0, -10 }, { -8, 0 }, { -1, 9 }, { 8, 2 }, { 9, -8 }, { 9, 12 }, { 1, 21 }, { -9, 16 } }; Path g; for (auto& e : q) g.push_back({ x + e[0] * 1.5f, y + e[1] * 1.5f }); s(g, .6f, .3f, .7f); }
        dry(); a.lightHt = 50; stage("evening"); LOG("       %d strokes, %d of them single clicks, from %lld mouse samples: %.0f minutes of mouse work", h.strokes, h.clicks, h.events, h.time / 60);
        T.ok(h.events > h.strokes * 3LL && a.hand == 1, "every stroke came in as mouse samples"); h.picture("test_results/evening_mouse.png"); a.exportPng("test_results/evening.png"); T.ui.fit(); T.ui.m = { 100, 850 }; T.shot("evening_screen");
        T.ui.zoom = 2 * T.ui.zoom; T.ui.pan = v2{ 735, 402 } - v2{ 420, 830 } * T.ui.zoom; T.shot("evening_close"); CreateDirectoryA("paintings", 0); a.save("paintings/autumn_evening.ggcanvas"); a.hand = 0;
    }
};

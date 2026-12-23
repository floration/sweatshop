// rainforest.h - a rainforest in thick acrylic: a misty clearing with a waterfall, painted from the back to the front. The plan below
// only says where the big things are. Leaves, lianas, flowers and the macaws are made up on the canvas, stroke by stroke, with mouse
// motion. Runs with "only 50" in obj\autotest ("only 150" on the coarse grid, "only 250" shows the plan alone).
#pragma once
#include "masters.h"

namespace mind {
enum { J_BACK = 1, J_FAR, J_CLIFF, J_FALL, J_WATER, J_ROCK, J_BANK, J_TRUNK, J_BIG };
struct Stem { float x0, y0, x1, y1, w0, w1, haze; int id; };
// base, top, width at both, how much mist is in front of it
static const std::vector<Stem> STEMS = { { 560, 700, 548, -20, 17, 11, .74f, J_FAR }, { 905, 640, 918, -20, 15, 10, .78f, J_FAR }, { 1010, 660, 1000, -20, 24, 16, .60f, J_FAR }, { 420, 720, 408, -20, 24, 18, .62f, J_FAR }, { 1240, 720, 1262, -20, 30, 22, .42f, J_TRUNK }, { 1120, 800, 1096, -20, 46, 31, .24f, J_TRUNK } };
struct Rock { float x, y, rx, ry; };
static const std::vector<Rock> ROCKS = { { 690, 690, 34, 17 }, { 912, 702, 44, 22 }, { 742, 730, 24, 11 }, { 602, 772, 52, 28 }, { 962, 790, 62, 34 }, { 800, 800, 36, 17 }, { 700, 872, 60, 31 }, { 905, 902, 52, 26 }, { 560, 905, 60, 36 }, { 1030, 935, 84, 48 }, { 790, 985, 74, 36 }, { 610, 1040, 88, 46 }, { 940, 1080, 96, 44 } };
static float jungleStream(float y) { return 800 - 46 * sinf((y - 650) * .0098f) - .10f * (y - 650); }
static float jungleHalf(float y) { return 86 + powf(tmax(0.0f, y - 650) / 500, 1.25f) * 230; }
static void jungle(Plan& P) {
    P.make(1536, 1152, [&](v2 p, Dot& o) {
        const float x = p.x, y = p.y, n = fbm(x * .011f, y * .011f, 4, 1), n2 = fbm(x * .04f, y * .04f, 3, 5); const float d = len(v2{ (x - 735) / 560, (y - 270) / 480 });
        const RGB mist = steps({ hex(0xfffbe0), hex(0xf6f0b4), hex(0xcfe0a8), hex(0x8fbf9c), hex(0x4f8f82), hex(0x24605c), hex(0x123c40) }, d * .62f + .22f * (n - .5f));
        o.id = J_BACK; o.c = mist; o.dir = 1.2f + 2.4f * (n - .5f);
        // foliage so far off that it is only a shape in the haze
        for (int k = 0; k < 3; k++) { const float m = fbm(x * .010f + k * 7, y * .013f, 4, 40 + k), top = .50f + .10f * k - .10f * ramp(.9f, 1.6f, d); if (m > top && d > .22f + .10f * k) { o.c = mixc(o.c, steps({ hex(0x9cc79c), hex(0x5f9f88), hex(0x2f7468) }, k * .5f + .1f), (.45f + .15f * k) * ramp(.22f + .1f * k, .75f, d)); o.dir = 1.9f + 2 * (n2 - .5f); } }
        auto stem = [&](const Stem& s) { const float t = (s.y0 - y) / (s.y0 - s.y1); if (t < 0) return; const float c = lerpf(s.x0, s.x1, t) + 7 * sinf(y * .011f + s.x0), w = lerpf(s.w0, s.w1, powf(t, .5f)) * .5f + 26 * expf(-t * 22), u = (x - c) / w; if (fabsf(u) > 1) return; const float side = s.x0 < 735 ? u : -u; RGB b = steps({ hex(0x1d2c2a), hex(0x3f4a3c), hex(0x8c8258), hex(0xe6d088) }, clampv(.42f + .42f * side + .4f * (n2 - .5f), 0.0f, 1.0f)); o.id = s.id; o.c = mixc(b, mist, s.haze); o.dir = 1.5708f; };
        for (auto& s : STEMS) if (s.id == J_FAR) stem(s);
        // the cliff, and water coming down it in two steps
        static const std::vector<v2> TOP = { { 470, 640 }, { 560, 560 }, { 640, 478 }, { 700, 408 }, { 750, 352 }, { 806, 338 }, { 850, 318 }, { 905, 262 }, { 990, 236 }, { 1090, 262 }, { 1200, 330 }, { 1330, 450 }, { 1420, 600 } };
        const float cl = along(TOP, x) + 60 * (fbm(x * .022f, 3, 4, 21) - .5f) * (fabsf(x - 806) < 40 ? .1f : 1), edge = ramp(500, 660, x) * ramp(1400, 1080, x); if (y > cl && y < 690) { const float m = fbm(x * .022f, y * .014f, 4, 23); o.id = J_CLIFF; o.dir = 1.45f + .8f * (m - .5f); o.c = steps({ hex(0x1f4644), hex(0x3a6a52), hex(0x7f9f5c), hex(0xd2d68c) }, clampv(m * 1.9f - .42f - .15f * ramp(500, 660, y), 0.0f, 1.0f)); o.c = mixc(o.c, mist, .72f - .46f * edge * ramp(-10, 90, y - cl)); }
        const float fw = y < 505 ? 26 + 8 * ramp(340, 500, y) : 36 + 26 * ramp(505, 660, y) + 9 * (fbm(x > 805 ? 2.0f : 7.0f, y * .03f, 3, 35) - .5f), fc = 805 + 5 * sinf(y * .03f); if (fabsf(x - fc) < fw && y > 336 && y < 668) { const float m = fbm(x * .085f, y * .007f, 3, 33); o.id = J_FALL; o.dir = 1.5708f; o.c = steps({ hex(0x4f8a88), hex(0x8fc0b8), hex(0xd4ebe0), hex(0xffffff) }, clampv((m - .28f) * 2.3f + .25f * ramp(600, 665, y) + .30f * ramp(470, 345, y), 0.0f, 1.0f)); if (y > 498 && y < 516 && m > .42f) o.c = hex(0xffffff); }
        // banks, then the stream between them
        const float bank = 640 + 50 * powf(fabsf(x - 800) / 700, 1.2f) + 30 * (fbm(x * .015f, 9, 3, 50) - .5f); if (y > bank && o.id != J_FALL) { const float m = fbm(x * .018f, y * .026f, 4, 53), nearer = ramp(640, 1050, y); o.id = J_BANK; o.dir = -1.2f + 1.6f * (n2 - .5f); o.c = mixc(steps({ hex(0x173a34), hex(0x2f6040), hex(0x7a963f), hex(0xcfd070) }, clampv(m * 1.8f - .40f, 0.0f, 1.0f)), steps({ hex(0x081c1e), hex(0x12342c), hex(0x2f5a30) }, clampv(m * 1.7f - .35f, 0.0f, 1.0f)), nearer); o.c = mixc(o.c, mist, .28f * (1 - nearer)); }
        const float sx = jungleStream(y), sh = jungleHalf(y) * (1 + .20f * (fbm(x > sx ? 3.0f : 8.0f, y * .017f, 3, 60) - .5f)); if (y > 655 && fabsf(x - sx) < sh) { const float k = y - 655, m = fbm(x * .010f, y * .055f, 3, 43), mid_ = expf(-powf((x - 800 + k * .10f) / (62 + k * .16f), 2)); o.id = J_WATER; o.dir = .10f * sinf(x * .02f + y * .05f); o.c = steps({ hex(0x0c2c30), hex(0x1f5650), hex(0x5a937c), hex(0xb4d4a4), hex(0xf6f4d0) }, clampv(m * .9f - .20f + .62f * mid_ * (1 - .35f * ramp(0, 480, k)), 0.0f, 1.0f)); if (k < 14) o.c = hex(0xf0f8ec); }
        for (auto& s : STEMS) if (s.id == J_TRUNK) stem(s);
        for (auto& r : ROCKS) { const v2 e = { (x - r.x) / r.rx, (y - r.y) / r.ry }; const float lump = 1 + .22f * (fbm(x * .05f, r.x, 2, 71) - .5f), q = len(e) / lump; if (q > 1 || e.y > .62f) continue; const float lit = clampv(.42f - e.y * .55f - fabsf(e.x) * .18f + 1.0f * (n2 - .5f), 0.0f, 1.0f); o.id = J_ROCK; o.dir = .5f * e.x + .3f; o.c = steps({ hex(0x10201f), hex(0x33433c), hex(0x71805a), hex(0xc6cc84) }, lit); if (e.y > .42f) o.c = hex(0x0b1a1c); }
        // the giant on the left with its buttress roots, and a dark one on the right that frames the picture
        for (int k = 0; k < 2; k++) {
            const float base = k ? 1010.0f : 1075.0f, c = k ? 1420 + 14 * sinf(y * .006f) : 196 + 16 * sinf(y * .005f + 1), body = k ? 44.0f : 78.0f, flare = powf(ramp(k ? 720.0f : 610.0f, base, y), 2.0f) * (k ? 95 : 215), hw = body + flare + 7 * (fbm(1.0f + k, y * .02f, 3, 80) - .5f), u = (x - c) / hw; if (fabsf(u) > 1 || y > base + 34 * cosf(u * 9 + 1)) continue;
            // the roots are fins with deep shade between them
            const float fin = .5f + .5f * cosf(u * (k ? 8.0f : 11.0f) + .5f), deep = ramp(0, 60, flare), side = k ? -u : u, m = fbm(u * 9, y * .010f, 4, 85 + k), lit = clampv(.30f + .44f * side + .55f * (m - .5f) + deep * .50f * (fin - .55f), 0.0f, 1.0f); o.id = J_BIG; o.dir = 1.5708f - u * .85f * ramp(0, 120, flare); o.c = steps(k ? std::vector<RGB>{ hex(0x081618), hex(0x1a2a26), hex(0x4a4a34), hex(0xb09a58) } : std::vector<RGB>{ hex(0x12191c), hex(0x3a3330), hex(0x7d6547), hex(0xc7a468), hex(0xf7deA0) }, lit);
            // moss on the side away from the light and on the backs of the roots
            const float moss = fbm(x * .016f, y * .009f, 4, 90 + k) + .16f * deep * fin - .10f * side; if (moss > .54f) o.c = mixc(o.c, steps({ hex(0x14382a), hex(0x4d7a2c), hex(0xb8c04a) }, clampv(lit * 1.25f, 0.0f, 1.0f)), .8f * ramp(.54f, .62f, moss)); }
    });
}
}

struct Rainforest : Masters {
    using Masters::Masters; typedef RGB C;
    // Thick acrylic straight from the tube. Dries in a day, even where it is piled up.
    void set(C c, int tool, float mm, float load = 1, float thin = 0) { c = { clampv(c.r, 0.0f, 1.0f), clampv(c.g, 0.0f, 1.0f), clampv(c.b, 0.0f, 1.0f) }; const float full = heaped; heaped *= calm; dipIn(match(c), tool, mm, load, thin, 0); heaped = full; }
    float calm = 1; // long pulls break into beads when the paint is heaped to the limit, so they take less of it
    C vary(C c, float v, float h = .02f) { const float k = rnd(-v, v), q = rnd(-h, h); return { c.r + k + q, c.g + k, c.b + k - q }; }
    // Two weeks between layers, and a day or more between strokes that must not drag each other along
    void rest() { T.wait(86400 * 14); } void days(double n) { go1(); T.wait(86400 * n); }
    void pic(const char* n) { char b[120]; snprintf(b, 120, "rain_%s", n); T.png(b); LOG("       %s at %.0f s, %d strokes", n, nowSec() - t0, h.strokes); }
    // A stroke that may begin or end outside the canvas: only the part on it is painted
    void pull(Path p, float P, float flick = .3f, float brisk = 1.3f) {
        auto on = [&](v2 q) { return q.x > 2 && q.y > 2 && q.x < pl.W - 2 && q.y < pl.H - 2; }; Path q; for (size_t i = 0; i + 1 < p.size(); i++) for (int k = 0; k < 6; k++) q.push_back(p[i] + (p[i + 1] - p[i]) * (k / 6.0f)); q.push_back(p.back()); size_t from = 0; while (from < q.size() && !on(q[from])) from++; if (from + 2 > q.size()) return;
        if (from == 0) { s(p, P, flick, brisk); return; } Path r; for (size_t i = from; i < q.size(); i += 4) r.push_back(q[i]); if (r.size() > 1) s(r, P, flick, brisk);
    }
    static v2 bez(v2 A, v2 B, v2 C_, float t) { const float u = 1 - t; return A * (u * u) + B * (2 * u * t) + C_ * (t * t); }
    static v2 slope(v2 A, v2 B, v2 C_, float t) { v2 d = (B - A) * (1 - t) + (C_ - B) * t; return d * (1 / tmax(len(d), 1e-4f)); }

    // ---- foliage: separate leaves, each one press and pull of a loaded brush, the dark ones first and the lit ones on top. Light falls
    // out of the clearing, so the side that faces it is the bright one.
    struct Pal { C deep, mid, lit, hot; };
    void clump(v2 c, float rx, float ry, int n, const Pal& q, float mm, float L, float body, float gleam = 1, float hang = .55f) {
        v2 to = v2{ 735, 200 } - c; to = to * (1 / tmax(len(to), 1.0f)); for (int k = 0; k < 4; k++) {
            if (k) days(1); const int m = (int)(n * (k == 0 ? .40f : k == 1 ? .34f : k == 2 ? .20f * gleam : .09f * gleam)); heaped = clampv(body * (.55f + .2f * k), 0.0f, 1.0f); for (int i = 0; i < m; i++) {
                const float w = rnd(0, 6.2832f), r = sqrtf(rnd(0, 1)) * (1 - .08f * k); v2 o = { cosf(w) * r, sinf(w) * r }; const float face = o.x * to.x + o.y * to.y; if (k >= 2 && face < rnd(-.55f, .35f)) continue; const v2 at = c + v2{ o.x * rx, o.y * ry } + to * (k * mm * 1.1f); if (at.x < 3 || at.y < 3 || at.x > pl.W - 3 || at.y > pl.H - 3) continue;
                const float an = lerpf(atan2f(o.y, o.x), 1.5708f, hang) + rnd(-.65f, .65f), l = L * rnd(.65f, 1.3f) * (1 - .07f * k); const v2 d = { cosf(an), sinf(an) }, side = { -d.y, d.x }; C col_ = k == 0 ? q.deep : k == 1 ? q.mid : k == 2 ? q.lit : q.hot; set(vary(k ? mixc(col_, k == 1 ? q.lit : q.hot, clampv(face * .35f, 0.0f, 1.0f)) : mixc(col_, q.mid, clampv(face * .4f, 0.0f, 1.0f)), .035f, .03f), rnd(0, 1) < .7f ? T_FILBERT : T_ROUND, mm * rnd(.8f, 1.2f) * (1 - .06f * k), 1.1f); const float b = rnd(-.16f, .16f) * l; pull({ at, at + d * (l * .5f) + side * b, at + d * l }, rnd(.45f, .62f), .55f, 1.5f); } }
    }
    using C2 = RGB; static C mixc(C p, C q, float t) { return mind::mixc(p, q, t); } static C hex(u32 v) { return mind::hex(v); }

    // ---- a long leaf like a banana's: barbs pulled from the rib to the edge, one side in the light and the other in shade
    void blade(v2 A, v2 B, v2 E, float half, const Pal& q, int lit, float mm, float torn = .08f) {
        calm = .5f; const float L = len(B - A) + len(E - B); const int n = tmax(7,(int)(L / (mm * 2.9f))); auto wide = [&](float t) { return half * powf(sinf(3.1416f * powf(clampv(t, .015f, .985f), .82f)), .62f); };
        // the shade it throws on what lies behind
        heaped = .25f; for (int k = 0; k < 2; k++) for (int i = 0; i < n; i += 2) { const float t = (i + .5f) / n; const v2 m = bez(A, B, E, t), d = slope(A, B, E, t), e = v2{ -d.y, d.x } * (k ? 1.0f : -1.0f); set(vary(mixc(q.deep, hex(0x04100f), .55f), .01f, .01f), T_FLAT, mm * 1.5f, 1); pull({ m + v2{ 3, 8 }, m + e * (wide(t) * 1.06f) + d * (wide(t) * .5f) + v2{ 5, 13 } }, .6f, .15f); }
        go1(); days(3); heaped = .9f;
        for (int pass_ = 0; pass_ < 2; pass_++) for (int k = 0; k < 2; k++) { days(k ? 1 : 3); const bool sun = (k == 0) == (lit < 0); float gap = 0; for (int i = 0; i < n; i++) {
            if (pass_ && rnd(0, 1) > (sun ? .62f : .30f)) continue; const float t = clampv((i + rnd(.3f, .7f)) / n, .01f, .99f), w = wide(t) * rnd(.94f, 1.06f); if (gap <= 0 && rnd(0, 1) < torn) gap = 1.5f; gap -= 1; const v2 m = bez(A, B, E, t), d = slope(A, B, E, t), e = v2{ -d.y, d.x } * (k ? 1.0f : -1.0f), tip = m + e * w + d * (w * .62f), bend = m + e * (w * .55f) + d * (w * .16f); const float roll = .5f + .5f * sinf(t * 9 + (sun ? 0 : 2) + A.x);
            C c = sun ? mixc(q.mid, q.lit, .35f + .65f * roll) : mixc(q.deep, q.mid, .25f + .60f * roll); if (pass_) c = mixc(c, sun ? q.hot : q.lit, sun ? rnd(.15f, .55f) : .30f); set(vary(c, .03f, .025f), pass_ ? T_ROUND : T_FILBERT, mm * (pass_ ? rnd(.25f, .42f) : 1.0f) * rnd(.9f, 1.1f), 1.15f); const float from = pass_ ? rnd(.15f, .4f) : .03f, to = gap > 0 ? .72f : pass_ ? rnd(.7f, .98f) : 1.0f; auto along_ = [&](float f) { return bez(m, bend, tip, f); }; pull({ along_(from), along_((from + to) / 2), along_(to) }, pass_ ? .42f : .58f, .4f, 1.35f); } }
        // the rib, one fat line
        heaped = 1; set(mixc(q.hot, hex(0xf4f0b0), .45f), T_ROUND, clampv(half * .045f, 1.5f, 3.4f), 1.3f); Path r; for (int i = 0; i <= 8; i++) r.push_back(bez(A, B, E, i / 8.0f * .97f)); pull(r, .55f, .7f, 1.1f); calm = 1;
    }
    // ---- a palm frond or a fern: leaflets flicked off a bent stalk, drooping under their own weight
    void frond(v2 A, v2 B, v2 E, float reach, const Pal& q, float mm, float body, float droop = .45f, float close = 6.4f) {
        calm = .55f; const float L = len(B - A) + len(E - B); const int n = tmax(8,(int)(L / (mm * close))); for (int k = 0; k < 3; k++) { if (k) days(1); heaped = clampv(body * (.6f + .2f * k), 0.0f, 1.0f); for (int i = 0; i < n; i++) for (int e_ = -1; e_ < 2; e_ += 2) {
            const v2 up = { 0, -1 }; const float t = (i + .5f + rnd(-.25f, .25f)) / n; const v2 m = bez(A, B, E, t), d = slope(A, B, E, t), e = v2{ -d.y, d.x } * (float)e_; const bool sun = e.x * up.x + e.y * up.y > -.15f; if (k && rnd(0, 1) > (k == 1 ? (sun ? .85f : .45f) : (sun ? .42f : .08f))) continue; const float l = reach * powf(sinf(3.1416f * clampv(.10f + t * .86f, 0.0f, 1.0f)), .7f) * rnd(.82f, 1.12f) * (k ? .93f : 1.0f); v2 g = e * .78f + d * .62f; g = g * (1 / len(g)); const v2 off = k ? v2{ -1, -1.5f } * (mm * .35f * k) : v2{ 0, 0 }, tip = m + g * l + v2{ 0, droop * l };
            set(vary(k == 0 ? q.deep : k == 1 ? mixc(q.mid, q.lit, sun ? .55f : 0) : mixc(q.lit, q.hot, sun ? .8f : .2f), .03f, .025f), T_ROUND, mm * (1 - .12f * k) * rnd(.88f, 1.1f), 1.1f); pull({ m + off, m + g * (l * .55f) + v2{ 0, droop * l * .22f } + off, tip + off }, .6f, .85f, 1.5f); } }
        heaped = .9f; set(mixc(q.lit, q.hot, .5f), T_ROUND, mm * .8f, 1.2f); Path r; for (int i = 0; i <= 6; i++) r.push_back(bez(A, B, E, i / 6.0f)); pull(r, .5f, .7f, 1.2f); calm = 1;
    }
    void fern(v2 c, float size_, const Pal& q, float mm, int n, float lo, float hi) { for (int i = 0; i < n; i++) { const float an = lerpf(lo, hi, (i + .5f) / n) + rnd(-.10f, .10f), l = size_ * rnd(.75f, 1.15f); const v2 d = { cosf(an), -sinf(an) }; frond(c, c + d * (l * .62f) + v2{ 0, -l * .10f }, c + d * l + v2{ 0, l * .26f }, l * .24f, q, mm, .8f, .22f, 3.6f); } }
    // ---- a split leaf, monstera: wide fingers either side of the rib with the dark showing between them
    void split(v2 c, float size_, float an, const Pal& q, int lit, float mm) {
        const v2 d = { cosf(an), sinf(an) }, e = { -d.y, d.x }; auto at = [&](float u, float v) { return c + d * (u * size_) + e * ((v + (.55f * u * u - .06f) * (d.x < 0 ? -1 : 1)) * size_); }; calm = .5f;
        heaped = .3f; for (int k = 0; k < 14; k++) { const float t = k / 13.0f; const float w = .60f * powf(sinf(3.1416f * (.10f + .86f * t)), .7f); set(vary(mixc(q.deep, hex(0x04100f), .6f), .01f, .01f), T_FLAT, mm * 1.5f, 1); pull({ at(t - .42f, -w) + v2{ 4, 11 }, at(t - .42f, w) + v2{ 4, 11 } }, .6f, .1f); } go1(); days(3);
        const float U = size_ / 5; auto shade = [&](int side, float k) { return side == lit ? mixc(q.mid, q.lit, k) : mixc(q.deep, q.mid, .4f + .6f * k); }; auto finger = [&](int side, int f, float k) { const float u0 = -.36f + f * .19f, w = .70f * powf(sinf(3.1416f * (.24f + f * .145f)), .6f), fwd = -.24f + f * .14f; return at(u0 + fwd * k * (.7f + .3f * k), side * w * k); };
        // the undivided part beside the rib, then the fingers, then light along each of them
        heaped = .85f; for (int side = -1; side < 2; side += 2) for (int j = 0; j < 2; j++) { set(vary(shade(side, rnd(.2f, .7f)), .02f), T_FILBERT, U * .13f, 1.15f); const float v = side * (.06f + .10f * j); pull({ at(-.36f + j * .04f, v * .8f), at(.05f, v * 1.15f), at(.50f - j * .14f, v * .5f) }, .6f, .2f); }
        for (int side = -1; side < 2; side += 2) for (int f = 0; f < 5; f++) { for (int j = -1; j < 2; j += 2) { set(vary(shade(side, rnd(.3f, .9f)), .025f, .02f), T_FILBERT, U * .112f, 1.15f); const v2 o = d * (j * size_ * .036f); pull({ finger(side, f, .10f) + o, finger(side, f, .55f) + o, finger(side, f, 1) + o * .3f }, .6f, .35f, 1.3f); } }
        days(3); heaped = 1; for (int side = -1; side < 2; side += 2) for (int f = 0; f < 5; f++) { set(vary(mixc(shade(side, .8f), side == lit ? q.hot : q.lit, side == lit ? .65f : .45f), .03f, .02f), T_FILBERT, U * .055f, 1.2f); const v2 o = d * (-size_ * .030f); pull({ finger(side, f, .28f) + o, finger(side, f, .6f) + o, finger(side, f, .92f) + o * .5f }, .45f, .5f, 1.3f); }
        set(mixc(q.hot, hex(0xf2f0b4), .4f), T_ROUND, mm * .28f, 1.2f); pull({ at(-.40f, 0), at(-.12f, 0), at(.16f, 0), at(.42f, 0), at(.62f, 0) }, .55f, .7f); calm = 1;
    }
    // ---- a liana: a thick dark line, and a broken lit one along its side
    void liana(Path p, float mm, C dark, C light, int leaves = 0, const Pal* q = 0) {
        const Path c = mind::curve(p, false, 5); heaped = .8f; set(dark, T_ROUND, mm, 1.2f); for (size_t i = 0; i + 1 < c.size(); i += 8) { Path r(c.begin() + i, c.begin() + tmin(c.size(), i + 9)); if (r.size() > 1) { a.reload(true); pull(r, .7f, .1f, 1.1f); } } go1(); days(3); heaped = 1; set(light, T_ROUND, mm * .42f, 1.2f); for (size_t i = 0; i + 3 < c.size(); i += 3) if (rnd(0, 1) < .75f) { const v2 o = { (c[i].x < 735 ? 1 : -1) * mm * 1.3f, 0 }; pull({ c[i] + o, c[i + 1] + o, c[i + 2] + o }, .5f, .4f); }
        for (int i = 0; i < leaves && q; i++) { const v2 at = c[(size_t)rnd(0, c.size() - 1.0f)]; clump(at + v2{ rnd(-5, 5), 6 }, 13, 11, 7, *q, 2.6f, 15, 1, 1.5f, .75f); }
    }
    // Lines pulled in one color, thick: for beaks, feathers and the like
    void feather(C c, float mm, std::initializer_list<v2> p, float P = .6f, float flick = .35f) { heaped = .6f; set(vary(c, .02f, .01f), T_FILBERT, mm, 1.15f); pull(Path(p), P, flick, 1.2f); days(1); }

    // ---- a scarlet macaw on a bough. o: its shoulder, k: size, f: 1 looks right
    void macaw(v2 o, float k, float f) {
        auto P = [&](float x, float y) { return o + v2{ x * f, y } * k; }; const C red = hex(0xd8261c), deep = hex(0x8a1220), glow = hex(0xff6a3a), yel = hex(0xf8c81e), blue = hex(0x1c5fc0), sky = hex(0x46a8e0);
        for (int i = 0; i < 5; i++) feather(i < 2 ? deep : i < 4 ? red : glow, 2.6f * k, { P(-14.0f + i * 4, 52), P(-22.0f + i * 5, 104), P(-34.0f + i * 5, 160.0f - i * 7) }, .6f, .5f); feather(blue, 1.8f * k, { P(-20, 90), P(-30, 128), P(-38, 150) }, .5f, .5f); feather(sky, 1.2f * k, { P(-12, 92), P(-20, 126), P(-26, 142) }, .5f, .5f);
        for (int i = 0; i < 6; i++) feather(i < 2 ? deep : i < 5 ? red : mixc(red, glow, .5f), 3.2f * k, { P(-15.0f + i * 5.2f, -18.0f + fabsf(i - 2.5f) * 2), P(-18.0f + i * 6, 20), P(-13.0f + i * 4.4f, 58.0f - i * 3) }, .65f, .2f); for (int i = 0; i < 4; i++) feather(i == 3 ? glow : red, 3.4f * k, { P(-9.0f + i * 6, -20), P(-6.0f + i * 7, -38.0f - (i == 1 || i == 2 ? 8 : 0)), P(6.0f + i * 5, -30.0f - (i < 3 ? 10 : 0)) }, .65f, .1f);
        for (int i = 0; i < 3; i++) feather(red, 3.2f * k, { P(-5, -42.0f + i * 7), P(3, -41.0f + i * 7), P(11, -39.0f + i * 7) }, .65f, .1f);
        for (int i = 0; i < 6; i++) feather(i < 2 ? yel : i < 4 ? blue : sky, 2.3f * k, { P(-18.0f + i * 1.5f, 8.0f + i * 6), P(-21.0f + i, 30.0f + i * 6), P(-20.0f - i * .6f, 52.0f + i * 7) }, .55f, .4f); for (int i = 0; i < 4; i++) feather(i & 1 ? yel : hex(0xffe26a), 1.6f * k, { P(-14.0f + i * 3, 4.0f + i * 4), P(-15.0f + i * 3, 18.0f + i * 4) }, .55f, .3f);
        days(3); auto line_ = [&](C c, float mm, std::initializer_list<v2> p, float body, float Pr, float tip) { heaped = body; h.taper = tip; set(c, T_ROUND, mm * k, 1.1f); pull(Path(p), Pr, .2f); days(3); h.taper = .75f; };
        // the bare white cheek, the dark lower bill, the pale upper one hooked over it, and the eye well inside the white
        const C cheek = hex(0xf6efe2), bill = hex(0xead9b4), ink_ = hex(0x101014); line_(cheek, 2.6f, { P(9, -37), P(16, -36), P(20, -33) }, .35f, .6f, .1f); line_(cheek, 2.4f, { P(11, -31), P(16, -29), P(18, -27) }, .35f, .6f, .1f); line_(cheek, 2.4f, { P(17, -32), P(22, -30), P(26, -27) }, .35f, .6f, .1f); line_(ink_, 2.0f, { P(20, -25), P(24, -23), P(27, -23) }, .5f, .6f, .3f); line_(bill, 2.6f, { P(20, -39), P(29, -37), P(34, -29), P(33.5f, -20) }, .6f, .65f, .8f); line_(bill, 1.8f, { P(20, -33), P(26, -32), P(31, -28) }, .4f, .6f, .5f); line_(ink_, 1.1f, { P(12.6f, -36), P(14.4f, -35.8f) }, .15f, .5f, 0);
        feather(glow, 1.4f * k, { P(2, -50), P(10, -49), P(17, -44) }, .45f, .4f); feather(hex(0xff8a5a), 1.4f * k, { P(14, -8), P(16, 10), P(12, 28) }, .45f, .5f);
    }
    void flyer(v2 o, float k, float f) { auto P = [&](float x, float y) { return o + v2{ x * f, y } * k; }; const C red = hex(0xd42a20), yel = hex(0xf4c62a), blue = hex(0x2a6cc4); feather(red, 1.8f * k, { P(-34, 10), P(-8, 2), P(16, -3) }, .6f, .3f); feather(red, 2.2f * k, { P(0, 0), P(-6, -18), P(-20, -36) }, .6f, .4f); feather(yel, 1.7f * k, { P(-6, -6), P(-14, -22), P(-26, -36) }, .5f, .4f); feather(blue, 1.6f * k, { P(-10, -4), P(-20, -18), P(-32, -32) }, .5f, .5f); feather(red, 2.0f * k, { P(4, 2), P(4, 16), P(-6, 30) }, .6f, .4f); feather(blue, 1.4f * k, { P(-3, 6), P(-6, 18), P(-14, 29) }, .5f, .5f); feather(hex(0xf6eede), 1.1f * k, { P(15, -4), P(20, -2) }, .5f, .2f); }
    // ---- a hanging lobster claw: red bracts either side of a zigzag stem, tipped yellow
    void heliconia(v2 A, float L, float lean, float mm) { const v2 E = A + v2{ lean * L, L }; heaped = .9f; set(hex(0x7a1420), T_ROUND, mm * .5f, 1.1f); pull({ A, (A + E) * .5f, E }, .6f, .5f); const int n = 6; for (int i = 0; i < n; i++) { const float t = (i + .4f) / n, k = 1 - .55f * t; const v2 m = A + (E - A) * t; const float side = i & 1 ? 1.0f : -1.0f; const v2 tip = m + v2{ side * 40 * k, 6 * k - 14 * k } * (mm / 5); feather(hex(0xb81626), mm * k, { m, m + v2{ side * 18 * k, 9 * k } * (mm / 5), tip }, .65f, .6f); feather(hex(0xf0402a), mm * .7f * k, { m + v2{ 0, -3 }, m + v2{ side * 17 * k, 4 * k } * (mm / 5), tip + v2{ -side * 5, 0 } }, .5f, .6f); heaped = .7f; set(vary(hex(0xf8b838), .03f, .02f), T_ROUND, mm * .24f * k, 1.1f); pull({ tip, m + v2{ side * 24 * k, 1 * k } * (mm / 5), m + v2{ side * 12 * k, 1 * k } * (mm / 5) }, .5f, .6f); days(1); } }
    void orchid(v2 c, float r, C out, C in) { for (int k = 0; k < 5; k++) { const float an = -1.5708f + k * 1.2566f + rnd(-.15f, .15f); const v2 d = { cosf(an), sinf(an) }; feather(k == 0 || k > 2 ? out : mixc(out, hex(0x8a2a6a), .25f), r * .13f, { c + d * (r * .15f), c + d * (r * .6f), c + d * r }, .6f, .2f); } feather(in, r * .10f, { c, c + v2{ 1, r * .4f } }, .6f, .2f); feather(hex(0xffd84a), r * .06f, { c, c + v2{ .5f, 2 } }, .5f, .1f); }
    void morpho(v2 c, float r, float an) { for (int side = -1; side < 2; side += 2) for (int k = 0; k < 2; k++) { const float q = an + side * (k ? 2.05f : .92f), l = r * (k ? .62f : 1.15f) * (side > 0 ? 1.0f : .8f); const v2 d = { cosf(q), sinf(q) }, n = { -d.y, d.x }; for (int i = -1; i < 2; i++) feather(i == 0 ? hex(0x2a86f0) : hex(0x123c9c), r * .085f, { c + d * 2, c + d * (l * .6f) + n * (i * l * .2f), c + d * l + n * (i * l * .32f) }, .6f, .2f); feather(hex(0x8ad8ff), r * .05f, { c + d * (l * .25f), c + d * (l * .8f) }, .45f, .5f); } heaped = .7f; set(hex(0x10131a), T_ROUND, r * .045f, 1); const v2 b = { cosf(an), sinf(an) }; s({ c - b * (r * .35f), c + b * (r * .35f) }, .5f, .3f); }

    // Single strokes from very close, the same ones for every way of doing it. Runs with "only 51".
    void trial() {
        a.testing = true; t0 = nowSec(); a.budgetTop = a.budget = 4e6; T.ui.W = 1600; T.ui.H = 900; T.ui.s = 1; a.vk.setScreen(1600, 900); a.redip = true; paints = ACRYLIC; tubes = { 0, 3, 2, 4, 28, 27, 14, 12, 10, 9, 8, 5, 19, 21, 24 }; for (int t : { T_FILBERT, T_FLAT }) { a.stiff[t] = .85f; a.bristles[t] = 240; a.thick[t] = .32f; }
        for (int k = 0; k < 3; k++) {
            T.fresh(1, 0); a.mixHow = 3; h.taper = .75f; h.rs = 77; rs = 99; h.steady = k ? .3f : 0; a.steadyWay = k > 1; const C col_[5] = { hex(0xd8261c), hex(0x8aae3c), hex(0xf8c81e), hex(0x46a8e0), hex(0xf4f0e0) };
            // the left half on bare cloth, the right one over older thick paint
            heaped = .7f; for (int i = 0; i < 26; i++) { set(vary(hex(0x3a6a58), .04f), T_FILBERT, 6, 1.1f); const float x = rnd(780, 1000), y = 410 + i * 13.0f; s({ { x, y }, { x + rnd(60, 120), y + rnd(-30, 30) } }, .55f, .4f); } rest();
            for (int half_ = 0; half_ < 2; half_++) { const float x = half_ ? 800.0f : 540.0f; heaped = .9f; const int TL[5] = { T_FILBERT, T_FLAT, T_ROUND, T_KNIFE, T_ROUND }; const float MM[5] = { 6, 8, 3, 5, 1.6f }; float y = 440; for (int i = 0; i < 5; i++) { set(col_[i], TL[i], MM[i], 1.15f); s({ { x, y }, { x + 90, y - 14 }, { x + 200, y + 10 } }, .55f, .4f); y += 34 + MM[i] * 5; } }
            rest(); a.scene = Scene(); a.scene.l[0].ht = 24; a.bars = Stretcher(); a.freeze(true); T.run(.2); a.shot = Shot(); setLens(a.shot, 1); a.shot.stop = 22; a.shot.zoom = 3.0f; T.ok(a.capture(("test_results/trial_" + std::to_string(k) + ".jpg").c_str(), 1), "trial %d", k); a.shotOn = a.still = false; a.bars.on = 0;
        }
        a.steadyWay = true;
    }
    void draw(bool planOnly_) {
        using mind::steps; LOG("-- a rainforest in thick acrylic"); a.testing = true; no = 7; t0 = nowSec(); a.budgetTop = a.budget = 4e6; mind::jungle(pl); pl.png("test_results/plan_rain.png"); if (planOnly_) return;
        T.ui.W = 1600; T.ui.H = 900; T.ui.s = 1; a.vk.setScreen(1600, 900); h.rs = 60613; rs = 31337; T.fresh(1, 0); a.redip = true; paints = ACRYLIC; a.mixHow = 3; h.taper = .75f; h.steady = .3f; tubes = { 0, 3, 2, 4, 28, 27, 14, 12, 10, 9, 8, 5, 19, 21, 24 }; // steady: with the Smooth slider at 30%, or the hand's trembling shows in every edge
        for (int t : { T_FILBERT, T_FLAT }) { a.stiff[t] = .85f; a.bristles[t] = 240; a.thick[t] = .32f; }
        const Pal pale = { hex(0x86b89a), hex(0xa9cf9c), hex(0xd8e6a0), hex(0xfaf6c0) }, haze = { hex(0x4a8a78), hex(0x72a878), hex(0xb4cc74), hex(0xeeec9c) }, mid_ = { hex(0x1d4f48), hex(0x357548), hex(0x8aae3c), hex(0xe2de62) }, dark = { hex(0x0b2a2a), hex(0x1a4c34), hex(0x55882c), hex(0xc0cc48) }, black = { hex(0x061617), hex(0x0f3028), hex(0x2c6030), hex(0x86a838) }, cool = { hex(0x0c2f34), hex(0x1c5a54), hex(0x3f9070), hex(0xa4dcb0) }, gold = { hex(0x1c4a24), hex(0x4f8428), hex(0xb0c030), hex(0xf8ee74) };
        auto is = [&](int k) { return [this, k](v2 p) { return id(p) == k; }; };
        // The paint gets thicker from the back to the front: the air is thin and calm, the leaves close by stand off the canvas.
        // A green ground, so that whatever stays uncovered belongs to the forest
        ground(hex(0x5c8c78), .35f); rest(); heaped = .10f;
        auto air = [&](v2 p) { return id(p) == mind::J_BACK || id(p) == mind::J_FAR; }; { Br b(T_FILBERT, 13, 70, 2.4f); b.load = 1; b.P = .65f; b.val = .025f; b.hue = .015f; b.edge = .5f; b.sway = .5f; b.tint = [](RGB c) { return c; }; pass(b, air); b.mm = 8; b.len = 42; b.miss = .09f; b.cover = 1.8f; pass(b, air); } rest(); heaped = .20f; { Br b(T_FILBERT, 6, 40, 1.4f); b.load = 1; b.P = .5f; b.val = .035f; b.hue = .02f; b.edge = .2f; b.sway = .8f; pass(b, air); } rest(); pic("1_mist");
        // foliage in the haze, darker and warmer the closer it is
        for (int i = 0; i < 26; i++) { const float an = rnd(-3.3f, .16f), r = rnd(.42f, .74f); const v2 c = { 735 + cosf(an) * r * 640, 330 + sinf(an) * r * 480 }; clump(c, rnd(50, 90), rnd(28, 46), 34, pale, 3.6f, 15, .22f); } rest();
        // no ground may show in the light
        { heaped = .2f; auto bright = [&](v2 p) { return air(p) && lum(p) > .45f; }; gaps(6, 30, .13f, bright); rest(); gaps(4, 20, .13f, bright); rest(); }
        // cliff and fall
        heaped = .25f; { Br b(T_FILBERT, 6, 34, 2.4f); b.load = 1; b.P = .5f; b.val = .03f; b.edge = .5f; pass(b, is(mind::J_CLIFF)); rest(); b = Br(T_FILBERT, 4.6f, 24, 2.0f); b.load = 1.1f; b.val = .04f; b.edge = .3f; b.sway = .5f; pass(b, is(mind::J_CLIFF)); } rest(); for (int i = 0; i < 20; i++) { const float x = rnd(600, 1020); const float y = rnd(350, 640); if (fabsf(x - 805) < 62 || id({ x, y - 26 }) != mind::J_CLIFF) continue; clump({ x, y }, rnd(24, 44), rnd(12, 22), 22, haze, 2.6f, 12, .4f); } rest();
        heaped = .45f; { Br b(T_FLAT, 3.6f, 70, 2.8f); b.load = 1.1f; b.P = .55f; b.val = .02f; b.edge = .5f; b.tint = [](RGB c) { return mixc(c, hex(0x5f9a94), .35f); }; pass(b, is(mind::J_FALL)); rest(); b = Br(T_ROUND, 1.9f, 54, 1.9f); b.load = 1.1f; b.P = .5f; b.edge = .22f; b.flick = .6f; pass(b, is(mind::J_FALL)); rest(); b = Br(T_ROUND, 1.6f, 60, .7f); b.load = 1.2f; b.P = .5f; b.edge = .4f; b.flick = .6f; b.tint = [](RGB) { return hex(0xffffff); }; pass(b, [&](v2 p) { return id(p) == mind::J_FALL && lum(p) > .88f; }); }
        // bushes on the lip break the edge the water comes over
        rest(); clump({ 764, 346 }, 30, 15, 34, haze, 2.6f, 12, .8f); clump({ 852, 332 }, 34, 18, 40, haze, 2.6f, 12, .8f); clump({ 806, 332 }, 20, 7, 14, haze, 2.0f, 9, .8f); clump({ 756, 500 }, 20, 11, 20, haze, 2.4f, 11, .8f); clump({ 862, 506 }, 20, 11, 20, haze, 2.4f, 11, .8f); rest(); pic("2_fall");
        // water: the reflections go down, then the light goes across
        heaped = .2f; { auto wet = is(mind::J_WATER); Br b(T_FILBERT, 7, 46, 2.4f); b.load = 1; b.val = .02f; b.edge = .5f; b.way = [](v2, float) { return 1.5708f; }; pass(b, wet); b.way = 0; b.mm = 5; b.len = 60; b.miss = .08f; pass(b, wet); rest(); heaped = .45f; b = Br(T_FILBERT, 3.6f, 46, 1.5f); b.load = 1; b.P = .45f; b.val = .06f; b.hue = .02f; b.edge = .35f; b.flick = .6f; pass(b, wet); rest(); heaped = 1; b = Br(T_KNIFE, 3, 40, .55f); b.load = .9f; b.P = .35f; b.edge = .3f; b.tint = [](RGB c) { return mixc(c, hex(0xfffce6), .65f); }; pass(b, [&](v2 p) { return id(p) == mind::J_WATER && lum(p) > .52f; }); }
        rest(); heaped = .6f; for (int i = 0; i < 44; i++) { set(vary(i % 3 ? hex(0xf6fbf2) : hex(0xc4e0d8), .02f, 0), T_FILBERT, rnd(1.6f, 2.8f), 1); const v2 p = { 805 + gauss3() * 66, 664 + rnd(-10, 10) }; const float w = (p.x - 805) * .12f; s({ p, p + v2{ w + rnd(-5, 5), rnd(-13, -5) } }, .45f, .5f); }
        // banks and rocks
        heaped = .25f; { auto land = is(mind::J_BANK); Br b(T_FILBERT, 9, 44, 2.4f); b.load = 1; b.val = .02f; b.edge = .6f; h.taper = 0; pass(b, land); rest(); b.mm = 7; b.len = 36; b.cover = 2.0f; b.val = .035f; pass(b, land); h.taper = .75f; rest(); } heaped = .55f; { Br b(T_FILBERT, 4.5f, 24, 2.6f); b.load = 1; b.P = .5f; b.val = .035f; b.edge = .5f; b.tight = .4f; pass(b, is(mind::J_ROCK)); rest(); b = Br(T_FILBERT, 3.4f, 18, 2.0f); b.load = 1.1f; b.miss = .08f; b.val = .03f; b.edge = .3f; pass(b, is(mind::J_ROCK)); } rest();
        // foam where the stream goes round a rock
        for (auto& r : mind::ROCKS) { for (int i = 0; i < 7; i++) { const float q = rnd(.15f, 2.99f); const v2 c = { r.x + cosf(q) * r.rx * 1.04f, r.y + r.ry * (.55f + .22f * sinf(q)) }; if (id(c + v2{ 0, 8 }) != mind::J_WATER) continue; heaped = 1; set(vary(hex(0xe4f0dc), .04f, .01f), T_FILBERT, rnd(1.6f, 2.8f), 1.2f); s({ c - v2{ rnd(8, 18), 0 }, c + v2{ 0, rnd(0, 3) }, c + v2{ rnd(8, 18), 0 } }, .45f, .5f, 1.3f); } } rest(); pic("3_stream");
        // trees in the middle distance and what grows on them
        heaped = .3f; { auto wood = is(mind::J_TRUNK); Br b(T_FLAT, 4.6f, 60, 2.6f); b.load = 1; b.val = .03f; b.edge = .5f; b.tight = .5f; pass(b, wood); rest(); b = Br(T_KNIFE, 2.8f, 34, 1.6f); b.load = 1; b.P = .45f; b.val = .04f; b.edge = .35f; pass(b, wood); } rest();
        for (int i = 0; i < 22; i++) { const bool left = i & 1; const v2 c = left ? v2{ rnd(330, 590), rnd(40, 330) } : v2{ rnd(960, 1330), rnd(30, 360) }; if (len(v2{ (c.x - 735) / 250, (c.y - 270) / 260 }) < 1) continue; clump(c, rnd(48, 84), rnd(26, 44), 44, haze, 4.0f, 19, .4f); } rest();
        for (int i = 0; i < 30; i++) { const bool left = i & 1; const float x = left ? rnd(300, 640) : rnd(930, 1390), y = 660 + 40 * fabsf(x - 800) / 500 + rnd(-24, 90); if (fabsf(x - mind::jungleStream(y)) < mind::jungleHalf(y) + 46) continue; clump({ x, y }, rnd(40, 70), rnd(24, 38), 40, i % 3 ? mid_ : haze, 4.0f, 19, .5f); }
        for (float x : { 1180.0f, 1330.0f, 380.0f, 1040.0f }) fern({ x, 720 + rnd(0, 30) }, 86, mid_, 2.2f, 7, .25f, 2.9f); rest(); rays(); rest(); pic("4_middle");
        // the canopy overhead: dark against the light, with a few leaves that let it through
        for (int k = 0; k < 2; k++) for (int i = 0; i < 34; i++) { const float x = rnd(0, 1536), open = expf(-powf((x - 720) / 270, 2)), y = rnd(-6, 1) * 8 + (1 - open) * rnd(0, k ? 190.0f : 250.0f) + 14; clump({ x, y }, rnd(56, 96), rnd(28, 48), 40, k ? (x < 735 ? gold : dark) : black, k ? 4.8f : 6, k ? 25 : 28, k ? .7f : .4f, k ? 1.1f : .5f); if (i == 33) { for (int j = 0; j < 10; j++) clump({ j & 1 ? rnd(1470, 1530) : rnd(6, 110), rnd(10, 190) }, 64, 40, 40, k ? dark : black, k ? 4.8f : 6, k ? 25 : 28, k ? .7f : .4f, .8f); rest(); } }
        pic("5_canopy");
        // the giants
        heaped = .35f; { auto big = is(mind::J_BIG); Br b(T_FLAT, 9, 74, 2.8f); b.load = 1; b.val = .02f; b.edge = .8f; b.tight = .5f; pass(b, big); rest(); heaped = .6f; b = Br(T_FILBERT, 5, 60, 2.0f); b.load = 1; b.P = .45f; b.val = .04f; b.edge = .35f; b.tight = .4f; pass(b, big); rest(); b = Br(T_FILBERT, 3.4f, 34, 1.5f); b.load = 1.1f; b.P = .45f; b.val = .04f; b.edge = .25f; b.flick = .5f; pass(b, big); }
        rest(); for (int i = 0; i < 15; i++) { const float y = rnd(120, 900); clump({ 196 + rnd(-85, 60), y }, rnd(18, 34), rnd(14, 24), 20, i & 1 ? gold : dark, 3.0f, 14, 1, 1.2f, .7f); } for (int i = 0; i < 7; i++) clump({ 1420 + rnd(-40, 40), rnd(200, 860) }, 24, 18, 18, dark, 3.2f, 15, 1, 1, .7f);
        // a bough across the clearing for the birds, hung with ferns
        { Path c = { { 250, 372 }, { 330, 392 }, { 420, 398 }, { 520, 384 }, { 604, 392 } }; const Path q = mind::curve(c, false, 4); heaped = 1; for (size_t i = 0; i + 2 < q.size(); i += 2) { const float mm = lerpf(5.2f, 1.8f, i / (float)q.size()); set(hex(0x1c201c), T_ROUND, mm, 1.2f); pull({ q[i], q[i + 1], q[i + 2] }, .75f, .1f); } days(3); for (size_t i = 0; i + 1 < q.size(); i++) { const float mm = lerpf(2.6f, 1.0f, i / (float)q.size()); set(vary(i % 3 ? hex(0xb89a5a) : hex(0x86a03c), .05f), T_FILBERT, mm, 1.2f); pull({ q[i] - v2{ 0, mm * 3 }, q[i + 1] - v2{ 0, mm * 3 } }, .5f, .4f); } }
        fern({ 292, 378 }, 74, gold, 2.0f, 7, .1f, 3.0f); clump({ 556, 400 }, 34, 16, 26, gold, 3.0f, 15, 1, 1.3f, .7f);
        // lianas
        const C ld = hex(0x141c18), ll = hex(0xb8a468); liana({ { 640, -4 }, { 628, 90 }, { 560, 170 }, { 470, 190 }, { 372, 150 }, { 318, 20 } }, 2.0f, ld, ll, 5, &gold); liana({ { 1290, 2 }, { 1240, 190 }, { 1150, 320 }, { 1040, 330 }, { 985, 180 }, { 960, 2 } }, 2.4f, ld, ll, 6, &mid_); liana({ { 300, 2 }, { 322, 300 }, { 306, 560 }, { 340, 800 } }, 1.8f, ld, ll, 6, &gold); liana({ { 1330, 2 }, { 1322, 260 }, { 1350, 520 }, { 1318, 720 } }, 2.6f, ld, ll, 5, &dark); liana({ { 1168, 330 }, { 1172, 440 }, { 1160, 520 } }, 1.3f, ld, ll, 3, &mid_); rest(); pic("6_giants");
        macaw({ 408, 346 }, 1.05f, 1); macaw({ 512, 342 }, .92f, -1); flyer({ 700, 250 }, .85f, 1); flyer({ 640, 296 }, .60f, 1); rest(); pic("7_birds");
        // the undergrowth in front: dark first, so that every leaf after it has something to stand against
        for (int i = 0; i < 46; i++) { const bool left = i & 1; const float x = left ? rnd(0, 520) : rnd(1010, 1536), y = left ? rnd(950, 1140) : rnd(880, 1140); if (fabsf(x - mind::jungleStream(y)) < mind::jungleHalf(y) + 50) continue; clump({ x, y }, rnd(56, 88), rnd(32, 52), 34, black, 6, 30, .4f, .5f, .2f); } rest();
        fern({ 470, 1000 }, 150, mid_, 3.0f, 9, .15f, 2.7f); fern({ 1100, 1010 }, 150, gold, 3.0f, 9, .5f, 2.95f); fern({ 330, 930 }, 120, dark, 2.8f, 8, .3f, 2.8f); fern({ 1240, 900 }, 130, mid_, 2.8f, 8, .3f, 2.8f); rest();
        // palms leaning in from both sides
        frond({ -10, 880 }, { 130, 660 }, { 390, 690 }, 118, cool, 4.0f, .9f); frond({ -10, 960 }, { 210, 800 }, { 470, 880 }, 112, gold, 4.0f, 1); frond({ 1546, 560 }, { 1370, 430 }, { 1130, 560 }, 120, dark, 4.0f, .9f); frond({ 1546, 690 }, { 1330, 580 }, { 1120, 740 }, 116, gold, 4.0f, 1); rest(); pic("8_ferns");
        blade({ 1500, 1160 }, { 1420, 860 }, { 1215, 760 }, 92, cool, -1, 6.5f); blade({ 1470, 1160 }, { 1290, 960 }, { 1050, 985 }, 80, gold, 1, 6.2f); blade({ 1530, 1160 }, { 1530, 900 }, { 1440, 640 }, 84, mid_, -1, 6.4f); blade({ 1540, 1170 }, { 1400, 1050 }, { 1190, 1110 }, 70, cool, 1, 6); rest();
        // the same on the left: broad leaves fanning out of the corner
        blade({ -10, 1090 }, { 70, 900 }, { 235, 800 }, 66, cool, 1, 6.2f); blade({ 60, 1170 }, { 230, 960 }, { 450, 965 }, 74, mid_, -1, 6.4f); blade({ -10, 1150 }, { 130, 960 }, { 300, 935 }, 62, gold, -1, 6); blade({ 40, 1175 }, { 250, 1050 }, { 500, 1115 }, 66, cool, -1, 6.2f); rest(); pic("9_leaves");
        heliconia({ 1262, 770 }, 150, .10f, 6.2f); heliconia({ 1105, 850 }, 112, -.06f, 4.8f); for (int i = 0; i < 9; i++) { const float t = i / 8.0f; orchid({ 238 + 92 * t + rnd(-6, 6), 610 + 78 * t * t + rnd(-9, 9) }, rnd(12, 17), i % 3 ? hex(0xe25aa8) : hex(0xf6b4da), hex(0x9a1a5c)); } for (int i = 0; i < 5; i++) orchid({ 1372 + rnd(-22, 26), 430 + i * 20.0f }, rnd(10, 14), hex(0xf8f0dc), hex(0xe07a28)); morpho({ 905, 838 }, 34, -1.05f);        // the last lights: small, thick, nearly white
        heaped = 1; for (int i = 0; i < 90; i++) { const v2 p = { rnd(560, 1040), rnd(690, 1120) }; if (id(p) != mind::J_WATER || lum(p) < .42f || len(p - v2{ 905, 838 }) < 62) continue; set(hex(0xfffbe6), T_KNIFE, rnd(1.6f, 2.8f), 1.1f); s({ p, p + v2{ rnd(10, 26), rnd(-1.5f, 1.5f) } }, .38f, .4f); } rest();
        // then it hangs for half a year. What is still wet, as a volume: before and after
        { const double wet0 = T.wetLeft(); days(182); const double wet1 = T.wetLeft(); LOG("       wet paint after the last strokes had two weeks: %.0f; half a year later: %.0f", wet0, wet1); T.ok(wet1 < 1, "it is dry all the way through"); }
        paints = OIL; a.mixHow = 0; h.taper = h.steady = 0; heaped = 0; for (int t : { T_FILBERT, T_FLAT }) { a.stiff[t] = TOOL[t].stiff; a.bristles[t] = 0; a.thick[t] = 0; } pic("done"); LOG("       %d strokes from %lld mouse samples, %.0f minutes of mouse work, %d mixes", h.strokes, h.events, h.time / 60, (int)mixes.size());
        show();
    }
    // Light falling through the gap: long pulls of whatever is there already, mixed a little paler, all of them pointing at the sun
    void rays() {
        see(); const v2 sun = { 640, -260 }; const float AN[9] = { .80f, .96f, 1.08f, 1.24f, 1.47f, 1.74f, 1.90f, 2.02f, 2.16f }; heaped = .22f;
        a.redip = false; for (int i = 1; i < 9; i++) { const float wide = .016f + .014f * (i % 3), strong = .34f + .10f * (i % 2); const int n = (int)(wide * 2 * 700 / 17); for (int j = 0; j < n; j++) { const float an = AN[i] + wide * (2 * (j + .5f) / n - 1); const v2 d = { cosf(an), sinf(an) }; for (float r = 420 + rnd(0, 80); r < 1000; r += rnd(74, 104)) { const v2 p = sun + d * r, m = p + d * 45; if (!pl.on(p) || !pl.on(m) || m.y > 610 || id(m) == mind::J_FALL || rnd(0, 1) < .12f) continue; const float fade = strong * mind::ramp(1020, 620, r); const C under = saw(m); set(vary(mixc(under, hex(0xfff8d0), fade), .015f, .01f), T_FLAT, 4.4f, .8f); pull({ p, m, p + d * rnd(80, 104) }, .42f, .5f, 1.4f); } } } a.redip = true;
    }
    float gauss3() { return rnd(-1, 1) * .5f + rnd(-1, 1) * .5f; }
    // The finished painting: flat, on its stretcher from the side, and close up in low light
    void show() {
        const bool rough = g_Z < 1.3f; T.read(); std::vector<float> v; for (int y = 4; y < pl.H - 4; y += 2) for (int x = 4; x < pl.W - 4; x += 2) v.push_back(T.solid(x, y)); std::sort(v.begin(), v.end()); LOG("       half of the paint stands over %.0f um, a tenth over %.0f, the highest %.0f", v[v.size() / 2], v[v.size() * 9 / 10], v.back()); T.ok(v[v.size() * 9 / 10] > 500, "it is impasto");
        const std::string nm = std::string("test_results/") + T.pre() + "rainforest"; a.scene = Scene(); a.scene.l[0].ht = 40; a.exportPng((nm + ".jpg").c_str(), 1); CreateDirectoryA("gallery", 0); const std::string f = rough ? nm + ".ggcanvas" : std::string("gallery/impasto_rainforest.ggcanvas"); T.ok(a.finish(f.c_str(), rough ? .2f : .15f), "saved %s", f.c_str());
        a.bars = Stretcher(); a.scene.l[0].ht = 30; a.freeze(true); T.run(.2); setLens(a.shot, 1); a.shot.rim = 1; a.shot.zoom = .86f; a.shot.turn = -27; a.shot.lift = 8; a.shot.stop = 22; T.ok(a.capture((nm + "_side.jpg").c_str(), 1), "taken from the side");
        a.scene.l[0].ht = 24; const float at[3][3] = { { -.42f, -.40f, 4 }, { .62f, .62f, 3 }, { .06f, .05f, 3.6f } }; for (int k = 0; k < 3; k++) { a.shot = Shot(); setLens(a.shot, 1); a.shot.turn = k == 1 ? 30.0f : -32.0f; a.shot.lift = 12; a.shot.stop = 22; a.shot.zoom = at[k][2]; a.shot.atX = at[k][0]; a.shot.atY = at[k][1]; a.shot.focusX = at[k][0] * .8f; a.shot.focusY = at[k][1] * .8f; T.ok(a.capture((nm + "_close_" + std::to_string(k + 1) + ".jpg").c_str(), 1), "close up %d", k + 1); } a.shotOn = a.still = false;
    }
};

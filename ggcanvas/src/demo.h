// demo.h - a landscape in the wet, layered TV-painter style, made only with the program's own tools: every mark is a brush
// stroke of mixed oil paint. Layers are left to dry in between. Runs with --test=15.
#pragma once
#include "test.h"

struct Demo {
    Test& T; App& a; unsigned rs = 77; Demo(Test& t) : T(t), a(t.a) {}
    typedef std::vector<std::pair<int, float>> Parts; typedef std::vector<v2> Path;
    float rnd(float lo, float hi) { rs = rs * 1664525u + 1013904223u; return lo + (hi - lo) * ((rs >> 8) & 0xffff) / 65535.0f; }
    void go1() { do a.frame(1 / 60.0f, {}, false); while (!a.ops.empty()); }
    void mix(const Parts& m, int tool, float mm, float load = .8f, float thin = .05f) { a.type = OIL; a.thin = thin; a.med = 0; a.load = load; memset(a.parts, 0, sizeof a.parts); for (auto& p : m) a.parts[p.first] += p.second; a.setTool(tool); a.size[tool] = mm; a.reload(true); go1(); }
    // pressure runs from P to P1 along the stroke
    void s(const Path& p, float P = .5f, float P1 = -1) {
        if (P1 < 0) P1 = P; float L = 0, at = 0; for (size_t i = 1; i < p.size(); i++) L += len(p[i] - p[i - 1]); float step = L > 300 ? 14.0f : 5.0f;
        a.strokeBegin(p[0], P, 0); a.st.P = P; go1(); for (size_t i = 1; i < p.size(); i++) { v2 d = p[i] - p[i - 1]; float l = len(d); int k = tmax(1, (int)(l / step)); for (int j = 1; j <= k; j++) { float q = lerpf(P, P1, (at + l * j / k) / tmax(L, 1.0f)); a.strokeMove(p[i - 1] + d * ((float)j / k), q, .02f); } at += l; } a.strokeEnd(P1); go1();
    }
    void dab(v2 p, float P) { s({ p }, P); }
    // patches where the rock stays bare, slanting down the slope
    static float T_noise(float x, float y) { return .5f + .25f * sinf(x * .055f + y * .021f + 1.7f * sinf(y * .017f)) + .25f * sinf(y * .043f - x * .031f + 2 * sinf(x * .019f)); }
    void dry() { T.wait(86400 * 45); }
    static float line(const Path& p, float x) { if (x <= p[0].x) return p[0].y; for (size_t i = 1; i < p.size(); i++) if (x <= p[i].x) return lerpf(p[i - 1].y, p[i].y, (x - p[i - 1].x) / (p[i].x - p[i - 1].x)); return p.back().y; }
    static Parts blend(const Parts& p, const Parts& q, float t) { Parts r; for (auto& e : p) r.push_back({ e.first, e.second * (1 - t) }); for (auto& e : q) r.push_back({ e.first, e.second * t }); return r; }
    // strokes from edge ab to edge dc
    void quad(v2 A, v2 B, v2 C, v2 D, int n, float P, float wob = 0) { for (int i = 0; i < n; i++) { float t = (i + .5f) / n; v2 p = A + (B - A) * t, q = D + (C - D) * t; s({ p + v2{ rnd(-wob, wob), rnd(-wob, wob) }, q + v2{ rnd(-wob, wob), rnd(-wob, wob) } }, P); } }
    // an evergreen: drooping boughs that thin out to their tips, wider towards the ground
    void fir(float x, float base, float h, float wide, const Parts& m, bool lit) {
        float mm = clampv(h * .0085f, 1.3f, 5.5f) * (lit ? .62f : 1); mix(m, T_ROUND, mm, lit ? .45f : 1, lit ? 0 : .12f); if (!lit) { s({ { x, base - h * .5f }, { x, base } }, .5f, .7f); mix(m, T_ROUND, mm * .5f, 1, .12f); s({ { x, base - h * .5f }, { x, base - h * .9f }, { x, base - h } }, 1, .04f); mix(m, T_ROUND, mm, 1, .12f); }
        float gap = mm * (lit ? 3.4f : 2.1f); for (float y = base - h * .945f; y < base; y += gap * rnd(.7f, 1.3f)) {
            float t = (y - base + h) / h, w = wide * (.05f + .95f * powf(t, .9f));
            for (int k = -1; k <= 1; k += 2) { if (lit && rnd(0, 1) > (k < 0 ? .3f : .62f)) continue; float w2 = w * rnd(.55f, 1.15f), in = lit ? rnd(.3f, .75f) : 0, dr = rnd(.28f, .5f), y2 = y + rnd(-4, 4); if (lit) w2 = tmin(w2, w * .92f); if (w2 < 4) continue;
                s({ { x + k * w2 * in, y2 + w2 * in * dr }, { x + k * w2 * (in + 1) * .5f, y2 + w2 * dr * (in + 1) * .55f }, { x + k * w2, y2 + w2 * dr * .92f } }, (lit ? .55f : .85f) * tmin(1.0f, .15f + t * 4), .04f); } }
    }
    void bush(float x, float y, float w, float h, int n, float P) { for (int i = 0; i < n; i++) { float q = rnd(0, 3.1416f), r = sqrtf(rnd(0, 1)); dab({ x + cosf(q) * r * w, y - sinf(q) * r * h }, P * rnd(.7f, 1.2f)); } }
    // light catches the upper right side of each clump of leaves
    void bushLit(float x, float y, float w, float h, int n, float P, float hi) { for (int c = 0; c < 5; c++) { float cx = x + (c - 2) * w * .36f, cy = y - h * (.28f + .34f * (c & 1)) * (1 - .1f * abs(c - 2)); for (int i = 0; i < n / 5; i++) { float q = rnd(-.2f + hi * .3f, 2.6f - hi * .9f), r = rnd(.3f + hi * .4f, 1); dab({ cx + cosf(q) * r * w * .3f, cy - sinf(q) * r * h * .42f }, P * rnd(.5f, 1.3f)); } } }

    void paint() {
        a.vk.setScreen(640, 480); T.fresh(1, 0); a.noUndo = true; double t0 = nowSec(); auto stage = [&](const char* n) { T.png(n); LOG("       %s at %.0f s", n, nowSec() - t0); };
        // ---- sky: blue at the top, warm and pale at the horizon, laid in bands and blended while wet
        const Parts top = { { 0, 10 }, { 12, .85f }, { 10, 1.4f } }, mid = { { 0, 10 }, { 12, .26f }, { 10, .2f } }, low = { { 0, 10 }, { 4, .5f }, { 5, .22f }, { 3, .05f } };
        for (int i = 0; i < 15; i++) { float t = tmin(1.0f, i / 10.5f); mix(t < .6f ? blend(top, mid, t / .6f) : blend(mid, low, (t - .6f) / .4f), T_FLAT, 26, 1); float x0 = i & 1 ? 1690.0f : -150.0f, x1 = i & 1 ? -150.0f : 1690.0f, y = 10 + i * 53.0f; s({ { x0, y }, { x1, y } }, .7f); }
        a.redip = false; for (int j = 0; j < 2; j++) { mix({ { 0, 1 } }, T_MOP, 40, .04f, 0); for (int i = 0; i < 15; i++) { float y = 20 + i * 52.0f; s({ { i & 1 ? 1690.0f : -150.0f, y + 18 }, { 768, y - 16 }, { i & 1 ? -150.0f : 1690.0f, y + 18 } }, .5f); } } a.redip = true; dry();
        // ---- clouds: puffs with a firm, lit top; the underside is scrubbed out to nothing
        struct Puff { float x, y, r; }; auto cloud = [&](const std::vector<Puff>& ps, float x0, float x1, float yb) {
            mix({ { 1, 10 }, { 0, 3 }, { 10, .35f }, { 6, .05f } }, T_SPONGE, 16, .16f, .15f); for (int i = 0; i < 46; i++) { float u = rnd(-1, 1); dab({ (x0 + x1) / 2 + u * (x1 - x0) * .52f, yb + rnd(-20, 20) * (1.2f - fabsf(u)) }, .12f); }
            mix({ { 0, 10 }, { 10, .55f }, { 6, .12f }, { 4, .25f } }, T_SPONGE, 10, .6f); for (auto& p : ps) for (int i = 0; i < (int)(p.r * .9f); i++) { float q = rnd(0, 6.28f), r = sqrtf(rnd(0, 1)) * p.r * .85f; float y = p.y + sinf(q) * r; if (y < yb) dab({ p.x + cosf(q) * r, y }, .35f); }
            mix({ { 0, 10 }, { 4, .1f }, { 5, .016f } }, T_SPONGE, 7, .8f); for (auto& p : ps) for (int i = 0; i < (int)(p.r * 1.1f); i++) { float q = rnd(-.5f, 2.7f), r = rnd(.5f, 1) * p.r; float y = p.y - sinf(q) * r; if (y < yb - 8) dab({ p.x + cosf(q) * r, y }, .38f); }
        };
        cloud({ { 200, 235, 34 }, { 255, 205, 52 }, { 320, 175, 62 }, { 390, 195, 54 }, { 450, 225, 38 }, { 505, 240, 22 } }, 130, 570, 258); cloud({ { 1210, 175, 28 }, { 1262, 150, 46 }, { 1330, 118, 60 }, { 1400, 140, 50 }, { 1462, 165, 34 } }, 1150, 1530, 192); cloud({ { 610, 100, 20 }, { 648, 82, 30 }, { 696, 92, 24 } }, 560, 750, 114); dry(); stage("bob_1_sky");
        // ---- the mountain
        Path ridge = { { 150, 690 }, { 260, 610 }, { 330, 560 }, { 400, 512 }, { 450, 478 }, { 500, 496 }, { 560, 438 }, { 640, 395 }, { 700, 326 }, { 760, 285 }, { 800, 225 }, { 838, 184 }, { 870, 222 }, { 905, 262 }, { 950, 288 }, { 1000, 350 }, { 1050, 372 }, { 1100, 340 }, { 1140, 312 }, { 1180, 352 }, { 1240, 416 }, { 1310, 470 }, { 1370, 530 }, { 1470, 600 }, { 1600, 680 } }, rough;
        for (float x = 150; x < 1600; x += rnd(9, 20)) rough.push_back({ x, line(ridge, x) + rnd(-5, 5) }); for (size_t i : { 4, 6, 8, 11, 14, 18, 20 }) rough.push_back(ridge[i]); std::sort(rough.begin(), rough.end(), [](v2 p, v2 q) { return p.x < q.x; });
        const Parts rock = { { 15, 2.0f }, { 10, 3 }, { 6, .8f }, { 9, 1 }, { 0, 3.0f } };
        mix(rock, T_FLAT, 12, 1); for (float x = 190; x < 1590; x += 30) { float y = tmax(line(ridge, x - 24), line(ridge, x + 24)) + 14; if (y < 660) s({ { x, y }, { x + rnd(-4, 4), 700 } }, .6f); }
        mix(rock, T_ROUND, 3.4f, 1, .1f); for (int k = 0; k < 4; k++) for (size_t i = 0; i + 8 < rough.size(); i += 7) { Path e; for (int j = 0; j <= 8; j++) e.push_back(rough[i + j] + v2{ 0, 7 + k * 11.0f }); s(e, .85f); } dry();
        // snow: broken knife marks down both sides of each spine, white towards the light, violet blue away from it
        const std::vector<Path> SP = { { { 838, 184 }, { 846, 250 }, { 826, 310 }, { 850, 380 }, { 836, 440 }, { 866, 520 }, { 860, 640 } }, { { 1140, 312 }, { 1132, 370 }, { 1150, 430 }, { 1138, 500 }, { 1160, 640 } }, { { 700, 326 }, { 708, 390 }, { 690, 450 }, { 712, 520 }, { 700, 640 } }, { { 450, 478 }, { 442, 530 }, { 458, 580 }, { 450, 640 } }, { { 950, 288 }, { 966, 350 }, { 956, 410 }, { 984, 480 }, { 980, 640 } }, { { 560, 438 }, { 568, 500 }, { 556, 560 }, { 570, 640 } }, { { 1240, 416 }, { 1250, 480 }, { 1240, 540 }, { 1262, 640 } }, { { 1370, 530 }, { 1376, 580 }, { 1370, 640 } }, { { 330, 560 }, { 336, 600 }, { 330, 640 } }, { { 1052, 400 }, { 1046, 470 }, { 1062, 540 }, { 1056, 640 } }, { { 772, 330 }, { 764, 400 }, { 778, 470 }, { 770, 640 } } };
        auto spineX = [](const Path& p, float y) { for (size_t i = 1; i < p.size(); i++) if (y <= p[i].y) return lerpf(p[i - 1].x, p[i].x, clampv((y - p[i - 1].y) / (p[i].y - p[i - 1].y), 0.0f, 1.0f)); return p.back().x; };
        for (int side = 0; side < 2; side++) {
            float sg = side ? 1.0f : -1.0f; if (side) mix({ { 0, 12 }, { 4, .1f }, { 5, .04f } }, T_KNIFE, 5, .75f); else mix({ { 0, 7 }, { 10, 1.9f }, { 6, .28f }, { 15, .1f } }, T_KNIFE, 5, .7f);
            for (auto& p : SP) for (float y = p[0].y + 3; y < 610; y += rnd(6, 10)) for (int k = 0; k < 3; k++) {
                float sx = spineX(p, y), room = 8 + (y - p[0].y) * .42f; for (auto& o : SP) if (&o != &p && y > o[0].y) { float d = (spineX(o, y) - sx) * sg; if (d > 0) room = tmin(room, d * .62f); }
                float u = powf(rnd(0, 1), 1.3f); if (rnd(0, 1) < .12f + u * .85f || room < 3 || T_noise(sx + sg * u * room, y) > .6f) continue; float x = sx + sg * u * room, l = rnd(16, 34) + (y - p[0].y) * .07f; v2 A = { x, y + u * room * .55f }, B = { x + sg * l * rnd(.35f, .75f), A.y + l }; if (A.y < line(ridge, A.x) + 2) continue; if (B.y < line(ridge, B.x) + 6 || B.y > 690) continue; s({ A, B }, side ? .34f : .3f, .15f); }
        }
        dry();
        // haze at the foot: zinc white, thinned, so the rock shows through less and less
        mix({ { 1, 10 }, { 0, 1.2f }, { 10, .16f }, { 7, .03f }, { 4, .1f } }, T_MOP, 22, .5f, .5f); for (int i = 0; i < 2; i++) { float y = 706 + i * 20.0f; s({ { -160, y + rnd(-8, 8) }, { 380, y + rnd(-14, 10) }, { 800, y + rnd(-10, 14) }, { 1200, y + rnd(-14, 10) }, { 1700, y } }, .3f); }
        for (int k = 0; k < 2; k++) { mix({ { 1, 10 }, { 0, 1.2f }, { 10, .16f }, { 7, .03f }, { 4, .1f } }, T_SPONGE, k ? 9 : 14, .22f, .3f); for (int i = 0; i < 260; i++) dab({ rnd(-10, 1546), 690 - 125 * powf(rnd(0, 1), 1.8f) }, rnd(.08f, .25f)); dry(); }
        dry(); stage("bob_2_mountain");
        // ---- hills, two rows of far trees
        mix({ { 0, 6 }, { 13, .35f }, { 10, 1.2f }, { 9, 1.1f } }, T_FILBERT, 4, .8f); for (float x = -5; x < 1545; x += 7) { float h = 36 + 24 * sinf(x * .006f + .6f) + 10 * sinf(x * .021f) + rnd(0, 13); s({ { x, 722 - h }, { x + rnd(-2, 2), 724 } }, .45f); } dry();
        const Parts far_ = { { 0, 3 }, { 13, .5f }, { 10, 1 }, { 9, 2 }, { 4, .8f } }; for (float x = 5; x < 1540; x += rnd(13, 26)) { float side = fabsf(x - 760) / 760; if (rnd(0, 1) < .3f + side) fir(x, 726, 30 + 75 * side + rnd(0, 34), 9 + 13 * side, far_, false); }
        mix(far_, T_FLAT, 3, 1); s({ { -80, 722 }, { 500, 721 }, { 1000, 722 }, { 1620, 721 } }, .6f); dry();
        // ---- water: the sky again, then the mountain and trees pulled straight down, then rubbed level
        for (int i = 0; i < 7; i++) { mix(blend({ { 0, 10 }, { 12, .16f }, { 10, .3f }, { 4, .25f } }, { { 0, 10 }, { 12, .75f }, { 10, 1.5f } }, i / 6.0f), T_FLAT, 24, 1); float y = 787 + i * 52.0f; s({ { i & 1 ? 1690.0f : -150.0f, y }, { i & 1 ? -150.0f : 1690.0f, y } }, .7f); }
        mix({ { 0, 9 }, { 10, 1.5f }, { 6, .22f }, { 15, .25f } }, T_FLAT, 9, .8f); for (float x = 330; x < 1400; x += 19) { float l = (655 - line(ridge, x)) * .55f; if (l > 14) s({ { x, 734 }, { x + rnd(-2, 2), 734 + l * rnd(.8f, 1.05f) } }, .5f, .15f); }
        mix({ { 0, 3 }, { 13, .5f }, { 10, 1 }, { 9, 2 }, { 4, .8f } }, T_FLAT, 7, .8f); for (float x = -5; x < 1546; x += 13) { float side = fabsf(x - 760) / 760; s({ { x, 731 }, { x + rnd(-2, 2), 738 + (22 + 110 * side) * rnd(.5f, 1) } }, .5f, .15f); }
        a.redip = false; mix({ { 0, 1 } }, T_MOP, 20, .03f, 0); for (int i = 0; i < 7; i++) s({ { i & 1 ? 1690.0f : -150.0f, 792 + i * 34.0f }, { i & 1 ? -150.0f : 1690.0f, 792 + i * 34.0f } }, .3f); a.redip = true; dry();
        mix({ { 0, 10 }, { 12, .1f } }, T_RIGGER, 1.1f, .9f, .25f); for (int i = 0; i < 46; i++) { float u = powf(rnd(0, 1), 1.6f), y = 735 + u * 250, x = rnd(330, 940), l = rnd(20, 70) * (1 + u); s({ { x, y }, { x + l * .5f, y + rnd(-1, 1) }, { x + l, y } }, .35f, .05f); } s({ { -10, 730 }, { 500, 731 }, { 1000, 730 }, { 1120, 731 } }, .4f);
        dry(); stage("bob_3_lake");
        // ---- banks
        Path left = { { -20, 830 }, { 120, 838 }, { 260, 868 }, { 380, 912 }, { 480, 968 }, { 560, 1010 }, { 660, 1036 }, { 760, 1048 }, { 960, 1040 }, { 1100, 1010 } }, right = { { 880, 1060 }, { 910, 1000 }, { 950, 955 }, { 1010, 915 }, { 1100, 880 }, { 1230, 862 }, { 1380, 850 }, { 1560, 838 } };
        mix({ { 9, 5 }, { 13, .5f }, { 15, 1 }, { 4, 1 }, { 0, .3f } }, T_FILBERT, 14, 1);
        for (float x = -10; x < 1100; x += 26) for (float y = line(left, x) + 30; y < 1170; y += 62) s({ { x + rnd(-6, 6), y }, { x + 14 + rnd(-6, 6), y + 72 } }, .6f); for (float x = 925; x < 1550; x += 26) for (float y = line(right, x) + 30; y < 1170; y += 62) s({ { x + rnd(-6, 6), y }, { x - 14 + rnd(-6, 6), y + 72 } }, .6f);
        for (int k = 0; k < 3; k++) for (auto* b : { &left, &right }) { Path e; for (v2 p : *b) e.push_back(p + v2{ 0, 12 + k * 18.0f }); mix({ { 9, 5 }, { 13, .5f }, { 15, 1 }, { 4, 1 }, { 0, .3f } }, T_ROUND, 6, 1); s(e, .8f); } dry();
        // firs behind the cabin and on the right
        const Parts fd = { { 15, 1.5f }, { 13, .9f }, { 9, 2.2f }, { 10, .8f }, { 0, .3f } }, fl = { { 13, .6f }, { 3, 1.1f }, { 4, 1.9f }, { 9, .7f }, { 0, 1.6f }, { 10, .3f } };
        const float RX[5][4] = { { 1360, 850, 300, 66 }, { 1130, 866, 270, 60 }, { 1075, 892, 185, 44 }, { 1440, 870, 430, 92 }, { 1518, 884, 530, 112 } };
        for (auto& f : RX) { fir(f[0], f[1], f[2], f[3], fd, false); fir(f[0], f[1], f[2], f[3] * .7f, fd, false); dry(); fir(f[0], f[1], f[2], f[3], fl, true); } dry();
        // ---- the cabin
        v2 F0 = { 1165, 905 }, F1 = { 1250, 918 }, F2 = { 1250, 812 }, F3 = { 1165, 806 }, S1 = { 1400, 900 }, S2 = { 1400, 806 };
        mix({ { 9, 6 }, { 15, 1 }, { 8, 1.4f }, { 0, 1 } }, T_FLAT, 4, 1); quad(F3, F2, F1, F0, 7, .7f, .6f); quad({ 1207, 752 }, { 1246, 808 }, { 1246, 824 }, { 1207, 824 }, 4, .7f, .6f); quad({ 1207, 752 }, { 1169, 802 }, { 1169, 824 }, { 1207, 824 }, 4, .7f, .6f);
        mix({ { 8, 3 }, { 9, 3 }, { 4, 2.5f }, { 0, 2.6f } }, T_FLAT, 4, 1); quad(F2, F1, S1, S2, 8, .7f, .6f); dry();
        mix({ { 9, 4 }, { 15, 3 } }, T_RIGGER, 1.1f, 1, .2f); for (int i = 1; i < 8; i++) { float t = i / 8.0f; v2 p = F2 + (F1 - F2) * t, q = S2 + (S1 - S2) * t; s({ p, q }, .5f); } for (int i = 1; i < 6; i++) { float x = 1165 + 85 * i / 6.0f; s({ { x, 795.0f }, { x, 908 } }, .4f); }
        mix({ { 15, 4 }, { 9, 2 }, { 10, 1 } }, T_FLAT, 4, 1); quad({ 1190, 838 }, { 1224, 840 }, { 1224, 912 }, { 1190, 908 }, 3, .7f); quad({ 1300, 836 }, { 1344, 834 }, { 1344, 866 }, { 1300, 869 }, 3, .7f); dry();
        mix({ { 2, 5 }, { 0, 4 }, { 5, .5f } }, T_FLAT, 3.2f, .9f); quad({ 1306, 842 }, { 1338, 840 }, { 1338, 861 }, { 1306, 863 }, 3, .6f); dry(); mix({ { 9, 4 }, { 15, 3 } }, T_RIGGER, 1.1f, 1, .2f); s({ { 1322, 836 }, { 1322, 866 } }, .6f); s({ { 1302, 852 }, { 1342, 850 } }, .6f);
        mix({ { 0, 5 }, { 9, 1.8f }, { 10, 1 }, { 8, .5f } }, T_FLAT, 5, 1); quad({ 1203, 738 }, { 1256, 822 }, { 1414, 814 }, { 1366, 734 }, 7, .65f); dry();
        mix({ { 0, 10 }, { 4, .5f } }, T_KNIFE, 4, .7f); quad({ 1212, 744 }, { 1244, 792 }, { 1394, 786 }, { 1360, 740 }, 4, .3f, 2); mix({ { 9, 5 }, { 15, 3 } }, T_RIGGER, 2.2f, 1, .15f); s({ { 1207, 737 }, { 1154, 814 } }, .8f); s({ { 1207, 737 }, { 1258, 824 } }, .8f);
        mix({ { 9, 3 }, { 8, 3 }, { 15, 1.5f }, { 0, 1 } }, T_FLAT, 4, 1); quad({ 1322, 700 }, { 1346, 700 }, { 1346, 752 }, { 1322, 756 }, 2, .7f); dry(); stage("bob_4_cabin");
        // ---- path, grass, bushes
        auto px = [](float t) { return 1208 - 70 * sinf(t * 2.8f) + 30 * t; };
        mix({ { 4, 3 }, { 9, 2 }, { 0, 3.2f }, { 8, .5f } }, T_KNIFE, 5, 1); for (int i = 0; i < 34; i++) { float t = i / 33.0f, y = 920 + 245 * t, w = 13 + 60 * t; s({ { px(t) - w * rnd(.86f, 1.08f), y }, { px(t) + w * rnd(.86f, 1.08f), y + rnd(-2, 2) } }, .6f); } dry();
        mix({ { 0, 8 }, { 4, 1.8f }, { 5, .08f } }, T_KNIFE, 3, .5f); for (int i = 0; i < 26; i++) { float t = rnd(0, 1), w = 12 + 50 * t, x = px(t) + rnd(-.3f, .5f) * w; s({ { x, 922 + 240 * t }, { x + w * rnd(.2f, .5f), 922 + 240 * t + rnd(-1, 1) } }, .25f); } dry();
        const Parts gd = { { 14, 2 }, { 9, 2 }, { 4, 3 }, { 3, .8f }, { 0, .3f } }, gl = { { 3, 3.4f }, { 4, 2.4f }, { 14, 1 }, { 0, 2.6f } };
        auto grass = [&](const Parts& m, float mm, int n, const Path& top_, float x0, float x1, float P, float load) { mix(m, mm < 5 ? T_ROUND : T_FAN, mm, load, .15f); for (int i = 0; i < n; i++) { float x = rnd(x0, x1), y0 = line(top_, x), y = y0 + 8 + powf(rnd(0, 1), .8f) * (1165 - y0), t = clampv((y - 920) / 245, 0.0f, 1.0f); if ((x > 1150 && x < 1410 && y < 925) || (y > 915 && fabsf(x - px(t)) < 26 + 62 * t)) continue; float l = 12 + 30 * (y - 830) / 320; for (int k = 0; k < (mm < 5 ? 3 : 1); k++) s({ { x + k * 5, y }, { x + k * 5 + rnd(-2, 3), y - l * .6f }, { x + k * 6 + rnd(-8, 8), y - l * rnd(.8f, 1.2f) } }, P, .06f); } };
        const Parts gm = { { 14, 2 }, { 9, 1 }, { 4, 3 }, { 3, 2 }, { 0, .9f } };
        grass(gd, 11, 260, left, -5, 1060, .6f, 1); grass(gd, 11, 240, right, 910, 1540, .6f, 1); dry(); grass(gm, 2.2f, 260, left, -5, 1060, .7f, .8f); grass(gm, 2.2f, 260, right, 910, 1540, .7f, .8f); dry(); grass(gl, 1.7f, 170, left, -5, 1060, .7f, .8f); grass(gl, 1.7f, 180, right, 910, 1540, .7f, .8f); dry();
        struct B { float x, y, w, h; int c; }; const B BS[] = { { 1475, 938, 90, 66, 0 }, { 1105, 925, 50, 42, 1 }, { 1400, 925, 36, 28, 2 }, { 985, 990, 64, 54, 0 }, { 1050, 1050, 74, 62, 2 }, { 1400, 1050, 96, 76, 1 }, { 1520, 1100, 90, 80, 0 }, { 440, 1010, 72, 52, 0 }, { 560, 1085, 92, 68, 2 }, { 760, 1125, 98, 66, 1 }, { 890, 1140, 60, 46, 0 } };
        const Parts L1[3] = { { { 3, 1.6f }, { 4, 2.5f }, { 14, 2.4f }, { 9, .6f }, { 0, .5f } }, { { 5, 2.6f }, { 4, 2.6f }, { 9, .8f }, { 0, .2f } }, { { 2, 1.4f }, { 4, 3.5f }, { 5, .6f }, { 9, .5f } } }, L2[3] = { { { 3, 3 }, { 4, 2 }, { 14, 1.4f }, { 0, 1.8f } }, { { 5, 2 }, { 2, 3 }, { 0, .8f } }, { { 2, 4 }, { 4, 1 }, { 0, 2 }, { 5, .15f } } };
        auto bushes = [&](int from, int to) {
            mix({ { 15, 1.6f }, { 9, 3 }, { 13, .6f }, { 6, .5f }, { 0, .2f } }, T_SPONGE, 6, 1); for (int i = from; i < to; i++) bush(BS[i].x, BS[i].y, BS[i].w, BS[i].h, (int)BS[i].w, .5f); dry();
            for (int c = 0; c < 6; c++) { mix(c < 3 ? L1[c] : L2[c - 3], T_SPONGE, c < 3 ? 3.6f : 2.6f, .7f); for (int i = from; i < to; i++) if (BS[i].c == c % 3) bushLit(BS[i].x, BS[i].y, BS[i].w, BS[i].h, (int)(BS[i].w * 1.3f), .4f, c < 3 ? 0.0f : 1.0f); } dry();
        };
        bushes(0, 7);
        // ---- the big firs on the left, close to us
        const float FX[4][4] = { { 388, 985, 400, 88 }, { 50, 1040, 690, 150 }, { 285, 1030, 610, 128 }, { 165, 1080, 850, 180 } };
        for (auto& f : FX) { fir(f[0], f[1], f[2], f[3], fd, false); fir(f[0], f[1], f[2], f[3] * .75f, fd, false); dry(); fir(f[0], f[1], f[2], f[3], fl, true); fir(f[0], f[1] - 5, f[2], f[3] * .7f, fl, true); dry(); }
        // their feet in the grass
        const Path foot = { { -10, 1035 }, { 300, 1040 }, { 480, 1010 } }; grass(gd, 10, 110, foot, -5, 480, .6f, 1); dry(); grass(gm, 2.2f, 130, foot, -5, 480, .7f, .8f); dry(); grass(gl, 1.7f, 80, foot, -5, 480, .7f, .8f); dry(); bushes(7, 11);
        mix({ { 5, 5 }, { 0, .4f } }, T_RIGGER, 1.6f, 1, .2f); for (int i = 0; i < 2; i++) { float x = 1450 + i * 26.0f, y = 1120; Path g; for (int k = 0; k <= 12; k++) { float q = k * .5236f; g.push_back({ x + 8 * cosf(q), y - 8 * sinf(q) }); } s(g, .7f); s({ { x + 8, y - 8 }, { x + 8, y + 12 }, { x + 1, y + 18 }, { x - 7, y + 14 } }, .7f); }
        dry(); a.lightHt = 50; stage("bob"); CreateDirectoryA("paintings", 0); a.save(g_Z > 1.5f ? "paintings/happy_little_trees_fine.ggcanvas" : "paintings/happy_little_trees.ggcanvas"); a.noUndo = false;
    }
};

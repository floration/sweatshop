// study.h - a portrait drawing on paper with charcoal, pencils, a finger and two erasers, all of it strokes made with mouse motion. It
// shows what those tools can do, and what the wear page does to a drawing. Runs with "only 44" in obj\autotest.
#pragma once
#include "masters.h"

struct Study : Masters {
    using Masters::Masters; std::vector<float> goal; // how bright every spot is meant to be, linear
    float want(v2 p) const { return goal[pl.at(p)]; }
    // brightness on the paper now, over a few units
    std::vector<float> now_; void look() { see(); std::vector<float> l((size_t)pl.W * pl.H), m(l.size()); for (int y = 0; y < pl.H; y++) for (int x = 0; x < pl.W; x++) { const float* q = &seen[((size_t)y * UW + x) * 4]; l[(size_t)y * pl.W + x] = .2126f * q[0] + .7152f * q[1] + .0722f * q[2]; } now_ = l; const int R = 2; for (int k = 0; k < 2; k++) { for (int y = 0; y < pl.H; y++) for (int x = 0; x < pl.W; x++) { float s = 0; for (int i = -R; i <= R; i++) s += k ? m[(size_t)clampv(y + i, 0, pl.H - 1) * pl.W + x] : l[(size_t)y * pl.W + clampv(x + i, 0, pl.W - 1)]; (k ? now_ : m)[(size_t)y * pl.W + x] = s / (2 * R + 1); } } }
    // how much darker it still has to get, as the eye counts
    float lack(v2 p) const { if (!pl.on(p)) return 0; return mind::toG(now_[pl.at(p)]) - mind::toG(want(p)); }
    // Hatching wherever it is still too pale. Every stroke stops where the tone is reached. slant < 0: along the form
    int shade(int tool, int opt, float mm, float len_, float P, int tries, float least, float slant) {
        look(); a.setTool(tool); a.size[tool] = mm; a.opt[tool] = opt; int n = 0; std::vector<std::pair<float, Path>> all; const float ds = tmax(3.0f, len_ / 9);
        for (int i = 0; i < tries; i++) {
            const v2 c = { rnd(3, pl.W - 3.0f), rnd(3, pl.H - 3.0f) }; const float e = lack(c); if (e < least || rnd(0, .35f) > e || (slant < 0) == (id(c) == mind::BACK)) continue; const float an0 = slant < 0 ? 0 : slant + rnd(-.10f, .10f); Path half[2]; const float L = len_ * rnd(.6f, 1.3f), sag = rnd(-.004f, .004f);
            for (int k = 0; k < 2; k++) { v2 p = c, last = {}; for (float l = 0; l < L / 2; l += ds) { const float an = slant < 0 ? pl.dir[pl.at(p)] : an0 + sag * l * (k ? -1 : 1); v2 d = { cosf(an), sinf(an) }; if (l == 0 ? k == 1 : d.x * last.x + d.y * last.y < 0) d = d * -1.0f; last = d; const v2 q = p + d * ds, m = v2{ -d.y, d.x } * (mm * 1.8f); if (!pl.on(q) || id(q) != id(c) || lack(q) < least * .4f || lack(q + m) < 0 || lack(q - m) < 0 || (mm > 1.5f && (id(q + m) != id(c) || id(q - m) != id(c)))) break; p = q; half[k].push_back(p); } }
            Path p(half[1].rbegin(), half[1].rend()); p.push_back(c); p.insert(p.end(), half[0].begin(), half[0].end()); if (p.size() < 3) { if (len_ > 14) continue; p = { c - v2{ 2, 2 }, c + v2{ 2, 2 } }; } all.push_back({ rnd(0, 1), p }); const float dark = clampv(P * (.55f + 1.6f * e) * rnd(.8f, 1.15f), .06f, 1.0f); s(p, dark, .45f, 1.6f); if (++n % 400 == 0) look(); }
        T.settle(); LOG("       %s %.1f mm: %d strokes, %.0f s", TOOL[tool].name, mm, n, nowSec() - t0); return n;
    }
    // Lines along everything that ends sharply, pressed harder on the dark side
    void outline(int opt, float mm, float P, float least, float off) {
        const int W = pl.W, H = pl.H; std::vector<float> e((size_t)W * H, 0); std::vector<v2> g(e.size()); auto G = [&](int x, int y) { return mind::toG(goal[(size_t)clampv(y, 0, H - 1) * W + clampv(x, 0, W - 1)]); };
        parFor(H, [&](int y) { for (int x = 0; x < W; x++) { v2 d = { 0, 0 }; for (int k = -2; k <= 2; k++) { const float w = 3.0f - abs(k); d.x += w * (G(x + 2, y + k) - G(x - 2, y + k)); d.y += w * (G(x + k, y + 2) - G(x + k, y - 2)); } g[(size_t)y * W + x] = d; e[(size_t)y * W + x] = len(d) / 9; } });
        std::vector<std::pair<float, v2>> q; for (int y = 6; y < H - 6; y += 2) for (int x = 6; x < W - 6; x += 2) if (e[(size_t)y * W + x] > least) q.push_back({ e[(size_t)y * W + x], { (float)x, (float)y } }); std::sort(q.begin(), q.end(), [](auto& p, auto& r) { return p.first > r.first; });
        std::vector<u8> used(e.size(), 0); auto at = [&](v2 p) { return (size_t)clampv((int)p.y, 0, H - 1) * W + clampv((int)p.x, 0, W - 1); }; a.setTool(T_PENCIL); a.size[T_PENCIL] = mm; a.opt[T_PENCIL] = opt; int n = 0;
        for (auto& c : q) {
            if (used[at(c.second)]) continue; Path half[2]; for (int k = 0; k < 2; k++) { v2 p = c.second, last = {}; for (int i = 0; i < 26; i++) { v2 d = g[at(p)]; const float l = len(d); if (l < 1e-4f) break; d = v2{ -d.y, d.x } * (1 / l); if (i == 0 ? k == 1 : d.x * last.x + d.y * last.y < 0) d = d * -1.0f; if (i && d.x * last.x + d.y * last.y < .55f) break; last = d; v2 r = p + d * 4, m = { -d.y, d.x }, b = r; for (int j = -2; j <= 2; j++) if (e[at(r + m * (float)j)] > e[at(b)]) b = r + m * (float)j; if (!pl.on(b) || e[at(b)] < least * .6f || used[at(b)]) break; p = b; half[k].push_back(p); } }
            Path p(half[1].rbegin(), half[1].rend()); p.push_back(c.second); p.insert(p.end(), half[0].begin(), half[0].end()); for (v2 r : p) for (int j = -4; j <= 4; j++) for (int i = -4; i <= 4; i++) used[at(r + v2{ (float)i, (float)j })] = 1; if (p.size() < 6) continue; for (int k = 0; k < 3; k++) { Path r = p; for (size_t i = 1; i + 1 < p.size(); i++) r[i] = (p[i - 1] + p[i] * 2 + p[i + 1]) * .25f; p = r; } { Path r; for (size_t i = 0; i < p.size(); i += 3) r.push_back(p[i]); r.push_back(p.back()); p = r; } const v2 o = { rnd(-1, 1) * off, rnd(-1, 1) * off }; for (v2& r : p) r = r + o; s(p, clampv(P * (.6f + 4 * c.first), .08f, 1.0f), .5f, 1.3f); n++; }
        T.settle(); LOG("       outlines: %d", n);
    }
    void draw() {
        LOG("-- a charcoal study"); a.testing = true; no = 2; t0 = nowSec(); T.ui.W = 1600; T.ui.H = 900; T.ui.s = 1; a.vk.setScreen(1600, 900); h.rs = 5150; rs = 4242; mind::leonardo(pl); T.fresh(6, 2); a.hand = 1; const mind::Sitter S = mind::lady();
        // What is meant: the sitter in grays, the ledge only hinted at, and a loose dark behind the lit side
        goal.assign((size_t)pl.W * pl.H, 1); parFor(pl.H, [&](int y) { for (int x = 0; x < pl.W; x++) { const size_t k = (size_t)y * pl.W + x; const v2 p = { (float)x, (float)y }; const int i = pl.id[k]; const float g = mind::lumG(pl.c[k]); float v; using mind::ramp;
            if (i == mind::BACK) { const float r = len(v2{ (p.x - 250) / 300, (p.y - 470) / 420 }); v = .95f - .36f * ramp(1.0f, .25f, r) - .20f * ramp(330, 130, len(v2{ p.x - 700, (p.y - 640) * .7f })); } else { v = .12f + .83f * powf(clampv(g * 1.12f, 0.0f, 1.0f), .85f); if (i == mind::LEDGE) v = .96f; if (i == mind::LOCKS) v = clampv(.40f + 1.9f * (v - .42f), .10f, .80f); v = lerpf(v, .95f, ramp(840, 1060, p.y + .15f * fabsf(p.x - 432)) * (i == mind::FRUIT || i == mind::LEAF ? .15f : .8f)); }
            goal[k] = mind::toLin(v); } });
        a.setTool(T_PENCIL); a.size[T_PENCIL] = 1; a.opt[T_PENCIL] = 0; auto ring = [&](v2 c, float rx, float ry, float t) { Path p; for (int i = 0; i < 27; i++) { const float w = t + i * .27f; p.push_back(c + v2{ cosf(w) * rx, sinf(w) * ry } * (1 + .012f * (i - 13) / 13)); } s(p, .42f, .3f, 1.6f); };
        // finding the pose: loops and axes that stay visible
        ring({ 432, 345 }, 158, 212, 2); ring({ 428, 350 }, 164, 205, 4); s({ { 398, 110 }, { 380, 350 }, { 392, 590 } }, .42f, .4f, 1.6f); s({ { 262, 392 }, { 420, 408 }, { 602, 396 } }, .4f, .4f, 1.6f); s({ { 280, 520 }, { 420, 528 }, { 580, 512 } }, .3f, .4f, 1.6f); s({ { 120, 900 }, { 260, 760 }, { 420, 715 }, { 640, 740 }, { 790, 900 } }, .42f, .4f, 1.6f); s({ { 60, 1052 }, { 420, 1046 }, { 810, 1050 } }, .42f, .3f, 1.4f);
        outline(1, 1.0f, .45f, .030f, 3); outline(1, 1.0f, .42f, .035f, .6f); T.png("120_study_lines");
        for (int k = 0; k < 3; k++) shade(T_CHARCOAL, 0, 3.4f - .5f * k, 120, .34f, 2600, .07f, 2.25f + .12f * k); shade(T_CHARCOAL, 0, 5, 70, .34f, 9000, .10f, -1); shade(T_CHARCOAL, 0, 3, 40, .34f, 12000, .10f, -1); { a.setTool(T_FINGER); a.size[T_FINGER] = 9; for (int i = 0; i < 420; i++) { const v2 c = { rnd(200, 680), rnd(150, 900) }; const int k = id(c); if (k == mind::BACK || k == mind::EYE || k == mind::LEDGE) continue; const float an = pl.dir[pl.at(c)]; const v2 d = v2{ cosf(an), sinf(an) } * 16.0f; if (id(c + d) != k || id(c - d) != k || fabsf(mind::toG(want(c + d)) - mind::toG(want(c - d))) > .10f) continue; s({ c - d, c, c + d }, .4f, .4f, 1.2f); } } T.png("121_study_tones");
        // the kneaded eraser lightens softly what came out too dark, then pencils of ever finer point close in on the tone
        auto lift = [&](float mm, int tries, float P) { look(); a.setTool(T_RAG); a.opt[T_RAG] = 2; a.size[T_RAG] = mm; int n = 0; for (int i = 0; i < tries; i++) { const v2 c = { rnd(5, pl.W - 5.0f), rnd(5, pl.H - 5.0f) }; if (id(c) == mind::BACK || lack(c) > -.05f) continue; const float an = pl.dir[pl.at(c)]; const v2 d = v2{ cosf(an), sinf(an) } * (mm * 2.5f); if (lack(c + d) > -.03f || lack(c - d) > -.03f) continue; s({ c - d, c, c + d }, P, .3f, 1.2f); if (++n % 300 == 0) look(); } a.opt[T_RAG] = 0; LOG("       %d touches of the eraser", n); }; lift(3, 9000, .5f);
        shade(T_PENCIL, 2, 1.6f, 46, .5f, 40000, .06f, -1); shade(T_CHARCOAL, 1, 1.4f, 26, .30f, 40000, .20f, -1); shade(T_PENCIL, 2, 1.1f, 26, .5f, 80000, .05f, -1); lift(1.6f, 20000, .6f); shade(T_PENCIL, 2, .8f, 15, .55f, 150000, .04f, -1); shade(T_PENCIL, 2, .6f, 9, .6f, 200000, .035f, -1); lift(1, 30000, .7f); outline(2, .6f, .17f, .055f, .2f); T.png("122_study_dark");
        // strands of hair, dark ones drawn and a few light ones taken out again
        for (int i = 0; i < 1000; i++) if (i < 900 ? (a.setTool(T_PENCIL), a.opt[T_PENCIL] = 2, true) : (a.setTool(T_RAG), a.opt[T_RAG] = 1, true)) { v2 p = { rnd(230, 620), rnd(140, 830) }; if (id(p) != mind::LOCKS || (i < 900 ? want(p) > .16f : want(p) < .14f)) continue; Path q = { p }; v2 l = { 0, 1 }; for (int k = 0; k < 6; k++) { const float an = pl.dir[pl.at(q.back())]; v2 d = { cosf(an), sinf(an) }; if (d.x * l.x + d.y * l.y < 0) d = d * -1.0f; l = d; v2 e = q.back() + d * 11; if (id(e) != mind::LOCKS) break; q.push_back(e); } if (q.size() > 3) { a.size[a.tool] = i < 900 ? rnd(.4f, .8f) : rnd(.3f, .5f); s(q, i < 900 ? rnd(.2f, .55f) : .3f, .7f, 1.2f); } }
        a.opt[T_RAG] = 0; T.settle(); T.png("123_study"); a.save("test_results/study.ggcanvas"); worn("test_results/study"); LOG("       done after %.0f s, %d strokes", nowSec() - t0, h.strokes);
    }
    // The same picture clean and after each of the presets
    void worn(const std::string& nm) {
        T.ui.fit(); T.ui.askCapture(); T.ui.build(); Shot& t = a.shot; a.capture((nm + "_clean.jpg").c_str(), 1); for (int k = 1; k < NWORN; k++) { t = Shot(); t.mess = 3; setWear(t, k); char p[200]; snprintf(p, 200, "%s_worn_%d.jpg", nm.c_str(), k); if (k == 5) { setLens(t, 7); t.turn = 9; t.lift = -7; t.zoom = .93f; } a.capture(p, 1); }
        t = Shot(); t.mess = 3; setWear(t, 1); T.ui.wearTab = true; T.ui.m = { 100, 880 }; T.screen("124_study_page"); T.ui.wearTab = false; T.ui.shut = true; T.ui.build();
    }
};

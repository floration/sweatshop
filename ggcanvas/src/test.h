// test.h - developer self-test. Paints known things in a hidden window, measures them against how real paint behaves,
// and leaves pictures in test_results\. Runs only with --test. The groups are independent and run side by side.
#pragma once
#include "ui.h"

struct Test {
    App& a; UI& ui; int fails = 0, n = 0; Test(App& x, UI& u) : a(x), ui(u) {}
    std::vector<std::vector<float>> L;
    void ok(bool c, const char* f, ...) { char b[400]; va_list l; va_start(l, f); vsnprintf(b, sizeof b, f, l); va_end(l); LOG("%s %s", c ? "  ok  " : " FAIL ", b); n++; if (!c) fails++; }
    void run(double sec) { int k = (int)(sec * 60 + .5); for (int i = 0; i < k; i++) a.frame(1 / 60.0f, {}, false); }
    void wait(double sec) { a.skip = sec; a.skipDone = 0; while (a.skip > 0) a.frame(1 / 60.0f, {}, false); run(.1); }
    void settle() { while (!a.ops.empty()) a.frame(1 / 60.0f, {}, false); }
    void fresh(int sup, int shape = 1) { a.ops.clear(); a.newCanvas(sup, shape); a.timeScale = 1; run(.05); }
    void paint(int type, std::initializer_list<int> pig, int tool, float mm, float load = .7f, float thin = -1, float med = 0) {
        a.type = type; a.thin = thin < 0 ? TYPE[type].thin : thin; a.med = med; a.load = load; memset(a.parts, 0, sizeof a.parts); for (int p : pig) a.parts[p] += 1; a.setTool(tool); a.size[tool] = mm; a.reload(true); a.frame(1 / 60.0f, {}, false);
    }
    void stroke(std::initializer_list<v2> p, float P = .6f, float mmps = 120) {
        auto it = p.begin(); v2 q = *it; a.strokeBegin(q, P, g_L.py ? q.y > PALY : q.x > PALX + 50);
        for (++it; it != p.end(); ++it) { v2 d = *it - q; float l = len(d), per = mmps * 5 / 60; int k = tmax(1, (int)(l / per)); for (int i = 1; i <= k; i++) { a.strokeMove(q + d * ((float)i / k), P, 1 / 60.0f); a.frame(1 / 60.0f, {}, false); } q = *it; }
        a.strokeEnd(P); settle();
    }
    // layers are fetched only when something looks at them
    void read() { L.assign(NALL, {}); }
    // Everything is measured per unit of 0.2 mm, averaged over the cells in it, so all grids are held to the same numbers.
    // On grids coarser than a unit, a unit takes the value of the cell it lies in.
    void units(int l, std::vector<float>& o) {
        std::vector<u8> px; std::vector<const u8*> tab; a.vk.readLayer(l, px, tab); const int C = Renderer::CH, CX = a.vk.CX, W = g_L.w, H = g_L.h; const float Z = g_Z; o.assign((size_t)UW * UH * 4, 0); auto spot = [&](int i, int j) { return tab[(size_t)(j / C) * CX + i / C]; };
        parFor(UH, [&](int y) { auto span = [&](int u, int n, int& a, int& b) { if (Z < 1) { a = (int)((u + .5f) * Z); b = a + 1; } else { a = (int)ceilf(u * Z - .5f); b = (int)ceilf((u + 1) * Z - .5f); } b = tmin(b, n); }; int y0, y1; span(y, H, y0, y1); for (int x = 0; x < UW; x++) { int x0, x1; span(x, W, x0, x1); if (x0 >= x1 || y0 >= y1 || !(spot(x0, y0) || spot(x1 - 1, y0) || spot(x0, y1 - 1) || spot(x1 - 1, y1 - 1))) continue; float k = 1.0f / ((x1 - x0) * (y1 - y0)), *q = &o[((size_t)y * UW + x) * 4]; for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) { const u16* h = (const u16*)spot(i, j); if (h) for (int c = 0; c < 4; c++) q[c] += k * halfToFloat(h[((size_t)(j % C) * C + i % C) * 4 + c]); } } });
    }
    void fetch(int l) { if (l >= FTECH ? !a.vk.techOn : l - NLAYER >= a.vk.moreLayers()) { L[l].assign((size_t)UW * UH * 4, 0); return; } units(l, L[l]); }
    // all of a pigment on canvas and palette, on sheets of any size
    static double totalOf(const App::Sheet& s, int l, int c) { const double Z = s.L.z; std::vector<double> t(s.h.size(), 0); parFor((int)s.h.size(), [&](int k) { const u16* p = (const u16*)s.h[k].layer(l); if (p) for (int i = 0; i < Renderer::CH * Renderer::CH; i++) t[k] += halfToFloat(p[i * 4 + c]); }); double v = 0; for (double q : t) v += q; return v / (Z * Z); }
    double total(int l, int c) { App::Sheet s; a.sheetOf(s, false); return totalOf(s, l, c); }
    // the layer that holds a pigment, wet or dry
    static int wetL(int p) { return p < NBASE ? p / 4 : p < 32 ? NLAYER + (p - NBASE) / 4 : NLAYER + p / 4; } static int dryL(int p) { return p < NBASE ? 6 + p / 4 : p < 32 ? NLAYER + p / 4 : NLAYER + 2 + p / 4; }
    double held(int p) { return sum(wetL(p), p & 3) + sum(dryL(p), p & 3); }
    float at(int x, int y, int l, int c) { if (L[l].empty()) fetch(l); return L[l][((size_t)y * UW + x) * 4 + c]; }
    double sum(int l, int c, int x0 = 0, int y0 = 0, int x1 = tmin(UW, (int)(24 * g_B / g_Z)), int y1 = UH) { double s = 0; for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) s += at(x, y, l, c); return s; }
    // average color of a patch, linear light
    std::vector<float> surfU; u32 surfFrame = 0;
    RGB col(int x0, int y0, int x1, int y1) {
        if (surfFrame != a.frameNo || surfU.empty()) { units(NALL + 1, surfU); surfFrame = a.frameNo; } double r = 0, g = 0, b = 0; int k = 0;
        for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++, k++) { const float* h = &surfU[((size_t)y * UW + x) * 4]; r += h[0]; g += h[1]; b += h[2]; }
        return { (float)(r / k), (float)(g / k), (float)(b / k) };
    }
    const char* pre() { static char b[24]; if (a.vk.noSparse) return "dense_"; if (a.vk.capMB) return "cap_"; if (g_Z == 2) return ""; if (g_Z == 1) return "coarse_"; snprintf(b, 24, "%.3gmm_", .2f / g_Z); return b; }
    static float lum(RGB c) { return .2126f * c.r + .7152f * c.g + .0722f * c.b; }
    void png(const char* nm) { char p[200]; snprintf(p, 200, "test_results/%s%s.png", pre(), nm); a.exportPng(p); }
    void shot(const char* nm) { ui.build(); a.frame(1 / 60.0f, ui.v, false); char p[200]; snprintf(p, 200, "test_results/%s%s.png", pre(), nm); a.vk.grab(p, a.vk.scr); }
    void screen(const char* nm) { for (int i = 0; i < 3; i++) { ui.build(); a.frame(1 / 60.0f, ui.v, false); } shot(nm); }
    double brushPig(int i) { run(.05); return a.brushSum[i]; }
    double wetLeft() { read(); double s = 0; for (int c = 0; c < 4; c++) s += sum(4, c); return s; }
    void patch(int type, int pig, int sup, float thin = -1) { fresh(sup); paint(type, { pig }, T_FLAT, 24, 1.0f, thin); for (int i = 0; i < 4; i++) stroke({ { 250, 300 + i * 60.0f }, { 800, 300 + i * 60.0f } }, .5f); run(.3); }

    void swatchOil() {
        fresh(0, 0);
        for (int i = 0; i < 16; i++) { float x = 60 + (i % 8) * 184.0f, y = 40 + (i / 8) * 560.0f; paint(OIL, { i }, T_FLAT, 18, 1.0f); stroke({ { x + 50, y + 20 }, { x + 50, y + 240 } }, .5f); if (i) { paint(OIL, { i, 0, 0, 0, 0, 0, 0, 0, 0 }, T_FLAT, 18, 1.0f); stroke({ { x + 50, y + 280 }, { x + 50, y + 500 } }, .5f); } }
        png("01_oil_masstone_and_tint");
    }
    void swatchWater() { fresh(4, 0); for (int i = 0; i < 16; i++) { float x = 60 + (i % 8) * 184.0f, y = 40 + (i / 8) * 560.0f; paint(WATERCOLOR, { i }, T_MOP, 20, .8f); stroke({ { x + 60, y + 40 }, { x + 60, y + 420 } }, .5f); } wait(1500); png("02_watercolor_chart"); }
    void conserve() {
        LOG("-- conservation");
        fresh(0); paint(OIL, { 10 }, T_FLAT, 16, 1.0f); a.redip = false; double b0 = brushPig(10); stroke({ { 150, 300 }, { 900, 300 }, { 900, 600 }, { 200, 620 } }, .6f); double b1 = brushPig(10); read(); double on = sum(2, 2);
        ok(fabs(b0 - b1 - on) < .02 * b0, "paint leaving the brush lands on the canvas: brush lost %.0f, canvas gained %.0f of %.0f", b0 - b1, on, b0); ok(on > .05 * b0, "a loaded brush gives up paint (%.0f%%)", 100 * on / b0);
        float hh = 0; int k = 0; for (int x = 300; x < 800; x++) for (int y = 285; y < 315; y++) { hh += at(x, y, 4, 2) + at(x, y, 5, 2); k++; } ok(hh / k > 25 && hh / k < 500, "oil stroke is %.0f um thick", hh / k);
        run(3); read(); double on2 = sum(2, 2); ok(fabs(on2 - on) < .01 * on, "resting oil keeps its pigment (%.2f%% drift)", 100 * (on2 / on - 1));
        fresh(4); a.redip = true; paint(WATERCOLOR, { 10 }, T_MOP, 30, 1.0f); stroke({ { 200, 300 }, { 900, 300 } }, .6f); stroke({ { 200, 400 }, { 900, 400 } }, .6f); read(); double w0 = sum(2, 2) + sum(8, 2); run(20); read(); double w1 = sum(2, 2) + sum(8, 2); ok(fabs(w1 - w0) < .01 * w0, "a wash that ran for 20 s keeps its pigment (%.2f%% drift)", 100 * (w1 / w0 - 1));
    }
    RGB two(int p, int q) { fresh(3); paint(OIL, { p }, T_FLAT, 24, 1.2f); for (int i = 0; i < 4; i++) stroke({ { 200, 300 + i * 60.0f }, { 700, 300 + i * 60.0f } }, .5f); paint(OIL, { q }, T_FLAT, 24, .1f); a.redip = false; for (int j = 0; j < 5; j++) for (int i = 0; i < 5; i++) stroke({ { 200, 300 + i * 45.0f }, { 700, 300 + i * 45.0f } }, .7f); a.redip = true; return col(350, 340, 550, 440); }
    void mixing() {
        LOG("-- mixing");
        RGB g = two(3, 12); png("16_yellow_blue_worked"); ok(g.g > g.r * 1.3f && g.g > g.b * 1.3f && g.g > .01f, "hansa yellow worked with a little phthalo blue goes green (%.3f %.3f %.3f)", g.r, g.g, g.b); RGB m = two(5, 13); ok(lum(m) < .1f && m.r < .3f, "cadmium red + phthalo green goes dark and dull (%.3f %.3f %.3f)", m.r, m.g, m.b);
        float um[NPIG] = {}; um[12] = 1; RGB pb = paintColor(um, 1.48f, .9f); um[12] = 0; um[10] = 1; RGB ub = paintColor(um, 1.48f, .9f); ok(lum(pb) < lum(ub), "a micron of phthalo stains harder than a micron of ultramarine (%.2f vs %.2f)", lum(pb), lum(ub)); um[10] = 0; um[0] = 25; RGB tw = paintColor(um, 1.48f, .02f); um[0] = 0; um[1] = 25; RGB zw = paintColor(um, 1.48f, .02f); ok(lum(tw) > lum(zw) * 1.3f, "titanium white covers black better than zinc (%.2f vs %.2f)", lum(tw), lum(zw));
    }
    void oilTime() {
        LOG("-- oil drying");
        patch(OIL, 10, 0); wait(3600); ok(wetLeft() > 1000, "oil is still open after an hour"); wait(86400); ok(wetLeft() > 1000, "oil is still open after a day"); wait(86400 * 20); ok(wetLeft() < 100, "oil is dry after three weeks");
        auto days = [&](int pig) { patch(OIL, pig, 0); double w = wetLeft(); for (int d = 1; d < 40; d++) { wait(86400); if (wetLeft() < w * .3) return d; } return 40; }; int du = days(9), db = days(15); ok(du < db, "burnt umber dries before ivory black (%d days, %d days)", du, db);
    }
    void waterTime() {
        LOG("-- water-based drying");
        patch(ACRYLIC, 7, 0); RGB aw = col(400, 340, 600, 440); wait(2400); double al = wetLeft(); RGB ad = col(400, 340, 600, 440); ok(al < 100, "acrylic is dry in 40 minutes"); ok(lum(ad) < lum(aw), "acrylic dries darker (%.4f to %.4f)", lum(aw), lum(ad));
        auto relift = [&](int type) { patch(type, 10, 4, .6f); wait(3600); paint(type, {}, T_FLAT, 24, 1.0f, .95f); for (int i = 0; i < 4; i++) stroke({ { 250, 320 + i * 40.0f }, { 800, 320 + i * 40.0f } }, .8f); read(); return sum(2, 2); };
        double lw = relift(WATERCOLOR), la = relift(ACRYLIC); ok(lw > 200 && la < lw * .05, "water lifts dry watercolor, not dry acrylic (%.0f, %.0f)", lw, la);
        patch(GOUACHE, 9, 4); RGB gw = col(400, 340, 600, 440); wait(3600); RGB gd = col(400, 340, 600, 440); ok(lum(gd) > lum(gw), "dark gouache dries lighter (%.4f to %.4f)", lum(gw), lum(gd));
    }
    void rim() {
        LOG("-- wash edges"); fresh(6); paint(WATERCOLOR, { 12 }, T_MOP, 34, 1.2f); for (int i = 0; i < 5; i++) stroke({ { 300, 300 + i * 70.0f }, { 800, 300 + i * 70.0f } }, .6f); run(4); a.timeScale = 20; run(45); a.timeScale = 1; wait(1500); read();
        std::vector<float> row(UW, 0); for (int x = 100; x < 1100; x++) for (int y = 380; y < 480; y++) row[x] += (at(x, y, 9, 0) + at(x, y, 3, 0)) / 100; int e = 100; while (e < 1000 && row[e] < .02f) e++; float edge = 0, mid = 0; for (int x = e; x < e + 22; x++) edge = tmax(edge, (row[x] + row[x + 1] + row[x + 2]) / 3); for (int x = 480; x < 620; x++) mid += row[x] / 140; ok(edge > mid * 1.2f, "a drying wash gathers pigment at its rim (rim %.2f um, middle %.2f um)", edge, mid); png("03_wash_edges");
    }
    double grain(int pig) { fresh(5); paint(WATERCOLOR, { pig }, T_MOP, 34, 1.2f); for (int i = 0; i < 5; i++) stroke({ { 300, 300 + i * 70.0f }, { 800, 300 + i * 70.0f } }, .6f); run(15); wait(2400); read(); double s = 0, s2 = 0; int c = 0; for (int y = 380; y < 520; y++) for (int x = 420; x < 680; x++, c++) { double v = at(x, y, 6 + pig / 4, pig & 3); s += v; s2 += v * v; } s /= c; return sqrt(tmax(0.0, s2 / c - s * s)) / (s + 1e-6); }
    void grains() { LOG("-- granulation"); double gu = grain(10); png("04_granulation_ultramarine"); double gp = grain(12); png("05_staining_phthalo"); ok(gu > gp * 1.25, "ultramarine granulates on rough paper, phthalo lies even (%.2f vs %.2f)", gu, gp); }
    void runs() {
        LOG("-- running, feathering, beading");
        auto drip = [&](int type, float th) { fresh(0); paint(type, { 5 }, T_MOP, 30, 1.6f, th); a.tilt = 85; for (int i = 0; i < 3; i++) stroke({ { 250, 250 + i * 25.0f }, { 850, 250 + i * 25.0f } }, .9f); run(6); read(); int lo = 0; for (int y = 0; y < 1150; y++) for (int x = 200; x < 900; x++) if (at(x, y, 1, 1) + at(x, y, 7, 1) > .05f) lo = y; return lo; };
        int d1 = drip(ACRYLIC, .85f); png("06_drips"); int d0 = drip(OIL, 0); ok(d1 > d0 + 60, "thin acrylic runs down an upright canvas, tube oil stays put (to row %d vs %d)", d1, d0); a.tilt = 0;
        auto spread = [&](int sup) { fresh(sup); paint(INK, { 15 }, T_ROUND, 5, 1.0f); stroke({ { 300, 400 }, { 700, 400 } }, .7f, 60); run(20); int c = 0; RGB bare = col(500, 150, 540, 170); for (int y = 200; y < 600; y += 2) if (lum(col(500, y, 540, y + 2)) < lum(bare) * .75f) c += 2; return c; };
        int sx = spread(7); png("07_ink_on_xuan"); int sh = spread(6); ok(sx > sh * 1.25, "ink feathers on xuan, stays crisp on hot press (%d vs %d cells)", sx, sh);
        fresh(3); paint(OIL, { 0 }, T_FLAT, 40, 1.0f, 0, 1.0f); for (int i = 0; i < 5; i++) stroke({ { 200, 250 + i * 110.0f }, { 950, 250 + i * 110.0f } }, .6f); wait(86400 * 40); paint(WATERCOLOR, { 12 }, T_MOP, 30, 1.0f); for (int i = 0; i < 5; i++) stroke({ { 300, 300 + i * 80.0f }, { 850, 300 + i * 80.0f } }, .6f); run(12); read(); int bare = 0, wetc = 0; for (int y = 300; y < 620; y++) for (int x = 330; x < 820; x++) { float h = at(x, y, 4, 0); if (h > 60) wetc++; else if (h < 15) bare++; }
        double fr = bare / (490.0 * 320); png("08_water_beads_on_oil"); ok(fr > .15 && wetc > 1000, "watercolor beads on dry oil (%.0f%% left bare)", fr * 100);
    }
    // looks at the first part of the stroke, before the brush runs out
    float cover(int sup, float P) { fresh(sup); paint(OIL, { 15 }, T_FLAT, 24, .25f); a.redip = false; stroke({ { 250, 400 }, { 850, 400 } }, P); a.redip = true; read(); int c = 0, k2 = 0; for (int y = 380; y < 420; y++) for (int x = 290; x < 450; x++, k2++) if (at(x, y, 3, 3) > 1) c++; return (float)c / k2; }
    void surface() {
        LOG("-- surface"); float cd = cover(5, .12f); png("17_dry_brush_rough"); float cs = cover(3, .12f), ch = cover(5, .9f); ok(cs > cd + .1f, "a light dry brush skips on rough paper, covers a smooth panel (%.0f%% vs %.0f%%)", cd * 100, cs * 100); ok(ch > cd + .15f, "pressing harder fills the pits (%.0f%% to %.0f%%)", cd * 100, ch * 100);
        fresh(0); paint(OIL, { 5 }, T_FLAT, 40, 1.0f, 0, 3.0f); for (int i = 0; i < 5; i++) stroke({ { 200, 250 + i * 110.0f }, { 950, 250 + i * 110.0f } }, .6f); wait(86400 * 60); paint(OIL, { 0 }, T_FLAT, 40, 1.2f); for (int i = 0; i < 5; i++) stroke({ { 200, 250 + i * 110.0f }, { 950, 250 + i * 110.0f } }, .6f); RGB w = col(400, 400, 700, 600); wait(86400 * 60); png("09_lean_over_fat"); RGB c = col(400, 400, 700, 600); ok(lum(c) < lum(w) * .99f, "lean paint over fat paint cracks open (%.3f to %.3f)", lum(w), lum(c));
    }
    void files() {
        LOG("-- files");
        fresh(0); paint(OIL, { 5 }, T_FLAT, 20); stroke({ { 200, 300 }, { 700, 300 } }); stroke({ { 200, 500 }, { 700, 500 } }); run(.1); read(); double s3 = sum(1, 1);
        const char* tp = a.vk.noSparse ? "test_results/td.ggcanvas" : g_Z == 1 ? "test_results/t1.ggcanvas" : "test_results/t.ggcanvas"; double c0 = nowSec(); bool sv = a.save(tp); double c1 = nowSec(); fresh(2, 2); double c2 = nowSec(); bool op = a.open(tp); LOG("       saving takes %.1f s, opening %.1f s", c1 - c0, nowSec() - c2); read(); ok(sv && op && fabs(sum(1, 1) - s3) < 1e-6 * s3 && a.support == 0, "a saved painting opens exactly as it was, still wet"); ok(!a.open("test_results/ggcanvas.log"), "a file that is not a painting is refused");
        // the other grid: take the layers over there and back, and see that the paint is all still there
        { App::Sheet s0; a.sheetOf(s0, false); auto over = [&](const App::Sheet& s, const Lay& to) { App::Sheet o; o.L = to; o.h.resize((size_t)o.cx() * o.cy()); parFor((int)o.h.size(), [&](int k) { App::recast(s, to, a.shapeId, k, o.h[k]); }); return o; };
        const App::Sheet s1 = over(s0, g_B == 64 ? a.vk.layFor(2, 128) : a.vk.layFor(1, 64)), s2 = over(s1, s0.L); const double in = totalOf(s0, 1, 1), there = totalOf(s1, 1, 1), out = totalOf(s2, 1, 1); ok(fabs(there - in) < .003 * in && fabs(out - in) < .003 * in, "a painting keeps its paint when it moves between the coarse and the fine grid (%.0f, %.0f, %.0f)", in, there, out); }
        // the same with the slider: the whole program moves over, there and back, with the wet painting on the easel
        const float home = g_Z; if (home == 2) { std::string got; bool good = true; double was = sum(1, 1); for (float mm : { .05f, .3f, .15f, .1f }) { float z = .2f / mm; if (!a.sameSheet(z)) continue; c0 = nowSec(); good = a.setGrid(z, a.vk.blockFor(z), true) && good; c1 = nowSec(); a.frame(1 / 60.0f, {}, false); read(); double sheet = g_B / g_Z / 64, v = sum(1, 1) / (sheet * sheet); /* 0.3 mm cells do not divide the sheet evenly, so it comes out 2% smaller */ good = good && fabs(v - was) < .012 * was && a.support == 0; char b[80]; snprintf(b, 80, " %.3g mm %.0f (%.1f s)", mm, v, c1 - c0); got += b; } ok(good && g_Z == home, "changing the resolution keeps the painting: %.0f,%s", was, got.c_str()); stroke({ { 200, 700 }, { 700, 700 } }); run(.1); read(); double u = sum(1, 1); ok(u > was * 1.2, "and painting still works afterwards (%.0f)", u); }
        const char* old = "paintings/happy_little_trees.ggcanvas"; if (FILE* f = fopen(old, "rb")) { fclose(f); c0 = nowSec(); bool got = a.open(old); LOG("       opened in %.1f s", nowSec() - c0); ok(got, "a painting saved by the earlier version opens"); run(.1); png("23_old_painting"); }
    }
    // A few square centimetres seen from very close: weave, bristle marks, hairlines, a knife edge
    void detail() {
        LOG("-- detail"); fresh(0, 0); paint(OIL, { 10 }, T_FLAT, 14, .9f); stroke({ { 380, 330 }, { 600, 330 } }, .5f); paint(OIL, { 4, 4, 5 }, T_FLAT, 14, .10f); stroke({ { 380, 395 }, { 600, 395 } }, .25f); wait(86400 * 40);
        paint(OIL, { 0 }, T_RIGGER, 1, 1, .2f); for (int i = 0; i < 5; i++) stroke({ { 410 + i * 9.0f, 300 }, { 440 + i * 9.0f, 420 } }, .15f + .12f * i); paint(OIL, { 0, 0, 2 }, T_KNIFE, 8, .9f); stroke({ { 535, 300 }, { 545, 370 } }, .5f); paint(OIL, { 5 }, T_ROUND, 3, 1); stroke({ { 500, 300 }, { 505, 360 }, { 480, 425 } }, .4f);
        ui.showBrush = false; ui.m = { 100, 850 }; ui.zoom = 6; ui.pan = { 226 - 402 * 6.0f, -302 * 6.0f }; a.lightHt = 34; shot("22_detail"); a.lightHt = 42; ui.showBrush = true; ui.fit();
        // how much of the paint varies inside one 0.2 mm unit
        if (g_Z == 2) { std::vector<u8> px; a.vk.layerIO(a.vk.canvas, 11, px, false); const u16* h = (const u16*)px.data(); int W = a.vk.canvas.w, n = 0, k = 0; for (int y = 300; y < 360; y++) for (int x = 400; x < 580; x++) { float lo = 1e9f, hi = 0; for (int j = 0; j < 4; j++) { float v = halfToFloat(h[((size_t)(y * 2 + j / 2) * W + x * 2 + j % 2) * 4]); lo = tmin(lo, v); hi = tmax(hi, v); } k++; n += hi - lo > 8; } ok(n > k / 5, "the finer cells carry detail of their own (%d%% of spots 0.2 mm wide are uneven inside)", 100 * n / k); }
    }
    // A small picture made only with the tools, as a look at the whole thing
    void picture() {
        fresh(0, 0); unsigned rs = 7; auto rnd = [&](float lo, float hi) { rs = rs * 1664525u + 1013904223u; return lo + (hi - lo) * ((rs >> 8) & 0xffff) / 65535.0f; };
        paint(OIL, { 0, 0, 0, 0, 0, 0, 11, 4 }, T_FLAT, 34, 1.1f, .1f); for (int i = 0; i < 9; i++) stroke({ { -20, 30 + i * 62.0f }, { 760, 40 + i * 62.0f + rnd(-14, 14) }, { 1560, 30 + i * 62.0f } }, .6f, 300);
        paint(OIL, { 0, 0, 0, 0, 0, 0, 2, 5 }, T_FLAT, 30, 1, .1f); for (int i = 0; i < 4; i++) stroke({ { -20, 430 + i * 40.0f }, { 1560, 440 + i * 38.0f } }, .6f, 300);
        paint(OIL, { 10, 0, 0, 8 }, T_FILBERT, 24, 1); for (int i = 0; i < 26; i++) { float x = i * 62.0f, h = 60 + 90 * sinf(i * .5f) * sinf(i * .23f + 1) + rnd(0, 30); stroke({ { x, 560 - h }, { x + 30, 640 } }, .6f, 200); }
        paint(OIL, { 14, 4, 4, 9 }, T_FLAT, 30, 1); for (int i = 0; i < 9; i++) stroke({ { -20, 640 + i * 62.0f }, { 700, 650 + i * 62.0f + rnd(-20, 20) }, { 1560, 630 + i * 62.0f } }, .6f, 300);
        paint(OIL, { 3, 3, 4, 13 }, T_FAN, 24, 1.2f); for (int i = 0; i < 90; i++) { float x = rnd(0, 1530), y = rnd(740, 1130); stroke({ { x, y }, { x + rnd(-14, 14), y - rnd(40, 90) } }, .5f, 200); }
        paint(OIL, { 9, 10 }, T_ROUND, 8, 1); stroke({ { 1110, 860 }, { 1120, 600 }, { 1090, 380 } }, .9f, 120); stroke({ { 1118, 600 }, { 1210, 440 } }, .5f, 120); stroke({ { 1112, 520 }, { 1020, 400 } }, .5f, 120);
        paint(OIL, { 5, 2 }, T_KNIFE, 11, 1.2f); for (int i = 0; i < 95; i++) { float r = rnd(0, 1), q = rnd(0, 6.28f); float x = 1105 + cosf(q) * 210 * sqrtf(r), y = 330 + sinf(q) * 160 * sqrtf(r); if (i == 34) paint(OIL, { 2, 2, 0 }, T_KNIFE, 11, 1.2f); if (i == 66) paint(OIL, { 6, 8 }, T_KNIFE, 9, 1.0f); stroke({ { x, y }, { x + rnd(-26, 26), y + rnd(14, 30) } }, .5f, 150); }
        png("10_picture"); a.lightHt = 16; png("11_picture_raking_light"); a.lightHt = 42;
        ui.fit(); for (int i = 0; i < 5; i++) { static const int PG[5] = { 0, 2, 5, 10, 13 }; paint(OIL, { PG[i] }, T_TUBE, 9); stroke({ { PALX + 60 + i * 95.0f, 60 }, { PALX + 75 + i * 95.0f, 85 } }, .6f, 60); }
        // drag yellow and blue together with a flat and work them round
        paint(OIL, { 2 }, T_FLAT, 14, .05f); a.wash(true); a.frame(.016f, {}, false); a.redip = false; stroke({ { PALX + 160, 60 }, { PALX + 220, 300 } }, .6f, 200); stroke({ { PALX + 155, 65 }, { PALX + 225, 330 } }, .6f, 200); stroke({ { PALX + 350, 60 }, { PALX + 230, 300 } }, .6f, 200);
        for (int k = 0; k < 4; k++) { a.strokeBegin({ PALX + 270, 330 }, .6f, 1); for (int i = 0; i < 80; i++) { float q = i * .16f, R = 58 - i * .4f; a.strokeMove({ PALX + 212 + cosf(q) * R, 330 + sinf(q) * R }, .6f, 1 / 60.0f); a.frame(1 / 60.0f, {}, false); } a.strokeEnd(.6f); settle(); } a.redip = true;
        paint(OIL, { 5 }, T_FLAT, 16); ui.lastTube = 5; ui.m = { 700, 420 }; screen("12_screen"); ui.help = true; screen("13_help"); ui.help = false; ui.fresh = true; screen("14_new"); ui.fresh = false; a.dampView = true; screen("15_wetness"); a.dampView = false;
    }
    void speed() { fresh(0, 0); paint(OIL, { 5 }, T_FLAT, 34, 1.2f, .8f); for (int i = 0; i < 9; i++) stroke({ { -20, 60 + i * 120.0f }, { 1560, 60 + i * 120.0f } }, .6f, 600); double q0 = nowSec(); run(1); vkDeviceWaitIdle(a.vk.dev); LOG("       whole canvas wet and moving: %.1f ms a frame", (nowSec() - q0) * 1000 / 60);
        std::vector<UiV> none(3); q0 = nowSec(); for (int i = 0; i < 60; i++) a.frame(1 / 60.0f, none, false); vkDeviceWaitIdle(a.vk.dev); LOG("       the same with the picture drawn: %.1f ms a frame", (nowSec() - q0) * 1000 / 60);
        for (int w : { 1, 2, 4, 7 }) { a.without = w; a.wakeAll(); run(.1); vkDeviceWaitIdle(a.vk.dev); q0 = nowSec(); run(.5); vkDeviceWaitIdle(a.vk.dev); LOG("       without %s: %.1f ms", w == 1 ? "flow" : w == 2 ? "drying" : w == 4 ? "colors" : "all three", (nowSec() - q0) * 1000 / 30); } a.without = 0;
        // the same quick drag with the largest brush of hairs and with the knife, which has none, so other load on the card shows in both
        a.testing = false; for (int tool : { T_FLAT, T_KNIFE, T_MOP }) { fresh(0, 0); paint(OIL, { 5 }, tool, 48, 1, .1f); run(.2); a.strokeBegin({ 150, 500 }, .6f, 0); double t0 = nowSec(); for (int i = 1; i <= 120; i++) { a.strokeMove({ 750 - 600 * cosf(i * .06f), 500 + 300 * sinf(i * .12f) }, .6f, 1 / 60.0f); a.frame(1 / 60.0f, {}, false); } vkDeviceWaitIdle(a.vk.dev); LOG("       fast drag, 48 mm %s: %.1f ms a frame, %d steps left waiting", TOOL[tool].name, (nowSec() - t0) * 1000 / 120, (int)a.ops.size()); a.strokeEnd(.6f); a.testing = true; settle(); a.testing = false; }
        a.testing = true; Hairs h; h.make(T_FLAT, 120); std::vector<HairSeg> o(Hairs::MAXN); double c0 = nowSec(); int m = 0; for (int i = 0; i < 4000; i++) m += h.step({ 500 + i * 3.0f, 500 }, 1.57f, .6f, 3, i == 0, .3f, o.data()); LOG("       bending %d hairs: %.1f us a step on the processor", m / 4000, (nowSec() - c0) * 1e6 / 4000); }

    // every brush: a slow stroke, a light one, a dry one, a curl and a dab. Then the head seen up close while it paints.
    float widthAt(int x, int y0, int y1, int pig) { int n = 0; for (int y = y0; y < y1; y++) if (at(x, y, wetL(pig), pig & 3) > .5f) n++; return (float)n; }
    void brushes() {
        LOG("-- hairs"); fresh(1, 0); static const float MM[6] = { 7, 16, 16, 24, 2, 22 };
        for (int t = 0; t < 6; t++) { float y = 100 + t * 180.0f; paint(OIL, { t == 4 ? 15 : 10 }, t, MM[t], .9f, .08f); stroke({ { 60, y }, { 420, y } }, .6f); stroke({ { 480, y }, { 760, y } }, .15f); paint(OIL, { t == 4 ? 15 : 10 }, t, MM[t], .14f, 0); stroke({ { 820, y }, { 1130, y - 20 } }, .4f); paint(OIL, { t == 4 ? 15 : 10 }, t, MM[t], .9f, .08f); a.strokeBegin({ 1210, y }, .5f, 0); for (int i = 1; i <= 60; i++) { float q = i * .11f; a.strokeMove({ 1250 - cosf(q) * 45, y + sinf(q) * 45 }, .5f, 1 / 60.0f); a.frame(1 / 60.0f, {}, false); } a.strokeEnd(.5f); settle(); stroke({ { 1420, y } }, .7f); }
        png("18_brushes");
        fresh(3); paint(OIL, { 15 }, T_ROUND, 10, 1.0f, .1f); a.redip = false; stroke({ { 200, 300 }, { 500, 300 } }, .15f); stroke({ { 200, 500 }, { 500, 500 } }, .9f); read(); float w0 = widthAt(350, 200, 400, 15), w1 = widthAt(350, 400, 600, 15); ok(w1 > w0 * 1.6f && w0 > 2, "leaning on a round brush widens its line (%.0f to %.0f cells)", w0, w1);
        a.redip = true; auto tufts = [&](float load) { fresh(3); paint(OIL, { 15 }, T_FLAT, 24, load); run(.1); a.redip = false; stroke({ { 200, 400 }, { 700, 400 } }, .35f); a.redip = true; read(); int edges = 0; for (int x = 560; x < 660; x += 4) for (int y = 345; y < 455; y++) edges += (at(x, y, 3, 3) > 1) != (at(x, y + 1, 3, 3) > 1); return edges / 25.0f; }; float e0 = tufts(1.0f), e1 = tufts(.12f); ok(e1 > e0 + 2, "a starved flat splits into tufts (%.0f edges across, %.0f when full)", e1, e0);
        // friction: while moving right the tips lie to the left of their roots, and swing over when the stroke turns back
        fresh(3); paint(OIL, { 15 }, T_FLAT, 24, 1.0f); a.strokeBegin({ 300, 400 }, .6f, 0); for (int i = 1; i <= 30; i++) { a.strokeMove({ 300 + i * 10.0f, 400 }, .6f, 1 / 60.0f); a.frame(1 / 60.0f, {}, false); } float lx = a.hairs.lag.x; int tc = a.hairs.touching; for (int i = 1; i <= 25; i++) { a.strokeMove({ 600 - i * 10.0f, 400 }, .6f, 1 / 60.0f); a.frame(1 / 60.0f, {}, false); } float rx = a.hairs.lag.x; ok(lx < -5 && rx > 5, "hair tips trail behind and swing round on the way back (%.0f, then %+.0f cells, %d hairs touching)", lx, rx, tc);
        ui.fit(); ui.zoom = 2.4f; ui.pan = { 700 - 350 * 2.4f, 480 - 400 * 2.4f }; ui.m = { 700, 480 }; shot("19_flat_closeup"); a.strokeEnd(.6f); settle();
        paint(OIL, { 5 }, T_ROUND, 10, 1.0f, .1f); a.strokeBegin({ 330, 300 }, .8f, 0); for (int i = 1; i <= 30; i++) { a.strokeMove({ 330 + i * 5.0f, 300 + 20 * sinf(i * .2f) }, .8f, 1 / 60.0f); a.frame(1 / 60.0f, {}, false); } ui.pan = { 700 - 480 * 2.4f, 480 - 294 * 2.4f }; shot("20_round_closeup"); a.strokeEnd(.8f); settle(); detail();
    }
    // the same hand as with the mouse: one even setting, and the shape has to come from the movement
    void shapes() {
        LOG("-- stroke shapes"); fresh(3, 0); a.hand = 1; static const int TL[6] = { T_ROUND, T_FLAT, T_FILBERT, T_FAN, T_MOP, T_KNIFE }; static const float MM[6] = { 8, 18, 18, 22, 18, 18 };
        auto drag = [&](v2 p, float sec, auto f) { a.strokeBegin(p, .55f, 0); int n = (int)(sec * 60); for (int i = 1; i <= n; i++) { a.strokeMove(f((float)i / n), .55f, 1 / 60.0f); a.frame(1 / 60.0f, {}, false); } a.strokeEnd(.55f); settle(); };
        for (int t = 0; t < 6; t++) {
            float y = 100 + t * 185.0f; auto load = [&]() { paint(OIL, { 10 }, TL[t], MM[t], .9f, .08f); };
            load(); drag({ 70, y }, .25f, [&](float g) { return v2{ 70 + 280 * g, y }; }); load(); drag({ 470, y }, 1.6f, [&](float g) { return v2{ 470 + 400 * g, y - 45 * sinf(g * 6.283f) }; }); load(); drag({ 960, y + 30 }, 1.2f, [&](float g) { return v2{ 960 + 170 * g, y + 30 - 60 * g * g }; });
            load(); for (int i = 0; i < 3; i++) { a.strokeBegin({ 1230 + i * 110.0f, y - 10 }, .55f, 0); a.strokeEnd(.55f, .1f); settle(); }
        }
        png("21_stroke_shapes"); read(); auto wide = [&](int x) { return widthAt(x, 210, 360, 10); }; float s = 0, m = 0, e = 0; int x0 = 0, x1 = 0; for (int x = 5; x < 465; x++) if (wide(x) > 2) { if (!x0) x0 = x; x1 = x; } s = wide(x0 + 5); m = wide((x0 + x1) / 2); e = wide(x1 - 5);
        ok(s < m * .8f && e < m * .8f, "a quick flat stroke opens and closes (%.0f, %.0f, %.0f cells wide)", s, m, e); float lo = 1e9f, hi = 0; for (int x = 520; x < 830; x += 5) { float w = wide(x); lo = tmin(lo, w); hi = tmax(hi, w); } ok(hi > lo * 1.2f, "its width changes through a curve (%.0f to %.0f cells)", lo, hi);
        // two dabs in the same spot of the hand should not be copies: compare which cells each one covers
        int diff = 0, both = 0; for (int y = 200; y < 380; y++) for (int x = -52; x < 52; x++) { bool p = at(1230 + x, y, 2, 2) > .5f, q = at(1340 + x, y, 2, 2) > .5f; diff += p != q; both += p || q; } ok(diff > both * .1f, "no two dabs are alike (%d of %d cells differ)", diff, both); a.hand = 0;
    }

    // The same few square centimetres, painted the same way whatever the resolution. Small enough for the sheet of the finest grid.
    void everyGrid() {
        LOG("-- the same strokes on %.3g mm cells", .2f / g_Z); auto look = [&](const char* nm, float zoom, v2 c) { ui.zoom = zoom; ui.pan = { 735 - c.x * zoom, 402 - c.y * zoom }; ui.m = { 100, 850 }; shot(nm); };
        fresh(0, 0); paint(OIL, { 10 }, T_FLAT, 5, 1.0f, .05f); a.redip = false; double b0 = brushPig(10); stroke({ { 40, 60 }, { 200, 60 }, { 200, 110 }, { 60, 115 } }, .6f, 60); double b1 = brushPig(10); read(); double on = sum(2, 2); a.redip = true;
        ok(fabs(b0 - b1 - on) < .02 * b0 && on > .05 * b0, "paint leaving the brush lands on the canvas: brush lost %.0f, canvas gained %.0f of %.0f", b0 - b1, on, b0); float hh = 0; int wide = 0; for (int y = 30; y < 90; y++) { float h = 0; for (int x = 90; x < 130; x++) h += (at(x, y, 4, 2) + at(x, y, 5, 2)) / 40; hh += h; wide += h > 4; } LOG("       the stroke is %d units wide and holds %.0f um across", wide, hh);
        ok(wide > 14 && wide < 40, "a 5 mm brush leaves a stroke of about 5 mm (%.1f mm)", wide * .2f);
        fresh(0, 0); paint(OIL, { 10 }, T_FLAT, 6, .9f); stroke({ { 60, 60 }, { 190, 60 } }, .5f, 60); stroke({ { 60, 84 }, { 190, 84 } }, .5f, 60); paint(OIL, { 4, 4, 5 }, T_FLAT, 6, .10f); stroke({ { 60, 125 }, { 190, 125 } }, .25f, 60); wait(86400 * 40);
        paint(OIL, { 0 }, T_RIGGER, 1, 1, .2f); for (int i = 0; i < 4; i++) stroke({ { 72 + i * 9.0f, 50 }, { 90 + i * 9.0f, 140 } }, .15f + .12f * i, 60); paint(OIL, { 0, 0, 2 }, T_KNIFE, 5, .9f); stroke({ { 145, 50 }, { 152, 100 } }, .5f, 60); paint(OIL, { 5 }, T_ROUND, 3, 1); stroke({ { 125, 48 }, { 128, 95 }, { 112, 142 } }, .4f, 60);
        a.lightHt = 34; ui.showBrush = false; look("24_same_strokes", 7.5f, { 126, 95 }); look("25_very_close", 30, { 146, 88 }); a.lightHt = 42; ui.fit(); ui.m = { 100, 850 }; shot("26_whole_sheet"); ui.showBrush = true;
        fresh(4, 0); paint(WATERCOLOR, { 10 }, T_MOP, 7, 1.0f); stroke({ { 60, 60 }, { 220, 60 } }, .6f, 60); stroke({ { 60, 85 }, { 220, 85 } }, .6f, 60); read(); double w0 = sum(2, 2) + sum(8, 2); run(8); read(); double w1 = sum(2, 2) + sum(8, 2); ok(w0 > 10 && fabs(w1 - w0) < .012 * w0, "a wash that ran for 8 s keeps its pigment (%.2f%% drift)", 100 * (w1 / w0 - 1)); wait(1500); ui.showBrush = false; look("27_dry_wash", 5, { 140, 80 }); ui.showBrush = true;
        fresh(0, 0); paint(ACRYLIC, { 5 }, T_MOP, 7, 1.6f, .85f); a.tilt = 85; for (int i = 0; i < 2; i++) stroke({ { 50, 40 + i * 12.0f }, { 220, 40 + i * 12.0f } }, .9f, 60); run(3); read(); int lo = 0; for (int y = 0; y < 285; y++) for (int x = 30; x < 250; x++) if (at(x, y, 1, 1) + at(x, y, 7, 1) > .05f) lo = y; ok(lo > 66, "thin paint runs down a tilted canvas (to row %d in 3 s)", lo); ui.showBrush = false; look("28_runs", 4, { 135, 95 }); ui.showBrush = true; a.tilt = 0; ui.fit();
        if (g_Z == 4 || g_Z == 20) { const char* tp = g_Z == 4 ? "test_results/t_4.ggcanvas" : "test_results/t_20.ggcanvas"; fresh(0, 0); paint(OIL, { 5 }, T_FLAT, 6); stroke({ { 40, 60 }, { 200, 60 }, { 200, 160 } }); read(); double s0 = sum(1, 1), q = nowSec(); const float z = g_Z; bool sv = a.save(tp); double q1 = nowSec(); bool op = a.setGrid(2, a.vk.blockFor(2), false); double q2 = nowSec(); op = a.open(tp) && op; LOG("       saving takes %.1f s, opening %.1f s", q1 - q, nowSec() - q2); read();
            ok(sv && op && (g_Z == z || g_Z == 2) && fabs(sum(1, 1) - s0) < .003 * s0, "a painting from this grid opens again after the program was on another (%.0f, %.0f, now on %.3g mm)", s0, sum(1, 1), .2f / g_Z); DeleteFileA(tp); }
    }
    // The slider in the left panel, let go at some cell size, the way the main loop handles it
    void slider() {
        LOG("-- the resolution slider"); auto release = [&](int k) { ui.cell = (float)k; ui.cellMoved = true; ui.m = { 100, 850 }; for (int i = 0; i < 6; i++) { if (ui.wantGrid && !--ui.wantGrid) ui.changeGrid(); ui.build(); a.frame(1 / 60.0f, ui.v, false); } };
        fresh(0, 0); paint(OIL, { 5 }, T_FLAT, 12); stroke({ { 200, 300 }, { 900, 300 } }); read(); double was = sum(1, 1); release(7); read(); ok(fabsf(g_Z - 4) < .01f && !ui.fresh && fabs(sum(1, 1) - was) < .01 * was, "0.05 mm: the painting moves over (%.0f, %.0f)", was, sum(1, 1));
        double t0 = nowSec(); release(12); read(); ok(fabsf(g_Z - 20) < .1f && !ui.fresh && fabs(sum(1, 1) - was) < .015 * was, "0.01 mm: it moves there too, on a sheet of %.0f x %.0f mm (%.0f, %.1f s)", SHAPEW[0] / 5, SHAPEH[0] / 5, sum(1, 1), nowSec() - t0); double on, by; a.weigh(on, by); LOG("       it takes %.0f MB on the card and %.0f MB beside it, of %d x %d cells", on, by, g_L.w, g_L.h); for (int i = 0; i < 6; i++) a.frame(1 / 60.0f, ui.v, false); shot("26_whole_sheet");
        ui.askNew(); ui.newSize = 3; for (int i = 0; i < 2; i++) ui.build(); shot("29_new_canvas"); read(); ok(ui.fresh && fabs(sum(1, 1) - was) < .015 * was, "nothing is lost by asking for a new canvas"); ui.newShape = 1; ui.askGrid(false); release((int)ui.cell); read(); const float s = g_B / g_Z / 64; ok(fabsf(g_Z - 20) < .1f && !ui.fresh && a.shapeId == 1 && sum(1, 1) == 0 && s > .95f && s < 2, "a sheet twice as large does not go this fine: a blank square of %.0f x %.0f mm", SHAPEW[1] / 5, SHAPEH[1] / 5);
    }
    // More paint than the card may hold, and sheets of other sizes. Group 21, run with a small allowance (--cap)
    void bigger() {
        LOG("-- more paint than fits, larger canvases"); fresh(0, 0); a.redip = true; paint(OIL, { 5 }, T_FLAT, 40, 1.0f); stroke({ { 100, 80 }, { 1400, 80 } }, .6f, 600); run(.3); read(); const double first = sum(1, 1, 0, 0, 1536, 90); int parked = 0; double lost = 0; a.redip = false;
        for (int i = 1; i < 9; i++) { a.reload(true); const double b0 = brushPig(5); read(); const double c0 = sum(1, 1); stroke({ { 100, 80 + i * 125.0f }, { 1400, 80 + i * 125.0f } }, .6f, 600); const double b1 = brushPig(5); read(); lost = tmax(lost, fabs(b0 - b1 - (sum(1, 1) - c0)) / tmax(b0 - b1, 1.0)); } a.redip = true; for (auto& c : a.vk.ck) parked += c.parked;
        double on, by; a.weigh(on, by); LOG("       room for %d of %d chunks; %d wait in memory; %.0f MB on the card, %.0f beside it; moved out %d times, %.0f ms each", (int)a.vk.roomFor(), (int)a.vk.ck.size(), parked, on, by, a.vk.trips, a.vk.tripSec * 1000 / tmax(a.vk.trips, 1)); ok(!a.vk.capMB || parked > 20, "dry corners move to the computer's memory"); ok(lost < .025, "every stroke lands whole (off by %.2f%% at most)", lost * 100);
        ok(fabs(sum(1, 1, 0, 0, 1536, 90) - first) < .002 * first, "and what was moved away is all still there (%.0f, %.0f)", first, sum(1, 1, 0, 0, 1536, 90)); png("80_more_than_fits"); read(); const double all = sum(1, 1); const char* fn = "test_results/t_big.ggcanvas"; ui.fit(); ui.m = { 100, 850 }; shot("81_more_than_fits_screen");
        double q = nowSec(); bool sv = a.save(fn); double q1 = nowSec(); fresh(3, 0); bool op = a.open(fn); LOG("       saving takes %.1f s, opening %.1f s", q1 - q, nowSec() - q1); read(); ok(sv && op && fabs(sum(1, 1) - all) < 1e-6 * all, "it saves and opens as it was (%.0f, %.0f)", all, sum(1, 1)); bool g = a.setGrid(1, a.vk.blockFor(1), true); read(); const double c1 = sum(1, 1); g = a.setGrid(2, a.vk.blockFor(2), true) && g; read(); ok(g && fabs(c1 - all) < .012 * all && fabs(sum(1, 1) - all) < .012 * all, "and changes resolution (%.0f, %.0f)", c1, sum(1, 1));
        wait(86400 * 40); run(3); ok(wetLeft() < 100, "it dries wherever it waits (%.0f left wet)", wetLeft()); read(); LOG("       moved out %d times by now, %.0f ms each", a.vk.trips, a.vk.tripSec * 1000 / tmax(a.vk.trips, 1)); run(1); shot("82_dried_screen"); { App::Sheet s; a.sheetOf(s, false); double r = 0; for (auto& e : s.h) r += e.mask != 0; ok(r > 200, "%.0f chunks hold paint", r); }
        fresh(BATH, 0); run(.1); ok(!a.vk.capMB || a.support != BATH, "a bath that does not fit is not made");
        // sheets of other sizes
        for (int i : { 0, 3, 5 }) {
            a.vk.sheetS = SHEETS[i]; q = nowSec(); bool made = a.setGrid(2, a.vk.blockFor(2), false); run(.1); q1 = nowSec(); a.support = 0; const float W = SHAPEW[0], H = SHAPEH[0]; ui.fit(); paint(OIL, { 10 }, T_FLAT, 30, 1.0f); a.redip = false; const double b0 = brushPig(10); a.strokeBegin({ W * .7f, H * .8f }, .6f, 0); for (int k = 1; k <= 60; k++) { a.strokeMove({ W * .7f + k * 6.0f * SHEETS[i], H * .8f + 30 * sinf(k * .2f) }, .6f, 1 / 60.0f); a.frame(1 / 60.0f, {}, false); } a.strokeEnd(.6f); settle(); const double b1 = brushPig(10), t = total(2, 2); a.redip = true; stroke({ { PALX + 80, PALY + 80 }, { PALX + 200, PALY + 300 } });
            ok(made && fabs(b0 - b1 - t) < .025 * b0 && t > .05 * b0, "canvas %.0f x %.0f mm: brush lost %.0f, canvas gained %.0f (made in %.1f s)", W / 5, H / 5, b0 - b1, t, q1 - q); const double u = total(2, 2); sv = a.save(fn); a.vk.sheetS = 1; a.setGrid(2, a.vk.blockFor(2), false); op = a.open(fn); const double v = total(2, 2); ok(sv && op && fabsf(SHAPEW[0] / W - 1) < .01f && fabs(v - u) < 1e-5 * u, "and it opens again at that size (%.0f, %.0f)", u, v); ui.fit(); run(.1); char nm[40]; snprintf(nm, 40, "83_sheet_%.3gx", SHEETS[i]); shot(nm);
        }
        ui.zoom = 3; const float X = SHAPEW[0] * .7f, Y = SHAPEH[0] * .8f; ui.pan = { 700 - X * 3, 400 - Y * 3 }; for (int i = 0; i < 6; i++) { ui.build(); a.frame(1 / 60.0f, ui.v, false); } shot("84_sheet_4x_close"); q = nowSec(); png("85_sheet_4x"); LOG("       a picture of the largest one takes %.1f s", nowSec() - q); DeleteFileA(fn); char p[80]; snprintf(p, 80, "test_results/%s85_sheet_4x.png", pre()); DeleteFileA(p);
    }
    void gridSpeed() {
        // a quick drag over fresh canvas, where memory has to be found all along the way
        const double bs = a.vk.bindSec; const size_t bn = a.vk.binds; const int trips = a.vk.trips;
        a.vk.logBinds = true;
        { fresh(0, 0); paint(OIL, { 5 }, T_FLAT, tmin(20.0f, App::mmMax()), 1, .1f); run(.2); a.testing = false; const float W = SHAPEW[0], H = SHAPEH[0]; a.strokeBegin({ W * .05f, H * .3f }, .6f, 0); double worst = 0, all = 0; for (int i = 1; i <= 90; i++) { a.strokeMove({ W * (.05f + .01f * i), H * (.3f + .2f * sinf(i * .1f)) }, .6f, 1 / 60.0f); double q = nowSec(); a.frame(1 / 60.0f, {}, false); q = nowSec() - q; worst = tmax(worst, q); all += q; } a.strokeEnd(.6f); a.testing = true; settle(); double on, by; a.weigh(on, by); LOG("       over fresh canvas: %.1f ms a frame, %.1f ms the slowest; it takes %.0f MB; %d binds took %.0f ms, %d trips", all * 1000 / 90, worst * 1000, on, (int)(a.vk.binds - bn), (a.vk.bindSec - bs) * 1000, a.vk.trips - trips); }
        // the rest on a sheet with as many cells as there used to be at most
        if (g_B > 256) { a.setGrid(g_Z, 256, false); run(.1); }
        // the whole sheet wet, first with every tile worked on in every frame, then with tiles taking turns as they do when frames come late
        fresh(0, 0); paint(OIL, { 5 }, T_FLAT, App::mmMax() * .9f, 1.2f, .8f); float W = SHAPEW[0], H = SHAPEH[0], d = a.radius() * 1.7f; for (float y = d / 2; y < H + d / 2; y += d) stroke({ { -W / 40, y }, { W * 1.02f, y } }, .6f, 600);
        std::vector<UiV> none(3); auto time = [&](double budget) { a.wakeAll(); vkDeviceWaitIdle(a.vk.dev); double q = nowSec(); for (int i = 0; i < 24; i++) { a.budget = budget; a.frame(1 / 60.0f, none, false); } vkDeviceWaitIdle(a.vk.dev); return (nowSec() - q) * 1000 / 24; }; a.testing = false; double t0 = time(1e12), t1 = time(12e6); int tn = a.turns; { a.budget = 12e6; double sum_ = 0, prev = nowSec(), fd = 1 / 60.0; for (int i = 0; i < 150; i++) { a.wakeAll(); a.frame((float)fd, none, false); double n = nowSec(); fd = tmax(n - prev, 1 / 60.0); if (i >= 110) sum_ += n - prev; prev = n; }
            for (int w : { 0, 1, 2, 4, 7 }) { a.without = w; vkDeviceWaitIdle(a.vk.dev); double q = nowSec(); for (int i = 0; i < 20; i++) { a.wakeAll(); a.budget = 5e6; a.frame(1 / 60.0f, none, false); } vkDeviceWaitIdle(a.vk.dev); LOG("       8 turns, leaving out %d (1 flow, 2 drying, 4 colors): %.1f ms", w, (nowSec() - q) * 1000 / 20); } a.without = 0; LOG("       left to find its own pace: %.1f ms a frame, %d turns", sum_ * 1000 / 40, a.turns); } a.testing = true; LOG("       whole sheet wet, %.1f million cells: %.1f ms a frame, or %.1f ms with %d turns", 1e-6 * a.vk.canvas.w * a.vk.canvas.h, t0, t1, tn);
        a.testing = false; for (int tool : { T_FLAT, T_MOP }) { fresh(0, 0); paint(OIL, { 5 }, tool, tmin(20.0f, App::mmMax()), 1, .1f); run(.2); a.strokeBegin({ W * .1f, H * .5f }, .6f, 0); double q = nowSec(); for (int i = 1; i <= 90; i++) { a.strokeMove({ W * .5f - W * .4f * cosf(i * .06f), H * .5f + H * .3f * sinf(i * .12f) }, .6f, 1 / 60.0f); a.frame(1 / 60.0f, none, false); } vkDeviceWaitIdle(a.vk.dev); LOG("       fast drag, %.0f mm %s: %.1f ms a frame, %d steps left waiting", a.size[tool], TOOL[tool].name, (nowSec() - q) * 1000 / 90, (int)a.ops.size()); a.strokeEnd(.6f); a.testing = true; settle(); a.testing = false; } a.testing = true;
    }

    // ---- pigments 16 to 31, which live in an image of their own
    void colors() {
        LOG("-- the second 16 pigments"); fresh(0, 0); ok(!a.vk.extraOn, "their memory is not taken before one is used"); paint(OIL, { 10 }, T_FLAT, 14); stroke({ { 200, 300 }, { 600, 300 } }); read(); const double u0 = sum(2, 2);
        paint(OIL, { 22 }, T_FLAT, 16, 1.0f); ok(a.vk.extraOn, "it is once one is"); a.redip = false; double b0 = brushPig(22); stroke({ { 150, 500 }, { 900, 500 }, { 900, 700 }, { 200, 720 } }, .6f); double b1 = brushPig(22); a.redip = true; read(); double on = held(22);
        ok(fabs(b0 - b1 - on) < .02 * b0 && on > .05 * b0, "paint leaving the brush lands on the canvas: brush lost %.0f, canvas gained %.0f of %.0f", b0 - b1, on, b0); ok(fabs(sum(2, 2) - u0) < .001 * u0, "and what was there before stays (%.0f, %.0f)", u0, sum(2, 2));
        const char* tp = "test_results/t_more.ggcanvas"; bool sv = a.save(tp); fresh(2, 0); a.parts[22] = 0; a.parts[10] = 1; bool op = a.open(tp); read(); ok(sv && op && fabs(held(22) - on) < 1e-6 * on && a.support == 0, "a saved painting keeps it (%.0f)", held(22));
        bool g = a.setGrid(1, a.vk.blockFor(1), true); read(); double c1 = held(22); g = a.setGrid(2, a.vk.blockFor(2), true) && g; read(); ok(g && fabs(c1 - on) < .012 * on && fabs(held(22) - on) < .012 * on, "so does a change of resolution (%.0f, %.0f)", c1, held(22));
        a.setGrid(1, a.vk.blockFor(1), false); ok(!a.vk.extraOn && (a.use >> 4 & 63) == 0, "a new grid with a new canvas gives the memory back"); op = a.open(tp); read(); ok(op && a.vk.extraOn && fabs(g_Z - 1) < .01f && fabs(held(22) - on) < .012 * on, "and the painting opens on that grid too (%.0f)", held(22)); a.setGrid(2, a.vk.blockFor(2), false); run(.1); DeleteFileA(tp);
        fresh(4); paint(WATERCOLOR, { 25 }, T_MOP, 30, 1.0f); stroke({ { 200, 300 }, { 900, 300 } }, .6f); stroke({ { 200, 400 }, { 900, 400 } }, .6f); read(); double w0 = held(25); run(20); read(); ok(w0 > 10 && fabs(held(25) - w0) < .01 * w0, "a wash that ran for 20 s keeps its pigment (%.2f%% drift)", 100 * (held(25) / w0 - 1));
        fresh(0, 0); RGB m[16], t[16]; for (int i = 0; i < 16; i++) { float x = 60 + (i % 8) * 184.0f, y = 40 + (i / 8) * 560.0f; paint(OIL, { i + 16 }, T_FLAT, 18, 1.0f); stroke({ { x + 50, y + 20 }, { x + 50, y + 240 } }, .5f); paint(OIL, { i + 16, 0, 0, 0, 0, 0, 0, 0, 0 }, T_FLAT, 18, 1.0f); stroke({ { x + 50, y + 280 }, { x + 50, y + 500 } }, .5f); }
        run(.2); for (int i = 0; i < 16; i++) { int x = 60 + (i % 8) * 184 + 50, y = 40 + (i / 8) * 560; m[i] = col(x - 12, y + 60, x + 12, y + 140); t[i] = col(x - 12, y + 330, x + 12, y + 410); LOG("       %-22s %.3f %.3f %.3f   with white %.3f %.3f %.3f", PIG[i + 16].name, m[i].r, m[i].g, m[i].b, t[i].r, t[i].g, t[i].b); } png("30_new_colors"); ui.fit(); ui.m = { 100, 850 }; shot("40_new_colors_screen");
        ok(m[0].g > .4f && m[0].g > m[0].b * 2 && m[1].r > m[1].b * 1.5f && m[1].b > .1f, "nickel yellow is lemon, naples yellow a buff"); ok(m[3].r > m[3].g * 1.8f && m[3].g > m[3].b * 2 && m[3].g > m[4].g * 2, "cadmium orange lies between yellow and red"); ok(m[4].r > .2f && m[4].r > m[4].g * 5, "pyrrole is a clear red"); ok(t[5].r > t[5].g * 1.5f && t[5].b > t[5].g * 1.3f, "magenta tints pink toward violet");
        ok(lum(m[6]) < .03f && t[6].b > t[6].g * 1.3f && t[6].b > t[6].r, "dioxazine is nearly black, and violet with white"); ok(m[7].b > m[7].g && m[7].r > m[7].g, "cobalt violet is violet"); ok(t[8].b > t[8].r * 1.3f && t[8].g > t[8].r, "cerulean is a greenish blue"); ok(m[9].g > m[9].r * 2 && m[9].b > m[9].r * 2, "cobalt turquoise is turquoise"); ok(lum(m[10]) < .03f && t[10].b > t[10].r * 1.5f, "prussian blue is nearly black, and blue with white"); ok(m[11].g > m[11].r && m[11].g > m[11].b, "chromium oxide is green"); ok(m[14].r > m[14].g * 2 && lum(m[14]) > .04f, "venetian red is brick"); ok(lum(m[15]) < .03f, "mars black is black");
        fresh(4, 0); for (int i = 0; i < 16; i++) { float x = 60 + (i % 8) * 184.0f, y = 40 + (i / 8) * 560.0f; paint(WATERCOLOR, { i + 16 }, T_MOP, 20, .8f); stroke({ { x + 60, y + 40 }, { x + 60, y + 420 } }, .5f); } wait(1500); png("31_new_watercolors");
        paint(OIL, { 19, 24 }, T_ANGLED, 14); a.parts[0] = 3; a.reload(true); ui.fit(); ui.lastTube = 24; ui.m = { 700, 420 }; screen("32_screen_more");
        // what they cost: the whole canvas wet, with one new color in it
        fresh(0, 0); paint(OIL, { 5, 20 }, T_FLAT, 34, 1.2f, .8f); for (int i = 0; i < 9; i++) stroke({ { -20, 60 + i * 120.0f }, { 1560, 60 + i * 120.0f } }, .6f, 600); vkDeviceWaitIdle(a.vk.dev); double q0 = nowSec(); run(1); vkDeviceWaitIdle(a.vk.dev); LOG("       whole canvas wet, old and new colors, other tests running beside it: %.1f ms a frame", (nowSec() - q0) * 1000 / 60);
    }
    // ---- the newer tools
    float inked(int p, int x0, int y0, int x1, int y1, float least = .3f) { int n = 0, k = 0; for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++, k++) n += at(x, y, wetL(p), p & 3) + at(x, y, dryL(p), p & 3) > least; return (float)n / k; }
    void tools() {
        LOG("-- newer tools"); static const int CT[6] = { T_ANGLED, T_HAKE, T_STIPPLER, T_SQUEEGEE, T_ROLLER, T_AIRBRUSH };
        for (int t : CT) { if (t == T_AIRBRUSH) continue; fresh(0); paint(OIL, { 10 }, t, tmin(TOOL[t].mm, 30.0f), 1.0f); a.redip = false; double b0 = brushPig(10); stroke({ { 200, 400 }, { 800, 400 }, { 800, 700 } }, .6f); double b1 = brushPig(10); a.redip = true; read(); double on = held(10); ok(fabs(b0 - b1 - on) < .02 * b0 && on > .03 * b0, "%s: brush lost %.0f, canvas gained %.0f of %.0f", TOOL[t].name, b0 - b1, on, b0); }
        // angled: a light touch uses only the long corner
        fresh(3); paint(OIL, { 15 }, T_ANGLED, 14, 1.0f, .1f); a.redip = false; stroke({ { 200, 300 }, { 500, 300 } }, .15f); stroke({ { 200, 500 }, { 500, 500 } }, .95f); a.redip = true; read(); float w0 = widthAt(350, 200, 400, 15), w1 = widthAt(350, 400, 600, 15); ok(w0 > 1 && w1 > w0 * 2, "angled: a light line is thin, a firm one wide (%.0f, %.0f)", w0, w1);
        // comb: through wet white over dry red, the red comes back in lines
        fresh(3); paint(OIL, { 5 }, T_FLAT, 40, 1.0f); for (int i = 0; i < 5; i++) stroke({ { 200, 250 + i * 80.0f }, { 950, 250 + i * 80.0f } }, .6f); wait(86400 * 40); paint(OIL, { 0 }, T_FLAT, 40, 1.0f); for (int i = 0; i < 5; i++) stroke({ { 200, 250 + i * 80.0f }, { 950, 250 + i * 80.0f } }, .6f); read(); double whole = sum(0, 0, 400, 360, 700, 460);
        paint(OIL, { 0 }, T_COMB, 20); stroke({ { 300, 410 }, { 850, 410 } }, .7f); read(); int cross = 0; bool was = false; float lo = 1e9f, hi = 0; for (int y = 360; y < 460; y++) { float h = 0; for (int x = 500; x < 520; x++) h += at(x, y, 0, 0) / 20; lo = tmin(lo, h); hi = tmax(hi, h); } for (int y = 360; y < 460; y++) { float h = 0; for (int x = 500; x < 520; x++) h += at(x, y, 0, 0) / 20; bool up = h > (lo + hi) / 2; cross += up && !was; was = up; } png("33_comb"); ok(cross >= 8 && hi > lo * 3 && sum(0, 0, 400, 360, 700, 460) < whole, "comb: %d ridges, %.0f um high, with %.0f um left between them", cross, hi, lo);
        // roller: even, all over
        fresh(3); paint(OIL, { 10 }, T_ROLLER, 34, 1.0f); stroke({ { 200, 400 }, { 700, 400 } }, .6f); stroke({ { 200, 400 }, { 700, 400 } }, .6f); read(); float cov = inked(10, 300, 350, 550, 450); ok(cov > .9f, "roller: covers %.0f%%", cov * 100);
        // pastel: rides on the tooth, fills a smooth panel, stays dry, smudges, and takes up water
        auto rub = [&](int sup, float P) { fresh(sup); paint(OIL, { 10 }, T_PASTEL, 12); for (int i = 0; i < 6; i++) stroke({ { 250, 300 + i * 24.0f }, { 750, 300 + i * 24.0f } }, P); read(); return inked(10, 350, 310, 650, 410, 3.0f); }; float p0 = rub(5, .25f); png("34_pastel_rough"); float p1 = rub(3, .25f); ok(p1 > p0 + .12f && p0 > .1f, "pastel: catches on rough paper, fills a smooth panel (%.0f%%, %.0f%%)", p0 * 100, p1 * 100);
        rub(4, .6f); double dry0 = sum(8, 2), side0 = sum(8, 2, 760, 200, 1100, 600), all0 = held(10); ok(dry0 > 100 && sum(2, 2) < 1, "pastel lies dry at once (%.0f dry, %.0f wet)", dry0, sum(2, 2));
        paint(OIL, { 10 }, T_FINGER, 14); double f0 = brushPig(10); for (int i = 0; i < 5; i++) stroke({ { 600, 310 + i * 26.0f }, { 900, 310 + i * 26.0f } }, .6f); run(.5); double f1 = brushPig(10); read(); double all1 = held(10); png("35_pastel_smudged"); ok(sum(8, 2, 760, 200, 1100, 600) > side0 + 20 && f0 < 1, "finger: carries pastel past its edge (%.0f to %.0f)", side0, sum(8, 2, 760, 200, 1100, 600)); ok(fabs(all1 + f1 - all0) < .02 * all0, "and none of it is lost (%.0f on paper, %.0f on the finger, %.0f before)", all1, f1, all0);
        rub(4, .6f); paint(WATERCOLOR, {}, T_ROUND, 10, 1.0f, .95f); stroke({ { 300, 360 }, { 600, 360 } }, .7f); read(); ok(sum(2, 2) > 50, "water turns pastel back into paint (%.0f loose)", sum(2, 2)); rub(4, .6f); double r0 = held(10); a.setTool(T_RAG); a.size[T_RAG] = 24; for (int i = 0; i < 4; i++) stroke({ { 250, 360 }, { 750, 360 } }, .8f); read(); ok(held(10) < r0 * .8, "rag: dusts pastel off (%.0f to %.0f)", r0, held(10));
        // airbrush and spatter
        fresh(3); paint(INK, { 15 }, T_AIRBRUSH, 20, 1.0f); stroke({ { 250, 400 }, { 850, 400 } }, .6f); read(); auto mean = [&](int y) { double s = 0; for (int x = 400; x < 700; x++) for (int j = 0; j < 4; j++) s += at(x, y + j, 3, 3) + at(x, y + j, 9, 3); return s / 1200; }; double e0 = mean(398), e1 = mean(424), e2 = mean(442); ok(e0 > e1 * 1.4 && e1 > e2 * 1.5 && e0 > .1, "airbrush: fades out to its edge (%.2f, %.2f, %.2f um)", e0, e1, e2);
        fresh(3); paint(INK, { 15 }, T_SPATTER, 40, 1.0f); stroke({ { 300, 400 }, { 700, 400 } }, .7f); read(); float sp = inked(15, 250, 320, 750, 480, .1f); int spots = 0; for (int y = 320; y < 480; y++) for (int x = 250; x < 750; x++) { auto in = [&](int i, int j) { return at(i, j, 3, 3) + at(i, j, 9, 3) > .1f; }; spots += in(x, y) && !in(x - 1, y) && !in(x, y - 1) && !in(x + 1, y - 1); } ok(sp > .01f && sp < .5f && spots > 25, "spatter: about %d separate drops cover %.0f%%", spots, sp * 100);
        sheet();
    }
    void sheet() {
        fresh(1, 0); auto row = [&](int i) { return 100 + i * 190.0f; }; float y = row(0); paint(OIL, { 22, 0 }, T_ANGLED, 14, .9f, .08f); stroke({ { 60, y }, { 330, y } }, .7f); stroke({ { 60, y + 60 }, { 330, y + 60 } }, .12f); paint(OIL, { 24, 0 }, T_HAKE, 34, 1.0f, .15f); stroke({ { 420, y + 20 }, { 900, y } }, .5f); paint(OIL, { 28, 27 }, T_STIPPLER, 15, .8f); for (int i = 0; i < 24; i++) stroke({ { 1000 + (i % 8) * 55.0f + (i / 8) * 13.0f, y - 40 + (i / 8) * 55.0f } }, .6f);
        y = row(1); paint(OIL, { 20 }, T_FLAT, 40, 1.2f); stroke({ { 60, y + 20 }, { 460, y + 20 } }, .7f); paint(OIL, { 20 }, T_COMB, 22); stroke({ { 90, y + 50 }, { 180, y - 20 }, { 270, y + 50 }, { 360, y - 20 }, { 440, y + 50 } }, .7f); paint(OIL, { 25 }, T_TUBE, 7); stroke({ { 580, y - 50 }, { 580, y + 80 } }, .6f); a.setTool(T_TUBE); paint(OIL, { 16 }, T_TUBE, 7); stroke({ { 605, y - 50 }, { 605, y + 80 } }, .6f); paint(OIL, { 0 }, T_SQUEEGEE, 32, .3f); stroke({ { 560, y + 15 }, { 1000, y + 15 } }, .6f); paint(OIL, { 30 }, T_ROLLER, 32, 1.0f); stroke({ { 1090, y + 15 }, { 1470, y + 15 } }, .6f);
        y = row(2); paint(OIL, { 21 }, T_PASTEL, 10); for (int i = 0; i < 5; i++) stroke({ { 60, y - 40 + i * 28.0f }, { 420, y - 40 + i * 28.0f } }, .3f); paint(OIL, { 19 }, T_PASTEL, 10); for (int i = 0; i < 5; i++) stroke({ { 540, y - 40 + i * 28.0f }, { 900, y - 40 + i * 28.0f } }, .7f); a.setTool(T_FINGER); a.size[T_FINGER] = 13; for (int i = 0; i < 4; i++) stroke({ { 760, y - 30 + i * 30.0f }, { 990, y - 30 + i * 30.0f } }, .6f); paint(OIL, { 23 }, T_PASTEL, 10); for (int i = 0; i < 5; i++) stroke({ { 1090, y - 40 + i * 28.0f }, { 1450, y - 40 + i * 28.0f } }, .7f); paint(WATERCOLOR, {}, T_ROUND, 12, 1.0f, .95f); for (int i = 0; i < 3; i++) stroke({ { 1250, y - 30 + i * 40.0f }, { 1500, y - 30 + i * 40.0f } }, .7f);
        y = row(3); paint(ACRYLIC, { 26 }, T_AIRBRUSH, 22, 1.0f); stroke({ { 60, y + 30 }, { 200, y - 40 }, { 330, y + 40 }, { 460, y - 20 } }, .7f); paint(ACRYLIC, { 21 }, T_AIRBRUSH, 34, .8f); for (int i = 0; i < 4; i++) stroke({ { 620, y + 10 }, { 860, y + 10 } }, .5f); paint(INK, { 31 }, T_SPATTER, 44, 1.0f); stroke({ { 1090, y + 10 }, { 1420, y + 10 } }, .7f);
        y = row(4) + 20; paint(OIL, { 18, 17 }, T_HAKE, 38, 1.0f, .2f); stroke({ { 60, y }, { 1480, y } }, .6f); paint(INK, { 26 }, T_SPATTER, 40, 1.2f); stroke({ { 200, y }, { 1300, y } }, .5f, 400); run(1); png("36_new_tools"); ui.fit(); ui.m = { 100, 850 }; shot("39_new_tools_screen");
        // each new brush of hairs, seen while it paints
        paint(OIL, { 24 }, T_STIPPLER, 16, 1.0f); a.strokeBegin({ 700, 600 }, .5f, 0); for (int i = 1; i <= 10; i++) { a.strokeMove({ 700 + i * 6.0f, 600 }, .5f, 1 / 60.0f); a.frame(1 / 60.0f, {}, false); } ui.zoom = 2; ui.pan = { 700 - 760 * 2.0f, 500 - 600 * 2.0f }; ui.m = { 700, 500 }; shot("37_stippler"); a.strokeEnd(.5f); settle(); paint(OIL, { 20 }, T_HAKE, 34, 1.0f); a.strokeBegin({ 640, 600 }, .5f, 0); for (int i = 1; i <= 12; i++) { a.strokeMove({ 640 + i * 10.0f, 600 }, .5f, 1 / 60.0f); a.frame(1 / 60.0f, {}, false); } shot("38_hake"); a.strokeEnd(.5f); settle(); ui.fit();
    }

#include "test_craft.h"
    static const int NGROUP = 14;
    int go(int g) {
        double t0 = nowSec(); ui.W = 1600; ui.H = 900; a.vk.setScreen(1600, 900); a.testing = true; run(.1);
        switch (g) { case 0: picture(); break; case 1: swatchOil(); break; case 2: swatchWater(); break; case 3: conserve(); break; case 4: mixing(); break; case 5: oilTime(); break; case 6: waterTime(); break; case 7: rim(); break; case 8: grains(); break; case 9: runs(); break; case 10: surface(); break; case 11: files(); break; case 12: brushes(); break; case 13: shapes(); break; case 16: everyGrid(); break; case 17: gridSpeed(); break; case 18: slider(); break; case 19: colors(); break; case 20: tools(); break; case 21: bigger(); break; case 23: masks(); break; case 24: wetWork(); break; case 25: marbling(); break; case 26: onDry(); break; case 27: drawing(); craftScreens(); break; case 28: presses(); break; case 29: showpiece(); break; default: speed(); }
        if (a.vk.complaints) ok(false, "Vulkan validation complained %d times", a.vk.complaints); LOG("       group %d: %d checks, %d failed, validation %s, %.0f s", g, n, fails, a.vk.check ? "on" : "off", nowSec() - t0); return fails;
    }
};
// Runs the groups side by side, four at a time, then the timing alone so nothing disturbs it. Joins the logs.
static int testAll() {
    char me[MAX_PATH]; GetModuleFileNameA(0, me, MAX_PATH); const int N = Test::NGROUP; std::vector<HANDLE> live; int bad = 0, next = 0; double t0 = nowSec();
    // longest groups first, so none of them is left running alone at the end
    static const int ORDER[Test::NGROUP] = { 0, 7, 9, 8, 5, 4, 6, 3, 12, 13, 2, 10, 1, 11 };
    // Hundreds stand for other resolutions. Five groups run again on the coarse grid of small graphics cards, and group 16 runs on
    // every grid below. The finest take 5 GB of graphics memory, so those from 400 on run two at a time. Group 17 times them, alone.
    // 7: hardly any graphics memory allowed. 8: ordinary images, as on cards that cannot do sparse ones.
    static const char* RES[9] = { "", " --coarse", " --res=0.5", " --res=0.3", " --res=0.05", " --res=0.02", " --res=0.01", " --cap=400", " --dense" };
    static const int COARSE[5] = { 8, 12, 9, 3, 11 }; std::vector<int> todo = { 20, 19, 24, 26, 23, 27, 28, 25 }, logs; todo.insert(todo.end(), ORDER, ORDER + N); for (int g = 0; g <= N; g++) logs.push_back(g); for (int g : { 19, 20, 23, 24, 25, 26, 27, 28 }) logs.push_back(g); for (int g : COARSE) { todo.push_back(100 + g); logs.push_back(100 + g); } for (int r = 0; r < 7; r++) { todo.push_back(r * 100 + 16); logs.push_back(r * 100 + 16); if (r >= 4) { todo.push_back(r * 100 + 17); logs.push_back(r * 100 + 17); } } for (int g : { 418, 721, 803, 811, 824 }) { todo.push_back(g); logs.push_back(g); }
    // While tuning one thing, "only 8 108 14" in obj\autotest runs just those groups
    bool timing = true; if (FILE* f = fopen("obj/autotest", "r")) { char w[64]; if (fscanf(f, "%63s", w) == 1 && !strcmp(w, "only")) { todo.clear(); logs.clear(); timing = false; int g; while (fscanf(f, "%d", &g) == 1) { logs.push_back(g); if (g == N) timing = true; else todo.push_back(g); } LOG("ONLY SOME OF THE GROUPS:"); } fclose(f); }
    for (int g : logs) { char p[64]; snprintf(p, 64, "test_results/part%d.log", g); DeleteFileA(p); }
    auto launch = [&](int g) { char c[MAX_PATH + 40]; snprintf(c, sizeof c, "\"%s\" --test=%d%s", me, g, RES[clampv(g / 100, 0, 8)]); STARTUPINFOA si = { sizeof si }; PROCESS_INFORMATION pi; if (!CreateProcessA(0, c, 0, 0, FALSE, 0, 0, 0, &si, &pi)) { LOG(" FAIL  could not start group %d", g); bad++; return; } CloseHandle(pi.hThread); live.push_back(pi.hProcess); };
    auto reap = [&]() { DWORD w = WaitForMultipleObjects((DWORD)live.size(), live.data(), FALSE, 180000); if (w >= live.size()) { LOG(" FAIL  a test group hung"); w = 0; TerminateProcess(live[0], 9); WaitForSingleObject(live[0], 5000); } DWORD e = 1; GetExitCodeProcess(live[w], &e); if (e) bad++; CloseHandle(live[w]); live.erase(live.begin() + w); };
    // Another group starts beside those running only while the computer has memory to spare, for whoever else is using it. The last
    // one started gets a moment first, so that what it takes shows.
    double last = 0, least = 1e9; auto room = [&]() { if (!live.empty() && nowSec() - last < 2) Sleep((DWORD)(2000 - 1000 * tmin(2.0, nowSec() - last))); MEMORYSTATUSEX ms = { sizeof ms }; GlobalMemoryStatusEx(&ms); const double gb = tmin(ms.ullAvailPageFile, ms.ullAvailPhys + (6ull << 30)) / 1073741824.0; if (!live.empty() && gb < 14) return false; least = tmin(least, gb); return true; };
    auto rank = [](int g) { return g % 100 == 17 ? 1 : g < 400 || g > 800 ? 4 : 2; }; std::stable_sort(todo.begin(), todo.end(), [&](int p, int q) { return rank(p) > rank(q); }); const int all = (int)todo.size(); while (next < all || !live.empty()) { while (next < all && (int)live.size() < rank(todo[next]) && room()) { launch(todo[next++]); last = nowSec(); } if (!live.empty()) reap(); }
    LOG("least memory left when a group was started: %.1f GB", least);
    if (timing) launch(N); if (!live.empty()) reap();
    for (int g : logs) { char p[64]; snprintf(p, 64, "test_results/part%d.log", g); if (FILE* f = fopen(p, "r")) { char l[1200]; while (fgets(l, sizeof l, f)) fputs(l, g_log); fclose(f); } }
    if (bad) LOG("%d TEST GROUPS FAILED, %.0f s", bad, nowSec() - t0); else LOG("ALL TEST GROUPS PASSED, %.0f s", nowSec() - t0); return bad;
}

// throwtest.h - throws thousands of stones without drawing anything and writes down what came of it.
#pragma once
#include "flight.h"
#include "arm.h"

struct Cast { float speed = 12, down = 8, tilt = 18, roll = 0, spin = 60, wobble = 0; };   // m/s, degrees below level, degrees, degrees, rad/s, rad/s
struct Out { int skips; float dist, time, curve; };
static Out cast(const Shape& s, const Cast& c, const Waves* lake = 0, float high = .85f, double t0 = 0) {
    Flight f; float d = c.down * PI / 180; f.launch(&s, V(0, high, 0), V(0, -sinf(d), -cosf(d)) * c.speed, c.tilt * PI / 180, c.roll * PI / 180, c.spin, c.wobble, V(0, 0, 0)); auto W = [&](float x, float z, double t) { if (lake) return lake->waves(x, z, t); Wet w = { 0, V(0, 0, 0) }; return w; }; auto G = [](float, float) { return -50.f; };
    for (int i = 0; i < 120 * 25 && !f.over(); i++) f.tick(W, G, t0 + i / 120.0); return { f.skips, f.dist, f.t, f.lastWet.x };
}
static float median(std::vector<float> v) { if (v.empty()) return 0; std::sort(v.begin(), v.end()); return v[v.size() / 2]; }

static void traceOne(const Shape& D, float speed, float spin, float tilt) {
    Flight f; f.launch(&D, V(0, .85f, 0), V(0, -.07f * speed, -speed), tilt * PI / 180, 0, spin, 0, V(0, 0, 0)); auto W = [](float, float, double) { Wet w = { 0, V(0, 0, 0) }; return w; }; auto G = [](float, float) { return -50.f; }; size_t seen = 0; LOG("%s at %.0f m/s, spin %.0f, tilt %.0f", KIND[D.kind].name, speed, spin, tilt);
    vec3 v0 = f.v; bool was = false; for (int i = 0; i < 3000 && !f.over(); i++) { vec3 vb = f.v; float sb = f.spin(); f.tick(W, G, 0); if (f.hits.size() > seen) { seen = f.hits.size(); v0 = vb; was = true; (void)sb; } if (was && !f.touching) { was = false; vec3 up = qmat(f.q) * V(0, 1, 0); Hit& h = f.hits.back(); LOG("  hit %2d  %.2f s %5.1f m: in %.1f/%.2f out %.1f/%.2f m/s, side %.2f, up %.2f %.2f, spin %.0f, %.0f N", (int)seen, h.t, -h.x.z, -v0.z, v0.y, -f.v.z, f.v.y, f.v.x, up.x, up.z, f.spin(), h.force); } } LOG("  %d skips, %.0f m", f.skips, f.dist);
}

// people of different skill at the mouse, from the trace to the last skip
static void armTests() {
    static const struct { const char* who; float pace, sloppy, grip; } P[] = { { "first minute", .55f, 1.0f, 18 }, { "a little practice", .8f, .7f, 18 }, { "an hour", 1.2f, .42f, 17 }, { "good", 1.8f, .22f, 15 }, { "expert", 2.6f, .10f, 14 }, { "a machine", 3.2f, 0, 13 }, { "fast and careless", 2.6f, 1.0f, 18 }, { "slow and exact", .5f, .05f, 18 } };
    static const int K[4] = { 1, 5, 7, 2 }; for (auto& q : P) { std::string l; for (int k : K) { std::vector<Out> o(24); std::vector<Swing> w(24); g_pool.parallelFor(24, [&](int i, int) { Shape s = makeShape(k, 100 + i, 1); ArmLine a; a.lay(s.mass); w[i] = a.judge(fakeSwing(a, q.pace, q.sloppy, i + 1), s.mass, q.grip); Cast c; c.speed = w[i].speed; c.spin = w[i].spin; c.down = w[i].down; c.tilt = w[i].tilt; c.roll = w[i].roll; c.wobble = w[i].wobble; o[i] = w[i].ok ? cast(s, c) : Out{ -1, 0, 0, 0 }; });
        std::vector<float> a, d, v, sp, e; for (int i = 0; i < 24; i++) { a.push_back(o[i].skips); d.push_back(o[i].dist); v.push_back(w[i].speed); sp.push_back(w[i].spin); e.push_back(w[i].err); } std::sort(a.begin(), a.end()); char b[160]; snprintf(b, sizeof b, " | %s %d, mostly %d-%d, best %d, %.0f m", KIND[k].name, (int)a[12], (int)a[5], (int)a[18], (int)a[23], median(d)); l += b; if (k == 1) { snprintf(b, sizeof b, " (%.0f m/s spin %.0f off %.3f)", median(v), median(sp), median(e)); l += b; } } LOG("%-18s%s", q.who, l.c_str()); }
}

static void throwTests(const std::string& what = "") {
    if (what.compare(0, 3, "arm") == 0) { armTests(); if (what.compare(0, 4, "arms") != 0) return; }
    if (what.compare(0, 5, "trace") == 0) { Shape d = makeShape(1, 1, 1), l = makeShape(5, 37, 1); for (float sp : { 60.f, 120.f, 160.f, 230.f }) traceOne(d, 24, sp, 15); traceOne(l, 25, 159, 17); traceOne(l, 25, 240, 17); return; }
    std::vector<Shape> S; for (int k = 0; k < NKIND; k++) { S.push_back(makeShape(k, 1, 1)); Shape& s = S.back(); LOG("%-17s %4.0f g  %.0f x %.0f x %.0f mm  turning %.2f %.2f %.2f e-5", KIND[k].name, s.mass * 1000, s.half.x * 2000, s.half.y * 2000, s.half.z * 2000, s.I.r[0].x * 1e5f, s.I.r[1].y * 1e5f, s.I.r[2].z * 1e5f); }
    const Shape& D = S[1]; std::atomic<int> total{ 0 };
    // the slowest throw that still comes off the water once, against the tilt: the lab says about 20 degrees needs the least
    {
        const int NA = 10; float slow[NA][3]; static const float DN[3] = { 15, 20, 30 }; g_pool.parallelFor(NA * 3, [&](int i, int) { int a = i / 3; float lo = .5f, hi = 14; for (int k = 0; k < 9; k++) { float m = (lo + hi) / 2; Cast c; c.speed = m; c.tilt = 5 + a * 5.f; c.down = DN[i % 3]; c.spin = 70; Out o = cast(D, c, 0, .10f); total++; if (o.skips > 0) hi = m; else lo = m; } slow[a][i % 3] = hi; });
        LOG("slowest speed that skips once, basalt disc:"); for (int a = 0; a < NA; a++) LOG("  tilt %2d  coming down at 15: %5.2f  20: %5.2f  30: %5.2f m/s", 5 + a * 5, slow[a][0], slow[a][1], slow[a][2]);
    }
    auto table = [&](const char* title, const Shape& s, const std::vector<float>& xs, const std::vector<float>& ys, const char* xn, const char* yn, std::function<void(Cast&, float, float)> set) {
        std::vector<Out> o(xs.size() * ys.size()); g_pool.parallelFor((int)o.size(), [&](int i, int) { std::vector<float> a, b; for (int k = 0; k < 5; k++) { Cast c; set(c, xs[i % xs.size()], ys[i / xs.size()]); c.speed *= 1 + (k - 2) * .012f; c.tilt += (k - 2) * .35f; Out r = cast(s, c); a.push_back((float)r.skips); b.push_back(r.dist); total++; } o[i] = { (int)median(a), median(b), 0, 0 }; });
        LOG("%s (skips/meters, middle of 5)", title); std::string h = std::string("  ") + yn + " \\ " + xn; char b[64]; for (float x : xs) { snprintf(b, sizeof b, "%9.0f", x); h += b; } LOG("%s", h.c_str()); for (size_t j = 0; j < ys.size(); j++) { std::string l; snprintf(b, sizeof b, "  %8.0f    ", ys[j]); l = b; for (size_t i = 0; i < xs.size(); i++) { Out& q = o[j * xs.size() + i]; snprintf(b, sizeof b, "  %3d/%-3.0f", q.skips, q.dist); l += b; } LOG("%s", l.c_str()); }
    };
    std::vector<float> tilts = { 5, 10, 15, 20, 25, 30, 40 }, speeds = { 6, 9, 12, 15, 18, 22, 26 }, spins = { 0, 15, 30, 60, 100, 160, 230 };
    table("disc: tilt and speed, spin 80", D, tilts, speeds, "tilt", "speed", [](Cast& c, float x, float y) { c.tilt = x; c.speed = y; c.spin = 80; c.down = 5; });
    table("disc: spin and speed, tilt 15", D, spins, speeds, "spin", "speed", [](Cast& c, float x, float y) { c.spin = x; c.speed = y; c.tilt = 15; c.down = 5; });
    table("disc: tilt and spin at 24 m/s", D, tilts, spins, "tilt", "spin", [](Cast& c, float x, float y) { c.tilt = x; c.spin = y; c.speed = 24; c.down = 3; });
    table("disc: how steep and speed", D, { 0, 3, 6, 10, 15, 25, 40 }, speeds, "down", "speed", [](Cast& c, float x, float y) { c.down = x; c.speed = y; c.spin = 80; });
    table("disc: leaning to a side, wobble, 15 m/s", D, { -20, -12, -6, 0, 6, 12, 20 }, { 0, 5, 10, 20, 40 }, "roll", "wobble", [](Cast& c, float x, float y) { c.roll = x; c.wobble = y; c.spin = 90; c.speed = 15; c.down = 5; });
    LOG("every kind: ordinary (12 m/s, spin 55), good (17, 110), perfect (26, 240)"); { std::vector<Out> o(NKIND * 3); g_pool.parallelFor(NKIND * 3, [&](int i, int) { std::vector<float> a, b, cv; for (int k = 0; k < 9; k++) { Shape s = makeShape(i / 3, 10 + k, 1); Cast c; int m = i % 3; c.speed = m == 0 ? 12 : m == 1 ? 17 : 26; c.spin = m == 0 ? 55 : m == 1 ? 110 : 240; c.down = m == 0 ? 8 : 4; c.tilt = m == 2 ? 13 : 18; c.wobble = m == 0 ? 6 : m == 1 ? 2 : 0; Out r = cast(s, c); total++; a.push_back(r.skips); b.push_back(r.dist); cv.push_back(r.curve); } o[i] = { (int)median(a), median(b), 0, median(cv) }; }); for (int k = 0; k < NKIND; k++) LOG("  %-17s %3d/%-4.0f %3d/%-4.0f %3d/%-4.0f  drifts %.1f %.1f %.1f m", KIND[k].name, o[k * 3].skips, o[k * 3].dist, o[k * 3 + 1].skips, o[k * 3 + 1].dist, o[k * 3 + 2].skips, o[k * 3 + 2].dist, o[k * 3].curve, o[k * 3 + 1].curve, o[k * 3 + 2].curve); }
    {   // the best anybody could do: a search over everything the arm decides
        struct Best { int n = 0; Cast c; float d = 0; int kind = 0; u32 seed = 0; } best[8]; g_pool.parallelFor(8, [&](int w, int) { u32 r = 991 + w * 77; auto u = [&](float a, float b) { return a + (b - a) * (rndu(r) >> 8) / 16777216.f; }; for (int i = 0; i < 260; i++) { int kd = i % 3 == 0 ? 0 : i % 3 == 1 ? 1 : 5; u32 sd = 1 + (u32)u(0, 40); Cast c; c.speed = u(20, 27); c.spin = u(140, 250); c.tilt = u(6, 24); c.down = u(-1, 9); c.roll = u(-8, 8); if (best[w].n && i > 90) { Cast& q = best[w].c; kd = best[w].kind; sd = best[w].seed; c = q; c.speed = tmin(27.f, c.speed + u(-1, 1)); c.spin = tmin(250.f, c.spin + u(-15, 15)); c.tilt += u(-1.5f, 1.5f); c.down += u(-1, 1); c.roll += u(-2, 2); } Shape s = makeShape(kd, sd, 1); Out o = cast(s, c); total++; if (o.skips > best[w].n) { best[w].n = o.skips; best[w].c = c; best[w].d = o.dist; best[w].kind = kd; best[w].seed = sd; } } });
        for (Best& b : best) LOG("search: %d skips, %.0f m with %s %u: %.1f m/s spin %.0f tilt %.1f down %.1f roll %.1f", b.n, b.d, KIND[b.kind].name, b.seed, b.c.speed, b.c.spin, b.c.tilt, b.c.down, b.c.roll);
    }
    LOG("the same throws in wind (12 m/s and 20 m/s, disc)"); static const float WS[5] = { 0, 1, 2.5f, 5, 8 }; std::vector<Out> o(10); g_pool.parallelFor(10, [&](int i, int) { Waves lk; lk.setWind(WS[i / 2], .5f); std::vector<float> a, b; for (int k = 0; k < 15; k++) { Cast c; c.speed = i % 2 ? 20 : 12; c.spin = i % 2 ? 150 : 65; c.down = 5; Out r = cast(D, c, &lk, .85f, k * 3.7); total++; a.push_back(r.skips); b.push_back(r.dist); } o[i] = { (int)median(a), median(b), 0, 0 }; }); for (int i = 0; i < 5; i++) LOG("  wind %.1f: %d/%.0f  %d/%.0f", WS[i], o[i * 2].skips, o[i * 2].dist, o[i * 2 + 1].skips, o[i * 2 + 1].dist);
    {   // one throw, hit by hit
        Flight f; f.launch(&D, V(0, .85f, 0), V(0, -1.2f, -15), 18 * PI / 180, 0, 90, 0, V(0, 0, 0)); auto W = [](float, float, double) { Wet w = { 0, V(0, 0, 0) }; return w; }; auto G = [](float, float) { return -50.f; }; size_t seen = 0; for (int i = 0; i < 1500 && !f.over(); i++) { f.tick(W, G, 0); if (f.hits.size() > seen) { seen = f.hits.size(); Hit& h = f.hits.back(); vec3 up = qmat(f.q) * V(0, 1, 0); LOG("  hit %2d at %.2f s, %.1f m: %.1f m/s, down %.2f, up is %.2f %.2f %.2f, spin %.0f, %.0f N", (int)seen, h.t, -h.x.z, h.speed, h.down, up.x, up.y, up.z, f.spin(), h.force); } } LOG("  %d skips", f.skips);
    }
    LOG("%d throws", (int)total);
}

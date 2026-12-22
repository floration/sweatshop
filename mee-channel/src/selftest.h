// selftest.h - a bot with a steady swing fells every marked tree, and a few physics facts get checked.
#pragma once
#include <windows.h>
#include <thread>
#include <atomic>
#include "levels.h"
#include "swing.h"

// A steady swing: full backswing, turn round at once, pull all the way through. pause: seconds waited at the top.
static float botSwing(Swing& s, float tilt, float pause, float arc, float* secs) {
    s.tilt = tilt; s.th = 0.3f; s.om = 0; s.rest = 1.5f; s.stuck = false; float t = 0, wait = 0; int ph = 0; const float dt = 1 / 480.0f;
    for (; t < 6; t += dt) {
        float dr = ph == 0 ? 1.0f : ph == 1 ? 0.0f : -1.0f; if (ph == 0 && s.th > arc) ph = pause > 0 ? 1 : 2;
        if (ph == 1 && (wait += dt) > pause) ph = 2;
        if (s.step(dt, dr)) break;
    }
    if (secs) *secs = t; return s.energy();
}

static bool g_full = false;   // see testTree
struct Feller { // the way a careful person cuts: a notch past the middle on the stake side, then the back, a bit higher
    CutTree& t; float dir; int strokes = 0, faceN = 0, stuckN = 0; float vol = 0, E = 65, clock = 0;
    Feller(CutTree& c, float stake) : t(c), dir(stake) {}
    // how far out from the middle the first wood sits, along one line into the tree
    float depthAt(float ang, float lat, float y) { vec3 o = V(cosf(ang), 0, sinf(ang)), e = V(-o.z, 0, o.x); float R = t.half * 1.42f; vec3 s = o * R + e * lat + V(0, y, 0); float h = t.raycast(s, -o, R * 2); return h < 0 ? 1e9f : R - h; }
    // every place on the face it could hit, with what three kinds of stroke would free there. Kept, and only looked at again where wood has changed
    struct Cand { float d, v; int a; bool old; }; std::vector<Cand> cs; float kA = 1e9f, kL = 0, kY = 0; int nl = 0, nh = 0;
    static vec3 slope(vec3 o, int a) { float al = (a == 0 ? 45 : a == 1 ? 0 : 30) * DEG; return V(-o.x * cosf(al), -sinf(al), -o.z * cosf(al)); }
    void changed(float lat, float y) { float hw = 0.062f * t.wscale, rl = hw * 3, ry = 0.38f * t.scale; for (int l = -nl; l <= nl; l++) if (fabsf(l * hw * 0.9f - lat) < rl) for (int h = 0; h < nh; h++) if (fabsf(rowY(h) - y) < ry) cs[(size_t)(l + nl) * nh + h].old = true; }
    float kV = 0; float rowY(int h) const { return kY + kV * h / (nh - 1.0f); }
    bool blow(float ang, float limit, float y0, float vtop) { // the best single stroke on this face, tried dry first
        vec3 o = V(cosf(ang), 0, sinf(ang)), e = V(-o.z, 0, o.x); float hw = 0.062f * t.wscale, R = t.d.D * 0.5f;
        if (kA != ang || kL != limit || kY != y0 || kV != vtop) { kA = ang; kL = limit; kY = y0; kV = vtop; nl = tmax(1, (int)ceilf(R * 0.95f / hw / 0.9f)); nh = clampi((int)(vtop / (0.045f * t.scale)) + 1, 12, 64); cs.assign((size_t)(2 * nl + 1) * nh, Cand{ 0, 0, 0, true }); }
        auto look = [&](int l, int h) { Cand& c = cs[(size_t)(l + nl) * nh + h]; float lat = l * hw * 0.9f, y = rowY(h); c.old = false; c.v = 0; c.d = depthAt(ang, lat, y); if (c.d > 1e8f || c.d < limit) return; for (int a = 0; a < 3; a++) { vec3 dr = slope(o, a); Strike s = t.strike(o * c.d + e * lat + V(0, y, 0), dr, E, 1, true); if (!s.hit || s.glance || s.p.y + s.depth * dr.y < y0 - 0.05f * t.scale) continue; if (s.vol > c.v) { c.v = s.vol; c.a = a; } } };
        for (int l = -nl; l <= nl; l++) for (int h = 0; h < nh; h++) if (cs[(size_t)(l + nl) * nh + h].old) look(l, h);
        // keep the bottom of the cut a straight line: wood that sticks out past the rest goes first, or the hinge ends up thicker on one side
        float each = 0.00008f * t.scale * t.scale * t.scale * tmin(1.0f, t.d.D / 0.2f), front = -1e9f; for (int l = -nl; l <= nl; l++) for (int h = 0; h * 11 < 5 * (nh - 1); h++) { float d = cs[(size_t)(l + nl) * nh + h].d; if (d < 1e8f) front = tmax(front, d); }
        for (int tries = 0; tries < 40; tries++) {
            float bestV = 0; int bl = 0, bh = 0; for (int l = -nl; l <= nl; l++) for (int h = 0; h < nh; h++) { const Cand& c = cs[(size_t)(l + nl) * nh + h]; if (c.v <= bestV) continue; float v = c.v * expf(-tmax(0.0f, front - c.d) / (0.22f * R)); if (v > bestV) { bestV = v; bl = l; bh = h; } } if (bestV <= each) break;
            Cand& c = cs[(size_t)(bl + nl) * nh + bh]; float was = c.v; look(bl, bh); if (c.v < was * 0.8f) continue; float lat = bl * hw * 0.9f, y = rowY(bh); Strike s = t.strike(o * c.d + e * lat + V(0, y, 0), slope(o, c.a), E, 1); strokes++; vol += s.vol; stuckN += s.stuck; changed(lat, s.p.y); return true;
        }
        // nothing loose to take: open a fresh pair of kerfs where the wood stands furthest out
        float outer = limit, fl = 0, fy = y0; for (int h = 0; h < 5 && outer <= limit + 0.004f; h++) for (int l = -nl; l <= nl; l++) { float yy = y0 + (h & 1 ? -1 : 1) * ((h + 1) / 2) * 0.03f * t.scale, d = depthAt(ang, l * hw * 0.9f, yy); if (d < 1e8f && d > outer) { outer = d; fl = l * hw * 0.9f; fy = yy; } } if (outer <= limit + 0.004f) return false;
        float gap = tmin(0.045f * t.scale, t.d.D * 0.35f); float d2 = depthAt(ang, fl, fy + gap); if (d2 > 1e8f) d2 = outer;
        Strike a = t.strike(o * d2 + e * fl + V(0, fy + gap, 0), V(-o.x, -1, -o.z) * 0.7071f, E, 1), b = t.strike(o * outer + e * fl + V(0, fy, 0), -o, E, 1); strokes += 2; vol += a.vol + b.vol; stuckN += a.stuck + b.stuck; changed(fl, fy); return a.depth + b.depth > 0;
    }
    void settle(float secs) { if (secs < 1 && t.state == CutTree::STAND && t.ratio < 0.22f) return; for (float s = 0; s < secs && t.state != CutTree::FREE; s += 1 / 500.0f) { t.stepHinge(1 / 500.0f, clock += 1 / 500.0f); if (t.tilt() > 0.75f) t.release(); } }
    bool fell() {
        // the further the weight hangs to the wrong side, the further past the middle the notch has to go
        float R = t.d.D * 0.5f, y0 = tmax(0.55f, tmin(0.95f, 0.5f + R)), al = t.d.leanX * cosf(dir) + t.d.leanZ * sinf(dir), face = clampf(al - 0.35f * R, -0.55f * R, 0);
        for (int i = 0; i < 400000 && t.state == CutTree::STAND; i++) { if (!blow(dir, face, y0, t.d.D * 0.62f + 0.06f)) break; settle(0.1f); if (g_full && i % 2000 == 1999) if (FILE* p = fopen("obj\\full.log", "a")) { fprintf(p, "  ... %s %d strokes, %.0f liters, %.0f%% left, stress %.0f%%\n", SPEC[t.d.sp].name, strokes, vol * 1000, t.areaLeft * 100, t.ratio * 100); fclose(p); } }
        faceN = strokes; for (int i = 0; i < 400000 && t.state == CutTree::STAND; i++) { if (!blow(dir + PI, -R, y0 + 0.06f * R, t.d.D * 0.4f + 0.06f)) break; settle(0.1f); }
        settle(40); return t.state == CutTree::FREE;
    }
};

static std::atomic<bool> g_fail(false); typedef std::string Out;
static void say(Out& f, const char* fmt, ...) { char b[600]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); f += b; }
static void want(Out& f, bool ok, const char* fmt, ...) { char b[400]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); say(f, "%s %s\n", ok ? "ok  " : "FAIL", b); if (!ok) g_fail = true; }

static void testBasics(Out& f) {
    { // the swing itself
        Swing s; float t1, t2, t3, E1 = botSwing(s, 0.5f, 0, 2.2f, &t1); s.wind = 1; float E2 = botSwing(s, 0.5f, 0.9f, 2.2f, &t2); s.wind = 1; float E3 = botSwing(s, 0.5f, 0, 0.9f, &t3); s.wind = 1; s.haft = 0.90f; float E4 = botSwing(s, 0.5f, 0, 2.2f, 0);
        say(f, "     swing: flowing %.0f J in %.2f s, paused at the top %.0f J in %.2f s, half swing %.0f J in %.2f s, long haft %.0f J\n", E1, t1, E2, t2, E3, t3, E4); want(f, E1 > E2 * 1.08f && E1 > E3 * 1.6f && E4 > E1, "momentum pays: a flowing swing beats a paused one and a short one");
        s = Swing(); float e0 = 0, eN = 0; for (int i = 0; i < 12; i++) { float e = botSwing(s, 0.5f, 0, 2.2f, 0); if (!i) e0 = e; eN = e; } say(f, "     12 swings without a break: %.0f J down to %.0f J, breath %.2f\n", e0, eN, s.wind); want(f, eN < e0 * 0.93f, "hurrying tires you out");
    }
    { // fibers: one cut frees almost nothing, a second that meets it frees a chip, and a slant goes deeper than square across
        CutTree t; t.init(jobs()[3].t, V(0, 0, 0)); auto X = [&](float y) { return 0.4f - t.raycast(V(0.4f, y, 0), V(-1, 0, 0), 1); }; const vec3 slant = V(-0.7071f, -0.7071f, 0); float a = t.strike(V(X(0.9f), 0.9f, 0), V(-1, 0, 0), 65, 1, true).depth, b = t.strike(V(X(0.9f), 0.9f, 0), slant, 65, 1, true).depth;
        Strike s1 = t.strike(V(X(1.0f), 1.0f, 0), slant, 65, 1), s2 = t.strike(V(X(0.91f), 0.91f, 0), V(-1, 0, 0), 65, 1);
        say(f, "     pine at 65 J: square %.0f mm, slanted %.0f mm; first cut frees %.0f ml, second %.0f ml\n", a * 1000, b * 1000, s1.vol * 1e6, s2.vol * 1e6); want(f, b > a * 1.2f, "a slanted cut goes deeper"); want(f, s1.vol < s2.vol * 0.5f && s2.vol > 40e-6f, "a chip needs both ends cut"); want(f, s1.stuck, "a deep cut that frees nothing holds the bit");
    }
}
// The biggest trees take thousands of strokes. Normally the bot does the first few hundred for real, and a quick copy with oversized strokes shows how it falls.
// With a file called full.req they are all cut stroke by stroke; that is where the pars come from.
static void testTree(int j, Out& f) {
    LARGE_INTEGER q, c0, c1; QueryPerformanceFrequency(&q); QueryPerformanceCounter(&c0); const bool quick = j >= 5 && !g_full; float rate = 0;
    const Job& J = jobs()[j]; if (quick) { CutTree r; r.init(J.t, V(0, 0, 0)); Swing s; s.haft = J.haft; Feller b(r, J.stake * DEG); b.E = botSwing(s, 0.5f, 0, 2.2f, 0) * 0.93f; float R = J.t.D * 0.5f, y0 = tmin(0.95f, 0.5f + R); QueryPerformanceCounter(&c0); while (b.strokes < 250 && b.blow(b.dir, -0.2f * R, y0, J.t.D * 0.62f + 0.06f)) {} QueryPerformanceCounter(&c1); rate = b.vol / b.strokes; say(f, "     %s, life size: grid %dx%dx%d, %d strokes free %.1f liters, %.0f ml each, %.1f ms a stroke for the bot\n", SPEC[J.t.sp].name, r.nx, r.ny, r.nz, b.strokes, b.vol * 1000, rate * 1e6f, (c1.QuadPart - c0.QuadPart) * 1000.0f / q.QuadPart / b.strokes); want(f, rate > 30e-6f && b.strokes >= 250, "real strokes get through it"); }
    CutTree t; t.init(J.t, V(0, 0, 0), quick); Swing sw; sw.haft = J.haft; Feller b(t, J.stake * DEG); b.E = botSwing(sw, 0.5f, 0, 2.2f, 0) * 0.93f;
    say(f, "     %-14s D %.2f H %.0f  %.0f kg  com %.1f  grid %dx%dx%d  E %.0f J  intact stress %.0f%%\n", SPEC[J.t.sp].name, J.t.D, J.t.H, t.mass, t.comH, t.nx, t.ny, t.nz, b.E, t.ratio * 100); want(f, t.ratio < 0.5f, "stands on its own before anyone touches it");
    float rise = 0; bool down = b.fell(); float off = fabsf(wrapPi(t.bearing() - J.stake * DEG)) / DEG, ft = 0; if (down) { auto gr = [](float, float) { return 0.0f; }; for (; ft < 30 && t.state == CutTree::FREE; ft += 1 / 1000.0f) { t.stepFree(1 / 1000.0f, gr, nullptr); mat3 m; vec3 o; t.logFrame(m, o); rise = tmax(rise, (o + m.y * t.cutY).y); } }
    QueryPerformanceCounter(&c1); say(f, "       strokes %d (%d on the face), %.1f liters of chips, stuck %d, hinge left %.1f%%, off the stake %.1f deg, going for %.1f s, free %.1f s, end tilt %.0f deg, %.1f s of cpu\n", b.strokes, b.faceN, b.vol * 1000, b.stuckN, t.areaLeft * 100, off, t.goT, ft, t.tilt() / DEG, (c1.QuadPart - c0.QuadPart) / (float)q.QuadPart);
    want(f, down, "comes down"); want(f, off < 35, "falls to the side the notch is on"); want(f, t.tilt() > 70 * DEG, "ends up lying down"); want(f, rise < 2.0f + J.t.H * 0.05f, "is heavy: the cut end never gets higher than %.1f m", rise); if (!quick) want(f, b.strokes <= J.par * 1.5f, "par %d is within reach", J.par); else say(f, "     par %d; at that rate this much wood is %.0f strokes\n", J.par, b.vol / rate); if (g_full) { if (FILE* p = fopen("obj\\full.log", "a")) { fprintf(p, "%s: %d strokes (%d face), %.0f liters, %.1f deg off, %d stuck\n", SPEC[J.t.sp].name, b.strokes, b.faceN, b.vol * 1000, off, b.stuckN); fclose(p); } if (j >= 5) return; }
    // whoever misses the stake can aim a little to the other side next time: within 10 degrees has to be possible
    float aim = J.stake * DEG, err = wrapPi(t.bearing() - J.stake * DEG), best = off; int n = b.strokes, tries = 1; for (; tries < 6 && best > 10; tries++) { aim -= err * 0.7f; CutTree u; u.init(J.t, V(0, 0, 0), quick); Feller c(u, aim); c.E = b.E; if (!c.fell()) break; err = wrapPi(u.bearing() - J.stake * DEG); if (fabsf(err) / DEG < best) { best = fabsf(err) / DEG; n = c.strokes; } }
    want(f, best <= 10, "can be put on the stake: %.1f deg off on try %d, %d strokes", best, tries, n);   // the bot has no eye for fibers or for the hinge; people are asked to do better
}
static bool runSelftest(const char* path, int threads) { // every tree is its own test; the threads share them, biggest first
    g_fail = false; static Out out[NJOB + 1]; std::atomic<int> next(NJOB); std::vector<std::thread> th; SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS);
    for (int i = 0; i < threads; i++) th.emplace_back([&]() { for (int k; (k = next--) >= 0;) if (k == 0) testBasics(out[0]); else testTree(k - 1, out[k]); }); for (auto& t : th) t.join();
    FILE* f = fopen(path, "w"); if (!f) return false; for (auto& o : out) fputs(o.c_str(), f); fputs(g_fail ? "SELFTEST FAILED\n" : "SELFTEST PASSED\n", f); fclose(f); return !g_fail;
}

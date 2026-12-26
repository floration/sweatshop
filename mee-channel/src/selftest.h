// selftest.h - a bot with a steady swing fells every marked tree, and a few physics facts get checked.
#pragma once
#include <windows.h>
#include <thread>
#include <atomic>
#include "levels.h"
#include "swing.h"
#include "saw.h"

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
    // it swings from whichever side leaves room for the haft
    float hl = 0.6f; Strike hit(vec3 aim, vec3 dr, bool dry, int hand = 0) { if (!hand) { hand = 1; Strike a = t.strike(aim, dr, E, 1, true, 1, hl); if (a.haft) { Strike b = t.strike(aim, dr, E, 1, true, -1, hl); if (b.vol > a.vol || (b.vol == a.vol && b.depth > a.depth)) { hand = -1; a = b; } } if (dry) return a; } Strike s = t.strike(aim, dr, E, 1, dry, hand, hl); haftN += s.haft; return s; } int haftN = 0, stuckAt = 0, same = 0; vec3 lastA = { 0,0,0 }, lastB = { 0,0,0 };
    struct Cand { float d, v; int a; bool old; }; std::vector<Cand> cs; float kA = 1e9f, kL = 0, kY = 0; int nl = 0, nh = 0;
    static vec3 slope(vec3 o, int a) { float al = (a == 0 ? 45 : a == 1 ? 0 : 30) * DEG; return V(-o.x * cosf(al), -sinf(al), -o.z * cosf(al)); }
    void changed(float lat, float y) { float hw = t.bitW * t.wscale, rl = hw * 3, ry = 0.38f * t.scale; for (int l = -nl; l <= nl; l++) if (fabsf(l * hw * 0.9f - lat) < rl) for (int h = 0; h < nh; h++) if (fabsf(rowY(h) - y) < ry) cs[(size_t)(l + nl) * nh + h].old = true; }
    float kV = 0; float rowY(int h) const { return kY + kV * h / (nh - 1.0f); }
    bool blow(float ang, float limit, float y0, float vtop) { // the best single stroke on this face, tried dry first
        vec3 o = V(cosf(ang), 0, sinf(ang)), e = V(-o.z, 0, o.x); float hw = t.bitW * t.wscale, R = t.d.D * 0.5f;
        if (kA != ang || kL != limit || kY != y0 || kV != vtop) { kA = ang; kL = limit; kY = y0; kV = vtop; nl = tmax(1, (int)ceilf(R * 0.95f / hw / 0.9f)); nh = clampi((int)(vtop / (0.045f * t.scale)) + 1, 12, 64); cs.assign((size_t)(2 * nl + 1) * nh, Cand{ 0, 0, 0, true }); }
        auto look = [&](int l, int h) { Cand& c = cs[(size_t)(l + nl) * nh + h]; float lat = l * hw * 0.9f, y = rowY(h); c.old = false; c.v = 0; c.d = depthAt(ang, lat, y); if (c.d > 1e8f || c.d < limit) return; for (int a = 0; a < 3; a++) { vec3 dr = slope(o, a); Strike s = hit(o * c.d + e * lat + V(0, y, 0), dr, true); if (!s.hit || s.glance || s.p.y + s.depth * dr.y < y0 - 0.05f * t.scale) continue; if (s.vol > c.v) { c.v = s.vol; c.a = a; } } };
        for (int l = -nl; l <= nl; l++) for (int h = 0; h < nh; h++) if (cs[(size_t)(l + nl) * nh + h].old) look(l, h);
        // keep the bottom of the cut a straight line: wood that sticks out past the rest goes first, or the hinge ends up thicker on one side
        float each = 0.00008f * t.scale * t.scale * t.scale * tmin(1.0f, t.d.D / 0.2f), front = -1e9f; for (int l = -nl; l <= nl; l++) for (int h = 0; h * 11 < 5 * (nh - 1); h++) { float d = cs[(size_t)(l + nl) * nh + h].d; if (d < 1e8f) front = tmax(front, d); }
        for (int tries = 0; tries < 40; tries++) {
            float bestV = 0; int bl = 0, bh = 0; for (int l = -nl; l <= nl; l++) for (int h = 0; h < nh; h++) { const Cand& c = cs[(size_t)(l + nl) * nh + h]; if (c.v <= bestV) continue; float v = c.v * expf(-tmax(0.0f, front - c.d) / (0.22f * R)); if (v > bestV) { bestV = v; bl = l; bh = h; } } if (bestV <= each) break;
            Cand& c = cs[(size_t)(bl + nl) * nh + bh]; float was = c.v; look(bl, bh); if (c.v < was * 0.8f) continue; float lat = bl * hw * 0.9f, y = rowY(bh); Strike s = hit(o * c.d + e * lat + V(0, y, 0), slope(o, c.a), false); strokes++; vol += s.vol; stuckN += s.stuck; changed(lat, s.p.y); return true;
        }
        // nothing loose to take: open a fresh pair of kerfs where the wood stands furthest out
        float outer = limit, fl = 0, fy = y0; for (int h = 0; h < 5 && outer <= limit + 0.004f; h++) for (int l = -nl; l <= nl; l++) { float yy = y0 + (h & 1 ? -1 : 1) * ((h + 1) / 2) * 0.03f * t.scale, d = depthAt(ang, l * hw * 0.9f, yy); if (d < 1e8f && d > outer) { outer = d; fl = l * hw * 0.9f; fy = yy; } } if (outer <= limit + 0.004f) return false;
        float gap = tmin(0.045f * t.scale, t.d.D * 0.35f); float d2 = depthAt(ang, fl, fy + gap); if (d2 > 1e8f) d2 = outer;
        // no room for the handle there: open the cut wherever there is some, furthest out first
        const vec3 down = V(-o.x, -1, -o.z) * 0.7071f; auto room = [&](float dd, float dd2, float ll, float yy) { Strike p = hit(o * dd + e * ll + V(0, yy, 0), -o, true), q = hit(o * dd2 + e * ll + V(0, yy + gap, 0), down, true); auto good = [](const Strike& s) { return s.hit && !s.haft && !s.glance && s.depth > 0.008f && s.depth < 0.12f; /* deeper means mostly through air */ }; return (int)good(p) + (int)good(q); };
        if (!t.quickT && !room(outer, d2, fl, fy)) {
            struct Pl { float d, l, y; }; std::vector<Pl> pl; for (int l = -nl; l <= nl; l++) for (int h = 0; h < nh; h++) { const Cand& c = cs[(size_t)(l + nl) * nh + h]; if (c.d < 1e8f && c.d > limit + 0.004f) pl.push_back({ c.d, l * hw * 0.9f, rowY(h) }); } std::sort(pl.begin(), pl.end(), [](const Pl& a, const Pl& b) { return a.d > b.d; });
            bool ok = false; for (const Pl& c : pl) { float q = depthAt(ang, c.l, c.y + gap); if (q > 1e8f) q = c.d; if (room(c.d, q, c.l, c.y)) { outer = c.d; d2 = q; fl = c.l; fy = c.y; ok = true; break; } } if (!ok) { stuckAt++; return false; }
        }
        Strike a = hit(o * d2 + e * fl + V(0, fy + gap, 0), V(-o.x, -1, -o.z) * 0.7071f, false), b = hit(o * outer + e * fl + V(0, fy, 0), -o, false); strokes += 2; vol += a.vol + b.vol; stuckN += a.stuck + b.stuck; changed(fl, fy);
        if (len(a.p - lastA) + len(b.p - lastB) < 1e-4f) { if (++same > 20) { stuckAt++; if (FILE* p = g_full ? fopen("obj\\full.log", "a") : 0) { fprintf(p, "  !!! no progress on %s: at %.2f out, %.2f along, %.2f high; hits %.2f %.2f %.2f depth %.3f and %.2f %.2f %.2f depth %.3f, handle %d %d\n", SPEC[t.d.sp].name, outer, fl, fy, a.p.x, a.p.y, a.p.z, a.depth, b.p.x, b.p.y, b.p.z, b.depth, a.haft, b.haft); fclose(p); } return false; } } else same = 0; lastA = a.p; lastB = b.p; return a.depth + b.depth > 0;
    }
    void settle(float secs) { if (secs < 1 && t.state == CutTree::STAND && t.ratio < 0.22f) return; for (float s = 0; s < secs && t.state != CutTree::FREE; s += 1 / 500.0f) { t.stepHinge(1 / 500.0f, clock += 1 / 500.0f); if (t.tilt() > 0.75f) t.release(); } }
    bool fell() {
        // the further the weight hangs to the wrong side, the further past the middle the notch has to go
        float R = t.d.D * 0.5f, y0 = tmax(0.55f, tmin(0.95f, 0.5f + R)), al = t.d.leanX * cosf(dir) + t.d.leanZ * sinf(dir), face = clampf(al - 0.35f * R, -0.55f * R, 0);
        for (int i = 0; i < 400000 && t.state == CutTree::STAND; i++) { if (!blow(dir, face, y0, t.d.D * 0.62f + 0.06f)) break; settle(0.1f); if (g_full && i % 2000 == 1999) if (FILE* p = fopen("obj\\full.log", "a")) { fprintf(p, "  ... %s %d strokes, %.0f liters, %.0f%% left, stress %.0f%%\n", SPEC[t.d.sp].name, strokes, vol * 1000, t.areaLeft * 100, t.ratio * 100); fclose(p); } }
        faceN = strokes; for (int i = 0; i < 400000 && t.state == CutTree::STAND; i++) { if (!blow(dir + PI, -R, y0 + 0.06f * R, t.d.D * 0.4f + 0.06f)) break; settle(0.1f); }
        // no room for the handle left from straight behind: step round and come in from the sides
        for (int turn = 0; turn < 3 && !t.quickT; turn++) for (float off : { 0.5f, -0.5f, 1.0f, -1.0f, 0.0f }) for (int i = 0; i < 400000 && t.state == CutTree::STAND; i++) { if (!blow(dir + PI + off, -R, y0 + 0.06f * R, t.d.D * 0.4f + 0.06f)) break; settle(0.1f); }
        settle(40); return t.state == CutTree::FREE;
    }
};

static std::atomic<bool> g_fail(false); typedef std::string Out;
static void say(Out& f, const char* fmt, ...) { char b[600]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); f += b; }
static void want(Out& f, bool ok, const char* fmt, ...) { char b[400]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); say(f, "%s %s\n", ok ? "ok  " : "FAIL", b); if (!ok) g_fail = true; }

template<class P> static void carve(CutTree& t, P gone) { for (int j = 0; j < t.ny; j++) for (int k = 0; k < t.nz; k++) for (int i = 0; i < t.nx; i++) if (gone(V(t.X((float)i), t.Y((float)j), t.X((float)k)))) t.g[t.id(i, j, k)] = 0; t.touchAll(); t.version++; }
// Counted the slow, plain way, voxel by voxel, to check the graph: wood that hangs in the air
static int floating(const CutTree& t) {
    std::vector<u8> m(t.g.size(), 0); std::vector<size_t> st; const size_t A = t.nx, B = A * t.nz; auto up = [&](size_t i) { return t.above(i % B, (int)(i / B)); }; auto go = [&](size_t i) { if (!m[i] && t.g[i] >= 128) { m[i] = 1; st.push_back(i); } }; for (size_t c = 0; c < B; c++) { if (!up(c)) go(c); if (t.breakH.empty() || up(c + B * (t.ny - 1))) go(c + B * (t.ny - 1)); }
    while (!st.empty()) { size_t i = st.back(); st.pop_back(); int s = up(i); size_t x = i % A, z = i / A % t.nz, y = i / B; auto to = [&](size_t j) { if (up(j) == s) go(j); }; if (x) to(i - 1); if (x + 1 < A) to(i + 1); if (z) to(i - A); if (z + 1 < (size_t)t.nz) to(i + A); if (y) to(i - B); if (y + 1 < (size_t)t.ny) to(i + B); }
    int n = 0; for (size_t i = 0; i < m.size(); i++) n += t.g[i] >= 128 && !m[i]; return n;
}
static void testHold(Out& f) {
    const TreeDef& d = jobs()[3].t; const float R = d.D * 0.5f; auto flat = [](float, float) { return 0.0f; };
    { // a block cut free on all sides inside the trunk's face drops, and nothing is left hanging
        CutTree t; t.init(d, V(0, 0, 0)); auto box = [](vec3 q, vec3 a, vec3 b) { return q.x > a.x && q.x < b.x && q.y > a.y && q.y < b.y && q.z > a.z && q.z < b.z; }; const vec3 a = V(R - 0.10f, 1.0f, -0.05f), b = V(1, 1.14f, 0.05f); carve(t, [&](vec3 q) { return box(q, a - V(0.03f, 0.09f, 0.03f), b + V(0, 0.03f, 0.03f)) && !box(q, a, b); });
        int before = floating(t); t.analyze(); say(f, "     a block of %d voxels cut free: %d lumps came off, %d voxels still in the air\n", before, (int)t.pieces.size(), floating(t)); want(f, before > 200 && t.pieces.size() == 1 && floating(t) == 0, "wood that hangs on nothing comes off, in one lump"); if (t.pieces.empty()) return;
        Lump l; l.init(t, t.pieces[0]); float y = l.p.y, s = 0; for (; s < 15 && !l.rest; s += 1 / 300.0f) l.step(1 / 300.0f, &t, flat); float low = 1e9f; for (vec3 q : l.pts) low = tmin(low, (l.p + l.R * q).y); bool held = false; for (vec3 q : l.pts) held |= t.standing(l.p + l.R * q + V(0, -0.03f, 0)); say(f, "     it weighs %.2f kg, dropped %.0f cm and lay still after %.1f s\n", l.m, (y - l.p.y) * 100, s); want(f, l.rest && y - l.p.y > 0.03f && (low < 0.03f || held), "it falls until something holds it");
    }
    { // a cut that winds round like a screw: every flat slice keeps most of its wood, and still nothing holds the tree
        for (int k = 0; k < 2; k++) { CutTree t; t.init(d, V(0, 0, 0)); carve(t, [&](vec3 q) { float a = atan2f(q.z, q.x) / (2 * PI) + 0.5f, y = 0.8f + 0.3f * a; return fabsf(q.y - y) < 0.016f || (!k && q.x < 0 && fabsf(q.z) < 0.014f && q.y > 0.78f && q.y < 1.12f); }); t.analyze(); float least = 1; for (int j = (int)((0.75f - t.y0) / t.vy); t.Y((float)j) < 1.15f; j++) { int n = 0; for (int i = 0; i < t.nx * t.nz; i++) n += t.g[(size_t)j * t.nx * t.nz + i] >= 128; least = tmin(least, n * t.vx * t.vx / t.area0); }
            if (!k) { Feller b(t, 0); b.settle(25); say(f, "     screw cut: no slice under %.0f%% wood, going after %.1f s\n", least * 100, b.clock); want(f, !t.joined && t.state == CutTree::FREE && floating(t) == 0, "a tree cut through on a slope falls too"); }
            else { say(f, "     the same with the last step left uncut: load %.0f%%, sideways %.0f%%, %d splits, %s\n", t.ratio * 100, t.shearMax * 100, t.cracks, t.joined ? "joined" : "through"); } }
    }
    { // the haft needs room
        CutTree t; t.init(d, V(0, 0, 0)); const float x = R - 0.20f; Strike a = t.strike(V(R, 1, 0), V(-1, 0, 0), 60, 1, true, 1, 0.6f); carve(t, [&](vec3 q) { return q.x > x && fabsf(q.z) < 0.075f && fabsf(q.y - 1) < 0.07f; }); Strike b = t.strike(V(x, 1, 0), V(-1, 0, 0), 60, 1, true, 1, 0.6f); carve(t, [&](vec3 q) { return q.x > x && fabsf(q.y - 1) < 0.07f; }); Strike c = t.strike(V(x, 1, 0), V(-1, 0, 0), 60, 1, true, 1, 0.6f);
        say(f, "     bit goes in %.0f mm on the bark, %.0f mm at the end of a narrow hole, %.0f mm once it is open to the sides\n", a.depth * 1000, b.depth * 1000, c.depth * 1000); want(f, !a.haft && b.haft && b.depth < a.depth * 0.3f && !c.haft && c.depth > 0.01f, "the handle hits the sides of a narrow hole and needs an open one");
    }
}
static void testBasics(Out& f) {
    testHold(f);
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
    const Job& J = jobs()[j]; if (quick) { CutTree r; r.init(J.t, V(0, 0, 0)); Swing s; s.haft = J.haft; Feller b(r, J.stake * DEG); b.hl = J.haft; b.E = botSwing(s, 0.5f, 0, 2.2f, 0) * 0.93f; float R = J.t.D * 0.5f, y0 = tmin(0.95f, 0.5f + R); QueryPerformanceCounter(&c0); while (b.strokes < 250 && b.blow(b.dir, -0.2f * R, y0, J.t.D * 0.62f + 0.06f)) {} QueryPerformanceCounter(&c1); rate = b.vol / b.strokes; say(f, "     %s, life size: grid %dx%dx%d, %d strokes free %.1f liters, %.0f ml each, %.1f ms a stroke for the bot\n", SPEC[J.t.sp].name, r.nx, r.ny, r.nz, b.strokes, b.vol * 1000, rate * 1e6f, (c1.QuadPart - c0.QuadPart) * 1000.0f / q.QuadPart / b.strokes); want(f, rate > 30e-6f && b.strokes >= 250, "real strokes get through it"); }
    CutTree t; t.init(J.t, V(0, 0, 0), quick); Swing sw; sw.haft = J.haft; Feller b(t, J.stake * DEG); b.hl = J.haft; b.E = botSwing(sw, 0.5f, 0, 2.2f, 0) * 0.93f;
    say(f, "     %-14s D %.2f H %.0f  %.0f kg  com %.1f  grid %dx%dx%d  E %.0f J  intact stress %.0f%%\n", SPEC[J.t.sp].name, J.t.D, J.t.H, t.mass, t.comH, t.nx, t.ny, t.nz, b.E, t.ratio * 100); want(f, t.ratio < 0.5f, "stands on its own before anyone touches it");
    float rise = 0; bool down = b.fell(); float off = fabsf(wrapPi(t.bearing() - J.stake * DEG)) / DEG, ft = 0; if (down) { auto gr = [](float, float) { return 0.0f; }; for (; ft < 30 && t.state == CutTree::FREE; ft += 1 / 1000.0f) { t.stepFree(1 / 1000.0f, gr, nullptr); mat3 m; vec3 o; t.logFrame(m, o); rise = tmax(rise, (o + m.y * t.cutY).y); } }
    QueryPerformanceCounter(&c1); say(f, "       strokes %d (%d on the face), %.1f liters of chips, stuck %d, hinge left %.1f%%, off the stake %.1f deg, going for %.1f s, free %.1f s, end tilt %.0f deg, %.1f s of cpu\n", b.strokes, b.faceN, b.vol * 1000, b.stuckN, t.areaLeft * 100, off, t.goT, ft, t.tilt() / DEG, (c1.QuadPart - c0.QuadPart) / (float)q.QuadPart);
    int hang = floating(t); say(f, "       handle in the way %d times, %d lumps came off, %d splits along the grain, last solve %d rounds\n", b.haftN, (int)t.pieces.size(), t.cracks, t.solveIts); want(f, hang == 0, "nothing left hanging in the air (%d voxels)", hang);
    want(f, down, "comes down"); want(f, off < 35, "falls to the side the notch is on"); want(f, t.tilt() > 70 * DEG, "ends up lying down"); want(f, rise < 2.0f + J.t.H * 0.05f, "is heavy: the cut end never gets higher than %.1f m", rise); if (!quick) want(f, b.strokes <= J.par * 1.5f + 3,"par %d is within reach", J.par); else say(f, "     par %d; at that rate this much wood is %.0f strokes\n", J.par, b.vol / rate); if (g_full) { if (FILE* p = fopen("obj\\full.log", "a")) { fprintf(p, "%s: %d strokes (%d face), %.0f liters, %.1f deg off, %d stuck, handle in the way %d, no room left %d, %d lumps, %d splits, %d voxels hanging\n", SPEC[J.t.sp].name, b.strokes, b.faceN, b.vol * 1000, off, b.stuckN, b.haftN, b.stuckAt, (int)t.pieces.size(), t.cracks, hang); fclose(p); } if (j >= 5) return; }
    // whoever misses the stake can aim a little to the other side next time: within 10 degrees has to be possible
    float aim = J.stake * DEG, err = wrapPi(t.bearing() - J.stake * DEG), best = off; int n = b.strokes, tries = 1; for (; tries < 6 && best > 10; tries++) { aim -= err * 0.7f; CutTree u; u.init(J.t, V(0, 0, 0), quick); Feller c(u, aim); c.hl = J.haft; c.E = b.E; if (!c.fell()) break; err = wrapPi(u.bearing() - J.stake * DEG); if (fabsf(err) / DEG < best) { best = fabsf(err) / DEG; n = c.strokes; } }
    want(f, best <= 10, "can be put on the stake: %.1f deg off on try %d, %d strokes", best, tries, n);   // the bot has no eye for fibers or for the hinge; people are asked to do better
}
// ---- the saws, and the hatchet, the way somebody works who knows how: a notch a third of the way in on one side, then the back
struct SawBot {
    CutTree& t; float dir; int tool; bool big, wedges; float clock = 0, wind = 1, sharp = 0.9f, ms = 0, msMax = 0; int driven = 0, pinched = 0, cuts = 0, slow = 0; bool notch = true; SawDrive drv; vec3 at = { 0,0,0 };
    void sway(float dt) { if (t.ratio > 0.22f || t.pushN > 0 || t.state == CutTree::GOING || !t.wedges.empty()) for (int i = 0; i < 8 && t.state < CutTree::FREE; i++) { t.stepHinge(dt / 8, clock); if (t.tilt() > 0.75f || (t.tilt() > 0.45f && t.severed())) t.release(); } clock += dt; }
    SawCut::Why cut(float ang, float y, float slope, float depth, int hand) {
        vec3 o = V(cosf(ang), 0, sinf(ang)); SawCut c; c.start(t, o * t.Rat(ang, y) + V(0, y, 0), -o, slope, tool, big, hand); drv = SawDrive(); float w = 1, dt = 1 / 60.0f; clock += 5; cuts++; LARGE_INTEGER q, a, b; QueryPerformanceFrequency(&q);
        for (int i = 0; i < 60 * 900 && upright(); i++) {
            float grab = c.squeeze(t), can; if (tool == T_CHAIN) { can = drv.chain(dt, true, false, false, c.chord, grab, big); wind = 1; } else { float S = clampf(c.k.len - c.chord - 0.06f, 0, c.k.arm) * 0.5f; if (drv.x * w > S - 0.004f) w = -w; can = drv.hand(dt, w, c.k, c.chord, sharp, wind, grab); wind = clampf(wind + (0.055f - fabsf(drv.v) * sawTires(tool)) * dt, 0, 1); }
            QueryPerformanceCounter(&a); u32 ver = t.version; std::vector<int> rel; SawCut::Why r = c.advance(t, can * 30 / SPEC[t.d.sp].cutP, dt, grab, &rel, 0); QueryPerformanceCounter(&b); if (t.version != ver) { float m = (b.QuadPart - a.QuadPart) * 1000.0f / q.QuadPart; ms += m; msMax = tmax(msMax, m); slow++; } sway(dt); if (r != SawCut::FINE) return r; if (c.s >= depth) return SawCut::FINE; }
        return SawCut::FINE;
    }
    bool upright() const { return t.state < CutTree::FREE && t.tilt() < 0.12f; }
    void hammer(int blows) { if (!wedges) return; for (int k = 0; k < blows && upright(); k++) { driven += driveWedge(t, dir + PI + (k & 1 ? 0.45f : -0.45f)); for (int i = 0; i < 48; i++) sway(1 / 60.0f); } }
    void back(float ang, float y, float depth, int hand) { t.pushDir = dir; for (int i = 0; i < 12 && upright(); i++) { SawCut::Why r = cut(ang, y, 0, depth, hand); if (r != SawCut::PINCHED) return; pinched++; if (wedges) for (int k = 0; k < 4; k++) { driven += driveWedge(t, dir + PI + (k & 1 ? 0.45f : -0.45f)); clock += 0.8f; } else t.pushN = 380; for (int k = 0; k < 30; k++) sway(1 / 60.0f); if (!wedges && i > 3) return; } }
    bool fell() {
        const float D = t.d.D, y = D < 0.25f ? 0.7f : 0.8f; const bool two = tool == T_CHAIN && D > (big ? 1.4f : 0.55f); if (D < 0.25f) { t.pushN = 120; t.pushDir = dir; back(dir + PI, y, 1e9f, 1); }
        else { const float R = D * 0.5f, reach = two ? tmin(R * 0.98f, (big ? 1.5f : 0.6f) * 0.96f) : R, f = tmin(0.30f * D, R - sqrtf(tmax(0.0f, R * R - reach * reach))); /* no deeper than a bar can reach from both sides */ size_t was = t.pieces.size(); for (int h = 1; h >= (two ? -1 : 1); h -= 2) cut(dir, y, 0, f, h); for (int h = 1; h >= (two ? -1 : 1); h -= 2) cut(dir, y + f * 0.86f, 40 * DEG, 1e9f, h); notch = t.pieces.size() > was;
            for (int h = 1; h >= (two ? -1 : 1); h -= 2) back(dir + PI, y + 0.05f, D * 0.38f, h); hammer(8); /* wedges go in before the weight can close the cut */ for (int h = 1; h >= (two ? -1 : 1); h -= 2) back(dir + PI, y + 0.05f, D - f - 0.09f * D, h); hammer(36); if (!wedges) { /* no wedges: lean on it, and keep leaning while the rest gets sawn */ t.pushN = 380; t.pushDir = dir; for (int i = 0; i < 60 * 4 && upright(); i++) sway(1 / 60.0f); } for (float off : { 0.5f, -0.5f, 1.0f, -1.0f, 1.5f, -1.5f, 0.75f, -0.75f, 1.25f, -1.25f, 1.9f, -1.9f }) for (int h = 1; h >= -1; h -= 2) back(dir + PI + off, y + 0.05f, D * 0.62f, h); for (int h = 1; h >= -1; h -= 2) back(dir + PI, y + 0.05f, D * 0.98f, h); }
        t.pushN = 380; t.pushDir = dir; for (int i = 0; i < 60 * 25 && t.state != CutTree::FREE; i++) { if (wedges && upright() && i % 40 == 0) driven += driveWedge(t, dir + PI + (i % 80 ? 0.45f : -0.45f)); sway(1 / 60.0f); } t.pushN = 0; return t.state == CutTree::FREE;
    }
};
// how long a tree takes with a tool, in seconds: what the economy test in tour.h reckons with, checked against the bots here
static float secsFor(int tool, bool big, const TreeDef& d) {
    const float D = d.D, A = PI * 0.25f * D * D, soft = 30 / SPEC[d.sp].cutP; if (tool == T_MAUL) return 1e9f; if (tool <= T_AXE) { float n = 4 + 1500 * powf(D, 2.3f) * (0.4f + 0.6f / soft) * (tool == T_HATCHET ? 1.7f : 0.75f); return 6 + n * 1.9f; }
    const bool thin = D < 0.25f; float rate = tool == T_BOW ? 0.0027f : tool == T_CROSS ? 0.0050f : big ? 0.0250f : 0.0180f; if (tool == T_BOW && D > 0.42f) return 1e9f; if (tool == T_CROSS && D > 1.62f) return 1e9f; if (tool == T_CHAIN && D > (big ? 9.0f : 1.65f)) return 1e9f; return (thin ? 9 : 28 + 25 * D) + A * (thin ? 1.0f : 1.35f) / (rate * soft);
}
struct SawJob { int tool; bool big, wedges; TreeDef d; float stake; }; static const int NSAW = 17, LADDER = 12; static float g_secs[NSAW];   // from LADDER on: every tool on the same tree
static const SawJob* sawJobs() { static const SawJob S[NSAW] = {
    { T_HATCHET, false, false, { SP_BIRCH, 0.07f, 6, 0.02f, 0.01f, 31, 0, 0 }, 40 }, { T_HATCHET, false, false, { SP_ASPEN, 0.15f, 11, -0.01f, -0.02f, 32, 0, 0 }, 200 }, { T_AXE, false, false, { SP_PINE, 0.25f, 15, 0.02f, 0.01f, 33, 0, 0 }, 90 },
    { T_BOW, false, false, { SP_BIRCH, 0.14f, 10, 0.05f, 0.02f, 34, 0, 0 }, 10 }, { T_BOW, false, false, { SP_PINE, 0.34f, 20, -0.06f, 0.05f, 35, 0, 0 }, 100 }, { T_BOW, false, true, { SP_HICKORY, 0.30f, 17, 0.08f, 0.08f, 36, 0, 0 }, 250 },
    { T_CROSS, false, true, { SP_OAK, 0.60f, 21, -0.15f, 0.12f, 37, 0, 0 }, 70 }, { T_CROSS, false, true, { SP_SPRUCE, 1.40f, 55, 0.2f, -0.35f, 38, 0, 0 }, 180 }, { T_CHAIN, false, false, { SP_FIR, 0.20f, 14, 0.02f, 0.06f, 39, 0, 0 }, 30 },
    { T_CHAIN, false, true, { SP_FIR, 0.50f, 28, -0.10f, 0.10f, 40, 0, 0 }, 300 }, { T_CHAIN, false, true, { SP_SPRUCE, 1.10f, 48, 0.25f, 0.10f, 41, 0, 0 }, 120 }, { T_CHAIN, true, true, jobs()[7].t, 115 },
#define SAME { SP_PINE, 0.28f, 17, 0.03f, 0.01f, 51, 0, 0 }
    { T_HATCHET, false, false, SAME, 20 }, { T_AXE, false, false, SAME, 20 }, { T_BOW, false, false, SAME, 20 }, { T_CROSS, false, false, SAME, 20 }, { T_CROSS, false, true, { SP_SPRUCE, 1.10f, 48, 0.25f, 0.10f, 41, 0, 0 }, 120 } /* the chainsaw's tree from above */ }; return S; }
#undef SAME
static void testTool(int j, Out& f) {
    const SawJob& J = sawJobs()[j]; CutTree t; t.init(J.d, V(0, 0, 0)); float secs = 0; bool down = false; const char* nm = J.big ? "LONG BAR" : TOOLNAME[J.tool]; say(f, "     %s on %s, %.0f cm: ", nm, SPEC[J.d.sp].name, J.d.D * 100);
    if (J.tool <= T_AXE) { Swing s; s.haft = J.tool == T_AXE ? 0.75f : 0.42f; wield(s, J.tool); t.bitW = J.tool == T_AXE ? 0.062f : 0.045f; Feller b(t, J.stake * DEG); b.hl = s.haft; float one = 0, sum = 0; for (int i = 0; i < 40; i++) { float o1 = 0, e1 = botSwing(s, 0.5f, 0, 2.2f, &o1); s.wind = tmin(1.0f, s.wind + 0.055f * (o1 + 0.5f)); if (i >= 20) { sum += e1 / 20; one += o1 / 20; } } b.E = sum * 0.9f; /* out of breath, the way it is after a while */ down = b.fell(); secs = b.strokes * (one + 0.5f) + 6; say(f, "%.0f J, %d strokes, ", b.E, b.strokes); }
    else { SawBot b = { t, J.stake * DEG, J.tool, J.big, J.wedges }; down = b.fell(); secs = b.clock; say(f, "%d cuts, pinched %d times, %d wedge blows, %.1f ms a step (worst %.0f), ", b.cuts, b.pinched, b.driven, b.ms / tmax(1, b.slow), b.msMax); want(f, b.notch, "the two cuts of the notch meet and a wedge of wood comes out"); }
    g_secs[j] = secs; float off = fabsf(wrapPi(t.bearing() - J.stake * DEG)) / DEG; say(f, "     %s: %.0f s (reckoned %.0f), hinge left %.1f%%, %.0f degrees off, state %d, tilt %.1f, load %.0f%%\n", nm, secs, secsFor(J.tool, J.big, J.d), t.areaLeft * 100, off, (int)t.state, t.tilt() / DEG, t.ratio * 100); want(f, down, "%s brings down a %.0f cm %s", nm, J.d.D * 100, SPEC[J.d.sp].name); want(f, off < 40, "it falls about where it should"); want(f, floating(t) == 0, "nothing left hanging in the air");
}
static bool runSelftest(const char* path, int threads) { // every tree is its own test; the threads share them, biggest first
    g_fail = false; static Out out[NJOB + 1 + NSAW]; std::atomic<int> next(NJOB + NSAW); std::vector<std::thread> th; SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS);
    for (int i = 0; i < threads; i++) th.emplace_back([&]() { for (int k; (k = next--) >= 0;) if (k == 0) testBasics(out[0]); else if (k > NJOB) testTool(k - NJOB - 1, out[k]); else testTree(k - 1, out[k]); }); for (auto& t : th) t.join();
    { Out& f = out[NJOB + NSAW]; const float* q = g_secs + LADDER; say(f, "     felling the same 28 cm pine: hatchet %.0f s, axe %.0f, bow saw %.0f, tree saw %.0f. A 110 cm spruce: tree saw %.0f, chainsaw %.0f\n", q[0], q[1], q[2], q[3], q[4], g_secs[10]); bool up = q[4] > g_secs[10] * 1.25f; for (int i = 0; i < 3; i++) up &= q[i] > q[i + 1] * (i == 2 ? 1.1f : 1.25f); /* on a thin tree most of the time with the two saws goes into walking round it. How fast they cut is checked in tour.h */ want(f, up, "every tool fells clearly faster than the one before"); }
    FILE* f = fopen(path, "w"); if (!f) return false; for (auto& o : out) fputs(o.c_str(), f); fputs(g_fail ? "SELFTEST FAILED\n" : "SELFTEST PASSED\n", f); fclose(f); return !g_fail;
}

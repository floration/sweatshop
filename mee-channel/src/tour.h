// tour.h - the whole game played through its real inputs without a window (--flow), and a round of pictures (--shots).
#pragma once
#include "game.h"
#include "selftest.h"

// A pretend hand on a mouse: aims, holds the button, pulls back, throws, at a person's speed.
struct Hand {
    Game& g; float dt = 1 / 60.0f; std::function<void()> onFrame; Hand(Game& q) : g(q) {}
    void clear() { memset(&g.in, 0, sizeof g.in); }
    void step() { g.update(dt, 1280, 720); if (onFrame) onFrame(); clear(); }
    void wait(float s) { for (float t = 0; t < s; t += dt) step(); }
    void press(int k) { g.in.hit[k] = g.in.key[k] = true; step(); }
    void look(vec3 p) { vec3 d = norm(p - (g.pos + V(0, 1.68f, 0))); g.yaw = atan2f(d.x, d.z); g.pitch = asinf(d.y); }
    void stand(CutTree& t, float ang, float dist) { g.pos = t.base + V(cosf(ang), 0, sinf(ang)) * (t.d.D * 0.55f + dist); g.pos.y = g.w.ground(g.pos.x, g.pos.z); g.vel = V(0, 0, 0); }
    // tl: slope of the stroke, degrees down. until: stop with the axe this far back (for pictures)
    bool stroke(vec3 aim, float tl, float speed = 3600, float until = -1) {
        look(aim); step(); look(aim); step(); if (g.hover < 0) return false; float sd = g.side(), t = 0; g.in.lhit = true; bool back = true; int before = strokes();
        for (; t < 4; t += dt) { g.in.ldown = true; if (back) { g.in.mdx = sd * speed * 0.8f * dt; if (g.sw.th > 2.15f) { back = false; if (until > 2) return true; } } else { float a = tl * DEG; g.in.mdx = -sd * speed * cosf(a) * dt; g.in.mdy = speed * sinf(a) * dt; if (until >= 0 && g.sw.th < until) return true; } step(); if (strokes() != before) break; }
        for (int i = 0; i < 120 && g.sw.stuck; i++) { g.in.ldown = true; g.in.mdx = sd * speed * dt; step(); } step(); return strokes() != before;
    }
    int strokes() { int n = 0; for (Live* l : g.live) n += l->strokes; return n; }
};

static bool runFlow(Game& g) { // start, first tree with nothing but mouse movement, result card, save and load
    Hand h(g); bool ok = true; auto want = [&](bool c, const char* w) { LOG("%s %s", c ? "ok  " : "FAIL", w); if (!c) ok = false; }; h.wait(0.5f); want(g.sc == SC_TITLE, "starts on the title"); h.press(VK_RETURN); h.wait(0.3f); want(g.sc == SC_PLAY && g.job == 0, "a new start puts you on the trail");
    { vec3 p0 = g.pos; for (int i = 0; i < 60; i++) { g.in.key['W'] = true; h.step(); } want(len(g.pos - p0) > 1.5f, "W walks"); }
    g.pos.x = g.w.trees[g.w.jobTree[0]].p.x + 2; g.pos.z = g.w.trees[g.w.jobTree[0]].p.z; for (int i = 0; i < 300 && g.w.trees[g.w.jobTree[0]].live < 0; i++) { h.step(); Sleep(5); } want(g.w.trees[g.w.jobTree[0]].live >= 0, "the marked tree is ready when you get there"); if (!ok) return false;
    Live* l = g.live[g.w.trees[g.w.jobTree[0]].live]; float st = jobs()[0].stake * DEG; int guard = 0, miss = 0; float E = 0;
    for (; guard < 70 && l->t.state == CutTree::STAND; guard++) { bool bk = l->strokes >= 9; float an = bk ? st + PI : st; h.stand(l->t, an, 0.95f); int k = l->strokes % 3; float y = (bk ? 0.93f : 0.90f) + (k == 0 ? 0.055f : k == 1 ? 0.0f : 0.03f), lat = ((l->strokes / 3) % 3 - 1) * 0.02f; vec3 o = V(cosf(an), 0, sinf(an)), e = V(-o.z, 0, o.x); float peak = 0; h.onFrame = [&]() { peak = tmax(peak, g.sw.speed()); }; if (!h.stroke(l->t.base + V(0, y, 0) + e * lat, k == 1 ? 0.0f : 42.0f)) miss++; E = tmax(E, peak); h.onFrame = nullptr; h.wait(0.5f); }
    LOG("     first tree by mouse: %d strokes, %d missed, fastest head %.1f m/s, left %.0f%%", l->strokes, miss, E, l->t.areaLeft * 100); want(l->t.state != CutTree::STAND, "it goes"); h.stand(l->t, st + PI, 2.5f); for (int i = 0; i < 60 * 25 && g.sc != SC_CARD; i++) h.step(); want(g.sc == SC_CARD && g.job == 1, "the result card comes up"); LOG("     %d axes, %.0f degrees off, %d strokes", g.cardStars, g.cardOff, g.cardStrokes); want(!g.cardCrushed, "standing behind it is safe");
    strcpy(g.savePath, "obj\\flow.sav"); h.wait(1.2f); h.press(VK_RETURN); h.wait(0.2f); want(g.sc == SC_PLAY, "on to the next one"); g.save(); Game* b = new Game(); b->init(0, 0, g.fnt); strcpy(b->savePath, "obj\\flow.sav"); want(b->load() && b->job == 1 && b->live.size() == 1 && b->live[0]->t.state == CutTree::DOWN && b->live[0]->strokes == l->strokes, "progress survives closing the game"); b->savePath[0] = 0;
    { // quick blows, one right after the other, on the second tree; neither hand may miss
        g.savePath[0] = 0; for (int s = 0; s < 2; s++) { g.setHand = s; Live* q = g.liveOf(g.w.jobTree[1]); float an = jobs()[1].stake * DEG + s * PI; h.stand(q->t, an, 0.95f); h.wait(0.5f); int got = 0; for (int i = 0; i < 4; i++) got += h.stroke(q->t.base + V(0, i & 1 ? 0.90f : 0.96f, 0), i & 1 ? 0.0f : 42.0f); LOG("     %s-handed: %d of 4 quick blows landed", s ? "left" : "right", got); want(got == 4, "quick blows go where you point"); } g.setHand = 0; g.regrow(1);
    }
    // get caught under one
    g.savePath[0] = 0; for (int i = 0; i < 20; i++) h.step(); Live* m = g.liveOf(g.w.jobTree[1]); Feller f(m->t, jobs()[1].stake * DEG); f.E = 60; for (int i = 0; i < 90 && m->t.state == CutTree::STAND; i++) { if (!f.blow(f.dir, -1, 0.7f, 0.17f)) break; f.settle(0.1f); } m->strokes = f.strokes; bool caught = false; for (int i = 0; i < 60 * 40 && g.sc != SC_CARD; i++) { if (m->t.state != CutTree::DOWN) { float an = m->t.bearing(); g.pos = m->t.base + V(cosf(an), 0, sinf(an)) * 4; g.pos.y = g.w.ground(g.pos.x, g.pos.z); } h.step(); caught |= m->hitPlayer; } want(caught && g.sc == SC_CARD && g.cardStars == 0, "standing under it is not"); LOG(ok ? "FLOW PASSED" : "FLOW FAILED"); return ok;
}

static void runTour(Game& g, Renderer& r, int part) { // two halves, so two processes can share the work
    CreateDirectoryA("shots", 0); DWORD t00 = GetTickCount(); Hand h(g); int n = part == 2 ? 30 : 0; auto snap = [&](const char* name) { r.frame(g.fi); r.frame(g.fi); snprintf(r.shotPath, sizeof r.shotPath, "shots\\%02d_%s.png", ++n, name); r.frame(g.fi); auto tris = [](const std::vector<Draw>& v) { double n = 0; for (const Draw& d : v) n += (double)d.count * d.ninst / 3; return n / 1e6; }; LOG("%5.1f s  %s: %d instances, million triangles %.2f seen, %.2f + %.2f in the shadow maps", (GetTickCount() - t00) / 1000.0, name, (int)g.fi.inst.size(), tris(g.fi.main), tris(g.fi.sh[0]), tris(g.fi.sh[1])); };
    h.wait(1.5f); if (part == 1) snap("title"); g.newGame(); g.sc = SC_PLAY; g.black = 0; h.wait(0.4f); if (part == 1) snap("trail"); Live* l = 0;
    auto job = [&](int j) { g.job = j; g.haftI = Game::haftFor(j); g.home(); g.sw = Swing(); g.swing = false; g.black = 0; g.noteT = 0; for (int i = 0; i < 400; i++) h.step(); return g.liveOf(g.w.jobTree[j]); };
    auto pic = [&](const char* name) { g.black = 0; g.noteT = 0; g.update(0.0005f, 1280, 720); snap(name); };
    if (part == 1) {
    l = job(0); h.stand(l->t, jobs()[0].stake * DEG, 0.95f); h.look(l->t.base + V(0, 0.9f, 0)); h.wait(0.4f); snap("birch_idle");
    { // one stroke, frame by frame
        vec3 aim = l->t.base + V(0, 0.95f, 0); h.look(aim); h.step(); h.look(aim); h.step(); float sd = g.side(), next = 0.7f; bool back = true; g.in.lhit = true; for (int i = 0; i < 240 && !h.strokes(); i++) { g.in.ldown = true; if (back) { g.in.mdx = sd * 2900 * h.dt; if (g.sw.th > 2.1f) { back = false; next = 1.9f; } } else { g.in.mdx = -sd * 2700 * h.dt; g.in.mdy = 2400 * h.dt; } h.step(); if (back ? g.sw.th > next : g.sw.th < next) { LOG("  swing at %.2f, blend %.2f", g.sw.th, g.blend); snap(back ? "swing_back" : "swing_down"); next += back ? 0.7f : -0.6f; } } snap("swing_hit"); for (int i = 0; i < 60; i++) { g.in.ldown = true; g.in.mdx = sd * 2900 * h.dt; h.step(); } h.wait(0.4f);
    }
    { int made = 0; for (int i = 0; i < 5; i++) made += h.stroke(l->t.base + V(0, i & 1 ? 0.90f : 0.94f + 0.01f * i, 0), i & 1 ? 0.0f : 42.0f); LOG("five strokes without a pause: %d landed%s", made, made == 5 || l->t.state != CutTree::STAND ? "" : " MISSED"); } h.wait(0.3f); snap("birch_notch"); g.in.key['R'] = true; for (int i = 0; i < 40; i++) { g.in.key['R'] = true; g.in.mdx = 30 * sinf(i * 0.4f); g.update(1 / 60.0f, 1280, 720); } snap("hone"); h.clear(); h.wait(0.5f); }
    // bigger ones: most of the work done by the bot, then looked at through the player's eyes
    struct Sh { int j; int cuts; const char* a; const char* b; }; const Sh S[5] = { { 3, 110, "pine_notch", "pine_fall" }, { 4, 330, "oak_notch", "oak_fall" }, { 5, 48, "fir_notch", "fir_fall" }, { 6, 70, "spruce_notch", "spruce_fall" }, { 7, 100, "redwood_notch", "redwood_fall" } };
    if (part == 2) { // life-size strokes on the real redwood, and what one costs
        l = job(7); float st = jobs()[7].stake * DEG, R = l->t.d.D * 0.5f; Feller f(l->t, st); f.E = 72; LARGE_INTEGER q, a, b; QueryPerformanceFrequency(&q); while (f.strokes < 600 && f.blow(st, -0.2f * R, 0.95f, l->t.d.D * 0.62f + 0.06f)) {} l->strokes = f.strokes; g.sync(l); double ms[3] = {}; for (int i = 0; i < 20; i++) { float d = f.depthAt(st, i * 0.03f - 0.3f, 1.0f); QueryPerformanceCounter(&a); l->t.strike(V(cosf(st), 0, sinf(st)) * d + V(-sinf(st), 0, cosf(st)) * (i * 0.03f - 0.3f) + V(0, 1.0f, 0), V(-cosf(st), 0, -sinf(st)), 72, 1); QueryPerformanceCounter(&b); ms[0] += (b.QuadPart - a.QuadPart) * 1000.0 / q.QuadPart / 20; g.sync(l); QueryPerformanceCounter(&a); ms[1] += (a.QuadPart - b.QuadPart) * 1000.0 / q.QuadPart / 20; } LOG("one stroke on the redwood: %.1f ms for the wood, %.1f ms for its new surface (%d triangles)", ms[0], ms[1], l->cnt[0] / 3);
        h.stand(l->t, st + 0.35f, 1.5f); h.look(l->t.base + V(0, 1.1f, 0)); h.wait(0.5f); snap("redwood_600_strokes"); g.regrow(7);
    }
    Game::quick = true;
    for (const Sh& s : S) {
        if ((s.j >= 6) != (part == 2)) continue;
        l = job(s.j); float st = jobs()[s.j].stake * DEG; if (s.j == 7) { g.pos = l->t.base + V(cosf(st + 2.2f), 0, sinf(st + 2.2f)) * 17; g.pos.y = g.w.ground(g.pos.x, g.pos.z); h.look(l->t.base + V(0, 9, 0)); h.wait(0.2f); snap("redwood_whole"); }
        Feller f(l->t, st); f.E = 66; float R = l->t.d.D * 0.5f, y0 = tmax(0.55f, tmin(0.95f, 0.5f + R)); for (int i = 0; i < s.cuts && l->t.state == CutTree::STAND; i++) if (!f.blow(st, -0.2f * R, y0, l->t.d.D * 0.62f + 0.06f)) break; l->strokes = f.strokes; h.stand(l->t, st + 0.35f, 1.5f + R * 0.5f); h.look(l->t.base + V(0, y0 + 0.1f, 0)); h.wait(0.5f); snap(s.a);
        while (l->t.state == CutTree::STAND && f.strokes < 6000) { if (!f.blow(st, -0.2f * R, y0, l->t.d.D * 0.62f + 0.06f) && !f.blow(st + PI, -R, y0 + 0.06f * R, l->t.d.D * 0.4f + 0.06f)) break; f.settle(0.1f); } l->strokes = f.strokes; float D = tmin(26.0f, 3 + l->t.d.H * 0.26f); g.pos = l->t.base + V(cosf(st + 2.3f), 0, sinf(st + 2.3f)) * D; g.pos.y = g.w.ground(g.pos.x, g.pos.z);
        for (int i = 0; i < 1200 && l->t.tilt() < 0.55f; i++) { h.look(l->t.base + V(cosf(st), 0, sinf(st)) * (l->t.d.H * 0.22f) + V(0, l->t.d.H * 0.26f, 0)); h.step(); } snap(s.b); if (s.j == 3 || s.j == 7) { float hi = 0; struct Say { float& h; ~Say() { LOG("  the butt never rose more than %.1f m", h); } } say0{ hi }; for (int i = 0; i < 1500 && l->t.state != CutTree::DOWN; i++) { mat3 lm; vec3 lo; l->t.logFrame(lm, lo); vec3 bt = lo + lm.y * l->t.cutY; hi = tmax(hi, bt.y - g.w.ground(bt.x, bt.z)); h.look(l->t.base + V(cosf(st), 0, sinf(st)) * (l->t.d.H * 0.25f) + V(0, 2, 0)); h.step(); if (l->t.state == CutTree::FREE && l->t.tilt() > 1.45f && i % 7 == 0 && l->thudCd > 0.2f) { static int once = 0; if (once++ < 1 || (s.j == 7 && once < 40)) { once = 50; snap("impact"); } } } h.stand(l->t, st + PI * 0.75f, 1.4f + R); h.look(l->t.base + V(0, y0 - 0.1f, 0)); g.sc = SC_PLAY; h.wait(0.1f); g.sc = SC_PLAY; pic(s.j == 7 ? "redwood_stump" : "pine_stump"); for (int i = 0; i < 200 && g.sc != SC_CARD; i++) h.step(); h.wait(2.5f); snap("card"); }
        if (s.j == 5) { g.sc = SC_PAUSE; h.wait(0.4f); snap("pause"); g.inSet = true; h.wait(0.1f); snap("settings"); g.inSet = false; } g.sc = SC_PLAY; g.cardJob = -1; g.hurtT = 0;
    }
    if (part == 1) return; g.sc = SC_END; g.cardT = 14; h.wait(4); snap("end"); g.sc = SC_PLAY;
    LARGE_INTEGER q, a, b; QueryPerformanceFrequency(&q); job(6); for (int i = 0; i < 300; i++) r.frame(g.fi); vkDeviceWaitIdle(r.dev); QueryPerformanceCounter(&a); for (int i = 0; i < 100; i++) r.frame(g.fi); vkDeviceWaitIdle(r.dev); QueryPerformanceCounter(&b); LOG("gpu: %.2f ms a frame at 720p: shadows %.2f, scene %.2f, air %.2f, rest %.2f", (b.QuadPart - a.QuadPart) * 1000.0 / q.QuadPart / 100, r.gpuMs[0], r.gpuMs[1], r.gpuMs[2], r.gpuMs[3]); QueryPerformanceCounter(&a); h.wait(1); QueryPerformanceCounter(&b); LOG("cpu: %.2f ms a frame", (b.QuadPart - a.QuadPart) * 1000.0 / q.QuadPart / 60);
}

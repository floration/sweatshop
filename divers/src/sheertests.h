// sheertests.h - part of the self test: the cliff that goes straight down, from the outside, flown down every way there is, and every zone at night.
#pragma once

static void sheerTests(Renderer& R, Game& G) {
    FrameDesc fd; const float dt = 1.0f / 60; char nm[40]; G.botOn = true; G.set.suit = false; LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); G.buildLevel(PLUMB); QueryPerformanceCounter(&t1); G.lv = PLUMB; const World& w = G.world;
    LOG("sheer cliff, made in %.0f ms", (t1.QuadPart - t0.QuadPart) * 1000.0 / fq.QuadPart);
    { std::vector<Vtx> v; G.world.build(v); int bad = 0, n = 0; float worst = 0; auto P = [&](int i) { return V(v[i].x, v[i].y, v[i].z); };
      for (const Vtx& t : v) bad += !(fabsf(t.x) < 1e5f && fabsf(t.y) < 1e5f && fabsf(t.z) < 1e5f);
      for (int i = 0; i + 2 < w.nGround; i += 3 * 7) { vec3 c = (P(i) + P(i + 1) + P(i + 2)) * (1 / 3.0f), e = norm(cross(P(i + 1) - P(i), P(i + 2) - P(i))); if (len(c) > 7000) continue; n++; worst = tmax(worst, fabsf((w.terrain(c.x, c.z) - c.y) * e.y)); }
      LOG("  %d broken numbers, %d triangles asked, the ground is at most %.2f m from what is drawn", bad, n, worst); }
    // from the outside
    struct Eye { float a, b, y, ta, tb, ty; };
    static const Eye E[] = { { 2600, -900, 5200, 0, 200, 3600 }, { 3800, 600, 3000, 300, 1400, 3200 }, { 60, 40, 6900, 900, 900, 4500 }, { 700, -500, 6500, 0, -430, 5200 }, { 420, -520, 260, 0, -430, 200 }, { 900, 250, 900, 206, 0, 10 }, { 500, 300, 5200, 500, 2000, 4300 }, { 4500, 4600, 2600, 700, 4800, 1200 }, { 200, -1500, 7600, 800, 1500, 4000 } };
    auto at1 = [&](float a, float b, float y) { vec3 p = w.out * (a - w.edgeA) + w.side * b; p.y = y; return p; };
    G.startJump(); G.spyOn = true;
    for (int i = 0; i < (int)(sizeof E / sizeof E[0]); i++) { const Eye& e = E[i]; G.spyC = at1(e.a, e.b, e.y); G.spyAt = at1(e.ta, e.tb, e.ty); float g = w.ground(G.spyC.x, G.spyC.z) + 5; if (G.spyC.y < g) G.spyC.y = g; G.render(fd, dt); snprintf(nm, sizeof nm, "p0%c_outside", 'a' + i); shot(R, G, fd, nm); }
    G.spyOn = false;
    // on the edge, looking around
    static const float Q[4][2] = { { 0, -0.5f }, { 0.9f, -0.35f }, { -0.95f, -0.35f }, { 0.2f, -1.3f } };
    for (int i = 0; i < 4; i++) { G.startJump(); G.edYaw = G.edYawS = w.faceYaw + Q[i][0]; G.edPitch = G.edPitchS = Q[i][1]; Input in; memset(&in, 0, sizeof in); for (int k = 0; k < 30; k++) { G.update(dt, in); G.render(fd, dt); } snprintf(nm, sizeof nm, "p1%c_edge", 'a' + i); shot(R, G, fd, nm); }
    // doing nothing at all: how much air there is between him and the wall
    { G.startJump(); G.launch(0, 0); Input in; memset(&in, 0, sizeof in); float room = 1e9f, at = 0; int n = 0;
      while (n++ < 60 * 300 && G.ph == P_FREE) { G.update(dt, in); float a, b; w.toAB(G.pos.x, G.pos.z, a, b); float q = a - w.wallA(b, G.pos.y - 30, false); if (G.jumpT > 6 && G.alt() > 200 && q < room) { room = q; at = w.topY - G.pos.y; } if (n % 1200 == 0) LOG("    %.0f s: %.0f m down, %.0f m from the wall", G.jumpT, w.topY - G.pos.y, q); }
      LOG("  falling and nothing else: %.0f s, never closer to the wall than %.1f m (%.0f m down), hits %.0f m from the target", G.jumpT, room, at, G.landDist); }
    // down the middle and to the target, a full track straight out, and through the gorge in both suits
    static const char* const WAY[4] = { "down the middle", "a track straight out", "the gorge, slick", "the gorge, suit" };
    for (int q = 0; q < 4; q++) {
        G.set.suit = q == 3; G.botFind = -1; G.guideRun = q >= 2; G.botLine = q >= 2 ? 2 : 0; G.startJump(); int n = 0, k = 0; float tight = 1e9f; G.botNose = -17;
        while (n++ < 60 * 500 && G.ph != P_RESULTS) {
            Input in = G.botInput(); if (q == 1 && G.ph == P_FREE) { memset(&in, 0, sizeof in); in.track = true; in.act = G.alt() < 700; } Phase was = G.ph; G.update(dt, in); float a, b; w.toAB(G.pos.x, G.pos.z, a, b);
            if (G.ph == P_FREE && b > 1300 && b < 4300) tight = tmin(tight, tmin(a - w.wallA(b, G.pos.y, false), w.wallA(b, G.pos.y, true) - a));
            if (was != P_LANDED && G.ph == P_LANDED) LOG("    down at %.0f out, %.0f side", a, b);
            if (n % 3 == 0) G.render(fd, dt * 3); if (n % 30 == 0) { R.draw(fd); pump(); }
            if (G.ph == P_FREE && G.jumpT > 3 + k * 9 && k < 12) { if (q >= 2 || k < 4) { G.render(fd, dt); snprintf(nm, sizeof nm, "p%d%c_fly", q + 2, 'a' + k); shot(R, G, fd, nm); } LOG("    %.0f s: %.0f out %.0f side %.0f up, going %.0f across %.0f down, guide %.1f", G.jumpT, a, b, G.pos.y, len2d(G.vel), -G.vel.y, G.guideOn); k++; }
            if (was == P_CANOPY && G.ph == P_LANDED) { G.render(fd, dt); snprintf(nm, sizeof nm, "p%dz_landed", q + 2); shot(R, G, fd, nm); } }
        LOG("  %s: %s, %.0f s, pulled at %.0f m, landed %.0f m from a target%s, closest to a wall in the gorge %.0f m", WAY[q], G.neverPulled ? "CRASHED" : "alive", G.jumpT, G.pullAlt, G.landDist, G.splashed ? " in the water" : "", tight > 1e8f ? 0 : tight); }
    // to every ring
    G.guideRun = false;
    for (int i = 0; i < G.nFree; i++) { const Find f = w.finds[i];
        for (int s = 0; s < 2; s++) { G.set.suit = s; G.botFind = i; G.botNose = -17; G.startJump(); int n = 0, k = 0; float near1 = 1e9f;
            while (n++ < 60 * 220 && (G.ph == P_LEDGE || G.ph == P_FREE) && !G.got[i] && G.pos.y > f.p.y - 60) { Input in = G.botInput(); G.update(dt, in); float d = len(G.pos - f.p); near1 = tmin(near1, d);
                if (s == 0 && !k && G.ph == P_FREE && d < len(G.vel) * 1.4f) { k = 1; G.render(fd, dt); snprintf(nm, sizeof nm, "p6%c_ring", 'a' + i); shot(R, G, fd, nm); } if (n % 6 == 0) G.render(fd, dt * 6); if (n % 60 == 0) pump(); }
            LOG("  ring %-18s %s: %s, closest %.0f m, after %.0f s%s", findName(PLUMB, f.kind), s ? "suit " : "slick", G.got[i] ? "through it" : "missed", near1, G.jumpT, G.neverPulled ? ", CRASHED" : ""); } }
    G.botFind = -1; G.set.suit = false;
}

static void nightShots(Renderer& R, Game& G) {
    FrameDesc fd; const float dt = 1.0f / 60; char nm[40]; G.botOn = true;
    for (int l = 0; l < NLEVELS; l++) { G.buildLevel(l); G.lv = l;
        for (int d = 0; d < 2; d++) { G.set.night = d; G.botLine = 0; G.startJump(); int n = 0, k = 0;
            while (n++ < 60 * 500 && G.ph != P_RESULTS) { Input in = G.botInput(); G.update(dt, in); if (n % 4 == 0) G.render(fd, dt * 4); if (n % 60 == 0) { R.draw(fd); pump(); }
                const bool now1 = k == 0 ? G.ph == P_LEDGE && G.phT > 1 : k == 1 ? G.ph == P_FREE && G.jumpT > 14 : k == 2 ? G.ph == P_CANOPY && G.alt() < 160 : k == 3 ? G.ph == P_LANDED && G.phT > 0.6f : false;
                if (now1) { G.render(fd, dt); snprintf(nm, sizeof nm, "n%d%c_%s", l + 1, 'a' + k, d ? "night" : "day"); shot(R, G, fd, nm); k++; } if (d == 0 && k > 1) break; } } }
    for (int i = 0; i < NLEVELS; i++) G.goalMask[i] = i < 3 ? 7 : 0;
    G.goTitle(); G.openCareer(0); G.set.night = false;
    for (int i = 0; i < 4; i++) { Input in; memset(&in, 0, sizeof in); if (i == 1) in.right = true; static const int SEL[4] = { 0, 1, NLEVELS, PLUMB }; G.sel = SEL[i]; G.update(dt, in); G.render(fd, dt); snprintf(nm, sizeof nm, "n0%c_career", 'a' + i); shot(R, G, fd, nm); LOG("career: row %d, night %d", G.sel, G.set.night); }
    G.set.night = false;
}

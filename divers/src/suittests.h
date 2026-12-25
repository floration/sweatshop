// suittests.h - the tracking suit next to the slick: the same maneuvers in both, the bot and somebody with hands down every mountain in it, and what it looks like
#pragma once

static void suitPhys() {
    const float D = 180 / PI, dt = 1.0f / 120; const vec3 calm = V(0, 0, 0); LOG("slick and suit, side by side");
    { Phys a, b; wearSuit(b); int n = 0, diff = 0; for (const PhysName& k : PHYS_NAMES) { n++; diff += a.*k.at != b.*k.at; } LOG("  %d numbers, %d of them other ones in the suit", n, diff); }
    for (int s = 0; s < 2; s++) {
        Phys P; if (s) wearSuit(P); const char* who = s ? "suit " : "slick"; Body b; Fly f; auto rest = [&]() { memset(&f, 0, sizeof f); }; auto fly = [&](float sec) { for (int i = 0; i < (int)(sec / dt + 0.5f); i++) { b.step(P, f, calm, dt); f.mx = f.my = 0; } };
        auto say = [&](const char* n) { float s1 = len(b.vel), k = 0.5f * P.air_density * s1 * s1; LOG("  %s %-16s across %5.1f down %5.1f, glide %.2f, nose %4.0f, drag %.2f lift %.2f m2", who, n, len2d(b.vel), -b.vel.y, len2d(b.vel) / tmax(-b.vel.y, 1.0f), b.pitch * D, len(b.drag) / k, len(b.lift) / k); };
        rest(); b.reset(calm, V(0, -50, 0), 0); fly(25); say("box"); f.brake = 1; fly(20); say("spread out"); rest(); f.dive = 1; fly(25); say("dive");
        for (int d = 5; d >= -60; d -= d > -30 ? 5 : 10) { rest(); b.reset(calm, V(0, -50, 0), 0); f.track = true; f.my = d / D - P.track_pitch / D; fly(35); char n[32]; snprintf(n, sizeof n, "track, nose %d", d); say(n); }
        rest(); b.reset(calm, V(0, 1, -3.2f), 0); f.track = true; float at30 = -1; for (int i = 0; i < 120 * 60 && b.pos.y > -900; i++) { b.step(P, f, calm, dt); if (at30 < 0 && len2d(b.vel) > 30) at30 = i * dt; }
        LOG("  %s from the edge: 30 m/s across after %.1f s, 900 m down after %.1f s and %.0f m out", who, at30, b.t, len2d(b.pos)); fly(20); say("settled"); const Body keep = b;
        const float y0 = b.yaw, c0 = yawOf(b.vel); f.mx = 0.6f; float t10 = -1, t30 = -1;
        for (int i = 0; i < 120 * 6; i++) { b.step(P, f, calm, dt); f.mx = 0; float q = wrapAngle(b.yaw - y0) * D; if (t10 < 0 && q > 10) t10 = i * dt; if (t30 < 0 && q > 30) t30 = i * dt; if (i % 120 == 119) LOG("  %s asked for 34 to the right, after %d s: he points %.0f, travels %.0f", who, i / 120 + 1, q, wrapAngle(yawOf(b.vel) - c0) * D); }
        LOG("  %s   10 degrees around after %.2f s, 30 after %.2f", who, t10, t30);
        b = keep; f.my = -25 / D; float tp = -1; for (int i = 0; i < 120 * 4; i++) { b.step(P, f, calm, dt); f.my = 0; if (tp < 0 && b.pitch * D < P.track_pitch - 20) tp = i * dt; } LOG("  %s nose down 20 more after %.2f s", who, tp);
        b = keep; f.track = false; float sp = len2d(b.vel); fly(2); LOG("  %s let go: %.0f m/s across, two seconds later %.0f", who, sp, len2d(b.vel));
        rest(); f.dive = 1; b.reset(calm, V(0, -50, 0), 0); fly(12); rest(); f.track = true; float y1 = b.pos.y, up = -200, across = 0; for (int i = 0; i < 120 * 6; i++) { b.step(P, f, calm, dt); if (b.vel.y > up) { up = b.vel.y; across = len2d(b.vel); } }
        LOG("  %s out of a dive: falls %.0f m/s at the flattest with %.0f across, %.0f m lost in 6 s", who, -up, across, y1 - b.pos.y);
    }
    physTests(true);
}
static void suitGame(Game& G) {
    LOG("the bot and hands in the tracking suit"); Settings keep = G.set; bool bot = G.botOn; G.set.suit = true; cliffTests(G); guideTests(G);
    // back and forth on the edge, and nothing of the suit may stay behind in the slick
    G.set.suit = false; G.buildLevel(BASE); G.lv = BASE; G.startJump(); std::vector<float> y0 = G.routes.lowY[1]; Input in; memset(&in, 0, sizeof in); LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq);
    in.wear = 2; QueryPerformanceCounter(&t0); G.update(1 / 60.0f, in); QueryPerformanceCounter(&t1); float lower = 0; for (size_t i = 0; i < y0.size(); i++) lower += (y0[i] - G.routes.lowY[1][i]) / y0.size();
    LOG("  2 on the edge: suit %d, force %.2f, %.0f ms, the aggressive line lies %.0f m lower on average", G.set.suit, G.phys.track_force, (t1.QuadPart - t0.QuadPart) * 1000.0 / fq.QuadPart, lower);
    in.wear = 1; G.update(1 / 60.0f, in); Phys P; int off = 0; for (const PhysName& n : PHYS_NAMES) off += G.phys.*n.at != P.*n.at; LOG("  1 on the edge: suit %d, %d numbers off, lines %s", G.set.suit, off, y0 == G.routes.lowY[1] ? "the same as before" : "DIFFERENT");
    G.launch(0, 0); in.wear = 2; G.update(1 / 60.0f, in); LOG("  2 in the air: suit %d", G.set.suit); G.set = keep; G.botOn = bot; G.buildLevel(0); G.lv = 0;
}
static void suitShots(Renderer& R, Game& G) {
    FrameDesc fd; const float dt = 1.0f / 60; Settings keep = G.set; G.botOn = true; G.set.suit = false; G.buildLevel(BASE); G.lv = BASE; G.botLine = 1; G.startJump(); Input in; memset(&in, 0, sizeof in); auto go = [&](float s) { for (int i = 0; i < (int)(s * 60 + 0.5f); i++) { G.update(dt, in); G.render(fd, dt); in.wear = 0; } };
    go(1); shot(R, G, fd, "k0_slick"); in.wear = 2; go(0.6f); shot(R, G, fd, "k1_suit"); G.set.low = true; char nm[24]; int s = 0; const float when[6] = { 3, 12, 25, 40, 60, 80 }; G.guideRun = true;
    for (int n = 0; n < 60 * 200 && (G.ph == P_LEDGE || G.ph == P_FREE); n++) { in = G.botInput(); G.update(dt, in); G.render(fd, dt); if (G.ph == P_FREE && s < 6 && G.jumpT > when[s]) { snprintf(nm, sizeof nm, "k%d_fly", 2 + s++); shot(R, G, fd, nm); } }
    memset(&in, 0, sizeof in); go(4); shot(R, G, fd, "k8_canopy"); G.guideRun = false; for (int n = 0; n < 60 * 200 && !(G.ph == P_RESULTS && G.resT > 5); n++) { in = G.botInput(); G.update(dt, in); G.render(fd, dt); } shot(R, G, fd, "k9_results"); G.goTitle(); memset(&in, 0, sizeof in); go(0.5f); shot(R, G, fd, "ka_title"); G.set = keep; G.buildLevel(0); G.lv = 0;
}

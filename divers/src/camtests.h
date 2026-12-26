// camtests.h - the camera in a fast track: the same moments of the same jump with different settings, and how much of what is coming he hides
#pragma once

// tracks at many angles, held still and with a slightly restless mouse: how often the picture of him changes to another view and right back (within half a second)
struct Flick { int last = -1, before = -1, at = -999, changes = 0, back = 0; void see(int v, int n) { if (v == last) return; if (last >= 0) { changes++; if (v == before && n - at < 30) back++; } before = last; last = v; at = n; } };
static void holdTests(Game& G) {
    LOG("flicker between two views"); FrameDesc fd; const float dt = 1.0f / 60; Settings keep = G.set; int all[5] = {}; static const char* NAME[] = { "still", "restless mouse", "slow mouse", "turning", "rolling", "braking", "diving", "on his back" };
    for (int suit = 0; suit < 2; suit++) for (int how = 0; how < 8; how++) for (int p = 0; p < 15; p++) {
        G.set.suit = suit != 0; G.buildLevel(BASE); G.lv = BASE; G.startJump(); G.launch(0, 0); G.pos = G.world.at(1500, 0) + V(0, 2500, 0); Input q; memset(&q, 0, sizeof q); q.track = true; Flick f[5]; float nose = 0, when = 0; int c = 0;
        for (int n = 0; n < 60 * 20 && G.ph == P_FREE; n++) { q.my = n == 60 ? (p - 7) * 0.08f : 0; q.mx = 0; q.steer = q.roll = q.pitch = 0; q.flyBack = how == 7 && n == 240; float t = n * dt;
            if (n > 60) { if (how == 1) q.my += 0.026f * (sinf((n + 1) * 0.31f) - sinf(n * 0.31f)); if (how == 2) { q.my += 0.15f * (sinf(t * 1.1f + dt) - sinf(t * 1.1f)); q.mx = 0.01f * sinf(t * 1.7f); }
                if (how == 3) q.steer = sinf(t * 0.9f) > 0 ? 0.7f : -0.7f; if (how == 4) q.roll = sinf(t * 1.3f) > 0.3f ? 0.6f : sinf(t * 1.3f) < -0.3f ? -0.6f : 0; if (how == 5) q.pitch = -1; if (how == 6) q.pitch = 1; }
            G.update(dt, q); G.render(fd, dt); if (n < 50 || fd.spr.empty()) continue; int was = f[0].back;
            f[0].see(G.holdCam.raw, n); f[1].see(G.holdCam.view, n); f[2].see(G.holdDrone.raw, n); f[3].see(G.holdDrone.view, n); f[4].see((fd.spr[0].r + fd.spr[0].g * 256) / SPR_N, n); if (f[0].back > was) when = G.jumpT; nose += asinf(G.body.F.y) * 57.3f; c++; }
        for (int i = 0; i < 5; i++) all[i] += f[i].back;
        if (f[0].back || f[1].back || f[3].back || f[4].back) LOG("  %s %s, nose %3.0f: camera %d changes %d flickers, before %d and %d (last at %.1f s). Drone %d, before %d. Pose %d", suit ? "suit" : "slick", NAME[how], nose / tmax(c, 1), f[1].changes, f[1].back, f[0].changes, f[0].back, when, f[3].back, f[2].back, f[4].back); }
    LOG("  flickers in all: camera %d, before %d. Drone %d, before %d. Pose %d", all[1], all[0], all[3], all[2], all[4]); G.set = keep; G.buildLevel(0); G.lv = 0;
}

struct CamTry { const char* name; float on, head, tilt, size; };
static void camShots(Renderer& R, Game& G) {
    static const CamTry T[] = { { "c_now", 1, 0.44f, 0.14f, 1.74f } };
    LOG("camera in a track"); FrameDesc fd; const float dt = 1.0f / 60; Settings keep = G.set; G.botOn = G.guideRun = true; G.set.low = true; G.set.suit = false; G.buildLevel(BASE); G.lv = BASE; G.botLine = 1; G.startJump(); char nm[48]; int s = 0; const float when[3] = { 27, 46, 70 }; const float h0 = G.tvHead, t0 = G.tvTilt, s0 = G.tvSize;
    for (int n = 0; n < 60 * 200 && (G.ph == P_LEDGE || G.ph == P_FREE) && s < 3; n++) { Input in = G.botInput(); G.update(dt, in); G.render(fd, dt); if (G.ph != P_FREE || G.jumpT < when[s]) continue;
        for (const CamTry& t : T) { G.tvOn = t.on; G.tvHead = t.head; G.tvTilt = t.tilt; G.tvSize = t.size; for (int i = 0; i < 180; i++) G.render(fd, dt); snprintf(nm, sizeof nm, "q%d%s", s, t.name); shot(R, G, fd, nm);
            float x, y, hx, hy; vec3 p = G.pos + G.vel * 2.5f; bool in1 = G.project(p, x, y); G.project(G.pos, hx, hy); LOG("  %s: %.0f km/h, view %.2f, he is at %.0f, where he will be in 2.5 s at %.0f %.0f%s, camera %.2f m off, lens %.2f, looks %.0f down, he lies %.0f down", nm, len(G.vel) * 3.6f, G.trackView, hy, x, y, in1 ? "" : " (out)", len(G.camPos - G.pos), G.ty, -asinf(G.cF.y) * 57.3f, -asinf(G.body.F.y) * 57.3f); }
        G.tvOn = 1; G.tvHead = h0; G.tvTilt = t0; G.tvSize = s0; s++; }
    // the way there, and whole jumps: where his helmet sits, how far the camera jumps from one frame to the next, and how often the picture from behind changes its height
    for (int suit = 0; suit < 2; suit++) { G.set.suit = suit != 0; G.startJump(); int k = 0, c = 0, flick = 0, was = -1; float in = -1, lo = 9, hi = -9, jump = 0, clear = 9, turn = 0, wide = 0, pump = 0, ty0 = 0; vec3 lr = V(0, 0, 0), lf = lr; bool first = true;
        for (int n = 0; n < 60 * 200 && (G.ph == P_LEDGE || G.ph == P_FREE); n++) { Input b = G.botInput(); G.update(dt, b); G.render(fd, dt); if (G.ph != P_FREE || G.jumpT < 2) continue;
            if (in < 0 && G.trackView > 0.9f) { in = G.jumpT; LOG("  %s: all the way in after %.1f s at %.0f km/h, %.0f across", suit ? "suit" : "slick", in, len(G.vel) * 3.6f, len2d(G.vel) * 3.6f); }
            if (n % 90 == 0) LOG("      %5.1f s: %3.0f km/h across, %3.0f in all, ground %4.0f m: rush %.2f low %.2f, lens %.2f = %3.0f degrees up and down", G.jumpT, len2d(G.vel) * 3.6f, len(G.vel) * 3.6f, G.agl(), G.tvRush, G.tvLow, G.ty, 2 * atanf(G.ty) * 57.3f);
            wide = tmax(wide, G.ty); if (ty0 > 0) pump = tmax(pump, fabsf(G.ty - ty0)); ty0 = G.ty;
            if (!suit && k < 6 && G.jumpT > 3 + k * 2.5f) { snprintf(nm, sizeof nm, "r%d_in", k++); shot(R, G, fd, nm); }
            vec3 r = G.camPos - G.pos; if (!first) { jump = tmax(jump, len(r - lr)); turn = tmax(turn, acosf(clampf(dot(G.cF, lf), -1, 1)) * 57.3f); } lr = r; lf = G.cF; first = false; clear = tmin(clear, G.camPos.y - G.world.ground(G.camPos.x, G.camPos.z));
            if (G.trackView > 0.95f) { float bk = -dot(r, G.cF), up = dot(r, G.cU), h = G.headAt(up, bk, G.rideDown, G.ty); lo = tmin(lo, h); hi = tmax(hi, h); c++; int pic = fd.spr.empty() ? -1 : (fd.spr[0].r + fd.spr[0].g * 256) % SPR_N; int row = pic < 0 ? -1 : (int)SPR_VIEW[pic][0]; if (was >= 0 && row != was) flick++; was = row; } }
        LOG("    lens %.2f at the widest, changes %.4f a frame at most", wide, pump); LOG("    %d frames of it: helmet between %.2f and %.2f, camera moves at most %.2f m and turns %.1f degrees a frame, never lower than %.1f m over the ground, his picture changed height %d times", c, lo, hi, jump, turn, clear, flick); }
    // steep, turning hard, on his back, a flip and out of it
    G.set.suit = false; G.buildLevel(BASE); G.startJump(); G.launch(0, 0); G.pos = G.world.at(1500, 0) + V(0, 2500, 0); Input q; memset(&q, 0, sizeof q); q.track = true; auto go = [&](float sec) { for (int i = 0; i < (int)(sec * 60 + 0.5f); i++) { G.update(dt, q); G.render(fd, dt); q.mx = q.my = 0; q.flyBack = false; } };
    go(14); shot(R, G, fd, "s0_flat"); q.mx = 0.7f; go(0.5f); shot(R, G, fd, "s1_turn"); q.pitch = 1; go(5); shot(R, G, fd, "s2_steep"); q.pitch = 0; go(5); q.tuck = true; q.pitch = 1; go(0.5f); shot(R, G, fd, "s3_flip"); q.tuck = false; q.pitch = 0; go(1.2f); shot(R, G, fd, "s4_after"); go(3); q.flyBack = true; go(4); shot(R, G, fd, "s5_back");
    G.guideRun = false; G.set = keep; G.buildLevel(0); G.lv = 0;
}

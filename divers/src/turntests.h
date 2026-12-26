// turntests.h - from the edge into the track: how fast the view turns, for every way the player can have been looking when he jumped
#pragma once

static void turnShots(Renderer& R, Game& G) {   // the swing from in front of his face, and from straight behind, with a click for the track
    FrameDesc fd; const float dt = 1.0f / 60; char nm[48]; G.set.suit = false; G.buildLevel(BASE); G.lv = BASE; G.botOn = true;
    for (int a = 0; a < 2; a++) { Input in; memset(&in, 0, sizeof in); G.startJump(); G.phT = 1; G.edYaw = G.edYawS = G.yaw + (a ? 0.3f : 2.7f); G.edPitch = G.edPitchS = -0.25f; for (int i = 0; i < 30; i++) { G.update(dt, in); G.render(fd, dt); } G.leap(0); G.settle(0, 0); G.pops.clear();
        for (int i = 0, k = 0; i <= 176; i++) { if (i % 16 == 0) { snprintf(nm, sizeof nm, "y%d%c_swing", a, 'a' + k++); shot(R, G, fd, nm); } in.click = i == 60; G.update(dt, in); G.render(fd, dt); } }
    G.botOn = false; G.buildLevel(0); G.lv = 0;
}
static void turnTests(Game& G) {
    LOG("the camera from the edge into the track"); const float dt = 1.0f / 60; FrameDesc fd; Settings keep = G.set; G.set.suit = false; G.buildLevel(BASE); G.lv = BASE; G.botOn = true; float all = 0, allA = 0, sumS = 0; int runs = 0;
    static const float LOOK[3] = { -1.0f, -0.25f, 0.7f }, WHEN[4] = { 0.65f, 1.1f, 2.0f, 4.0f };
    for (int mode = 0; mode < 6; mode++) for (int p = 0; p < 3; p++) for (int a = 0; a < 8; a++) {      // modes 0-3: a click for the track at that time. 4: a front flip off the edge. 5: a bad exit
        G.startJump(); G.phT = 1; Input in; memset(&in, 0, sizeof in); G.edYaw = G.edYawS = G.yaw + a * PI / 4; G.edPitch = G.edPitchS = LOOK[p]; for (int i = 0; i < 30; i++) { G.update(dt, in); G.render(fd, dt); }
        float yaw0 = G.yaw; bool clicked = false; vec3 F = G.cF, R = G.cR, U = G.cU, w0 = V(0, 0, 0); float top = 0, topT = 0, acc = 0, accT = 0, nearest = 99, offBy = 0, settled = 0, roll = 0; char line[400] = ""; int n = 0, rock = 0; vec3 at0 = G.camPos, v0 = V(0, 0, 0); float push = 0, pushT = 0;
        G.leap(mode == 5 ? 0.9f : 0.0f, mode == 4 ? 1 : 0); G.settle(mode == 5 ? 0.9f : 0.0f, mode == 5 ? 0.6f : 0.0f);
        for (int i = 0; i < 60 * 7; i++) { memset(&in, 0, sizeof in); if (mode < 4 && !clicked && G.jumpT > WHEN[mode]) { in.click = true; clicked = true; } if (mode == 4 && G.jumpT < 0.9f) in.pitch = 1; G.update(dt, in); G.render(fd, dt); if (G.ph != P_FREE) break;
            vec3 w = (cross(F, G.cF) + cross(R, G.cR) + cross(U, G.cU)) * (0.5f / dt * 57.3f); float s = len(w), c = len(w - w0) / dt; F = G.cF; R = G.cR; U = G.cU; w0 = w; if (s > top) { top = s; topT = G.jumpT; } if (c > acc) { acc = c; accT = G.jumpT; } if (s > 40) settled = G.jumpT;
            { vec3 v = (G.camPos - at0) * (1 / dt); at0 = G.camPos; float q = i ? len(v - v0) : 0; v0 = v; if (q > push && G.jumpT < 4) { push = q; pushT = G.jumpT; } if (G.camPos.y < G.world.ground(G.camPos.x, G.camPos.z)) rock++; }
            float x, y; nearest = tmin(nearest, len(G.camPos - G.pos)); if (!G.project(G.pos, x, y)) offBy = 99; else offBy = tmax(offBy, tmax(fabsf(x / G.W - 0.5f) - 0.5f, fabsf(y / G.H - 0.5f) - 0.5f)); roll = tmax(roll, asinf(clampf(fabsf(G.cR.y), 0, 1)) * 57.3f);
            if (i % 12 == 0 && n < 360) n += snprintf(line + n, sizeof line - n, "%d ", (int)s); }
        if (mode < 4) { all = tmax(all, top); allA = tmax(allA, acc); sumS += top; runs++; }
        LOG("  %s, looked %3d around %3.0f up: turns %3.0f deg/s at most (%.1f s), starts and stops by %5.0f (%.1f s), over 40 until %.1f s, jerked %.1f m/s in a frame (%.1f s), %d frames in the rock, nearest %.1f m, off the picture by %.2f, tips %2.0f. Every 0.2 s: %s", mode == 4 ? "flip " : mode == 5 ? "ugly " : mode == 0 ? "0.65s" : mode == 1 ? "1.1 s" : mode == 2 ? "2.0 s" : "4.0 s", a * 45, LOOK[p] * 57.3f, top, topT, acc, accT, settled, push, pushT, rock, nearest, offBy, roll, line); }
    LOG("  without flips and bad exits: %.0f deg/s at most, %.0f on average, changes by %.0f at most", all, sumS / runs, allA); G.set = keep; G.botOn = false; G.buildLevel(0); G.lv = 0;
}

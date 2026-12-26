// splattests.h - hitting the ground in every way there is: numbers for thousands of places, pictures for a few
#pragma once

static const char* SPLAT_NAME[] = { "belly", "head", "back" };
// puts him right over the ground at a and b, moving with vel, his head along F and his back along U, and lets him hit it
static void splatAt(Game& G, float a, float b, vec3 F, vec3 U, vec3 vel, bool tree = false) {
    G.startJump(); G.launch(0, 0); G.ph = P_FREE; G.jumpT = 9; G.pos = G.world.at(a, b); G.pos.y = G.world.ground(G.pos.x, G.pos.z); G.vel = vel; G.yaw = yawOf(F); G.body.F = norm(F); G.body.U = norm(U - G.body.F * dot(U, G.body.F)); G.body.pos = G.pos; G.body.vel = vel;
    G.camPos = G.pos - norm(vel) * 4 + V(0, 1.5f, 0); G.camOff = G.camPos - G.pos; G.lookOff = norm(vel) * 10; G.neverPulled = G.crashed = true; G.landSink = len(vel); G.tumble.start(vel); G.landHard(tree, false); }
static void splatChecks(Game& G) {
    LOG("splats: %d in every zone", 1500); Input no; memset(&no, 0, sizeof no); FrameDesc fd; const float dt = 1 / 60.0f;
    for (int l = 0; l < NLEVELS; l++) { G.buildLevel(l); G.lv = l; int kinds[3] = {}, wet = 0, bad = 0, low = 0, leaves = 0, hidden = 0, under = 0, seen = 0; float off = 0, close = 99, steep = 1; size_t tris = 0;
        for (int i = 0; i < 1500; i++) { float a = rnd(30, G.world.aFoot + 300), b = rnd(-500, 500), h = rnd(0, 2 * PI), p = rnd(-1.5f, 0.4f), r = rnd(-PI, PI); vec3 F = dirFrom(h, p), s = V(cosf(h), 0, sinf(h)), U0 = cross(s, F), U = U0 * cosf(r) + s * sinf(r); splatAt(G, a, b, F, U, dirFrom(h, rnd(-1.4f, -0.4f)) * rnd(25, 85), i % 5 == 0);
            const Splat& S = G.splat; kinds[S.kind]++; if (S.wet) wet++; for (int k = 0; k < 90; k++) { G.update(dt, no); G.camera(dt); if (k % 30 == 0) { fd.dyn.clear(); Mesh M = { &fd.dyn }; S.draw(M, G.world); tris = tmax(tris, fd.dyn.size() / 3); } }
            float ok = len(S.N) + len(S.F) + S.at.x + S.at.y + S.at.z + G.camPos.x + G.camPos.y + G.camPos.z; if (!(fabsf(ok) < 1e7f) || fabsf(dot(S.N, S.F)) > 0.01f || fabsf(len(S.F) - 1) > 0.01f) bad++; steep = tmin(steep, S.N.y);
            off = tmax(off, fabsf(S.at.y - G.world.ground(S.at.x, S.at.z))); float d = len(G.camPos - S.at); close = tmin(close, d); if (G.camPos.y < G.world.ground(G.camPos.x, G.camPos.z) + 0.5f) low++; if (G.world.hitTree(G.camPos, 0.2f)) leaves++; if (dot(G.camPos - S.at, S.N) < 0.3f) under++;
            bool blocked = false; for (int k = 1; k < 10; k++) { vec3 q = G.camPos + (S.at + S.N * 0.4f - G.camPos) * (k / 10.0f); if (q.y < G.world.ground(q.x, q.z) || G.world.hitTree(q, 0)) blocked = true; } if (blocked) hidden++; else seen++; }
        LOG("  zone %d: belly %d, head %d, back %d, water %d. Wrong numbers %d, off the ground %.2f m, steepest %.2f, %d triangles at most. Camera: nearest %.1f m, in the ground %d, in a tree %d, behind the slope %d, something in between %d of %d", l + 1, kinds[0], kinds[1], kinds[2], wet, bad, off, steep, (int)tris, close, low, leaves, under, hidden, hidden + seen); }
    G.buildLevel(0); G.lv = 0;
}
static void splatShots(Renderer& R, Game& G) {
    FrameDesc fd; Input no; memset(&no, 0, sizeof no); const float dt = 1 / 60.0f; char nm[48]; struct Try { int lv, kind; float a, b; bool suit, all; const char* name; };
    static const Try T[] = { { 0, 0, -1, 40, false, true, "field_belly" }, { 0, 1, -1, 60, false, true, "field_head" }, { 0, 2, -1, 90, true, true, "field_back_suit" }, { BASE, 0, 700, 30, false, false, "slope_belly" }, { BASE, 1, 1300, -60, true, false, "slope_head_suit" }, { 3, 0, 300, 40, false, false, "snow_belly" }, { 1, 2, 300, 20, false, false, "mesa_back" }, { 2, 0, -2, 0, false, false, "water" } };
    LOG("splat pictures"); bool keep = G.set.suit; int n = 0;
    for (const Try& t : T) { G.buildLevel(t.lv); G.lv = t.lv; G.set.suit = t.suit; float a = t.a, b = t.b; if (a == -1) a = G.world.aFoot + 150; if (a == -2) { bool w = false; for (a = G.world.aFoot; a < G.world.aFoot + 1500 && !w; a += 20) for (b = -400; b < 400 && !w; b += 40) { vec3 p = G.world.at(a, b); G.world.ground(p.x, p.z, &w); } LOG("  water: %s", w ? "found" : "none there"); }
        for (int i = 0; i < 60; i++) { vec3 p = G.world.at(a, b); if (!G.world.hitTree(V(p.x, G.world.ground(p.x, p.z) + 1, p.z), 4)) break; b += 7; }
        float h = G.world.faceYaw; vec3 o = dirFrom(h, 0), up = V(0, 1, 0); splatAt(G, a, b, t.kind == 1 ? dirFrom(h, -1.4f) : dirFrom(h, -0.1f), t.kind == 2 ? -up : t.kind == 1 ? o : up, o * (t.kind == 1 ? 12.0f : 32.0f) - up * 48); LOG("  %s: %s, ground %.2f %.2f %.2f, slope %.2f, slid %.1f m", t.name, SPLAT_NAME[G.splat.kind], G.splat.ground.x, G.splat.ground.y, G.splat.ground.z, G.splat.N.y, G.splat.slide);
        static const int AT[] = { 2, 8, 13, 21, 38, 58, 150 }; int f = 0; for (int i = 0; i <= 150; i++) { G.update(dt, no); G.render(fd, dt); R.draw(fd); if (f < 7 && i == AT[f]) { if (t.all || f == 2 || f == 6) { snprintf(nm, sizeof nm, "x%d%c_%s", n, 'a' + f, t.name); shot(R, G, fd, nm); } f++; } }
        if (n == 0) { G.toResults(); for (int i = 0; i < 90; i++) { G.update(dt, no); G.render(fd, dt); } shot(R, G, fd, "x0z_results"); } n++; }
    G.set.suit = keep; G.buildLevel(0); G.lv = 0; G.goTitle();
}

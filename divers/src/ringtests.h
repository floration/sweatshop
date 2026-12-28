// ringtests.h - part of the self test: can every hidden ring really be reached, in the slick and in the suit, and what does each of them look like.
#pragma once

// tries one way to spread the rings after another and says how many of them can be flown, for the table in finds.inc
static void ringPick(Game& G, int many) {
    const float dt = 1.0f / 60; G.botOn = true; for (int l = 0; l < NLEVELS; l++) { int top = -1, best = 0; for (int s = 0; s < many && top < 800; s++) { G.trySalt = s; G.set.suit = false; G.buildLevel(l); G.lv = l; int ok = 0, clean = 0; float off = 0; std::string bad;
            for (int i = 0; i < G.nFree; i++) for (int w = 0; w < 2; w++) { G.set.suit = w == 1; G.botFind = i; G.startJump(); int n = 0; float near1 = 1e9f; while (n++ < 60 * 200 && (G.ph == P_LEDGE || G.ph == P_FREE)) { Input in = G.botInput(); G.update(dt, in); if (G.ph == P_FREE) near1 = tmin(near1, len(G.pos - G.world.finds[i].p)); if (G.got[i] && G.outBy() > G.world.finds[i].a + 150) break; } if (G.got[i] && !G.neverPulled) { ok += w ? 0 : 1; clean += w; off += near1; } else if (!w) { bad += " "; bad += FIND_NAME[G.world.finds[i].kind]; } }
            int v = ok * 100 + clean * 5 - (int)(off * 0.2f); LOG("  zone %d salt %2d: %d placed, slick reaches %d, suit %d, %.0f m off in all.%s", l + 1, s, G.nFree, ok, clean, off, bad.c_str()); if (v > top) { top = v; best = s; } if (ok == 8 && clean >= 7) break; }
        LOG("PICK zone %d: %d (%d)", l + 1, best, top); pump(); } G.botFind = -1; G.trySalt = -1; G.set.suit = false; }
static void ringTests(Renderer& R, Game& G, bool pics, int only) {
    FrameDesc fd; const float dt = 1.0f / 60; G.botOn = true; char nm[40]; int all = 0, hit = 0; LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq);
    for (int l = 0; l < NLEVELS; l++) { if (only >= 0 && l != only) continue; G.set.suit = false; QueryPerformanceCounter(&t0); G.buildLevel(l); QueryPerformanceCounter(&t1); G.lv = l; const World& w = G.world; LOG("rings, zone %d %s: %d of them, built in %.0f ms", l + 1, G.L().name, G.nFree, (t1.QuadPart - t0.QuadPart) * 1000.0 / fq.QuadPart);
        { std::vector<Vtx> v; G.world.build(v); int bad = 0; for (const Vtx& t : v) bad += !(fabsf(t.x) < 1e5f && fabsf(t.y) < 1e5f && fabsf(t.z) < 1e5f); for (float h : G.routes.top) bad += !(fabsf(h) < 1e5f); if (bad) LOG("  BROKEN NUMBERS in the world: %d", bad); }
        for (int i = 0; i < G.nFree; i++) { const Find f = w.finds[i]; std::string say;
            for (int s = 0; s < 2; s++) { G.set.suit = s == 1; G.foundMask[l] = 0; G.botFind = i; G.startJump(); int n = 0, k = 0; float near1 = 1e9f, up = 0, at = 0, over = 0, low = 1e9f; bool shotIn = false, dead = false; int others = 0;
                while (n++ < 60 * 200 && (G.ph == P_LEDGE || G.ph == P_FREE)) { Input in = G.botInput(); G.update(dt, in); if (G.ph != P_FREE) continue; float d = len(G.pos - f.p); if (d < near1) { near1 = d; up = G.pos.y - f.p.y; at = G.jumpT; over = G.agl(); } if (G.jumpT > 8 && !G.got[i]) low = tmin(low, G.agl()); G.render(fd, dt);
                    if (pics && s == 0) { if (!shotIn && G.jumpT > 3 && d < tmax(130.0f, len(G.vel) * 2.2f)) { shotIn = true; snprintf(nm, sizeof nm, "r%d%c_1in", l + 1, 'a' + i); shot(R, G, fd, nm); } if (shotIn && k == 0 && d < len(G.vel) * 0.45f) { k = 1; snprintf(nm, sizeof nm, "r%d%c_2at", l + 1, 'a' + i); shot(R, G, fd, nm); } } if (n % 60 == 0) pump(); }
                dead = G.neverPulled; for (int j = 0; j < G.nFree; j++) others += j != i && G.got[j]; if (s == 0) { all++; hit += G.got[i]; }
                char b[160]; snprintf(b, sizeof b, "   %s %s (%.1f m off, %+.1f up, %.0f over the ground, %.0f s in, lowest %.0f)%s%s", s ? "SUIT" : "SLICK", G.got[i] ? "through it" : "MISSED", near1, up, over, at, low, dead ? G.got[i] ? ", crashed after it" : ", CRASHED" : "", others ? ", took others on the way" : ""); say += b; }
            LOG("  %d %-18s%s", i + 1, FIND_NAME[f.kind], say.c_str());
            if (pics) { G.set.suit = false; G.startJump(); G.spyOn = true; vec3 h = norm(flat(f.n)); G.spyAt = f.p; G.spyC = f.p - h * 95 + f.right * 45 + V(0, 48, 0); float g = w.ground(G.spyC.x, G.spyC.z) + 34; if (G.spyC.y < g) G.spyC.y = g; G.render(fd, dt); snprintf(nm, sizeof nm, "r%d%c_3side", l + 1, 'a' + i); shot(R, G, fd, nm); G.spyOn = false; } }
        G.botFind = -1; }
    LOG("rings: %d of %d reached in the slick", hit, all); G.set.suit = false;
}

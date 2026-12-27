// phystest.h - numbers for how the rigid bodies behave: does a column topple as fast as a real one, does a stack stand
// still, does a heap come to rest without sinking into itself, do fast things go through floors, do parts that were just
// let go pop away from each other. Run with a 'p' in obj\selftest.
#pragma once

static bool testFlag(const char* file, char c);
static int looseBox(int item, vec3 half, vec3 pos, quat q, vec3 v = V(0, 0, 0)) {   // half: long, wide, thin
    int pi = addPiece(item, ITEMS[item].mat, half, pos, q, false); g_P[pi].wet = 0; g_P[pi].kick = v; g_P[pi].kickT = len2(v) > 0 ? 1.0f : 0; return pi;
}
static void physFrames(int n) { for (int i = 0; i < n; i++) { simFrame(1.0f / 60, 2, 1.0f / 120); g_ev.clear(); } }
static void whyAwake() {   // what keeps things from falling asleep, and a few of them by name
    int n = 0, fast = 0, spin = 0, dv = 0, dw = 0, moved = 0, air = 0, unj = 0, shown = 0; std::vector<char> any(g_B.size(), 0); for (const Contact& c : g_ct) if (c.ln > 0) { any[c.ba] = 1; if (c.bb >= 0) any[c.bb] = 1; }
    for (size_t k = 0; k < g_B.size(); k++) { const Body& b = g_B[k]; if (!b.alive || b.sleeping) continue; n++; const float R = tmax(0.1f, 0.5f * len(b.mx - b.mn)); if (len2(b.v) > .02f) fast++; if (len2(b.w) > .05f) spin++; if (len2(b.dv) > 9e-4f) dv++; if (len2(b.dw) * R * R > 9e-4f) dw++; if (b.anT < .05f) moved++; if (!any[k]) air++; if (!b.judged && (int)b.pcs.size() > BIG_BLOCK) unj++;
        if (shown < 4 && (k * 7919) % 13 == 0 && !b.pcs.empty()) { shown++; LOG("      %s: v %.3f w %.3f dv %.3f dw %.3f R %.2f still for %.2f s, y %.2f", ITEMS[g_P[b.pcs[0]].item].name, len(b.v), len(b.w), len(b.dv), len(b.dw), R, b.anT, b.x.y); } }
    LOG("      of %d awake: %d move fast, %d spin, %d going somewhere, %d turning over, %d not in place, %d touch nothing, %d big and not judged", n, fast, spin, dv, dw, moved, air, unj); }
// Does anything stop in mid-air while a building comes down? Steps the way the game does at a given frame rate (and speed: .25
// is slow motion), and counts things that were falling and stood still a frame later touching nothing, bad numbers caught, and
// things that sleep with nothing next to them.
static void pauseRun(int site, float fps, float speed, float secs) {
    buildSite(site); physFrames(60); g_nanFixes = 0;
    if (site == 32) for (int i = 0; i <= 5; i++) for (int j = 0; j < 4; j++) { const float z[4] = { 0, 264, 360, 624 }; blast(V(-15.24f + i * 6.096f, 1.8f, -24 + z[j] * INCH), 10); }
    else if (site == 8) for (int i = 0; i <= 3; i++) for (int j = 0; j <= 3; j++) blast(V(-11 + i * 7.3152f, 1.8f, -38 + j * 7.3152f), 15);
    else blast(V(0, 1, -10), 50);
    struct Was { u32 ser; float vy; }; std::vector<Was> was; float acc = 0, simmed = 0; const float step = 1.0f / 120; int halted = 0, worst = 0, worstAwake = 0, frames = 0; double t0 = qnow(); int floats = 0, slept = 0, looks = 0; float nextLook = 2;
    while (simmed < secs) { const float dt = speed / fps; was.resize(g_B.size()); for (size_t k = 0; k < g_B.size(); k++) { const Body& b = g_B[k]; was[k].ser = b.alive && !b.sleeping ? b.ser : 0; was[k].vy = b.v.y; }
        acc += dt; int n = 0; while (acc >= step && n < 5) { acc -= step; n++; } if (acc > step) acc = 0; const double s0 = g_simTime; simFrame(dt, n, step); simmed += (float)(g_simTime - s0); g_ev.clear(); frames++; if (frames > secs * fps / speed * 3) break;
        std::vector<char> touch(g_B.size(), 0); for (const Contact& c : g_ct) { if (c.ba < (int)touch.size()) touch[c.ba] = 1; if (c.bb >= 0 && c.bb < (int)touch.size()) touch[c.bb] = 1; }
        int h = 0, aw = 0; for (size_t k = 0; k < g_B.size(); k++) { const Body& b = g_B[k]; if (!b.alive) continue; if (!b.sleeping) aw++; if (k < was.size() && was[k].ser && was[k].ser == b.ser && was[k].vy < -2 && len2(b.v) < .01f) h++; } halted += h; worst = tmax(worst, h); worstAwake = tmax(worstAwake, aw);
        if (simmed >= nextLook) { nextLook += 2; looks++; std::vector<char> sl(g_B.size(), 0); for (size_t k = 0; k < g_B.size(); k++) if (g_B[k].alive && g_B[k].sleeping) { sl[k] = 1; g_B[k].sleeping = false; }
            rebuildDynGrid(); genContacts(0); std::vector<char> held(g_B.size(), 0); for (const Contact& c : g_ct) if (c.depth > -.03f) { held[c.ba] = 1; if (c.bb >= 0) held[c.bb] = 1; }
            for (size_t k = 0; k < sl.size(); k++) if (sl[k]) { g_B[k].sleeping = true; slept++; if (!held[k]) floats++; } g_ct.clear(); } }
    LOG("%s at %.0f fps%s: %d falling things stopped dead (at most %d in one frame, of up to %d moving), %d bad numbers caught, %d of %d sleepers hang in the air (%d looks), %.1f ms a frame", SITE_NAME[site], fps, speed < 1 ? " in slow motion" : "", halted, worst, worstAwake, g_nanFixes, floats, slept, looks, (qnow() - t0) / tmax(frames, 1));
}
static void pauseTest() {
    pauseRun(8, 60, 1, 6); pauseRun(8, 165, 1, 6); pauseRun(8, 60, .25f, 6); pauseRun(8, 25, 1, 6); pauseRun(32, 60, 1, 8); pauseRun(32, 144, 1, 8); pauseRun(2, 240, 1, 6);
}
// Does rubble come to rest for good, does that make it free, and does it come loose again when (and only when) it should?
static int hanging(int& resting) {   // things at rest with nothing within 3 cm of them
    std::vector<char> sl(g_B.size(), 0), held; for (size_t k = 0; k < g_B.size(); k++) if (g_B[k].alive && g_B[k].sleeping) { sl[k] = 1; g_B[k].sleeping = false; }
    rebuildDynGrid(); genContacts(0); held.assign(g_B.size(), 0); for (const Contact& c : g_ct) if (c.depth > -.03f) { held[c.ba] = 1; if (c.bb >= 0) held[c.bb] = 1; }
    int n = 0; resting = 0; for (size_t k = 0; k < sl.size(); k++) if (sl[k]) { g_B[k].sleeping = true; resting++; if (!held[k]) n++; } g_ct.clear(); return n; }
static void restTest() {
    auto state = [](const char* what, int frames) { memset(g_wakes, 0, sizeof g_wakes); memset(g_lost, 0, sizeof g_lost); memset(g_tm, 0, sizeof g_tm); int fake = 0; double t0 = qnow(); for (int f = 0; f < frames; f++) { simFrame(1.0f / 60, 2, 1.0f / 120); for (const SimEvent& e : g_ev) if (e.type == EV_SHATTER) fake++; g_ev.clear(); } double ms = (qnow() - t0) / frames;
        int aw = 0, sl = 0, st = 0; for (const Body& b : g_B) if (b.alive) { if (b.settled) st++; else if (b.sleeping) sl++; else aw++; } int rest, h = hanging(rest);
        LOG("   %-26s %5d moving %5d asleep %5d at rest; %.2f ms a frame (contacts %.2f solve %.2f rest %.2f struct %.2f topo %.2f); %d broke; woken: %d hit, %d lost support, %d nearby; %d hang; lost: %d gone %d replaced %d moved %d moving; %d hits on settled; %s, %d pieces of %d", what, aw, sl, st, ms, g_tm[1] / frames, g_tm[2] / frames, g_tm[3] / frames, g_tm[6] / frames, g_tm[0] / frames, fake, g_wakes[0], g_wakes[1], g_wakes[2], h, g_lost[1], g_lost[2], g_lost[3], g_lost[4], g_lost[5], g_heap ? "heap" : "fine", (int)g_P.size() - (int)g_freeP.size(), g_rubbleMax); };
    for (int on = 0; on < 2; on++) { g_restOn = on != 0; LOG("%s", on ? "---- settled things become scenery" : "---- without that"); g_rng = 4242;
        buildSite(32); physFrames(60); for (int i = 0; i <= 5; i++) for (int j = 0; j < 4; j++) { const float z[4] = { 0, 264, 360, 624 }; blast(V(-15.24f + i * 6.096f, 1.8f, -24 + z[j] * INCH), 10); }
        state("midrise 0-4 s", 240); state("4-8 s", 240); state("8-12 s", 240); state("12-16 s", 240); state("16-24 s", 480); state("24-32 s", 480);
        blast(V(-3, 1, -14), 2); state("2 kg in the pile, 2 s", 120); state("2-8 s after", 360); }
    // a table of blocks: take the bottom one away and everything on it must come down; a light tap must not set it off
    clearSite(); { std::vector<int> p; for (int k = 0; k < 6; k++) p.push_back(looseBox(IT_CMU, V(8, 4, 4) * INCH, V(0, .1016f + k * .2032f, 0), orientQ(0, 0))); recomputeTopology(); physFrames(480); int st = 0; for (int q : p) if (g_B[g_P[q].body].settled) st++;
        const float y0 = g_P[p[5]].pos.y; int chip = looseBox(IT_2X4, V(.05f, .0445f, .019f), V(0, 1.9f, 0), orientQ(0, 0)); recomputeTopology(); physFrames(90); int st2 = 0; for (int q : p) if (g_P[q].body >= 0 && g_B[g_P[q].body].settled) st2++; (void)chip;
        killPiece(p[0]); physFrames(180); LOG("stack of 6 blocks: %d at rest; %d still are after a chip lands on top; bottom one taken away: the top came down %.2f m (0.20 wanted)", st, st2, y0 - g_P[p[5]].pos.y); }
}
static void physTest() {
    // 1. a 6 m column leaning 5 degrees: how long until it lies down
    clearSite(); { const float L = 6; int pi = looseBox(IT_OAK8, V(L / 2, .15f, .15f), V(0, L / 2 * cosf(.0873f) + .15f * sinf(.0873f), 0), qmul(qaxis(V(0, 0, 1), -.0873f), orientQ(1, 0))); recomputeTopology();
        float t = 0; while (t < 12 && fabsf(mcol(g_P[pi].R, 0).y) > .17f) { physFrames(1); t += 1.0f / 60; if (!g_P[pi].alive) break; }
        float a = .0873f, w = 0, tt = 0; while (a < 1.4f) { w += 1.5f * 9.81f / L * sinf(a) / 2000; a += w / 2000; tt += 1.0f / 2000; } LOG("topple: a leaning 6 m column takes %.2f s to come down, a real one %.2f s", t, tt); }
    // 2. twelve loose blocks in a stack
    clearSite(); { int top = -1; for (int k = 0; k < 12; k++) top = looseBox(IT_CMU, V(8, 4, 4) * INCH, V((k & 1) * .02f, .1016f + k * .2032f, 0), orientQ(0, 0)); recomputeTopology(); vec3 p0 = g_P[top].pos; float buzz = 0;
        for (int f = 0; f < 480; f++) { physFrames(1); if (f > 60 && g_P[top].body >= 0) buzz = tmax(buzz, len(g_B[g_P[top].body].v)); } int awake = 0; for (const Body& b : g_B) if (b.alive && !b.sleeping) awake++;
        vec3 d = g_P[top].pos - p0; LOG("stack of 12: the top one moved %.1f mm sideways and %.1f mm down in 8 s, fastest %.3f m/s after the first second, %d still awake", 1000 * sqrtf(d.x * d.x + d.z * d.z), -1000 * d.y, buzz, awake); }
    // 3. a heap: 600 mixed parts dropped on one spot
    clearSite(); { g_rng = 777; static const int kinds[5] = { IT_CMU, IT_2X4, IT_PLY, IT_STONE, IT_DRYWALL }; for (int k = 0; k < 600; k++) { int it = kinds[k % 5]; vec3 h = V(ITEMS[it].L, ITEMS[it].w, ITEMS[it].t) * (INCH * .5f); if (it == IT_PLY || it == IT_DRYWALL) h.x *= .5f, h.y *= .5f; if (it == IT_2X4) h.x *= .6f;
            looseBox(it, h, V((k % 5 - 2) * .9f, 1.5f + (k / 25) * .7f, (k / 5 % 5 - 2) * .9f), qnorm(Q(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)))); } recomputeTopology();
        double t0 = qnow(); float rest = -1; for (int f = 0; f < 900; f++) { physFrames(1); int awake = 0; for (const Body& b : g_B) if (b.alive && !b.sleeping) awake++; if (awake == 0) { rest = f / 60.0f; break; } if (f == 899) rest = 99; if (f % 180 == 179) { LOG("   heap at %.0f s: %d awake; since the last line %d fell asleep, woken: %d by contact, %d by lost support, %d by a neighbor", (f + 1) / 60.0f, awake, g_wakes[3], g_wakes[0], g_wakes[1], g_wakes[2]); memset(g_wakes, 0, sizeof g_wakes); whyAwake(); } }
        double ms = qnow() - t0; for (Body& b : g_B) if (b.alive) { b.sleeping = false; } rebuildDynGrid(); genContacts(1.0f / 120); double sum = 0; float mxd = 0; int n = 0; for (const Contact& c : g_ct) { if (c.depth > 0) { sum += c.depth; n++; } mxd = tmax(mxd, c.depth); }
        float top = 0; int under = 0; for (const Piece& p : g_P) if (p.alive) { top = tmax(top, p.pos.y); if (p.pos.y < 0) under++; }
        LOG("heap of 600: all asleep after %.1f s; overlaps average %.1f mm, worst %.1f mm; %.2f m tall, %d under the ground; %.0f ms in all", rest, 1000 * sum / tmax(n, 1), 1000 * mxd, top, under, ms); }
    // 4. fast bricks against a floor that will not break
    clearSite(); { int fl = addPiece(IT_MACHINE, MT_MACHINE, V(6, 6, .05f), V(0, 3, 0), orientQ(0, 1), false); (void)fl; vec3 n = V(0, -1, 0); makeJoint(fl, -1, V(0, 2.95f, 0), n, V(1, 0, 0), V(0, 0, -1), 12, 12, J_WELD); std::vector<int> ps;
        for (int k = 0; k < 100; k++) { int it = k & 1 ? IT_DRYWALL : IT_CMU; ps.push_back(looseBox(it, it == IT_CMU ? V(8, 4, 4) * INCH : V(.6f, .6f, .00635f), V((k % 10 - 4.5f) * 1.1f, 6 + (k % 7) * .13f, (k / 10 - 4.5f) * 1.1f), it == IT_CMU ? orientQ(0, 0) : orientQ(0, 1), V(0, -35, 0))); }
        recomputeTopology(); for (int pi : ps) g_P[pi].hp = g_P[pi].hpMax = 1e9f; physFrames(60); int through = 0; for (int pi : ps) if (g_P[pi].alive && g_P[pi].pos.y < 2.95f && fabsf(g_P[pi].pos.x) < 6 && fabsf(g_P[pi].pos.z) < 6) through++;
        LOG("bullets: %d of 100 blocks and sheets at 35 m/s went through a 10 cm floor", through); }
    // 5. a sheathed, drywalled stud wall with every fastener let go at once: it should slump, not burst
    clearSite(); { g_org = V(0, 0, 0); studWall(0, 0, 192, 0, 0, 97.125f, 0, 0); sheathWall(IT_OSB, 0, 0, 192, 0, 97.125f, 3.5f, 3.9375f, 0, 0, 0); sheathWall(IT_DRYWALL, 0, 0, 192, 0, 97.125f, -.5f, 0, 0, 0, 0); recomputeTopology(); for (size_t j = 0; j < g_J.size(); j++) if (g_J[j].alive) unlinkJoint((int)j);
        float fast = 0; for (int f = 0; f < 9; f++) { physFrames(1); for (const Body& b : g_B) if (b.alive) fast = tmax(fast, tmax(len(b.pv), len(b.v))); } LOG("let go: the fastest part of a freed wall does %.2f m/s after 0.15 s (free fall alone gives 1.47)", fast); }
    // 6. a 30 t block dropped 4 m onto a four-story concrete frame
    clearSite(); { g_org = V(-6, 0, -6); const float B = 236; for (int s = 0; s < 4; s++) { float y = 12 + s * 126.0f; for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) { if (!s) putIn(IT_PIER, i * B - 40, 0, j * B - 40, i * B + 40, 12, j * B + 40, FM_NAILS, true); putIn(IT_COLUMN, i * B - 6, y, j * B - 6, i * B + 6, y + 120, j * B + 6, FM_NAILS, true); } putIn(IT_SLAB6, -8, y + 120, -8, B + 8, y + 126, B + 8, FM_NAILS, true); }
        recomputeTopology(); physFrames(60); int blk = looseBox(IT_JERSEY, V(1.4f, 1.4f, 1.6f), V(-3, 19, -3), orientQ(0, 0), V(0, -1, 0)); g_P[blk].hp = g_P[blk].hpMax = 1e9f; recomputeTopology(); std::string s; float slow = 99; for (int f = 0; f < 300; f++) { physFrames(1); if (!g_P[blk].alive) break; float v = g_P[blk].body >= 0 ? -g_B[g_P[blk].body].v.y : 0; if (f > 30 && g_P[blk].pos.y > 3) slow = tmin(slow, v); if (f % 20 == 0) { char b[40]; snprintf(b, sizeof b, "  %.1f m %.1f m/s", g_P[blk].pos.y, v); s += b; } }
        LOG("30 t through a frame (height, speed down, every third of a second):%s; slowest on the way %.1f m/s", s.c_str(), slow); }
    if (testFlag("selftest", 'x')) return;
    // 7. the same collapse twice over: how the midrise comes down against free fall
    buildSite(32); physFrames(120); memset(g_tm, 0, sizeof g_tm); std::vector<int> roof; float y0 = 0; for (size_t i = 0; i < g_P.size(); i++) if (g_P[i].alive && g_P[i].item == IT_SLAB6 && g_P[i].pos.y > 21) { roof.push_back((int)i); y0 = g_P[i].pos.y; }
    for (int i = 0; i <= 5; i++) for (int j = 0; j < 4; j++) { const float z[4] = { 0, 264, 360, 624 }; blast(V(-15.24f + i * 6.096f, 1.8f, -24 + z[j] * INCH), 10); }
    { std::string s; double t0 = qnow(); for (int f = 0; f <= 420; f++) { if (f % 30 == 0) { float y = 0; int n = 0; for (int r : roof) if (g_P[r].alive && g_P[r].item == IT_SLAB6) { y += g_P[r].pos.y; n++; } char b[40]; snprintf(b, sizeof b, " %.1f", n ? y / n : 0); s += b; } physFrames(1); }
      int awake = 0; for (const Body& b : g_B) if (b.alive && !b.sleeping) awake++; LOG("midrise with its base gone: roof height every half second from %.1f m:%s; %d awake at 7 s; %.1f ms a frame", y0, s.c_str(), awake, (qnow() - t0) / 421); whyAwake(); LOG("   %d pieces, %d contacts; ms a frame: topo %.1f contacts %.1f solve %.1f integrate %.1f damage %.1f struct %.1f", (int)(g_P.size() - g_freeP.size()), (int)g_ct.size(), g_tm[0] / 421, g_tm[1] / 421, g_tm[2] / 421, g_tm[3] / 421, g_tm[4] / 421, g_tm[6] / 421); }
}

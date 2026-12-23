// ubxtest.h - self-tests for the skies UniverseBox works out. Included by main.cpp.
#pragma once

static double tookUntil(const std::function<bool()>& done) {
    const double t0 = now_();
    for (int i = 0; i < 6000 && !done(); i++) {
        A.build(A.vpW / (float)A.vpH, 900);
        Sleep(5);
    }
    return now_() - t0;
}
static void ubxTest() {
    std::atomic<bool> go{ false };
    const int th = App::ubxThreads();
    // ---- the numbers
    for (int i = 0; i < NUBX; i++) {
        const float* u = UBX_PRESETS[i].v;
        std::vector<float> a, b;
        UbxLight l;
        const double t0 = now_();
        const bool ok = ubxBake(u, 768, 384, th, go, a, l);
        const double ms = (now_() - t0) * 1000;
        ubxBake(u, 768, 384, 3, go, b, l);
        double sum = 0, seam = 0, beside = 0, up = 0;
        float top = 0;
        int bad = 0;
        size_t at = 0;
        for (size_t k = 0; k < a.size(); k++) {
            bad += !(a[k] >= 0 && a[k] < 1000);
            sum += a[k];
            if (k < a.size() / 2) up += a[k];
            if (a[k] > top) top = a[k], at = k / 3;
        }
        for (int y = 0; y < 384; y++)
            for (int c = 0; c < 3; c++) {
                const float* r = &a[(size_t)y * 768 * 3 + c];
                seam += fabsf(tmin(r[0], 2.0f) - tmin(r[767 * 3], 2.0f));
                beside += fabsf(tmin(r[3], 2.0f) - tmin(r[0], 2.0f));
            }
        const float az = (at % 768 + .5f) / 768 * 360 - 180, el = 90 - (at / 768 + .5f) / 384 * 180;
        const bool there = l.strength > 0 && u[UX_EL] > 1;
        CHECK(ok && !bad && a == b && seam < beside * 2 + 4, "%s: mean %.3f, above %.3f, brightest %.1f at %.0f, %.0f, sun %.2f (%.2f %.2f %.2f), seam %.1f / %.1f, %.0f ms", UBX_PRESETS[i].name, sum / a.size(), up / a.size() * 2, top, az, el, l.strength, l.sun[0], l.sun[1], l.sun[2], seam, beside, ms);
        if (there) CHECK(fabsf(az - u[UX_AZ]) < 2 && fabsf(el - u[UX_EL]) < 2 && top > 5, "  its sun is where the knobs put it");
    }
    { // every knob at both ends, over a few starting points
        int bad = 0, n = 0;
        double worst = 0;
        std::string slow;
        for (int p : { 0, 4, 7 })
            for (int k = 0; k < UX_N; k++)
                for (int e = 0; e < 2; e++) {
                    float u[UX_N];
                    memcpy(u, UBX_PRESETS[p].v, sizeof u);
                    u[k] = e ? UBX_KNOB[k].hi : UBX_KNOB[k].lo;
                    std::vector<float> a;
                    UbxLight l;
                    const double t0 = now_();
                    ubxBake(u, 192, 96, th, go, a, l);
                    const double t = now_() - t0;
                    if (t > worst) worst = t, slow = UBX_KNOB[k].name;
                    int off = !(l.strength >= 0 && l.strength <= 1.5f);
                    for (float x : a) off += !(x >= 0 && x < 1000);
                    if (off) LOG("  %s, %s at its %s end: %d wrong", UBX_PRESETS[p].name, UBX_KNOB[k].name, e ? "far" : "near", off);
                    bad += off > 0;
                    n++;
                }
        CHECK(!bad, "every knob at both ends: %d skies, %d wrong, slowest %.0f ms (%s)", n, bad, worst * 1000, slow.c_str());
        for (int p = 0; p < NUBX; p++)
            for (int k = 0; k < UX_N; k++)
                if (UBX_PRESETS[p].v[k] < UBX_KNOB[k].lo || UBX_PRESETS[p].v[k] > UBX_KNOB[k].hi) CHECK(false, "%s: %s is out of range", UBX_PRESETS[p].name, UBX_KNOB[k].name);
    }

    // ---- in the window: small first, then sharp; and a knob that moves meanwhile
    A.look = LOOK_SMOOTH;
    Scene s = firstScene();
    s.land = recipeOf(1, 2, 4242);
    s.sky = skyDefault(SKY_PIC + 1);
    A.show(s);
    double t0 = now_();
    A.build(1.7f, 900);
    const Picture& p = g_pics[1];
    CHECK(p.ready && A.hdrShown == SKY_PIC + 1, "something to look at after %.0f ms", (now_() - t0) * 1000);
    double t = tookUntil([] { return A.ubxDone(); });
    CHECK(A.ubxDone() && p.w == 4096, "sharp after %.2f s more", t);
    A.s.sky.u[UX_EL] = 20;
    t = tookUntil([&] { return p.u[UX_EL] == 20; });
    CHECK(t < 2 && p.w < 4096, "a knob shows after %.0f ms", t * 1000);
    Sleep(50);
    A.build(1.7f, 900);
    A.s.sky.u[UX_EL] = 40; // while the sharp one of before is on its way
    t = tookUntil([&] { return p.u[UX_EL] == 40; });
    CHECK(t < 2, "and once more in the middle of it after %.0f ms", t * 1000);
    settle();
    CHECK(A.ubxDone() && fabsf(p.pitch * 180 / PI - 40) < .1f, "it ends up sharp");
    t0 = now_();
    A.hdrShown = -1;
    A.showPic(A.s.sky.id);
    LOG("  handing the sharp one to the graphics card takes %.0f ms", (now_() - t0) * 1000);
    A.s.sky = skyDefault(0);
    A.build(1.7f, 900);
    CHECK(!g_pics[1].ready && g_pics[1].chain.px.empty(), "it is let go of with another sky on");

    // ---- files
    {
        s.sky = skyDefault(SKY_PIC + 4);
        s.sky.u[UX_EL] = -12.5f;
        s.sky.u[UX_SEED] = 321;
        TileData b;
        Scene q;
        std::string nm;
        const std::string path = g_dir + "test_results\\universe.scape";
        CHECK(saveScape(path, "u", s, 0) && loadScape(path, nm, q, b) && q.sky.id == s.sky.id && !memcmp(q.sky.u, s.sky.u, sizeof q.sky.u), "a saved scape remembers its sky");
        A.show(s);
        settle();
        std::vector<float> rgb;
        s.sky = skyDefault(SKY_PIC);
        A.show(s);
        const size_t had = g_pics.size();
        A.exportSky(true);
        CHECK(g_pics.size() == had + 1 && A.s.sky.id == SKY_PIC + (int)had, "kept as a set sky: %s", g_pics.back().name.c_str());
        A.build(1.7f, 900);
        const Picture& k = g_pics.back();
        CHECK(k.ready && fabsf(k.yaw * 180 / PI - 25) < 2 && fabsf(k.pitch * 180 / PI - 25) < 2, "  with its sun in the same place: %.1f, %.1f", k.yaw * 180 / PI, k.pitch * 180 / PI);
        if (g_pics.size() == had + 1) {
            DeleteFileW(wide(g_dir + "hdri\\" + g_pics.back().file).c_str());
            A.s.sky = skyDefault(0);
            A.hdrShown = -1;
            g_pics.pop_back();
        }
    }

    // ---- pictures
    for (int i = 0; i < NUBX; i++) {
        Scene q = firstScene();
        q.land = recipeOf(1, 2, 4242);
        q.sky = skyDefault(SKY_PIC + i);
        A.show(q);
        const float az = q.sky.u[UX_AZ] * PI / 180;
        const bool galaxy = i == 3 || i >= 7 && i <= 9;
        A.noteT = 0;
        A.cam = camAt(V(256, galaxy ? 95.0f : 60.0f, galaxy ? 200.0f : 256.0f), galaxy ? q.sky.u[UX_GAZ] * PI / 180 : az + .35f, galaxy ? .3f : .12f, 60);
        shot(("uni_" + std::to_string(i)).c_str(), false);
    }
    for (int k = 0; k < 3; k++) { // places that float in it
        static const int SKY[3] = { 4, 7, 9 };
        Scene q = firstScene();
        q.land = recipeOf(1, 1, 4242);
        q.lay.mode = k == 1 ? LAY_SURFACE : LAY_PIECE;
        q.lay.shape = 1;
        q.lay.round = true;
        q.sky = skyDefault(SKY_PIC + SKY[k]);
        A.show(q);
        if (k == 2) { // with the galaxy behind it
            settle();
            A.reframe = false;
            const vec3 at = A.cam.aim();
            A.cam = camAt(at - V(0, 12, 0), q.sky.u[UX_GAZ] * PI / 180 + .25f, .12f, 150);
        }
        shot(("uni_float_" + std::to_string(k)).c_str(), false);
    }
    allThumbs(TAB_SKIES);
    Scene q = firstScene();
    q.sky = skyDefault(SKY_PIC + 1);
    q.land = recipeOf(1, 1, 4242);
    A.show(q);
    A.scroll[TAB_SKIES] = 2130;
    shot("uni_ui", true);
    A.scrollR = 860;
    shot("uni_ui2", true);
    A.scroll[TAB_SKIES] = 0;
    A.scrollR = 0;
}

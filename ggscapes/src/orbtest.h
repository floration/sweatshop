// orbtest.h - the self-test of suns, planets and moons (word: orbs). Included by main.cpp after machtest.h.
#pragma once

static void orbTest() {
    // ---- how much one disc hides of another, against counting points
    float worst = 0;
    u32 r = 99;
    for (int t = 0; t < 40; t++) {
        vec3 a = dirFrom(.3f, .4f), b = dirFrom(.3f + (rnd01(r) - .5f) * .25f, .4f + (rnd01(r) - .5f) * .25f), x = norm(cross(V(0, 1, 0), a)), y = cross(a, x);
        float ra = .02f + rnd01(r) * .1f, rb = .02f + rnd01(r) * .1f;
        int in = 0, all = 0;
        for (int j = -60; j <= 60; j++)
            for (int i = -60; i <= 60; i++) {
                float u = i / 60.0f, v = j / 60.0f, q = sqrtf(u * u + v * v);
                if (q > 1) continue;
                all++;
                vec3 p = norm(a + (x * u + y * v) * tanf(ra));
                in += atan2f(len(cross(p, b)), dot(p, b)) < rb;
            }
        worst = tmax(worst, fabsf(in / (float)all - discHidden(a, ra, b, rb)));
    }
    CHECK(worst < .025f, "eclipses: how much of a disc is hidden is right within %.3f", worst);
    // ---- light
    Scene s = firstScene();
    setLand(s, 2, 0, 0);
    s.sky = skyDefault(SKY_FIRST_OWN);
    FrameDesc f;
    Cam c = camAt(V(256, 12, 256), 0, 0, 1);
    setFrame(f, s, c, 1.6f, 60, 3);
    float plain = f.pal[7].x, blue = f.pal[2].z;
    CHECK(!f.nOrb && !f.nLight && f.sunSize == 1 && !f.eclipse, "a sky without company is what it was");
    s.sky.orb[0] = newOrb(ORB_MOON, s.sky.v[SK_AZ], s.sky.v[SK_EL], 11);
    s.sky.n = 1;
    setFrame(f, s, c, 1.6f, 60, 3);
    CHECK(f.pal[7].x < plain * .01f && f.pal[2].z < blue * .4f && f.eclipse > .95f && f.night > .5f, "a moon before the sun: sunlight %.3f of %.3f, the sky goes dark", f.pal[7].x, plain);
    s.sky.orb[1] = newOrb(ORB_SUN, -120, 40, 6);
    s.sky.orb[1].v[OB_LIGHT] = .8f;
    s.sky.n = 2;
    setFrame(f, s, c, 1.6f, 60, 3);
    CHECK(f.nLight == 1 && f.eclipse < .05f && f.orb[1][2][3] > .79f, "with a second sun it stays light");
    // ---- files
    int lost = 0;
    for (int t = 0; t < 30; t++) {
        Scene a = s, b;
        TileData bake;
        std::string nm;
        memset((void*)a.sky.orb, 0, sizeof a.sky.orb);
        a.sky.n = orbsAtRandom(100 + t, 20, a.sky.orb);
        if (t == 0) a.sky = skyDefault(28), a.sky.n = 0, memset((void*)a.sky.orb, 0, sizeof a.sky.orb); // all of them taken away again
        const std::string path = g_dir + "test_results\\orbs.scape";
        bool ok = saveScape(path, "orbs", a, 0) && loadScape(path, nm, b, bake) && a.sky.n == b.sky.n;
        for (int i = 0; ok && i < a.sky.n; i++) {
            for (int j = 0; j < OB_N; j++) ok = ok && fabsf(a.sky.orb[i].v[j] - b.sky.orb[i].v[j]) < 1e-3f;
            ok = ok && len(a.sky.orb[i].a - b.sky.orb[i].a) < 1e-4f && len(a.sky.orb[i].b - b.sky.orb[i].b) < 1e-4f;
        }
        lost += !ok;
    }
    CHECK(!lost, "thirty skies saved and read again, %d came back different", lost);
    // ---- a panorama has every sun in it, and over a picture they are there as well
    auto brightAt = [&](const std::vector<float>& rgb, vec3 d) {
        int x = (int)((atan2f(d.x, -d.z) / (2 * PI) + .5f) * 1024) & 1023, y = tmin(511, (int)(acosf(clampf(d.y, -1, 1)) / PI * 512));
        const float* p = &rgb[((size_t)y * 1024 + x) * 3];
        return tmax(p[0], tmax(p[1], p[2]));
    };
    s.sky = skyDefault(SKY_FIRST_OWN);
    s.sky.v[SK_CLOUD] = 0;
    s.sky.orb[0] = newOrb(ORB_SUN, -100, 30, 6);
    s.sky.orb[1] = newOrb(ORB_SUN, 130, 50, 8);
    s.sky.n = 2;
    A.show(s);
    std::vector<float> rgb;
    A.skyPicture(1024, 512, rgb);
    float b0 = brightAt(rgb, dirFrom(s.sky.v[SK_AZ] * PI / 180, s.sky.v[SK_EL] * PI / 180)), b1 = brightAt(rgb, orbDir(s.sky.orb[0])), b2 = brightAt(rgb, orbDir(s.sky.orb[1]));
    CHECK(b0 > 5 && b1 > 2 && b2 > 2, "an exported sky holds all three suns: %.1f, %.1f and %.1f times as bright as white", b0, b1, b2);
    {
        Picture p;
        p.file = p.name = "orb test";
        p.w = 1024;
        p.h = 512;
        p.rgb = rgb;
        readSky(p.w, p.h, p.rgb, p.pal, p.yaw, p.pitch);
        p.ready = true;
        g_pics.push_back(p);
        s.sky = skyDefault(SKY_PIC + (int)g_pics.size() - 1);
        s.sky.orb[0] = newOrb(ORB_SUN, 30, 30, 8);
        s.sky.orb[1] = newOrb(ORB_GAS, 0, 25, 25);
        s.sky.orb[1].v[OB_RING] = 2;
        s.sky.n = 2;
        A.show(s);
        std::vector<float> with;
        A.skyPicture(1024, 512, with);
        float same = 0;
        for (int i = 0; i < 200; i++) same = tmax(same, fabsf(brightAt(with, dirFrom(2.6f + i * .003f, -.6f)) - brightAt(rgb, dirFrom(2.6f + i * .003f, -.6f))));
        CHECK(brightAt(with, orbDir(s.sky.orb[0])) > 2 && same < .01f, "over a set sky too, and the rest of it stays as it was: %.4f", same);
        A.cam = camAt(V(256, 40, 256), .2f, .2f, 60);
        A.reframe = false;
        shot("orb_picture", false);
    }
    // ---- by hand: add one, drag it, take it back, throw it out
    s = firstScene();
    setLand(s, 2, 0, 0);
    s.sky = skyDefault(SKY_FIRST_OWN);
    A.show(s);
    A.dropAll();
    A.panels = true;
    A.tab = TAB_SKIES;
    A.setTool(T_LOOK);
    A.hist.clear();
    A.histAt = 0;
    rest(-100, -100);
    A.addOrb(newOrb(ORB_GAS, -30, 25, 20));
    A.lookAtOrb(0);
    rest(-100, -100);
    float x, y;
    Cam before = A.cam;
    bool seen = A.onScreen(A.cam.p + orbDir(A.s.sky.orb[0]) * 100, x, y);
    press(x, y);
    dragTo(x + 180, y - 60, 6);
    letGo();
    float x2, y2;
    A.onScreen(A.cam.p + orbDir(A.s.sky.orb[0]) * 100, x2, y2);
    CHECK(seen && fabsf(x2 - x - 180) < 4 && fabsf(y2 - y + 60) < 4 && A.cam.yaw == before.yaw, "a planet follows the mouse: it went %.0f, %.0f of 180, -60 points", x2 - x, y2 - y);
    A.scrollR = 1e6f;
    picture("orb_ui");
    A.step(-1);
    CHECK(A.s.sky.n == 1 && A.s.sky.orb[0].v[OB_AZ] == -30, "undo puts it back");
    A.step(1);
    A.orb = 0;
    hitKey(VK_DELETE);
    CHECK(!A.s.sky.n && A.orb < 0, "Del takes it away");
    for (int i = 0; i < 10; i++) A.addOrb(newOrb(1 + i % 5, i * 20.0f, 20, 5, i + 1));
    A.removeOrb(2);
    A.swapOrbs(0, 1);
    Orb none;
    memset((void*)&none, 0, sizeof none);
    CHECK(A.s.sky.n == 7 && A.s.sky.orb[0].v[OB_SEED] == 2 && A.s.sky.orb[2].v[OB_SEED] == 4 && !memcmp((const void*)&none, (const void*)&A.s.sky.orb[7], sizeof none), "eight at most, in the order they were put");
    A.s.sky = A.keepSky(12);
    CHECK(A.s.sky.n == 7 && A.s.sky.id == 12, "another sky under the same planets");
    A.s.sky = A.keepSky(25);
    CHECK(A.s.sky.n == skyDefault(25).n, "one that comes with its own brings those");
    A.s.sky = A.keepSky(12);
    CHECK(!A.s.sky.n, "and takes them along when it goes");
    allThumbs(TAB_SKIES);
    A.scroll[TAB_SKIES] = 1e6f;
    A.scrollR = 0;
    A.s.sky = skyDefault(28);
    A.orb = -1;
    picture("orb_cards");
    A.tab = TAB_LANDS;
    // ---- every kind of them, close up, in the evening
    const int w = 640, h = 440, across = 4, down = 3;
    A.panels = false;
    A.size(w, h, 1);
    A.r.sizeWindow(w, h);
    std::vector<u8> sheet((size_t)w * h * across * down * 3);
    for (int n = 0; n < across * down; n++) {
        static const int KIND[12] = { ORB_SUN, ORB_ROCK, ORB_MOON, ORB_GAS, ORB_WORLD, ORB_LAVA, ORB_GAS, ORB_ROCK, ORB_WORLD, ORB_MOON, ORB_GAS, ORB_SUN };
        s = firstScene();
        setLand(s, 2, 0, 0);
        s.sky = skyDefault(n < 6 ? 22 : n < 9 ? 10 : 20);
        s.sky.v[SK_CLOUD] = 0;
        s.sky.v[SK_AZ] = n % 3 == 2 ? 100.0f : -50.0f;
        s.sky.v[SK_EL] = 30;
        s.sky.orb[0] = newOrb(KIND[n], 0, 28, 34, 40 + n);
        if (n >= 6 && KIND[n] == ORB_GAS) s.sky.orb[0].v[OB_RING] = 2.2f;
        s.sky.n = 1;
        A.show(s);
        A.cam = camAt(V(256, 60, 256), 0, 25 * PI / 180, 1);
        A.reframe = false;
        memset((void*)&A.ui.in, 0, offsetof(Input, chars));
        A.ui.in.x = A.ui.in.y = -100;
        A.noteT = 0;
        A.ui.begin(A.ui.in);
        A.draw();
        A.target();
        settle();
        const u8* b = A.r.grab(&A.f, A.ui.v, A.vpX, A.vpY, A.vpW, A.vpH, false);
        for (int j = 0; j < h; j++)
            for (int i = 0; i < w; i++)
                for (int k = 0; k < 3; k++) sheet[(((size_t)(n / across * h + j)) * w * across + n % across * w + i) * 3 + k] = b[(j * w + i) * 4 + k];
    }
    savePng(g_dir + "test_results\\orb_kinds.png", w * across, h * down, 3, 8, sheet.data(), w * across * 3);
    A.size(1600, 900, 1);
    // ---- in a land: the skies that come with some, over water; and hangtown
    int isle = 0;
    for (int p = 0; p < GENS[2].nPresets; p++) {
        const std::string nm = GENS[2].presets[p];
        if (nm == "archipelago") isle = p;
        if (nm != "crater moon" && nm != "under another sun") continue;
        s = firstScene();
        setLand(s, 2, p, 0);
        s.sky = skyDefault(worlds::skyOf(2, p));
        A.show(s);
        A.dropAll();
        shot(("orb_world_" + std::to_string(p)).c_str(), false);
    }
    for (int i = SKY_FIRST_ORBS; i <= SKY_FIRST_WEATHER; i++) { // the last time round it is hangtown
        s = firstScene();
        if (i < SKY_FIRST_WEATHER) setLand(s, 2, isle, 0);
        s.sky = skyDefault(i < SKY_FIRST_WEATHER ? i : 25);
        A.show(s);
        settle();
        A.cam = i < SKY_FIRST_WEATHER ? camAt(V(256, 40, 200), .26f, .06f, 200) : camAt(V(256, 20, 256), .2f, .1f, 90);
        A.reframe = false;
        shot(("orb_sky_" + std::to_string(i)).c_str(), false);
    }
    A.show(firstScene());
}

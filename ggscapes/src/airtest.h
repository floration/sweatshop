// airtest.h - self-tests for what is in the air: aircraft, balloons, birds, clouds, weather and who is flying about. Included by main.cpp.
#pragma once

static void airSheet(int from, int to, const char* called = "air_models_") { // every model of these kinds, one picture each
    const int w = 480, h = 360, across = 5, down = 4;
    A.size(w, h, 1);
    A.r.sizeWindow(w, h);
    A.nodes = A.panels = A.grid = false;
    std::vector<u8> sheet;
    int n = 0, no = 0;
    auto flush = [&] {
        if (n) savePng(g_dir + "test_results\\" + called + std::to_string(no++) + ".png", w * across, h * down, 3, 8, sheet.data(), w * across * 3);
        n = 0;
    };
    for (const grow::Preset& p : grow::PRESETS) {
        const bool wave = &p >= grow::preset(grow::WAVES[0][0]);
        const bool deep = &p >= grow::preset(grow::WAVES[3][0]);
        if (from == -3 ? p.kind < to : from == -2 ? !deep || p.kind < to : from < 0 ? !wave || deep : wave || p.kind < from || p.kind > to) continue; // from -1: the ones off the record sleeves, -2: caves and water, from this kind on, -3: every one from this kind on
        auto a = std::make_shared<Asset>();
        a->name = p.name;
        Piece pc = newPiece(grow::meshOf(grow::madeOf(p)));
        pc.tint = V(1, 1, 1);
        a->pieces.push_back(pc);
        Scene s = firstScene();
        s.kind = 1;
        s.asset = a;
        s.sky = skyDefault(10);
        A.show(s);
        A.dropAll();
        A.noteT = 0;
        settle();
        if (wave || from == -3) A.cam = camAt(A.cam.aim(), A.cam.yaw, A.cam.pitch, A.cam.dist * .6f), A.reframe = false;
        memset((void*)&A.ui.in, 0, offsetof(Input, chars));
        A.ui.in.x = A.ui.in.y = -100;
        A.ui.begin(A.ui.in);
        A.draw();
        A.ui.write(8, 18, p.name, BODY, INK);
        A.target();
        settle();
        if (!n) sheet.assign((size_t)w * h * across * down * 3, 0);
        const u8* b = A.r.grab(&A.f, A.ui.v, A.vpX, A.vpY, A.vpW, A.vpH, false);
        for (int j = 0; j < h; j++)
            for (int i = 0; i < w; i++)
                for (int c = 0; c < 3; c++) sheet[(((size_t)(n / across * h + j)) * w * across + n % across * w + i) * 3 + c] = b[(j * w + i) * 4 + c];
        if (++n == across * down) flush();
    }
    flush();
    A.size(1600, 900, 1);
}
static int startNamed(const char* name) {
    for (int p = 0; p < GENS[2].nPresets; p++)
        if (!strcmp(GENS[2].presets[p], name)) return p;
    return 0;
}
static void airShot(const std::string& name, const Scene& s, Cam c, float time = 20) {
    A.show(s);
    A.time = time;
    settle();
    A.cam = c;
    A.reframe = false;
    A.noteT = 0;
    shot(name.c_str(), false);
}
static void airTest() {
    Scene s = firstScene();
    // ---- the numbers
    for (int i = 0; i < SKY_COUNT; i++) {
        const SkyR q = skyDefault(i);
        bool in = true, none = true;
        for (int k = 0; k < SK_N; k++) in = in && q.v[k] >= skyLo(k) && q.v[k] <= skyHi(k);
        for (int k : { (int)SK_KIND, (int)SK_GLOOM, (int)SK_FALL, (int)SK_FOG, (int)SK_BOLT, (int)SK_WET, (int)SK_LIES, (int)SK_BOW, (int)SK_AURORA, (int)SK_PLANES, (int)SK_BALLOONS, (int)SK_BIRDS }) none = none && q.v[k] == 0;
        CHECK(in, "the knobs of sky %d are inside their sliders", i);
        CHECK(none == (i < SKY_FIRST_WEATHER), "sky %d %s weather", i, i < SKY_FIRST_WEATHER ? "comes without" : "comes with");
    }
    for (int i = 0; i < NWEATHER; i++) {
        SkyR q = skyDefault(0), again;
        q.v[SK_PLANES] = 5;
        q.v[SK_AZ] = 70;
        setWeather(q, i);
        again = q;
        setWeather(again, i);
        bool in = !memcmp(again.v, q.v, sizeof q.v) && q.v[SK_PLANES] == 5 && q.v[SK_AZ] == 70;
        for (int k = 0; k < SK_N; k++) in = in && q.v[k] >= skyLo(k) && q.v[k] <= skyHi(k);
        CHECK(in, "weather %s sets the weather and nothing else", WEATHERS[i].name);
    }
    s.sky = skyDefault(SKY_FIRST_WEATHER + 1);
    s.sky.v[SK_PLANES] = 7;
    s.sky.v[SK_BOW] = .25f;
    Scene back;
    TileData none;
    std::string nm;
    const std::string file = g_dir + "test_results\\air.scape";
    CHECK(saveScape(file, "air", s, 0) && loadScape(file, nm, back, none) && !memcmp(back.sky.v, s.sky.v, sizeof s.sky.v), "weather and airplanes come back out of a file");
    A.show(s);
    SkyR k = A.keepSky(12);
    CHECK(k.v[SK_PLANES] == 7 && k.v[SK_FALL] == FALL_RAIN && k.v[SK_BOW] == .25f, "weather you changed stays under another sky, and so do the airplanes");
    A.s.sky = skyDefault(SKY_FIRST_WEATHER + 1);
    k = A.keepSky(12);
    CHECK(!memcmp(k.v, skyDefault(12).v, sizeof k.v), "weather that came with a sky goes with it");
    k = A.keepSky(SKY_FIRST_WEATHER + 4);
    CHECK(!memcmp(k.v, skyDefault(SKY_FIRST_WEATHER + 4).v, sizeof k.v), "and another one brings its own");
    // ---- nobody jumps at the edge of a tile
    s = firstScene();
    setLand(s, 2, startNamed("over the passes"), 0);
    s.lay.mode = LAY_ENDLESS;
    A.show(s);
    settle();
    AirLand land;
    int there = 0;
    for (int j = -2; j <= 2; j++)
        for (int i = -2; i <= 2; i++) there += (land.t[j + AirLand::R][i + AirLand::R] = A.at(A.cam.tx + i, A.cam.tz + j)) != 0;
    float worst = 0, under = 1e9f, was = 0;
    for (int i = 0; i < 6000; i++) {
        float x = -600 + i * .25f, z = -300 + i * .19f, a = land.above(x, z, 45, 30, 12);
        if (i) worst = tmax(worst, fabsf(a - was));
        under = tmin(under, a - land.ground(x, z));
        was = a;
    }
    CHECK(there == 25 && worst < 2 && under > 8, "a smooth way over the mountains: %d tiles, steps of %.2f m at most, never closer than %.1f m", there, worst, under);
    // ---- pictures: every kind of cloud, every weather, everything that flies
    A.size(1280, 720, 1);
    s = firstScene();
    setLand(s, 2, startNamed("rolling hills"), 0);
    const Cam look = camAt(V(256, 44, 256), .35f, .10f, 1), wide_ = camAt(V(256, 26, 256), .35f, -.04f, 60);
    for (int i = 1; i < CLOUD_N; i++) {
        s.sky = skyDefault(SKY_FIRST_WEATHER);
        s.sky.v[SK_KIND] = (float)i;
        s.sky.v[SK_CLOUD] = i == CLOUD_BLANKET ? .9f : .5f;
        if (i == CLOUD_TOWERS) s.sky.v[SK_THICK] = 260;
        if (i == CLOUD_WISPS || i == CLOUD_RIPPLES) s.sky.v[SK_LEVEL] = 380;
        airShot("air_cloud_" + std::to_string(i), s, look);
    }
    size_t most = 0;
    for (int i = SKY_FIRST_WEATHER; i < SKY_COUNT; i++) {
        s.sky = skyDefault(i);
        airShot("air_sky_" + std::to_string(i), s, wide_);
        most = tmax(most, A.f.fx.size());
    }
    for (int i : { (int)FALL_HAIL, (int)FALL_ASH, (int)FALL_PETALS, (int)FALL_LEAVES, (int)FALL_FLIES }) {
        s.sky = skyDefault(i == FALL_FLIES ? 7 : 10);
        if (i == FALL_FLIES) s.sky.v[SK_FALL] = (float)i, s.sky.v[SK_MUCH] = 1;
        else setWeather(s.sky, i == FALL_HAIL ? 8 : i == FALL_ASH ? 12 : i == FALL_PETALS ? 13 : 14);
        airShot("air_falls_" + std::to_string(i), s, camAt(V(256, 14, 256), .35f, -.05f, 40));
    }
    s.sky = skyDefault(SKY_FIRST_WEATHER);
    s.sky.v[SK_PLANES] = 12;
    s.sky.v[SK_BALLOONS] = 14;
    s.sky.v[SK_BIRDS] = 8;
    airShot("air_traffic_day", s, camAt(V(256, 60, 256), .35f, .14f, 1));
    airShot("air_traffic_more", s, camAt(V(256, 60, 256), 2.5f, .14f, 1), 31);
    s.sky.v[SK_PLANES] = 24;
    s.sky.v[SK_BALLOONS] = 40;
    s.sky.v[SK_BIRDS] = 16;
    setWeather(s.sky, 7);
    s.sky.v[SK_MUCH] = 1;
    airShot("air_everything", s, camAt(V(256, 60, 256), .35f, .10f, 1));
    most = tmax(most, A.f.fx.size());
    CHECK(most < 100000, "it all fits: %d corners at most", (int)most);
    s.sky = skyDefault(SKY_FIRST_WEATHER + 9);
    s.sky.v[SK_PLANES] = 12;
    s.sky.v[SK_BALLOONS] = 24;
    airShot("air_traffic_night", s, camAt(V(256, 60, 256), .35f, .14f, 1));
    s = firstScene(); // hangtown, the wrong way up
    s.sky.v[SK_PLANES] = 10;
    s.sky.v[SK_BALLOONS] = 16;
    s.sky.v[SK_BIRDS] = 8;
    airShot("air_hang", s, camAt(V(256, -140, 256), .55f, .12f, 1));
    s = firstScene();
    setLand(s, 2, startNamed("rolling hills"), 0);
    s.sky = skyDefault(SKY_FIRST_WEATHER + 4);
    s.sky.v[SK_BALLOONS] = 5;
    s.sky.v[SK_BIRDS] = 2;
    s.lay.mode = LAY_PIECE;
    airShot("air_piece", s, camAt(V(s.lay.cx, 20, s.lay.cz), .62f, -.36f, s.lay.size * 1.5f + 60));
    s.lay.mode = LAY_SURFACE;
    s.sky.v[SK_PLANES] = 8;
    A.show(s);
    settle();
    A.time = 20;
    shot("air_bent", false);
    // ---- the ready-made world, and the panel
    s = firstScene();
    const int fest = startNamed("balloon festival");
    setLand(s, 2, fest, 0);
    s.sky = skyDefault(worlds::skyOf(2, fest));
    A.show(s);
    settle();
    A.time = 20;
    shot("air_festival", false);
    A.size(1600, 900, 1);
    A.panels = true;
    allThumbs(TAB_SKIES);
    A.scroll[TAB_SKIES] = 1e6f;
    A.s.sky = skyDefault(SKY_FIRST_WEATHER + 1);
    A.scrollR = 520;
    A.time = 20;
    picture("air_ui");
    A.s.sky.v[SK_BALLOONS] = 12;
    A.scrollR = 1150;
    picture("air_ui2");
    A.scrollR = 0;
    A.tab = TAB_LANDS;
    airSheet(grow::K_AIRCRAFT, grow::K_CLOUD);
    A.show(firstScene());
}

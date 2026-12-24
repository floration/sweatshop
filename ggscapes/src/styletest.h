// styletest.h - self-tests for the stylizer. Included by main.cpp after floratest.h.
#pragma once

static u64 lookOf(const TileData& d) { // everything of a tile that can be seen
    Digest k;
    k.eat(d.gpu.data(), d.gpu.size() * sizeof(GroundV));
    for (const Part& p : d.parts) {
        const std::string& n = lib().m[p.mesh].name;
        k.eat(n.data(), n.size());
        const float v[] = { p.p.x, p.p.y, p.p.z, p.yaw, p.pitch, p.roll, p.s.x, p.s.y, p.s.z, p.tint.x, p.tint.y, p.tint.z, p.bound };
        k.eat(v, sizeof v);
    }
    k.eat(&d.waterCol, sizeof d.waterCol);
    return k.k;
}
static void styleRules() {
    for (int i = 0; i < style::count(); i++)
        for (int j = 0; j < i; j++)
            if (!strcmp(style::all()[i].name, style::all()[j].name)) CHECK(false, "%s is there twice", style::all()[i].name);
    for (int i = 0; i < style::count(); i++)
        for (auto& q : style::all()[i].set)
            if (q.second < style::knob(q.first).lo || q.second > style::knob(q.first).hi) CHECK(false, "%s: \"%s\" goes too far", style::all()[i].name, style::knob(q.first).name);
    Scene s = deepScene("rolling hills");
    auto grown = [&](const Scene& q, int tx, int tz) {
        auto t = std::make_shared<TileData>();
        growScene(q, tx, tz, *t);
        layNow(q, *t, tx, tz);
        return t->laid ? t->laid : t;
    };
    auto d = grown(s, 0, 0);
    const u64 was = lookOf(*d);
    CHECK(shownOf(s, d, 0, 0) == d, "as it is: nothing is done at all");
    double slow = 0;
    int same = 0, loops = 0, sound_ = 0, kept = 0;
    for (int i = 1; i < style::count(); i++) {
        s.style = style::def(i);
        const double t0 = now_();
        auto a = styledOf(s, d, 0, 0);
        const double ms = (now_() - t0) * 1000;
        auto b = styledOf(s, d, 0, 0);
        slow = tmax(slow, ms);
        const bool twice = lookOf(*a) == lookOf(*b);
        same += twice;
        float gap = 0;
        for (int k = 0; k < GW; k++) gap = tmax(gap, tmax(fabsf(a->h[k * GW] - a->h[k * GW + GN]), fabsf(a->h[k] - a->h[GN * GW + k])));
        loops += gap < .01f;
        int bad = 0, floats = 0;
        for (size_t k = 0; k < a->parts.size(); k++) {
            const Part& p = a->parts[k];
            const bool fine = p.p.x == p.p.x && p.p.y == p.p.y && p.p.z == p.p.z && p.s.x > 0 && p.s.x < 1000 && p.s.y < 1000 && p.bound == p.bound;
            bad += !fine;
            if (k < d->parts.size() && fine && p.bound > 0 && style::classOf(d->parts[k].mesh) == style::C_TREE) floats += fabsf((p.p.y - a->ground(p.ax, p.az)) - (d->parts[k].p.y - d->ground(p.ax, p.az))) > 1.5f;
        }
        for (float h : a->h) bad += !(fabsf(h) < 5000);
        sound_ += !bad && !floats && a->parts.size() < 65000;
        kept += a->water == d->water && a->parts.size() >= d->parts.size();
        LOG("  %-20s %4.0f ms, %d more things, ground %.1f to %.1f, %d bad, %d off the ground, gap %.3f%s", style::all()[i].name, ms, (int)(a->parts.size() - d->parts.size()), a->lo, a->hi, bad, floats, gap, twice ? "" : ", NOT THE SAME TWICE");
    }
    const int n = style::count() - 1;
    CHECK(same == n, "%d of %d come out the same twice", same, n);
    CHECK(loops == n, "%d of %d still close into a loop", loops, n);
    CHECK(sound_ == n, "%d of %d are sound, their trees on the ground", sound_, n);
    CHECK(kept == n, "%d of %d keep the water and everything's number", kept, n);
    CHECK(lookOf(*d) == was, "the land itself is what it was. The slowest took %.0f ms", slow);
    { // tiles beside each other
        Scene q = s;
        q.lay.mode = LAY_ENDLESS;
        auto a = grown(q, 0, 0), b = grown(q, 1, 0);
        float worst = 0;
        const char* who = "";
        for (int i = 0; i < style::count(); i++) {
            q.style = style::def(i);
            auto A1 = styledOf(q, a, 0, 0), B1 = styledOf(q, b, 1, 0);
            float gap = 0;
            for (int k = 0; k < GW; k++) gap = tmax(gap, fabsf(A1->h[k * GW + GN] - B1->h[k * GW]));
            if (gap > worst) worst = gap, who = style::all()[i].name;
        }
        CHECK(worst < .02f, "endless: neighbors meet within %.4f m %s", worst, who);
    }
    { // in a file
        Scene q = firstScene(), t;
        std::string nm;
        q.style = style::def(5);
        q.style.v[ST_HUES] = 12, q.style.v[ST_TALL] = 1.37f, q.style.v[ST_SURF] = SU_KNIT;
        A.show(q);
        settle();
        folder("test_results");
        TileData none;
        const std::string path = g_dir + "test_results\\style.scape";
        saveScape(path, "style", q, 0);
        CHECK(loadScape(path, nm, t, none) && !memcmp(&t.style, &q.style, sizeof q.style), "a file keeps the style and its knobs");
    }
}
static Scene styledScene(const char* land, int i) {
    Scene s = deepScene(land);
    s.style = style::def(i);
    s.lay.block = style::all()[i].block;
    return s;
}
static std::string fileOf(int i) {
    std::string n = style::all()[i].name;
    for (char& c : n)
        if (!isalnum((u8)c)) c = '_';
    return n;
}
static void nearBy() {
    settle();
    A.reframe = A.airy = false;
    A.cam = App::styleCam(*A.at(0, 0)->d);
    A.noteT = 0;
    settle();
}
static void styleScenes() {
    A.size(1280, 720, 1);
    for (int i = 0; i < style::count(); i++) {
        A.show(styledScene("rolling hills", i));
        A.time = 30;
        nearBy();
        shot(("style_" + fileOf(i)).c_str(), false);
    }
    static const struct {
        const char *land, *name;
    } MORE[] = { { "archipelago", "Mario Galaxy" }, { "dunes and mesas", "Team Fortress 2" }, { "dunes and mesas", "Borderlands" }, { "a village", "Grim Troop" }, { "a village", "gingerbread night" }, { "the old wood", "Limbo" }, { "archipelago", "The Wind Waker" }, { "the old wood", "Yoshi's yarn" }, { "a village", "LEGO" }, { "a village", "Minecraft" } };
    int no = 0;
    for (auto& m : MORE)
        for (int i = 0; i < style::count(); i++)
            if (!strcmp(style::all()[i].name, m.name)) {
                A.show(styledScene(m.land, i));
                nearBy();
                shot(("style_more_" + std::to_string(no++) + "_" + fileOf(i)).c_str(), false);
            }
    { // a city, and hangtown
        Scene s = firstScene();
        setLand(s, cityGen(), 0, 4242);
        s.lay.mode = LAY_ENDLESS;
        s.sky = citySky();
        for (const char* n : { "Tron", "Borderlands", "Grim Troop" })
            for (int i = 0; i < style::count(); i++)
                if (!strcmp(style::all()[i].name, n)) {
                    s.style = style::def(i);
                    A.show(s);
                    settle();
                    A.noteT = 0;
                    shot(("style_city_" + fileOf(i)).c_str(), false);
                }
        s = firstScene();
        s.style = style::def(3);
        A.show(s);
        settle();
        shot("style_hangtown", false);
    }
    A.show(firstScene());
    A.size(1600, 900, 1);
}
static void styleUi() {
    A.size(1600, 900, 1);
    A.show(deepScene("rolling hills"));
    settle();
    const u64 plain = lookOf(*A.at(0, 0)->see);
    A.commit();
    for (int i = 0; i < 2; i++) { // on, off; the land under it does not grow again
        A.setStyle(i ? 0 : 11);
        settle();
        CHECK((lookOf(*A.at(0, 0)->see) == plain) == (i == 1), i ? "taken off again it is as it was" : "a style is put on");
    }
    A.setStyle(2);
    CHECK(A.s.lay.block == 1, "Minecraft comes in blocks");
    A.setStyle(4);
    CHECK(A.s.lay.block == 0, "and they go with it");
    allThumbs(TAB_STYLES);
    for (int i = 0; i < 600 && !A.drawn[App::styleCard(style::count() - 1)]; i++) A.thumbs(), Sleep(20);
    CHECK(A.drawn[App::styleCard(style::count() - 1)], "every style has its picture");
    A.tab = TAB_STYLES;
    A.scroll[TAB_STYLES] = 0;
    A.scrollR = 760;
    settle();
    A.noteT = 0;
    shot("style_ui", true);
    A.scroll[TAB_STYLES] = 1e6f;
    A.scrollR = 1500;
    shot("style_ui_more", true);
    A.scroll[TAB_STYLES] = A.scrollR = 0;
    // exports
    Live* l = A.at(0, 0);
    u32 tris = 0;
    const std::vector<u8> b = buildGlb(*l->see, Cut(), Surface::flat(), 1, 10, 0, 64, &tris);
    CHECK(glbOk(b) && tris > 10000, "as a model: %u triangles", tris);
    A.tab = TAB_LANDS;
    A.show(firstScene());
}
static void styleTest(bool scenes, bool rules, bool ui) {
    const bool all = !scenes && !rules && !ui;
    if (all || rules) styleRules();
    if (all || ui) styleUi();
    if (all || scenes) styleScenes();
}

// cowtowntest.h - self-tests for Fort Worth: its landmarks, its map, and pictures of it. Included by main.cpp.
#pragma once

static void cowtownRules() {
    int count = 0;
    for (const grow::Preset& p : grow::PRESETS) {
        if (p.kind != grow::K_COWTOWN) continue;
        count++;
        const grow::VtxP a = grow::growNow(grow::madeOf(p), true), b = grow::growNow(grow::madeOf(p), false);
        LOG("  %-28s %6d triangles, %4d from afar", p.name, (int)a->size() / 3, (int)b->size() / 3);
        CHECK(a->size() / 3 < 16000 && b->size() / 3 < 2600, "%s is light enough", p.name);
    }
    const grow::Kind& k = grow::KINDS[grow::K_COWTOWN];
    int none = 0;
    for (int w = 0; w <= (int)k.k[0].hi; w++) {
        bool there = false;
        for (const grow::Preset& p : grow::PRESETS) there = there || (p.kind == grow::K_COWTOWN && (int)p.v[0] == w);
        if (!there) none++, LOG("  nothing shows %s", k.k[0].words[w]);
    }
    CHECK(!none, "%d ready-made ones show all of the kind", count);

    const int g = cityGen();
    for (int p = 0; p < 5; p++) {
        const Recipe q = recipeOf(g, p, 4242);
        TileData a, b, c, d, e;
        const double t0 = now_();
        GENS[g].make(q, true, 0, 0, a);
        const double t1 = now_();
        GENS[g].make(q, true, 1, 0, b);
        GENS[g].make(q, true, 0, 1, c);
        GENS[g].make(q, true, 0, 0, d);
        GENS[g].make(q, false, 0, 0, e);
        float gap = 0, loop = 0;
        for (int i = 0; i < GW; i++) {
            gap = tmax(gap, tmax(fabsf(a.h[i * GW + GN] - b.h[i * GW]), fabsf(a.h[GN * GW + i] - c.h[i])));
            loop = tmax(loop, tmax(fabsf(e.h[i * GW + GN] - e.h[i * GW]), fabsf(e.h[GN * GW + i] - e.h[i])));
        }
        int out = 0;
        std::map<std::string, int> seen;
        for (const Part& t : a.parts) {
            grow::Made m;
            out += t.ax < 0 || t.az < 0 || t.ax >= TILE || t.az >= TILE;
            if (grow::parse(lib().m[t.mesh].name, m) && m.kind == grow::K_COWTOWN) seen[k.k[0].words[(int)m.v[0]]]++;
        }
        std::string all;
        for (auto& s : seen) all += (all.empty() ? "" : ", ") + s.first + " " + std::to_string(s.second);
        LOG("  %s", all.c_str());
        CHECK(gap < .002f && a.parts.size() == d.parts.size() && a.hash() == d.hash() && !out, "%s: neighbors meet within %.4f m, the same twice, %d things out of place", fw::PLACES[p], gap, out);
        CHECK(loop < 2.5f && a.parts.size() < 60000 && a.nBuild > 10, "%s: %d things, %d buildings, %d trees, %d vehicles in %.0f ms; the loop closes within %.2f m", fw::PLACES[p], (int)a.parts.size(), a.nBuild, a.nTree, a.nRide, (t1 - t0) * 1000, loop);
    }
    { // a set piece out of it, saved and read again
        Scene s = firstScene(), t;
        setLand(s, g, 0, 4242);
        s.lay.mode = LAY_PIECE;
        s.lay.cx = 232, s.lay.cz = 168, s.lay.size = 150;
        s.sky = citySky();
        TileData a, b;
        growScene(s, 0, 0, a);
        std::string name;
        const std::string path = g_dir + "test_results\\city.scape";
        const bool ok = saveScape(path, "the square", s, &a) && loadScape(path, name, t, b);
        const Cut cut = cutOf(s.lay);
        size_t j = 0;
        int kept = 0, off = 0, laid = 0;
        for (const Part& p : a.parts)
            if (cut.has(p.ax, p.az, p.ar * .8f)) {
                kept++, laid += !lib().m[p.mesh].name.compare(0, 5, "laid:");
                off += j >= b.parts.size() || b.parts[j].mesh != p.mesh || len(b.parts[j].p - p.p) > 0;
                j++;
            }
        CHECK(ok && t.baked && isCity(t.land.gen) && !off && j == b.parts.size() && laid > 3, "a set piece of it comes back: %d things, %d of them streets, %d wrong", kept, laid, off);
    }
    int lost = 0;
    for (const fw::Mark& m : fw::MARKS)
        if (m.name[0] && !grow::preset(m.name)) lost++, LOG("  nobody knows %s", m.name);
    CHECK(!lost, "every landmark on the map has a model");
}
struct CityShot {
    const char* name;
    int preset;
    float x, y, z, yaw, pitch, dist; // on the map, not on the tile
};
static void cowtownScenes() {
    static const CityShot S[] = {
        { "skyline", 0, 180, 60, 300, .62f, -.20f, 620 },
        { "from_north", 0, 250, 50, 160, PI - .25f, -.20f, 520 },
        { "main_street", 0, 264, 26, 250, .02f, -.05f, 150 },
        { "courthouse", 0, 264, 42, -20, .45f, -.16f, 120 },
        { "sundance", 0, 240, 28, 175, .7f, -.32f, 95 },
        { "water_gardens", 0, 264, 14, 680, .5f, -.45f, 110 },
        { "interchange", 0, 600, 34, 800, -.7f, -.36f, 260 },
        { "overhead", 0, 230, 20, 330, 0, -1.2f, 760 },
        { "west_seventh", 2, -470, 20, 328, 1.1f, -.22f, 170 },
        { "forks", 3, -170, 8, -200, 2.4f, -.26f, 330 },
        { "stockyards", 1, 350, 18, -826, .45f, -.30f, 150 },
        { "exchange_avenue", 1, 330, 14, -824, PI / 2, -.05f, 60 },
        { "museums", 2, -790, 24, 440, .5f, -.34f, 330 },
        { "will_rogers", 2, -980, 30, 590, .5f, -.28f, 290 },
        { "tcu", 4, -900, 28, 1170, .6f, -.36f, 330 },
        { "homes", 4, -640, 22, 1640, .5f, -.28f, 130 },
        { "bridge", 0, 264, 14, -230, 1.0f, -.14f, 180 },
        { "station", 0, 168, 40, 738, PI - .5f, -.16f, 130 },
        { "viaduct", 0, 264, 16, -150, .8f, -.12f, 60 },
        { "paddock", 0, 264, 14, -270, 2.1f, -.10f, 110 },
        { "bass_hall", 0, 350, 34, 232, 1.35f, -.10f, 62 },
        { "ground", 0, 270.5f, 22.4f, 190, -.12f, .06f, 14 },
        { "arches", 2, -475, 20, 328, 1.45f, -.06f, 90 },
    };
    A.size(1280, 720, 1);
    for (int i = 0; i < 3; i++) { // the other ways to lay it out, and in blocks
        Scene s = firstScene();
        setLand(s, cityGen(), 0, 4242);
        s.sky = citySky();
        s.lay.mode = i == 0 ? LAY_PIECE : i == 1 ? LAY_SURFACE : LAY_LOOP;
        s.lay.cx = 232, s.lay.cz = 168, s.lay.size = 230;
        if (i == 2) s.lay.block = 2;
        A.show(s);
        settle();
        shot(i == 0 ? "cowtown_piece" : i == 1 ? "cowtown_sphere" : "cowtown_voxels", false);
    }
    int last = -1;
    for (const CityShot& q : S) {
        if (q.preset != last) {
            Scene s = firstScene();
            setLand(s, cityGen(), q.preset, 4242);
            s.lay.mode = LAY_ENDLESS;
            s.sky = citySky();
            A.show(s);
            A.time = 30;
            settle();
            if (q.preset != last) shot((std::string("cowtown_first_") + std::to_string(q.preset)).c_str(), q.preset == 0);
            last = q.preset;
        }
        const float ox = fw::AT[q.preset][0] * TILE, oz = fw::AT[q.preset][1] * TILE;
        A.cam = camAt(V(q.x - ox, q.y, q.z - oz), q.yaw, q.pitch, q.dist);
        A.airy = A.reframe = false;
        A.noteT = 0;
        settle();
        const double t0 = now_();
        shot((std::string("cowtown_") + q.name).c_str(), false);
        LOG("  %s: %.1f M triangles, drawn in %.0f ms", q.name, A.r.drawnTris / 1e6, (now_() - t0) * 1000);
    }
    for (const char* sky : { "neon dusk", "golden hour" }) { // and later that day
        Scene s = firstScene();
        setLand(s, cityGen(), 0, 4242);
        s.lay.mode = LAY_ENDLESS;
        for (int i = 0; i < SKY_COUNT; i++) if (std::string(skyPal(i).name) == sky) s.sky = skyDefault(i);
        s.sky.v[SK_HAZE] = 1250;
        s.sky.v[SK_LEVEL] = 480;
        A.show(s);
        settle();
        A.cam = camAt(V(300, 60, 300), -.75f, -.13f, 560);
        A.airy = A.reframe = false;
        A.noteT = 0;
        settle();
        shot(*sky == 'n' ? "cowtown_dusk" : "cowtown_golden", false);
    }
    A.size(1600, 900, 1);
}
static void cowtownTest(bool models, bool scenes, bool rules) {
    const bool all = !models && !scenes && !rules;
    if (all || rules) cowtownRules();
    if (all || scenes) cowtownScenes();
    if (all || models) airSheet(-3, grow::K_COWTOWN, "cowtown_models_");
}

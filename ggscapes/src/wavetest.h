// wavetest.h - self-tests for the vaporwave, synthwave and barber beats objects. Included by main.cpp.
#pragma once

struct Put {
    const char* name;
    float x, y, z, yaw, k;
};
static void waveScene(const char* file, const char* sky, const std::vector<Put>& all, vec3 aim, float yaw, float pitch, float dist) {
    auto a = std::make_shared<Asset>();
    a->name = file;
    bool found = true;
    for (const Put& p : all) {
        const grow::Preset* g = grow::preset(p.name);
        found = found && g;
        if (!g) continue;
        Piece q = newPiece(grow::meshOf(grow::madeOf(*g)));
        q.p = V(p.x, p.y, p.z);
        q.yaw = p.yaw;
        q.s = V(p.k, p.k, p.k);
        q.tint = V(1, 1, 1);
        a->pieces.push_back(q);
    }
    CHECK(found, "everything in %s is there", file);
    Scene s = firstScene();
    s.kind = 1;
    s.asset = a;
    s.sky = skyDefault(10);
    for (int i = 0; i < SKY_COUNT - SKY_FIRST_OWN; i++)
        if (!strcmp(worlds::SKIES[i].name, sky)) s.sky = skyDefault(SKY_FIRST_OWN + i);
    A.show(s);
    A.nodes = A.panels = A.grid = false;
    settle();
    A.cam = camAt(V(256, 0, 256) + aim, yaw, pitch, dist);
    A.reframe = false;
    A.noteT = 0;
    shot(file, false);
}
static void waveTest() {
    airSheet(-1, -1, "waves_");
    int heads = 0;
    for (auto& w : grow::WAVES) heads += grow::preset(w[0]) != 0;
    const int all = (int)(sizeof grow::WAVES / sizeof grow::WAVES[0]);
    CHECK(heads == all, "%d of %d headings have something to stand over", heads, all);
    waveScene("waves_vapor", "meadow", { { "checkered floor", 0, 0, 0, 0, 1.6f }, { "marble bust", 0, .32f, 1.2f, 0, 3.2f }, { "pink arches", -4.2f, .05f, -1, 0, .55f }, { "pink palm", 4.4f, .2f, -3, 40, .6f }, { "old home computer", 2.6f, .08f, 3, -25, 2.2f }, { "leaping dolphin", 3.4f, .08f, -.4f, -60, .9f }, { "windows that won't close", -2.6f, 1.6f, 1.6f, 10, 1 }, { "water bottles", -1.5f, .08f, 4.2f, 0, 3.6f }, { "stairs to nowhere", -.6f, .08f, -4, 0, .8f } }, V(0, 1.4f, 0), .28f, -.14f, 10);
    waveScene("waves_synth", "neon", { { "grid hills", 0, -1.25f, -6, 0, 1 }, { "wedge sports car", 1.2f, .02f, 3.2f, -28, 1 }, { "light tunnel", -2.8f, .4f, -2, 14, .34f }, { "arcade cabinet", -2.4f, .02f, 3.4f, 16, 1 }, { "neon palm", 4.2f, .02f, .5f, -8, 1.4f }, { "synthesizer", -4, .02f, 4.3f, 24, 1 }, { "boombox", -1.2f, .02f, 4.7f, 10, 1 } }, V(0, 1.2f, 2.5f), .18f, -.10f, 9);
    waveScene("waves_barber", "neon dusk", { { "checkered floor", 0, -.2f, 0, 0, 1 }, { "barber chair", 0, .01f, .8f, 22, 1 }, { "mirror with bulbs", 0, .01f, -1.2f, 0, 1.3f }, { "standing barber pole", -1.9f, .01f, -.6f, 0, .85f }, { "neon barber sign", 0, 2.35f, -1.5f, 0, 1 }, { "leather armchair", 2, .01f, .4f, -24, 1 }, { "bent lamp", 2.7f, .01f, -.8f, -60, 1 }, { "saxophone", 1.35f, .01f, -.4f, -20, 1 }, { "crate of records", -1.5f, .01f, 1.5f, 24, 1 }, { "black marble bust", -2.8f, .01f, .4f, 20, 1.6f } }, V(0, 1.25f, .2f), .30f, -.10f, 5.6f);
    // the catalog, where the three begin
    Scene s = firstScene();
    s.kind = 1;
    A.show(s);
    A.panels = true;
    A.tab = TAB_OBJECTS;
    allThumbs(TAB_OBJECTS);
    int cards = 0, pictures = 0;
    for (auto& p : grow::PRESETS) {
        cards++;
        pictures += A.drawn[std::string("grown") + p.name] ? 1 : 0;
    }
    CHECK(pictures == cards, "%d of %d grown models have a picture on their card", pictures, cards);
    for (int i = 0; i < 4; i++) {
        A.scroll[TAB_OBJECTS] = 11600.0f + i * 950;
        A.tab = TAB_OBJECTS;
        shot(("waves_ui_" + std::to_string(i)).c_str(), true);
    }
    A.scroll[TAB_OBJECTS] = 0;
}

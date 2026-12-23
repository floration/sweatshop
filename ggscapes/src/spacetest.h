// spacetest.h - self-tests for spacecraft, space bases, asteroids, alien life, and the worlds and skies out there. Included by main.cpp.
#pragma once

static const char* const OUT_WORLDS[] = { "the moon base", "the red planet", "the asteroid belt", "the skin of a great ship", "the ice moon", "behind the star gate" };
static void spaceRules() {
    for (const grow::Preset& p : grow::PRESETS) {
        if (p.kind < grow::K_CRAFT || p.kind == grow::K_EARTH) continue;
        const grow::Made q = grow::madeOf(p);
        const grow::VtxP a = grow::growNow(q, true), b = grow::growNow(q, false);
        LOG("  %-24s %6d triangles, %4d from afar", p.name, (int)a->size() / 3, (int)b->size() / 3);
        CHECK(a->size() / 3 < 16000 && b->size() / 3 < 2600, "%s is light enough", p.name); // ships stand alone, so they may be heavier than flowers
    }
    for (const char* name : OUT_WORLDS) {
        TileData d;
        const double t0 = now_();
        const int w = startNamed(name);
        int unknown = 0;
        for (const Node& q : worlds::graphOf(2, w)->n)
            if (q.type == N_SCATTER && !q.what.compare(0, 6, "grown:") && !grow::preset(q.what.substr(6).c_str())) unknown++, LOG("  nobody knows %s", q.what.c_str());
        growGraph(*worlds::graphOf(2, w), 3, false, 0, 0, d, skyInOf(skyDefault(worlds::skyOf(2, w))));
        double tris = 0;
        int up = 0;
        for (const Part& p : d.parts) {
            grow::Made q;
            if (grow::parse(lib().m[p.mesh].name, q) && q.kind >= grow::K_CRAFT) up++, tris += grow::growNow(q, false)->size() / 3;
        }
        CHECK(!unknown && up > 20 && d.parts.size() < 60000, "%s: %d things in %.0f ms, %d of them from space, %.1f M triangles from afar", name, (int)d.parts.size(), (now_() - t0) * 1000, up, tris / 1e6);
    }
}
static void spaceScenes() {
    A.size(1280, 720, 1);
    int no = 0;
    for (const char* name : OUT_WORLDS) {
        const Scene s = deepScene(name);
        A.show(s);
        A.time = 30;
        settle();
        const std::string file = "space_" + std::to_string(no++);
        shot((file + "_all").c_str(), false);
        const Live* l = A.at(0, 0);
        if (!l) continue;
        const TileData& d = *l->d;
        float most = -1; // where the most different things are close together
        vec3 at = V(256, 0, 256);
        for (int t = 0; t < 300; t++) {
            const u32 q = hash2(t, 77, 4711);
            const vec3 p = V(40 + (q & 1023) / 1023.0f * 432, 0, 40 + (q >> 10 & 1023) / 1023.0f * 432);
            float score = 0;
            u32 seen = 0;
            for (const Part& k : d.parts) {
                const float a = len(V(k.p.x - p.x, 0, k.p.z - p.z));
                grow::Made m;
                if (a > 30 || !grow::parse(lib().m[k.mesh].name, m) || m.kind < grow::K_CRAFT || k.p.y > d.ground(k.p.x, k.p.z) + 8) continue;
                const u32 bit = 1u << (((int)m.v[0] + m.kind * 7) % 32);
                score += seen & bit ? .12f : 3;
                seen |= bit;
            }
            if (score > most) most = score, at = V(p.x, tmax(d.ground(p.x, p.z), d.water > -1e4f ? d.water : -1e9f), p.z);
        }
        for (const Part& k : d.parts) // the star gate itself, if there is one
            if (lib().m[k.mesh].name.find("grown:alien") == 0 && no == 6) {
                grow::Made m;
                if (!grow::parse(lib().m[k.mesh].name, m) || (int)m.v[0] != grow::AL_GATE || m.v[6] < .5f) continue;
                at = V(k.p.x, d.ground(k.p.x, k.p.z) + 5, k.p.z);
                break;
            }
        for (int i = 0; i < 3; i++) {
            A.cam = camAt(at + V(0, i == 2 ? 6 : 2.0f, 0), i == 2 ? .15f : .7f + i * 2.4f, i == 2 ? .10f : i ? -.10f : -.28f, i == 2 ? 40.0f : i ? 24.0f : 55.0f);
            A.airy = A.reframe = false;
            A.noteT = 0;
            settle();
            A.reframe = false;
            shot((file + (i == 2 ? "_sky" : i ? "_near" : "_mid")).c_str(), false);
        }
    }
    A.size(1600, 900, 1);
}
static void spaceSkies() { // each of the skies over an empty plain, looking up a little
    A.size(1280, 720, 1);
    for (int i = SKY_FIRST_SPACE; i < SKY_COUNT; i++) {
        Scene s = deepScene("the moon base");
        s.sky = skyDefault(i);
        A.show(s);
        A.time = 20;
        settle();
        A.cam = camAt(V(256, 60, 256), .1f, .22f, 60);
        A.airy = A.reframe = false;
        A.noteT = 0;
        settle();
        A.reframe = false;
        shot(("space_sky_" + std::to_string(i)).c_str(), false);
    }
    A.size(1600, 900, 1);
}
static void spaceTest(bool models, bool scenes, bool rules) {
    const bool all = !models && !scenes && !rules;
    if (all || rules) spaceRules();
    if (all || scenes) spaceSkies(), spaceScenes();
    if (all || models) airSheet(-3, grow::K_CRAFT, "space_models_");
}

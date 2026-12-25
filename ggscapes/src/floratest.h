// floratest.h - self-tests for flowers, bushes, cacti, what lies on the ground, and the wind in them. Included by main.cpp.
#pragma once

static void floraRules() {
    for (const grow::Preset& p : grow::PRESETS) {
        if (p.kind < grow::K_FLOWER || p.kind > grow::K_LITTER) continue;
        const grow::Made q = grow::madeOf(p);
        const grow::VtxP a = grow::growNow(q, true), b = grow::growNow(q, false);
        LOG("  %-24s %6d triangles, %4d from afar%s%s", p.name, (int)a->size() / 3, (int)b->size() / 3, grow::moves(q) == 7 ? ", moves in the wind" : "", grow::hangs(q) ? ", hangs" : "");
        CHECK(a->size() / 3 < 16000 && b->size() / 3 < 1400, "%s is light enough to scatter", p.name);
    }
}
static const char* const GARDENS[] = { "a sea of flowers", "the lily garden", "what blooms at night" };
static void floraWorlds() { // is everything known, and does what floats lie on the water?
    for (const worlds::Flora& f : worlds::FLORA) {
        bool there = false;
        for (const worlds::Spec& s : worlds::SPECS) there = there || !strcmp(s.name, f.land);
        CHECK(there, "%s is one of the lands", f.land);
        for (const worlds::Grows& g : f.grow)
            if (g.what) CHECK(grow::preset(strchr(g.what, ':') + 1), "  %s grows there", g.what);
    }
    int wrong = 0;
    for (int i = 0; i < worlds::NSTART; i++)
        for (const Node& q : worlds::graphOf(2, i)->n)
            if (q.type == N_SCATTER && !q.what.compare(0, 6, "grown:") && !grow::preset(q.what.substr(6).c_str())) wrong++, LOG("  %s: nobody knows %s", worlds::startOf(i).name, q.what.c_str());
    CHECK(!wrong, "every plant in the worlds of our own is known");
    for (const char* name : { GARDENS[0], GARDENS[1], GARDENS[2], "rolling hills", "the old wood", "a village" }) {
        TileData d;
        const double t0 = now_();
        growGraph(*worlds::graphOf(2, startNamed(name)), 3, false, 0, 0, d, skyInOf(skyDefault(worlds::skyOf(2, startNamed(name)))));
        int lie = 0, bad = 0;
        for (const Part& p : d.parts) {
            grow::Made q;
            if (!grow::parse(lib().m[p.mesh].name, q) || q.kind != grow::K_FLOWER || (int)q.v[grow::FO_WHAT] != grow::FW_WATER) continue;
            lie++;
            bad += fabsf(p.p.y - d.water) > .01f || d.ground(p.p.x, p.p.z) > d.water;
        }
        CHECK(!bad && d.parts.size() < 60000, "%s: %d things in %.0f ms, %d on the water, %d of them not", name, (int)d.parts.size(), (now_() - t0) * 1000, lie, bad);
    }
}
static void floraScenes() {
    A.size(1280, 720, 1);
    int no = 0;
    for (const char* name : { GARDENS[0], GARDENS[1], GARDENS[2], "rolling hills", "the old wood", "a village", "dunes and mesas", "archipelago" }) {
        const Scene s = deepScene(name);
        A.show(s);
        A.time = 30;
        settle();
        const std::string file = "flora_" + std::to_string(no++);
        shot((file + "_all").c_str(), false);
        const Live* l = A.at(0, 0);
        if (!l) continue;
        const TileData& d = *l->d;
        // where the most kinds of flowers are close together
        float most = -1;
        vec3 at = V(256, 0, 256);
        for (int t = 0; t < 300; t++) {
            const u32 q = hash2(t, 77, 4711);
            const vec3 p = V(40 + (q & 1023) / 1023.0f * 432, 0, 40 + (q >> 10 & 1023) / 1023.0f * 432);
            float score = 0;
            u32 seen = 0;
            for (const Part& k : d.parts) {
                const float a = len(V(k.p.x - p.x, 0, k.p.z - p.z));
                grow::Made m;
                if (a > 11 || !grow::parse(lib().m[k.mesh].name, m) || m.kind < grow::K_FLOWER) continue;
                const u32 bit = 1u << (((int)m.v[0] + m.kind * 7) % 32);
                score += seen & bit ? .12f : 3;
                seen |= bit;
            }
            if (score > most) most = score, at = V(p.x, tmax(d.ground(p.x, p.z), d.water > -1e4f ? d.water : -1e9f), p.z);
        }
        for (int i = 0; i < 2; i++) {
            A.cam = camAt(at + V(0, .7f, 0), .7f + i * 2.4f, i ? -.16f : -.34f, i ? 7.0f : 15.0f);
            A.airy = A.reframe = false;
            A.noteT = 0;
            settle();
            A.reframe = false;
            shot((file + (i ? "_near" : "_mid")).c_str(), false);
        }
    }
    A.size(1600, 900, 1);
}
static void floraTest(bool models, bool scenes, bool rules) {
    const bool all = !models && !scenes && !rules;
    if (all || rules) floraRules(), floraWorlds();
    if (all || scenes) floraScenes();
    if (all || models) airSheet(-3, grow::K_FLOWER, "flora_models_");
}

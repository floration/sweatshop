// workstest.h - self-tests for industry, energy, factories, homes and geometry, and their worlds. Included by main.cpp.
#pragma once

static const char* const WORK_WORLDS[] = { "the refinery", "the power valley", "the factory floor", "the suburb", "the geometry garden" };
static void worksRules() {
    std::map<std::string, int> names;
    int kinds[5] = {};
    for (const grow::Preset& p : grow::PRESETS) {
        names[p.name]++;
        if (p.kind < grow::K_INDUSTRY || p.kind > grow::K_SOLID) continue; // cowtowntest.h looks after the next one
        kinds[p.kind - grow::K_INDUSTRY]++;
        const grow::Made q = grow::madeOf(p);
        const grow::VtxP a = grow::growNow(q, true), b = grow::growNow(q, false);
        LOG("  %-28s %6d triangles, %4d from afar", p.name, (int)a->size() / 3, (int)b->size() / 3);
        CHECK(a->size() / 3 < 16000 && b->size() / 3 < 2600, "%s is light enough", p.name);
    }
    int twice = 0;
    for (auto& n : names) if (n.second > 1) twice++, LOG("  two are called %s", n.first.c_str());
    CHECK(!twice, "every one of %d ready-made models has its own name", (int)names.size());
    for (int i = 0; i < 5; i++) { // whatever a kind can make, one of the ready-made ones shows it
        const grow::Kind& k = grow::KINDS[grow::K_INDUSTRY + i];
        int none = 0;
        for (int w = 0; w <= (int)k.k[0].hi; w++) {
            bool there = false;
            for (const grow::Preset& p : grow::PRESETS) there = there || (p.kind == grow::K_INDUSTRY + i && (int)p.v[0] == w);
            if (!there) none++, LOG("  nothing shows %s", k.k[0].words[w]);
        }
        CHECK(!none, "%s: %d ready-made ones show all it can make", k.name, kinds[i]);
    }
    for (int w = grow::SL_TETRA; w <= grow::SL_ICOSIDO; w++) { // Euler: corners - edges + faces = 2
        static const int F[] = { 4, 6, 8, 12, 20, 14, 14, 32, 12, 32 };
        const std::vector<vec3> c = grow::corners(w);
        const std::vector<grow::Face> f = grow::facesOf(c);
        int e = 0;
        for (const grow::Face& g : f) e += (int)g.size();
        CHECK((int)f.size() == F[w] && (int)c.size() - e / 2 + (int)f.size() == 2, "%s: %d corners, %d edges, %d faces", grow::SOLIDS[w], (int)c.size(), e / 2, (int)f.size());
    }
    std::vector<vec3> h;
    grow::hilbert(h, 3);
    bool steps = h.size() == 512;
    for (size_t i = 1; i < h.size(); i++) steps = steps && fabsf(len(h[i] - h[i - 1]) - 2 / 7.0f) < 1e-3f;
    CHECK(steps, "the pipe goes from room to room without a jump");
    for (const char* name : WORK_WORLDS) {
        TileData d;
        const double t0 = now_();
        const int w = startNamed(name);
        int unknown = 0;
        for (const Node& q : worlds::graphOf(2, w)->n)
            if ((q.type == N_SCATTER || q.type == N_ROADS) && !q.what.compare(0, 6, "grown:") && !grow::preset(q.what.substr(6).c_str())) unknown++, LOG("  nobody knows %s", q.what.c_str());
        growGraph(*worlds::graphOf(2, w), 3, false, 0, 0, d, skyInOf(skyDefault(worlds::skyOf(2, w))));
        double tris = 0;
        int up = 0;
        std::map<std::string, int> seen;
        for (const Part& p : d.parts) {
            grow::Made q;
            if (grow::parse(lib().m[p.mesh].name, q) && q.kind >= grow::K_INDUSTRY) up++, seen[grow::KINDS[q.kind].k[0].words[(int)q.v[0]]]++, tris += grow::growNow(q, false)->size() / 3;
        }
        std::string all;
        for (auto& s : seen) all += (all.empty() ? "" : ", ") + s.first + " " + std::to_string(s.second);
        LOG("  %s", all.c_str());
        CHECK(!unknown && up > 20 && seen.size() > 8 && d.parts.size() < 60000, "%s: %d things in %.0f ms, %d new ones of %d sorts, %.1f M triangles from afar", name, (int)d.parts.size(), (now_() - t0) * 1000, up, (int)seen.size(), tris / 1e6);
    }
}
static void worksScenes() {
    A.size(1280, 720, 1);
    int no = 0;
    for (const char* name : WORK_WORLDS) {
        const Scene s = deepScene(name);
        A.show(s);
        A.time = 30;
        settle();
        const std::string file = "works_" + std::to_string(no++);
        shot((file + "_all").c_str(), false);
        const Live* l = A.at(0, 0);
        if (!l) continue;
        const TileData& d = *l->d;
        const float reach = no == 1 || no == 2 ? 90.0f : 32.0f;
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
                if (a > reach || !grow::parse(lib().m[k.mesh].name, m) || m.kind < grow::K_INDUSTRY || k.p.y > d.ground(k.p.x, k.p.z) + 8) continue;
                const u32 bit = 1u << (((int)m.v[0] + m.kind * 7) % 32);
                score += seen & bit ? .12f : 3;
                seen |= bit;
            }
            if (score > most) most = score, at = V(p.x, tmax(d.ground(p.x, p.z), d.water > -1e4f ? d.water : -1e9f), p.z);
        }
        for (int i = 0; i < 3; i++) {
            const float far_ = i == 2 ? .5f : i ? .75f : 1.5f;
            float best = -1;
            for (int t = 0; t < 16; t++) { // from where nothing stands in the way
                const Cam c = camAt(at + V(0, reach * .05f, 0), (i == 2 ? 3.9f : .7f + i * 2.4f) + t * PI / 8, i == 2 ? -.12f : i ? -.16f : -.36f, reach * far_);
                float room = 1e9f;
                for (const Part& k : d.parts) {
                    grow::Made m;
                    if (len(V(k.p.x - c.p.x, 0, k.p.z - c.p.z)) < room && grow::parse(lib().m[k.mesh].name, m) && m.kind >= grow::K_INDUSTRY) room = len(V(k.p.x - c.p.x, 0, k.p.z - c.p.z));
                }
                if (tmin(room, 18.0f) > best) best = tmin(room, 18.0f), A.cam = c;
            }
            A.airy = A.reframe = false;
            A.noteT = 0;
            settle();
            A.reframe = false;
            shot((file + (i == 2 ? "_low" : i ? "_near" : "_mid")).c_str(), false);
        }
    }
    A.size(1600, 900, 1);
}
static void worksTest(bool models, bool scenes, bool rules) {
    const bool all = !models && !scenes && !rules;
    if (all || rules) worksRules();
    if (all || scenes) worksScenes();
    if (all || models) airSheet(-3, grow::K_INDUSTRY, "works_models_");
}

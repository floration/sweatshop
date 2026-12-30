// wondertest.h - self-tests for wonders of nature, great works, and their worlds written as text. Included by main.cpp.
// "wonder" does everything; "wonder rules", "wonder models"; "wonder scenes" with "lowhalf" or "highhalf" for every other world.
#pragma once

static void wonderRules() {
    for (const grow::Preset& p : grow::PRESETS) {
        if (p.kind < grow::K_WONDER) continue;
        const grow::Made q = grow::madeOf(p);
        const double t0 = now_();
        const grow::VtxP a = grow::growNow(q, true), b = grow::growNow(q, false);
        vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo;
        for (const Vtx& t : *a) lo = V(tmin(lo.x, t.p[0]), tmin(lo.y, t.p[1]), tmin(lo.z, t.p[2])), hi = V(tmax(hi.x, t.p[0]), tmax(hi.y, t.p[1]), tmax(hi.z, t.p[2]));
        LOG("  %-28s %6d triangles, %4d from afar, %.0f ms, %.1f wide %.1f high %.1f deep", p.name, (int)a->size() / 3, (int)b->size() / 3, (now_() - t0) * 1000, hi.x - lo.x, hi.y - lo.y, hi.z - lo.z);
        const int w = p.kind == grow::K_WONDER ? (int)p.v[grow::WO_WHAT] : -1; // of some there is only ever one
        CHECK((int)a->size() / 3 < (p.kind == grow::K_MARVEL ? 90000 : 20000) && (int)b->size() / 3 < (p.kind == grow::K_MARVEL ? 9000 :w == grow::WN_WELL || w == grow::WN_MAZE || w == grow::WN_BASALT ? 4600 : 3000),"%s is light enough", p.name);
    }
    for (int w = 0; w < grow::WN_N; w++) {
        bool there = false;
        for (const grow::Preset& p : grow::PRESETS) there = there || (p.kind == grow::K_WONDER && (int)p.v[0] == w);
        CHECK(there, "one of the ready-made ones shows %s", grow::WONDERS[w]);
    }
    for (int k = grow::K_PISTE; k <= grow::K_MARVEL; k++)
        for (int w = 0; w <= (int)grow::KINDS[k].k[0].hi; w++) {
            bool there = false;
            for (const grow::Preset& p : grow::PRESETS) there = there || (p.kind == k && (int)p.v[0] == w);
            CHECK(there, "one of the ready-made ones shows %s", grow::KINDS[k].k[0].words[w]);
        }
    for (int i = worlds::NFIRST; i < worlds::NSTART; i++) {
        const char* name = worlds::startOf(i).name;
        const int bad0 = worlds::g_badLines;
        const Graph& g = *worlds::graphOf(2, i);
        int unknown = 0, idle = 0, nothing = 0;
        for (size_t k = 0; k < g.n.size(); k++) {
            const Node& q = g.n[k];
            if ((isStand(q.type) || isLane(q.type)) && !q.what.compare(0, 6, "grown:") && !grow::preset(q.what.substr(6).c_str())) unknown++, LOG("  nobody knows %s", q.what.c_str());
            if (q.type == N_FORMULA && !formulaOf(q.what).bad.empty()) unknown++, LOG("  this is no formula: %s", q.what.c_str());
            for (int s = 0; s < NI; s++)
                if (q.in[s] >= 0 && !g.fits(q.in[s], (int)k, s)) unknown++, LOG("  \"%s\" does not go into \"%s\"", g.n[q.in[s]].title(), q.title());
            bool used = ends(NODES[q.type].fam);
            for (const Node& o : g.n)
                for (int s : o.in) used = used || s == (int)k;
            if (!used) idle++, LOG("  nobody uses \"%s\"", q.title());
        }
        TileData d;
        const double t0 = now_();
        growGraph(g, 3, false, 0, 0, d, skyInOf(skyDefault(worlds::skyOf(2, i))));
        const double took = (now_() - t0) * 1000;
        std::map<std::string, int> seen;
        for (const Part& p : d.parts) seen[grow::label(lib().m[p.mesh].name)]++;
        std::string all;
        for (auto& s : seen) all += (all.empty() ? "" : ", ") + s.first + " " + std::to_string(s.second);
        float lo = 1e9f, hi = -1e9f;
        for (float h : d.h) lo = tmin(lo, h), hi = tmax(hi, h);
        LOG("  %s", all.c_str());
        nothing = d.parts.empty();
        CHECK(worlds::g_badLines == bad0 && !unknown && !idle && !nothing && d.parts.size() < 60000, "%s: %d nodes, %d things in %.0f ms, from %.0f to %.0f m, %d lines wrong, %d unknown, %d idle", name, (int)g.n.size(), (int)d.parts.size(), took, lo, hi, worlds::g_badLines - bad0, unknown, idle);
    }
}
struct Look { // where to look at a world whose best place the test would not find: which of the two pictures, at what, from where
    const char* name;
    int k;
    float x, y, z, yaw, pitch, dist;
};
static const Look LOOKS[] = {
    { "a thousand torii", 0, 256, 23.8f, 440, .03f, .01f, 30 },
    { "a thousand torii", 1, 346, 25, 410, .5f, -.12f, 44 },
    { "mountain tunnels", 0, 330, 30, 340, -.35f, -.22f, 130 },
    { "mountain tunnels", 1, 256, 14, 349, .12f, -.05f, 34 },
    { "breakwaters and levees", 0, 196, 4, 440, -.7f, -.25f, 70 },
    { "breakwaters and levees", 1, 256, 3, 136, .5f, -.25f, 46 },
    { "the pyramids", 1, 150, 12, 262, .15f, -.06f, 60 },
    { "the treehouse village", 0, 267, 23, 256, .06f, -.1f, 17 },
    { "the treehouse village", 1, 278, 23, 267, -.9f, .05f, 24 },
    { "hanging monasteries", 0, 310, 36, 250, .6f, .02f, 52 },
    { "hanging monasteries", 1, 72, 36, 210, -.5f, -.06f, 46 },
    { "sunken plazas", 0, 150, 0, 150, .5f, -.6f, 62 },
    { "sunken plazas", 1, 150, 0, 150, -2.6f, -.3f, 24 },
    { "the listening valley", 1, 140, 14, 140, .6f, -.75f, 105 },
    { "the artificial reef", 0, 296, -17, 300, .4f, -.12f, 22 },
    { "the artificial reef", 1, 256, -16, 250, -.6f, -.12f, 36 },
    { "the reservoir", 0, 240, 6, 150, 2.6f, -.22f, 120 },
    { "the ornamental lake", 1, 214, 4, 256, .5f, -.15f, 30 },
    { "infinity pools", 0, 256, 12, 411, 2.7f, -.2f, 42 },
    { "ziggurats", 0, 250, 12, 300, .9f, -.2f, 60 },
    { "ziggurats", 1, 180, 24, 280, .25f, -.2f, 90 },
    { "dolmens and menhirs", 1, 140, 21, 140, .5f, -.12f, 40 },
    { "amphitheaters", 1, 180, 30, 190, 2.9f, -.45f, 80 },
    { "the valley of tombs", 0, 180, 22, 280, .3f, -.16f, 78 },
    { "ski slopes", 0, 390, 21, 384, -.7f, -.04f, 24 },
    { "ski slopes", 1, 452, 66, 222, .25f, -.12f, 32 },
    { "the ski jump", 0, 256, 90, 120, -.9f, -.02f, 120 },
    { "the ski jump", 1, 256, 73, 170, .5f, .05f, 11 },
    { "the sculpture park", 0, 256, 13, 200, 2.6f, -.05f, 32 },
    { "the sculpture park", 1, 285, 9, 268, -.4f, -.14f, 62 },
    { "the painted yard", 0, 130, 4, 112, .5f, -.28f, 30 },
    { "the painted yard", 1, 196, 5, 322, 2.7f, -.10f, 30 },
};
static void wonderScenes(int half) { // nine pictures to a sheet, a row for each world: all of it, and twice from nearby
    const int W = 800, H = 450;
    A.size(W, H, 1);
    A.r.sizeWindow(W, H);
    A.nodes = A.panels = A.grid = false;
    std::vector<u8> sheet((size_t)W * H * 27, 0);
    int no3 = half == 2 ? 90 : half == 1 ? 50 : 0, n = 0;
    auto flush = [&] {
        if (n) savePng(g_dir + "test_results\\wonder_sheet_" + std::to_string(no3++) + ".png", W * 3, H * 3, 3, 8, sheet.data(), W * 9);
        n = 0;
        std::fill(sheet.begin(), sheet.end(), (u8)0);
    };
    auto add = [&](const char* name) {
        A.noteT = 0;
        memset((void*)&A.ui.in, 0, offsetof(Input, chars));
        A.ui.in.x = A.ui.in.y = -100;
        A.ui.begin(A.ui.in);
        A.draw();
        A.ui.write(8, 18, name, BODY, INK);
        A.target();
        settle();
        const u8* b = A.r.grab(&A.f, A.ui.v, A.vpX, A.vpY, A.vpW, A.vpH, false);
        for (int j = 0; j < H; j++)
            for (int i = 0; i < W; i++)
                for (int c = 0; c < 3; c++) sheet[(((size_t)(n / 3 * H + j)) * W * 3 + n % 3 * W + i) * 3 + c] = b[(j * W + i) * 4 + c];
        if (++n == 9) flush();
    };
    for (int i = worlds::NFIRST; i < worlds::NSTART; i++) {
        const int no = i - worlds::NFIRST;
        if (half == 2 ? no < worlds::NWONDER - 4 : half >= 0 && (no >= worlds::NWONDER / 2) != (half == 1)) continue; // 2: the newest four
        const Scene s = deepScene(worlds::startOf(i).name);
        A.show(s);
        A.time = 30;
        settle();
        add(worlds::startOf(i).name);
        const Live* l = A.at(0, 0);
        if (!l) continue;
        const TileData& d = *l->d;
        vec3 at = V(256, 0, 256);
        float most = -1, big = 20;
        for (const Part& p : d.parts) { // the wonders themselves, with others round them
            grow::Made q;
            if (!grow::parse(lib().m[p.mesh].name, q) || q.kind < grow::K_WONDER || p.p.x < 60 || p.p.z < 60 || p.p.x > 452 || p.p.z > 452) continue;
            float score = tmin(p.bound, 60.0f) * .05f;
            u32 kinds = 0;
            for (const Part& o : d.parts) {
                grow::Made w;
                if (len(V(o.p.x - p.p.x, 0, o.p.z - p.p.z)) > 45 || !grow::parse(lib().m[o.mesh].name, w) || w.kind < grow::K_WONDER) continue;
                const u32 bit = 1u << ((int)w.v[0] % 32);
                score += kinds & bit ? .15f : 2;
                kinds |= bit;
            }
            if (score > most) most = score, at = p.p, big = tmax(12.0f, p.bound);
        }
        if (most < 0) { // none of them: the largest thing, or else the lowest place
            const Part* w = 0;
            for (const Part& p : d.parts)
                if (p.bound > 45 && lib().m[p.mesh].name.compare(0, 4, "laid") && (!w || p.bound > w->bound)) w = &p;
            for (const Part& p : d.parts)
                if (grow::label(lib().m[p.mesh].name) == "great dam") LOG("  the dam: at %.0f %.0f %.0f, size %.2f, %.1f m round, its mesh %.1f", p.p.x, p.p.y, p.p.z, p.s.x, p.bound, lib().m[p.mesh].reach);
            float low = 1e9f;
            for (int z = 60; z < 452 && !w; z += 4)
                for (int x = 60; x < 452; x += 4)
                    if (d.ground(x, z) < low) low = d.ground(x, z), at = V(x, 0, z), big = 40;
            if (w) at = w->p, big = w->bound, LOG("  %s: %s at %.0f %.0f %.0f, %.0f m round", worlds::startOf(i).name, grow::label(lib().m[w->mesh].name).c_str(), w->p.x, w->p.y, w->p.z, w->bound);
        }
        at.y = tmax(d.ground(at.x, at.z), d.water > -1e4f ? d.water : -1e9f);
        for (int k = 0; k < 2; k++) {
            float best = -1;
            for (int t = 0; t < 16; t++) {
                const Cam c = camAt(at + V(0, big * .25f, 0), .7f + t * PI / 8, k ? -.14f : -.42f, big * (k ? 1.5f : 3.0f));
                const float gx = clampf(c.p.x, 1, 510), gz = clampf(c.p.z, 1, 510);
                float room = d.roof.empty() ? tmin(c.p.y - d.ground(gx, gz) - 2, 14.0f) : tmin(c.p.y - d.ground(gx, gz) - 1, d.roofAt(gx, gz) - c.p.y - 1);
                for (int a = 1; a < 12; a++) { const vec3 p = mix(c.p, at + V(0, big * .35f, 0), a / 14.0f); if (p.x > 1 && p.z > 1 && p.x < 510 && p.z < 510 && d.ground(p.x, p.z) > p.y) room -= 8; }
                for (const Part& o : d.parts) { const float e = len(o.p - c.p) - o.bound * .7f; if (e < 5) room -= 3; }
                if (room > best || !t) best = room, A.cam = c;
            }
            for (const Look& s : LOOKS)
                if (!strcmp(s.name, worlds::startOf(i).name) && s.k == k) A.cam = camAt(V(s.x, s.y, s.z), s.yaw, s.pitch, s.dist);
            A.airy = A.reframe = false;
            A.noteT = 0;
            settle();
            A.reframe = false;
            add("");
        }
    }
    flush();
    A.size(1600, 900, 1);
}
static void boreTest() { // "bores": the tunnels, as somebody on the road sees them
    A.show(deepScene("mountain tunnels"));
    A.time = 30;
    settle();
    static const Look AT[] = {
        { "road", 0, 256, 13.2f, 352, 0, -.02f, 40 }, { "side", 0, 256, 14, 352, .75f, -.10f, 30 }, { "close", 0, 253, 14, 353, .35f, .06f, 11 }, { "inside", 0, 256, 13, 300, .05f, 0, 20 }, { "mouth", 0, 256, 12.6f, 340, 0, .02f, 16 },
        { "floor", 0, 257, 10.5f, 300, .12f, -.32f, 16 }, { "railfloor", 0, 111.5f, 10.5f, 345, -.25f, -.30f, 16 }, { "highway", 0, 400, 14, 352, .25f, -.04f, 42 }, { "bore", 0, 394, 13, 300, .05f, 0, 20 }, { "rail", 0, 110, 13.5f, 352, -.3f, -.03f, 34 }, { "north", 0, 256, 14, 160, PI + .3f, -.04f, 36 }, { "above", 0, 300, 24, 340, -.4f, -.3f, 110 },
    };
    for (const Look& q : AT) {
        A.cam = camAt(V(q.x, q.y, q.z), q.yaw, q.pitch, q.dist);
        A.airy = A.reframe = false;
        A.noteT = 0;
        settle();
        A.reframe = false;
        shot((std::string("bore_") + q.name).c_str(), false);
    }
    for (const char* n : { "tunnel portal", "twin tunnel portals", "railway tunnel portal", "stone tunnel", "concrete tunnel", "railway tunnel" }) {
        const grow::VtxP a = grow::growNow(grow::madeOf(*grow::preset(n)), true), b = grow::growNow(grow::madeOf(*grow::preset(n)), false);
        vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo;
        for (const Vtx& t : *a) lo = V(tmin(lo.x, t.p[0]), tmin(lo.y, t.p[1]), tmin(lo.z, t.p[2])), hi = V(tmax(hi.x, t.p[0]), tmax(hi.y, t.p[1]), tmax(hi.z, t.p[2]));
        CHECK(a->size() / 3 < 20000 && b->size() / 3 < 3000, "%s: %d triangles, %d from afar, %.2f wide %.2f high %.2f deep", n, (int)a->size() / 3, (int)b->size() / 3, hi.x - lo.x, hi.y - lo.y, hi.z - lo.z);
    }
}
static void marvelTest() { // "marvel": the world that could not be, from many places
    A.show(deepScene("the last flower"));
    A.time = 30;
    settle();
    static const Look AT[] = {
        { "all", 0, 256, 90, 256, .12f, -.24f, 340 }, { "above", 0, 256, 40, 256, .5f, -.62f, 330 }, { "lake", 0, 256, 50, 256, .10f, .30f, 82 }, { "shore", 0, 250, 6, 318, .2f, .10f, 22 }, { "tree", 0, 256, 80, 256, -.5f, .12f, 120 },
        { "far", 0, 256, 110, 256, .75f, -.13f, 350 }, { "canopy", 0, 256, 118, 256, .9f, -.18f, 130 }, { "between", 0, 340, 24, 384, .9f, .10f, 40 }, { "garden", 0, 76, 112, 436, -.6f, -.10f, 90 }, { "meadow", 0, 300, 24, 450, -.25f, .10f, 34 }, { "petal", 0, 256, 20, 164, 0, .10f, 40 }, { "river", 0, 256, 100, 256, 2.4f, -.05f, 150 }, { "back", 0, 256, 60, 256, PI + .3f, -.14f, 300 },
    };
    for (const Look& q : AT) {
        A.cam = camAt(V(q.x, q.y, q.z), q.yaw, q.pitch, q.dist);
        A.airy = A.reframe = false;
        A.noteT = 0;
        settle();
        A.reframe = false;
        shot((std::string("marvel_") + q.name).c_str(), false);
    }
}
static void homeTest() { // "home": the world one walks in, each time from where somebody stands
    A.show(deepScene("the way home"));
    A.time = 30;
    settle();
    struct Stand {
        const char* name;
        float x, z, yaw, pitch;
    };
    static const Stand AT[] = { { "start", 0, 0, 0, 0 }, { "meadow", 266, 404, -8, 9 }, { "bridge", 256, 386, -4, 7 }, { "house", 220, 326, -28, 4 }, { "gate", 206, 316, 0, 4 }, { "shore", 168, 285, 42, 14 }, { "west", 146, 236, 48, 16 }, { "falls", 164, 176, -8, 14 },
        { "crossing", 163, 209, 58, 14 }, { "under", 226, 172, 36, 38 }, { "back", 232, 158, 176, 0 }, { "boat", 228, 291, 24, 14 }, { "pond", 130, 408, 28, 6 } };
    for (const Stand& q : AT) {
        CHECK(A.walk, "%s: on foot", q.name);
        if (q.x) A.cam = Cam{ V(q.x, 20, q.z), q.yaw * PI / 180, q.pitch * PI / 180, 6, 0, 0 };
        A.airy = A.reframe = false, A.walkDt = 1;
        A.noteT = 0;
        settle();
        A.reframe = false, A.walkDt = 1;
        shot((std::string("home_") + q.name).c_str(), false);
    }
    Live* l = A.at(0, 0);
    LOG("the way home: %d parts, %.0f to %.0f m high", (int)l->see->parts.size(), l->see->lo, l->see->hi);
    float low = 1e9f, jump = 0, was = 0; // the whole way, dry-footed, without falling off anything
    static const float WAY[][2] = { { 252, 440 }, { 266, 404 }, { 256, 372 }, { 236, 340 }, { 196, 316 }, { 158, 290 }, { 144, 250 }, { 160, 212 }, { 198, 180 }, { 236, 160 } };
    A.cam = Cam{ V(252, 20, 440), 0, 0, 6, 0, 0 }, A.walkDt = 1;
    bool first = true;
    for (int i = 0; i + 1 < 10; i++)
        for (int k = 0; k < 40; k++) {
            const float t = k / 40.0f;
            A.cam.p.x = lerpf(WAY[i][0], WAY[i + 1][0], t), A.cam.p.z = lerpf(WAY[i][1], WAY[i + 1][1], t);
            A.walkDt = 1;
            A.build(1.6f, 900);
            const float y = A.cam.p.y - STANDING;
            low = tmin(low, y);
            if (!first && fabsf(y - was) > .6f) LOG("  a step of %.1f m at %.0f, %.0f", y - was, A.cam.p.x, A.cam.p.z);
            if (!first) jump = tmax(jump, fabsf(y - was));
            was = y, first = false;
        }
    LOG("  lowest %.2f, biggest step %.2f", low, jump);
    // letting go of the ground, and coming back to it
    A.setWalk(false);
    CHECK(!A.walk, "G lifts off");
    A.cam.p.y += 40;
    A.build(1.6f, 900);
    CHECK(A.cam.p.y > 30, "and up there one stays");
    A.setWalk(true);
    A.build(1.6f, 900);
    CHECK(A.walk && A.cam.p.y < 30, "G puts one down again");
    A.show(deepScene("the last flower"));
    settle();
    CHECK(!A.walk, "other worlds are seen from above");
}
static void wonderTest(bool models, bool scenes, bool rules, int half) {
    const bool all = !models && !scenes && !rules;
    if (all || rules) wonderRules();
    if (all || models) airSheet(-3, all ? grow::K_WONDER : grow::K_PISTE, "wonder_models_"); // by itself only the newest kinds
    if (all || scenes) wonderScenes(half);
}

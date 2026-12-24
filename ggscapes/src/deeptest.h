// deeptest.h - self-tests for caves and what is under water. Included by main.cpp.
#pragma once

static const char* const CAVES[] = { "the dark cavern", "the crystal cave", "a forest under the holes", "the lava tubes", "the flooded cave", "the old mine" };
static const char* const WATERS_[] = { "the coral reef", "the kelp forest", "the bottom of the sea", "where the ships lie", "the sunken city" };
static Scene deepScene(const char* name, int mode = LAY_LOOP) {
    Scene s = firstScene();
    const int p = startNamed(name);
    setLand(s, 2, p, 0);
    s.sky = skyDefault(worlds::skyOf(2, p));
    s.lay.mode = mode;
    return s;
}
// Somewhere with room, looking the way one sees furthest. high: how far up between the floor and the roof, or the top of the water
static Cam deepSpot(const TileData& d, int no, float high) {
    Cam best = camAt(V(256, 0, 256), 0, 0, 1);
    float most = -1;
    for (int t = 0; t < 500; t++) {
        const u32 q = hash2(t, no * 97 + 5, 4711);
        const float x = 40 + (q & 1023) / 1023.0f * 432, z = 40 + (q >> 10 & 1023) / 1023.0f * 432, lo = d.ground(x, z), hi = tmin(d.see > 0 && d.roof.empty() ? d.water : 1e4f, d.roof.empty() ? lo + 30 : d.roofAt(x, z));
        if (hi - lo < 3.5f) continue;
        const float y = lerpf(lo + 1.2f, hi - 1, high);
        bool busy = false;
        for (const Part& p : d.parts) busy = busy || len(p.p - V(x, y, z)) < tmin(6.0f, p.bound) + 1;
        if (busy) continue;
        for (int a = 0; a < 16; a++) {
            const vec3 f = dirFrom(a * PI / 8, 0);
            float far_ = 0;
            while (far_ < 70) {
                const vec3 p = V(x, y, z) + f * (far_ + 2);
                if (p.x < 4 || p.z < 4 || p.x > 508 || p.z > 508 || d.ground(p.x, p.z) > y - .8f || (!d.roof.empty() && d.roofAt(p.x, p.z) < y + .8f)) break;
                far_ += 2;
            }
            const float score = tmin(far_, 55.0f) + ((q >> 20) & 255) / 255.0f * 14;
            if (score > most) {
                most = score;
                best = camAt(V(x, y, z) + f * 1.0f, a * PI / 8, -.08f, 1);
            }
        }
    }
    return best;
}
static void deepShot(const std::string& file, const Scene& s, int no, float high, float time = 30) {
    A.show(s);
    A.time = time;
    settle();
    Live* l = A.at(0, 0);
    if (l && no) A.cam = deepSpot(*l->see, no, high); // 0: where one starts
    A.airy = false;
    A.reframe = false;
    A.noteT = 0;
    settle();
    A.reframe = false;
    shot(file.c_str(), false);
}
static void deepRules() {
    for (int w = 0; w < 11; w++) {
        const bool cave = w < 6;
        const char* name = cave ? CAVES[w] : WATERS_[w - 6];
        Scene s = deepScene(name);
        CHECK(!strcmp(GENS[2].presets[startNamed(name)], name), "%s is in the list", name);
        A.show(s);
        settle();
        const Live* l = A.at(0, 0);
        if (!l || l->d->h.empty()) {
            CHECK(false, "%s was made", name);
            continue;
        }
        const TileData& d = *l->d;
        CHECK(d.roof.empty() != cave, "%s %s a roof", name, cave ? "has" : "is without");
        int open_ = 0, wet = 0, out = 0, stuck = 0, hung = 0;
        for (size_t i = 0; i < d.h.size(); i++) {
            open_ += cave && d.roof[i] > d.h[i] + 2;
            wet += d.h[i] < d.water;
        }
        for (const Part& p : d.parts) {
            const float g = d.ground(p.p.x, p.p.z);
            out += !cave && p.p.y > d.water + .5f;
            stuck += cave && d.roofAt(p.p.x, p.p.z) < g + .5f;
            hung += cave && p.p.y > g + 2;
        }
        if (cave) CHECK(open_ > (int)d.h.size() / 8 && open_ < (int)d.h.size() * 19 / 20, "  %d%% of it is open", open_ * 100 / (int)d.h.size());
        else CHECK(wet > (int)d.h.size() * 97 / 100 && d.see > 0, "  %d%% of it is under water one can see through", wet * 100 / (int)d.h.size());
        CHECK(!out && stuck * 100 < (int)d.parts.size() + 100, "  %d things stand in it, %d hang, %d out of the water, %d in the rock", (int)d.parts.size(), hung, out, stuck);
        CHECK(!d.life.empty() && (!l->homes.empty() || w == 3), "  %d kinds of creatures found %d homes", (int)d.life.size(), (int)l->homes.size());
        CHECK(!cave || !l->glims.empty(), "  %d lights in it", (int)l->glims.size());
        // nobody walks through a wall
        if (cave) {
            A.cam = deepSpot(d, 1, .3f);
            A.airy = false;
            A.reframe = false;
            settle();
            int in = 0;
            for (int i = 0; i < 160; i++) {
                A.cam.p += dirFrom(i * .05f, 0) * 1.3f;
                A.build(1.7f, 720);
                const vec3 p = A.cam.p;
                const Live* k = A.at(A.cam.tx, A.cam.tz);
                const TileData& e = k ? *k->see : d;
                const float x = clampf(p.x, 0, 511.999f), z = clampf(p.z, 0, 511.999f);
                if (!e.hole.empty() && e.hole[(size_t)(z / GCELL) * GW + (size_t)(x / GCELL)] > .5f) continue; // open sky
                const bool bad = p.y > e.roofAt(x, z) + .1f || p.y < e.ground(x, z) - .1f;
                if (bad && !in) logf_("  step %d at %.2f %.2f %.2f in tile %d %d: floor %.2f, roof %.2f, airy %d", i, p.x, p.y, p.z, A.cam.tx, A.cam.tz, e.ground(x, z), e.roofAt(x, z), (int)A.airy);
                in += bad;
            }
            CHECK(!in, "  after %d of 160 steps one stood in the rock", in);
        }
    }
    // a file brings a cave back, and the thing hangs the right way up
    grow::Made q = grow::madeOf(*grow::preset("hanging lamp"));
    CHECK(grow::hangs(q) && !grow::hangs(grow::madeOf(*grow::preset("campfire"))), "a lamp hangs by itself, a fire does not");
    for (int k = 0; k < LI_N; k++)
        for (int i = 0; i < 3; i++)
            if (WHO[k][i]) CHECK(grow::preset(WHO[k][i]) && grow::moves(grow::madeOf(*grow::preset(WHO[k][i]))), "%s can move", WHO[k][i]);
}
static void deepScenes() {
    A.size(1280, 720, 1);
    for (int w = 0; w < 11; w++) {
        const char* name = w < 6 ? CAVES[w] : WATERS_[w - 6];
        for (int i = 0; i < 2; i++) deepShot("deep_" + std::to_string(w) + "_" + std::to_string(i), deepScene(name), i, .35f);
    }
    // the same in blocks, without an end, and cut out as a piece
    for (int w : { 0, 6 }) {
        const char* name = w < 6 ? CAVES[w] : WATERS_[w - 6];
        Scene s = deepScene(name);
        s.lay.block = 1;
        deepShot("deep_blocks_" + std::to_string(w), s, 1, .3f);
        deepShot("deep_endless_" + std::to_string(w), deepScene(name, LAY_ENDLESS), 2, .4f);
        A.show(deepScene(name, LAY_PIECE));
        shot(("deep_piece_" + std::to_string(w)).c_str(), false);
    }
    Scene s = deepScene(WATERS_[0]); // from above the water
    A.show(s);
    settle();
    A.cam = camAt(V(256, 5, 256), .4f, -.22f, 14);
    A.reframe = false;
    shot("deep_above", false);
    A.size(1600, 900, 1);
}
static void deepWalls() { // what is on the walls, from as close as one gets
    A.size(1280, 720, 1);
    static const struct { int cave; const char* what; } LOOK[] = { { 0, "red hands" }, { 0, "cave popcorn" }, { 0, "helictites" }, { 0, "gravel" }, { 0, "rock ledge" }, { 1, "cave crystals" }, { 1, "glowing popcorn" } };
    for (auto& k : LOOK) {
        A.show(deepScene(CAVES[k.cave]));
        A.time = 30;
        settle();
        const Live* l = A.at(0, 0);
        if (!l) continue;
        const TileData& d = *l->see;
        const grow::Preset* pr = grow::preset(k.what);
        const grow::Made want = grow::madeOf(*pr);
        int found = 0, bare = 0, n = 0;
        for (size_t i = 0; i < d.parts.size(); i++) {
            const Part& p = d.parts[i];
            grow::Made q;
            if (!lib().m[p.mesh].grown || !grow::parse(lib().m[p.mesh].name, q) || q.kind != want.kind || q.v[0] != want.v[0]) continue;
            const Xf m = partXf(p);
            const bool art = paintingOf(p.mesh).is;
            const vec3 o = norm(art || !strcmp(k.what, "rock ledge") ? m.z : m.y);
            n++;
            bare += art && l->in[i].misc[2] < -3.5f;
            if (o.y > .75f && strcmp(k.what, "gravel")) continue;
            const vec3 aim = art ? mul(m, paintingOf(p.mesh).mid) : p.p, eye = aim + norm(o + V(0, .15f, 0)) * 3.6f;
            if (eye.x < 4 || eye.z < 4 || eye.x > 508 || eye.z > 508 || d.ground(eye.x, eye.z) > eye.y - .7f || d.roofAt(eye.x, eye.z) < eye.y + .7f) continue;
            if (found++ >= (art ? 5 : 2)) continue;
            const vec3 to = norm(aim - eye);
            A.cam = camAt(aim, yawOf(to), pitchOf(to), len(aim - eye));
            A.airy = false;
            A.reframe = false;
            A.noteT = 0;
            settle();
            A.reframe = false;
            std::string file = std::string("deep_wall_") + k.what + std::to_string(found);
            for (char& c : file) c = c == ' ' ? '_' : c;
            shot(file.c_str(), false);
        }
        CHECK(found, "%d x %s, %d of them seen from the front", n, k.what, found);
        if (bare || !strcmp(k.what, "red hands")) CHECK(bare * 10 >= n * 8, "  %d of %d are paint on the rock, the others have a slab", bare, n);
    }
    A.size(1600, 900, 1);
}
static void deepTest(bool models, bool scenes, bool rules, bool walls) {
    if (walls) deepWalls();
    const bool all = !models && !scenes && !rules && !walls;
    if (all || rules) deepRules();
    if (all || models) airSheet(-3, grow::K_NOOK, "deep_nooks_");
    if (all) airSheet(-2, 0, "deep_models_");
    if (all || scenes) deepScenes();
}

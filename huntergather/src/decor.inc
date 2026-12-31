    // decor.inc - part of struct Game: a wing dresses up as what is shown in it. The more of its pieces are on display the more of it, in five stages:
    // 1 bare, 2 from a quarter on, 3 from a half, 4 from three quarters, 5 when nothing is missing. The models: tools\greens.py for the plants wing, tools\dress.py and dress2.py for the others
    struct Decor { int model, stage; vec3 p; float yaw, s, roll, glow; }; struct Block { int stage; float x, z, r, hx, hz; };
    std::vector<Decor> decor[WINGS]; std::vector<Block> decorBlocks[WINGS];      // both measured from the middle of the wing. What is there, and what one bumps into
    static const int STAGES = 5; int decorSt = 1, decorRoom = -1, mPlantPot = -1, mBeds[WINGS] = {}; float grown = 1;      // the stage of the wing one is in; grown follows it slowly, so new things come up while one looks
    int stageOf(int w) const { const int n = shownIn(w), all = (int)HALL[w].size(); return n >= all ? STAGES : 1 + n * (STAGES - 1) / tmax(1, all); }
    // a trough is as deep as this from the wall it stands at
    void blockLong(int w, int st, float x, float z, float ya) { const vec3 q = V(x, 0, z) + dirOf(ya) * 0.23f; decorBlocks[w].push_back({ st, q.x, q.z, 0, 0.24f, 0.98f }); }
    void initDecor() {
        static const char* N[WINGS] = { "d_bugs", "d_sea", "d_animals", "d_plants", "d_fossils", "d_rocks", "d_artifacts", "d_history", "d_art", "d_science", "d_oddities" }; mPlantPot = P->model("gu");
        for (int w = 0; w < WINGS; w++) { mBeds[w] = P->model(N[w]); decor[w].clear(); decorBlocks[w].clear(); if (w == W_PLANTS) initPlants(); else initTheme(w); }
    }
    // the ten others all have the same places for their things, and every wing has its own model for each place (what the letters stand for is at the top of tools\dress.py)
    void initTheme(int w) {
        auto id = [&](const char* n) { return P->model(("v" + std::to_string(w) + "_" + n).c_str()); }; auto add = [&](const char* n, int st, float x, float y, float z, float ya, float s = 1, float roll = 0) {
            float glow = 0; const std::string k = n; if (w == W_SCIENCE && (k == "a" || k == "e" || k == "y" || k == "f")) glow = 0.35f; if (w == W_ROCKS && (k == "c" || k == "d" || k == "g" || k == "f" || k == "x" || k == "y")) glow = 0.12f; decor[w].push_back({ id(n), st, V(x, y, z), ya, s, roll, glow }); };
        auto pot = [&](const char* n, int st, float x, float z, float ya, float r) { add(n, st, x, 0, z, ya); decorBlocks[w].push_back({ st, x, z, r, 0, 0 }); };
        static const float TURN[WINGS] = { 0.55f, 0.25f, 0.35f, 0, 0.9f, 1.5f, 0.10f, 0.08f, 3.0f, 0.6f, 0.30f }; int n_ = w * 5;      // how crooked the small things on the walls may be
        for (int g = 0; g < GALS; g++) {
            const float s = g & 1 ? 1.0f : -1.0f, c = galX(g), n = galN(g), b = n + (g < 6 ? WALL_T : 0.0f), top = 5.2f, in_ = s * (GAL_W + WALL_T), gal = s * (GAL_W - WALL_T), out = s * HALL_X, yi = s * PI / 2, yo = -s * PI / 2; const bool odd = (g / 2 + g) & 1;      // b: the back wall, in_ and gal: both sides of the wall with the doorway, out: the outer wall
            auto bit = [&](int st, int wall, float u, float y) { static const char* K[3] = { "x", "y", "z" }; const int k = n_++; const float r = TURN[w] * sinf(k * 2.4f + 0.7f), q = 0.9f + 0.2f * (k * 7 % 5) / 4; const char* m = K[(k + g) % 3]; if (wall == 0) add(m, st, c + u, y, b, 0, q, r); else add(m, st, wall == 1 ? out : wall == 2 ? gal : in_, y, n + u, wall == 3 ? yi : yo, q, r); };      // wall: 0 at the back, 1 outside, 2 in the gallery, 3 next to the doorway
            // a quarter
            for (float u : { -2.5f, 2.5f }) add("a", 2, c + u, top, b, 0); add("b", 2, out, 0, n + 1.78f, yo); pot("c", 2, s * 5.52f, n + 7.7f, yi, 0.33f); pot("d", 2, s * 5.42f, b + 0.36f, 0, 0.28f); if (g < GALS - 2) pot(odd ? "c" : "d", 2, s * 4.05f, n, yo, 0.33f);
            bit(2, 0, -1.30f, 3.88f); bit(2, 1, 3.40f, 3.50f); bit(2, 2, 1.20f, 2.75f); bit(2, 3, 7.20f, 2.60f);
            // a half
            for (float u : { -6.05f, 6.05f }) add("e", 3, c + u, top, b, 0); add("a", 3, in_, top, n + 1.25f, yi, 0.92f); add("a", 3, gal, top, n + 7.25f, yo, 0.92f); add("a", 3, out, top, n + 7.72f, yo, 0.76f); pot("g", 3, s * 17.86f, b + 0.56f, yo * 0.4f, 0.44f); pot("h", 3, s * 4.30f, n + 1.55f, yo, 0.38f); add("i", 3, gal, 0, n + 7.25f, yo); blockLong(w, 3, gal, n + 7.25f, yo);
            bit(3, 0, 1.30f, 3.80f); bit(3, 1, 5.80f, 2.90f); bit(3, 1, 7.45f, 3.05f); bit(3, 2, 1.75f, 3.60f); bit(3, 3, 6.95f, 3.50f);
            // three quarters
            add("door", 4, s * (GAL_W - 0.24f), 0, n + DOOR_Z, yo); add("door", 4, s * (GAL_W + 0.24f), 0, n + DOOR_Z, yi); add("pillar", 4, s * GAL_W, 0, n + GAL_D, 0); add(odd ? "l" : "m", 4, c - 2.5f, 2.25f, b, 0); add(odd ? "m" : "l", 4, c + 2.5f, 2.25f, b, 0); add("i", 4, s * (HALL_X - 0.13f), 0, n + 4.55f, yo); blockLong(w, 4, s * (HALL_X - 0.13f), n + 4.55f, yo); add("o", 4, in_, 3.15f, n + 1.30f, yi); add("o", 4, gal, 3.15f, n + 7.30f, yo); pot("h", 4, s * 17.62f, n + 7.75f, yo, 0.38f);
            add("a", 4, gal, top, n + 1.25f, yo, 0.92f); add("a", 4, in_, top, n + 7.25f, yi, 0.92f); bit(4, 1, 3.40f, 2.35f); bit(4, 1, 8.05f, 2.25f); bit(4, 2, 0.70f, 3.45f); bit(4, 3, 8.00f, 3.35f);
            // everything
            add("doorfl", 5, s * (GAL_W - 0.24f), 0, n + DOOR_Z, yo); add("doorfl", 5, s * (GAL_W + 0.24f), 0, n + DOOR_Z, yi); add("pillarfl", 5, s * GAL_W, 0, n + GAL_D, 0); for (float u : { -2.5f, 2.5f }) add("f", 5, c + u, top, b, 0); add("f", 5, in_, top, n + 1.25f, yi, 0.92f); add("f", 5, in_, top, n + 7.25f, yi, 0.92f); add("f", 5, gal, top, n + 1.25f, yo, 0.92f); add("f", 5, gal, top, n + 7.25f, yo, 0.92f);
            add("v", 5, in_, 3.55f, n + DOOR_Z, yi); pot(odd ? "p" : "q", 5, c - 3.5f, n + 6.0f, 0, 0.44f); pot(odd ? "q" : "p", 5, c + 3.5f, n + 6.0f, 0, 0.44f); bit(5, 1, 5.80f, 3.95f); bit(5, 1, 7.90f, 3.80f); bit(5, 1, 5.80f, 1.95f); bit(5, 3, 7.80f, 1.95f); bit(5, 3, 1.75f, 1.75f);
        }
    }
    void initPlants() {
        const int w = W_PLANTS; auto add = [&](const char* n, int st, float x, float y, float z, float ya, float s = 1) { decor[w].push_back({ P->model((std::string("vg_") + n).c_str()), st, V(x, y, z), ya, s, 0, 0 }); };
        auto pot = [&](const char* n, int st, float x, float z, float ya, float r) { add(n, st, x, 0, z, ya); decorBlocks[w].push_back({ st, x, z, r, 0, 0 }); }; auto trough = [&](const char* n, int st, float x, float z, float ya) { add(n, st, x, 0, z, ya); blockLong(w, st, x, z, ya); };
        for (int g = 0; g < GALS; g++) {
            const float s = g & 1 ? 1.0f : -1.0f, c = galX(g), n = galN(g), b = n + (g < 6 ? WALL_T : 0.0f), top = 5.2f, in_ = s * (GAL_W + WALL_T), gal = s * (GAL_W - WALL_T), out = s * HALL_X, yi = s * PI / 2, yo = -s * PI / 2; const bool odd = (g / 2 + g) & 1;
            // a quarter: the first pots and shoots
            for (float u : { -2.5f, 2.5f }) add("hang1", 2, c + u, top, b, 0); add("climb1", 2, out, 0, n + 1.75f, yo); add("climb1", 2, out, 0, n + 4.3f, yo, 0.9f); pot("pfern", 2, s * 5.52f, n + 7.7f, yi, 0.33f); pot("psnake", 2, s * 5.42f, b + 0.36f, 0, 0.28f);
            // a half: ivy all over the walls, the tall ones in the corners
            for (float u : { -6.05f, 6.05f }) add("hang3", 3, c + u, top, b, 0); for (float u : { -1.30f, 1.30f }) add("hang4", 3, c + u, top, b, 0); add("climb1", 3, c, 0, b, 0, 0.92f); add("climb2", 3, out, 0, n + 4.75f, yo); add("climb2", 3, out, 0, n + 7.6f, yo, 0.95f); pot("pbanana", 3, s * 17.90f, b + 0.52f, 0, 0.44f); pot("pmon", 3, s * 4.30f, n + 1.55f, yo, 0.38f); trough("trough1", 3, gal, n + 7.25f, yo); for (float z : { 1.6f, 7.6f }) add("hang1", 3, out, top, n + z, yo); for (float z : { 1.25f, 7.35f }) { add("hang2", 3, gal, top, n + z, yo); add("hang2", 3, in_, top, n + z, yi); }
            // three quarters: around the doorways and the columns, boxes and baskets on the walls
            add("door", 4, s * (GAL_W - 0.24f), 0, n + DOOR_Z, yo); add("door", 4, s * (GAL_W + 0.24f), 0, n + DOOR_Z, yi); add("pillar", 4, s * GAL_W, 0, n + GAL_D, 0); add(odd ? "plant1" : "plant2", 4, c - 2.5f, 2.25f, b, 0); add(odd ? "plant2" : "plant1", 4, c + 2.5f, 2.25f, b, 0); trough("trough2", 4, s * (HALL_X - 0.13f), n + 4.55f, yo); add("bask1", 4, in_, 3.05f, n + 1.30f, yi); add("bask2", 4, gal, 3.15f, n + 7.30f, yo);
            // everything: it blooms
            add("doorfl", 5, s * (GAL_W - 0.24f), 0, n + DOOR_Z, yo); add("doorfl", 5, s * (GAL_W + 0.24f), 0, n + DOOR_Z, yi); add("pillarfl", 5, s * GAL_W, 0, n + GAL_D, 0); for (float u : { -2.5f, 2.5f }) add("wist1", 5, c + u, top, b, 0); for (float u : { -6.05f, 6.05f }) add("wist2", 5, c + u, top, b, 0); for (float z : { 1.25f, 7.35f }) { add("wist2", 5, gal, top, n + z, yo); add("wist2", 5, in_, top, n + z, yi); } for (float z : { 1.6f, 7.6f }) add("wist2", 5, out, top, n + z, yo);
            pot(odd ? "pshrub1" : "pshrub2", 5, c - 3.5f, n + 6.0f, 0, 0.44f); pot(odd ? "pshrub2" : "pshrub1", 5, c + 3.5f, n + 6.0f, 0, 0.44f); add("bask2", 5, out, 3.0f, n + 5.62f, yo);
        }
    }
    void updateDecor(float dt) { if (!inWing()) { decorRoom = -1; return; } decorSt = stageOf(room - 1); if (decorRoom != room) { decorRoom = room; grown = (float)decorSt; } grown = grown < decorSt ? tmin((float)decorSt, grown + dt * 0.8f) : (float)decorSt; }
    void decorPush(float& x, float& z, float rad) const {
        if (!inWing()) return; for (auto& q : decorBlocks[room - 1]) { if (q.stage > decorSt) continue; const float dx = x - q.x, dz = z - q.z; if (fabsf(dx) > 2 || fabsf(dz) > 2) continue; if (q.r > 0) { const float d = hypotf(dx, dz), R = q.r + rad; if (d < R) { x = q.x + dx / tmax(d, 0.001f) * R; z = q.z + dz / tmax(d, 0.001f) * R; } continue; } const float ex = q.hx + rad - fabsf(dx), ez = q.hz + rad - fabsf(dz); if (ex <= 0 || ez <= 0) continue; if (ex < ez) x += dx < 0 ? -ex : ex; else z += dz < 0 ? -ez : ez; }
    }
    // The potted plants stand in the plants wing only, and what is around the pedestal comes with the second stage. Science keeps it: the way to the lab and the stairs are in there
    bool pots() const { return inWing() && room - 1 == W_PLANTS && decorSt > 1; }
    bool bare(int model) const { if (!inWing()) return false; if (model == mPlantPot) return !pots(); return decorSt < 2 && room - 1 != W_SCIENCE && model == mBeds[room - 1]; }
    void drawDecor(std::vector<DrawCmd>& d) const {
        const vec3 o = V(roomX(room), 0, 0);
        for (auto& q : decor[room - 1]) { const float t = clampf(grown - (q.stage - 1), 0, 1); if (t <= 0.01f || (!freeCam && fabsf(q.p.x) > GAL_W + 0.3f && dist2(o + q.p, camP) > 24)) continue; /* far away in another room, behind walls */ const float k = t >= 1 ? 1.0f : 1 + 2.70f * (t - 1) * (t - 1) * (t - 1) + 1.70f * (t - 1) * (t - 1); /* a little too big at first */ d.push_back({ q.model, mT(o + q.p) * mY(q.yaw) * mZ(q.roll) * mS(q.s * tmax(0.02f, k)), q.glow, 0, 0, 1 }); d.back().unseen = inFront(q.p); }
    }

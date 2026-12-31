    // decor.inc - part of struct Game: a wing dresses up as what is shown in it. The more of its pieces are on display the more of it, in five stages:
    // 1 bare, 2 from a quarter on, 3 from a half, 4 from three quarters, 5 when nothing is missing. So far only the plants wing does it. The models: tools\greens.py
    struct Decor { int model, stage; vec3 p; float yaw, s; }; struct Block { int stage; float x, z, r, hx, hz; };
    std::vector<Decor> decor; std::vector<Block> decorBlocks;      // both measured from the middle of the wing. What is there, and what one bumps into
    static const int STAGES = 5; int decorSt = 1, decorRoom = -1, mPlantPot = -1, mPlantBeds = -1; float grown = 1;      // the stage of the wing one is in; grown follows it slowly, so new things come up while one looks
    static bool dressed(int w) { return w == W_PLANTS; }
    int stageOf(int w) const { const int n = shownIn(w), all = (int)HALL[w].size(); return n >= all ? STAGES : 1 + n * (STAGES - 1) / tmax(1, all); }
    void initDecor() {
        mPlantPot = P->model("gu"); mPlantBeds = P->model("d_plants"); auto add = [&](const char* n, int st, float x, float y, float z, float ya, float s = 1) { decor.push_back({ P->model((std::string("vg_") + n).c_str()), st, V(x, y, z), ya, s }); };
        auto pot = [&](const char* n, int st, float x, float z, float ya, float r) { add(n, st, x, 0, z, ya); decorBlocks.push_back({ st, x, z, r, 0, 0 }); }; auto trough = [&](const char* n, int st, float x, float z, float ya) { add(n, st, x, 0, z, ya); const vec3 q = V(x, 0, z) + dirOf(ya) * 0.23f; decorBlocks.push_back({ st, q.x, q.z, 0, 0.24f, 0.98f }); };
        for (int g = 0; g < GALS; g++) {
            const float s = g & 1 ? 1.0f : -1.0f, c = galX(g), n = galN(g), b = n + (g < 6 ? WALL_T : 0.0f), top = 5.2f, in_ = s * (GAL_W + WALL_T), gal = s * (GAL_W - WALL_T), out = s * HALL_X, yi = s * PI / 2, yo = -s * PI / 2; const bool odd = (g / 2 + g) & 1;      // b: the back wall, in_ and gal: both sides of the wall with the doorway, out: the outer wall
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
    void updateDecor(float dt) { if (!inWing()) { decorRoom = -1; return; } decorSt = dressed(room - 1) ? stageOf(room - 1) : 1; if (decorRoom != room) { decorRoom = room; grown = (float)decorSt; } grown = grown < decorSt ? tmin((float)decorSt, grown + dt * 0.8f) : (float)decorSt; }
    void decorPush(float& x, float& z, float rad) const {
        if (!inWing() || !dressed(room - 1)) return; for (auto& q : decorBlocks) { if (q.stage > decorSt) continue; const float dx = x - q.x, dz = z - q.z; if (fabsf(dx) > 2 || fabsf(dz) > 2) continue; if (q.r > 0) { const float d = hypotf(dx, dz), R = q.r + rad; if (d < R) { x = q.x + dx / tmax(d, 0.001f) * R; z = q.z + dz / tmax(d, 0.001f) * R; } continue; } const float ex = q.hx + rad - fabsf(dx), ez = q.hz + rad - fabsf(dz); if (ex <= 0 || ez <= 0) continue; if (ex < ez) x += dx < 0 ? -ex : ex; else z += dz < 0 ? -ez : ez; }
    }
    bool bare(int model) const { return inWing() && dressed(room - 1) && decorSt < 2 && (model == mPlantPot || model == mPlantBeds); }      // these two always stand in there, only an empty plants wing does without
    void drawDecor(std::vector<DrawCmd>& d) const {
        if (!dressed(room - 1)) return; const vec3 o = V(roomX(room), 0, 0);
        for (auto& q : decor) { const float t = clampf(grown - (q.stage - 1), 0, 1); if (t <= 0.01f || (!freeCam && fabsf(q.p.x) > GAL_W + 0.3f && dist2(o + q.p, camP) > 24)) continue; /* far away in another room, behind walls */ const float k = t >= 1 ? 1.0f : 1 + 2.70f * (t - 1) * (t - 1) * (t - 1) + 1.70f * (t - 1) * (t - 1); /* a little too big at first */ d.push_back({ q.model, mT(o + q.p) * mY(q.yaw) * mS(q.s * tmax(0.02f, k)), 0, 0, 0, 1 }); d.back().unseen = inFront(q.p); }
    }

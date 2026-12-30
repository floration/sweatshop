// infotests.h - included by tests.h: two posters about the game, made of its own pictures, icons, names and prices, so they are always up to date.
// "info" in obj\autotest takes only these: test_results\latest\info_world.png (the places and what connects them) and info_game.png (everything there is to do).
#pragma once
struct Poster {
    static const int W = 2560, H = 1440; static constexpr float DW = 1600, S = W / DW; std::vector<u8> px; Renderer& R; Game& G; FrameDesc& fd; In in;
    struct Pic { std::vector<u8> p; int w = 0, h = 0; };
    Poster(Renderer& r, Game& g, FrameDesc& f) : px((size_t)W * H * 4, 255), R(r), G(g), fd(f) { in.px = in.py = -50; }
    void shoot() { snprintf(R.shotPath, sizeof R.shotPath, "%s", "obj\\info.png"); R.draw(fd); }
    // what the camera sees, lens: how wide. The fog is taken out, it is there for people who walk
    Pic look(float lens, float fog = 0) { G.noHud = true; G.tilt = 0; G.lens = lens; for (int k = 0; k < 2; k++) { G.render(fd, in, R.font, R.W, R.H); fd.air.hazeC[3] = fog; if (k) shoot(); else R.draw(fd); } Pic q; q.w = R.W; q.h = R.H; q.p.assign(R.readback.p, R.readback.p + (size_t)R.W * R.H * 4); return q; }
    // the paper is larger than the window, so it is drawn in four parts
    template<class F> void paper(F draw) {
        for (int ty = 0; ty < H; ty += R.H) for (int tx = 0; tx < W; tx += R.W) {
            G.noHud = true; G.ui.theme = 0; G.render(fd, in, R.font, R.W, R.H); fd.ui.clear(); draw(G.ui); const float k = 720.0f / R.H; for (UiV& v : fd.ui) { v.x = (v.x * S - tx) * k; v.y = (v.y * S - ty) * k; } shoot();
            for (int y = 0; y < R.H && y + ty < H; y++) memcpy(&px[((size_t)(y + ty) * W + tx) * 4], R.readback.p + (size_t)y * R.W * 4, (size_t)tmin(R.W, W - tx) * 4);
        }
    }
    // a picture around x, y, cut to a box with round corners (r = half the width makes a circle). zoom: how much of its height is used
    void paste(const Pic& q, float x, float y, float hw, float hh, float r, float zoom = 1, float dx = 0, float dy = 0) {
        x *= S; y *= S; hw *= S; hh *= S; r *= S; const float k = tmin(q.w / (2 * hw), q.h / (2 * hh)) * zoom, mx = q.w * (0.5f + dx), my = q.h * (0.5f + dy);
        for (int j = tmax(0, (int)(y - hh - 1)); j < H && j <= y + hh + 1; j++) for (int i = tmax(0, (int)(x - hw - 1)); i < W && i <= x + hw + 1; i++) {
            const float ax = fabsf(i + 0.5f - x) - hw + r, ay = fabsf(j + 0.5f - y) - hh + r, d = hypotf(tmax(ax, 0.0f), tmax(ay, 0.0f)) + tmin(tmax(ax, ay), 0.0f) - r, a = clampf(0.5f - d, 0, 1); if (a <= 0) continue;
            float s[3] = {}; int n = 0; const float u = mx + (i - x) * k, v = my + (j - y) * k; for (int b = (int)v; b < v + k || b == (int)v; b++) for (int c = (int)u; c < u + k || c == (int)u; c++) { const u8* p = &q.p[((size_t)clampf((float)b, 0, q.h - 1.0f) * q.w + (size_t)clampf((float)c, 0, q.w - 1.0f)) * 4]; for (int e = 0; e < 3; e++) s[e] += p[e]; n++; }
            u8* o = &px[((size_t)j * W + i) * 4]; for (int e = 0; e < 3; e++) o[e] = (u8)(o[e] + (s[e] / n - o[e]) * a + 0.5f);
        }
    }
    void save(const char* file) { Renderer::writePng(file, px.data(), W, H); LOG("poster %s", file); }
};
static std::string dollars(int n) { char b[24]; if (!n) return "free"; if (n >= 1000) snprintf(b, sizeof b, "$%d,%03d", n / 1000, n % 1000); else snprintf(b, sizeof b, "$%d", n); return b; }
static void badge(Ui& ui, int icon, float x, float y, float r, u32 c) { ui.shade(x - r, y - r, 2 * r, 2 * r, r, 0.25f); ui.box(x - r, y - r, 2 * r, 2 * r, r, col(c)); ui.box(x - r + 3.5f, y - r + 3.5f, 2 * r - 7, 2 * r - 7, r - 3.5f, col(icon == IC_LETTER ? 0xa9c4d3 : 0xffffff)); if (icon >= 0) ui.icon(icon, x - r * 0.80f, y - r * 0.80f, r * 1.6f); }

template<class W, class T> static void infographic(Renderer& R, Game& G, FrameDesc& fd, W view, T settle) {
    Poster A(R, G, fd); G.leaveTrial(); G.clear(); when(G, 1, 11); G.breaks = false; G.started = true; G.menu = Game::M_NONE; G.played = 100; for (int t = 1; t < TOOLS; t++) G.lvl[t] = 1; for (bool& b : G.ride) b = true; G.boat = true; G.seen = (1 << PLACES) - 1; for (int& i : G.found) i = 1; G.populate(); G.allFavors(); G.moved = G.met = (1u << Game::LOTS_N) - 1; G.neighborsStart(); G.alState = Game::AL_HERE; G.alMet = true; G.olloHome();
    // ---------------------------------------------------------------- the pictures: every place whole, from high up
    Poster::Pic pic[PLACES + 1], hall, village;
    for (int pl = 0; pl < PLACES; pl++) if (pl != P_CAVE) { beAt(G, pl); if (pl) G.via = -1; settle(1); G.toasts.clear(); const float Z = pl * 1000.0f; if (pl == P_TOWN) view(V(0, 0, -23), 0.0f, 1.15f, 84); else if (pl == P_JUNGLE) view(V(0, 0, Z), 2.2f, 0.80f, 30); else if (pl == P_ISLE) view(V(128, 0, 8), 0.2f, 0.95f, 80); else if (pl == P_REEF) view(V(0, 1.5f, Z), 0.5f, 0.42f, 17); else if (pl == P_SWAMP) view(V(0, 0, Z), 0.2f, 0.90f, 62); else view(V(0, 0, Z), 0.2f, 0.95f, pl == P_CITY ? 78.0f : 84.0f); pic[pl] = A.look(pl == P_REEF ? 0.5f : 0.9f, pl == P_SWAMP ? 0.12f : 0); }
    const float Z = P_CAVE * 1000.0f; beAt(G, P_CAVE); settle(1); view(V(-63, 0.8f, Z + 12), 0.4f, 0.34f, 13); G.pos = V(-60, 0, Z + 18); pic[P_CAVE] = A.look(0.5f); beAt(G, P_VOLCANO); G.caveGo(1); G.fade = 0; stand(G, beside(G, V(75, 0, Z + 22), 0), V(80, 0, Z + 20)); G.cy = 0.6f; settle(1.5f); G.toasts.clear(); pic[PLACES] = A.look(0.36f);
    beAt(G, P_TOWN); G.pos = V(0, 0, -50); { const Pt& g = G.P->pt("green"); view(V(g.x - 2, g.y, g.z), 0.35f, 0.42f, 44); village = A.look(0.36f); }
    G.testMuseum(); G.parts = (1 << PARTS) - 1; G.go(1); G.gate = true; G.gateT = 1; G.fade = 0; G.fadeTo = 0; settle(1); G.toasts.clear(); G.pos = V(G.hallX - 5, 0, 2); view(V(G.hallX, 2.6f, -4), 0, 0.30f, 25); hall = A.look(0.36f); G.freeCam = false;

    // ---------------------------------------------------------------- poster 1: the places and the ways between them
    enum { ROAD = 0xd99a2b, MOTOR = 0x2f7fd0, PLANE = 0xdd4f72, ROW = 0xa06a3c, PUNT = 0x4a9c3a, FOOT = 0x5b6b78, BEAM = 0x3fbf78 };
    struct Node { int pic; float x, y, r; const char *name, *line; int side; /* where its name goes: 0 below, 1 above, 2 left, 3 right */ }; const int TUBES = PLACES;
    static const Node N[PLACES + 1] = {
        { P_TOWN, 800, 405, 116, "Town", "museum, stall, village", 1 }, { P_ISLE, 1075, 186, 72, "The island", "Marlo the beachcomber", 3 }, { P_DESERT, 165, 555, 80, "Desert", "ruins, oasis, Zara the potter", 0 }, { P_JUNGLE, 1455, 405, 72, "Jungle", "temple, Tomas the bird watcher", 0 },
        { P_SNOW, 545, 186, 72, "Snowy island", "winter, Inga the baker", 2 }, { P_VOLCANO, 1455, 625, 72, "Volcano", "Rocco the glassblower", 0 }, { P_CITY, 165, 245, 80, "City", "flea market, Odette the clock maker", 0 }, { P_REEF, 1455, 180, 72, "Reef", "under water, around a wreck", 0 },
        { P_SWAMP, 1055, 625, 72, "Swamp", "rain, mud, Willa the herbalist", 0 }, { P_CAVE, 515, 622, 72, "Cave", "ores. Bram the miner opens it", 0 }, { PLACES, 1272, 712, 48, "Lava tubes", "Rocco opens them", 1 } };
    struct Way { int icon; u32 c; }; const Way row = { IC_BOAT, ROW }, motor = { IC_MOTOR, MOTOR }, plane = { IC_PLANE, PLANE }, truck = { IC_TRUCK, ROAD }, punt = { IC_BOAT, PUNT }, dive = { IC_HELMET, MOTOR }, foot = { -1, FOOT };
    A.paper([&](Ui& ui) {
        ui.box(-5, -5, 1610, 910, 0, col(0xa9dcf0)); for (int i = 0; i < 46; i++) { const float x = (float)(i * 367 % 1600), y = 90 + (float)(i * 211 % 670); ui.box(x, y, 40.0f + i * 13 % 50, 4, 2, col(0xffffff, 0.28f)); }
        ui.text("How the world hangs together", 40, 58, 44, col(INK), 0, 0.05f); ui.text("The town is home, and every trip starts there. A vehicle you came with also drives straight on to its other stops", 40, 88, 17.5f, col(0x3f5b6b));
        auto ways = [&](int a, int b, std::initializer_list<Way> l) {
            const Node &p = N[a], &q = N[b]; const float dx = q.x - p.x, dy = q.y - p.y, d = hypotf(dx, dy), ux = dx / d, uy = dy / d, x0 = p.x + ux * (p.r + 4), y0 = p.y + uy * (p.r + 4), len = d - p.r - q.r - 8; const int n = (int)l.size(); int k = 0;
            for (const Way& w : l) { const float o = (k - (n - 1) / 2.0f) * 11, ox = -uy * o, oy = ux * o; if (w.icon < 0) for (float s = 6; s < len - 2; s += 15) ui.box(x0 + ux * s - 4, y0 + uy * s - 4, 8, 8, 4, col(w.c)); else { ui.line(x0 + ox - ux * 8, y0 + oy - uy * 8, x0 + ux * (len + 8) + ox, y0 + uy * (len + 8) + oy, 10, col(0xffffff, 0.9f)); ui.line(x0 + ox - ux * 8, y0 + oy - uy * 8, x0 + ux * (len + 8) + ox, y0 + uy * (len + 8) + oy, 6, col(w.c)); } k++; }
            k = 0; for (const Way& w : l) { const float o = (k - (n - 1) / 2.0f) * 11, s = len * 0.5f + (k - (n - 1) / 2.0f) * 45; if (w.icon >= 0) badge(ui, w.icon, x0 + ux * s - uy * o, y0 + uy * s + ux * o, 21, w.c); k++; }
        };
        ways(P_TOWN, P_ISLE, { row, motor, plane }); ways(P_TOWN, P_REEF, { motor, dive }); ways(P_TOWN, P_JUNGLE, { motor, plane }); ways(P_TOWN, P_VOLCANO, { motor, plane }); ways(P_TOWN, P_SWAMP, { punt, motor, plane }); ways(P_TOWN, P_SNOW, { plane }); ways(P_TOWN, P_CITY, { truck }); ways(P_TOWN, P_DESERT, { truck }); ways(P_CITY, P_DESERT, { truck }); ways(P_TOWN, P_CAVE, { foot }); ways(P_VOLCANO, TUBES, { foot });
        for (int i = 0; i <= PLACES; i++) {
            const Node& q = N[i]; const u32 c = i < PLACES ? PLACE[i].color : 0xc9483a; ui.shade(q.x - q.r - 6, q.y - q.r - 6, 2 * q.r + 12, 2 * q.r + 12, q.r + 6, 0.35f); ui.box(q.x - q.r - 6, q.y - q.r - 6, 2 * q.r + 12, 2 * q.r + 12, q.r + 6, col(0xffffff)); ui.box(q.x - q.r - 2, q.y - q.r - 2, 2 * q.r + 4, 2 * q.r + 4, q.r + 2, col(c));
            const float s1 = i ? 21.0f : 27.0f, s2 = i ? 15.5f : 17.0f, w = tmax(ui.f->width(q.name, s1), ui.f->width(q.line, s2)) + 30, h = i ? 48.0f : 56.0f, x = tmin(tmax(q.side == 2 ? q.x - q.r - 14 - w : q.side == 3 ? q.x + q.r + 14 : q.x - w / 2, 12.0f), 1588 - w), y = q.side == 0 ? q.y + q.r + 9 : q.side == 1 ? q.y - q.r - 9 - h : q.y - h / 2 - 20; ui.shade(x, y, w, h, 16, 0.25f); ui.box(x, y, w, h, 16, col(PANEL)); ui.text(q.name, x + w / 2, y + (i ? 21 : 26), s1, col(INK), 0.5f, 0.05f); ui.text(q.line, x + w / 2, y + (i ? 39 : 46), s2, col(INK2), 0.5f, 0.02f);
        }
        ui.panel(20, 786, 1560, 98, 24); struct Leg { int icon; u32 c; const char* name; std::string price; const char* line; };
        const Leg L[8] = { { IC_HAND, FOOT, "On foot", "free", "into the caves" }, { IC_BOAT, ROW, "Rowboat", dollars(WARE[W_BOAT].price), "only the island" }, { IC_BOAT, PUNT, "Green boat", "free", "only the swamp" }, { IC_TRUCK, ROAD, "Truck", dollars(WARE[W_TRUCK].price), "city and desert" }, { IC_MOTOR, MOTOR, "Motorboat", dollars(WARE[W_MOTOR].price), "five places at sea" }, { IC_HELMET, MOTOR, "Diving gear", dollars(WARE[W_DIVE].price), "for the reef" }, { IC_PLANE, PLANE, "Seaplane", dollars(WARE[W_PLANE].price), "also to the snow" }, { IC_UFO, BEAM, "Saucer beam", "ask Ollo", "places you know" } };
        for (int i = 0; i < 8; i++) { const float x = 34 + i * 193.0f; badge(ui, L[i].icon, x + 29, 835, 27, L[i].c); ui.text(L[i].name, x + 64, 824, 18, col(INK), 0, 0.05f); ui.text(L[i].price.c_str(), x + 64, 844, 17, col(GREENB), 0, 0.05f); ui.text(L[i].line, x + 64, 863, 13.5f, col(INK2), 0, 0.02f); }
    });
    for (int i = 0; i <= PLACES; i++) A.paste(pic[N[i].pic], N[i].x, N[i].y, N[i].r, N[i].r, N[i].r, i == P_REEF || i >= P_CAVE ? 0.95f : 1.0f); A.save("test_results\\latest\\info_world.png");

    // ---------------------------------------------------------------- poster 2: everything there is to do
    char b[400];
    A.paper([&](Ui& ui) {
        ui.box(-5, -5, 1610, 910, 0, col(0xcfead2)); ui.text("What is in the game", 40, 60, 44, col(INK), 0, 0.05f); ui.text("huntergather, early build", 1560, 56, 18, col(0x3f5b6b), 1);
        // round and round
        struct Step { int icon; u32 c; const char *name, *line; }; static const Step ST[4] = { { IC_HAND, 0x5ac949, "Gather", "by hand first, then with tools" }, { IC_MUSEUM, 0x3fa9dc, "Sell it or show it", "for money or museum stars" }, { IC_TOOL + 1, 0xe0a42c, "Upgrade", "tools, wings, vehicles" }, { IC_MAP, 0xdd4f72, "Go further", "new places have new finds" } };
        for (int i = 0; i < 4; i++) { const float x = 30 + i * 390.0f; ui.panel(x, 84, 350, 84, 42); badge(ui, ST[i].icon, x + 43, 126, 33, ST[i].c); ui.text(ST[i].name, x + 88, 122, 24, col(INK), 0, 0.05f); ui.text(ST[i].line, x + 88, 146, 16, col(INK2), 0, 0.02f); if (i < 3) ui.tri(x + 360, 112, x + 382, 126, x + 360, 140, col(INK)); }
        auto head = [&](float x, float y, float w, float h, const char* t) { ui.panel(x, y, w, h, 24); ui.text(t, x + 22, y + 36, 25, col(INK), 0, 0.05f); };
        auto item = [&](int icon, float x, float y, const char* n, const char* l, u32 c) { badge(ui, icon, x + 22, y + 21, 22, c); ui.text(n, x + 54, y + 18, 18.5f, col(INK), 0, 0.05f); ui.text(l, x + 54, y + 37, 15.5f, col(INK2), 0, 0.02f); };
        // the tools
        head(30, 190, 500, 408, "Tools"); static const char* CH[3] = { "first", "better", "Ollo's" }; for (int k = 0; k < 3; k++) ui.text(CH[k], 353 + k * 66.0f, 226, 15.5f, col(k == 2 ? GREENB : INK2), 0.5f, 0.03f);
        static const char* TN[8] = { "Net", "Fishing rod", "Shovel", "Pickaxe", "Camera", "Metal detector", "Dart rifle", "Bicycle" }; static const char* TL[8] = { "bugs", "fish and sea life", "fossils, pots, coins", "ores and crystals", "photos for the museum", "lost things under sand", "to measure animals", "faster everywhere" };
        for (int t = 0; t < 8; t++) { const float y = 240 + t * 43.5f; if (t & 1) ui.box(40, y, 480, 43, 12, col(0xe9f3f7)); ui.text(TN[t], 54, y + 19, 18.5f, col(INK), 0, 0.05f); ui.text(TL[t], 54, y + 36, 15, col(INK2), 0, 0.02f); const int n = t + 1; for (int k = 0; k < 3; k++) { const int ic = t == 7 ? (k == 0 ? (int)IC_BIKE : k == 2 ? (int)IC_HOVER : -1) : n == T_DART ? (k ? -1 : toolIcon(n, 1)) : n == T_DET ? (k == 1 ? -1 : toolIcon(n, k ? 2 : 1)) : toolIcon(n, k + 1); if (ic >= 0) ui.icon(ic, 333 + k * 66.0f, y + 1.5f, 40); } }
        // time
        head(30, 616, 500, 268, "Time and weather"); ui.text("A day is 24 minutes, a season three days", 52, 676, 17, col(INK2), 0, 0.02f); static const char* SE[4] = { "Spring", "Summer", "Autumn", "Winter" }; static const u32 SC[4] = { 0xe98bb0, 0x5ac949, 0xdd8a35, 0x7fb6d6 }; for (int k = 0; k < 4; k++) { ui.pill(50 + k * 116.0f, 692, 108, 34, SC[k]); ui.text(SE[k], 104 + k * 116.0f, 715, 17, col(0xffffff), 0.5f, 0.06f); }
        static const char* SW[5] = { "sun", "clouds", "rain", "fog", "storm" }; for (int k = 0; k < 5; k++) { ui.box(50 + k * 93.0f, 738, 85, 32, 16, col(0xdcebf3)); ui.text(SW[k], 92.5f + k * 93.0f, 760, 16.5f, col(INK), 0.5f, 0.03f); } ui.para("All of it decides which bugs, fish and plants are around. Storms wash things up on the beaches, and only a clear night shows the stars.", 52, 796, 456, 16.5f, col(INK2));
        // the museum
        head(550, 190, 500, 694, "Museum"); snprintf(b, sizeof b, "%d,%03d finds in all", KN / 1000, KN % 1000); ui.text(b, 1028, 226, 18, col(GREENB), 1, 0.05f); ui.box(568, 238, 464, 150, 18, col(0xffffff));
        for (int w = 0; w < WINGS; w++) { const float x = 572 + (w % 3) * 156.0f, y = 402 + (w / 3) * 28.0f; ui.box(x, y, 17, 17, 8.5f, col(WING[w].color)); ui.text(WING[w].name, x + 25, y + 15, 17.5f, col(INK), 0, 0.04f); } ui.text("11 wings", 572 + 2 * 156.0f, 402 + 3 * 28.0f + 15, 17.5f, col(GREENB), 0, 0.05f);
        snprintf(b, sizeof b, "Each wing has eight themed rooms. Up to five stars for full, clean and photographed pieces. In the hall stands a dinosaur in %d parts, dug up one by one. Now and then something breaks and wants fixing.", PARTS); ui.para(b, 572, 536, 456, 16.5f, col(INK2));
        ui.text("Six more rooms", 572, 644, 21, col(INK), 0, 0.05f); static const int RI[ROOMS] = { IC_LAB, IC_CHISEL, TULIP, CLOWNFISH, IC_LETTER, IC_SCOPE }; static const char* RL[ROOMS] = { "name, date, cut", "repair finds", "grow plants", "keep and breed fish", "maps to buried things", "photograph the sky" };
        for (int r = 0; r < ROOMS; r++) { const RoomDef& q = ROOM[r]; const float x = 568 + (r % 2) * 236.0f, y = 658 + (r / 2) * 72.0f; badge(ui, RI[r], x + 24, y + 30, 24, q.color); ui.text(q.name, x + 56, y + 20, 17, col(INK), 0, 0.05f); ui.text(RL[r], x + 56, y + 38, 14.5f, col(INK2), 0, 0.02f); if (q.stars) snprintf(b, sizeof b, "from %d stars", q.stars); else if (r == R_OBS) snprintf(b, sizeof b, "telescope %s", dollars(SCOPE_PRICE[0]).c_str()); else snprintf(b, sizeof b, "%s", dollars(q.price).c_str()); ui.text(b, x + 56, y + 55, 14.5f, col(GREENB), 0, 0.04f); }
        // the people
        head(1070, 190, 500, 510, "People"); ui.box(1088, 238, 464, 140, 18, col(0xffffff));
        item(IC_STAR, 1088, 392, "4 experts", "pay 25% more, restore finds, give hints", 0xe0a42c); item(IC_LETTER, 1088, 442, "8 villagers", "want a favor, open something, then move to town", 0xdd4f72); snprintf(b, sizeof b, "contests for %s to %s, %d skill levels", dollars(Game::thrower(0).prize).c_str(), dollars(Game::thrower(Game::THROWERS - 1).prize).c_str(), Game::TOP_LEVEL); snprintf(b + 120, 80, "%d stone skippers", Game::THROWERS); item(RIVERSTONE, 1088, 492, b + 120, b, 0x2f7fd0); snprintf(b, sizeof b, "alien from the telescope, %d upgrades, the beam", Game::UPS); item(IC_OLLO, 1088, 542, "Ollo", b, 0x3fbf78); item(IC_COIN, 1088, 592, "Stall and flea market", "too much of one kind sells for less and less", 0x8f74c8); item(IC_BRUSH, 1088, 642, "The collector in the city", "pays double for one certain thing a day", 0xb4633a);
        // animals and secrets
        head(1070, 718, 500, 166, "Animals to track"); ui.text("sneak up, dart, measure", 1548, 754, 14.5f, col(INK2), 1, 0.02f); static const char* BN[5] = { "Fox", "Fennec", "Jaguar", "Polar bear", "Goat" }; static const char* BP[5] = { "town", "desert", "jungle", "snow", "volcano" };
        for (int k = 0; k < 5; k++) { const float x = 1088 + k * 94.0f; ui.icon(BEAST[k].item, x + 14, 764, 60); ui.text(BN[k], x + 44, 842, 16, col(INK), 0.5f, 0.05f); ui.text(BP[k], x + 44, 860, 14, col(INK2), 0.5f, 0.02f); }
    });
    A.paste(hall, 800, 313, 232, 75, 16); A.paste(village, 1320, 308, 232, 70, 16); A.save("test_results\\latest\\info_game.png"); G.leaveTrial(); G.freeCam = G.noHud = false; G.tilt = 2; G.clear(); when(G, 1, 12);
}

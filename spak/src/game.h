// game.h - SPAK's game layer: camera, building tools, the HUD and panels (inspector, research tree, crew, inventory,
// system map), objectives, the title screen, and turning the simulation into a 3D scene every frame.
#pragma once
#include "models.h"
#include "ui.h"
#include "audio.h"

struct Input {
    float mx, my; bool lDown, lPress, lRelease, rDown, rPress, rRelease, mDown, mPress, mRelease; float wheel;
    bool down[256], press[256];
};

static const int TOOL_SELECT = 0, TOOL_DECON = -2;

struct Goal { const char* text; };
static const Goal GOALS[] = {
    { "Build a Drone Bay set to mine Iron Ore" }, { "Smelt 10 Iron Plates in a Refinery" }, { "Fabricate 10 Steel Beams" }, { "Link a Solar Array with Substations" },
    { "Fabricate 20 Circuits" }, { "Make Data Core A and research Routing" }, { "Make 20 Oxygen (ice > water > electrolyzer)" }, { "Grow 20 Food in Hydroponics" },
    { "Research Habitation and build a Habitat Ring" }, { "Reach 10 crew" }, { "Research Orbital Launch" }, { "Launch a satellite" },
    { "Establish an outpost on another world" }, { "Research Warp Theory" }, { "Feed 50 Warp Cores into a Warp Gate" },
};
static const int NGOALS = sizeof GOALS / sizeof GOALS[0];

// guided first station: each step waits for something to happen in the world (or for Next on the info steps)
struct TutStep { const char* title; const char* text; int tool, cat; bool info; };
static const TutStep TUT[] = {
    { "Welcome aboard", "You run an orbital factory. Machines mine, refine and assemble items; mag tubes carry them between machines; the Core stores everything you can build with. Look around first: right-drag to orbit, mouse wheel to zoom, WASD to pan.", -1, -1, true },
    { "Mine some ore", "Open the Production tab (key 3) and place a Drone Bay a few cells from the Core, inside the yellow power area you see while placing. Its drones fly out and mine passing asteroids.", B_DRONEBAY, C_PROD, false },
    { "Choose what to mine", "Click your Drone Bay and pick Iron Ore in the panel on the right.", -1, -1, false },
    { "Refine it", "Place a Refinery a couple of cells in front of the Drone Bay's glowing arrow. Ore goes in, plates come out of its own arrow.", B_REFINERY, C_PROD, false },
    { "Connect with tubes", "Open Logistics (key 1), pick Mag Tube and drag from the cell in front of the Drone Bay's arrow up to the Refinery. Tubes move items the way they point, and a drag bends into an L to follow the mouse.", B_TUBE, C_LOGI, false },
    { "Deliver to the Core", "Now run a tube from the Refinery's arrow into the Core (the big dome). Anything that reaches the Core can be spent on building.", B_TUBE, C_LOGI, false },
    { "Power up", "Every machine draws power. The Core powers what is close to it; further out, place Solar Arrays and link them to the Core with Substations (Power tab, key 2). Hover the POWER stat to see the balance.", B_SOLAR, C_POWER, false },
    { "Make steel", "Place a Fabricator and pick Steel Beam. Feed it plates: point the Refinery's tube into it, or select the Core and set it to send out Iron Plate from its arrow.", B_FAB, C_PROD, false },
    { "Close the loop", "Tube the Fabricator's output into the Core. Steel Beams build most modules, so this line pays for everything after it.", B_TUBE, C_LOGI, false },
    { "Research", "Press T (or click the research box) and pick a technology. Research Labs turn Data Cores, made by Fabricators, into progress.", -1, -1, false },
    { "Keep the crew alive", "Your crew use oxygen, food and water (top bar). Electrolyzers and Hydroponics make them from water (a Drone Bay harvests ice, a Refinery melts it). Relaxed rules are on: life support runs at half speed and nobody leaves, so there's no rush.", -1, -1, true },
    { "Over to you", "That's the whole loop: mine, refine, assemble, deliver, expand. The objectives panel takes it from here, and F1 lists every control.", -1, -1, true },
};
static const int NTUT = sizeof TUT / sizeof TUT[0];

struct Game {
    enum Mode { TITLE, PLAY, MAP };
    Mode mode = TITLE; Sim sim; Audio* au = 0; FontAtlas* fa = 0; UI ui;
    float camX = 0, camZ = 0, yaw = 0.7f, pitch = 0.75f, dist = 26, tYaw = 0.7f, tPitch = 0.75f, tDist = 26, tX = 0, tZ = 0;
    vec3 camPos, camF, camR, camU; float tanX = 1, tanY = 1; int W = 1280, H = 720;
    float mapYaw = 0.4f, mapPitch = 0.75f, mapDist = 60, tMapDist = 60;
    int tool = TOOL_SELECT, rot = 0, cat = C_PROD; bool dragging = false; int dragX0 = 0, dragZ0 = 0; int hx = -1, hz = -1; bool hoverOk = false; int sel = -1, hoverB = -1;
    bool showResearch = false, showCrew = false, showInv = false, showHelp = false, paused = false, showMenu = false; int speed = 1;
    float rtime = 0, simAcc = 0; bool rdragged = false; float rdx = 0, rdy = 0, lastMx = 0, lastMy = 0;
    struct Roid { vec3 axis; float r, ang, spd, y, size, tumble; int seed; };
    std::vector<Roid> roids; std::vector<vec3> crewPos;
    int mapSel = 1, mapHover = -1; float lastEvT = -1, lastMsgT = -1, warnT = 0; bool hasSave = false; std::string savePath; float autosaveT = 0;
    bool goalDone[NGOALS] = {}; float bannerT = 0; std::string banner;
    float skyProgress = 1; bool testMode = false;
    // QoL state: pipette / copy-paste settings, research queue, confirmations, crew list scroll, middle-click detection
    int pipRecipe = -1, pipFilter = 0, clipType = 0, clipRecipe = -1, clipFilter = 0, clipPrio = 1;
    bool shiftDown = false, pickRelaxed = false; int newConfirmKind = 0; float tutFlash = -100; float f9T = -100, newConfirmT = -100; int crewScroll = 0; float mdMove = 0;
    Rect researchRect() const { float pw = tmin(1180.0f, W - 40.0f); return Rect{ (W - pw) * 0.5f, 60, pw, 470 }; }
    Rect crewRect() const { return Rect{ (W - 520) * 0.5f, 60, 520, 440 }; }
    Rect helpRect() const { return Rect{ (W - 600) * 0.5f, (H - 520) * 0.5f, 600, 520 }; }
    Rect menuRect() const { return Rect{ (W - 300) * 0.5f, (H - 272) * 0.5f, 300, 272 }; }

    // ---------------- setup ----------------
    void init() {
        u32 s = 1234;
        roids.clear();
        for (int i = 0; i < 90; i++) { Roid r; bool distant = i >= 60; r.r = distant ? 110 + rnd01(s) * 160 : 34 + rnd01(s) * 60; r.ang = rnd01(s) * 2 * PI; r.spd = (0.004f + rnd01(s) * 0.008f) * (distant ? 0.3f : 1); r.y = distant ? -30 + rnd01(s) * 70 : -7 + rnd01(s) * 16;
            r.size = distant ? 3 + rnd01(s) * 9 : 0.4f + rnd01(s) * rnd01(s) * 3.2f; r.tumble = 0.05f + rnd01(s) * 0.25f; r.axis = norm(V(rnd01(s) - 0.5f, rnd01(s) - 0.5f, rnd01(s) - 0.5f)); r.seed = i; roids.push_back(r); }
        newGame(true);
    }
    void newGame(bool demo) {
        sim.reset(); sel = -1; hoverB = -1; tool = TOOL_SELECT; dragging = false; pipRecipe = -1; pipFilter = 0; clipType = 0; sim.techQueue.clear(); crewPos.clear(); memset(goalDone, 0, sizeof goalDone); lastEvT = -1; lastMsgT = -1;
        if (demo) { buildDemo(); for (int i = 0; i < NGOALS; i++) goalDone[i] = goalCheck(i); } else sim.msg("Welcome aboard. Start with a Drone Bay mining Iron Ore (Production tab).", V(0.6f, 0.9f, 1));
        tX = camX = 0; tZ = camZ = 0;
    }
    void startGame(bool tutorial, bool relaxed) {
        newGame(false); sim.relaxed = relaxed || tutorial; sim.tutStep = tutorial ? 0 : -1;
        if (tutorial) { sim.msgs.clear(); cat = C_PROD; }
        mode = PLAY; tYaw = 0.6f; tPitch = 0.85f; tDist = 22; newConfirmT = -100; sfx(S_DONE, 0.4f);
    }
    bool tutCheck(int s) {
        const Sim& m = sim;
        auto has = [&](int type) { for (const Bld& o : m.b) if (o.alive && o.type == type && o.buildT >= 1) return true; return false; };
        switch (s) {
        case 1: return has(B_DRONEBAY); case 2: return goalCheck(0); case 3: return has(B_REFINERY);
        case 4: return m.produced[I_IRON] >= 1; case 5: return m.delivered[I_IRON] >= 3; case 6: return goalCheck(3);
        case 7: return m.produced[I_BEAM] >= 1; case 8: return m.delivered[I_BEAM] >= 3;
        case 9: { if (m.curTech >= 0) return true; for (int t = 0; t < T_COUNT; t++) if (m.techDone[t]) return true; return false; }
        } return false;
    }
    void tutUpdate() {
        if (sim.tutStep < 0) return;
        if (sim.tutStep >= NTUT) { sim.tutStep = -1; return; }
        if (!TUT[sim.tutStep].info && tutCheck(sim.tutStep)) { sim.tutStep++; tutFlash = rtime; sfx(S_DONE, 0.35f, 1.4f); if (sim.tutStep < NTUT && TUT[sim.tutStep].cat >= 0) cat = TUT[sim.tutStep].cat; }
    }
    int tutTool() const { return sim.tutStep >= 0 && sim.tutStep < NTUT ? TUT[sim.tutStep].tool : -1; }
    void tutPanel() {
        int s = sim.tutStep; const TutStep& t = TUT[s];
        float w = 360; auto lines = ui.wrap(t.text, w - 28, FONT_SMALL);
        Rect r = { 10, 40, w, 74 + lines.size() * 19.0f + (t.info ? 40.0f : 18.0f) };
        float fl = clampf(1 - (rtime - tutFlash) * 1.5f, 0, 1);
        ui.panel(r, C4(0.02f + fl * 0.1f, 0.04f + fl * 0.15f, 0.06f + fl * 0.1f, 0.94f)); ui.border(r, C4(0.3f, 0.85f, 1, 0.5f + 0.5f * fl));
        float x = r.x + 14, y = r.y + 10;
        ui.text(x, y, strf("TUTORIAL  %d / %d", s + 1, NTUT), UI_ACC, FONT_SMALL);
        if (ui.button(Rect{ r.x + r.w - 64, r.y + 6, 54, 22 }, "Skip", false, true, UI_DIM, FONT_SMALL)) { sim.tutStep = -1; sim.msg("Tutorial skipped. Relaxed rules stay on.", V(0.6f, 0.9f, 1)); return; }
        ui.bar(Rect{ x, y + 22, w - 28, 3 }, (s + 0.0f) / NTUT, UI_ACC); y += 32;
        ui.text(x, y, t.title, UI_TXT, FONT_BODY); y += 28;
        for (auto& l : lines) { ui.text(x, y, l, C4(0.8f, 0.87f, 0.95f), FONT_SMALL); y += 19; }
        if (t.info) { if (ui.button(Rect{ r.x + r.w - 104, y + 8, 90, 26 }, s == NTUT - 1 ? "Finish" : "Next", true, true, UI_ACC, FONT_SMALL)) { sim.tutStep = s + 1 >= NTUT ? -1 : s + 1; tutFlash = rtime; sfx(S_CLICK, 0.4f); if (sim.tutStep >= 0 && TUT[sim.tutStep].cat >= 0) cat = TUT[sim.tutStep].cat; } }
        else ui.text(x, y + 2, "Waiting for you...", C4(0.5f, 0.7f, 0.85f, 0.6f + 0.4f * sinf(rtime * 3)), FONT_SMALL);
    }
    int put(int type, int x, int z, int r, int recipe = -1, int filter = 0) {
        bool c = sim.cheat; sim.cheat = true; int id = sim.place(type, x, z, r, true); sim.cheat = c;
        if (id >= 0) { if (recipe >= 0) sim.b[id].recipe = recipe; sim.b[id].filter = filter; sim.b[id].buildT = 1; } return id;
    }
    void tubes(int x0, int z0, int x1, int z1, int r) { int dx = x1 > x0 ? 1 : x1 < x0 ? -1 : 0, dz = z1 > z0 ? 1 : z1 < z0 ? -1 : 0; int x = x0, z = z0; while (true) { put(B_TUBE, x, z, r); if (x == x1 && z == z1) break; x += dx; z += dz; } }
    void buildDemo() {
        sim.techDone[T_ROUTING] = sim.techDone[T_HAB] = sim.techDone[T_BATTERY] = sim.techDone[T_MICRO] = sim.techDone[T_LAUNCH] = true;
        // iron: drone bay -> refinery -> fabricator (steel beams) -> core
        put(B_DRONEBAY, 24, 39, 0, 0); tubes(27, 40, 28, 40, 0); put(B_REFINERY, 29, 40, 0); tubes(31, 40, 32, 40, 0); put(B_FAB, 33, 39, 0, 10); tubes(36, 40, 38, 40, 0);
        // copper + silicate -> circuits -> core
        put(B_DRONEBAY, 24, 33, 0, 1); tubes(27, 34, 28, 34, 0); put(B_REFINERY, 29, 34, 0); tubes(31, 34, 32, 34, 0);
        put(B_DRONEBAY, 24, 28, 0, 2); tubes(27, 29, 28, 29, 0); put(B_REFINERY, 29, 29, 0); tubes(31, 29, 32, 29, 0); tubes(33, 29, 33, 32, 1);
        put(B_FAB, 33, 33, 0, 11); tubes(36, 34, 38, 34, 0); tubes(39, 34, 39, 38, 1);
        // core feeds circuits, a silo feeds iron: data cores -> lab
        sim.b[0].filter = I_CIRCUIT; tubes(42, 40, 43, 40, 0);
        put(B_STORAGE, 44, 36, 1, -1, I_IRON); tubes(44, 38, 44, 38, 1);
        put(B_FAB, 44, 39, 0, 14); tubes(47, 40, 48, 40, 0); put(B_LAB, 49, 39, 0);
        // power
        put(B_SOLAR, 26, 44, 0); put(B_SUBSTATION, 29, 43, 0); put(B_SOLAR, 30, 44, 0); put(B_SOLAR, 34, 44, 0); put(B_SOLAR, 38, 44, 0); put(B_SOLAR, 42, 44, 0);
        put(B_SUBSTATION, 28, 37, 0); put(B_SUBSTATION, 28, 31, 0); put(B_SUBSTATION, 34, 37, 0); put(B_SUBSTATION, 33, 43, 0); put(B_SUBSTATION, 47, 38, 0); put(B_SUBSTATION, 48, 44, 0); put(B_SUBSTATION, 38, 32, 0);
        put(B_BATTERY, 42, 36, 0);
        // water silos feed life support (hydroponics, electrolyzer)
        put(B_STORAGE, 34, 30, 0, -1, I_WATER); put(B_STORAGE, 38, 30, 0, -1, I_WATER);
        tubes(42, 30, 42, 33, 1); tubes(42, 34, 40, 34, 2);   // oxygen + hydrogen join the circuit line into the core
        // second solar row
        for (int x = 26; x <= 42; x += 4) put(B_SOLAR, x, 48, 0);
        put(B_SUBSTATION, 29, 47, 0); put(B_SUBSTATION, 37, 47, 0); put(B_SUBSTATION, 41, 47, 0); put(B_BATTERY, 47, 46, 0);
        // crew and space
        put(B_HAB, 45, 43, 0); put(B_LAUNCH, 49, 43, 0); put(B_HYDRO, 36, 29, 0); put(B_ELECTRO, 40, 30, 0);
        for (int x = 33; x <= 37; x++) put(B_TRUSS, x, 42, 0);
        for (int z = 32; z <= 38; z++) if (sim.at(37, z) < 0) put(B_TRUSS, 37, z, 0);
        for (int z = 32; z <= 33; z++) put(B_TRUSS, 40, z, 0); put(B_TRUSS, 41, 32, 0); put(B_TRUSS, 41, 33, 0);
        for (int x = 46; x <= 48; x++) put(B_TRUSS, x, 42, 0);
        int lb = sim.at(49, 43); if (lb >= 0) { sim.b[lb].buf[I_SATELLITE] = 1; sim.b[lb].buf[I_FUEL] = 6; }
        sim.crew = 9; sim.inv[I_OXYGEN] = 200; sim.inv[I_FOOD] = 150; sim.inv[I_WATER] = 400; sim.curTech = T_MAGTUBE;
        sim.recompute();
    }

    // ---------------- camera ----------------
    void updateCamera(float dt) {
        yaw = damp(yaw, tYaw, 12, dt); pitch = damp(pitch, tPitch, 12, dt); dist = damp(dist, tDist, 10, dt); camX = damp(camX, tX, 10, dt); camZ = damp(camZ, tZ, 10, dt);
        vec3 tgt = V(camX, 0.5f, camZ);
        float yw = yaw, pt = pitch, ds = dist;
        if (mode == MAP) { mapDist = damp(mapDist, tMapDist, 8, dt); tgt = V(0, 0, 0); yw = mapYaw; pt = mapPitch; ds = mapDist; }
        camPos = tgt + V(sinf(yw) * cosf(pt), sinf(pt), cosf(yw) * cosf(pt)) * ds;
        camF = norm(tgt - camPos); camR = norm(cross(camF, V(0, 1, 0))); camU = cross(camR, camF);
        tanY = tanf(0.5f * 50 * PI / 180); tanX = tanY * W / (float)H;
    }
    bool project(vec3 p, float& sx, float& sy) const {
        vec3 v = p - camPos; float z = dot(v, camF); if (z < 0.2f) return false;
        sx = (dot(v, camR) / (z * tanX) * 0.5f + 0.5f) * W; sy = (-dot(v, camU) / (z * tanY) * 0.5f + 0.5f) * H; return true;
    }
    vec3 rayDir(float mx, float my) const { float nx = mx / W * 2 - 1, ny = my / H * 2 - 1; return norm(camF + camR * (nx * tanX) - camU * (ny * tanY)); }
    bool groundHit(float mx, float my, float y, float& gx, float& gz) const { vec3 d = rayDir(mx, my); if (fabsf(d.y) < 1e-4f) return false; float t = (y - camPos.y) / d.y; if (t < 0) return false; vec3 p = camPos + d * t; gx = p.x; gz = p.z; return true; }
    void cellAt(float gx, float gz, int& cx, int& cz) const { cx = (int)floorf(gx + GW * 0.5f); cz = (int)floorf(gz + GH * 0.5f); }

    // ---------------- helpers ----------------
    std::string costStr(int type) const { std::string s; for (int k = 0; k < 4; k++) { const Cost& c = BLD[type].cost[k]; if (!c.item) continue; if (!s.empty()) s += ", "; s += strf("%d %s", c.n, ITEMS[c.item].name); } return s.empty() ? "free" : s; }
    bool goalCheck(int i) {
        const Sim& s = sim;
        auto any = [&](int type, bool linked) { for (const Bld& o : s.b) if (o.alive && o.type == type && o.buildT >= 1 && (!linked || o.linked)) return true; return false; };
        switch (i) {
        case 0: for (const Bld& o : s.b) if (o.alive && o.type == B_DRONEBAY && o.recipe == 0) return true; return false;
        case 1: return s.produced[I_IRON] >= 10; case 2: return s.produced[I_BEAM] >= 10; case 3: return any(B_SOLAR, true);
        case 4: return s.produced[I_CIRCUIT] >= 20; case 5: return s.techDone[T_ROUTING]; case 6: return s.produced[I_OXYGEN] >= 20; case 7: return s.produced[I_FOOD] >= 20;
        case 8: return any(B_HAB, false); case 9: return s.crew >= 10; case 10: return s.techDone[T_LAUNCH]; case 11: return s.sats[0] + s.sats[1] + s.sats[2] > 0;
        case 12: for (int p = 1; p < NPLANETS; p++) if (s.outpost[p] > 0) return true; return false; case 13: return s.techDone[T_WARP]; case 14: return s.won;
        } return false;
    }
    void sfx(int id, float g = 0.6f, float rate = 1) { if (au) au->play(id, g, rate); }

    // ---------------- per frame ----------------
    void frame(float dt, const Input& in, FrameDesc& f, int w, int h) {
        W = w; H = h; rtime += dt; f.clear(); shiftDown = in.down[VK_SHIFT] != 0;
        handleKeys(in);
        // simulation
        if (mode != TITLE && !paused && !showMenu) {
            simAcc += dt * speed; const float step = 1.0f / 30.0f; int n = 0;
            while (simAcc >= step && n < 40) { sim.update(step); simAcc -= step; n++; } if (n >= 40) simAcc = 0;
        } else if (mode == TITLE) { sim.inv[I_WATER] = tmax(sim.inv[I_WATER], 200); /* the backdrop demo has no ice line */ simAcc += dt; while (simAcc >= 1 / 30.0f) { sim.update(1 / 30.0f); simAcc -= 1 / 30.0f; } }
        if (mode != TITLE) { tutUpdate(); for (int i = 0; i < NGOALS; i++) if (!goalDone[i] && goalCheck(i)) { goalDone[i] = true; if (sim.tutStep < 0) { banner = strf("OBJECTIVE COMPLETE: %s", GOALS[i].text); bannerT = 4; sfx(S_DONE, 0.4f, 1.25f); } } }
        soundsFromSim();
        if (mode == PLAY) { warnT -= dt; if (warnT <= 0 && sim.crew > 0) { if (sim.inv[I_OXYGEN] < 12) { sim.msg("Oxygen is running low!", V(1, 0.4f, 0.3f)); warnT = 40; } else if (sim.inv[I_FOOD] < 8) { sim.msg("Food is running low!", V(1, 0.55f, 0.3f)); warnT = 40; } }
            autosaveT += dt; if (autosaveT > 120 && !testMode) { autosaveT = 0; if (sim.save(savePath.c_str())) hasSave = true; } }
        if (au) au->hum = mode == TITLE ? 0.2f : clampf(sim.demand / 600.0f, 0.1f, 1.0f);
        // camera input (uses last frame's UI capture)
        cameraInput(dt, in);
        updateCamera(dt);
        // UI
        ui.begin(&f, fa, (float)W, (float)H, in.mx, in.my, in.lDown, in.lPress, in.lRelease, in.rPress, in.wheel);
        if (mode == TITLE) { ui.clickUsed = showHelp; titleUI(); ui.clickUsed = false; if (showHelp) helpPanel(); }
        else {
            // layers drawn later sit on top, so shield what is underneath them from the click first
            auto shield = [&](Rect r) { if (r.in(in.mx, in.my)) { ui.clickUsed = true; ui.captured = true; } };
            if (showMenu) shield(menuRect()); if (showHelp) shield(Rect{ 0, 0, (float)W, (float)H });   // help closes on any click
            bool modalHit = ui.clickUsed;
            if (mode == PLAY) { if (showResearch) shield(researchRect()); if (showCrew) shield(crewRect()); }
            if (mode == PLAY) { badges(); }
            topBar();
            if (mode == PLAY) { toolbar(); if (sim.tutStep >= 0 && sim.tutStep < NTUT) tutPanel(); else goalsPanel(); messages(); if (sel >= 0 && !showResearch && !showCrew) inspector(); if (showInv) invPanel(); if (showPower) powerPanel(); }
            if (mode == MAP) mapUI();
            ui.clickUsed = modalHit;
            if (mode == PLAY) { if (showResearch) researchPanel(); if (showCrew) crewPanel(); }
            if (bannerT > 0) { bannerT -= dt; float a = clampf(bannerT, 0, 1); if (!showResearch && !showCrew) ui.textShadow(W * 0.5f, H * 0.2f, banner, C4(0.5f, 1, 0.6f, a), FONT_BODY, 1); }
            if (sim.won && sim.time - sim.wonT < 20) { float a = clampf((sim.time - sim.wonT) * 0.3f, 0, 1) * clampf(20 - (sim.time - sim.wonT), 0, 1); ui.textShadow(W * 0.5f, H * 0.3f, "THE GATE IS OPEN", C4(0.5f, 0.95f, 1, a), FONT_TITLE, 1); ui.textShadow(W * 0.5f, H * 0.3f + 50, "You built a road to the stars. Keep playing as long as you like.", C4(0.8f, 0.9f, 1, a), FONT_BODY, 1); }
            ui.clickUsed = false;
            if (showHelp) helpPanel();
            if (showMenu) menuPanel();
        }
        // world interaction
        if (mode == PLAY && !ui.captured && !showMenu) worldInput(in); else { hoverOk = false; hoverB = -1; }
        if (in.lRelease || !in.lDown) dragging = false;   // a drag released over the UI (or lost) must not linger
        if (hoverB >= (int)sim.b.size() || (hoverB >= 0 && !sim.b[hoverB].alive)) hoverB = -1;
        sim.nextQueued();
        if (mode == MAP && !ui.captured) mapInput(in);
        ui.drawTip();
        // scene
        buildScene(f);
        lastMx = in.mx; lastMy = in.my;
    }

    void soundsFromSim() {
        float mx = lastEvT;
        for (const SimEvent& e : sim.events) if (e.t > lastEvT) { mx = tmax(mx, e.t);
            if (mode == TITLE) continue;
            if (e.kind == EV_SHUTTLE) sfx(S_ARRIVE, 0.35f); else if (e.kind == EV_LAUNCH) sfx(S_LAUNCH, 0.7f); else if (e.kind == EV_FREIGHT) sfx(S_ARRIVE, 0.3f, 0.8f); else if (e.kind == EV_RESEARCH) sfx(S_DONE, 0.6f); else if (e.kind == EV_DEBRIS) sfx(S_REMOVE, 0.7f, 0.6f); }
        lastEvT = mx;
        float mm = lastMsgT;
        for (const Msg& m : sim.msgs) if (m.t > lastMsgT) { mm = tmax(mm, m.t); if (mode != TITLE && m.col.x > 0.95f && m.col.y < 0.6f) sfx(S_ALERT, 0.35f); }
        lastMsgT = mm;
    }

    void handleKeys(const Input& in) {
        const bool* p = in.press;
        if (p[VK_F1]) showHelp = !showHelp;
        if (mode == TITLE) { if (p[VK_ESCAPE]) showHelp = false; return; }
        if (p[VK_ESCAPE]) {
            if (showHelp) showHelp = false; else if (showResearch || showCrew || showInv || showPower) { showResearch = showCrew = showInv = showPower = false; }
            else if (mode == MAP) mode = PLAY; else if (tool != TOOL_SELECT) { tool = TOOL_SELECT; dragging = false; } else if (sel >= 0) sel = -1; else showMenu = !showMenu;
            sfx(S_CLICK, 0.3f);
        }
        if (showMenu) return;
        if (p[VK_SPACE]) { paused = !paused; sfx(S_CLICK, 0.3f); }
        if (p['T']) { showResearch = mode == MAP ? true : !showResearch; mode = PLAY; showCrew = showInv = false; sfx(S_CLICK, 0.3f); }
        if (p['C']) { showCrew = mode == MAP ? true : !showCrew; mode = PLAY; showResearch = showInv = false; sfx(S_CLICK, 0.3f); }
        if (p['I']) { showInv = mode == MAP ? true : !showInv; mode = PLAY; showResearch = showCrew = false; sfx(S_CLICK, 0.3f); }
        if (p['M']) { mode = mode == MAP ? PLAY : MAP; sfx(S_CLICK, 0.3f); }
        if (p['G']) { showPower = !showPower; sfx(S_CLICK, 0.3f); }
        if (p['U'] && mode == PLAY && sel >= 0 && sel < (int)sim.b.size() && sim.b[sel].alive && upgradable(sim.b[sel].type)) tryUpgrade(sel);
        if (p[VK_OEM_PLUS] || p[VK_ADD]) speed = tmin(speed * 2, 8); if (p[VK_OEM_MINUS] || p[VK_SUBTRACT]) speed = tmax(speed / 2, 1);
        if (mode != PLAY) return;
        if (p['R']) {
            if (tool == TOOL_SELECT && sel >= 0 && sim.b[sel].alive && sim.b[sel].type != B_CORE) rotateSel(in.down[VK_SHIFT]);   // R on a selected module turns it in place
            else { rot = (rot + (in.down[VK_SHIFT] ? 3 : 1)) & 3; sfx(S_ROTATE, 0.3f); } }
        if (p['X']) { tool = tool == TOOL_DECON ? TOOL_SELECT : TOOL_DECON; dragging = false; sfx(S_CLICK, 0.3f); }
        if (p['F'] || p['P']) pipette();
        for (int k = 0; k < C_COUNT; k++) if (p['1' + k]) { cat = k; sfx(S_CLICK, 0.25f); }
        if ((p[VK_DELETE] || p[VK_BACK]) && sel >= 0 && sim.b[sel].alive && sim.b[sel].type != B_CORE) { sim.remove(sel); sel = -1; sfx(S_REMOVE, 0.5f); }
        if (p[VK_F5]) { if (sim.save(savePath.c_str())) { hasSave = true; sim.msg("Saved.", V(0.5f, 1, 0.6f)); } }
        if (p[VK_F9]) {   // loading throws away unsaved progress, so it takes a second press
            if (rtime - f9T > 2.5f) { f9T = rtime; sim.msg("Press F9 again to load the last save (unsaved progress is lost).", V(1, 0.8f, 0.4f)); }
            else { f9T = -100; if (sim.load(savePath.c_str())) { sel = -1; hoverB = -1; crewPos.clear(); memset(goalDone, 0, sizeof goalDone); for (int i = 0; i < NGOALS; i++) goalDone[i] = goalCheck(i); } else sim.msg(sim.loadErr, V(1, 0.5f, 0.4f)); } }
    }
    void tryUpgrade(int id) {
        Bld& o = sim.b[id];
        if (sim.upgrade(id)) { sfx(S_BUILD, 0.6f, 0.8f); sim.msg(strf("%s upgraded to Mk II.", BLD[o.type].name), V(1, 0.85f, 0.4f)); return; }
        sfx(S_ERROR, 0.4f);
        if (o.level > 0) return;
        if (!sim.techDone[T_UPGRADE]) sim.msg("Research Module Upgrades first.", V(1, 0.6f, 0.4f)); else sim.msg("A Mk II upgrade needs 4 Processors and 4 Hull Panels.", V(1, 0.6f, 0.4f));
    }
    std::string bldName(const Bld& o) const { return std::string(BLD[o.type].name) + (o.level > 0 ? " Mk II" : ""); }
    void rotateSel(bool back) {
        Bld& o0 = sim.b[sel]; int nr = (o0.rot + (back ? 3 : 1)) & 3; Bld copy = o0; sim.remove(sel, false); int id = -1;
        for (int tries = 0; tries < 4 && id < 0; tries++) { bool c = sim.cheat; sim.cheat = true; id = sim.place(copy.type, copy.x, copy.z, nr, true); sim.cheat = c; if (id < 0) nr = (nr + (back ? 3 : 1)) & 3; }
        if (id >= 0) { Bld& nb = sim.b[id]; int keepRot = nb.rot, kw = nb.w, kh = nb.h; nb = copy; nb.rot = keepRot; nb.w = kw; nb.h = kh; nb.alive = true; sel = id; sfx(S_ROTATE, 0.4f);
            if (keepRot == copy.rot) sim.msg("No room to turn it here.", V(1, 0.7f, 0.4f)); } else sel = -1;
    }
    // pipette: pick up the hovered module as the build tool, with its rotation and recipe / filter
    void pipette() {
        if (hoverB < 0 || !sim.b[hoverB].alive) return; const Bld& o = sim.b[hoverB];
        if (o.type == B_CORE) return;
        if (!sim.unlocked(o.type)) { sfx(S_ERROR, 0.4f); return; }
        tool = o.type; rot = o.rot; cat = BLD[o.type].cat; pipRecipe = o.recipe; pipFilter = o.filter; dragging = false; sfx(S_CLICK, 0.35f);
    }
    void cameraInput(float dt, const Input& in) {
        if (mode == TITLE) { tYaw += dt * 0.05f; tPitch = 0.62f; tDist = 30; tX = 3; tZ = 1; return; }
        bool overUI = ui.captured;
        float dx = in.mx - lastMx, dy = in.my - lastMy;
        if (in.rPress) { rdragged = false; rdx = rdy = 0; }
        if (in.rDown || in.mDown) { rdx += fabsf(dx); rdy += fabsf(dy); if (rdx + rdy > 4) rdragged = true;
            if (rdragged || in.mDown) { if (mode == MAP) { mapYaw -= dx * 0.006f; mapPitch = clampf(mapPitch + dy * 0.005f, 0.15f, 1.45f); } else { tYaw -= dx * 0.006f; tPitch = clampf(tPitch + dy * 0.005f, 0.25f, 1.45f); } } }
        if (in.mPress) mdMove = 0; if (in.mDown) mdMove += fabsf(dx) + fabsf(dy);
        if (in.mRelease && mdMove < 5 && mode == PLAY && !overUI) pipette();   // middle click without dragging = pipette
        if (in.rRelease && !rdragged && mode == PLAY && !in.down[VK_SHIFT]) { if (tool != TOOL_SELECT) { tool = TOOL_SELECT; dragging = false; } else sel = -1; }
        if (!overUI && in.wheel != 0) { if (mode == MAP) tMapDist = clampf(tMapDist * powf(0.88f, in.wheel), 12, 140); else tDist = clampf(tDist * powf(0.88f, in.wheel), 6, 90); }
        if (mode == MAP) return;
        float sp = tDist * 0.9f * dt; vec3 fw = V(-sinf(yaw), 0, -cosf(yaw)), rt = V(cosf(yaw), 0, -sinf(yaw));
        vec3 mv = V(0, 0, 0);
        if (in.down['W'] || in.down[VK_UP]) mv += fw; if (in.down['S'] || in.down[VK_DOWN]) mv -= fw; if (in.down['D'] || in.down[VK_RIGHT]) mv += rt; if (in.down['A'] || in.down[VK_LEFT]) mv -= rt;
        if (in.down[VK_SHIFT]) sp *= 2.2f;
        tX = clampf(tX + mv.x * sp, -GW * 0.5f, GW * 0.5f); tZ = clampf(tZ + mv.z * sp, -GH * 0.5f, GH * 0.5f);
        if (in.down['Q']) tYaw += dt * 1.8f; if (in.down['E']) tYaw -= dt * 1.8f;
    }

    // place origin for a building centred on the hovered cell
    void origin(int type, int r, int cx, int cz, int& x0, int& z0) const { int w, h; footprint(type, r, w, h); x0 = cx - (w - 1) / 2; z0 = cz - (h - 1) / 2; }
    // drag path for tubes / truss: an L, first along the longer axis, then the other; each cell gets the direction it flows
    void lineCells(int x0, int z0, int x1, int z1, std::vector<int>& xs, std::vector<int>& zs, std::vector<int>& ds) const {
        xs.clear(); zs.clear(); ds.clear();
        int dx = x1 - x0, dz = z1 - z0, x = x0, z = z0;
        auto add = [&](int d) { xs.push_back(x); zs.push_back(z); ds.push_back(d); };
        if (!dx && !dz) { add(rot); return; }
        int sx = dx > 0 ? 0 : 2, sz = dz > 0 ? 1 : 3;
        if (abs(dx) >= abs(dz)) { while (x != x1) { add(sx); x += DX[sx]; } while (z != z1) { add(sz); z += DZ[sz]; } add(dz ? sz : sx); }
        else { while (z != z1) { add(sz); z += DZ[sz]; } while (x != x1) { add(sx); x += DX[sx]; } add(dx ? sx : sz); }
    }
    bool isLineTool() const { return tool == B_TUBE || tool == B_TRUSS; }
    void worldInput(const Input& in) {
        hoverB = -1; hoverOk = false;
        float gx, gz; if (!groundHit(in.mx, in.my, 0, gx, gz)) return;
        cellAt(gx, gz, hx, hz);
        // pick buildings with a few heights so tall modules are easy to click
        for (float y = 1.4f; y >= -0.01f; y -= 0.35f) { float ax, az; if (!groundHit(in.mx, in.my, y, ax, az)) continue; int cx, cz; cellAt(ax, az, cx, cz); int id = sim.at(cx, cz); if (id >= 0) { hoverB = id; break; } }
        if (tool > 0) {
            int x0, z0; origin(tool, rot, hx, hz, x0, z0);
            hoverOk = sim.fits(tool, x0, z0, rot) && sim.affordable(tool);
            if (isLineTool()) {
                if (in.lPress) { dragging = true; dragX0 = hx; dragZ0 = hz; }
                if (dragging && in.lRelease) {
                    std::vector<int> xs, zs, ds; lineCells(dragX0, dragZ0, hx, hz, xs, zs, ds); int placed = 0, failed = 0;
                    for (size_t i = 0; i < xs.size(); i++) { if (sim.at(xs[i], zs[i]) >= 0) { int id = sim.at(xs[i], zs[i]); if (tool == B_TUBE && sim.b[id].type == B_TUBE && sim.b[id].rot != ds[i]) { sim.b[id].rot = ds[i]; placed++; } continue; } if (sim.place(tool, xs[i], zs[i], tool == B_TUBE ? ds[i] : 0) >= 0) placed++; else failed++; }
                    if (tool == B_TUBE && xs.size() > 1) rot = ds.back();
                    if (failed && !sim.affordable(tool)) sim.msg(strf("Ran out of materials: %d of the line not built.", failed), V(1, 0.6f, 0.4f));
                    if (placed) sfx(S_BUILD, 0.45f, 1.3f); if (failed && !placed) sfx(S_ERROR, 0.4f); dragging = false;
                }
            } else if (in.lPress) {
                if (hoverOk) { int id = sim.place(tool, x0, z0, rot); if (id >= 0) { sfx(S_BUILD, 0.55f); Bld& nb = sim.b[id];
                    bool got = false; if (pipRecipe >= 0 && pipRecipe < NRECIPES && RECIPES[pipRecipe].bt == tool && sim.recipeUnlocked(pipRecipe)) { nb.recipe = pipRecipe; got = true; }
                    if (pipFilter > 0 && (tool == B_SORTER || tool == B_STORAGE)) nb.filter = pipFilter;
                    if (!got && (tool == B_FAB || tool == B_DRONEBAY)) sel = id; } }
                else { sfx(S_ERROR, 0.4f); if (!sim.affordable(tool)) sim.msg(strf("Not enough materials for %s: needs %s.", BLD[tool].name, costStr(tool).c_str()), V(1, 0.6f, 0.4f)); }
            }
            return;
        }
        if (tool == TOOL_DECON) {
            if (in.lDown && hoverB >= 0 && sim.b[hoverB].type != B_CORE) { sim.remove(hoverB); if (sel == hoverB) sel = -1; sfx(S_REMOVE, 0.45f); hoverB = -1; }
            return;
        }
        bool shift = in.down[VK_SHIFT] != 0;
        if (shift && in.rPress && hoverB >= 0) {   // Shift+right click: copy settings
            const Bld& o = sim.b[hoverB]; clipType = o.type; clipRecipe = o.recipe; clipFilter = o.filter; clipPrio = o.prio;
            sim.msg(strf("Copied %s settings. Shift+click a matching module to paste.", BLD[o.type].name)); sfx(S_CLICK, 0.35f); return; }
        if (shift && in.lPress && hoverB >= 0 && clipType) {   // Shift+left click: paste settings
            Bld& o = sim.b[hoverB];
            if (o.type != clipType) { sim.msg(strf("Clipboard holds %s settings.", BLD[clipType].name), V(1, 0.7f, 0.4f)); sfx(S_ERROR, 0.3f); return; }
            if (clipRecipe != o.recipe && clipRecipe >= 0 && RECIPES[clipRecipe].bt == o.type && o.type != B_REFINERY) { for (int k = 0; k < I_COUNT; k++) { sim.inv[k] += o.buf[k]; o.buf[k] = 0; } sim.refundCraft(o); o.recipe = clipRecipe; }
            o.filter = clipFilter; o.prio = clipPrio; sfx(S_ROTATE, 0.4f); return; }
        if (in.lPress) { sel = hoverB; if (sel >= 0) sfx(S_CLICK, 0.3f); }
    }

    // ---------------- UI pieces ----------------
    void itemSwatch(float x, float y, int item, float s = 12) { ui.rect(Rect{ x, y, s, s }, CV(ITEMS[item].col)); ui.border(Rect{ x, y, s, s }, C4(0, 0, 0, 0.6f)); }
    void titleUI() {
        float cx = W * 0.5f, y = H * 0.2f;
        ui.textShadow(cx, y, "S P A K", C4(0.92f, 0.97f, 1), FONT_TITLE, 1);
        ui.textShadow(cx, y + 56, "an orbital factory", UI_ACC, FONT_BODY, 1);
        float bw = 260, bh = 40; float by = H * 0.47f;
        float yy = by;
        if (hasSave) { if (ui.button(Rect{ cx - bw / 2, yy, bw, bh }, "Continue")) { if (sim.load(savePath.c_str())) { mode = PLAY; sel = -1; hoverB = -1; crewPos.clear(); titleErr.clear(); for (int i = 0; i < NGOALS; i++) goalDone[i] = goalCheck(i); tYaw = 0.6f; tPitch = 0.85f; tDist = 26; tX = tZ = 0; sfx(S_DONE, 0.4f); } else { titleErr = sim.loadErr; hasSave = false; newConfirmT = -100; sfx(S_ERROR, 0.4f); newGame(true); } } yy += 50; }
        if (!titleErr.empty()) ui.textShadow(cx, by - 30, titleErr, UI_WARN, FONT_SMALL, 1);
        bool confirm = hasSave && rtime - newConfirmT < 3;
        auto startBtn = [&](int kind, const char* label, const std::vector<std::string>& tip) {
            bool c = confirm && newConfirmKind == kind; Rect r = { cx - bw / 2, yy, bw, bh };
            if (ui.button(r, c ? "Click again: replaces your save" : label, c, true, c ? UI_WARN : UI_ACC)) {
                if (hasSave && !c) { newConfirmT = rtime; newConfirmKind = kind; } else startGame(kind == 1, pickRelaxed); }
            if (ui.hover(r)) ui.setTip(tip); yy += 50; };
        startBtn(1, hasSave ? "Tutorial" : "Tutorial (start here)", { "Tutorial", "A guided first station, one step at a time.", "~Relaxed rules are always on." });
        startBtn(2, "New Station", { "New Station", "An empty station and the objectives list.", pickRelaxed ? "~Relaxed rules on." : "~Standard rules." });
        { Rect r = { cx - bw / 2, yy - 4, bw, 28 }; bool h = ui.hover(r);
            ui.rect(r, h ? C4(0.1f, 0.15f, 0.21f, 0.92f) : C4(0.04f, 0.06f, 0.09f, 0.85f));
            ui.rect(Rect{ r.x + 10, r.y + 7, 14, 14 }, pickRelaxed ? UI_ACC : C4(0.1f, 0.14f, 0.2f, 0.9f)); ui.border(Rect{ r.x + 10, r.y + 7, 14, 14 }, UI_ACC);
            ui.text(r.x + 34, r.y + 5, pickRelaxed ? "Relaxed rules: on" : "Relaxed rules: off", h || pickRelaxed ? UI_TXT : C4(0.7f, 0.78f, 0.86f), FONT_SMALL);
            if (h) ui.setTip({ "Relaxed rules", "Life support runs at half speed and crew never leave.", "~Good for learning or just building." });
            if (ui.click(r)) { pickRelaxed = !pickRelaxed; sfx(S_CLICK, 0.3f); } yy += 34; }
        if (ui.button(Rect{ cx - bw / 2, yy, bw, bh }, "Quit")) { quitRequested = true; }
        ui.text(cx, H - 60.0f, "Backdrop baked live by UniverseBox: physically based atmosphere, galaxy and stars", UI_DIM, FONT_SMALL, 1);
        if (skyProgress < 1) { Rect r = { cx - 150, H - 34.0f, 300, 8 }; ui.bar(r, skyProgress, UI_ACC); ui.text(cx, H - 52.0f, "", UI_DIM, FONT_SMALL, 1); }
        ui.text(cx, H - 24.0f, "F1 controls", UI_DIM, FONT_SMALL, 1);
    }
    bool quitRequested = false; std::string titleErr; bool showPower = false;
    void topBar() {
        Rect r = { 0, 0, (float)W, 34 }; ui.panel(r, C4(0.02f, 0.035f, 0.055f, 0.9f));
        float x = 12; if (W >= 1400) { ui.text(x, 6, "SPAK", UI_ACC, FONT_BODY); x += 62; }
        auto stat = [&](const std::string& label, const std::string& val, Col c, float wmin, const std::vector<std::string>& tip) {
            float w = tmax(wmin * 0.7f, ui.textW(label, FONT_SMALL) + ui.textW(val) + 12); Rect rr = { x, 3, w, 28 };
            ui.text(x + 4, 9, label, UI_DIM, FONT_SMALL); ui.text(x + 8 + ui.textW(label, FONT_SMALL), 6, val, c);
            if (ui.hover(rr)) ui.setTip(tip); x += w + 6; return ui.click(rr); };
        float net = sim.gen - sim.demand; float px0 = x;
        if (stat("POWER", strf("%.0f / %.0f kW", sim.demand, sim.gen), sim.satisfaction < 0.99f ? UI_BAD : (net < 50 ? UI_WARN : UI_GOOD), 170,
             { "Power", strf("Generating %.0f kW, using %.0f kW", sim.gen, sim.demand), strf("Satisfaction %.0f%%", sim.satisfaction * 100), strf("Batteries %.1f / %.1f MJ", sim.batE / 1000, sim.batCap / 1000), "~Machines slow down when demand exceeds supply.", "~Click or press G for the power graph." })) { showPower = !showPower; }
        if (sim.batCap > 0) { ui.bar(Rect{ px0 + 4, 28, x - px0 - 14, 3 }, sim.batE / sim.batCap, C4(1, 0.8f, 0.3f)); }
        bool day = sim.sunVis > 0.5f; float ein = sim.eclipseIn();
        stat(day ? "ECLIPSE IN" : "SUNRISE IN", strf("%d:%02d", (int)ein / 60, (int)ein % 60), day ? C4(1, 0.9f, 0.5f) : C4(0.6f, 0.7f, 1), 90, { day ? "Orbital day" : "Eclipse: the planet blocks the sun", day ? "Time until the eclipse. Solar arrays stop in the shadow." : "Time until sunrise.", "~Batteries carry you through the dark." });
        if (stat("CREW", strf("%d / %d", sim.crew, sim.beds), sim.crew > sim.beds ? UI_BAD : UI_TXT, 90, { "Crew", strf("%d crew, %d beds, %d jobs", sim.crew, sim.beds, sim.crewNeeded), "~New crew arrive by shuttle while beds are free.", "~Click or press C for the crew panel." })) { mode = PLAY; showCrew = !showCrew; showResearch = showInv = false; }
        stat("MORALE", strf("%.0f%%", sim.morale), sim.morale < 35 ? UI_BAD : sim.morale < 55 ? UI_WARN : UI_GOOD, 80, { "Morale", "Crewed modules run at " + strf("%.0f%%", sim.crewMult() * 100) + " speed.", "~Oxygen, food, water, beds and power keep it up." });
        stat("O2", strf("%d", sim.inv[I_OXYGEN]), sim.shortO2 ? UI_BAD : sim.inv[I_OXYGEN] < 15 ? UI_WARN : UI_TXT, 54, { "Oxygen in storage" });
        stat("FOOD", strf("%d", sim.inv[I_FOOD]), sim.shortFood ? UI_BAD : sim.inv[I_FOOD] < 10 ? UI_WARN : UI_TXT, 60, { "Food in storage" });
        stat("H2O", strf("%d", sim.inv[I_WATER]), sim.shortWater ? UI_BAD : UI_TXT, 54, { "Water in storage" });
        if (stat("STORE", strf("%d / %d", sim.invTotal(), sim.capacity), sim.invTotal() >= sim.capacity ? UI_BAD : UI_TXT, 100, { "Station storage", "~The Core and Storage Silos share one inventory.", "~Click or press I to see it." })) { mode = PLAY; showInv = !showInv; showResearch = showCrew = false; }
        if (sim.stormPhase > 0) { bool on = sim.stormPhase == 2; float pulse = 0.6f + 0.4f * sinf(rtime * 6);
            stat(on ? "STORM" : "STORM IN", strf("%d:%02d", (int)sim.stormT / 60, (int)sim.stormT % 60), on ? C4(1, 0.35f * pulse, 0.3f * pulse) : UI_WARN, 90, { on ? "Debris storm!" : "Debris storm incoming", "Unshielded solar arrays, production and crew modules can be knocked out.", "~Deflectors (Power tab) shield everything within 6 cells.", "~Repairs use 2 Hull Panels per module." }); }
        if (sim.richT > 0) stat("RICH ROCK", strf("%d:%02d", (int)sim.richT / 60, (int)sim.richT % 60), C4(1, 0.85f, 0.4f), 100, { strf("Rich %s asteroid", ITEMS[sim.richItem].name), strf("Drone Bays mining %s work 3x faster until it drifts away.", ITEMS[sim.richItem].name), "~Switch a few bays over to cash in." });
        // research (drops to a second row when the bar is too narrow)
        { float bw = 200; float ry = 5; bool row2 = W - 250.0f - x < bw; if (row2) { x = W - 8 - bw - 12; ry = 40; ui.panel(Rect{ x - 6, ry - 3, bw + 12, 30 }, C4(0.02f, 0.035f, 0.055f, 0.85f)); }
          Rect rr = { x, ry, bw, 24 };
          if (sim.curTech >= 0) { const TechDef& T = TECHS[sim.curTech]; ui.text(x, ry - 1, T.name + std::string(sim.techQueue.empty() ? "" : strf("  (+%d queued)", (int)sim.techQueue.size())), C4(0.8f, 0.6f, 1), FONT_SMALL); ui.bar(Rect{ x, ry + 17, bw, 6 }, sim.techProg[sim.curTech] / T.units, C4(0.7f, 0.45f, 1));
              if (ui.hover(rr)) ui.setTip({ "Researching " + std::string(T.name), strf("%.0f / %d units", sim.techProg[sim.curTech], T.units), "~Click or press T for the research tree." });
              if (ui.click(rr)) { mode = PLAY; showResearch = !showResearch; showCrew = showInv = false; } }
          else if (ui.button(rr, "Pick research (T)", false, true, C4(0.8f, 0.55f, 1), FONT_SMALL)) { mode = PLAY; showResearch = true; showCrew = showInv = false; }
          x += bw + 4; }
        // speed + buttons on the right
        float rx = W - 8.0f;
        auto rbtn = [&](const char* s, bool on, float w) { rx -= w; bool c = ui.button(Rect{ rx, 5, w, 24 }, s, on, true, UI_ACC, FONT_SMALL); rx -= 4; return c; };
        if (rbtn("?", showHelp, 24)) showHelp = !showHelp;
        if (rbtn("Map", mode == MAP, 50)) mode = mode == MAP ? PLAY : MAP;
        if (rbtn("Crew", showCrew && mode == PLAY, 50)) { showCrew = mode == MAP ? true : !showCrew; mode = PLAY; showResearch = showInv = false; }
        if (rbtn("Tech", showResearch && mode == PLAY, 50)) { showResearch = mode == MAP ? true : !showResearch; mode = PLAY; showCrew = showInv = false; }
        if (rbtn(paused ? "PAUSED" : strf("x%d", speed).c_str(), paused, paused ? 64 : 40)) { if (paused) paused = false; else { speed = speed >= 8 ? 1 : speed * 2; } }
    }
    void toolbar() {
        float tw = 132, th = 58, pad = 6;
        std::vector<int> items; for (int t = B_TUBE; t < B_COUNT; t++) if (BLD[t].cat == cat && t != B_CORE) items.push_back(t);
        float wTot = tmax(items.size() * (tw + pad) + pad, (C_COUNT + 1) * 110.0f + 8);
        float x0 = (W - wTot) * 0.5f, y0 = H - th - 44;
        ui.panel(Rect{ x0, y0 - 4, wTot, th + 48 });
        int tt = tutTool(); float pulse = 0.5f + 0.5f * sinf(rtime * 5);
        auto tutGlow = [&](Rect r) { Rect o = { r.x - 3, r.y - 3, r.w + 6, r.h + 6 }; ui.border(o, C4(0.4f, 0.95f, 1, 0.35f + 0.65f * pulse)); ui.border(Rect{ o.x - 1, o.y - 1, o.w + 2, o.h + 2 }, C4(0.4f, 0.95f, 1, 0.3f * pulse)); };
        for (int k = 0; k < C_COUNT; k++) { Rect r = { x0 + 4 + k * 110.0f, y0, 106, 26 }; if (ui.button(r, strf("%d %s", k + 1, CAT_NAMES[k]), cat == k, true, CV(CAT_COL[k]), FONT_SMALL)) { cat = k; sfx(S_CLICK, 0.25f); }
            if (tt > 0 && BLD[tt].cat == k && cat != k) tutGlow(r); }
        float x = x0 + pad, y = y0 + 32;
        for (int t : items) {
            Rect r = { x, y, tw, th - 8 }; bool un = sim.unlocked(t), af = sim.affordable(t); bool on = tool == t;
            Col acc = CV(CAT_COL[cat]);
            ui.rect(r, on ? C4(acc.r * 0.3f, acc.g * 0.3f, acc.b * 0.3f, 0.95f) : (ui.hover(r) ? C4(0.12f, 0.17f, 0.23f, 0.95f) : C4(0.06f, 0.085f, 0.115f, 0.92f))); ui.border(r, on ? acc : C4(0.2f, 0.3f, 0.4f, 0.8f));
            ui.rect(Rect{ x, y, 3, th - 8 }, un ? acc : C4(0.3f, 0.3f, 0.3f));
            ui.text(x + 8, y + 4, BLD[t].name, un ? (af ? UI_TXT : C4(1, 0.65f, 0.55f)) : UI_DIM, FONT_SMALL);
            ui.text(x + 8, y + 24, un ? strf("%dx%d%s%s", BLD[t].w, BLD[t].h, BLD[t].power > 0 ? strf("  %.0fkW", BLD[t].power).c_str() : "", BLD[t].crew ? strf("  %d crew", BLD[t].crew).c_str() : "") : "locked", UI_DIM, FONT_SMALL);
            if (ui.hover(r)) { std::vector<std::string> tp = { BLD[t].name }; for (auto& l : ui.wrap(BLD[t].desc, 300, FONT_SMALL)) tp.push_back(l); tp.push_back(std::string(af ? "" : "!") + "Cost: " + costStr(t));
                if (BLD[t].power > 0) tp.push_back(strf("~Power: %.0f kW", BLD[t].power)); if (BLD[t].gen > 0) tp.push_back(strf("~Generates: %.0f kW", BLD[t].gen)); if (BLD[t].crew > 0) tp.push_back(strf("~Crew: %d", BLD[t].crew));
                if (!un) tp.push_back(std::string("!Needs research: ") + TECHS[BLD[t].tech].name); ui.setTip(tp); }
            if (un && ui.click(r)) { tool = on ? TOOL_SELECT : t; pipRecipe = -1; pipFilter = 0; sfx(S_CLICK, 0.3f); }
            if (t == tt && !on) tutGlow(r);
            x += tw + pad;
        }
        // tool hints
        std::string hint = tool > 0 ? (isLineTool() ? "Drag to lay a line   R rotate   right-click to stop" : "Click to place   R rotate   right-click to stop") : tool == TOOL_DECON ? "Deconstruct: click or drag over modules (full refund)   X / right-click to stop" : "Click a module to inspect   F pipette   X deconstruct   WASD pan   right-drag orbit   F1 help";
        ui.textShadow(W * 0.5f, H - 22.0f, hint, UI_DIM, FONT_SMALL, 1);
        Rect dr = { x0 + wTot - 110, y0, 106, 26 }; if (ui.button(dr, "X Remove", tool == TOOL_DECON, true, UI_BAD, FONT_SMALL)) tool = tool == TOOL_DECON ? TOOL_SELECT : TOOL_DECON;
    }
    void goalsPanel() {
        int shown = 0; float y = 46; Rect r = { 10, 40, 320, 0 };
        std::vector<int> g; for (int i = 0; i < NGOALS && g.size() < 3; i++) if (!goalDone[i]) g.push_back(i);
        r.h = 30 + g.size() * 22.0f + 6; if (g.empty()) r.h = 52;
        ui.panel(r); ui.text(18, y, "OBJECTIVES", UI_ACC, FONT_SMALL); y += 24;
        for (int i : g) { ui.rect(Rect{ 20, y + 5, 7, 7 }, shown == 0 ? UI_ACC : UI_DIM); ui.text(34, y, GOALS[i].text, shown == 0 ? UI_TXT : UI_DIM, FONT_SMALL); y += 22; shown++; }
        if (g.empty()) ui.text(34, y, "All done. The stars are yours.", UI_GOOD, FONT_SMALL);
    }
    void messages() {
        float y = H - 160.0f; int n = 0;
        for (int i = (int)sim.msgs.size() - 1; i >= 0 && n < 6; i--) { const Msg& m = sim.msgs[i]; float age = sim.time - m.t; if (age > 14 || age < 0) continue; float a = clampf(14 - age, 0, 1);
            ui.textShadow(14, y, m.text, C4(m.col.x, m.col.y, m.col.z, a), FONT_SMALL); y -= 20; n++; }
    }
    void badges() {
        for (size_t i = 0; i < sim.b.size(); i++) { const Bld& o = sim.b[i]; if (!o.alive || o.buildT < 1) continue;
            int st = o.status; const char* g = 0; Col c = UI_BAD;
            if (o.type == B_TUBE || o.type == B_TRUSS || o.type == B_ROUTER || o.type == B_SORTER) continue;
            if (o.type == B_SUBSTATION) { if (!o.linked) { g = "L"; c = UI_WARN; } }
            else if (st == ST_NOPOWER) g = "P"; else if (st == ST_NOLINK) { g = "P"; c = UI_WARN; } else if (st == ST_NOCREW) { g = "C"; c = UI_WARN; } else if (st == ST_NORECIPE) { g = "?"; c = UI_ACC; } else if (st == ST_BLOCKED) { g = "!"; c = UI_WARN; } else if (st == ST_UNREACHABLE) { g = "X"; } else if (st == ST_DAMAGED) { g = "D"; }
            if (!g) continue;
            float sx, sy; if (!project(sim.center(o) + V(0, 2.2f, 0), sx, sy)) continue;
            float pulse = 0.75f + 0.25f * sinf(rtime * 5);
            ui.circle(sx, sy, 11, C4(0, 0, 0, 0.6f)); ui.circle(sx, sy, 9, C4(c.r * pulse, c.g * pulse, c.b * pulse, 0.95f)); ui.text(sx, sy - 9, g, C4(0.02f, 0.02f, 0.03f), FONT_SMALL, 1);
            Rect hr = { sx - 10, sy - 10, 20, 20 }; if (ui.hover(hr)) ui.setTip({ bldName(o), STATUS_TXT[st] });
        }
        // ghost cost readout
        if (tool > 0 && hx >= 0) { float sx, sy; vec3 c = cellPos((float)hx, (float)hz); if (project(c + V(0, 1.6f, 0), sx, sy)) { Col col = sim.affordable(tool) ? UI_TXT : UI_BAD; std::string nm = BLD[tool].name; if (pipRecipe >= 0 && pipRecipe < NRECIPES && RECIPES[pipRecipe].bt == tool) nm += std::string(": ") + RECIPES[pipRecipe].name;
                if (isLineTool() && dragging) { std::vector<int> xs, zs, ds; lineCells(dragX0, dragZ0, hx, hz, xs, zs, ds); nm += strf("  x%d", (int)xs.size()); }
                ui.textShadow(sx, sy - 30, nm, col, FONT_SMALL, 1); if (!sim.affordable(tool)) ui.textShadow(sx, sy - 12, "needs " + costStr(tool), UI_BAD, FONT_SMALL, 1); } }
    }
    void itemPicker(float x, float& y, float w, int& value, const std::vector<int>& list, bool allowNone, const char* noneLabel) {
        float bw = (w - 4) / 2, bh = 24; int col = 0;
        std::vector<int> l = list; if (allowNone) l.insert(l.begin(), 0);
        for (int it : l) { Rect r = { x + col * (bw + 4), y, bw, bh }; bool on = value == it;
            ui.rect(r, on ? C4(0.1f, 0.3f, 0.4f, 0.95f) : (ui.hover(r) ? C4(0.12f, 0.17f, 0.23f, 0.95f) : C4(0.06f, 0.085f, 0.115f, 0.92f))); ui.border(r, on ? UI_ACC : C4(0.2f, 0.3f, 0.4f, 0.8f));
            if (it) itemSwatch(r.x + 6, r.y + 6, it); ui.text(r.x + (it ? 24 : 8), r.y + 3, it ? ITEMS[it].name : noneLabel, UI_TXT, FONT_SMALL);
            if (ui.click(r)) { value = it; sfx(S_CLICK, 0.3f); }
            if (++col == 2) { col = 0; y += bh + 4; } }
        if (col) y += bh + 4;
    }
    void inspector() {
        if (sel >= (int)sim.b.size() || !sim.b[sel].alive) { sel = -1; return; }
        Bld& o = sim.b[sel]; const BDef& d = BLD[o.type];
        float w = 340, x = W - w - 10, y0 = 78; Rect r = { x, y0, w, 0 };
        // measure by drawing into a temp list: simpler to give a generous fixed height and let content flow
        float y = y0 + 10;
        size_t start = ui.f->ui.size();
        auto line = [&](const std::string& s, Col c = UI_TXT, int font = FONT_SMALL) { ui.text(x + 14, y, s, c, font); y += ui.lineH(font) + 1; };
        ui.text(x + 14, y, bldName(o), o.level > 0 ? C4(1, 0.82f, 0.4f) : CV(CAT_COL[d.cat]), FONT_BODY); y += 26;
        Col sc = o.status == ST_OK ? UI_GOOD : (o.status == ST_IDLE || o.status == ST_NOINPUT) ? UI_WARN : UI_BAD;
        line(STATUS_TXT[o.status], sc, FONT_SMALL);
        if (o.dmg) line(o.dmgT > 0 ? strf("Crew are repairing it: %.0f s", o.dmgT) : sim.crew <= 0 ? std::string("Needs crew aboard to repair it") : std::string("Waiting for 2 Hull Panels to repair it"), o.dmgT > 0 ? UI_WARN : UI_BAD);
        if (d.power > 0) line(strf("Power %.0f kW %s", sim.powerOf(o), o.linked ? "" : "(not linked to a substation)"), o.linked ? UI_DIM : UI_BAD);
        if (Sim::exposed(o.type) && sim.stormPhase > 0) line(sim.shielded(o) ? "Shielded by a Deflector" : "Exposed to the debris storm!", sim.shielded(o) ? UI_GOOD : UI_BAD);
        if (o.type == B_DRONEBAY && sim.richT > 0) { bool on = o.recipe >= 0 && RECIPES[o.recipe].out[0].item == sim.richItem; line(on ? strf("Mining the rich asteroid: 3x speed (%.0f s left)", sim.richT) : strf("Rich %s asteroid passing: switch to it for 3x speed", ITEMS[sim.richItem].name), C4(1, 0.85f, 0.4f)); }
        if (d.crew > 0) {
            line(strf("Crew %d / %d   speed %.0f%%", o.crew, d.crew, o.crew ? sim.crewMult() * 100 : 0.0f), o.crew ? UI_DIM : UI_WARN);
            static const char* PN[4] = { "Off", "Normal", "High", "Top" };
            for (int k = 0; k < 4; k++) { Rect br = { x + 14 + k * 78.0f, y, 74, 22 }; if (ui.button(br, PN[k], o.prio == k, true, UI_ACC, FONT_SMALL)) { o.prio = k; } } y += 28;
        }
        if (o.crafting) { ui.bar(Rect{ x + 14, y, w - 28, 8 }, o.prog, UI_ACC); y += 14; }
        // type specific
        if (o.type == B_FAB || o.type == B_DRONEBAY) {
            line(o.type == B_FAB ? "Recipe" : "Target", UI_ACC);
            int col = 0; float bw = (w - 32) / 2;
            for (int i = 0; i < NRECIPES; i++) { const Recipe& rc = RECIPES[i]; if (rc.bt != o.type) continue; bool un = sim.recipeUnlocked(i);
                Rect br = { x + 14 + col * (bw + 4), y, bw, 24 }; bool on = o.recipe == i;
                ui.rect(br, on ? C4(0.1f, 0.3f, 0.4f, 0.95f) : (ui.hover(br) ? C4(0.12f, 0.17f, 0.23f, 0.95f) : C4(0.06f, 0.085f, 0.115f, 0.92f))); ui.border(br, on ? UI_ACC : C4(0.2f, 0.3f, 0.4f, 0.8f));
                itemSwatch(br.x + 6, br.y + 6, rc.out[0].item); ui.text(br.x + 24, br.y + 3, rc.name, un ? UI_TXT : UI_DIM, FONT_SMALL);
                if (ui.hover(br)) { std::vector<std::string> tp = { rc.name }; std::string ins; for (int k = 0; k < 3; k++) if (rc.in[k].item) ins += strf("%s%d %s", ins.empty() ? "" : " + ", rc.in[k].n, ITEMS[rc.in[k].item].name);
                    std::string outs; for (int k = 0; k < 2; k++) if (rc.out[k].item) outs += strf("%s%d %s", outs.empty() ? "" : " + ", rc.out[k].n, ITEMS[rc.out[k].item].name);
                    tp.push_back((ins.empty() ? std::string("asteroids") : ins) + "  ->  " + outs); tp.push_back(strf("~%.1f s per craft at full speed", rc.time)); if (!un) tp.push_back(std::string("!Needs research: ") + TECHS[rc.tech].name); ui.setTip(tp); }
                if (un && ui.click(br)) { if (o.recipe != i) { for (int k = 0; k < I_COUNT; k++) { sim.inv[k] += o.buf[k]; o.buf[k] = 0; } sim.refundCraft(o); } o.recipe = i; sfx(S_CLICK, 0.3f); }
                if (++col == 2) { col = 0; y += 28; } }
            if (col) y += 28;
        }
        if (o.type == B_CORE || o.type == B_STORAGE) {
            line("Feed out of the port", UI_ACC);
            std::vector<int> l; for (int i = 1; i < I_COUNT; i++) if (sim.inv[i] > 0 || o.filter == i) l.push_back(i);
            itemPicker(x + 14, y, w - 28, o.filter, l, true, "Nothing");
        }
        if (o.type == B_SORTER) { line("Item that goes straight on", UI_ACC); std::vector<int> l; for (int i = 1; i < I_COUNT; i++) l.push_back(i); itemPicker(x + 14, y, w - 28, o.filter, l, true, "Nothing"); }
        if (o.type == B_LAB) {
            if (sim.curTech >= 0) { line(std::string("Researching: ") + TECHS[sim.curTech].name, C4(0.8f, 0.6f, 1)); ui.bar(Rect{ x + 14, y, w - 28, 8 }, sim.techProg[sim.curTech] / TECHS[sim.curTech].units, C4(0.7f, 0.45f, 1)); y += 14; }
            else line("No research picked", UI_WARN);
            if (ui.button(Rect{ x + 14, y, 170, 24 }, "Research tree (T)", false, true, C4(0.8f, 0.55f, 1), FONT_SMALL)) showResearch = true; y += 30;
        }
        if (o.type == B_LAUNCH) {
            line(strf("Satellites %d   Landers %d   Fuel cells %d", o.buf[I_SATELLITE], o.buf[I_LANDER], o.buf[I_FUEL]));
            if (o.launchT > 0) line("Launching...", UI_WARN);
            for (int k = 0; k < S_COUNT; k++) { bool can = o.buf[I_SATELLITE] > 0 && o.buf[I_FUEL] >= 2 && o.launchT <= 0 && o.status == ST_OK;
                Rect br = { x + 14, y, w - 28, 24 }; if (ui.button(br, strf("Launch %s (%d in orbit)", SAT_NAMES[k], sim.sats[k]), false, can, C4(1, 0.5f, 0.4f), FONT_SMALL)) { sim.launchSat(k); }
                if (ui.hover(br)) ui.setTip({ SAT_NAMES[k], SAT_DESC[k], "~Uses 1 Satellite and 2 Fuel Cells." }); y += 28; }
            line("Landers are sent from the system map (M).", UI_DIM);
        }
        if (o.type == B_SOLAR) line(strf("Output %.0f kW", o.linked ? BLD[B_SOLAR].gen * sim.solarFactor : 0.0f));
        if (o.type == B_BATTERY) line(strf("Bank charge %.1f / %.1f MJ", sim.batE / 1000, sim.batCap / 1000));
        if (o.type == B_HAB) line(strf("Beds for 6. Station beds %d, crew %d.", sim.beds, sim.crew));
        if (o.type == B_FUSION) { line(strf("Output %.0f / %.0f kW", o.fusOut, BLD[B_FUSION].gen), o.fusOut > 0 ? UI_GOOD : UI_DIM); line(strf("Helium-3 %d, canister %.0f%% left", o.buf[I_HE3], clampf(o.fuelT / 12, 0, 1) * 100)); if (o.status == ST_IDLE) line("Throttled down: the station has enough power", UI_DIM); }
        if (o.type == B_DEFLECTOR) line(sim.stormPhase == 2 ? "Field at full strength" : sim.stormPhase == 1 ? "Charging for the storm" : "Standing by (draws full power during storms)", o.status == ST_OK ? UI_GOOD : UI_BAD);
        if (o.type == B_GATE) line(strf("Warp cores %d / 50", sim.warpCores), C4(0.5f, 0.9f, 1));
        if (o.type == B_DOCK) { int out = 0; for (int k = 0; k < I_COUNT; k++) out += o.out[k]; line(strf("Unloading %d items", out)); }
        if (o.type == B_SUBSTATION) line(o.linked ? "Linked to the core's grid" : "Not linked: build within 9 cells of another node", o.linked ? UI_GOOD : UI_BAD);
        // buffers
        std::string bs, os; for (int k = 1; k < I_COUNT; k++) { if (o.buf[k] > 0) bs += strf("%s%d %s", bs.empty() ? "" : ", ", o.buf[k], ITEMS[k].name); if (o.out[k] > 0) os += strf("%s%d %s", os.empty() ? "" : ", ", o.out[k], ITEMS[k].name); }
        if (!bs.empty()) { for (auto& l : ui.wrap("In: " + bs, w - 28, FONT_SMALL)) line(l, UI_DIM); }
        if (!os.empty()) { for (auto& l : ui.wrap("Out: " + os, w - 28, FONT_SMALL)) line(l, UI_DIM); }
        y += 4;
        for (auto& l : ui.wrap(d.desc, w - 28, FONT_SMALL)) line(l, UI_DIM);
        y += 6;
        if (upgradable(o.type) && o.level == 0 && sim.techDone[T_UPGRADE]) {
            bool can = sim.canUpgrade(o); Rect br = { x + 14, y, w - 28, 24 };
            if (ui.button(br, "Upgrade to Mk II (U)", false, can, C4(1, 0.82f, 0.4f), FONT_SMALL)) tryUpgrade(sel);
            if (ui.hover(br)) ui.setTip({ "Mk II upgrade", "50% faster, 30% more power.", std::string(can ? "" : "!") + "Cost: 4 Processor, 4 Hull Panel", "~Refunded if you deconstruct it." }); y += 30; }
        if (o.type != B_CORE) {
            int w2, h2; footprint(o.type, (o.rot + 1) & 3, w2, h2);
            if (ui.button(Rect{ x + 14, y, 100, 24 }, "Rotate (R)", false, true, UI_ACC, FONT_SMALL)) { rotateSel(false); return; }
            if (ui.button(Rect{ x + 120, y, 150, 24 }, "Deconstruct (Del)", false, true, UI_BAD, FONT_SMALL)) { sim.remove(sel); sel = -1; sfx(S_REMOVE, 0.5f); return; }
            y += 30;
        }
        r.h = y - y0 + 4;
        // draw the panel background underneath what we just drew
        std::vector<UiV> content(ui.f->ui.begin() + start, ui.f->ui.end()); ui.f->ui.resize(start);
        ui.panel(r); ui.rect(Rect{ r.x, r.y + 2, 3, r.h - 2 }, CV(CAT_COL[d.cat]));
        if (ui.button(Rect{ r.x + r.w - 28, r.y + 8, 20, 20 }, "x", false, true, UI_ACC, FONT_SMALL)) sel = -1;
        ui.f->ui.insert(ui.f->ui.end(), content.begin(), content.end());
    }
    void researchPanel() {
        float pw = tmin(1180.0f, W - 40.0f), ph = 470; Rect r = { (W - pw) * 0.5f, 60, pw, ph }; ui.panel(r, C4(0.025f, 0.035f, 0.055f, 0.95f));
        ui.text(r.x + 16, r.y + 10, "RESEARCH", C4(0.8f, 0.6f, 1), FONT_BODY);
        int labs = 0; for (const Bld& o : sim.b) if (o.alive && o.type == B_LAB) labs++;
        ui.text(r.x + 130, r.y + 13, strf("%d labs. Labs eat data cores: A blue, B green, C purple. Comms relays add 15%% each.", labs), UI_DIM, FONT_SMALL);
        if (ui.button(Rect{ r.x + r.w - 30, r.y + 8, 22, 22 }, "x", false, true, UI_ACC, FONT_SMALL)) showResearch = false;
        float nw = (pw - 40) / 7 - 10, nh = 64; float ox = r.x + 20, oy = r.y + 50;
        auto nodePos = [&](int t, float& x, float& y) { x = ox + TECHS[t].col * (nw + 10); y = oy + TECHS[t].row * (nh + 18); };
        for (int t = 0; t < T_COUNT; t++) for (int k = 0; k < 2; k++) { int p = TECHS[t].pre[k]; if (p < 0) continue; float ax, ay, bx, by; nodePos(p, ax, ay); nodePos(t, bx, by);
            ui.line(ax + nw, ay + nh * 0.5f, bx, by + nh * 0.5f, sim.techDone[p] ? C4(0.6f, 0.45f, 0.9f, 0.8f) : C4(0.3f, 0.3f, 0.4f, 0.7f), 2); }
        for (int t = 0; t < T_COUNT; t++) {
            float x, y; nodePos(t, x, y); Rect nr = { x, y, nw, nh }; const TechDef& T = TECHS[t];
            bool done = sim.techDone[t], av = sim.techAvailable(t), cur = sim.curTech == t;
            Col bg = done ? C4(0.07f, 0.2f, 0.12f, 0.95f) : cur ? C4(0.2f, 0.12f, 0.32f, 0.95f) : av ? C4(0.08f, 0.1f, 0.15f, 0.95f) : C4(0.04f, 0.045f, 0.06f, 0.95f);
            if (ui.hover(nr) && av) bg = C4(0.15f, 0.12f, 0.25f, 0.95f);
            ui.rect(nr, bg); ui.border(nr, cur ? C4(0.85f, 0.6f, 1) : done ? C4(0.3f, 0.8f, 0.45f) : av ? C4(0.35f, 0.4f, 0.55f) : C4(0.18f, 0.2f, 0.25f));
            auto nl = ui.wrap(T.name, nw - 12, FONT_SMALL); float ty = y + 4; for (size_t i = 0; i < nl.size() && i < 2; i++) { ui.text(x + 6, ty, nl[i], done ? UI_GOOD : av ? UI_TXT : UI_DIM, FONT_SMALL); ty += 16; }
            float dx = x + 6; const Col PC[3] = { C4(0.25f, 0.55f, 1), C4(0.3f, 1, 0.45f), C4(0.85f, 0.35f, 1) };
            for (int k = 0; k < 3; k++) if (T.packs & (1 << k)) { ui.circle(dx + 5, y + nh - 12, 5, PC[k]); dx += 13; }
            ui.text(x + nw - 6, y + nh - 20, done ? "done" : strf("%d", T.units), UI_DIM, FONT_SMALL, 2);
            if (!done && sim.techProg[t] > 0) ui.bar(Rect{ x + 4, y + nh - 4, nw - 8, 3 }, sim.techProg[t] / T.units, C4(0.7f, 0.45f, 1));
            if (ui.hover(nr)) { std::vector<std::string> tp = { T.name }; for (auto& l : ui.wrap(T.desc, 280, FONT_SMALL)) tp.push_back(l); tp.push_back(strf("~%d units x %.0f s, each unit uses%s%s%s", T.units, T.unitTime, (T.packs & 1) ? " A" : "", (T.packs & 2) ? " B" : "", (T.packs & 4) ? " C" : ""));
                for (int k = 0; k < 2; k++) if (T.pre[k] >= 0 && !sim.techDone[T.pre[k]]) tp.push_back(std::string("!Needs ") + TECHS[T.pre[k]].name); ui.setTip(tp); }
            int qi = -1; for (size_t k = 0; k < sim.techQueue.size(); k++) if (sim.techQueue[k] == t) qi = (int)k;
            if (qi >= 0) { ui.circle(x + nw - 12, y + 12, 9, C4(0.7f, 0.45f, 1)); ui.text(x + nw - 12, y + 3, strf("%d", qi + 1), C4(0.05f, 0.03f, 0.08f), FONT_SMALL, 1); }
            if (!done && ui.click(nr)) {
                if (shiftDown) {   // shift-click: queue (or unqueue); queued techs may wait on prerequisites
                    if (qi >= 0) sim.techQueue.erase(sim.techQueue.begin() + qi); else if (cur) {} else sim.techQueue.push_back(t); sfx(S_CLICK, 0.35f); }
                else if (av) { sim.curTech = t; if (qi >= 0) sim.techQueue.erase(sim.techQueue.begin() + qi); sfx(S_CLICK, 0.4f); }
                else { sfx(S_ERROR, 0.3f); } }
        }
        ui.text(r.x + 16, r.y + ph - 26, "Click a technology to research it, Shift+click to queue it. Unlocks show in the build bar and fabricator recipes.", UI_DIM, FONT_SMALL);
    }
    void crewPanel() {
        float pw = 520, ph = 440; Rect r = { (W - pw) * 0.5f, 60, pw, ph }; ui.panel(r, C4(0.025f, 0.035f, 0.055f, 0.95f));
        float x = r.x + 16, y = r.y + 10;
        ui.text(x, y, "CREW", C4(0.45f, 1, 0.55f), FONT_BODY); if (ui.button(Rect{ r.x + r.w - 30, r.y + 8, 22, 22 }, "x", false, true, UI_ACC, FONT_SMALL)) showCrew = false; y += 32;
        ui.text(x, y, strf("%d crew aboard, %d beds, %d jobs on the station", sim.crew, sim.beds, sim.crewNeeded), UI_TXT, FONT_SMALL); y += 22;
        ui.text(x, y, "Morale", UI_DIM, FONT_SMALL); ui.bar(Rect{ x + 70, y + 4, 300, 10 }, sim.morale / 100, sim.morale < 35 ? UI_BAD : sim.morale < 55 ? UI_WARN : UI_GOOD); ui.text(x + 380, y, strf("%.0f%%  (x%.2f speed)", sim.morale, sim.crewMult()), UI_TXT, FONT_SMALL); y += 26;
        float use = (sim.techDone[T_LIFE] ? 0.65f : 1.0f) * (sim.relaxed ? 0.5f : 1.0f) * sim.crew;
        struct Sup { const char* n; int item; float rate; bool shortf; } sup[3] = { { "Oxygen", I_OXYGEN, use * 0.6f, sim.shortO2 }, { "Food", I_FOOD, use * 0.3f, sim.shortFood }, { "Water", I_WATER, use * 0.25f, sim.shortWater } };
        for (auto& s : sup) { float mins = s.rate > 0 ? sim.inv[s.item] / s.rate : 999; itemSwatch(x, y + 3, s.item);
            ui.text(x + 18, y, strf("%-8s %4d in store, using %.1f/min", s.n, sim.inv[s.item], s.rate), s.shortf ? UI_BAD : UI_TXT, FONT_SMALL);
            ui.text(x + pw - 40, y, s.shortf ? "OUT!" : mins > 600 ? "plenty" : strf("%.0f min left", mins), s.shortf ? UI_BAD : mins < 5 ? UI_WARN : UI_DIM, FONT_SMALL, 2); y += 20; }
        y += 6; ui.text(x, y, "Staffing (highest priority first)", UI_ACC, FONT_SMALL); y += 22;
        std::vector<int> rows; for (int pass = 3; pass >= 0; pass--) for (size_t i = 0; i < sim.b.size(); i++) { const Bld& o = sim.b[i]; if (o.alive && BLD[o.type].crew > 0 && o.prio == pass) rows.push_back((int)i); }
        const int VIS = 9; int maxScroll = tmax(0, (int)rows.size() - VIS);
        if (ui.hover(r) && ui.wheel != 0) crewScroll -= (int)ui.wheel; crewScroll = tmax(0, tmin(crewScroll, maxScroll));
        for (int n = crewScroll; n < (int)rows.size() && n < crewScroll + VIS; n++) { Bld& o = sim.b[rows[n]];
            Rect nr = { x - 4, y - 2, 220, 20 };
            ui.text(x, y, bldName(o), o.crew ? UI_TXT : UI_WARN, FONT_SMALL); ui.text(x + 170, y, strf("%d/%d", o.crew, BLD[o.type].crew), o.crew ? UI_GOOD : UI_WARN, FONT_SMALL);
            if (ui.hover(nr)) { ui.setTip({ bldName(o), STATUS_TXT[o.status], "~Click to find it on the station." }); if (ui.click(nr)) { sel = rows[n]; vec3 c = sim.center(o); tX = c.x; tZ = c.z; showCrew = false; } }
            static const char* PN[4] = { "Off", "Normal", "High", "Top" };
            for (int k = 0; k < 4; k++) { if (ui.button(Rect{ x + 230 + k * 62.0f, y - 2, 58, 20 }, PN[k], o.prio == k, true, UI_ACC, FONT_SMALL)) o.prio = k; }
            y += 24; }
        if (rows.empty()) ui.text(x, y, "No crewed modules yet.", UI_DIM, FONT_SMALL);
        else if (maxScroll > 0) ui.text(r.x + r.w - 16, r.y + ph - 50, strf("%d-%d of %d  (wheel to scroll)", crewScroll + 1, tmin(crewScroll + VIS, (int)rows.size()), (int)rows.size()), UI_DIM, FONT_SMALL, 2);
        ui.text(x, r.y + ph - 26, "Shuttles bring new crew every ~45 s while there are free beds, supplies and morale.", UI_DIM, FONT_SMALL);
    }
    void invPanel() {
        std::vector<int> l; for (int i = 1; i < I_COUNT; i++) if (sim.inv[i] > 0 || sim.perMin(i) > 0) l.push_back(i);
        int cols = l.size() > 10 ? 2 : 1; int perCol = ((int)l.size() + cols - 1) / cols; float cw = 270;
        Rect r = { 10, 150, 28 + cw * cols, 92 + tmax(perCol, 1) * 20.0f }; ui.panel(r, C4(0.025f, 0.035f, 0.055f, 0.95f));
        float x = r.x + 14, y = r.y + 10; ui.text(x, y, "STORAGE", UI_ACC, FONT_BODY); ui.text(r.x + r.w - 14, y + 4, strf("%d / %d", sim.invTotal(), sim.capacity), UI_DIM, FONT_SMALL, 2); y += 28;
        ui.bar(Rect{ x, y, r.w - 28, 8 }, sim.capacity ? (float)sim.invTotal() / sim.capacity : 0, UI_ACC); y += 14;
        for (size_t n = 0; n < l.size(); n++) { int i = l[n]; float cx = x + (n / perCol) * cw, cy = y + (n % perCol) * 20.0f; float pm = sim.perMin(i);
            itemSwatch(cx, cy + 3, i); ui.text(cx + 18, cy, ITEMS[i].name, UI_TXT, FONT_SMALL);
            if (pm > 0) ui.text(cx + cw - 78, cy, strf("+%.0f/m", pm), UI_GOOD, FONT_SMALL, 2);
            ui.text(cx + cw - 18, cy, strf("%d", sim.inv[i]), UI_TXT, FONT_SMALL, 2); }
        if (l.empty()) ui.text(x, y, "Empty.", UI_DIM, FONT_SMALL);
        ui.text(x, r.y + r.h - 22, "green: made per minute, last 60 s", UI_DIM, FONT_SMALL);
    }
    // generation, demand and battery charge over the last orbit, with the eclipse shaded
    void powerPanel() {
        float pw = 460, ph = 236; Rect r = { W - pw - 10, H - ph - 120, pw, ph };
        ui.panel(r, C4(0.025f, 0.035f, 0.055f, 0.95f));
        float x = r.x + 14, y = r.y + 10; ui.text(x, y, "POWER  (last orbit)", C4(1, 0.8f, 0.3f), FONT_BODY);
        if (ui.button(Rect{ r.x + r.w - 30, r.y + 8, 22, 22 }, "x", false, true, UI_ACC, FONT_SMALL)) showPower = false;
        Rect g = { x, y + 34, pw - 28, 130 }; ui.rect(g, C4(0.01f, 0.015f, 0.025f, 0.9f)); ui.border(g, C4(0.2f, 0.3f, 0.4f, 0.6f));
        float top = 1; for (int k = 0; k < PHIST; k++) top = tmax(top, tmax(sim.pHist[k][0], sim.pHist[k][1])); top = tmax(top, tmax(sim.gen, sim.demand)) * 1.15f;
        auto px = [&](int i) { return g.x + g.w * i / (float)(PHIST - 1); };
        auto at = [&](int i, int ch) { return sim.pHist[(sim.pAt + 1 + i) % PHIST][ch]; };
        for (int i = 0; i < PHIST - 1; i++) {
            float b0 = at(i, 2), b1 = at(i + 1, 2); ui.line(px(i), g.y + g.h - b0 * g.h, px(i + 1), g.y + g.h - b1 * g.h, C4(1, 0.8f, 0.3f, 0.35f), 6);
            float g0 = at(i, 0), g1 = at(i + 1, 0), d0 = at(i, 1), d1 = at(i + 1, 1);
            ui.line(px(i), g.y + g.h - g0 / top * g.h, px(i + 1), g.y + g.h - g1 / top * g.h, UI_GOOD, 2);
            ui.line(px(i), g.y + g.h - d0 / top * g.h, px(i + 1), g.y + g.h - d1 / top * g.h, UI_BAD, 2); }
        ui.text(g.x + 4, g.y + 2, strf("%.0f kW", top), UI_DIM, FONT_SMALL); ui.text(g.x + g.w - 4, g.y + g.h + 2, "now", UI_DIM, FONT_SMALL, 2); ui.text(g.x + 4, g.y + g.h + 2, "8 min ago", UI_DIM, FONT_SMALL);
        y = g.y + g.h + 24;
        auto key = [&](float kx, Col c, const std::string& s) { ui.rect(Rect{ kx, y + 6, 14, 4 }, c); ui.text(kx + 20, y, s, UI_TXT, FONT_SMALL); };
        key(x, UI_GOOD, strf("made %.0f kW", sim.gen)); key(x + 150, UI_BAD, strf("used %.0f kW", sim.demand)); key(x + 290, C4(1, 0.8f, 0.3f, 0.6f), sim.batCap > 0 ? strf("battery %.0f%%", sim.batE / sim.batCap * 100) : std::string("no batteries"));
        if (ui.hover(r)) { float worst = 1e9f; for (int k = 0; k < PHIST; k++) if (sim.pHist[k][1] > 0) worst = tmin(worst, sim.pHist[k][0] - sim.pHist[k][1]);
            ui.setTip({ "Power over one orbit", "Green: generated. Red: used. Gold band: battery charge.", worst < 0 && worst > -1e8f ? strf("!Worst shortfall this orbit: %.0f kW", -worst) : std::string("~No shortfall this orbit.") }); }
    }
    void helpPanel() {
        Rect r = helpRect(); ui.panel(r, C4(0.02f, 0.03f, 0.05f, 0.96f));
        float x = r.x + 18, y = r.y + 12; ui.text(x, y, "CONTROLS", UI_ACC, FONT_BODY); ui.text(r.x + r.w - 16, y + 4, "click anywhere to close", UI_DIM, FONT_SMALL, 2); y += 30;
        const char* L[][2] = { { "WASD / arrows", "pan (Shift = faster)" }, { "Q / E", "turn the camera" }, { "Mouse wheel", "zoom" }, { "Right / middle drag", "orbit the camera" },
            { "1-6", "build categories" }, { "Left click", "place / select a module" }, { "Left drag", "lay tubes or truss (bends into an L)" }, { "R  (Shift+R)", "rotate the ghost, or the selected module" },
            { "F  or middle click", "pipette: pick up the hovered module (with its recipe)" }, { "Shift+right click", "copy a module's recipe / filter / priority" }, { "Shift+left click", "paste them onto a matching module" },
            { "X", "deconstruct tool (drag, full refund)" }, { "Right click", "drop the tool / deselect" }, { "Delete / Backspace", "remove the selected module" },
            { "T  C  I  M  G", "research, crew, storage, map, power graph" }, { "U", "upgrade the selected module to Mk II" }, { "Shift+click a tech", "add it to the research queue" }, { "Space    + / -", "pause, game speed" },
            { "F5 / F9 (twice)", "save / load       F11  fullscreen" }, { "Esc", "close panels, then the menu" } };
        for (auto& s : L) { ui.text(x, y, s[0], UI_ACC, FONT_SMALL); ui.text(x + 170, y, s[1], UI_TXT, FONT_SMALL); y += 20; }
        y += 6; y = ui.para(x, y, r.w - 36, "Tubes carry items into whatever they point at. Machines push their output from the glowing arrow side. Substations link power.", UI_DIM, FONT_SMALL);
        if (ui.pressed && !ui.clickUsed) { showHelp = false; ui.clickUsed = true; }
    }
    void menuPanel() {
        Rect r = menuRect(); float pw = r.w; ui.panel(r, C4(0.02f, 0.03f, 0.05f, 0.96f));
        float x = r.x + 20, y = r.y + 14; ui.text(r.x + pw / 2, y, "MENU", UI_ACC, FONT_BODY, 1); y += 36;
        if (ui.button(Rect{ x, y, pw - 40, 34 }, "Resume")) showMenu = false; y += 42;
        if (ui.button(Rect{ x, y, pw - 40, 34 }, "Save")) { if (sim.save(savePath.c_str())) { hasSave = true; sim.msg("Saved.", V(0.5f, 1, 0.6f)); } showMenu = false; } y += 42;
        if (ui.button(Rect{ x, y, pw - 40, 34 }, "Save and quit to title")) { sim.save(savePath.c_str()); hasSave = true; showMenu = false; showResearch = showCrew = showInv = false; sel = -1; tool = TOOL_SELECT; mode = TITLE; newGame(true); return; } y += 42;
        if (ui.button(Rect{ x, y, pw - 40, 34 }, "Save and exit game")) { sim.save(savePath.c_str()); hasSave = true; quitRequested = true; }
    }

    // ---------------- system map ----------------
    vec3 planetPos(int p) const {
        const PlanetDef& d = PLANETS[p];
        if (p == 1) { vec3 t = planetPos(0); float a = sim.time * 0.05f; return t + V(cosf(a), 0.1f * sinf(a), sinf(a)) * 1.8f; }
        float a = d.speed * sim.time * 0.05f + p * 1.3f; return V(cosf(a) * d.orbit, 0, sinf(a) * d.orbit);
    }
    void mapInput(const Input& in) {
        mapHover = -1; float best = 1e9f;
        for (int p = 0; p < NPLANETS; p++) { float sx, sy; if (!project(planetPos(p), sx, sy)) continue; float d = hypotf(sx - in.mx, sy - in.my); float rr = tmax(18.0f, PLANETS[p].size * 1500 / mapDist); if (d < rr && d < best) { best = d; mapHover = p; } }
        if (in.lPress && mapHover >= 0) { mapSel = mapHover; sfx(S_CLICK, 0.3f); }
    }
    void mapUI() {
        // labels
        for (int p = 0; p < NPLANETS; p++) { float sx, sy; if (!project(planetPos(p), sx, sy)) continue; bool rv = sim.revealed[p];
            Col c = p == mapSel ? UI_ACC : rv ? UI_TXT : UI_DIM; ui.textShadow(sx, sy + PLANETS[p].size * 1200 / mapDist + 10, rv ? PLANETS[p].name : "?  unknown signal", c, FONT_SMALL, 1);
            if (sim.outpost[p] > 0) ui.textShadow(sx, sy + PLANETS[p].size * 1200 / mapDist + 28, strf("outpost L%d", sim.outpost[p]), UI_GOOD, FONT_SMALL, 1); }
        float w = 340, x = W - w - 10, y = 78; Rect r = { x, y, w, 330 }; ui.panel(r, C4(0.025f, 0.035f, 0.055f, 0.95f));
        int p = mapSel; const PlanetDef& d = PLANETS[p]; bool rv = sim.revealed[p];
        float yy = y + 10; ui.text(x + 14, yy, rv ? d.name : "Unknown world", UI_ACC, FONT_BODY); yy += 30;
        if (!rv) { yy = ui.para(x + 14, yy, w - 28, strf("Launch %d survey satellite%s%s to find it.", d.survey, d.survey > 1 ? "s" : "", d.deep ? " and research Deep Survey" : ""), UI_DIM, FONT_SMALL); }
        else {
            yy = ui.para(x + 14, yy, w - 28, d.desc, UI_DIM, FONT_SMALL) + 8;
            if (p == 0) { yy = ui.para(x + 14, yy, w - 28, "Your station is here. Satellites in orbit:", UI_TXT, FONT_SMALL); for (int k = 0; k < S_COUNT; k++) { ui.text(x + 24, yy, strf("%s: %d", SAT_NAMES[k], sim.sats[k]), UI_TXT, FONT_SMALL); yy += 18; } }
            else {
                ui.text(x + 14, yy, "Resources", UI_ACC, FONT_SMALL); yy += 22;
                for (int k = 0; k < 3; k++) { int it = d.res[k]; if (!it) continue; Rect br = { x + 14, yy, w - 28, 24 }; bool on = sim.outRes[p] == it;
                    ui.rect(br, on ? C4(0.1f, 0.3f, 0.4f, 0.95f) : (ui.hover(br) ? C4(0.12f, 0.17f, 0.23f, 0.95f) : C4(0.06f, 0.085f, 0.115f, 0.92f))); ui.border(br, on ? UI_ACC : C4(0.2f, 0.3f, 0.4f, 0.8f));
                    itemSwatch(br.x + 6, br.y + 6, it); ui.text(br.x + 24, br.y + 3, std::string(ITEMS[it].name) + (on && sim.outpost[p] ? "  (shipping)" : ""), UI_TXT, FONT_SMALL); if (ui.click(br)) sim.outRes[p] = it; yy += 28; }
                if (sim.outpost[p] > 0) { ui.text(x + 14, yy, strf("Outpost level %d: %d items per freighter, every %.0f s", sim.outpost[p], 8 * sim.outpost[p], 60.0f / (1 + 0.15f * tmin(sim.sats[S_COMMS], 4))), UI_GOOD, FONT_SMALL); yy += 20;
                    bool dock = false; for (const Bld& o : sim.b) if (o.alive && o.type == B_DOCK && o.status == ST_OK) dock = true; if (!dock) { ui.text(x + 14, yy, "Freighters need a working Docking Port!", UI_BAD, FONT_SMALL); yy += 20; } }
                bool can = sim.techDone[T_FREIGHT] && sim.findLaunchBay(I_LANDER, 4) >= 0 && sim.outpost[p] < 3;
                Rect br = { x + 14, yy + 4, w - 28, 30 };
                if (ui.button(br, sim.outpost[p] ? (sim.outpost[p] >= 3 ? "Outpost at max level" : "Send lander: upgrade outpost") : "Send lander: build outpost", false, can, C4(1, 0.5f, 0.4f), FONT_SMALL)) { if (sim.launchLander(p)) { mode = PLAY; } }
                if (ui.hover(br)) ui.setTip({ "Planetary lander", "Needs a Launch Bay holding a Lander and 4 Fuel Cells.", sim.techDone[T_FREIGHT] ? "~Landers are fabricated (Lander recipe)." : "!Research Interplanetary Freight first." });
            }
        }
        ui.textShadow(W * 0.5f, H - 30.0f, "SYSTEM MAP   click a world   drag to orbit   wheel to zoom   M / Esc back to the station", UI_DIM, FONT_SMALL, 1);
    }

    // ---------------- the 3D scene ----------------
    void fillGlobals(FrameDesc& f) {
        Globals& G = f.G; memset(&G, 0, sizeof G);
        float zn = 0.25f, zf = 3000, A = zf / (zf - zn), B = -zn * zf / (zf - zn), ix = 1 / tanX, iy = -1 / tanY;
        const float* rr = &camR.x; const float* up = &camU.x; const float* fw = &camF.x;
        for (int k = 0; k < 3; k++) { G.vp[k * 4 + 0] = rr[k] * ix; G.vp[k * 4 + 1] = up[k] * iy; G.vp[k * 4 + 2] = fw[k] * A; G.vp[k * 4 + 3] = fw[k]; }
        G.vp[12] = -dot(camR, camPos) * ix; G.vp[13] = -dot(camU, camPos) * iy; G.vp[14] = -dot(camF, camPos) * A + B; G.vp[15] = -dot(camF, camPos);
        // sun shadow: orthographic around the camera target, snapped to texels
        vec3 sun = mode == MAP ? norm(V(0.3f, 1, 0.2f)) : sim.sunDir;
        vec3 lz = -sun; vec3 a = fabsf(lz.y) < 0.95f ? V(0, 1, 0) : V(1, 0, 0); vec3 lx = norm(cross(a, lz)), ly = cross(lz, lx);
        float E = clampf(dist * 0.85f + 10, 14, 70), D = 120;
        vec3 c = V(camX, 0, camZ); float tex = 2 * E / Renderer::SHADOW; float cx = floorf(dot(c, lx) / tex) * tex, cy = floorf(dot(c, ly) / tex) * tex; c = lx * cx + ly * cy + lz * dot(c, lz);
        const float* lxp = &lx.x; const float* lyp = &ly.x; const float* lzp = &lz.x;
        for (int k = 0; k < 3; k++) { G.lvp[k * 4 + 0] = lxp[k] / E; G.lvp[k * 4 + 1] = lyp[k] / E; G.lvp[k * 4 + 2] = lzp[k] / (2 * D); G.lvp[k * 4 + 3] = 0; }
        G.lvp[12] = -dot(c, lx) / E; G.lvp[13] = -dot(c, ly) / E; G.lvp[14] = (-dot(c, lz) + D) / (2 * D); G.lvp[15] = 1;
        G.cam[0] = camPos.x; G.cam[1] = camPos.y; G.cam[2] = camPos.z; G.cam[3] = rtime;
        float vis = mode == MAP ? 0.0f : sim.sunVis;
        G.sun[0] = sun.x; G.sun[1] = sun.y; G.sun[2] = sun.z; G.sun[3] = 3.4f * vis;
        vec3 sc = mix(V(1.0f, 0.55f, 0.3f), V(1.0f, 0.96f, 0.9f), smooth(0, 0.9f, vis));
        G.sunCol[0] = sc.x; G.sunCol[1] = sc.y; G.sunCol[2] = sc.z; G.sunCol[3] = mode == MAP ? 0.8f : sim.nightW;
        G.camR[0] = camR.x; G.camR[1] = camR.y; G.camR[2] = camR.z; G.camR[3] = tanX; G.camU[0] = camU.x; G.camU[1] = camU.y; G.camU[2] = camU.z; G.camU[3] = tanY;
        G.camF[0] = camF.x; G.camF[1] = camF.y; G.camF[2] = camF.z; G.camF[3] = 1.0f;
        float R = SKY_PLANET_R_KM, h = SKY_ALT_KM; G.misc[0] = mode == MAP ? 2.0f : sqrtf(1 - (R / (R + h)) * (R / (R + h)));
        G.misc[2] = 1.0f; G.misc[3] = 1.0f;
        G.misc2[0] = vis; G.misc2[1] = (tool > 0 && mode == PLAY) ? 1.0f : 0.0f; G.misc2[2] = rtime;
    }
    void buildScene(FrameDesc& f) {
        fillGlobals(f);
        Emit e; e.f = &f; e.t = rtime;
        if (mode == MAP) { mapScene(e); return; }
        float simT = sim.time;
        vec3 sunL;
        // modules
        int idx = 0;
        for (size_t i = 0; i < sim.b.size(); i++) {
            const Bld& o = sim.b[i]; if (!o.alive) continue; idx++;
            vec3 c = sim.center(o); float k = smooth(0, 1, o.buildT);
            e.base = bldFrame(o.rot, c, k); e.ghost = false;
            vec3 ex = V((float)DX[o.rot], 0, (float)DZ[o.rot]), ez = cross(ex, V(0, 1, 0)); sunL = V(dot(sim.sunDir, ex), sim.sunDir.y, dot(sim.sunDir, ez));
            ModelCtx m = { &sim, &o, rtime, o.workAnim, sunL, (int)i };
            if (o.type == B_DRONEBAY) m.work = o.status == ST_OK || o.status == ST_BLOCKED ? tmax(o.workAnim, 0.6f) : o.workAnim;
            if (o.type == B_HAB) m.work = o.workAnim;
            drawModel(e, o.type, m);
            if (o.level > 0) {   // Mk II: gold trim around the deck and a gold beacon
                float hw = BLD[o.type].w * 0.5f - 0.06f, hh = BLD[o.type].h * 0.5f - 0.06f; Mat gt = MT(V(1, 0.75f, 0.3f), 1, 0.25f, 0, 1.2f);
                e.P(PR_BOX, V(0, 0.02f, hh), V(hw * 2, 0.07f, 0.07f), gt); e.P(PR_BOX, V(0, 0.02f, -hh), V(hw * 2, 0.07f, 0.07f), gt);
                e.P(PR_BOX, V(hw, 0.02f, 0), V(0.07f, 0.07f, hh * 2), gt); e.P(PR_BOX, V(-hw, 0.02f, 0), V(0.07f, 0.07f, hh * 2), gt);
                beacon(e, V(-hw + 0.15f, 0.12f, -hh + 0.15f), V(1, 0.8f, 0.35f), rtime, (float)i * 0.37f); }
            if (o.dmg) {   // knocked out: sparks and a red pulse
                float fl = hashf((u32)(rtime * 14) * 31u + (u32)i) ; vec3 sp = c + V(sinf(rtime * 7 + i) * o.w * 0.25f, 0.6f + fl * 0.6f, cosf(rtime * 5 + i) * o.h * 0.25f);
                if (fl > 0.45f) e.glowW(sp, 0.5f + fl * 0.6f, V(1, 0.6f, 0.25f), 2.0f * fl);
                e.glowW(c + V(0, 0.4f, 0), tmax((float)o.w, (float)o.h) * 0.7f, V(1, 0.2f, 0.1f), 0.25f + 0.2f * sinf(rtime * 4));
                if (o.dmgT > 0) e.glowW(c + V(0, 1.2f, 0), 0.4f, V(0.5f, 0.9f, 1), 1.5f * (0.5f + 0.5f * sinf(rtime * 20))); }   // welding torch
            if (o.buildT < 1) { e.glowW(c + V(0, 0.5f, 0), 2.5f * (1 - o.buildT), V(0.5f, 0.9f, 1), 1.0f); }
            // items on tubes and routers
            if (o.type == B_TUBE) { vec3 d = V((float)DX[o.rot], 0, (float)DZ[o.rot]); int in = sim.tubeIn(o);
                if (in < 0) { for (int j = 0; j < o.n; j++) drawItem(e, o.it[j], c + d * (o.pos[j] - 0.5f) + V(0, 0.03f, 0), o.rot * PI * 0.5f + j * 0.3f); }
                else { vec3 ds = V((float)DX[in], 0, (float)DZ[in]), K = c + (d + ds) * 0.5f;   // follow the quarter arc around the corner
                    for (int j = 0; j < o.n; j++) { float th = clampf(o.pos[j], 0, 1) * PI * 0.5f; drawItem(e, o.it[j], K - d * (0.5f * cosf(th)) - ds * (0.5f * sinf(th)) + V(0, 0.03f, 0), o.rot * PI * 0.5f + j * 0.3f + th); } } }
            if ((o.type == B_ROUTER || o.type == B_SORTER) && o.n > 0) drawItem(e, o.it[0], c + V(0, 0.4f, 0), rtime, 0.8f);
        }
        // selection / hover outlines
        auto outline = [&](int id, vec3 col, float a) { const Bld& o = sim.b[id]; e.base = xfIdent(); e.ghost = true; e.tint = col; e.alpha = a; vec3 c = sim.center(o); e.P(PR_BOX, c + V(0, 0.35f, 0), V(o.w + 0.08f, 0.9f, o.h + 0.08f), M_HULL); e.ghost = false; };
        if (sel >= 0 && sel < (int)sim.b.size() && sim.b[sel].alive && mode == PLAY) outline(sel, V(0.3f, 0.85f, 1), 0.45f);
        if (hoverB >= 0 && hoverB != sel && mode == PLAY && tool == TOOL_SELECT) outline(hoverB, V(0.6f, 0.8f, 1), 0.25f);
        if (hoverB >= 0 && mode == PLAY && tool == TOOL_DECON && sim.b[hoverB].type != B_CORE) outline(hoverB, V(1, 0.25f, 0.2f), 0.6f);
        // the selected module's port and power range
        if (sel >= 0 && sel < (int)sim.b.size() && sim.b[sel].alive && mode == PLAY) { const Bld& o = sim.b[sel];
            bool hasPort = o.type == B_CORE || o.type == B_STORAGE || o.type == B_DOCK || o.type == B_DRONEBAY || o.type == B_REFINERY || o.type == B_FAB || o.type == B_ELECTRO || o.type == B_HYDRO;
            if (hasPort) { int px, pz; sim.portCell(o, px, pz); e.ghost = true; e.base = xfIdent(); e.tint = V(0.3f, 0.85f, 1); e.alpha = 0.5f + 0.25f * sinf(rtime * 6); e.P(PR_BOX, cellPos((float)px, (float)pz) + V(0, 0.03f, 0), V(0.9f, 0.06f, 0.9f), M_HULL); e.ghost = false; } if ((o.type == B_SUBSTATION || o.type == B_CORE) && tool <= 0) { int r = o.type == B_CORE ? 7 : 4; e.ghost = true; e.base = xfIdent(); e.tint = V(1, 0.8f, 0.3f); e.alpha = 0.12f; vec3 c = cellPos((float)(o.x + o.w / 2), (float)(o.z + o.h / 2)); e.P(PR_BOX, c + V(0, 0.02f, 0), V(2.0f * r + 1, 0.05f, 2.0f * r + 1), M_HULL); e.ghost = false; } }
        // deflector fields: a dome while a storm is near, the square it covers while selected or placing one
        if (mode == PLAY) { e.base = xfIdent();
            for (size_t i = 0; i < sim.b.size(); i++) { const Bld& o = sim.b[i]; if (!o.alive || o.type != B_DEFLECTOR || o.buildT < 1) continue; vec3 c = sim.center(o);
                if (sim.stormPhase > 0 && o.status == ST_OK) { e.ghost = true; e.tint = V(0.4f, 0.8f, 1); e.alpha = (sim.stormPhase == 2 ? 0.1f : 0.05f) + 0.03f * sinf(rtime * 3 + i); e.P(PR_DOME, c, V(DEFLECT_R * 2 + 1, 3.5f, DEFLECT_R * 2 + 1), M_HULL); e.ghost = false; }
                if ((int)i == sel || tool == B_DEFLECTOR) { e.ghost = true; e.tint = V(0.4f, 0.8f, 1); e.alpha = (int)i == sel ? 0.12f : 0.06f; e.P(PR_BOX, c + V(0, 0.02f, 0), V(DEFLECT_R * 2 + 1, 0.05f, DEFLECT_R * 2 + 1), M_HULL); e.ghost = false; } } }
        // build ghost
        if (mode == PLAY && tool > 0 && hx >= 0) {
            if (BLD[tool].power > 0 || tool == B_SUBSTATION || tool == B_SOLAR || tool == B_BATTERY) {   // show where power reaches
                e.ghost = true; e.base = xfIdent(); e.tint = V(1, 0.8f, 0.3f); e.alpha = 0.07f;
                for (const Bld& o : sim.b) if (o.alive && (o.type == B_CORE || (o.type == B_SUBSTATION && o.linked))) { int r = o.type == B_CORE ? 7 : 4;
                    e.P(PR_BOX, cellPos((float)(o.x + o.w / 2), (float)(o.z + o.h / 2)) + V(0, 0.015f, 0), V(2.0f * r + 1, 0.03f, 2.0f * r + 1), M_HULL); }
                e.ghost = false; }
            e.ghost = true; e.alpha = 0.55f;
            std::vector<int> xs, zs, ds;
            if (isLineTool() && dragging) lineCells(dragX0, dragZ0, hx, hz, xs, zs, ds); else { int x0, z0; origin(tool, rot, hx, hz, x0, z0); xs.push_back(x0); zs.push_back(z0); ds.push_back(rot); }
            Bld fake; memset(&fake, 0, sizeof fake); fake.type = tool; fake.recipe = -1; fake.alive = true; int budget = sim.affordCount(tool);
            for (size_t i = 0; i < xs.size(); i++) {
                int r = tool == B_TRUSS ? 0 : ds[i]; fake.rot = r; footprint(tool, r, fake.w, fake.h);
                fake.x = xs[i]; fake.z = zs[i]; bool fit = sim.fits(tool, fake.x, fake.z, r); bool ok = fit && budget > 0; if (fit) budget--;
                if (isLineTool() && sim.at(fake.x, fake.z) >= 0) ok = tool == B_TUBE && sim.b[sim.at(fake.x, fake.z)].type == B_TUBE;
                e.tint = ok ? V(0.3f, 1.0f, 0.55f) : V(1.0f, 0.3f, 0.25f);
                e.base = bldFrame(r, sim.center(fake), 1);
                ModelCtx m = { &sim, &fake, rtime, 0, V(0, 1, 0), 0 }; drawModel(e, tool, m);
                if (tool != B_TUBE && tool != B_TRUSS && tool != B_SUBSTATION) { int px, pz; sim.portCell(fake, px, pz); vec3 pc = cellPos((float)px, (float)pz); e.base = xfIdent(); e.tint = V(0.3f, 0.85f, 1); e.alpha = 0.7f; e.P(PR_WEDGE, pc + V(0, 0.1f, 0), V(0.3f, 0.2f, 0.3f), M_HULL); e.alpha = 0.55f; }
                if (tool == B_SUBSTATION) { e.base = xfIdent(); e.tint = V(1, 0.8f, 0.3f); e.alpha = 0.1f; e.P(PR_BOX, cellPos((float)fake.x, (float)fake.z) + V(0, 0.02f, 0), V(9, 0.05f, 9), M_HULL); e.alpha = 0.55f; }
                if (tool == B_DEFLECTOR) { e.base = xfIdent(); e.tint = V(0.4f, 0.8f, 1); e.alpha = 0.1f; e.P(PR_BOX, sim.center(fake) + V(0, 0.02f, 0), V(DEFLECT_R * 2 + 1, 0.05f, DEFLECT_R * 2 + 1), M_HULL); e.alpha = 0.55f; }
            }
            e.ghost = false;
            // grid
            Inst gi; memset(&gi, 0, sizeof gi); float S = 40; vec3 gc = cellPos((float)hx, (float)hz);
            gi.r[0] = S; gi.r[3] = floorf(gc.x) + 0.0f; gi.r[5] = 1; gi.r[7] = 0.005f; gi.r[10] = S; gi.r[11] = floorf(gc.z);
            gi.col[0] = gc.x; gi.col[1] = gc.z; gi.col[2] = 9; gi.col[3] = 1; gi.prm[1] = 8; f.ghost[PR_PLANE].push_back(gi);
        }
        // power cables between nodes
        std::vector<int> nodes; for (size_t i = 0; i < sim.b.size(); i++) if (sim.b[i].alive && (sim.b[i].type == B_SUBSTATION || sim.b[i].type == B_CORE)) nodes.push_back((int)i);
        e.base = xfIdent(); e.ghost = false;
        for (size_t a = 0; a < nodes.size(); a++) { const Bld& A = sim.b[nodes[a]]; if (A.type != B_SUBSTATION) continue;
            int cnt = 0;
            for (size_t b2 = 0; b2 < nodes.size() && cnt < 3; b2++) { if (b2 == a) continue; const Bld& Bn = sim.b[nodes[b2]]; if (Bn.type == B_SUBSTATION && nodes[b2] < nodes[a]) continue;
                vec3 d = sim.center(A) - sim.center(Bn); if (fabsf(d.x) > 9.5f || fabsf(d.z) > 9.5f) continue; cnt++;
                vec3 pa = sim.center(A) + V(0, 1.98f, 0) * smooth(0, 1, A.buildT), pb = sim.center(Bn) + (Bn.type == B_CORE ? V(0, 2.6f, 0) : V(0, 1.98f, 0));
                bool on = A.linked && Bn.linked;
                e.put(PR_CYL, xfAlong(pa, pb, 0.035f), on ? MT(V(0.9f, 0.6f, 0.2f), 0.3f, 0.4f, 16, 0.3f + 0.5f * sim.satisfaction) : M_DARK);
                if (on) { float u = fmodf(rtime * 0.6f + a * 0.31f + b2 * 0.17f, 1.0f); e.glowW(mix(pa, pb, u), 0.35f, V(1, 0.75f, 0.3f), 0.9f); }
            } }
        // asteroids
        for (const Roid& r : roids) { float a = r.ang + simT * r.spd; vec3 p = V(cosf(a) * r.r, r.y, sinf(a) * r.r);
            Xf rr = mul(xfRotY(simT * r.tumble + r.seed), xfRotX(simT * r.tumble * 0.7f + r.seed * 0.3f)); float sz = r.size;
            vec3 col = r.seed % 5 == 0 ? V(0.38f, 0.3f, 0.26f) : r.seed % 3 == 0 ? V(0.5f, 0.48f, 0.45f) : V(0.33f, 0.31f, 0.3f);
            e.put(PR_ROCK, TRS(p, rr, V(sz, sz * 0.8f, sz * 0.9f)), MT(col, 0.1f, 0.85f, 15, 0, (float)r.seed)); }
        // the rich asteroid: a big rock veined with glowing ore that drifts past while the window is open
        vec3 richP = V(0, 0, 0); float richS = 0;
        if (sim.richT > 0) { float u = 1 - sim.richT / RICH_LEN; float a = -1.1f + u * 2.2f; richS = 4.5f * smooth(0, 0.08f, u) * smooth(1, 0.92f, u) + 0.01f;
            richP = V(sinf(a) * 46, 3 + 2 * sinf(u * 3), -cosf(a) * 30 - 8); vec3 oc = ITEMS[sim.richItem].col;
            Xf rr = mul(xfRotY(simT * 0.2f), xfRotX(simT * 0.13f));
            e.put(PR_ROCK, TRS(richP, rr, V(richS, richS * 0.8f, richS * 0.9f)), MT(V(0.3f, 0.27f, 0.25f), 0.1f, 0.85f, 15, 0, 77));
            for (int k = 0; k < 6; k++) { vec3 d = norm(V(hashf(k * 3 + 1) - 0.5f, hashf(k * 3 + 2) - 0.5f, hashf(k * 3 + 3) - 0.5f)); vec3 q = richP + ::rot(rr, d * (richS * 0.75f));
                e.put(PR_ROCK, TRS(q, rr, V(richS * 0.28f, richS * 0.2f, richS * 0.24f)), MT(oc, 0.6f, 0.3f, 15, 1.5f, (float)(90 + k))); e.glowW(q, richS * 0.5f, oc, 0.5f); }
            e.glowW(richP, richS * 2.2f, mix(ITEMS[sim.richItem].col, V(1, 0.85f, 0.5f), 0.5f), 0.25f); }
        // debris storm: fragments streak across the station, thicker while the storm is on
        if (sim.stormPhase > 0) { int N = sim.stormPhase == 2 ? 70 : 14; vec3 dir = norm(V(1, -0.12f, 0.35f));
            for (int k = 0; k < N; k++) { float sp = 18 + hashf(k * 7 + 1) * 22, life = 140 / sp; float ph = fmodf(rtime / life + hashf(k * 7 + 2), 1.0f);
                vec3 start = V(-70, 6 + hashf(k * 7 + 3) * 10, (hashf(k * 7 + 4) - 0.5f) * 70) - dir * 0; vec3 p = start + dir * (ph * 140);
                float sz = 0.08f + hashf(k * 7 + 5) * 0.3f; e.put(PR_ROCK, TRS(p, xfRotY(rtime * 3 + k), V(sz, sz * 0.8f, sz)), MT(V(0.4f, 0.37f, 0.35f), 0.2f, 0.8f, 15, 0, (float)k));
                e.put(PR_CYL, xfAlong(p - dir * (sz * 8), p, sz * 0.4f), M_GLOW(V(1, 0.55f, 0.3f), 1.2f)); } }
        for (const SimEvent& ev : sim.events) if (ev.kind == EV_DEBRIS && ev.bld >= 0 && ev.bld < (int)sim.b.size()) { float el = simT - ev.t; if (el < 1.2f) { vec3 c = sim.center(sim.b[ev.bld]) + V(0, 0.8f, 0); e.glowW(c, 3.5f * (1 - el / 1.2f) + 0.5f, V(1, 0.6f, 0.3f), 2.5f * (1 - el / 1.2f)); } }
        // mining drones
        int bayN = 0;
        for (size_t i = 0; i < sim.b.size(); i++) { const Bld& o = sim.b[i]; if (!o.alive || o.type != B_DRONEBAY || o.buildT < 1) continue; bayN++;
            bool active = o.status == ST_OK; vec3 home = sim.center(o) + V(0, 1.0f, 0);
            for (int k = 0; k < 3; k++) {
                if (!active) { drawDrone(e, home + V((k - 1) * 0.6f, 0.15f, 0.7f), V(1, 0, 0), rtime, k); continue; }
                const Roid& r = roids[(i * 7 + k * 13) % 60]; float a = r.ang + simT * r.spd; vec3 rp = V(cosf(a) * r.r, r.y, sinf(a) * r.r); float rsz = r.size;
                if (sim.richT > 0 && o.recipe >= 0 && RECIPES[o.recipe].out[0].item == sim.richItem) { rp = richP; rsz = richS; }   // everyone goes for the rich rock
                vec3 tgt = rp + norm(home - rp) * (rsz * 0.6f + 0.4f);
                float u = fmodf(simT / 14.0f + k / 3.0f + i * 0.13f, 1.0f); vec3 p, dir;
                if (u < 0.4f) { float s = smooth(0, 1, u / 0.4f); p = mix(home, tgt, s) + V(0, sinf(PI * s) * 3, 0); dir = tgt - home; }
                else if (u < 0.6f) { p = tgt + V(sinf(rtime * 3 + k) * 0.2f, cosf(rtime * 2 + k) * 0.2f, 0); dir = rp - p; e.glowW(mix(p, rp, 0.7f), 0.6f, V(1, 0.6f, 0.3f), 1.2f + sinf(rtime * 30) * 0.5f); e.put(PR_CYL, xfAlong(p, mix(p, rp, 0.85f), 0.03f), M_GLOW(V(1, 0.5f, 0.25f), 6)); }
                else { float s = smooth(0, 1, (u - 0.6f) / 0.4f); p = mix(tgt, home, s) + V(0, sinf(PI * s) * 3, 0); dir = home - tgt; }
                drawDrone(e, p, dir, rtime, k + (int)i);
            } }
        // crew on EVA near their posts
        std::vector<vec3> targets;
        for (size_t i = 0; i < sim.b.size(); i++) { const Bld& o = sim.b[i]; if (!o.alive) continue; for (int k = 0; k < o.crew; k++) { float a = hashf((u32)i * 17 + k) * 2 * PI; targets.push_back(sim.center(o) + V(cosf(a) * (o.w * 0.5f + 0.3f), 1.2f + k * 0.3f, sinf(a) * (o.h * 0.5f + 0.3f))); } }
        { int core = sim.at(GW / 2, GH / 2); vec3 cc = core >= 0 ? sim.center(sim.b[core]) : V(0, 0, 0); while ((int)targets.size() < sim.crew) { int k = (int)targets.size(); float a = k * 2.3f + rtime * 0.05f; targets.push_back(cc + V(cosf(a) * 2.2f, 2.0f + 0.4f * (k % 3), sinf(a) * 2.2f)); } }
        targets.resize(sim.crew);
        if (crewPos.size() != targets.size()) { size_t old = crewPos.size(); crewPos.resize(targets.size()); for (size_t i = old; i < crewPos.size(); i++) crewPos[i] = targets[i] + V(0, 4, 0); }
        for (size_t i = 0; i < crewPos.size(); i++) { vec3 d = targets[i] - crewPos[i]; float l = len(d); float step = 3.0f / 60.0f; if (l > step) crewPos[i] += d * (step / l); else crewPos[i] = targets[i];
            vec3 p = crewPos[i] + V(0, sinf(rtime * 0.9f + i) * 0.08f, 0); drawAstronaut(e, p, rtime * 0.2f + i * 1.7f, rtime, (int)i); }
        // ships and launches
        int core = sim.at(GW / 2, GH / 2); vec3 cc = core >= 0 ? sim.center(sim.b[core]) : V(0, 0, 0);
        for (const SimEvent& ev : sim.events) { float el = simT - ev.t;
            if (ev.kind == EV_SHUTTLE) { vec3 dock = cc + V(1.4f, 1.0f, 2.4f), far1 = cc + V(60, 14, 70), far2 = cc + V(-70, 18, 40); vec3 p, d; float th = 1;
                if (el < 9) { float s = smooth(0, 1, el / 9); p = mix(far1, dock, 1 - (1 - s) * (1 - s)); d = dock - far1; th = 1 - s; } else if (el < 20) { p = dock; d = dock - far1; th = 0.1f; } else { float s = (el - 20) / 10; p = mix(dock, far2, s * s); d = far2 - dock; th = 1; }
                drawShuttle(e, p, d, th); }
            else if (ev.kind == EV_FREIGHT && ev.bld >= 0 && ev.bld < (int)sim.b.size()) { const Bld& o = sim.b[ev.bld]; vec3 dk = sim.center(o) + V((float)DX[o.rot] * 2.6f, 1.0f, (float)DZ[o.rot] * 2.6f), far1 = dk + V(80, 20, -60), far2 = dk + V(-60, 25, -90); vec3 p, d; float th = 1;
                if (el < 10) { float s = smooth(0, 1, el / 10); p = mix(far1, dk, 1 - (1 - s) * (1 - s)); d = dk - far1; th = 1 - s; } else if (el < 18) { p = dk; d = dk - far1; th = 0.1f; } else { float s = (el - 18) / 12; p = mix(dk, far2, s * s); d = far2 - dk; }
                drawFreighter(e, p, d, th, sim.outRes[ev.a]); }
            else if (ev.kind == EV_LAUNCH && ev.bld >= 0 && ev.bld < (int)sim.b.size() && el > 6 && el < 16) { const Bld& o = sim.b[ev.bld]; float tt = el - 1.5f; vec3 p = sim.center(o) + V(0, 0.25f + tt * tt * 0.9f, 0); e.base = xfIdent(); rocket(e, p, 1.0f, ev.a >= 100, 1.0f); }
        }
        (void)bayN;
    }
    void mapScene(Emit& e) {
        e.base = xfIdent(); e.ghost = false;
        e.put(PR_SPHERE, xfS(V(0, 0, 0), 3.2f, 3.2f, 3.2f), MT(V(1, 0.78f, 0.45f), 0, 0.5f, 14, 1));
        e.glowW(V(0, 0, 0), 14, V(1, 0.7f, 0.4f), 0.8f); e.glowW(V(0, 0, 0), 6, V(1, 0.85f, 0.6f), 1.5f);
        for (int p = 0; p < NPLANETS; p++) {
            const PlanetDef& d = PLANETS[p]; vec3 pp = planetPos(p); bool rv = sim.revealed[p];
            if (d.orbit > 0) { int N = 120; for (int i = 0; i < N; i++) { float a0 = i * 2 * PI / N, a1 = (i + 0.6f) * 2 * PI / N; e.put(PR_CYL, xfAlong(V(cosf(a0) * d.orbit, 0, sinf(a0) * d.orbit), V(cosf(a1) * d.orbit, 0, sinf(a1) * d.orbit), 0.04f), M_GLOW(p == mapSel ? V(0.4f, 0.8f, 1) : V(0.3f, 0.4f, 0.55f), p == mapSel ? 1.5f : 0.6f)); } }
            if (!rv) { e.glowW(pp, 1.2f, V(0.5f, 0.6f, 0.8f), 0.6f + 0.3f * sinf(rtime * 2 + p)); continue; }
            float s = d.size * 3.5f;
            e.put(PR_SPHERE, TRS(pp, xfRotY(rtime * 0.1f + p), V(s, s, s)), MT(d.col, 0, 0.8f, 13, p == 4 ? 1.0f : 0.0f, (float)p * 3.1f));
            if (d.rings) e.put(PR_TORUS, TRS(pp, xfRotX(0.35f), V(s * 2.4f, s * 0.08f, s * 2.4f)), MT(V(0.75f, 0.65f, 0.5f), 0, 0.8f, 13, 0, 7));
            if (p == 0) { float a = rtime * 0.6f; e.glowW(pp + V(cosf(a), 0.2f, sinf(a)) * (s * 0.75f), 0.6f, V(0.4f, 0.9f, 1), 1.5f); }
            if (sim.outpost[p] > 0) e.glowW(pp + V(0, s * 0.55f, 0), 0.9f, V(0.4f, 1, 0.5f), 1.2f + 0.4f * sinf(rtime * 3));
            if (p == mapSel || p == mapHover) e.put(PR_RING, TRS(pp, xfIdent(), V(s * 1.5f, s * 1.5f, s * 1.5f)), M_GLOW(V(0.4f, 0.85f, 1), p == mapSel ? 3.0f : 1.5f));
        }
    }
};

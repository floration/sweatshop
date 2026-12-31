// world.h - the world map (goochie: "a la super mario world, donkey kong country or crash bandicoot", low poly 3d).
// It starts out in the open sea, then the jungle island, the desert island, the snow island and two islands still to be
// made. Every island has a run of level nodes with branches. Nodes are joined by dotted paths; clearing a node opens the
// ones it's joined to. The crab hops from node to node; enter a node to fly its level.
// Included by main.cpp after the HUD helpers (it uses Ui, project(), F and the UI canvas).
// Map space: x east (right on screen), z south (toward the viewer), y up. The game's camera never turns, so the map is
// tilted into camera space on the CPU (MapCam::W) and every triangle is lit flat: low poly.
#pragma once

// after the snow (goochie): a big city island, then a cloud island, then a space island
enum Biome { B_SEA, B_JUNGLE, B_DESERT, B_SNOW, B_CITY, B_CLOUD, B_SPACE, B_N };
static const char* BIOME_NAME[B_N] = { "THE OPEN SEA", "JUNGLE ISLAND", "DESERT ISLAND", "SNOW ISLAND", "BIG CITY ISLAND", "CLOUD ISLAND", "SPACE ISLAND" };
static const Col WORLD_NAME_COL = { 1, .55f, .15f, 1 };   // goochie: all world names are orange
static const float OPEN_SEA_END = 76;   // the open sea world: the first few levels, before the jungle island's shore
static const Col BIOME_COL[B_N] = { { .45f, .85f, 1, 1 }, { .45f, 1, .45f, 1 }, { 1, .78f, .4f, 1 }, { .8f, .92f, 1, 1 }, { 1, .85f, .35f, 1 }, { 1, .8f, .95f, 1 }, { .7f, .6f, 1, 1 } };
// a node's level: LV_START (where you begin, no level), LV_FILE (made in the editor, levels\<file>.lvl), or a built-in
enum { LV_START = -2, LV_FILE = -1, LV_DEEP = 0, LV_STRAITS = 1 };

struct WIsland { int biome; float x, z, r; u32 seed; };
struct WNode { char name[40] = "NEW NODE"; float x = 0, z = 0; int lv = LV_FILE; bool boss = false; char file[32] = "new"; };
struct WPath { int a, b; };
// a palm tree (goochie: move and rotate them in the editor): where it stands, which way it's turned (it leans that way),
// how far it leans, how big it is, and a seed for its little differences
struct WPalm { float x = 0, z = 0, rot = 0, lean = .5f, sc = 1; u32 seed = 1; };
struct World {
    std::vector<WIsland> isl; std::vector<WNode> nodes; std::vector<WPath> paths; std::vector<WPalm> palms; int start = 0;
    bool linked(int a, int b) const { for (const WPath& p : paths) if ((p.a == a && p.b == b) || (p.a == b && p.b == a)) return true; return false; }
    void link(int a, int b) { if (a != b && a >= 0 && b >= 0 && !linked(a, b)) paths.push_back({ a, b }); }
    void unlink(int a, int b) { for (size_t i = 0; i < paths.size(); i++) if ((paths[i].a == a && paths[i].b == b) || (paths[i].a == b && paths[i].b == a)) { paths.erase(paths.begin() + i); return; } }
    void removeNode(int k) {
        nodes.erase(nodes.begin() + k);
        for (size_t i = 0; i < paths.size();) { WPath& p = paths[i]; if (p.a == k || p.b == k) { paths.erase(paths.begin() + i); continue; } if (p.a > k) p.a--; if (p.b > k) p.b--; i++; }
        if (start == k) start = 0; else if (start > k) start--;
    }
    std::vector<int> nbrs(int k) const { std::vector<int> o; for (const WPath& p : paths) { if (p.a == k) o.push_back(p.b); else if (p.b == k) o.push_back(p.a); } return o; }
};

// ---- the island shapes: a wobbly outline, and a height profile for each biome. Shared by the mesh and anything sat on it
static float islEdge(const WIsland& I, float a) { float s = (float)(I.seed % 97); return 1 + .14f * sinf(3 * a + s) + .08f * sinf(5 * a + s * 1.7f) + .05f * sinf(8 * a + s * .3f); }
// goochie: cloud island floats up in the air. Its ground is lifted this high, and its rim tucks under into a cloudy belly
static const float CLOUD_LIFT = 10;
// goochie: space island is up in space, higher still, past the end of the sea: a chunk of moon rock adrift among the stars
static const float SPACE_LIFT = 24;
static float islLift(const WIsland& I) { return I.biome == B_CLOUD ? CLOUD_LIFT : I.biome == B_SPACE ? SPACE_LIFT : 0; }
// where the sea ends, past the big city, under a bank of cloud: beyond it there's only sky below you, white cloud, then space
static const float SEA_END = 532;
static float islProfile(const WIsland& I, float u, float a) {   // u: 0 the middle .. 1 the shore line
    if (I.biome == B_CLOUD && u >= 1) return CLOUD_LIFT + .25f - (u - 1) * 25;   // curls under fast, clear of the sea below
    if (I.biome == B_SPACE && u >= 1) return SPACE_LIFT + .25f - (u - 1) * 50;
    if (u >= 1) return -(u - 1) * 14;   // the underwater slope
    float in = 1 - u, sd = (float)(I.seed % 31);
    float beach = .25f + .5f * smooth(1, .82f, u);   // a flat sand rim
    switch (I.biome) {
    case B_JUNGLE: {   // rolling hills, and a volcano in the middle with a crater at its top (goochie)
        // goochie: shaped like a proper cone volcano: a broad foot sweeping up into steep upper slopes, rocky ridges running
        // down its flanks, and a sharp lip round the crater (the rim sits right on a ring of the mesh, the floor just inside)
        float hills = beach + smooth(.8f, .45f, u) * (2.5f + 3.5f * powf(in, 1.3f) * (.75f + .35f * sinf(a * 4 + sd)));
        float vc = clampf((.46f - u) / .37f, 0, 1);   // 0 at the volcano's foot .. 1 at the rim
        float rib = fabsf(fmodf(a * 11 / (2 * PI) + 100, 1.0f) - .5f) * 2;   // ridge / gully, one per facet round
        float cone = 11.5f * powf(vc, 1.45f) + (rib - .5f) * 2.2f * vc * (1 - vc) * 3 + sinf(a * 5 + sd) * .9f * vc * (1 - vc) * 3 + sinf(a * 7 + sd) * .45f * vc * vc;
        return hills + cone - 5.5f * smooth(.086f, .062f, u); }
    case B_DESERT: { float dune = sinf(u * 13 + a * 3 + sd) * .5f + .5f; float mesa = smooth(.42f, .36f, u) * 3.5f * (.8f + .2f * sinf(a * 2 + sd)); return beach + smooth(.85f, .55f, u) * (1.2f + 1.4f * dune * dune) + mesa; }
    case B_SNOW: return beach + smooth(.82f, .55f, u) * 1.5f + 17 * powf(tmax(0.0f, in - .15f), 2.0f) * (.85f + .25f * sinf(a * 5 + sd));
    case B_CITY: return beach + smooth(.86f, .78f, u) * 1.6f;   // flat ground behind a sea wall: room for the streets
    case B_CLOUD: { float puff = fabsf(sinf(a * 7 + sd)) * .6f + fabsf(sinf(u * 9 + a * 2)) * .5f; return CLOUD_LIFT + beach + smooth(.95f, .6f, u) * (2.2f + 1.6f * puff + 2 * in); }   // billowing, bumpy
    case B_SPACE: { float cr = sinf(u * 17 + a * 4 + sd); return SPACE_LIFT + beach + smooth(.85f, .55f, u) * (2.4f + 1.2f * in) - (cr > .75f ? (cr - .75f) * 5 : 0); }   // moon rock, pocked with craters
    default: return beach + smooth(.85f, .4f, u) * (2 + 3 * in);
    }
}
static float islU(const WIsland& I, float x, float z, float* ang = nullptr) { float dx = x - I.x, dz = z - I.z, a = atan2f(dz, dx); if (ang) *ang = a; return sqrtf(dx * dx + dz * dz) / (I.r * islEdge(I, a)); }
// the ground height at a point (the sea surface is y = 0). isl: which island it's on (-1 the sea)
static float groundH(const World& w, float x, float z, int* isl = nullptr) {
    float best = -6; int bi = -1;
    for (size_t i = 0; i < w.isl.size(); i++) { float a; float u = islU(w.isl[i], x, z, &a); if (u > 1.6f) continue; float h = islProfile(w.isl[i], u, a); if (h > best) { best = h; bi = u < 1 ? (int)i : -1; } }
    if (isl) *isl = bi; return best;
}
static int islandAt(const World& w, float x, float z) { int k; groundH(w, x, z, &k); return k; }

static float islH(const WIsland& I, float x, float z) { float a; float u = islU(I, x, z, &a); return islProfile(I, u, a); }
static vec3 pathPt(const World& w, int a, int b, float t);
// a spot on an island by angle (degrees) and how far out (0 the middle .. 1 the shore), on the ground
static vec3 islSpot(const WIsland& I, float deg, float u) { float a = deg * PI / 180, rr = I.r * islEdge(I, a) * u; float x = I.x + cosf(a) * rr, z = I.z + sinf(a) * rr; return V(x, islH(I, x, z), z); }
// grass on the jungle island: not the sand, not the volcano's rock (goochie: palms on the grassy bits)
static const float TIKI_DEG = 155, TIKI_U = .52f;   // where the jungle's tiki totem stands
static const float TEMPLE_DEG = -42, TEMPLE_U = .55f;   // goochie: and its stepped temple
static bool islGrassy(const WIsland& I, float x, float z) { return islH(I, x, z) > 1.15f && islU(I, x, z) > .48f; }
// the jungle palms to start with: a ring along the grass's edge leaning out to sea, and groves inland, kept off the nodes,
// the paths, the volcano and the hut, and not crowding each other. Afterwards they're the map's own, moved in the editor
static void genPalms(World& w) {
    w.palms.clear();
    for (const WIsland& I : w.isl) {
        if (I.biome != B_JUNGLE) continue;
        vec3 hut = islSpot(I, 25, .86f), tiki = islSpot(I, TIKI_DEG, TIKI_U), temple = islSpot(I, TEMPLE_DEG, TEMPLE_U);
        auto ok = [&](float px, float pz) {
            if (!islGrassy(I, px, pz)) return false;
            if ((temple.x - px) * (temple.x - px) + (temple.z - pz) * (temple.z - pz) < 100) return false;
            if ((hut.x - px) * (hut.x - px) + (hut.z - pz) * (hut.z - pz) < 49) return false;
            if ((tiki.x - px) * (tiki.x - px) + (tiki.z - pz) * (tiki.z - pz) < 42) return false;
            for (const WNode& n : w.nodes) if ((n.x - px) * (n.x - px) + (n.z - pz) * (n.z - pz) < 6.5f * 6.5f) return false;
            for (const WPath& pa : w.paths) for (int j = 1; j < 16; j++) { vec3 q = pathPt(w, pa.a, pa.b, j / 16.0f); if ((q.x - px) * (q.x - px) + (q.z - pz) * (q.z - pz) < 3.2f * 3.2f) return false; }
            for (const WPalm& o : w.palms) if ((o.x - px) * (o.x - px) + (o.z - pz) * (o.z - pz) < 4.2f * 4.2f) return false;   // room for each trunk to show
            return true; };
        u32 s = I.seed * 31u + 9; const int NB = (int)(I.r * 1.1f);
        for (int k = 0; k < NB; k++) { float a = (k + rnd01(s) * .6f) * 2 * PI / NB, u = .6f + rnd01(s) * .1f, rr = I.r * islEdge(I, a) * u; float px = I.x + cosf(a) * rr, pz = I.z + sinf(a) * rr; u32 ps = rnd32(s);
            if (!ok(px, pz)) continue; WPalm p; p.x = roundf(px * 10) / 10; p.z = roundf(pz * 10) / 10; p.rot = a; p.lean = .55f + (ps % 3) * .15f; p.sc = 1.0f + (ps % 5) * .08f; p.seed = ps % 100000; w.palms.push_back(p); }
        for (int k = 0; k < (int)(I.r * 1.4f); k++) { float a = rnd01(s) * 2 * PI, u = .42f + rnd01(s) * .36f, rr = I.r * islEdge(I, a) * u; float px = I.x + cosf(a) * rr, pz = I.z + sinf(a) * rr; u32 ps = rnd32(s);
            if (!ok(px, pz)) continue; WPalm p; p.x = roundf(px * 10) / 10; p.z = roundf(pz * 10) / 10; p.rot = (ps % 628) / 100.0f; p.lean = .3f + (ps % 4) * .1f; p.sc = .9f + (ps % 5) * .08f; p.seed = ps % 100000; w.palms.push_back(p); }
    }
}

// ---- the world as it ships: the sea with the two levels there are, then the islands, filled with placeholder nodes
static World defaultWorld() {
    World w;
    w.isl.push_back({ B_JUNGLE, 122, -12, 48, 11 });   // goochie: bigger
    w.isl.push_back({ B_DESERT, 240, 12, 38, 23 });
    w.isl.push_back({ B_SNOW, 358, -14, 40, 37 });
    w.isl.push_back({ B_CITY, 474, 8, 38, 41 });
    w.isl.push_back({ B_CLOUD, 590, -10, 34, 53 });
    w.isl.push_back({ B_SPACE, 704, 6, 36, 67 });
    struct N { const char* name; float x, z; int lv; bool boss; const char* file; };
    static const N D[] = {
        { "HOME WATERS", 0, 0, LV_START, false, "" },             // 0
        { "CORAL DEEP", 24, -12, LV_DEEP, false, "" },            // 1
        { "PILLAR STRAITS", 54, 4, LV_STRAITS, false, "" },       // 2
        { "KELP DRIFT", 38, -36, LV_FILE, false, "sea_kelp" },    // 3  a side branch out in the sea
        { "PALM BEACH", 88, 1, LV_FILE, false, "jungle_1" },      // 4  (goochie: spread out over the bigger island)
        { "VINE CANOPY", 112, -32, LV_FILE, false, "jungle_2" },  // 5
        { "MANGO FALLS", 108, 18, LV_FILE, false, "jungle_3" },   // 6
        { "MONKEY TEMPLE", 140, -4, LV_FILE, false, "jungle_4" }, // 7
        { "HIDDEN GROTTO", 124, -52, LV_FILE, false, "jungle_secret" },   // 8  a dead end, for the brave
        { "CANOPY KING", 160, -16, LV_FILE, true, "jungle_boss" },        // 9
        { "DUNE SHORE", 212, 18, LV_FILE, false, "desert_1" },    // 10
        { "CACTUS RUN", 230, -4, LV_FILE, false, "desert_2" },    // 11
        { "OASIS", 228, 36, LV_FILE, false, "desert_3" },         // 12
        { "SUN TEMPLE", 252, 22, LV_FILE, false, "desert_4" },    // 13
        { "SAND WYRM", 268, 4, LV_FILE, true, "desert_boss" },    // 14
        { "ICE FLOE", 328, -4, LV_FILE, false, "snow_1" },        // 15
        { "FROST PASS", 348, -32, LV_FILE, false, "snow_2" },     // 16
        { "IGLOO TOWN", 346, 10, LV_FILE, false, "snow_3" },      // 17
        { "AURORA PEAK", 368, -16, LV_FILE, false, "snow_4" },    // 18
        { "YETI CRAB", 388, -6, LV_FILE, true, "snow_boss" },     // 19
        { "HARBOUR DOCKS", 446, 14, LV_FILE, false, "city_1" },   // 20
        { "NEON STREET", 466, -10, LV_FILE, false, "city_2" },    // 21
        { "SUBWAY", 470, 28, LV_FILE, false, "city_3" },          // 22
        { "ROOFTOP KING", 496, 6, LV_FILE, true, "city_boss" },   // 23
        { "MIST GATE", 570, -2, LV_FILE, false, "cloud_1" },      // 24
        { "RAINBOW RISE", 586, -28, LV_FILE, false, "cloud_2" },  // 25
        { "THUNDERHEAD", 594, 10, LV_FILE, false, "cloud_3" },    // 26
        { "STORM CASTLE", 612, -10, LV_FILE, true, "cloud_boss" },    // 27
        { "LAUNCH PAD", 682, 12, LV_FILE, false, "space_1" },     // 28
        { "MOON CRATERS", 700, -14, LV_FILE, false, "space_2" },  // 29
        { "STAR FIELD", 706, 26, LV_FILE, false, "space_3" },     // 30
        { "COSMIC CRAB", 726, 6, LV_FILE, true, "space_boss" },   // 31
        { "VOLCANO CORE", 122, -11, LV_FILE, false, "jungle_volcano" },    // 32  the secret level, up in the volcano's crater
    };
    for (const N& d : D) { WNode n; snprintf(n.name, sizeof n.name, "%s", d.name); n.x = d.x; n.z = d.z; n.lv = d.lv; n.boss = d.boss; snprintf(n.file, sizeof n.file, "%s", d.file); w.nodes.push_back(n); }
    static const int P[][2] = { {0,1}, {1,2}, {1,3}, {3,2}, {2,4}, {4,5}, {4,6}, {5,7}, {6,7}, {5,8}, {7,9}, {9,10}, {10,11}, {10,12}, {11,13}, {12,13}, {13,14},
        {14,15}, {15,16}, {15,17}, {16,18}, {17,18}, {18,19}, {19,20}, {20,21}, {20,22}, {21,23}, {22,23}, {23,24}, {24,25}, {24,26}, {25,27}, {26,27},
        {27,28}, {28,29}, {28,30}, {29,31}, {30,31}, {7,32} };
    for (auto& p : P) w.link(p[0], p[1]);
    w.start = 0; genPalms(w); return w;
}

// ---- files: levels\world.map (the layout, from the editor) and crabfox_map.sav (what you've cleared, where you stand)
static std::string worldPath() { return lvDir() + "world.map"; }
static bool saveWorld(const World& w) {
    CreateDirectoryA(lvDir().c_str(), 0); FILE* f = fopen(worldPath().c_str(), "w"); if (!f) return false;
    fprintf(f, "# crabfox world map\n# island <biome> <x> <z> <radius> <seed>\n# node <x> <z> <level: -2 start, -1 file, 0 coral deep, 1 pillar straits> <boss> <file or -> <name>\n# path <node> <node>\n");
    for (const WIsland& I : w.isl) fprintf(f, "island %d %.1f %.1f %.1f %u\n", I.biome, I.x, I.z, I.r, I.seed);
    for (const WNode& n : w.nodes) fprintf(f, "node %.1f %.1f %d %d %s %s\n", n.x, n.z, n.lv, n.boss ? 1 : 0, n.file[0] ? n.file : "-", n.name);
    for (const WPath& p : w.paths) fprintf(f, "path %d %d\n", p.a, p.b);
    fprintf(f, "# palm <x> <z> <turn, radians> <lean> <size> <seed>\npalms placed\n");
    for (const WPalm& p : w.palms) fprintf(f, "palm %.1f %.1f %.3f %.2f %.2f %u\n", p.x, p.z, p.rot, p.lean, p.sc, p.seed);
    fprintf(f, "start %d\n", w.start); fclose(f); return true;
}
static bool loadWorld(World& w) {
    FILE* f = fopen(worldPath().c_str(), "r"); if (!f) return false; World o; char line[300]; bool palmsPlaced = false;
    while (fgets(line, sizeof line, f)) {
        size_t n = strlen(line); while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
        if (!strncmp(line, "island ", 7)) { WIsland I; if (sscanf(line + 7, "%d %f %f %f %u", &I.biome, &I.x, &I.z, &I.r, &I.seed) == 5) { I.biome = clampi(I.biome, 1, B_N - 1); o.isl.push_back(I); } }
        else if (!strncmp(line, "node ", 5)) { WNode d; int boss = 0, used = 0; char file[32] = {};
            if (sscanf(line + 5, "%f %f %d %d %31s %n", &d.x, &d.z, &d.lv, &boss, file, &used) >= 5) { d.boss = boss != 0; d.lv = clampi(d.lv, LV_START, LV_STRAITS); snprintf(d.file, sizeof d.file, "%s", strcmp(file, "-") ? file : ""); if (used > 0) snprintf(d.name, sizeof d.name, "%s", line + 5 + used); o.nodes.push_back(d); } }
        else if (!strncmp(line, "path ", 5)) { int a, b; if (sscanf(line + 5, "%d %d", &a, &b) == 2) o.paths.push_back({ a, b }); }
        else if (!strncmp(line, "start ", 6)) o.start = atoi(line + 6);
        else if (!strncmp(line, "palms placed", 12)) palmsPlaced = true;
        else if (!strncmp(line, "palm ", 5)) { WPalm p; if (sscanf(line + 5, "%f %f %f %f %f %u", &p.x, &p.z, &p.rot, &p.lean, &p.sc, &p.seed) == 6) { p.lean = clampf(p.lean, 0, 1.5f); p.sc = clampf(p.sc, .4f, 3); o.palms.push_back(p); } }
    }
    fclose(f);
    if (o.nodes.empty()) return false;
    for (size_t i = 0; i < o.paths.size();) { if (o.paths[i].a < 0 || o.paths[i].b < 0 || o.paths[i].a >= (int)o.nodes.size() || o.paths[i].b >= (int)o.nodes.size()) o.paths.erase(o.paths.begin() + i); else i++; }
    if (!palmsPlaced) genPalms(o);   // a map saved before palms could be placed: give it the starting ones
    o.start = clampi(o.start, 0, (int)o.nodes.size() - 1); w = o; return true;
}

// goochie: each level's best haul is kept too (jellies and treasure chests got, out of how many), shown in the level box
struct NodeStat { int jel = -1, jelT = 0, chest = 0, chestT = 0; };
struct MapProgress { std::vector<u8> cleared; std::vector<NodeStat> stat; int at = -1; };
static std::string mapSavPath() { return g_dataDir + "crabfox_map.sav"; }
static void saveProgress(const MapProgress& p) {
    FILE* f = fopen(mapSavPath().c_str(), "w"); if (!f) return; fprintf(f, "at %d\ncleared", p.at);
    for (size_t i = 0; i < p.cleared.size(); i++) if (p.cleared[i]) fprintf(f, " %d", (int)i); fprintf(f, "\n");
    for (size_t i = 0; i < p.stat.size(); i++) if (p.stat[i].jel >= 0) fprintf(f, "stat %d %d %d %d %d\n", (int)i, p.stat[i].jel, p.stat[i].jelT, p.stat[i].chest, p.stat[i].chestT);
    fclose(f);
}
static void loadProgress(MapProgress& p, int nNodes) {
    p.cleared.assign(nNodes, 0); p.stat.assign(nNodes, NodeStat()); p.at = -1; FILE* f = fopen(mapSavPath().c_str(), "r"); if (!f) return; char line[2000];
    while (fgets(line, sizeof line, f)) {
        if (!strncmp(line, "stat ", 5)) { int k, a, b, c, d; if (sscanf(line + 5, "%d %d %d %d %d", &k, &a, &b, &c, &d) == 5 && k >= 0 && k < nNodes) { p.stat[k].jel = a; p.stat[k].jelT = b; p.stat[k].chest = c; p.stat[k].chestT = d; } }
        else if (!strncmp(line, "at ", 3)) p.at = atoi(line + 3);
        else if (!strncmp(line, "cleared", 7)) { char* s = line + 7; while (*s) { while (*s == ' ') s++; if (!*s || *s == '\n') break; int k = atoi(s); if (k >= 0 && k < nNodes) p.cleared[k] = 1; while (*s && *s != ' ') s++; } }
    }
    fclose(f); if (p.at >= nNodes) p.at = -1;
}
// 0 locked (hidden behind a level you haven't cleared), 1 open, 2 cleared. The start's always cleared; a node opens once
// any node next to it is cleared
// goochie: everything unlocked for testing the islands' levels. Set false to bring the locks back
static bool g_openAll = true;
static int nodeState(const World& w, const MapProgress& p, int k) {
    if (k == w.start || (k < (int)p.cleared.size() && p.cleared[k])) return 2;
    if (g_openAll) return 1;
    for (int n : w.nbrs(k)) if (n == w.start || (n < (int)p.cleared.size() && p.cleared[n])) return 1;
    return 0;
}
// goochie: the jungle island's levels each get one of the six jungle looks (themes 2..7): lagoon, river gorge, canopy,
// temple, lava flow, swamp. Known nodes by file; any other jungle node picks one from its name
static int jungleThemeFor(const char* file, u32 h) {
    static const struct { const char* f; int th; } M[] = { { "jungle_1", 2 }, { "jungle_2", 4 }, { "jungle_3", 3 }, { "jungle_4", 5 },
        { "jungle_secret", 7 }, { "jungle_boss", 8 }, { "jungle_volcano", 6 } };   // goochie: Canopy King has the canopy to itself at night
    for (auto& m : M) if (!strcmp(file, m.f)) return m.th;
    return 2 + (int)(h % 7);
}
// the level a file node plays: its levels\<file>.lvl, or if nobody's made it yet a placeholder from its name
static void nodeLevel(const World& w, int k, LevelDef& out) {
    const WNode& n = w.nodes[k];
    if (n.file[0] && loadLevel(out, n.file)) return;
    int isl = islandAt(w, n.x, n.z), biome = isl >= 0 ? w.isl[isl].biome : B_SEA; u32 h = 2166136261u; for (const char* c = n.file; *c; c++) h = (h ^ (u8)*c) * 16777619u;
    int th = 0;
    if (biome == B_JUNGLE) th = jungleThemeFor(n.file, h);
    else if (biome != B_SEA) {   // goochie: every level on the other islands has a theme of its own (islands.h). A node added in the editor borrows one of its island's
        int lk = islLookFor(n.file); if (!lk) { int a = -1, c = 0; for (int i = 0; i < ISL_N; i++) if (ISL[i].biome == biome) { if (a < 0) a = i; c++; } if (c) lk = ISL_LOOK0 + a + (int)(h % c); }
        if (lk) th = lk + 1; }
    out = starterLevel(n.name, th, (int)(h % 100000), n.boss, biome);
    if (!strcmp(n.file, "jungle_volcano")) { out.ev.push_back(makeEvent(EV_GOLEM, out.length - 4)); out.sort(); }   // goochie: a golem comes up out of the lava at the end
}

// ---- the camera: hangs above and to the south of `focus`, looking down at `pitch`; W() takes a map point into camera space
struct MapCam {
    vec3 focus = { 0, 0, 0 }; float dist = 52, pitch = .92f;
    vec3 eye() const { return focus + V(0, sinf(pitch), cosf(pitch)) * dist; }
    vec3 W(vec3 p) const { vec3 d = p - eye(); float c = cosf(pitch), s = sinf(pitch); return V(d.x, d.y * c - d.z * s, d.y * s + d.z * c); }
    vec3 Wd(vec3 d) const { float c = cosf(pitch), s = sinf(pitch); return V(d.x, d.y * c - d.z * s, d.y * s + d.z * c); }
    vec3 invD(vec3 d) const { float c = cosf(pitch), s = sinf(pitch); return V(d.x, d.y * c + d.z * s, -d.y * s + d.z * c); }
    // where a camera-space ray from the eye meets the sea plane y = h (map space)
    bool ground(vec3 camDir, float h, float& x, float& z) const { vec3 d = invD(camDir), e = eye(); if (d.y > -1e-3f) return false; float t = (h - e.y) / d.y; x = e.x + d.x * t; z = e.z + d.z * t; return true; }
};

// ---- low-poly drawing, all in map space
struct MapPen {
    std::vector<Vtx>* o; const MapCam* cam;
    // a flat-lit triangle; turned so its face points along `out` (the side it should be lit from)
    void tri3(vec3 a, vec3 b, vec3 c, vec3 col, vec3 out = V(0, 1, 0), int m = M_LIT) { if (dot(cross(b - a, c - a), out) < 0) { vec3 t = b; b = c; c = t; } tri(*o, cam->W(a), cam->W(b), cam->W(c), col, m); }
    void quad4(vec3 a, vec3 b, vec3 c, vec3 d, vec3 col, vec3 out) { tri3(a, b, c, col, out); tri3(a, c, d, col, out); }
    // a smooth-shaded triangle: each corner gets its own normal (goochie: smooth shade the world map)
    void triN(vec3 a, vec3 b, vec3 c, vec3 na, vec3 nb, vec3 nc, vec3 col, int m = M_LIT) { vtxN(*o, cam->W(a), cam->Wd(na), col, m); vtxN(*o, cam->W(b), cam->Wd(nb), col, m); vtxN(*o, cam->W(c), cam->Wd(nc), col, m); }
    void triNC(vec3 a, vec3 b, vec3 c, vec3 na, vec3 nb, vec3 nc, vec3 ca, vec3 cb, vec3 cc, int m = M_LIT) { vtxN(*o, cam->W(a), cam->Wd(na), ca, m); vtxN(*o, cam->W(b), cam->Wd(nb), cb, m); vtxN(*o, cam->W(c), cam->Wd(nc), cc, m); }
    void ball(vec3 c, float r, vec3 col) { sphere(*o, cam->W(c), r, col, M_LIT); }   // a round puff (a sphere looks the same however it's turned)
    size_t mark() const { return o->size(); }
    void smoothSince(size_t s) { smoothFrom(*o, s); }   // shade smooth a convex piece drawn since mark()
    // a cone or (r1 > 0) a cut cone / prism: n sides from base centre b up h
    void cone(vec3 b, float r0, float r1, float h, int n, vec3 col, float rot = 0, vec3 capCol = V(-1, 0, 0)) {
        size_t s0 = mark(); cone0(b, r0, r1, h, n, col, rot, capCol); smoothSince(s0);
    }
    void cone0(vec3 b, float r0, float r1, float h, int n, vec3 col, float rot, vec3 capCol) {
        vec3 top = b + V(0, h, 0);
        for (int i = 0; i < n; i++) { float a0 = rot + i * 2 * PI / n, a1 = rot + (i + 1) * 2 * PI / n; vec3 p0 = b + V(cosf(a0) * r0, 0, sinf(a0) * r0), p1 = b + V(cosf(a1) * r0, 0, sinf(a1) * r0);
            vec3 mid = V(cosf((a0 + a1) * .5f), .3f, sinf((a0 + a1) * .5f));
            if (r1 <= 0) tri3(p0, p1, top, col, mid);
            else { vec3 q0 = top + V(cosf(a0) * r1, 0, sinf(a0) * r1), q1 = top + V(cosf(a1) * r1, 0, sinf(a1) * r1); quad4(p0, p1, q1, q0, col, mid); tri3(top, q0, q1, capCol.x < 0 ? col : capCol, V(0, 1, 0)); } }
    }
    void blob(vec3 c, float r, vec3 col, u32 seed) {   // a lumpy low-poly rock / bush / cloud: an octahedron with its corners pushed about
        vec3 P[6] = { V(1, 0, 0), V(-1, 0, 0), V(0, 1, 0), V(0, -.6f, 0), V(0, 0, 1), V(0, 0, -1) };
        for (int i = 0; i < 6; i++) { u32 s = seed * 31 + i * 7; P[i] = c + P[i] * (r * (.75f + .5f * rnd01(s))); }
        static const int F[8][3] = { {0,2,4}, {4,2,1}, {1,2,5}, {5,2,0}, {0,4,3}, {4,1,3}, {1,5,3}, {5,0,3} };
        size_t s0 = mark(); for (auto& f : F) { vec3 a = P[f[0]], b = P[f[1]], d = P[f[2]]; tri3(a, b, d, col, (a + b + d) * (1.0f / 3) - c); } smoothSince(s0);
    }
};

static float g_mapWaveT = 0;
static float seaH(float x, float z, float t) { return .32f * sinf(x * .16f + t * 1.1f) + .26f * sinf(z * .21f - t * .8f) + .12f * sinf((x + z) * .5f + t * 2.1f); }
static vec3 seaN(float x, float z, float t) { const float e = .5f; return norm(V(-(seaH(x + e, z, t) - seaH(x - e, z, t)) / (2 * e), 1, -(seaH(x, z + e, t) - seaH(x, z - e, t)) / (2 * e))); }
// the slope of one island's ground at a map point, for smooth shading
static vec3 islN(const WIsland& I, float x, float z) { const float e = .6f; return norm(V(-(islH(I, x + e, z) - islH(I, x - e, z)) / (2 * e), 1, -(islH(I, x, z + e) - islH(I, x, z - e)) / (2 * e))); }

// a path's dotted line: a slight bend so it isn't ruler-straight
static vec3 pathPt(const World& w, int a, int b, float t) {
    const WNode &A = w.nodes[a], &B = w.nodes[b]; float dx = B.x - A.x, dz = B.z - A.z, L = sqrtf(dx * dx + dz * dz) + 1e-3f;
    float bend = ((a * 7 + b * 13) % 5 - 2) * .045f * L; if (a > b) bend = -bend;
    float px = A.x + dx * t - dz / L * bend * sinf(t * PI), pz = A.z + dz * t + dx / L * bend * sinf(t * PI);
    return V(px, 0, pz);
}
static float pathLen(const World& w, int a, int b) { float L = 0; vec3 p = pathPt(w, a, b, 0); for (int i = 1; i <= 16; i++) { vec3 q = pathPt(w, a, b, i / 16.0f); L += len(q - p); p = q; } return L; }
static float surfH(const World& w, float x, float z, float t) { return tmax(groundH(w, x, z), seaH(x, z, t) * .6f + .1f); }   // what something resting on the map sits on
// up on cloud island? (the crab keeps its wings out there)
static bool onCloud(const World& w, float x, float z) { int k = islandAt(w, x, z); return k >= 0 && w.isl[k].biome == B_CLOUD; }
static float liftAt(const World& w, float x, float z) { int k = islandAt(w, x, z); return k >= 0 ? islLift(w.isl[k]) : 0; }
// a path between ground at different heights (the sea, cloud island up in the air, space island up in space) is flown,
// not walked: it arcs up through the air
static bool airPath(const World& w, int a, int b) { return liftAt(w, w.nodes[a].x, w.nodes[a].z) != liftAt(w, w.nodes[b].x, w.nodes[b].z); }
static float pathY(const World& w, int a, int b, float u, float t) {
    vec3 p = pathPt(w, a, b, u); if (!airPath(w, a, b)) return surfH(w, p.x, p.z, t);
    float ha = surfH(w, w.nodes[a].x, w.nodes[a].z, t), hb = surfH(w, w.nodes[b].x, w.nodes[b].z, t), s = u * u * (3 - 2 * u);
    return ha + (hb - ha) * s + sinf(u * PI) * 7;
}

// the clouds drift east over the whole map, wrapping round
static const int CLOUDS = 20;
static vec3 cloudPos(int k, float t) { u32 s = 900 + k * 17; float x = fmodf(rnd01(s) * 900 + t * 1.6f, 900) - 60, z = -80 + rnd01(s) * 130, y = 17 + rnd01(s) * 5; return V(x, y, z); }
struct MapDraw {   // what to draw on top of the map itself
    const MapProgress* prog = nullptr; int hover = -1, sel = -1, linkFrom = -1; bool editor = false; int selIsl = -1, selPalm = -1;
};
// where a palm's trunk ends and its crown sits (the editor grabs palms by this too)
static const int PALM_SEGS = 7;
static vec3 palmTrunk(vec3 b, const WPalm& p, int j) {   // the trunk's centre after j segments: rising, bending more toward rot as it goes
    float h = (1.2f + (p.seed % 7) * .05f) * p.sc; vec3 dir = V(cosf(p.rot), 0, sinf(p.rot)) * p.lean; vec3 q = b;
    for (int i = 0; i < j; i++) q = q + V(0, h, 0) + dir * (h * (.06f + i * .07f)); return q;
}
// a palm: a thick ringed trunk (always the full height, so it shows under the crown), coconuts, and a crown of fronds,
// each folded along its rib and drooping at the tip. Turned by rot
static void drawPalm(MapPen& P, vec3 b, const WPalm& p) {
    const float sc = p.sc; u32 ps = p.seed;
    for (int j = 0; j < PALM_SEGS; j++) { vec3 a = palmTrunk(b, p, j), c = palmTrunk(b, p, j + 1); float r0 = (.5f - j * .03f) * sc;
        // each ring a short cut cone from a to c; leaning segments are sheared by drawing them as a quad strip
        const int n = 6; vec3 col = j & 1 ? V(.58f, .40f, .23f) : V(.45f, .30f, .17f); size_t s0 = P.mark(); float r1 = r0 * .86f;
        for (int i = 0; i < n; i++) { float a0 = i * 2 * PI / n + j * .5f, a1 = (i + 1) * 2 * PI / n + j * .5f; vec3 o0 = V(cosf(a0), 0, sinf(a0)), o1 = V(cosf(a1), 0, sinf(a1));
            P.quad4(a + o0 * r0, a + o1 * r0, c + o1 * r1 + V(0, .06f, 0), c + o0 * r1 + V(0, .06f, 0), col, (o0 + o1) * .5f); }
        P.smoothSince(s0); }
    vec3 top = palmTrunk(b, p, PALM_SEGS);
    for (int c = 0; c < 3; c++) { float a = c * 2.1f + ps; P.ball(top + V(cosf(a) * .38f, -.4f, sinf(a) * .38f) * sc, .3f * sc, V(.36f, .23f, .11f)); }
    const int NF = 8;
    for (int f = 0; f < NF; f++) {
        float fa = p.rot + f * 2 * PI / NF + (ps % 13) * .1f + sinf(f * 3.7f) * .2f, droop = .9f + ((ps >> f) & 3) * .2f; vec3 d = V(cosf(fa), 0, sinf(fa)), sd = V(-d.z, 0, d.x);
        vec3 rib[4] = { top, top + (d * 1.3f + V(0, .5f, 0)) * sc, top + (d * 2.5f + V(0, .2f, 0)) * sc, top + (d * 3.3f - V(0, 1.0f * droop, 0)) * sc };
        float wd[4] = { .15f, .7f, .55f, 0 };
        vec3 lite = f & 1 ? V(.30f, .70f, .26f) : V(.36f, .78f, .30f), dark = f & 1 ? V(.18f, .48f, .18f) : V(.22f, .55f, .20f);
        for (int s2 = 0; s2 < 3; s2++) for (int side = -1; side <= 1; side += 2) {
            vec3 a = rib[s2], c = rib[s2 + 1], ea = a + sd * (side * wd[s2] * sc) - V(0, .3f * wd[s2] * sc, 0), ec = c + sd * (side * wd[s2 + 1] * sc) - V(0, .3f * wd[s2 + 1] * sc, 0);
            vec3 col = side < 0 ? lite : dark; P.tri3(a, ea, ec, col); if (wd[s2 + 1] > 0) P.tri3(a, ec, c, col); }
    }
}

static void drawWorld(FrameDesc& F, const World& w, const MapCam& cam, float t, const MapDraw& md) {
    F.cam = V(0, 0, 0); F.uw = 0; F.dark = 0; F.vd = 0; F.scroll = 0; F.flash = 0; F.hurt = 0; F.fade = 1;
    // goochie: the whole sky changes on the way out: the sunset over the sea, then white and cloudy round cloud island,
    // then black space, stars and galaxies round space island, blended by where the camera is
    float fx = cam.focus.x, ck = smooth(500, 560, fx) * (1 - smooth(628, 682, fx)), sk = smooth(628, 682, fx);
    F.fogCol = mix(mix(V(.98f, .70f, .55f), V(.90f, .92f, .98f), ck), V(.004f, 0, .018f), sk); F.skyTop = mix(V(.25f, .30f, .62f), V(.62f, .74f, .96f), ck);
    F.fogD = 560 - 260 * ck - 300 * sk; F.amb = .5f + .08f * ck - .06f * sk; F.cloudy = ck; F.vd = sk;
    MapPen P; P.o = &F.dyn; P.cam = &cam; std::vector<Vtx>& g = F.glow;
    // the sea: a rippling low-poly sheet, turquoise in the shallows with a ring of surf round each island
    const float CS = 7; vec3 fc = cam.focus; float x0 = floorf((fc.x - 190) / CS) * CS, x1 = fc.x + 190, z0 = floorf((fc.z - 240) / CS) * CS, z1 = fc.z + 80;
    for (float z = z0; z < z1; z += CS) for (float x = x0; x < x1; x += CS) {
        vec3 q[4] = { V(x, 0, z), V(x + CS, 0, z), V(x + CS, 0, z + CS), V(x, 0, z + CS) };
        for (vec3& v : q) v.y = seaH(v.x, v.z, t);
        for (int k = 0; k < 2; k++) {
            vec3 a = q[0], b = k ? q[2] : q[1], c = k ? q[3] : q[2]; vec3 m = (a + b + c) * (1.0f / 3);
            if (m.x > SEA_END) continue;   // past the cloud bank: space
            float um = 9; for (const WIsland& I : w.isl) if (islLift(I) == 0) um = tmin(um, islU(I, m.x, m.z));   // the sea runs on under the floating cloud island
            if (um < .9f) continue;   // under the island
            auto sc = [&](vec3 p) { float uu = 9; for (const WIsland& I : w.isl) if (islLift(I) == 0) uu = tmin(uu, islU(I, p.x, p.z));   // deep blue, turquoise shallows, white surf at the shore
                vec3 col = mix(V(.30f, .82f, .82f), V(.11f, .37f, .63f), smooth(1.05f, 1.45f, uu)); return mix(V(.88f, .97f, 1.0f), col, smooth(.98f, 1.1f, uu)); };
            P.triNC(a, b, c, seaN(a.x, a.z, t), seaN(b.x, b.z, t), seaN(c.x, c.z, t), sc(a), sc(b), sc(c));
        }
    }
    // the end of the sea: a bank of cloud the sea runs into, and beyond it nothing but space
    if (fabsf(SEA_END - fc.x) < 230) for (float z = floorf((fc.z - 240) / 6) * 6; z < fc.z + 80; z += 6) for (int row = 0; row < 3; row++) {
        u32 s = (u32)(z * 7 + 5000) * 13 + row * 101; float r = (row == 1 ? 7.5f : 5.0f) * (.8f + rnd01(s) * .45f);
        vec3 c = V(SEA_END - 6 + row * 6 + (rnd01(s) - .5f) * 4, (row == 1 ? -2.0f : row == 0 ? -1.5f : -5.0f) + .4f * sinf(t * .6f + z * .3f), z + (rnd01(s) - .5f) * 3);
        P.ball(c, r, row == 2 ? V(.80f, .78f, .92f) : mix(V(.90f, .89f, .97f), V(1, 1, 1), rnd01(s)));
    }
    // the islands: rings of facets, sand at the rim, then grass / dunes / snow as the ground rises
    for (size_t ii = 0; ii < w.isl.size(); ii++) {
        const WIsland& I = w.isl[ii]; if (fabsf(I.x - fc.x) > 260) continue;
        static const float U[] = { 0, .05f, .09f, .13f, .19f, .26f, .34f, .43f, .56f, .68f, .8f, .9f, 1.0f, 1.18f }; const int NR = 14, NA = 22;
        auto vp = [&](int r, int i) { float a = (i + (r & 1) * .5f) * 2 * PI / NA; float u = U[r]; float jit = r > 7 && r < NR - 1 ? (hashf(r, i, I.seed) - .5f) * .05f : 0; u += jit;
            float rr = I.r * islEdge(I, a) * u; return V(I.x + cosf(a) * rr, islProfile(I, u, a), I.z + sinf(a) * rr); };
        auto colAt = [&](vec3 m, int r, int i) {
            float h = m.y, n = 0; (void)i;   // smooth shaded: no per-facet colour jitter or checkering
            if (I.biome == B_SNOW && (h < .8f || r >= NR - 2)) return h < .05f ? V(.62f + n, .70f + n, .78f) : V(.80f + n, .86f + n, .92f);   // a frosty shore
            if (I.biome == B_CITY) return h < .8f ? V(.46f, .45f, .44f) : h < 1.6f ? V(.62f, .62f, .60f) : V(.36f, .37f, .40f);   // a concrete sea wall, then pavement and asphalt
            if (I.biome == B_CLOUD) return mix(V(.86f, .84f, .95f), V(1, .98f, 1), smooth(.5f, 3.5f, h - CLOUD_LIFT));   // all cloud: lilac in the dips, white on top
            if (I.biome == B_SPACE) { float uu = islU(I, m.x, m.z); return h - SPACE_LIFT < .8f ? V(.30f, .28f, .36f) : mix(V(.42f, .40f, .50f), V(.62f, .60f, .70f), .5f + .5f * sinf(uu * 23 + m.x * .2f)); }   // moon dust
            if (h < .05f) return V(.85f + n, .78f + n, .55f);   // wet sand under the surf
            if (h < .8f || r >= NR - 2) return V(.98f - n, .88f - n, .62f);   // the beach
            switch (I.biome) {
            case B_JUNGLE: { float uu = islU(I, m.x, m.z); vec3 g = h > 5.5f ? V(.22f, .55f, .23f) : V(.28f, .65f, .25f);   // grass, then the volcano's dark rock, scorched in the crater
                return mix(mix(V(.20f, .13f, .11f), V(.36f, .29f, .26f), smooth(.06f, .1f, uu)), g, smooth(.24f, .38f, uu)); }
            case B_DESERT: return h > 3.8f ? V(.80f, .46f, .28f) : V(.96f, .77f, .45f);
            case B_SNOW: return h > 4 ? V(.93f, .96f, 1) : h > 2 ? V(.68f, .75f, .82f) : V(.58f, .65f, .62f);
            default: return V(.52f, .44f, .59f);
            } };
        auto T = [&](vec3 a, vec3 b, vec3 c, vec3 col) { (void)col;
            if (I.biome == B_JUNGLE) { vec3 m = (a + b + c) * (1 / 3.0f); float uu = islU(I, m.x, m.z);
                if (uu < .47f) {   // goochie: the volcano is rock: flat facets, each its own shade of brown, scorched dark in the crater
                    vec3 fn = norm(cross(b - a, c - a)); if (fn.y < 0) fn = fn * -1.0f;
                    u32 hs = (u32)(int)(m.x * 73.1f) * 2654435761u ^ (u32)(int)(m.z * 91.7f) * 40503u; float j = (hs % 1000) / 1000.0f;
                    vec3 rock = mix(V(.44f, .27f, .16f), V(.56f, .35f, .21f), j);
                    if (uu < .075f) rock = mix(V(.16f, .09f, .07f), V(.24f, .14f, .10f), j);   // the crater's inner wall and floor
                    float gk = smooth(.40f, .47f, uu); vec3 gr = V(.22f, .55f, .23f);   // grass creeping up its foot
                    vec3 ca = mix(rock, gr, smooth(.40f, .47f, islU(I, a.x, a.z))), cb = mix(rock, gr, smooth(.40f, .47f, islU(I, b.x, b.z))), cc = mix(rock, gr, smooth(.40f, .47f, islU(I, c.x, c.z)));
                    if (gk <= 0) ca = cb = cc = rock;
                    P.triNC(a, b, c, fn, fn, fn, ca, cb, cc); return; } }
            P.triNC(a, b, c, islN(I, a.x, a.z), islN(I, b.x, b.z), islN(I, c.x, c.z), colAt(a, 1, 0), colAt(b, 1, 0), colAt(c, 1, 0)); };   // colour by each corner's height, blended across
        for (int i = 0; i < NA; i++) { vec3 a = V(I.x, islProfile(I, 0, 0), I.z), b = vp(1, i), c = vp(1, (i + 1) % NA); T(a, b, c, colAt((a + b + c) * (1 / 3.0f), 0, i)); }
        for (int r = 1; r + 1 < NR; r++) for (int i = 0; i < NA; i++) {
            int o = r & 1; vec3 a = vp(r, i), b = vp(r, (i + 1) % NA), c = vp(r + 1, (i + o) % NA), d = vp(r + 1, (i + o + NA - 1) % NA);
            T(a, b, c, colAt((a + b + c) * (1 / 3.0f), r, i * 2)); T(a, c, d, colAt((a + c + d) * (1 / 3.0f), r, i * 2 + 1));
        }
        if (I.biome == B_CLOUD) {   // the floating island's belly: puffs of cloud bulging down from the rim to a soft point
            for (int ring = 0; ring < 4; ring++) { int n = ring == 3 ? 1 : 24 - ring * 6; float uu = ring == 3 ? 0 : 1.0f - ring * .28f, y = CLOUD_LIFT - 3.2f - ring * 2.6f, rb = ring == 3 ? 6.5f : 4.4f - ring * .2f;
                for (int j = 0; j < n; j++) { float a = (j + ring * .5f) * 2 * PI / n; float rr = I.r * islEdge(I, a) * uu; u32 s = I.seed * 31 + ring * 97 + j;
                    float bob = .25f * sinf(t * .9f + j + ring); vec3 c = V(I.x + cosf(a) * rr, y + bob - rnd01(s) * 1.2f, I.z + sinf(a) * rr);
                    P.ball(c, rb * (.85f + rnd01(s) * .3f), ring == 0 ? V(.96f, .95f, .99f) : mix(V(.82f, .80f, .92f), V(.70f, .68f, .84f), ring / 3.0f)); } }
        }
        if (I.biome == B_SPACE) {   // adrift in space: a craggy rock underside tapering to a point, glowing crystal veins, and little asteroids going round
            for (int ring = 0; ring < 5; ring++) { int n = ring == 4 ? 1 : 22 - ring * 5; float uu = ring == 4 ? 0 : .97f - ring * .24f, y = SPACE_LIFT - 2.8f - ring * 3.4f, rb = ring == 4 ? 6 : 5.2f - ring * .5f;
                for (int j = 0; j < n; j++) { float a = (j + ring * .5f) * 2 * PI / n; float rr = I.r * islEdge(I, a) * uu; u32 s = I.seed * 37 + ring * 89 + j;
                    vec3 c = V(I.x + cosf(a) * rr, y - rnd01(s) * 1.5f, I.z + sinf(a) * rr);
                    P.blob(c, rb * (.8f + rnd01(s) * .4f), mix(V(.40f, .38f, .46f), V(.22f, .20f, .27f), ring / 4.0f), s);
                    if (j % 4 == 1 && ring < 4) { vec3 cc = (j & 2) ? V(.4f, 1, .95f) : V(1, .45f, .95f); vec3 tip = c + V(cosf(a) * rb * .6f, -rb * .7f, sinf(a) * rb * .6f);
                        P.cone0(tip, .5f, 0, 2.2f, 5, cc, a, cc); sprite(g, cam.W(tip), 2.0f, G_SOFT, cc, .35f + .1f * sinf(t * 2 + j)); } } }
            for (int k = 0; k < 9; k++) { u32 s = 4400 + k * 29; float a = t * (.12f + rnd01(s) * .1f) + k * 2 * PI / 9, rr = I.r * (1.25f + rnd01(s) * .35f);
                vec3 c = V(I.x + cosf(a) * rr, SPACE_LIFT - 3 + rnd01(s) * 8 + sinf(t * .7f + k) * .8f, I.z + sinf(a) * rr * .8f);
                P.blob(c, .9f + rnd01(s) * 1.6f, V(.45f, .42f, .50f), s); }
        }
        // landmarks (goochie): the jungle's volcano and straw hut on the beach; the desert's two pyramids, a skeleton next
        // to a treasure chest, and vultures circling. Placed by angle and distance out, so they follow the island about
        std::vector<vec3> keep;   // x, z, radius: no scattered scenery there
        auto spot = [&](float deg, float u) { float a = deg * PI / 180, rr = I.r * islEdge(I, a) * u; float x = I.x + cosf(a) * rr, z = I.z + sinf(a) * rr; return V(x, islH(I, x, z), z); };
        if (I.biome == B_JUNGLE) {
            keep.push_back(V(I.x, I.z, I.r * .48f));
            float top = islProfile(I, .02f, 0) + .15f; float lr = I.r * .065f; vec3 lc = V(I.x, top, I.z);   // the lava pool in the crater, glowing and smoking
            for (int k = 0; k < 8; k++) { float a0 = k * PI / 4, a1 = (k + 1) * PI / 4; P.tri3(lc, lc + V(cosf(a0) * lr, 0, sinf(a0) * lr), lc + V(cosf(a1) * lr, 0, sinf(a1) * lr), k & 1 ? V(1, .55f, .12f) : V(1, .42f, .08f), V(0, 1, 0), M_EMIT); }
            sprite(g, cam.W(lc + V(0, 1, 0)), lr * 3.2f + .4f * sinf(t * 3), G_SOFT, V(1, .45f, .1f), .55f);
            // goochie: a glowing lava trickle spilling over the lip and winding down the front, forking near the bottom
            { auto trickle = [&](float deg0, float u0, float u1, float w0, float w1, float wig, u32 sd) {
                  const int N = 9; vec3 pl = V(0, 0, 0), pr = V(0, 0, 0);
                  for (int k = 0; k <= N; k++) { float f = k / (float)N, u = u0 + (u1 - u0) * f, deg = deg0 + sinf(f * 5.5f + sd) * wig * f, w = w0 + (w1 - w0) * f;
                      float a = deg * PI / 180, rr = I.r * islEdge(I, a) * u; vec3 c = V(I.x + cosf(a) * rr, 0, I.z + sinf(a) * rr), sd2 = V(-sinf(a), 0, cosf(a)) * w;
                      vec3 l = c - sd2, r = c + sd2; l.y = islH(I, l.x, l.z) + .12f; r.y = islH(I, r.x, r.z) + .12f;
                      if (k > 0) { vec3 col = k & 1 ? V(1, .45f, .08f) : V(1, .32f, .05f); P.tri3(pl, pr, r, col, V(0, 1, 0), M_EMIT); P.tri3(pl, r, l, col, V(0, 1, 0), M_EMIT); }
                      pl = l; pr = r; } };
              trickle(96, .08f, .30f, .55f, .4f, 7, 3); trickle(100, .26f, .40f, .4f, .2f, 10, 9); trickle(93, .24f, .38f, .35f, .18f, -12, 5);
              sprite(g, cam.W(spot(97, .2f) + V(0, 1, 0)), 4.5f + .5f * sinf(t * 2.7f), G_SOFT, V(1, .4f, .08f), .35f); }
            // goochie: a sharp, broken lip round the crater: a crown of jagged rock teeth, lit pale on top
            for (int k = 0; k < 18; k++) { float deg = k * 20.0f + (k * 37 % 9) - 4; vec3 b = spot(deg, .088f); float hh = .9f + (k * 53 % 7) * .12f;
                if (deg > 84 && deg < 104) hh *= .35f;   // a notch where the lava spills over
                P.cone0(b + V(0, -.5f, 0), 1.35f, .45f, hh + .5f, 5, V(.50f, .32f, .19f), deg * .1f, V(.68f, .47f, .30f)); }
            Light L; L.pos = cam.W(lc + V(0, 3, 0)); L.radius = 26; L.col = V(1, .45f, .15f) * (1.4f + .3f * sinf(t * 2.3f)); F.lights.push_back(L);
            for (int k = 0; k < 6; k++) { float f = fmodf(t * .22f + k / 6.0f, 1.0f); vec3 p = lc + V(f * 4 + sinf(k * 2.1f + f * 4) * .8f, 1 + f * 14, -f * 2.5f); float r = (1 + f * 2.6f) * smooth(1, .7f, f) * smooth(0, .12f, f);
                if (r > .05f) P.ball(p, r, mix(V(.04f, .035f, .035f), V(.16f, .15f, .15f), f)); }   // thick black smoke (goochie), thinning to soot grey as it rises
            vec3 hut = spot(25, .86f); keep.push_back(V(hut.x, hut.z, 7));   // the straw hut on the beach
            { vec3 b = hut + V(0, -.2f, 0); const float S = 1.5f;
              P.cone(b, 1.7f * S, 1.6f * S, 2.0f * S, 8, V(.50f, .33f, .18f), .2f);   // log walls
              static const vec3 THATCH[3] = { { .60f, .42f, .16f }, { .80f, .62f, .26f }, { .96f, .80f, .40f } };
              for (int k = 0; k < 3; k++) { float y0 = 1.8f + k * .95f, r0 = 2.5f - k * .72f; P.cone0(b + V(0, y0 * S, 0), r0 * S, (r0 - 1.0f) * S, 1.05f * S, 8, THATCH[k], .2f + k * .2f, THATCH[k] * .8f); }   // the thatch in three courses, faceted like bundles of straw
              P.cone(b + V(0, 4.6f * S, 0), .35f * S, 0, .7f * S, 5, V(.55f, .4f, .2f));
              vec3 d0 = b + V(-.45f * S, 0, 1.68f * S), d1 = b + V(.45f * S, 0, 1.68f * S); P.quad4(d0, d1, d1 + V(0, 1.4f * S, 0), d0 + V(0, 1.4f * S, 0), V(.12f, .07f, .04f), V(0, 0, 1)); }   // the doorway, facing you
            // a tiki totem (goochie): three carved heads stacked up, painted, with a crest of feathers and little wings,
            // all looking out toward you
            { vec3 b = islSpot(I, TIKI_DEG, TIKI_U) + V(0, -.3f, 0); keep.push_back(V(b.x, b.z, 6)); const float S = 1.6f;
              auto box = [&](vec3 c, vec3 h, vec3 col) { vec3 p[8]; for (int i = 0; i < 8; i++) p[i] = c + V(i & 1 ? h.x : -h.x, i & 2 ? h.y : -h.y, i & 4 ? h.z : -h.z);
                  P.quad4(p[0], p[1], p[3], p[2], col, V(0, 0, -1)); P.quad4(p[4], p[5], p[7], p[6], col, V(0, 0, 1)); P.quad4(p[2], p[3], p[7], p[6], col, V(0, 1, 0)); P.quad4(p[0], p[2], p[6], p[4], col, V(-1, 0, 0)); P.quad4(p[1], p[3], p[7], p[5], col, V(1, 0, 0)); };
              static const vec3 WOOD[3] = { { .48f, .28f, .14f }, { .62f, .38f, .18f }, { .40f, .23f, .12f } };
              static const vec3 PAINT[3] = { { .95f, .30f, .20f }, { .20f, .70f, .75f }, { 1, .75f, .20f } };
              box(b + V(0, .4f * S, 0), V(1.5f, .4f, 1.5f) * S, V(.35f, .33f, .3f));   // a stone plinth
              for (int k = 0; k < 3; k++) {   // each head: a block, a heavy brow, big eyes, a wide mouth with teeth, painted cheeks
                  float y0 = (.8f + k * 2.3f) * S, hw = (1.15f - k * .08f) * S, hd = .95f * S; vec3 c = b + V(0, y0 + 1.1f * S, 0), fz = V(0, 0, hd);
                  box(c, V(hw, 1.1f * S, hd), WOOD[k]);
                  box(c + V(0, .55f * S, 0) + fz + V(0, 0, .12f * S), V(hw * .95f, .16f * S, .14f * S), WOOD[k] * .7f);   // brow
                  for (int e = -1; e <= 1; e += 2) { vec3 ec = c + V(e * .45f * S, .2f * S, 0) + fz + V(0, 0, .06f * S);
                      box(ec, V(.3f, .24f, .06f) * S, V(1, .97f, .9f)); box(ec + V(0, -.02f * S, .06f * S), V(.13f, .13f, .03f) * S, V(.08f, .05f, .04f));
                      box(c + V(e * .82f * S, -.3f * S, 0) + fz + V(0, 0, .03f * S), V(.16f, .16f, .04f) * S, PAINT[k]); }
                  box(c + V(0, -.12f * S, 0) + fz + V(0, 0, .2f * S), V(.17f, .3f, .2f) * S, WOOD[k] * .85f);   // nose
                  vec3 mc = c + V(0, -.62f * S, 0) + fz + V(0, 0, .05f * S);
                  box(mc, V(.62f, .22f, .06f) * S, k == 1 ? V(.12f, .04f, .03f) : V(.55f, .1f, .08f));   // mouth
                  for (int tt = -2; tt <= 2; tt++) box(mc + V(tt * .22f * S, .1f * S, .05f * S), V(.08f, .07f, .02f) * S, V(1, .97f, .9f));   // teeth
                  box(c + V(0, -1.0f * S, 0), V(hw + .06f * S, .08f * S, hd + .06f * S), PAINT[(k + 1) % 3]);   // a painted band under the chin
              }
              vec3 top = b + V(0, (.8f + 3 * 2.3f) * S, 0);
              for (int e = -1; e <= 1; e += 2)   // little wings on the middle head
                  P.tri3(b + V(e * 1.05f * S, 3.3f * S, 0), b + V(e * 2.6f * S, 4.7f * S, 0), b + V(e * 1.05f * S, 4.5f * S, 0), PAINT[1], V(0, 0, 1));
              for (int f = 0; f < 7; f++) { float a = (f - 3) * .32f; vec3 d = V(sinf(a), cosf(a), 0);   // the feather crest
                  vec3 r0 = top + V(d.x * .3f, 0, 0) * S, tip = top + d * (2.2f - fabsf(f - 3.0f) * .25f) * S, sd = V(d.y, -d.x, 0) * .3f * S;
                  P.tri3(r0 - sd * .5f, tip, r0 + sd * .5f, PAINT[f % 3], V(0, 0, 1)); P.tri3(r0 - sd * .5f + sd, tip + V(0, 0, -.05f), r0 + sd * .5f, PAINT[(f + 1) % 3] * .8f, V(0, 0, -1)); }
              for (int k = 0; k < 2; k++) { float fl = .7f + .3f * sinf(t * 9 + k * 2); vec3 tp = b + V((k ? 1.9f : -1.9f) * S, 0, 1.3f * S);   // two torches either side, flickering
                  P.cone(tp, .14f * S, .12f * S, 2.6f * S, 5, V(.4f, .25f, .12f)); P.cone(tp + V(0, 2.6f * S, 0), .3f * S, 0, .7f * fl * S, 5, V(1, .6f, .15f), t * 3, V(-1, 0, 0));
                  sprite(g, cam.W(tp + V(0, 3.0f * S, 0)), (1.3f + .3f * fl) * S, G_SOFT, V(1, .55f, .15f), .7f); }
            }
            // goochie: an old stepped temple in the jungle: four mossy stone tiers, a stair up the front (facing you), a shrine
            // on top with a dark doorway and a carved roof, torches burning either side of the door, and vines down its sides
            { vec3 b = islSpot(I, TEMPLE_DEG, TEMPLE_U) + V(0, -.6f, 0); keep.push_back(V(b.x, b.z, 10)); const float S = 1.25f;
              auto box = [&](vec3 c, vec3 h, vec3 col) { vec3 p[8]; for (int i = 0; i < 8; i++) p[i] = c + V(i & 1 ? h.x : -h.x, i & 2 ? h.y : -h.y, i & 4 ? h.z : -h.z);
                  P.quad4(p[0], p[1], p[3], p[2], col, V(0, 0, -1)); P.quad4(p[4], p[5], p[7], p[6], col, V(0, 0, 1)); P.quad4(p[2], p[3], p[7], p[6], col, V(0, 1, 0)); P.quad4(p[0], p[2], p[6], p[4], col, V(-1, 0, 0)); P.quad4(p[1], p[3], p[7], p[5], col, V(1, 0, 0)); };
              static const vec3 ST[2] = { { .62f, .60f, .52f }, { .54f, .54f, .46f } }; const vec3 MOSS = V(.30f, .50f, .24f);
              const int NT = 4; float y = 0;
              for (int k = 0; k < NT; k++) { float hw = (4.6f - k * 1.0f) * S, th = 1.25f * S;
                  box(b + V(0, y + th * .5f, 0), V(hw, th * .5f, hw), ST[k & 1]);
                  box(b + V(0, y + th + .02f, 0), V(hw - .05f, .06f, hw - .05f), mix(ST[k & 1], MOSS, .55f));   // moss on each ledge
                  y += th; }
              float sw = 1.1f * S;   // the stair: blocks stepping up the front face
              for (int k = 0; k < NT * 3; k++) { float sy = (k + .5f) * 1.25f * S / 3, sz = (4.6f * S) - k * (1.0f * S / 3) + .25f * S;
                  box(b + V(0, sy, sz - .3f * S), V(sw, 1.25f * S / 6, .35f * S), k & 1 ? V(.70f, .68f, .60f) : V(.64f, .62f, .55f)); }
              vec3 top = b + V(0, y, 0);   // the shrine
              box(top + V(0, 1.1f * S, 0), V(1.35f * S, 1.1f * S, 1.35f * S), V(.58f, .56f, .48f));
              box(top + V(0, .85f * S, 1.37f * S), V(.45f * S, .8f * S, .04f * S), V(.06f, .05f, .04f));   // the doorway
              box(top + V(0, 2.35f * S, 0), V(1.6f * S, .18f * S, 1.6f * S), V(.48f, .47f, .40f));
              P.cone0(top + V(0, 2.5f * S, 0), 1.9f * S, .5f * S, 1.3f * S, 4, V(.52f, .50f, .43f), PI / 4, MOSS);   // the carved roof
              for (int e = -1; e <= 1; e += 2) { float fl = .7f + .3f * sinf(t * 8 + e * 1.3f); vec3 tp = top + V(e * .95f * S, 0, 1.55f * S);
                  P.cone(tp, .1f * S, .08f * S, 1.4f * S, 5, V(.4f, .25f, .12f)); P.cone(tp + V(0, 1.4f * S, 0), .22f * S, 0, .55f * fl * S, 5, V(1, .6f, .15f), t * 3, V(-1, 0, 0));
                  sprite(g, cam.W(tp + V(0, 1.75f * S, 0)), (1.0f + .25f * fl) * S, G_SOFT, V(1, .55f, .15f), .7f); }
              for (int v = 0; v < 6; v++) { float vx = (v < 3 ? -1.0f : 1.0f) * (4.6f * S + .03f), vz = ((v % 3) - 1) * 2.2f * S, vt = (3.2f + (v % 2) * 1.2f) * S;   // vines hanging down the sides
                  box(b + V(vx, y - vt * .5f, vz), V(.06f * S, vt * .5f, .16f * S), V(.20f, .42f, .16f)); }
            }
        } else if (I.biome == B_DESERT) {
            vec3 big = spot(-62, .55f), small = spot(-40, .82f); keep.push_back(V(big.x, big.z, 11)); keep.push_back(V(small.x, small.z, 6));
            auto pyramid = [&](vec3 b, float hw, float h) {   // sharp-edged sandstone (flat faces: smoothed it'd melt into a cone), a gold capstone
                P.cone0(b + V(0, -.4f, 0), hw * 1.414f, 0, h, 4, V(.96f, .80f, .48f), PI / 4, V(-1, 0, 0));
                P.cone0(b + V(0, h * .86f - .4f, 0), hw * .14f * 1.414f, 0, h * .14f + .02f, 4, V(1, .82f, .3f), PI / 4, V(-1, 0, 0)); };
            pyramid(big, 8.5f, 11); pyramid(small, 4, 5.5f);
            auto onIsl = [&](float x, float z) { float a; float u = islU(I, x, z, &a); if (u > .8f) { float k = .8f / u; x = I.x + (x - I.x) * k; z = I.z + (z - I.z) * k; } return V(x, islH(I, x, z), z); };
            vec3 ch = onIsl(I.x + 24, I.z + 16), sk = onIsl(I.x + 17, I.z + 23); keep.push_back(V(ch.x, ch.z, 5)); keep.push_back(V(sk.x, sk.z, 6));
            { vec3 b = ch + V(0, -.1f, 0); const float S = 2.0f; vec3 wood = V(.55f, .32f, .15f), gold = V(1, .8f, .25f);   // the treasure chest: a box, a rounded lid, gold bands
              auto boxF = [&](vec3 c, vec3 h, vec3 col) { vec3 p[8]; for (int i = 0; i < 8; i++) p[i] = c + V(i & 1 ? h.x : -h.x, i & 2 ? h.y : -h.y, i & 4 ? h.z : -h.z);
                  P.quad4(p[0], p[1], p[3], p[2], col, V(0, 0, -1)); P.quad4(p[4], p[5], p[7], p[6], col, V(0, 0, 1)); P.quad4(p[0], p[1], p[5], p[4], col, V(0, -1, 0)); P.quad4(p[2], p[3], p[7], p[6], col, V(0, 1, 0)); P.quad4(p[0], p[2], p[6], p[4], col, V(-1, 0, 0)); P.quad4(p[1], p[3], p[7], p[5], col, V(1, 0, 0)); };
              boxF(b + V(0, .45f * S, 0), V(.9f, .45f, .6f) * S, wood); boxF(b + V(0, 1.05f * S, 0), V(.92f, .18f, .62f) * S, V(.62f, .38f, .18f));
              for (int k = -1; k <= 1; k += 2) boxF(b + V(k * .55f * S, .62f * S, 0), V(.09f, .64f, .63f) * S, gold);
              boxF(b + V(0, .75f * S, .62f * S), V(.16f, .16f, .04f) * S, gold);
              float tw = powf(fmaxf(0.0f, sinf(t * 2.2f)), 8.0f); sprite(g, cam.W(b + V(.4f * S, 1.3f * S, .5f * S)), .6f + 1.4f * tw, G_SOFT, V(1, .9f, .5f), .3f + .6f * tw); }
            { vec3 b = sk + V(0, .15f, 0); vec3 bone = V(1, .97f, .9f); const float S = 1.7f;   // a skeleton lying in the sand: skull, spine, ribs, arms and legs
              auto bn = [&](float x0, float z0, float x1, float z1, float wd) { x0 *= S; z0 *= S; x1 *= S; z1 *= S; wd *= S * 1.6f; vec3 a = b + V(x0, 0, z0), c = b + V(x1, 0, z1); vec3 d = norm(c - a), sd = V(-d.z, 0, d.x) * wd; P.quad4(a + sd, c + sd, c - sd, a - sd, bone, V(0, 1, 0)); P.blob(a, wd * 1.4f, bone, 7); P.blob(c, wd * 1.4f, bone, 9); };
              P.blob(b + V(-2.6f, .45f, 0) * S, .8f * S, bone, 3); P.blob(b + V(-2.45f, .75f, .32f) * S, .24f * S, V(.12f, .08f, .06f), 5); P.blob(b + V(-2.45f, .75f, -.32f) * S, .24f * S, V(.12f, .08f, .06f), 6);
              bn(-1.9f, 0, 1.2f, 0, .12f);
              for (int k = 0; k < 4; k++) { float x = -1.3f + k * .55f, l = 1.1f - k * .12f; bn(x, 0, x + .25f, l, .09f); bn(x, 0, x + .25f, -l, .09f); }
              bn(-1.4f, .4f, -.3f, 1.8f, .09f); bn(-.3f, 1.8f, .6f, 2.4f, .08f); bn(-1.4f, -.4f, -.6f, -1.9f, .09f); bn(-.6f, -1.9f, .5f, -2.1f, .08f);
              bn(1.2f, .45f, 1.2f, -.45f, .14f); bn(1.2f, .35f, 2.9f, .9f, .1f); bn(2.9f, .9f, 4.4f, .8f, .09f); bn(1.2f, -.35f, 2.8f, -1.0f, .1f); bn(2.8f, -1.0f, 4.3f, -1.4f, .09f); }
            for (int k = 0; k < 4; k++) {   // vultures, gliding in circles high over the island, flapping now and then
                float ang = t * (.35f + k * .04f) + k * PI / 2, rad = 11 + k * 3.5f; vec3 c0 = V(I.x + 4, 21 + k * 1.6f + sinf(t * .7f + k) * 1.2f, I.z - 2);
                vec3 p = c0 + V(cosf(ang) * rad, 0, sinf(ang) * rad), fw = V(-sinf(ang), 0, cosf(ang)), sd = V(cosf(ang), 0, sinf(ang)), up = norm(V(0, 1, 0) + sd * .35f);   // banking into the turn
                float flap = sinf(t * 7 + k) * smooth(.6f, .9f, sinf(t * .9f + k * 1.7f)); const float S = 1.3f; vec3 dark = V(.16f, .12f, .11f);
                P.blob(p, .55f * S, dark, 11 + k); P.blob(p + fw * .75f * S + up * .1f, .26f * S, V(.85f, .55f, .5f), 21 + k);   // body, bald pink head
                for (int sg = -1; sg <= 1; sg += 2) { vec3 tip = p + sd * (sg * 2.9f * S) + up * (flap * 1.3f + .35f) * S - fw * .3f * S, root0 = p + fw * .35f * S, root1 = p - fw * .45f * S;
                    P.tri3(root0, tip, root1, dark, up); P.tri3(tip, tip - fw * .5f * S + sd * (sg * .1f), root1, V(.1f, .08f, .07f), up); }   // ragged tips
                P.tri3(p - fw * .4f * S, p - fw * 1.3f * S + sd * .45f * S, p - fw * 1.3f * S - sd * .45f * S, dark, up);   // the tail
            }
        } else if (I.biome == B_CITY) {   // the big city: a tall tower in the middle, its beacon blinking
            vec3 b = V(I.x, islH(I, I.x, I.z) - .2f, I.z); keep.push_back(V(b.x, b.z, 7));
            vec3 glass = V(.38f, .55f, .72f), trim = V(.82f, .84f, .88f);
            P.cone0(b, 4.2f * 1.414f, 4.2f * 1.414f, 3, 4, trim, PI / 4, trim);   // the plinth
            float y = 3; const float HW[4] = { 3.2f, 2.6f, 2.0f, 1.3f }, HH[4] = { 5, 4, 3, 2 };
            for (int k = 0; k < 4; k++) { P.cone0(b + V(0, y, 0), HW[k] * 1.414f, HW[k] * 1.414f, HH[k], 4, k & 1 ? glass * .85f : glass, PI / 4, trim);
                for (int r = 0; r < (int)HH[k] - 1; r++) for (int c = -1; c <= 1; c++) {   // rows of lit windows on the faces you can see
                    vec3 wc = b + V(c * HW[k] * .55f, y + 1 + r, HW[k] + .03f); bool on = hashf(k * 31 + r, c + 7, 5) > .3f; vec3 wcol = on ? V(1, .85f, .45f) : V(.15f, .2f, .3f);
                    P.quad4(wc + V(-.3f, -.25f, 0), wc + V(.3f, -.25f, 0), wc + V(.3f, .25f, 0), wc + V(-.3f, .25f, 0), wcol, V(0, 0, 1)); }
                y += HH[k]; }
            P.cone(b + V(0, y, 0), .25f, .08f, 3.5f, 5, trim);   // the spire
            float blink = sinf(t * 4) > .2f ? 1.0f : 0.15f; sprite(g, cam.W(b + V(0, y + 3.7f, 0)), 1.6f * blink + .3f, G_SOFT, V(1, .2f, .15f), .9f * blink);
            Light L; L.pos = cam.W(b + V(0, y + 4, 0)); L.radius = 18; L.col = V(1, .3f, .2f) * blink; F.lights.push_back(L);
        } else if (I.biome == B_CLOUD) {   // a cloud castle in the middle, a rainbow arching behind it
            vec3 b = V(I.x, islH(I, I.x, I.z) - .3f, I.z); keep.push_back(V(b.x, b.z, 8));
            vec3 wall = V(.96f, .94f, 1), roof = V(.62f, .55f, .95f), gold = V(1, .8f, .3f);
            P.cone(b, 4.2f, 4.0f, 5, 10, wall, 0, V(.9f, .88f, .98f));   // the keep
            for (int k = 0; k < 4; k++) { float a = k * PI / 2 + PI / 4; vec3 tb = b + V(cosf(a) * 4.6f, 0, sinf(a) * 4.6f);   // four round towers with pointed roofs
                P.cone(tb, 1.3f, 1.2f, 7.5f, 8, wall); P.cone(tb + V(0, 7.5f, 0), 1.7f, 0, 3.2f, 8, roof); P.tri3(tb + V(0, 10.6f, 0), tb + V(1.3f, 10.2f, 0), tb + V(0, 9.8f, 0), gold, V(0, 0, 1)); P.cone(tb + V(0, 10.6f, 0), .06f, .06f, 1.2f, 3, gold); }
            P.cone(b + V(0, 5, 0), 2.6f, 2.4f, 4, 10, wall); P.cone(b + V(0, 9, 0), 3.1f, 0, 4.5f, 10, roof);
            vec3 d0 = b + V(-.8f, 0, 4.05f), d1 = b + V(.8f, 0, 4.05f); P.quad4(d0, d1, d1 + V(0, 2.4f, 0), d0 + V(0, 2.4f, 0), gold * .8f, V(0, 0, 1));   // the golden gate
            for (int k = 0; k < 6; k++) { float a = k * PI / 3; P.ball(b + V(cosf(a) * 6.5f, .6f, sinf(a) * 6.5f + 1), 2.2f, V(1, .99f, 1)); }   // cloud puffs round its foot
            static const vec3 RB[6] = { { 1, .25f, .25f }, { 1, .6f, .2f }, { 1, .95f, .3f }, { .35f, .9f, .35f }, { .3f, .6f, 1 }, { .65f, .35f, .95f } };
            vec3 rc = b + V(0, -2, -9); const int SEG = 24;   // the rainbow: six bands on a half circle
            for (int band = 0; band < 6; band++) { float r0 = 17 - band * 1.0f, r1 = r0 - 1.0f;
                for (int i = 0; i < SEG; i++) { float a0 = PI * i / SEG, a1 = PI * (i + 1) / SEG;
                    vec3 p0 = rc + V(cosf(a0) * r0, sinf(a0) * r0, 0), p1 = rc + V(cosf(a1) * r0, sinf(a1) * r0, 0), q0 = rc + V(cosf(a0) * r1, sinf(a0) * r1, 0), q1 = rc + V(cosf(a1) * r1, sinf(a1) * r1, 0);
                    P.tri3(p0, p1, q1, RB[band], V(0, 0, 1), M_EMIT); P.tri3(p0, q1, q0, RB[band], V(0, 0, 1), M_EMIT); } }
            P.ball(rc + V(16, 1.5f, 0), 3.2f, V(1, .99f, 1)); P.ball(rc + V(-16, 1.5f, 0), 3.2f, V(1, .99f, 1));   // a cloud at each foot of it
        } else if (I.biome == B_SPACE) {   // a rocket on its launch pad in the middle, a ringed planet hanging in the sky
            vec3 b = V(I.x, islH(I, I.x, I.z) - .2f, I.z); keep.push_back(V(b.x, b.z, 8));
            P.cone0(b, 5.5f, 5.5f, .8f, 8, V(.45f, .45f, .5f), PI / 8, V(.62f, .62f, .66f));   // the pad
            for (int k = 0; k < 8; k++) { float a = k * PI / 4; sprite(g, cam.W(b + V(cosf(a) * 5, 1.0f, sinf(a) * 5)), .7f, G_SOFT, (k + (int)(t * 4)) % 2 ? V(1, .3f, .2f) : V(1, .9f, .4f), .8f); }   // chasing pad lights
            vec3 rb = b + V(0, .8f, 0); vec3 white = V(.95f, .95f, .97f), red = V(.95f, .25f, .2f);
            P.cone(rb + V(0, 1.6f, 0), 1.25f, 1.25f, 8, 10, white); P.cone(rb + V(0, 9.6f, 0), 1.25f, .9f, 1.6f, 10, white);
            P.cone(rb + V(0, 11.2f, 0), .9f, 0, 3.2f, 10, red);   // the nose cone
            P.cone(rb + V(0, 6.5f, 0), 1.28f, 1.28f, .5f, 10, red);   // a red band
            { vec3 wc = rb + V(0, 8.2f, 1.2f); P.ball(wc, .55f, V(.3f, .7f, 1)); }   // a porthole
            for (int k = 0; k < 4; k++) { float a = k * PI / 2 + PI / 4; vec3 o = V(cosf(a), 0, sinf(a));   // fins
                P.tri3(rb + V(0, 1.6f, 0) + o * 1.2f, rb + o * 2.7f, rb + V(0, 4.2f, 0) + o * 1.2f, red, V(-o.z, 0, o.x)); P.tri3(rb + V(0, 1.6f, 0) + o * 1.2f, rb + V(0, 4.2f, 0) + o * 1.2f, rb + o * 2.7f, red, V(o.z, 0, -o.x)); }
            P.cone(rb + V(0, .9f, 0), .7f, 1.0f, .7f, 8, V(.3f, .3f, .34f));   // the engine bell
            float fl = .7f + .3f * sinf(t * 23); sprite(g, cam.W(rb + V(0, .6f, 0)), 2.0f * fl, G_SOFT, V(1, .6f, .2f), .5f * fl);   // the engines idling
            for (int k = 0; k < 2; k++) P.cone(b + V(k ? 4.2f : -4.2f, .8f, -1), .2f, .2f, 12, 4, V(.55f, .55f, .6f), PI / 4);   // gantry poles
            vec3 pc = V(I.x + 22, SPACE_LIFT + 16, I.z - 40); P.ball(pc, 8, V(.95f, .62f, .35f)); P.ball(pc + V(-2.5f, 3, 6.5f), 1.6f, V(.85f, .5f, .3f));   // the ringed planet
            for (int i = 0; i < 40; i++) { float a0 = i * 2 * PI / 40, a1 = (i + 1) * 2 * PI / 40; vec3 ax = norm(V(1, .25f, 0)), az = norm(V(-.1f, .35f, 1));
                vec3 o0 = (ax * cosf(a0) + az * sinf(a0)), o1 = (ax * cosf(a1) + az * sinf(a1)); vec3 rcol = i & 1 ? V(.95f, .85f, .6f) : V(.85f, .72f, .5f);
                P.tri3(pc + o0 * 11, pc + o1 * 11, pc + o1 * 15, rcol, V(0, 1, 0)); P.tri3(pc + o0 * 11, pc + o1 * 15, pc + o0 * 15, rcol, V(0, 1, 0)); }
            for (int k = 0; k < 30; k++) { u32 ss = 7000 + k * 13; vec3 sp = V(I.x - 60 + rnd01(ss) * 120, SPACE_LIFT + 2 + rnd01(ss) * 16, I.z - 70 + rnd01(ss) * 50);   // stars twinkling over it
                sprite(g, cam.W(sp), .5f + .4f * rnd01(ss), G_SOFT, V(1, 1, .9f), .45f + .4f * sinf(t * (2 + k % 3) + k)); }
            for (int k = 0; k < 3; k++) { float a = t * .5f + k * 2.1f; vec3 sat = V(I.x + cosf(a) * 26, SPACE_LIFT + 5 + k * 2, I.z + sinf(a) * 14);   // little satellites going round
                P.cone0(sat, .7f, .7f, .7f, 4, V(.8f, .8f, .85f), a, V(.9f, .9f, .9f)); vec3 pd = V(-sinf(a), 0, cosf(a));
                P.quad4(sat + pd * .7f + V(0, .5f, 0) + V(cosf(a), 0, sinf(a)) * .1f, sat + pd * 3 + V(0, .5f, 0), sat + pd * 3 + V(0, .2f, 0), sat + pd * .7f + V(0, .2f, 0), V(.2f, .3f, .8f), V(0, 1, 0));
                P.quad4(sat - pd * .7f + V(0, .5f, 0), sat - pd * 3 + V(0, .5f, 0), sat - pd * 3 + V(0, .2f, 0), sat - pd * .7f + V(0, .2f, 0), V(.2f, .3f, .8f), V(0, 1, 0)); }
        }
        auto grassy = [&](float px, float pz) { return islGrassy(I, px, pz); };
        // scenery, scattered the same every time, kept off the nodes, the paths and the landmarks
        u32 s = I.seed * 977u + 3; int NP = (int)(I.r * (I.biome == B_CITY ? 3.0f : 1.1f)); std::vector<vec3> placed;
        for (int k = 0; k < NP; k++) {
            float a = rnd01(s) * 2 * PI, u = .12f + rnd01(s) * .74f, rr = I.r * islEdge(I, a) * u; float px = I.x + cosf(a) * rr, pz = I.z + sinf(a) * rr; u32 ps = rnd32(s);
            if (I.biome == B_CITY) { bool crowd = false; for (const vec3& q : placed) if ((q.x - px) * (q.x - px) + (q.z - pz) * (q.z - pz) < 30) crowd = true; if (crowd) continue; }   // buildings don't overlap
            bool clear = true; for (const WNode& n : w.nodes) if ((n.x - px) * (n.x - px) + (n.z - pz) * (n.z - pz) < 110) clear = false;
            for (const vec3& kp : keep) if ((kp.x - px) * (kp.x - px) + (kp.y - pz) * (kp.y - pz) < kp.z * kp.z) clear = false;
            if (clear) for (const WPath& pa : w.paths) for (int j = 1; j < 16 && clear; j++) { vec3 q = pathPt(w, pa.a, pa.b, j / 16.0f); if ((q.x - px) * (q.x - px) + (q.z - pz) * (q.z - pz) < 20) clear = false; }
            if (!clear) continue;
            vec3 b = V(px, islProfile(I, u, a) - .2f, pz); float sc = 1.3f + (ps % 100) / 120.0f;
            switch (I.biome) {
            case B_JUNGLE:
                if (!grassy(px, pz) || ps % 3) break;   // a bush now and then: the palms are the map's own (w.palms)
                { bool byPalm = false; for (const WPalm& pm : w.palms) if ((pm.x - px) * (pm.x - px) + (pm.z - pz) * (pm.z - pz) < 16) byPalm = true; if (byPalm) break; }   // never over a trunk
                P.blob(b + V(0, .8f, 0), 1.4f * sc, V(.18f, .46f, .2f), ps);
                break;
            case B_DESERT:
                if (ps % 3 == 0) { P.blob(b + V(0, .5f, 0), 1.3f * sc, V(.78f, .48f, .3f), ps); break; }   // a red rock
                { vec3 gr = V(.30f, .58f, .30f); P.cone(b, .45f * sc, .4f * sc, 3.2f * sc, 6, gr, 0, V(.4f, .7f, .35f));   // a cactus with two arms
                  for (int sd = -1; sd <= 1; sd += 2) { vec3 ab = b + V(sd * .5f * sc, (1.2f + (sd > 0 ? .5f : 0)) * sc, 0); P.cone(ab, .28f * sc, .26f * sc, .25f * sc, 5, gr); P.cone(ab + V(sd * .5f * sc, 0, 0), .26f * sc, .24f * sc, 1.1f * sc, 5, gr, 0, V(.4f, .7f, .35f)); } }
                break;
            case B_SNOW:
                if (ps % 4 == 0) { P.blob(b + V(0, .5f, 0), 1.4f * sc, V(.6f, .66f, .74f), ps); break; }
                { P.cone(b, .3f * sc, .25f * sc, .8f * sc, 5, V(.4f, .28f, .2f));   // a snowy pine: three tiers, the top of each white
                  for (int j = 0; j < 3; j++) { float r0 = (2.0f - j * .5f) * sc; vec3 tb = b + V(0, (.7f + j * 1.1f) * sc, 0); P.cone(tb, r0, 0, 1.9f * sc, 7, j == 2 ? V(.9f, .95f, 1) : V(.16f, .38f, .32f), j * .4f); } }
                break;
            case B_CITY: {   // skyscrapers, taller toward the middle, their windows lit; a little park tree now and then
                placed.push_back(V(px, 0, pz));
                if (ps % 7 == 0) { P.cone(b, .2f, .2f, 1.4f, 4, V(.45f, .3f, .18f)); P.ball(b + V(0, 2.1f, 0), 1.1f, V(.3f, .62f, .3f)); break; }
                static const vec3 BC[4] = { { .62f, .64f, .70f }, { .40f, .52f, .68f }, { .72f, .52f, .42f }, { .85f, .82f, .74f } };
                float hw = 1.3f + (ps % 5) * .2f, bh = (2.5f + (1 - u) * 7) * (.6f + (ps >> 4) % 10 * .07f); vec3 col = BC[(ps >> 8) % 4];
                b.y = islH(I, px, pz) - .2f;
                P.cone0(b, hw * 1.414f, hw * 1.414f, bh, 4, col, PI / 4, col * .8f);
                int rows = (int)(bh / 1.3f);
                for (int r = 0; r < rows; r++) for (int c = 0; c < 2; c++) {   // windows on the front and the sides
                    bool on = hashf((int)ps + r, c, 11) > .35f; vec3 wcol = on ? V(1, .85f, .45f) : V(.12f, .16f, .25f); float wy = b.y + .8f + r * 1.3f, wx = (c ? .45f : -.45f) * hw;
                    vec3 fc2 = V(px + wx, wy, pz + hw + .03f); P.quad4(fc2 + V(-.25f, -.3f, 0), fc2 + V(.25f, -.3f, 0), fc2 + V(.25f, .3f, 0), fc2 + V(-.25f, .3f, 0), wcol, V(0, 0, 1));
                    for (int sd2 = -1; sd2 <= 1; sd2 += 2) { vec3 sc2 = V(px + sd2 * (hw + .03f), wy, pz + wx); P.quad4(sc2 + V(0, -.3f, -.25f), sc2 + V(0, -.3f, .25f), sc2 + V(0, .3f, .25f), sc2 + V(0, .3f, -.25f), wcol, V((float)sd2, 0, 0)); } }
                if (ps % 3 == 0) P.cone(b + V(0, bh, 0), .08f, .08f, 2.5f, 3, V(.7f, .7f, .75f));   // an aerial
                else if (ps % 3 == 1) P.cone(b + V(hw * .3f, bh, -hw * .3f), .5f, .5f, .9f, 6, V(.5f, .4f, .32f));   // a water tank
                break; }
            case B_CLOUD:   // puffs of cloud, and a golden star spinning now and then
                if (ps % 5 == 0) { vec3 sp = b + V(0, 3.5f + .4f * sinf(t * 2 + k), 0); float r0 = .9f, ri = .4f; float sa = t * 1.5f + k;
                    for (int i = 0; i < 5; i++) { float a0 = sa + i * 2 * PI / 5, a1 = a0 + PI / 5, a2 = a0 - PI / 5; vec3 tip = sp + V(cosf(a0) * r0, sinf(a0) * r0, 0) * 1.0f;
                        P.tri3(sp, sp + V(cosf(a2) * ri, sinf(a2) * ri, 0), tip, V(1, .85f, .3f), V(0, 0, 1), M_EMIT); P.tri3(sp, tip, sp + V(cosf(a1) * ri, sinf(a1) * ri, 0), V(1, .85f, .3f), V(0, 0, 1), M_EMIT); }
                    sprite(g, cam.W(sp), 1.6f, G_SOFT, V(1, .85f, .4f), .4f); break; }
                for (int j = 0; j < 4; j++) { float aa = j * 1.7f + ps; P.ball(b + V(cosf(aa) * 1.3f * sc, .8f + (j == 0 ? .8f : 0), sinf(aa) * .9f * sc), (1.0f + (j == 0 ? .5f : 0)) * sc, j == 3 ? V(.92f, .9f, .98f) : V(1, .99f, 1)); }
                break;
            case B_SPACE:   // glowing crystals and moon boulders
                if (ps % 3 == 0) { P.blob(b + V(0, .5f, 0), 1.2f * sc, V(.5f, .48f, .56f), ps); break; }
                { vec3 cc = ps % 2 ? V(.4f, 1, .95f) : V(1, .45f, .95f);
                  for (int j = 0; j < 3; j++) { float aa = j * 2.1f + ps; vec3 cb = b + V(cosf(aa) * .6f, 0, sinf(aa) * .6f); P.cone0(cb, .45f * sc, 0, (1.6f + j * .6f) * sc, 5, cc * (.8f + j * .1f), aa, cc); }
                  sprite(g, cam.W(b + V(0, 1.5f * sc, 0)), 2.2f * sc, G_SOFT, cc, .35f + .15f * sinf(t * 2 + k)); }
                break;
            default: break;
            }
        }
    }
    // the palms (goochie: every palm has a trunk; move and rotate them in the editor)
    int monkeyPalm = -1; { float best = 1e9f;   // the jungle palm nearest the island's right flank (in plain view) gets the monkey
        for (const WIsland& I : w.isl) if (I.biome == B_JUNGLE) for (size_t k = 0; k < w.palms.size(); k++) { const WPalm& p = w.palms[k];
            float dx = p.x - (I.x + I.r * .5f), dz = p.z - (I.z + I.r * .05f), d = dx * dx + dz * dz; if (d < best) { best = d; monkeyPalm = (int)k; } } }
    for (size_t k = 0; k < w.palms.size(); k++) { const WPalm& p = w.palms[k]; if (fabsf(p.x - fc.x) > 220) continue;
        vec3 pb = V(p.x, groundH(w, p.x, p.z) - .25f, p.z); drawPalm(P, pb, p);
        if ((int)k == monkeyPalm) {   // goochie: just the one monkey on the map, hanging off a frond tip by one arm, swinging (the rest are enemies in the jungle levels)
            vec3 top = palmTrunk(pb, p, PALM_SEGS); float a = .9f + (p.seed % 3) * .5f; vec3 d = norm(V(cosf(a), 0, sinf(a)));   // toward the viewer, so the crown doesn't hide it
            vec3 hang = top + (d * 3.1f - V(0, .7f, 0)) * p.sc; float sw = sinf(t * 2.2f + p.seed) * .5f, sc = 1.15f * p.sc;
            vec3 sh = hang + V(d.x * sw * .5f, -1.0f, d.z * sw * .5f) * sc, body = sh + V(-d.x * .2f, -.55f, -d.z * .2f) * sc;
            for (int j = 0; j <= 3; j++) P.ball(hang + (sh - hang) * (j / 3.0f), .13f * sc, V(.40f, .24f, .13f));   // the arm up to the frond
            vec3 br = V(.55f, .35f, .20f), tn = V(.95f, .78f, .58f);
            P.ball(body, .55f * sc, br); P.ball(body + V(0, -.05f, 0) + V(0, 0, .35f) * sc, .33f * sc, tn);
            vec3 hd = body + V(0, .75f, .05f) * sc; P.ball(hd, .42f * sc, br); P.ball(hd + V(0, -.05f, .3f) * sc, .28f * sc, tn);
            for (int s = -1; s <= 1; s += 2) { P.ball(hd + V(s * .42f, .05f, 0) * sc, .16f * sc, tn); P.ball(body + V(s * .3f, -.6f, .1f) * sc, .14f * sc, br);
                P.ball(hd + V(s * .13f, .08f, .38f) * sc, .07f * sc, V(.05f, .03f, .02f)); }
            P.ball(body + V(.55f, .1f, 0) * sc, .12f * sc, br);   // the free arm, waving
            P.ball(body + V(.75f, .35f + .2f * sinf(t * 6 + p.seed), 0) * sc, .11f * sc, br);
            for (int j = 1; j <= 5; j++) { float u = j / 5.0f; P.ball(body + V(sinf(u * 4 + t) * .3f, -.4f - u * .5f + u * u * .9f, -.4f - u * .5f) * sc, .09f * sc, br); }   // the curly tail
        }
        if (md.editor && (int)k == md.selPalm) { for (int j = 0; j < 16; j++) { float a = j * 2 * PI / 16; sprite(g, cam.W(V(p.x + cosf(a) * 2.2f, groundH(w, p.x, p.z) + .5f, p.z + sinf(a) * 2.2f)), .9f, G_SOFT, V(.4f, 1, .8f), .8f); } }
    }
    // a few buoys and rocks out in the sea near the start, and clouds drifting over
    { u32 s = 4242; for (int k = 0; k < 26; k++) { float x = -40 + rnd01(s) * 120, z = -60 + rnd01(s) * 100; u32 ps = rnd32(s); if (fabsf(x - fc.x) > 200) continue;
        bool close_ = false; for (const WNode& n : w.nodes) if ((n.x - x) * (n.x - x) + (n.z - z) * (n.z - z) < 64) close_ = true; if (close_ || islandAt(w, x, z) >= 0) continue;
        if (ps % 3) P.blob(V(x, -.4f, z), 1.2f + (ps % 7) * .25f, V(.42f, .46f, .5f), ps);
        else { float h = seaH(x, z, t); P.cone(V(x, h - .3f, z), .7f, .25f, 2.2f, 6, V(1, .35f, .3f), 0, V(1, .9f, .8f)); sprite(g, cam.W(V(x, h + 2.3f, z)), .9f, G_SOFT, V(1, .5f, .3f), .5f + .4f * sinf(t * 3 + k)); } } }
    for (int k = 0; k < CLOUDS; k++) { u32 s = 900 + k * 17; vec3 cp = cloudPos(k, t); float cx = cp.x, cz = cp.z, y = cp.y; rnd01(s); rnd01(s); rnd01(s); if (fabsf(cx - fc.x) > 220 || cx > SEA_END - 15) continue;   // no weather out in space
        // a bubbly cumulus (goochie): a fat round middle, a ring of smaller puffs round its waist, a couple bulging on top;
        // the underside a touch greyer. Each puff breathes a little
        float L = 1 + rnd01(s) * .6f; vec3 c0 = V(cx, y, cz); size_t cs0 = F.dyn.size();
        struct MarkCloud { std::vector<Vtx>& o; size_t s; ~MarkCloud() { for (size_t i = s; i < o.size(); i++) o[i].pad = -127; } } mark_{ F.dyn, cs0 };   // clouds can be cut by the crab's peephole
        P.ball(c0 + V(0, 1.2f, 0), 4.0f * (1 + .03f * sinf(t * .8f + k)), V(1, .99f, .98f));
        for (int j = 0; j < 8; j++) { float a = j * PI / 4 + k; float rr = 2.4f + rnd01(s) * 1.0f; vec3 p = c0 + V(cosf(a) * 4.6f * L, -.4f + rnd01(s) * .8f, sinf(a) * 2.4f);
            P.ball(p, rr * (1 + .04f * sinf(t * 1.1f + j + k)), j % 3 == 0 ? V(.90f, .89f, .93f) : V(.97f, .96f, .97f)); }
        for (int j = 0; j < 3; j++) P.ball(c0 + V((j - 1) * 3.2f * L, 3.3f + (j == 1 ? .9f : 0), (j - 1) * .6f), 2.5f + (j == 1 ? .7f : 0), V(1, 1, 1)); }

    // the paths: dots between the nodes, dim where they lead somewhere still locked
    for (const WPath& pa : w.paths) {
        if (pa.a >= (int)w.nodes.size() || pa.b >= (int)w.nodes.size()) continue;
        int sa = md.prog ? nodeState(w, *md.prog, pa.a) : 2, sb = md.prog ? nodeState(w, *md.prog, pa.b) : 2;
        bool lit = md.editor || (sa == 2 || sb == 2), done = md.editor || (sa == 2 && sb == 2);
        float L = pathLen(w, pa.a, pa.b); int nd = tmax(2, (int)(L / 2.4f));
        for (int j = 1; j < nd; j++) { float u = j / (float)nd; vec3 p = pathPt(w, pa.a, pa.b, u); if (fabsf(p.x - fc.x) > 200) continue;
            float dn = tmin(len(V(p.x - w.nodes[pa.a].x, 0, p.z - w.nodes[pa.a].z)), len(V(p.x - w.nodes[pa.b].x, 0, p.z - w.nodes[pa.b].z))); if (dn < 3.2f) continue;
            p.y = pathY(w, pa.a, pa.b, u, t) + .12f; float r = .5f;
            if (airPath(w, pa.a, pa.b)) { vec3 col = !lit ? V(.4f, .42f, .55f) : V(1, .95f, .85f); sprite(g, cam.W(p + V(0, sinf(t * 2 + j) * .2f, 0)), .55f, G_SOFT, col, lit ? .8f : .4f); continue; }   // a flight path: glowing motes in the air
            vec3 col = !lit ? V(.3f, .32f, .4f) : done ? V(1, .95f, .8f) : V(1, .7f, .45f);
            P.tri3(p + V(-r, 0, 0), p + V(0, 0, -r), p + V(r, 0, 0), col); P.tri3(p + V(-r, 0, 0), p + V(r, 0, 0), p + V(0, 0, r), col);
            if (md.editor && md.linkFrom < 0 && false) {} }
    }
    // the nodes: hexagon pads. Gold when cleared, coral and pulsing when open, slate when locked; bosses bigger, with spikes
    for (size_t k = 0; k < w.nodes.size(); k++) {
        const WNode& n = w.nodes[k]; if (fabsf(n.x - fc.x) > 210) continue;
        int st = md.prog ? nodeState(w, *md.prog, (int)k) : 1; float h = surfH(w, n.x, n.z, t);
        vec3 col = n.lv == LV_START ? V(.35f, .75f, 1) : st == 2 ? V(1, .8f, .25f) : st == 1 ? V(1, .38f, .3f) : V(.36f, .38f, .46f);
        if (md.editor) col = n.lv == LV_START ? V(.35f, .75f, 1) : n.lv >= 0 ? V(.45f, 1, .6f) : (n.file[0] && lvExists(n.file)) ? V(1, .8f, .25f) : V(.75f, .62f, .85f);
        float r = n.boss ? 3.1f : 2.2f, pulse = st == 1 && !md.editor ? .15f * sinf(t * 5 + k) : 0;
        vec3 b = V(n.x, h - .6f, n.z);
        P.cone(b, r + .5f + pulse, r + pulse, 1.0f, 6, col * .7f, PI / 6, col);
        if (n.boss) for (int j = 0; j < 6; j++) { float a = j * PI / 3; P.cone(b + V(cosf(a) * (r + .1f), 1, sinf(a) * (r + .1f)), .45f, 0, 1.4f, 4, V(.9f, .9f, .85f), a); }
        if (n.lv == LV_START) { vec3 tb = b + V(0, 1, 0); P.cone(tb, .14f, .14f, 3.4f, 4, V(.9f, .9f, .95f)); P.tri3(tb + V(0, 3.3f, 0), tb + V(2.0f, 2.8f, 0), tb + V(0, 2.2f, 0), V(1, .35f, .3f), V(0, 0, 1)); }
        else if (st == 1 && !md.editor) { vec3 tb = b + V(0, 1, 0); float fl = sinf(t * 6 + k) * .3f; P.cone(tb, .1f, .1f, 2.6f, 4, V(.9f, .9f, .95f)); P.tri3(tb + V(0, 2.5f, 0), tb + V(1.5f, 2.1f + fl, 0), tb + V(0, 1.7f, 0), V(1, .9f, .3f), V(0, 0, 1)); }
        if (st == 2 && n.lv != LV_START && !md.editor) sprite(g, cam.W(b + V(0, 1.2f, 0)), r * 1.3f, G_SOFT, V(1, .75f, .3f), .35f);
        if ((int)k == md.hover || (int)k == md.sel) { float s = (int)k == md.sel ? 1.0f : .6f; sprite(g, cam.W(b + V(0, 1.4f, 0)), r * 2.2f, G_SOFT, (int)k == md.linkFrom ? V(.3f, 1, .5f) : V(1, .95f, .6f), .45f * s); }
    }
    if (md.editor && md.selIsl >= 0 && md.selIsl < (int)w.isl.size()) { const WIsland& I = w.isl[md.selIsl]; for (int j = 0; j < 40; j++) { float a = j * 2 * PI / 40; float rr = I.r * islEdge(I, a); sprite(g, cam.W(V(I.x + cosf(a) * rr, 1.2f, I.z + sinf(a) * rr)), 1.1f, G_SOFT, V(.4f, 1, .8f), .7f); } }
}

// ---- the overworld: walking the crab about, entering levels
struct Overworld {
    World w; MapProgress prog; MapCam cam; int at = 0; float t = 0;
    std::vector<int> route; int from = -1; float travel = 0, travelLen = 1; vec3 crab = { 0, 0, 0 }; vec3 face = { 1, 0, 0 };
    float hopT = 0, bannerT = 0; int lastIsl = -2; int newlyOpened = -1; float openT = 0;
    float trU = 0, wingK = 0;   // trU: how far along the current hop; wingK: the crab's wings, 0 tucked away .. 1 out (flying to and round cloud island)
    bool flying() const { return moving() && airPath(w, from, at); }
    bool wantWings() const { return flying() || onCloud(w, crab.x, crab.z); }
    void load() { if (!loadWorld(w)) w = defaultWorld(); loadProgress(prog, (int)w.nodes.size()); at = prog.at >= 0 ? prog.at : w.start; place(); }
    void place() { at = clampi(at, 0, (int)w.nodes.size() - 1); crab = V(w.nodes[at].x, 0, w.nodes[at].z); cam.focus = V(crab.x, tmax(0.0f, surfH(w, crab.x, crab.z, t) - 8) * .9f, crab.z); route.clear(); from = -1; wingK = wantWings() ? 1.0f : 0.0f; }
    bool moving() const { return from >= 0; }
    bool canWalk(int k) const { return nodeState(w, prog, k) > 0; }
    // the shortest way over open nodes to k
    bool routeTo(int k) {
        if (k == at || !canWalk(k)) return false; int N = (int)w.nodes.size(); std::vector<int> prev(N, -1); std::vector<u8> seen(N, 0); std::vector<int> q; q.push_back(at); seen[at] = 1;
        for (size_t i = 0; i < q.size(); i++) { int c = q[i]; if (c == k) break; if (c != at && !g_openAll && nodeState(w, prog, c) < 2) continue;   // you can step onto an open node but not through it
            for (int nb : w.nbrs(c)) if (!seen[nb] && canWalk(nb)) { seen[nb] = 1; prev[nb] = c; q.push_back(nb); } }
        if (!seen[k]) return false; route.clear(); for (int c = k; c != at; c = prev[c]) route.insert(route.begin(), c); step(); return true;
    }
    void step() { if (route.empty()) { from = -1; return; } from = at; at = route.front(); route.erase(route.begin()); travel = 0; trU = 0; travelLen = pathLen(w, from, at); }
    // a pad's direction: the neighbour lying most that way on the screen
    void push(float dx, float dz) {
        if (moving()) return; int best = -1; float bd = .4f;
        for (int nb : w.nbrs(at)) { if (!canWalk(nb)) continue; vec3 d = norm(V(w.nodes[nb].x - w.nodes[at].x, 0, w.nodes[nb].z - w.nodes[at].z)); float s = d.x * dx + d.z * dz; if (s > bd) { bd = s; best = nb; } }
        if (best >= 0) { route.clear(); route.push_back(best); step(); }
    }
    void recordStat(int k, int jel, int jelT, int chest, int chestT) {   // keep the best haul for a level
        if (k < 0) return; if ((int)prog.stat.size() < (int)w.nodes.size()) prog.stat.resize(w.nodes.size()); if (k >= (int)prog.stat.size()) return;
        NodeStat& s = prog.stat[k]; s.jelT = jelT; s.chestT = chestT; s.jel = tmax(s.jel, jel); s.chest = tmax(s.chest, chest); saveProgress(prog);
    }
    void clearNode(int k) {
        if (k < 0 || k >= (int)prog.cleared.size() || prog.cleared[k]) return; std::vector<int> before; for (int i = 0; i < (int)w.nodes.size(); i++) before.push_back(nodeState(w, prog, i));
        prog.cleared[k] = 1; newlyOpened = -1; for (int i = 0; i < (int)w.nodes.size(); i++) if (before[i] == 0 && nodeState(w, prog, i) > 0) { newlyOpened = i; openT = 0; }
        prog.at = at; saveProgress(prog);
    }
    void update(float dt) {
        t += dt; openT += dt;
        if (moving()) {
            // a long trip across the world speeds up, slowing for the last hops
            travel += dt * 26 * (1 + tmin(4.0f, route.size() * .5f)); float u = clampf(travel / tmax(1.0f, travelLen), 0, 1); trU = u;
            vec3 p = pathPt(w, from, at, u), p2 = pathPt(w, from, at, tmin(1.0f, u + .02f)); if (len(p2 - p) > 1e-3f) face = norm(p2 - p); crab = p;
            hopT += dt;
            if (u >= 1) { from = -1; if (!route.empty()) step(); else { prog.at = at; saveProgress(prog); } }
        } else crab = V(w.nodes[at].x, 0, w.nodes[at].z);
        wingK = damp(wingK, wantWings() ? 1.0f : 0.0f, 4, dt);
        // the camera rises with the crab when it's high up (space island), so it isn't right in your face
        float hy = flying() ? pathY(w, from, at, trU, t) : surfH(w, crab.x, crab.z, t);
        cam.focus = damp(cam.focus, V(crab.x, tmax(0.0f, hy - 8) * .9f, crab.z - 4), route.size() > 1 ? 8.0f : 3.5f, dt);
        // goochie: only real worlds get a banner: an island, or THE OPEN SEA round the first few levels (before the jungle).
        // The water between islands and the sky aren't worlds: -3 shows nothing
        int isl = islandAt(w, crab.x, crab.z); if (isl < 0) isl = crab.x < OPEN_SEA_END ? -1 : -3;
        if (isl != lastIsl) { lastIsl = isl; bannerT = 0; } bannerT += dt;
    }
    void draw(FrameDesc& F, int hover) {
        MapDraw md; md.prog = &prog; md.hover = hover; md.sel = moving() ? -1 : at; drawWorld(F, w, cam, t, md);
        // the crab: bobbing on its pad, hopping as it walks
        // on a flight path it rides the arc, wings beating, instead of hopping; on cloud island it hovers a little
        bool fly = flying(); float h = fly ? pathY(w, from, at, trU, t) : surfH(w, crab.x, crab.z, t);
        float hop = fly ? .4f * sinf(t * 7) : moving() ? fabsf(sinf(hopT * 11)) * 1.6f * (1 - .6f * wingK) : .2f * sinf(t * 3) + .5f * wingK;
        vec3 pos = V(crab.x, h + 1.6f + hop, crab.z);
        vec3 fwd = moving() ? face : norm(V(.25f, 0, 1)); Xf x; x.o = cam.W(pos); vec3 Z = fwd * -1.0f, Y = V(0, 1, 0), X = cross(Y, Z); const float s = 2.4f;
        x.X = cam.Wd(X) * s; x.Y = cam.Wd(Y) * s; x.Z = cam.Wd(Z) * s;
        CrabPose cp = {}; cp.t = t; cp.legs = moving() ? 1.0f : .3f; cp.wing = 0;
        if (wingK > .04f) {   // wings: they sprout with a burst of sparkles, then beat (hard in flight, lazily while standing on the clouds)
            cp.wings = true; cp.wing = wingK * (fly ? 1.0f : .45f);
            if (wingK < .9f && wantWings()) for (int k = 0; k < 6; k++) { float a = t * 9 + k * 1.05f; sprite(F.glow, cam.W(pos + V(cosf(a) * 2.2f * wingK, .8f + sinf(a * 1.3f) * 1.2f, sinf(a) * 1.4f)), .5f, G_SOFT, V(1, .95f, .75f), .7f * (1 - wingK)); } }
        drawCrab(F.dyn, F.glow, x, cp, V(0, 0, 0));
        F.maskC = cam.W(pos + V(0, .6f, 0)); F.maskR = 6.5f; F.time = t;   // the shader's clock is the map's (the game's clock stands still out here), so the peephole boils   // a peephole through any cloud over the crab (goochie)
        Light L; L.pos = cam.W(pos + V(0, 3, 2)); L.radius = 14; L.col = V(1, .8f, .55f) * .8f; F.lights.push_back(L);
    }
    int pick(float cx, float cy) const {   // the node under the cursor (UI pixels)
        int best = -1; float bd = 34 * 34;
        for (size_t k = 0; k < w.nodes.size(); k++) { float sx, sy; vec3 p = V(w.nodes[k].x, surfH(w, w.nodes[k].x, w.nodes[k].z, t), w.nodes[k].z); if (!project(cam.W(p), sx, sy)) continue; float d = (sx - cx) * (sx - cx) + (sy - cy) * (sy - cy); if (d < bd) { bd = d; best = (int)k; } }
        return best;
    }
};

// ---- the overworld's UI: the island's name as you arrive, the node you're on, how to play
static const char* lvKindName(const WNode& n) { return n.lv == LV_START ? "the start" : n.lv == LV_DEEP ? "built-in: the Coral Deep" : n.lv == LV_STRAITS ? "built-in: the Pillar Straits" : (n.file[0] && lvExists(n.file)) ? "made in the editor" : "placeholder level"; }
// how many jellies and treasure chests a node's level holds (jt -1: not known yet, the built-in levels scatter theirs fresh each run)
static void nodeTotals(const World& w, int k, int& jt, int& ct) {
    const WNode& n = w.nodes[k]; jt = -1; ct = 0;
    if (n.lv == LV_DEEP) { ct = CHESTS_PER_LEVEL; return; }
    if (n.lv == LV_STRAITS) return;
    if (n.lv != LV_FILE) { jt = 0; return; }
    LevelDef L; nodeLevel(w, k, L); jt = 0;
    for (const LvEvent& e : L.ev) { if (e.type == EV_JELLY) jt += e.a == 0 ? 1 : tmax(1, e.b); else if (e.type == EV_CHEST) ct++; }
}
static void mapScreen(Ui& u, const Overworld& ow, int hover) {
    float W = UI_W, H = UI_H; const float c = (float)g_pf.cap, lh = (float)g_pf.lh;
    // the names of the node under the cursor and of open nodes nearby, floating over them
    for (size_t k = 0; k < ow.w.nodes.size(); k++) {
        const WNode& n = ow.w.nodes[k]; int st = nodeState(ow.w, ow.prog, (int)k); if ((int)k != hover && ((int)k != ow.at || ow.moving())) continue;
        float sx, sy; if (!project(ow.cam.W(V(n.x, surfH(ow.w, n.x, n.z, ow.t) + 5, n.z)), sx, sy)) continue;
        u.pf = &g_pfNpc; u.boil = 1; u.boilFrame = (int)(g_clock * 8);   // level names boil like the spoken text (goochie)
        u.textf(floorf(sx), floorf(sy - g_pfNpc.cap), st == 0 ? C(.6f, .62f, .7f) : WHITE, 1, 1, "%s", st == 0 ? "? ? ?" : n.name); u.pf = &g_pf; u.boil = 0;
    }
    // the island banner, sliding in as you arrive
    int isl = ow.lastIsl; float a = clampf(ow.bannerT * 3, 0, 1) * clampf((4.5f - ow.bannerT) * 1.5f, 0, 1);
    if (a > 0 && isl >= -1) {
        const char* nm = isl >= 0 ? BIOME_NAME[ow.w.isl[isl].biome] : BIOME_NAME[B_SEA]; Col bc = WORLD_NAME_COL;   // goochie: every world name in yellow
        int tk = Ui::width(nm, 2) < W * .7f ? 2 : 1; float y = floorf(H * .08f - (1 - a) * 30); u.textf(W * .5f, y, fade(bc, a), tk, 1, "%s", nm); }
    // the bottom panel: the node you're on
    const WNode& n = ow.w.nodes[ow.at]; int st = nodeState(ow.w, ow.prog, ow.at);
    // goochie: sized to what's in it, with the same padding P on every side (measured from the letters' edges; text y is the
    // top of the capitals, and the drop shadow sd hangs off the right and bottom)
    const bool isLv = n.lv != LV_START, clr = st == 2 && isLv;
    // goochie: more room on the left/right (the zigzag line eats into the edge), tighter top and bottom
    const float PX = floorf(c * .75f) + 10, PY = floorf(c * .4f) + 4, G = floorf(c * .4f), sd = (float)Ui::shadowPx();
    const float is = tmax(1.0f, floorf(c * 1.15f / 17)), vx0 = 18 * is + 12;   // stat icons and where their numbers start
    char sJ[32] = "", sC[32] = "";
    if (isLv) {
        static int cK = -1; static float cT = -10; static int cJ = -1, cC = 0;
        if (cK != ow.at || g_clock - cT > 1.5f) { nodeTotals(ow.w, ow.at, cJ, cC); cK = ow.at; cT = g_clock; }
        const NodeStat* ns = ow.at < (int)ow.prog.stat.size() && ow.prog.stat[ow.at].jel >= 0 ? &ow.prog.stat[ow.at] : nullptr;
        int jGot = ns ? ns->jel : 0, jTot = cJ >= 0 ? cJ : ns ? ns->jelT : -1, cGot = ns ? ns->chest : 0, cTot = cC;
        if (jTot == 0) snprintf(sJ, 32, "N/A"); else if (jTot < 0) snprintf(sJ, 32, "%d / ?", jGot); else snprintf(sJ, 32, "%d / %d", jGot, jTot);
        if (cTot == 0) snprintf(sC, 32, "N/A"); else snprintf(sC, 32, "%d / %d", cGot, cTot);
    }
    // the CLEAR stamp: its size, and the box it fills once tilted
    const float stTw = (float)Ui::width("CLEAR"), stW = floorf(stTw + 26), stH = floorf(c + 20), stAn = -.21f;
    const float stBW = ceilf(stW * cosf(stAn) + stH * fabsf(sinf(stAn))), stBH = ceilf(stW * fabsf(sinf(stAn)) + stH * cosf(stAn));
    float rowW = (float)Ui::width(n.name) + ((n.boss && isLv) ? 2 * G + Ui::width("BOSS") : 0), contH;
    if (isLv) { float statW = vx0 + tmax(Ui::width(sJ), Ui::width(sC));
        rowW = tmax(rowW, statW + (clr ? 3 * G + stBW : 0)); contH = 3 * c + 2 * G; }
    else { rowW = tmax(rowW, (float)Ui::width("walk on to a level", 1, &g_pfNpc)); contH = c + G + g_pfNpc.cap; }
    float bw = floorf(rowW + 2 * PX + sd), bh = floorf(contH + 2 * PY + sd - floorf(c * .25f)), x = floorf((W - bw) * .5f), y = floorf(H - bh - 24);
    // goochie: hidden while you walk. Stop on a node and it pops up from below the screen, overshoots, and lands with a
    // cartoon squash-and-stretch wobble; start walking and it drops straight back down, fast
    static bool up = false; static float tt = 0, lastClk = 0; float dt = clampf(ow.t - lastClk, 0, .1f); lastClk = ow.t;
    bool want = !ow.moving(); if (want != up) { up = want; tt = 0; } else tt += dt;
    float off, sx = 1, sy = 1;
    if (up) { const float D = .2f; float f = clampf(tt / D, 0, 1), c1 = 2.2f, c3 = c1 + 1;
        float e = 1 + c3 * powf(f - 1, 3) + c1 * powf(f - 1, 2);   // ease out with an overshoot (it jumps a little above its spot)
        off = (1 - e) * (bh + 40);
        float st = tt - D * .75f; if (st > 0) { float sq = sinf(st * 30) * expf(-st * 10) * .16f; sx = 1 + sq; sy = 1 - sq; }   // squish on landing
        else { float k = clampf(tt / (D * .75f), 0, 1); sx = 1 - .1f * k; sy = 1 + .12f * k; } }   // stretched tall as it flies up
    else { const float D = .12f; float f = clampf(tt / D, 0, 1); off = f * f * (bh + 40); sx = 1 - .06f * f; sy = 1 + .1f * f;
        if (f >= 1) { u.pf = &g_pf; goto afterPanel; } }
    y = floorf(y + off);
    { float nbw = floorf(bw * sx), nbh = floorf(bh * sy), bx = floorf(x + (bw - nbw) * .5f), by = floorf(y + bh - nbh);   // squished about its bottom middle
      u.rect(bx, by, nbw, nbh, C(.03f, .03f, .03f, .86f));   // goochie: near-black with no tint
      u.zigzag(bx, by, nbw, nbh, 1.5f, ow.t, ORANGE); }   // goochie: the scoreboard's zigzag instead of the yellow drop shadow
    {
        const float lx = x + PX; float ly = y + PY - floorf(c * .25f);   // Bigdex's caps draw a little below y; lift to match the bottom gap
        u.boil = 1; u.boilFrame = (int)(g_clock * 8); u.textf(lx, ly, clr ? ORANGE : WHITE, 1, 0, "%s", n.name); u.boil = 0;
        if (n.boss && isLv) u.textf(x + bw - PX - sd, ly, CORAL, 1, 2, "BOSS");
        ly += c + G;
        // goochie: jellies and treasure as a little list in the display font with the HUD's icons, both always shown:
        // 0 / total before you've been, N/A when the level has none
        if (isLv) {
            palIcon(u, lx, floorf(ly + (c - 17 * is) * .5f), is, JELLY_PIX, 17, true); u.textf(lx + vx0, ly, AQUA, 1, 0, "%s", sJ);
            ly += c + G;
            palIcon(u, lx, floorf(ly + (c - 13 * is) * .5f), is, CHEST_PIX, 13, false); u.textf(lx + vx0, ly, GOLD, 1, 0, "%s", sC);
        } else { u.pf = &g_pfNpc; u.textf(lx, ly, fade(AQUA, .8f), 1, 0, "walk on to a level"); u.pf = &g_pf; }
        // goochie: CLEAR is a rubber stamp in the bottom right corner: green ink in a double border, tilted, thumped down
        // (it lands big and settles) as the box pops up. It fills the two stat rows' height, inside the padding
        if (clr) {
            size_t i0 = u.v->size(); const Col ink = C(.35f, 1, .45f, .92f);
            float sw = stW, sh = stH;
            float cx = floorf(x + bw - PX - sd - stBW * .5f), cy = floorf(y + bh - PY - sd - (2 * c + G) * .5f);
            float L = cx - sw * .5f, T = cy - sh * .5f;
            auto stamp = [&](Col k) {
                u.rect(L, T, sw, 3, k); u.rect(L, T + sh - 3, sw, 3, k); u.rect(L, T, 3, sh, k); u.rect(L + sw - 3, T, 3, sh, k);
                u.rect(L + 6, T + 6, sw - 12, 1, k); u.rect(L + 6, T + sh - 7, sw - 12, 1, k); u.rect(L + 6, T + 6, 1, sh - 12, k); u.rect(L + sw - 7, T + 6, 1, sh - 12, k);
                u.shadowOv = 0; u.textf(cx, floorf(cy - c * .5f - 1), k, 1, 1, "CLEAR"); u.shadowOv = -1; };
            // goochie: a solid drop shadow under the whole stamp: drawn several times, each a step further out, so there are no gaps
            const int NSH = 4; size_t ends[NSH]; for (int k = 0; k < NSH; k++) { stamp(C(0, 0, 0, 1)); ends[k] = u.v->size(); }
            stamp(ink);
            float an = stAn, sc = up ? 1 + 1.3f * expf(-tt * 13) : 1, ca = cosf(an) * sc, sa = sinf(an) * sc, so = (float)Ui::shadowPx() * 1.5f * sc;
            for (size_t i = i0; i < u.v->size(); i++) { UiV& q = (*u.v)[i]; float dx = q.x - cx, dy = q.y - cy; q.x = cx + dx * ca - dy * sa; q.y = cy + dx * sa + dy * ca;
                for (int k = 0; k < NSH; k++) if (i < ends[k]) { float o = so * (k + 1) / NSH; q.x += o; q.y += o; break; } }
        }
    }
afterPanel:
    u.pf = &g_pfEd; u.shadowOv = 1; u.textf(12, 12, fade(SAND, .85f), 1, 0, "WASD / ARROWS  walk      CLICK  go to a node      TAB  level editor      ESC  title"); u.shadowOv = -1; u.pf = &g_pf;
    int nc = 0, nt = 0; for (size_t k = 0; k < ow.w.nodes.size(); k++) if (ow.w.nodes[k].lv != LV_START) { nt++; if (k < ow.prog.cleared.size() && ow.prog.cleared[k]) nc++; }
    u.textf(W - 12, 10, ORANGE, 1, 2, "%d / %d", nc, nt);
    if (ow.newlyOpened >= 0 && ow.openT < 3) { float aa = clampf((3 - ow.openT) * 2, 0, 1); u.textf(W * .5f, floorf(H * .16f), fade(C(1, .9f, .5f), aa), 1, 1, "A NEW PATH OPENS"); }
}

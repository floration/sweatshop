// galleries.h - how a wing is laid out: a wide gallery in the middle and eight rooms along it, four on each side, with 20 to 40 pieces in
// each. Included by items.h. The numbers are the ones of tools\halls.py, change both together.
#pragma once
struct GalDef { const char *name, *what; };      // what: families and names of the first finds, in the order they stand there. The very first one stands on the shelf on the wall
static const int GALS = 8, GAL_ROWS = 4, GAL_CASES = 3, CASES = GALS * GAL_CASES, PER_CASE = 14;
static const GalDef GAL[WINGS][GALS] = {
    { { "Butterflies", "morpho butterfly brimstone" }, { "Moths", "lunamoth moth wintermoth bigmoth" }, { "Long wings", "swallowtail pointed dragonfly" }, { "Hum and glow", "bee firefly cicada" }, { "Ladybugs", "ladybug shieldbug" }, { "Horns and jaws", "stag hercules longhorn" }, { "Hoppers and sticks", "grasshopper mantis stick" }, { "Scarabs and spiders", "scarab spider scorpion" } },
    { { "Ponds and lakes", "koi carp perch" }, { "Long swims", "salmon char eel" }, { "Open sea", "shark mackerel ray" }, { "Reef fish", "clownfish reeffish angelfish puffer" }, { "The sea floor", "crab lobster flatfish" }, { "Drifters", "octopus jellyfish seahorse" }, { "Shells", "conch cowrie scallop spiral pearl" }, { "Coral garden", "coral braincoral starfish urchin" } },
    { { "The big ones", "fox fennec jaguar polarbear goat antler horn" }, { "Traces", "skull track" }, { "Birds", "bird feather" }, { "Nests and eggs", "nest eggshell egg" }, { "Frogs", "dartfrog frog" }, { "Lizards", "lizard" }, { "Snakes and newts", "snake salamander newt" }, { "Take your time", "turtle snail" } },
    { { "Orchard", "apple roundfruit pear" }, { "Berries and nuts", "strawberry berries nut coconut" }, { "Mushrooms", "mushroom toadstool bolete tallcap" }, { "Vegetables and cacti", "pumpkin gourd root cactus rosette" }, { "Leaves and cones", "pinecone cone holly broadleaf" }, { "Meadow flowers", "sunflower daisy tulip star edelweiss" }, { "Garden flowers", "rose spike bellflower" }, { "The damp corner", "orchid lily fern" } },
    { { "Ammonites", "ammonite" }, { "Trilobites", "trilobite fossilurchin" }, { "The old sea floor", "shellslab sealily" }, { "Dinosaurs", "dinoskull dinoegg" }, { "Teeth and claws", "tooth raptorclaw claw" }, { "Bones and footprints", "tusk longbone vertebra footslab" }, { "Amber and wood", "amber cutamber wood" }, { "Pressed flat", "fishslab fernslab bugslab" } },
    { { "Crystals", "amethyst emerald crystals" }, { "Columns and needles", "columns needles" }, { "Cut stones", "cutamethyst cutemerald gem" }, { "Ores", "copper iron lump" }, { "Pebbles and layers", "layers riverstone pebble" }, { "Agates and geodes", "geode agate sphere" }, { "Gold and cubes", "gold nugget cubes" }, { "Strange shapes", "desertrose rosetta sulfur bubbles obsidian shard" } },
    { { "Pots", "amphora pot" }, { "Bowls and lamps", "oillamp bowl lamp" }, { "Coins and seals", "coin scarabseal" }, { "Faces", "mask jade idol" }, { "Little figures", "figurine beast" }, { "Stone Age", "axe arrowhead" }, { "Jewelry", "necklace ring comb" }, { "War and paperwork", "helmet dagger tablet" } },
    { { "Watches and glasses", "clock watch spectacles" }, { "Keys and medals", "medal key badge" }, { "Bottles and tins", "bottle tin" }, { "Bells and iron", "shipbell bell horseshoe skate ring" }, { "Tea time", "teapot teacup cutlery" }, { "Reading and writing", "typewriter book stamp" }, { "Hello, hello?", "telephone radio camera" }, { "The attic", "hat lantern toycar" } },
    { { "Paintings", "painting" }, { "Portraits", "portrait" }, { "Tiles and round ones", "roundpicture tile" }, { "Busts and statues", "bust statue" }, { "Carved", "animalstatue carving puppet" }, { "Vases and plates", "vase plate" }, { "Carpets, fans, glass", "glasswork carpet fan" }, { "It moves, or could", "mobile abstract musicbox" } },
    { { "Meteorites", "meteorite" }, { "Space", "orrery rocket telescope" }, { "Finding the way", "globe sextant compass" }, { "Very small things", "microscope molecule" }, { "Chemistry", "flask jar thermometer" }, { "Measuring", "balance hourglass abacus" }, { "Electricity", "bulb battery circuit magnet" }, { "Sound, light, gears", "gramophone gears prism" } },
    { { "Looks like somebody", "potato carrotman lump" }, { "The other one is lost", "mitten sock shoe" }, { "Toy box", "bear duck top" }, { "Games", "die marble puzzle" }, { "On guard", "gnome toysoldier soldier figure" }, { "Kitchen drawer", "mug spoon toast" }, { "Pockets", "hat oldkey key button" }, { "Do not open", "jar globeglass bottle" } },
};
// Measured from the middle of the wing, x to the east and z to the south, where one comes in. Room 0 is front left, 1 front right, 2 behind 0 and so on.
static const float HALL_N = 3.75f, GAL_D = 8.6f, HALL_S = 40.75f, HALL_X = 18.4f, GAL_W = 4.9f, GAL_X = 11.72f, WALL_T = 0.15f;      // the north wall, how deep a room is, the south edge; half the width of it all and of the gallery, the middle of a room; half a wall
static const float DOOR_A = 2.5f, DOOR_B = 6.1f, DOOR_Z = 4.3f, CASE_L = 5.4f, CASE_D = 1.5f;      // the way into a room, from its back wall; a case
static inline float galX(int g) { return g & 1 ? GAL_X : -GAL_X; }
static inline float galN(int g) { return HALL_N + GAL_D * (GAL_ROWS - 1 - g / 2); }      // its back wall
static inline int galAt(float x, float z) { if (fabsf(x) < GAL_W || z < HALL_N || z > HALL_N + GAL_D * GAL_ROWS) return -1; return (GAL_ROWS - 1 - tmin(GAL_ROWS - 1, (int)((z - HALL_N) / GAL_D))) * 2 + (x > 0); }
static inline vec3 caseAt(int c) { const int g = c / GAL_CASES, k = c % GAL_CASES; return V(galX(g) + (k == 2 ? 0.0f : k ? 3.05f : -3.05f), 0, galN(g) + (k == 2 ? 6.0f : 1.2f)); }      // two along the back wall, the third one stands free
static inline vec3 slotAt(int n) { const int s = n % PER_CASE; return caseAt(n / PER_CASE) + V((s % 7 - 3) * 0.74f, s < 7 ? 0.80f : 1.15f, s < 7 ? 0.375f : -0.375f); }

static const int FULL_WING = 100;      // this many pieces make a wing count as full
static std::vector<int> HALL[WINGS], GALLERY[WINGS][GALS];      // the finds of a wing, and of every room, in order
static short SLOT[MAXK], AT[WINGS][CASES * PER_CASE];      // which find goes where, and back: -1 where nothing belongs
static int galOf(int i) { return SLOT[i] / (GAL_CASES * PER_CASE); }
static bool usedCase(int w, int c) { const int n = (int)GALLERY[w][c / GAL_CASES].size(), k = c % GAL_CASES; return k * PER_CASE < n; }
static void loadHalls() {
    for (auto& w : AT) for (short& s : w) s = -1; std::vector<char> done(KN, 0);
    for (int w = 0; w < WINGS; w++) { HALL[w].clear(); for (int g = 0; g < GALS; g++) {
        auto& L = GALLERY[w][g]; L.clear(); std::string t; for (const char* p = GAL[w][g].what;; p++) { if (*p && *p != ' ') { t += *p; continue; } for (int i = 0; i < KN; i++) if (!done[i] && wingOf(i) == w && t == ITEM[i].key) { done[i] = 1; L.push_back(i); } t.clear(); if (!*p) break; }
        const int n = (int)L.size(), cases = tmax(1, (n + PER_CASE - 1) / PER_CASE); if (cases > GAL_CASES) fatal("Too many finds for one room: %s", GAL[w][g].name); int k = 0;
        for (int c = 0; c < cases; c++) { const int m = n / cases + (c < n % cases), front = (m + 1) / 2; for (int j = 0; j < m; j++) { const bool low = j < front; const int row = low ? front : m - front, s = (low ? j : 7 + j - front) + (7 - row) / 2, at = (g * GAL_CASES + c) * PER_CASE + s; AT[w][at] = (short)L[k]; SLOT[L[k]] = (short)at; HALL[w].push_back(L[k++]); } } } }
    for (int i = 0; i < KN; i++) if (!done[i]) fatal("No room for %s (%s) in %s", ITEM[i].name, ITEM[i].key, WING[wingOf(i)].name);
}
// The walls in there: 0 to 5 are between two rooms, one behind the other, 6 to 13 are along the gallery, with a doorway each
static const int WALLS = 14;
static inline vec3 wallAt(int k) { return k < 6 ? V(galX(k), 0, galN(k)) : V(k & 1 ? GAL_W : -GAL_W, 0, galN(k - 6) + GAL_D / 2); }

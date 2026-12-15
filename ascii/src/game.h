#pragma once
// Game data and simulation: the 8x8 world of sectors, the node graph inside each sector,
// activities (assign focus points, wait, collect), gear, buffs, skills, shop. No combat.

enum { HUNT, GATHER, EXPLORE, SCAV, ACT_N };
static const char* ACT_NAME[ACT_N] = { "hunt", "gather", "explore", "scavenge" };
static u32 actCol(int a) { return a == HUNT ? C_RED : a == GATHER ? C_GRN : a == EXPLORE ? C_CYN : C_YEL; }

enum { S_WEAPON, S_TOOL, S_BOOTS, S_LIGHT, S_PACK, S_CHARM, SLOT_N };
static const char* SLOT_NAME[SLOT_N] = { "weapon", "tool", "boots", "light", "pack", "charm" };
enum { T_NONE, T_AXE, T_PICK, T_ROD, T_LIGHT, TAG_N };
static const char* TAG_NAME[TAG_N] = { "", "axe", "pick", "rod", "light" };
enum { IK_MAT, IK_GEAR, IK_BUFF };
enum { BF_POWER, BF_HASTE, BF_YIELD, BF_LIGHT, BF_FOCUS };

struct ItemDef {
    std::string name, desc;
    int kind = IK_MAT, value = 1, tier = 0;
    int slot = -1, bonus[ACT_N] = { 0, 0, 0, 0 }, tag = T_NONE;
    int bType = -1, bAct = -1, bAmt = 0, bRuns = 0;
    bool rare = false;
};
static std::vector<ItemDef> IT;
static const int MAX_ITEMS = 128;

static int itemId(const char* n) {
    for (size_t i = 0; i < IT.size(); i++) if (IT[i].name == n) return (int)i;
    LOG("missing item '%s'", n); return 0;
}
static void addMat(const char* n, int v, bool rare = false) { ItemDef d; d.name = n; d.value = v; d.rare = rare; IT.push_back(d); }
static void addGear(const char* n, int slot, int tier, int price, int h, int g, int e, int s, int tag, const char* desc) {
    ItemDef d; d.name = n; d.kind = IK_GEAR; d.slot = slot; d.tier = tier; d.value = price; d.bonus[0] = h; d.bonus[1] = g; d.bonus[2] = e; d.bonus[3] = s; d.tag = tag; d.desc = desc; IT.push_back(d);
}
static void addBuff(const char* n, int tier, int price, int type, int act, int amt, int runs, const char* desc) {
    ItemDef d; d.name = n; d.kind = IK_BUFF; d.tier = tier; d.value = price; d.bType = type; d.bAct = act; d.bAmt = amt; d.bRuns = runs; d.desc = desc; IT.push_back(d);
}

// ---- node kinds ----
enum { NK_TOWN, NK_OUTPOST, NK_CLEARING, NK_THICKET, NK_POND, NK_CRAG, NK_CAVE, NK_RUIN, NK_DEN, NK_EXIT, NK_N };
struct KindDef { const char* name; char glyph; float rich[ACT_N]; int needGather; bool dark; u32 col; const char* blurb; };
static KindDef KD[NK_N];
static std::vector<std::pair<int, int>> DROPS[NK_N][ACT_N];

static void drop(int k, int a, const char* item, int w) { DROPS[k][a].push_back({ itemId(item), w }); }

// ---- biomes ----
static const int BIOME_N = 8;
struct BiomeDef { const char* name; const char* nouns[3]; int kinds[6]; char letter; u32 col; };
static BiomeDef BD[BIOME_N];
static const char* ADJ[16] = { "lost", "whisper", "grey", "hollow", "bitter", "sunken", "pale", "old", "quiet", "red", "thorn", "moss", "iron", "dusk", "salt", "bone" };

// ---- creature loot tables ----
// Every unique creature has its own table: each catch rolls every line on its own, at the chance shown.
// Rare lines get better with efficiency (x0.4 at 0% up to x2.4 at 200%), capped at 95%.
struct LootLine { int item; float pct; };
struct LootTable { std::string creature; std::vector<LootLine> lines; };
static std::vector<LootTable> LOOT;
static const char* LOOT_SRC[][2] = {
    // clearing
    { "duck", "feather 80, game meat 50, egg 20" },
    { "hedgehog", "quill 75, game meat 30, beast heart 1" },
    { "toad", "slime gel 60, venom sac 8" },
    { "beetle", "chitin 70, shell 20" },
    { "boar", "game meat 85, hide 45, tusk 25, beast heart 2" },
    { "rat", "rat tail 90, bone 25, old coin 2" },
    { "fox", "rabbit pelt 50, game meat 40, claw 20, beast heart 1" },
    { "wild goat", "game meat 70, wool 45, goat horn 25" },
    { "sparrow", "feather 85, egg 15" },
    { "crow", "feather 80, old coin 6, gem 1" },
    { "snail", "shell 70, slime gel 40, pearl 1" },
    { "spiny hog", "quill 80, game meat 45, tusk 15" },
    { "centaur", "mane hair 70, hide 60, antler 35, beast heart 6" },
    { "chimera", "thick pelt 60, venom sac 45, fang 40, demon horn 3" },
    { "unicorn", "mane hair 80, beast heart 15, unicorn horn 10" },
    { "wild horse", "mane hair 75, hide 60, game meat 60" },
    { "scarecrow", "cloth 85, scrap 50, old coin 10, relic 2" },
    // thicket
    { "bear", "thick pelt 55, bear claw 45, game meat 70, beast heart 3" },
    { "owl", "feather 85, claw 30, eye jelly 4" },
    { "wildcat", "rabbit pelt 40, claw 55, fang 15" },
    { "spider", "silk 75, venom sac 20, chitin 25" },
    { "monkey", "hide 50, bone 25, curio 6" },
    { "wolf", "wolf pelt 70, fang 35, game meat 50, beast heart 2" },
    { "tree ape", "hide 60, bark 30, game meat 40" },
    { "moth", "silk 55, spore 40, wisp light 3" },
    { "werewolf", "wolf pelt 80, fang 60, beast heart 15, old coin 10" },
    { "treant", "bark 90, hardwood 70, amber 25, heartwood 8" },
    { "gorilla", "thick pelt 60, bone 50, beast heart 10" },
    { "great bear", "thick pelt 85, bear claw 70, beast heart 15" },
    { "wolf beast", "wolf pelt 85, fang 70, claw 50, beast heart 12" },
    // pond
    { "turtle", "shell 85, egg 25, pearl 3" },
    { "frog", "slime gel 55, game meat 25" },
    { "snake", "venom sac 40, hide 35, egg 15" },
    { "heron", "feather 85, fish scale 30, egg 15" },
    { "eel", "fish scale 70, game meat 40" },
    { "pike", "fish scale 80, fang 20, game meat 40" },
    { "jellyfish", "slime gel 80, venom sac 25, wisp light 2" },
    { "crab", "shell 80, claw 40, pearl 2" },
    { "newt", "slime gel 60, egg 25" },
    { "marsh drake", "drake scale 30, fang 60, hide 50, beast heart 12" },
    { "harpy", "harpy talon 50, feather 80, old coin 15" },
    { "bullfrog", "slime gel 85, game meat 70, venom sac 25" },
    { "swordfish", "fish scale 85, game meat 70, pearl 6" },
    { "kraken", "ink sac 80, kraken beak 15, pearl 12" },
    { "lake serpent", "serpent scale 60, fang 50, beast heart 10" },
    // crag
    { "crag lynx", "claw 60, rabbit pelt 40, fang 25" },
    { "rock crab", "shell 80, claw 45, ore 20" },
    { "golem", "ore 80, scrap 30, golem core 3" },
    { "goat imp", "goat horn 60, brimstone 20, old coin 8" },
    { "tiger", "thick pelt 60, fang 50, claw 40, beast heart 4" },
    { "lizard", "hide 50, egg 20, claw 20" },
    { "mountain goat", "goat horn 60, wool 55, game meat 50" },
    { "rock mole", "claw 60, ore 35, gem 1" },
    { "scorpion", "chitin 75, venom sac 40" },
    { "griffin", "griffin plume 30, feather 85, claw 60, beast heart 10" },
    { "wyvern", "drake scale 40, venom sac 60, fang 50" },
    { "mammoth", "mammoth tusk 25, thick pelt 80, game meat 90" },
    { "yeti", "yeti fur 70, claw 50, beast heart 10" },
    { "stone golem", "ore 90, silver ore 40, golem core 20, gem 5" },
    { "phoenix", "feather 90, phoenix ash 20, brimstone 40" },
    // cave
    { "bat", "bat wing 85, bone 15" },
    { "slime", "slime gel 95, gem 1" },
    { "shroom", "spore 80, glowcap 30" },
    { "crawler", "chitin 70, venom sac 25" },
    { "cave bat", "bat wing 85, fang 20" },
    { "grub", "slime gel 60, chitin 40" },
    { "blob", "slime gel 85, old coin 5, gem 2" },
    { "glow jelly", "slime gel 70, wisp light 25" },
    { "cave spider", "silk 80, venom sac 35, chitin 30" },
    { "mushroom man", "spore 85, glowcap 50, curio 5" },
    { "brood mother", "silk 90, venom sac 70, chitin 60, egg 40" },
    { "mantis", "chitin 80, mantis blade 25" },
    { "beholder", "eye jelly 80, stone eye 15, gem 6" },
    { "eye orb", "eye jelly 85, stone eye 10" },
    { "troll", "troll hide 60, bone 60, beast heart 10" },
    { "cyclops", "eye jelly 60, bone 60, ogre tooth 40, stone eye 8" },
    // ruin
    { "skeleton", "bone 90, old coin 15, relic 2" },
    { "ghost", "ectoplasm 80, wisp light 15" },
    { "mimic", "mimic tongue 20, coin pouch 60, gem 6" },
    { "wraith", "ectoplasm 75, cloth 40, relic 3" },
    { "imp", "brimstone 50, old coin 20, demon horn 1" },
    { "zombie", "cloth 60, bone 50, grave dust 40" },
    { "kobold", "scrap 70, old tool 25, coin pouch 10" },
    { "wisp", "wisp light 80, ectoplasm 20" },
    { "box mimic", "mimic tongue 15, scrap 50, coin pouch 50" },
    { "ghoul", "grave dust 70, bone 50, fang 20" },
    { "goblin", "scrap 70, cloth 50, coin pouch 15, old tool 15" },
    { "hag", "grave dust 70, ectoplasm 40, curio 30, relic 8" },
    { "bone knight", "bone 90, scrap 60, relic 15, old coin 30" },
    { "mummy", "old bandage 85, grave dust 60, relic 15, gem 4" },
    { "lich", "phylactery 15, grave dust 80, ectoplasm 60, relic 20" },
    { "demon", "demon horn 20, brimstone 85, beast heart 10" },
    { "hooded shade", "ectoplasm 85, cloth 50, star chart 6" },
    { "genie", "genie lamp 10, coin pouch 70, gem 15" },
    // den
    { "ogre", "ogre tooth 60, hide 50, coin pouch 15" },
    { "orc", "scrap 60, hide 45, coin pouch 20, fang 15" },
    { "frog king", "slime gel 80, gem 8, pearl 6" },
    { "orc brute", "hide 60, ogre tooth 30, coin pouch 30, old tool 20" },
    { "hunchback", "cloth 70, old tool 40, curio 20, relic 3" },
    { "goblin chief", "coin pouch 70, scrap 50, relic 8, gem 4" },
    { "minotaur", "goat horn 85, thick pelt 70, beast heart 20" },
    { "gargoyle", "ore 70, stone eye 20, golem core 8" },
    { "hippogriff", "griffin plume 20, feather 85, mane hair 50" },
    { "horned brute", "goat horn 70, thick pelt 60, ogre tooth 40, beast heart 12" },
    { "great ape", "thick pelt 80, bone 60, beast heart 15" },
    { "dragon wyrm", "wyrm scale 25, drake scale 50, fang 80, beast heart 25, gem 10" },
};
static void initLoot() {
    LOOT.clear();
    for (auto& src : LOOT_SRC) {
        LootTable t; t.creature = src[0];
        std::string s = src[1]; size_t p = 0;
        while (p < s.size()) {
            size_t c = s.find(',', p); if (c == std::string::npos) c = s.size();
            std::string part = s.substr(p, c - p); p = c + 1;
            while (!part.empty() && part[0] == ' ') part.erase(0, 1);
            size_t sp = part.rfind(' '); if (sp == std::string::npos) continue;
            t.lines.push_back({ itemId(part.substr(0, sp).c_str()), (float)atof(part.c_str() + sp + 1) });
        }
        LOOT.push_back(t);
    }
}
static const LootTable* lootOf(const char* creature) {
    for (auto& t : LOOT) if (t.creature == creature) return &t;
    return nullptr;
}
// chance (0..1) of a loot line dropping per catch, at efficiency eff
static float lootChance(const LootLine& l, float eff) {
    float c = l.pct / 100.f; if (IT[l.item].rare) c *= 0.4f + tmin(eff, 2.f);
    return tmin(c, .95f);
}

static void initData() {
    IT.clear();
    // hunting
    addMat("rabbit pelt", 3); addMat("game meat", 2); addMat("hide", 6); addMat("antler", 11); addMat("feather", 3);
    addMat("goat horn", 12); addMat("bat wing", 5); addMat("chitin", 9); addMat("rat tail", 1); addMat("fang", 14);
    addMat("thick pelt", 22); addMat("beast heart", 48, true);
    // gathering
    addMat("herb", 2); addMat("wildflower", 4); addMat("wood", 3); addMat("hardwood", 9); addMat("fish", 4); addMat("eel", 11);
    addMat("reed", 2); addMat("ore", 6); addMat("silver ore", 19); addMat("glowcap", 8); addMat("crystal", 34, true); addMat("amber", 40, true);
    // exploring
    addMat("map scrap", 5); addMat("curio", 15); addMat("old coin", 26, true); addMat("star chart", 64, true);
    // scavenging
    addMat("scrap", 2); addMat("cloth", 3); addMat("old tool", 8); addMat("coin pouch", 20); addMat("relic", 46, true); addMat("gem", 85, true);

    // gear: name, slot, tier, price, hunt, gather, explore, scav, tag
    addGear("sling", S_WEAPON, 0, 6, 1, 0, 0, 0, T_NONE, "a strap and a rock");
    addGear("knife", S_WEAPON, 1, 40, 3, 0, 0, 1, T_NONE, "skins things too");
    addGear("short bow", S_WEAPON, 2, 150, 6, 0, 0, 0, T_NONE, "quiet and quick");
    addGear("spear", S_WEAPON, 3, 520, 10, 0, 0, 0, T_NONE, "for bigger game");
    addGear("longbow", S_WEAPON, 4, 1400, 15, 0, 1, 0, T_NONE, "reaches across clearings");
    addGear("wyrm lance", S_WEAPON, 5, 4200, 22, 0, 0, 0, T_NONE, "nobody says where it came from");
    addGear("rusty hatchet", S_TOOL, 0, 6, 0, 1, 0, 0, T_AXE, "chops wood, eventually");
    addGear("iron hatchet", S_TOOL, 1, 60, 0, 4, 0, 0, T_AXE, "chops wood in thickets");
    addGear("pickaxe", S_TOOL, 1, 60, 0, 4, 0, 0, T_PICK, "mines ore in crags and caves");
    addGear("fishing rod", S_TOOL, 1, 50, 0, 4, 0, 0, T_ROD, "fishes ponds");
    addGear("steel hatchet", S_TOOL, 3, 600, 0, 10, 0, 0, T_AXE, "fells hardwood");
    addGear("steel pick", S_TOOL, 3, 600, 0, 10, 0, 0, T_PICK, "bites silver");
    addGear("reel rod", S_TOOL, 3, 560, 0, 10, 0, 0, T_ROD, "lands eels");
    addGear("mithril pick", S_TOOL, 5, 4500, 0, 22, 0, 0, T_PICK, "sings against stone");
    addGear("torn sandals", S_BOOTS, 0, 6, 0, 0, 1, 0, T_NONE, "better than nothing");
    addGear("leather boots", S_BOOTS, 1, 45, 0, 0, 3, 0, T_NONE, "dry feet, steady pace");
    addGear("trail boots", S_BOOTS, 2, 160, 0, 0, 6, 1, T_NONE, "made for long paths");
    addGear("ranger boots", S_BOOTS, 4, 1300, 1, 0, 14, 0, T_NONE, "you leave no tracks");
    addGear("torch", S_LIGHT, 1, 15, 0, 0, 0, 0, T_LIGHT, "lets you work in the dark");
    addGear("lantern", S_LIGHT, 2, 180, 0, 0, 2, 2, T_LIGHT, "light, and a steady one");
    addGear("miner lamp", S_LIGHT, 3, 540, 0, 3, 0, 3, T_LIGHT, "strapped to your forehead");
    addGear("sack", S_PACK, 1, 20, 0, 0, 0, 2, T_NONE, "holds loose finds");
    addGear("satchel", S_PACK, 2, 170, 0, 1, 0, 6, T_NONE, "many little pockets");
    addGear("delver pack", S_PACK, 4, 1500, 0, 2, 0, 14, T_NONE, "built for ruins");
    addGear("rabbit foot", S_CHARM, 2, 220, 1, 1, 1, 1, T_NONE, "lucky for someone");
    addGear("lucky coin", S_CHARM, 3, 700, 2, 2, 2, 2, T_NONE, "always lands face up");
    addGear("star idol", S_CHARM, 5, 5000, 5, 5, 5, 5, T_NONE, "hums at night");
    // buffs: name, tier, price, type, act, amount, runs
    addBuff("hunter's musk", 1, 25, BF_POWER, HUNT, 3, 3, "+3 hunt power for 3 runs");
    addBuff("miner's grit", 1, 25, BF_POWER, GATHER, 3, 3, "+3 gather power for 3 runs");
    addBuff("trail ration", 1, 20, BF_POWER, EXPLORE, 3, 3, "+3 explore power for 3 runs");
    addBuff("magpie draught", 1, 25, BF_POWER, SCAV, 3, 3, "+3 scavenge power for 3 runs");
    addBuff("oil flask", 1, 12, BF_LIGHT, -1, 0, 2, "counts as light for 2 runs");
    addBuff("strong tea", 2, 45, BF_HASTE, -1, 25, 3, "runs take 25% less time, 3 runs");
    addBuff("four-leaf clover", 2, 60, BF_YIELD, -1, 25, 2, "+25% yield for 2 runs");
    addBuff("focus tonic", 2, 80, BF_FOCUS, -1, 2, 3, "+2 focus points for 3 runs");
    addBuff("elder brew", 4, 400, BF_POWER, -1, 6, 3, "+6 power to everything, 3 runs");
    // creature drops (added after everything else so old saves keep their item ids)
    addMat("tusk", 10); addMat("quill", 4); addMat("shell", 7); addMat("slime gel", 4); addMat("venom sac", 16); addMat("silk", 9);
    addMat("fish scale", 3); addMat("ink sac", 18); addMat("claw", 9); addMat("bone", 3); addMat("ectoplasm", 14); addMat("grave dust", 6);
    addMat("ogre tooth", 20); addMat("wool", 5); addMat("mane hair", 12); addMat("egg", 4); addMat("bark", 6); addMat("spore", 5);
    addMat("wolf pelt", 14); addMat("bear claw", 18); addMat("troll hide", 45); addMat("yeti fur", 50); addMat("serpent scale", 45);
    addMat("harpy talon", 35); addMat("brimstone", 25); addMat("wisp light", 22); addMat("eye jelly", 30); addMat("old bandage", 30);
    addMat("unicorn horn", 120, true); addMat("drake scale", 60, true); addMat("griffin plume", 70, true); addMat("phoenix ash", 150, true);
    addMat("wyrm scale", 200, true); addMat("mantis blade", 55, true); addMat("phylactery", 180, true); addMat("demon horn", 120, true);
    addMat("mimic tongue", 40, true); addMat("heartwood", 90, true); addMat("mammoth tusk", 80, true); addMat("golem core", 75, true);
    addMat("pearl", 60, true); addMat("kraken beak", 110, true); addMat("stone eye", 65, true); addMat("genie lamp", 160, true);
    initLoot();

    //            name        glyph  hunt  gath  expl  scav   gather needs  dark
    KD[NK_TOWN]     = { "town",     '$', { 0, 0, 0, 0 },           T_NONE, false, C_YEL, "a market and a well. the shop is open." };
    KD[NK_OUTPOST]  = { "outpost",  '$', { 0, 0, .6f, 0 },         T_NONE, false, C_ORG, "a trader's camp. the shop is open." };
    KD[NK_CLEARING] = { "clearing", '"', { .9f, 1.f, .8f, .4f },   T_NONE, false, C_GRN, "open grass. herbs and rabbits." };
    KD[NK_THICKET]  = { "thicket",  '&', { 1.2f, 1.1f, .7f, .3f }, T_AXE,  false, RGBc(40, 170, 60), "dense trees. wood needs an axe." };
    KD[NK_POND]     = { "pond",     '~', { .6f, 1.2f, .5f, .5f },  T_ROD,  false, C_BLU, "still water. fish need a rod." };
    KD[NK_CRAG]     = { "crag",     '^', { .8f, 1.2f, 1.f, .5f },  T_PICK, false, RGBc(190, 170, 150), "broken rock. ore needs a pick." };
    KD[NK_CAVE]     = { "cave",     'O', { .9f, 1.3f, 1.2f, 1.f }, T_PICK, true,  C_MAG, "pitch dark. bring light, and a pick." };
    KD[NK_RUIN]     = { "ruin",     '#', { .6f, .3f, 1.1f, 1.4f }, T_NONE, false, C_ORG, "old stones. good for scavenging." };
    KD[NK_DEN]      = { "den",      '%', { 1.6f, 0, .4f, .6f },    T_NONE, false, C_RED, "something big sleeps here." };
    KD[NK_EXIT]     = { "path",     'X', { 0, 0, 0, 0 },           T_NONE, false, C_CYN, "a path out of this sector." };

    for (int k = 0; k < NK_N; k++) for (int a = 0; a < ACT_N; a++) DROPS[k][a].clear();
    drop(NK_CLEARING, HUNT, "rabbit pelt", 6); drop(NK_CLEARING, HUNT, "game meat", 5); drop(NK_CLEARING, HUNT, "feather", 2);
    drop(NK_CLEARING, GATHER, "herb", 7); drop(NK_CLEARING, GATHER, "wildflower", 4); drop(NK_CLEARING, GATHER, "amber", 1);
    drop(NK_CLEARING, EXPLORE, "map scrap", 6); drop(NK_CLEARING, EXPLORE, "curio", 2); drop(NK_CLEARING, EXPLORE, "old coin", 1);
    drop(NK_CLEARING, SCAV, "cloth", 4); drop(NK_CLEARING, SCAV, "scrap", 4); drop(NK_CLEARING, SCAV, "coin pouch", 1);
    drop(NK_THICKET, HUNT, "hide", 6); drop(NK_THICKET, HUNT, "game meat", 4); drop(NK_THICKET, HUNT, "antler", 3); drop(NK_THICKET, HUNT, "beast heart", 1);
    drop(NK_THICKET, GATHER, "wood", 8); drop(NK_THICKET, GATHER, "hardwood", 3); drop(NK_THICKET, GATHER, "amber", 1);
    drop(NK_THICKET, EXPLORE, "map scrap", 5); drop(NK_THICKET, EXPLORE, "curio", 2);
    drop(NK_THICKET, SCAV, "old tool", 2); drop(NK_THICKET, SCAV, "cloth", 3);
    drop(NK_POND, HUNT, "feather", 6); drop(NK_POND, HUNT, "game meat", 3);
    drop(NK_POND, GATHER, "fish", 7); drop(NK_POND, GATHER, "reed", 4); drop(NK_POND, GATHER, "eel", 2);
    drop(NK_POND, EXPLORE, "map scrap", 4); drop(NK_POND, EXPLORE, "curio", 2);
    drop(NK_POND, SCAV, "scrap", 4); drop(NK_POND, SCAV, "coin pouch", 1); drop(NK_POND, SCAV, "gem", 1);
    drop(NK_CRAG, HUNT, "goat horn", 4); drop(NK_CRAG, HUNT, "hide", 4); drop(NK_CRAG, HUNT, "feather", 2);
    drop(NK_CRAG, GATHER, "ore", 8); drop(NK_CRAG, GATHER, "silver ore", 2); drop(NK_CRAG, GATHER, "crystal", 1);
    drop(NK_CRAG, EXPLORE, "map scrap", 5); drop(NK_CRAG, EXPLORE, "curio", 2); drop(NK_CRAG, EXPLORE, "star chart", 1);
    drop(NK_CRAG, SCAV, "old tool", 3); drop(NK_CRAG, SCAV, "scrap", 3);
    drop(NK_CAVE, HUNT, "bat wing", 6); drop(NK_CAVE, HUNT, "chitin", 4); drop(NK_CAVE, HUNT, "fang", 1);
    drop(NK_CAVE, GATHER, "ore", 5); drop(NK_CAVE, GATHER, "glowcap", 4); drop(NK_CAVE, GATHER, "silver ore", 3); drop(NK_CAVE, GATHER, "crystal", 2);
    drop(NK_CAVE, EXPLORE, "curio", 4); drop(NK_CAVE, EXPLORE, "map scrap", 3); drop(NK_CAVE, EXPLORE, "star chart", 1);
    drop(NK_CAVE, SCAV, "old tool", 3); drop(NK_CAVE, SCAV, "coin pouch", 2); drop(NK_CAVE, SCAV, "gem", 1);
    drop(NK_RUIN, HUNT, "rat tail", 6); drop(NK_RUIN, HUNT, "chitin", 3);
    drop(NK_RUIN, GATHER, "herb", 4); drop(NK_RUIN, GATHER, "glowcap", 2);
    drop(NK_RUIN, EXPLORE, "curio", 5); drop(NK_RUIN, EXPLORE, "old coin", 2); drop(NK_RUIN, EXPLORE, "star chart", 1);
    drop(NK_RUIN, SCAV, "scrap", 5); drop(NK_RUIN, SCAV, "old tool", 3); drop(NK_RUIN, SCAV, "coin pouch", 3); drop(NK_RUIN, SCAV, "relic", 2);
    drop(NK_DEN, HUNT, "fang", 5); drop(NK_DEN, HUNT, "thick pelt", 4); drop(NK_DEN, HUNT, "hide", 3); drop(NK_DEN, HUNT, "beast heart", 1);
    drop(NK_DEN, EXPLORE, "map scrap", 3); drop(NK_DEN, EXPLORE, "curio", 1);
    drop(NK_DEN, SCAV, "scrap", 3); drop(NK_DEN, SCAV, "relic", 1); drop(NK_DEN, SCAV, "coin pouch", 1);
    drop(NK_OUTPOST, EXPLORE, "map scrap", 5); drop(NK_OUTPOST, EXPLORE, "curio", 1);

    BD[0] = { "woods",   { "woods", "wilds", "grove" },       { NK_THICKET, NK_THICKET, NK_CLEARING, NK_DEN, NK_POND, NK_CLEARING }, 'w', RGBc(40, 200, 70) };
    BD[1] = { "meadow",  { "meadow", "fields", "downs" },     { NK_CLEARING, NK_CLEARING, NK_POND, NK_DEN, NK_THICKET, NK_RUIN }, 'm', RGBc(170, 230, 60) };
    BD[2] = { "marsh",   { "marsh", "fen", "mire" },          { NK_POND, NK_POND, NK_THICKET, NK_RUIN, NK_CLEARING, NK_DEN }, 'f', RGBc(60, 170, 150) };
    BD[3] = { "crags",   { "crags", "peaks", "heights" },     { NK_CRAG, NK_CRAG, NK_CAVE, NK_DEN, NK_CLEARING, NK_RUIN }, 'c', RGBc(200, 180, 160) };
    BD[4] = { "caverns", { "hollows", "deeps", "caverns" },   { NK_CAVE, NK_CAVE, NK_CRAG, NK_RUIN, NK_CAVE, NK_DEN }, 'h', C_MAG };
    BD[5] = { "ruins",   { "ruins", "barrows", "remnants" },  { NK_RUIN, NK_RUIN, NK_CAVE, NK_CLEARING, NK_DEN, NK_CRAG }, 'r', C_ORG };
    BD[6] = { "coast",   { "coast", "shore", "strand" },      { NK_POND, NK_POND, NK_CRAG, NK_CLEARING, NK_RUIN, NK_DEN }, 's', C_BLU };
    BD[7] = { "ashland", { "ashlands", "cinders", "wastes" }, { NK_CRAG, NK_RUIN, NK_DEN, NK_CAVE, NK_CRAG, NK_RUIN }, 'a', C_RED };
}

// ---- sectors ----
static const int WORLD = 8, START_X = 3, START_Y = 4, MAXN = 16, MAXE = 40;
static const int DX[4] = { 0, 1, 0, -1 }, DY[4] = { -1, 0, 1, 0 };
struct Node { float x, y; int kind, level, exitDir; };
struct Sector { int nn = 0, ne = 0; Node n[MAXN]; int ea[MAXE], eb[MAXE]; int biome = 0, level = 1; char name[40]; };
static Sector g_sec[WORLD][WORLD];
static bool g_secGen[WORLD][WORLD];

static std::string secCode(int sx, int sy) { return fmt("%c%d", 'A' + sx, sy + 1); }

static bool segCross(float ax, float ay, float bx, float by, float cx, float cy, float dx, float dy) {
    auto orient = [](float px, float py, float qx, float qy, float rx, float ry) { float v = (qx - px) * (ry - py) - (qy - py) * (rx - px); return v > 1e-6f ? 1 : v < -1e-6f ? -1 : 0; };
    int o1 = orient(ax, ay, bx, by, cx, cy), o2 = orient(ax, ay, bx, by, dx, dy), o3 = orient(cx, cy, dx, dy, ax, ay), o4 = orient(cx, cy, dx, dy, bx, by);
    return o1 * o2 < 0 && o3 * o4 < 0;
}
static bool edgeOk(const Sector& S, int a, int b) {
    for (int e = 0; e < S.ne; e++) {
        int c = S.ea[e], d = S.eb[e];
        if ((c == a && d == b) || (c == b && d == a)) return false;
        if (c == a || c == b || d == a || d == b) continue;
        if (segCross(S.n[a].x, S.n[a].y, S.n[b].x, S.n[b].y, S.n[c].x, S.n[c].y, S.n[d].x, S.n[d].y)) return false;
    }
    return S.ne < MAXE;
}
static void addEdge(Sector& S, int a, int b) { S.ea[S.ne] = a; S.eb[S.ne] = b; S.ne++; }
static float nd2(const Sector& S, int a, int b) { float dx = (S.n[a].x - S.n[b].x) * 1.4f, dy = S.n[a].y - S.n[b].y; return dx * dx + dy * dy; }

static u32 g_seed = 0x5eed1234;
static void genSector(Sector& S, int sx, int sy) {
    Rng r(hash32(g_seed ^ (u32)(sx * 0x9E3779B1u) ^ (u32)(sy * 0x85EBCA77u)) | 1);
    bool start = sx == START_X && sy == START_Y;
    u32 hb = hash32(g_seed * 31 + (sx / 2) * 1013 + (sy / 2) * 7919);
    S.biome = start ? 0 : (r.f() < 0.3f ? r.range(0, BIOME_N - 1) : (int)(hb % BIOME_N));
    int d = tmax(abs(sx - START_X), abs(sy - START_Y));
    S.level = start ? 1 : 1 + d * 2 + r.range(0, 1);
    snprintf(S.name, sizeof S.name, "%s %s", ADJ[r.range(0, 15)], BD[S.biome].nouns[r.range(0, 2)]);
    S.nn = 0; S.ne = 0;
    int cells[15]; for (int i = 0; i < 15; i++) cells[i] = i;
    for (int i = 14; i > 0; i--) { int j = r.range(0, i); std::swap(cells[i], cells[j]); }
    int cnt = r.range(8, 11);
    for (int i = 0; i < cnt; i++) {
        int c = cells[i], cx = c % 5, cy = c / 5;
        Node n; n.x = 0.12f + (cx + 0.5f) / 5 * 0.76f + (r.f() - 0.5f) * 0.76f / 5 * 0.6f;
        n.y = 0.14f + (cy + 0.5f) / 3 * 0.72f + (r.f() - 0.5f) * 0.72f / 3 * 0.6f;
        n.kind = BD[S.biome].kinds[r.range(0, 5)]; n.level = start ? 1 + r.range(0, 1) : S.level + r.range(0, 2); n.exitDir = -1;
        S.n[S.nn++] = n;
    }
    int interior = S.nn;
    // spanning tree (Prim), then a few extra links that don't cross
    bool in[MAXN] = { true };
    for (int k = 1; k < interior; k++) {
        float best = 1e9f; int ba = 0, bb = 0;
        for (int a = 0; a < interior; a++) if (in[a]) for (int b = 0; b < interior; b++) if (!in[b]) { float dd = nd2(S, a, b); if (dd < best && edgeOk(S, a, b)) { best = dd; ba = a; bb = b; } }
        if (best > 1e8f) for (int a = 0; a < interior; a++) if (in[a]) for (int b = 0; b < interior; b++) if (!in[b]) { float dd = nd2(S, a, b); if (dd < best) { best = dd; ba = a; bb = b; } }
        addEdge(S, ba, bb); in[bb] = true;
    }
    for (int a = 0; a < interior; a++) {
        if (r.f() > 0.4f) continue;
        int bestB = -1; float best = 1e9f;
        for (int b = 0; b < interior; b++) if (b != a && edgeOk(S, a, b)) { float dd = nd2(S, a, b); if (dd < best) { best = dd; bestB = b; } }
        if (bestB >= 0 && best < 0.12f) addEdge(S, a, bestB);
    }
    if (start) {
        int bi = 0; float best = 1e9f;
        for (int i = 0; i < interior; i++) { float dx = S.n[i].x - 0.5f, dy = S.n[i].y - 0.5f; if (dx * dx + dy * dy < best) { best = dx * dx + dy * dy; bi = i; } }
        S.n[bi].kind = NK_TOWN; S.n[bi].level = 1;
    } else if (r.f() < 0.4f) {
        S.n[r.range(0, interior - 1)].kind = NK_OUTPOST;
    }
    for (int dir = 0; dir < 4; dir++) {
        int nx = sx + DX[dir], ny = sy + DY[dir];
        float t = 0.3f + r.f() * 0.4f;
        if (nx < 0 || ny < 0 || nx >= WORLD || ny >= WORLD) continue;
        Node n; n.kind = NK_EXIT; n.level = S.level; n.exitDir = dir;
        n.x = dir == 0 || dir == 2 ? t : dir == 1 ? 0.975f : 0.025f;
        n.y = dir == 1 || dir == 3 ? t : dir == 0 ? 0.04f : 0.96f;
        int id = S.nn; S.n[S.nn++] = n;
        int bestB = -1; float best = 1e9f;
        for (int b = 0; b < interior; b++) { float dd = nd2(S, id, b); if (dd < best && edgeOk(S, id, b)) { best = dd; bestB = b; } }
        if (bestB < 0) for (int b = 0; b < interior; b++) { float dd = nd2(S, id, b); if (dd < best) { best = dd; bestB = b; } }
        addEdge(S, id, bestB);
    }
}
static Sector& sector(int sx, int sy) {
    if (!g_secGen[sx][sy]) { genSector(g_sec[sx][sy], sx, sy); g_secGen[sx][sy] = true; }
    return g_sec[sx][sy];
}

// ---- saved state (plain old data, written to ascii.sav as is) ----
struct SectorProg { u8 visited; u8 pad[3]; u32 nodeVisited; u64 edgeRevealed; u8 charted[MAXN]; };
struct BuffSlot { int item, runs; };
struct Skill { int level; float xp; };
struct State {
    u32 magic, version, seed;
    char name[24];
    int level; float xp; int gold;
    Skill skill[ACT_N];
    int equip[SLOT_N];
    int inv[MAX_ITEMS];
    BuffSlot buffs[4]; int nbuff;
    int sx, sy, node;
    int traveling, travFrom, travTo; double travStart, travEnd;
    int running, alloc[ACT_N], repeat; double runStart, runEnd;
    int totalRuns;
    SectorProg sec[WORLD][WORLD];
    float hp, mp;   // added in save version 2 (version 1 saves load with both full)
};
static State st;
static const u32 SAVE_MAGIC = 0x41534331, SAVE_VERSION = 2;

// ---- combat (runtime only): a hunting run is a string of fights against the node's creature ----
struct DmgPop { double t; int v; bool onFoe, crit, miss; };
struct Combat {
    bool on = false, fled = false, big = false;
    const struct Creature* cr = nullptr;
    int foeHp = 0, foeMax = 0, foeLv = 0; float foeAtk = 0;
    double next = 0, spawnAt = 0, pHit = -9, fHit = -9, pAtk = -9, fAtk = -9, died = -9;
    int turn = 0, kills = 0, got[MAX_ITEMS] = {}, lastDrop = -1;
    DmgPop pops[10]; int npop = 0;
    int node = -1, sx = -1, sy = -1;
};
static Combat g_cb;
static void cbPop(double t, int v, bool onFoe, bool crit, bool miss) {
    if (g_cb.npop == 10) { for (int i = 1; i < 10; i++) g_cb.pops[i - 1] = g_cb.pops[i]; g_cb.npop--; }
    g_cb.pops[g_cb.npop++] = { t, v, onFoe, crit, miss };
}

// ---- runtime log ----
struct LogLine { std::string s; u32 col; };
static std::vector<LogLine> g_log;
static void logLine(u32 col, const std::string& s) { g_log.push_back({ s, col }); if (g_log.size() > 300) g_log.erase(g_log.begin()); }

// sounds (audio.h fills these in)
static void sfx(int id);
enum { SFX_CLICK, SFX_START, SFX_DONE, SFX_COIN, SFX_LEVEL, SFX_STEP, SFX_ERR, SFX_N };

static Sector& curSec() { return sector(st.sx, st.sy); }
static SectorProg& curProg() { return st.sec[st.sx][st.sy]; }
static const Node& curNode() { return curSec().n[st.node]; }

static float skillNeed(int l) { return 30.f * powf((float)l, 1.6f); }
static float charNeed(int l) { return 60.f * powf((float)l, 1.7f); }

static bool hasTagGear(int t) { for (int s = 0; s < SLOT_N; s++) if (st.equip[s] >= 0 && IT[st.equip[s]].tag == t) return true; return false; }
static bool buffActive(int type) { for (int i = 0; i < st.nbuff; i++) if (IT[st.buffs[i].item].bType == type) return true; return false; }
static bool hasTag(int t) { return hasTagGear(t) || (t == T_LIGHT && buffActive(BF_LIGHT)); }
static int buffPower(int a) { int s = 0; for (int i = 0; i < st.nbuff; i++) { const ItemDef& d = IT[st.buffs[i].item]; if (d.bType == BF_POWER && (d.bAct == a || d.bAct == -1)) s += d.bAmt; } return s; }
static float yieldMul() { float m = 1; for (int i = 0; i < st.nbuff; i++) { const ItemDef& d = IT[st.buffs[i].item]; if (d.bType == BF_YIELD) m += d.bAmt / 100.f; } return m; }
static float hasteMul() { float m = 1; for (int i = 0; i < st.nbuff; i++) { const ItemDef& d = IT[st.buffs[i].item]; if (d.bType == BF_HASTE) m *= 1 - d.bAmt / 100.f; } return m; }
static int focusMax() { int f = 3 + st.level / 2; for (int i = 0; i < st.nbuff; i++) { const ItemDef& d = IT[st.buffs[i].item]; if (d.bType == BF_FOCUS) f += d.bAmt; } return f; }
// health and mana (no combat): hunting wears down health, exploring and scavenging spend mana.
// Both come back slowly over time (faster when idle) and fully when you rest in a town.
// Low health halves hunt power; no mana halves explore and scavenge power.
static float hpMax() { return 30.f + 6.f * st.level; }
static float mpMax() { return 10.f + 3.f * st.level; }
static bool wounded() { return st.hp < hpMax() * .25f; }
static bool usesMana(int a) { return a == EXPLORE || a == SCAV; }
static int allocSum() { int s = 0; for (int a = 0; a < ACT_N; a++) s += st.alloc[a]; return s; }

// gear bonus to an activity at a node; tools only count fully where their tag is what the node needs
static int gearBonus(int a, int need) {
    int s = 0;
    for (int sl = 0; sl < SLOT_N; sl++) {
        int e = st.equip[sl]; if (e < 0) continue; const ItemDef& d = IT[e]; int b = d.bonus[a];
        if (a == GATHER && (d.tag == T_AXE || d.tag == T_PICK || d.tag == T_ROD)) b = need == d.tag ? b : need == T_NONE ? b / 2 : 0;
        s += b;
    }
    return s;
}
struct EffInfo { float eff = 0, power = 0; int skill = 0, gear = 0, buff = 0; std::string warn; };
static EffInfo effOf(int a, const Node& n) {
    EffInfo e; const KindDef& k = KD[n.kind];
    if (k.rich[a] <= 0) return e;
    int need = a == GATHER ? k.needGather : T_NONE;
    e.skill = st.skill[a].level; e.gear = gearBonus(a, need); e.buff = buffPower(a);
    float p = (float)(e.skill + e.gear + e.buff);
    if (need != T_NONE && !hasTag(need)) { p *= 0.25f; e.warn = fmt("needs %s", TAG_NAME[need]); }
    if (k.dark && !hasTag(T_LIGHT)) { p *= 0.35f; e.warn = e.warn.empty() ? "too dark" : e.warn + ", dark"; }
    if (a == HUNT && wounded()) { p *= 0.5f; e.warn = e.warn.empty() ? "wounded" : e.warn + ", wounded"; }
    if (usesMana(a) && st.mp < 1) { p *= 0.5f; e.warn = e.warn.empty() ? "no mana" : e.warn + ", no mana"; }
    e.power = p;
    e.eff = tclamp(p / (n.level + 1), 0.05f, 3.0f);
    return e;
}
static double runDuration(const Node& n) { return (12.0 + 1.5 * n.level) * hasteMul(); }
static bool nodeHasActs(const Node& n) { for (int a = 0; a < ACT_N; a++) if (KD[n.kind].rich[a] > 0) return true; return false; }
static bool isShop(const Node& n) { return n.kind == NK_TOWN || n.kind == NK_OUTPOST; }
static int shopTier() { const Node& n = curNode(); if (n.kind == NK_TOWN) return 2; if (n.kind == NK_OUTPOST) return tmin(5, 2 + curSec().level / 3); return 0; }

// incident edges of a node in their (fixed, per-node) reveal order
static std::vector<int> incident(const Sector& S, int node) {
    std::vector<int> v; for (int e = 0; e < S.ne; e++) if (S.ea[e] == node || S.eb[e] == node) v.push_back(e);
    std::sort(v.begin(), v.end(), [&](int a, int b) { return hash32(a * 977 + node * 31 + g_seed) < hash32(b * 977 + node * 31 + g_seed); });
    return v;
}
static int other(const Sector& S, int e, int node) { return S.ea[e] == node ? S.eb[e] : S.ea[e]; }
static bool edgeRevealed(const SectorProg& P, int e) { return (P.edgeRevealed >> e) & 1; }
static bool nodeSeen(const Sector& S, const SectorProg& P, int i) {
    if (P.nodeVisited >> i & 1) return true;
    for (int e = 0; e < S.ne; e++) if (edgeRevealed(P, e) && (S.ea[e] == i || S.eb[e] == i)) return true;
    return false;
}
// exploring a node raises its charted %; paths out of it appear as it crosses thresholds
static int revealPaths(int sx, int sy, int node) {
    Sector& S = sector(sx, sy); SectorProg& P = st.sec[sx][sy];
    std::vector<int> inc = incident(S, node); int m = (int)inc.size(), found = 0;
    for (int i = 0; i < m; i++) {
        bool open = S.n[node].kind == NK_EXIT || P.charted[node] >= 100 * i / m;
        if (open && !edgeRevealed(P, inc[i])) { P.edgeRevealed |= 1ull << inc[i]; found++; }
    }
    return found;
}

static void gainSkillXP(int a, float x) {
    Skill& s = st.skill[a]; s.xp += x;
    while (s.xp >= skillNeed(s.level)) { s.xp -= skillNeed(s.level); s.level++; logLine(actCol(a), fmt("%s skill is now %d", ACT_NAME[a], s.level)); sfx(SFX_LEVEL); }
    st.xp += x;
    while (st.xp >= charNeed(st.level)) { st.xp -= charNeed(st.level); st.level++; logLine(C_HI, fmt("you reached level %d (focus %d)", st.level, focusMax())); sfx(SFX_LEVEL); }
}

static void enterSector(int sx, int sy, int fromDir) {
    st.sx = sx; st.sy = sy; Sector& S = curSec(); SectorProg& P = curProg();
    int want = (fromDir + 2) % 4; st.node = 0;
    for (int i = 0; i < S.nn; i++) if (S.n[i].kind == NK_EXIT && S.n[i].exitDir == want) st.node = i;
    bool first = !P.visited; P.visited = 1; P.nodeVisited |= 1u << st.node; P.charted[st.node] = 100;
    revealPaths(sx, sy, st.node);
    logLine(BD[S.biome].col, fmt("%s %s %s (lv %d)", first ? "discovered" : "entered", secCode(sx, sy).c_str(), S.name, S.level));
}

static void arrive(int to) {
    st.traveling = 0; st.node = to;
    Sector& S = curSec(); SectorProg& P = curProg();
    for (int e = 0; e < S.ne; e++) if ((S.ea[e] == st.travFrom && S.eb[e] == to) || (S.eb[e] == st.travFrom && S.ea[e] == to)) P.edgeRevealed |= 1ull << e;
    bool first = !(P.nodeVisited >> to & 1); P.nodeVisited |= 1u << to;
    const Node& n = S.n[to];
    if (n.kind == NK_EXIT) { enterSector(st.sx + DX[n.exitDir], st.sy + DY[n.exitDir], n.exitDir); sfx(SFX_STEP); return; }
    revealPaths(st.sx, st.sy, to);
    if (first) logLine(KD[n.kind].col, fmt("found a %s (lv %d)", KD[n.kind].name, n.level));
    if (isShop(n) && (st.hp < hpMax() || st.mp < mpMax())) { st.hp = hpMax(); st.mp = mpMax(); logLine(C_GRN, "you rest a while. health and mana are full."); }
    sfx(SFX_STEP);
}

static bool canTravel(int to, std::string* why = nullptr) {
    if (st.traveling) { if (why) *why = "already on the move"; return false; }
    if (st.running) { if (why) *why = "stop your activity first"; return false; }
    Sector& S = curSec(); SectorProg& P = curProg();
    for (int e = 0; e < S.ne; e++) if (edgeRevealed(P, e) && ((S.ea[e] == st.node && S.eb[e] == to) || (S.eb[e] == st.node && S.ea[e] == to))) return true;
    if (why) *why = "no known path there";
    return false;
}
static void startTravel(int to) {
    Sector& S = curSec(); const Node& a = S.n[st.node]; const Node& b = S.n[to];
    float dx = (a.x - b.x) * 360, dy = (a.y - b.y) * 240, dist = sqrtf(dx * dx + dy * dy);
    float speed = 70.f + 4.f * (st.skill[EXPLORE].level + gearBonus(EXPLORE, T_NONE));
    st.traveling = 1; st.travFrom = st.node; st.travTo = to; st.travStart = g_now; st.travEnd = g_now + tmax(1.0f, dist / speed);
    sfx(SFX_CLICK);
}

static bool canStartRun(std::string* why = nullptr) {
    const Node& n = curNode();
    if (st.traveling) { if (why) *why = "you're on the move"; return false; }
    if (!nodeHasActs(n)) { if (why) *why = "nothing to do here"; return false; }
    if (allocSum() <= 0) { if (why) *why = "assign some focus points"; return false; }
    if (allocSum() > focusMax()) { if (why) *why = "too many points assigned"; return false; }
    return true;
}
static void startRun(double t0) {
    st.running = 1; st.runStart = t0; st.runEnd = t0 + runDuration(curNode());
    // each run starts a fresh tally of kills; a fight in progress carries over
    g_cb.kills = 0; memset(g_cb.got, 0, sizeof g_cb.got); g_cb.fled = wounded();
}

static void useBuff(int id) {
    if (st.inv[id] <= 0) return;
    for (int i = 0; i < st.nbuff; i++) if (st.buffs[i].item == id) { st.buffs[i].runs += IT[id].bRuns; st.inv[id]--; logLine(C_MAG, fmt("%s extended (%d runs)", IT[id].name.c_str(), st.buffs[i].runs)); sfx(SFX_CLICK); return; }
    if (st.nbuff >= 4) { logLine(C_RED, "you can't stack more than 4 buffs"); sfx(SFX_ERR); return; }
    st.buffs[st.nbuff++] = { id, IT[id].bRuns }; st.inv[id]--;
    logLine(C_MAG, fmt("used %s: %s", IT[id].name.c_str(), IT[id].desc.c_str())); sfx(SFX_CLICK);
}
static void equipItem(int id) {
    const ItemDef& d = IT[id]; if (d.kind != IK_GEAR || st.inv[id] <= 0) return;
    int old = st.equip[d.slot]; if (old >= 0) st.inv[old]++;
    st.equip[d.slot] = id; st.inv[id]--; logLine(C_TXT, fmt("equipped %s", d.name.c_str())); sfx(SFX_CLICK);
}
static void unequip(int slot) { int e = st.equip[slot]; if (e < 0) return; st.inv[e]++; st.equip[slot] = -1; logLine(C_DIM, fmt("unequipped %s", IT[e].name.c_str())); sfx(SFX_CLICK); }
static int sellPrice(int id) { const ItemDef& d = IT[id]; return d.kind == IK_MAT ? d.value : tmax(1, d.value / 3); }
static int sellAllMatsValue() { int s = 0; for (size_t i = 0; i < IT.size(); i++) if (IT[i].kind == IK_MAT) s += st.inv[i] * IT[i].value; return s; }
static void sellAllMats() {
    int s = sellAllMatsValue(); if (!s) return;
    for (size_t i = 0; i < IT.size(); i++) if (IT[i].kind == IK_MAT) st.inv[i] = 0;
    st.gold += s; logLine(C_YEL, fmt("sold all materials for %dg", s)); sfx(SFX_COIN);
}
static void sellOne(int id) { if (st.inv[id] <= 0) return; st.inv[id]--; int p = sellPrice(id); st.gold += p; logLine(C_YEL, fmt("sold %s for %dg", IT[id].name.c_str(), p)); sfx(SFX_COIN); }
static void buyItem(int id) {
    if (st.gold < IT[id].value) { logLine(C_RED, "not enough gold"); sfx(SFX_ERR); return; }
    st.gold -= IT[id].value; st.inv[id]++; logLine(C_YEL, fmt("bought %s for %dg", IT[id].name.c_str(), IT[id].value)); sfx(SFX_COIN);
}

// ---- creatures: what you hunt at a node (sprites from goochie's Guignol sheet) ----
struct Creature { const char* name; int spr; };
// Each node kind has a list of small creatures (live anywhere) and big beasts (only at nodes of level 4+).
// Sprites: Guignol 0-159, "more monsters" 320-335, "more creatures" 336-655 (all goochie's sheets).
static const int CR_MAX = 16, PLAYER_SPR = 340;
struct CreatureSet { Creature small[CR_MAX], big[CR_MAX]; };
static const CreatureSet CREATURES[NK_N] = {
    {}, {},
    { // clearing
      { { "duck", 72 }, { "hedgehog", 69 }, { "toad", 13 }, { "beetle", 97 }, { "boar", 71 }, { "rat", 480 }, { "fox", 481 }, { "wild goat", 482 }, { "sparrow", 496 }, { "crow", 499 }, { "snail", 562 }, { "spiny hog", 560 } },
      { { "centaur", 330 }, { "chimera", 333 }, { "unicorn", 483 }, { "wild horse", 484 }, { "scarecrow", 583 } } },
    { // thicket
      { { "boar", 71 }, { "bear", 91 }, { "owl", 92 }, { "wildcat", 93 }, { "spider", 68 }, { "monkey", 489 }, { "wolf", 491 }, { "crow", 499 }, { "tree ape", 593 }, { "moth", 447 } },
      { { "werewolf", 334 }, { "treant", 335 }, { "gorilla", 493 }, { "great bear", 587 }, { "wolf beast", 576 } } },
    { // pond
      { { "duck", 72 }, { "turtle", 73 }, { "frog", 49 }, { "toad", 32 }, { "snake", 90 }, { "heron", 497 }, { "eel", 529 }, { "pike", 530 }, { "jellyfish", 532 }, { "crab", 572 }, { "newt", 490 } },
      { { "marsh drake", 329 }, { "harpy", 323 }, { "bullfrog", 485 }, { "swordfish", 528 }, { "kraken", 535 }, { "lake serpent", 580 } } },
    { // crag
      { { "crag lynx", 33 }, { "rock crab", 30 }, { "golem", 131 }, { "goat imp", 88 }, { "tiger", 53 }, { "lizard", 488 }, { "mountain goat", 482 }, { "rock mole", 588 }, { "scorpion", 579 } },
      { { "griffin", 327 }, { "wyvern", 326 }, { "mammoth", 492 }, { "yeti", 403 }, { "stone golem", 409 }, { "phoenix", 498 } } },
    { // cave
      { { "bat", 130 }, { "spider", 68 }, { "slime", 112 }, { "shroom", 132 }, { "crawler", 151 }, { "cave bat", 502 }, { "grub", 596 }, { "blob", 567 }, { "glow jelly", 441 }, { "cave spider", 487 }, { "mushroom man", 570 } },
      { { "brood mother", 324 }, { "mantis", 325 }, { "beholder", 442 }, { "eye orb", 440 }, { "troll", 404 }, { "cyclops", 595 } } },
    { // ruin
      { { "skeleton", 109 }, { "ghost", 111 }, { "mimic", 133 }, { "wraith", 128 }, { "imp", 129 }, { "zombie", 433 }, { "kobold", 454 }, { "wisp", 435 }, { "box mimic", 566 }, { "ghoul", 452 }, { "goblin", 390 } },
      { { "hag", 320 }, { "bone knight", 321 }, { "mummy", 322 }, { "lich", 453 }, { "demon", 446 }, { "hooded shade", 448 }, { "genie", 434 } } },
    { // den
      { { "ogre", 108 }, { "tiger", 53 }, { "bear", 91 }, { "orc", 148 }, { "frog king", 52 }, { "orc brute", 400 }, { "hunchback", 405 }, { "goblin chief", 391 }, { "wolf", 491 } },
      { { "minotaur", 331 }, { "gargoyle", 328 }, { "hippogriff", 332 }, { "horned brute", 411 }, { "great ape", 412 }, { "dragon wyrm", 501 } } },
    {},
};
static int crCount(const Creature* c) { int n = 0; while (n < CR_MAX && c[n].name) n++; return n; }
static const Creature* nodeCreature(int sx, int sy, int node) {
    const Node& n = sector(sx, sy).n[node];
    const CreatureSet& C = CREATURES[n.kind];
    if (KD[n.kind].rich[HUNT] <= 0 || !C.small[0].name) return nullptr;
    u32 h = hash32(g_seed ^ (u32)(sx * 73 + sy * 911 + node * 7919));
    int nb = n.level >= 4 ? crCount(C.big) : 0;
    // high-level nodes lean towards the big beasts
    if (nb && (h >> 8) % 3 != 0) return &C.big[h % nb];
    return &C.small[h % crCount(C.small)];
}

static void completeRun() {
    Sector& S = curSec(); SectorProg& P = curProg(); const Node& n = S.n[st.node]; const KindDef& k = KD[n.kind];
    float ymul = yieldMul() * (P.charted[st.node] >= 100 ? 1.1f : 1.0f);
    for (int a = 0; a < ACT_N; a++) {
        int p = st.alloc[a]; if (!p || k.rich[a] <= 0) continue;
        EffInfo e = effOf(a, n);
        float expect = p * k.rich[a] * e.eff * (1 + 0.12f * n.level) * ymul;
        int cnt = (int)expect; if (g_rng.f() < expect - cnt) cnt++;
        int got[MAX_ITEMS] = { 0 }; int coins = 0;
        auto& tbl = DROPS[n.kind][a];
        const Creature* prey = a == HUNT ? nodeCreature(st.sx, st.sy, st.node) : nullptr;
        const LootTable* lt = prey ? lootOf(prey->name) : nullptr;
        int caught = 0;
        bool fought = lt && g_cb.on;
        if (fought) {
            // the fights already rolled the loot as each creature fell
            caught = g_cb.kills; for (int i = 0; i < MAX_ITEMS; i++) got[i] = g_cb.got[i];
            cnt = 0;
        } else if (lt) {
            // hunting: catches = expected finds / 1.5 (a catch drops about that many things), each catch rolls the creature's table
            float ex = expect / 1.5f; caught = (int)ex; if (g_rng.f() < ex - caught) caught++;
            for (int i = 0; i < caught; i++) for (auto& l : lt->lines) if (g_rng.f() < lootChance(l, e.eff)) { got[l.item]++; st.inv[l.item]++; }
            cnt = 0;
        }
        for (int i = 0; i < cnt && !tbl.empty(); i++) {
            float tot = 0; for (auto& t : tbl) tot += t.second * (IT[t.first].rare ? 0.4f + tmin(e.eff, 2.f) : 1.f);
            float r = g_rng.f() * tot; int pick = tbl[0].first;
            for (auto& t : tbl) { r -= t.second * (IT[t.first].rare ? 0.4f + tmin(e.eff, 2.f) : 1.f); if (r <= 0) { pick = t.first; break; } }
            got[pick]++; st.inv[pick]++;
        }
        std::string s;
        for (int i = 0; i < (int)IT.size(); i++) if (got[i]) { if (!s.empty()) s += ", "; s += fmt("%d %s", got[i], IT[i].name.c_str()); }
        if (a == EXPLORE) {
            int before = P.charted[st.node];
            int gain = (int)(p * 9 * tmin(e.eff, 1.5f) + 0.5f);
            P.charted[st.node] = (u8)tmin(100, before + tmax(1, gain));
            int found = revealPaths(st.sx, st.sy, st.node);
            if (P.charted[st.node] != before) { if (!s.empty()) s += ", "; s += fmt("charted %d%%", P.charted[st.node]); }
            if (found) s += fmt(", found %d path%s", found, found > 1 ? "s" : "");
        }
        (void)coins;
        float xp = p * (4.f + 2.f * n.level) * tmin(e.eff, 1.2f);
        if (fought) s = caught ? fmt("slew %d", caught) + (s.empty() ? "" : ", " + s) : g_cb.fled ? "too hurt to fight" : "no kills";
        else if (lt) s = caught ? fmt("caught %d", caught) + (s.empty() ? "" : ", " + s) : "got away";
        if (fought) xp *= 0.6f + 0.4f * tmin(caught, 3);
        logLine(actCol(a), fmt("%s%s x%d: %s  +%dxp", ACT_NAME[a], prey ? (std::string(" ") + prey->name).c_str() : "", p, s.empty() ? "nothing" : s.c_str(), (int)xp));
        gainSkillXP(a, xp);
        // hunting hurts (less when you're well equipped), exploring / scavenging burn mana
        if (a == HUNT && !fought) { float dmg = p * (1.5f + 0.8f * n.level) / tclamp(e.eff, .5f, 2.f); st.hp = tmax(0.f, st.hp - dmg); if (wounded()) logLine(C_RED, "you're wounded: hunt power halved until you heal"); }
        if (usesMana(a)) { st.mp = tmax(0.f, st.mp - 2.f * p); if (st.mp < 1) logLine(C_BLU, "out of mana: explore and scavenge halved until it returns"); }
    }
    for (int i = 0; i < st.nbuff;) {
        if (--st.buffs[i].runs <= 0) { logLine(C_DIM, fmt("%s wore off", IT[st.buffs[i].item].name.c_str())); st.buffs[i] = st.buffs[--st.nbuff]; }
        else i++;
    }
    st.totalRuns++;
    sfx(SFX_DONE);
}

// ---- combat simulation ----
// Fights happen whenever a run with hunt points assigned is going at a node with a creature.
// Turns alternate every 0.7s. Your hit = (3 + 2 x hunt power) x (0.6 + 0.2 x hunt points), +-20%, 10% crits.
// The foe: hp (12 + 10 x node level), hits (0.6 + 0.7 x level); big beasts x3 hp, x1.8 hits.
// Hunt gear also blocks a little. Each kill rolls the creature's loot table right away.
// Under 25% health you back off and rest until the next run.
static const double CB_TURN = 0.7;
static bool combatWanted() {
    return st.running && !st.traveling && st.alloc[HUNT] > 0 && nodeCreature(st.sx, st.sy, st.node) != nullptr;
}
static void cbSpawn(double t) {
    const Node& n = curNode(); const Creature* cr = nodeCreature(st.sx, st.sy, st.node);
    const CreatureSet& C = CREATURES[n.kind];
    g_cb.cr = cr; g_cb.big = cr >= C.big && cr < C.big + CR_MAX; g_cb.foeLv = n.level;
    g_cb.foeMax = (int)((12 + 10 * n.level) * (g_cb.big ? 3 : 1)); g_cb.foeHp = g_cb.foeMax;
    g_cb.foeAtk = (0.6f + 0.7f * n.level) * (g_cb.big ? 1.8f : 1.f);
    g_cb.turn = 0; g_cb.next = t + CB_TURN; g_cb.spawnAt = 0;
}
static void combatStep(double t) {
    if (g_cb.spawnAt > 0) { if (t >= g_cb.spawnAt) cbSpawn(t); else { g_cb.next = g_cb.spawnAt; return; } }
    if (g_cb.fled) { g_cb.next = t + CB_TURN; return; }
    EffInfo e = effOf(HUNT, curNode());
    if (g_cb.turn == 0) {
        g_cb.pAtk = t;
        if (g_rng.f() < 0.06f) cbPop(t, 0, true, false, true);
        else {
            bool crit = g_rng.f() < 0.10f;
            int dmg = tmax(1, (int)((3 + 2.f * e.power) * (0.6f + 0.2f * st.alloc[HUNT]) * (0.8f + 0.4f * g_rng.f()) * (crit ? 2 : 1) + .5f));
            g_cb.foeHp -= dmg; g_cb.fHit = t; cbPop(t, dmg, true, crit, false);
            if (g_cb.foeHp <= 0) {
                g_cb.foeHp = 0; g_cb.kills++; g_cb.died = t; g_cb.spawnAt = t + 1.2; g_cb.lastDrop = -1;
                if (const LootTable* lt = lootOf(g_cb.cr->name))
                    for (auto& l : lt->lines) if (g_rng.f() < lootChance(l, e.eff)) { g_cb.got[l.item]++; st.inv[l.item]++; g_cb.lastDrop = l.item; }
                g_cb.next = g_cb.spawnAt; return;
            }
        }
    } else {
        g_cb.fAtk = t;
        if (g_rng.f() < 0.10f) cbPop(t, 0, false, false, true);
        else {
            float block = gearBonus(HUNT, T_NONE) * 0.12f;
            int dmg = tmax(1, (int)(g_cb.foeAtk * (0.8f + 0.4f * g_rng.f()) - block + .5f));
            st.hp = tmax(0.f, st.hp - dmg); g_cb.pHit = t; cbPop(t, dmg, false, false, false);
            if (wounded()) { g_cb.fled = true; logLine(C_RED, fmt("the %s hurt you badly. you back off to rest.", g_cb.cr->name)); }
        }
    }
    g_cb.turn ^= 1; g_cb.next = t + CB_TURN;
}
// advance fights up to time t
static void combatAdvance(double t) {
    if (!combatWanted()) { g_cb.on = false; return; }
    if (!g_cb.on || g_cb.node != st.node || g_cb.sx != st.sx || g_cb.sy != st.sy) {
        g_cb = Combat(); g_cb.on = true; g_cb.node = st.node; g_cb.sx = st.sx; g_cb.sy = st.sy;
        g_cb.spawnAt = tmax(st.runStart, t - 1.0) + 0.5; g_cb.next = g_cb.spawnAt;
    }
    int guard = 0;
    while (g_cb.next <= t && guard++ < 100000) combatStep(g_cb.next);
}

static void regen(double dt) {
    if (dt <= 0) return; dt = tmin(dt, 3600.0);
    bool hunting = st.running && st.alloc[HUNT] > 0, casting = st.running && (st.alloc[EXPLORE] + st.alloc[SCAV]) > 0;
    st.hp = tmin(hpMax(), st.hp + (float)(hpMax() * (hunting && !g_cb.fled ? .004 : .01) * dt));
    st.mp = tmin(mpMax(), st.mp + (float)(mpMax() * (casting ? .004 : .01) * dt));
}
static double g_lastRegen = -1;
static void updateGame() {
    if (g_lastRegen >= 0) regen(g_now - g_lastRegen);
    g_lastRegen = g_now;
    if (st.traveling && g_now >= st.travEnd) arrive(st.travTo);
    int guard = 0;
    while (st.running && g_now >= st.runEnd && guard++ < 500) {
        double end = st.runEnd;
        combatAdvance(end);
        completeRun();
        if (allocSum() > focusMax()) { for (int a = ACT_N - 1; a >= 0 && allocSum() > focusMax(); a--) while (st.alloc[a] > 0 && allocSum() > focusMax()) st.alloc[a]--; }
        if (st.repeat && canStartRun()) startRun(end); else st.running = 0;
    }
    combatAdvance(g_now);
}

static void newGame() {
    memset(&st, 0, sizeof st);
    st.magic = SAVE_MAGIC; st.version = SAVE_VERSION; st.seed = g_seed;
    snprintf(st.name, sizeof st.name, "wanderer");
    st.level = 1; st.gold = 30; st.hp = hpMax(); st.mp = mpMax();
    for (int a = 0; a < ACT_N; a++) st.skill[a] = { 1, 0 };
    for (int s = 0; s < SLOT_N; s++) st.equip[s] = -1;
    st.equip[S_WEAPON] = itemId("sling"); st.equip[S_TOOL] = itemId("rusty hatchet"); st.equip[S_BOOTS] = itemId("torn sandals");
    st.inv[itemId("oil flask")] = 2; st.inv[itemId("trail ration")] = 1;
    st.sx = START_X; st.sy = START_Y;
    Sector& S = curSec(); SectorProg& P = curProg(); P.visited = 1;
    for (int i = 0; i < S.nn; i++) if (S.n[i].kind == NK_TOWN) st.node = i;
    P.nodeVisited = 1u << st.node; P.charted[st.node] = 100;
    revealPaths(st.sx, st.sy, st.node);
    st.alloc[HUNT] = 2; st.alloc[GATHER] = 1; st.repeat = 1;
    logLine(C_HI, "you wake up in town. the shop ($) is open.");
    logLine(C_TXT, "click a node on the map to walk there, then assign focus to activities.");
}

static std::string g_savePath = "ascii.sav";
static void saveGame() { FILE* f = fopen(g_savePath.c_str(), "wb"); if (!f) return; fwrite(&st, sizeof st, 1, f); fclose(f); }
static bool loadGame() {
    FILE* f = fopen(g_savePath.c_str(), "rb"); if (!f) return false;
    State t; size_t n = fread(&t, 1, sizeof t, f); fclose(f);
    bool v1 = t.magic == SAVE_MAGIC && t.version == 1 && n >= offsetof(State, hp) && n < sizeof t;
    if (!v1 && (n != sizeof t || t.magic != SAVE_MAGIC || t.version != SAVE_VERSION)) return false;
    st = t; g_seed = st.seed;
    if (v1) { st.version = SAVE_VERSION; st.hp = hpMax(); st.mp = mpMax(); }
    int runsBefore = st.totalRuns;
    updateGame();
    int done = st.totalRuns - runsBefore;
    logLine(C_HI, "welcome back.");
    if (done > 0) logLine(C_HI, fmt("while you were away you finished %d run%s.", done, done > 1 ? "s" : ""));
    return true;
}

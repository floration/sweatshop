#pragma once
// Game data and simulation: the 8x8 world of sectors, the node graph inside each sector,
// activities (assign focus points, wait, collect), gear, buffs, skills, shop. No combat.

enum { HUNT, GATHER, EXPLORE, SCAV, ACT_N };
static const char* ACT_NAME[ACT_N] = { "hunt", "gather", "explore", "scavenge" };
// goochie: passive skills (hunt / gather / explore / scavenge) are never coloured, anywhere
static u32 actCol(int a) { (void)a; return C_TXT; }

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
    int atk = 0;   // a weapon's attack value when set (otherwise hunt bonus x4)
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
    addBuff("focus tonic", 2, 80, BF_FOCUS, -1, 2, 3, "+2 energy for 3 runs");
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
    // swords: added at the end so older saves keep their item ids; tier 0 = not sold in shops (for now)
    addGear("sword", S_WEAPON, 0, 120, 0, 0, 0, 0, T_NONE, "plain and dependable"); IT.back().atk = 25;
    addGear("blade", S_WEAPON, 0, 260, 0, 0, 0, 0, T_NONE, "long, keen and heavy"); IT.back().atk = 53;
    addGear("falchion", S_WEAPON, 0, 190, 0, 0, 0, 0, T_NONE, "a curved chopping sword"); IT.back().atk = 39;
    initLoot();

    //            name        glyph  hunt  gath  expl  scav   gather needs  dark
    KD[NK_TOWN]     = { "town",     '$', { 0, 0, 0, 0 },           T_NONE, false, C_YEL, "a market and a well. the shop is open." };
    KD[NK_OUTPOST]  = { "outpost",  '$', { 0, 0, .6f, 0 },         T_NONE, false, C_ORG, "a trader's camp. the shop is open." };
    KD[NK_CLEARING] = { "clearing", '"', { .9f, 1.f, .8f, .4f },   T_NONE, false, C_GRN, "open grass. herbs and rabbits." };
    KD[NK_THICKET]  = { "thicket",  '&', { 1.2f, 1.1f, .7f, .3f }, T_AXE,  false, RGBc(40, 170, 60), "dense trees. wood needs an axe." };
    KD[NK_POND]     = { "pond",     '~', { .6f, 1.2f, .5f, .5f },  T_ROD,  false, C_BLU, "still water. fish need a rod." };
    KD[NK_CRAG]     = { "crag",     '^', { .8f, 1.2f, 1.f, .5f },  T_PICK, false, RGBc(190, 170, 150), "broken rock. ore needs a pick." };
    KD[NK_CAVE]     = { "cave",     'O', { .9f, 1.3f, 1.2f, 1.f }, T_PICK, true,  C_MAG, "pitch dark. bring light, and a pick." };
    KD[NK_RUIN]     = { "ruin",     '#', { .6f, .3f, 1.1f, 1.4f }, T_NONE, false, C_ORG, "old stones, half buried." };
    KD[NK_DEN]      = { "den",      '%', { 1.6f, 0, .4f, .6f },    T_NONE, false, C_RED, "something big sleeps here." };
    KD[NK_EXIT]     = { "path",     'X', { 0, 0, 0, 0 },           T_NONE, false, C_CYN, "a path out of this sector." };
    // scavenge is gone: no place offers it (the slot stays in the enum so saves keep their layout)
    for (int k = 0; k < NK_N; k++) KD[k].rich[SCAV] = 0;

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
static const int WORLD = 8, START_X = 3, START_Y = 4, MAXN = 32, MAXE = 64;   // nodeVisited is a u32 and edgeRevealed a u64, so these are the ceilings
static const int DX[4] = { 0, 1, 0, -1 }, DY[4] = { -1, 0, 1, 0 };
struct Node { float x, y; int kind, level, exitDir; };
// ed[e]: how likely each explore survey at either end is to find path e, in % (100 = always visible)
// a sector's look, set in the world editor's look tab: each entry is -1 (= from the biome) or a pattern number,
// a palette index (0..63) or, for the combat theme, a biome whose plants, rocks and blocks the combat map uses
enum { LK_WPAT, LK_WCOL, LK_MPAT, LK_MCOL, LK_MPLANT, LK_MROCK, LK_MBLOCK, LK_THEME, LK_RPAT, LK_RCOL, LK_RPLANT, LK_RLOW, LK_RROCK, LK_RBLOCK, LK_N };
enum { LKT_PAT, LKT_COL, LKT_THEME };
static const char* LK_KEY[LK_N] = { "worldpat", "worldcol", "mappat", "mapcol", "mapplant", "maprock", "mapblock", "theme", "fightpat", "fightcol", "fightplant", "fightgrass", "fightrock", "fightblock" };
static const char* LK_LABEL[LK_N] = { "world tile", "world colour", "map ground", "map colour", "map plants", "map rocks", "map blocks", "fight theme", "fight ground", "fight colour", "fight plants", "fight grass", "fight rocks", "fight blocks" };
static const int LK_TYPE[LK_N] = { LKT_PAT, LKT_COL, LKT_PAT, LKT_COL, LKT_COL, LKT_COL, LKT_COL, LKT_THEME, LKT_PAT, LKT_COL, LKT_COL, LKT_COL, LKT_COL, LKT_COL };
struct Sector {
    int nn = 0, ne = 0; Node n[MAXN]; int ea[MAXE], eb[MAXE]; u8 ed[MAXE]; int biome = 0, level = 1; char name[40];
    short look[LK_N];
    Sector() { for (int i = 0; i < LK_N; i++) look[i] = -1; }
};
static const int EDGE_DISC_DEF = 30;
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
static u32 g_seed = 0x5eed1234;
static void addEdge(Sector& S, int a, int b, int disc = EDGE_DISC_DEF) { S.ea[S.ne] = a; S.eb[S.ne] = b; S.ed[S.ne] = (u8)tclamp(disc, 1, 100); S.ne++; }
static float nd2(const Sector& S, int a, int b) { float dx = (S.n[a].x - S.n[b].x) * 1.4f, dy = S.n[a].y - S.n[b].y; return dx * dx + dy * dy; }

static void genSector(Sector& S, int sx, int sy) {
    Rng r(hash32(g_seed ^ (u32)(sx * 0x9E3779B1u) ^ (u32)(sy * 0x85EBCA77u)) | 1);
    bool start = sx == START_X && sy == START_Y;
    u32 hb = hash32(g_seed * 31 + (sx / 2) * 1013 + (sy / 2) * 7919);
    S.biome = start ? 0 : (r.f() < 0.3f ? r.range(0, BIOME_N - 1) : (int)(hb % BIOME_N));
    int d = tmax(abs(sx - START_X), abs(sy - START_Y));
    S.level = start ? 1 : 1 + d * 2 + r.range(0, 1);
    snprintf(S.name, sizeof S.name, "%s %s", ADJ[r.range(0, 15)], BD[S.biome].nouns[r.range(0, 2)]);
    for (char* p = S.name; *p; p++) if (p == S.name || p[-1] == ' ') *p = (char)toupper((u8)*p);   // a place name: Dusk Woods
    S.nn = 0; S.ne = 0;
    // a busy zone: 20-26 places scattered over an 8x4 grid of cells (one each), plus up to 4 exits = at most 30
    const int GX = 8, GY = 4, NC = GX * GY;
    int cells[NC]; for (int i = 0; i < NC; i++) cells[i] = i;
    for (int i = NC - 1; i > 0; i--) { int j = r.range(0, i); std::swap(cells[i], cells[j]); }
    int cnt = r.range(20, 26);
    for (int i = 0; i < cnt; i++) {
        int c = cells[i], cx = c % GX, cy = c / GX;
        Node n; n.x = 0.08f + (cx + 0.5f) / GX * 0.84f + (r.f() - 0.5f) * 0.84f / GX * 0.3f;
        n.y = 0.11f + (cy + 0.5f) / GY * 0.78f + (r.f() - 0.5f) * 0.78f / GY * 0.4f;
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
    } else if (r.f() < 0.6f) {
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

// ---- every place in the world has its own short name of plain dictionary words: "Pond of Frogs" ----
// The whole world is laid out once per seed; each kind of place hands out nouns from its own shuffled
// copy of NOUN, so no two ponds (or crags, ...) ever share one. Only if a kind ever ran out of nouns
// would a place get a one-word adjective in front ("Old Pond of Frogs"); with 256 nouns that doesn't happen.
static const char* NAME_NOUN[] = {
    "frogs", "death", "crows", "bones", "ash", "thorns", "whispers", "rot", "wolves", "rain", "ghosts", "salt", "moss", "flies", "sorrow", "iron",
    "smoke", "toads", "teeth", "ruin", "eels", "dust", "kings", "mist", "worms", "blood", "ravens", "silence", "hunger", "ice", "stones", "spiders",
    "lies", "mud", "rats", "fire", "tears", "owls", "snakes", "shadows", "hope", "fools", "beggars", "giants", "wasps", "leeches", "mercy", "plague",
    "storms", "shame", "echoes", "roots", "crowns", "knives", "slugs", "goats", "monks", "widows", "dreams", "fog", "beetles", "saints", "pigs", "thieves",
    "bats", "moths", "ants", "boars", "bears", "hounds", "foxes", "hares", "geese", "ducks", "herons", "swans", "vultures", "hawks", "eagles", "gulls",
    "crabs", "newts", "lizards", "toadstools", "mushrooms", "ferns", "reeds", "nettles", "brambles", "willows", "oaks", "pines", "birches", "apples", "plums", "berries",
    "honey", "milk", "bread", "wine", "ale", "cheese", "pearls", "gold", "silver", "copper", "tin", "coal", "glass", "amber", "salt", "chalk",
    "clay", "sand", "pebbles", "shells", "feathers", "skulls", "ribs", "claws", "horns", "fangs", "scales", "tails", "eyes", "hands", "hearts", "souls",
    "graves", "tombs", "bells", "candles", "lanterns", "ropes", "chains", "nails", "hammers", "axes", "swords", "spears", "shields", "arrows", "bows", "boots",
    "hats", "cloaks", "rags", "coins", "debts", "oaths", "vows", "songs", "prayers", "curses", "riddles", "secrets", "tricks", "games", "wars", "peace",
    "fear", "doubt", "greed", "pride", "envy", "rage", "joy", "grief", "regret", "luck", "fate", "time", "dusk", "dawn", "night", "winter",
    "summer", "autumn", "spring", "thunder", "lightning", "wind", "frost", "snow", "hail", "sleet", "floods", "drought", "embers", "cinders", "soot", "rust",
    "mold", "slime", "filth", "sweat", "spit", "lice", "fleas", "ticks", "maggots", "grubs", "snails", "mice", "moles", "badgers", "otters", "weasels",
    "stags", "deer", "rams", "bulls", "cows", "sheep", "horses", "mules", "donkeys", "cats", "dogs", "hens", "pigeons", "sparrows", "magpies", "jackdaws",
    "widowers", "orphans", "hermits", "pilgrims", "knights", "priests", "witches", "giants", "dwarves", "trolls", "goblins", "beasts", "devils", "angels", "liars", "drunks",
    "bandits", "sailors", "farmers", "miners", "hunters", "fishers", "smiths", "bakers", "butchers", "weavers", "tanners", "potters", "masons", "cooks", "maids", "brides",
    "crickets", "lambs", "kittens", "puppies", "acorns", "thistles", "roses", "lilies", "turnips", "onions", "beans", "barley",
    "oats", "hay", "straw", "smoke", "ghouls", "wraiths", "skeletons", "frogspawn", "tadpoles", "minnows", "trout", "pike", "carp", "cod", "oysters", "clams",
    "anchors", "anvils", "barrels", "baskets", "blankets", "bottles", "buckets", "buttons", "cages", "carts", "chairs", "chests", "clocks", "combs", "crosses", "cups",
    "dice", "dolls", "drums", "fiddles", "flags", "flutes", "forks", "harps", "helmets", "hooks", "jars", "jugs", "keys", "kettles", "ladders", "locks",
    "maps", "masks", "mirrors", "needles", "nets", "pans", "pipes", "plates", "pots", "rings", "saddles", "scissors", "sieves", "spoons", "stools", "tables",
    "tents", "thimbles", "torches", "trumpets", "wagons", "wheels", "whistles", "boats", "bridges", "chimneys", "doors", "fences", "gates", "huts", "mills", "towers",
    "walls", "wells", "windows", "barns", "castles", "chapels", "cellars", "kennels", "stables", "temples", "tunnels", "ditches", "furrows", "puddles", "ponds", "streams",
    "rivers", "lakes", "hills", "valleys", "cliffs", "caves", "dunes", "marshes", "meadows", "orchards", "gardens", "fields", "groves", "glades", "islands", "shores",
    "waves", "tides", "clouds", "stars", "moons", "comets", "rainbows", "puddles", "icicles", "dewdrops", "breezes", "gales", "whirlwinds", "quakes", "ashes", "sparks",
    "flames", "candlewax", "tallow", "lard", "butter", "eggs", "yolks", "porridge", "soup", "stew", "pies", "cakes", "biscuits", "sausages", "bacon", "ham",
    "mutton", "beef", "venison", "pickles", "herbs", "garlic", "pepper", "mustard", "vinegar", "sugar", "syrup", "jam", "cider", "mead", "rum", "gin",
    "tobacco", "pipes", "letters", "books", "scrolls", "ink", "quills", "paper", "stamps", "maps", "names", "numbers", "words", "stories", "lullabies", "jokes",
    "laughter", "screams", "sighs", "sobs", "snores", "howls", "growls", "hisses", "croaks", "chirps", "hoots", "barks", "bleats", "moans", "groans", "giggles",
    "kisses", "hugs", "slaps", "punches", "kicks", "bites", "scratches", "bruises", "scars", "wounds", "fevers", "coughs", "sneezes", "warts", "boils", "blisters",
    "itches", "aches", "cramps", "hiccups", "yawns", "naps", "sleep", "wakes", "funerals", "weddings", "feasts", "fasts", "markets", "fairs", "tournaments", "duels",
    "battles", "sieges", "raids", "ambushes", "truces", "treaties", "taxes", "tolls", "bribes", "fines", "rewards", "prizes", "gifts", "loans", "wages", "riches",
    "beggary", "famine", "plenty", "wealth", "poverty", "glory", "honour", "valour", "folly", "madness", "wisdom", "kindness", "cruelty", "malice", "spite", "patience",
    "courage", "cowardice", "loyalty", "treachery", "betrayal", "revenge", "forgiveness", "longing", "lust", "sloth", "gluttony", "wrath", "dread", "terror", "panic", "calm",
    "starlings", "robins", "wrens", "finches", "larks", "nightingales", "cuckoos", "woodpeckers", "kingfishers", "storks", "cranes", "pelicans", "parrots", "peacocks", "turkeys", "quails",
    "pheasants", "grouse", "partridges", "buzzards", "kestrels", "falcons", "condors", "albatrosses", "penguins", "seals", "walruses", "whales", "dolphins", "sharks", "squid", "octopuses",
    "jellyfish", "starfish", "urchins", "lobsters", "shrimp", "prawns", "mussels", "limpets", "barnacles", "salmon", "herring", "sardines", "mackerel", "tuna", "perch", "bream",
    "loaches", "catfish", "sturgeon", "frogfish", "salamanders", "tortoises", "turtles", "crocodiles", "adders", "vipers", "cobras", "pythons", "chameleons", "geckos", "iguanas", "skinks",
    "hornets", "bees", "bumblebees", "dragonflies", "damselflies", "butterflies", "caterpillars", "cockroaches", "earwigs", "centipedes", "millipedes", "scorpions", "termites", "locusts", "grasshoppers", "mosquitoes",
    "gnats", "midges", "weevils", "ladybirds", "fireflies", "glowworms", "woodlice", "silverfish", "squirrels", "chipmunks", "beavers", "hedgehogs", "porcupines", "rabbits", "voles", "shrews",
    "stoats", "ferrets", "minks", "martens", "wolverines", "lynxes", "panthers", "leopards", "tigers", "lions", "jackals", "hyenas", "baboons", "monkeys", "apes", "camels",
    "llamas", "yaks", "bison", "buffalo", "elk", "moose", "reindeer", "antelopes", "gazelles", "zebras", "giraffes", "elephants", "rhinos", "hippos", "boars", "piglets",
    "calves", "foals", "chicks", "ducklings", "goslings", "cubs", "pups", "fawns", "kids", "lambs", "orphans", "twins", "babies", "elders", "grandmothers", "uncles",
    "kings", "queens", "princes", "dukes", "barons", "lords", "ladies", "squires", "pages", "heralds", "jesters", "bards", "minstrels", "scribes", "clerks", "judges",
    "jailers", "hangmen", "executioners", "soldiers", "archers", "guards", "spies", "smugglers", "pirates", "outlaws", "rogues", "scoundrels", "cutthroats", "poachers", "beggars", "peddlers",
    "merchants", "bankers", "innkeepers", "brewers", "millers", "shepherds", "swineherds", "goatherds", "ploughmen", "reapers", "woodcutters", "carpenters", "coopers", "thatchers", "cobblers", "tailors",
    "barbers", "surgeons", "healers", "midwives", "alchemists", "wizards", "sorcerers", "prophets", "oracles", "nuns", "abbots", "bishops", "heretics", "martyrs", "zealots", "sinners" };
static const int NAME_NOUN_N = (int)(sizeof NAME_NOUN / sizeof NAME_NOUN[0]);
static const char* NAME_ADJ[] = { "old", "far", "low", "high", "lost", "dark", "cold", "red", "grey", "deep", "wild", "dead", "pale", "black", "little", "great" };
static u16 g_nameIdx[WORLD][WORLD][MAXN];   // index into nouns (+ NAME_NOUN_N * adjective + 1 if one is needed)
static u32 g_nameSeed = 0; static bool g_nameReady = false;
static void buildNodeNames() {
    g_nameReady = true; g_nameSeed = g_seed;
    // dedupe the noun list (a word listed twice must never give two places the same name)
    std::vector<int> base; std::set<std::string> uniq;
    for (int i = 0; i < NAME_NOUN_N; i++) if (uniq.insert(NAME_NOUN[i]).second) base.push_back(i);
    std::vector<int> order[NK_N]; int used[NK_N] = {};
    for (int k = 0; k < NK_N; k++) {
        order[k] = base; Rng r(hash32(g_seed ^ 0x6e616d65u ^ (u32)(k * 0x9E3779B1u)) | 1);
        for (int i = (int)order[k].size() - 1; i > 0; i--) std::swap(order[k][i], order[k][r.range(0, i)]);
    }
    // world order, shuffled too, so a kind running short would hit random places rather than one corner
    std::vector<int> slots; for (int s = 0; s < WORLD * WORLD; s++) slots.push_back(s);
    Rng r(hash32(g_seed ^ 0x51075u) | 1); for (int i = (int)slots.size() - 1; i > 0; i--) std::swap(slots[i], slots[r.range(0, i)]);
    for (int s : slots) {
        int sx = s / WORLD, sy = s % WORLD; Sector& S = sector(sx, sy);
        for (int i = 0; i < S.nn; i++) {
            int k = S.n[i].kind, u = used[k]++, n = (int)order[k].size();
            g_nameIdx[sx][sy][i] = (u16)(order[k][u % n] + NAME_NOUN_N * (u / n));
        }
    }
}
// hand-made worlds (the world editor, world.txt): sectors marked handmade come from the file, the rest
// are still generated; a place can carry its own name (empty = the generated "Pond of Frogs" one)
static bool g_handmade[WORLD][WORLD];
static std::string g_nodeNameOv[WORLD][WORLD][MAXN];
static bool g_editOn = false;   // the world editor is open (the game clock waits)
static std::string nodeName(int sx, int sy, int node, const char* kindNoun) {
    if (!g_nodeNameOv[sx][sy][node].empty()) return g_nodeNameOv[sx][sy][node];
    if (!g_nameReady || g_nameSeed != g_seed) buildNodeNames();
    int v = g_nameIdx[sx][sy][node], noun = v % NAME_NOUN_N, adj = v / NAME_NOUN_N;
    std::string s = std::string(adj ? NAME_ADJ[(adj - 1) % 16] : "") + (adj ? " " : "") + kindNoun + " of " + NAME_NOUN[noun];
    for (size_t i = 0; i < s.size(); i++) if ((i == 0 || s[i - 1] == ' ') && !(s.compare(i, 3, "of ") == 0 && i > 0)) s[i] = (char)toupper((u8)s[i]);
    return s;
}

// ---- world.txt: the hand-made world, written by the world editor (F2) ----
// Plain text, one thing per line:
//   sector D5 woods 1 "Dusk Woods"        code, biome, level, name
//   n 0.500 0.420 town 1 "Town of Hunger"  x y (0..1 across the sector map), kind, level, name ("" = generated)
//   e 0 3 30                               a path between the sector's places, by their order above, find chance %
//   look mapcol 179c43                     the sector's look (patterns by number, colours by palette hex, theme by biome)
// Only hand-made sectors are listed; every other sector stays generated.
static std::string g_worldPath = "world.txt";
// the built-in world: assets\world.txt baked into the exe by build.bat as a byte list
static const unsigned char WORLD_DATA_RAW[] = {
#include "world_data.inc"
0 };
static const char* WORLD_DATA = (const char*)WORLD_DATA_RAW;
// which border an exit sits on (exits always sit on the sector's edge)
static int exitDirAt(float x, float y) {
    float d[4] = { y, 1 - x, 1 - y, x }; int b = 0;
    for (int i = 1; i < 4; i++) if (d[i] < d[b]) b = i;
    return b;
}
static void snapExit(Node& n) {
    n.exitDir = exitDirAt(n.x, n.y);
    if (n.exitDir == 0) n.y = 0.04f; else if (n.exitDir == 2) n.y = 0.96f; else if (n.exitDir == 1) n.x = 0.975f; else n.x = 0.025f;
}
static std::string quoteName(const std::string& s) { std::string q = "\""; for (char c : s) if (c != '"' && c >= 32) q += c; return q + "\""; }
static std::string worldToText() {
    std::string o = "ascii world 1\n# made with the world editor (F2 in the game). sectors not listed here are generated.\n# e a b chance: a path between places a and b, found by chance% of explore surveys at either end (100 = always visible)\n";
    for (int y = 0; y < WORLD; y++) for (int x = 0; x < WORLD; x++) {
        if (!g_handmade[x][y]) continue;
        const Sector& S = sector(x, y);
        o += fmt("\nsector %s %s %d %s\n", secCode(x, y).c_str(), BD[S.biome].name, S.level, quoteName(S.name).c_str());
        for (int i = 0; i < S.nn; i++) { const Node& n = S.n[i]; o += fmt("n %.3f %.3f %s %d %s\n", n.x, n.y, KD[n.kind].name, n.level, quoteName(g_nodeNameOv[x][y][i]).c_str()); }
        for (int e = 0; e < S.ne; e++) o += fmt("e %d %d %d\n", S.ea[e], S.eb[e], (int)S.ed[e]);
        for (int k = 0; k < LK_N; k++) if (S.look[k] >= 0) {
            if (LK_TYPE[k] == LKT_COL) o += fmt("look %s %06x\n", LK_KEY[k], PAL_HEX[S.look[k]]);
            else if (LK_TYPE[k] == LKT_THEME) o += fmt("look %s %s\n", LK_KEY[k], BD[S.look[k]].name);
            else o += fmt("look %s %d\n", LK_KEY[k], (int)S.look[k]);
        }
    }
    return o;
}
// split a line into words, "quoted text" as one word
static std::vector<std::string> worldWords(const std::string& l) {
    std::vector<std::string> w; size_t i = 0;
    while (i < l.size()) {
        while (i < l.size() && (l[i] == ' ' || l[i] == '\t' || l[i] == '\r')) i++;
        if (i >= l.size()) break;
        if (l[i] == '"') { size_t j = l.find('"', i + 1); if (j == std::string::npos) j = l.size(); w.push_back(l.substr(i + 1, j - i - 1)); i = j + 1; }
        else { size_t j = i; while (j < l.size() && l[j] != ' ' && l[j] != '\t' && l[j] != '\r') j++; w.push_back(l.substr(i, j - i)); i = j; }
    }
    return w;
}
// reads a world file; returns how many sectors it set, or -1 (with a reason) if it isn't one
static int worldFromText(const std::string& txt, std::string& err) {
    if (txt.rfind("ascii world", 0) != 0) { err = "not an ascii world file"; return -1; }
    int count = 0, cx = -1, cy = -1, lineNo = 0; size_t p = 0;
    while (p <= txt.size()) {
        size_t q = txt.find('\n', p); if (q == std::string::npos) q = txt.size();
        std::string l = txt.substr(p, q - p); p = q + 1; lineNo++;
        auto w = worldWords(l); if (w.empty() || w[0][0] == '#') continue;
        if (w[0] == "sector" && w.size() >= 5) {
            int x = toupper((u8)w[1][0]) - 'A', y = atoi(w[1].c_str() + 1) - 1;
            if (x < 0 || y < 0 || x >= WORLD || y >= WORLD) { err = fmt("line %d: no sector %s", lineNo, w[1].c_str()); cx = -1; continue; }
            cx = x; cy = y; Sector& S = g_sec[x][y]; S = Sector(); g_secGen[x][y] = true; g_handmade[x][y] = true; count++;
            S.biome = 0; for (int b = 0; b < BIOME_N; b++) if (w[2] == BD[b].name) S.biome = b;
            S.level = tclamp(atoi(w[3].c_str()), 1, 99);
            snprintf(S.name, sizeof S.name, "%s", w[4].c_str());
            for (int i = 0; i < MAXN; i++) g_nodeNameOv[x][y][i].clear();
        } else if (w[0] == "n" && w.size() >= 5 && cx >= 0) {
            Sector& S = g_sec[cx][cy]; if (S.nn >= MAXN) { err = fmt("line %d: more than %d places in a sector", lineNo, MAXN); continue; }
            Node n; n.x = tclamp((float)atof(w[1].c_str()), 0.f, 1.f); n.y = tclamp((float)atof(w[2].c_str()), 0.f, 1.f);
            n.kind = NK_CLEARING; for (int k = 0; k < NK_N; k++) if (w[3] == KD[k].name) n.kind = k;
            n.level = tclamp(atoi(w[4].c_str()), 1, 99); n.exitDir = -1;
            if (n.kind == NK_EXIT) snapExit(n);
            g_nodeNameOv[cx][cy][S.nn] = w.size() >= 6 ? w[5] : "";
            S.n[S.nn++] = n;
        } else if (w[0] == "e" && w.size() >= 3 && cx >= 0) {
            Sector& S = g_sec[cx][cy]; int a = atoi(w[1].c_str()), b = atoi(w[2].c_str());
            if (a >= 0 && b >= 0 && a < S.nn && b < S.nn && a != b && S.ne < MAXE) addEdge(S, a, b, w.size() >= 4 ? atoi(w[3].c_str()) : EDGE_DISC_DEF);
        } else if (w[0] == "look" && w.size() >= 3 && cx >= 0) {
            Sector& S = g_sec[cx][cy];
            for (int k = 0; k < LK_N; k++) if (w[1] == LK_KEY[k]) {
                int v = -1;
                if (LK_TYPE[k] == LKT_COL) { u32 hx = (u32)strtoul(w[2].c_str(), nullptr, 16); for (int i = 0; i < 64; i++) if (PAL_HEX[i] == hx) v = i; }
                else if (LK_TYPE[k] == LKT_THEME) { for (int b = 0; b < BIOME_N; b++) if (w[2] == BD[b].name) v = b; }
                else v = atoi(w[2].c_str());
                S.look[k] = (short)v;
            }
        }
    }
    // the start sector must have somewhere to stand: an empty one stays generated
    if (g_handmade[START_X][START_Y] && g_sec[START_X][START_Y].nn == 0) { g_handmade[START_X][START_Y] = false; g_secGen[START_X][START_Y] = false; count--; err = "the start sector was empty, so it stays generated"; }
    g_nameReady = false;
    return count;
}
static bool readWholeFile(const std::string& path, std::string& out) {
    FILE* f = fopen(path.c_str(), "rb"); if (!f) return false;
    char buf[4096]; size_t k; out.clear(); while ((k = fread(buf, 1, sizeof buf, f)) > 0) out.append(buf, k); fclose(f); return true;
}
// at startup: world.txt next to the exe if there is one (the editor's own file), else the one built in
static void loadWorldAtStart(bool allowFile) {
    std::string txt, err, from;
    if (allowFile && readWholeFile(g_worldPath, txt)) from = g_worldPath;
    else if (WORLD_DATA && WORLD_DATA[0]) { txt = WORLD_DATA; from = "the built-in world"; }
    if (from.empty()) { LOG("world: all generated (no world.txt)"); return; }
    int n = worldFromText(txt, err);
    LOG("world: %d hand-made sectors from %s%s%s", n, from.c_str(), err.empty() ? "" : ": ", err.c_str());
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
    int autoEx;     // added in save version 3: auto-explore on
    int stat[6], statPts;   // added in save version 4: str dex agi vit int luk, and unspent points
    // added in save version 6: what you've found at each place, per activity (bit k = line k of that drop list)
    u16 found[WORLD][WORLD][MAXN][ACT_N];
    // added in save version 7: kills per bestiary entry (see beasts())
    u32 kills[256];
    // added in save version 9: lore lines read (bit per LORE entry; each unlocks once, ever)
    // (also from 9: found[..][HUNT] = which of the place's creatures exploring has turned up,
    //  found[..][EXPLORE] bit 0 = the place's dungeon entrance has been found)
    u32 lore[8];
    // added in save version 10: tools are permanent unlocks on the character, not gear (0 = not unlocked)
    u8 toolLv[4];
    // added in save version 11: your class and the ranks in its combat skill trees (5 trees, up to 12 skills each)
    u8 cls; u8 cskill[5][12];
};
static State st;
static const u32 SAVE_MAGIC = 0x41534331, SAVE_VERSION = 12;   // 5: zones hold up to 32 places (SectorProg grew); 6: + found; 7: + kills; 8: stats start at 1 (+100 pts); 9: + lore, exploring discovers
// how saves up to version 4 laid out a zone's progress (16 places): only used to read old saves
struct OldSectorProg { u8 visited; u8 pad[3]; u32 nodeVisited; u64 edgeRevealed; u8 charted[16]; };
struct OldTail { float hp, mp; int autoEx; int stat[6], statPts; };

// ---- core stats: every one starts at 5, each level gives 3 points to spend ----
enum { STR, DEX, AGI, VIT, INT_, LUK, STAT_N };
static const char* STAT_NAME[STAT_N] = { "str", "dex", "agi", "vit", "int", "luk" };
static const char* STAT_LONG[STAT_N] = { "strength", "dexterity", "agility", "vitality", "intelligence", "luck" };
static const int STAT_BASE = 1, STAT_PER_LEVEL = 3, STAT_START_PTS = 100;   // every stat starts at 1, with 100 points to spend
static int sv(int s) { return st.stat[s]; }
static int sx_(int s) { return st.stat[s] - STAT_BASE; }   // points above the starting 1
static bool raiseStat(int s) { if (st.statPts <= 0 || st.stat[s] >= 99) return false; st.stat[s]++; st.statPts--; return true; }

// ---- combat model (goochie's combat.txt: the classic six-stat model) ----
// STR: melee ATK, with a quadratic bonus at every 10 points (floor(STR/10)^2)
// AGI: FLEE (+1 a point) and ASPD (attack speed)
// VIT: max HP (+1% a point), HP regen, soft DEF (flat damage taken off every hit)
// INT: MATK (min/max), max SP (+1% a point), SP regen, soft MDEF
// DEX: HIT (+1 a point), ranged ATK, a little melee ATK, steadier weapon damage
// LUK: CRIT (LUK/3), a little ATK and FLEE, perfect dodge
// Elements and sizes: every foe has a size (weapons hit some sizes worse) and an element.
enum { WT_FIST, WT_DAGGER, WT_SWORD, WT_2HSWORD, WT_SPEAR, WT_AXE, WT_MACE, WT_STAFF, WT_BOW, WT_SLING, WT_N };
static const char* WT_NAME[WT_N] = { "fists", "dagger", "sword", "two-handed sword", "spear", "axe", "mace", "staff", "bow", "sling" };
enum { SZ_SMALL, SZ_MEDIUM, SZ_LARGE };
static const char* SZ_NAME[3] = { "small", "medium", "large" };
static const int SIZE_MOD[WT_N][3] = {   // % weapon damage against small / medium / large
    { 100, 100, 100 }, { 100, 75, 50 }, { 75, 100, 75 }, { 75, 75, 100 }, { 75, 75, 100 },
    { 50, 75, 100 }, { 75, 100, 100 }, { 100, 100, 100 }, { 100, 100, 75 }, { 100, 100, 75 } };
enum { EL_NEUTRAL, EL_WATER, EL_EARTH, EL_FIRE, EL_WIND, EL_N };
static const char* EL_NAME[EL_N] = { "neutral", "water", "earth", "fire", "wind" };
// attack element (row) against target element (column), level 1 targets: fire > earth > wind > water > fire
static const int ELEM_MOD[EL_N][EL_N] = {
    { 100, 100, 100, 100, 100 },
    { 100,  25, 100, 150,  50 },
    { 100, 100,  25,  50, 150 },
    { 100,  50, 150,  25, 100 },
    { 100, 150,  50, 100,  25 } };
static int weaponType() {
    int e = st.equip[S_WEAPON]; if (e < 0) return WT_FIST;
    const std::string& n = IT[e].name;
    if (n.find("sling") != std::string::npos) return WT_SLING;
    if (n.find("bow") != std::string::npos) return WT_BOW;
    if (n.find("knife") != std::string::npos || n.find("dagger") != std::string::npos) return WT_DAGGER;
    if (n.find("spear") != std::string::npos || n.find("lance") != std::string::npos) return WT_SPEAR;
    if (n.find("axe") != std::string::npos) return WT_AXE;
    if (n.find("mace") != std::string::npos || n.find("club") != std::string::npos) return WT_MACE;
    if (n.find("staff") != std::string::npos) return WT_STAFF;
    return WT_SWORD;
}
static bool rangedWeapon() { int w = weaponType(); return w == WT_BOW || w == WT_SLING; }
static int baseLv() { return st.level; }
// status ATK: melee leans on STR, ranged on DEX
static int statusAtk() {
    int L = baseLv() / 4, l3 = sv(LUK) / 3;
    return rangedWeapon() ? L + sv(STR) / 5 + sv(DEX) + l3 : L + sv(STR) + sv(DEX) / 5 + l3;
}
static int strBonus() { if (rangedWeapon()) return 0; int k = sv(STR) / 10; return k * k; }   // melee only: 25 at 50, 81 at 90
static int matkMin() { int k = sv(INT_) / 7; return sv(INT_) + k * k; }
static int matkMax() { int k = sv(INT_) / 5; return sv(INT_) + k * k; }
static int hitStat() { return baseLv() + sv(DEX); }
static int fleeStat() { return baseLv() + sv(AGI) + sv(LUK) / 10; }
static int critStat() { return 1 + sv(LUK) / 3; }                             // shown as a %, roughly 0.3 a point of LUK
static float perfectDodge() { return (1 + sv(LUK) / 10) / 100.f; }
static int aspdStat() { return tmin(190, (int)(150 + sv(AGI) * 0.4f + sv(DEX) * 0.1f)); }
static float attacksPerSec() { return 50.f / (200 - aspdStat()); }
static int softDefMin() { return sv(VIT) / 2 + (int)(sv(VIT) * 0.3f); }
static int softDefMax() { return sv(VIT) / 2 + tmax((int)(sv(VIT) * 0.3f), sv(VIT) * sv(VIT) / 150 - 1); }
static int softMdef() { return sv(INT_) + sv(VIT) / 5; }

// ---- runtime log ----
struct LogLine { std::string s; u32 col; };
static std::vector<LogLine> g_log;
static long long g_logTotal = 0;   // lines ever logged (the chat's log tab lights up when this moves)
static void logLine(u32 col, const std::string& s) { g_log.push_back({ s, col }); g_logTotal++; if (g_log.size() > 300) g_log.erase(g_log.begin()); }

// sounds (audio.h fills these in)
static void sfx(int id);
enum { SFX_CLICK, SFX_START, SFX_DONE, SFX_COIN, SFX_LEVEL, SFX_STEP, SFX_ERR, SFX_N };

static Sector& curSec() { return sector(st.sx, st.sy); }
static SectorProg& curProg() { return st.sec[st.sx][st.sy]; }
static const Node& curNode() { return curSec().n[st.node]; }

static float skillNeed(int l) { return 30.f * powf((float)l, 1.6f); }
static float charNeed(int l) { return 60.f * powf((float)l, 1.7f); }

// ---- tools: permanent unlocks on the character (the tools tab), each with a level that can be raised later ----
enum { TL_AXE, TL_PICK, TL_ROD, TOOL_N };
static const int TOOL_TAG[TOOL_N] = { T_AXE, T_PICK, T_ROD };
static const int TOOL_MAX_LV = 3;
static const char* TOOL_NAME[TOOL_N][TOOL_MAX_LV + 1] = {
    { "hatchet", "iron hatchet", "steel hatchet", "mithril hatchet" },
    { "pickaxe", "iron pickaxe", "steel pick", "mithril pick" },
    { "fishing rod", "fishing rod", "reel rod", "mithril rod" } };
static const char* TOOL_USE[TOOL_N] = { "chops wood in thickets", "mines ore in crags and caves", "fishes ponds" };
static const int TOOL_BONUS[TOOL_MAX_LV + 1] = { 0, 4, 10, 22 };   // gather power by tool level
static int toolForTag(int t) { for (int i = 0; i < TOOL_N; i++) if (TOOL_TAG[i] == t) return i; return -1; }
static bool hasTagGear(int t) {
    int ti = toolForTag(t); if (ti >= 0 && st.toolLv[ti] > 0) return true;
    for (int s = 0; s < SLOT_N; s++) if (st.equip[s] >= 0 && IT[st.equip[s]].tag == t) return true;
    return false;
}
static bool buffActive(int type) { for (int i = 0; i < st.nbuff; i++) if (IT[st.buffs[i].item].bType == type) return true; return false; }
static bool hasTag(int t) { return hasTagGear(t) || (t == T_LIGHT && buffActive(BF_LIGHT)); }
static int buffPower(int a) { int s = 0; for (int i = 0; i < st.nbuff; i++) { const ItemDef& d = IT[st.buffs[i].item]; if (d.bType == BF_POWER && (d.bAct == a || d.bAct == -1)) s += d.bAmt; } return s; }
static float yieldMul() { float m = 1; for (int i = 0; i < st.nbuff; i++) { const ItemDef& d = IT[st.buffs[i].item]; if (d.bType == BF_YIELD) m += d.bAmt / 100.f; } return m; }
static float hasteMul() { float m = 1; for (int i = 0; i < st.nbuff; i++) { const ItemDef& d = IT[st.buffs[i].item]; if (d.bType == BF_HASTE) m *= 1 - d.bAmt / 100.f; } return m; }
// "energy" in the UI (was focus): 1 at level 1, +1 every second level, plus energy buffs
static int focusMax() { int f = 1 + (st.level - 1) / 2; for (int i = 0; i < st.nbuff; i++) { const ItemDef& d = IT[st.buffs[i].item]; if (d.bType == BF_FOCUS) f += d.bAmt; } return f; }
// health and mana (no combat): hunting wears down health, exploring and scavenging spend mana.
// Both come back slowly over time (faster when idle) and fully when you rest in a town.
// Low health halves hunt power; no mana halves explore and scavenge power.
// HP and SP: a base that grows with level, times 1% a point of VIT / INT
static float hpMax() { float L = (float)st.level; return floorf((35.f + 7.f * L + 0.25f * L * L) * (1 + sv(VIT) / 100.f)); }
static float mpMax() { float L = (float)st.level; return floorf((10.f + 3.f * L) * (1 + sv(INT_) / 100.f)); }
static bool wounded() { return st.hp < hpMax() * .25f; }
static bool usesMana(int a) { return a == EXPLORE || a == SCAV; }
static int allocSum() { int s = 0; for (int a = 0; a < ACT_N; a++) s += st.alloc[a]; return s; }

// gear bonus to an activity at a node; tools only count fully where their tag is what the node needs
static int gearBonus(int a, int need) {
    int s = 0;
    for (int sl = 0; sl < SLOT_N; sl++) {
        int e = st.equip[sl]; if (e < 0) continue; const ItemDef& d = IT[e]; int b = d.bonus[a];
        if (sl == S_TOOL) continue;   // tools aren't gear any more (see the tools tab)
        if (a == GATHER && (d.tag == T_AXE || d.tag == T_PICK || d.tag == T_ROD)) b = need == d.tag ? b : need == T_NONE ? b / 2 : 0;
        s += b;
    }
    // tools: full bonus where the place needs that tool, half your best one where none is needed
    if (a == GATHER) {
        int best = 0;
        for (int i = 0; i < TOOL_N; i++) { int b = TOOL_BONUS[tmin((int)st.toolLv[i], TOOL_MAX_LV)]; b = need == TOOL_TAG[i] ? b : need == T_NONE ? b / 2 : 0; best = tmax(best, b); }
        s += best;
    }
    return s;
}
// ---- talents (hunt, gather, explore): levels 1..99, but a level only pays off at its milestones ----
// Each milestone is either a small power bump (power > 0) or a named unlock (power 0; placeholders for the
// perks and cross-talent synergies to come). A talent's power is the sum of the bumps reached.
struct TalentMs { int lv, power; const char* what; };
static const int TALENT_MAX = 99;
static const TalentMs TALENT_MS[ACT_N][20] = {
    {   // hunt
        { 1, 1, "you can hunt" }, { 3, 1, "" }, { 5, 2, "" }, { 8, 0, "tracking: see how big a pack is before you meet it" },
        { 10, 2, "" }, { 15, 0, "skinning: synergy with gather, more hides and bones" }, { 20, 3, "" }, { 25, 0, "big game: hit big beasts harder" },
        { 30, 3, "" }, { 40, 0, "ambush sense: synergy with explore, fewer ambushes" }, { 45, 4, "" }, { 55, 0, "trophies: rare drops from beasts you've killed 100 times" },
        { 60, 4, "" }, { 70, 0, "pack leader: fight packs of 5" }, { 75, 5, "" }, { 85, 0, "synergy with every talent at 85: a hunter's camp" },
        { 90, 5, "" }, { 99, 6, "master hunter" }, { 0, 0, nullptr } },
    {   // gather
        { 1, 1, "you can gather" }, { 3, 1, "" }, { 5, 2, "" }, { 8, 0, "keen eye: rare finds show in the node preview" },
        { 10, 2, "" }, { 15, 0, "herbalism: synergy with explore, find herbs while charting" }, { 20, 3, "" }, { 25, 0, "double haul: a chance at two of a find" },
        { 30, 3, "" }, { 40, 0, "field dressing: synergy with hunt, mats from kills" }, { 45, 4, "" }, { 55, 0, "deep veins: rare ores in crags and caves" },
        { 60, 4, "" }, { 70, 0, "tool care: tools never slow down" }, { 75, 5, "" }, { 85, 0, "synergy with every talent at 85: a gatherer's cache" },
        { 90, 5, "" }, { 99, 6, "master gatherer" }, { 0, 0, nullptr } },
    {   // explore
        { 1, 1, "you can explore" }, { 3, 1, "" }, { 5, 2, "" }, { 8, 0, "pathfinder: hidden paths are found more often" },
        { 10, 2, "" }, { 15, 0, "lore keeper: synergy with gather, lore turns up sooner" }, { 20, 3, "" }, { 25, 0, "fast feet: walk between places quicker" },
        { 30, 3, "" }, { 40, 0, "scout: synergy with hunt, see a place's creatures from next door" }, { 45, 4, "" }, { 55, 0, "dungeon delver: dungeon entrances found sooner" },
        { 60, 4, "" }, { 70, 0, "cartographer: whole sectors chart faster" }, { 75, 5, "" }, { 85, 0, "synergy with every talent at 85: a hidden waypoint" },
        { 90, 5, "" }, { 99, 6, "master explorer" }, { 0, 0, nullptr } },
    { { 0, 0, nullptr } },   // scavenge (gone)
};
static int talentPower(int a) {
    int p = 0, lv = st.skill[a].level;
    for (const TalentMs* m = TALENT_MS[a]; m->what; m++) if (m->lv <= lv) p += m->power;
    return p;
}
struct EffInfo { float eff = 0, power = 0; int skill = 0, gear = 0, buff = 0; std::string warn; };
static EffInfo effOf(int a, const Node& n) {
    EffInfo e; const KindDef& k = KD[n.kind];
    if (k.rich[a] <= 0) return e;
    int need = a == GATHER ? k.needGather : T_NONE;
    e.skill = talentPower(a); e.gear = gearBonus(a, need); e.buff = buffPower(a);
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
// paths out of a place: a path at 100% chance is always visible, an exit shows all its paths, a fully charted
// place shows all of them, and otherwise each explore survey here (survey = true) rolls every hidden path's own
// chance (Sector::ed, set in the world editor). A place you stand at never leaves you stranded: if none of
// its paths is known yet, the easiest one to find shows up.
static int revealPaths(int sx, int sy, int node, bool survey = false) {
    Sector& S = sector(sx, sy); SectorProg& P = st.sec[sx][sy];
    std::vector<int> inc = incident(S, node); int m = (int)inc.size(), found = 0, known = 0;
    for (int i = 0; i < m; i++) {
        int e = inc[i]; if (edgeRevealed(P, e)) { known++; continue; }
        bool open = S.n[node].kind == NK_EXIT || P.charted[node] >= 100 || S.ed[e] >= 100 || (survey && g_rng.f() * 100 < S.ed[e]);
        if (open) { P.edgeRevealed |= 1ull << e; found++; known++; }
    }
    if (!known && m) { int b = inc[0]; for (int e : inc) if (S.ed[e] > S.ed[b]) b = e; P.edgeRevealed |= 1ull << b; found++; }
    return found;
}
static bool pathsHidden(int sx, int sy, int node) {
    Sector& S = sector(sx, sy); const SectorProg& P = st.sec[sx][sy];
    for (int e : incident(S, node)) if (!edgeRevealed(P, e)) return true;
    return false;
}

static void gainSkillXP(int a, float x) {
    Skill& s = st.skill[a]; s.xp += x;
    while (s.level < TALENT_MAX && s.xp >= skillNeed(s.level)) {
        s.xp -= skillNeed(s.level); s.level++; logLine(actCol(a), fmt("%s talent is now %d", ACT_NAME[a], s.level)); sfx(SFX_LEVEL);
        for (const TalentMs* m = TALENT_MS[a]; m->what; m++) if (m->lv == s.level) logLine(C_YEL, m->power ? fmt("%s %d: +%d %s power", ACT_NAME[a], m->lv, m->power, ACT_NAME[a]) : fmt("%s %d unlocked: %s", ACT_NAME[a], m->lv, m->what));
    }
    if (s.level >= TALENT_MAX) s.xp = 0;
    st.xp += x;
    while (st.xp >= charNeed(st.level)) { st.xp -= charNeed(st.level); st.level++; st.statPts += STAT_PER_LEVEL; logLine(C_HI, fmt("you reached level %d (energy %d, +%d stat points)", st.level, focusMax(), STAT_PER_LEVEL)); sfx(SFX_LEVEL); }
}

static void enterSector(int sx, int sy, int fromDir) {
    st.sx = sx; st.sy = sy; Sector& S = curSec(); SectorProg& P = curProg();
    int want = (fromDir + 2) % 4; st.node = 0;
    for (int i = 0; i < S.nn; i++) if (S.n[i].kind == NK_EXIT && S.n[i].exitDir == want) st.node = i;
    bool first = !P.visited; P.visited = 1; P.nodeVisited |= 1u << st.node; P.charted[st.node] = 100;
    revealPaths(sx, sy, st.node);
    logLine(BD[S.biome].col, fmt("%s %s %s", first ? "discovered" : "entered", secCode(sx, sy).c_str(), S.name));
}

static void arrive(int to) {
    st.traveling = 0; st.node = to;
    Sector& S = curSec(); SectorProg& P = curProg();
    for (int e = 0; e < S.ne; e++) if ((S.ea[e] == st.travFrom && S.eb[e] == to) || (S.eb[e] == st.travFrom && S.ea[e] == to)) P.edgeRevealed |= 1ull << e;
    bool first = !(P.nodeVisited >> to & 1); P.nodeVisited |= 1u << to;
    const Node& n = S.n[to];
    if (n.kind == NK_EXIT) {
        int tx = st.sx + DX[n.exitDir], ty = st.sy + DY[n.exitDir];
        if (tx < 0 || ty < 0 || tx >= WORLD || ty >= WORLD || sector(tx, ty).nn == 0) { logLine(C_DIM, "the path ends here. that land isn't built yet."); return; }
        enterSector(tx, ty, n.exitDir); sfx(SFX_STEP); return;
    }
    revealPaths(st.sx, st.sy, to);
    if (first) logLine(KD[n.kind].col, fmt("found %s (a %s)", nodeName(st.sx, st.sy, to, KD[n.kind].name).c_str(), KD[n.kind].name));
    if (isShop(n) && (st.hp < hpMax() || st.mp < mpMax())) { st.hp = hpMax(); st.mp = mpMax(); logLine(C_GRN, "you rest a while. health and mana are full."); }
    sfx(SFX_STEP);
}

// multi-stop walks: the shortest way over known paths, only through places you've already been
// (never through a sector exit). runtime only; a save mid-route just finishes the current leg.
static int g_route[MAXN], g_routeN = 0, g_routeI = 0;
static int findRoute(int from, int to, int* out) {
    Sector& S = curSec(); SectorProg& P = curProg();
    if (from == to) return 0;
    float d[MAXN]; int prev[MAXN]; bool done[MAXN];
    for (int i = 0; i < S.nn; i++) { d[i] = 1e30f; prev[i] = -1; done[i] = false; }
    d[from] = 0;
    for (;;) {
        int u = -1; for (int i = 0; i < S.nn; i++) if (!done[i] && d[i] < 1e29f && (u < 0 || d[i] < d[u])) u = i;
        if (u < 0 || u == to) break;
        done[u] = true;
        if (u != from && (!(P.nodeVisited >> u & 1) || S.n[u].kind == NK_EXIT)) continue;   // can't pass through it
        for (int e = 0; e < S.ne; e++) {
            if (!edgeRevealed(P, e)) continue;
            int v = S.ea[e] == u ? S.eb[e] : S.eb[e] == u ? S.ea[e] : -1; if (v < 0 || done[v]) continue;
            float dx = (S.n[u].x - S.n[v].x) * 360, dy = (S.n[u].y - S.n[v].y) * 240, nd = d[u] + sqrtf(dx * dx + dy * dy);
            if (nd < d[v]) { d[v] = nd; prev[v] = u; }
        }
    }
    if (prev[to] < 0) return 0;
    int n = 0; for (int v = to; v != from; v = prev[v]) n++;
    int k = n; for (int v = to; v != from; v = prev[v]) out[--k] = v;
    return n;
}
// where a new walk would start from: here, or the end of the leg you're on
static int routeFrom() { return st.traveling ? st.travTo : st.node; }
static bool canTravel(int to, std::string* why = nullptr) {
    if (st.running) { if (why) *why = "stop your activity first"; return false; }
    if (st.traveling && (st.autoEx || curSec().n[st.travTo].kind == NK_EXIT)) { if (why) *why = "already on the move"; return false; }
    int tmp[MAXN]; if (to != routeFrom() && findRoute(routeFrom(), to, tmp) > 0) return true;
    if (why) *why = "no known path there";
    return false;
}
// walking to a place you've never been (a "?"), you stop just short of it for a moment while it shows what it is
static const double REVEAL_PAUSE = 1.2;
static bool travelReveals() {
    const Node& b = curSec().n[st.travTo];
    return st.traveling && b.kind != NK_EXIT && !(curProg().nodeVisited >> st.travTo & 1);
}
static void startTravelAt(int to, double t0) {
    Sector& S = curSec(); const Node& a = S.n[st.node]; const Node& b = S.n[to];
    float dx = (a.x - b.x) * 360, dy = (a.y - b.y) * 240, dist = sqrtf(dx * dx + dy * dy);
    float speed = 70.f + 4.f * (talentPower(EXPLORE) + gearBonus(EXPLORE, T_NONE));
    st.traveling = 1; st.travFrom = st.node; st.travTo = to; st.travStart = t0; st.travEnd = t0 + tmax(1.0f, dist / speed);
    if (travelReveals()) st.travEnd += REVEAL_PAUSE;
    sfx(SFX_CLICK);
}
static void startTravel(int to) {
    g_routeN = findRoute(routeFrom(), to, g_route); g_routeI = 0;
    if (g_routeN <= 0) return;
    if (st.traveling) { sfx(SFX_CLICK); return; }   // the new route starts when this leg ends
    startTravelAt(g_route[g_routeI++], g_now);
}
static int routeDest() { return g_routeN > 0 ? g_route[g_routeN - 1] : st.travTo; }
static int routeStopsLeft() { return g_routeN > 0 ? g_routeN - g_routeI : 0; }

static bool canStartRun(std::string* why = nullptr) {
    const Node& n = curNode();
    if (st.traveling) { if (why) *why = "you're on the move"; return false; }
    if (!nodeHasActs(n)) { if (why) *why = "nothing to do here"; return false; }
    if (allocSum() <= 0) { if (why) *why = "assign some energy"; return false; }
    if (allocSum() > focusMax()) { if (why) *why = "too many points assigned"; return false; }
    return true;
}
static double sceneBuild(double t0);
static void startRun(double t0) {
    st.running = 1; st.runStart = t0; st.runEnd = t0 + sceneBuild(t0);
}

static void useBuff(int id) {
    if (st.inv[id] <= 0) return;
    for (int i = 0; i < st.nbuff; i++) if (st.buffs[i].item == id) { st.buffs[i].runs += IT[id].bRuns; st.inv[id]--; logLine(C_MAG, fmt("%s extended (%d runs)", IT[id].name.c_str(), st.buffs[i].runs)); sfx(SFX_CLICK); return; }
    if (st.nbuff >= 4) { logLine(C_RED, "you can't stack more than 4 buffs"); sfx(SFX_ERR); return; }
    st.buffs[st.nbuff++] = { id, IT[id].bRuns }; st.inv[id]--;
    logLine(C_MAG, fmt("used %s: %s", IT[id].name.c_str(), IT[id].desc.c_str())); sfx(SFX_CLICK);
}
// old tool items (the hatchets, picks and rods that used to be gear) turn into tool unlocks:
// tier 0-2 = level 1, tier 3-4 = level 2, tier 5 = level 3
static void convertToolItems() {
    auto absorb = [&](int id) {
        const ItemDef& d = IT[id]; int ti = toolForTag(d.tag); if (ti < 0) return;
        int lv = d.tier >= 5 ? 3 : d.tier >= 3 ? 2 : 1;
        if (lv > st.toolLv[ti]) { st.toolLv[ti] = (u8)lv; logLine(C_CYN, fmt("your %s is now a tool: %s (tools tab)", d.name.c_str(), TOOL_NAME[ti][lv])); }
    };
    if (st.equip[S_TOOL] >= 0) { absorb(st.equip[S_TOOL]); st.equip[S_TOOL] = -1; }
    for (size_t i = 0; i < IT.size(); i++) if (IT[i].kind == IK_GEAR && IT[i].slot == S_TOOL && st.inv[i] > 0) { absorb((int)i); st.inv[i] = 0; }
}
static void equipItem(int id) {
    if (IT[id].kind == IK_GEAR && IT[id].slot == S_TOOL) { convertToolItems(); return; }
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
    st.gold += s; logLine(C_MONEY, fmt("sold all materials for %dg", s)); sfx(SFX_COIN);
}
static void sellOne(int id) { if (st.inv[id] <= 0) return; st.inv[id]--; int p = sellPrice(id); st.gold += p; logLine(C_MONEY, fmt("sold %s for %dg", IT[id].name.c_str(), p)); sfx(SFX_COIN); }
static void buyItem(int id) {
    if (st.gold < IT[id].value) { logLine(C_RED, "not enough gold"); sfx(SFX_ERR); return; }
    st.gold -= IT[id].value; st.inv[id]++; logLine(C_MONEY, fmt("bought %s for %dg", IT[id].name.c_str(), IT[id].value)); sfx(SFX_COIN);
}

// ---- creatures: what you hunt at a node (sprites from goochie's Guignol sheet) ----
struct Creature { const char* name; int spr; };
// Each node kind has a list of small creatures (live anywhere) and big beasts (only at nodes of level 4+).
// Sprites: Guignol 0-159, "more monsters" 320-335, "more creatures" 336-655 (all goochie's sheets).
static const int CR_MAX = 16, PLAYER_SPR = SPR_N - 1;   // goochie's player model, the sprite sheet's last slot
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
// the bestiary: every distinct creature once (by name), in table order, with where it lives
struct Beast { const char* name; int spr; bool big; u32 kinds; };
static const std::vector<Beast>& beasts() {
    static std::vector<Beast> v;
    if (v.empty())
        for (int pass = 0; pass < 2; pass++)
            for (int k = 0; k < NK_N; k++) {
                const Creature* c = pass ? CREATURES[k].big : CREATURES[k].small;
                for (int i = 0; i < crCount(c); i++) {
                    int f = -1;
                    for (int j = 0; j < (int)v.size(); j++) if (!strcmp(v[j].name, c[i].name)) f = j;
                    if (f < 0) { v.push_back({ c[i].name, c[i].spr, pass == 1, 0u }); f = (int)v.size() - 1; }
                    v[f].kinds |= 1u << k;
                }
            }
    return v;
}
static int beastIdx(const Creature* c) {
    if (!c) return -1;
    const auto& v = beasts();
    for (int j = 0; j < (int)v.size() && j < 256; j++) if (!strcmp(v[j].name, c->name)) return j;
    return -1;
}
// ---- creature pools ----
// Every place has a fixed population: a few species, each with a head count (say 60 toads, 25 frogs and
// 5 herons). What you run into is drawn by head count, so 90 of one and 10 of another is a 90% / 10% split.
// A run is cut into ticks, and every tick has a chance of an encounter that grows with the total population.
// The balancing knobs:
static const int   POOL_MIN_SPECIES = 2, POOL_MAX_SPECIES = 5;   // species living at one place
static const int   POOL_POP_MIN = 15, POOL_POP_MAX = 140;       // total head count range (scaled up a bit by level)
static const float TICK_POP_FULL = 150.f;                       // a population this big gives the top tick chance
static const float TICK_CHANCE_MIN = .08f, TICK_CHANCE_MAX = .75f;
static const float TICK_HUNT_MUL = 1.f, TICK_WORK_MUL = .25f;   // hunting looks for trouble; work only gets ambushed
static const int   HUNT_TICKS = 4;                              // ticks spent searching at each hunt stop (each can add a foe)
struct PoolEntry { const Creature* cr; bool big; int n; };
struct NodePool { PoolEntry e[POOL_MAX_SPECIES + 1]; int ne = 0, total = 0; };
static NodePool nodePool(int sx, int sy, int node) {
    NodePool P; const Node& n = sector(sx, sy).n[node];
    const CreatureSet& C = CREATURES[n.kind];
    if (KD[n.kind].rich[HUNT] <= 0 || !C.small[0].name) return P;
    u32 h = hash32(g_seed ^ (u32)(sx * 73 + sy * 911 + node * 7919));
    auto rnd = [&]() { h = hash32(h + 0x9e3779b9u); return h; };
    int ns = crCount(C.small), want = POOL_MIN_SPECIES + (int)(rnd() % (POOL_MAX_SPECIES - POOL_MIN_SPECIES + 1));
    want = tmin(want, ns);
    // total head count for the place, then split it with falling shares so one species dominates
    int total = POOL_POP_MIN + (int)(rnd() % (POOL_POP_MAX - POOL_POP_MIN + 1)); total = (int)(total * (1 + .05f * n.level));
    int picked[CR_MAX], np = 0;
    while (np < want) { int c = (int)(rnd() % ns); bool dup = false; for (int j = 0; j < np; j++) dup |= picked[j] == c; if (!dup) picked[np++] = c; }
    float w[CR_MAX], ws = 0; for (int j = 0; j < np; j++) { w[j] = (1.f + (rnd() % 100) / 100.f) / (1 + j * .9f); ws += w[j]; }
    for (int j = 0; j < np; j++) { int c = tmax(1, (int)lroundf(total * w[j] / ws)); P.e[P.ne++] = { &C.small[picked[j]], false, c }; P.total += c; }
    // places of level 4+ also hold a few big beasts
    int nb = crCount(C.big);
    if (n.level >= 4 && nb) { int c = 1 + (int)(rnd() % (2 + n.level / 2)); P.e[P.ne++] = { &C.big[rnd() % nb], true, c }; P.total += c; }
    // most numerous first
    std::sort(P.e, P.e + P.ne, [](const PoolEntry& a, const PoolEntry& b) { return a.n > b.n; });
    return P;
}
// chance that one tick turns up a creature, from how crowded the place is
static float tickChance(const NodePool& P, float mul) { if (!P.total) return 0; return tclamp(P.total / TICK_POP_FULL, TICK_CHANCE_MIN, TICK_CHANCE_MAX) * mul; }
// draw one creature by head count
static const PoolEntry* poolDraw(const NodePool& P) {
    if (!P.total) return nullptr;
    int r = tmin(P.total - 1, (int)(g_rng.f() * P.total));
    for (int i = 0; i < P.ne; i++) { if (r < P.e[i].n) return &P.e[i]; r -= P.e[i].n; }
    return &P.e[P.ne - 1];
}
// the place's most numerous creature (map icons, tooltips)
static const Creature* nodeCreature(int sx, int sy, int node) { NodePool P = nodePool(sx, sy, node); return P.ne ? P.e[0].cr : nullptr; }
// everything an activity can turn up at a place, in a fixed order (hunting: the loot of every creature living there, else the place's drop table)
static std::vector<int> nodeFinds(int sx, int sy, int node, int a) {
    std::vector<int> v; const Node& n = sector(sx, sy).n[node];
    if (a == HUNT) {
        NodePool P = nodePool(sx, sy, node);
        for (int i = 0; i < P.ne; i++) if (const LootTable* lt = lootOf(P.e[i].cr->name))
            for (auto& l : lt->lines) if (std::find(v.begin(), v.end(), l.item) == v.end()) v.push_back(l.item);
    }
    else for (auto& d : DROPS[n.kind][a]) v.push_back(d.first);
    if (v.size() > 16) v.resize(16);
    return v;
}
static bool isFound(int sx, int sy, int node, int a, int k) { return st.found[sx][sy][node][a] >> k & 1; }
// ---- discovery flashes: something just found blinks yellow / blue in the node preview for a few seconds ----
enum { FL_MOB, FL_GATHER, FL_LORE, FL_DUNGEON };
struct Flash { int sx, sy, node, type, idx; double t; };
static std::vector<Flash> g_flash;
static const double FLASH_SECS = 3.0;
static void addFlash(int sx, int sy, int node, int type, int idx) { g_flash.push_back({ sx, sy, node, type, idx, g_now }); if (g_flash.size() > 48) g_flash.erase(g_flash.begin()); }
static bool flashing(int sx, int sy, int node, int type, int idx) {
    for (auto& f : g_flash) if (f.sx == sx && f.sy == sy && f.node == node && f.type == type && f.idx == idx && g_now >= f.t && g_now - f.t < FLASH_SECS) return true;
    return false;
}

// ---- exploring: what a place hides ----
// Exploring doesn't pick up materials. Each explore tick (every survey at an explore stop) rolls a chance for
// every thing at the place you haven't found yet: its creatures (found[..][HUNT], bit = pool entry), its gather
// finds (found[..][GATHER]), its lore lines (st.lore, global: a line unlocks once, ever) and its dungeon
// entrance (found[..][EXPLORE] bit 0) if it has one. Everything is per place except lore. The knobs:
static const float DISC_MOB = .30f;      // per undiscovered creature, scaled by how common it is (x0.4 .. x1.5)
static const float DISC_GATHER = .25f;   // per undiscovered gather find, scaled by how common it is (x0.4 .. x1)
static const float DISC_LORE = .15f;     // per unread lore line here
static const float DISC_DUNGEON = .06f;  // the hidden dungeon entrance, if the place has one
static const float DUNGEON_ODDS = .25f;  // share of wild places with a dungeon entrance
struct LoreLine { int kind; const char* text; };
static const LoreLine LORE[] = {
    { NK_CLEARING, "a ring of flattened grass. something slept here, and it was big." },
    { NK_CLEARING, "a child's carved wooden bird, half buried. the paint is still bright." },
    { NK_CLEARING, "old boundary stones, the names on them worn smooth. nobody owns this land now." },
    { NK_THICKET,  "an axe left in a stump, handle rotted through. the owner never came back for it." },
    { NK_THICKET,  "the trees here lean away from one spot, as if from a blast long ago." },
    { NK_THICKET,  "scratches on the bark, higher than a man can reach. fresh sap in them." },
    { NK_POND,     "the water is too still. stones you throw make no sound." },
    { NK_POND,     "a sunken rowboat, rope still tied to a post that isn't there." },
    { NK_POND,     "fishermen's marks on a rock: a tally of catches that stops mid-line." },
    { NK_CRAG,     "a miner's lamp, cold, wedged in a crack. someone squeezed through here." },
    { NK_CRAG,     "the rock is veined with something that glows faintly after dark." },
    { NK_CRAG,     "an old cairn on the ridge. each traveller adds a stone. you add one too." },
    { NK_CAVE,     "paintings on the wall: hunters, then a shape with too many legs, then nothing." },
    { NK_CAVE,     "a draught from deeper in. it smells of smoke and wet iron." },
    { NK_CAVE,     "bones arranged in a neat circle. not by any animal." },
    { NK_RUIN,     "a cracked tablet: '...and the gates were sealed, so the deep ones could not...'" },
    { NK_RUIN,     "stairs going down, choked with rubble. cold air rises between the stones." },
    { NK_RUIN,     "a coat of arms: a key over a closed eye. you've seen it nowhere else." },
    { NK_DEN,      "tufts of fur on every thorn, all the same colour. it marks this place as its own." },
    { NK_DEN,      "a broken spear, and a bent helmet beside it. the den keeps what it takes." },
    { NK_DEN,      "the ground is warm here, even at night." },
    { NK_OUTPOST,  "a trader's ledger, the last page full of debts nobody will collect." },
    { NK_OUTPOST,  "a notice nailed to a post: 'do not follow the lights in the marsh.'" },
    { NK_OUTPOST,  "the well rope is new. the bucket is very old." },
};
static const int LORE_N = (int)(sizeof LORE / sizeof LORE[0]);
static bool loreRead(int id) { return st.lore[id >> 5] >> (id & 31) & 1; }
static void markLore(int id) { st.lore[id >> 5] |= 1u << (id & 31); }
// the lore lines a place holds: one or two of its kind's lines, fixed by the seed
static std::vector<int> nodeLore(int sx, int sy, int node) {
    std::vector<int> v, pool; const Node& n = sector(sx, sy).n[node];
    for (int i = 0; i < LORE_N; i++) if (LORE[i].kind == n.kind) pool.push_back(i);
    if (pool.empty()) return v;
    u32 h = hash32(g_seed ^ (u32)(sx * 131 + sy * 1213 + node * 4099) ^ 0x10e10e);
    int want = 1 + (int)(h % 2);
    for (int k = 0; k < want && !pool.empty(); k++) { int j = (int)((h >> (4 + 5 * k)) % pool.size()); v.push_back(pool[j]); pool.erase(pool.begin() + j); }
    return v;
}
static bool nodeHasDungeon(int sx, int sy, int node) {
    const Node& n = sector(sx, sy).n[node];
    if (n.kind == NK_TOWN || n.kind == NK_OUTPOST || n.kind == NK_EXIT || KD[n.kind].rich[EXPLORE] <= 0) return false;
    return (hash32(g_seed ^ (u32)(sx * 977 + sy * 31 + node * 613) ^ 0xd0d0) % 1000) < (u32)(DUNGEON_ODDS * 1000);
}
static bool dungeonFound(int sx, int sy, int node) { return st.found[sx][sy][node][EXPLORE] & 1; }
static bool mobSeen(int sx, int sy, int node, int q) { return st.found[sx][sy][node][HUNT] >> q & 1; }
// mark a creature as seen at a place (exploring, or meeting it in a fight)
static bool markMobSeen(int sx, int sy, int node, const Creature* cr) {
    NodePool P = nodePool(sx, sy, node);
    for (int q = 0; q < P.ne; q++) if (P.e[q].cr == cr) { bool was = mobSeen(sx, sy, node, q); st.found[sx][sy][node][HUNT] |= (u16)(1u << q); if (!was) addFlash(sx, sy, node, FL_MOB, q); return !was; }
    return false;
}
static void markFound(int sx, int sy, int node, int a, int item) {
    auto v = nodeFinds(sx, sy, node, a);
    for (int k = 0; k < (int)v.size(); k++) if (v[k] == item) { if (!isFound(sx, sy, node, a, k)) addFlash(sx, sy, node, a == GATHER ? FL_GATHER : 10 + a, k); st.found[sx][sy][node][a] |= (u16)(1u << k); }
}

// ---- the run scene (runtime only) ----
// A run is its own scene, not the node map: a route of encounters planned from the points you assigned,
// walked and simulated step by step. Each hunt point is a fight against a pack, each gather / scavenge
// point a spot you work several times, each explore point a landmark you chart bit by bit.
// Foes hit back the whole time and can ambush you at spots. Hit 0 health and the run fails: the haul is lost.
enum { EV_FIGHT, EV_WORK };
// a foe's combat stats (classic model): HP, an ATK range, HIT and FLEE, hard DEF (%) and soft DEF (its VIT),
// how often it attacks, its size (weapons hit some sizes worse) and its element
struct Foe { const Creature* cr; bool big; int hp, mx, lv; float atk; int atkMin, atkMax, hit, flee, def, vit, size, elem; float aInt; double hitT, atkT, diedT; };
struct RunPop { double t; float wx, wy; std::string s; u32 col; int who = -1; };   // who: -1 world spot, 0 you, 1.. a foe (arena)
// A fight is decided the moment you reach it: resolveFight() rolls every swing, miss, crit, kill, drop and
// the blows you take, into a script of beats. The run then plays the script out on time, and the arena
// (ui.h) animates it: whoever acts on a beat lunges at their target and the two bounce apart on contact.
enum { B_PHIT, B_PMISS, B_FHIT, B_FMISS };
struct Beat { double t; int kind, foe, dmg; bool crit, kill, fatal, lucky; int nloot; int loot[4]; };
struct RunEvent { int kind, act, reps, done, nfoe, lastItem; Foe foe[4]; bool ambush; float wx; std::vector<Beat> beats; int bi; double fT0; };
struct RunScene {
    bool on = false, failed = false, finished = false;
    int sx = -1, sy = -1, node = -1;
    std::vector<RunEvent> ev; int cur = 0, phase = 0;   // phase 0: walking to ev[cur], 1: at it
    double next = 0, walkT0 = 0, walkT1 = 0, endT = 0, showUntil = 0, t0 = 0;
    float fromX = 0, toX = 0, chartAcc = 0;
    double pAtk = -9, pHit = -9;
    int turn = 0, kills = 0, finds = 0, paths = 0, hpLost = 0, discs = 0;
    int got[ACT_N][MAX_ITEMS] = {};
    float xp[ACT_N] = {};
    std::vector<RunPop> pops;
    std::string killer;
};
static RunScene g_run;
static const float RUN_GAP = 120.f;      // world distance between stops
static double runStepT() { return 0.6 * hasteMul(); }
static double runWalkT() { return 1.4 * hasteMul(); }
static int rngN(int n) { return n <= 1 ? 0 : tmin(n - 1, (int)(g_rng.f() * n)); }
static float runPlayerX(double t) {
    const RunScene& R = g_run;
    if (R.phase == 0 && !R.finished && R.walkT1 > R.walkT0) { float k = (float)tclamp((t - R.walkT0) / (R.walkT1 - R.walkT0), 0.0, 1.0); return R.fromX + (R.toX - R.fromX) * k; }
    return R.toX;
}
static void runPop(double t, float wx, float wy, const std::string& s, u32 col, int who = -1) {
    g_run.pops.push_back({ t, wx, wy, s, col, who }); if (g_run.pops.size() > 24) g_run.pops.erase(g_run.pops.begin());
}
// a creature's size: big beasts are large; the rest are small or medium (fixed per kind of creature)
static int creatureSize(const Creature* cr, bool big) { if (big) return SZ_LARGE; u32 h = 0; for (const char* p = cr->name; *p; p++) h = h * 31 + (u8)*p; return (hash32(h) & 1) ? SZ_MEDIUM : SZ_SMALL; }
// the element of what lives at a place: water at ponds, earth in crags and caves, wind in thickets,
// fire anywhere in the ashlands, neutral elsewhere
static int placeElement(int kind, int biome) {
    if (biome == 7) return EL_FIRE;
    if (kind == NK_POND) return EL_WATER;
    if (kind == NK_CRAG || kind == NK_CAVE) return EL_EARTH;
    if (kind == NK_THICKET) return EL_WIND;
    return EL_NEUTRAL;
}
static Foe makeFoe(const Creature* cr, bool big, int lv, int elem = EL_NEUTRAL) {
    Foe f{}; f.cr = cr; f.big = big; f.lv = lv; f.size = creatureSize(cr, big); f.elem = elem;
    float L = (float)lv;
    float hp = (25 + 10 * L + 3 * L * L) * (big ? 4.f : f.size == SZ_SMALL ? .8f : 1.f);
    f.mx = (int)hp; f.hp = f.mx;
    float atk = (3 + 3.5f * L) * (big ? 1.8f : f.size == SZ_SMALL ? .85f : 1.f);
    f.atkMin = tmax(1, (int)(atk * .8f)); f.atkMax = tmax(f.atkMin, (int)(atk * 1.2f)); f.atk = atk;
    f.hit = (int)(8 + 2 * L); f.flee = (int)(2 + 1.5f * L) + (f.size == SZ_SMALL ? 5 : 0) - (big ? 5 : 0);
    f.def = tmin(60, (int)(1.5f * L) + (big ? 10 : 0)); f.vit = lv;
    f.aInt = big ? 2.4f : f.size == SZ_SMALL ? 1.5f : 1.8f;
    f.hitT = f.atkT = f.diedT = -9; return f;
}
// a pack: the node's creature, plus kin (or small escorts for a big beast); bigger packs at higher levels
static int makePack(const Node& n, const Creature* main, Foe* out, bool ambush) {
    const CreatureSet& C = CREATURES[n.kind];
    bool big = main >= C.big && main < C.big + CR_MAX;
    int cnt = ambush ? 1 + (g_rng.f() < .25f) : big ? 1 + (g_rng.f() < .35f) : 1 + rngN(tmin(3, 1 + n.level / 2) + 1);
    int k = 0; out[k++] = makeFoe(main, big, n.level);
    while (k < cnt && k < 4) {
        const Creature* c = (big || g_rng.f() < .3f) ? &C.small[rngN(crCount(C.small))] : main;
        out[k++] = makeFoe(c, false, n.level);
    }
    return k;
}
// weapon ATK: the weapon's own (4 per point of its hunt bonus), plus the hunt skill as a mastery (+2 a level)
// and power buffs (+2 a point)
static int weaponAtk() { int e = st.equip[S_WEAPON]; return (e >= 0 ? (IT[e].atk ? IT[e].atk : IT[e].bonus[HUNT] * 4) : 0) + 2 * (talentPower(HUNT) - 1) + 2 * buffPower(HUNT); }
// hard DEF (% off every hit): each worn piece that isn't the weapon gives 1 + 2 a tier, up to 60
static int playerHardDef() { int d = 0; for (int s = 0; s < SLOT_N; s++) { if (s == S_WEAPON || s == S_TOOL) continue; int e = st.equip[s]; if (e >= 0) d += 1 + 2 * IT[e].tier; } return tmin(60, d); }
// one swing at a foe. crits always land, roll the weapon's top damage and ignore DEF.
// weapon damage rolls between a DEX-steadied low and its full value, and is cut by the foe's size.
static int playerSwing(const Foe& f, bool crit, float mul) {
    int w = weaponAtk(); float lo = w * tclamp(0.5f + sv(DEX) / 200.f, 0.5f, 1.f);
    float wroll = crit ? (float)w : lo + (w - lo) * g_rng.f();
    float dmg = statusAtk() + strBonus() + wroll * SIZE_MOD[weaponType()][f.size] / 100.f;
    if (!crit) dmg = dmg * (1 - f.def / 100.f) - (f.vit + rngN(tmax(1, (f.vit / 20) * (f.vit / 20))));
    dmg = dmg * ELEM_MOD[EL_NEUTRAL][f.elem] / 100.f * mul;
    return tmax(1, (int)dmg);
}
// a foe's blow at you: its ATK roll, cut by your hard DEF (%) and soft DEF (VIT, flat)
static int foeSwing(const Foe& f) {
    float dmg = f.atkMin + (f.atkMax - f.atkMin) * g_rng.f();
    int soft = softDefMin() + rngN(softDefMax() - softDefMin() + 1);
    dmg = dmg * (1 - playerHardDef() / 100.f) - soft;
    return tmax(1, (int)dmg);
}
static float hitChanceVs(const Foe& f) { return tclamp(80 + hitStat() - f.flee, 5, 95) / 100.f; }
static float foeHitChance(const Foe& f) { return tclamp(80 + f.hit - fleeStat(), 5, 95) / 100.f; }
static float critChanceVs(const Foe& f) { (void)f; return critStat() / 100.f; }
// a foe's stats for tooltips, with your odds against it
static std::string foeStatText(const Foe& f) {
    return fmt("%s, %s %s\nhp %d, atk %d-%d, hit %d, flee %d, def %d+%d\nyou hit it %d%%, it hits you %d%%",
        f.cr->name, SZ_NAME[f.size], EL_NAME[f.elem], f.mx, f.atkMin, f.atkMax, f.hit, f.flee, f.def, f.vit,
        (int)lroundf(hitChanceVs(f) * 100), (int)lroundf(foeHitChance(f) * 100));
}
// expected damage per second against a foe (for estimates and the stats tab)
static float expectedDps(const Foe& f) {
    float c = critChanceVs(f), h = hitChanceVs(f); int w = weaponAtk();
    float avgW = w * (0.75f + tclamp(0.5f + sv(DEX) / 200.f, 0.5f, 1.f) * .25f) * SIZE_MOD[weaponType()][f.size] / 100.f;
    float normal = tmax(1.f, (statusAtk() + strBonus() + avgW) * (1 - f.def / 100.f) - f.vit), cr = statusAtk() + strBonus() + w * SIZE_MOD[weaponType()][f.size] / 100.f;
    return (c * cr + (1 - c) * h * normal) * attacksPerSec();
}
static bool foesAlive(const RunEvent& e) { for (int i = 0; i < e.nfoe; i++) if (e.foe[i].hp > 0) return true; return false; }
static float foeX(const RunEvent& e, int i) { return e.wx + 8 + i * 26.f; }
static float playerSpot(const RunEvent& e) { return e.wx - 40; }
static int pickDrop(const std::vector<std::pair<int, int>>& tbl, float eff) {
    if (tbl.empty()) return -1;
    float tot = 0; for (auto& t : tbl) tot += t.second * (IT[t.first].rare ? 0.4f + tmin(eff, 2.f) : 1.f);
    float r = g_rng.f() * tot;
    for (auto& t : tbl) { r -= t.second * (IT[t.first].rare ? 0.4f + tmin(eff, 2.f) : 1.f); if (r <= 0) return t.first; }
    return tbl[0].first;
}
// roll the whole fight in advance (see Beat). You swing at the first foe still up, then every foe left
// swings at you, until one side is down. Times are seconds from the fight's start.
// Real time: you attack every 1 / attacks-per-second (ASPD), each foe on its own interval, whoever's next
// goes next. Your hits: crit (LUK, always lands, ignores DEF) or 80 + HIT - FLEE to land. Theirs:
// 80 + their HIT - your FLEE, then your perfect dodge (LUK) can still slip it.
// The fight is played out at FIGHT_PACE x real speed so the swings stay readable.
static const double FIGHT_PACE = 1.0, FIGHT_MIN_GAP = 0.18;
static void resolveFight(RunEvent& e, const Node& n) {
    e.beats.clear(); e.bi = 0;
    EffInfo eh = effOf(HUNT, n);
    float mul = eh.warn.empty() ? 1.f : .5f;   // missing what the place needs (light in the dark): half damage
    float hp = st.hp; int fhp[4]; for (int i = 0; i < e.nfoe; i++) fhp[i] = e.foe[i].hp;
    double pInt = 1.0 / attacksPerSec(), pNext = 0, fNext[4];
    for (int i = 0; i < e.nfoe; i++) fNext[i] = 0.5 + 0.35 * i + e.foe[i].aInt * 0.25 * g_rng.f();
    double last = -1;
    for (int guard = 0; guard < 600; guard++) {
        int fi = -1; for (int i = 0; i < e.nfoe; i++) if (fhp[i] > 0) { fi = i; break; }
        if (fi < 0) break;
        // who acts next: you (-1) or the soonest foe
        int who = -1; double tNext = pNext;
        for (int i = 0; i < e.nfoe; i++) if (fhp[i] > 0 && fNext[i] < tNext) { tNext = fNext[i]; who = i; }
        double bt = tmax(tNext * FIGHT_PACE, last + FIGHT_MIN_GAP); last = bt;
        if (who < 0) {
            const Foe& f = e.foe[fi];
            Beat b{}; b.t = bt; b.foe = fi;
            b.crit = g_rng.f() < critChanceVs(f);
            if (!b.crit && g_rng.f() >= hitChanceVs(f)) b.kind = B_PMISS;
            else {
                b.kind = B_PHIT; b.dmg = playerSwing(f, b.crit, mul);
                fhp[fi] -= b.dmg;
                if (fhp[fi] <= 0) {
                    b.kill = true;
                    if (const LootTable* lt = lootOf(f.cr->name))
                        for (auto& l : lt->lines) if (b.nloot < 4 && g_rng.f() < lootChance(l, eh.eff)) b.loot[b.nloot++] = l.item;
                }
            }
            e.beats.push_back(b); pNext += pInt;
        } else {
            const Foe& f = e.foe[who];
            Beat c{}; c.t = bt; c.foe = who;
            if (g_rng.f() >= foeHitChance(f)) c.kind = B_FMISS;
            else if (g_rng.f() < perfectDodge()) { c.kind = B_FMISS; c.lucky = true; }
            else {
                c.kind = B_FHIT; c.dmg = foeSwing(f);
                hp -= c.dmg; if (hp <= 0) { c.fatal = true; e.beats.push_back(c); return; }
            }
            e.beats.push_back(c); fNext[who] += f.aInt;
        }
    }
}
// plan the route; returns an estimate of how long it takes
static double sceneBuild(double t0) {
    g_run = RunScene(); RunScene& R = g_run;
    R.on = true; R.sx = st.sx; R.sy = st.sy; R.node = st.node; R.t0 = t0;
    const Node& n = curNode(); const KindDef& k = KD[n.kind];
    NodePool pool = nodePool(st.sx, st.sy, st.node);
    std::vector<int> acts;
    for (int a = 0; a < ACT_N; a++) if (k.rich[a] > 0) for (int p = 0; p < st.alloc[a]; p++) acts.push_back(a);
    for (int i = (int)acts.size() - 1; i > 0; i--) std::swap(acts[i], acts[rngN(i + 1)]);
    double est = 0; int elem = placeElement(n.kind, curSec().biome);
    // every stop is a handful of ticks; each tick may turn up a creature from the place's pool
    auto addFoe = [&](RunEvent& e) { if (e.nfoe >= 4) return; if (const PoolEntry* pe = poolDraw(pool)) e.foe[e.nfoe++] = makeFoe(pe->cr, pe->big, n.level, elem); };
    for (size_t i = 0; i < acts.size(); i++) {
        RunEvent e{}; e.act = acts[i]; e.lastItem = -1; e.wx = 80 + i * RUN_GAP;
        if (e.act == HUNT) {   // searching: every tick can add one more to the fight
            e.kind = EV_FIGHT; float ch = tickChance(pool, TICK_HUNT_MUL);
            for (int tk = 0; tk < HUNT_TICKS; tk++) if (g_rng.f() < ch) addFoe(e);
        } else {               // working: each swing is a tick, and any of them can be jumped (at most two at once)
            e.kind = EV_WORK; e.reps = 3 + rngN(3); float ch = tickChance(pool, TICK_WORK_MUL);
            int hits = 0; for (int tk = 0; tk < e.reps; tk++) if (g_rng.f() < ch) hits++;
            if (hits) { e.ambush = true; for (int f = 0; f < tmin(hits, 2); f++) addFoe(e); }
        }
        double fightT = 0; for (int f = 0; f < e.nfoe; f++) fightT += e.foe[f].mx / tmax(0.5f, expectedDps(e.foe[f])) * FIGHT_PACE;
        est += runWalkT() + runStepT() * (e.reps + 1) + (e.nfoe ? 1.0 + fightT : 0);
        R.ev.push_back(e);
    }
    R.fromX = 0; R.toX = R.ev.empty() ? 0 : playerSpot(R.ev[0]);
    R.walkT0 = t0; R.walkT1 = t0 + runWalkT(); R.next = R.walkT1;
    if (R.ev.empty()) { R.finished = true; R.endT = t0 + 1; }
    return est + 0.6;
}
// one beat of the scene at time t
static void runStepAt(double t) {
    RunScene& R = g_run; Sector& S = sector(R.sx, R.sy); SectorProg& P = st.sec[R.sx][R.sy];
    const Node& n = S.n[R.node]; const KindDef& k = KD[n.kind];
    if (R.phase == 0) {   // arrived at the next stop
        R.phase = 1; R.turn = 0; R.next = t + runStepT() * .5;
        RunEvent& a = R.ev[R.cur];
        if (a.ambush) runPop(t, playerSpot(a) + 8, 44, "ambush!", C_RED, 0);
        if (a.kind == EV_FIGHT && a.nfoe == 0) runPop(t, playerSpot(a) + 8, 44, "nothing around", C_DIM, 0);
        if (a.nfoe > 0) {   // decide the fight now, then play it out after a moment to square up
            for (int f = 0; f < a.nfoe; f++) markMobSeen(R.sx, R.sy, R.node, a.foe[f].cr);   // you've seen what you fight
            resolveFight(a, n); a.fT0 = t + 1.0;
            R.next = a.beats.empty() ? t + .5 : a.fT0 + a.beats[0].t;
        }
        return;
    }
    RunEvent& e = R.ev[R.cur];
    R.next = t + runStepT();
    if (e.nfoe > 0 && e.bi < (int)e.beats.size()) {   // the next beat of the scripted fight
        EffInfo eh = effOf(HUNT, n);
        const Beat& b = e.beats[e.bi++];
        Foe& f = e.foe[b.foe];
        if (b.kind == B_PHIT || b.kind == B_PMISS) {
            R.pAtk = t;
            if (b.kind == B_PMISS) runPop(t, 0, 0, "miss", C_DIM, 1 + b.foe);
            else {
                f.hp = tmax(0, f.hp - b.dmg); f.hitT = t; runPop(t, 0, 0, b.crit ? fmt("%d!", b.dmg) : fmt("%d", b.dmg), b.crit ? C_YEL : C_HI, 1 + b.foe);
                if (b.kill) {
                    f.hp = 0; f.diedT = t; R.kills++;
                    { int bi = beastIdx(f.cr); if (bi >= 0) st.kills[bi]++; }
                    R.xp[HUNT] += (2.f + 1.5f * n.level) * (f.big ? 3.f : 1.f) * tmin(eh.eff, 1.2f) + 1;
                    for (int k = 0; k < b.nloot; k++) { R.got[HUNT][b.loot[k]]++; R.finds++; e.lastItem = b.loot[k]; runPop(t + .25 + k * .2, 0, 10, "+" + IT[b.loot[k]].name, C_YEL, 1 + b.foe); }
                }
            }
        } else {
            f.atkT = t;
            if (b.kind == B_FMISS) runPop(t, 0, 0, b.lucky ? "lucky dodge" : "dodge", b.lucky ? C_YEL : C_DIM, 0);
            else {
                R.hpLost += b.dmg; R.pHit = t; runPop(t, 0, 0, fmt("-%d", b.dmg), C_RED, 0);
                // the outcome was settled up front: the fatal blow kills, the others never do
                st.hp = b.fatal ? 0.f : tmax(1.f, st.hp - b.dmg);
                if (b.fatal) { R.failed = R.finished = true; R.killer = f.cr->name; R.endT = t + 1.2; R.next = 1e300; return; }
            }
        }
        if (e.bi < (int)e.beats.size()) R.next = e.fT0 + e.beats[e.bi].t;
        else R.next = t + runStepT() * 1.5;   // a breather to loot before moving on
        return;
    }
    if (e.kind == EV_WORK && e.done < e.reps) {   // one swing / dig / survey at the spot
        int a = e.act; EffInfo ef = effOf(a, n); R.pAtk = t;
        float ymul = yieldMul() * (P.charted[R.node] >= 100 ? 1.1f : 1.0f) ;
        float per = k.rich[a] * ef.eff * (1 + 0.12f * n.level) * ymul / e.reps;
        int cnt = (int)per; if (g_rng.f() < per - cnt) cnt++;
        float sx = e.wx + 4; int shown = 0;
        if (a == EXPLORE) cnt = 0;   // exploring finds no materials, it discovers things (below)
        for (int i = 0; i < cnt; i++) { int it = pickDrop(DROPS[n.kind][a], ef.eff); if (it < 0) break; R.got[a][it]++; R.finds++; markFound(R.sx, R.sy, R.node, a, it); e.lastItem = it; runPop(t + shown * .2, sx, 36 + shown * 8, "+" + IT[it].name, IT[it].rare ? C_ORG : C_HI); shown++; }
        if (a == EXPLORE) {
            // every undiscovered thing here gets its own roll this tick
            float em = tmin(ef.eff, 1.5f);
            // discoveries don't float over your head: they blink in the node preview instead (addFlash)
            auto pop = [&](const std::string&, u32) { shown++; R.discs++; };
            NodePool pool = nodePool(R.sx, R.sy, R.node);
            for (int q = 0; q < pool.ne; q++) if (!mobSeen(R.sx, R.sy, R.node, q)) {
                float share = (float)pool.e[q].n / tmax(1, pool.total);
                if (g_rng.f() < DISC_MOB * em * tclamp(share * 3, .4f, 1.5f)) {
                    markMobSeen(R.sx, R.sy, R.node, pool.e[q].cr);
                    pop(fmt("spotted: %s", pool.e[q].cr->name), C_RED);
                    logLine(C_CYN, fmt("exploring, you spot signs of %s %s here.", pool.e[q].big ? "a" : "some", pool.e[q].cr->name));
                }
            }
            auto gf = nodeFinds(R.sx, R.sy, R.node, GATHER);
            const auto& gd = DROPS[n.kind][GATHER]; int wmax = 1; for (auto& d : gd) wmax = tmax(wmax, d.second);
            for (int q = 0; q < (int)gf.size(); q++) if (!isFound(R.sx, R.sy, R.node, GATHER, q)) {
                int wq = q < (int)gd.size() ? gd[q].second : 1;
                if (g_rng.f() < DISC_GATHER * em * tclamp((float)wq / wmax, .4f, 1.f)) {
                    st.found[R.sx][R.sy][R.node][GATHER] |= (u16)(1u << q); addFlash(R.sx, R.sy, R.node, FL_GATHER, q);
                    pop(fmt("found: %s", IT[gf[q]].name.c_str()), C_GRN);
                    logLine(C_CYN, fmt("exploring, you find where to gather %s here.", IT[gf[q]].name.c_str()));
                }
            }
            for (int id : nodeLore(R.sx, R.sy, R.node)) if (!loreRead(id) && g_rng.f() < DISC_LORE * em) {
                markLore(id); addFlash(R.sx, R.sy, R.node, FL_LORE, id); pop("lore!", C_YEL);
                logLine(C_YEL, fmt("lore: %s", LORE[id].text));
            }
            if (nodeHasDungeon(R.sx, R.sy, R.node) && !dungeonFound(R.sx, R.sy, R.node) && g_rng.f() < DISC_DUNGEON * em) {
                st.found[R.sx][R.sy][R.node][EXPLORE] |= 1; addFlash(R.sx, R.sy, R.node, FL_DUNGEON, 0); pop("a dungeon entrance!", C_ORG);
                logLine(C_ORG, fmt("you found a dungeon entrance at this %s.", k.name));
            }
            R.chartAcc += tmax(3.f, 9 * tmin(ef.eff, 1.5f)) / e.reps; int g = (int)R.chartAcc;
            if (g > 0 && P.charted[R.node] < 100) {
                R.chartAcc -= g; P.charted[R.node] = (u8)tmin(100, P.charted[R.node] + g);
                runPop(t, sx, 44 + shown * 8, fmt("charted %d%%", P.charted[R.node]), C_CYN); shown++;
            }
            // every survey rolls each hidden path's own chance; found paths just appear on the map
            { int f = revealPaths(R.sx, R.sy, R.node, true); R.paths += f; if (f) { shown++; logLine(C_CYN, f > 1 ? "exploring, you find new paths." : "exploring, you find a new path."); } }
        }
        if (!shown) runPop(t, sx, 36, "nothing", C_DIM);
        if (usesMana(a)) st.mp = tmax(0.f, st.mp - 0.7f);
        R.xp[a] += (4.f + 2.f * n.level) * tmin(ef.eff, 1.2f) / e.reps;
        e.done++;
        return;
    }
    // this stop is done: walk on, or wrap up
    if (++R.cur >= (int)R.ev.size()) { R.cur = (int)R.ev.size() - 1; R.finished = true; R.endT = t + 0.6; R.next = 1e300; return; }
    R.phase = 0; R.fromX = runPlayerX(t); R.toX = playerSpot(R.ev[R.cur]); R.walkT0 = t; R.walkT1 = t + runWalkT(); R.next = R.walkT1;
}
// how far along the route you are, 0..1
static float runProgress() {
    const RunScene& R = g_run; int n = (int)R.ev.size(); if (!n) return 0;
    if (R.finished) return 1;
    const RunEvent& e = R.ev[R.cur]; float f = 0;
    if (R.phase == 1) { int hs = 0, hl = 0; for (int i = 0; i < e.nfoe; i++) { hs += e.foe[i].mx; hl += e.foe[i].hp; } float w = (float)(hs ? 1 : 0) + (e.reps ? 1 : 0); if (w > 0) f = ((hs ? 1.f - (float)hl / hs : 0) + (e.reps ? (float)e.done / e.reps : 0)) / w; }
    return (R.cur + f) / n;
}

static void completeRun() {
    RunScene& R = g_run; const Node& n = sector(R.sx, R.sy).n[R.node];
    const Creature* prey = nodeCreature(R.sx, R.sy, R.node);
    if (R.failed) {
        st.hp = hpMax() * .15f;
        int lost = 0; for (int a = 0; a < ACT_N; a++) for (int i = 0; i < MAX_ITEMS; i++) lost += R.got[a][i];
        logLine(C_RED, fmt("defeated by a %s! the run failed%s.", R.killer.c_str(), lost ? fmt(" and %d finds were lost", lost).c_str() : ""));
        logLine(C_RED, fmt("this %s is too much for you right now. you limp back.", KD[n.kind].name));
        sfx(SFX_ERR);
    } else {
        for (int a = 0; a < ACT_N; a++) {
            std::string s;
            for (int i = 0; i < (int)IT.size(); i++) if (R.got[a][i]) { st.inv[i] += R.got[a][i]; if (!s.empty()) s += ", "; s += fmt("%d %s", R.got[a][i], IT[i].name.c_str()); }
            int stops = 0; for (auto& e : R.ev) if (e.act == a) stops++;
            if (a == HUNT && R.kills) s = fmt("slew %d", R.kills) + (s.empty() ? "" : ", " + s);
            if (a == EXPLORE && stops) { s = fmt("charted %d%%", curProg().charted[R.node]) + (s.empty() ? "" : ", " + s); if (R.paths) s += fmt(", found %d path%s", R.paths, R.paths > 1 ? "s" : ""); if (R.discs) s += fmt(", %d discover%s", R.discs, R.discs > 1 ? "ies" : "y"); }
            if (!stops && R.xp[a] <= 0 && s.empty()) continue;
            logLine(actCol(a), fmt("%s x%d: %s  +%dxp", ACT_NAME[a], stops, s.empty() ? "nothing" : s.c_str(), (int)R.xp[a]));
            gainSkillXP(a, R.xp[a]);
        }
        if (R.hpLost && wounded()) logLine(C_RED, "you're badly hurt. rest in a town, or the next fight may be your last.");
        if (st.mp < 1) logLine(C_BLU, "out of mana: explore and scavenge halved until it returns");
        st.totalRuns++;
        sfx(SFX_DONE);
    }
    for (int i = 0; i < st.nbuff;) {
        if (--st.buffs[i].runs <= 0) { logLine(C_DIM, fmt("%s wore off", IT[st.buffs[i].item].name.c_str())); st.buffs[i] = st.buffs[--st.nbuff]; }
        else i++;
    }
}

// health and mana trickle back when idle; during a run health doesn't come back at all (mana still trickles)
static double g_lastRegen = -1;
static void regen(double dt) {
    if (dt <= 0) return; dt = tmin(dt, 3600.0);
    bool busy = st.running && !g_run.finished && g_lastRegen >= g_run.t0;
    // natural regen: a share of the max, plus VIT (health) and INT (mana)
    if (!busy) st.hp = tmin(hpMax(), st.hp + (float)((hpMax() * .01 + sv(VIT) * .05) * dt));
    st.mp = tmin(mpMax(), st.mp + (float)((mpMax() * (busy ? .004 : .01) + sv(INT_) * .03) * dt));
}
// ---- auto-explore: chart the sector by itself ----
// With auto on, each node is run (fights, gathering and at least one explore point) until it's charted
// 100%, then you walk to the nearest uncharted node over known paths. Auto never crosses into another
// sector and skips nodes more than 2 levels above you. A failed run switches it off.
static double restDelay() { return st.hp < hpMax() * .6f ? (hpMax() * .95f - st.hp) / (hpMax() * .01f) : 0; }
static bool autoWants(int i) {
    const Node& n = curSec().n[i]; const KindDef& k = KD[n.kind];
    return n.kind != NK_EXIT && k.rich[EXPLORE] > 0 && curProg().charted[i] < 100 && n.level <= st.level + 2;
}
// first step on the shortest known path to the nearest node auto wants (-1: none)
static int autoNextHop() {
    Sector& S = curSec(); SectorProg& P = curProg();
    int from[MAXN]; for (int i = 0; i < MAXN; i++) from[i] = -2;
    int q[MAXN], qh = 0, qt = 0; q[qt++] = st.node; from[st.node] = -1;
    while (qh < qt) {
        int u = q[qh++];
        if (u != st.node && autoWants(u)) { int v = u; while (from[v] != st.node) v = from[v]; return v; }
        for (int e = 0; e < S.ne; e++) {
            if (!edgeRevealed(P, e) || (S.ea[e] != u && S.eb[e] != u)) continue;
            int v = other(S, e, u); if (from[v] != -2 || S.n[v].kind == NK_EXIT) continue;
            from[v] = u; q[qt++] = v;
        }
    }
    return -1;
}
// one explore point, the rest spread over what the node offers (hunt first)
static void autoAlloc() {
    const Node& n = curNode(); const KindDef& k = KD[n.kind];
    memset(st.alloc, 0, sizeof st.alloc);
    st.alloc[EXPLORE] = 1;
    static const int PRI[ACT_N] = { HUNT, GATHER, SCAV, EXPLORE };
    for (int left = focusMax() - 1, i = 0, guard = 0; left > 0 && guard < 64; i = (i + 1) % ACT_N, guard++)
        if (k.rich[PRI[i]] > 0) { st.alloc[PRI[i]]++; left--; }
}
static void autoStep(double t) {
    if (autoWants(st.node)) {
        autoAlloc();
        if (canStartRun()) {
            double r = restDelay(); if (r > 0) logLine(C_GRN, fmt("you rest %ds before the next run", (int)r));
            startRun(t + r); return;
        }
    }
    int hop = autoNextHop();
    if (hop < 0) { st.autoEx = 0; logLine(C_CYN, "auto: nothing left to chart nearby. cross an X or level up."); return; }
    startTravelAt(hop, t);
}

// regen is applied up to each simulated beat, so long catch-ups heal at the right pace between fights
static void regenTo(double t) { if (g_lastRegen >= 0 && t > g_lastRegen) regen(t - g_lastRegen); if (t > g_lastRegen) g_lastRegen = t; }
static void updateGame() {
    if (g_editOn) return;   // the world is being edited: nothing moves
    if (g_lastRegen < 0) g_lastRegen = g_now;
    int guard = 0;
    while (guard++ < 400000) {
        if (st.traveling) {
            if (g_now < st.travEnd) break;
            double t = st.travEnd; int sx0 = st.sx, sy0 = st.sy; regenTo(t); arrive(st.travTo);
            // a multi-stop walk carries on to the next place on the route
            if (g_routeI < g_routeN && !st.traveling && st.sx == sx0 && st.sy == sy0) startTravelAt(g_route[g_routeI++], t);
            else if (!st.traveling) g_routeN = g_routeI = 0;
            if (st.autoEx && !st.traveling) autoStep(t);
            continue;
        }
        if (!st.running) break;
        // a run with no scene (just loaded a save) replays from where it started
        if (!g_run.on || g_run.node != st.node || g_run.sx != st.sx || g_run.sy != st.sy) st.runEnd = st.runStart + sceneBuild(st.runStart);
        if (g_run.finished) {
            if (g_now < g_run.endT) break;
            double end = g_run.endT; bool failed = g_run.failed;
            st.runEnd = end;
            completeRun();
            if (allocSum() > focusMax()) { for (int a = ACT_N - 1; a >= 0 && allocSum() > focusMax(); a--) while (st.alloc[a] > 0 && allocSum() > focusMax()) st.alloc[a]--; }
            if (failed && st.autoEx) { st.autoEx = 0; logLine(C_CYN, "auto switched off after the defeat."); }
            if (!failed && st.autoEx) { st.running = 0; g_run.showUntil = end + 1.5; autoStep(end); }
            else if (!failed && st.repeat && canStartRun()) {
                // hurt? rest up (at the idle pace) before heading out again
                double rest = restDelay();
                if (rest > 0) logLine(C_GRN, fmt("you rest %ds before the next run", (int)rest));
                startRun(end + rest);
            }
            else { st.running = 0; g_run.showUntil = end + (failed ? 6 : 1.5); }
            continue;
        }
        if (g_run.next > g_now) break;
        double t = g_run.next;
        regenTo(t);
        runStepAt(t);
    }
    regenTo(g_now);
    if (!st.running && g_run.on && g_now >= g_run.showUntil) g_run.on = false;
}

static void newGame() {
    memset(&st, 0, sizeof st);
    st.magic = SAVE_MAGIC; st.version = SAVE_VERSION; st.seed = g_seed;
    snprintf(st.name, sizeof st.name, "Wanderer");
    for (int s = 0; s < STAT_N; s++) st.stat[s] = STAT_BASE;
    st.statPts = STAT_START_PTS;   // all of them to spend right away
    st.level = 1; st.gold = 30; st.hp = hpMax(); st.mp = mpMax();
    for (int a = 0; a < ACT_N; a++) st.skill[a] = { 1, 0 };
    for (int s = 0; s < SLOT_N; s++) st.equip[s] = -1;
    st.equip[S_WEAPON] = itemId("sword"); st.equip[S_BOOTS] = itemId("torn sandals");
    st.inv[itemId("blade")] = 1; st.inv[itemId("falchion")] = 1;
    for (int i = 0; i < TOOL_N; i++) st.toolLv[i] = 1;   // every character starts with the basic tools
    st.inv[itemId("oil flask")] = 2; st.inv[itemId("trail ration")] = 1;
    st.sx = START_X; st.sy = START_Y;
    Sector& S = curSec(); SectorProg& P = curProg(); P.visited = 1;
    for (int i = 0; i < S.nn; i++) if (S.n[i].kind == NK_TOWN) st.node = i;
    P.nodeVisited = 1u << st.node; P.charted[st.node] = 100;
    revealPaths(st.sx, st.sy, st.node);
    st.alloc[HUNT] = 1;
    logLine(C_HI, "you wake up in town. the shop ($) is open.");
    logLine(C_TXT, "click a node on the map to walk there, then put your energy into activities.");
}

// ---- combat skills (the skills tab): every class has 5 skill trees of active and passive skills ----
// Like diablo 2: one point per character level, skills sit in rows that open at character levels
// (CS_ROW_LV), and some need other skills of the same tree first (at least 1 point in each). All
// placeholders for now: the names and trees are set, the effects aren't in yet.
enum { CL_SWORDSMAN, CL_N };
static const char* CLASS_NAME[CL_N] = { "swordsman" };
static const int CS_TREES = 5, CS_MAX = 12, CS_MAX_RANK = 10, CS_ROWS = 6;
static const int CS_ROW_LV[CS_ROWS] = { 1, 6, 12, 18, 24, 30 };
struct CSkill { const char* name; bool active; int row, col; int pre[2]; const char* desc; };
struct CTree { const char* name; int n; CSkill s[CS_MAX]; };
static const CTree CTREES[CL_N][CS_TREES] = { {
    { "blade", 6, {
        { "slash",          true,  0, 0, { -1, -1 }, "a quick cut at one foe" },
        { "keen edge",      false, 0, 2, { -1, -1 }, "your sword cuts deeper" },
        { "cleave",         true,  1, 0, {  0, -1 }, "a wide swing that hits the whole pack" },
        { "bleeding cut",   true,  2, 1, {  0,  1 }, "a cut that keeps hurting" },
        { "whirling blade", true,  3, 0, {  2, -1 }, "spin through every foe around you" },
        { "thousand cuts",  true,  5, 1, {  3,  4 }, "a flurry too fast to see" } } },
    { "guard", 6, {
        { "parry",          false, 0, 1, { -1, -1 }, "turn aside some blows" },
        { "shield bash",    true,  1, 0, {  0, -1 }, "stun a foe with your shield" },
        { "iron skin",      false, 1, 2, { -1, -1 }, "more hard defence" },
        { "counter",        false, 2, 1, {  0, -1 }, "strike back after a parry" },
        { "bulwark",        true,  3, 2, {  2, -1 }, "brace yourself: take far less damage for a while" },
        { "unbreakable",    false, 5, 1, {  3,  4 }, "you can't drop below 1 health once a fight" } } },
    { "mastery", 6, {
        { "sword mastery",  false, 0, 0, { -1, -1 }, "more attack with swords" },
        { "blade sense",    false, 0, 2, { -1, -1 }, "more hit" },
        { "two-handed",     false, 1, 0, {  0, -1 }, "great swords swing harder" },
        { "dual blades",    false, 2, 2, {  0,  1 }, "fight with a sword in each hand" },
        { "weapon focus",   false, 3, 1, {  1, -1 }, "more critical hits" },
        { "blade saint",    false, 5, 1, {  2,  4 }, "every sword skill gets stronger" } } },
    { "warcry", 6, {
        { "shout",          true,  0, 1, { -1, -1 }, "scare the pack: foes hit less" },
        { "taunt",          true,  1, 0, {  0, -1 }, "make the biggest foe come at you" },
        { "battle cry",     true,  1, 2, {  0, -1 }, "your attack rises for a while" },
        { "war banner",     true,  3, 1, {  1,  2 }, "plant a banner: health back over time" },
        { "fearless",       false, 2, 2, { -1, -1 }, "ambushes don't catch you off guard" },
        { "rallying roar",  true,  5, 1, {  3, -1 }, "every warcry at once" } } },
    { "footwork", 6, {
        { "dash",           true,  0, 0, { -1, -1 }, "close in on a foe at once" },
        { "sidestep",       false, 0, 2, { -1, -1 }, "more flee" },
        { "lunge",          true,  1, 0, {  0, -1 }, "a long thrust from out of reach" },
        { "riposte",        true,  2, 2, {  1, -1 }, "dodge and strike back in one move" },
        { "quick feet",     false, 3, 1, {  1, -1 }, "more attack speed" },
        { "wind step",      true,  5, 1, {  2,  3 }, "strike every foe before they can move" } } },
} };
static int csSpent() { int s = 0; for (int t = 0; t < CS_TREES; t++) for (int i = 0; i < CS_MAX; i++) s += st.cskill[t][i]; return s; }
static int csPoints() { return tmax(0, st.level - csSpent()); }   // one point per character level
static int csTreeSpent(int t) { int s = 0; for (int i = 0; i < CS_MAX; i++) s += st.cskill[t][i]; return s; }
// why a point can't go into this skill right now ("" = it can)
static std::string csBlock(int t, int i) {
    const CSkill& k = CTREES[st.cls][t].s[i];
    if (st.cskill[t][i] >= CS_MAX_RANK) return "maxed";
    if (st.level < CS_ROW_LV[k.row]) return fmt("needs character level %d", CS_ROW_LV[k.row]);
    for (int p : k.pre) if (p >= 0 && !st.cskill[t][p]) return fmt("needs %s first", CTREES[st.cls][t].s[p].name);
    if (!csPoints()) return "no skill points left";
    return "";
}
// a point can come back out only if nothing learned depends on it being there
static bool csCanRefund(int t, int i) {
    if (!st.cskill[t][i]) return false;
    if (st.cskill[t][i] > 1) return true;
    for (int j = 0; j < CTREES[st.cls][t].n; j++) for (int p : CTREES[st.cls][t].s[j].pre) if (p == i && st.cskill[t][j]) return false;
    return true;
}

static std::string g_savePath = "ascii.sav";
static void saveGame() { FILE* f = fopen(g_savePath.c_str(), "wb"); if (!f) return; fwrite(&st, sizeof st, 1, f); fclose(f); }
static bool loadGame() {
    FILE* f = fopen(g_savePath.c_str(), "rb"); if (!f) return false;
    State t; memset(&t, 0, sizeof t); size_t n = fread(&t, 1, sizeof t, f); fclose(f);
    // saves up to version 4 had 16-place zones: keep the character, bag and which zones you've seen,
    // and start every zone's places fresh (the zones are bigger now), standing in the start town
    bool old = t.magic == SAVE_MAGIC && t.version >= 1 && t.version <= 4;
    if (old) {
        const size_t SEC0 = offsetof(State, sec), TAIL = SEC0 + sizeof(OldSectorProg) * WORLD * WORLD;
        if (n < TAIL) return false;
        const u8* raw = (const u8*)&t; OldSectorProg osp[WORLD][WORLD]; memcpy(osp, raw + SEC0, sizeof osp);
        OldTail ot; memset(&ot, 0, sizeof ot); if (n > TAIL) memcpy(&ot, raw + TAIL, tmin(sizeof ot, n - TAIL));
        u32 ver = t.version;
        memset(t.sec, 0, sizeof t.sec);
        for (int x = 0; x < WORLD; x++) for (int y = 0; y < WORLD; y++) t.sec[x][y].visited = osp[x][y].visited;
        t.hp = ot.hp; t.mp = ot.mp; t.autoEx = 0; t.repeat = 0;
        for (int s = 0; s < 6; s++) t.stat[s] = ot.stat[s]; t.statPts = ot.statPts;
        st = t; g_seed = st.seed;
        if (ver <= 3) { for (int s = 0; s < STAT_N; s++) st.stat[s] = STAT_BASE; st.statPts = STAT_PER_LEVEL * st.level; }
        if (ver == 1) { st.hp = hpMax(); st.mp = mpMax(); }
        st.version = SAVE_VERSION;
        st.traveling = 0; st.running = 0;
        st.sx = START_X; st.sy = START_Y;
        Sector& S = curSec(); SectorProg& P = curProg(); P.visited = 1;
        for (int i = 0; i < S.nn; i++) if (S.n[i].kind == NK_TOWN) st.node = i;
        P.nodeVisited = 1u << st.node; P.charted[st.node] = 100;
        revealPaths(st.sx, st.sy, st.node);
        st.name[0] = (char)toupper((u8)st.name[0]);
        logLine(C_HI, "welcome back. the zones grew: you're in town, every place is waiting to be found again.");
        memset(st.toolLv, 0, sizeof st.toolLv); convertToolItems();
        for (int i = 0; i < TOOL_N; i++) if (!st.toolLv[i]) st.toolLv[i] = 1;
        return true;
    }
    bool v5 = t.magic == SAVE_MAGIC && t.version == 5 && n == offsetof(State, found);   // nothing found yet
    bool v6 = t.magic == SAVE_MAGIC && t.version == 6 && n == offsetof(State, kills);   // nothing killed yet
    bool v7 = t.magic == SAVE_MAGIC && t.version == 7 && n == offsetof(State, lore);   // old stat base, no lore
    bool v8 = t.magic == SAVE_MAGIC && t.version == 8 && n == offsetof(State, lore);   // no lore
    bool v9 = t.magic == SAVE_MAGIC && t.version == 9 && n == offsetof(State, toolLv); // tools were still gear
    bool v10 = t.magic == SAVE_MAGIC && t.version == 10 && n >= offsetof(State, cls) && n < sizeof t;   // no combat skills yet
    if (v10) { t.cls = 0; memset(t.cskill, 0, sizeof t.cskill); t.version = 11; }
    // version 12: the swordsman gets a sword (equipped), a blade and a falchion; the sling is taken away
    bool v11 = t.magic == SAVE_MAGIC && t.version == 11 && (v10 || n == sizeof t);
    if (v11) {
        int sl = itemId("sling");
        if (t.equip[S_WEAPON] == sl) t.equip[S_WEAPON] = -1;
        t.inv[sl] = 0;
        if (t.equip[S_WEAPON] >= 0) t.inv[t.equip[S_WEAPON]]++;
        t.equip[S_WEAPON] = itemId("sword");
        t.inv[itemId("blade")]++; t.inv[itemId("falchion")]++;
        t.version = SAVE_VERSION;
    }
    if (!v5 && !v6 && !v7 && !v8 && !v9 && !v10 && !v11 && (n != sizeof t || t.magic != SAVE_MAGIC || t.version != SAVE_VERSION)) return false;
    bool respec = v5 || v6 || v7;
    bool rediscover = respec || v8;   // version 9 changed what the hunt / explore discovery bits mean
    bool toolsFromGear = rediscover || v9;   // version 10 made tools character unlocks
    if (toolsFromGear) t.version = SAVE_VERSION;
    bool v1 = false, v2 = false, v3 = false;
    st = t; g_seed = st.seed;
    st.name[0] = (char)toupper((u8)st.name[0]);
    st.autoEx = 0; st.repeat = 0;   // repeat and auto-explore no longer exist
    st.alloc[SCAV] = 0;             // nor does scavenge
    if (rediscover) {
        for (int x = 0; x < WORLD; x++) for (int y = 0; y < WORLD; y++) for (int i = 0; i < MAXN; i++) { st.found[x][y][i][HUNT] = 0; st.found[x][y][i][EXPLORE] = 0; st.found[x][y][i][SCAV] = 0; }
        logLine(C_CYN, "exploring now turns up the creatures, gather spots, lore and dungeon entrances of each place.");
    }
    if (toolsFromGear) {   // the tool you had equipped (and spares in the bag) become unlocks; the basics are free
        memset(st.toolLv, 0, sizeof st.toolLv); convertToolItems();
        for (int i = 0; i < TOOL_N; i++) if (!st.toolLv[i]) st.toolLv[i] = 1;
    }
    // energy may have dropped below what's assigned
    for (int a = ACT_N - 1; a >= 0 && allocSum() > focusMax(); a--) while (st.alloc[a] > 0 && allocSum() > focusMax()) st.alloc[a]--;
    if (v1 || v2 || v3) {   // older characters get base stats and every point their levels earned
        for (int s = 0; s < STAT_N; s++) st.stat[s] = STAT_BASE;
        st.statPts = STAT_PER_LEVEL * st.level; st.version = SAVE_VERSION;
    }
    if (v1) { st.hp = hpMax(); st.mp = mpMax(); }
    if (respec) {   // version 8: every stat starts at 1 with STAT_START_PTS to spend
        for (int s = 0; s < STAT_N; s++) st.stat[s] = STAT_BASE;
        st.statPts = STAT_START_PTS + STAT_PER_LEVEL * (st.level - 1);
        st.hp = tmin(st.hp, hpMax()); st.mp = tmin(st.mp, mpMax());
        logLine(C_HI, fmt("your stats were reset to 1: you have %d points to spend (character tab).", st.statPts));
    }
    int runsBefore = st.totalRuns;
    updateGame();
    int done = st.totalRuns - runsBefore;
    logLine(C_HI, "welcome back.");
    if (done > 0) logLine(C_HI, fmt("while you were away you finished %d run%s.", done, done > 1 ? "s" : ""));
    return true;
}

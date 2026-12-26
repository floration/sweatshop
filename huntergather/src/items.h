// items.h - everything that can be found and everything that can be bought. Prices and texts live here and nowhere else.
#pragma once
#include "base.h"

enum How { H_HAND, H_NET, H_ROD, H_SHOVEL, H_PICK };
enum Item { RIVERSTONE, IRON, COPPER, AMETHYST, GOLD, EMERALD, APPLE, PEAR, MUSHROOM, PINECONE, SUNFLOWER, COCONUT, SCALLOP, STARFISH, CONCH, MORPHO, BRIMSTONE, STAG, DRAGONFLY, LADYBUG, SCARAB, PERCH, KOI, CLOWNFISH, PUFFER, MACKEREL, AMMONITE, TRILOBITE, TOOTH, POT, COIN, MASK, ANTLER, WATCH, PAINTING, MICROSCOPE, POTATO, ITEMS };
// size: the longest side in meters when it lies in the world. turn, tilt: how it is shown on a plinth, in degrees
struct ItemDef { const char *key, *name, *line, *where; int value; How how; float size, turn, tilt; };
static const ItemDef ITEM[ITEMS] = {
    { "riverstone", "River Stone", "Rolled smooth by a stream that is long gone. Two veins of quartz run through it.", "Around the pond", 8, H_HAND, 0.38f, 0, 0 },
    { "iron", "Iron Ore", "Heavy, dark and rusty around the edges.", "Rocks in the quarry", 35, H_PICK, 0.40f, 0, 0 },
    { "copper", "Native Copper", "Pure metal, straight out of the rock. The green parts have seen some rain.", "Rocks in the quarry", 45, H_PICK, 0.40f, 0, 0 },
    { "amethyst", "Amethyst", "Purple quartz. It grew slower than your fingernails.", "Rocks in the quarry", 70, H_PICK, 0.42f, 0, 0 },
    { "gold", "Gold in Quartz", "Everybody goes quiet for a second when this one comes out.", "Rocks in the quarry, seldom", 120, H_PICK, 0.40f, 0, 0 },
    { "emerald", "Emerald", "Green six-sided columns in black rock.", "Dark rocks, with a steel pickaxe", 220, H_PICK, 0.42f, 0, 0 },
    { "apple", "Apple", "Red, crisp, and technically an exhibit.", "Apple trees west of the plaza", 10, H_HAND, 0.25f, 0, 0 },
    { "pear", "Pear", "Ripe for about eleven minutes a year. This is one of them.", "Pear trees south of the plaza", 14, H_HAND, 0.28f, 0, 0 },
    { "mushroom", "Red Mushroom", "Look, don't lick.", "Under the pines", 18, H_HAND, 0.42f, 0, 0 },
    { "pinecone", "Pinecone", "It opens when it is dry and closes when it rains.", "Shake a pine", 9, H_HAND, 0.30f, 0, 0 },
    { "sunflower", "Sunflower", "The seeds sit in two sets of spirals.", "Meadows", 16, H_HAND, 0.85f, 0, 0 },
    { "coconut", "Coconut", "One whole, one already opened. Very thoughtful of the tree.", "Palms on the island", 40, H_HAND, 0.42f, 0, 0 },
    { "scallop", "Scallop", "Its owner had around two hundred eyes.", "Beaches in town", 14, H_HAND, 0.32f, 0, 0 },
    { "starfish", "Starfish", "Lose an arm, grow an arm.", "Beaches in town", 22, H_HAND, 0.42f, 0, 64 },
    { "conch", "Conch", "Hold it to your ear and you hear yourself.", "Beaches on the island", 75, H_HAND, 0.46f, 0, 0 },
    { "morpho", "Blue Morpho", "There is no blue pigment in it. The blue is made by the shape of its scales.", "Meadows. Walk softly", 60, H_NET, 0.50f, 180, 58 },
    { "brimstone", "Brimstone", "Looks like a leaf when it holds still, which is never.", "Meadows", 25, H_NET, 0.44f, 180, 58 },
    { "stag", "Stag Beetle", "Those jaws are for wrestling, not for biting.", "On tree stumps. Walk softly", 80, H_NET, 0.42f, 28, 14 },
    { "dragonfly", "Dragonfly", "Catches nineteen out of twenty things it goes after. Better than you.", "Over the pond", 45, H_NET, 0.52f, 180, 52 },
    { "ladybug", "Ladybug", "Six spots. The number has nothing to do with its age.", "In the grass", 20, H_NET, 0.30f, 28, 10 },
    { "scarab", "Golden Scarab", "Looks like jewelry, walks like it has somewhere to be.", "On the island. Walk softly", 180, H_NET, 0.36f, 28, 10 },
    { "perch", "Perch", "Striped like the reeds it hides in.", "The pond", 30, H_ROD, 0.50f, 0, 0 },
    { "koi", "Koi", "Can live longer than whoever caught it.", "The pond. Bites fast", 90, H_ROD, 0.60f, 0, 0 },
    { "clownfish", "Clownfish", "All of them are born male. The boss turns female.", "The sea", 70, H_ROD, 0.42f, 0, 0 },
    { "puffer", "Pufferfish", "It is not fat, it is annoyed.", "The sea. Bites fast", 110, H_ROD, 0.46f, 0, 0 },
    { "mackerel", "Mackerel", "Has to keep swimming or it sinks.", "The sea", 35, H_ROD, 0.55f, 0, 0 },
    { "ammonite", "Ammonite", "A squid in a snail's shell, gone since the dinosaurs.", "Crossed spots in the ground", 65, H_SHOVEL, 0.42f, 0, 0 },
    { "trilobite", "Trilobite", "Among the first animals that could see.", "Crossed spots in the ground", 95, H_SHOVEL, 0.44f, 0, 58 },
    { "tooth", "Rex Tooth", "Still sharp enough to be rude about it.", "Crossed spots in the ground, seldom", 130, H_SHOVEL, 0.42f, 0, 0 },
    { "pot", "Painted Pot", "Somebody carried water in this three thousand years ago.", "Crossed spots in the ground", 85, H_SHOVEL, 0.40f, 0, 0 },
    { "coin", "Old Coin", "It once bought a goat.", "Crossed spots in the ground, seldom", 110, H_SHOVEL, 0.32f, 0, 0 },
    { "mask", "Sun Mask", "Nobody knows whose face it is.", "Crossed spots on the island, with a good shovel", 300, H_SHOVEL, 0.48f, 0, 0 },
    { "antler", "Shed Antler", "Its owner is fine. They drop them every winter and grow bigger ones.", "Under the pines, seldom", 75, H_HAND, 0.60f, 0, 0 },
    { "watch", "Pocket Watch", "Stopped at ten to two. Nobody wrote down the year.", "Crossed spots in the ground, seldom", 120, H_SHOVEL, 0.36f, 0, 0 },
    { "painting", "Small Seascape", "Washed up without a name on it. The sea painted by someone who had seen it.", "Beaches in town, seldom", 95, H_HAND, 0.62f, 0, 0 },
    { "microscope", "Brass Microscope", "Left behind in the quarry by someone who was looking for something smaller.", "In the quarry, seldom", 130, H_HAND, 0.50f, 0, 0 },
    { "potato", "Familiar Potato", "It looks like somebody. Everybody says somebody else.", "Crossed spots in the ground, seldom", 66, H_SHOVEL, 0.38f, 0, 0 },
};

// The museum's wings. The order is the one of the "wdoor" and "stand" places and of NAMES in tools\museum.py.
enum Wing { W_BUGS, W_SEA, W_ANIMALS, W_PLANTS, W_FOSSILS, W_ROCKS, W_ARTIFACTS, W_HISTORY, W_ART, W_SCIENCE, W_ODD, WINGS };
struct WingDef { const char *name, *line; float r, g, b, lamp; u32 color; };      // r g b: the light in the room, lamp: how strong the one over the piece is
static const WingDef WING[WINGS] = {
    { "Bugs", "Six legs and up", 0.96f, 1.0f, 0.90f, 0.5f, 0x7fae45 }, { "Sea life", "Everything that is not on land", 0.62f, 0.80f, 1.0f, 1.0f, 0x2f8fc4 }, { "Animals", "Large, small, and not here right now", 1.0f, 0.95f, 0.88f, 0.5f, 0xb0703c }, { "Plants", "Please do not water the paintings", 1.12f, 1.14f, 1.02f, 0.2f, 0x3f9f62 },
    { "Fossils", "Very old news", 1.0f, 0.94f, 0.82f, 0.6f, 0xcfa766 }, { "Rocks", "They were here first", 0.52f, 0.52f, 0.66f, 1.8f, 0x8f74c8 }, { "Artifacts", "Old stuff", 1.0f, 0.90f, 0.78f, 0.6f, 0xd8743a }, { "History", "Not quite as old stuff", 0.80f, 0.74f, 0.68f, 1.2f, 0xa8344a },
    { "Art", "Somebody meant something by this", 1.08f, 1.07f, 1.05f, 0.4f, 0xe9bb3e }, { "Science", "How it works, as far as we know", 0.62f, 0.68f, 0.90f, 1.4f, 0x38569a }, { "Oddities", "We do not know either", 0.46f, 0.38f, 0.56f, 2.0f, 0x643f86 },
};
static const int ODD_NEEDS = 5;      // the basement stays locked until this many other wings are open
static const int WING_STEP = 25;      // the first wing is free, every further one costs this much more
static inline int wingOf(int i) {
    switch (i) {
    case MORPHO: case BRIMSTONE: case STAG: case DRAGONFLY: case LADYBUG: case SCARAB: return W_BUGS;
    case SCALLOP: case STARFISH: case CONCH: case PERCH: case KOI: case CLOWNFISH: case PUFFER: case MACKEREL: return W_SEA;
    case APPLE: case PEAR: case MUSHROOM: case PINECONE: case SUNFLOWER: case COCONUT: return W_PLANTS;
    case AMMONITE: case TRILOBITE: case TOOTH: return W_FOSSILS; case RIVERSTONE: case IRON: case COPPER: case AMETHYST: case GOLD: case EMERALD: return W_ROCKS;
    case POT: case COIN: case MASK: return W_ARTIFACTS; case ANTLER: return W_ANIMALS; case WATCH: return W_HISTORY; case PAINTING: return W_ART; case MICROSCOPE: return W_SCIENCE; default: return W_ODD; }
}
// the piece each wing gets in the test museum
static const int SAMPLE[WINGS] = { MORPHO, KOI, ANTLER, SUNFLOWER, AMMONITE, AMETHYST, MASK, WATCH, PAINTING, MICROSCOPE, POTATO };

enum Tool { T_HAND, T_NET, T_ROD, T_SHOVEL, T_PICK, TOOLS };
enum { IC_TOOL = ITEMS, IC_HAND = IC_TOOL + 8, IC_COIN, IC_BOAT, IC_MUSEUM, IC_APPLE };      // the icon sheet: every find, then net, wide net, rod, strong rod, shovel..., then these
struct Ware { const char *name, *line; int price, tool, level, icon; };      // tool -1: the boat
static const Ware WARE[] = {
    { "Net", "For anything with wings.", 40, T_NET, 1, IC_TOOL }, { "Shovel", "Dig where the ground is crossed.", 70, T_SHOVEL, 1, IC_TOOL + 4 }, { "Fishing Rod", "Cast near a shadow and wait for the real bite.", 110, T_ROD, 1, IC_TOOL + 2 }, { "Pickaxe", "Breaks the rocks in the quarry.", 160, T_PICK, 1, IC_TOOL + 6 },
    { "Wide Net", "Reaches further and forgives more.", 250, T_NET, 2, IC_TOOL + 1 }, { "Good Shovel", "Gets through the hard ground on the island.", 300, T_SHOVEL, 2, IC_TOOL + 5 }, { "Strong Rod", "Casts further, and fish hold on for longer.", 320, T_ROD, 2, IC_TOOL + 3 }, { "Steel Pickaxe", "Two hits instead of three, and dark rock too.", 380, T_PICK, 2, IC_TOOL + 7 },
    { "Rowboat", "Tied up at the long pier. The island is not far.", 800, -1, 1, IC_BOAT },
};
static const int WARES = sizeof WARE / sizeof WARE[0], W_BOAT = WARES - 1;
static const char* TOOL_MODEL[TOOLS][2] = { { "", "" }, { "h_net", "h_net2" }, { "h_rod", "h_rod2" }, { "h_shovel", "h_shovel2" }, { "h_pick", "h_pick2" } };

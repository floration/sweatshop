// items.h - everything that can be found and everything that can be bought. Prices and texts live here and nowhere else.
#pragma once
#include "base.h"

enum How { H_HAND, H_NET, H_ROD, H_SHOVEL, H_PICK };
enum Item { RIVERSTONE, IRON, COPPER, AMETHYST, GOLD, EMERALD, APPLE, PEAR, MUSHROOM, PINECONE, SUNFLOWER, COCONUT, SCALLOP, STARFISH, CONCH, MORPHO, BRIMSTONE, STAG, DRAGONFLY, LADYBUG, SCARAB, PERCH, KOI, CLOWNFISH, PUFFER, MACKEREL, AMMONITE, TRILOBITE, TOOTH, POT, COIN, MASK, ITEMS };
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
};

enum Tool { T_HAND, T_NET, T_ROD, T_SHOVEL, T_PICK, TOOLS };
struct Ware { const char *name, *line; int price, tool, level, icon; };      // tool -1: the boat, -2: the museum's wing
static const Ware WARE[] = {
    { "Net", "For anything with wings.", 40, T_NET, 1, 32 }, { "Shovel", "Dig where the ground is crossed.", 70, T_SHOVEL, 1, 36 }, { "Fishing Rod", "Cast near a shadow and wait for the real bite.", 110, T_ROD, 1, 34 }, { "Pickaxe", "Breaks the rocks in the quarry.", 160, T_PICK, 1, 38 },
    { "Wide Net", "Reaches further and forgives more.", 250, T_NET, 2, 33 }, { "Good Shovel", "Gets through the hard ground on the island.", 300, T_SHOVEL, 2, 37 }, { "Strong Rod", "Casts further, and fish hold on for longer.", 320, T_ROD, 2, 35 }, { "Steel Pickaxe", "Two hits instead of three, and dark rock too.", 380, T_PICK, 2, 39 },
    { "Museum Wing", "Sixteen more plinths behind the boards.", 500, -2, 1, 43 }, { "Rowboat", "Tied up at the long pier. The island is not far.", 800, -1, 1, 42 },
};
static const int WARES = sizeof WARE / sizeof WARE[0];
enum { IC_HAND = 40, IC_COIN = 41, IC_BOAT = 42, IC_MUSEUM = 43, IC_APPLE = 44 };
static const char* TOOL_MODEL[TOOLS][2] = { { "", "" }, { "h_net", "h_net2" }, { "h_rod", "h_rod2" }, { "h_shovel", "h_shovel2" }, { "h_pick", "h_pick2" } };

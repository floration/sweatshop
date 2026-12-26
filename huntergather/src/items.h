// items.h - everything that can be found and everything that can be bought. Prices and texts live here and nowhere else.
#pragma once
#include "base.h"
#include "pack.h"

enum How { H_HAND, H_NET, H_ROD, H_SHOVEL, H_PICK, H_DETECT, H_TRACK, HOWS };      // the last two: found with the metal detector, measured after a dart put it to sleep
enum Item { RIVERSTONE, IRON, COPPER, AMETHYST, GOLD, EMERALD, APPLE, PEAR, MUSHROOM, PINECONE, SUNFLOWER, COCONUT, SCALLOP, STARFISH, CONCH, MORPHO, BRIMSTONE, STAG, DRAGONFLY, LADYBUG, SCARAB, PERCH, KOI, CLOWNFISH, PUFFER, MACKEREL, AMMONITE, TRILOBITE, TOOTH, POT, COIN, MASK, ANTLER, WATCH, PAINTING, MICROSCOPE, POTATO,
    TULIP, EGGSHELL, STRAWBERRY, FIREFLY, PUMPKIN, SALMON, HOLLY, MITTEN, LUNAMOTH, WINTERMOTH, EEL, BOTTLE, AMBER, SNAIL, METEORITE,
    LUMP, CUTAMETHYST, CUTEMERALD, CUTAMBER,
    DESERTROSE, SCORPION, OILLAMP, RAPTORCLAW, ORCHID, HERCULES, JADE, DARTFROG, EDELWEISS, TUSK, CHARFISH, SKATE, OBSIDIAN, SULFUR, SALAMANDER, TYPEWRITER, GRAMOPHONE, BUST, PEARL, SEAHORSE, CORAL, SHIPBELL, SEXTANT, RING, OLDKEY, TOYSOLDIER, MEDAL,
    FOX, FENNEC, JAGUAR, POLARBEAR, GOAT, ITEMS };      // saves count on this order: new ones go to the end
// size: the longest side in meters when it lies in the world. turn, tilt: how it is shown on a plinth, in degrees
struct ItemDef { const char *key, *name, *line, *where; int value; How how; float size, turn, tilt; };
struct WhenDef { float from, to; int seasons, sky, light; };      // light: the one a photo looks best in
static const WhenDef& kindWhen(int i); static int kindWing(int i), kindWork(int i), itemValue(int i);      // the same for the finds that come in families, see kinds.h
static const ItemDef BASE_ITEM[ITEMS] = {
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
    { "tulip", "Tulip", "People once paid a house for one of these. One.", "Meadows", 15, H_HAND, 0.62f, 0, 0 },
    { "eggshell", "Robin Eggshell", "Whoever lived in it has better things to do now.", "Under the pines", 48, H_HAND, 0.24f, 0, 18 },
    { "strawberry", "Strawberry", "Not a berry. A banana is one, but this is not.", "Meadows", 14, H_HAND, 0.24f, 0, 0 },
    { "firefly", "Firefly", "Nearly all of its light is light. A lamp turns most of it into heat.", "Meadows", 50, H_NET, 0.24f, 150, 16 },
    { "pumpkin", "Pumpkin", "Ninety percent water, ten percent decoration.", "Meadows", 26, H_HAND, 0.48f, 0, 0 },
    { "salmon", "Salmon", "It finds its way home across a whole ocean by smell.", "The sea", 75, H_ROD, 0.64f, 0, 0 },
    { "holly", "Holly", "The leaves grow spikes where something tried to eat them.", "Under the pines", 17, H_HAND, 0.40f, 0, 0 },
    { "mitten", "Lost Mitten", "The other one is also lost, just somewhere else.", "Under the pines, seldom", 60, H_HAND, 0.36f, 0, 0 },
    { "lunamoth", "Luna Moth", "It has no mouth. It lives for a week and does not waste it on lunch.", "Meadows. Walk softly", 85, H_NET, 0.50f, 180, 58 },
    { "wintermoth", "December Moth", "Wears a fur coat and flies when everybody else has given up.", "Meadows", 45, H_NET, 0.40f, 180, 58 },
    { "eel", "Eel", "Nobody has ever seen one lay an egg.", "The pond", 95, H_ROD, 0.70f, 0, 0 },
    { "bottle", "Message in a Bottle", "It says: \"Weather fine. Send pencils.\"", "Beaches", 140, H_HAND, 0.42f, 0, 0 },
    { "amber", "Amber", "Tree sap with a gnat in it that had other plans, forty million years ago.", "Beaches", 90, H_HAND, 0.28f, 0, 0 },
    { "snail", "Garden Snail", "Carries its house, and is never late, because nobody expects it.", "In the grass", 24, H_HAND, 0.30f, 0, 0 },
    { "meteorite", "Meteorite", "Cut open, it shows a pattern that takes a million years of cooling.", "Meadows, seldom", 160, H_HAND, 0.40f, 0, 0 },
    { "lump", "Unknown Find", "Something in a thick coat of clay. It could be anything, which is the best part.", "Now and then when digging or mining. The science lab can tell what it is", 25, H_HAND, 0.38f, 0, 0 },
    { "cutamethyst", "Cut Amethyst", "The same stone as before, only now it has opinions about light.", "Cut one in the science lab", 130, H_HAND, 0.30f, 0, 0 },
    { "cutemerald", "Cut Emerald", "Half of it ended up as dust on the table. The better half did not.", "Cut one in the science lab", 380, H_HAND, 0.30f, 0, 0 },
    { "cutamber", "Cut Amber", "Forty million years old and never looked better.", "Cut one in the science lab", 165, H_HAND, 0.30f, 0, 0 },
    { "desertrose", "Desert Rose", "Sand and gypsum pretending to be a flower. It fools everybody except bees.", "On the sand in the desert", 110, H_HAND, 0.40f, 0, 0 },
    { "scorpion", "Scorpion", "Glows green under black light. Nobody knows what that is good for.", "In the desert. Walk softly", 190, H_NET, 0.38f, 24, 8 },
    { "oillamp", "Oil Lamp", "Rub it all you want.", "Crossed spots in the desert", 240, H_SHOVEL, 0.40f, 0, 0 },
    { "raptorclaw", "Raptor Claw", "It was held off the ground while walking, to keep it sharp.", "Crossed spots in the desert, seldom", 320, H_SHOVEL, 0.38f, 0, 0 },
    { "orchid", "Jungle Orchid", "Its seeds are so small that one capsule holds a million of them.", "On the ground in the jungle", 130, H_HAND, 0.60f, 0, 0 },
    { "hercules", "Hercules Beetle", "Longer than a hand, and half of that is argument.", "In the jungle. Walk softly", 300, H_NET, 0.44f, 24, 10 },
    { "jade", "Jade Figure", "It has been smiling in the dark for twelve hundred years.", "Crossed spots in the jungle", 420, H_SHOVEL, 0.44f, 0, 0 },
    { "dartfrog", "Blue Dart Frog", "The color means no.", "In the jungle. Walk softly", 230, H_NET, 0.28f, 24, 0 },
    { "edelweiss", "Edelweiss", "Wears wool, because it lives up there all year.", "On the snowy island", 190, H_HAND, 0.46f, 0, 0 },
    { "tusk", "Mammoth Tusk", "You can count its years like the rings of a tree.", "Crossed spots in the snow", 600, H_SHOVEL, 0.62f, 0, 0 },
    { "char", "Arctic Char", "Lives further north than any other fish of the lakes.", "The pond on the snowy island", 260, H_ROD, 0.58f, 0, 0 },
    { "skate", "Old Ice Skate", "The left one. The right one is under the ice, still going.", "Lying around on the snowy island, seldom", 220, H_HAND, 0.44f, 0, 0 },
    { "obsidian", "Obsidian", "Glass made by a volcano. Broken right, it is sharper than steel.", "Rocks near the volcano", 230, H_PICK, 0.42f, 0, 0 },
    { "sulfur", "Sulfur", "Yellow, pretty, and best enjoyed from upwind.", "Rocks near the volcano", 170, H_PICK, 0.42f, 0, 0 },
    { "salamander", "Fire Salamander", "People thought it was born in the flames. It only slept in the firewood.", "Around the volcano. Walk softly", 290, H_NET, 0.46f, 20, 0 },
    { "typewriter", "Typewriter", "The E is worn out. It usually is.", "The flea market in the city", 260, H_HAND, 0.46f, 0, 0 },
    { "gramophone", "Gramophone", "It plays one record, and it is a waltz, whether you like it or not.", "The flea market in the city", 340, H_HAND, 0.60f, 0, 0 },
    { "bust", "Marble Bust", "He looks as if he had just been told the price.", "The flea market in the city", 420, H_HAND, 0.56f, 0, 0 },
    { "pearl", "Pearl", "An oyster's way of dealing with something that annoyed it.", "On the seabed at the reef", 260, H_HAND, 0.34f, 0, 0 },
    { "seahorse", "Seahorse", "The fathers carry the young ones, up to two thousand at a time.", "Swims around the reef", 220, H_NET, 0.36f, 0, 0 },
    { "coral", "Red Coral", "A whole town of tiny animals. This piece had come loose by itself.", "On the seabed at the reef", 130, H_HAND, 0.42f, 0, 0 },
    { "shipbell", "Ship's Bell", "It rang for lunch for forty years.", "Near the wreck at the reef, seldom", 360, H_HAND, 0.50f, 0, 0 },
    { "sextant", "Sextant", "Tells you where you are, as long as you know what time it is.", "Near the wreck at the reef, seldom", 330, H_HAND, 0.46f, 0, 0 },
    { "ring", "Lost Ring", "Someone took it off to go swimming.", "Under the sand, with a metal detector", 180, H_DETECT, 0.24f, 0, 0 },
    { "oldkey", "Old Key", "It fits something. That is all anybody can say.", "Under the sand, with a metal detector", 90, H_DETECT, 0.32f, 0, 0 },
    { "toysoldier", "Tin Soldier", "On guard since somebody was called in for dinner.", "Under the sand, with a metal detector", 120, H_DETECT, 0.32f, 0, 0 },
    { "medal", "Medal", "For bravery. It does not say whose.", "Under the sand, with a metal detector", 210, H_DETECT, 0.30f, 0, 0 },
    { "fox", "Fox", "It heard you long before you saw it, and stayed anyway.", "The woods in town. Follow the tracks", 280, H_TRACK, 0.95f, 38, 0 },
    { "fennec", "Fennec", "The ears are for cooling down. Hearing everything is a bonus.", "The desert. Follow the tracks", 340, H_TRACK, 0.72f, 38, 0 },
    { "jaguar", "Jaguar", "It lets you pass far more often than you will ever know.", "The jungle. Follow the tracks", 620, H_TRACK, 1.15f, 38, 0 },
    { "polarbear", "Polar Bear", "Its fur has no color, and the skin below is black.", "The snowy island. Follow the tracks", 760, H_TRACK, 1.25f, 38, 0 },
    { "goat", "Mountain Goat", "Goes up because it can.", "Around the volcano. Follow the tracks", 420, H_TRACK, 1.05f, 38, 0 },
};
// stones that were cut in the lab show the photo of the rough one
static inline int wild(int i) { return i == CUTAMETHYST ? AMETHYST : i == CUTEMERALD ? EMERALD : i == CUTAMBER ? AMBER : i; }
static inline int cutOf(int i) { return i == AMETHYST ? CUTAMETHYST : i == EMERALD ? CUTEMERALD : i == AMBER ? CUTAMBER : -1; }

// When something is around. Things without an entry are there at any hour, all year, in any weather.
enum { SPRING = 1, SUMMER = 2, AUTUMN = 4, WINTER = 8, WARM = 7, ALL_YEAR = 15 }; enum { ANY_SKY, IN_RAIN, CLEAR_SKY, AFTER_STORM }; enum { LOW_SUN, MOONLIGHT, RAINLIGHT };
static inline WhenDef whenOf(int i) {
    if (i >= ITEMS) return kindWhen(i); switch (i) {
    case APPLE: case PEAR: case MUSHROOM: return { 0, 24, WARM, ANY_SKY, LOW_SUN }; case SUNFLOWER: case STRAWBERRY: return { 0, 24, SUMMER, ANY_SKY, LOW_SUN }; case TULIP: case EGGSHELL: return { 0, 24, SPRING, ANY_SKY, LOW_SUN }; case PUMPKIN: case SALMON: return { 0, 24, AUTUMN, ANY_SKY, LOW_SUN }; case HOLLY: case MITTEN: return { 0, 24, WINTER, ANY_SKY, LOW_SUN };
    case MORPHO: return { 7, 19, WARM, ANY_SKY, LOW_SUN }; case BRIMSTONE: return { 6, 20, WARM, ANY_SKY, LOW_SUN }; case DRAGONFLY: return { 7, 20, WARM, ANY_SKY, LOW_SUN }; case LADYBUG: return { 5, 21, ALL_YEAR, ANY_SKY, LOW_SUN }; case STAG: return { 16, 8, WARM, ANY_SKY, LOW_SUN };
    case FIREFLY: return { 20, 3, SUMMER, ANY_SKY, MOONLIGHT }; case LUNAMOTH: return { 20, 5, WARM, ANY_SKY, MOONLIGHT }; case WINTERMOTH: return { 17, 8, WINTER, ANY_SKY, MOONLIGHT };
    case KOI: case CLOWNFISH: return { 5, 20, ALL_YEAR, ANY_SKY, LOW_SUN }; case PUFFER: return { 16, 10, ALL_YEAR, ANY_SKY, LOW_SUN }; case EEL: return { 19, 6, ALL_YEAR, ANY_SKY, MOONLIGHT };
    case SNAIL: return { 0, 24, WARM, IN_RAIN, RAINLIGHT }; case METEORITE: return { 20, 9, ALL_YEAR, CLEAR_SKY, MOONLIGHT }; case BOTTLE: case AMBER: return { 0, 24, ALL_YEAR, AFTER_STORM, LOW_SUN };
    case SCORPION: return { 17, 9, ALL_YEAR, ANY_SKY, MOONLIGHT }; case HERCULES: return { 16, 10, ALL_YEAR, ANY_SKY, MOONLIGHT }; case CHARFISH: return { 0, 24, ALL_YEAR, ANY_SKY, LOW_SUN };
    default: return { 0, 24, ALL_YEAR, ANY_SKY, LOW_SUN }; }
}
static inline std::string clockText(float h, bool minutes = false) { int m = (int)(h * 60 + 0.01f) % 1440; const int a = m / 60; char b[24]; if (minutes) snprintf(b, sizeof b, "%d:%02d %s", (a + 11) % 12 + 1, m % 60, a < 12 ? "AM" : "PM"); else snprintf(b, sizeof b, "%d %s", (a + 11) % 12 + 1, a < 12 ? "AM" : "PM"); return b; }
static const char* SEASON[4] = { "Spring", "Summer", "Autumn", "Winter" };
// "Only in summer, from 8 PM to 3 AM", empty for things that are always there
static inline std::string whenText(int i) {
    const WhenDef w = whenOf(i); std::string s; auto add = [&](const std::string& t) { s += s.empty() ? t : ", " + t; }; for (int k = 0; k < 4; k++) if (w.seasons == 1 << k) add(std::string("only in ") + (char)(SEASON[k][0] | 32) + (SEASON[k] + 1)); if (w.seasons == WARM) add("not in winter"); else for (int k = 0; k < 4; k++) if (w.seasons != ALL_YEAR && w.seasons >> k & 1 && !(w.seasons >> (k + 3) % 4 & 1) && w.seasons >> (k + 1) % 4 & 1) { int t = k; while (w.seasons >> (t + 1) % 4 & 1) t = (t + 1) % 4; add(std::string("from ") + (char)(SEASON[k][0] | 32) + (SEASON[k] + 1) + " to " + (char)(SEASON[t][0] | 32) + (SEASON[t] + 1)); }
    if (w.from != 0 || w.to != 24) add("from " + clockText(w.from) + " to " + clockText(w.to)); if (w.sky == IN_RAIN) add("when it rains"); if (w.sky == CLEAR_SKY) add("when the sky is clear"); if (w.sky == AFTER_STORM) add("washed up by a storm"); if (!s.empty() && s[0] >= 'a') s[0] = (char)(s[0] - 32); return s;
}

// The museum's wings. The order is the one of the "wdoor" and "stand" places and of NAMES in tools\museum.py.
enum Wing { W_BUGS, W_SEA, W_ANIMALS, W_PLANTS, W_FOSSILS, W_ROCKS, W_ARTIFACTS, W_HISTORY, W_ART, W_SCIENCE, W_ODD, WINGS };
struct WingDef { const char *name, *line; float r, g, b, lamp; u32 color; };      // r g b: the light in the room, lamp: how strong the one over the piece is
static const WingDef WING[WINGS] = {
    { "Bugs", "Six legs and up", 0.96f, 1.0f, 0.90f, 0.5f, 0x7fae45 }, { "Sea life", "Everything that is not on land", 0.62f, 0.80f, 1.0f, 1.0f, 0x2f8fc4 }, { "Animals", "Large, small, and not here right now", 1.0f, 0.95f, 0.88f, 0.5f, 0xb0703c }, { "Plants", "Please do not water the paintings", 1.12f, 1.14f, 1.02f, 0.2f, 0x3f9f62 },
    { "Fossils", "Very old news", 1.0f, 0.94f, 0.82f, 0.6f, 0xcfa766 }, { "Rocks", "They were here first", 0.52f, 0.52f, 0.66f, 1.8f, 0x8f74c8 }, { "Artifacts", "Old stuff", 1.0f, 0.90f, 0.78f, 0.6f, 0xd8743a }, { "History", "Not quite as old stuff", 0.80f, 0.74f, 0.68f, 1.2f, 0xa8344a },
    { "Art", "Somebody meant something by this", 1.08f, 1.07f, 1.05f, 0.4f, 0xe9bb3e }, { "Science", "How it works, as far as we know", 0.62f, 0.68f, 0.90f, 1.4f, 0x38569a }, { "Oddities", "We do not know either", 0.46f, 0.38f, 0.56f, 2.0f, 0x643f86 },
};
static const int GATE_NEEDS = 4;      // the big gate in the hall, with Art, Science and Oddities behind it, stays locked until this many wings are open
static const int WING_STEP = 25;      // the first wing is free, every further one costs this much more
static inline int wingOf(int i) {
    if (i >= ITEMS) return kindWing(i); switch (i) {
    case MORPHO: case BRIMSTONE: case STAG: case DRAGONFLY: case LADYBUG: case SCARAB: case FIREFLY: case LUNAMOTH: case WINTERMOTH: case SCORPION: case HERCULES: return W_BUGS;
    case FOX: case FENNEC: case JAGUAR: case POLARBEAR: case GOAT: case DARTFROG: case SALAMANDER: return W_ANIMALS; case CHARFISH: case PEARL: case SEAHORSE: case CORAL: return W_SEA; case ORCHID: case EDELWEISS: return W_PLANTS; case RAPTORCLAW: case TUSK: return W_FOSSILS; case DESERTROSE: case OBSIDIAN: case SULFUR: return W_ROCKS;
    case OILLAMP: case JADE: return W_ARTIFACTS; case SKATE: case TYPEWRITER: case SHIPBELL: case RING: case MEDAL: return W_HISTORY; case BUST: return W_ART; case GRAMOPHONE: case SEXTANT: return W_SCIENCE; case OLDKEY: case TOYSOLDIER: return W_ODD;
    case SCALLOP: case STARFISH: case CONCH: case PERCH: case KOI: case CLOWNFISH: case PUFFER: case MACKEREL: case SALMON: case EEL: return W_SEA;
    case APPLE: case PEAR: case MUSHROOM: case PINECONE: case SUNFLOWER: case COCONUT: case TULIP: case STRAWBERRY: case PUMPKIN: case HOLLY: return W_PLANTS;
    case EGGSHELL: case SNAIL: return W_ANIMALS; case BOTTLE: return W_HISTORY; case METEORITE: return W_SCIENCE; case MITTEN: return W_ODD;
    case AMMONITE: case TRILOBITE: case TOOTH: case AMBER: case CUTAMBER: return W_FOSSILS; case RIVERSTONE: case IRON: case COPPER: case AMETHYST: case GOLD: case EMERALD: case CUTAMETHYST: case CUTEMERALD: return W_ROCKS;
    case POT: case COIN: case MASK: return W_ARTIFACTS; case ANTLER: return W_ANIMALS; case WATCH: return W_HISTORY; case PAINTING: return W_ART; case MICROSCOPE: return W_SCIENCE; default: return W_ODD; }
}
// the piece each wing gets in the test museum
static const int SAMPLE[WINGS] = { MORPHO, KOI, ANTLER, SUNFLOWER, AMMONITE, AMETHYST, MASK, WATCH, PAINTING, MICROSCOPE, POTATO };

enum Tool { T_HAND, T_NET, T_ROD, T_SHOVEL, T_PICK, T_CAM, T_DET, T_DART, TOOLS };
enum { IC0 = 4000, IC_TOOL = IC0, IC_HAND = IC_TOOL + 12, IC_COIN, IC_BOAT, IC_MUSEUM, IC_APPLE, IC_BRUSH, IC_STAR, IC_CHISEL, IC_GLUE, IC_POLISH, IC_SCOPE, IC_LAB, IC_LETTER, IC_TRUCK, IC_BIKE, IC_MOTOR, IC_HELMET, IC_PLANE, IC_MAP, IC_PAW, IC_WRENCH };
static inline int toolIcon(int t, int level) { return t == 0 ? IC_HAND : t == T_DET ? IC_TOOL + 10 : t == T_DART ? IC_TOOL + 11 : IC_TOOL + (t - 1) * 2 + (level > 1); }      // the icon sheet: the first 92 finds, then (counted from IC0 on) net, wide net, rod, strong rod, shovel..., then these
struct Ware { const char *name, *line; int price, tool, level, icon; };      // tool -1: the boat, -2: the brushes for the workbench
static const Ware WARE[] = {
    { "Net", "For anything with wings.", 40, T_NET, 1, IC_TOOL }, { "Shovel", "Dig where the ground is crossed.", 70, T_SHOVEL, 1, IC_TOOL + 4 }, { "Fishing Rod", "Cast near a shadow and wait for the real bite.", 110, T_ROD, 1, IC_TOOL + 2 }, { "Pickaxe", "Breaks the rocks in the quarry.", 160, T_PICK, 1, IC_TOOL + 6 },
    { "Wide Net", "Reaches further and forgives more.", 250, T_NET, 2, IC_TOOL + 1 }, { "Good Shovel", "Gets through the hard ground on the island.", 300, T_SHOVEL, 2, IC_TOOL + 5 }, { "Strong Rod", "Casts further, and fish hold on for longer.", 320, T_ROD, 2, IC_TOOL + 3 }, { "Steel Pickaxe", "Two hits instead of three, and dark rock too.", 380, T_PICK, 2, IC_TOOL + 7 },
    { "Camera", "A photo of a find in the wild goes next to it in the museum.", 60, T_CAM, 1, IC_TOOL + 8 }, { "Zoom Camera", "For the ones that do not let you come close.", 280, T_CAM, 2, IC_TOOL + 9 }, { "Fine Brushes", "For the workbench in the museum. Cleans twice as fast.", 140, -2, 1, IC_BRUSH },
    { "Rowboat","Tied up at the long pier. The island is not far.", 800, -1, 1, IC_BOAT },
    { "Metal Detector", "Beeps faster the closer you get. For beaches and deserts.", 180, T_DET, 1, IC_TOOL + 10 }, { "Dart Rifle", "Puts an animal to sleep for a minute. It wakes up fine.", 450, T_DART, 1, IC_TOOL + 11 },
    { "Bicycle", "Nearly twice as fast as running, and it goes anywhere.", 220, -3, 1, IC_BIKE }, { "Truck", "Parked east of the pond. Drives to the desert and the city.", 1500, -4, 1, IC_TRUCK },
    { "Motorboat", "Takes you to the jungle, the volcano and the reef.", 2500, -5, 1, IC_MOTOR }, { "Diving Gear", "For the reef. Take the motorboat there and jump.", 1200, -6, 1, IC_HELMET }, { "Seaplane", "Lands on any water. The only way to the snow.", 6000, -7, 1, IC_PLANE },
};
enum { W_BOAT = 11, W_DETECTOR, W_DART, W_BIKE, W_TRUCK, W_MOTOR, W_DIVE, W_PLANE }; static const int WARES = sizeof WARE / sizeof WARE[0], WARE_PAGE = 12;      // the shop shows twelve at a time
static inline int rideOf(int w) { return w >= W_BIKE ? w - W_BIKE : -1; }      // bicycle, truck, motorboat, diving gear, plane: 0 to 4, the order of enum Ride in places.inc
static const char* TOOL_MODEL[TOOLS][2] = { { "", "" }, { "h_net", "h_net2" }, { "h_rod", "h_rod2" }, { "h_shovel", "h_shovel2" }, { "h_pick", "h_pick2" }, { "h_cam", "h_cam2" }, { "h_det", "h_det" }, { "h_dart", "h_dart" } };

// How good a piece is: as found, cleaned at the workbench, restored by somebody who knows how. Better ones sell for more and count for more.
// Perfect is only for work done by hand in the office or the lab without a mistake: it sells for more, but in the museum it counts like restored.
static const char* STATE[4] = { "As found", "Cleaned", "Restored", "Perfect" };
static const float STATE_PRICE[4] = { 1.0f, 1.35f, 1.9f, 2.4f };
static inline int restorePrice(int i) { return 5 + (int)(itemValue(i) * 0.4f); }
// The people in town who know about one kind of thing. Nobody has to talk to them. x, z: about where they stand, yaw: where they look
struct SpecDef { const char *name, *hello, *work; int who; u32 wings; float x, z, yaw; };
static const SpecDef SPEC[] = {
    { "Taxidermist", "Anything that crawls, swims or grows antlers, I can make it look alive again.", "set and brushed", 4, 1u << W_BUGS | 1u << W_SEA | 1u << W_ANIMALS, -12.4f, -7.4f, 0.5f },
    { "Botanist", "Plants are easy. They hold still, and they never argue about the label.", "pressed and preserved", 5, 1u << W_PLANTS, -10.2f, 6.4f, 0.4f },
    { "Archaeologist", "The deeper it lay, the more I want to see it. Show me what you dug up.", "put back together", 6, 1u << W_FOSSILS | 1u << W_ROCKS | 1u << W_ARTIFACTS, -19.5f, -12.0f, 0.8f },
    { "Antiquarian", "I buy old, I sell older, and I ask no questions about potatoes.", "repaired and polished", 7, 1u << W_HISTORY | 1u << W_ART | 1u << W_SCIENCE | 1u << W_ODD, 26.6f, -6.2f, -0.4f },
};
static const int SPECS = sizeof SPEC / sizeof SPEC[0]; static const float SPEC_PAYS = 1.25f;      // for things from their own field
static inline int specOf(int item) { for (int s = 0; s < SPECS; s++) if (SPEC[s].wings >> wingOf(item) & 1) return s; return 0; }
// what they say about a thing nobody has found yet: everything one has to know to get it
static const char* BASE_TIP[ITEMS] = {
    "Pebbles pile up around the pond in the south east. Just pick one up.", "Any pickaxe will do. Three hits on a rock in the quarry, up in the north west.", "In the same quarry rocks as iron, a little less often.", "Keep breaking quarry rocks. About one in five has it inside.", "Quarry rocks again, one in nine or so. They fill up after two minutes.", "The dark rocks have it, one in the quarry and three on the island. You need the steel pickaxe.",
    "Shake the apple trees west of the plaza.", "Shake the pear trees south of the plaza.", "It grows under the pines, in the woods to the west.", "Shake a pine, or look under one.", "They stand in the open meadows.", "Row to the island and shake a palm.", "All along the beaches in town.", "On the town's beaches, fewer than shells.", "Only on the island's beaches. You need the rowboat.",
    "It flies over the meadows. Hold Shift, walk up slowly, and swing the net from two steps away.", "Meadows, in town and on the island. The easy one to net.", "It sits on the two tree stumps, one south of the plaza and one in the west. Sneak, or it is gone.", "Always over the pond. Stand on the pier there and wait for it to stop.", "In the grass, on the ground. It hardly notices you.", "Only on the island, on the ground. Sneak up on it with a net.",
    "Cast near a shadow in the pond.", "The pond too, less often. It bites fast, so be ready.", "The sea, now and then. Cast from a beach or a pier.", "The sea, seldom. The pull is short, a strong rod helps a lot.", "The sea is full of them.", "Dig where the ground in town is crossed. It is the most common one.", "Crossed spots, in town or on the island.", "Crossed spots. On the island they turn up much more often.",
    "Crossed spots in town, about one in five.", "Crossed spots, mostly on the island.", "Only on the island, and only with the good shovel. Every third spot or so.", "There is one lying under the pines at any time. After you take it, the next one needs a few minutes.", "Crossed spots in town. Keep digging, it is one in fourteen.", "One washes up on the town's beaches every few minutes. Walk all the way round.", "Somebody keeps losing them in the quarry. Look on the ground between the rocks.", "Crossed spots in town. You will know it when you see it.",
    "They come up all over the meadows once winter is over.", "Look under the pines, that is where it falls out of the nest.", "Low in the grass of the meadows. Look for something red.", "Look for lights over the meadows after dark.", "The meadows are full of them, you will not miss it.", "They come in from the sea. Cast from a beach or a pier.", "It grows in the woods to the west, under the pines.", "People drop one in the woods every winter. Never two.",
    "It flies over the meadows at night. Sneak up on it with a net.", "Meadows, in the cold. Nothing else flies then, so it is easy to spot.", "It only leaves the mud of the pond in the dark. Cast near a shadow.", "Go round the beaches after a storm. The sea brings one every time.", "The sea throws it up in storms. Town beaches and the island.", "They come out into the grass when it is wet.", "Watch the sky on a clear night, then look in the meadows. It is still warm.",
    "Keep digging and mining. Now and then something comes up that nobody can name. The lab next to the science wing can.", "Take an amethyst to the wheel in the science lab.", "Take an emerald to the wheel in the science lab. Steady hands, please.", "Take a piece of amber to the wheel in the science lab.",
    "They lie on the sand in the desert. You need the truck to get there.", "It comes out in the desert when the sun goes down. Sneak, and swing early.", "Dig in the desert where the ground is crossed.", "Crossed spots in the desert. Every fourth one or so.",
    "In the jungle, between the big trees. The motorboat goes there.", "Jungle floor, from late afternoon to morning. Sneak up on it.", "Crossed spots in the jungle. The good shovel gets through the roots.", "It sits on the jungle floor and does not hide. Sneak anyway.",
    "On the snowy island, in the open. Only the seaplane gets you there.", "Crossed spots in the snow. Take the good shovel.", "Cast into the pond on the snowy island.", "Somebody left it on the snowy island. Walk around a little.",
    "Break the rocks around the volcano. A steel pickaxe opens the dark ones, and those have more of it.", "The rocks around the volcano, every other one.", "It walks around the foot of the volcano. Sneak.",
    "The flea market in the city, on some days.", "The flea market in the city, on some days. It is never cheap.", "The flea market in the city. The man at the last table knows what it is worth.",
    "In a shell on the seabed. Take the motorboat to the reef and put the diving gear on.", "It floats between the corals. The net works under water too.", "Loose pieces lie on the seabed. Leave the growing ones alone.", "Look around the wreck.", "Near the wreck. Whoever lost it got lost afterwards.",
    "Walk along a beach with the metal detector. When it beeps without a pause, dig.", "Metal detector, any beach, and the desert.", "The metal detector finds it, on the beaches.", "Metal detector. The desert has more of them than the beach.",
    "There are paw prints in the woods in the west. They lead away from it, or to it. Bring the dart rifle.", "Look for prints in the desert sand.", "Prints and chewed leaves in the jungle. Stay low, it hears well.", "Large prints in the snow. Hard to miss, in every way.", "Tracks around the volcano. It never goes far.",
};
// what the specialist does with an animal that was measured
static const char* TRACKED = "The taxidermist made this one from your measurements. The real one is back home.";

// ------------------------------------------------------------------ the rooms with something to do in them. The order is the one of NAMES in tools\rooms.py; they stand behind the wings
enum { R_LAB, R_OFFICE, R_GREEN, R_TANK, R_ARCHIVE, R_OBS, ROOMS };
struct RoomDef { const char *name, *line; float r, g, b, lamp; u32 color; int price, stars; };      // price: what opening it costs, stars: how many the museum needs. The observatory is always open, its telescope is what one buys
static const RoomDef ROOM[ROOMS] = {
    { "Science lab", "Ask it nicely, then use acid", 0.94f, 1.0f, 1.02f, 0.5f, 0x38569a, 600, 0 }, { "Restoration office", "Broken things come here to feel better", 0.98f, 0.88f, 0.76f, 1.2f, 0xb4633a, 400, 0 }, { "Greenhouse", "It is always the right season in here", 1.12f, 1.14f, 1.02f, 0.2f, 0x6bb548, 0, 2 },
    { "Aquarium", "They are looking at you", 0.60f, 0.78f, 0.98f, 1.1f, 0x1f9fa6, 0, 3 }, { "Archive", "Everything anybody ever wrote down", 0.88f, 0.76f, 0.62f, 1.5f, 0xb3924a, 0, 4 }, { "Observatory", "Mind the step, look up", 0.42f, 0.48f, 0.78f, 1.5f, 0x2c4256, 0, 0 },
};
// the tools in the office: simple, good, best. Each works on its own kind of find
enum { O_CHISEL, O_GLUE, O_POLISH, O_TOOLS };
struct WorkDef { const char *name, *line; int price[3], icon; };
static const WorkDef WORK[O_TOOLS] = {
    { "Chisel", "Knocks the last stone off fossils", { 120, 350, 900 }, IC_CHISEL }, { "Glue", "Puts pots, shells and bottles back together", { 120, 350, 900 }, IC_GLUE }, { "Polish", "Brings the shine back to metal", { 120, 350, 900 }, IC_POLISH },
};
static inline int workOf(int i) { if (i >= ITEMS) return kindWork(i); switch (i) { case AMMONITE: case TRILOBITE: case TOOTH: case RAPTORCLAW: case TUSK: return O_CHISEL; case POT: case BOTTLE: case CONCH: case OILLAMP: case BUST: return O_GLUE; case SHIPBELL: case SEXTANT: case RING: case OLDKEY: case MEDAL: case GRAMOPHONE: case TYPEWRITER: case SKATE: case COIN: case WATCH: case MICROSCOPE: case MASK: case COPPER: case GOLD: case METEORITE: return O_POLISH; default: return -1; } }
static inline int agesOf(int i) { return i == AMMONITE ? 180 : i == TRILOBITE ? 450 : i == TOOTH ? 67 : i == AMBER ? 40 : i == RAPTORCLAW ? 75 : 0; }      // million years; 0: nothing to date
static const float DATED_PAYS = 1.25f; static const int SCOPE_PRICE[2] = { 400, 2400 };

#include "kinds.h"
static const WhenDef& kindWhen(int i) { return kind(i).when; } static int kindWing(int i) { return kind(i).wing; } static int kindWork(int i) { return kind(i).f->work; } static int itemValue(int i) { return ITEM[i].value; }
static inline const char* tipOf(int i) { return species(i) ? kind(i).tip.c_str() : BASE_TIP[i]; }
static inline bool fishy(int i) { return species(i) ? kind(i).f->move == MV_FLOAT && ITEM[i].how != H_HAND : ITEM[i].how == H_ROD || i == SEAHORSE; }      // hangs in the water: on a little post in the museum, swimming in a tank

// ------------------------------------------------------------------ the halls. One wing holds sixteen cases with fourteen pieces each, in four rows; the numbers are the ones of tools\halls.py
static const int HALL_ROWS = 4, HALL_COLS = 4, CASES = 16, PER_CASE = 14; static const float CASE_Z[HALL_ROWS] = { 18.4f, 15.0f, 11.6f, 8.2f }, CASE_X[HALL_COLS] = { -11, -4.9f, 4.9f, 11 }, CASE_L = 5.4f, CASE_D = 1.5f, HALL_X = 14.8f, HALL_N = 3.75f, HALL_S = 24.3f;      // the first case is front left, when coming in
static const int FULL_WING = 100;      // this many pieces make a wing count as full
static std::vector<int> HALL[WINGS]; static short SLOT[MAXK];      // which find goes where: the ones of a wing in order, and back
static void loadHalls() { for (auto& h : HALL) h.clear(); for (int i = 0; i < KN; i++) { auto& h = HALL[wingOf(i)]; SLOT[i] = (short)h.size(); h.push_back(i); } for (int w = 0; w < WINGS; w++) if (HALL[w].size() > CASES * PER_CASE) fatal("Too many finds for one hall"); }
static inline vec3 caseAt(int c) { return V(CASE_X[c % HALL_COLS], 0, CASE_Z[c / HALL_COLS]); }      // measured from the middle of the wing
static inline vec3 slotAt(int n) { const int s = n % PER_CASE; return caseAt(n / PER_CASE) + V((s % 7 - 3) * 0.74f, s < 7 ? 0.80f : 1.15f, s < 7 ? 0.375f : -0.375f); }

// ------------------------------------------------------------------ the big skeleton on the stand in the entrance hall. Its parts turn up seldom, while digging and mining
static const int PARTS = 12; static const char* PART_NAME[PARTS] = { "skull", "lower jaw", "neck", "back", "left ribs", "right ribs", "pelvis", "left leg", "right leg", "arms", "front half of the tail", "tip of the tail" };

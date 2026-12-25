#pragma once
#include "base.h"
// All the numbers: balloons, towers, upgrades, maps, rounds. The reasons are in DESIGN.md.
// The B_ and T_ names in the code are older than the names on the screen; DESIGN.md lists both.

enum { DT_SHARP, DT_BLAST, DT_HEAT, DT_COLD, DT_ZAP };
static const char* DT_NAME[] = {"Sharp", "Blast", "Fire", "Cold", "Pops anything"};

// ---------------------------------------------------------------- balloons
enum { B_RED, B_BLUE, B_GREEN, B_YELLOW, B_PINK, B_BLACK, B_WHITE, B_METAL, B_STRIPED, B_CLAY,
       B_SLICK, B_ROCKET, B_ZAPPER, B_SMOKE, B_BUBBLER, B_MEDIC, B_STONE, B_DECOY,  // the specials: each one breaks a habit
       B_HEX, B_BRICK, B_PIPER, B_FLEA, B_WISP, B_BROOD,  // and six more of them
       B_TEAL, B_VIOLET, B_LEATHER, B_GLASS, B_WAX, B_COFFIN,  // plain ones again, added later. rankOf below says where they stand among the first ten
       B_ORANGE, B_LIME, B_INDIGO, B_CRIMSON, B_CYAN,  // the ladder goes on after violet, see rung below
       B_MINNOW, B_JELLY, B_WHALE, B_TURTLE, B_STINGRAY, B_LEVIATHAN, B_EEL, B_LANTERN,
       B_FOGHORN, B_PHANTOM, B_GLUTTON, B_KING, B_DIGGER, B_BREATH, B_KNOT, B_COUNT };
enum { MOD_CAMO = 1, MOD_REGROW = 2, MOD_ARMOR = 4, MOD_GILD = 8, MOD_BLOAT = 16, MOD_WRATH = 32, MOD_CHAIN = 64, MOD_CURSE = 128 };
static const int NMODS = 8;
struct ModDef { const char* name; char token; const char* note; const char* tip; };
static const ModDef MOD[NMODS] = {  // in the order of the bits above. The token is how the round list below writes it.
    {"Shrouded", '?', "Mold hides it from your towers.", "Get true sight: goggles, scopes, lanterns or a Witch-light."},
    {"Undying", '~', "A heart that grows its layers back.", "Finish it off. Don't just scratch it."},
    {"Ironclad", '#', "Iron, clay, oak or a beast with double health.", "Bring more damage per hit."},
    {"Gilded", '$', "Quick, and leaking stolen gold. Pop it and what's left is yours.", "Reach far forward: early pops pay best."},
    {"Bloated", '%', "Takes 3 more hits, then bursts and hits all around it for 2.", "Use it. Burst it in the middle of a crowd."},
    {"Wrathful", '^', "Each layer you pop enrages the other wrathful ones near it.", "Blasts and rings that catch all of them at once."},
    {"Shackled", '&', "Chained to the next one. The free drag along the slowed and the stunned.", "Slow the whole chain, or kill the one in front."},
    {"Cursed", '!', "Whatever pops it works at half speed for 3 seconds.", "Don't leave it all to one big tower."}};
struct BalloonDef { const char* name; float hp, speed, r; int kid, kidN, kid2, kid2N; int immune; const char* note; };
static const BalloonDef BD[B_COUNT] = {
    {"Blood Red", 1, 58, 15, -1, 0, -1, 0, 0, "The least of them. One hit."},
    {"Drowned Blue", 1, 74, 15.5f, B_RED, 1, -1, 0, 0, "A red one is hiding inside."},
    {"Rot Green", 1, 90, 16, B_BLUE, 1, -1, 0, 0, "A blue one inside. Three hits in all."},
    {"Bile Yellow", 1, 142, 16.5f, B_GREEN, 1, -1, 0, 0, "It smells the camp, and it hurries."},
    {"Raw Pink", 1, 172, 17, B_YELLOW, 1, -1, 0, 0, "The fastest of them. Finds every gap."},
    {"Pitch Black", 1, 104, 16, B_PINK, 2, -1, 0, 1 << DT_BLAST, "Thick hide: blasts do nothing. Two pink ones come out."},
    {"Bone White", 1, 104, 17, B_PINK, 2, -1, 0, 1 << DT_HEAT, "Burned once already: fire does nothing. Two pink ones come out."},
    {"Iron", 1, 72, 18, B_BLACK, 2, -1, 0, 1 << DT_SHARP | 1 << DT_COLD, "Sharp and cold things bounce off. Bring powder or magic."},
    {"Convict", 1, 120, 20, B_BLACK, 2, B_WHITE, 2, 0, "The stripes tell you who's inside: two black balloons and two white ones."},
    {"Grave Clay", 10, 128, 21, B_STRIPED, 2, -1, 0, 0, "Takes ten hits, or one big one, and cracks as it goes. Two Convicts inside."},
    {"Ichor", 1, 108, 17, B_PINK, 2, -1, 0, 1 << DT_COLD, "Sweats something foul. Cold and sap slide right off."},
    {"Hellfuse", 4, 78, 17, B_YELLOW, 2, -1, 0, 0, "Takes four hits. The first one lights its fuse, and off it goes."},
    {"Stormheart", 1, 96, 17, B_PINK, 2, -1, 0, 0, "Popping it shocks every tower close by for a moment."},
    {"Censer", 1, 100, 17, B_PINK, 2, -1, 0, 0, "Leaves a cloud when it pops. For a while, everything in it counts as shrouded."},
    {"Warden", 1, 92, 17, B_PINK, 2, -1, 0, 0, "Puts wards around the others. A ward soaks up one hit, no matter how big."},
    {"Plague Doctor", 1, 84, 17, B_PINK, 2, -1, 0, 0, "Stitches up everything near it: a lost layer, a cracked clay, even a beast."},
    {"Gravestone", 20, 56, 20, B_METAL, 2, -1, 0, 0, "Every hit does 1 less damage. Hits of 1 only do half."},
    {"Scapegoat", 20, 52, 19, B_BLUE, 3, -1, 0, 0, "Towers can't help aiming at it, while the others walk past."},
    {"Hexguard", 4, 88, 18, B_PINK, 2, -1, 0, 0, "A magic shield soaks up 8 damage, and magic only does half to it. Leave it alone for 2.5 seconds and the shield is whole again."},
    {"Brickwork", 12, 74, 20, B_PINK, 2, -1, 0, 0, "Twelve bricks. Every hit knocks out one, no matter how big. A blast knocks out three."},
    {"Grave Piper", 3, 80, 18, B_PINK, 2, -1, 0, 0, "Plays for the others: everything small near it walks a third faster."},
    {"Grave Flea", 2, 76, 17, B_PINK, 2, -1, 0, 0, "Jumps far ahead every few seconds, right over stakes and gates."},
    {"Wisp", 3, 96, 17, B_PINK, 2, -1, 0, 0, "Fades away for a second at a time. While it's gone, nothing can hit it."},
    {"Brood Sac", 8, 58, 20, B_GREEN, 2, -1, 0, 0, "Hatches a blue balloon every few seconds, up to six of them."},
    {"Mold Teal", 1, 84, 17, B_BLUE, 2, -1, 0, 0, "Two blue ones, side by side in one skin. The first that splits."},
    {"Bruise Violet", 1, 134, 17, B_PINK, 1, -1, 0, 0, "Somebody hit it before you did. A pink one inside, six hits in all."},
    {"Old Leather", 1, 98, 18, B_BLACK, 1, B_WHITE, 1, 1 << DT_BLAST | 1 << DT_HEAT, "Tanned and stitched: blasts and fire do nothing. Sharp things go right in. One black, one white inside."},
    {"Church Glass", 1, 112, 18, -1, 0, -1, 0, 0, "One hit breaks it, and out come five: pink, yellow, green, blue and red, all at their own speed."},
    {"Grave Wax", 6, 100, 18, B_VIOLET, 2, -1, 0, 0, "Takes six hits, but fire melts it three times as fast. Two violet ones inside."},
    {"Coffin Oak", 30, 88, 22, B_CLAY, 2, -1, 0, 0, "Takes thirty hits before the lid gives. Two Grave Clays are buried in it."},
    {"Ember Orange", 1, 118, 17, B_VIOLET, 1, -1, 0, 0, "Seven layers. The skin is torn, so you can see the violet one."},
    {"Venom Lime", 1, 146, 17, B_ORANGE, 1, -1, 0, 0, "Eight layers, an orange one on the next. It doesn't dawdle."},
    {"Midnight Indigo", 1, 102, 17.5f, B_LIME, 1, -1, 0, 0, "Nine layers. Slow, until you pop it and the lime one runs."},
    {"Clot Crimson", 1, 156, 17.5f, B_INDIGO, 1, -1, 0, 0, "Ten layers. Dark as old blood, and in a hurry."},
    {"Ghost Cyan", 1, 168, 18, B_CRIMSON, 1, -1, 0, 0, "Eleven layers, every color there is. Nearly as fast as pink."},
    {"Gravefin", 200, 58, 40, B_CLAY, 4, -1, 0, 0, "The smallest beast. Four Grave Clays inside."},
    {"Medusa", 350, 36, 40, B_CLAY, 2, -1, 0, 0, "Sheds pairs of pink balloons as it drifts along, until it runs out."},
    {"Dirge Whale", 700, 26, 58, B_MINNOW, 4, -1, 0, 0, "Huge and slow. Four Gravefins inside."},
    {"Crypt Turtle", 900, 25, 52, B_MINNOW, 3, -1, 0, 0, "Hides in its shell now and then. Only blasts and rot get through properly."},
    {"Night Ray", 220, 125, 30, B_CLAY, 4, -1, 0, 1 << DT_SHARP | 1 << DT_BLAST, "Fast, always shrouded, and neither sharp things nor blasts work."},
    {"Leviathan", 4000, 19, 74, B_WHALE, 4, -1, 0, 0, "The great one. Four Dirge Whales inside."},
    {"Grave Eel", 1400, 62, 44, B_STINGRAY, 2, -1, 0, 0, "Dives under the path every few seconds, where nothing can touch it. Two Night Rays inside."},
    {"Lanternjaw", 2600, 23, 56, B_MINNOW, 6, -1, 0, 0, "Everything in its light takes half damage, except itself. Six Gravefins inside."},
    {"The Doomhorn", 85, 30, 46, B_YELLOW, 12, -1, 0, 0, "At every quarter of its health it sounds its horns and stuns the towers near it. Spread them out."},
    {"The Phantom", 550, 27, 60, B_CLAY, 3, -1, 0, 0, "Vanishes every few seconds and scatters shrouded balloons. Bring towers with true sight."},
    {"The Glutton", 3600, 25, 58, B_MINNOW, 4, -1, 0, 0, "Swallows balloons near it to heal. Clear its escort first."},
    {"The Hollow King", 20000, 22, 70, B_WHALE, 4, -1, 0, 0, "Changes skin at every quarter: hide, iron, blastproof, fireproof. Mix your damage."},
    {"The Gravedigger", 22000, 21, 64, B_LEVIATHAN, 1, -1, 0, 0, "Digs up ironclad Grave Clay far ahead of itself. Guard the end of the path too."},
    {"The Last Breath", 30000, 20, 74, B_LEVIATHAN, 2, -1, 0, 0, "It breathed into them all. Silences your most expensive tower again and again, and curses what floats near it."},
    {"The Knot", 40000, 18, 80, B_LEVIATHAN, 3, -1, 0, 0, "Every string ends here. Ties up your best towers, so they work at half speed. Learns a new trick at every quarter."},
};
static bool isBlimp(int t) { return t >= B_MINNOW; }
static bool isBoss(int t) { return t >= B_FOGHORN; }
static bool isSpecial(int t) { return t >= B_SLICK && t <= B_BROOD; }
static const int NSPECIAL = B_BROOD - B_SLICK + 1;
static const float HEX_WARD = 8;  // what a Hexguard's shield soaks up
static bool canArmor(int t) { return t == B_METAL || t == B_CLAY || t == B_COFFIN || isBlimp(t); }
// The ladder: one color inside the next, from red up to cyan. One hit takes a layer off, and the undying climb back up.
static const int NRUNG = 11, LADDER[NRUNG] = {B_RED, B_BLUE, B_GREEN, B_YELLOW, B_PINK, B_VIOLET, B_ORANGE, B_LIME, B_INDIGO, B_CRIMSON, B_CYAN};
static int rung(int t) { return t <= B_PINK ? t : t == B_VIOLET ? 5 : t >= B_ORANGE && t <= B_CYAN ? 6 + t - B_ORANGE : -1; }  // -1: not on it
static float rankOf(int t) {  // how strong a kind is, for towers that aim at the strongest and for the Glutton's meal
    if (rung(t) > 4) return 4.25f + 0.05f * rung(t);
    return t == B_TEAL ? 2.5f : t == B_GLASS ? 4.8f : t == B_WAX ? 4.9f : t == B_LEATHER ? 7.5f : t == B_COFFIN ? 9.5f : (float)t;
}
static const int NPLAIN = 21, PLAIN[NPLAIN] = {B_RED, B_BLUE, B_GREEN, B_YELLOW, B_PINK, B_VIOLET, B_ORANGE, B_LIME, B_INDIGO, B_CRIMSON, B_CYAN, B_TEAL, B_BLACK, B_WHITE, B_LEATHER, B_GLASS, B_WAX, B_METAL, B_STRIPED, B_CLAY, B_COFFIN};  // the order in the handbook
static const int NGLASS = 5, GLASS[NGLASS] = {B_PINK, B_YELLOW, B_GREEN, B_BLUE, B_RED};  // who is inside Church Glass, the fastest in front
static const char* SPECIAL_TIP[] = {  // what to do about it, for the handbook
    "Just pop it. Don't lean on slowing alone.", "Hit it hard, once, or wait until many towers can reach it.", "Pop it from far away. Don't crowd the path.", "Have true sight where you do most of your popping.",
    "Many small hits beat one big one. Rot ignores wards.", "Pop it first: set a tower to Strong.", "Bring damage per hit: javelins, marksmen, bombs.", "Things that don't aim are never fooled: nails, stakes, blasts.",
    "Don't let up: several towers on one stretch of path.", "Blasts, and lots of quick little hits.", "Pop it first: set a tower to Strong.", "Sap holds it on the ground.", "Fast towers, at more than one spot. Rot keeps working on it.", "Kill it early, far from the camp."};
static_assert(sizeof SPECIAL_TIP / sizeof *SPECIAL_TIP == NSPECIAL, "every special needs a tip");

// ---------------------------------------------------------------- towers
enum { T_DART, T_TACK, T_RANG, T_CANNON, T_SNOW, T_SAP, T_SNIPER, T_BOAT, T_PLANE, T_MAGE, T_MILL, T_DRUMS, T_FRUIT, T_TITAN, T_HERO, T_HOUND, T_JAR, T_HOOK, T_GATE, T_OMEN, T_BELL, T_MAW, T_COUNT };  // Save files know towers by these numbers: only ever add at the end.
static bool swims(int t) { return t == T_BOAT || t == T_MAW; }  // can only stand in water
static bool facesYou(int t) { return t == T_HOUND || t == T_HOOK || t == T_OMEN || t == T_DART || t == T_RANG || t == T_SNOW || t == T_SAP || t == T_SNIPER || t == T_MAGE || t == T_TITAN || t == T_HERO; }
struct Up { const char* name; int cost; const char* desc; };
struct TowerDef { const char* name; int cost; float r; char key; const char* desc; const char* tip; const char* path[2]; Up up[2][4]; };
static const TowerDef TD[T_COUNT] = {
    {"Cutthroat Chimp", 200, 15, 'Q', "Throws a dart that goes through two balloons.", "Cheap, and good in packs. Darts bounce off iron.", {"Malice", "Hands"},
     {{{"Long Throw", 100, "+30 range, darts go through one more."}, {"Grave Goggles", 180, "True sight. One more damage."}, {"Javelin", 750, "4 damage through 12 balloons."}, {"Gilded Death", 3400, "14 damage through 40, iron too. Double damage to beasts."}},
      {{"Quick Hands", 110, "Throws 30% faster."}, {"Both Hands", 280, "Two darts at once."}, {"Full Quiver", 950, "Three darts, 35% faster again."}, {"Pack Leader", 4200, "Five stronger darts. Cutthroats nearby throw 20% faster."}}}},
    {"Torment Wheel", 300, 16, 'W', "Shoots nails in eight directions.", "Put it on the inside of a bend, where the path wraps around it.", {"Crank", "Spouts"},
     {{{"Rusty Crank", 200, "Shoots 30% faster."}, {"Double Crank", 300, "20% faster again, +15 range."}, {"Pyre", 1200, "A ring of fire hits everything in range for 2. No use on white balloons."}, {"Inferno", 4600, "7 damage rings, twice as fast. Pops white too."}},
      {{"More Spouts", 170, "Twelve nails. A fire ring gets 1 more damage instead."}, {"Sixteen Spouts", 280, "And every nail goes through two. A fire ring gets 1 more damage."}, {"Flaying Blades", 1100, "Blades: 2 damage through 6 balloons."}, {"The Breaking Wheel", 4300, "24 blades, 5 damage, iron too."}}}},
    {"Reaper Lemur", 350, 15, 'E', "Throws a crooked blade out and back. It hits on both trips.", "Line it up along a straight piece of path.", {"Blade", "Wrist"},
     {{{"Long Blade", 200, "Half again as wide, hits 10 more."}, {"Tombstone Edge", 320, "Heavy and blunt: pops iron."}, {"Grim Orbit", 1300, "Swings all the way around without stopping. 3 damage."}, {"Three Dead Moons", 5000, "Three blades circling at once. 7 damage."}},
      {{"Fast Wrist", 190, "Throws 30% faster."}, {"Two at Once", 420, "Two blades."}, {"Razor Edge", 1400, "4 damage, 30% faster."}, {"The Harvest", 5200, "Three blades, 10 damage, double to beasts."}}}},
    {"Grave Cannon", 525, 17, 'R', "Fires a bomb that pops everything near it.", "Pops iron. Black balloons don't care.", {"Ruin", "Powder"},
     {{{"Wider Ruin", 300, "Blast 30% wider, hits 12 more."}, {"Coffin Nails", 450, "Every blast throws eight nails."}, {"Mass Burial", 1300, "Bursts into six small bombs. 2 damage."}, {"Black Rain", 5600, "5 damage, huge blasts, eight small bombs."}},
      {{"Long Barrel", 180, "+35 range, flies faster."}, {"Deafening", 420, "Stuns small balloons for half a second. Not beasts."}, {"Beast Slayer", 1300, "+18 damage to beasts, fires faster."}, {"Bane of Beasts", 6200, "+110 damage to beasts. Fires twice as fast."}}}},
    {"Rime Macaque", 400, 17, 'A', "Breathes a cold wind that slows balloons in range to half. Not iron.", "Put it where your other towers are already shooting.", {"Breath", "Winter"},
     {{{"Cold Breath", 220, "Breathes 30% more often."}, {"Death Chill", 380, "Freezes small balloons solid for a moment, 1 damage."}, {"Icicles", 1500, "4 damage per breath."}, {"White Death", 5200, "14 damage, half again the range."}},
      {{"Hollow Lungs", 200, "+25 range."}, {"Dead of Winter", 340, "Slows to a third, for longer."}, {"Endless Winter", 1300, "The cold never stops, and slows beasts properly."}, {"The Last Winter", 4700, "Much wider, and balloons crawl at a fifth of their speed."}}}},
    {"Blight Tamarin", 250, 14, 'S', "Covers one balloon at a time in sap. Half speed.", "The sap lasts through several layers. Needs a friend that pops.", {"Rot", "Pump"},
     {{{"Clotted Sap", 140, "Slower and much longer."}, {"Rotting Sap", 380, "Sticky balloons lose a layer every second."}, {"Black Rot", 1500, "8 damage a second."}, {"The Pestilence", 5400, "50 damage a second, and it splashes."}},
      {{"Splatter", 240, "The sap splashes over six balloons."}, {"Hand Pump", 320, "Squirts 40% faster."}, {"Embalming Tanks", 1400, "Three times faster, and beasts slow down properly."}, {"Flood of Filth", 4600, "Bigger splats, more range. Sticky balloons take 4 extra damage per hit."}}}},
    {"Deadeye Baboon", 375, 16, 'D', "Hits one balloon anywhere on the map for 2 damage.", "No range limit. Set it to Strong for beasts. Swarms are too much for it.", {"Rounds", "Trigger"},
     {{{"Hard Rounds", 260, "4 damage."}, {"Cold Iron Rounds", 450, "8 damage, iron too."}, {"Last Rites", 2100, "24 damage."}, {"The Executioner", 7800, "120 damage. Beasts stop for a moment, bosses don't."}},
      {{"Night Scope", 220, "True sight."}, {"Oiled Bolt", 350, "Shoots 35% faster."}, {"Blood Money", 1700, "Shoots 40% faster and earns $150 every round."}, {"Twin Barrels", 5200, "Three times faster, and 12 more damage."}}}},
    {"Ferryman", 450, 17, 'F', "Water only. Two seeking shells, long range.", "Worth every coin, wherever there is water. Only torpedoes pop iron.", {"Depths", "Guns"},
     {{{"Long Gun", 140, "+35 range, shells go through two more."}, {"Corpse Lantern", 240, "True sight. One more damage."}, {"Drowned Torpedo", 1300, "Adds a torpedo: blast damage, +15 to beasts."}, {"Ship of the Dead", 5800, "Four torpedoes, +50 each to beasts."}},
      {{"Fast Loader", 200, "Fires 30% faster."}, {"Deck Guns", 550, "Four shells."}, {"Broadside", 2100, "Six shells, 2 damage each."}, {"Black Armada", 6200, "Ten shells, 4 damage, faster."}}}},
    {"Carrion Flyer", 700, 17, 'Z', "Circles over the map and drops eight darts at a time.", "Ignores range, so you can park it anywhere. Its darts land far apart.", {"Talons", "Bombs"},
     {{{"More Talons", 280, "Twelve darts."}, {"Vulture Eye", 250, "True sight. Darts go through more balloons."}, {"Murder of Crows", 1600, "Sixteen darts, 2 damage, 40% faster."}, {"Sky of Knives", 8000, "24 darts, 6 damage, iron too."}},
      {{"Bone Bomb", 450, "Drops a bomb every 1.6 seconds."}, {"Heavier Load", 600, "Wider, 3 damage."}, {"Beast Hunter", 2300, "Rockets chase beasts, 40 damage each."}, {"The Red Vulture", 8800, "Four rockets at a time, 90 damage each."}}}},
    {"Mandrill Warlock", 450, 15, 'X', "Throws a cursed bolt that seeks and pops anything.", "The bolts have no weakness, but you pay for it. Fire does have one: white balloons.", {"Fire", "Storm"},
     {{{"Ember Curse", 300, "Adds a fireball with a small blast."}, {"Scorched Path", 850, "Sets the path on fire. Not for white balloons."}, {"Hellbreath", 3200, "Breathes fire instead: fast, 2 damage, through 5. No use on white balloons."}, {"Hell on Earth", 11000, "8 damage flames, twice as fast, bigger fires on the path."}},
      {{"Dark Study", 230, "Bolts and flames go through four more."}, {"Third Eye", 280, "True sight, +15 range."}, {"Storm Caller", 1700, "Lightning that jumps between 12 balloons for 2."}, {"Wrath of Heaven", 8200, "30 jumps, 12 damage, +60 to beasts, and throws small balloons back."}}}},
    {"Stake Mill", 900, 17, 'C', "Drops stakes on the path. Each pile pops six.", "Piles wait for the next rush. Works on shrouded ones too.", {"Piles", "Speed"},
     {{{"Bigger Piles", 550, "Each pile pops six more."}, {"Iron Stakes", 450, "Iron too."}, {"Impaler", 2300, "4 damage, pops 20."}, {"Field of Stakes", 11000, "15 damage, pops 60, lasts much longer."}},
      {{"Greased Gears", 450, "Drops 30% faster."}, {"Steam and Bone", 750, "35% faster again."}, {"Triple Chute", 2900, "Three piles at a time."}, {"Forest of Stakes", 9000, "Five piles, 3 damage, much faster."}}}},
    {"War Drums", 900, 18, 'V', "Towers in range fire 10% faster and reach 10% farther.", "Does nothing by itself. Two sets don't stack, the best one counts.", {"Rhythm", "Rite"},
     {{{"Louder", 350, "+30 range for the drums."}, {"Marching Beat", 900, "Towers fire 20% faster."}, {"Thunder Drum", 3200, "Every hit does 1 more damage. Sap doesn't hit, so it gets nothing."}, {"Drums of Doom", 9500, "35% faster and 3 more damage."}},
      {{"Witch-light", 450, "Towers in range get true sight."}, {"Grave Goods", 650, "Towers and upgrades in range cost 12% less."}, {"Battle Banner", 2600, "Towers in range pop anything."}, {"Heard in Hell", 7000, "Covers most of the map."}}}},
    {"Black Market", 800, 18, 'G', "Earns $80 at the end of every round.", "Pays for itself in ten rounds. Each further market earns a quarter less, down to a quarter.", {"Trade", "Hoard"},
     {{{"Unmarked Crates", 400, "$130 a round."}, {"Forbidden Fruit", 850, "$250 a round."}, {"Smugglers' Ring", 3200, "$700 a round."}, {"Shadow Empire", 13000, "$2,400 a round."}},
      {{"Blood Bank", 300, "4% interest on your cash each round, up to $100. Only your best one counts."}, {"Healing Herbs", 500, "Gives 2 lives back every round."}, {"Strongbox", 2400, "10% interest, up to $600."}, {"The Last Supper", 6500, "25% interest up to $1,600, and 10 lives a round."}}}},
    {"Dread Gorilla", 2500, 22, 'B', "Fires thirteen darts a second.", "The great one. Save up for it, then upgrade it.", {"Cannons", "Muscle"},
     {{{"Crimson Rays", 2200, "Rays: pop anything, through 2."}, {"Violet Rays", 3200, "2 damage through 3."}, {"Twin Judgment", 9500, "Two beams, 4 damage."}, {"Fallen Star", 30000, "15 damage through 8."}},
      {{"Long Barrels", 800, "+40 range."}, {"Soul Visor", 1100, "True sight, 20% faster."}, {"Grave Pound", 5200, "Pounds every 2.5 seconds: stuns and does 30 to all in range, shrouded too."}, {"World Breaker", 19000, "400 damage pounds that throw beasts back, each beast every 5 seconds at most."}}}},
    {"Captain Marrow", 500, 16, 'T', "Leads the troop with a slingshot. You only get one.", "Levels up without cash. Has two abilities: Dread Horn and Blood Oath.", {"", ""},
     {{{"", 0, ""}, {"", 0, ""}, {"", 0, ""}, {"", 0, ""}}, {{"", 0, ""}, {"", 0, ""}, {"", 0, ""}, {"", 0, ""}}}},
    {"Kennel Howler", 550, 16, 'Y', "Sends a hound up the path. It bites six balloons for 2 damage.", "Hounds run toward the balloons, so give them road in front. Put it near the end.", {"Pack", "Teeth"},
     {{{"Second Hound", 260, "Two hounds at a time."}, {"Long Legs", 340, "They run 40% faster and much farther."}, {"The Pack", 1700, "Five hounds, 3 damage."}, {"The Wild Hunt", 6500, "Eight hounds, 10 damage through 12."}},
      {{"Broken Teeth", 240, "2 more damage."}, {"Bone Crushers", 420, "Iron too, and +10 to beasts."}, {"Gravehound", 1900, "10 damage, +45 to beasts."}, {"Hellhound", 7000, "30 damage, +250 to beasts, and the bite burns for 40 a second."}}}},
    {"Soul Jar", 650, 16, 'H', "Collects a soul for every pop near it. At 20 souls, four ghosts fly out. They see everything.", "It needs others to do the popping. Put it where most of that happens.", {"Mouth", "Grudge"},
     {{{"Wider Mouth", 240, "+35 range."}, {"Thirst", 420, "Needs only 14 souls."}, {"Choir of the Lost", 2000, "Eight ghosts at a time."}, {"Open Grave", 7400, "Needs 8 souls. Sixteen ghosts, 5 damage."}},
      {{"Bitter Souls", 260, "4 damage."}, {"Old Grudge", 440, "Ghosts go through eight."}, {"Vengeance", 2100, "12 damage, +30 to beasts."}, {"The Wronged", 7800, "30 damage, +90 to beasts."}}}},
    {"Hook Colobus", 600, 15, 'N', "Throws a hook and drags one balloon back down the path. 3 damage, any kind.", "It buys time, not pops. The same balloon can't be dragged again right away, and it slips a little more each time.", {"Haul", "Barbs"},
     {{{"Longer Rope", 220, "+40 range, drags farther."}, {"Strong Arms", 380, "Farther still, and 25% faster."}, {"Anchor Hook", 1800, "Drags beasts too, a little way."}, {"The Long Way Back", 6000, "Small ones go very far, beasts twice as far, bosses a bit."}},
      {{"Barbed Hook", 240, "8 damage."}, {"Gutting Hook", 420, "15 damage, and it bleeds for 8 a second."}, {"Meat Hook", 1900, "50 damage, +60 to beasts."}, {"The Butcher", 6800, "150 damage, +350 to beasts."}}}},
    {"Lychgate", 550, 17, 'U', "Drops an iron gate across the path. Small balloons are stuck behind it until they have pushed it down.", "The more of them push, the sooner it falls. Beasts just knock it over. Put fire next to it.", {"Iron", "Spikes"},
     {{{"Thicker Bars", 240, "Holds twice as much."}, {"Second Gate", 420, "Two gates at a time."}, {"Cathedral Gate", 1900, "Holds nearly three times as much again, and stops beasts too."}, {"The Gates of Hell", 6800, "Three gates, three times as strong. Even bosses have to wait a moment."}},
      {{"Rusty Spikes", 260, "1 damage, twice a second, to everything leaning on it."}, {"Sharper Spikes", 440, "2 damage, and a fallen gate is back 30% sooner."}, {"Impaling Bars", 2000, "8 damage, +25 to beasts. Breaking through costs them four times that."}, {"The Grinder", 7000, "30 damage, +140 to beasts."}}}},
    {"Omen Aye-Aye", 600, 15, 'I', "Points one long finger at a balloon. The longer it points, the more it hurts: up to six times as much.", "Give it something big and leave it alone with it. Small ones pop before it gets angry.", {"Finger", "Eyes"},
     {{{"Long Nail", 240, "+30 range, 2 damage."}, {"It Remembers", 520, "Keeps half its anger when it moves on to the next one."}, {"Death Omen", 2700, "4 damage, +4 to beasts."}, {"You Are Next", 9500, "11 damage, +16 to beasts, and up to eight times as much."}},
      {{"Unblinking", 230, "True sight."}, {"Two Fingers", 580, "Points at two at once."}, {"A Full Hand", 3600, "Points at five at once, 3 damage."}, {"The Accused", 9200,"Points at ten at once, 6 damage."}}}},
    {"Passing Bell", 800, 18, 'O', "Tolls every 9 seconds. Everything on the map takes 1 damage and shows itself for 4 seconds.", "Shrouds fall off for all your towers, wherever they are. Next to no damage early on.", {"Bronze", "Voice"},
     {{{"Heavier Clapper", 380, "2 damage."}, {"Cracked Bronze", 620, "3 damage. Bursts wards, and stuns small balloons for a moment."}, {"The Great Bell", 2900, "5 damage, every 7 seconds."}, {"Doomsday", 10500, "15 damage, +120 to beasts."}},
      {{"Long Echo", 340, "Shrouds stay off for 7 seconds."}, {"Unbinding", 560, "Hearts, chains, rage and curses fall off for good."}, {"Silence", 2600, "After every toll, everything moves at half speed for 3 seconds. Beasts slow down less."}, {"Exorcism", 9000, "5 seconds, and they take 3 more damage from every hit. Shrouds never come back."}}}},
    {"Marsh Maw", 600, 17, 'P', "Water only. Swallows one small balloon whole, with everything inside it. Then it has to chew.", "The more layers, the longer it chews. It can only bite beasts, for 10.", {"Gut", "Teeth"},
     {{{"Strong Jaws", 320, "Chews 30% faster."}, {"Second Throat", 520, "Swallows two at once."}, {"Bottomless", 2600, "Four at once, 30% faster again."}, {"The Drain", 9500, "Eight at once, twice as fast."}},
      {{"More Teeth", 300, "Bites beasts for 25."}, {"Rows of Teeth", 520, "Bites beasts for 60."}, {"The Big Bite", 2500, "Bites for 250, and goes for beasts first. True sight, +30 range."}, {"Death Roll", 9000, "Bites beasts for 700."}}}},
};
// What missions add to every tower: a third path, and a fifth upgrade at the end of each of the three.
struct Third { const char* path; Up up[4]; Up five[3]; };
static const Third X3[T_COUNT] = {
    {"Venom", {{"Dirty Blades", 120, "Wounds bleed: 1 damage a second for 3 seconds."}, {"Foul Venom", 320, "3 a second."}, {"Widowmaker", 1100, "16 a second. Darts do 2 more damage, iron too."}, {"Thousand Cuts", 4000, "80 a second, and throws 40% faster."}},
     {{"Kingslayer", 22000, "60 damage through 80, four times that to beasts."}, {"The Whole Gang", 24000, "Nine darts, 8 damage, iron too. Cutthroats nearby throw twice as fast."}, {"The Slow Death", 24000, "600 a second."}}},
    {"Hooks", {{"Hooked Nails", 180, "Slows what it hits for a second."}, {"Tar Bucket", 320, "Half speed, for longer. +10 range."}, {"Iron Maiden", 1300, "3 damage, and small balloons stop for half a second."}, {"The Long Scream", 4800, "8 damage, iron too, and throws small balloons back."}},
     {{"The Sun Below", 28000, "30 damage rings, twice as fast, wider."}, {"The Iron Storm", 27000, "40 blades, 22 damage through 15."}, {"Endless Scream", 26000, "35 damage, twice as fast. Throws beasts back too."}}},
    {"Hunger", {{"Thirsty Blade", 220, "+2 damage to beasts."}, {"Taste of Blood", 380, "One more damage, +5 to beasts."}, {"The Reaping", 1500, "4 damage. Kills any beast below 12% health, but not bosses."}, {"Grim Appointment", 5200, "12 damage, +30 to beasts, kills them below 25%."}},
     {{"Eclipse", 30000, "Six blades circling, 26 damage."}, {"Harvest Moon", 29000, "Five blades, 40 damage, four times that to beasts. Iron too."}, {"The Last Harvest", 28000, "45 damage, +200 to beasts, kills them below 40%."}}},
    {"Siege", {{"Loose Powder", 260, "Fires 25% faster."}, {"Burning Pitch", 400, "What it hits burns for 3 a second."}, {"Grave Mortar", 1800, "Lobs bombs anywhere on the map. 3 damage."}, {"The Siege", 6500, "Three bombs at a time, 8 damage, burning for 30 a second."}},
     {{"The Sky Falls", 32000, "25 damage, twice as fast, wider still."}, {"Godkiller", 36000, "+900 damage to beasts and bosses."}, {"Nobody Left", 34000, "Six bombs, 40 damage, far wider."}}},
    {"Brittle", {{"Thin Ice", 240, "Chilled balloons take 1 more damage from every hit."}, {"Frozen Iron", 380, "Works on iron too. +10 range."}, {"Shatter", 1600, "3 more from every hit, beasts too. 2 damage of its own."}, {"Glass Bones", 5400, "8 more from every hit. Breathes twice as often."}},
     {{"Absolute Night", 30000, "70 damage, and freezes for longer."}, {"No Spring", 26000, "Half again as wide. Balloons crawl at a tenth of their speed."}, {"Heart of Ice", 30000, "25 more from every hit, half again as wide."}}},
    {"Amber", {{"Sweet Sap", 160, "Sticky balloons pay 20% more."}, {"Amber", 360, "They pay 35% more."}, {"Golden Rot", 1800, "They pay 60% more, and take 12 damage a second."}, {"Everything It Touches", 6200, "Double pay, 40 a second, splashes over twelve."}},
     {{"Plague Year", 30000, "400 a second, splashes over 25."}, {"The Drowning", 28000, "Covers 60 at once. They take 15 more damage per hit."}, {"The Golden Plague", 30000, "Triple pay, 200 a second, splashes over 30."}}},
    {"Crowds", {{"Split Round", 280, "Each shot jumps to one more balloon."}, {"Ricochet", 480, "Three jumps."}, {"Stray Bullets", 2000, "Eight jumps, 8 damage, iron too."}, {"Judge of Crowds", 7000, "Sixteen jumps, 30 damage."}},
     {{"The Long Goodbye", 36000, "900 damage. Beasts stop for longer."}, {"The Firing Squad", 34000, "Three times faster again, 40 damage, iron too. $600 a round."}, {"No Witnesses", 34000, "Thirty jumps, 150 damage."}}},
    {"Undertow", {{"Cold Current", 220, "Shells slow what they hit."}, {"Riptide", 420, "Half speed. One more damage."}, {"Whirlpool", 1900, "3 damage, and drags small balloons back."}, {"The Maelstrom", 6200, "8 damage, iron too. Drags beasts back as well."}},
     {{"Flagship of the Damned", 36000, "Eight torpedoes, +300 each to beasts."}, {"The Endless Fleet", 32000, "Sixteen shells, 16 damage, iron too."}, {"The Deep Takes All", 32000, "35 damage, twice as many shells."}}},
    {"Guns", {{"Tail Gunner", 320, "Also shoots at whatever is closest to it."}, {"Sharp Eyes", 420, "True sight, and the gun fires twice as fast."}, {"Strafing Run", 2400, "Three guns, 4 damage, iron too."}, {"Black Squadron", 8600, "Six guns, 14 damage."}},
     {{"Rain of Talons", 38000, "36 darts, 14 damage."}, {"The Vulture King", 40000, "Six rockets at a time, 180 damage each. Bombs do 16."}, {"Sky Without Birds", 40000, "Ten guns, 60 damage."}}},
    {"Unmaking", {{"Hex", 260, "What the bolt hits takes 1 more damage for 2 seconds."}, {"Drain", 420, "Each bolt also takes 1% of a beast's health, 50 at most. A tenth of that from bosses."}, {"Unmaking", 2600, "Two bolts. Any small balloon they touch turns into a Blood Red."}, {"The Empty Word", 9500, "Five bolts through ten, 2% of a beast each, 80 at most."}},
     {{"The Burning World", 42000, "35 damage flames, and the path burns for 25."}, {"Verdict of the Sky", 40000, "60 jumps, 50 damage, +600 to beasts."}, {"Never Were", 40000, "Nine bolts, twice as fast, 3% of a beast each, 300 at most."}}},
    {"Ground", {{"Barbed Stakes", 500, "Wounds bleed for 2 a second."}, {"Old Graves", 600, "Piles last three times longer and pop three more."}, {"Grasping Hands", 2800, "3 damage, iron too. Hands hold small balloons for a second."}, {"The Hungry Ground", 10500, "10 damage, +60 to beasts, and 40 a second after."}},
     {{"Valley of Stakes", 44000, "70 damage, each pile pops 150."}, {"A Thousand Stakes", 40000, "Nine piles at a time, 14 damage, iron too."}, {"It Swallows", 40000, "50 damage, +400 to beasts, and 200 a second after."}}},
    {"Blood", {{"Blood Beat", 400, "Towers in range do 1 more damage to beasts."}, {"War Paint", 800, "Their shots go through 30% more."}, {"Frenzy", 3400, "5 more damage to beasts."}, {"The Red Procession", 9800, "12 more to beasts, and through 60% more."}},
     {{"Heartbeat of Hell", 48000, "Towers fire twice as fast and do 8 more damage."}, {"Heard by the Dead", 30000, "Covers the whole map. Towers reach 25% farther."}, {"Blood Moon", 45000, "40 more to beasts, 3 more to all, through twice as many."}}},
    {"Favors", {{"Fence", 350, "Everything you sell pays back 80% instead of 70%."}, {"Bulk Price", 900, "Everything on the map costs 5% less. $60 more a round."}, {"Owed Favors", 3600, "10% less, and $300 more a round."}, {"The Whole Town", 12000, "16% less, and $1,200 more a round."}},
     {{"The Invisible Crown", 45000, "$8,000 a round."}, {"The Bank of Bones", 40000, "40% interest up to $8,000, and 25 lives a round."}, {"Everyone Owes", 45000, "25% less, and $5,000 more a round."}}},
    {"Wrath", {{"Bloodlust", 1200, "The longer it fires, the faster it gets. Up to 30%."}, {"Old Scars", 2000, "Up to 60%, and one more damage."}, {"Berserk", 8500, "Up to two and a half times as fast. 3 damage, iron too."}, {"The Beast Within", 26000, "Up to three times as fast, 12 damage through 5."}},
     {{"Dead Star", 95000, "70 damage through 15."}, {"The End of the World", 80000, "Pounds do 2,500, every second and a half."}, {"Rage Without End", 90000, "Up to four times as fast, 50 damage."}}},
    {"", {}, {}},
    {"Howl", {{"Keen Nose", 200, "True sight."}, {"Baying", 380, "Bitten balloons run at half speed for 2 seconds."}, {"Dread Howl", 1800, "4 damage, and throws small balloons back."}, {"The Black Dog", 6400, "15 damage, iron too, bites ten more. Beasts are thrown back."}},
     {{"The Hunt Never Ends", 32000, "Twelve hounds, 45 damage, twice as often."}, {"Mother of Hounds", 36000, "120 damage, +1,400 to beasts."}, {"The Last Howl", 31000, "Four hounds, 60 damage. Small balloons freeze in fear."}}},
    {"Grief", {{"Cold Touch", 200, "Ghosts slow what they touch to half."}, {"Lament", 400, "And it takes 2 more damage from every hit."}, {"Possession", 2200, "4 damage, and each touch takes half a percent of a beast's health, 50 at most."}, {"Mourning Choir", 7600, "Ten ghosts, 1% of a beast each, 100 at most. 5 more damage from every hit."}},
     {{"The Door Stays Open", 36000, "Thirty ghosts, 30 damage."}, {"Every Name Remembered", 38000, "150 damage, +600 to beasts."}, {"Grief of the World", 36000, "Eighteen ghosts, 2% of a beast each, 300 at most. 15 more damage from every hit."}}},
    {"Lines", {{"Second Line", 260, "Two hooks at once."}, {"Quick Reel", 420, "Throws 30% faster."}, {"Net of Hooks", 2000, "Five hooks, 5 damage."}, {"The Web", 6600, "Nine hooks, 15 damage, and small balloons stay stunned for a second."}},
     {{"Back Where You Began", 30000, "Small ones start over. Beasts go very far, bosses too."}, {"The Red Room", 34000, "700 damage, +2,500 to beasts."}, {"Nobody Leaves", 32000, "Sixteen hooks, 60 damage."}}},
    {"Welcome", {{"Cold Hinges", 220, "Whatever it held walks off at half speed for 2 seconds."}, {"Creaking", 400, "While held, they take 2 more damage from every hit."}, {"Slam", 1900, "10 damage and throws small ones back, when it drops and when it breaks."}, {"No Way Home", 6600, "Slams for 40, +150 to beasts. Held ones take 4 more."}},
     {{"Nobody Passes", 32000, "Five gates, four times as strong."}, {"Teeth of the World", 34000, "180 damage, +900 to beasts."}, {"The Way Is Shut", 32000, "Slams for 250, +1,500 to beasts, twice as often. Held ones take 12 more."}}},
    {"Bad Luck", {{"Black Cat", 220, "What it points at takes 1 more damage from every hit."}, {"Broken Mirror", 400, "And moves 30% slower."}, {"Thirteen", 2000, "When one dies, all around it take 15 damage."}, {"The Whole Family", 7000, "60 damage, and farther around. 4 more from every hit."}},
     {{"By Name", 36000, "60 damage, +80 to beasts, up to ten times as much."}, {"Everyone Is Guilty", 34000, "Points at thirty at once, 25 damage."}, {"Bloodline", 33000, "400 damage to all around. 15 more from every hit."}}},
    {"Wake", {{"Sleepless", 420, "Towers close to it can't be stunned, silenced or cursed."}, {"Call to Arms", 700, "After every toll they fire 30% faster for 2 seconds."}, {"Funeral March", 3000, "40% faster, for 3 seconds. +30 reach."}, {"The Dead Stand Up", 9800, "50% faster, for 4.5 seconds. +20 reach."}},
     {{"The Last Hour", 46000, "90 damage, +900 to beasts, every 5 seconds."}, {"The Hour of Nothing", 42000, "10 more from every hit, and small ones stand still for 1.5 seconds."}, {"Nobody Rests", 44000, "Twice as fast, for 7 seconds. +30 reach."}}},
    {"Lure", {{"Long Tongue", 260, "+45 range."}, {"Drowned Lantern", 440, "True sight. Small ones in reach slow down by 30%."}, {"Hungry Water", 2400, "Half speed, and 3 damage a second to everything in reach."}, {"The Undertow", 8800, "12 damage a second. Beasts slow down too."}},
     {{"Low Tide", 40000, "Twenty at once, and faster still."}, {"Nothing Too Big", 42000, "Bites for 3,500, and swallows beasts below 30% health. Not bosses."}, {"The Lake Wants Them", 38000, "100 damage a second."}}},
};
static const Up& upDef(int type, int p, int tier) { return tier >= 4 ? X3[type].five[p] : p == 2 ? X3[type].up[tier] : TD[type].up[p][tier]; }
static const char* pathName(int type, int p) { return p == 2 ? X3[type].path : TD[type].path[p]; }
// Horrors: two of a kind, each with a different fifth upgrade, and one eats all the others. One on the whole map, or two of different kinds after The Long Way Round.
struct HorrorDef { const char* name; int cost; const char* line; };
static const HorrorDef HR[T_COUNT] = {
    {"He Who Cuts", 70000, "He had friends once. Now he has their hands."}, {"The Flayed Wheel", 75000, "It turns by itself now. Nobody dares to stop it."}, {"Moonless", 80000, "It swallowed the moon, then looked for another."}, {"The Mouth of Ash", 90000, "Feed it anything. It all comes out burning."},
    {"The White Nothing", 75000, "Snow falls where it looks. Nothing gets up again."}, {"That Which Drips", 75000, "Don't ask what it's made of. You know their names."}, {"The Eye That Stays", 85000, "It hasn't blinked since the first round."}, {"What the Lake Kept", 85000, "Every ferry it ever sank came back as one."},
    {"The Sky's Carcass", 95000, "Something that big should not be up there."}, {"The Unspoken", 95000, "It says one word at a time, and things stop being."}, {"The Root of Thorns", 90000, "The stakes grow on their own now."}, {"The Pulse", 110000, "You feel it in your teeth before you hear it."},
    {"The Hoard", 120000, "It doesn't sell anymore. It only keeps."}, {"The First Beast", 160000, "Before the balloons, there was this."}, {"", 0, ""}, {"The Thousand Teeth", 80000, "It used to be a kennel. The door is still in there."}, {"Everyone You Popped", 85000, "They came back, all of them, together."}, {"The Many Hands", 80000, "Whatever tries to leave, one of them is holding it."},
    {"What the Gate Was For", 82000, "It was never there to keep them out."}, {"It Points at You", 85000, "Don't look up. It wants you to look up."}, {"One Stroke Too Many", 95000, "You counted along. It knew you would."}, {"The Bottom of the Lake", 88000, "It was never water."}};
// Legends: the last thing to buy. Any tower with a finished path can become one, but there is only ever one of each kind.
struct LegendDef { const char* name; int cost; const char* desc; };
static const LegendDef LG[T_COUNT] = {
    {"The First Cutthroat", 14000, "Four times the damage, longer reach, pops anything."}, {"The Endless Wheel", 16000, "Four times the damage and half again the range. Pops anything."},
    {"The Moon Eater", 16000, "Four times the damage and a wider swing. Pops anything."}, {"Judgment Day", 18000, "Four times the damage, bigger blasts. Black balloons feel it too."},
    {"The Pale King", 15000, "Half again the range, 20 more damage. What it chills takes 5 extra damage per hit, beasts too."}, {"The Black Death", 16000, "200 damage a second or more, over 40 balloons at a time."},
    {"The Last Word", 20000, "Six times the damage. Pops anything."}, {"Death's Own Ferry", 18000, "Four times the damage, torpedoes too. Pops anything."},
    {"The Carrion God", 22000, "Four times the damage, bombs and rockets too. Pops anything."}, {"The Voice Below", 24000, "Around three times the damage. Nothing resists it."},
    {"Field of the Dead", 22000, "Four times the damage, piles twice as deep. Pops anything."}, {"The Heart of Hell", 20000, "Towers in range fire a third faster still and do 4 more damage."},
    {"The Devil's Ledger", 25000, "$5,000 more every round."}, {"The Old God", 45000, "Four times the damage. Its pounds do 1,600 if it has them."}, {"", 0, ""},
    {"Master of the Hunt", 18000, "Four times the damage, and the hounds run half again as far. Bites anything."}, {"The Vessel", 20000, "Four times the damage, half again the range. Every soul counts double."}, {"The Hand Below", 17000, "Four times the damage, and beasts are dragged twice as far."},
    {"The Black Gate", 18000, "Holds four times as much for four times the damage, and beasts have to stop as well."}, {"The Hand of Fate", 19000, "Four times the damage, and it never forgets: its anger stays when it moves on."}, {"The Bell Below", 22000, "Four times the damage, and shrouds never come back."}, {"Old Mother Marsh", 19000, "Four times the bite, twice as many at once, from half again as far."}};
// Heroes: one per game, chosen when the first one is placed and never changed after that. All of them are the tower T_HERO; which one
// is in Game::hero. Save files know them by these numbers, so new ones only go at the end. level: the troop level at which this one joins.
enum { H_MARROW, H_CINDER, H_TALLOW, H_PENNY, H_AXE, H_NANA, NHERO };
struct HeroDef { const char* name; int cost, level; const char* job; const char* desc; const char* tip; const char* ab[2]; float cd[2]; const char* lv[11]; };
static const HeroDef HE[NHERO] = {
    {"Captain Marrow", 500, 2, "Good at everything", "Leads the troop with a slingshot.", "Never wrong, never the best.", {"Dread Horn", "Blood Oath"}, {60, 70},
     {"", "Slingshot.", "Shoots faster.", "Dread Horn: hurts every balloon, stuns all but bosses (key 1).", "True sight.", "2 damage, pops anything.",
      "Blood Oath: every tower 50% faster for 8 s (key 2).", "Shoots two stones at once.", "5 damage.", "Three stones, and faster.", "14 damage. Abilities come back twice as fast."}},
    {"Sister Cinder", 600, 6, "Burns crowds", "Throws coals that burst over a crowd.", "Fire does nothing to white balloons until level 5. Beasts barely notice.", {"Rain of Ash", "Path of Coals"}, {50, 60},
     {"", "Coals that burst over 8 balloons.", "Throws faster.", "Rain of Ash: everything on the map burns for 5 s (key 1).", "True sight.", "2 damage, pops white too.",
      "Path of Coals: the last stretch of the path burns for 8 s (key 2).", "Two coals at once.", "5 damage, wider bursts.", "Faster, and what it hits keeps burning.", "14 damage. Abilities come back twice as fast."}},
    {"Brother Tallow", 650, 8, "Helps the others", "Holds up a candle. Towers in its light fire faster, on top of any drums.", "Barely fights. Put your best towers around it.", {"Vigil", "Candle Mass"}, {60, 70},
     {"", "Towers in the light fire 10% faster.", "The light reaches farther.", "Vigil: for 10 s all towers have true sight and can't be stunned or cursed (key 1).", "True sight for all in the light.", "They do 1 more damage.",
      "Candle Mass: towers in the light fire twice as fast for 6 s (key 2).", "Wider light, 16% faster.", "Hot wax: 4 damage, slows to half.", "2 more damage for all in the light.", "25% faster, 3 more damage. Abilities come back twice as fast."}},
    {"Old Penny", 700, 11, "Finds money", "Digs up $50 after every round, and throws some of it.", "Poor in a fight. Hire early or not at all.", {"Rob the Dead", "Old Debts"}, {70, 90},
     {"", "$50 a round.", "$90 a round.", "Rob the Dead: pops pay double for 8 s (key 1).", "True sight.", "2 damage, pops anything.",
      "Old Debts: $12 at once for every round so far, once a round (key 2).", "$250 a round.", "Two coins, 5 damage.", "$500 a round.", "$1,000 a round, 12 damage. Abilities come back twice as fast."}},
    {"The Headsman", 650, 14, "Kills beasts", "Throws one heavy axe at the strongest thing in reach.", "Slow. Crowds walk right past.", {"The Drop", "Death Sentence"}, {45, 70},
     {"", "3 damage, +5 to beasts.", "Throws farther.", "The Drop: takes 15% of the strongest beast's health, 2% of a boss (key 1).", "True sight.", "5 damage, +18 to beasts, iron too.",
      "Death Sentence: beasts and bosses take half again the damage for 8 s (key 2).", "Two axes.", "14 damage, +60 to beasts.", "Finishes any beast below 10% health, but not bosses.", "45 damage, +260 to beasts. Abilities come back twice as fast."}},
    {"Nana Midnight", 600, 18, "Buys time", "With every tick of the clock, small balloons near it slip back.", "Hardly pops a thing. Needs others close by.", {"Stopped Clock", "Yesterday"}, {60, 80},
     {"", "A tick every 2.6 s. No damage.", "Reaches farther.", "Stopped Clock: all but bosses stand still for 5 s (key 1).", "True sight.", "Slows to half for 2 s, 1 damage.",
      "Yesterday: throws everything on the map back (key 2).", "Twice as far back, and beasts a little.", "4 damage. What it hits takes 2 more from every hit.", "Slows beasts too, reaches farther.", "20 damage, 6 more from every hit. Abilities come back twice as fast."}}};

// ---------------------------------------------------------------- maps: 1000 x 720 play area, sidebar on the right
struct Blob { int kind; float x, y, a, b; };  // kind 0 circle a, 1 box a x b, 2 box with round corners
struct MapDef {
    const char* name; const char* grade; const char* idea; int nPath; bool smooth;
    std::vector<float> path[2]; std::vector<Blob> water, land, solid; float baseX, baseY; float tun0, tun1; int tune; float bpm; int key; int lead; float tun2 = 0, tun3 = 0;  // up to two tunnels, as parts of the road
};
static bool inTun(const MapDef& m, float s, float L) { return (m.tun1 > 0 && s > m.tun0 * L && s < m.tun1 * L) || (m.tun3 > 0 && s > m.tun2 * L && s < m.tun3 * L); }
static const MapDef MD[] = {
    {"Bonewood Clearing", "Beginner", "A long path with pockets everywhere. Learn here.", 1, false,
     {{-40, 130, 290, 130, 290, 330, 125, 330, 125, 570, 470, 570, 470, 230, 660, 230, 660, 500, 850, 500, 850, 190}, {}},
     {{0, 210, 230, 46, 0}, {0, 565, 375, 44, 0}}, {}, {{1, 380, 65, 34, 26}, {1, 760, 90, 40, 28}, {1, 755, 610, 34, 26}, {0, 930, 610, 30, 0}, {0, 60, 480, 24, 0}}, 850, 130, 0, 0, 0, 84, 0, 0},
    {"Bleeding Canyon", "Gentle", "The path crosses itself. Shooting into the tunnel is no use.", 1, true,
     {{-40, 610, 150, 625, 320, 570, 430, 460, 520, 350, 620, 230, 740, 130, 870, 160, 930, 300, 910, 450, 800, 560, 660, 540, 580, 430, 500, 320, 400, 190, 260, 110, 130, 160, 90, 300, 150, 395, 240, 385, 280, 335}, {}},
     {{0, 760, 340, 62, 0}}, {}, {{1, 640, 665, 60, 26}, {1, 560, 70, 46, 30}, {0, 950, 640, 32, 0}, {0, 360, 680, 22, 0}, {0, 60, 480, 26, 0}}, 280, 300, 0.36f, 0.46f, 1, 96, 3, 2},
    {"Drowned Lagoon", "Medium", "One long bend around the lagoon. The Ferryman loves it.", 1, true,
     {{-40, 230, 90, 210, 210, 130, 380, 90, 560, 85, 740, 95, 870, 180, 900, 320, 820, 430, 800, 540, 690, 620, 520, 625, 350, 600, 230, 510, 130, 460}, {}},
     {{0, 500, 330, 118, 0}, {0, 600, 350, 112, 0}, {0, 410, 330, 90, 0}}, {}, {{0, 60, 70, 56, 0}, {0, 940, 610, 60, 0}, {1, 90, 640, 60, 34}, {0, 945, 60, 36, 0}}, 110, 420, 0, 0, 2, 92, -2, 1},
    {"Widow's Fork", "Tricky", "Two short trails that merge. Hold the merge, or split up.", 2, true,
     {{180, -40, 190, 90, 260, 200, 400, 270, 500, 350, 520, 460, 620, 560, 760, 570, 896, 482}, {860, -40, 840, 90, 750, 180, 600, 240, 500, 350, 520, 460, 620, 560, 760, 570, 896, 482}},
     {{1, 250, 505, 185, 88}}, {}, {{0, 430, 90, 54, 0}, {0, 630, 80, 40, 0}, {1, 930, 260, 40, 70}, {1, 400, 665, 60, 30}, {0, 60, 200, 34, 0}}, 900, 445, 0, 0, 0, 74, 5, 1},
    {"Sunken Crypt", "Expert", "A long spiral and hardly any dry land. Pick spots with care.", 1, true,
     {{-40, 130, 200, 120, 500, 110, 790, 120, 900, 210, 915, 360, 890, 520, 780, 610, 500, 620, 220, 610, 105, 510, 105, 340, 200, 250, 450, 230, 690, 250, 765, 350, 720, 465, 610, 510, 510, 465}, {}},
     {{2, 500, 360, 470, 330}}, {{1, 330, 420, 118, 62}, {0, 850, 60, 44, 0}, {1, 150, 45, 90, 24}, {1, 500, 685, 150, 26}, {0, 595, 335, 62, 0}}, {{0, 940, 675, 30, 0}}, 480, 440, 0, 0, 1, 78, -2, 1},
    {"Hellmouth", "Expert", "Two paths from two sides, one camp in the middle.", 2, true,
     {{-40, 120, 150, 110, 300, 140, 350, 260, 250, 350, 150, 440, 190, 580, 340, 620, 460, 560, 495, 396}, {1040, 600, 850, 610, 700, 580, 650, 460, 750, 370, 850, 280, 810, 140, 660, 100, 540, 160, 505, 324}},
     {}, {}, {{1, 120, 280, 52, 40}, {1, 880, 440, 52, 40}, {1, 440, 60, 60, 32}, {1, 560, 665, 60, 30}, {0, 70, 640, 40, 0}, {0, 940, 70, 40, 0}, {0, 385, 420, 26, 0}, {0, 615, 300, 26, 0}}, 500, 360, 0, 0, 2, 132, -4, 2},
    // the second page. New maps only ever go at the end: saves and records know them by number.
    {"Gibbet Hill", "Gentle", "Long switchbacks up a hill. One good spot covers two rows.", 1, false,
     {{-40, 650, 850, 610, 850, 490, 150, 450, 150, 320, 800, 290, 800, 165, 520, 150}, {}},
     {{0, 915, 95, 48, 0}}, {}, {{1, 250, 110, 40, 44}, {0, 600, 384, 24, 0}, {0, 60, 220, 28, 0}, {1, 950, 660, 28, 26}, {0, 330, 555, 20, 0}}, 460, 148, 0, 0, 0, 78, 2, 2},
    {"Rotwood Mire", "Medium", "Ponds in every bend. Boats fit nearly anywhere, the rest must squeeze in.", 1, true,
     {{-40, 360, 120, 340, 220, 220, 360, 150, 500, 210, 540, 340, 460, 460, 330, 540, 420, 640, 600, 640, 720, 560, 740, 420, 700, 280, 780, 160, 895, 165, 918, 240}, {}},
     {{0, 365, 330, 86, 0}, {0, 622, 470, 62, 0}, {0, 175, 540, 88, 0}, {0, 625, 105, 68, 0}, {0, 875, 550, 74, 0}, {0, 95, 120, 62, 0}}, {}, {{0, 250, 685, 24, 0}, {0, 945, 60, 32, 0}, {0, 945, 685, 26, 0}, {0, 610, 285, 20, 0}}, 925, 300, 0, 0, 2, 84, -5, 1},
    {"Plague Quarter", "Medium", "Narrow streets. The houses already took the best corners.", 1, false,
     {{-40, 110, 390, 110, 390, 270, 120, 270, 120, 600, 360, 600, 360, 430, 620, 430, 620, 130, 870, 130, 870, 600, 640, 600}, {}},
     {}, {}, {{1, 240, 500, 48, 46}, {1, 500, 245, 46, 62}, {1, 745, 420, 54, 78}, {1, 745, 225, 44, 34}, {1, 200, 190, 74, 28}, {1, 470, 545, 42, 42}, {1, 955, 400, 28, 76}, {1, 38, 440, 24, 66}, {1, 505, 45, 60, 26}, {1, 800, 685, 80, 22}}, 580, 600, 0, 0, 1, 88, 1, 0},
    {"Crow's Cross", "Tricky", "Two roads that cross twice. Fight over the crossings.", 2, true,
     {{-40, 120, 130, 130, 250, 220, 330, 360, 420, 500, 560, 580, 690, 500, 750, 360, 810, 230, 895, 215, 925, 300}, {-40, 600, 130, 590, 250, 500, 330, 360, 420, 220, 560, 140, 690, 220, 750, 360, 810, 490, 895, 505, 925, 420}},
     {{0, 185, 360, 60, 0}}, {}, {{0, 545, 360, 40, 0}, {0, 945, 85, 38, 0}, {0, 945, 640, 38, 0}, {0, 420, 680, 26, 0}, {0, 400, 50, 26, 0}}, 930, 360, 0, 0, 0, 90, -3, 2},
    {"The Blind Mine", "Expert", "Two long tunnels. Hit them hard while they are out in the open.", 1, true,
     {{-40, 600, 140, 605, 300, 590, 415, 490, 395, 355, 265, 270, 155, 180, 260, 90, 450, 110, 580, 220, 640, 380, 690, 540, 800, 620, 900, 520, 880, 380, 795, 290, 822, 180}, {}},
     {{0, 130, 420, 82, 0}}, {}, {{0, 535, 385, 28, 0}, {1, 560, 645, 56, 30}, {0, 720, 95, 40, 0}, {0, 950, 655, 30, 0}, {0, 50, 60, 36, 0}, {0, 785, 455, 24, 0}}, 845, 112, 0.21f, 0.40f, 1, 74, -4, 0, 0.55f, 0.76f},
    {"The Gullet", "Tricky", "Something swallowed the camp. It is a very short way down.", 1, true,
     {{500, -40, 505, 90, 440, 200, 425, 320, 510, 430, 580, 530, 520, 632}, {}},
     {{0, 235, 440, 84, 0}, {0, 770, 330, 88, 0}}, {}, {{0, 540, 270, 36, 0}, {0, 320, 220, 34, 0}, {0, 455, 520, 30, 0}, {1, 34, 150, 52, 15}, {1, 34, 320, 52, 15}, {1, 34, 620, 52, 15}, {1, 966, 120, 52, 15}, {1, 966, 470, 52, 15}, {1, 966, 630, 52, 15}}, 470, 660, 0, 0, 2, 104, -6, 2},
    // the third page
    {"The Long Penance", "Beginner", "The longest road there is, seven rows of it. Plenty of time to think.", 1, false,
     {{80, -40, 80, 630, 210, 630, 210, 90, 340, 90, 340, 470, 470, 470, 470, 90, 600, 90, 600, 630, 730, 630, 730, 90, 860, 90, 860, 540}, {}},
     {{0, 405, 612, 48, 0}}, {}, {{1, 145, 330, 16, 80}, {0, 665, 360, 24, 0}, {1, 958, 330, 18, 150}}, 860, 602, 0, 0, 1, 70, 4, 1},
    {"Kingsbarrow", "Gentle", "Once around the grave, then back around farther out. The top only covers the inner ring.", 1, true,
     {{540, -40, 535, 60, 545, 160, 600, 245, 660, 300, 682, 370, 655, 445, 585, 500, 490, 520, 395, 500, 325, 445, 300, 370, 325, 295, 385, 235, 400, 165, 345, 105, 250, 125, 165, 220, 120, 370, 170, 515, 305, 621, 490, 660, 675, 621, 810, 515, 860, 370, 805, 220}, {}},
     {{0, 68, 82, 56, 0}, {0, 935, 645, 60, 0}}, {}, {{0, 490, 370, 28, 0}, {0, 770, 370, 20, 0}, {0, 210, 370, 20, 0}, {0, 490, 590, 20, 0}, {0, 950, 60, 34, 0}}, 772, 162, 0, 0, 0, 80, -1, 1},
    {"The Black River", "Medium", "One river, three bridges. Hold the water and you hold them all.", 1, true,
     {{-40, 150, 150, 120, 350, 140, 500, 150, 680, 130, 830, 190, 800, 310, 650, 350, 500, 360, 330, 360, 190, 400, 170, 520, 290, 600, 500, 600, 690, 580, 830, 520, 900, 455}, {}},
     {{1, 500, 360, 58, 360}, {0, 475, 255, 72, 0}, {0, 530, 480, 72, 0}}, {}, {{1, 310, 250, 44, 32}, {0, 690, 240, 24, 0}, {0, 680, 465, 24, 0}, {0, 60, 640, 34, 0}, {0, 940, 90, 34, 0}}, 925, 395, 0, 0, 2, 88, 3, 0},
    {"The Broken Wall", "Expert", "A wall keeps the two roads apart. Only the breaches see both.", 2, true,
     {{-40, 205, 70, 200, 130, 95, 225, 90, 275, 190, 335, 275, 440, 195, 530, 75, 630, 140, 700, 270, 780, 200, 820, 85, 910, 110, 936, 297}, {-40, 515, 70, 520, 130, 625, 225, 630, 275, 530, 335, 445, 440, 525, 530, 645, 630, 580, 700, 450, 780, 520, 820, 635, 910, 610, 936, 423}},
     {{0, 530, 495, 54, 0}}, {}, {{1, 140, 360, 140, 24}, {1, 515, 360, 135, 24}, {1, 805, 360, 55, 24}, {0, 530, 215, 34, 0}, {0, 52, 90, 28, 0}, {0, 955, 60, 32, 0}, {0, 955, 660, 32, 0}}, 935, 360, 0, 0, 1, 100, -2, 2},
    {"Liar's Road", "Expert", "One long road and one shortcut. Half of them know the shortcut.", 2, true,
     {{-40, 610, 130, 620, 280, 560, 250, 440, 130, 370, 120, 230, 240, 130, 400, 130, 470, 240, 440, 370, 480, 500, 600, 590, 740, 580, 850, 500, 905, 405}, {590, -40, 600, 70, 700, 110, 780, 60, 870, 110, 850, 210, 740, 230, 690, 310, 760, 370, 845, 350}},
     {{0, 345, 295, 62, 0}, {0, 640, 455, 56, 0}}, {}, {{0, 545, 300, 16, 0}, {0, 60, 60, 34, 0}, {0, 380, 660, 24, 0}, {0, 955, 640, 34, 0}, {0, 960, 220, 24, 0}}, 905, 345, 0, 0, 2, 76, 1, 2},
    {"The Bottomless", "Medium", "They drop into the pit and climb out the other side. Nothing reaches them down there.", 1, true,
     {{300, -40, 320, 50, 440, 92, 650, 90, 840, 130, 910, 250, 850, 350, 725, 365, 480, 370, 235, 365, 120, 385, 80, 480, 150, 600, 340, 640, 560, 638}, {}},
     {}, {}, {{0, 400, 365, 165, 0}, {0, 560, 365, 165, 0}, {1, 480, 365, 80, 165}, {0, 60, 230, 30, 0}, {0, 955, 650, 32, 0}, {0, 955, 60, 30, 0}}, 622, 632, 0.446f, 0.656f, 0, 66, -5, 0},
};
// The settings file holds the records of the first six maps first, of the next six in the middle, and of all later ones at the very end.
static const int NMAPS = 18, OLDMAPS = 6, MIDMAPS = 12, M_RIVER = 14, M_PIT = 17;
static_assert(sizeof MD / sizeof *MD == NMAPS && NMAPS % 6 == 0, "the picker shows full pages of six");
// hp is for beasts only. extra: how many of the small balloons bring a modifier the round list did not give them. heal: can lives come back?
struct DiffDef { const char* name; int rounds, lives; float cost, speed, hp, bossHp; const char* note; float extra; bool heal; const char* rule; };
static const int NDIFF = 6;
static const DiffDef DD[NDIFF] = {
    {"Easy", 30, 150, 0.88f, 0.95f, 1, 0.75f, "30 rounds, 2 bosses", 0, true, 0}, {"Normal", 45, 100, 1.0f, 1.0f, 1, 1, "45 rounds, 3 bosses", 0, true, 0}, {"Hard", 60, 60, 1.08f, 1.08f, 1, 1.0f, "60 rounds, 4 bosses", 0, true, 0},
    {"Damned", 90, 40, 1.08f, 1.08f, 1.15f, 1.15f, "90 rounds, 6 bosses", 0, true, "Beasts and bosses are tougher."},
    {"Torment", 105, 20, 1.12f, 1.12f, 1.25f, 1.25f, "105 rounds, 8 bosses", 0.20f, true, "Many balloons bring something extra."},
    {"Oblivion", 150, 10, 1.12f, 1.12f, 1.25f, 1.25f, "150 rounds, 13 bosses", 0.30f, false, "More extras. Lost lives stay lost."}};

// ---------------------------------------------------------------- rounds
// token: [+][type][mods]count/seconds between. '+' starts together with the group before it instead of after it.
// types r b g y p by color, c black, w white, f Iron, t Convict, k Grave Clay, e teal, v violet, l Old Leather, a Church Glass, q Grave Wax, n Coffin Oak, O orange, M lime, i indigo, R crimson, B cyan, W Gravefin, J Medusa, C Dirge Whale, T Crypt Turtle, S Night Ray,
// P Leviathan, s Ichor, x Hellfuse, z Stormheart, m Censer, u Warden, h Plague Doctor, o Gravestone, d Scapegoat, H Hexguard, j Brickwork, D Grave Piper, F Grave Flea, G Wisp, K Brood Sac, E Grave Eel, L Lanternjaw, 1-7 bosses.
// mods: ? shrouded, ~ undying, # ironclad, $ gilded, % bloated, ^ wrathful, & shackled, ! cursed
struct RoundDef { const char* s; const char* hint; };
static const int NROUNDS = 150;
static const RoundDef RD[NROUNDS] = {
    {"r14/.9", "Red ones. One hit each."}, {"r26/.55", 0}, {"r14/.6 b6/.8", "Blue ones have a red one inside."}, {"r16/.5 +b12/.9", 0}, {"b26/.5", 0},
    {"g5/1 b20/.55", "Green next: three layers."}, {"g10/.65 +e6/1.6 +b8/1", "Mold Teal: two blue ones come out, side by side."}, {"r36/.2 g16/.55", "A rush, then something tougher."}, {"g30/.5 +g$3/4", "Gilded: its gold leaks away as it goes. Pop it early."}, {"b70/.2 +g%6/2.2", "Bloated: it bursts, and takes its neighbors with it."},
    {"y6/1 g20/.5", "Yellow ones are fast."}, {"y14/.7 +g14/.8 +d2/5", "Scapegoats: every tower aims at them first."}, {"g?5/1.2 y12/.6 g25/.4", "Shrouded balloons are coming. You need a tower with true sight."}, {"y26/.45 p4/1", "Pink ones are faster still."}, {"1 +g24/.9", "The Doomhorn! Don't put every tower in one spot."},
    {"c4/1.2 y22/.5", "Black balloons: blasts don't work."}, {"y~12/.7 g~16/.5", "The undying: hearts that grow back. Finish them off."}, {"f3/1.8 p11/.7 +j2/4", "Iron: sharp things bounce off. Brickwork: one hit, one brick."}, {"w6/1 v15/.5", "White is fireproof. Violet has a pink one inside."}, {"c7/.9 +w7/.9 +s5/1.3", "Ichor: cold and sap slide right off."},
    {"O18/.55 p14/.45 y^12/.35", "Orange: seven layers. Wrathful: pop one and the others rage."}, {"g?22/.5 p?6/.8 +y&14/.42", "Shackled: slow one, and the rest drag it along."}, {"f11/.8 q3/1.6 x6/1.4", "Hellfuses: the first hit lights the fuse. Grave Wax: burn it."}, {"t3/2 l6/1.1", "Convicts hold four. Old Leather: blasts and fire do nothing."}, {"M16/.57 +m4/2.4 c~7/.6", "Lime: eight layers. Censers: their smoke shrouds the others."},
    {"t7/1.1 +z5/1.8 f9/.8", "Stormhearts shock towers close to them. Pop them from afar."}, {"r60/.06 b60/.06 g60/.06 y50/.07 p24/.12 +a6/1.2", "Every color at once. Church Glass has all five inside."}, {"k2/3 t8/1.1 +H4/2.2", "Grave Clay takes ten hits. Hexguards: let up, and the shield grows back."}, {"c?14/.5 i17/.42 +c!8/1.6", "Indigo: nine layers. Cursed: whatever pops it slows down."}, {"2 +y?16/1.2", "The Phantom! It vanishes. Bring true sight."},
    {"k7/1.4 +u3/3.2 t8/.8", "Wardens: a ward soaks up one hit, big or small."}, {"f#13/.6 l13/.7", "Ironclad ones take two hits."}, {"W1 k4/1.2", "The first beast: a Gravefin. 200 hits."}, {"t~14/.7 +R~9/1 +h4/2.6", "Plague Doctors stitch up the others. Crimson has ten layers."}, {"v30/.15 R22/.2 o4/2.2", "Gravestones shrug off small hits. Bring big ones."},
    {"J2/8 f14/.5 +l6/1.3", "Medusas shed balloons until you pop them."}, {"k?4/1 t?8/.7 +n2/5", "Coffin Oak: thirty hits, and two Grave Clays inside."}, {"k12/.9 +q9/1.2 +s10/1.2 +F8/1.5 +k$3/4", "Grave Fleas jump ahead, over stakes and gates. Sap holds them down."}, {"W3/3 +t&15/.6 +B&20/.4 +d3/4", "Ghost Cyan: eleven layers, every color there is."}, {"C1", "A Dirge Whale, with four Gravefins inside."},
    {"k#10/.9 +l^14/.7 +u4/3 +D3/3", "Grave Pipers: whoever hears one walks faster. Pop it first."}, {"T1 W2/3", "A Crypt Turtle. In its shell, use blasts or rot."}, {"t28/.48 +l14/1 +B28/.48 +z!6/2.2 +G8/1.6", "Wisps fade away, and nothing can hit them until they're back."}, {"S2/3 k14/.7", "Night Rays: fast, shrouded, and sharp or blast won't help."}, {"3 +k12/2.5", "The Glutton! It eats its escort to heal."},
    {"W7/1.2 k!16/.7 +n4/3 +o4/2.4 +K4/2.5", "Brood Sacs keep hatching blue ones. Kill them early."}, {"C3/5 +h5/2.4 +k%10/1.5", 0}, {"S6/1.5", "Six Night Rays."}, {"k~36/.38 +q~32/.42 +B~56/.25 +m7/2 +H10/1.4", 0}, {"C3/4 +J5/2.5 +k$3/4", 0},
    {"W#14/.9", 0}, {"k#&34/.4 +n&7/1.8 +d5/2.5 +u4/3 +j10/1.2", 0}, {"C3/5 +T2/7 +t^!15/.85 +D4/3", 0}, {"S10/1 +x%34/.35 +G10/1", 0}, {"P1", "The Leviathan. Four Dirge Whales inside."},
    {"W24/.55 +h6/2 +F12/1", 0}, {"C#4/3 +S8/1.5", 0}, {"P1 +T4/5 +K6/2.5", 0}, {"k#^56/.2 +n#9/1.2 +o!16/.7 +j!10/1.1 +J8/1.6", 0}, {"4 +W8/5", "The Hollow King. He keeps changing skin, so mix your damage."},
    // past the king: everything from before, in worse company
    {"E2/6 +k#30/.3", "Grave Eels dive under the path. Don't rely on one spot."}, {"W16/.8 +t^20/.6 +l^34/.35 +h5/2.4 +D5/2.4", 0}, {"L1 +k#40/.3", "Lanternjaw: everything in its light takes half damage. Kill it first."}, {"C5/3 +S9/1.1 +H16/.7", 0}, {"k!&34/.45 +n!&7/2.1 +o20/.7", "Cursed and in chains. Slow all of them, with more than one tower."},
    {"E5/3 +T3/5 +G20/.6 +k$4/3", 0}, {"P2/12 +u8/2", "Two Leviathans."}, {"S24/.5 +x%50/.2", "Two dozen Night Rays. Is your true sight still up to it?"}, {"L2/9 +W#13/1.1 +F20/.7", 0}, {"k~^56/.22 +n~10/1.2 +m12/1.5", 0},
    {"C#7/3 +J8/2.5", 0}, {"E8/2 +S13/1.1 +K12/1.3", 0}, {"P2/10 +L2/10 +h8/2", "Leviathans, by lantern light."}, {"k#!60/.22 +n#!13/1 +W20/1", 0}, {"5 +C4/8 +k30/1", "The Gravedigger! It digs up clay far ahead. Guard the end of the path."},
    {"k$8/2 +C6/3 +E4/5", "One last cartload of gold."}, {"T8/2.5 +L2/8", 0}, {"S#38/.52 +D8/2.4", 0}, {"P#2/12 +E8/2.5 +H20/.8", 0}, {"r~200/.04 +B^55/.18 +a^60/.2 +k%20/.6", "Everyone who ever drifted down this path."},
    {"C#10/2.5 +u12/1.5 +h10/1.5", 0}, {"L4/5 +J15/1.6 +G30/.6", 0}, {"k#&!80/.18 +n#&18/.8 +E6/3", 0}, {"P4/8", "Four Leviathans."}, {"W#40/.5 +T6/4", 0},
    {"S#39/.4 +x%60/.2 +F30/.4", 0}, {"C#12/2 +L4/6 +o60/.3", 0}, {"P#4/8 +E10/2", 0}, {"k#~^140/.11 +n#~26/.6 +C#8/3 +k$6/3", "Something is breathing behind them."}, {"6 +P2/15 +L2/12 +k40/1", "The Last Breath. It silences your best tower, so have several."},
    // past the last breath: only Oblivion goes all the way. The old bosses come back in pairs.
    {"k$12/1.5 +t~40/.4 +C5/3", "It stopped breathing. They did not stop coming."}, {"S#50/.35 +J10/2", 0}, {"L5/5 +W#29/.72 +j50/.42", 0}, {"E12/1.6 +T6/4", 0}, {"P4/7 +h10/1.6 +u16/1.2", "Leviathans and their doctors. Pop the small ones first."},
    {"k#^!96/.17 +n#^19/.8 +C#8/3", 0}, {"o80/.25 +W#30/.8", "Eighty Gravestones. Small hits won't do."}, {"x%120/.1 +E10/2", 0}, {"C#16/1.6 +L4/7", 0}, {"r100/.05 +b100/.05 +g100/.05 +y100/.05 +p60/.08 +v60/.08 +O60/.08 +M60/.08 +i60/.08 +R60/.08 +B60/.08 +P#5/6", "Round one hundred. Everyone came."},
    {"T10/2.5 +S#40/.6", 0}, {"k#&!110/.14 +n#&22/.7 +J16/1.5", 0}, {"P#4/7 +L5/6", 0}, {"E16/1.3 +k$8/3 +C#8/3", 0}, {"1 +2/6 +k#40/.8 +W#20/2", "The Doomhorn and the Phantom, back together, and far stronger."},
    {"k$14/1.5 +W30/.9", "A moment to spend. Use it."}, {"S#60/.35 +z40/.6 +H40/.6", 0}, {"C#18/1.6 +h12/1.5", 0}, {"t~^!110/.14 +l~^!180/.08 +T8/4", 0}, {"L8/4 +P#3/9", "Eight lanterns."},
    {"k#&^150/.12 +E14/1.6", 0}, {"W#60/.4 +J16/1.5", 0}, {"P#6/6", 0}, {"m40/.4 +S#60/.4 +k!80/.2", "Smoke, and something fast inside it."}, {"C#20/1.5 +L6/5", 0},
    {"E20/1.2 +o80/.3", 0}, {"T14/2 +u30/.8 +k#80/.25", 0}, {"P#5/6 +E12/2", 0}, {"k#~!160/.12 +n#~35/.5 +C#10/3", 0}, {"3 +4/8 +k60/.7 +C#6/5", "The Glutton and the Hollow King. One eats, the other changes skin."},
    {"k$16/1.4 +S#40/.6", "The last gold anyone will bring you."}, {"L10/3.5 +W#50/.6", 0}, {"P#7/6 +h16/1.5", 0}, {"x%200/.07 +T14/2.2", 0}, {"C#26/1.2", 0},
    {"E24/1.1 +k#^&120/.15", 0}, {"S#90/.25", "Ninety Night Rays."}, {"P#6/6 +L8/5", 0}, {"k#%!260/.07 +J20/1.2", 0}, {"W#90/.3 +C#12/2.5", 0},
    {"T18/1.8 +E16/1.8 +K30/1 +G60/.5", 0}, {"P#9/5", 0}, {"o80/.25 +j80/.25 +k#~195/.1 +h16/1.2", 0}, {"L12/3 +C#16/2", 0}, {"5 +6/10 +P#3/12 +k#50/.9", "The Gravedigger and the Last Breath. Guard both ends."},
    {"C#20/1.6 +k#100/.2", "Fifteen more, counting this one."}, {"S#100/.22 +E14/2", 0}, {"P#8/5 +u30/1", 0}, {"k#^!&200/.09 +n#^&44/.4 +T12/3", 0}, {"L14/2.6 +W#60/.6", 0},
    {"P#10/4.5 +J20/1.6", 0}, {"E30/1 +S#58/.42 +F80/.35 +D16/1.6", 0}, {"C#36/1", 0}, {"k#~^%!240/.08 +n#~^44/.4 +L8/4", "All of it at once."}, {"P#12/4", "Twelve Leviathans."},
    {"T20/1.6 +W#90/.35", 0}, {"L16/2.4 +E20/1.4 +h20/1", 0}, {"P#10/4.5 +S#80/.3", 0}, {"r300/.03 +B110/.09 +t^200/.06 +P#8/5", "Hold your breath."}, {"7 +P#4/14 +L4/12 +k#60/1", "The Knot. Every string ends here."},
};
// ---------------------------------------------------------------- missions: short games with one odd rule each. Finishing number i unlocks thing number i for good.
enum { UN_HOUND, UN_THIRD_A, UN_JAR, UN_THIRD_B, UN_HOOK, UN_FIVE_A, UN_FIVE_B, UN_HORROR, UN_GATE, UN_LEGENDS, UN_BELL, UN_HORRORS, UNMIS,
    LC_NAILS = UNMIS, LC_CANDLE, LC_BLUNT, LC_STAMPEDE, LC_TWICE, LC_FAST, LC_COURT, LC_WORST, NMIS };  // from UNMIS on: the Lost Causes, which are only hard and unlock nothing
static const int OLDMIS = 8;  // the first eight, whose records come first in the settings file. New ones only ever go at the end.
enum { MF_PURSE = 1, MF_DARK = 2, MF_RUSH = 4, MF_TOLL = 8, MF_ROT = 16, MF_ENVY = 32, MF_LOOP = 64, MF_BLUNT = 128, MF_TWICE = 256 };
static const int ROT_ROUNDS = 5;  // how long the boards hold
struct MisDef { const char* name; int map, rounds, lives, cash, maxTowers; uint32_t ban; int flags; float speed, hp, bossMin, pay; const char* story; const char* rule; const char* prize; const char* gives; const char* rd[20]; };
static const MisDef MI[NMIS] = {
    {"The Empty Kennel", 0, 12, 40, 1100, 0, 1u << T_CANNON | 1u << T_PLANE | 1u << T_MAGE | 1u << T_MILL | 1u << T_DRUMS | 1u << T_FRUIT | 1u << T_TITAN | 1u << T_HERO | 1u << T_HOUND | 1u << T_JAR | 1u << T_HOOK | 1u << T_GATE | 1u << T_OMEN | 1u << T_BELL | 1u << T_MAW, 0, 1.1f, 1, 400, 1.7f,
     "The dogs ran off when the first horn blew. Hold the clearing with whoever is left, and they may come home.", "No tower that costs more than $400, and no hero.", "New tower: Kennel Howler", "Hounds that run up the path and bite.",
     {"r20/.5 b10/.7", "b25/.4 g6/.9", "g20/.5 +y4/3", "y16/.6 g20/.4", "p14/.6 +y12/.8", "c8/.8 w8/.8", "p30/.3 y~14/.5", "f6/1.2 +g$2/5 w14/.5", "c16/.5 +w12/.6 +s6/1", "t6/1.2 +p20/.4", "f10/.8 +t8/.9 +x6/1.5", "1 +t12/1 +p30/.4"}},
    {"Six Graves", 1, 14, 40, 3000, 6, 0, 0, 1, 1, 1500, 2.4f,
     "There is room for six in this canyon. Whoever stands here stays here, so choose who.", "At most six towers on the map at a time.", "A third path, part one", "The first seven towers in the shop each get a third upgrade path.",
     {"g20/.5 +y8/1", "p18/.5 +y14/.7", "c10/.7 +w10/.7", "f8/1 +g?14/.6", "p40/.25 +x6/2", "t8/1 +z4/2", "k2/3 +f14/.6", "p?30/.3 +t10/.8", "k6/1.4 +u2/4", "W1 +t^16/.6", "k12/.9 +o4/2", "W3/3 +k?6/1.5", "J2/7 +k#8/1", "2 +k16/1 +W2/8"}},
    {"The Long Silence", 3, 12, 30, 32000, 0, 1u << T_FRUIT, MF_PURSE, 1, 1, 2500, 1,
     "Nobody pays for the dead out here. What you carried in is all there is.", "One purse, and nothing more: pops, rounds and gold pay nothing.", "New tower: Soul Jar", "It drinks what others pop and sends it back as ghosts.",
     {"y20/.5 +g?10/1", "p30/.35 +c8/.8", "f12/.8 +w12/.8", "t10/.8 +h2/4", "k4/1.6 +p40/.2", "k?6/1.2 +s14/.8", "W2/4 +t20/.5", "k14/.8 +u4/2.5", "S2/4 +k10/1", "C1 +k^12/.8", "W6/2 +k#12/.8", "3 +k20/1 +W3/6"}},
    {"Blackout", 2, 15, 30, 6500, 0, 0, MF_DARK, 1, 1, 1500, 4,
     "The lamps went out around the lagoon. They are coming anyway, and none of them will show itself.", "Every balloon is shrouded, and towers reach 15% less.", "A third path, part two", "All the others get one too, even the ones you find in missions.",
     {"r24/.5 b10/.6", "g20/.5", "g20/.4 +y8/1", "y24/.4 +p6/1", "c8/.8 +p20/.5", "f8/1 +w12/.6", "t6/1.2 +p30/.3", "k2/3 +t12/.7", "k6/1.3 +x8/1.4", "W1 +t20/.5", "k14/.8 +h3/3", "S3/3 +k8/1", "W5/2 +o5/2", "J3/6 +k#12/.9", "2 +S4/4 +k16/1"}},
    {"One Breath", 1, 14, 1, 3800, 0, 0, 0, 1.2f, 1, 1200, 2.5f,
     "The camp is down to its last breath. Nothing gets past you. Nothing.", "One life, and everything is 20% faster.", "New tower: Hook Colobus", "Throws a hook and drags them back where they came from.",
     {"b20/.5", "g20/.45", "y14/.6 +g14/.6", "p14/.6 +g?6/1.5", "c8/.8 +w8/.8", "f6/1.1 +p20/.5", "t6/1.1 +s6/1.2", "p50/.18 +m4/2.5", "k3/2 +t10/.8", "k8/1.1 +u2/4", "W2/5 +p~30/.3", "k14/.8 +x10/1", "W4/2.5 +t?20/.5", "1 +k14/1 +W2/8"}},
    {"No Dawn", 0, 18, 60, 4800, 0, 0, MF_RUSH, 1, 1, 6000, 2.4f,
     "The bell is broken. Nobody will tell you when one round ends and the next begins.", "The rounds never wait: one runs straight into the next.", "Fifth upgrades, part one", "The first seven towers in the shop get a fifth upgrade on every path.",
     {"g24/.4", "y20/.4 +g10/.8", "p24/.35", "c12/.6 +w12/.6", "f12/.7 +p20/.4", "t10/.7", "k3/2 +t12/.6", "p80/.12 +x8/1.2", "k10/.9 +h2/4", "W2/4 +k6/1.4", "k20/.5 +o4/2.5", "W5/2 +t^30/.3", "C1 +k?14/.7", "S4/2 +k16/.6", "k#24/.5 +u5/2", "C3/4 +W4/3", "T2/6 +k!30/.4", "4 +C2/8 +k30/.6"}},
    {"Seven Funerals", 4, 7, 40, 23000, 0, 0, 0, 1, 1.0f, 3000, 5.5f,
     "Seven of them, one after the other, and the crypt has just as many empty coffins.", "Every round is a boss, each one far stronger than the last.", "Fifth upgrades, part two", "All the others get a fifth upgrade on every path too.",
     {"1 +t20/.8", "2 +k14/1.2", "3 +k20/1", "4 +W6/4", "5 +S6/4 +k#14/1.5", "6 +C3/8 +k20/1", "7 +C4/8 +k#20/1.2"}},
    {"The Offering", 0, 20, 40, 12500, 0, 0, MF_TOLL, 1.05f, 1.2f, 6000, 3.1f,
     "Something under the clearing is hungry, and it has learned your towers' names. Give it what it wants and it may come up.", "After every second round, the dark eats your cheapest tower.", "Horrors", "Two of a kind with fifth upgrades can become one thing that should not be.",
     {"p24/.4 +c10/.8", "f12/.7 +t8/1", "k4/1.8 +p40/.2", "k?8/1.1 +s14/.8", "W2/4 +t^24/.5", "k16/.7 +o4/2.5", "S3/3 +k10/1", "W6/1.8 +h4/3", "C2/6 +k#14/.8", "J4/4 +k&24/.5", "C3/5 +S4/3", "T2/6 +k!24/.5", "W12/1 +u6/2", "C5/3 +x%30/.4", "P1 +k#20/.6", "E3/4 +W10/1.2", "S12/1 +k~40/.3", "P1 +T3/5", "C7/2.5 +L1", "5 +7/25 +k#30/.8"}},
    {"Rotten Boards", 6, 14, 40, 4200, 0, 0, MF_ROT, 1, 1, 1500, 2.6f,
     "Nothing you nail into this hill holds for long. The dead underneath keep turning over.", "Every tower falls apart after five rounds and leaves half its price. Selling pays no more. Heroes stay.", "New tower: Lychgate", "An iron gate across the path. They have to push it down first.",
     {"g20/.5 +y8/1", "p16/.5 +y14/.6", "c9/.8 +w9/.8", "f8/1 +g?12/.7", "t6/1.2 +p24/.4", "p60/.16 +m3/3", "k3/2 +t8/.9", "t14/.7 +h2/4", "W1 +k4/1.5", "k10/1 +o4/2", "W3/3 +t^18/.5", "k16/.7 +u4/2.5", "C1 +k#8/1", "2 +k16/.9 +W2/8"}},
    {"Low Water", 7, 14, 40, 2600, 0, ~(1u << T_BOAT | 1u << T_MAW) & ((1u << T_COUNT) - 1), 0, 1, 1, 1500, 2.2f,
     "The banks have gone soft and nothing stands on them anymore. Only what swims can help you here.", "Only towers that live in water: Ferryman and Marsh Maw. No hero.", "Second legends", "From now on there can be two legends of every kind of tower.",
     {"g18/.5 +y6/1", "p14/.6 +y12/.7", "c9/.8 +w9/.8", "p?14/.6 +g20/.4", "t5/1.3 +p20/.4", "f8/.9 +s6/1.2", "k3/2 +t8/.9", "p60/.15 +x6/1.5", "k8/1.1 +u2/4", "W2/5 +t14/.6", "k14/.8 +f14/.6", "S2/4 +k?10/1", "C1 +W3/4", "1 +k18/.9 +W4/5"}},
    {"The Envious Dead", 8, 15, 40, 6000, 0, 0, MF_ENVY, 1, 1, 2000, 3.2f,
     "They watch from the windows, and they can't stand to see anyone shine. Whoever does best is put to sleep.", "The tower that popped most in a round sleeps through the next one.", "New tower: Passing Bell", "Every toll hurts all there is and pulls the shrouds off.",
     {"g20/.5 +y6/1", "p14/.6 +y12/.7", "c8/.8 +w8/.8", "f8/1 +p18/.5","t8/1 +g?20/.4", "p70/.15 +x6/1.5", "k5/1.6 +t10/.8", "k?6/1.4 +s14/.8", "W2/4 +t^20/.5", "k14/.8 +o5/2", "S2/4 +k10/1", "W5/2 +h3/3", "C1 +k#14/.8", "J3/5 +k&20/.6", "3 +k18/1 +W3/6"}},
    {"The Long Way Round", 5, 16, 150, 17500, 0, 0, MF_LOOP, 1, 1.2f, 6000, 3.1f,
     "There is no camp to save anymore, only a hole they fall into. Listen: they come out at the top again.", "Whatever gets through takes its lives and then walks in again. A boss takes 50.", "Second horror", "From now on two different horrors can stand on the same map.",
     {"p24/.4 +c10/.8", "f12/.7 +t8/1", "k5/1.5 +p40/.2", "k?8/1.1 +s14/.8", "W3/3 +t^24/.5", "k18/.6 +o5/2", "S3/3 +k12/.9", "1 +2/5 +k10/1", "C2/6 +k#16/.7", "J4/4 +k&26/.5", "W10/1.4 +h4/3", "3 +4/8 +k16/1", "C4/4 +S5/2.5", "T3/5 +k!30/.4", "P1 +W10/1.5", "5 +6/20 +C3/8 +k#24/.8"}},
    // the Lost Causes. Their last two texts are for the one who wins
    {"Three Nails", 13, 14, 30, 4500, 3, 0, 0, 1, 1.3f, 6000, 3.2f,
     "Three nails were left in the box. The barrow would like to know what you mean to hold up with three.", "At most three towers on the map at a time, and the hero is one of them.", "Three were enough", "The barrow has nothing to give you. It does nod, though, very slowly.",
     {"g20/.5 +y8/1", "p16/.5 +y14/.7", "c10/.7 +w10/.7", "f8/1 +g?14/.6", "p40/.25 +x6/2", "t10/.9 +z4/2", "k3/2.5 +f14/.6", "p?30/.3 +t12/.7", "k8/1.2 +u2/4", "W2/5 +t^18/.5", "k14/.8 +o5/2", "S3/3 +k?8/1.2", "C1 +W4/3 +k#10/1", "2 +k18/.9 +W3/7"}},
    {"The Last Candle", 14, 14, 1, 6000, 0, 0, MF_DARK, 1, 1.3f, 5000, 2.9f,
     "One candle, and the river is breathing on it. You won't see what blows it out.", "One life. Every balloon is shrouded, and towers reach 15% less.", "Still burning", "Nobody saw what you did, because nobody could see anything.",
     {"r24/.5 b10/.6", "g22/.45", "y20/.5 +g14/.6", "p18/.5 +y12/.7", "c9/.8 +w9/.8", "f8/1 +p20/.5", "t8/1 +s8/1", "k3/2 +p40/.25", "k8/1.1 +x8/1.4", "W2/5 +t18/.6", "k14/.8 +h3/3", "S3/3 +k10/1", "C1 +W3/4 +o5/2", "1 +k18/.9 +W4/5"}},
    {"Blunt Knives", 12, 15, 40, 3800, 0, 0, MF_BLUNT, 1, 1.3f, 9000, 2.35f,
     "The road is long and the whetstone is gone. What you have is as sharp as it will ever be.", "No upgrade past the second, on any tower.", "Sharp enough", "The whetstone turns up a week later, in somebody's boot.",
     {"g24/.45 +y8/1", "p18/.5 +y14/.6", "c12/.6 +w12/.6", "f10/.8 +p24/.4", "t12/.7 +x6/1.5", "k4/1.6 +t10/.7", "p80/.12 +m4/2.5", "k10/.9 +h2/4", "W3/3 +t^20/.5", "k20/.6 +o5/2", "S3/3 +k?12/.8", "W6/2 +u4/2.5", "C2/8 +k#14/.8", "J4/4 +k&24/.5", "3 +k20/.8 +W6/4"}},
    {"Stampede", 9, 14, 40, 5500, 0, 0, 0, 1.7f, 1, 2500, 2.9f,
     "Something behind them is worse than you. They are not coming for the camp, they are just coming through.", "Everything is 70% faster.", "The dust settles", "You never do find out what they were running from.",
     {"g22/.5 +y6/1", "y20/.5 +g14/.5", "p18/.5 +g?8/1", "c10/.7 +w10/.7", "f8/1 +p24/.4", "t10/.8 +g~20/.4", "p70/.15 +y^20/.4", "k5/1.5 +t12/.7", "k8/1.1 +x10/1", "W3/4 +p~30/.3", "k16/.7 +u4/2.5", "S3/3 +t^24/.4", "W6/2 +k#12/.9", "2 +S3/5 +k18/.9"}},
    {"Double Burial", 17, 14, 40, 7200, 0, 0, MF_TWICE, 1, 1.2f, 4000, 1.95f,
     "The pit has an echo. Whatever falls in comes out again with company.", "Everything comes twice, bosses too.", "Buried twice", "And if they climb out a third time, that is somebody else's evening.",
     {"g18/.5 +y6/1", "p14/.6 +y12/.7", "c9/.8 +w9/.8", "f8/1 +p18/.5", "t8/1 +x4/2", "p40/.25 +m3/3", "k3/2 +t10/.8", "k6/1.4 +h2/4", "W1 +t^16/.6", "k12/.9 +o3/3", "W3/4 +k?8/1.2", "S2/4 +k#10/1", "C1 +k14/.8", "1 +W3/6 +k14/1"}},
    {"The Long Fast", 11, 14, 30, 31000, 0, 1u << T_FRUIT, MF_PURSE | MF_RUSH, 1, 1.2f, 6000, 1,
     "Nothing to eat, nobody to pay you, and no evening to rest in. The gullet doesn't close between bites.", "One purse and nothing more, and the rounds never wait.", "Spat out", "It swallows, waits, and thinks better of it.",
     {"y20/.5 +g14/.7", "p30/.35 +c8/.8", "f12/.8 +w12/.8", "t12/.7 +h2/4", "k5/1.5 +p40/.2", "k?8/1.1 +s14/.8", "W2/4 +t24/.4", "k16/.7 +u4/2.5", "S3/3 +k10/1", "C1 +k^14/.7", "W6/2 +k#14/.7", "J3/5 +o6/1.5", "C2/6 +W4/4", "3 +k20/.8 +W4/5"}},
    {"The Whole Court", 15, 6, 40, 27000, 0, 0, 0, 1, 1.2f, 1700, 5,
     "All seven have been to a funeral of yours before. This time they are coming together.", "Six rounds of bosses, two and three at a time. In the last round come all seven.", "Court dismissed", "Seven empty chairs. You could sit down for a moment.",
     {"1 +1/9 +t20/.8", "2 +3/8 +k16/1", "3 +4/6 +k20/.8", "1 +4/5 +5/5 +W6/4", "2 +5/6 +6/6 +k#20/1", "1 +2/5 +3/8 +4/11 +5/14 +6/17 +7/20"}},
    {"The Worst Night", 10, 20, 40, 15000, 0, 0, MF_DARK | MF_RUSH | MF_TOLL | MF_ENVY, 1, 1.6f, 20000, 5,
     "Everything that ever went wrong down here went wrong on the same night. This is that night.", "Shrouded, no pauses, the best tower sleeps, and every second round the cheapest is eaten.", "Morning", "You weren't supposed to see it. Look at it for as long as you like.",
     {"g24/.4 +y8/1", "p20/.45 +y12/.6", "c12/.6 +w12/.6", "f12/.7 +p24/.4", "t12/.7 +x6/1.5", "k5/1.5 +t12/.6", "p80/.12 +h3/3", "k12/.8 +s10/1", "W3/3 +t^24/.4", "k18/.6 +o5/2", "S4/2.5 +k12/.8", "C2/6 +k#14/.8", "W8/1.6 +u5/2", "J4/4 +k&28/.4", "C4/4 +S4/3", "T3/5 +k!28/.4", "W14/1 +h5/2.5", "P1 +k#24/.6", "C6/3 +L1 +S8/2", "6 +4/15 +P1 +k#30/.7"}},
};
static_assert(NMIS <= 31, "one bit for each");
// ---------------------------------------------------------------- progress: three things that grow, each in its own way
// Tower XP: every finished round pays some, shared between the kinds on the map by the money in them. A kind's rank is how deep its
// upgrades go: rank n opens the nth ones, 5 the legend too, 6 the horror. Missions still decide whether third paths, fifths and horrors exist.
static const int NRANK = 6, RANK_XP[NRANK] = {0, 30, 120, 1000, 4000, 12000};
static const char* const ROMAN[] = {"0", "I", "II", "III", "IV", "V", "VI"};
static const float DIFF_XP[] = {1, 1.15f, 1.3f, 1.5f, 1.7f, 2};
// Troop XP: the same rounds, but all of it. Levels bring heroes, missions, vows and deeper relics, and 1% more tower XP each.
static const int MAXLEVEL = 50, MISSION_LEVEL = 4;
static int troopNeed(int level) { return 50 * level * (level - 1); }  // all the XP it takes to be this level
static const char* const TITLE[] = {"Stray", "Digger", "Bone Picker", "Night Watch", "Grave Keeper", "Pallbearer", "Crypt Warden", "Friend of Crows", "Death's Clerk", "Old as Dirt", "The Last One Up"};  // a new one every five levels
// Bones: only for winning. They are spent at the Bone Altar.
static const int BONE_COST[T_COUNT] = {0, 0, 10, 0, 0, 15, 15, 20, 35, 30, 40, 45, 40, 80, 0, 0, 0, 0, 0, 35, 0, 30};  // zero: a starter, a hero, or out of a mission
static const int MAP_BONES[] = {10, 20, 35, 60, 90, 150};
static int gradePct(char g) { return g == 'M' ? 120 : g == 'T' ? 140 : g == 'E' ? 180 : 100; }
static int misBones(int i) { return i >= UNMIS ? 60 : 25 + 5 * i; }
static const int STAR_BONES = 3, MIS_AGAIN = 5;  // for each color a vow's star climbs, and for a mission done before
// Relics: small, for good, three deep. They do nothing on the last difficulty and in missions.
enum { R_PURSE, R_COFFINS, R_STONE, R_EYE, R_PLATE, R_SCALES, R_STORIES, R_BOOKS, NRELIC };
static const int RELIC_COST[3] = {10, 25, 50}, RELIC_LEVEL[3] = {1, 8, 16};
struct RelicDef { const char* name; const char* desc; int by; const char* unit; };  // by: what each of the three adds
static const RelicDef RELIC[NRELIC] = {
    {"Dead Man's Purse", "More money at the start of a game.", 50, "$%d"}, {"Stacked Coffins", "The camp has more lives.", 5, "%d%%"}, {"Whetstone", "Towers and heroes attack faster.", 2, "%d%%"}, {"Crow's Eye", "Towers and heroes reach farther.", 2, "%d%%"},
    {"Collection Plate", "More money after every round.", 10, "$%d"}, {"Crooked Scales", "Towers and upgrades cost less.", 1, "%d%%"}, {"War Stories", "Your hero levels up faster.", 10, "%d%%"}, {"Old Books", "All XP goes further.", 5, "%d%%"}};

// How it used to be: bones added up and opened one thing after another. Only here so that settings from back then keep all they had.
struct StepDef { int bones; uint32_t towers, fourths; const char* name; int hero = 0; };  // hero: which one joins, for the steps that bring neither towers nor upgrades
static const uint32_t STARTERS = 1u << T_DART | 1u << T_TACK | 1u << T_CANNON | 1u << T_SNOW;  // one thrower, one for bends, one against iron, one that slows
static const StepDef STEP[] = {
    {8, 1u << T_RANG, 0, "Reaper Lemur"}, {20, 1u << T_SNIPER, 0, "Deadeye Baboon"}, {35, 1u << T_HERO, 0, "Captain Marrow"}, {52, 1u << T_SAP, 0, "Blight Tamarin"},
    {72, 0, STARTERS, "Fourth upgrades: first troop"},
    {96, 1u << T_BOAT, 0, "Ferryman"}, {110, 0, 0, "Sister Cinder", H_CINDER}, {124, 1u << T_MAGE, 0, "Mandrill Warlock"}, {156, 1u << T_PLANE, 0, "Carrion Flyer"}, {174, 0, 0, "Brother Tallow", H_TALLOW},
    {192, 0, 1u << T_RANG | 1u << T_SNIPER | 1u << T_SAP, "Fourth upgrades: second troop"},
    {232, 1u << T_MILL, 0, "Stake Mill"}, {276, 1u << T_FRUIT, 0, "Black Market"}, {300, 0, 0, "Old Penny", H_PENNY}, {324, 1u << T_DRUMS, 0, "War Drums"}, {350, 0, 0, "The Headsman", H_AXE},
    {378, 0, 1u << T_BOAT | 1u << T_MAGE | 1u << T_PLANE, "Fourth upgrades: third troop"},
    {440, 1u << T_TITAN, 0, "Dread Gorilla"}, {480, 0, 0, "Nana Midnight", H_NANA}, {520, 0, 1u << T_MILL | 1u << T_FRUIT | 1u << T_DRUMS | 1u << T_TITAN | 1u << T_HOUND | 1u << T_JAR | 1u << T_HOOK, "Fourth upgrades: everyone"}};
static const int OLD_MISSION_BONES = 72;
// ---------------------------------------------------------------- vows: rules a player adds to a game of their own free will
// Settings and saves know vows by these numbers, and the screen shows five to a column: money, troop, camp, balloons.
enum { V_INFLATE, V_TAX, V_NOSELL, V_POOR, V_RICH, V_FLESH, V_IRON, V_LOTS, V_ONE, V_STUNT, V_ALONE, V_SMALL, V_SHORT, V_GLASS, V_TOLL, V_FAST, V_HIDE, V_PLAGUE, V_RUSH, V_SLOW, NVOW };
struct VowDef { const char* name; int pct; const char* desc; int clash = -1; };  // pct: how much more XP a round earns. Below zero it is a mercy. clash: the one it can't be sworn with
static const VowDef VOW[NVOW] = {
    {"Rotten Coin", 35, "Inflation: every round makes everything 2% more expensive."},
    {"Grave Tax", 10, "After every round, a tenth of the money you saved is gone."},
    {"Blood Price", 5, "Selling a tower pays nothing."},
    {"Empty Purse", 30, "Start with half the money. Finished rounds pay half their bonus.", V_RICH},
    {"Full Coffin", -40, "A mercy: start with $3,000.", V_POOR},
    {"Flesh Only", 20, "Apes and monkeys only. Nothing with wheels, wings, walls or a lid.", V_IRON},
    {"Iron Only", 25, "Machines, boats and buildings only. Your hero may stay.", V_FLESH},
    {"Drawn Lots", 25, "Six towers, drawn at random for every game. That is all you get."},
    {"One of Each", 15, "Never two of the same tower on the map."},
    {"Stunted", 20, "Upgrades stop at the third, so there are no legends either."},
    {"Forsaken", 25, "No hero comes."},
    {"Small Camp", 15, "Room for ten towers, your hero included."},
    {"Long Night", 20, "Towers reach 25% less."},
    {"Last Candle", 30, "One life."},
    {"The Toll", 15, "After every fifth round the dark eats your cheapest tower."},
    {"Haste", 30, "Everything on the path is 20% faster.", V_SLOW},
    {"Thick Hide", 25, "Beasts and bosses have 40% more health."},
    {"Plague", 10, "From round 5 on, every second balloon brings an extra modifier."},
    {"Broken Bell", 15, "Rounds run into each other. A pause, and a saved game, only after every tenth."},
    {"Heavy Air", -40, "A mercy: everything on the path is 15% slower.", V_FAST}};
static const uint32_t MACHINES = 1u << T_TACK | 1u << T_CANNON | 1u << T_BOAT | 1u << T_PLANE | 1u << T_MILL | 1u << T_DRUMS | 1u << T_FRUIT | 1u << T_JAR | 1u << T_GATE | 1u << T_BELL;
struct Spawn { float t; uint8_t type, mods; };
static int typeOf(char c) {
    static const char* L = "rbgypcwftksxzmuhodHjDFGKevlaqnOMiRBWJCTSPEL1234567"; const char* p = strchr(L, c); return p && c ? (int)(p - L) : -1;
}
static std::vector<Spawn> buildRound(int n, int mis = -1) {  // n from 1
    std::string s; std::vector<Spawn> out;
    if (mis >= 0) s = MI[mis].rd[tclamp(n, 1, MI[mis].rounds) - 1];
    else if (n <= NROUNDS) s = RD[n - 1].s;
    else {  // after round 150 it never ends: a growing budget spent on beasts, with a boss every 15
        int k = n - 60; Rng r; r.s = n * 7919u + 13; r.u(); r.u();
        s = fmt("k#%d/.12 +W#%d/.9 +C%s%d/3", 40 + k * 8, 6 + k * 2, k > 5 ? "#" : "", 2 + k / 2);
        if (k % 2) s += fmt(" +S%d/.8", 8 + k * 2);
        if (k % 2 == 0) s += fmt(" +T%d/4 +J%d/3 +h%d/1.5 +u%d/1.5", 1 + k / 3, 2 + k / 2, 4 + k / 2, 4 + k / 2);
        s += k % 3 == 0 ? fmt(" +k&!%d/.5", 10 + k * 2) : k % 3 == 1 ? fmt(" +t^%d/.3", 20 + k * 3) : fmt(" +k%%%d/1 +k$4/3", 8 + k);
        if (k % 3 == 0 || k > 12) s += fmt(" +P%d/8", 1 + k / 5);
        s += n % 2 ? fmt(" +E%d/3", k / 5) : fmt(" +L%d/5", k / 10);
        { static const char late[] = "HjDFGK"; s += fmt(" +%c%d/1", late[n % 6], 8 + k / 4); }
        if (n % 4 == 0) s += fmt(" +n#%d/.7", 6 + k / 3);
        if (n % 15 == 0) s += fmt(" +%d", 1 + (n / 15 - 1) % 7);
    }
    float t = 0, start = 0; const char* p = s.c_str();
    while (*p) {
        while (*p == ' ') p++;
        if (!*p) break;
        bool par = *p == '+'; if (par) p++;
        int ty = typeOf(*p++), md = 0; if (ty < 0) break;
        for (bool more = true; more;) { more = false; for (int i = 0; i < NMODS; i++) if (*p == MOD[i].token) { md |= 1 << i; p++; more = true; } }
        int cnt = 1; float gap = 1; if (*p >= '0' && *p <= '9') cnt = strtol(p, (char**)&p, 10);
        if (*p == '/') { p++; gap = strtof(p, (char**)&p); }
        if (!par) start = t;
        if (ty == B_STINGRAY) md |= MOD_CAMO;
        for (int i = 0; i < cnt; i++) out.push_back({start + i * gap, (uint8_t)ty, (uint8_t)md});
        t = tmax(t, start + cnt * gap + 0.6f);
    }
    std::stable_sort(out.begin(), out.end(), [](const Spawn& a, const Spawn& b) { return a.t < b.t; });
    return out;
}

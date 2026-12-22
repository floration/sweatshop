#pragma once
#include "base.h"
// All the numbers: balloons, towers, upgrades, maps, rounds. The reasons are in DESIGN.md.

enum { DT_SHARP, DT_BLAST, DT_HEAT, DT_COLD, DT_ZAP };
static const char* DT_NAME[] = {"Sharp", "Blast", "Heat", "Cold", "Pops anything"};

// ---------------------------------------------------------------- balloons
enum { B_RED, B_BLUE, B_GREEN, B_YELLOW, B_PINK, B_BLACK, B_WHITE, B_METAL, B_STRIPED, B_CLAY,
       B_SLICK, B_ROCKET, B_ZAPPER, B_SMOKE, B_BUBBLER, B_MEDIC, B_STONE, B_DECOY,  // the specials: each one breaks a habit
       B_MINNOW, B_JELLY, B_WHALE, B_TURTLE, B_STINGRAY, B_LEVIATHAN, B_FOGHORN, B_PHANTOM, B_GLUTTON, B_KING, B_COUNT };
enum { MOD_CAMO = 1, MOD_REGROW = 2, MOD_ARMOR = 4 };
struct BalloonDef { const char* name; float hp, speed, r; int kid, kidN, kid2, kid2N; int immune; const char* note; };
static const BalloonDef BD[B_COUNT] = {
    {"Red", 1, 58, 15, -1, 0, -1, 0, 0, "The plain one. One hit."},
    {"Blue", 1, 74, 15.5f, B_RED, 1, -1, 0, 0, "A red one is hiding inside."},
    {"Green", 1, 90, 16, B_BLUE, 1, -1, 0, 0, "A blue one inside. Three hits in all."},
    {"Yellow", 1, 142, 16.5f, B_GREEN, 1, -1, 0, 0, "In a hurry."},
    {"Pink", 1, 172, 17, B_YELLOW, 1, -1, 0, 0, "The fastest of them. Finds every gap."},
    {"Black", 1, 104, 16, B_PINK, 2, -1, 0, 1 << DT_BLAST, "Thick rubber: blasts do nothing. Two pink ones come out."},
    {"White", 1, 104, 17, B_PINK, 2, -1, 0, 1 << DT_HEAT, "Fireproof: heat does nothing. Two pink ones come out."},
    {"Metal", 1, 72, 18, B_BLACK, 2, -1, 0, 1 << DT_SHARP | 1 << DT_COLD, "Sharp and cold things bounce off. Bring a bang or some magic."},
    {"Striped", 1, 120, 20, B_BLACK, 2, B_WHITE, 2, 0, "The stripes tell you what's inside: two black balloons and two white ones."},
    {"Clay", 10, 128, 21, B_STRIPED, 2, -1, 0, 0, "Takes ten hits, or one big one, and cracks as it goes. Two striped ones inside."},
    {"Slick", 1, 108, 17, B_PINK, 2, -1, 0, 1 << DT_COLD, "Covered in oil. Cold and sap slide right off."},
    {"Rocket", 4, 78, 17, B_YELLOW, 2, -1, 0, 0, "Takes four hits. The first one lights its fuse, and off it goes."},
    {"Zapper", 1, 96, 17, B_PINK, 2, -1, 0, 0, "Popping it shocks every tower close by for a moment."},
    {"Smoke", 1, 100, 17, B_PINK, 2, -1, 0, 0, "Leaves a cloud when it pops. For a while, everything in it counts as camo."},
    {"Bubbler", 1, 92, 17, B_PINK, 2, -1, 0, 0, "Blows bubbles around its friends. A bubble soaks up one hit, no matter how big."},
    {"Medic", 1, 84, 17, B_PINK, 2, -1, 0, 0, "Patches up everything near it: a lost layer, a cracked clay, even a blimp."},
    {"Stone", 20, 56, 20, B_METAL, 2, -1, 0, 0, "Every hit does 1 less damage. Hits of 1 only do half."},
    {"Decoy", 20, 52, 19, B_BLUE, 3, -1, 0, 0, "Towers can't help aiming at the target, while the others walk past."},
    {"Minnow", 200, 58, 40, B_CLAY, 4, -1, 0, 0, "The smallest blimp. Four clays inside."},
    {"Jellyfish", 350, 36, 40, B_CLAY, 2, -1, 0, 0, "Drops pairs of pink balloons as it drifts along, until it runs out."},
    {"Whale", 700, 26, 58, B_MINNOW, 4, -1, 0, 0, "Huge and slow. Four Minnows inside."},
    {"Turtle", 900, 25, 52, B_MINNOW, 3, -1, 0, 0, "Hides in its shell now and then. Only blasts and acid get through properly."},
    {"Stingray", 220, 125, 30, B_CLAY, 4, -1, 0, 1 << DT_SHARP | 1 << DT_BLAST, "Fast, always camo, and neither sharp things nor blasts work."},
    {"Leviathan", 4000, 19, 74, B_WHALE, 4, -1, 0, 0, "The big one. Four Whales inside."},
    {"Foghorn", 85, 30, 46, B_YELLOW, 12, -1, 0, 0, "At every quarter of its health it sounds its horns and stuns the towers near it. Spread them out."},
    {"The Phantom", 550, 27, 60, B_CLAY, 3, -1, 0, 0, "Vanishes every few seconds and scatters camo balloons. Bring towers with camo sight."},
    {"The Glutton", 3600, 25, 58, B_MINNOW, 4, -1, 0, 0, "Swallows balloons near it to heal. Clear its escort first."},
    {"King Helium", 24000, 22, 70, B_WHALE, 4, -1, 0, 0, "Changes material at every quarter: rubber, metal, blastproof, fireproof. Mix your damage."},
};
static bool isBlimp(int t) { return t >= B_MINNOW; }
static bool isBoss(int t) { return t >= B_FOGHORN; }
static bool isSpecial(int t) { return t >= B_SLICK && t <= B_DECOY; }
static bool canArmor(int t) { return t == B_METAL || t == B_CLAY || isBlimp(t); }
static const char* SPECIAL_TIP[] = {  // what to do about it, for the handbook
    "Just pop it. Don't lean on slowing alone.", "Hit it hard, once, or wait until many towers can reach it.", "Pop it from far away. Don't crowd the path.", "Have camo sight where you do most of your popping.",
    "Many small hits beat one big one. Acid ignores bubbles.", "Pop it first: set a tower to Strong.", "Bring damage per hit: javelins, snipers, coconuts.", "Things that don't aim are never fooled: tacks, spikes, blasts."};

// ---------------------------------------------------------------- towers
enum { T_DART, T_TACK, T_RANG, T_CANNON, T_SNOW, T_SAP, T_SNIPER, T_BOAT, T_PLANE, T_MAGE, T_MILL, T_DRUMS, T_FRUIT, T_TITAN, T_HERO, T_COUNT };
static bool facesYou(int t) { return t == T_DART || t == T_RANG || t == T_SNOW || t == T_SAP || t == T_SNIPER || t == T_MAGE || t == T_TITAN || t == T_HERO; }
struct Up { const char* name; int cost; const char* desc; };
struct TowerDef { const char* name; int cost; float r; char key; const char* desc; const char* tip; const char* path[2]; Up up[2][4]; };
static const TowerDef TD[T_COUNT] = {
    {"Dart Chimp", 200, 15, 'Q', "Throws a dart that goes through two balloons.", "Cheap, and good in groups. Darts bounce off metal.", {"Aim", "Hands"},
     {{{"Long Throw", 100, "+30 range, darts go through one more."}, {"Goggles", 180, "Sees camo balloons. One more damage."}, {"Javelin", 750, "4 damage through 12 balloons."}, {"Golden Dart", 3400, "14 damage through 40, metal too. Double damage to blimps."}},
      {{"Quick Hands", 110, "Throws 30% faster."}, {"Both Hands", 280, "Two darts at once."}, {"Full Quiver", 950, "Three darts, 35% faster again."}, {"Troop Leader", 4200, "Five stronger darts. Dart Chimps nearby throw 20% faster."}}}},
    {"Tack Drum", 300, 16, 'W', "Shoots tacks in eight directions.", "Put it on the inside of a bend, where the path wraps around it.", {"Crank", "Spouts"},
     {{{"Hand Crank", 200, "Shoots 30% faster."}, {"Double Crank", 300, "20% faster again, +15 range."}, {"Furnace", 1200, "A ring of fire hits everything in range for 2. No use on white balloons."}, {"Eruption", 4600, "7 damage rings, twice as fast. Pops white too."}},
      {{"More Spouts", 170, "Twelve tacks. A fire ring gets 1 more damage instead."}, {"Sixteen Spouts", 280, "And every tack goes through two. A fire ring gets 1 more damage."}, {"Blades", 1100, "Blades: 2 damage through 6 balloons."}, {"Blade Wheel", 4300, "24 blades, 5 damage, metal too."}}}},
    {"Boomerang Lemur", 350, 15, 'E', "Throws a boomerang out and back. It hits on both trips.", "Line it up along a straight piece of path.", {"Rang", "Wrist"},
     {{{"Big Rang", 200, "Half again as wide, hits 10 more."}, {"Stone Rang", 320, "Heavy and blunt: pops metal."}, {"Full Circle", 1300, "Swings all the way around without stopping. 3 damage."}, {"Three Moons", 5000, "Three boomerangs circling at once. 7 damage."}},
      {{"Fast Wrist", 190, "Throws 30% faster."}, {"Two at Once", 420, "Two boomerangs."}, {"Razor Edge", 1400, "4 damage, 30% faster."}, {"World Champion", 5200, "Three boomerangs, 10 damage, double to blimps."}}}},
    {"Coconut Cannon", 525, 17, 'R', "Fires a coconut bomb that pops everything near it.", "Pops metal. Black balloons don't care.", {"Boom", "Powder"},
     {{{"Bigger Boom", 300, "Blast 30% wider, hits 12 more."}, {"Tack Filling", 450, "Every blast throws eight tacks."}, {"Coconut Cluster", 1300, "Bursts into six small bombs. 2 damage."}, {"Coconut Rain", 5600, "5 damage, huge blasts, eight clusters."}},
      {{"Long Barrel", 180, "+35 range, flies faster."}, {"Loud Bang", 420, "Stuns small balloons for half a second. Not blimps."}, {"Blimp Buster", 1300, "+18 damage to blimps, fires faster."}, {"Blimp Breaker", 6200, "+110 damage to blimps. Fires twice as fast."}}}},
    {"Snow Macaque", 400, 17, 'A', "Breathes a cold wind that slows balloons in range to half. Not metal.", "Put it where your other towers are already shooting.", {"Breath", "Winter"},
     {{{"Quick Breath", 220, "Breathes 30% more often."}, {"Hard Frost", 380, "Freezes small balloons solid for a moment, 1 damage."}, {"Icicles", 1500, "4 damage per breath."}, {"Blizzard", 5200, "14 damage, half again the range."}},
      {{"Big Lungs", 200, "+25 range."}, {"Deep Winter", 340, "Slows to a third, for longer."}, {"Endless Winter", 1300, "The cold never stops, and slows blimps properly."}, {"Ice Age", 4700, "Much wider, and balloons crawl at a fifth of their speed."}}}},
    {"Sap Tamarin", 250, 14, 'S', "Covers one balloon at a time in sap. Half speed.", "The sap lasts through several layers. Needs a friend that pops.", {"Acid", "Pump"},
     {{{"Thick Sap", 140, "Slower and much longer."}, {"Acid Sap", 380, "Sticky balloons lose a layer every second."}, {"Strong Acid", 1500, "8 damage a second."}, {"The Dissolver", 5400, "50 damage a second, and it splashes."}},
      {{"Splatter", 240, "The sap splashes over six balloons."}, {"Hand Pump", 320, "Squirts 40% faster."}, {"Pressure Tanks", 1400, "Three times faster, and blimps slow down properly."}, {"Sap Flood", 4600, "Bigger splats, more range. Sticky balloons take 4 extra damage per hit."}}}},
    {"Sniper Baboon", 375, 16, 'D', "Hits one balloon anywhere on the map for 2 damage.", "No range limit. Set it to Strong for blimps. Swarms are too much for it.", {"Rounds", "Trigger"},
     {{{"Hard Rounds", 260, "4 damage."}, {"Steel Rounds", 450, "8 damage, metal too."}, {"Dead Eye", 2100, "24 damage."}, {"Blimp Stopper", 7800, "120 damage. Blimps stop for a moment, bosses don't."}},
      {{"Night Scope", 220, "Sees camo balloons."}, {"Fast Bolt", 350, "Shoots 35% faster."}, {"Bounty Hunter", 1700, "Shoots 40% faster and earns $150 every round."}, {"Double Barrel", 5200, "Three times faster."}}}},
    {"River Gunboat", 400, 17, 'F', "Water only. Two seeking shells, long range.", "The best tower for its price, wherever there is water. Only torpedoes pop metal.", {"Torpedo", "Guns"},
     {{{"Long Gun", 140, "+35 range, shells go through two more."}, {"Searchlight", 240, "Sees camo balloons. One more damage."}, {"Torpedoes", 1300, "Adds a torpedo: blast damage, +15 to blimps."}, {"Flagship", 5800, "Four torpedoes, +50 each to blimps."}},
      {{"Fast Loader", 200, "Fires 30% faster."}, {"Deck Guns", 450, "Four shells."}, {"Broadside", 1700, "Six shells, 2 damage each."}, {"Battleship", 5000, "Ten shells, 4 damage, faster."}}}},
    {"Crop Duster", 700, 17, 'Z', "Circles over the map and drops eight darts at a time.", "Ignores range, so you can park it anywhere. Its darts land far apart.", {"Darts", "Bombs"},
     {{{"More Darts", 280, "Twelve darts."}, {"Spotter", 250, "Sees camo balloons. Darts go through more balloons."}, {"Dart Storm", 1600, "Sixteen darts, 2 damage, 40% faster."}, {"Sky Porcupine", 8000, "24 darts, 6 damage, metal too."}},
      {{"Coconut Drop", 450, "Drops a coconut bomb every 1.6 seconds."}, {"Bigger Load", 600, "Wider, 3 damage."}, {"Blimp Hunter", 2300, "Rockets chase blimps, 40 damage each."}, {"Sky Baron", 8800, "Four rockets at a time, 90 damage each."}}}},
    {"Mandrill Mage", 450, 15, 'X', "Throws a magic bolt that seeks and pops anything.", "The bolts have no weakness, but you pay for it. Fire does have one: white balloons.", {"Fire", "Storm"},
     {{{"Ember Bolt", 300, "Adds a fireball with a small blast."}, {"Burning Path", 850, "Sets the path on fire. Heat, so not white balloons."}, {"Flame Breath", 3200, "Breathes fire instead: fast, 2 damage, through 5. No use on white balloons."}, {"Firestorm", 11000, "8 damage flames, twice as fast, bigger fires on the path."}},
      {{"Strong Magic", 230, "Bolts and flames go through four more."}, {"Third Eye", 280, "Sees camo balloons, +15 range."}, {"Storm Caller", 1700, "Lightning that jumps between 12 balloons for 2."}, {"Thunderlord", 8200, "30 jumps, 12 damage, and throws small balloons backward."}}}},
    {"Spike Mill", 900, 17, 'C', "Drops spikes on the path. Each pile pops six.", "Piles wait for the next rush. Works on camo too.", {"Piles", "Speed"},
     {{{"Bigger Piles", 550, "Each pile pops six more."}, {"Steel Spikes", 450, "Metal too."}, {"Long Spikes", 2300, "4 damage, pops 20."}, {"Do Not Step", 11000, "15 damage, pops 60, lasts much longer."}},
      {{"Oiled Gears", 450, "Drops 30% faster."}, {"Steam Power", 750, "35% faster again."}, {"Triple Chute", 2900, "Three piles at a time."}, {"Spike Flood", 9000, "Five piles, 3 damage, much faster."}}}},
    {"Drum Kit", 900, 18, 'V', "Towers in range fire 10% faster and reach 10% farther.", "Does nothing by itself. Two kits don't stack, the best one counts.", {"Rhythm", "Stage"},
     {{{"Louder", 350, "+30 range for the drums."}, {"Fast Beat", 900, "Towers fire 20% faster."}, {"Thunder Drum", 3200, "Every hit does 1 more damage. Sap doesn't hit, so it gets nothing."}, {"Drum Solo", 9500, "35% faster and 3 more damage."}},
      {{"Spotlight", 450, "Towers in range see camo balloons."}, {"Merch Table", 650, "Towers and upgrades in range cost 12% less."}, {"Battle Banner", 2600, "Towers in range pop anything."}, {"Heard for Miles", 7000, "Covers most of the map."}}}},
    {"Fruit Market", 800, 18, 'G', "Earns $80 at the end of every round.", "Pays for itself in ten rounds. Buy it early or not at all.", {"Trade", "Savings"},
     {{{"Bigger Crates", 400, "$130 a round."}, {"Rare Fruit", 850, "$250 a round."}, {"Fruit Company", 3200, "$700 a round."}, {"Fruit Empire", 13000, "$2,400 a round."}},
      {{"Savings Jar", 300, "4% interest on your cash each round, up to $100. Only your best jar counts."}, {"Fruit Basket", 500, "Gives 2 lives back every round."}, {"Strongbox", 2400, "10% interest, up to $600."}, {"Grand Feast", 6500, "25% interest up to $1,600, and 10 lives a round."}}}},
    {"Titan Gorilla", 2500, 22, 'B', "Fires thirteen darts a second.", "The big one. Save up for it, then upgrade it.", {"Cannons", "Muscle"},
     {{{"Red Lasers", 2200, "Lasers: pop anything, through 2."}, {"Violet Lasers", 3200, "2 damage through 3."}, {"Twin Beams", 9500, "Two beams, 4 damage."}, {"Star Core", 30000, "15 damage through 8."}},
      {{"Long Barrels", 800, "+40 range."}, {"Battle Visor", 1100, "Sees camo balloons, 20% faster."}, {"Ground Pound", 5200, "Pounds every 2.5 seconds: stuns and does 30 to all in range, camo too."}, {"Earthquake", 19000, "400 damage pounds that knock blimps back."}}}},
    {"Captain Marmo", 500, 16, 'T', "Leads the troop with a slingshot. You only get one.", "Levels up without cash every few rounds. Horn Blast and Rally are her abilities.", {"", ""},
     {{{"", 0, ""}, {"", 0, ""}, {"", 0, ""}, {"", 0, ""}}, {{"", 0, ""}, {"", 0, ""}, {"", 0, ""}, {"", 0, ""}}}},
};
static const char* HERO_LV[] = {"", "Slingshot.", "Shoots faster.", "Horn Blast: hurts every balloon, stuns all but bosses (key 1).", "Sees camo balloons.", "2 damage, pops anything.",
                                "Rally: every tower 50% faster for 8 s (key 2).", "Shoots two coconuts at once.", "5 damage.", "Three coconuts, and faster.", "14 damage. Abilities come back twice as fast."};

// ---------------------------------------------------------------- maps: 1000 x 720 play area, sidebar on the right
struct Blob { int kind; float x, y, a, b; };  // kind 0 circle a, 1 box a x b, 2 box with round corners
struct MapDef {
    const char* name; const char* grade; const char* idea; int nPath; bool smooth;
    std::vector<float> path[2]; std::vector<Blob> water, land, solid; float baseX, baseY; float tun0, tun1; int tune; float bpm; int key; int lead;
};
static const MapDef MD[] = {
    {"Jungle Clearing", "Beginner", "A long path with pockets everywhere. Learn here.", 1, false,
     {{-40, 130, 290, 130, 290, 330, 125, 330, 125, 570, 470, 570, 470, 230, 660, 230, 660, 500, 850, 500, 850, 190}, {}},
     {{0, 210, 230, 46, 0}, {0, 565, 375, 44, 0}}, {}, {{1, 380, 65, 34, 26}, {1, 760, 90, 40, 28}, {1, 755, 610, 34, 26}, {0, 930, 610, 30, 0}, {0, 60, 480, 24, 0}}, 850, 130, 0, 0, 0, 116, 0, 0},
    {"Copper Canyon", "Gentle", "The path crosses itself. Shooting into the tunnel is no use.", 1, true,
     {{-40, 610, 150, 625, 320, 570, 430, 460, 520, 350, 620, 230, 740, 130, 870, 160, 930, 300, 910, 450, 800, 560, 660, 540, 580, 430, 500, 320, 400, 190, 260, 110, 130, 160, 90, 300, 150, 395, 240, 385, 280, 335}, {}},
     {{0, 760, 340, 62, 0}}, {}, {{1, 640, 665, 60, 26}, {1, 560, 70, 46, 30}, {0, 950, 640, 32, 0}, {0, 360, 680, 22, 0}, {0, 60, 480, 26, 0}}, 280, 300, 0.36f, 0.46f, 1, 126, 3, 2},
    {"Blue Lagoon", "Medium", "One long bend around the lagoon. Gunboats love it.", 1, true,
     {{-40, 230, 90, 210, 210, 130, 380, 90, 560, 85, 740, 95, 870, 180, 900, 320, 820, 430, 800, 540, 690, 620, 520, 625, 350, 600, 230, 510, 130, 460}, {}},
     {{0, 500, 330, 118, 0}, {0, 600, 350, 112, 0}, {0, 410, 330, 90, 0}}, {}, {{0, 60, 70, 56, 0}, {0, 940, 610, 60, 0}, {1, 90, 640, 60, 34}, {0, 945, 60, 36, 0}}, 110, 420, 0, 0, 2, 104, -2, 1},
    {"Frozen Fork", "Tricky", "Two short trails that merge. Hold the merge, or split up.", 2, true,
     {{180, -40, 190, 90, 260, 200, 400, 270, 500, 350, 520, 460, 620, 560, 760, 570, 896, 482}, {860, -40, 840, 90, 750, 180, 600, 240, 500, 350, 520, 460, 620, 560, 760, 570, 896, 482}},
     {{1, 250, 505, 185, 88}}, {}, {{0, 430, 90, 54, 0}, {0, 630, 80, 40, 0}, {1, 930, 260, 40, 70}, {1, 400, 665, 60, 30}, {0, 60, 200, 34, 0}}, 900, 445, 0, 0, 0, 132, 5, 2},
    {"Sunken Temple", "Expert", "A long spiral and hardly any dry land. Pick spots with care.", 1, true,
     {{-40, 130, 200, 120, 500, 110, 790, 120, 900, 210, 915, 360, 890, 520, 780, 610, 500, 620, 220, 610, 105, 510, 105, 340, 200, 250, 450, 230, 690, 250, 765, 350, 720, 465, 610, 510, 510, 465}, {}},
     {{2, 500, 360, 470, 330}}, {{1, 330, 420, 118, 62}, {0, 850, 60, 44, 0}, {1, 150, 45, 90, 24}, {1, 500, 685, 150, 26}, {0, 595, 335, 62, 0}}, {{0, 940, 675, 30, 0}}, 480, 440, 0, 0, 1, 96, 5, 1},
    {"Lava Crater", "Expert", "Two paths from two sides, one camp in the middle.", 2, true,
     {{-40, 120, 150, 110, 300, 140, 350, 260, 250, 350, 150, 440, 190, 580, 340, 620, 460, 560, 495, 396}, {1040, 600, 850, 610, 700, 580, 650, 460, 750, 370, 850, 280, 810, 140, 660, 100, 540, 160, 505, 324}},
     {}, {}, {{1, 120, 280, 52, 40}, {1, 880, 440, 52, 40}, {1, 440, 60, 60, 32}, {1, 560, 665, 60, 30}, {0, 70, 640, 40, 0}, {0, 940, 70, 40, 0}, {0, 385, 420, 26, 0}, {0, 615, 300, 26, 0}}, 500, 360, 0, 0, 2, 110, -4, 2},
};
static const int NMAPS = 6;
struct DiffDef { const char* name; int rounds, lives; float cost, speed, hp, bossHp; const char* note; };
static const DiffDef DD[3] = {
    {"Easy", 30, 150, 0.88f, 0.95f, 1, 0.75f, "30 rounds, 2 bosses"}, {"Normal", 45, 100, 1.0f, 1.0f, 1, 1, "45 rounds, 3 bosses"}, {"Hard", 60, 60, 1.08f, 1.08f, 1, 1.0f, "60 rounds, 4 bosses"}};

// ---------------------------------------------------------------- rounds
// token: [+][type][mods]count/seconds between. '+' starts together with the group before it instead of after it.
// types r b g y p by color, c black, w white, f metal, t striped, k clay, W Minnow, J Jellyfish, C Whale, T Turtle, S Stingray, P Leviathan,
// s Slick, x Rocket, z Zapper, m Smoke, u Bubbler, h Medic, o Stone, d Decoy, 1-4 bosses.
// mods: ? camo, ~ regrow, # armored
struct RoundDef { const char* s; const char* hint; };
static const RoundDef RD[60] = {
    {"r14/.9", "Red ones. One hit each."}, {"r26/.55", 0}, {"r14/.6 b6/.8", "Blue ones have a red one inside."}, {"r16/.5 +b12/.9", 0}, {"b26/.5", 0},
    {"g5/1 b20/.55", "Green next: three layers."}, {"g14/.65 +b14/.9", 0}, {"r36/.2 g16/.55", "A rush, then something tougher."}, {"g30/.5", 0}, {"b70/.2", "Lots of blue ones, close together."},
    {"y6/1 g20/.5", "Yellow ones are fast."}, {"y14/.7 +g14/.8 +d2/5", "Decoys: every tower aims at the target first."}, {"g?5/1.2 y12/.6 g25/.4", "Camo balloons are coming. You need a tower with camo sight."}, {"y26/.45 p4/1", "Pink ones are faster still."}, {"1 +g24/.9", "The Foghorn! Don't put every tower in one spot."},
    {"c4/1.2 y22/.5", "Black balloons: blasts don't work."}, {"y~12/.7 g~16/.5", "Heart shapes grow back. Finish them off."}, {"f3/1.8 p14/.6", "Metal: sharp things bounce off."}, {"w6/1 p18/.45", "White balloons are fireproof."}, {"c7/.9 +w7/.9 +s5/1.3", "Slicks: cold and sap slide right off."},
    {"p46/.28", "All pink. Watch for gaps in your defense."}, {"g?22/.5 p?6/.8", "More camo."}, {"f11/.8 c4/.7 x6/1.4", "Rockets: the first hit lights the fuse."}, {"t3/2 w12/.6", "Striped: two black and two white ones inside."}, {"p~26/.35 +m4/2.4 c~7/.6", "Smoke: pop it, and its neighbors turn camo for a while."},
    {"t7/1.1 +z5/1.8 f9/.8", "Zappers shock towers close to them. Pop them from afar."}, {"r60/.06 b60/.06 g60/.06 y50/.07 p40/.08", "Every color at once."}, {"k2/3 t9/1", "Clay takes ten hits."}, {"c?16/.5 w?16/.5", "Camo, and mixed."}, {"2 +y?16/1.2", "The Phantom! It vanishes. Bring camo sight."},
    {"k7/1.4 +u3/3.2 t8/.8", "Bubblers: a bubble soaks up one hit, big or small."}, {"f#13/.6 w26/.35", "Armored metal takes two hits."}, {"W1 k4/1.2", "First blimp: a Minnow. 200 hits."}, {"t~16/.7 +h4/2.6", "Medics patch up everything near them. Pop them first."}, {"p80/.1 o4/2.2", "Stone shrugs off small hits. Bring big ones."},
    {"J2/8 f20/.4", "Jellyfish: they drop balloons until you pop them."}, {"k?7/1 t?10/.7", "Camo clay."}, {"k14/.9 +s12/1 +x6/2", 0}, {"W3/3 +t20/.7 +d3/4", 0}, {"C1", "A Whale, with four Minnows inside."},
    {"k#10/.9 +c36/.3 +u5/2.4", 0}, {"T1 W2/3", "A Turtle. In its shell, use blasts or acid."}, {"t46/.3 +z8/1.7", 0}, {"S2/3 k14/.7", "Stingrays: fast, camo, and sharp or blast won't help."}, {"3 +k12/2.5", "The Glutton! It eats its escort to heal."},
    {"W5/1.5 k18/.6 +o6/1.6", 0}, {"C2/6 +h5/2.4", 0}, {"S6/1.5", "Six Stingrays."}, {"k~38/.4 +m8/1.8", 0}, {"C2/5 +J4/3", 0},
    {"W#9/1.2", 0}, {"k#38/.35 +d5/2.5 +u5/2.5", 0}, {"C3/5 +T2/7", 0}, {"S10/1 +x40/.3", 0}, {"P1", "The Leviathan. Four Whales inside."},
    {"W16/.8 +h7/1.8", 0}, {"C#4/3 +S8/1.5", 0}, {"P1 +T4/5", 0}, {"k#60/.18 +o20/.6 +J8/1.6", 0}, {"4 +W8/5", "King Helium. He keeps changing material, so mix your damage."},
};
struct Spawn { float t; uint8_t type, mods; };
static int typeOf(char c) {
    static const char* L = "rbgypcwftksxzmuhodWJCTSP1234"; const char* p = strchr(L, c); return p && c ? (int)(p - L) : -1;
}
static std::vector<Spawn> buildRound(int n) {  // n from 1
    std::string s; std::vector<Spawn> out;
    if (n <= 60) s = RD[n - 1].s;
    else {  // after round 60 it never ends: a growing budget spent on blimps, with a boss every 15
        int k = n - 60; Rng r; r.s = n * 7919u + 13; r.u(); r.u();
        s = fmt("k#%d/.12 +W#%d/.9 +C%s%d/3", 40 + k * 8, 6 + k * 2, k > 5 ? "#" : "", 2 + k / 2);
        if (k % 2) s += fmt(" +S%d/.8", 8 + k * 2);
        if (k % 2 == 0) s += fmt(" +T%d/4 +J%d/3 +h%d/1.5 +u%d/1.5", 1 + k / 3, 2 + k / 2, 4 + k / 2, 4 + k / 2);
        if (k % 3 == 0 || k > 12) s += fmt(" +P%d/8", 1 + k / 5);
        if (n % 15 == 0) s += fmt(" +%d", 1 + (n / 15) % 4);
    }
    float t = 0, start = 0; const char* p = s.c_str();
    while (*p) {
        while (*p == ' ') p++;
        if (!*p) break;
        bool par = *p == '+'; if (par) p++;
        int ty = typeOf(*p++), md = 0; if (ty < 0) break;
        while (*p == '?' || *p == '~' || *p == '#') { md |= *p == '?' ? MOD_CAMO : *p == '~' ? MOD_REGROW : MOD_ARMOR; p++; }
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

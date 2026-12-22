#pragma once
#include "base.h"
// All the numbers: balloons, towers, upgrades, maps, rounds. The reasons are in DESIGN.md.
// The B_ and T_ names in the code are older than the names on the screen; DESIGN.md lists both.

enum { DT_SHARP, DT_BLAST, DT_HEAT, DT_COLD, DT_ZAP };
static const char* DT_NAME[] = {"Sharp", "Blast", "Fire", "Cold", "Pops anything"};

// ---------------------------------------------------------------- balloons
enum { B_RED, B_BLUE, B_GREEN, B_YELLOW, B_PINK, B_BLACK, B_WHITE, B_METAL, B_STRIPED, B_CLAY,
       B_SLICK, B_ROCKET, B_ZAPPER, B_SMOKE, B_BUBBLER, B_MEDIC, B_STONE, B_DECOY,  // the specials: each one breaks a habit
       B_MINNOW, B_JELLY, B_WHALE, B_TURTLE, B_STINGRAY, B_LEVIATHAN, B_EEL, B_LANTERN,
       B_FOGHORN, B_PHANTOM, B_GLUTTON, B_KING, B_DIGGER, B_BREATH, B_KNOT, B_COUNT };
enum { MOD_CAMO = 1, MOD_REGROW = 2, MOD_ARMOR = 4, MOD_GILD = 8, MOD_BLOAT = 16, MOD_WRATH = 32, MOD_CHAIN = 64, MOD_CURSE = 128 };
static const int NMODS = 8;
struct ModDef { const char* name; char token; const char* note; const char* tip; };
static const ModDef MOD[NMODS] = {  // in the order of the bits above. The token is how the round list below writes it.
    {"Shrouded", '?', "Mold hides it from your towers.", "Get true sight: goggles, scopes, lanterns or a Witch-light."},
    {"Undying", '~', "A heart that grows its layers back.", "Finish it off. Don't just scratch it."},
    {"Ironclad", '#', "Iron, clay or a beast with double health.", "Bring more damage per hit."},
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
    {"The Hollow King", 24000, 22, 70, B_WHALE, 4, -1, 0, 0, "Changes skin at every quarter: hide, iron, blastproof, fireproof. Mix your damage."},
    {"The Gravedigger", 22000, 21, 64, B_LEVIATHAN, 1, -1, 0, 0, "Digs up ironclad Grave Clay far ahead of itself. Guard the end of the path too."},
    {"The Last Breath", 30000, 20, 74, B_LEVIATHAN, 2, -1, 0, 0, "It breathed into them all. Silences your most expensive tower again and again, and curses what floats near it."},
    {"The Knot", 40000, 18, 80, B_LEVIATHAN, 3, -1, 0, 0, "Every string ends here. Ties up your best towers, so they work at half speed. Learns a new trick at every quarter."},
};
static bool isBlimp(int t) { return t >= B_MINNOW; }
static bool isBoss(int t) { return t >= B_FOGHORN; }
static bool isSpecial(int t) { return t >= B_SLICK && t <= B_DECOY; }
static bool canArmor(int t) { return t == B_METAL || t == B_CLAY || isBlimp(t); }
static const char* SPECIAL_TIP[] = {  // what to do about it, for the handbook
    "Just pop it. Don't lean on slowing alone.", "Hit it hard, once, or wait until many towers can reach it.", "Pop it from far away. Don't crowd the path.", "Have true sight where you do most of your popping.",
    "Many small hits beat one big one. Rot ignores wards.", "Pop it first: set a tower to Strong.", "Bring damage per hit: javelins, marksmen, bombs.", "Things that don't aim are never fooled: nails, stakes, blasts."};

// ---------------------------------------------------------------- towers
enum { T_DART, T_TACK, T_RANG, T_CANNON, T_SNOW, T_SAP, T_SNIPER, T_BOAT, T_PLANE, T_MAGE, T_MILL, T_DRUMS, T_FRUIT, T_TITAN, T_HERO, T_COUNT };
static bool facesYou(int t) { return t == T_DART || t == T_RANG || t == T_SNOW || t == T_SAP || t == T_SNIPER || t == T_MAGE || t == T_TITAN || t == T_HERO; }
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
      {{"Night Scope", 220, "True sight."}, {"Oiled Bolt", 350, "Shoots 35% faster."}, {"Blood Money", 1700, "Shoots 40% faster and earns $150 every round."}, {"Twin Barrels", 5200, "Three times faster."}}}},
    {"Ferryman", 400, 17, 'F', "Water only. Two seeking shells, long range.", "The best tower for its price, wherever there is water. Only torpedoes pop iron.", {"Depths", "Guns"},
     {{{"Long Gun", 140, "+35 range, shells go through two more."}, {"Corpse Lantern", 240, "True sight. One more damage."}, {"Drowned Torpedo", 1300, "Adds a torpedo: blast damage, +15 to beasts."}, {"Ship of the Dead", 5800, "Four torpedoes, +50 each to beasts."}},
      {{"Fast Loader", 200, "Fires 30% faster."}, {"Deck Guns", 450, "Four shells."}, {"Broadside", 1700, "Six shells, 2 damage each."}, {"Black Armada", 5000, "Ten shells, 4 damage, faster."}}}},
    {"Carrion Flyer", 700, 17, 'Z', "Circles over the map and drops eight darts at a time.", "Ignores range, so you can park it anywhere. Its darts land far apart.", {"Talons", "Bombs"},
     {{{"More Talons", 280, "Twelve darts."}, {"Vulture Eye", 250, "True sight. Darts go through more balloons."}, {"Murder of Crows", 1600, "Sixteen darts, 2 damage, 40% faster."}, {"Sky of Knives", 8000, "24 darts, 6 damage, iron too."}},
      {{"Bone Bomb", 450, "Drops a bomb every 1.6 seconds."}, {"Heavier Load", 600, "Wider, 3 damage."}, {"Beast Hunter", 2300, "Rockets chase beasts, 40 damage each."}, {"The Red Vulture", 8800, "Four rockets at a time, 90 damage each."}}}},
    {"Mandrill Warlock", 450, 15, 'X', "Throws a cursed bolt that seeks and pops anything.", "The bolts have no weakness, but you pay for it. Fire does have one: white balloons.", {"Fire", "Storm"},
     {{{"Ember Curse", 300, "Adds a fireball with a small blast."}, {"Scorched Path", 850, "Sets the path on fire. Not for white balloons."}, {"Hellbreath", 3200, "Breathes fire instead: fast, 2 damage, through 5. No use on white balloons."}, {"Hell on Earth", 11000, "8 damage flames, twice as fast, bigger fires on the path."}},
      {{"Dark Study", 230, "Bolts and flames go through four more."}, {"Third Eye", 280, "True sight, +15 range."}, {"Storm Caller", 1700, "Lightning that jumps between 12 balloons for 2."}, {"Wrath of Heaven", 8200, "30 jumps, 12 damage, and throws small balloons backward."}}}},
    {"Stake Mill", 900, 17, 'C', "Drops stakes on the path. Each pile pops six.", "Piles wait for the next rush. Works on shrouded ones too.", {"Piles", "Speed"},
     {{{"Bigger Piles", 550, "Each pile pops six more."}, {"Iron Stakes", 450, "Iron too."}, {"Impaler", 2300, "4 damage, pops 20."}, {"Field of Stakes", 11000, "15 damage, pops 60, lasts much longer."}},
      {{"Greased Gears", 450, "Drops 30% faster."}, {"Steam and Bone", 750, "35% faster again."}, {"Triple Chute", 2900, "Three piles at a time."}, {"Forest of Stakes", 9000, "Five piles, 3 damage, much faster."}}}},
    {"War Drums", 900, 18, 'V', "Towers in range fire 10% faster and reach 10% farther.", "Does nothing by itself. Two sets don't stack, the best one counts.", {"Rhythm", "Rite"},
     {{{"Louder", 350, "+30 range for the drums."}, {"Marching Beat", 900, "Towers fire 20% faster."}, {"Thunder Drum", 3200, "Every hit does 1 more damage. Sap doesn't hit, so it gets nothing."}, {"Drums of Doom", 9500, "35% faster and 3 more damage."}},
      {{"Witch-light", 450, "Towers in range get true sight."}, {"Grave Goods", 650, "Towers and upgrades in range cost 12% less."}, {"Battle Banner", 2600, "Towers in range pop anything."}, {"Heard in Hell", 7000, "Covers most of the map."}}}},
    {"Black Market", 800, 18, 'G', "Earns $80 at the end of every round.", "Pays for itself in ten rounds. Buy it early or not at all.", {"Trade", "Hoard"},
     {{{"Unmarked Crates", 400, "$130 a round."}, {"Forbidden Fruit", 850, "$250 a round."}, {"Smugglers' Ring", 3200, "$700 a round."}, {"Shadow Empire", 13000, "$2,400 a round."}},
      {{"Blood Bank", 300, "4% interest on your cash each round, up to $100. Only your best one counts."}, {"Healing Herbs", 500, "Gives 2 lives back every round."}, {"Strongbox", 2400, "10% interest, up to $600."}, {"The Last Supper", 6500, "25% interest up to $1,600, and 10 lives a round."}}}},
    {"Dread Gorilla", 2500, 22, 'B', "Fires thirteen darts a second.", "The great one. Save up for it, then upgrade it.", {"Cannons", "Muscle"},
     {{{"Crimson Rays", 2200, "Rays: pop anything, through 2."}, {"Violet Rays", 3200, "2 damage through 3."}, {"Twin Judgment", 9500, "Two beams, 4 damage."}, {"Fallen Star", 30000, "15 damage through 8."}},
      {{"Long Barrels", 800, "+40 range."}, {"Soul Visor", 1100, "True sight, 20% faster."}, {"Grave Pound", 5200, "Pounds every 2.5 seconds: stuns and does 30 to all in range, shrouded too."}, {"World Breaker", 19000, "400 damage pounds that knock beasts back."}}}},
    {"Captain Marrow", 500, 16, 'T', "Leads the troop with a slingshot. You only get one.", "Levels up without cash. Has two abilities: Dread Horn and Blood Oath.", {"", ""},
     {{{"", 0, ""}, {"", 0, ""}, {"", 0, ""}, {"", 0, ""}}, {{"", 0, ""}, {"", 0, ""}, {"", 0, ""}, {"", 0, ""}}}},
};
// Legends: the last thing to buy. Any tower with a finished path can become one, but there is only ever one of each kind.
struct LegendDef { const char* name; int cost; const char* desc; };
static const LegendDef LG[T_COUNT] = {
    {"The First Cutthroat", 14000, "Four times the damage, longer reach, pops anything."}, {"The Endless Wheel", 16000, "Four times the damage and half again the range. Pops anything."},
    {"The Moon Eater", 16000, "Four times the damage and a wider swing. Pops anything."}, {"Judgment Day", 18000, "Four times the damage, bigger blasts. Black balloons feel it too."},
    {"The Pale King", 15000, "Half again the range, 20 more damage. What it chills takes 5 extra damage per hit, beasts too."}, {"The Black Death", 16000, "200 damage a second or more, over 40 balloons at a time."},
    {"The Last Word", 20000, "Six times the damage. Pops anything."}, {"Death's Own Ferry", 18000, "Four times the damage, torpedoes too. Pops anything."},
    {"The Carrion God", 22000, "Four times the damage, bombs and rockets too. Pops anything."}, {"The Voice Below", 24000, "Around three times the damage. Nothing resists it."},
    {"Field of the Dead", 22000, "Four times the damage, piles twice as deep. Pops anything."}, {"The Heart of Hell", 20000, "Towers in range fire a third faster still and do 4 more damage."},
    {"The Devil's Ledger", 25000, "$5,000 more every round."}, {"The Old God", 45000, "Four times the damage. Its pounds do 1,600 if it has them."}, {"", 0, ""}};
static const char* HERO_LV[] = {"", "Slingshot.", "Shoots faster.", "Dread Horn: hurts every balloon, stuns all but bosses (key 1).", "True sight.", "2 damage, pops anything.",
                                "Blood Oath: every tower 50% faster for 8 s (key 2).", "Shoots two stones at once.", "5 damage.", "Three stones, and faster.", "14 damage. Abilities come back twice as fast."};

// ---------------------------------------------------------------- maps: 1000 x 720 play area, sidebar on the right
struct Blob { int kind; float x, y, a, b; };  // kind 0 circle a, 1 box a x b, 2 box with round corners
struct MapDef {
    const char* name; const char* grade; const char* idea; int nPath; bool smooth;
    std::vector<float> path[2]; std::vector<Blob> water, land, solid; float baseX, baseY; float tun0, tun1; int tune; float bpm; int key; int lead;
};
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
};
static const int NMAPS = 6;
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
// types r b g y p by color, c black, w white, f Iron, t Convict, k Grave Clay, W Gravefin, J Medusa, C Dirge Whale, T Crypt Turtle, S Night Ray,
// P Leviathan, s Ichor, x Hellfuse, z Stormheart, m Censer, u Warden, h Plague Doctor, o Gravestone, d Scapegoat, E Grave Eel, L Lanternjaw, 1-7 bosses.
// mods: ? shrouded, ~ undying, # ironclad, $ gilded, % bloated, ^ wrathful, & shackled, ! cursed
struct RoundDef { const char* s; const char* hint; };
static const int NROUNDS = 150;
static const RoundDef RD[NROUNDS] = {
    {"r14/.9", "Red ones. One hit each."}, {"r26/.55", 0}, {"r14/.6 b6/.8", "Blue ones have a red one inside."}, {"r16/.5 +b12/.9", 0}, {"b26/.5", 0},
    {"g5/1 b20/.55", "Green next: three layers."}, {"g14/.65 +b14/.9", 0}, {"r36/.2 g16/.55", "A rush, then something tougher."}, {"g30/.5 +g$3/4", "Gilded: its gold leaks away as it goes. Pop it early."}, {"b70/.2 +g%6/2.2", "Bloated: it bursts, and takes its neighbors with it."},
    {"y6/1 g20/.5", "Yellow ones are fast."}, {"y14/.7 +g14/.8 +d2/5", "Scapegoats: every tower aims at them first."}, {"g?5/1.2 y12/.6 g25/.4", "Shrouded balloons are coming. You need a tower with true sight."}, {"y26/.45 p4/1", "Pink ones are faster still."}, {"1 +g24/.9", "The Doomhorn! Don't put every tower in one spot."},
    {"c4/1.2 y22/.5", "Black balloons: blasts don't work."}, {"y~12/.7 g~16/.5", "The undying: hearts that grow back. Finish them off."}, {"f3/1.8 p14/.6", "Iron: sharp things bounce off."}, {"w6/1 p18/.45", "White balloons are fireproof."}, {"c7/.9 +w7/.9 +s5/1.3", "Ichor: cold and sap slide right off."},
    {"p40/.28 y^12/.35", "Wrathful: pop one and the others near it rage."}, {"g?22/.5 p?6/.8 +y&14/.42", "Shackled: slow one, and the rest drag it along."}, {"f11/.8 c4/.7 x6/1.4", "Hellfuses: the first hit lights the fuse."}, {"t3/2 w12/.6", "Convicts: two black and two white ones inside."}, {"p~26/.35 +m4/2.4 c~7/.6", "Censers: pop one, and its neighbors are shrouded for a while."},
    {"t7/1.1 +z5/1.8 f9/.8", "Stormhearts shock towers close to them. Pop them from afar."}, {"r60/.06 b60/.06 g60/.06 y50/.07 p40/.08", "Every color at once."}, {"k2/3 t9/1", "Grave Clay takes ten hits."}, {"c?14/.5 w?14/.5 +c!8/1.6", "Cursed: the tower that pops one slows to half speed for a while."}, {"2 +y?16/1.2", "The Phantom! It vanishes. Bring true sight."},
    {"k7/1.4 +u3/3.2 t8/.8", "Wardens: a ward soaks up one hit, big or small."}, {"f#13/.6 w26/.35", "Ironclad ones take two hits."}, {"W1 k4/1.2", "The first beast: a Gravefin. 200 hits."}, {"t~16/.7 +h4/2.6", "Plague Doctors stitch up the others. Pop them first."}, {"p80/.1 o4/2.2", "Gravestones shrug off small hits. Bring big ones."},
    {"J2/8 f20/.4", "Medusas shed balloons until you pop them."}, {"k?7/1 t?10/.7", "Shrouded Grave Clay."}, {"k14/.9 +s12/1 +x6/2 +k$3/4", 0}, {"W3/3 +t&20/.5 +d3/4", 0}, {"C1", "A Dirge Whale, with four Gravefins inside."},
    {"k#10/.9 +c^36/.3 +u5/2.4", 0}, {"T1 W2/3", "A Crypt Turtle. In its shell, use blasts or rot."}, {"t46/.3 +z!8/1.7", 0}, {"S2/3 k14/.7", "Night Rays: fast, shrouded, and sharp or blast won't help."}, {"3 +k12/2.5", "The Glutton! It eats its escort to heal."},
    {"W5/1.5 k!18/.6 +o6/1.6", 0}, {"C2/6 +h5/2.4 +k%6/2.4", 0}, {"S6/1.5", "Six Night Rays."}, {"k~38/.4 +m8/1.8", 0}, {"C2/5 +J4/3 +k$3/4", 0},
    {"W#9/1.2", 0}, {"k#&38/.35 +d5/2.5 +u5/2.5", 0}, {"C3/5 +T2/7 +t^!16/.8", 0}, {"S10/1 +x%40/.3", 0}, {"P1", "The Leviathan. Four Dirge Whales inside."},
    {"W16/.8 +h7/1.8", 0}, {"C#4/3 +S8/1.5", 0}, {"P1 +T4/5", 0}, {"k#^60/.18 +o!20/.6 +J8/1.6", 0}, {"4 +W8/5", "The Hollow King. He keeps changing skin, so mix your damage."},
    // past the king: everything from before, in worse company
    {"E2/6 +k#30/.3", "Grave Eels dive under the path. Don't rely on one spot."}, {"W16/.8 +t^40/.3 +h6/2", 0}, {"L1 +k#40/.3", "Lanternjaw: everything in its light takes half damage. Kill it first."}, {"C5/3 +S10/1", 0}, {"k!&50/.3 +o20/.7", "Cursed and in chains. Slow all of them, with more than one tower."},
    {"E5/3 +T3/5 +k$4/3", 0}, {"P2/12 +u8/2", "Two Leviathans."}, {"S24/.5 +x%50/.2", "Two dozen Night Rays. Is your true sight still up to it?"}, {"L2/9 +W#14/1", 0}, {"k~^80/.16 +m12/1.5", 0},
    {"C#7/3 +J8/2.5", 0}, {"E8/2 +S14/1", 0}, {"P2/10 +L2/10 +h8/2", "Leviathans, by lantern light."}, {"k#!90/.15 +W20/1", 0}, {"5 +C4/8 +k30/1", "The Gravedigger! It digs up clay far ahead. Guard the end of the path."},
    {"k$8/2 +C6/3 +E4/5", "One last cartload of gold."}, {"T8/2.5 +L2/8", 0}, {"S#40/.5", 0}, {"P#2/12 +E8/2.5", 0}, {"r~200/.04 +p^120/.08 +k%30/.5", "Everyone who ever drifted down this path."},
    {"C#10/2.5 +u12/1.5 +h10/1.5", 0}, {"L4/5 +J16/1.5", 0}, {"k#&!120/.12 +E6/3", 0}, {"P4/8", "Four Leviathans."}, {"W#40/.5 +T6/4", 0},
    {"S#40/.4 +x%80/.15", 0}, {"C#12/2 +L4/6 +o60/.3", 0}, {"P#4/8 +E10/2", 0}, {"k#~^200/.08 +C#8/3 +k$6/3", "Something is breathing behind them."}, {"6 +P2/15 +L2/12 +k40/1", "The Last Breath. It silences your best tower, so have several."},
    // past the last breath: only Oblivion goes all the way. The old bosses come back in pairs.
    {"k$12/1.5 +t~40/.4 +C5/3", "It stopped breathing. They did not stop coming."}, {"S#50/.35 +J10/2", 0}, {"L5/5 +W#30/.7", 0}, {"E12/1.6 +T6/4", 0}, {"P4/7 +h10/1.6 +u16/1.2", "Leviathans and their doctors. Pop the small ones first."},
    {"k#^!140/.12 +C#8/3", 0}, {"o80/.25 +W#30/.8", "Eighty Gravestones. Small hits won't do."}, {"x%120/.1 +E10/2", 0}, {"C#16/1.6 +L4/7", 0}, {"r100/.05 +b100/.05 +g100/.05 +y100/.05 +p100/.05 +P#5/6", "Round one hundred. Everyone came."},
    {"T10/2.5 +S#40/.6", 0}, {"k#&!160/.1 +J16/1.5", 0}, {"P#4/7 +L5/6", 0}, {"E16/1.3 +k$8/3 +C#8/3", 0}, {"1 +2/6 +k#40/.8 +W#20/2", "The Doomhorn and the Phantom, back together, and far stronger."},
    {"k$14/1.5 +W30/.9", "A moment to spend. Use it."}, {"S#60/.35 +z60/.4", 0}, {"C#18/1.6 +h12/1.5", 0}, {"t~^!200/.08 +T8/4", 0}, {"L8/4 +P#3/9", "Eight lanterns."},
    {"k#&^150/.12 +E14/1.6", 0}, {"W#60/.4 +J16/1.5", 0}, {"P#6/6", 0}, {"m40/.4 +S#60/.4 +k!80/.2", "Smoke, and something fast inside it."}, {"C#20/1.5 +L6/5", 0},
    {"E20/1.2 +o80/.3", 0}, {"T14/2 +u30/.8 +k#80/.25", 0}, {"P#5/6 +E12/2", 0}, {"k#~!240/.08 +C#10/3", 0}, {"3 +4/8 +k60/.7 +C#6/5", "The Glutton and the Hollow King. One eats, the other changes skin."},
    {"k$16/1.4 +S#40/.6", "The last gold anyone will bring you."}, {"L10/3.5 +W#50/.6", 0}, {"P#7/6 +h16/1.5", 0}, {"x%200/.07 +T14/2.2", 0}, {"C#26/1.2", 0},
    {"E24/1.1 +k#^&120/.15", 0}, {"S#90/.25", "Ninety Night Rays."}, {"P#6/6 +L8/5", 0}, {"k#%!260/.07 +J20/1.2", 0}, {"W#90/.3 +C#12/2.5", 0},
    {"T18/1.8 +E16/1.8", 0}, {"P#9/5", 0}, {"o120/.18 +k#~200/.1 +h20/1", 0}, {"L12/3 +C#16/2", 0}, {"5 +6/10 +P#3/12 +k#50/.9", "The Gravedigger and the Last Breath. Guard both ends."},
    {"C#20/1.6 +k#100/.2", "Fifteen more, counting this one."}, {"S#100/.22 +E14/2", 0}, {"P#8/5 +u30/1", 0}, {"k#^!&300/.06 +T12/3", 0}, {"L14/2.6 +W#60/.6", 0},
    {"P#10/4.5 +J20/1.6", 0}, {"E30/1 +S#60/.4", 0}, {"C#36/1", 0}, {"k#~^%!340/.055 +L8/4", "All of it at once."}, {"P#12/4", "Twelve Leviathans."},
    {"T20/1.6 +W#90/.35", 0}, {"L16/2.4 +E20/1.4 +h20/1", 0}, {"P#10/4.5 +S#80/.3", 0}, {"r300/.03 +p200/.05 +t^200/.06 +P#8/5", "Hold your breath."}, {"7 +P#4/14 +L4/12 +k#60/1", "The Knot. Every string ends here."},
};
struct Spawn { float t; uint8_t type, mods; };
static int typeOf(char c) {
    static const char* L = "rbgypcwftksxzmuhodWJCTSPEL1234567"; const char* p = strchr(L, c); return p && c ? (int)(p - L) : -1;
}
static std::vector<Spawn> buildRound(int n) {  // n from 1
    std::string s; std::vector<Spawn> out;
    if (n <= NROUNDS) s = RD[n - 1].s;
    else {  // after round 150 it never ends: a growing budget spent on beasts, with a boss every 15
        int k = n - 60; Rng r; r.s = n * 7919u + 13; r.u(); r.u();
        s = fmt("k#%d/.12 +W#%d/.9 +C%s%d/3", 40 + k * 8, 6 + k * 2, k > 5 ? "#" : "", 2 + k / 2);
        if (k % 2) s += fmt(" +S%d/.8", 8 + k * 2);
        if (k % 2 == 0) s += fmt(" +T%d/4 +J%d/3 +h%d/1.5 +u%d/1.5", 1 + k / 3, 2 + k / 2, 4 + k / 2, 4 + k / 2);
        s += k % 3 == 0 ? fmt(" +k&!%d/.5", 10 + k * 2) : k % 3 == 1 ? fmt(" +t^%d/.3", 20 + k * 3) : fmt(" +k%%%d/1 +k$4/3", 8 + k);
        if (k % 3 == 0 || k > 12) s += fmt(" +P%d/8", 1 + k / 5);
        s += n % 2 ? fmt(" +E%d/3", k / 5) : fmt(" +L%d/5", k / 10);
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

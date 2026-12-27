#pragma once
#include "base.h"
// Everybody in the game and what they are called: balloons, modifiers, towers, upgrades, legends, mergers, heroes. The reasons are in DESIGN.md.
// The world is a discount balloon factory. Its staff and its office machines have to stop what comes off the line before it reaches the break room.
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
    {"Sneaky", '?', "Blotches hide it from your towers.", "Get X-ray: goggles, scopes, cameras or an eye-opening talk."},
    {"Refillable", '~', "Heart-shaped. Grows its layers back.", "Finish it off. Don't just scratch it."},
    {"Reinforced", '#', "Metal, a pot, a crate or a float with double health.", "Bring more damage per hit."},
    {"Loaded", '$', "Quick, and leaking cash. Pop it and what's left is yours.", "Reach far forward: early pops pay best."},
    {"Overfilled", '%', "Takes 3 more hits, then bursts and hits all around it for 2.", "Use it. Burst it in the middle of a crowd."},
    {"Grumpy", '^', "Each layer you pop upsets the other grumpy ones near it.", "Blasts and rings that catch all of them at once."},
    {"Bundled", '&', "Tied to the next one. The free drag along the slowed and the stunned.", "Slow the whole bundle, or pop the one in front."},
    {"Boring", '!', "Whatever pops it works at half speed for 3 seconds.", "Don't leave it all to one big tower."}};
struct BalloonDef { const char* name; float hp, speed, r; int kid, kidN, kid2, kid2N; int immune; const char* note; };
static const BalloonDef BD[B_COUNT] = {
    {"Regular Red", 1, 58, 15, -1, 0, -1, 0, 0, "The regular one. One hit."},
    {"Backup Blue", 1, 74, 15.5f, B_RED, 1, -1, 0, 0, "There is a red one inside, just in case."},
    {"Grocery Green", 1, 90, 16, B_BLUE, 1, -1, 0, 0, "A blue one inside. Three hits in all."},
    {"Taxi Yellow", 1, 142, 16.5f, B_GREEN, 1, -1, 0, 0, "It has somewhere to be."},
    {"Speedy Pink", 1, 172, 17, B_YELLOW, 1, -1, 0, 0, "The fastest of them. Finds every gap."},
    {"Tire Black", 1, 104, 16, B_PINK, 2, -1, 0, 1 << DT_BLAST, "Thick rubber: blasts do nothing. Two pink ones come out."},
    {"Oven-Safe White", 1, 104, 17, B_PINK, 2, -1, 0, 1 << DT_HEAT, "Rated for any temperature: fire does nothing. Two pink ones come out."},
    {"Sheet Metal", 1, 72, 18, B_BLACK, 2, -1, 0, 1 << DT_SHARP | 1 << DT_COLD, "Sharp and cold things bounce off. Bring bombs or magic."},
    {"Barcode", 1, 120, 20, B_BLACK, 2, B_WHITE, 2, 0, "Scan it and you know what's inside: two black balloons and two white ones."},
    {"Flower Pot", 10, 128, 21, B_STRIPED, 2, -1, 0, 0, "Takes ten hits, or one big one, and cracks as it goes. Two Barcodes inside."},
    {"Greased", 1, 108, 17, B_PINK, 2, -1, 0, 1 << DT_COLD, "Covered in butter. Cold and syrup slide right off."},
    {"Short Fuse", 4, 78, 17, B_YELLOW, 2, -1, 0, 0, "Takes four hits. The first one lights its fuse, and off it goes."},
    {"Loose Wire", 1, 96, 17, B_PINK, 2, -1, 0, 0, "Popping it shocks every tower close by for a moment."},
    {"Fog Machine", 1, 100, 17, B_PINK, 2, -1, 0, 0, "Leaves a cloud when it pops. For a while, everything in it counts as sneaky."},
    {"Bubble Wrap", 1, 92, 17, B_PINK, 2, -1, 0, 0, "Wraps the others in bubbles. A bubble soaks up one hit, no matter how big."},
    {"First Aid Kit", 1, 84, 17, B_PINK, 2, -1, 0, 0, "Patches up everything near it: a lost layer, a cracked pot, even a float."},
    {"Paperweight", 20, 56, 20, B_METAL, 2, -1, 0, 0, "Every hit does 1 less damage. Hits of 1 only do half."},
    {"Free Sample", 20, 52, 19, B_BLUE, 3, -1, 0, 0, "Towers can't help aiming at it, while the others walk past."},
    {"Under Warranty", 4, 88, 18, B_PINK, 2, -1, 0, 0, "Its shield soaks up 8 damage, and magic only does half to it. Leave it alone for 2.5 seconds and the shield gets replaced."},
    {"Dozen Bricks", 12, 74, 20, B_PINK, 2, -1, 0, 0, "Twelve bricks. Every hit knocks out one, no matter how big. A blast knocks out three."},
    {"Boom Box", 3, 80, 18, B_PINK, 2, -1, 0, 0, "Plays a jingle: everything small near it walks a third faster."},
    {"Spring-Loaded", 2, 76, 17, B_PINK, 2, -1, 0, 0, "Jumps far ahead every few seconds, right over cactuses and barriers."},
    {"Bad Bulb", 3, 96, 17, B_PINK, 2, -1, 0, 0, "Flickers out for a second at a time. While it's gone, nothing can hit it."},
    {"Gumball Machine", 8, 58, 20, B_GREEN, 2, -1, 0, 0, "Drops a blue balloon every few seconds, up to six of them."},
    {"Twin Pack Teal", 1, 84, 17, B_BLUE, 2, -1, 0, 0, "Two blue ones for the price of one. The first that splits."},
    {"Used Violet", 1, 134, 17, B_PINK, 1, -1, 0, 0, "Somebody hit it before you did. A pink one inside, six hits in all."},
    {"Leather Couch", 1, 98, 18, B_BLACK, 1, B_WHITE, 1, 1 << DT_BLAST | 1 << DT_HEAT, "Real leather: blasts and fire do nothing. Sharp things go right in. One black, one white inside."},
    {"Variety Pack", 1, 112, 18, -1, 0, -1, 0, 0, "One hit opens it, and out come five: pink, yellow, green, blue and red, all at their own speed."},
    {"Scented Candle", 6, 100, 18, B_VIOLET, 2, -1, 0, 0, "Takes six hits, but fire melts it three times as fast. Two violet ones inside."},
    {"Shipping Crate", 30, 88, 22, B_CLAY, 2, -1, 0, 0, "Takes thirty hits before the lid gives. Two Flower Pots are packed in it."},
    {"Traffic Orange", 1, 118, 17, B_VIOLET, 1, -1, 0, 0, "Seven layers. The label is peeling, so you can see the violet one."},
    {"Lime Flavor", 1, 146, 17, B_ORANGE, 1, -1, 0, 0, "Eight layers, an orange one on the next. Not a real lime."},
    {"Night Shift Indigo", 1, 102, 17.5f, B_LIME, 1, -1, 0, 0, "Nine layers. Slow and tired, until you pop it and the lime one runs."},
    {"Overdue Crimson", 1, 156, 17.5f, B_INDIGO, 1, -1, 0, 0, "Ten layers. This is the final notice, and it's in a hurry."},
    {"Toner Cyan", 1, 168, 18, B_CRIMSON, 1, -1, 0, 0, "Eleven layers, every color there is. Always the first to run out."},
    {"Rubber Fish", 200, 58, 40, B_CLAY, 4, -1, 0, 0, "The smallest float. Four Flower Pots inside."},
    {"Loose Mop", 350, 36, 40, B_CLAY, 2, -1, 0, 0, "Drips pairs of pink balloons as it drags along, until it runs dry."},
    {"School Bus", 700, 26, 58, B_MINNOW, 4, -1, 0, 0, "Huge and slow. Four Rubber Fish inside."},
    {"Office Safe", 900, 25, 52, B_MINNOW, 3, -1, 0, 0, "Locks itself now and then. Only blasts and slow leaks get through properly."},
    {"Stealth Kite", 220, 125, 30, B_CLAY, 4, -1, 0, 1 << DT_SHARP | 1 << DT_BLAST, "Fast, always sneaky, and neither sharp things nor blasts work."},
    {"Cruise Ship", 4000, 19, 74, B_WHALE, 4, -1, 0, 0, "The great one. Four School Buses inside."},
    {"Drain Snake", 1400, 62, 44, B_STINGRAY, 2, -1, 0, 0, "Dives under the path every few seconds, where nothing can touch it. Two Stealth Kites inside."},
    {"Disco Ball", 2600, 23, 56, B_MINNOW, 6, -1, 0, 0, "Everything in its light takes half damage, except itself. Six Rubber Fish inside."},
    {"The Car Alarm", 85, 30, 46, B_YELLOW, 12, -1, 0, 0, "At every quarter of its health it goes off and stuns the towers near it. Spread them out."},
    {"The Missing Sock", 550, 27, 60, B_CLAY, 3, -1, 0, 0, "Vanishes every few seconds and leaves sneaky balloons behind. Bring towers with X-ray."},
    {"The Vacuum", 3600, 25, 58, B_MINNOW, 4, -1, 0, 0, "Swallows balloons near it to heal. Clear its escort first."},
    {"The CEO", 20000, 22, 70, B_WHALE, 4, -1, 0, 0, "Changes suits every quarter: plain, metal, blastproof, fireproof. Mix your damage."},
    {"The Excavator", 22000, 21, 64, B_LEVIATHAN, 1, -1, 0, 0, "Digs up reinforced Flower Pots far ahead of itself. Guard the end of the path too."},
    {"The Conference Call", 30000, 20, 74, B_LEVIATHAN, 2, -1, 0, 0, "Puts your most expensive tower on hold again and again, and makes everything near it boring."},
    {"The Extension Cord", 40000, 18, 80, B_LEVIATHAN, 3, -1, 0, 0, "Every cord ends here. Tangles up your best towers, so they work at half speed. Learns a new trick at every quarter."},
};
static bool isBlimp(int t) { return t >= B_MINNOW; }
static bool isBoss(int t) { return t >= B_FOGHORN; }
static bool isSpecial(int t) { return t >= B_SLICK && t <= B_BROOD; }
static const int NSPECIAL = B_BROOD - B_SLICK + 1;
static const float HEX_WARD = 8;  // what the shield of one Under Warranty soaks up
static bool canArmor(int t) { return t == B_METAL || t == B_CLAY || t == B_COFFIN || isBlimp(t); }
// The ladder: one color inside the next, from red up to cyan. One hit takes a layer off, and the refillable climb back up.
static const int NRUNG = 11, LADDER[NRUNG] = {B_RED, B_BLUE, B_GREEN, B_YELLOW, B_PINK, B_VIOLET, B_ORANGE, B_LIME, B_INDIGO, B_CRIMSON, B_CYAN};
static int rung(int t) { return t <= B_PINK ? t : t == B_VIOLET ? 5 : t >= B_ORANGE && t <= B_CYAN ? 6 + t - B_ORANGE : -1; }  // -1: not on it
static float rankOf(int t) {  // how strong a kind is, for towers that aim at the strongest and for the Vacuum's meal
    if (rung(t) > 4) return 4.25f + 0.05f * rung(t);
    return t == B_TEAL ? 2.5f : t == B_GLASS ? 4.8f : t == B_WAX ? 4.9f : t == B_LEATHER ? 7.5f : t == B_COFFIN ? 9.5f : (float)t;
}
static const int NPLAIN = 21, PLAIN[NPLAIN] = {B_RED, B_BLUE, B_GREEN, B_YELLOW, B_PINK, B_VIOLET, B_ORANGE, B_LIME, B_INDIGO, B_CRIMSON, B_CYAN, B_TEAL, B_BLACK, B_WHITE, B_LEATHER, B_GLASS, B_WAX, B_METAL, B_STRIPED, B_CLAY, B_COFFIN};  // the order in the handbook
static const int NGLASS = 5, GLASS[NGLASS] = {B_PINK, B_YELLOW, B_GREEN, B_BLUE, B_RED};  // who is inside a Variety Pack, the fastest in front
static const char* SPECIAL_TIP[] = {  // what to do about it, for the handbook
    "Just pop it. Don't lean on slowing alone.", "Hit it hard, once, or wait until many towers can reach it.", "Pop it from far away. Don't crowd the path.", "Have X-ray where you do most of your popping.",
    "Many small hits beat one big one. Slow leaks ignore bubbles.", "Pop it first: set a tower to Strong.", "Bring damage per hit: lawn darts, guards, bombs.", "Things that don't aim are never fooled: nails, cactuses, blasts.",
    "Don't let up: several towers on one stretch of path.", "Blasts, and lots of quick little hits.", "Pop it first: set a tower to Strong.", "Syrup holds it on the ground.", "Fast towers, at more than one spot. Slow leaks keep working on it.", "Pop it early, far from the break room."};
static_assert(sizeof SPECIAL_TIP / sizeof *SPECIAL_TIP == NSPECIAL, "every special needs a tip");

// ---------------------------------------------------------------- towers
enum { T_DART, T_TACK, T_RANG, T_CANNON, T_SNOW, T_SAP, T_SNIPER, T_BOAT, T_PLANE, T_MAGE, T_MILL, T_DRUMS, T_FRUIT, T_TITAN, T_HERO, T_HOUND, T_JAR, T_HOOK, T_GATE, T_OMEN, T_BELL, T_MAW, T_COUNT };  // Save files know towers by these numbers: only ever add at the end.
static bool swims(int t) { return t == T_BOAT || t == T_MAW; }  // can only stand in water
static bool facesYou(int t) { return t == T_HOUND || t == T_HOOK || t == T_OMEN || t == T_DART || t == T_RANG || t == T_SNOW || t == T_SAP || t == T_SNIPER || t == T_MAGE || t == T_TITAN || t == T_HERO; }
struct Up { const char* name; int cost; const char* desc; };
struct TowerDef { const char* name; int cost; float r; char key; const char* desc; const char* tip; const char* path[2]; Up up[2][4]; };
static const TowerDef TD[T_COUNT] = {
    {"Dart Intern", 200, 15, 'Q', "Throws a dart that goes through two balloons.", "Cheap, and good in groups. Darts bounce off metal.", {"Darts", "Arms"},
     {{{"Longer Dart", 100, "+30 range, darts go through one more."}, {"Safety Goggles", 180, "X-ray. One more damage."}, {"Lawn Dart", 750, "4 damage through 12 balloons."}, {"Golden Dart", 3400, "14 damage through 40, metal too. Double damage to floats."}},
      {{"Coffee", 110, "Throws 30% faster."}, {"Both Hands", 280, "Two darts at once."}, {"Handful of Darts", 950, "Three darts, 35% faster again."}, {"Head Intern", 4200, "Five stronger darts. Interns nearby throw 20% faster."}}}},
    {"Nail Sprinkler", 300, 16, 'W', "Shoots nails in eight directions.", "Put it on the inside of a bend, where the path wraps around it.", {"Motor", "Nozzles"},
     {{{"Second Gear", 200, "Shoots 30% faster."}, {"Third Gear", 300, "20% faster again, +15 range."}, {"Gas Leak", 1200, "A ring of fire hits everything in range for 2. No use on white balloons."}, {"Bigger Gas Leak", 4600, "7 damage rings, twice as fast. Pops white too."}},
      {{"More Nozzles", 170, "Twelve nails. A fire ring gets 1 more damage instead."}, {"Sixteen Nozzles", 280, "And every nail goes through two. A fire ring gets 1 more damage."}, {"Saw Blades", 1100, "Blades: 2 damage through 6 balloons."}, {"Lawn Destroyer", 4300, "24 blades, 5 damage, metal too."}}}},
    {"Returns Clerk", 350, 15, 'E', "Throws a boomerang. It hits on the way out and on the way back.", "Line it up along a straight piece of path.", {"Boomerang", "Wrist"},
     {{{"Large Boomerang", 200, "Half again as wide, hits 10 more."}, {"Steel Boomerang", 320, "Heavy and blunt: pops metal."}, {"Free Returns", 1300, "Swings all the way around without stopping. 3 damage."}, {"Returns Carousel", 5000, "Three boomerangs circling at once. 7 damage."}},
      {{"Loose Wrist", 190, "Throws 30% faster."}, {"Two at Once", 420, "Two boomerangs."}, {"Sharp Edges", 1400, "4 damage, 30% faster."}, {"Holiday Returns", 5200, "Three boomerangs, 10 damage, double to floats."}}}},
    {"Bomb Toaster", 525, 17, 'R', "Pops out a bomb that hits everything near it.", "Pops metal. Black balloons don't care.", {"Crumbs", "Spring"},
     {{{"Extra Crumbs", 300, "Blast 30% wider, hits 12 more."}, {"Rusty Crumbs", 450, "Every blast throws eight nails."}, {"Bite-Size Bombs", 1300, "Bursts into six small bombs. 2 damage."}, {"Burnt Toast", 5600, "5 damage, huge blasts, eight small bombs."}},
      {{"Stiffer Spring", 180, "+35 range, flies faster."}, {"Loud Ding", 420, "Stuns small balloons for half a second. Not floats."}, {"Bagel Setting", 1300, "+18 damage to floats, fires faster."}, {"Industrial Bagel", 6200, "+110 damage to floats. Fires twice as fast."}}}},
    {"Freezer Fan", 400, 17, 'A', "Blows cold air that slows balloons in range to half. Not metal.", "Put it where your other towers are already shooting.", {"Cold", "Settings"},
     {{{"Faster Blades", 220, "Blows 30% more often."}, {"Frost Setting", 380, "Freezes small balloons solid for a moment, 1 damage."}, {"Ice Cubes", 1500, "4 damage per gust."}, {"Bigger Ice Cubes", 5200, "14 damage, half again the range."}},
      {{"Longer Cord", 200, "+25 range."}, {"Setting Two", 340, "Slows to a third, for longer."}, {"Always On", 1300, "The cold never stops, and slows floats properly."}, {"Setting Four", 4700, "Much wider, and balloons crawl at a fifth of their speed."}}}},
    {"Syrup Pump", 250, 14, 'S', "Covers one balloon at a time in syrup. Half speed.", "The syrup lasts through several layers. Needs a friend that pops.", {"Recipe", "Pump"},
     {{{"Thick Syrup", 140, "Slower and much longer."}, {"Fizzy Syrup", 380, "Sticky balloons lose a layer every second."}, {"Cough Syrup", 1500, "8 damage a second."}, {"Extra Strength", 5400, "50 damage a second, and it splashes."}},
      {{"Splatter", 240, "The syrup splashes over six balloons."}, {"Quick Pump", 320, "Squirts 40% faster."}, {"Refill Tanks", 1400, "Three times faster, and floats slow down properly."}, {"Sticky Flood", 4600, "Bigger splats, more range. Sticky balloons take 4 extra damage per hit."}}}},
    {"Security Guard", 375, 16, 'D', "Hits one balloon anywhere on the map for 2 damage.", "No range limit. Set it to Strong for floats. Swarms are too much for it.", {"Pellets", "Trigger"},
     {{{"Hard Pellets", 260, "4 damage."}, {"Metal Pellets", 450, "8 damage, metal too."}, {"Large Pellet", 2100, "24 damage."}, {"Unreasonable Pellet", 7800, "120 damage. Floats stop for a moment, bosses don't."}},
      {{"Night Scope", 220, "X-ray."}, {"Oiled Trigger", 350, "Shoots 35% faster."}, {"Paid Overtime", 1700, "Shoots 40% faster and earns $150 every round."}, {"Second Barrel", 5200, "Three times faster, and 12 more damage."}}}},
    {"Armed Duck", 450, 17, 'F', "Water only. Two seeking shells, long range.", "Worth every coin, wherever there is water. Only torpedoes pop metal.", {"Bath Time", "Guns"},
     {{{"Long Barrels", 140, "+35 range, shells go through two more."}, {"Headlight", 240, "X-ray. One more damage."}, {"Bath Torpedo", 1300, "Adds a torpedo: blast damage, +15 to floats."}, {"Four Torpedoes", 5800, "Four torpedoes, +50 each to floats."}},
      {{"Fast Loader", 200, "Fires 30% faster."}, {"More Guns", 550, "Four shells."}, {"Even More Guns", 2100, "Six shells, 2 damage each."}, {"Battle Duck", 6200, "Ten shells, 4 damage, faster."}}}},
    {"Delivery Drone", 700, 17, 'Z', "Circles over the map and drops eight darts at a time.", "Ignores range, so you can park it anywhere. Its darts land far apart.", {"Darts", "Packages"},
     {{{"Bulk Order", 280, "Twelve darts."}, {"Camera", 250, "X-ray. Darts go through more balloons."}, {"Express Darts", 1600, "Sixteen darts, 2 damage, 40% faster."}, {"Same-Day Darts", 8000, "24 darts, 6 damage, metal too."}},
      {{"Heavy Package", 450, "Drops a bomb every 1.6 seconds."}, {"Fragile Package", 600, "Wider, 3 damage."}, {"Priority Rockets", 2300, "Rockets chase floats, 40 damage each."}, {"Signature Required", 8800, "Four rockets at a time, 90 damage each."}}}},
    {"Rental Wizard", 450, 15, 'X', "Throws a magic spark that seeks and pops anything.", "The sparks have no weakness, but you pay for it. Fire does have one: white balloons.", {"Fire", "Lightning"},
     {{{"Birthday Fireball", 300, "Adds a fireball with a small blast."}, {"Hot Carpet", 850, "Sets the path on fire. Not for white balloons."}, {"Flamethrower Trick", 3200, "Breathes fire instead: fast, 2 damage, through 5. No use on white balloons."}, {"Insurance Trick", 11000, "8 damage flames, twice as fast, bigger fires on the path."}},
      {{"Read the Manual", 230, "Sparks and flames go through four more."}, {"Crystal Ball", 280, "X-ray, +15 range."}, {"Static Carpet", 1700, "Lightning that jumps between 12 balloons for 2."}, {"Indoor Thunder", 8200, "30 jumps, 12 damage, +60 to floats, and throws small balloons back."}}}},
    {"Cactus Machine", 900, 17, 'C', "Drops cactuses on the path. Each pile pops six.", "Piles wait for the next rush. Works on sneaky ones too.", {"Cactus", "Motor"},
     {{{"Extra Cactus", 550, "Each pile pops six more."}, {"Metal Cactus", 450, "Metal too."}, {"Large Cactus", 2300, "4 damage, pops 20."}, {"Huge Cactus", 11000, "15 damage, pops 60, lasts much longer."}},
      {{"Greased Gears", 450, "Drops 30% faster."}, {"Second Motor", 750, "35% faster again."}, {"Three Chutes", 2900, "Three piles at a time."}, {"Five Chutes", 9000, "Five piles, 3 damage, much faster."}}}},
    {"Motivational Speaker", 900, 18, 'V', "Towers in range fire 10% faster and reach 10% farther.", "Does nothing by itself. Two don't stack, the best one counts.", {"Volume", "Message"},
     {{{"Louder", 350, "+30 range for the speaker."}, {"Upbeat Music", 900, "Towers fire 20% faster."}, {"Bass Boost", 3200, "Every hit does 1 more damage. Syrup doesn't hit, so it gets nothing."}, {"Synergy", 9500, "35% faster and 3 more damage."}},
      {{"Eye-Opening Talk", 450, "Towers in range get X-ray."}, {"Group Discount", 650, "Towers and upgrades in range cost 12% less."}, {"You Can Do Anything", 2600, "Towers in range pop anything."}, {"Live Stream", 7000, "Covers most of the map."}}}},
    {"Piggy Bank", 800, 18, 'G', "Earns $80 at the end of every round.", "Pays for itself in ten rounds. Each further pig earns a quarter less, down to a quarter.", {"Pig", "Savings"},
     {{{"Fatter Pig", 400, "$130 a round."}, {"Very Fat Pig", 850, "$250 a round."}, {"Silver Pig", 3200, "$700 a round."}, {"Golden Pig", 13000, "$2,400 a round."}},
      {{"Savings Account", 300, "4% interest on your cash each round, up to $100. Only your best one counts."}, {"Vitamins", 500, "Gives 2 lives back every round."}, {"Combination Lock", 2400, "10% interest, up to $600."}, {"Retirement Plan", 6500, "25% interest up to $1,600, and 10 lives a round."}}}},
    {"Regional Manager", 2500, 22, 'B', "Fires thirteen darts a second.", "The great one. Save up for it, then upgrade it.", {"Guns", "Muscle"},
     {{{"Red Lasers", 2200, "Lasers: pop anything, through 2."}, {"Purple Lasers", 3200, "2 damage through 3."}, {"Golden Lasers", 9500, "Two beams, 4 damage."}, {"Corner Office", 30000, "15 damage through 8."}},
      {{"Longer Barrels", 800, "+40 range."}, {"Reading Glasses", 1100, "X-ray, 20% faster."}, {"Desk Slam", 5200, "Slams every 2.5 seconds: stuns and does 30 to all in range, sneaky too."}, {"Restructuring", 19000, "400 damage slams that throw floats back, each float every 5 seconds at most."}}}},
    {"Coach Brenda", 500, 16, 'T', "Leads the troop with a dodgeball. You only get one.", "Levels up without cash. Has two abilities: Big Whistle and Pep Talk.", {"", ""},
     {{{"", 0, ""}, {"", 0, ""}, {"", 0, ""}, {"", 0, ""}}, {{"", 0, ""}, {"", 0, ""}, {"", 0, ""}, {"", 0, ""}}}},
    {"Wind-Up Teeth", 550, 16, 'Y', "Sends a set of teeth up the path. It bites six balloons for 2 damage.", "They run toward the balloons, so give them road in front. Put it near the end.", {"Sets", "Bite"},
     {{{"Second Set", 260, "Two sets at a time."}, {"Tighter Spring", 340, "They run 40% faster and much farther."}, {"Family Pack", 1700, "Five sets, 3 damage."}, {"Party Pack", 6500, "Eight sets, 10 damage through 12."}},
      {{"Sharper Teeth", 240, "2 more damage."}, {"Metal Fillings", 420, "Metal too, and +10 to floats."}, {"Big Dentures", 1900, "10 damage, +45 to floats."}, {"Hot Dentures", 7000, "30 damage, +250 to floats, and the bite burns for 40 a second."}}}},
    {"Complaint Box", 650, 16, 'H', "Collects a complaint for every pop near it. At 20, four angry letters fly out. They see everything.", "It needs others to do the popping. Put it where most of that happens.", {"Slot", "Tone"},
     {{{"Wider Slot", 240, "+35 range."}, {"Shorter Form", 420, "Needs only 14 complaints."}, {"Reply All", 2000, "Eight letters at a time."}, {"Open Letter", 7400, "Needs 8 complaints. Sixteen letters, 5 damage."}},
      {{"Firm Tone", 260, "4 damage."}, {"Strong Wording", 440, "Letters go through eight."}, {"All Caps", 2100, "12 damage, +30 to floats."}, {"Legal Threat", 7800, "30 damage, +90 to floats."}}}},
    {"Claw Machine", 600, 15, 'N', "Grabs one balloon and drags it back down the path. 3 damage, any kind.", "It buys time, not pops. The same balloon can't be dragged again right away, and it slips a little more each time.", {"Cable", "Grip"},
     {{{"Longer Cable", 220, "+40 range, drags farther."}, {"Stronger Motor", 380, "Farther still, and 25% faster."}, {"Large Claw", 1800, "Drags floats too, a little way."}, {"Nobody Ever Wins", 6000, "Small ones go very far, floats twice as far, bosses a bit."}},
      {{"Sharp Claw", 240, "8 damage."}, {"Squeezing Claw", 420, "15 damage, and it leaks for 8 a second."}, {"Crushing Claw", 1900, "50 damage, +60 to floats."}, {"Scrapyard Claw", 6800, "150 damage, +350 to floats."}}}},
    {"Parking Barrier", 550, 17, 'U', "Drops a barrier across the path. Small balloons are stuck behind it until they have pushed it down.", "The more of them push, the sooner it falls. Floats just knock it over. Put fire next to it.", {"Bar", "Spikes"},
     {{{"Thicker Bar", 240, "Holds twice as much."}, {"Second Barrier", 420, "Two barriers at a time."}, {"Steel Barrier", 1900, "Holds nearly three times as much again, and stops floats too."}, {"Lot Full", 6800, "Three barriers, three times as strong. Even bosses have to wait a moment."}},
      {{"Rusty Spikes", 260, "1 damage, twice a second, to everything leaning on it."}, {"Sharper Spikes", 440, "2 damage, and a fallen barrier is back 30% sooner."}, {"Tire Shredder", 2000, "8 damage, +25 to floats. Breaking through costs them four times that."}, {"Car Shredder", 7000, "30 damage, +140 to floats."}}}},
    {"The Auditor", 600, 15, 'I', "Stares at a balloon. The longer it stares, the more it hurts: up to six times as much.", "Give it something big and leave it alone with it. Small ones pop before it gets going.", {"Stare", "Eyes"},
     {{{"Harder Stare", 240, "+30 range, 2 damage."}, {"Keeps Notes", 520, "Keeps half its anger when it moves on to the next one."}, {"Full Audit", 2700, "4 damage, +4 to floats."}, {"Second Full Audit", 9500, "11 damage, +16 to floats, and up to eight times as much."}},
      {{"Contact Lens", 230, "X-ray."}, {"Second Eye", 580, "Stares at two at once."}, {"Whole Department", 3600, "Stares at five at once, 3 damage."}, {"Head Office", 9200,"Stares at ten at once, 6 damage."}}}},
    {"Service Bell", 800, 18, 'O', "Dings every 9 seconds. Everything on the map takes 1 damage and can't be sneaky for 4 seconds.", "It works for all your towers, wherever they are. Next to no damage early on.", {"Ding", "Manners"},
     {{{"Harder Ding", 380, "2 damage."}, {"Dented Bell", 620, "3 damage. Bursts bubbles, and stuns small balloons for a moment."}, {"Large Bell", 2900, "5 damage, every 7 seconds."}, {"Fire Alarm", 10500, "15 damage, +120 to floats."}},
      {{"Long Ring", 340, "Nobody is sneaky for 7 seconds."}, {"Dress Code", 560, "Refills, bundles, bad moods and boredom stop for good."}, {"Please Wait", 2600, "After every ding, everything moves at half speed for 3 seconds. Floats slow down less."}, {"Please Keep Waiting", 9000, "5 seconds, and they take 3 more damage from every hit. Nobody is ever sneaky again."}}}},
    {"Pool Shark", 600, 17, 'P', "Water only. Swallows one small balloon whole, with everything inside it. Then it has to chew.", "The more layers, the longer it chews. It can only bite floats, for 10.", {"Stomach", "Teeth"},
     {{{"Faster Chewing", 320, "Chews 30% faster."}, {"Second Stomach", 520, "Swallows two at once."}, {"Third Stomach", 2600, "Four at once, 30% faster again."}, {"All Stomach", 9500, "Eight at once, twice as fast."}},
      {{"More Teeth", 300, "Bites floats for 25."}, {"Rows of Teeth", 520, "Bites floats for 60."}, {"The Big Bite", 2500, "Bites for 250, and goes for floats first. X-ray, +30 range."}, {"The Bigger Bite", 9000, "Bites floats for 700."}}}},
};
// What missions add to every tower: a third path, and a fifth upgrade at the end of each of the three.
struct Third { const char* path; Up up[4]; Up five[3]; };
static const Third X3[T_COUNT] = {
    {"Leaks", {{"Rusty Darts", 120, "Holes leak: 1 damage a second for 3 seconds."}, {"Bigger Holes", 320, "3 a second."}, {"Corkscrew Darts", 1100, "16 a second. Darts do 2 more damage, metal too."}, {"Colander", 4000, "80 a second, and throws 40% faster."}},
     {{"The Big Dart", 22000, "60 damage through 80, four times that to floats."}, {"Intern Program", 24000, "Nine darts, 8 damage, metal too. Interns nearby throw twice as fast."}, {"Pssssss", 24000, "600 a second."}}},
    {"Staples", {{"Bent Nails", 180, "Slows what it hits for a second."}, {"Tar Bucket", 320, "Half speed, for longer. +10 range."}, {"Heavy Staples", 1300, "3 damage, and small balloons stop for half a second."}, {"Staple Storm", 4800, "8 damage, metal too, and throws small balloons back."}},
     {{"Backyard Sun", 28000, "30 damage rings, twice as fast, wider."}, {"Mostly Blades", 27000, "40 blades, 22 damage through 15."}, {"Industrial Staples", 26000, "35 damage, twice as fast. Throws floats back too."}}},
    {"Store Policy", {{"Restocking Fee", 220, "+2 damage to floats."}, {"Fine Print", 380, "One more damage, +5 to floats."}, {"No Receipt", 1500, "4 damage. Pops any float below 12% health, but not bosses."}, {"Final Sale", 5200, "12 damage, +30 to floats, pops them below 25%."}},
     {{"Revolving Door", 30000, "Six boomerangs circling, 26 damage."}, {"January Returns", 29000, "Five boomerangs, 40 damage, four times that to floats. Metal too."}, {"Everything Must Go", 28000, "45 damage, +200 to floats, pops them below 40%."}}},
    {"Kitchen Fire", {{"Loose Lever", 260, "Fires 25% faster."}, {"Hot Butter", 400, "What it hits burns for 3 a second."}, {"Open Window", 1800, "Lobs bombs anywhere on the map. 3 damage."}, {"Breakfast for Three", 6500, "Three bombs at a time, 8 damage, burning for 30 a second."}},
     {{"Charcoal", 32000, "25 damage, twice as fast, wider still."}, {"Bagel of Regret", 36000, "+900 damage to floats and bosses."}, {"Brunch", 34000, "Six bombs, 40 damage, far wider."}}},
    {"Brittle", {{"Thin Ice", 240, "Chilled balloons take 1 more damage from every hit."}, {"Frozen Metal", 380, "Works on metal too. +10 range."}, {"Freezer Burn", 1600, "3 more from every hit, floats too. 2 damage of its own."}, {"Very Fragile", 5400, "8 more from every hit. Blows twice as often."}},
     {{"Absolute Zero", 30000, "70 damage, and freezes for longer."}, {"Setting Eleven", 26000, "Half again as wide. Balloons crawl at a tenth of their speed."}, {"Cold Storage", 30000, "25 more from every hit, half again as wide."}}},
    {"Dessert", {{"Sweet Syrup", 160, "Sticky balloons pay 20% more."}, {"Honey", 360, "They pay 35% more."}, {"Expensive Honey", 1800, "They pay 60% more, and take 12 damage a second."}, {"Tasting Menu", 6200, "Double pay, 40 a second, splashes over twelve."}},
     {{"Side Effects", 30000, "400 a second, splashes over 25."}, {"The Whole Barrel", 28000, "Covers 60 at once. They take 15 more damage per hit."}, {"Caramel Economy", 30000, "Triple pay, 200 a second, splashes over 30."}}},
    {"Pinball", {{"Bouncy Pellet", 280, "Each shot jumps to one more balloon."}, {"Trick Shot", 480, "Three jumps."}, {"Pinball", 2000, "Eight jumps, 8 damage, metal too."}, {"Multiball", 7000, "Sixteen jumps, 30 damage."}},
     {{"Do Not Come Back", 36000, "900 damage. Floats stop for longer."}, {"Triple Shift", 34000, "Three times faster again, 40 damage, metal too. $600 a round."}, {"High Score", 34000, "Thirty jumps, 150 damage."}}},
    {"Splashing", {{"Cold Water", 220, "Shells slow what they hit."}, {"Wet Floor", 420, "Half speed. One more damage."}, {"Whirlpool", 1900, "3 damage, and drags small balloons back."}, {"Wave Machine", 6200, "8 damage, metal too. Drags floats back as well."}},
     {{"Admiral Duck", 36000, "Eight torpedoes, +300 each to floats."}, {"Mostly Guns", 32000, "Sixteen shells, 16 damage, metal too."}, {"Pull the Plug", 32000, "35 damage, twice as many shells."}}},
    {"Staplers", {{"Stapler", 320, "Also shoots at whatever is closest to it."}, {"Better Camera", 420, "X-ray, and the stapler fires twice as fast."}, {"Three Staplers", 2400, "Three staplers, 4 damage, metal too."}, {"Six Staplers", 8600, "Six staplers, 14 damage."}},
     {{"Everything You Ordered", 38000, "36 darts, 14 damage."}, {"Free Shipping", 40000, "Six rockets at a time, 180 damage each. Bombs do 16."}, {"Ten Staplers", 40000, "Ten staplers, 60 damage."}}},
    {"Tricks", {{"Loose Thread", 260, "What the spark hits takes 1 more damage for 2 seconds."}, {"Pickpocket", 420, "Each spark also takes 1% of a float's health, 50 at most. A tenth of that from bosses."}, {"Is This Your Color?", 2600, "Two sparks. Any small balloon they touch turns into a Regular Red."}, {"Actual Magic", 9500, "Five sparks through ten, 2% of a float each, 80 at most."}},
     {{"Banned From Venues", 42000, "35 damage flames, and the path burns for 25."}, {"Weather Indoors", 40000, "60 jumps, 50 damage, +600 to floats."}, {"Disappearing Act", 40000, "Nine sparks, twice as fast, 3% of a float each, 300 at most."}}},
    {"Garden", {{"Barbed Cactus", 500, "Holes leak for 2 a second."}, {"Watered Cactus", 600, "Piles last three times longer and pop three more."}, {"Clingy Cactus", 2800, "3 damage, metal too. Holds on to small balloons for a second."}, {"Hungry Cactus", 10500, "10 damage, +60 to floats, and 40 a second after."}},
     {{"Instant Desert", 44000, "70 damage, each pile pops 150."}, {"Vending Error", 40000, "Nine piles at a time, 14 damage, metal too."}, {"Very Hungry Cactus", 40000, "50 damage, +400 to floats, and 200 a second after."}}},
    {"Goals", {{"Think Big", 400, "Towers in range do 1 more damage to floats."}, {"Follow Through", 800, "Their shots go through 30% more."}, {"Think Bigger", 3400, "5 more damage to floats."}, {"Aim Higher", 9800, "12 more to floats, and through 60% more."}},
     {{"Unlimited Potential", 48000, "Towers fire twice as fast and do 8 more damage."}, {"Global Webinar", 30000, "Covers the whole map. Towers reach 25% farther."}, {"Biggest Possible Goal", 45000, "40 more to floats, 3 more to all, through twice as many."}}},
    {"Coupons", {{"Buy-Back", 350, "Everything you sell pays back 80% instead of 70%."}, {"Bulk Discount", 900, "Everything on the map costs 5% less. $60 more a round."}, {"Coupon Book", 3600, "10% less, and $300 more a round."}, {"Family Discount", 12000, "16% less, and $1,200 more a round."}},
     {{"Too Big to Fail", 45000, "$8,000 a round."}, {"Pension Fund", 40000, "40% interest up to $8,000, and 25 lives a round."}, {"Everyone Owes the Pig", 45000, "25% less, and $5,000 more a round."}}},
    {"Coffee", {{"Second Coffee", 1200, "The longer he fires, the faster he gets. Up to 30%."}, {"Third Coffee", 2000, "Up to 60%, and one more damage."}, {"Sixth Coffee", 8500, "Up to two and a half times as fast. 3 damage, metal too."}, {"The Whole Pot", 26000, "Up to three times as fast, 12 damage through 5."}},
     {{"Top Floor", 95000, "70 damage through 15."}, {"Hostile Takeover", 80000, "Slams do 2,500, every second and a half."}, {"Has Not Slept", 90000, "Up to four times as fast, 50 damage."}}},
    {"", {}, {}},
    {"Chatter", {{"Glass Eye", 200, "X-ray."}, {"Loud Chatter", 380, "Bitten balloons run at half speed for 2 seconds."}, {"Awful Chatter", 1800, "4 damage, and throws small balloons back."}, {"Unbearable Chatter", 6400, "15 damage, metal too, bites ten more. Floats are thrown back."}},
     {{"Dentist Convention", 32000, "Twelve sets, 45 damage, twice as often."}, {"Grandpa's Real Teeth", 36000, "120 damage, +1,400 to floats."}, {"The Drill", 31000, "Four sets, 60 damage. Small balloons freeze in fear."}}},
    {"Follow-Up", {{"On Hold", 200, "Letters slow what they touch to half."}, {"Passive Aggression", 400, "And it takes 2 more damage from every hit."}, {"Legal Fees", 2200, "4 damage, and each touch takes half a percent of a float's health, 50 at most."}, {"Class Action", 7600, "Ten letters, 1% of a float each, 100 at most. 5 more damage from every hit."}},
     {{"Inbox Full", 36000, "Thirty letters, 30 damage."}, {"Cease and Desist", 38000, "150 damage, +600 to floats."}, {"The Settlement", 36000, "Eighteen letters, 2% of a float each, 300 at most. 15 more damage from every hit."}}},
    {"Claws", {{"Second Claw", 260, "Two claws at once."}, {"Quick Winch", 420, "Grabs 30% faster."}, {"Five Claws", 2000, "Five claws, 5 damage."}, {"Nine Claws", 6600, "Nine claws, 15 damage, and small balloons stay stunned for a second."}},
     {{"Insert Coin", 30000, "Small ones start over. Floats go very far, bosses too."}, {"Car Compactor", 34000, "700 damage, +2,500 to floats."}, {"Sixteen Claws", 32000, "Sixteen claws, 60 damage."}}},
    {"Tickets", {{"Speed Bump", 220, "Whatever it held walks off at half speed for 2 seconds."}, {"Parking Ticket", 400, "While held, they take 2 more damage from every hit."}, {"Slam", 1900, "10 damage and throws small ones back, when it drops and when it breaks."}, {"Tow Truck", 6600, "Slams for 40, +150 to floats. Held ones take 4 more."}},
     {{"Lot Closed", 32000, "Five barriers, four times as strong."}, {"Everything Shredder", 34000, "180 damage, +900 to floats."}, {"No Exit", 32000, "Slams for 250, +1,500 to floats, twice as often. Held ones take 12 more."}}},
    {"Paperwork", {{"Red Flag", 220, "What it stares at takes 1 more damage from every hit."}, {"Frozen Account", 400, "And moves 30% slower."}, {"Domino Effect", 2000, "When one pops for good, all around it take 15 damage."}, {"Bigger Dominoes", 7000, "60 damage, and farther around. 4 more from every hit."}},
     {{"It Knows", 36000, "60 damage, +80 to floats, up to ten times as much."}, {"Everyone Is Audited", 34000, "Stares at thirty at once, 25 damage."}, {"Tax Season", 33000, "400 damage to all around. 15 more from every hit."}}},
    {"Wake-Up Call", {{"Wide Awake", 420, "Towers close to it can't be stunned, put on hold or bored."}, {"Back to Work", 700, "After every ding they fire 30% faster for 2 seconds."}, {"Lunch Is Over", 3000, "40% faster, for 3 seconds. +30 reach."}, {"Mandatory Fun", 9800, "50% faster, for 4.5 seconds. +20 reach."}},
     {{"Evacuation", 46000, "90 damage, +900 to floats, every 5 seconds."}, {"Nobody at the Desk", 42000, "10 more from every hit, and small ones stand still for 1.5 seconds."}, {"No More Breaks", 44000, "Twice as fast, for 7 seconds. +30 reach."}}},
    {"Pool Rules", {{"Longer Neck", 260, "+45 range."}, {"Pool Light", 440, "X-ray. Small ones in reach slow down by 30%."}, {"Strong Current", 2400, "Half speed, and 3 damage a second to everything in reach."}, {"Stronger Current", 8800, "12 damage a second. Floats slow down too."}},
     {{"Entirely Stomach", 40000, "Twenty at once, and faster still."}, {"The Biggest Bite", 42000, "Bites for 3,500, and swallows floats below 30% health. Not bosses."}, {"The Deep End", 38000, "100 damage a second."}}},
};
static const Up& upDef(int type, int p, int tier) { return tier >= 4 ? X3[type].five[p] : p == 2 ? X3[type].up[tier] : TD[type].up[p][tier]; }
static const char* pathName(int type, int p) { return p == 2 ? X3[type].path : TD[type].path[p]; }
// Mergers: two of a kind, each with a different fifth upgrade, and one takes over all the others. One on the whole map, or two of different kinds after The Long Way Round.
struct HorrorDef { const char* name; int cost; const char* line; };
static const HorrorDef HR[T_COUNT] = {
    {"Interns, Incorporated", 70000, "It was only supposed to be for the summer."}, {"The Whole Lawn", 75000, "It waters itself now. With nails."}, {"The Return of Everything", 80000, "You threw it away. It's back."}, {"The Kitchen", 90000, "Nobody remembers installing it."},
    {"The Draft", 75000, "Somebody left something open."}, {"The Spill", 75000, "There is a sign. It's under the spill."}, {"The Night Shift", 85000, "It saw you come in. It saw you last week, too."}, {"The Duck", 85000, "There is just the one now."},
    {"The Last Mile", 95000, "It knows where you live. That is its job."}, {"The Real Wizard", 95000, "The rental place says they never owned one."}, {"The Garden", 90000, "It was watered once."}, {"The Seminar", 110000, "It has been nine hours. There are snacks."},
    {"The Pig Market", 120000, "It went up. Nobody can say what it is."}, {"The Board", 160000, "They have already decided."}, {"", 0, ""}, {"The Smile", 80000, "It's friendly. Look how friendly."}, {"The Legal Department", 85000, "It has read everything you ever signed."}, {"The Arcade", 80000, "It keeps whatever it can reach."},
    {"The Parking Garage", 82000, "You were on level four. Or was it five."}, {"The Eye in the Ceiling", 85000, "It's on. It has always been on."}, {"The Ding", 95000, "You can hear it at home now."}, {"No Lifeguard on Duty", 88000, "There used to be one."}};
// Legends: the last thing to buy. Any tower with a finished path can become one, but there is only ever one of each kind.
struct LegendDef { const char* name; int cost; const char* desc; };
static const LegendDef LG[T_COUNT] = {
    {"Paid Intern", 14000, "Four times the damage, longer reach, pops anything."}, {"Municipal Sprinkler", 16000, "Four times the damage and half again the range. Pops anything."},
    {"Clerk of the Month", 16000, "Four times the damage and a wider swing. Pops anything."}, {"Grandmother's Toaster", 18000, "Four times the damage, bigger blasts. Black balloons feel it too."},
    {"Central Air", 15000, "Half again the range, 20 more damage. What it chills takes 5 extra damage per hit, floats too."}, {"Secret Recipe", 16000, "200 damage a second or more, over 40 balloons at a time."},
    {"Head of Security", 20000, "Six times the damage. Pops anything."}, {"Unsinkable Duck", 18000, "Four times the damage, torpedoes too. Pops anything."},
    {"Air Mail", 22000, "Four times the damage, bombs and rockets too. Pops anything."}, {"Wizard, Purchased", 24000, "Around three times the damage. Nothing resists it."},
    {"Prize Cactus", 22000, "Four times the damage, piles twice as deep. Pops anything."}, {"Keynote Speaker", 20000, "Towers in range fire a third faster still and do 4 more damage."},
    {"Offshore Pig", 25000, "$5,000 more every round."}, {"The Owner", 45000, "Four times the damage. The slams do 1,600 if there are any."}, {"", 0, ""},
    {"Dentist's Choice", 18000, "Four times the damage, and the teeth run half again as far. Bite anything."}, {"Letter to the Editor", 20000, "Four times the damage, half again the range. Every complaint counts double."}, {"The Rigged One", 17000, "Four times the damage, and floats are dragged twice as far."},
    {"Reserved Parking", 18000, "Holds four times as much for four times the damage, and floats have to stop as well."}, {"Inspector General", 19000, "Four times the damage, and it never forgets: its anger stays when it moves on."}, {"The Front Desk", 22000, "Four times the damage, and nobody is ever sneaky again."}, {"Employee Pool Shark", 19000, "Four times the bite, twice as many at once, from half again as far."}};
// Heroes: one per game, chosen when the first one is placed and never changed after that. All of them are the tower T_HERO; which one
// is in Game::hero. Save files know them by these numbers, so new ones only go at the end. level: the troop level at which this one joins.
// The H_ names are older too: Coach Brenda, Grill Gary, Lampshade Phil, Coupon Carol, Demolition Doug, Nana Snooze.
enum { H_MARROW, H_CINDER, H_TALLOW, H_PENNY, H_AXE, H_NANA, NHERO };
struct HeroDef { const char* name; int cost, level; const char* job; const char* desc; const char* tip; const char* ab[2]; float cd[2]; const char* lv[11]; };
static const HeroDef HE[NHERO] = {
    {"Coach Brenda", 500, 2, "Good at everything", "Leads the troop with a dodgeball.", "Never wrong, never the best.", {"Big Whistle", "Pep Talk"}, {60, 70},
     {"", "Dodgeball.", "Throws faster.", "Big Whistle: hurts every balloon, stuns all but bosses (key 1).", "X-ray.", "2 damage, pops anything.",
      "Pep Talk: every tower 50% faster for 8 s (key 2).", "Throws two balls at once.", "5 damage.", "Three balls, and faster.", "14 damage. Abilities come back twice as fast."}},
    {"Grill Gary", 600, 6, "Burns crowds", "Throws burning coals that burst over a crowd.", "Fire does nothing to white balloons until level 5. Floats barely notice.", {"Grease Fire", "Hot Floor"}, {50, 60},
     {"", "Coals that burst over 8 balloons.", "Throws faster.", "Grease Fire: everything on the map burns for 5 s (key 1).", "X-ray.", "2 damage, pops white too.",
      "Hot Floor: the last stretch of the path burns for 8 s (key 2).", "Two coals at once.", "5 damage, wider bursts.", "Faster, and what it hits keeps burning.", "14 damage. Abilities come back twice as fast."}},
    {"Lampshade Phil", 650, 8, "Helps the others", "Is a lamp. Towers in the light fire faster, on top of any speaker.", "Barely fights. Put your best towers around him.", {"Safety Briefing", "Bright Idea"}, {60, 70},
     {"", "Towers in the light fire 10% faster.", "The light reaches farther.", "Safety Briefing: for 10 s all towers have X-ray and can't be stunned or bored (key 1).", "X-ray for all in the light.", "They do 1 more damage.",
      "Bright Idea: towers in the light fire twice as fast for 6 s (key 2).", "Wider light, 16% faster.", "Hot bulb: 4 damage, slows to half.", "2 more damage for all in the light.", "25% faster, 3 more damage. Abilities come back twice as fast."}},
    {"Coupon Carol", 700, 11, "Finds money", "Finds $50 in old coats after every round, and throws some of it.", "Poor in a fight. Hire her early or not at all.", {"Double Coupons", "Store Credit"}, {70, 90},
     {"", "$50 a round.", "$90 a round.", "Double Coupons: pops pay double for 8 s (key 1).", "X-ray.", "2 damage, pops anything.",
      "Store Credit: $12 at once for every round so far, once a round (key 2).", "$250 a round.", "Two coins, 5 damage.", "$500 a round.", "$1,000 a round, 12 damage. Abilities come back twice as fast."}},
    {"Demolition Doug", 650, 14, "Breaks big things", "Throws one heavy hammer at the strongest thing in reach.", "Slow. Crowds walk right past.", {"Falling Anvil", "Condemned"}, {45, 70},
     {"", "3 damage, +5 to floats.", "Throws farther.", "Falling Anvil: takes 15% of the strongest float's health, 2% of a boss (key 1).", "X-ray.", "5 damage, +18 to floats, metal too.",
      "Condemned: floats and bosses take half again the damage for 8 s (key 2).", "Two hammers.", "14 damage, +60 to floats.", "Finishes any float below 10% health, but not bosses.", "45 damage, +260 to floats. Abilities come back twice as fast."}},
    {"Nana Snooze", 600, 18, "Buys time", "With every tick of the clock, small balloons near her slip back.", "Hardly pops a thing. Needs others close by.", {"Snooze Button", "Do-Over"}, {60, 80},
     {"", "A tick every 2.6 s. No damage.", "Reaches farther.", "Snooze Button: all but bosses stand still for 5 s (key 1).", "X-ray.", "Slows to half for 2 s, 1 damage.",
      "Do-Over: throws everything on the map back (key 2).", "Twice as far back, and floats a little.", "4 damage. What it hits takes 2 more from every hit.", "Slows floats too, reaches farther.", "20 damage, 6 more from every hit. Abilities come back twice as fast."}}};

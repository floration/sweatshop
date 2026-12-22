#pragma once
#include "base.h"
// All the numbers: balloons, toys, upgrades, maps, rounds. The reasons are in DESIGN.md.

enum { DT_SHARP, DT_BLAST, DT_HEAT, DT_COLD, DT_ZAP };
static const char* DT_NAME[] = {"Sharp", "Blast", "Heat", "Cold", "Pops anything"};

// ---------------------------------------------------------------- balloons
enum { B_RED, B_BLUE, B_GREEN, B_YELLOW, B_PINK, B_CONFETTI, B_WATER, B_FOIL, B_TWISTY, B_PINATA, B_WHOOPEE, B_CASTLE, B_SCREAMER, B_FLOAT,
       B_BINGO, B_ZEPPELINA, B_INFLATO, B_HELIUM, B_COUNT };
enum { MOD_SNEAKY = 1, MOD_PATCH = 2, MOD_TAPED = 4 };
struct BalloonDef { const char* name; float hp, speed, r; int kid, kidN, kid2, kid2N; int immune; const char* note; };
static const BalloonDef BD[B_COUNT] = {
    {"Red", 1, 58, 15, -1, 0, -1, 0, 0, "The plain one. One poke."},
    {"Blue", 1, 74, 15.5f, B_RED, 1, -1, 0, 0, "White band. A red one is hiding inside."},
    {"Green", 1, 90, 16, B_BLUE, 1, -1, 0, 0, "Polka dots. Three pokes in all."},
    {"Yellow", 1, 142, 16.5f, B_GREEN, 1, -1, 0, 0, "Star print. In a hurry."},
    {"Pink", 1, 172, 17, B_YELLOW, 1, -1, 0, 0, "Heart shaped and very fast. Finds every gap."},
    {"Confetti", 1, 104, 16, B_PINK, 2, -1, 0, 1 << DT_BLAST, "Blasts just shuffle the paper inside. Two pinks come out."},
    {"Water balloon", 1, 104, 17, B_PINK, 2, -1, 0, 1 << DT_HEAT, "Puts out fire and heat. Two pinks come out."},
    {"Foil", 1, 72, 18, B_CONFETTI, 2, -1, 0, 1 << DT_SHARP | 1 << DT_COLD, "Sharp and cold things bounce off. Bring a bang or some magic."},
    {"Twisty", 1, 120, 20, B_CONFETTI, 2, B_WATER, 2, 0, "A balloon dog. Opens into two confetti and two water balloons."},
    {"Pinata", 10, 128, 21, B_TWISTY, 2, -1, 0, 0, "Takes ten hits, or one big one. Two Twisties inside."},
    {"Whoopee", 200, 58, 40, B_PINATA, 4, -1, 0, 0, "The smallest blimp: a cushion with four pinatas inside. Excuses itself loudly."},
    {"Bouncy Castle", 700, 26, 58, B_WHOOPEE, 4, -1, 0, 0, "Huge and slow. Four Whoopees inside."},
    {"Screamer", 220, 125, 30, B_PINATA, 4, -1, 0, 1 << DT_SHARP | 1 << DT_BLAST, "Fast, hard to see, and neither sharp things nor blasts work."},
    {"Parade Float", 4000, 19, 74, B_CASTLE, 4, -1, 0, 0, "The whole parade. Four Bouncy Castles inside."},
    {"Bingo the Clown", 85, 30, 46, B_YELLOW, 12, -1, 0, 0, "At every quarter of his health he honks and stuns the toys near him. Spread them out."},
    {"Madame Zeppelina", 550, 27, 60, B_PINATA, 3, -1, 0, 0, "Vanishes every few seconds and scatters sneaky balloons. Bring toys with sight."},
    {"Count Inflato", 3600, 25, 58, B_WHOOPEE, 4, -1, 0, 0, "Breathes in balloons near him to heal. Clear his escort first."},
    {"King Helium", 24000, 22, 70, B_CASTLE, 4, -1, 0, 0, "Changes skin at every quarter: rubber, foil, confetti, water. Mix your damage."},
};
static bool isBlimp(int t) { return t >= B_WHOOPEE; }
static bool isBoss(int t) { return t >= B_BINGO; }

// ---------------------------------------------------------------- toys
enum { T_ARMY, T_JACK, T_YOYO, T_CANNON, T_GLOBE, T_GLUE, T_TEDDY, T_DUCK, T_PLANE, T_BUNNY, T_BRICKS, T_BOOM, T_LEMON, T_REX, T_TIMMY, T_COUNT };
static bool facesYou(int t) { return t == T_ARMY || t == T_YOYO || t == T_TEDDY || t == T_DUCK || t == T_BUNNY || t == T_REX || t == T_TIMMY; }
struct Up { const char* name; int cost; const char* desc; };
struct TowerDef { const char* name; int cost; float r; char key; const char* desc; const char* tip; const char* path[2]; Up up[2][4]; };
static const TowerDef TD[T_COUNT] = {
    {"Army Guy", 200, 15, 'Q', "Shoots a dart that goes through two balloons.", "Cheap, and good in groups. Darts bounce off foil.", {"Aim", "Drill"},
     {{{"Long Barrel", 100, "+30 range, darts go through one more."}, {"Night Goggles", 180, "Sees sneaky balloons. One more damage."}, {"Big Needle", 750, "4 damage through 12 balloons."}, {"Knitting Needle", 3400, "14 damage through 40, foil too. Double damage to blimps."}},
      {{"Quick Hands", 110, "Shoots 30% faster."}, {"Double Barrel", 280, "Two darts at once."}, {"Platoon", 950, "Three darts, 35% faster again."}, {"Whole Bucket", 4200, "Five stronger darts. Army Guys in range shoot 20% faster."}}}},
    {"Jack-in-the-Box", 300, 16, 'W', "Springs open and throws tacks in eight directions.", "Put it on the inside of a bend, where the road wraps around it.", {"Spring", "Tacks"},
     {{{"Wound Tight", 200, "Springs 30% faster."}, {"Wound Tighter", 300, "20% faster again, +15 range."}, {"Hot Spring", 1200, "A ring of fire hits everything in range for 2. No use on water balloons."}, {"Inferno", 4600, "7 damage rings, twice as fast. Pops water too."}},
      {{"More Tacks", 170, "Twelve tacks. A fire ring gets 1 more damage instead."}, {"Even More Tacks", 280, "Sixteen tacks that go through two each. A fire ring gets 1 more damage."}, {"Paper Knives", 1100, "Blades: 2 damage through 6 balloons."}, {"The Whole Family", 4300, "24 blades, 5 damage, foil too."}}}},
    {"Yo-Yo", 350, 15, 'E', "Throws a yo-yo out and back. It hits on both trips.", "Line it up along a straight piece of road.", {"Disc", "Wrist"},
     {{{"Big Disc", 200, "Half again as wide, hits 10 more."}, {"Rubber Rim", 320, "Blunt: pops foil."}, {"Around the World", 1300, "Swings in a full circle without stopping. 3 damage."}, {"Solar System", 5000, "Three yo-yos circling at once. 7 damage."}},
      {{"Fast Wrist", 190, "Throws 30% faster."}, {"Both Hands", 420, "Two yo-yos."}, {"Razor String", 1400, "4 damage, 30% faster."}, {"World Champion", 5200, "Three yo-yos, 10 damage, double to blimps."}}}},
    {"Pop Cannon", 525, 17, 'R', "Fires a cherry bomb that pops everything near it.", "Pops foil. Confetti balloons don't care.", {"Boom", "Powder"},
     {{{"Bigger Boom", 300, "Blast 30% wider, hits 12 more."}, {"Tack Filling", 450, "Every blast throws eight tacks."}, {"Cluster", 1300, "Bursts into six small bombs. 2 damage."}, {"Grand Finale", 5600, "Fireworks: 5 damage, huge blasts, eight clusters."}},
      {{"Long Fuse", 180, "+35 range, flies faster."}, {"Ear Ringer", 420, "Stuns small balloons for half a second. Not blimps."}, {"Blimp Buster", 1300, "+18 damage to blimps, fires faster."}, {"Party Crasher", 6200, "+110 damage to blimps. Fires twice as fast."}}}},
    {"Snow Globe", 400, 17, 'A', "Shakes out snow that slows every balloon in range to half.", "Put it where your other toys are already shooting.", {"Shake", "Winter"},
     {{{"Shake Harder", 220, "Shakes 30% more often."}, {"Cold Snap", 380, "Freezes small balloons solid for a moment, 1 damage."}, {"Ice Shards", 1500, "4 damage per shake."}, {"Blizzard", 5200, "14 damage, half again the range."}},
      {{"Bigger Globe", 200, "+25 range."}, {"Deep Winter", 340, "Slows to a third, for longer."}, {"Permafrost", 1300, "The cold never stops, and slows blimps properly."}, {"Snow Day", 4700, "Much wider, and balloons crawl at a fifth of their speed."}}}},
    {"Glue Stick", 250, 14, 'S', "Glues one balloon at a time to half speed.", "The glue lasts through several layers. Needs a friend that pops.", {"Itch", "Mess"},
     {{{"Stickier", 140, "Slower and much longer."}, {"Itchy Glue", 380, "Glued balloons lose a layer every second."}, {"Super Itch", 1500, "8 damage a second."}, {"The Dissolver", 5400, "50 damage a second, and it splashes."}},
      {{"Splatter", 240, "The glue splashes over six balloons."}, {"Squeeze Bottle", 320, "Squirts 40% faster."}, {"Glue Hose", 1400, "Three times faster, and blimps slow down properly."}, {"Glue Everything", 4600, "Bigger splats, more range. Glued balloons take 4 extra damage per hit."}}}},
    {"Telescope Teddy", 375, 16, 'D', "Hits one balloon anywhere on the map for 2 damage.", "No range limit. Set him to Strong for blimps, or he drowns in swarms.", {"Peas", "Paws"},
     {{{"Hard Peas", 260, "4 damage."}, {"Frozen Peas", 450, "8 damage, foil too."}, {"Dead Eye", 2100, "24 damage."}, {"Bear Necessity", 7800, "120 damage, and blimps stop for a moment."}},
      {{"Night Light", 220, "Sees sneaky balloons."}, {"Fast Paws", 350, "Shoots 35% faster."}, {"Honey Money", 1700, "Shoots 40% faster and finds $150 every round."}, {"Full Auto Fluff", 5200, "Three times faster."}}}},
    {"Rubber Duck", 400, 17, 'F', "Water only. Two seeking pellets, long range.", "The best toy for its price, wherever there is water. Only torpedoes pop foil.", {"Torpedo", "Guns"},
     {{{"Loud Quack", 140, "+35 range, pellets go through two more."}, {"Periscope", 240, "Sees sneaky balloons. One more damage."}, {"Torpedoes", 1300, "Adds a torpedo: blast damage, +15 to blimps."}, {"Admiral Quack", 5800, "Four torpedoes, +50 each to blimps."}},
      {{"Quick Quack", 200, "Fires 30% faster."}, {"Wing Guns", 450, "Four pellets."}, {"Broadside", 1700, "Six pellets, 2 damage each."}, {"Duck Armada", 5000, "Ten pellets, 4 damage, faster."}}}},
    {"Paper Plane", 700, 17, 'Z', "Circles over the map and drops eight pins at a time.", "Ignores range, so you can park it anywhere. Hits thinly.", {"Pins", "Bombs"},
     {{{"More Pins", 280, "Twelve pins."}, {"Spy Plane", 250, "Sees sneaky balloons. Pins go further through."}, {"Pin Storm", 1600, "Sixteen pins, 2 damage, 40% faster."}, {"Origami Ace", 8000, "24 pins, 6 damage, foil too."}},
      {{"Water Bomb", 450, "Drops a cherry bomb every 1.6 seconds."}, {"Bigger Bombs", 600, "Wider, 3 damage."}, {"Blimp Hunter", 2300, "Rockets chase blimps, 40 damage each."}, {"Red Baron", 8800, "Four rockets at a time, 90 damage each."}}}},
    {"Magic Bunny", 450, 15, 'X', "Throws a magic bolt that seeks and pops anything.", "The bolts have no weakness, but you pay for it. Fire does have one: water balloons.", {"Fire", "Storm"},
     {{{"Fireball", 300, "Adds a fireball with a small blast."}, {"Wall of Fire", 850, "Sets the road on fire. Heat, so not water balloons."}, {"Dragon Hat", 3200, "Breathes fire instead: fast, 2 damage, through 5. No use on water balloons."}, {"Phoenix Trick", 11000, "8 damage flames, twice as fast, bigger fire walls."}},
      {{"Strong Magic", 230, "Bolts and flames go through four more."}, {"Third Eye", 280, "Sees sneaky balloons, +15 range."}, {"Storm Hat", 1700, "Lightning that jumps between 12 balloons for 2."}, {"Grand Illusion", 8200, "30 jumps, 12 damage, and sends small balloons backward."}}}},
    {"Brick Box", 900, 17, 'C', "Drops toy bricks on the road. Each pile pops six.", "Piles wait for the next balloon, so it charges up between rushes. Trips sneaky ones too.", {"Piles", "Speed"},
     {{{"Bigger Piles", 550, "Each pile pops six more."}, {"Metal Bricks", 450, "Foil too."}, {"Spiked Bricks", 2300, "4 damage, pops 20."}, {"Do Not Step", 11000, "15 damage, pops 60, lasts much longer."}},
      {{"Quick Drop", 450, "Drops 30% faster."}, {"Quicker Drop", 750, "35% faster again."}, {"Brick Storm", 2900, "Three piles at a time."}, {"Carpet of Pain", 9000, "Five piles, 3 damage, much faster."}}}},
    {"Boombox", 900, 18, 'V', "Toys in range fire 10% faster and reach 10% further.", "Does nothing by itself. Two boomboxes don't stack, the best one counts.", {"Volume", "Party"},
     {{{"Louder", 350, "+30 range for the music."}, {"Fast Forward", 900, "Toys fire 20% faster."}, {"Bass Drop", 3200, "Every hit does 1 more damage. Glue doesn't hit, so it gets nothing."}, {"Party Anthem", 9500, "35% faster and 3 more damage."}},
      {{"Disco Ball", 450, "Toys in range see sneaky balloons."}, {"Coupon Jingle", 650, "Toys and upgrades in range cost 12% less."}, {"Backstage Pass", 2600, "Toys in range pop anything."}, {"World Tour", 7000, "Covers most of the map."}}}},
    {"Lemonade Stand", 800, 18, 'G', "Earns $80 at the end of every round.", "Pays for itself in ten rounds. Buy it early or not at all.", {"Business", "Bakery"},
     {{{"Bigger Cups", 400, "$130 a round."}, {"Secret Recipe", 850, "$250 a round."}, {"Franchise", 3200, "$700 a round."}, {"Lemon Empire", 13000, "$2,400 a round."}},
      {{"Tip Jar", 300, "4% interest on your cash each round, up to $100. Only your best jar counts."}, {"Fresh Baking", 500, "Bakes 2 bites back every round."}, {"Piggy Bank", 2400, "10% interest, up to $600."}, {"Second Cake", 6500, "25% interest up to $1,600, and 10 bites a round."}}}},
    {"Wind-Up Rex", 2500, 22, 'B', "Fires thirteen darts a second.", "The big one. Save up for him, then upgrade him.", {"Robot", "Dinosaur"},
     {{{"Laser Eyes", 2200, "Lasers: pop anything, through 2."}, {"Plasma", 3200, "2 damage through 3."}, {"Robo Rex", 9500, "Two beams, 4 damage."}, {"Extinction", 30000, "15 damage through 8."}},
      {{"Long Neck", 800, "+40 range."}, {"Dino Vision", 1100, "Sees sneaky balloons, 20% faster."}, {"Stomp", 5200, "Stomps every 2.5 seconds: stuns and does 30 to all in range, sneaky ones too."}, {"Mega Stomp", 19000, "400 damage stomps that knock blimps back."}}}},
    {"Timmy", 500, 16, 'T', "The birthday boy and his slingshot. You only get one.", "Levels up by himself every few rounds. Tantrum and Sugar Rush are his abilities.", {"", ""},
     {{{"", 0, ""}, {"", 0, ""}, {"", 0, ""}, {"", 0, ""}}, {{"", 0, ""}, {"", 0, ""}, {"", 0, ""}, {"", 0, ""}}}},
};
static const char* TIMMY_LV[] = {"", "Slingshot.", "Shoots faster.", "Tantrum: stuns everything but bosses (key 1).", "Sees sneaky balloons.", "2 damage, pops anything.",
                                 "Sugar Rush: every toy 50% faster for 8 s (key 2).", "Two marbles.", "5 damage.", "Three marbles, faster.", "14 damage. Abilities come back twice as fast."};

// ---------------------------------------------------------------- maps: 1000 x 720 play area, sidebar on the right
struct Blob { int kind; float x, y, a, b; };  // kind 0 circle a, 1 box a x b
struct MapDef {
    const char* name; const char* grade; const char* idea; int nPath; bool smooth;
    std::vector<float> path[2]; std::vector<Blob> water, land, solid; float cakeX, cakeY; float tun0, tun1; int tune; float bpm; int key; int lead;
};
static const MapDef MD[] = {
    {"Play Rug", "Beginner", "A long road with pockets everywhere. Learn here.", 1, false,
     {{-40, 130, 290, 130, 290, 330, 125, 330, 125, 570, 470, 570, 470, 230, 660, 230, 660, 500, 850, 500, 850, 190}, {}},
     {{0, 210, 230, 46, 0}, {0, 565, 375, 44, 0}}, {}, {{1, 380, 65, 34, 26}, {1, 760, 90, 40, 28}, {1, 755, 610, 34, 26}, {0, 930, 610, 30, 0}, {0, 60, 480, 24, 0}}, 850, 130, 0, 0, 0, 116, 0, 0},
    {"Train Table", "Gentle", "The track crosses itself. Shooting in the tunnel is no use.", 1, true,
     {{-40, 610, 150, 625, 320, 570, 430, 460, 520, 350, 620, 230, 740, 130, 870, 160, 930, 300, 910, 450, 800, 560, 660, 540, 580, 430, 500, 320, 400, 190, 260, 110, 130, 160, 90, 300, 150, 395, 240, 385, 280, 335}, {}},
     {{0, 760, 340, 62, 0}}, {}, {{1, 640, 665, 60, 26}, {1, 560, 70, 46, 30}, {0, 950, 640, 32, 0}, {0, 360, 680, 22, 0}, {0, 60, 480, 26, 0}}, 280, 300, 0.36f, 0.46f, 1, 126, 3, 2},
    {"Backyard", "Medium", "One long bend around the kiddie pool. Ducks love it.", 1, true,
     {{-40, 230, 90, 210, 210, 130, 380, 90, 560, 85, 740, 95, 870, 180, 900, 320, 820, 430, 800, 540, 690, 620, 520, 625, 350, 600, 230, 510, 130, 460}, {}},
     {{0, 500, 330, 118, 0}, {0, 600, 350, 112, 0}, {0, 410, 330, 90, 0}}, {}, {{0, 60, 70, 56, 0}, {0, 940, 610, 60, 0}, {1, 90, 640, 60, 34}, {0, 945, 60, 36, 0}}, 110, 420, 0, 0, 2, 104, -2, 1},
    {"Kitchen Counter", "Tricky", "Two short doors that merge. Hold the merge, or split up.", 2, true,
     {{180, -40, 190, 90, 260, 200, 400, 270, 500, 350, 520, 460, 620, 560, 760, 570, 896, 482}, {860, -40, 840, 90, 750, 180, 600, 240, 500, 350, 520, 460, 620, 560, 760, 570, 896, 482}},
     {{1, 250, 505, 185, 88}}, {}, {{0, 430, 90, 54, 0}, {0, 630, 80, 40, 0}, {1, 930, 260, 40, 70}, {1, 400, 665, 60, 30}, {0, 60, 200, 34, 0}}, 900, 445, 0, 0, 0, 132, 5, 2},
    {"Bathtub", "Expert", "A long spiral and hardly any dry land. Pick spots with care.", 1, true,
     {{-40, 130, 200, 120, 500, 110, 790, 120, 900, 210, 915, 360, 890, 520, 780, 610, 500, 620, 220, 610, 105, 510, 105, 340, 200, 250, 450, 230, 690, 250, 765, 350, 720, 465, 610, 510, 510, 465}, {}},
     {{2, 500, 360, 470, 330}}, {{1, 330, 420, 118, 62}, {0, 850, 60, 44, 0}, {1, 150, 45, 90, 24}, {1, 500, 685, 150, 26}, {0, 595, 335, 62, 0}}, {{0, 940, 675, 30, 0}}, 480, 440, 0, 0, 1, 96, 5, 1},
    {"Attic", "Expert", "Two lanes, two ends of the room, one cake.", 2, true,
     {{-40, 120, 150, 110, 300, 140, 350, 260, 250, 350, 150, 440, 190, 580, 340, 620, 460, 560, 495, 396}, {1040, 600, 850, 610, 700, 580, 650, 460, 750, 370, 850, 280, 810, 140, 660, 100, 540, 160, 505, 324}},
     {}, {}, {{1, 120, 280, 52, 40}, {1, 880, 440, 52, 40}, {1, 440, 60, 60, 32}, {1, 560, 665, 60, 30}, {0, 70, 640, 40, 0}, {0, 940, 70, 40, 0}, {0, 385, 420, 26, 0}, {0, 615, 300, 26, 0}}, 500, 360, 0, 0, 2, 110, -4, 2},
};
static const int NMAPS = 6;
struct DiffDef { const char* name; int rounds, lives; float cost, speed, hp, bossHp; const char* note; };
static const DiffDef DD[3] = {
    {"Easy", 30, 150, 0.88f, 0.95f, 1, 0.75f, "30 rounds, 2 bosses"}, {"Normal", 45, 100, 1.0f, 1.0f, 1, 1, "45 rounds, 3 bosses"}, {"Hard", 60, 60, 1.08f, 1.08f, 1, 1.0f, "60 rounds, 4 bosses"}};

// ---------------------------------------------------------------- rounds
// token: [+][type][mods]count/seconds between. '+' starts together with the group before it instead of after it.
// types r b g y p, Confetti Water Foil Twisty pinata(k), W whoopee C castle S screamer P float, 1-4 bosses. mods: ? sneaky, ~ patched, # taped
struct RoundDef { const char* s; const char* hint; };
static const RoundDef RD[60] = {
    {"r14/.9", "Balloons. So it begins."}, {"r26/.55", 0}, {"r14/.6 b6/.8", "Blue ones have a red one inside."}, {"r16/.5 +b12/.9", 0}, {"b26/.5", 0},
    {"g5/1 b20/.55", "Green next: three layers."}, {"g14/.65 +b14/.9", 0}, {"r36/.2 g16/.55", "A rush, then something tougher."}, {"g30/.5", 0}, {"b70/.2", "Lots of blue ones, close together."},
    {"y6/1 g20/.5", "Yellow ones are fast."}, {"y14/.7 +g14/.8", 0}, {"g?5/1.2 y12/.6 g25/.4", "Sneaky balloons are coming. You need a toy with sight."}, {"y26/.45 p4/1", "Pink ones are faster still."}, {"1 +g24/.9", "Bingo the Clown! Don't put every toy in one spot."},
    {"c4/1.2 y22/.5", "Confetti: blasts don't work."}, {"y~12/.7 g~16/.5", "Patched balloons grow back. Finish them off."}, {"f3/1.8 p14/.6", "Foil: sharp things bounce off."}, {"w6/1 p18/.45", "Water balloons laugh at fire."}, {"c9/.8 +w9/.8", 0},
    {"p46/.28", "All pink. Mind the gaps."}, {"g?22/.5 p?6/.8", "More sneaky ones."}, {"f12/.8 c8/.7", 0}, {"t3/2 w12/.6", "A balloon dog. Four surprises inside."}, {"p~28/.35 c~9/.6", 0},
    {"t9/1 f9/.8", 0}, {"r60/.06 b60/.06 g60/.06 y50/.07 p40/.08", "Every color at once."}, {"k2/3 t9/1", "Pinatas take ten hits."}, {"c?16/.5 w?16/.5", "Sneaky, and mixed."}, {"2 +y?16/1.2", "Madame Zeppelina! She vanishes. Bring sight."},
    {"k7/1.4 t9/.8", 0}, {"f#13/.6 w26/.35", "Taped foil takes two hits."}, {"W1 k4/1.2", "First blimp: a Whoopee. 200 hits."}, {"t~18/.6", 0}, {"p90/.1 k7/1", 0},
    {"W2/4 f22/.4", 0}, {"k?7/1 t?10/.7", "Sneaky pinatas."}, {"k18/.8", 0}, {"W3/3 +t22/.7", 0}, {"C1", "A Bouncy Castle, with four Whoopees inside."},
    {"k#11/.9 +c44/.3", 0}, {"W5/2", 0}, {"t55/.25", 0}, {"S2/3 k14/.7", "Screamers: fast, sneaky, and sharp or blast won't help."}, {"3 +k12/2.5", "Count Inflato! He eats his escort to heal."},
    {"W5/1.5 k22/.5", 0}, {"C2/6", 0}, {"S6/1.5", "Six Screamers."}, {"k~45/.35", 0}, {"C2/5 +W6/2", 0},
    {"W#9/1.2", 0}, {"k#45/.3", 0}, {"C4/4", 0}, {"S10/1 +t60/.2", 0}, {"P1", "The Parade Float. Everything is inside."},
    {"W18/.7", 0}, {"C#4/3 +S8/1.5", 0}, {"P1 +C4/5", 0}, {"k#70/.15 +W12/1.2", 0}, {"4 +W8/5", "King Helium. He changes skin, so mix your damage."},
};
struct Spawn { float t; uint8_t type, mods; };
static int typeOf(char c) {
    static const char* L = "rbgypcwftkWCSP1234"; const char* p = strchr(L, c); return p && c ? (int)(p - L) : -1;
}
static std::vector<Spawn> buildRound(int n) {  // n from 1
    std::string s; std::vector<Spawn> out;
    if (n <= 60) s = RD[n - 1].s;
    else {  // after round 60 the parade never ends: a growing budget spent on blimps, with a boss every 15
        int k = n - 60; Rng r; r.s = n * 7919u + 13; r.u(); r.u();
        s = fmt("k#%d/.12 +W#%d/.9 +C%s%d/3", 40 + k * 8, 6 + k * 2, k > 5 ? "#" : "", 2 + k / 2);
        if (k % 2) s += fmt(" +S%d/.8", 8 + k * 2);
        if (k % 3 == 0 || k > 12) s += fmt(" +P%d/8", 1 + k / 5);
        if (n % 15 == 0) s += fmt(" +%d", 1 + (n / 15) % 4);
    }
    float t = 0, start = 0; const char* p = s.c_str();
    while (*p) {
        while (*p == ' ') p++;
        if (!*p) break;
        bool par = *p == '+'; if (par) p++;
        int ty = typeOf(*p++), md = 0; if (ty < 0) break;
        while (*p == '?' || *p == '~' || *p == '#') { md |= *p == '?' ? MOD_SNEAKY : *p == '~' ? MOD_PATCH : MOD_TAPED; p++; }
        int cnt = 1; float gap = 1; if (*p >= '0' && *p <= '9') cnt = strtol(p, (char**)&p, 10);
        if (*p == '/') { p++; gap = strtof(p, (char**)&p); }
        if (!par) start = t;
        if (ty == B_SCREAMER) md |= MOD_SNEAKY;
        for (int i = 0; i < cnt; i++) out.push_back({start + i * gap, (uint8_t)ty, (uint8_t)md});
        t = tmax(t, start + cnt * gap + 0.6f);
    }
    std::stable_sort(out.begin(), out.end(), [](const Spawn& a, const Spawn& b) { return a.t < b.t; });
    return out;
}

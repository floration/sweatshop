#pragma once
#include "cast.h"
// The rest of the numbers: maps, rounds, missions, progress, house rules. Who is in the game stands in cast.h. The reasons are in DESIGN.md.

// ---------------------------------------------------------------- maps: 1000 x 720 play area, sidebar on the right
struct Blob { int kind; float x, y, a, b; };  // kind 0 circle a, 1 box a x b, 2 box with round corners
struct MapDef {
    const char* name; const char* grade; const char* idea; int nPath; bool smooth;
    std::vector<float> path[2]; std::vector<Blob> water, land, solid; float baseX, baseY; float tun0, tun1; int tune; float bpm; int key; int lead; float tun2 = 0, tun3 = 0;  // up to two tunnels, as parts of the road
};
static bool inTun(const MapDef& m, float s, float L) { return (m.tun1 > 0 && s > m.tun0 * L && s < m.tun1 * L) || (m.tun3 > 0 && s > m.tun2 * L && s < m.tun3 * L); }
static const MapDef MD[] = {
    {"Front Lawn", "Beginner", "A long path with pockets everywhere. Learn here.", 1, false,
     {{-40, 130, 290, 130, 290, 330, 125, 330, 125, 570, 470, 570, 470, 230, 660, 230, 660, 500, 850, 500, 850, 190}, {}},
     {{0, 210, 230, 46, 0}, {0, 565, 375, 44, 0}}, {}, {{1, 380, 65, 34, 26}, {1, 760, 90, 40, 28}, {1, 755, 610, 34, 26}, {0, 930, 610, 30, 0}, {0, 60, 480, 24, 0}}, 850, 130, 0, 0, 0, 84, 0, 0},
    {"Ketchup Canyon", "Gentle", "The path crosses itself. Shooting into the tunnel is no use.", 1, true,
     {{-40, 610, 150, 625, 320, 570, 430, 460, 520, 350, 620, 230, 740, 130, 870, 160, 930, 300, 910, 450, 800, 560, 660, 540, 580, 430, 500, 320, 400, 190, 260, 110, 130, 160, 90, 300, 150, 395, 240, 385, 280, 335}, {}},
     {{0, 760, 340, 62, 0}}, {}, {{1, 640, 665, 60, 26}, {1, 560, 70, 46, 30}, {0, 950, 640, 32, 0}, {0, 360, 680, 22, 0}, {0, 60, 480, 26, 0}}, 280, 300, 0.36f, 0.46f, 1, 96, 3, 2},
    {"Hotel Pool", "Medium", "One long bend around the pool. The Armed Duck loves it.", 1, true,
     {{-40, 230, 90, 210, 210, 130, 380, 90, 560, 85, 740, 95, 870, 180, 900, 320, 820, 430, 800, 540, 690, 620, 520, 625, 350, 600, 230, 510, 130, 460}, {}},
     {{0, 500, 330, 118, 0}, {0, 600, 350, 112, 0}, {0, 410, 330, 90, 0}}, {}, {{0, 60, 70, 56, 0}, {0, 940, 610, 60, 0}, {1, 90, 640, 60, 34}, {0, 945, 60, 36, 0}}, 110, 420, 0, 0, 2, 92, -2, 1},
    {"Walk-In Freezer", "Tricky", "Two short trails that merge. Hold the merge, or split up.", 2, true,
     {{180, -40, 190, 90, 260, 200, 400, 270, 500, 350, 520, 460, 620, 560, 760, 570, 896, 482}, {860, -40, 840, 90, 750, 180, 600, 240, 500, 350, 520, 460, 620, 560, 760, 570, 896, 482}},
     {{1, 250, 505, 185, 88}}, {}, {{0, 430, 90, 54, 0}, {0, 630, 80, 40, 0}, {1, 930, 260, 40, 70}, {1, 400, 665, 60, 30}, {0, 60, 200, 34, 0}}, 900, 445, 0, 0, 0, 74, 5, 1},
    {"Flooded Basement", "Expert", "A long spiral and hardly any dry floor. Pick spots with care.", 1, true,
     {{-40, 130, 200, 120, 500, 110, 790, 120, 900, 210, 915, 360, 890, 520, 780, 610, 500, 620, 220, 610, 105, 510, 105, 340, 200, 250, 450, 230, 690, 250, 765, 350, 720, 465, 610, 510, 510, 465}, {}},
     {{2, 500, 360, 470, 330}}, {{1, 330, 420, 118, 62}, {0, 850, 60, 44, 0}, {1, 150, 45, 90, 24}, {1, 500, 685, 150, 26}, {0, 595, 335, 62, 0}}, {{0, 940, 675, 30, 0}}, 480, 440, 0, 0, 1, 78, -2, 1},
    {"Boiler Room", "Expert", "Two paths from two sides, one break room in the middle.", 2, true,
     {{-40, 120, 150, 110, 300, 140, 350, 260, 250, 350, 150, 440, 190, 580, 340, 620, 460, 560, 495, 396}, {1040, 600, 850, 610, 700, 580, 650, 460, 750, 370, 850, 280, 810, 140, 660, 100, 540, 160, 505, 324}},
     {}, {}, {{1, 120, 280, 52, 40}, {1, 880, 440, 52, 40}, {1, 440, 60, 60, 32}, {1, 560, 665, 60, 30}, {0, 70, 640, 40, 0}, {0, 940, 70, 40, 0}, {0, 385, 420, 26, 0}, {0, 615, 300, 26, 0}}, 500, 360, 0, 0, 2, 132, -4, 2},
    // the second page. New maps only ever go at the end: saves and records know them by number.
    {"Billboard Hill", "Gentle", "Long switchbacks up a hill. One good spot covers two rows.", 1, false,
     {{-40, 650, 850, 610, 850, 490, 150, 450, 150, 320, 800, 290, 800, 165, 520, 150}, {}},
     {{0, 915, 95, 48, 0}}, {}, {{1, 250, 110, 40, 44}, {0, 600, 384, 24, 0}, {0, 60, 220, 28, 0}, {1, 950, 660, 28, 26}, {0, 330, 555, 20, 0}}, 460, 148, 0, 0, 0, 78, 2, 2},
    {"Decaf Swamp", "Medium", "Ponds in every bend. Ducks fit nearly anywhere, the rest must squeeze in.", 1, true,
     {{-40, 360, 120, 340, 220, 220, 360, 150, 500, 210, 540, 340, 460, 460, 330, 540, 420, 640, 600, 640, 720, 560, 740, 420, 700, 280, 780, 160, 895, 165, 918, 240}, {}},
     {{0, 365, 330, 86, 0}, {0, 622, 470, 62, 0}, {0, 175, 540, 88, 0}, {0, 625, 105, 68, 0}, {0, 875, 550, 74, 0}, {0, 95, 120, 62, 0}}, {}, {{0, 250, 685, 24, 0}, {0, 945, 60, 32, 0}, {0, 945, 685, 26, 0}, {0, 610, 285, 20, 0}}, 925, 300, 0, 0, 2, 84, -5, 1},
    {"The Cul-de-Sac", "Medium", "Narrow streets. The houses already took the best corners.", 1, false,
     {{-40, 110, 390, 110, 390, 270, 120, 270, 120, 600, 360, 600, 360, 430, 620, 430, 620, 130, 870, 130, 870, 600, 640, 600}, {}},
     {}, {}, {{1, 240, 500, 48, 46}, {1, 500, 245, 46, 62}, {1, 745, 420, 54, 78}, {1, 745, 225, 44, 34}, {1, 200, 190, 74, 28}, {1, 470, 545, 42, 42}, {1, 955, 400, 28, 76}, {1, 38, 440, 24, 66}, {1, 505, 45, 60, 26}, {1, 800, 685, 80, 22}}, 580, 600, 0, 0, 1, 88, 1, 0},
    {"Tube Man Crossing", "Tricky", "Two roads that cross twice. Fight over the crossings.", 2, true,
     {{-40, 120, 130, 130, 250, 220, 330, 360, 420, 500, 560, 580, 690, 500, 750, 360, 810, 230, 895, 215, 925, 300}, {-40, 600, 130, 590, 250, 500, 330, 360, 420, 220, 560, 140, 690, 220, 750, 360, 810, 490, 895, 505, 925, 420}},
     {{0, 185, 360, 60, 0}}, {}, {{0, 545, 360, 40, 0}, {0, 945, 85, 38, 0}, {0, 945, 640, 38, 0}, {0, 420, 680, 26, 0}, {0, 400, 50, 26, 0}}, 930, 360, 0, 0, 0, 90, -3, 2},
    {"Gumball Mine", "Expert", "Two long tunnels. Hit them hard while they are out in the open.", 1, true,
     {{-40, 600, 140, 605, 300, 590, 415, 490, 395, 355, 265, 270, 155, 180, 260, 90, 450, 110, 580, 220, 640, 380, 690, 540, 800, 620, 900, 520, 880, 380, 795, 290, 822, 180}, {}},
     {{0, 130, 420, 82, 0}}, {}, {{0, 535, 385, 28, 0}, {1, 560, 645, 56, 30}, {0, 720, 95, 40, 0}, {0, 950, 655, 30, 0}, {0, 50, 60, 36, 0}, {0, 785, 455, 24, 0}}, 845, 112, 0.21f, 0.40f, 1, 74, -4, 0, 0.55f, 0.76f},
    {"Garbage Chute", "Tricky", "Somebody moved the break room down here. It is a very short way down.", 1, true,
     {{500, -40, 505, 90, 440, 200, 425, 320, 510, 430, 580, 530, 520, 632}, {}},
     {{0, 235, 440, 84, 0}, {0, 770, 330, 88, 0}}, {}, {{0, 540, 270, 36, 0}, {0, 320, 220, 34, 0}, {0, 455, 520, 30, 0}, {1, 34, 150, 52, 15}, {1, 34, 320, 52, 15}, {1, 34, 620, 52, 15}, {1, 966, 120, 52, 15}, {1, 966, 470, 52, 15}, {1, 966, 630, 52, 15}}, 470, 660, 0, 0, 2, 104, -6, 2},
    // the third page
    {"The Waiting Line", "Beginner", "The longest road there is, seven rows of it. Take a number.", 1, false,
     {{80, -40, 80, 630, 210, 630, 210, 90, 340, 90, 340, 470, 470, 470, 470, 90, 600, 90, 600, 630, 730, 630, 730, 90, 860, 90, 860, 540}, {}},
     {{0, 405, 612, 48, 0}}, {}, {{1, 145, 330, 16, 80}, {0, 665, 360, 24, 0}, {1, 958, 330, 18, 150}}, 860, 602, 0, 0, 1, 70, 4, 1},
    {"The Roundabout", "Gentle", "Once around the middle, then back around farther out. The center only covers the inner ring.", 1, true,
     {{540, -40, 535, 60, 545, 160, 600, 245, 660, 300, 682, 370, 655, 445, 585, 500, 490, 520, 395, 500, 325, 445, 300, 370, 325, 295, 385, 235, 400, 165, 345, 105, 250, 125, 165, 220, 120, 370, 170, 515, 305, 621, 490, 660, 675, 621, 810, 515, 860, 370, 805, 220}, {}},
     {{0, 68, 82, 56, 0}, {0, 935, 645, 60, 0}}, {}, {{0, 490, 370, 28, 0}, {0, 770, 370, 20, 0}, {0, 210, 370, 20, 0}, {0, 490, 590, 20, 0}, {0, 950, 60, 34, 0}}, 772, 162, 0, 0, 0, 80, -1, 1},
    {"Cola River", "Medium", "One river, three bridges. Hold the water and you hold them all.", 1, true,
     {{-40, 150, 150, 120, 350, 140, 500, 150, 680, 130, 830, 190, 800, 310, 650, 350, 500, 360, 330, 360, 190, 400, 170, 520, 290, 600, 500, 600, 690, 580, 830, 520, 900, 455}, {}},
     {{1, 500, 360, 58, 360}, {0, 475, 255, 72, 0}, {0, 530, 480, 72, 0}}, {}, {{1, 310, 250, 44, 32}, {0, 690, 240, 24, 0}, {0, 680, 465, 24, 0}, {0, 60, 640, 34, 0}, {0, 940, 90, 34, 0}}, 925, 395, 0, 0, 2, 88, 3, 0},
    {"Cubicle Wall", "Expert", "A wall keeps the two roads apart. Only the gaps see both.", 2, true,
     {{-40, 205, 70, 200, 130, 95, 225, 90, 275, 190, 335, 275, 440, 195, 530, 75, 630, 140, 700, 270, 780, 200, 820, 85, 910, 110, 936, 297}, {-40, 515, 70, 520, 130, 625, 225, 630, 275, 530, 335, 445, 440, 525, 530, 645, 630, 580, 700, 450, 780, 520, 820, 635, 910, 610, 936, 423}},
     {{0, 530, 495, 54, 0}}, {}, {{1, 140, 360, 140, 24}, {1, 515, 360, 135, 24}, {1, 805, 360, 55, 24}, {0, 530, 215, 34, 0}, {0, 52, 90, 28, 0}, {0, 955, 60, 32, 0}, {0, 955, 660, 32, 0}}, 935, 360, 0, 0, 1, 100, -2, 2},
    {"The Shortcut", "Expert", "One long road and one shortcut. Half of them know the shortcut.", 2, true,
     {{-40, 610, 130, 620, 280, 560, 250, 440, 130, 370, 120, 230, 240, 130, 400, 130, 470, 240, 440, 370, 480, 500, 600, 590, 740, 580, 850, 500, 905, 405}, {590, -40, 600, 70, 700, 110, 780, 60, 870, 110, 850, 210, 740, 230, 690, 310, 760, 370, 845, 350}},
     {{0, 345, 295, 62, 0}, {0, 640, 455, 56, 0}}, {}, {{0, 545, 300, 16, 0}, {0, 60, 60, 34, 0}, {0, 380, 660, 24, 0}, {0, 955, 640, 34, 0}, {0, 960, 220, 24, 0}}, 905, 345, 0, 0, 2, 76, 1, 2},
    {"Bottomless Ball Pit", "Medium", "They drop into the pit and climb out the other side. Nothing reaches them down there.", 1, true,
     {{300, -40, 320, 50, 440, 92, 650, 90, 840, 130, 910, 250, 850, 350, 725, 365, 480, 370, 235, 365, 120, 385, 80, 480, 150, 600, 340, 640, 560, 638}, {}},
     {}, {}, {{0, 400, 365, 165, 0}, {0, 560, 365, 165, 0}, {1, 480, 365, 80, 165}, {0, 60, 230, 30, 0}, {0, 955, 650, 32, 0}, {0, 955, 60, 30, 0}}, 622, 632, 0.446f, 0.656f, 0, 66, -5, 0},
};
// The settings file holds the records of the first six maps first, of the next six in the middle, and of all later ones at the very end.
static const int NMAPS = 18, OLDMAPS = 6, MIDMAPS = 12, M_RIVER = 14, M_PIT = 17;
static_assert(sizeof MD / sizeof *MD == NMAPS && NMAPS % 6 == 0, "the picker shows full pages of six");
// hp is for floats only. extra: how many of the small balloons bring a modifier the round list did not give them. heal: can lives come back?
struct DiffDef { const char* name; int rounds, lives; float cost, speed, hp, bossHp; const char* note; float extra; bool heal; const char* rule; };
static const int NDIFF = 6;
static const DiffDef DD[NDIFF] = {
    {"Easy", 30, 150, 0.88f, 0.95f, 1, 0.75f, "30 rounds, 2 bosses", 0, true, 0}, {"Normal", 45, 100, 1.0f, 1.0f, 1, 1, "45 rounds, 3 bosses", 0, true, 0}, {"Hard", 60, 60, 1.08f, 1.08f, 1, 1.0f, "60 rounds, 4 bosses", 0, true, 0},
    {"Crunch", 90, 40, 1.08f, 1.08f, 1.15f, 1.15f, "90 rounds, 6 bosses", 0, true, "Floats and bosses are tougher."},
    {"Burnout", 105, 20, 1.12f, 1.12f, 1.25f, 1.25f, "105 rounds, 8 bosses", 0.20f, true, "Many balloons bring something extra."},
    {"Liquidation", 150, 10, 1.12f, 1.12f, 1.25f, 1.25f, "150 rounds, 13 bosses", 0.30f, false, "More extras. Lost lives stay lost."}};

// ---------------------------------------------------------------- rounds
// token: [+][type][mods]count/seconds between. '+' starts together with the group before it instead of after it.
// types r b g y p by color, c black, w white, f Sheet Metal, t Barcode, k Flower Pot, e teal, v violet, l Leather Couch, a Variety Pack, q Scented Candle, n Shipping Crate, O orange, M lime, i indigo, R crimson, B cyan, W Rubber Fish, J Loose Mop, C School Bus, T Office Safe, S Stealth Kite,
// P Cruise Ship, s Greased, x Short Fuse, z Loose Wire, m Fog Machine, u Bubble Wrap, h First Aid Kit, o Paperweight, d Free Sample, H Under Warranty, j Dozen Bricks, D Boom Box, F Spring-Loaded, G Bad Bulb, K Gumball Machine, E Drain Snake, L Disco Ball, 1-7 bosses.
// mods: ? sneaky, ~ refillable, # reinforced, $ loaded, % overfilled, ^ grumpy, & bundled, ! boring
struct RoundDef { const char* s; const char* hint; };
static const int NROUNDS = 150;
static const RoundDef RD[NROUNDS] = {
    {"r14/.9", "Red ones. One hit each."}, {"r26/.55", 0}, {"r14/.6 b6/.8", "Blue ones have a red one inside."}, {"r16/.5 +b12/.9", 0}, {"b26/.5", 0},
    {"g5/1 b20/.55", "Green next: three layers."}, {"g10/.65 +e6/1.6 +b8/1", "Twin Pack Teal: two blue ones come out, side by side."}, {"r36/.2 g16/.55", "A rush, then something tougher."}, {"g30/.5 +g$3/4", "Loaded: its cash leaks away as it goes. Pop it early."}, {"b70/.2 +g%6/2.2", "Overfilled: it bursts, and takes its neighbors with it."},
    {"y6/1 g20/.5", "Yellow ones are fast."}, {"y14/.7 +g14/.8 +d2/5", "Free Samples: every tower aims at them first."}, {"g?5/1.2 y12/.6 g25/.4", "Sneaky balloons are coming. You need a tower with X-ray."}, {"y26/.45 p4/1", "Pink ones are faster still."}, {"1 +g24/.9", "The Car Alarm! Don't put every tower in one spot."},
    {"c4/1.2 y22/.5", "Black balloons: blasts don't work."}, {"y~12/.7 g~16/.5", "Refillable: hearts that grow back. Finish them off."}, {"f3/1.8 p11/.7 +j2/4", "Metal: sharp things bounce off. Dozen Bricks: one hit, one brick."}, {"w6/1 v15/.5", "White is fireproof. Violet has a pink one inside."}, {"c7/.9 +w7/.9 +s5/1.3", "Greased: cold and syrup slide right off."},
    {"O18/.55 p14/.45 y^12/.35", "Orange: seven layers. Grumpy: pop one and the others get upset."}, {"g?22/.5 p?6/.8 +y&14/.42", "Bundled: slow one, and the rest drag it along."}, {"f11/.8 q3/1.6 x6/1.4", "Short Fuse: the first hit lights it. Scented Candle: burn it."}, {"t3/2 l6/1.1", "Barcodes hold four. Leather Couch: blasts and fire do nothing."}, {"M16/.57 +m4/2.4 c~7/.6", "Lime: eight layers. Fog Machines hide the others."},
    {"t7/1.1 +z5/1.8 f9/.8", "Loose Wires shock towers close to them. Pop them from afar."}, {"r60/.06 b60/.06 g60/.06 y50/.07 p24/.12 +a6/1.2", "Every color at once. The Variety Pack has all five inside."}, {"k2/3 t8/1.1 +H4/2.2", "Flower Pots take ten hits. Under Warranty: let up, and the shield is replaced."}, {"c?14/.5 i17/.42 +c!8/1.6", "Indigo: nine layers. Boring: whatever pops it slows down."}, {"2 +y?16/1.2", "The Missing Sock! It vanishes. Bring X-ray."},
    {"k7/1.4 +u3/3.2 t8/.8", "Bubble Wrap: a bubble soaks up one hit, big or small."}, {"f#13/.6 l13/.7", "Reinforced ones take two hits."}, {"W1 k4/1.2", "The first float: a Rubber Fish. 200 hits."}, {"t~14/.7 +R~9/1 +h4/2.6", "First Aid Kits patch up the others. Crimson has ten layers."}, {"v30/.15 R22/.2 o4/2.2", "Paperweights shrug off small hits. Bring big ones."},
    {"J2/8 f14/.5 +l6/1.3", "Loose Mops drip balloons until you pop them."}, {"k?4/1 t?8/.7 +n2/5", "Shipping Crate: thirty hits, and two Flower Pots inside."}, {"k12/.9 +q9/1.2 +s10/1.2 +F8/1.5 +k$3/4", "Spring-Loaded ones jump ahead, over cactuses and barriers. Syrup holds them down."}, {"W3/3 +t&15/.6 +B&20/.4 +d3/4", "Toner Cyan: eleven layers, every color there is."}, {"C1", "A School Bus, with four Rubber Fish inside."},
    {"k#10/.9 +l^14/.7 +u4/3 +D3/3", "Boom Boxes: whoever hears one walks faster. Pop it first."}, {"T1 W2/3", "An Office Safe. While it's locked, use blasts or slow leaks."}, {"t28/.48 +l14/1 +B28/.48 +z!6/2.2 +G8/1.6", "Bad Bulbs flicker out, and nothing can hit them until they're back."}, {"S2/3 k14/.7", "Stealth Kites: fast, sneaky, and sharp or blast won't help."}, {"3 +k12/2.5", "The Vacuum! It eats its escort to heal."},
    {"W7/1.2 k!16/.7 +n4/3 +o4/2.4 +K4/2.5", "Gumball Machines keep dropping blue ones. Pop them early."}, {"C3/5 +h5/2.4 +k%10/1.5", 0}, {"S6/1.5", "Six Stealth Kites."}, {"k~36/.38 +q~32/.42 +B~56/.25 +m7/2 +H10/1.4", 0}, {"C3/4 +J5/2.5 +k$3/4", 0},
    {"W#14/.9", 0}, {"k#&34/.4 +n&7/1.8 +d5/2.5 +u4/3 +j10/1.2", 0}, {"C3/5 +T2/7 +t^!15/.85 +D4/3", 0}, {"S10/1 +x%34/.35 +G10/1", 0}, {"P1", "The Cruise Ship. Four School Buses inside."},
    {"W24/.55 +h6/2 +F12/1", 0}, {"C#4/3 +S8/1.5", 0}, {"P1 +T4/5 +K6/2.5", 0}, {"k#^56/.2 +n#9/1.2 +o!16/.7 +j!10/1.1 +J8/1.6", 0}, {"4 +W8/5", "The CEO. He keeps changing suits, so mix your damage."},
    // past the CEO: everything from before, in worse company
    {"E2/6 +k#30/.3", "Drain Snakes dive under the path. Don't rely on one spot."}, {"W16/.8 +t^20/.6 +l^34/.35 +h5/2.4 +D5/2.4", 0}, {"L1 +k#40/.3", "Disco Ball: everything in its light takes half damage. Pop it first."}, {"C5/3 +S9/1.1 +H16/.7", 0}, {"k!&34/.45 +n!&7/2.1 +o20/.7", "Boring and in bundles. Slow all of them, with more than one tower."},
    {"E5/3 +T3/5 +G20/.6 +k$4/3", 0}, {"P2/12 +u8/2", "Two Cruise Ships."}, {"S24/.5 +x%50/.2", "Two dozen Stealth Kites. Is your X-ray still up to it?"}, {"L2/9 +W#13/1.1 +F20/.7", 0}, {"k~^56/.22 +n~10/1.2 +m12/1.5", 0},
    {"C#7/3 +J8/2.5", 0}, {"E8/2 +S13/1.1 +K12/1.3", 0}, {"P2/10 +L2/10 +h8/2", "Cruise Ships, with dancing."}, {"k#!60/.22 +n#!13/1 +W20/1", 0}, {"5 +C4/8 +k30/1", "The Excavator! It digs up Flower Pots far ahead. Guard the end of the path."},
    {"k$8/2 +C6/3 +E4/5", "One last delivery of cash."}, {"T8/2.5 +L2/8", 0}, {"S#38/.52 +D8/2.4", 0}, {"P#2/12 +E8/2.5 +H20/.8", 0}, {"r~200/.04 +B^55/.18 +a^60/.2 +k%20/.6", "Every color that ever came down this path."},
    {"C#10/2.5 +u12/1.5 +h10/1.5", 0}, {"L4/5 +J15/1.6 +G30/.6", 0}, {"k#&!80/.18 +n#&18/.8 +E6/3", 0}, {"P4/8", "Four Cruise Ships."}, {"W#40/.5 +T6/4", 0},
    {"S#39/.4 +x%60/.2 +F30/.4", 0}, {"C#12/2 +L4/6 +o60/.3", 0}, {"P#4/8 +E10/2", 0}, {"k#~^140/.11 +n#~26/.6 +C#8/3 +k$6/3", "A phone is ringing behind them."}, {"6 +P2/15 +L2/12 +k40/1", "The Conference Call. It puts your best tower on hold, so have several."},
    // past the conference call: only Liquidation goes all the way. The old bosses come back in pairs.
    {"k$12/1.5 +t~40/.4 +C5/3", "The call ended. They did not stop coming."}, {"S#50/.35 +J10/2", 0}, {"L5/5 +W#29/.72 +j50/.42", 0}, {"E12/1.6 +T6/4", 0}, {"P4/7 +h10/1.6 +u16/1.2", "Cruise Ships and their medical staff. Pop the small ones first."},
    {"k#^!96/.17 +n#^19/.8 +C#8/3", 0}, {"o80/.25 +W#30/.8", "Eighty Paperweights. Small hits won't do."}, {"x%120/.1 +E10/2", 0}, {"C#16/1.6 +L4/7", 0}, {"r100/.05 +b100/.05 +g100/.05 +y100/.05 +p60/.08 +v60/.08 +O60/.08 +M60/.08 +i60/.08 +R60/.08 +B60/.08 +P#5/6", "Round one hundred. Everyone came."},
    {"T10/2.5 +S#40/.6", 0}, {"k#&!110/.14 +n#&22/.7 +J16/1.5", 0}, {"P#4/7 +L5/6", 0}, {"E16/1.3 +k$8/3 +C#8/3", 0}, {"1 +2/6 +k#40/.8 +W#20/2", "The Car Alarm and the Missing Sock, back together, and far stronger."},
    {"k$14/1.5 +W30/.9", "A moment to spend. Use it."}, {"S#60/.35 +z40/.6 +H40/.6", 0}, {"C#18/1.6 +h12/1.5", 0}, {"t~^!110/.14 +l~^!180/.08 +T8/4", 0}, {"L8/4 +P#3/9", "Eight Disco Balls."},
    {"k#&^150/.12 +E14/1.6", 0}, {"W#60/.4 +J16/1.5", 0}, {"P#6/6", 0}, {"m40/.4 +S#60/.4 +k!80/.2", "Fog, and something fast inside it."}, {"C#20/1.5 +L6/5", 0},
    {"E20/1.2 +o80/.3", 0}, {"T14/2 +u30/.8 +k#80/.25", 0}, {"P#5/6 +E12/2", 0}, {"k#~!160/.12 +n#~35/.5 +C#10/3", 0}, {"3 +4/8 +k60/.7 +C#6/5", "The Vacuum and the CEO. One eats, the other changes suits."},
    {"k$16/1.4 +S#40/.6", "The last cash anyone will bring you."}, {"L10/3.5 +W#50/.6", 0}, {"P#7/6 +h16/1.5", 0}, {"x%200/.07 +T14/2.2", 0}, {"C#26/1.2", 0},
    {"E24/1.1 +k#^&120/.15", 0}, {"S#90/.25", "Ninety Stealth Kites."}, {"P#6/6 +L8/5", 0}, {"k#%!260/.07 +J20/1.2", 0}, {"W#90/.3 +C#12/2.5", 0},
    {"T18/1.8 +E16/1.8 +K30/1 +G60/.5", 0}, {"P#9/5", 0}, {"o80/.25 +j80/.25 +k#~195/.1 +h16/1.2", 0}, {"L12/3 +C#16/2", 0}, {"5 +6/10 +P#3/12 +k#50/.9", "The Excavator and the Conference Call. Guard both ends."},
    {"C#20/1.6 +k#100/.2", "Fifteen more, counting this one."}, {"S#100/.22 +E14/2", 0}, {"P#8/5 +u30/1", 0}, {"k#^!&200/.09 +n#^&44/.4 +T12/3", 0}, {"L14/2.6 +W#60/.6", 0},
    {"P#10/4.5 +J20/1.6", 0}, {"E30/1 +S#58/.42 +F80/.35 +D16/1.6", 0}, {"C#36/1", 0}, {"k#~^%!240/.08 +n#~^44/.4 +L8/4", "All of it at once."}, {"P#12/4", "Twelve Cruise Ships."},
    {"T20/1.6 +W#90/.35", 0}, {"L16/2.4 +E20/1.4 +h20/1", 0}, {"P#10/4.5 +S#80/.3", 0}, {"r300/.03 +B110/.09 +t^200/.06 +P#8/5", "Almost closing time."}, {"7 +P#4/14 +L4/12 +k#60/1", "The Extension Cord. Every cord ends here."},
};
// ---------------------------------------------------------------- missions: short games with one odd rule each. Finishing number i unlocks thing number i for good.
enum { UN_HOUND, UN_THIRD_A, UN_JAR, UN_THIRD_B, UN_HOOK, UN_FIVE_A, UN_FIVE_B, UN_HORROR, UN_GATE, UN_LEGENDS, UN_BELL, UN_HORRORS, UNMIS,
    LC_NAILS = UNMIS, LC_CANDLE, LC_BLUNT, LC_STAMPEDE, LC_TWICE, LC_FAST, LC_COURT, LC_WORST, NMIS };  // from UNMIS on: Unpaid Overtime, which is only hard and unlocks nothing
static const int OLDMIS = 8;  // the first eight, whose records come first in the settings file. New ones only ever go at the end.
enum { MF_PURSE = 1, MF_DARK = 2, MF_RUSH = 4, MF_TOLL = 8, MF_ROT = 16, MF_ENVY = 32, MF_LOOP = 64, MF_BLUNT = 128, MF_TWICE = 256 };
static const int ROT_ROUNDS = 5;  // how long a contract runs
struct MisDef { const char* name; int map, rounds, lives, cash, maxTowers; uint32_t ban; int flags; float speed, hp, bossMin, pay; const char* story; const char* rule; const char* prize; const char* gives; const char* rd[20]; };
static const MisDef MI[NMIS] = {
    {"The Missing Dentures", 0, 12, 40, 1100, 0, 1u << T_CANNON | 1u << T_PLANE | 1u << T_MAGE | 1u << T_MILL | 1u << T_DRUMS | 1u << T_FRUIT | 1u << T_TITAN | 1u << T_HERO | 1u << T_HOUND | 1u << T_JAR | 1u << T_HOOK | 1u << T_GATE | 1u << T_OMEN | 1u << T_BELL | 1u << T_MAW, 0, 1.1f, 1, 400, 1.7f,
     "Somebody's teeth ran off across the lawn. Hold it with whoever is cheap, and they may come back.", "No tower that costs more than $400, and no hero.", "New tower: Wind-Up Teeth", "Teeth that run up the path and bite.",
     {"r20/.5 b10/.7", "b25/.4 g6/.9", "g20/.5 +y4/3", "y16/.6 g20/.4", "p14/.6 +y12/.8", "c8/.8 w8/.8", "p30/.3 y~14/.5", "f6/1.2 +g$2/5 w14/.5", "c16/.5 +w12/.6 +s6/1", "t6/1.2 +p20/.4", "f10/.8 +t8/.9 +x6/1.5", "1 +t12/1 +p30/.4"}},
    {"Six Chairs", 1, 14, 40, 3000, 6, 0, 0, 1, 1, 1500, 2.4f,
     "There are six chairs in this canyon. Nobody works standing up, so choose who sits.", "At most six towers on the map at a time.", "A third path, part one", "The first seven towers in the shop each get a third upgrade path.",
     {"g20/.5 +y8/1", "p18/.5 +y14/.7", "c10/.7 +w10/.7", "f8/1 +g?14/.6", "p40/.25 +x6/2", "t8/1 +z4/2", "k2/3 +f14/.6", "p?30/.3 +t10/.8", "k6/1.4 +u2/4", "W1 +t^16/.6", "k12/.9 +o4/2", "W3/3 +k?6/1.5", "J2/7 +k#8/1", "2 +k16/1 +W2/8"}},
    {"Budget Freeze", 3, 12, 30, 32000, 0, 1u << T_FRUIT, MF_PURSE, 1, 1, 2500, 1,
     "Accounting is closed until further notice. What you carried in is all there is.", "One budget, and nothing more: pops, rounds and loaded balloons pay nothing.", "New tower: Complaint Box", "It collects what others pop and answers with angry letters.",
     {"y20/.5 +g?10/1", "p30/.35 +c8/.8", "f12/.8 +w12/.8", "t10/.8 +h2/4", "k4/1.6 +p40/.2", "k?6/1.2 +s14/.8", "W2/4 +t20/.5", "k14/.8 +u4/2.5", "S2/4 +k10/1", "C1 +k^12/.8", "W6/2 +k#12/.8", "3 +k20/1 +W3/6"}},
    {"Power Cut", 2, 15, 30, 6500, 0, 0, MF_DARK, 1, 1, 1500, 4,
     "The lights went out around the pool. They are coming anyway, and none of them will show itself.", "Every balloon is sneaky, and towers reach 15% less.", "A third path, part two", "All the others get one too, even the ones you find in missions.",
     {"r24/.5 b10/.6", "g20/.5", "g20/.4 +y8/1", "y24/.4 +p6/1", "c8/.8 +p20/.5", "f8/1 +w12/.6", "t6/1.2 +p30/.3", "k2/3 +t12/.7", "k6/1.3 +x8/1.4", "W1 +t20/.5", "k14/.8 +h3/3", "S3/3 +k8/1", "W5/2 +o5/2", "J3/6 +k#12/.9", "2 +S4/4 +k16/1"}},
    {"Zero Tolerance", 1, 14, 1, 3800, 0, 0, 0, 1.2f, 1, 1200, 2.5f,
     "The break room can't take one more visitor. Nothing gets past you. Nothing.", "One life, and everything is 20% faster.", "New tower: Claw Machine", "Grabs them and drags them back where they came from.",
     {"b20/.5", "g20/.45", "y14/.6 +g14/.6", "p14/.6 +g?6/1.5", "c8/.8 +w8/.8", "f6/1.1 +p20/.5", "t6/1.1 +s6/1.2", "p50/.18 +m4/2.5", "k3/2 +t10/.8", "k8/1.1 +u2/4", "W2/5 +p~30/.3", "k14/.8 +x10/1", "W4/2.5 +t?20/.5", "1 +k14/1 +W2/8"}},
    {"No Breaks", 0, 18, 60, 4800, 0, 0, MF_RUSH, 1, 1, 6000, 2.4f,
     "The bell is broken. Nobody will tell you when one round ends and the next begins.", "The rounds never wait: one runs straight into the next.", "Fifth upgrades, part one", "The first seven towers in the shop get a fifth upgrade on every path.",
     {"g24/.4", "y20/.4 +g10/.8", "p24/.35", "c12/.6 +w12/.6", "f12/.7 +p20/.4", "t10/.7", "k3/2 +t12/.6", "p80/.12 +x8/1.2", "k10/.9 +h2/4", "W2/4 +k6/1.4", "k20/.5 +o4/2.5", "W5/2 +t^30/.3", "C1 +k?14/.7", "S4/2 +k16/.6", "k#24/.5 +u5/2", "C3/4 +W4/3", "T2/6 +k!30/.4", "4 +C2/8 +k30/.6"}},
    {"Seven Meetings", 4, 7, 40, 23000, 0, 0, 0, 1, 1.0f, 3000, 5.5f,
     "Seven of them, one after the other. Any one of them could have been an email.", "Every round is a boss, each one far stronger than the last.", "Fifth upgrades, part two", "All the others get a fifth upgrade on every path too.",
     {"1 +t20/.8", "2 +k14/1.2", "3 +k20/1", "4 +W6/4", "5 +S6/4 +k#14/1.5", "6 +C3/8 +k20/1", "7 +C4/8 +k#20/1.2"}},
    {"Downsizing", 0, 20, 40, 12500, 0, 0, MF_TOLL, 1.05f, 1.2f, 6000, 3.1f,
     "Head office wants fewer of you, and always starts with the cheapest. Let them, and they may suggest a merger.", "After every second round, your cheapest tower is let go.", "Mergers", "Two of a kind with fifth upgrades can become one thing that nobody asked for.",
     {"p24/.4 +c10/.8", "f12/.7 +t8/1", "k4/1.8 +p40/.2", "k?8/1.1 +s14/.8", "W2/4 +t^24/.5", "k16/.7 +o4/2.5", "S3/3 +k10/1", "W6/1.8 +h4/3", "C2/6 +k#14/.8", "J4/4 +k&24/.5", "C3/5 +S4/3", "T2/6 +k!24/.5", "W12/1 +u6/2", "C5/3 +x%30/.4", "P1 +k#20/.6", "E3/4 +W10/1.2", "S12/1 +k~40/.3", "P1 +T3/5", "C7/2.5 +L1", "5 +7/25 +k#30/.8"}},
    {"Temporary Staff", 6, 14, 40, 4200, 0, 0, MF_ROT, 1, 1, 1500, 2.6f,
     "Nobody stays long on this hill. The contracts are short and the view is a billboard.", "Every tower leaves after five rounds, and you get half its price back. Selling pays no more. Heroes stay.", "New tower: Parking Barrier", "A barrier across the path. They have to push it down first.",
     {"g20/.5 +y8/1", "p16/.5 +y14/.6", "c9/.8 +w9/.8", "f8/1 +g?12/.7", "t6/1.2 +p24/.4", "p60/.16 +m3/3", "k3/2 +t8/.9", "t14/.7 +h2/4", "W1 +k4/1.5", "k10/1 +o4/2", "W3/3 +t^18/.5", "k16/.7 +u4/2.5", "C1 +k#8/1", "2 +k16/.9 +W2/8"}},
    {"Pool Day", 7, 14, 40, 2600, 0, ~(1u << T_BOAT | 1u << T_MAW) & ((1u << T_COUNT) - 1), 0, 1, 1, 1500, 2.2f,
     "The ground is mostly coffee and nothing stands on it anymore. Only what swims can help you here.", "Only towers that live in water: Armed Duck and Pool Shark. No hero.", "Second legends", "From now on there can be two legends of every kind of tower.",
     {"g18/.5 +y6/1", "p14/.6 +y12/.7", "c9/.8 +w9/.8", "p?14/.6 +g20/.4", "t5/1.3 +p20/.4", "f8/.9 +s6/1.2", "k3/2 +t8/.9", "p60/.15 +x6/1.5", "k8/1.1 +u2/4", "W2/5 +t14/.6", "k14/.8 +f14/.6", "S2/4 +k?10/1", "C1 +W3/4", "1 +k18/.9 +W4/5"}},
    {"Employee of the Month", 8, 15, 40, 6000, 0, 0, MF_ENVY, 1, 1, 2000, 3.2f,
     "Whoever does best gets a plaque and a very long nap. The neighbors insisted.", "The tower that popped most in a round sleeps through the next one.", "New tower: Service Bell", "Every ding hurts all there is and stops the sneaking.",
     {"g20/.5 +y6/1", "p14/.6 +y12/.7", "c8/.8 +w8/.8", "f8/1 +p18/.5","t8/1 +g?20/.4", "p70/.15 +x6/1.5", "k5/1.6 +t10/.8", "k?6/1.4 +s14/.8", "W2/4 +t^20/.5", "k14/.8 +o5/2", "S2/4 +k10/1", "W5/2 +h3/3", "C1 +k#14/.8", "J3/5 +k&20/.6", "3 +k18/1 +W3/6"}},
    {"The Long Way Round", 5, 16, 150, 17500, 0, 0, MF_LOOP, 1, 1.2f, 6000, 3.1f,
     "Somebody connected the end of the line to the start of the line. Listen: they come out at the top again.", "Whatever gets through takes its lives and then walks in again. A boss takes 50.", "Second merger", "From now on two different mergers can stand on the same map.",
     {"p24/.4 +c10/.8", "f12/.7 +t8/1", "k5/1.5 +p40/.2", "k?8/1.1 +s14/.8", "W3/3 +t^24/.5", "k18/.6 +o5/2", "S3/3 +k12/.9", "1 +2/5 +k10/1", "C2/6 +k#16/.7", "J4/4 +k&26/.5", "W10/1.4 +h4/3", "3 +4/8 +k16/1", "C4/4 +S5/2.5", "T3/5 +k!30/.4", "P1 +W10/1.5", "5 +6/20 +C3/8 +k#24/.8"}},
    // Unpaid Overtime. The last two texts are for the one who wins
    {"Skeleton Crew", 13, 14, 30, 4500, 3, 0, 0, 1, 1.3f, 6000, 3.2f,
     "Three people came in today. The roundabout would like to know what you mean to do about it.", "At most three towers on the map at a time, and the hero is one of them.", "Three were enough", "Nobody noticed the others were gone. They will be asked about it.",
     {"g20/.5 +y8/1", "p16/.5 +y14/.7", "c10/.7 +w10/.7", "f8/1 +g?14/.6", "p40/.25 +x6/2", "t10/.9 +z4/2", "k3/2.5 +f14/.6", "p?30/.3 +t12/.7", "k8/1.2 +u2/4", "W2/5 +t^18/.5", "k14/.8 +o5/2", "S3/3 +k?8/1.2", "C1 +W4/3 +k#10/1", "2 +k18/.9 +W3/7"}},
    {"Last Light Bulb", 14, 14, 1, 6000, 0, 0, MF_DARK, 1, 1.3f, 5000, 2.9f,
     "One bulb left, and it buzzes. You won't see what breaks it.", "One life. Every balloon is sneaky, and towers reach 15% less.", "Still buzzing", "Nobody saw what you did, because nobody could see anything.",
     {"r24/.5 b10/.6", "g22/.45", "y20/.5 +g14/.6", "p18/.5 +y12/.7", "c9/.8 +w9/.8", "f8/1 +p20/.5", "t8/1 +s8/1", "k3/2 +p40/.25", "k8/1.1 +x8/1.4", "W2/5 +t18/.6", "k14/.8 +h3/3", "S3/3 +k10/1", "C1 +W3/4 +o5/2", "1 +k18/.9 +W4/5"}},
    {"No Training Budget", 12, 15, 40, 3800, 0, 0, MF_BLUNT, 1, 1.3f, 9000, 2.35f,
     "The line is long and the training video is on tape. Nobody here is getting any better at this.", "No upgrade past the second, on any tower.", "Good enough", "The certificate has your name on it, spelled wrong.",
     {"g24/.45 +y8/1", "p18/.5 +y14/.6", "c12/.6 +w12/.6", "f10/.8 +p24/.4", "t12/.7 +x6/1.5", "k4/1.6 +t10/.7", "p80/.12 +m4/2.5", "k10/.9 +h2/4", "W3/3 +t^20/.5", "k20/.6 +o5/2", "S3/3 +k?12/.8", "W6/2 +u4/2.5", "C2/8 +k#14/.8", "J4/4 +k&24/.5", "3 +k20/.8 +W6/4"}},
    {"Doors Open at Six", 9, 14, 40, 5500, 0, 0, 0, 1.7f, 1, 2500, 2.9f,
     "There is a sale somewhere behind you. They are not coming for the break room, they are just coming through.", "Everything is 70% faster.", "Sold out", "You never do find out what was on sale.",
     {"g22/.5 +y6/1", "y20/.5 +g14/.5", "p18/.5 +g?8/1", "c10/.7 +w10/.7", "f8/1 +p24/.4", "t10/.8 +g~20/.4", "p70/.15 +y^20/.4", "k5/1.5 +t12/.7", "k8/1.1 +x10/1", "W3/4 +p~30/.3", "k16/.7 +u4/2.5", "S3/3 +t^24/.4", "W6/2 +k#12/.9", "2 +S3/5 +k18/.9"}},
    {"Buy One, Get One", 17, 14, 40, 7200, 0, 0, MF_TWICE, 1, 1.2f, 4000, 1.95f,
     "Every order was entered twice. The pit has an echo, too.", "Everything comes twice, bosses too.", "Returned twice", "The refund was also entered twice. Say nothing.",
     {"g18/.5 +y6/1", "p14/.6 +y12/.7", "c9/.8 +w9/.8", "f8/1 +p18/.5", "t8/1 +x4/2", "p40/.25 +m3/3", "k3/2 +t10/.8", "k6/1.4 +h2/4", "W1 +t^16/.6", "k12/.9 +o3/3", "W3/4 +k?8/1.2", "S2/4 +k#10/1", "C1 +k14/.8", "1 +W3/6 +k14/1"}},
    {"Working Lunch", 11, 14, 30, 31000, 0, 1u << T_FRUIT, MF_PURSE | MF_RUSH, 1, 1.2f, 6000, 1,
     "Nothing to eat, nobody to pay you, and no evening to rest in. The chute doesn't close between deliveries.", "One budget and nothing more, and the rounds never wait.", "Lunch is over", "There was half a sandwich. Somebody had written a name on it.",
     {"y20/.5 +g14/.7", "p30/.35 +c8/.8", "f12/.8 +w12/.8", "t12/.7 +h2/4", "k5/1.5 +p40/.2", "k?8/1.1 +s14/.8", "W2/4 +t24/.4", "k16/.7 +u4/2.5", "S3/3 +k10/1", "C1 +k^14/.7", "W6/2 +k#14/.7", "J3/5 +o6/1.5", "C2/6 +W4/4", "3 +k20/.8 +W4/5"}},
    {"All-Hands Meeting", 15, 6, 40, 27000, 0, 0, 0, 1, 1.2f, 1700, 5,
     "All seven have been in the building before. This time they booked the same room.", "Six rounds of bosses, two and three at a time. In the last round come all seven.", "Meeting adjourned", "Seven empty chairs. You could sit down for a moment.",
     {"1 +1/9 +t20/.8", "2 +3/8 +k16/1", "3 +4/6 +k20/.8", "1 +4/5 +5/5 +W6/4", "2 +5/6 +6/6 +k#20/1", "1 +2/5 +3/8 +4/11 +5/14 +6/17 +7/20"}},
    {"The Worst Monday", 10, 20, 40, 15000, 0, 0, MF_DARK | MF_RUSH | MF_TOLL | MF_ENVY, 1, 1.6f, 20000, 5,
     "Everything that ever went wrong down here went wrong on the same Monday. This is that Monday.", "Sneaky, no pauses, the best tower sleeps, and every second round the cheapest is let go.", "Tuesday", "You weren't supposed to see it. Look at it for as long as you like.",
     {"g24/.4 +y8/1", "p20/.45 +y12/.6", "c12/.6 +w12/.6", "f12/.7 +p24/.4", "t12/.7 +x6/1.5", "k5/1.5 +t12/.6", "p80/.12 +h3/3", "k12/.8 +s10/1", "W3/3 +t^24/.4", "k18/.6 +o5/2", "S4/2.5 +k12/.8", "C2/6 +k#14/.8", "W8/1.6 +u5/2", "J4/4 +k&28/.4", "C4/4 +S4/3", "T3/5 +k!28/.4", "W14/1 +h5/2.5", "P1 +k#24/.6", "C6/3 +L1 +S8/2", "6 +4/15 +P1 +k#30/.7"}},
};
static_assert(NMIS <= 31, "one bit for each");
// ---------------------------------------------------------------- progress: three things that grow, each in its own way
// Tower XP: every finished round pays some, shared between the kinds on the map by the money in them. A kind's rank is how deep its
// upgrades go: rank n opens the nth ones, 5 the legend too, 6 the merger. Missions still decide whether third paths, fifths and mergers exist.
static const int NRANK = 6, RANK_XP[NRANK] = {0, 30, 120, 1000, 4000, 12000};
static const char* const ROMAN[] = {"0", "I", "II", "III", "IV", "V", "VI"};
static const float DIFF_XP[] = {1, 1.15f, 1.3f, 1.5f, 1.7f, 2};
// Troop XP: the same rounds, but all of it. Levels bring heroes, missions, house rules and deeper perks, and 1% more tower XP each.
static const int MAXLEVEL = 50, MISSION_LEVEL = 4;
static int troopNeed(int level) { return 50 * level * (level - 1); }  // all the XP it takes to be this level
static const char* const TITLE[] = {"Trainee", "Box Carrier", "Has a Stapler", "Night Watch", "Key Holder", "Shift Lead", "Floor Supervisor", "Knows the Boss", "Has a Parking Spot", "Old as the Building", "The Last One Here"};  // a new one every five levels
// Tokens (g_bones, their old name): only for winning. They are spent at the Prize Counter.
static const int BONE_COST[T_COUNT] = {0, 0, 10, 0, 0, 15, 15, 20, 35, 30, 40, 45, 40, 80, 0, 0, 0, 0, 0, 35, 0, 30};  // zero: a starter, a hero, or out of a mission
static const int MAP_BONES[] = {10, 20, 35, 60, 90, 150};
static int gradePct(char g) { return g == 'M' ? 120 : g == 'T' ? 140 : g == 'E' ? 180 : 100; }
static int misBones(int i) { return i >= UNMIS ? 60 : 25 + 5 * i; }
static const int STAR_BONES = 3, MIS_AGAIN = 5;  // for each color a house rule's star climbs, and for a mission done before
// Perks (relics in the code): small, for good, three deep. They do nothing on the last difficulty and in missions.
enum { R_PURSE, R_COFFINS, R_STONE, R_EYE, R_PLATE, R_SCALES, R_STORIES, R_BOOKS, NRELIC };
static const int RELIC_COST[3] = {10, 25, 50}, RELIC_LEVEL[3] = {1, 8, 16};
struct RelicDef { const char* name; const char* desc; int by; const char* unit; };  // by: what each of the three adds
static const RelicDef RELIC[NRELIC] = {
    {"Petty Cash", "More money at the start of a game.", 50, "$%d"}, {"Spare Chairs", "The break room has more lives.", 5, "%d%%"}, {"Pencil Sharpener", "Towers and heroes attack faster.", 2, "%d%%"}, {"Big Glasses", "Towers and heroes reach farther.", 2, "%d%%"},
    {"Tip Jar", "More money after every round.", 10, "$%d"}, {"Crooked Scales", "Towers and upgrades cost less.", 1, "%d%%"}, {"Team Photo", "Your hero levels up faster.", 10, "%d%%"}, {"Self-Help Books", "All XP goes further.", 5, "%d%%"}};

// How it used to be: bones added up and opened one thing after another. Only here so that settings from back then keep all they had.
struct StepDef { int bones; uint32_t towers, fourths; const char* name; int hero = 0; };  // hero: which one joins, for the steps that bring neither towers nor upgrades
static const uint32_t STARTERS = 1u << T_DART | 1u << T_TACK | 1u << T_CANNON | 1u << T_SNOW;  // one thrower, one for bends, one against metal, one that slows
static const StepDef STEP[] = {
    {8, 1u << T_RANG, 0, "Returns Clerk"}, {20, 1u << T_SNIPER, 0, "Security Guard"}, {35, 1u << T_HERO, 0, "Coach Brenda"}, {52, 1u << T_SAP, 0, "Syrup Pump"},
    {72, 0, STARTERS, "Fourth upgrades: first troop"},
    {96, 1u << T_BOAT, 0, "Armed Duck"}, {110, 0, 0, "Grill Gary", H_CINDER}, {124, 1u << T_MAGE, 0, "Rental Wizard"}, {156, 1u << T_PLANE, 0, "Delivery Drone"}, {174, 0, 0, "Lampshade Phil", H_TALLOW},
    {192, 0, 1u << T_RANG | 1u << T_SNIPER | 1u << T_SAP, "Fourth upgrades: second troop"},
    {232, 1u << T_MILL, 0, "Cactus Machine"}, {276, 1u << T_FRUIT, 0, "Piggy Bank"}, {300, 0, 0, "Coupon Carol", H_PENNY}, {324, 1u << T_DRUMS, 0, "Motivational Speaker"}, {350, 0, 0, "Demolition Doug", H_AXE},
    {378, 0, 1u << T_BOAT | 1u << T_MAGE | 1u << T_PLANE, "Fourth upgrades: third troop"},
    {440, 1u << T_TITAN, 0, "Regional Manager"}, {480, 0, 0, "Nana Snooze", H_NANA}, {520, 0, 1u << T_MILL | 1u << T_FRUIT | 1u << T_DRUMS | 1u << T_TITAN | 1u << T_HOUND | 1u << T_JAR | 1u << T_HOOK, "Fourth upgrades: everyone"}};
static const int OLD_MISSION_BONES = 72;
// ---------------------------------------------------------------- house rules (vows in the code): what a player adds to a game of their own free will
// Settings and saves know them by these numbers, and the screen shows five to a column: money, troop, break room, balloons.
enum { V_INFLATE, V_TAX, V_NOSELL, V_POOR, V_RICH, V_FLESH, V_IRON, V_LOTS, V_ONE, V_STUNT, V_ALONE, V_SMALL, V_SHORT, V_GLASS, V_TOLL, V_FAST, V_HIDE, V_PLAGUE, V_RUSH, V_SLOW, NVOW };
struct VowDef { const char* name; int pct; const char* desc; int clash = -1; };  // pct: how much more XP a round earns. Below zero it makes things easier. clash: the one it can't be combined with
static const VowDef VOW[NVOW] = {
    {"Inflation", 35, "Every round makes everything 2% more expensive."},
    {"Parking Fees", 10, "After every round, a tenth of the money you saved is gone."},
    {"No Refunds", 5, "Selling a tower pays nothing."},
    {"Pay Cut", 30, "Start with half the money. Finished rounds pay half their bonus.", V_RICH},
    {"Trust Fund", -40, "An easy one: start with $3,000.", V_POOR},
    {"Day Shift", 20, "Only these: intern, clerk, fan, syrup, guard, wizard, manager, teeth, claw, auditor, shark.", V_IRON},
    {"Night Shift", 25, "Only these: sprinkler, toaster, duck, drone, cactus, speaker, pig, letters, barrier, bell, hero.", V_FLESH},
    {"Short Straw", 25, "Six towers, drawn at random for every game. That is all you get."},
    {"One of Each", 15, "Never two of the same tower on the map."},
    {"No Promotions", 20, "Upgrades stop at the third, so there are no legends either."},
    {"Nobody Famous", 25, "No hero comes."},
    {"Small Office", 15, "Room for ten towers, your hero included."},
    {"Dirty Windows", 20, "Towers reach 25% less."},
    {"Last Chance", 30, "One life."},
    {"Layoffs", 15, "After every fifth round your cheapest tower is let go."},
    {"Rush Hour", 30, "Everything on the path is 20% faster.", V_SLOW},
    {"Thicker Plastic", 25, "Floats and bosses have 40% more health."},
    {"Free Extras", 10, "From round 5 on, every second balloon brings an extra modifier."},
    {"Broken Bell", 15, "Rounds run into each other. A pause, and a saved game, only after every tenth."},
    {"Slow Day", -40, "An easy one: everything on the path is 15% slower.", V_FAST}};
static const uint32_t MACHINES = 1u << T_TACK | 1u << T_CANNON | 1u << T_BOAT | 1u << T_PLANE | 1u << T_MILL | 1u << T_DRUMS | 1u << T_FRUIT | 1u << T_JAR | 1u << T_GATE | 1u << T_BELL;  // the night shift
struct Spawn { float t; uint8_t type, mods; };
static int typeOf(char c) {
    static const char* L = "rbgypcwftksxzmuhodHjDFGKevlaqnOMiRBWJCTSPEL1234567"; const char* p = strchr(L, c); return p && c ? (int)(p - L) : -1;
}
static std::vector<Spawn> buildRound(int n, int mis = -1) {  // n from 1
    std::string s; std::vector<Spawn> out;
    if (mis >= 0) s = MI[mis].rd[tclamp(n, 1, MI[mis].rounds) - 1];
    else if (n <= NROUNDS) s = RD[n - 1].s;
    else {  // after round 150 it never ends: a growing budget spent on floats, with a boss every 15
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

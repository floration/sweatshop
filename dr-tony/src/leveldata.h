#pragma once
// Every level on the island: where it sits on the map, where its exits lead, and its set pieces in order (the pieces live in levels.h).
// style: G ground, A auto-scroll, W under water, T tower, B boss, C clinic.  crit: b blorb o frog s snail p puff h hedgehog k popper f moth z dozer
enum { TH_SHORE, TH_PANCAKE, TH_CAVE, TH_BAY, TH_ORCHARD, TH_PEAK, TH_JUNGLE, TH_COCOA, TH_MANOR, TH_WAIT, TH_CLOUD, TH_N };
struct LevelDef { const char *id, *name; int area; char style; int diff, mx, my; const char *next, *sec, *crit, *beats; };
static const char* const AREA_NAMES[11] = { "Sniffle Shores", "Pancake Meadows", "Crystal Cellar", "Bubble Bay", "Clockwork Orchard", "Pillow Peaks", "Jukebox Jungle", "Cocoa Crater", "Grumble Manor", "The Waiting Room", "Cloud Nine" };
static const LevelDef LEVELS[] = {
// Sniffle Shores
{ "a1", "Rise and Shine", 0, 'G', 0, 8, 65, "a2", "", "b", "fl cb gp hl fl lg ck st gp cb hl fl" },
{ "a2", "Bedside Manner", 0, 'G', 1, 12, 65, "a3", "a8", "bs", "cb sh fl gp lg s3 ck sh hl gs st fl" },
{ "a3", "Hop To It", 0, 'G', 1, 17, 65, "a4", "", "bo", "fl jl hl wl gp ck lg jl gs wl fl" },
{ "a4", "Low Tide, High Hopes", 0, 'G', 1, 17, 61, "a5", "a9", "bs", "wa fl gp wa s0 ck lg wa cb gs hl" },
{ "a5", "Sandcastle Rush", 0, 'G', 2, 21, 61, "a6", "", "bsh", "st fl mh cb gs ck st mv sh hl gp st" },
{ "a6", "The Prickly Path", 0, 'G', 2, 26, 61, "a7", "", "hb", "sp fl gp sp lg ck hl sp mh gs sp" },
{ "a7", "Big Blorb's Bungalow", 0, 'B', 0, 26, 56, "b1", "", "b", "" },
{ "a8", "The Red Clinic", 0, 'C', 0, 12, 60, "", "", "b", "fl cb gp lg fl" },
{ "a9", "Gull Gulch", 0, 'G', 2, 13, 56, "a10", "", "pf", "gs pf fl ft gp ck pf lg ft gs hl" },
{ "a10", "Message in a Bottle", 0, 'G', 3, 20, 56, "a7", "w1", "bko", "bm fl mh wl gs ck bm s1 jl gp ft hl" },
// Pancake Meadows
{ "b1", "Short Stack", 1, 'G', 2, 22, 46, "b2", "", "bo", "hl sy fl gp hl ck sy lg gs hl cb" },
{ "b2", "Syrup of Figs", 1, 'G', 2, 17, 46, "b3,b4", "", "bs", "sy fl sy gp sh ck hl sy mh fl gs" },
{ "b3", "Butterslide", 1, 'G', 2, 12, 46, "b5", "", "bh", "hl hl gp hl fl ck hl gs hl sp hl" },
{ "b4", "Frogs for Breakfast", 1, 'G', 2, 17, 42, "b6", "b9", "o", "wl fl jl gp wl ck s0 lg wl jl gs" },
{ "b5", "Waffle Iron", 1, 'G', 3, 8, 42, "b7", "", "bsk", "sm fl gp sm cb ck mv sm bm gs st" },
{ "b6", "Whisk Me Away", 1, 'G', 3, 21, 38, "b8", "", "pf", "mc gs fl mc pf ck mh mc gp ft hl" },
{ "b7", "Maple Mile", 1, 'G', 3, 8, 37, "b8", "b10", "bos", "gu fl sy gp gu ck s2 hl gu gs fl" },
{ "b8", "Batter Up", 1, 'G', 3, 15, 35, "b11", "", "bsf", "cn fl gp cn lg ck sh cn gs hl mh" },
{ "b9", "The Green Clinic", 1, 'C', 1, 24, 42, "", "", "o", "jl gp wl fl" },
{ "b10", "Honeycomb Hollow", 1, 'G', 4, 5, 32, "b11", "w2", "kfb", "tn bm ft gs tn ck bm s1 mf vn fl" },
{ "b11", "Griddle Ridge", 1, 'G', 4, 15, 30, "b12", "", "bhk", "lv gp sp lv mh ck hl lv mf gs st" },
{ "b12", "Sir Syrup's Stack", 1, 'B', 1, 21, 30, "c1", "", "b", "" },
// Crystal Cellar
{ "c1", "Cold Cellar", 2, 'G', 2, 26, 22, "c2", "", "bs", "tn fl gp tn sh ck lg tn gs st cb" },
{ "c2", "Shell Game", 2, 'G', 3, 22, 22, "c3", "", "s", "sh gp sh lg sh ck sh mh sh gs fl" },
{ "c3", "A Short Fuse", 2, 'G', 3, 17, 22, "c4", "c9", "kb", "bm tn gp bm fl ck s1 bm mv gs bm" },
{ "c4", "Glittermine", 2, 'G', 3, 12, 22, "c5,c6", "", "bfs", "mv gs tn mv fl ck mc cb mv gp lg" },
{ "c5", "Echo Echo", 2, 'G', 4, 7, 19, "c7", "", "fb", "ft tn gs ft mf ck tn ft vn gp st" },
{ "c6", "The Underground Lake", 2, 'W', 3, 12, 17, "c8", "", "", "8" },
{ "c7", "Stalactite Stomp", 2, 'G', 4, 7, 14, "c10", "", "bk", "sm tn sm gp bm ck sm mf sm gs st" },
{ "c8", "Lantern Lane", 2, 'G', 4, 17, 14, "c10", "d1", "sz", "dz tn sh dz gp ck s3 dz mh sh gs" },
{ "c9", "Pocketful of Rubies", 2, 'G', 3, 22, 17, "c11", "", "bko", "cb bm cb wl fl ck cb jl bm cb gp" },
{ "c10", "Up the Chimney", 2, 'T', 4, 12, 10, "c12", "", "b", "pvmb" },
{ "c11", "The Deep Freeze", 2, 'G', 4, 26, 14, "c12", "w3", "bh", "ic tn ic gp sp ck s0 ic mf ic gs" },
{ "c12", "Miss Mole's Hole", 2, 'B', 2, 17, 8, "e1", "", "b", "" },
// Bubble Bay
{ "d1", "Splash Landing", 3, 'G', 3, 36, 32, "d2", "", "bp", "wa fl wa gp pf ck wa lg wa gs hl" },
{ "d2", "Coral Corridor", 3, 'W', 3, 40, 32, "d3,d4", "", "", "9" },
{ "d3", "Bubble and Squeak", 3, 'G', 4, 45, 30, "d5", "", "pb", "pf gs wa pf mh ck pf gp wa pf fl" },
{ "d4", "Jelly Junction", 3, 'W', 4, 40, 37, "d6", "d9", "", "9j" },
{ "d5", "Puffed Up", 3, 'G', 4, 50, 30, "d7", "", "p", "pf pf ft gp pf ck mv pf mf pf gs" },
{ "d6", "Driftwood Dash", 3, 'G', 4, 44, 41, "d8", "", "bsf", "mf gp gu wa mf ck gs mf wa mh fl" },
{ "d7", "The Runaway Bed", 3, 'G', 4, 55, 33, "d10", "", "bh", "gu gp gu wa gu ck fl gu mh gu gs" },
{ "d8", "Undertow", 3, 'W', 5, 50, 42, "d10", "", "", "11j" },
{ "d9", "The Blue Clinic", 3, 'C', 2, 36, 40, "", "", "p", "wa pf gp mh fl" },
{ "d10", "Lighthouse Call", 3, 'T', 5, 55, 39, "d11", "w4", "p", "pmjw" },
{ "d11", "Admiral Bloat's Bath", 3, 'B', 3, 60, 36, "g1", "", "b", "" },
// Clockwork Orchard
{ "e1", "An Apple a Day", 4, 'G', 4, 38, 19, "e2", "", "bf", "hl cb mh fl gp ck lg cv gs hl mv" },
{ "e2", "Conveyor Orchard", 4, 'G', 4, 42, 19, "e3", "", "bs", "cv gp cv sh cv ck lg cv mh cv gs" },
{ "e3", "Approved, Denied", 4, 'G', 4, 46, 19, "e4,e5", "", "bk", "sm cv sm gp sm ck bm sm cv sm st" },
{ "e4", "Cog Fog", 4, 'G', 5, 46, 14, "e6", "", "fb", "mc gs mc ft mc ck fl mc mv mc gp" },
{ "e5", "Windfall", 4, 'G', 5, 51, 19, "e7", "e9", "bo", "mf wl mf gp jl ck s2 mf gs mf hl" },
{ "e6", "Beehive Yourself", 4, 'G', 5, 42, 10, "e8", "", "fkh", "ft bm ft sp gp ck ft mf vn ft gs" },
{ "e7", "Gear Shift", 4, 'G', 5, 56, 16, "e10", "", "bhs", "cv sp cv mc gp ck cv sm mh cv sp" },
{ "e8", "Tick Tock Tower", 4, 'T', 5, 47, 8, "e10", "", "f", "mcfp" },
{ "e9", "Cider House", 4, 'G', 5, 56, 21, "e11", "", "bkz", "tn dz cb bm lv ck tn wa dz gp cb" },
{ "e10", "Assembly Line", 4, 'A', 5, 54, 11, "e12", "", "b", "cv gp fl gs cv st gp lg cv fl gs" },
{ "e11", "Rotten to the Core", 4, 'G', 6, 61, 17, "e12", "w5", "hkb", "sp bm mf cn gs ck s1 sp cv mc sp gp" },
{ "e12", "Tick-Tock Rooster", 4, 'B', 4, 60, 10, "f1", "", "b", "" },
// Pillow Peaks
{ "f1", "Fresh Sheets", 5, 'G', 5, 72, 19, "f2", "", "bh", "ic gp ic hl ic ck gs ic mh ic fl" },
{ "f2", "Bless You!", 5, 'G', 5, 76, 19, "f3,f4", "", "bp", "wd fl wd gp wd ck lg wd gs wd hl" },
{ "f3", "Pillow Fort", 5, 'G', 5, 80, 16, "f5", "", "obk", "st bm wl ic st ck jl st bm gp st" },
{ "f4", "Snow Day", 5, 'G', 5, 80, 21, "f6", "f9", "sho", "ic sh ic sp ic ck s3 ic gs sh hl" },
{ "f5", "The Long Yawn", 5, 'G', 6, 85, 14, "f7", "", "zf", "dz ic dz gp ft ck dz wd dz gs mv" },
{ "f6", "Down Comforter", 5, 'G', 6, 86, 20, "f8", "", "hbs", "hl ic hl sp hl ck gs hl ic hl gp" },
{ "f7", "Feather Flurry", 5, 'G', 6, 91, 12, "f10", "", "pf", "wd pf wd ft mf ck wd mc pf wd gs" },
{ "f8", "Frostbite Lane", 5, 'G', 6, 92, 18, "f10", "f11", "bhk", "ic cn ic mf cn ck s0 ic sm ic gs" },
{ "f9", "The Yellow Clinic", 5, 'C', 3, 84, 24, "", "", "b", "ic wd gp ic" },
{ "f10", "Snore Tower", 5, 'T', 6, 97, 15, "f12", "", "p", "wpmi" },
{ "f11", "Cold Feet", 5, 'G', 6, 98, 20, "f12", "", "bh", "ic mf ic lv ic ck mh ic sp ic gs" },
{ "f12", "Nana Yeti's Nap", 5, 'B', 5, 102, 12, "g1", "", "b", "" },
// Jukebox Jungle
{ "g1", "Feel the Beat", 6, 'G', 5, 102, 30, "g2", "", "bo", "ba fl gp ba lg ck ba jl gs ba hl" },
{ "g2", "Vine Time", 6, 'G', 5, 98, 30, "g3", "", "bf", "vn gp vn ft lg ck vn mh vn gs fl" },
{ "g3", "Bongo Bounce", 6, 'G', 6, 93, 30, "g4,g5", "", "ob", "jl ba jl wl jl ck gp jl ba jl gs" },
{ "g4", "Steps in Time", 6, 'G', 6, 93, 35, "g6", "", "bh", "bb gp bb sp bb ck ba bb mf bb hl" },
{ "g5", "Parrot Parade", 6, 'G', 6, 88, 30, "g7", "g9", "fp", "ft ba ft pf vn ck s2 ft mc ba ft" },
{ "g6", "Canopy Conga", 6, 'G', 6, 98, 37, "g8", "", "bsk", "mz ba mz sh gp ck mz bm mz ba gs" },
{ "g7", "Mud Bath", 6, 'G', 6, 83, 33, "g8", "", "bz", "sy ba sy wa dz ck sy bb sy mh gs" },
{ "g8", "Off-Beat Creek", 6, 'G', 7, 93, 41, "g10", "", "bhf", "ba wa ba sp ba ck mv ba wa ba gp" },
{ "g9", "Tiki Tumble", 6, 'G', 7, 78, 37, "g11", "", "bko", "mf ba bm mf jl ck mf ba mf vn gs" },
{ "g10", "The Drum Tower", 6, 'T', 7, 98, 42, "g12", "", "b", "bjvb" },
{ "g11", "Call and Response", 6, 'G', 7, 84, 42, "g12", "w6", "bfh", "bb ft bb ba sp ck s3 ba mc bb gs" },
{ "g12", "DJ Toucan's Drop", 6, 'B', 6, 104, 42, "h1", "", "b", "" },
// Cocoa Crater
{ "h1", "Hot Cocoa", 7, 'G', 6, 104, 52, "h2", "", "bs", "lv gp lv fl lv ck mh lv gs lv st" },
{ "h2", "Flip Side", 7, 'G', 6, 100, 52, "h3,h4", "", "bo", "fa gp fa lg fa ck lv fa mh fa gs" },
{ "h3", "Marshmallow Hop", 7, 'G', 7, 96, 52, "h5", "", "bk", "mf lv mf bm mf ck lv mf mv lv gp" },
{ "h4", "Melting Point", 7, 'G', 7, 100, 57, "h6", "h9", "bh", "lv sp lv fa lv ck s0 lv mc lv sp" },
{ "h5", "Pepper Spray", 7, 'G', 7, 91, 52, "h7", "", "fk", "wd lv cn wd fa ck wd lv ft wd gs" },
{ "h6", "Mochaccino Canyon", 7, 'G', 7, 100, 62, "h8", "", "bsf", "gu lv gu fa gp ck gu lv gu mh lv" },
{ "h7", "Boiling Over", 7, 'A', 7, 86, 55, "h8", "", "b", "lv fl gp lv gs fa fl lv gp gs lv" },
{ "h8", "The Flip Tower", 7, 'T', 7, 91, 59, "h10", "", "h", "fpfm" },
{ "h9", "Sugar Rush", 7, 'G', 7, 105, 60, "h11", "", "bos", "gs mf gs jl gs ck gs sh mf gs gs" },
{ "h10", "Dutch Oven", 7, 'G', 8, 86, 62, "h12", "", "bhk", "sm lv sm fa cn ck lv sm bm lv sm" },
{ "h11", "Cinnamon Chimney", 7, 'T', 8, 100, 66, "h12", "", "k", "wmfc" },
{ "h12", "Eruption Day", 7, 'A', 8, 80, 62, "i1", "", "b", "fl gs lv gp st lv gs mf lv gs fl lv" },
// Grumble Manor
{ "i1", "No Visitors", 8, 'G', 7, 64, 56, "i2", "", "zb", "dz gp sm dz lg ck dz mh sm dz gs" },
{ "i2", "Tiptoe Hall", 8, 'G', 7, 60, 56, "i3,i4", "", "z", "dz dz tn dz gp ck dz cn dz sp gs" },
{ "i3", "The Grandfather Clock", 8, 'G', 8, 56, 54, "i5", "", "bf", "mc sm ba mc gp ck mc bb sm mc gs" },
{ "i4", "Cellar Dweller", 8, 'G', 8, 60, 61, "i6", "i7", "ksz", "bm tn sh lv dz ck s1 tn bm sm gs" },
{ "i5", "Portrait Gallery", 8, 'G', 8, 51, 54, "i8", "", "bh", "fa sp fa dz fa ck cn fa mf fa gp" },
{ "i6", "The Damp Wing", 8, 'W', 8, 55, 62, "i8", "", "", "12j" },
{ "i7", "Attic of Things", 8, 'G', 8, 64, 65, "i9", "", "bokp", "wl cb pf bm mv ck jl mz bm pf gs" },
{ "i8", "Kitchen Nightmares", 8, 'G', 8, 50, 60, "i10", "", "hbk", "cv lv cv sm sp ck cv cn lv cv sm" },
{ "i9", "Laundry Chute", 8, 'G', 8, 57, 67, "i11", "", "ph", "wd dr gu wd dr ck ic dr wd sp gu" },
{ "i10", "Bell Tower", 8, 'T', 9, 45, 58, "i12", "", "f", "bfcm" },
{ "i11", "The Back Garden", 8, 'G', 9, 49, 66, "i12", "", "ohf", "sp vn sp jl ft ck vn mf sp ba gs" },
{ "i12", "Everything Hurts", 8, 'G', 9, 43, 63, "i13", "", "bzhk", "lv ba dz fa sm ck cv mf wd bb sp gs" },
{ "i13", "Baron Grumbold", 8, 'B', 7, 38, 63, "", "", "b", "" },
// The Waiting Room: the normal exit is a door back to the island, the secret one goes deeper
{ "w1", "Take a Number", 9, 'G', 4, 8, 86, "b8", "w2", "bs", "fa ba gp mh cb ck s0 jl gs fl" },
{ "w2", "Old Magazines", 9, 'G', 5, 13, 82, "c7", "w3", "op", "wl pf mv gs jl ck s2 mc pf gp" },
{ "w3", "Hold Music", 9, 'G', 5, 19, 82, "e5", "w4", "bf", "ba bb gp ba ft ck s0 bb ba gs" },
{ "w4", "The Fish Tank", 9, 'G', 6, 24, 86, "f4", "w5", "pb", "wa pf wa mf wa ck s3 pf wa gs" },
{ "w5", "Paperwork", 9, 'G', 6, 29, 82, "g4", "w6", "bk", "sm cv cn sm gp ck s1 cv sm cn" },
{ "w6", "Now Serving 99", 9, 'G', 7, 35, 82, "h5", "z1", "bzh", "mf dz mc sp fa ck s2 wd mf gs" },
// Cloud Nine
{ "z1", "Second Opinion", 10, 'G', 8, 64, 86, "z2", "", "bhf", "mf ba gs mf sp mc ck fa gs mf wd ft gp" },
{ "z2", "Frog Olympics", 10, 'G', 8, 69, 82, "z3", "", "o", "jl wl jl mf wl gs ck jl mc jl wl jl gs" },
{ "z3", "Sleep Study", 10, 'G', 9, 75, 82, "z4", "", "zh", "dz sp dz sm dz cn ck dz mf dz ic dz gp" },
{ "z4", "Deep End", 10, 'W', 9, 80, 86, "z5", "", "", "14j" },
{ "z5", "Metronome", 10, 'G', 9, 86, 82, "z6", "", "fh", "bb ba bb ft ba bb ck ba mc bb ba sp ba" },
{ "z6", "Stat!", 10, 'A', 9, 92, 82, "z7", "", "b", "gs mf gp st gs lv mf gs gp lv gs mf gs" },
{ "z7", "Stairway to Better", 10, 'T', 9, 97, 86, "z8", "", "p", "bfwjc" },
{ "z8", "Clean Bill of Health", 10, 'G', 10, 103, 82, "", "", "bohkpfz", "sm lv ba mf fa cn sp wd ck mc bb gu dz jl cv pf gs mf lv" },
};
static const int NLEV = sizeof LEVELS / sizeof LEVELS[0];
// frames between beat-block swaps: one bar of that level's song (songs.h; the self test checks they agree)
static int levBeat(int li) { static const int B[11] = { 104, 108, 144, 99, 112, 140, 96, 108, 128, 120, 88 }; const LevelDef& d = LEVELS[li]; return d.style == 'T' ? 96 : d.style == 'B' ? (d.area == 8 ? 88 : 92) : B[d.area]; }
// stickers the solver could not reach where the builder put them, moved onto a path it has walked (written by the level lab)
struct StickFix { int lev, i, x, y; };
#if __has_include("stickfix.inc")
#include "stickfix.inc"
#else
static const StickFix STICKFIX[] = { { -1, 0, 0, 0 } };
#endif
static bool g_noFix = false;
static int levByIdN(const char* s, size_t n) { for (int i = 0; i < NLEV; i++) if (strlen(LEVELS[i].id) == n && !strncmp(LEVELS[i].id, s, n)) return i; return -1; }
static std::vector<int> levList(const char* s) { std::vector<int> v; while (*s) { const char* c = strchr(s, ','); size_t n = c ? c - s : strlen(s); int k = levByIdN(s, n); if (k >= 0) v.push_back(k); s += n; if (*s == ',') s++; } return v; }

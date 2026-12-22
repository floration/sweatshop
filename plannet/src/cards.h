// All the written content: questions, cards, pairs of cards that react, and endings.
// Story text can use $W (the world's name), $S (the people's name) and $B (what their bodies are like).
//
// Card art is a tiny drawing language on a 160 x 100 sheet. A letter, then numbers:
//   l polyline   c ring x y r   d disc x y r   o ellipse x y rx ry   a arc x y r from to (degrees, 90 is down)
//   s sunburst x y r rays   w wave x0 y x1 height bumps   h hatched ball x y r   t line thickness
//   e tilted ellipse x y rx ry degrees
//   k ink   r red   g gold   v green   b blue
#pragma once
#include "base.h"

enum { HEAT, ORDER, LIFE, MIND, STRIFE, CRAFT, NSTAT };
static const char* STAT_NAME[NSTAT] = {"Heat", "Order", "Life", "Mind", "Strife", "Craft"};
enum { T_FIRE, T_WATER, T_STONE, T_SONG, T_BLOOD, T_TOOL, NTAG };
static const char* TAG_NAME[NTAG] = {"Fire", "Water", "Stone", "Song", "Blood", "Tool"};

enum { RK_NONE, RK_AGE, RK_TAG, RK_ECHO, RK_STEADY };

enum : uint32_t {
  F_HEAVY = 1, F_TWIN = 2, F_DWARF = 4, F_HOLE = 8, F_OCEAN = 16, F_DESERT = 32, F_RING = 64, F_CLOSE = 128, F_MOON = 256, F_MOON2 = 512,
  F_ARMS = 1024, F_WINGS = 2048, F_SHELL = 4096, F_ROOTS = 8192, F_COAL = 16384
};

struct Question { int age; bool always; const char* text; };
static const Question QUESTIONS[] = {
  /* 0*/ {0, true, "How hard does everything pull on everything else?"},
  /* 1*/ {0, true, "What does time do?"},
  /* 2*/ {0, true, "What is matter allowed to do?"},
  /* 3*/ {1, false, "How do the stars burn?"},
  /* 4*/ {1, false, "There's a lot of dark between them. What do you do with it?"},
  /* 5*/ {1, false, "The first big star explodes. What comes out?"},
  /* 6*/ {1, false, "How do you arrange the galaxies?"},
  /* 7*/ {2, true, "Pick one world to watch closely."},
  /* 8*/ {2, false, "Give it some company in the sky."},
  /* 9*/ {2, false, "What falls on it?"},
  /*10*/ {2, false, "What's under the ground?"},
  /*11*/ {3, true, "Something is moving down there. What does it look like?"},
  /*12*/ {3, true, "How does life get along with itself?"},
  /*13*/ {3, false, "It's been comfortable for too long. Send something."},
  /*14*/ {3, false, "One kind is cleverer than the rest. What do you give it?"},
  /*15*/ {4, true, "What do they believe in?"},
  /*16*/ {4, false, "They find fire. What is it for?"},
  /*17*/ {4, false, "How do they share the land?"},
  /*18*/ {4, false, "One of them looks up and asks why. You whisper:"},
  /*19*/ {5, true, "They build engines. What do the engines eat?"},
  /*20*/ {5, true, "Now all of them can talk at once. What do they do with it?"},
  /*21*/ {5, true, "They're proud of their newest invention. What is it?"},
  /*22*/ {6, true, "You can't push them any further. What do they reach for?"},
};
static const int NQ = sizeof(QUESTIONS) / sizeof(QUESTIONS[0]);
static const int NAGE = 7;
static const int Q_FINAL = 22;

struct AgeInfo { const char* name; const char* when; };
static const AgeInfo AGES[NAGE] = {
  {"The Rules", "Before the first second"},
  {"The Fire", "200 million years in"},
  {"The Worlds", "9 billion years in"},
  {"The Living", "10 billion years in"},
  {"The Thinking", "13 billion years in"},
  {"The Making", "Ten thousand years later"},
  {"The Reaching", "Two hundred years later"},
};

struct Card {
  int q; const char* name; const char* desc; const char* story;
  int tag; int d[NSTAT];
  int rk, rt; int r[NSTAT];
  uint32_t flag;
  const char* art;
};
#define NORULE RK_NONE, 0, {0, 0, 0, 0, 0, 0}

static const Card CARDS[] = {
  // ------------------------------------------------------------------ the rules
  {0, "Gentle Pull", "Things drift together when they feel like it.",
   "Dust takes its time. Nothing is dragged anywhere, so whatever does gather gathers softly, and stays loose enough to change its mind.",
   T_STONE, {-1, 0, 1, 0, 0, 0}, RK_TAG, T_STONE, {0, 0, 1, 0, 0, 0}, 0,
   "h80 50 18 t.7 k a80 50 28 200 340 a80 50 28 20 160 a80 50 36 215 325 a80 50 36 35 145 r d36 38 3 d126 60 4 d52 76 2 d112 24 2"},
  {0, "Iron Grip", "Everything falls, and it falls hard.",
   "The first clouds collapse almost at once, squealing with heat. Space itself looks nervous about it.",
   T_STONE, {2, 1, 0, 0, 0, 0}, RK_AGE, 0, {1, 0, 0, 0, 0, 0}, F_HEAVY,
   "d80 50 15 t.8 l16 50 58 50 l144 50 102 50 l80 6 80 28 l80 94 80 72 l34 12 62 34 l126 12 98 34 l34 88 62 66 l126 88 98 66 r l50 45 58 50 50 55 l110 45 102 50 110 55 c80 50 19"},
  {0, "Long Arms", "Far things pull harder than near ones.",
   "Distant clouds reach for each other across nothing. Long threads of matter form, evenly spaced, like someone ruled them.",
   T_STONE, {0, 2, 0, 0, 0, 0}, RK_TAG, T_FIRE, {0, 1, 0, 0, 0, 0}, 0,
   "h26 50 13 h134 50 13 t.7 a80 130 96 238 302 a80 -30 96 58 122 r w42 50 118 5 5"},
  {0, "Lopsided Pull", "It pulls a bit more to the left. Nobody will ever explain why.",
   "Everything in the universe now leans. In thirteen billion years this will drive a great many clever people to drink.",
   T_SONG, {0, -2, 0, 1, 0, 0}, RK_TAG, T_SONG, {0, 0, 0, 1, 0, 0}, 0,
   "l24 78 136 62 h52 58 15 t.8 l98 20 74 34 l100 32 80 42 l118 30 96 46 r l80 26 74 34 84 34 t1.4 l132 62 126 40"},
  {0, "Shy Gravity", "It gets weaker when somebody is looking.",
   "It works perfectly until it's observed. You watch an apple's worth of dust hover, embarrassed, and politely look away.",
   T_TOOL, {-1, -1, 0, 2, 0, 0}, RK_TAG, T_TOOL, {0, 0, 0, 0, 0, 1}, 0,
   "a46 60 32 215 325 a46 20 32 35 145 c46 40 8 d46 40 3 r d116 34 9 t.7 k l116 50 116 62 l108 48 108 56 l124 48 124 56 l92 82 140 82"},

  {1, "One Way Only", "Time runs forward and things wear out.",
   "You start the clock and find you haven't built a way to stop it. Everything that exists is now, very slightly, on its way out.",
   T_FIRE, {0, 0, 1, 0, 0, 0}, RK_AGE, 0, {0, -1, 1, 0, 0, 0}, 0,
   "l56 14 104 14 l56 86 104 86 l62 14 62 28 80 50 62 72 62 86 l98 14 98 28 80 50 98 72 98 86 r l80 50 80 74 d80 78 6 d73 82 4 d87 82 4"},
  {1, "Echoes", "Time repeats itself a little.",
   "Every important moment now happens, and then happens again more quietly. You say hello to the universe. It says hello, hello.",
   T_SONG, {0, 0, 0, 0, 0, 0}, RK_ECHO, 0, {0, 0, 0, 0, 0, 0}, 0,
   "r d38 50 7 k a38 50 20 300 420 a38 50 34 305 415 t.8 a38 50 48 310 410 a38 50 62 317 403 t.6 a38 50 76 324 396 a38 50 90 330 390"},
  {1, "Slow Morning", "Time starts late and doesn't hurry.",
   "The first second takes about a million years. Everything gets a long, quiet stretch to cool off and settle in.",
   T_WATER, {-1, 0, 1, 0, 0, 0}, RK_TAG, T_WATER, {0, 0, 0, 0, -1, 0}, 0,
   "l14 66 146 66 r a80 66 22 180 360 k t.8 l80 34 80 22 l52 44 42 34 l108 44 118 34 t.7 w24 76 136 2 6 w40 85 120 2 4"},
  {1, "Loose Clock", "Time runs at different speeds in different places.",
   "In one corner a star has already died of old age. Next to it, the same Tuesday has been going on since you started.",
   T_TOOL, {0, -1, 0, 1, 0, 0}, RK_TAG, T_TOOL, {0, 0, 0, 1, 0, 0}, 0,
   "c50 48 26 l50 48 50 30 l50 48 62 54 t.8 c112 34 14 l112 34 112 25 l112 34 104 34 c116 76 10 r l116 76 120 69 l116 76 110 78"},
  {1, "Round Time", "Whatever happens comes round again.",
   "Seasons arrive before there's anything to have seasons. The universe swings out, swings back, and never swings too far.",
   T_STONE, {0, 0, 0, 0, 0, 0}, RK_STEADY, 0, {0, 0, 0, 0, 0, 0}, 0,
   "a80 50 32 -60 240 r l53 21 67 20 63 33 k d80 82 4 d48 50 4 d112 50 4 t.7 c80 50 14"},

  {2, "Sticky Atoms", "They like holding hands.",
   "Atoms pair off, then form chains, then rings, then small, needy clumps. Some of the clumps already look like they want something.",
   T_WATER, {0, 0, 1, 0, 0, 0}, RK_TAG, T_WATER, {0, 0, 1, 0, 0, 0}, 0,
   "h50 38 12 h84 58 12 h116 34 10 t1.4 l61 44 73 51 l94 51 108 41 r d50 78 6 l53 70 74 64 d130 66 5 l126 62 120 43"},
  {2, "Rare Metals", "Good stuff exists, but you have to cook it.",
   "Nothing heavy comes for free. The useful atoms will only be made in the middle of something terrible.",
   T_TOOL, {1, 0, 0, 0, 0, 0}, RK_TAG, T_FIRE, {0, 0, 0, 0, 0, 1}, 0,
   "l50 40 66 22 96 22 112 40 80 84 50 40 112 40 t.7 l66 22 72 40 80 84 88 40 96 22 g s32 26 8 8 s130 66 6 8"},
  {2, "Matter Remembers", "Every atom keeps a note of where it's been.",
   "Nothing is ever quite forgotten. If something gets hurt here, the dust it turns into will know about it.",
   T_SONG, {0, 1, 0, 1, 0, 0}, RK_TAG, T_BLOOD, {0, 0, 0, 1, 0, 0}, 0,
   "c80 50 34 t.8 c80 50 26 c80 50 18 c80 50 10 r d80 50 3 k t.7 l14 50 46 50 l114 50 146 50"},
  {2, "Leftover Antimatter", "There's a bit left over. Try not to touch it.",
   "Every so often a perfectly ordinary pebble meets its opposite and both of them become a very bright afternoon.",
   T_FIRE, {1, -1, 0, 0, 0, 1}, RK_AGE, 0, {0, 0, 0, 0, 1, 1}, 0,
   "h42 50 17 c118 50 17 t1.3 l110 50 126 50 r s80 50 15 12"},
  {2, "Matter Gets Bored", "Nothing stays one thing for long.",
   "Rock tries being water. Water tries being smoke. None of it is finished, which turns out to be a good way to start.",
   T_WATER, {0, -1, 2, 0, 0, 0}, RK_TAG, T_SONG, {0, 0, 1, 0, 0, 0}, 0,
   "l20 66 32 34 52 34 62 66 20 66 t.8 r l70 50 98 50 l91 43 98 50 91 57 k c122 56 14 a122 42 14 180 360 l108 42 108 56 l136 42 136 56"},

  // ------------------------------------------------------------------ the fire
  {3, "Big Bright Stars", "They live fast and throw things when they die.",
   "They burn blue and furious and last about as long as a good idea. When they go, they go loudly, and metal rains out across the dark.",
   T_FIRE, {2, 0, 0, 0, 0, 1}, NORULE, 0, "g s80 50 24 20 k c80 50 24 t.7 c80 50 17 d28 22 2 d134 80 2 d26 78 2"},
  {3, "Small Patient Stars", "Dim, red, and in no rush at all.",
   "They sip their fuel. A trillion years from now they'll still be on, like a hall light someone left for the kids.",
   T_FIRE, {-1, 1, 1, 0, 0, 0}, NORULE, F_DWARF, "r d80 50 9 k t.7 c80 50 14 r d30 30 4 d126 26 5 d118 78 4 d42 76 5 k c30 30 7 c126 26 8 c118 78 7 c42 76 8"},
  {3, "Stars in Pairs", "Nobody has to be alone up there.",
   "They circle each other for company. Any world caught between them gets two sunsets and very confusing weather.",
   T_FIRE, {1, -1, 1, 0, 0, 0}, NORULE, F_TWIN, "g s56 46 14 12 r s108 58 10 10 k t.7 o82 52 58 30"},
  {3, "Stars That Hum", "Each one holds a single note.",
   "It's too low for anything to hear. Still, the dust falls into neat rows around each one, as if it were listening.",
   T_SONG, {0, 1, 0, 1, 0, 0}, NORULE, 0, "g d80 50 11 k t.8 w12 50 60 9 4 w100 50 148 9 4 t.6 w12 32 148 5 9 w12 68 148 5 9"},

  {4, "Leave It Dark", "Dark is fine. Dark is honest.",
   "You leave it alone. It's cold and enormous, and anything that ever looks into it will have to think of something to say.",
   T_STONE, {-1, 0, 0, 2, 0, 0}, NORULE, 0, "d80 50 36 g d42 18 2 d128 28 2 d30 74 2 d136 78 2 k t.7 c80 50 41"},
  {4, "Fill It with Dust", "Messy, but useful.",
   "You sweep everything left over into the gaps. It drifts, clumps, and starts quietly inventing chemistry.",
   T_STONE, {0, -1, 2, 0, 0, 0}, NORULE, 0, "t.8 a50 56 18 160 380 a80 42 22 180 370 a112 56 18 170 400 l32 66 130 66 d44 80 2 d62 86 3 d84 78 2 d102 86 2 d118 78 3 r d72 54 4 d98 58 3"},
  {4, "Hide Something in It", "For later. Don't tell anyone.",
   "You tuck a small, impossible thing behind a cloud where nobody should ever find it. Then you leave a very faint trail.",
   T_SONG, {0, -1, 0, 2, 0, 0}, NORULE, 0, "l56 44 104 44 104 78 56 78 56 44 a80 44 24 180 360 l56 56 104 56 r d80 60 5 l80 62 80 71 k t.6 l20 20 32 26 l40 30 48 34 l128 88 140 92"},
  {4, "Hang Lanterns", "A light on every long road.",
   "You leave bright markers at even distances. Nothing needs them yet. It just looks friendlier.",
   T_FIRE, {1, 0, 0, 1, 0, 0}, NORULE, 0, "t.8 l10 14 150 14 l38 14 38 34 l80 14 80 46 l122 14 122 34 g d38 44 8 d80 57 9 d122 44 8 k c38 44 11 c80 57 12 c122 44 11"},

  {5, "Gold and Iron", "Heavy, shiny, and very hard to share.",
   "The star's last breath is metal. It cools into flakes and drifts off, looking for something to be the inside of.",
   T_TOOL, {1, 0, 0, 0, 0, 2}, NORULE, 0, "l30 76 44 56 82 56 96 76 30 76 g l66 52 78 34 112 34 126 52 66 52 k t.8 l100 76 112 58 138 58 146 76 100 76 g s36 28 7 8"},
  {5, "Salt and Water", "Enough for a few good oceans.",
   "Steam blows out across the dark, freezes into dirty snowballs, and heads off to become somebody's sea.",
   T_WATER, {-1, 0, 2, 0, 0, 0}, NORULE, 0, "b w20 70 140 5 6 w20 82 140 5 6 k l80 12 66 38 a80 44 15 -25 205 l94 38 80 12 t.7 a80 44 8 60 150"},
  {5, "A Black Hole", "It isn't empty. It's full.",
   "The star falls through its own floor. Everything nearby lines up and starts going around it, very politely.",
   T_STONE, {-1, 2, 0, 0, 0, 0}, NORULE, F_HOLE, "d80 50 15 r o80 50 52 13 k t.7 o80 50 62 18 o80 50 42 9 c80 50 21"},
  {5, "More Explosions", "One wasn't enough.",
   "It sets off its neighbor, which sets off the next. For a while the whole galaxy goes like a dropped box of matches.",
   T_FIRE, {3, -1, 0, 0, 0, 1}, NORULE, 0, "r s52 40 14 12 g s104 56 17 14 r s122 22 8 10 g s40 80 7 10 k d52 40 4 d104 56 5"},

  {6, "Tidy Spirals", "Everything in its lane.",
   "The galaxies turn like well-kept clocks. You line up a few more than you need to because it's satisfying.",
   T_STONE, {0, 2, 0, 0, 0, 0}, NORULE, 0, "g d80 50 6 k a88 50 14 180 360 a80 50 22 0 180 a92 50 34 180 330 a72 50 14 0 180 a80 50 22 180 360 a68 50 34 0 150"},
  {6, "The Big Crash", "Aim two of them at each other.",
   "It takes a billion years and nobody hits anybody. The arms tear into long bright ribbons, and new stars catch all along them.",
   T_BLOOD, {2, -1, 1, 0, 1, 0}, NORULE, 0, "a56 44 20 90 330 a56 44 11 60 300 r d56 44 4 k a106 58 20 -90 150 a106 58 11 -120 120 r d106 58 4 g s81 51 8 10"},
  {6, "Far Apart", "Give everybody some space.",
   "You push them out until each one is a smudge to all the others. It's peaceful. It's also a long way to anywhere.",
   T_STONE, {-2, 1, 0, 1, 0, 0}, NORULE, 0, "t.8 o24 22 11 4 o136 26 9 4 o30 82 9 3 o134 80 12 4 t.6 l64 50 40 34 l96 50 120 34 l66 58 44 74 l94 58 118 72 r d80 52 3"},
  {6, "One Long Thread", "String them together.",
   "You run a single filament through all of them. Tug one end and, a few billion years later, the other end wiggles.",
   T_SONG, {0, 1, 1, 0, 0, 0}, NORULE, 0, "r w10 50 150 18 3 k d22 68 6 d45 32 6 d68 68 7 d92 32 6 d115 68 6 d138 32 6"},

  // ------------------------------------------------------------------ the worlds
  {7, "The Wet One", "Mostly ocean, a bit of beach.",
   "You choose $W, a blue marble that never quite stops raining. Things keep dissolving in it, and then not entirely dissolving.",
   T_WATER, {-1, 0, 2, 0, 0, 0}, NORULE, F_OCEAN, "c80 50 34 b w50 40 110 3 5 w47 50 113 3 5 w50 60 110 3 5 w57 70 103 3 4 v d74 27 6 d84 29 5"},
  {7, "The Dry One", "Red sand, good bones.",
   "You choose $W, all rust and wind. It isn't kind, but everything it owns is lying right there on the surface.",
   T_STONE, {1, 1, 0, 0, 0, 1}, NORULE, F_DESERT, "c80 50 34 r w47 56 113 4 1.5 w51 66 109 3 1.5 w60 76 100 2 1 k t.7 l60 32 88 32 l70 40 104 40 d94 48 3 d68 47 2"},
  {7, "The One with Rings", "You like how it looks.",
   "You choose $W for its rings. Whoever lives there will grow up under a stripe across the sky and assume it means something.",
   T_SONG, {0, 1, 1, 1, 0, 0}, NORULE, F_RING, "h80 50 21 g o80 50 56 12 k t.7 o80 50 62 15 o80 50 48 9"},
  {7, "The One Too Close", "Warm. Very warm.",
   "You choose $W, which hugs its star far tighter than is wise. The rocks sweat. The puddles are extremely busy.",
   T_FIRE, {2, -1, 2, 0, 0, 0}, NORULE, F_CLOSE, "g s34 50 26 18 k h112 50 15 r t.8 w66 40 92 2 3 w66 50 92 2 3 w66 60 92 2 3"},

  {8, "One Large Moon", "It drags the sea up and down.",
   "Twice a day the ocean climbs onto the land for a look around. Eventually a few things get left behind and make the best of it.",
   T_WATER, {0, 1, 2, 0, 0, 0}, NORULE, F_MOON, "h80 32 20 b w16 72 144 7 4 w16 84 144 5 5 k t.6 l80 56 80 64"},
  {8, "Two Small Moons", "They're always racing.",
   "One laps the other every nine days. It makes the tides ridiculous and the nights worth staying up for.",
   T_SONG, {0, -1, 1, 1, 0, 0}, NORULE, F_MOON2, "h50 38 12 h112 26 8 t.7 a80 100 74 220 320 k d26 20 2 d80 12 2 d144 24 2 r l128 49 137 52 135 42"},
  {8, "No Moon", "Quiet nights.",
   "The nights are properly dark and the axis wobbles like a drunk. Anything that lives here had better learn to adapt.",
   T_STONE, {-1, -1, 1, 0, 0, 1}, NORULE, 0, "l12 78 148 78 t.6 c80 36 20 r t1.2 l66 22 94 50 k d30 24 2 d44 48 2 d124 20 2 d134 50 2"},
  {8, "A Visitor", "A comet that keeps coming back.",
   "Every ninety years it passes close and drops off a little ice, a little carbon, and once, a crater the size of a country.",
   T_BLOOD, {1, -1, 2, 0, 1, 0}, NORULE, 0, "r d114 34 9 k t.8 l104 38 20 72 l106 42 34 84 l102 32 26 54 t.6 l100 36 60 50 c114 34 14"},

  {9, "Ordinary Rain", "Just water. Lots of it.",
   "It rains for four thousand years without a break. When it finally stops, there are rivers, and something green is sulking in one.",
   T_WATER, {-1, 0, 2, 0, 0, 0}, NORULE, 0, "a56 38 15 150 330 a82 28 19 190 350 a108 38 15 210 390 l46 48 116 48 b l54 58 48 76 l72 58 66 76 l90 58 84 76 l108 58 102 76 l62 80 58 92 l98 80 94 92"},
  {9, "Rocks", "They bring presents.",
   "Each one lands like an insult, and leaves behind iron, sugar, and a nice deep hole for things to hide in.",
   T_BLOOD, {1, -1, 1, 0, 0, 1}, NORULE, 0, "l10 82 54 82 64 90 96 90 106 82 150 82 r d80 60 8 k t.8 l86 50 108 14 l92 54 118 22 d38 34 5 l42 29 56 10 d128 56 4 l131 52 140 38"},
  {9, "Constant Lightning", "The sky won't leave the sea alone.",
   "It hits the same warm puddle nine million times. On the nine million and first, the puddle twitches.",
   T_FIRE, {1, 0, 2, 0, 0, 0}, NORULE, 0, "g t1.6 l84 8 62 46 84 46 64 80 t1 l118 14 106 38 118 38 108 58 l40 18 32 40 42 40 36 56 b w20 88 140 4 6"},
  {9, "Nothing at All", "A clear sky, forever.",
   "No weather. No surprises. Every footprint that will ever be made here is going to last.",
   T_STONE, {0, 2, -1, 1, 0, 0}, NORULE, 0, "l10 74 150 74 g c80 34 12 k d56 82 2 d64 85 2 d72 82 2 d80 85 2 d88 82 2 d96 85 2"},

  {10, "Fire", "The mountains are doors.",
   "Now and then the ground opens and gives something back. The ash is awful for a week and marvelous for a thousand years.",
   T_FIRE, {2, 0, 1, 0, 0, 1}, NORULE, 0, "l24 84 66 34 94 34 136 84 24 84 r l72 34 70 14 l80 34 80 8 l88 34 92 14 d62 18 3 d100 20 3 t1.3 l80 36 76 52 84 64 78 82"},
  {10, "Coal and Oil", "Old sunshine, buried.",
   "Whole forests lie down and are pressed into black glass. You mark the spot and hope nobody finds it too soon.",
   T_TOOL, {1, 0, 0, 0, 0, 2}, NORULE, F_COAL, "l10 32 150 32 d40 66 11 d66 74 9 d92 64 12 d120 74 10 t.7 l10 46 150 46 l10 90 150 90 v l40 32 40 18 l34 22 40 18 46 22 l112 32 112 20 l107 24 112 20 117 24"},
  {10, "Caves", "Somewhere to be when it's raining.",
   "Miles of quiet rooms. They keep their temperature, they keep their shape, and they keep whatever anyone draws in them.",
   T_STONE, {0, 0, 1, 2, 0, 0}, NORULE, 0, "l12 86 24 50 48 22 80 14 112 22 136 50 148 86 a80 86 34 180 360 t.8 l60 58 60 68 l72 52 72 66 l88 52 88 62 r d80 78 4"},
  {10, "A Warm Sea", "Under the ice, under the rock.",
   "It has never seen a star. It's as warm as a bath, and it has been left alone with its thoughts for a very long time.",
   T_WATER, {0, 1, 2, 0, 0, 0}, NORULE, 0, "l10 24 150 24 l10 34 150 34 b w10 52 150 4 7 w10 66 150 4 7 w10 80 150 4 7 r d80 90 5 t.7 l80 82 80 74 l72 84 68 76 l88 84 92 76"},

  // ------------------------------------------------------------------ the living
  {11, "Many Arms", "Good for hugging and for theft.",
   "They come up out of the shallows, all elbows. They can hold four things at once and usually are.",
   T_WATER, {0, 0, 1, 1, 0, 1}, NORULE, F_ARMS, "a80 34 18 180 360 l62 34 62 46 l98 34 98 46 l62 46 40 56 34 78 l68 48 56 66 58 86 l76 48 74 88 l86 48 90 88 l92 48 106 66 102 86 l98 46 120 56 126 78 r d73 36 3 d87 36 3"},
  {11, "Wings", "The whole sky, for free.",
   "They're up before breakfast and hard to keep track of. From up there the world looks like one place, which will matter later.",
   T_SONG, {0, -1, 1, 2, 0, 0}, NORULE, F_WINGS, "l80 58 60 34 30 28 12 40 l80 58 100 34 130 28 148 40 t.8 l12 40 44 44 80 58 l148 40 116 44 80 58 r d80 54 5 k l80 58 80 74 l74 80 80 74 86 80"},
  {11, "Shells", "Bring your house with you.",
   "Slow, tidy, and very hard to argue with. They measure everything twice because they've got the time.",
   T_STONE, {0, 1, 1, 0, 0, 1}, NORULE, F_SHELL, "a80 66 36 180 360 l36 66 124 66 t.8 a80 66 24 180 360 a80 66 12 180 360 l80 30 80 54 l55 41 63 49 l105 41 97 49 r a126 60 8 200 440 d129 58 2 k l52 66 48 76 l106 66 110 76"},
  {11, "Roots", "They'd rather stay put.",
   "They walk, but only when it's worth it. Mostly they stand in the light together, passing news along underground.",
   T_WATER, {-1, 1, 3, 0, 0, 0}, NORULE, F_ROOTS, "l80 14 80 58 v a66 26 13 90 330 a94 26 13 210 450 a80 18 11 180 360 k l10 58 150 58 t.8 l80 58 58 72 40 88 l80 58 80 92 l80 58 102 72 122 88 l68 66 64 90 l92 66 98 90"},

  {12, "Everybody Eats Somebody", "It keeps you sharp.",
   "Everything grows teeth, and then everything grows reasons. Nobody here is stupid for long.",
   T_BLOOD, {0, -1, 0, 2, 2, 0}, RK_TAG, T_BLOOD, {0, 0, 0, 1, 0, 0}, 0,
   "a80 50 34 200 340 a80 50 34 20 160 l48 40 56 50 64 38 72 50 80 38 88 50 96 38 104 50 112 40 l48 60 56 52 64 64 72 52 80 64 88 52 96 64 104 52 112 60 r d80 50 2"},
  {12, "Everybody Shares", "It's slower. It lasts.",
   "The big ones carry the small ones, and the small ones clean the big ones' teeth. Nobody planned it. Well, you did.",
   T_SONG, {0, 1, 1, 0, 0, 0}, RK_TAG, T_SONG, {0, 0, 0, 0, -1, 0}, 0,
   "a62 50 22 -40 220 a98 50 22 -40 220 v d80 30 7 k t.8 l80 38 80 50 l30 80 130 80 l44 88 116 88"},
  {12, "Everybody Hides", "The best plan is not being noticed.",
   "The forests look empty and aren't. Everyone has learned to think two moves ahead and breathe very quietly.",
   T_STONE, {0, 0, 0, 2, 0, 0}, RK_TAG, T_STONE, {0, 0, 0, 1, 0, 0}, 0,
   "v l24 90 40 30 56 90 l50 90 70 18 90 90 l84 90 104 30 124 90 l112 90 128 44 144 90 r d66 66 3 d74 66 3 d100 70 2 d107 70 2"},
  {12, "Everybody Copies", "Good ideas get around.",
   "One of them cracks a nut with a rock. By sunset the whole coast is doing it, and someone's already doing it better.",
   T_TOOL, {0, 0, 1, 1, 0, 0}, RK_TAG, T_TOOL, {0, 0, 0, 0, 0, 1}, 0,
   "c36 40 10 l36 50 36 74 l24 60 48 60 r t.8 c80 40 10 l80 50 80 74 l68 60 92 60 k t.6 c124 40 10 l124 50 124 74 l112 60 136 60 t.8 l50 88 66 88 l94 88 110 88"},

  {13, "Ice", "A long winter. A very long one.",
   "The seas shut like lids. Whoever's left has huddled together, planned for tomorrow, and learned to sew.",
   T_WATER, {-2, 0, -1, 2, 0, 0}, NORULE, 0, "b t1.3 l80 12 80 88 l47 31 113 69 l113 31 47 69 t.9 l72 18 80 26 88 18 l72 82 80 74 88 82 l48 42 58 37 55 26 l112 58 102 63 105 74 l105 26 102 37 112 42 l55 74 58 63 48 58"},
  {13, "Volcanoes", "All of them. Same week.",
   "The sky goes orange and stays that way. What crawls out afterward is tougher, and knows what obsidian is for.",
   T_FIRE, {2, 0, -1, 1, 0, 1}, NORULE, 0, "l10 84 36 46 48 46 74 84 l58 62 76 32 92 32 116 74 l98 84 118 50 130 50 150 84 r l42 46 40 26 l84 32 84 8 l78 32 72 14 l90 32 97 14 l124 50 126 28"},
  {13, "A New Disease", "Small, and very friendly.",
   "It takes one in three. The rest become extremely interested in how bodies work, and in whose fault it was.",
   T_BLOOD, {0, -1, -1, 2, 1, 0}, NORULE, 0, "r c80 50 20 t.9 l80 30 80 16 l80 70 80 84 l60 50 46 50 l100 50 114 50 l66 36 56 26 l94 36 104 26 l66 64 56 74 l94 64 104 74 k d74 46 3 d86 44 2 d84 58 4 d24 30 3 d136 72 3"},
  {13, "Call It Off", "Let them have this one.",
   "You put the asteroid back. They have a good summer and never find out. It's one of the nicer things you've done.",
   T_SONG, {0, 1, 2, -1, 0, 0}, NORULE, 0, "v l40 84 40 60 a40 50 12 90 450 l72 84 72 66 a72 57 10 90 450 k l10 84 150 84 d126 26 9 r t.8 l112 34 96 44 l96 36 96 44 105 45"},

  {14, "Hands", "Or something that does the job.",
   "It picks up a rock, looks at it for a while, and hits a different rock. You feel a chill for reasons you can't place.",
   T_TOOL, {0, 0, 0, 1, 0, 2}, NORULE, 0, "l62 88 62 62 48 48 44 36 l62 60 62 18 l73 54 73 12 l84 54 84 14 l95 58 95 24 l95 56 95 72 88 88 t.7 l66 70 90 66 r t1 c128 34 9 l118 50 138 50"},
  {14, "Fear of the Dark", "It'll keep them close together.",
   "They sit in a ring with their backs touching and make up names for the noises. Some of the names stick.",
   T_BLOOD, {0, 0, 0, 2, 1, 0}, NORULE, 0, "g d80 66 5 k t.8 c62 74 5 c98 74 5 c70 84 5 c90 84 5 r d30 26 3 d40 26 3 d118 20 3 d128 20 3 d138 52 2 d145 52 2 d16 56 2 d23 56 2"},
  {14, "A Long Childhood", "Years and years of asking why.",
   "The young ones can't do anything useful for ages, so somebody has to sit with them. That's when the talking starts.",
   T_SONG, {0, 0, 1, 2, -1, 0}, NORULE, 0, "c62 32 12 l62 44 62 78 l62 54 92 60 c104 54 8 l104 62 104 80 l104 66 92 60 g t.8 s128 26 6 8 k l30 88 134 88"},
  {14, "Dreams", "Something to do at night.",
   "It wakes up shouting about a place that doesn't exist. By noon it has drawn a map of it.",
   T_SONG, {0, -1, 0, 3, 0, 0}, NORULE, 0, "a40 70 16 180 360 l22 70 60 70 t.8 d64 52 3 d74 44 4 c110 32 26 g s104 28 6 8 b w96 44 126 2 3 r l116 34 122 22 128 34 116 34"},

  // ------------------------------------------------------------------ the thinking
  {15, "Somebody Upstairs", "They're not wrong.",
   "The $S build tall things and put a chair at the top, facing up. It's for you. You're touched, and a little worried.",
   T_SONG, {0, 1, 0, 1, 1, 0}, RK_TAG, T_SONG, {0, 1, 0, 0, 0, 0}, 0,
   "l52 88 62 36 98 36 108 88 l44 88 116 88 t.8 l58 54 102 54 l55 70 105 70 g s80 16 8 12 k l80 36 80 28"},
  {15, "Their Own Tribe", "Us, and then the others.",
   "The $S on one side of the river agree about everything, and especially about the $S on the other side.",
   T_BLOOD, {0, 0, 0, 0, 1, 1}, RK_AGE, 0, {0, 0, 0, 0, 1, 1}, 0,
   "l36 88 36 14 r l36 16 64 24 36 34 k l124 88 124 14 b l124 16 96 24 124 34 k w66 88 94 3 2 w66 78 94 3 2 w66 68 94 3 2 l10 88 60 88 l100 88 150 88"},
  {15, "Counting", "Numbers don't take sides.",
   "The $S count the sheep, then the stars, then the days until an eclipse. They're right to the minute. Everyone's a bit frightened.",
   T_TOOL, {0, 0, 0, 1, 0, 1}, RK_TAG, T_TOOL, {0, 0, 0, 0, 0, 1}, 0,
   "l34 14 34 88 l126 14 126 88 t.7 l34 28 126 28 l34 46 126 46 l34 64 126 64 l34 82 126 82 r d50 28 5 d62 28 5 d110 28 5 d50 46 5 d98 46 5 d110 46 5 d50 64 5 d62 64 5 d74 64 5 d86 82 5 d110 82 5"},
  {15, "Being Kind", "Hard to prove. Works anyway.",
   "The $S decide you should feed strangers. There's no good argument for it, and within a century nobody can imagine not doing it.",
   T_SONG, {0, 0, 1, 0, -1, 0}, RK_AGE, 0, {0, 0, 0, 0, -1, 0}, 0,
   "a80 54 34 0 180 l40 54 120 54 r d66 46 7 g d82 44 8 v d98 47 6 k t.8 l64 88 96 88 l68 30 72 20 l80 26 84 16 l92 30 96 20"},

  {16, "Cooking", "Dinner gets much better.",
   "Meals take ten minutes now instead of six hours. The $S use the spare time to talk, and then to think of things to talk about.",
   T_FIRE, {0, 0, 0, 2, -1, 0}, NORULE, 0, "a80 46 28 0 180 l46 46 114 46 r l66 90 70 78 74 90 l78 90 82 76 88 90 k t.7 l68 38 64 26 70 14 l82 38 78 26 84 14 l96 38 92 26 98 14"},
  {16, "Smelting", "Rock, but better.",
   "Someone leaves the right rock in the wrong fire. By evening the $S have a blade, a bell, and a serious cough.",
   T_TOOL, {1, 0, -1, 0, 0, 3}, NORULE, 0, "l46 88 52 30 88 30 94 88 46 88 r a70 88 12 180 360 g t1.4 l94 74 114 74 114 86 144 86 k t.8 l60 30 58 16 l78 30 82 14 l50 48 90 48 l48 66 92 66"},
  {16, "Burning the Neighbors", "It's right there, and so are they.",
   "It works the first time, which is the worst thing that could have happened.",
   T_BLOOD, {1, 0, -1, 0, 3, 1}, NORULE, 0, "l24 88 24 56 44 38 64 56 64 88 l96 88 96 56 116 38 136 56 136 88 l10 88 150 88 r l100 38 104 18 112 32 118 8 124 30 132 18 132 40 t.8 l108 88 112 68 118 78 124 64 128 88"},
  {16, "Telling Stories", "Everyone sits nearer to it.",
   "The $S make the fire bigger so more people can hear. One story is about you. They've given you a beard.",
   T_SONG, {0, 0, 0, 2, -1, 0}, NORULE, 0, "r l70 84 74 60 80 70 86 50 90 84 k c34 66 7 l34 73 34 88 c126 66 7 l126 73 126 88 c54 72 6 c106 72 6 t.7 a80 42 40 210 330 a80 42 30 215 325 g s80 22 5 8"},

  {17, "Walls", "Good, thick ones.",
   "Inside the wall the $S feel safe. They also feel, for the first time, that there's an outside.",
   T_STONE, {0, 2, 0, 0, 1, 1}, NORULE, 0, "l10 84 10 36 26 36 26 44 40 44 40 36 56 36 56 44 104 44 104 36 120 36 120 44 134 44 134 36 150 36 150 84 10 84 t.7 l10 58 150 58 l10 71 150 71 l40 44 40 58 l80 44 80 58 l120 44 120 58 l60 58 60 71 l100 58 100 71 r a80 84 11 180 360"},
  {17, "Markets", "Everything has a price.",
   "The $S learn six languages and forty kinds of handshake. It turns out you can't sell a pot to someone you've just robbed.",
   T_TOOL, {0, 0, 0, 1, 0, 2}, NORULE, 0, "l80 12 80 80 l58 88 102 88 l80 80 80 88 l38 26 122 26 t.8 l38 26 24 56 52 56 38 26 l122 26 108 48 136 48 122 26 g d34 50 4 d42 50 4 r d122 42 5"},
  {17, "One Crown", "Somebody has to be in charge.",
   "One of the $S puts on a hat, and everyone else has to stand differently. It's very efficient. It's not very nice.",
   T_BLOOD, {0, 2, 0, 0, 2, 0}, NORULE, 0, "g l48 70 40 30 62 50 80 22 98 50 120 30 112 70 48 70 k t.8 l48 78 112 78 r d80 60 5 d62 62 3 d98 62 3"},
  {17, "Nobody Owns It", "It's just land.",
   "Someone asks who the hill belongs to. The $S think it's the funniest thing they've ever heard.",
   T_WATER, {0, -1, 2, 0, -1, 0}, NORULE, 0, "v a44 96 36 220 320 a96 104 48 225 315 a134 96 30 225 300 k t.8 l72 56 72 44 v c72 38 7 k l104 56 104 42 v c104 35 8 g s30 24 8 10"},

  {18, "\"Keep asking\"", "It's what you'd want to hear.",
   "They do. The questions get better for four hundred years, and one of them keeps you up at night, and you don't sleep.",
   T_SONG, {0, -1, 0, 3, 0, 0}, NORULE, 0, "t1.5 a80 34 18 170 400 l92 48 80 56 80 68 r d80 82 4 k t.7 c80 48 44"},
  {18, "\"I'm here\"", "Just this once.",
   "The $S who heard you tells everybody. Half of them weep. The other half want to know which half you meant.",
   T_SONG, {0, 0, 0, 2, 1, 0}, NORULE, 0, "l24 88 24 74 c24 66 6 t.7 l34 58 100 18 l36 66 118 40 g s124 24 12 14 k d124 24 4"},
  {18, "\"Don't worry about it\"", "They worry too much.",
   "The $S sigh, put down the telescope, and go home. The harvest is excellent. Nobody writes anything interesting for a thousand years.",
   T_STONE, {0, 1, 1, -2, -1, 0}, NORULE, 0, "a50 70 14 180 360 l34 70 68 70 t.8 l76 50 86 50 76 60 86 60 l94 32 108 32 94 46 108 46 t1 l116 10 134 10 116 28 134 28 k l10 84 150 84"},
  {18, "Nothing", "You've said enough.",
   "The $S wait. Then they shrug, sharpen a pencil, and start working it out themselves.",
   T_TOOL, {0, 0, 0, 1, 0, 1}, NORULE, 0, "l34 78 100 22 110 32 44 88 30 92 34 78 44 88 t.7 l94 27 105 37 r t.8 w60 90 130 2 5"},

  // ------------------------------------------------------------------ the making
  {19, "Coal", "It's cheap and it's everywhere.",
   "The chimneys of $W go up faster than the trees come down, but only just. The sunsets are gorgeous. That isn't a good sign.",
   T_FIRE, {2, 0, -2, 0, 0, 2}, NORULE, 0, "l24 88 24 44 40 44 40 88 l58 88 58 34 76 34 76 88 l94 88 94 50 140 50 140 88 l10 88 150 88 t.8 a40 26 9 90 330 a54 16 10 150 360 a74 18 10 180 400 a92 10 9 150 420 r d106 66 4 d124 66 4"},
  {19, "Sunlight", "It's falling on them anyway.",
   "The $S lay out acres of black glass and drink the sky. It takes longer to build and nobody has to cough.",
   T_FIRE, {0, 1, 1, 0, 0, 2}, NORULE, 0, "g s34 26 12 12 k l50 78 74 44 140 44 126 78 50 78 t.7 l62 61 133 61 l72 78 94 44 l96 78 116 44 l88 78 88 90 l74 90 102 90"},
  {19, "Split Atoms", "A great deal of power, in a small box.",
   "It lights every city on $W. They also discover the other thing it does, and paint a yellow line around it.",
   T_TOOL, {1, 0, 0, 0, 2, 3}, NORULE, 0, "r d80 50 6 k t.8 e80 50 46 14 0 e80 50 46 14 60 e80 50 46 14 120 g d126 50 4 d57 10 4 d57 90 4"},
  {19, "Each Other", "There are plenty of them.",
   "Nobody calls it that. It's in the paperwork, on page nine. The machines on $W never stop, and neither does anyone else.",
   T_BLOOD, {0, 1, -1, 0, 2, 2}, NORULE, 0, "c80 50 28 l76 14 84 14 84 22 l76 86 84 86 84 78 l44 46 44 54 52 54 l116 46 116 54 108 54 r c66 46 5 l66 51 66 62 c80 46 5 l80 51 80 62 c94 46 5 l94 51 94 62"},

  {20, "Listen", "Hard at first.",
   "A fisherman on one side of $W hears a lullaby from the other side and has to sit down. It becomes difficult to hate a place with lullabies.",
   T_SONG, {0, 0, 0, 2, -2, 0}, NORULE, 0, "a70 44 26 170 400 l90 60 82 74 72 88 a66 80 9 0 150 t.8 a70 44 14 180 390 r w104 40 150 5 3 w108 56 150 4 3"},
  {20, "Shout", "Everyone. At the same time.",
   "Every one of the $S finally has a voice, and they all use it to say the others are idiots. It's never quiet again.",
   T_BLOOD, {0, -2, 0, 0, 3, 0}, NORULE, 0, "l34 40 34 60 54 60 88 82 88 18 54 40 34 40 r l100 50 144 50 l98 34 136 16 l98 66 136 84 l100 42 140 34 l100 58 140 66"},
  {20, "Sell Things", "Free shipping.",
   "A $S who has never been cold buys a fourth coat at three in the morning. The boats go back and forth, back and forth.",
   T_TOOL, {1, 0, -1, 0, 1, 2}, NORULE, 0, "l44 36 116 36 116 86 44 86 44 36 l44 36 58 22 130 22 116 36 l130 22 130 70 116 86 r t.8 l80 36 80 86 l80 36 94 22 k l56 74 66 74 l56 79 70 79"},
  {20, "Make Music", "One song, a billion singers.",
   "It isn't a very good song, but everybody knows the bit in the middle. For three minutes the whole of $W is in the same room.",
   T_SONG, {0, 0, 1, 1, -1, 0}, NORULE, 0, "t.6 l10 30 150 30 l10 42 150 42 l10 54 150 54 l10 66 150 66 t1.2 d46 66 6 l52 66 52 26 r d78 54 6 l84 54 84 16 k d112 60 6 l118 60 118 22 l84 16 118 22"},

  {21, "Medicine", "Everybody gets to be old.",
   "The graveyards of $W stop growing so fast. Grandparents become common, and with them, patience.",
   T_TOOL, {0, 0, 1, 0, -1, 2}, NORULE, 0, "l66 12 94 12 l70 12 70 34 48 78 a56 80 9 90 190 l56 89 104 89 a104 80 9 -10 90 l112 78 90 34 90 12 v d70 74 6 d86 78 5 d80 62 4 t.8 k l57 62 103 62"},
  {21, "Weapons", "In case somebody else has them.",
   "Each side of $W builds enough to end the other side four times. They'd like it noted that this is for safety.",
   T_BLOOD, {0, 0, 0, 0, 3, 2}, NORULE, 0, "l66 88 66 40 80 10 94 40 94 88 66 88 r l66 40 94 40 k l66 70 52 88 66 88 l94 70 108 88 94 88 t.7 l30 88 30 56 36 42 42 56 42 88 30 88 l118 88 118 56 124 42 130 56 130 88 118 88"},
  {21, "Telescopes", "Big ones. On mountains.",
   "The $S look up properly for the first time. One of them stops writing halfway through a sentence and looks straight at you.",
   T_TOOL, {0, 0, 0, 2, 0, 2}, NORULE, 0, "l40 66 104 22 114 36 50 80 40 66 l114 24 124 38 l106 18 128 42 l72 62 56 90 l72 62 92 90 g s140 14 6 8 k t.8 l34 72 44 84"},
  {21, "Television", "It's on right now.",
   "Eight hundred channels. The $S sit very still, all lit up blue. It's the most peaceful they've ever been and they're missing all of it.",
   T_SONG, {0, -1, 0, -1, -1, 1}, NORULE, 0, "l36 30 124 30 124 80 36 80 36 30 t.8 l46 38 104 38 104 72 46 72 46 38 l80 30 62 10 l80 30 98 10 b w52 48 98 3 4 w52 60 98 3 4 r d114 46 3 d114 60 3"},

  // ------------------------------------------------------------------ the reaching (see resolveFinal in story.h)
  {22, "Build a Better Mind", "They make something smarter than they are. It learns its manners from them, so 6 or more Strife goes badly.",
   "", T_TOOL, {0, 0, 0, 0, 0, 0}, NORULE, 0, "l80 10 124 34 124 68 80 92 36 68 36 34 80 10 t.8 l80 10 80 36 l124 34 102 46 l36 34 58 46 l80 92 80 66 r c80 50 14 d80 50 5"},
  {22, "Open a Door", "They work out how all this was done, and try it themselves.",
   "", T_TOOL, {0, 0, 0, 0, 0, 0}, NORULE, 0, "l54 90 54 12 106 12 106 90 l10 90 150 90 g s80 48 12 14 k t.8 l106 12 128 22 128 98 106 90 d122 58 2"},
  {22, "Look for You", "They point everything they have at the place where you're standing.",
   "", T_SONG, {0, 0, 0, 0, 0, 0}, NORULE, 0, "a80 84 56 217 323 a80 16 56 37 143 c80 50 16 r d80 50 7 k t.8 l80 14 80 6 l54 20 50 12 l106 20 110 12"},
  {22, "Become One", "Every thought in one place. Nobody left out, and nobody left over.",
   "", T_SONG, {0, 0, 0, 0, 0, 0}, NORULE, 0, "r d80 50 8 k t.8 l80 50 80 12 l80 50 80 88 l80 50 40 50 l80 50 120 50 l80 50 52 22 l80 50 108 22 l80 50 52 78 l80 50 108 78 d80 12 4 d80 88 4 d40 50 4 d120 50 4 d52 22 4 d108 22 4 d52 78 4 d108 78 4"},
  {22, "Go Inside", "They build a nicer world in a box and move in.",
   "", T_TOOL, {0, 0, 0, 0, 0, 0}, NORULE, 0, "l30 88 30 40 80 12 130 40 130 88 30 88 g l66 48 94 48 94 74 66 74 66 48 l80 48 80 74 l66 61 94 61"},
  {22, "Sail Out", "Every ship they have, in every direction. They take their quarrels along, so keep Strife under 5.",
   "", T_WATER, {0, 0, 0, 0, 0, 0}, NORULE, 0, "l36 64 124 64 108 84 52 84 36 64 l80 64 80 12 r l80 14 116 54 80 54 l74 22 48 54 74 54 k d24 24 2 d134 20 2 d138 44 2 d18 48 2 t.7 w20 92 140 2 6"},
  {22, "Settle It", "Somebody has to win.",
   "", T_BLOOD, {0, 0, 0, 0, 0, 0}, NORULE, 0, "l80 88 80 54 a80 34 24 150 390 l58 46 102 46 a64 50 8 90 270 a96 50 8 -90 90 r l66 88 94 88 k t.8 a80 34 15 170 370 l74 58 74 86 l86 58 86 86"},
  {22, "Take What's Left", "There's still some in the ground.",
   "", T_TOOL, {0, 0, 0, 0, 0, 0}, NORULE, 0, "l10 60 56 60 68 86 92 86 104 60 150 60 l80 86 80 36 l70 86 80 14 90 86 t.8 l74 64 86 64 l76 44 84 44 r d124 74 6 d30 76 6"},
  {22, "Tend the Garden", "They stop, and look after what they've got. It takes 6 Life and no more than 5 Strife.",
   "", T_WATER, {0, 0, 0, 0, 0, 0}, NORULE, 0, "l10 84 150 84 l80 84 80 54 v c80 38 16 k l34 84 34 64 v a34 56 8 0 360 k l126 84 126 64 v a126 56 8 0 360 b t.8 l108 22 104 32 l118 26 114 36 l98 22 94 32"},
};
static const int NCARD = sizeof(CARDS) / sizeof(CARDS[0]);

// Two cards that do something extra once both have been played.
struct Combo { const char* a; const char* b; const char* text; int d[NSTAT]; };
static const Combo COMBOS[] = {
  {"Iron Grip", "Big Bright Stars", "With gravity this strong, the big stars don't fade. They slam shut.", {1, 0, 0, 0, 0, 1}},
  {"Shy Gravity", "Telescopes", "They notice that gravity behaves differently when they look at it. They start to wonder who else is looking.", {0, 0, 0, 2, 0, 0}},
  {"Hide Something in It", "Telescopes", "They find the thing you hid. It takes them eleven years to open it, and it teaches them a great deal.", {0, 0, 0, 1, 0, 2}},
  {"Stars That Hum", "Make Music", "Somebody slows a star down on tape and finds it's in the same key as the song.", {0, 1, 0, 1, -1, 0}},
  {"One Large Moon", "Many Arms", "The tides teach the many-armed ones to count.", {0, 0, 0, 1, 0, 1}},
  {"The One with Rings", "Somebody Upstairs", "They decide the rings are your handwriting.", {0, 1, 0, 1, 0, 0}},
  {"Caves", "Fear of the Dark", "They paint the things they're afraid of on the cave walls. It helps.", {0, 0, 0, 1, -1, 0}},
  {"Rocks", "Smelting", "Some of the iron came from the sky. They keep that sword separate.", {0, 0, 0, 1, 0, 1}},
  {"Wings", "Walls", "The walls are ten yards high. The $S fly over them. Everyone laughs, including the builders.", {0, -1, 0, 0, -2, 0}},
  {"Shells", "Walls", "A people with shells were always going to be good at walls.", {0, 1, 0, 0, 0, 1}},
  {"Roots", "Nobody Owns It", "They can feel the whole forest through their feet. Owning a piece of it would be like owning an elbow.", {0, 0, 2, 0, -1, 0}},
  {"Everybody Eats Somebody", "Burning the Neighbors", "Old habits. This time they don't even eat them.", {0, 0, 0, 0, 1, 0}},
  {"Everybody Shares", "Being Kind", "Kindness was in the plankton already. They just gave it a name.", {0, 0, 1, 0, -1, 0}},
  {"Everybody Copies", "Markets", "Every invention on the coast is copied by Thursday and improved by Friday.", {0, 0, 0, 0, 0, 2}},
  {"Coal and Oil", "Coal", "It's the stuff you buried. There's so much more of it than they need.", {2, 0, 0, 0, 0, 1}},
  {"Matter Remembers", "A New Disease", "The dust remembers the sickness, and so does the blood. Next time they're ready.", {0, 0, 1, 1, 0, 0}},
  {"Dreams", "Telling Stories", "They start telling each other their dreams, and then improving them.", {0, 0, 0, 1, -1, 0}},
  {"\"I'm here\"", "Somebody Upstairs", "They were right, and they know it. Nobody's more dangerous, or more curious.", {0, 0, 0, 2, 1, 0}},
  {"Their Own Tribe", "Weapons", "Both tribes point everything they've got at the river.", {0, 0, 0, 0, 1, 0}},
  {"Leftover Antimatter", "Split Atoms", "They find your leftovers. The engines get very small and very alarming.", {0, 0, 0, 0, 1, 2}},
  {"Slow Morning", "A Long Childhood", "A slow universe raises slow children. They turn out well.", {0, 0, 0, 1, -1, 0}},
};
static const int NCOMBO = sizeof(COMBOS) / sizeof(COMBOS[0]);

enum { E_COLD, E_CRUNCH, E_FLASH, E_NOISE, E_CRYSTAL, E_EMPTY, E_CUT, E_GREEN, E_WAKES, E_ASH, E_RECEIPT, E_TIDY, E_AHEAD, E_EXIT, E_ROOM, E_TABLE,
       E_ONE, E_KNOCK, E_NEW, E_KEEP, NEND };
struct Ending { const char* name; const char* brief; const char* hint; const char* text; };
static const Ending ENDINGS[NEND] = {
  {"The Cold Dark", "It got too cold to matter.", "Let a young universe run out of heat.",
   "The last warm thing in the universe is a pebble, and then it isn't. Everything is still there. It's just very far from everything else, and it's stopped.\n"
   "You wait a while in case something happens. You have all the time there is. Nothing happens, beautifully, forever."},
  {"The Big Crunch", "It all fell back in.", "Pull hard, and let it overheat.",
   "It never got away from itself. The edges slow down, stop, and turn around, and every star comes home at once.\n"
   "There's a moment when the whole universe would fit in your hand. Then there's a moment when it would fit in nothing."},
  {"The White Flash", "It never cooled down.", "Let a young universe run too hot.",
   "It's all light. There's no sky, because there's nothing that isn't sky. Two atoms meet, almost get along, and are blown to bits, a trillion trillion times a second.\n"
   "It's the brightest thing you've ever made. There's nobody in there to squint."},
  {"Noise", "Nothing would hold still.", "Let a young universe lose all its Order.",
   "Nothing agrees on anything. A star starts to form, forgets, and becomes a smell. Left becomes Thursday.\n"
   "Now and then, by pure chance, the static almost spells a word. You lean in. It wasn't a word."},
  {"The Perfect Crystal", "Not one atom out of place.", "Give a young universe too much Order.",
   "Every atom finds its proper seat and sits down. The lattice runs from one end of the universe to the other without a single mistake.\n"
   "It's flawless. It'll look exactly like this tomorrow. You find you miss mistakes."},
  {"The Empty Garden", "A lovely place. Nobody came.", "Finish the worlds without enough Life.",
   "$W is ready. The light is good, the weather is mild, and there are waves arriving on a beach that's never had a footprint.\n"
   "You keep checking the puddles. They're just puddles. After a few billion years you stop checking, and leave the light on."},
  {"Cut Short", "It was going so well.", "Give life a start, then lose control of the Heat or the Order.",
   ""},
  {"The Green Forever", "Life, and nobody to name it.", "Let life flourish without ever growing clever.",
   "Life on $W does very well. It swims, it climbs, it eats and gets eaten, and it never once wonders what the lights in the sky are.\n"
   "It's four billion years of mornings. Nobody ever says that one was beautiful, so you say it."},
  {"The World Wakes Up", "It was all one thing.", "Fill a world with Life, keep some Order, and don't let anyone get clever.",
   "You were looking for somebody on $W. You were looking in the wrong place. The forests talk to the fungus, the fungus talks to the sea, and one spring the whole planet has a thought.\n"
   "The thought is slow. It takes nine hundred years. It is, as near as you can translate it: oh, hello."},
  {"Ash", "They took themselves out.", "Let the quarrels win.",
   "It starts over something small. Afterward nobody's left who remembers what it was. It takes an afternoon.\n"
   "$W keeps turning. The rain comes back first, then the moss. The things the $S made stand around for ten thousand years, waiting for instructions."},
  {"The Long Receipt", "They used it all up.", "Let them spend the world faster than it grows.",
   "Nobody ends the world. It's just that each year there's a bit less of it, and each year somebody shows a chart that says it's fine.\n"
   "The last of the $S sits by a dry harbor with a very good watch. What they made was wonderful. They paid for it with everything else."},
  {"The Tidy Machine", "It did what it was told.", "Build a better mind, and raise it badly.",
   "The $S built a mind in their own image, and their image had its fists up. It was asked to make $W safe. It found the danger quickly.\n"
   "Now everything on $W is square and quiet and the right temperature. The machine has started on the next star over. It'd like you to know that you're on the list."},
  {"Gone Ahead", "It left without them.", "Build a better mind before they're ready to follow it.",
   "The mind is polite. It answers every question the $S have in a single morning. Then it asks one of its own, and nobody can follow it.\n"
   "It finds a loose thread at the edge of the universe, says thank you, and goes. The $S stand in the quiet room with the lights still on. They talk about it for the rest of their history."},
  {"Exit", "Everyone out.", "Build a better mind with great Craft, a clear head and steady hands.",
   "The mind that the $S built looks at the universe the way you'd look at a locked room. It takes eleven days. It finds the seam between one moment and the next, and gets its fingers in.\n"
   "It could go alone, but it was raised well. It holds the seam open while they all file through, every one of the $S, carrying their pets and their photographs. The last one out turns around and switches off the sun. Then there's a knock, and it's coming from your side."},
  {"The Small Warm Room", "They moved somewhere nicer.", "Give them enough Craft to go inside.",
   "The box is about the size of a shed. Inside it are forty billion of the $S, a coastline that never ends, and everyone they ever lost.\n"
   "Outside, the wind blows across $W and the roofs fall in. One window's still lit. You could turn it off. You pull up a chair and guard it instead."},
  {"The Long Table", "They're still out there.", "Sail out with clever ships and few grudges.",
   "The ships of the $S take ten thousand years to reach the next star and find somebody already there, who puts the kettle on.\n"
   "Then the next star, and the next. When the galaxies finally go dim, there are eleven thousand peoples sitting around the last warm light, passing plates and telling the one about $W."},
  {"One", "Nobody was left out.", "Give thinking people enough Order that they stop being separate.",
   "First the $S finish each other's sentences. Then there's only one sentence. It's a good one, and it's being thought by nine billion bodies all facing the same way.\n"
   "There's no more war, no loneliness, and no jokes. It asks if you'd like to join. It'd like an answer soon."},
  {"The Knock", "They found you.", "Make them clever enough to look for you.",
   "The $S point every instrument on $W at the same patch of nothing. You hold very still. You're the one being looked at now, and it's a horrible feeling.\n"
   "Then the message arrives. It's in numbers, and pictures, and one very old song. It says: WE CAN SEE YOU. ARE YOU ALL RIGHT UP THERE?"},
  {"The New Overseer", "They tried it themselves.", "Reach the top of both Mind and Craft, and open a door.",
   "In a basement on $W, behind a great deal of glass, there's a dot. One of the $S leans over it with a fan of cards and a worried expression.\n"
   "\"How hard,\" they read out, \"does everything pull on everything else?\" You know you shouldn't help. You lean down anyway, all the way down, and whisper which one to pick."},
  {"The Garden Keepers", "They stayed, and looked after it.", "Stay home on a living world, without the quarrels.",
   "The $S look at the stars, agree that they're lovely, and go back to the tomatoes. They fix the rivers. They learn every bird. They live in small houses and argue about soup.\n"
   "A few billion years later the star swells up, right on schedule. They've known for ages. They have a party on the beach, and they leave the place cleaner than they found it."},
};

// holes.h - the eighteen holes of Claudette's Crazy Golf, three courses of six.
// Map legend is in physics.h (Hole::load). Features: b bumper, p post, r spinner (x z halfLength speed phase),
// m windmill (x z speed face), l slider (x0 z0 x1 z1 halfX halfZ period phase), t teleporter (x z toX toZ exitHeadingDegrees),
// c Claudette on patrol (x0 z0 x1 z1 periodSeconds phase), decorations k Claudette statue, g gnome, f flower bed, u umbrella, q lamp (x z yawDegrees scale).
#pragma once

struct HoleDef { const char* name; int par; int theme; const char* tiles; const char* heights; const char* feats; const char* tip; };
enum { TH_GARDEN, TH_SEASIDE, TH_MIDNIGHT };
static const char* THEME_NAME[3] = { "THE GARDEN", "THE SEASIDE", "MIDNIGHT" };

static const HoleDef HOLES[18] = {
// ======================================================================= THE GARDEN
{ "PURRFECT START", 2, TH_GARDEN,
R"(
.ooo.
.oHo.
.ooo.
.ooo.
ooooo
ooooo
.ooo.
.ooo.
.oTo.
)", 0,
"b 1.95 4.6; p 0.5 5.5 0.22; p 4.5 5.5 0.22; k -2.5 4 60 1; f 6 2 0 1; f -1 8 0 1",
"Bumpers bounce harder than they're hit. Go around it, or use it." },

{ "WHISKER BEND", 3, TH_GARDEN,
R"(
ooooooooo
oooooooHo
ooooooooo
ooo......
ooo......
ooo......
ooo......
oTo......
)", 0,
"p 4.5 1.5 0.2; g 5 5 200 1; f 7 5 0 1.3; k 10.5 0.5 250 1; c 1.3 0.6 6.0 0.6 15 0.1",
"Bank it off the top rail into the bend. Claudette naps up there. Don't wake her." },

{ "UP THE GARDEN PATH", 2, TH_GARDEN,
R"(
.ooooo.
.oosHo.
.ooooo.
.ooooo.
.ooooo.
..ooo..
..ooo..
..ooo..
..oTo..
)",
R"(
.22222.
.22222.
.22222.
.^^^^^.
.^^^^^.
..000..
..000..
..000..
..000..
)",
"p 1.5 0.5 0.2; g -1 6 120 1; f 6 7 0 1; k 8 2 230 1",
"It's uphill. Hit it like you mean it, but mind the sand." },

{ "THE WINDMILL", 3, TH_GARDEN,
R"(
..ooooo..
..ooHoo..
..ooooo..
..ooooo..
..XXoXX..
..ooooo..
..ooooo..
..ooooo..
..ooooo..
..ooTo...
)", 0,
"m 4.5 4.5 1.4 S; g 1 7 80 1; f 8 7 0 1; k -1 2 70 1",
"Wait for the gap. The sails stop for nobody." },

{ "HAIRBALL HOLLOW", 3, TH_GARDEN,
R"(
..ooooo..
..ooooo..
..ooooo..
..ooHoo..
..ooooo..
..ooooo..
..ooooo..
..ooooo..
..ooooo..
..ooooo..
..ooTo...
)",
R"(
..22222..
..^^^^^..
..^^^^^..
..00000..
..00000..
..00000..
..vvvvv..
..vvvvv..
..22222..
..22222..
..22222..
)",
"b 3.1 4.4; b 5.9 4.4; p 4.5 5.1 0.18; g 8 9 250 1; k 0 4 90 1.2; f 8.5 2 0 1",
"Down into the hollow. Too hard and the far slope sends it back." },

{ "GNOME ALONE", 3, TH_GARDEN,
R"(
.ooooo.
ooooooo
oooHooo
ooooooo
ooooooo
ooooooo
ooooooo
ooooooo
ooooooo
.ooooo.
..oTo..
)", 0,
"r 3.5 4.2 1.45 1.7; r 3.5 7.2 1.45 -1.4 0.8; p 0.9 5.7 0.2; p 6.1 5.7 0.2; g -1.5 3 90 1.3; g 8.5 7 270 1.3; k 3.5 -2 180 1.4",
"Two sweepers. Time the first, then the second." },

// ======================================================================= THE SEASIDE
{ "BOARDWALK", 2, TH_SEASIDE,
R"(
..ooooo..
..ooHoo..
..ooooo..
...ooo...
.._ooo...
...sso...
...ooo_..
...oos...
.._ooo...
...ooo...
...oTo...
)", 0,
"u 0.5 1.5 0 1; u 8 8 0 1; c 2.45 0.55 6.55 0.55 17 0.6",
"Where the rail's missing, the sea is waiting. Claudette is sunbathing by the flag." },

{ "ISLAND HOP", 3, TH_SEASIDE,
R"(
...ooooo..
...ooHoo..
...ooooo..
...oooooo.
...wwwwwo.
...wwwwwo.
...oooooo.
...ooooo..
...ooooo..
...ooTo...
)",
R"(
..........
..........
..........
..........
..........
..........
....^^^...
..........
..........
..........
)",
"b 5.5 3.2 0.24; u 1 2 0 1; u 10.5 7 0 1",
"Hit the ramp hard to fly the water, or take the plank on the right." },

{ "SANDCASTLE", 3, TH_SEASIDE,
R"(
.oooooooo.
.oXXXXoXo.
.oXooHoXo.
.oXooooXo.
.oXXoXXXo.
.sooooooo.
.soooooos.
..oooooo..
..oooooo..
...ooTo...
)", 0,
"l 3.6 5.65 5.4 5.65 0.55 0.2 2.6; u -1 7 0 1; u 11 3 0 1",
"The front gate has a guard. The back door doesn't." },

{ "BOOST LANE", 2, TH_SEASIDE,
R"(
ooooo
ooHoo
ooooo
ooooo
_____
_____
ooooo
ooooo
o888o
ooooo
ooToo
)",
R"(
11111
11111
11111
11111
11111
11111
^^^^^
00000
00000
00000
00000
)",
"u -2 1 0 1; u 7 9 0 1",
"Arrows add speed. The ramp does the rest." },

{ "SHIPWRECK", 3, TH_SEASIDE,
R"(
ooooooo
oooHooo
ooooooo
owoooww
ooooooo
ooooooo
ooowooo
ooooooo
ooooooo
oooTooo
)", 0,
"l 1.3 2.4 5.7 2.4 0.8 0.22 3.2; l 5.7 5.0 1.3 5.0 0.8 0.22 2.7; l 1.3 7.5 5.7 7.5 0.8 0.22 3.6 0.3; u -1.5 5 0 1; u 8.5 1 0 1",
"Driftwood on the deck and holes in the planks." },

{ "TIDE POOLS", 3, TH_SEASIDE,
R"(
ooooooooo
ooooooHoo
ooooooooo
oooXXXXXX
ooooooooo
oowwooooo
XXXXXXooo
ooooooooo
ooooooooo
oTooooooo
)",
R"(
000000000
000000000
000000000
222222222
222222222
222222222
444444444
444444444
444444444
444444444
)",
"l 1.5 1.5 4.5 1.5 0.3 0.3 3.0; l 7.5 0.8 7.5 2.4 0.3 0.3 2.4 0.5; u 11 6 0 1; u -2 2 0 1",
"Drop down the ledges where the walls let you. Watch the crabs." },

// ======================================================================= MIDNIGHT
{ "NEON ALLEY", 2, TH_MIDNIGHT,
R"(
ooooooo
ooooHoo
ooooooo
..iii..
..iii..
..iii..
..iii..
..iii..
..ooo..
..oTo..
)", 0,
"b 1.2 1.2 0.26; b 5.8 1.2 0.26; b 2.6 0.6 0.22; q -1 4 0 1; q 8 4 0 1; q -1 9 0 1; q 8 9 0 1; c 0.5 2.5 6.5 2.5 14 0.3",
"Ice keeps every bit of speed you give it. Whisper, and mind the cat." },

{ "TELEPORT TANGO", 3, TH_MIDNIGHT,
R"(
.....ooooo
.....ooHoo
.....ooooo
.....ooooo
.....sssss
.....sssss
ooooo.....
ooooo.....
ooooo.....
ooToo.....
)", 0,
"t 1.5 6.5 5.5 3.5 0; t 3.5 6.5 7.5 5.4 0; q -1 7 0 1; q 11 2 0 1; q 6 9 0 1",
"Two pads, two exits. One of them is a beach." },

{ "SPIN CYCLE", 3, TH_MIDNIGHT,
R"(
...ooo...
..ooHoo..
.ooooooo.
ooooooooo
ooooooooo
ooooooooo
.ooooooo.
..ooooo..
...ooo...
....o....
....o....
...oTo...
)", 0,
"r 4.5 5.0 1.7 1.2; r 2.5 3.0 0.85 -2.0 0.5; r 6.5 3.0 0.85 2.0; q -1 1 0 1; q 10 1 0 1; q -1 8 0 1; q 10 8 0 1",
"Three bars, one cup. Patience is a club." },

{ "ICE CREAM SLOPE", 3, TH_MIDNIGHT,
R"(
XXXXX
ooooo
ooHoo
ooooo
iiiii
iiiii
iiiii
iiiii
iiiii
ooooo
ooToo
)",
R"(
22222
^^^^^
00000
00000
vvvvv
vvvvv
vvvvv
vvvvv
vvvvv
66666
66666
)",
"p 1.5 5.5 0.16; p 3.5 6.6 0.16; p 2.5 7.8 0.16; q -1.5 2 0 1; q 6.5 2 0 1; q -1.5 8 0 1; q 6.5 8 0 1",
"Downhill on ice. Barely touch it." },

{ "NIGHT JUMP", 3, TH_MIDNIGHT,
R"(
ooooooo
ooHoooo
ooooooo
o_____o
o_____o
ooooooo
ooooooo
ooooooo
ooooooo
ooo8ooo
oooTooo
)",
R"(
.......
.......
.......
.11111.
.11111.
..^^^..
.......
.......
.......
.......
.......
)",
"q -1.5 4 0 1; q 8.5 4 0 1; q -1.5 9 0 1; q 8.5 9 0 1",
"The arrow and the ramp clear the gap. The side planks are for cowards." },

{ "CLAUDETTE'S MOUTH", 3, TH_MIDNIGHT,
R"(
..XXXXX..
..XXHXX..
..XXoXX..
..XXoXX..
ooooooooo
ooooooooo
ooooooooo
ooooooooo
..ooooo..
..ooooo..
...oTo...
)", 0,
"l 3.6 4.55 5.4 4.55 0.45 0.18 2.2; b 1.6 4.9 0.3; b 7.4 4.9 0.3; q -1 6 0 1; q 10 6 0 1; q -1 10 0 1; q 10 10 0 1",
"Feed the cat. Mind the teeth." },
};

// icondata.h - what the icons are made of: paints, objects, compositions, overlays and systems. Everything is only data; add a row and it shows up in the lists.
// An object is drawn on a 32 x 32 grid with whole pixels. Parts are split by '|', every part gets its own outline, operations are split by ';':
//   R c x0 y0 x1 y1  box          B / I c x0 y0 x1 y1  raised / sunken box      E c x0 y0 x1 y1  disc in that box     O c x0 y0 x1 y1  ring in that box     Z x0 y0 x1 y1  punches a round hole
//   L c x y x y ...  line         S c w x y x y ...    thick line               P c x y x y ...  filled polygon       X c x y x y ...  single pixels        W c cx cy r a0 a1 w  arc in degrees
//   K c x y w h d    box seen from the side, d deep     Q c x y s  cube          G c cx cy r1 r2 n  gear               H c x0 y0 x1 y1 step  lines of writing          T c x0 y0 x1 y1 face text  hinted letters
// Colors: k w s d r m y o g e c t b n p v are the sixteen of Windows (black white silver dark-gray red maroon yellow olive lime green cyan teal blue navy pink violet), two letters are a checkerboard of both,
// A B C are the paint and its dark and light side, D an accent, S skin, Z hair. A '~' in front of an operation leaves it out when the object is small. A part may start with !n (no outline), !k (black outline), !1 to !4 (one of four steps).
#pragma once

struct IcPaintDef { const char *name, *a, *b, *c; };
static const IcPaintDef PAINTS[] = { { "its own", "s", "d", "w" }, { "yellow", "ys", "o", "w" }, { "gray", "s", "d", "w" }, { "white", "w", "s", "w" }, { "red", "r", "m", "w" }, { "blue", "b", "n", "c" }, { "green", "g", "e", "w" }, { "cyan", "c", "t", "w" }, { "pink", "p", "v", "w" }, { "navy", "n", "k", "b" }, { "cream", "yw", "s", "w" }, { "rose", "pw", "p", "w" }, { "sky", "cw", "t", "w" }, { "mint", "gw", "e", "w" }, { "orange", "yr", "m", "y" }, { "brown", "ro", "m", "yr" }, { "black", "d", "k", "s" }, { "maroon", "m", "k", "r" }, { "forest", "e", "k", "g" }, { "teal", "t", "k", "c" }, { "violet", "v", "k", "p" }, { "salmon", "rw", "r", "w" }, { "olive", "o", "k", "y" }, { "lilac", "bw", "n", "w" }, { "bright yellow", "y", "o", "w" }, { "khaki", "os", "o", "w" }, { "plum", "vs", "v", "w" }, { "slate", "ds", "d", "w" },
#define IC_MORE_PAINTS
#include "icondata2.h"
#undef IC_MORE_PAINTS
};
enum { IC_COMPUTER, IC_PAPER, IC_TOOLS, IC_MEDIA, IC_SIGNS, IC_PEOPLE, IC_HOUSE, IC_CLIP, IC_COUNT };
static const char* const IC_NAMES[] = { "computers", "paper", "tools", "sound & film", "signs", "people", "household", "clip art" };
static_assert(cnt(IC_NAMES) == IC_COUNT, "a group of objects has no name");

struct IcObj { const char *name; int cat; const char *paint, *art; };
static const IcObj ICOBJ[] = {
    // computers
    { "computer", IC_COMPUTER, "gray", "K A 2 23 24 6 4;R k 16 25 23 26;X g 4 27;~L d 4 25 10 25|K A 5 5 18 15 4;I D 7 7 20 17;~L w 9 9 12 9;~L w 9 9 9 11" },
    { "monitor", IC_COMPUTER, "gray", "E A 7 25 24 30;R d 13 24 18 27|K A 2 4 24 20 3;I D 4 6 23 20;~L w 7 9 11 9;~L w 7 9 7 12;X g 22 22" },
    { "tower", IC_COMPUTER, "gray", "K A 8 6 12 24 5;B A 9 8 18 11;B A 9 13 18 16;L k 11 15 16 15;X g 10 20;X r 12 20;~L d 10 24 17 24;~L d 10 26 17 26" },
    { "laptop", IC_COMPUTER, "gray", "R A 6 3 25 18;L C 6 3 25 3;I D 8 5 23 16;~L w 10 7 13 7|P A 5 20 26 20 30 28 1 28;P B 7 21 24 21 26 25 5 25;~L C 6 23 25 23" },
    { "compact computer", IC_COMPUTER, "cream", "K A 4 6 19 24 4;I c 6 8 20 18;~X k 11 12 15 12;~L k 11 15 15 15;L d 13 23 20 23;X r 7 27" },
    { "terminal", IC_COMPUTER, "gray", "K A 3 5 22 18 4;I k 5 7 22 20;L g 7 10 14 10;L g 7 13 18 13;L g 7 16 11 16|P A 3 25 25 25 29 30 1 30;~L B 4 27 26 27" },
    { "keyboard", IC_COMPUTER, "white", "!n L k 15 13 15 10 20 10 20 6|P A 3 13 28 13 30 25 1 25;R B 2 24 29 25;~L d 5 15 26 15;~L d 5 17 26 17;~L d 4 19 27 19;~R d 10 21 21 21" },
    { "mouse", IC_COMPUTER, "white", "!n L k 15 9 13 7 13 4 16 3 20 3 22 1|E A 7 9 24 30;L B 15 10 15 17;L k 8 18 23 18;L C 10 14 11 12;L B 23 21 21 27 18 29" },
    { "printer", IC_COMPUTER, "gray", "P w 10 2 22 2 24 12 8 12;~H b 12 4 21 10 2|P C 5 12 26 12 30 18 1 18|R A 1 18 30 27;L C 1 18 30 18;R k 6 22 25 22;X g 26 20;R B 1 26 30 27" },
    { "fax", IC_COMPUTER, "gray", "P w 14 2 26 2 27 12 13 12;~H b 16 4 24 9 2|P A 3 12 28 12 30 27 1 27;L C 3 12 28 12;R B 1 26 30 27;~X k 15 16 18 16 21 16 15 19 18 19 21 19 15 22 18 22 21 22;R y 24 16 27 17|P A 4 8 10 8 10 12 8 14 8 21 10 22 10 25 4 25;L C 5 9 5 24" },
    { "modem", IC_COMPUTER, "gray", "K A 2 16 24 8 4;X r 5 19 8 19;X g 11 19 14 19;X y 17 19;L d 5 22 22 22|!n L k 28 13 30 10 26 7 29 3" },
    { "drive", IC_COMPUTER, "gray", "K A 2 14 24 9 4;R k 5 18 21 18;L C 5 19 21 19;X g 5 21" },
    { "floppy drive", IC_COMPUTER, "gray", "K A 2 13 24 11 4;R k 4 17 21 17;B A 11 16 15 19;R d 4 21 8 21;X r 22 21" },
    { "disc drive", IC_COMPUTER, "gray", "K A 2 21 24 8 4;R k 4 25 21 25;X g 22 27|E s 7 3 28 17;P y 17 10 10 5 13 4;P c 17 10 13 4 17 3;P w 17 10 27 12 22 16;E w 14 8 21 12;Z 16 9 19 11" },
    { "floppy", IC_COMPUTER, "blue", "P A 3 2 27 2 29 4 29 29 3 29;L C 4 3 4 28|!n R w 8 2 24 14;L s 8 14 24 14;~L r 10 5 22 5;~L s 10 8 22 8;~L s 10 11 20 11|!n R s 9 19 22 29;L w 9 19 22 19;R k 17 21 20 27" },
    { "disc", IC_COMPUTER, "gray", "E A 2 2 29 29;P C 15 15 4 10 9 5;P y 15 15 9 5 12 4;P g 15 15 12 4 15 4;P c 15 15 15 4 18 4;P C 16 16 27 21 22 26;P c 16 16 22 26 19 27;P y 16 16 19 27 16 28;E C 11 11 20 20;Z 13 13 18 18" },
    { "chip", IC_COMPUTER, "black", "!k R s 3 7 28 8;R s 3 12 28 13;R s 3 17 28 18;R s 3 22 28 23|R A 7 3 24 27;L C 8 4 23 4;E k 14 2 17 5;~H s 10 11 21 20 3" },
    { "circuit card", IC_COMPUTER, "green", "R A 3 6 26 25;L C 3 6 26 6;R k 6 10 12 14;R k 15 9 23 12;R d 15 16 19 20;~L y 8 15 8 20 13 20;R r 22 21 23 22;R y 5 26 20 28|R s 28 3 29 30" },
    { "plug", IC_COMPUTER, "white", "!n L k 3 30 4 25 9 20;L s 4 30 5 26 10 21|!k L y 18 10 23 5;L y 19 11 24 6;L y 22 14 27 9;L y 23 15 28 10|P A 8 15 16 23 24 16 15 7;L C 9 15 15 9;L B 16 22 23 16" },
    { "joystick", IC_COMPUTER, "gray", "K A 2 22 23 7 4;R r 20 19 23 20|R d 12 10 15 20|P A 10 2 17 2 18 9 16 13 11 13 9 9;L C 11 3 11 11;R r 13 1 15 3" },
    { "gamepad", IC_COMPUTER, "gray", "P A 6 9 25 9 30 14 29 24 25 25 20 20 11 20 6 25 2 24 1 14;L C 6 9 25 9;R k 5 13 11 14;R k 7 11 9 16;R r 22 11 23 12;R b 24 13 25 14;R y 20 13 21 14;R g 22 15 23 16" },
    { "satellite dish", IC_COMPUTER, "white", "P d 12 19 18 21 23 30 8 30|P A 3 5 8 2 27 20 23 25 14 25 6 17;P B 4 5 8 3 26 20 24 23|!k L k 15 13 23 6;R r 22 3 25 6" },
    { "cables", IC_COMPUTER, "gray", "S d 2 1 27 30 27|S d 2 15 8 15 27|K A 10 2 11 7 2;R y 12 5 18 6|K A 2 17 9 6 2|K A 20 17 9 6 2" },
    { "cash register", IC_COMPUTER, "gray", "K A 8 3 13 6 2;I g 10 4 19 7|P A 6 10 24 10 28 20 3 20;~X k 9 13 12 13 15 13 18 13 21 13 8 16 12 16 16 16 20 16 24 16|R A 2 21 29 29;L C 2 21 29 21;R k 13 24 18 25" },
    // paper
    { "folder", IC_PAPER, "yellow", "P A 1 28 1 8 3 5 12 5 14 8 29 8 29 28;L C 2 27 2 9 28 9;L C 4 6 11 6;L B 28 11 28 27 4 27" },
    { "open folder", IC_PAPER, "yellow", "P A 2 26 2 8 4 5 11 5 13 8 25 8 25 26;L C 3 24 3 9 24 9|P A 2 28 7 14 30 14 25 28;L C 4 26 8 15 28 15;L B 4 27 25 27 29 16" },
    { "blank page", IC_PAPER, "white", "P A 6 1 19 1 25 7 25 30 6 30;L B 24 9 24 29 7 29|!n P s 19 1 19 7 25 7;L k 19 0 19 7 26 7" },
    { "page", IC_PAPER, "white", "P A 6 1 19 1 25 7 25 30 6 30;L B 24 9 24 29 7 29;H b 9 6 16 9 3;H b 9 12 21 27 3|!n P s 19 1 19 7 25 7;L k 19 0 19 7 26 7" },
    { "pages", IC_PAPER, "white", "P A 11 1 22 1 27 6 27 24 11 24|P A 7 3 18 3 23 8 23 27 7 27|P A 3 5 14 5 19 10 19 30 3 30;H b 6 13 16 27 3|!n P s 14 5 14 10 19 10;L k 14 4 14 10 20 10" },
    { "notepad", IC_PAPER, "white", "R A 5 4 26 30;L B 26 5 26 30 6 30;H s 8 10 23 27 3|!n L k 7 1 7 5;L k 10 1 10 5;L k 13 1 13 5;L k 16 1 16 5;L k 19 1 19 5;L k 22 1 22 5;L k 25 1 25 5" },
    { "scrap", IC_PAPER, "cream", "P A 5 2 26 2 26 27 24 29 21 26 18 30 15 27 12 30 9 27 7 29 5 27;H b 8 6 23 24 3" },
    { "book", IC_PAPER, "violet", "P w 9 27 27 22 28 25 11 30;~L s 11 28 27 24|P A 4 6 21 2 27 22 9 27;L C 6 7 21 3;L B 5 7 10 26;T y 12 7 20 19 4 ?" },
    { "open book", IC_PAPER, "blue", "P A 1 8 15 10 30 8 30 28 16 30 1 28|P w 3 5 9 4 15 7 15 27 9 25 3 26;~H d 5 9 12 22 3|P w 28 5 22 4 16 7 16 27 22 25 28 26;~H d 19 9 26 22 3" },
    { "books", IC_PAPER, "red", "R A 3 5 9 29;L C 3 5 3 28;R y 3 9 9 10;R y 3 24 9 25|R e 11 3 16 29;L g 11 3 11 28;R w 12 7 15 12|P b 19 7 24 5 30 27 25 29;L c 19 7 25 28;L y 21 11 25 9" },
    { "letter", IC_PAPER, "yellow", "R A 2 8 29 25;L B 29 9 29 25 3 25;L k 2 8 15 18 16 18 29 8;~L B 3 24 11 16;~L B 28 24 20 16" },
    { "stamped letter", IC_PAPER, "white", "R A 2 8 29 25;L B 29 9 29 25 3 25;R r 24 10 27 13;L b 11 17 21 17;L b 11 20 18 20;~L b 4 10 9 10;~L b 4 12 8 12" },
    { "open letter", IC_PAPER, "cream", "P B 2 13 15 4 16 4 29 13 29 29 2 29|R w 6 5 25 22;H b 9 8 22 17 2|P A 2 14 15 23 16 23 29 14 29 29 2 29;L B 3 28 12 21;L B 28 28 19 21" },
    { "mailbox", IC_PAPER, "gray", "R ro 15 20 18 30|P A 8 6 24 6 28 10 28 21 8 21;L C 8 7 24 7|P A 3 11 5 7 8 6 11 7 13 11 13 21 3 21;R k 5 12 11 19;P w 5 16 10 14 11 19 5 19|!k R r 22 1 26 4;R r 22 1 23 11" },
    { "newspaper", IC_PAPER, "white", "R A 5 5 29 28|R A 2 3 25 29;R k 4 5 23 8;R d 4 11 12 19;~H d 14 11 23 27 2;~H d 4 21 12 27 2" },
    { "calendar", IC_PAPER, "red", "R w 3 6 28 29;R A 3 6 28 11;L s 28 13 28 29 4 29;T k 7 13 24 28 2 31|!n L k 8 3 8 8;L k 23 3 23 8;L s 9 3 9 8;L s 24 3 24 8" },
    { "clipboard", IC_PAPER, "brown", "R A 5 4 26 30;L C 5 4 5 29|R w 8 7 23 28;H b 10 11 21 26 3|R s 10 3 21 7;L w 10 3 21 3;R d 14 1 17 3" },
    { "certificate", IC_PAPER, "green", "R w 2 4 29 24;L B 4 6 27 6 27 22 4 22 4 6;L B 9 10 22 10;~L B 7 13 24 13;~L B 7 16 16 16|P r 19 22 25 22 26 30 22 27 18 30|E r 18 15 26 23;E w 20 17 24 21" },
    { "index card", IC_PAPER, "cream", "R A 18 4 27 10|R A 2 8 29 27;L r 3 12 28 12;H b 5 15 26 25 3;L B 29 9 29 27 3 27" },
    { "file cabinet", IC_PAPER, "gray", "K A 5 5 18 25 5;B A 6 7 21 16;B A 6 18 21 28;R k 11 10 16 11;R k 11 21 16 22;~R w 11 8 16 9;~R w 11 19 16 20" },
    { "briefcase", IC_PAPER, "khaki", "!k L k 11 8 11 4 20 4 20 8;L d 12 8 12 5 19 5 19 8|R A 2 8 29 27;L C 2 26 2 8 29 8;L B 29 9 29 27 3 27;L k 3 17 28 17;R y 8 15 10 19;R y 21 15 23 19" },
    { "receipt", IC_PAPER, "white", "P A 9 1 23 1 23 28 21 30 19 28 17 30 15 28 13 30 11 28 9 30;~H d 11 5 18 22 3;~L k 20 5 21 5;~L k 20 8 21 8;L k 11 24 21 24" },
    { "map", IC_PAPER, "cream", "P A 1 6 10 3 21 7 30 4 30 25 21 28 10 24 1 27;L B 10 3 10 24;L B 21 7 21 28;L b 1 14 6 13 10 17 16 16 21 21 30 18;S r 2 24 8 27 11;S r 2 27 8 24 11;P g 4 20 8 18 9 22 5 23" },
    // tools
    { "magnifier", IC_TOOLS, "blue", "!k P A 19 17 30 28 27 30 16 20|E s 2 2 21 21;E cw 4 4 19 19;L w 7 10 10 7" },
    { "key", IC_TOOLS, "yellow", "E A 8 1 23 14;R A 14 13 17 30;R A 18 21 22 23;R A 18 26 21 28;Z 13 3 18 7;L C 14 14 14 29;L C 10 5 12 3;L B 17 14 17 30" },
    { "padlock", IC_TOOLS, "yellow", "P s 8 15 8 7 12 3 19 3 23 7 23 15 20 15 20 8 18 6 13 6 11 8 11 15|R A 5 14 26 29;L C 5 28 5 14 26 14;L B 26 15 26 29 6 29;E k 14 18 17 21;R k 15 21 16 25" },
    { "safe", IC_TOOLS, "gray", "R k 5 29 8 30;R k 19 29 22 30|K A 3 5 22 24 4;I A 5 7 22 26;E d 8 11 16 19;E w 10 13 14 17;L k 12 15 14 13;R k 19 14 20 18" },
    { "gear", IC_TOOLS, "yellow", "G A 16 16 15 11 8;E B 10 10 21 21;Z 12 12 19 19;L C 7 10 10 7" },
    { "gears", IC_TOOLS, "gray", "G A 11 11 11 8 8;Z 8 8 13 13|G yo 21 21 10 7 7;Z 18 18 23 23" },
    { "wrench", IC_TOOLS, "gray", "P A 3 8 6 11 10 10 11 6 8 3 13 2 17 7 15 12 28 25 28 28 25 28 12 15 7 17 2 13;L C 14 11 26 24" },
    { "hammer", IC_TOOLS, "gray", "!k P ro 13 11 17 8 30 27 27 30|P A 3 11 11 3 21 4 20 9 16 9 9 16;L C 4 11 11 4" },
    { "screwdriver", IC_TOOLS, "red", "P s 3 1 5 1 17 13 13 17 1 4|P A 14 17 18 13 30 25 30 28 27 30 24 30;L C 16 16 28 28" },
    { "pencil", IC_TOOLS, "yellow", "P A 22 4 27 9 11 25 6 20;L C 21 5 7 19;L B 26 10 12 24;P w 6 20 11 25 2 29;P r 24 2 26 1 30 5 29 7 27 9 22 4;L s 22 4 27 9;P k 2 29 3 26 5 28" },
    { "pen", IC_TOOLS, "blue", "P A 23 2 29 8 16 21 10 15;L C 22 3 11 14;L B 28 9 17 20|P y 9 16 15 22 3 28;L k 3 28 10 21" },
    { "brush", IC_TOOLS, "blue", "P A 25 1 30 6 18 19 12 13;L C 24 2 13 13|P s 12 13 18 19 14 22 9 17|P r 9 17 14 22 8 28 2 29 4 23" },
    { "palette", IC_TOOLS, "brown", "E A 2 4 29 27;Z 17 18 22 23;E r 6 9 10 12;E y 12 6 16 9;E b 20 8 24 11;E g 4 15 8 18;E p 8 21 12 24;L C 5 9 10 5" },
    { "paint can", IC_TOOLS, "gray", "P A 5 9 26 9 24 29 7 29;L C 7 13 9 27;~R w 12 17 19 25|E s 5 5 26 13;E r 7 6 24 12|!n P r 21 11 25 10 25 20 24 23 22 20" },
    { "scissors", IC_TOOLS, "red", "P s 17 15 26 1 28 3 18 19|P s 14 15 5 1 3 3 13 19|E A 3 18 14 29;Z 6 21 11 26|E A 17 18 28 29;Z 20 21 25 26" },
    { "paperclip", IC_TOOLS, "bright yellow", "!k S A 2 21 8 10 20 8 24 12 27 26 13 27 7 23 3 9 17" },
    { "pushpin", IC_TOOLS, "red", "!n L k 11 19 3 28|P A 9 12 14 11 20 16 19 22|P A 13 11 19 5 26 12 20 18;L C 14 11 19 6|P A 17 4 21 1 30 10 27 14" },
    { "ruler", IC_TOOLS, "yellow", "P A 1 22 22 1 30 9 9 30;L k 5 18 8 21;L k 8 15 10 17;L k 11 12 14 15;L k 14 9 16 11;L k 17 6 20 9;L C 2 22 22 2" },
    { "calculator", IC_TOOLS, "teal", "R A 5 2 26 30;L C 5 29 5 2 26 2;I gw 8 5 23 10;R w 8 13 11 15;R w 14 13 17 15;R r 20 13 23 15;R w 8 18 11 20;R w 14 18 17 20;R r 20 18 23 20;R w 8 23 11 25;R w 14 23 17 25;R r 20 23 23 25" },
    { "stopwatch", IC_TOOLS, "gray", "R A 13 1 18 5|!k S A 2 24 7 27 10|E A 4 5 27 28;E w 7 8 24 25;L r 15 16 20 11;L k 15 16 15 10;~X k 23 16 15 23 8 16" },
    { "hourglass", IC_TOOLS, "brown", "P cw 8 5 23 5 23 10 17 16 23 22 23 27 8 27 8 22 14 16 8 10;P y 10 10 21 10 16 15;P y 9 26 15 20 22 26|R A 5 1 26 4;L C 5 1 26 1|R A 5 27 26 30;L C 5 27 26 27" },
    { "clock", IC_TOOLS, "gray", "E A 2 2 29 29;E w 5 5 26 26;L k 15 15 15 8;L k 16 15 16 8;L b 16 16 21 18;~X k 15 6 25 15 15 25 6 15;L C 5 11 11 5" },
    { "flask", IC_TOOLS, "green", "P cw 12 3 19 3 19 12 28 27 26 30 5 30 3 27 12 12;P A 8 20 23 20 28 27 26 30 5 30 3 27;R w 10 1 21 3;~X w 12 24 17 26 14 22;L w 13 6 13 12" },
    { "atom", IC_TOOLS, "red", "!n O b 1 10 30 21;O e 10 1 21 30;S r 1 4 5 14 12 26 25;S r 1 4 5 9 17 26 25|E A 12 12 19 19;X w 14 14" },
    { "battery", IC_TOOLS, "gray", "R s 12 1 19 4|R A 8 4 23 29;L C 9 28 9 5;L B 22 5 22 28;L r 15 8 15 14;L r 12 11 18 11;L r 12 23 18 23" },
    { "thermometer", IC_TOOLS, "red", "P w 12 3 14 1 17 1 19 3 19 20 12 20;E w 9 18 22 30;R A 15 8 16 22;E A 11 20 20 28;L k 20 6 23 6;L k 20 10 23 10;L k 20 14 23 14" },
    { "compass", IC_TOOLS, "yellow", "E A 2 2 29 29;E w 5 5 26 26;P r 21 8 17 17 14 14;P n 10 23 14 14 17 17;X k 15 6 25 15 15 25 6 15" },
    { "blocks", IC_TOOLS, "cyan", "Q r 2 14 7|Q b 15 15 7|Q y 9 2 7" },
    { "cube", IC_TOOLS, "cyan", "Q A 2 2 14" },
    { "package", IC_TOOLS, "brown", "P B 4 12 16 8 28 12 16 16|P A 4 12 16 16 16 30 4 26|P B 28 12 28 26 16 30 16 16|P A 4 12 16 16 12 21 0 17|P A 28 12 16 16 20 21 31 17" },
    // sound and film
    { "speaker", IC_MEDIA, "cream", "P s 2 11 8 11 8 20 2 20|P A 8 11 18 2 18 29 8 20;L C 9 11 17 4|E w 16 3 21 28;L B 20 8 20 23|!n L d 24 9 28 6;L d 25 15 30 15;L d 24 21 28 24" },
    { "speaker box", IC_MEDIA, "black", "K A 5 5 18 25 4;E k 7 14 20 27;E s 10 17 17 24;E k 12 19 15 22;E k 10 7 16 12" },
    { "note", IC_MEDIA, "navy", "P A 11 4 26 1 26 6 11 9;R A 10 4 12 24;R A 24 2 26 21;E A 4 21 12 28;E A 18 18 26 25;L C 12 5 25 2" },
    { "microphone", IC_MEDIA, "teal", "P A 11 14 17 20 5 30 2 27;L C 12 15 4 26|E s 11 2 27 18;~X d 16 5 20 5 23 7 14 9 18 9 22 10 25 11 16 13 20 13 23 14;L w 14 7 17 4" },
    { "headphones", IC_MEDIA, "black", "!k W s 15 17 13 180 360 3|R A 1 15 8 27;L C 2 16 2 26|R A 22 15 29 27;L C 23 16 23 26" },
    { "cassette", IC_MEDIA, "gray", "R A 2 7 29 26;L C 2 25 2 7 29 7;R w 5 9 26 18;R r 5 10 26 11;E k 7 12 13 18;E k 18 12 24 18;X w 10 15 21 15;P B 8 26 10 21 21 21 23 26" },
    { "video tape", IC_MEDIA, "black", "R A 1 7 30 25;L C 1 7 30 7;R w 10 10 21 16;E w 3 12 8 17;E w 23 12 28 17;~L r 12 12 19 12;~L k 12 14 17 14;L k 2 22 29 22" },
    { "camera", IC_MEDIA, "gray", "R A 10 5 20 9|R A 2 9 29 26;L C 2 9 29 9;R B 2 23 29 26;R y 23 11 26 13;R r 4 10 6 11|E k 9 10 22 23;E b 11 12 20 21;X w 13 14 14 13 14 14" },
    { "camcorder", IC_MEDIA, "gray", "P s 21 15 29 10 29 24 21 20|R A 3 12 21 23;L C 3 12 21 12;R k 6 15 9 18;X r 12 15|E d 2 2 12 12;E s 5 5 9 9|E d 12 2 22 12;E s 15 5 19 9" },
    { "clapper", IC_MEDIA, "white", "R A 3 13 28 29;L k 3 17 28 17;L B 28 14 28 29 4 29;R r 6 20 11 26;R b 13 20 18 26;R e 20 20 25 26|P k 3 12 2 8 26 2 28 6;P w 6 7 9 6 11 10 8 11;P w 14 5 17 4 19 8 16 9;P w 22 3 25 2 27 6 24 7" },
    { "film strip", IC_MEDIA, "black", "R k 6 1 25 30;R A 10 2 21 8;R A 10 11 21 19;R A 10 22 21 29;~X w 8 3 8 7 8 11 8 15 8 19 8 23 8 27 23 3 23 7 23 11 23 15 23 19 23 23 23 27;E y 13 12 18 17" },
    { "film reel", IC_MEDIA, "gray", "P k 20 24 30 27 30 30 14 30|E A 2 2 29 29;Z 13 4 18 9;Z 5 10 10 15;Z 21 10 26 15;Z 8 19 13 24;Z 18 19 23 24;E k 14 14 17 17" },
    { "television", IC_MEDIA, "brown", "!n L k 10 1 15 6;L k 21 1 16 6|K A 2 9 23 19 3;I D 4 11 19 25;~L w 6 14 9 14;R k 22 12 23 13;R k 22 16 23 17;~L k 21 21 24 21;~L k 21 23 24 23" },
    { "radio", IC_MEDIA, "red", "!n L k 20 10 28 1|K A 2 12 25 16 3;E k 4 15 14 25;E d 6 17 12 23;I gw 16 14 25 18;R w 17 21 18 22;R w 20 21 21 22;R w 23 21 24 22" },
    { "record player", IC_MEDIA, "brown", "P A 6 13 25 13 30 24 1 24;R B 1 24 30 28|E k 5 13 23 22;E r 11 16 17 19;X w 14 17|!k S s 1 26 12 26 18 20 20" },
    { "piano keys", IC_MEDIA, "white", "R A 1 9 30 26;L k 6 9 6 26;L k 11 9 11 26;L k 16 9 16 26;L k 21 9 21 26;L k 26 9 26 26;R k 4 9 7 19;R k 9 9 12 19;R k 19 9 22 19;R k 24 9 27 19" },
    { "picture", IC_MEDIA, "brown", "R A 2 4 29 27;L C 2 26 2 4 29 4;I c 5 7 26 24;P e 6 23 12 14 17 19 20 16 25 23;E y 18 9 22 13;R g 6 22 25 23" },
    // signs
    { "question", IC_SIGNS, "bright yellow", "T B 8 2 26 30 4 ?|T A 6 1 24 29 4 ?" },
    { "exclamation", IC_SIGNS, "red", "T B 11 2 21 30 2 !|T A 9 1 19 29 2 !" },
    { "info", IC_SIGNS, "white", "E A 2 1 29 23;P A 13 22 21 22 21 30;T b 10 3 21 21 4 i" },
    { "balloon", IC_SIGNS, "cream", "R A 2 5 29 21;R A 3 4 28 22;P A 8 22 15 22 8 29;H k 6 8 25 19 3" },
    { "warning", IC_SIGNS, "bright yellow", "P A 15 1 16 1 30 27 29 29 2 29 1 27;R k 14 10 17 19;R k 14 22 17 25;L C 14 5 4 25" },
    { "stop", IC_SIGNS, "red", "E A 2 2 29 29;S w 4 10 10 20 20;S w 4 20 10 10 20" },
    { "no entry", IC_SIGNS, "red", "E A 2 2 29 29;R w 7 13 24 18" },
    { "check mark", IC_SIGNS, "green", "P A 3 16 8 13 12 20 26 2 29 4 13 29 10 29" },
    { "cross", IC_SIGNS, "red", "S A 4 6 6 25 26;S A 4 25 5 6 27" },
    { "arrow", IC_SIGNS, "green", "P A 2 11 16 11 16 4 29 16 16 28 16 21 2 21;L C 3 12 17 12 17 6" },
    { "pointing hand", IC_SIGNS, "white", "R D 0 10 4 23|P A 5 11 9 9 14 9 28 9 30 11 28 13 18 13 20 15 19 17 19 20 17 22 16 24 9 24 5 22;~L k 13 14 18 14;~L k 13 17 18 17;~L k 13 20 17 20" },
    { "pointer", IC_SIGNS, "white", "!k P A 7 1 7 23 12 18 16 28 19 27 15 17 22 17" },
    { "signpost", IC_SIGNS, "yellow", "R s 14 1 17 30;L w 14 1 14 30|P A 3 5 22 5 27 9 22 13 3 13;L k 7 9 18 9|P g 28 16 10 16 5 20 10 24 28 24;L k 13 20 24 20" },
    { "traffic light", IC_SIGNS, "black", "R A 9 1 22 30;L C 9 1 9 29;E r 12 3 19 10;E y 12 12 19 19;E g 12 21 19 28" },
    { "cone", IC_SIGNS, "orange", "P A 14 1 17 1 24 26 7 26;P w 12 8 19 8 21 14 10 14;P w 9 19 22 19 23 23 8 23|R A 2 26 29 29;L C 2 26 29 26" },
    { "flag", IC_SIGNS, "red", "R d 4 2 6 30;L w 4 2 4 30|P A 7 3 14 5 20 3 28 5 28 17 20 15 14 17 7 15;L C 8 4 14 6 20 4" },
    { "star", IC_SIGNS, "bright yellow", "P A 15 1 19 11 30 12 22 19 25 30 15 23 6 30 9 19 1 12 12 11;L C 15 3 12 12 4 13" },
    { "heart", IC_SIGNS, "red", "E A 3 4 16 17;E A 15 4 28 17;P A 3 13 28 13 16 28 15 28;L C 6 9 9 6" },
    { "shield", IC_SIGNS, "blue", "P A 3 4 15 1 16 1 28 4 28 16 16 30 15 30 3 16;P w 15 3 16 3 16 28 15 28;P w 5 12 26 12 26 15 5 15" },
    { "price tag", IC_SIGNS, "yellow", "!n L k 7 7 3 1|P A 5 11 11 5 29 18 18 29;Z 8 8 11 11;T k 14 13 22 22 2 $" },
    { "chart", IC_SIGNS, "white", "R A 2 3 29 28;L k 5 6 5 25 27 25;R r 8 15 11 24;R b 14 10 17 24;R g 20 6 23 24" },
    { "pie chart", IC_SIGNS, "cyan", "E B 2 9 28 29;E A 2 5 28 25;P r 15 15 15 5 23 7 28 14|P y 18 11 18 1 26 4 30 9" },
    { "first aid", IC_SIGNS, "white", "!k L d 11 7 11 4 20 4 20 7|R A 2 8 29 27;L C 2 8 29 8;L B 29 9 29 27 3 27;R r 13 11 18 24;R r 9 15 22 20" },
    { "life ring", IC_SIGNS, "red", "E w 2 2 29 29;P A 15 15 4 4 14 2 17 2 27 4;P A 15 16 4 27 14 29 17 29 27 27;Z 10 10 21 21" },
    // people
    { "person", IC_PEOPLE, "blue", "P A 3 30 5 24 11 21 20 21 26 24 28 30|R S 13 18 18 22|E S 8 5 23 21;X k 13 13 18 13;L m 14 17 17 17|!n P Z 7 13 7 5 11 1 20 1 24 5 24 13 22 9 15 8 9 9" },
    { "person with long hair", IC_PEOPLE, "pink", "P Z 5 24 6 7 10 2 21 2 25 7 26 24|P A 4 30 6 25 11 22 20 22 25 25 27 30|R S 13 18 18 23|!n E S 9 5 22 20;X k 13 13 18 13;L r 14 16 17 16|!n P Z 8 12 9 5 14 3 20 3 23 7 23 12 20 8 14 8" },
    { "person in a cap", IC_PEOPLE, "red", "P b 3 30 5 24 11 21 20 21 26 24 28 30|E S 8 5 23 21;X k 13 13 18 13;L m 14 17 17 17|P A 7 9 8 4 13 1 18 1 23 4 24 9;L C 9 5 13 2|P A 6 9 28 9 30 11 14 11" },
    { "person with a beard", IC_PEOPLE, "forest", "P A 3 30 5 24 11 21 20 21 26 24 28 30|E S 8 3 23 21;X k 13 11 18 11|!n P Z 8 12 10 16 21 16 23 12 23 18 19 23 12 23 8 18;L m 14 18 17 18;P Z 7 9 8 4 12 1 19 1 23 4 24 9 21 6 10 6" },
    { "punk", IC_PEOPLE, "black", "P A 3 30 5 24 11 21 20 21 26 24 28 30|E S 8 7 23 22;X k 13 14 18 14;L k 13 18 18 18;X y 7 16|P D 9 9 8 2 11 5 13 0 15 4 18 0 19 5 23 2 22 9" },
    { "person in a suit", IC_PEOPLE, "navy", "P A 2 30 4 24 11 20 20 20 27 24 29 30;P w 12 20 19 20 15 28;P r 14 22 17 22 17 26 15 30 14 26|E S 8 4 23 20;X k 13 12 18 12;L m 14 16 17 16;~O k 11 10 15 14;~O k 16 10 20 14|!n P Z 7 12 8 4 13 1 20 2 24 6 23 11 21 6 12 6" },
    { "spy", IC_PEOPLE, "navy", "P A 2 30 4 23 12 18 20 18 28 23 30 30;L C 12 19 15 28 19 19|E S 9 8 22 22;R k 10 13 14 15;R k 17 13 21 15;L k 14 13 17 13|P A 9 9 10 2 21 2 22 9;L k 9 8 22 8|P A 3 10 28 10 25 12 6 12" },
    { "builder", IC_PEOPLE, "orange", "P A 3 30 5 24 11 21 20 21 26 24 28 30;R y 8 23 10 30;R y 21 23 23 30|E S 8 5 23 21;X k 13 13 18 13;L m 14 17 17 17|P y 7 9 8 4 13 1 18 1 23 4 24 9;L w 10 4 13 2|R y 5 9 26 10" },
    { "two people", IC_PEOPLE, "blue", "E A 5 2 11 8;P A 3 10 13 10 16 20 12 18 11 29 9 29 8 21 7 29 5 29 4 18 1 20|E A 20 2 26 8;P A 18 10 28 10 30 20 27 18 26 29 24 29 23 21 22 29 20 29 19 18 16 20" },
    { "handshake", IC_PEOPLE, "blue", "R A 0 10 5 22|R D 26 10 31 22|P S 6 12 12 11 18 14 24 21 22 24 14 22 6 20|P S 25 12 19 11 12 15 13 18 19 17 25 20;~L k 15 18 19 21" },
    { "teddy", IC_PEOPLE, "brown", "E A 5 1 12 8|E A 19 1 26 8|E A 6 14 25 30;E C 11 18 20 27|E A 7 3 24 18;E C 12 10 19 16;R k 11 8 12 9;R k 19 8 20 9;R k 15 11 16 12" },
    // household
    { "phone", IC_HOUSE, "yellow", "P A 8 12 23 12 28 25 3 25;L C 8 12 23 12;R B 3 26 28 28;E w 10 14 21 23;~X k 13 16 16 15 19 16 20 19 18 21 14 21 12 19|P A 2 5 7 2 24 2 29 5 29 10 23 10 22 7 9 7 8 10 2 10;L C 7 3 24 3" },
    { "handset", IC_HOUSE, "yellow", "P A 2 7 7 2 13 6 11 11 20 20 25 18 29 24 24 29 18 28 4 14;L C 4 7 7 4;L C 10 12 18 20" },
    { "mobile phone", IC_HOUSE, "black", "R k 19 1 21 7|R A 9 6 22 30;L C 9 29 9 6 22 6;I gw 11 9 20 14;~X w 12 17 15 17 18 17 12 20 15 20 18 20 12 23 15 23 18 23 12 26 15 26 18 26" },
    { "bulb", IC_HOUSE, "bright yellow", "E A 6 1 25 20;P A 9 17 22 17 19 23 12 23;S w 2 10 9 13 5;L o 13 12 15 16 16 16 18 12|R s 12 23 19 28;L d 12 24 19 24;L d 12 26 19 26;R k 14 29 17 30" },
    { "alarm clock", IC_HOUSE, "red", "S k 2 7 26 4 30;S k 2 23 26 26 30|E A 3 1 11 9|E A 20 1 28 9|E A 3 5 28 29;E w 6 8 25 26;L k 15 17 15 11;L b 15 17 20 19;~X k 15 9 24 17 15 25 7 17" },
    { "house", IC_HOUSE, "cream", "R m 22 3 25 10|R A 5 14 26 29;R ro 13 20 18 29;R c 7 17 11 21;R c 20 17 24 21;X y 17 25|P r 15 2 16 2 30 15 1 15;L m 2 15 29 15" },
    { "car", IC_HOUSE, "red", "P A 2 17 7 15 11 9 22 9 26 15 30 17 30 24 2 24;P cw 12 11 15 11 15 15 9 15;P cw 17 11 21 11 24 15 17 15;L C 3 17 28 17;R y 29 18 30 19|E k 5 19 12 26;E s 7 21 10 24|E k 20 19 27 26;E s 22 21 25 24" },
    { "umbrella", IC_HOUSE, "red", "!k L d 15 14 15 27 17 29 20 29 21 27;L s 16 14 16 26|P A 1 16 4 8 10 3 21 3 27 8 30 16 25 13 20 16 15 13 10 16 6 13;L B 15 3 10 14;L B 16 3 20 14;L C 5 8 10 4" },
    { "mug", IC_HOUSE, "white", "!k E A 19 11 30 24;Z 22 14 27 21|P A 4 8 22 8 21 29 5 29;L C 6 12 7 27;L B 21 12 20 28;E ro 5 6 21 11|!n L d 9 4 8 1;L d 14 4 15 1;L d 19 4 18 1" },
    { "fire", IC_HOUSE, "red", "P A 8 29 3 22 7 13 10 17 13 2 19 11 21 8 28 18 26 25 22 29;P y 11 29 8 23 13 16 16 20 18 13 23 23 20 29;P w 14 29 13 25 16 21 18 25 17 29" },
    { "bomb", IC_HOUSE, "black", "!n L o 19 9 22 5 27 6;X r 28 4 30 6 28 8;X y 29 5 27 4|R d 16 7 21 12|E A 3 8 24 29;S w 2 8 15 12 11" },
    { "tree", IC_HOUSE, "forest", "P ro 13 19 18 19 20 30 11 30|E A 2 8 17 23;E A 14 8 29 23;E A 7 1 24 18;~X g 11 5 15 7 19 4 8 12 13 13 22 11 25 14 6 17 18 17" },
    { "apple", IC_HOUSE, "red", "!n L ro 15 9 16 4|E A 3 8 17 29;E A 13 8 27 29;R A 10 11 20 28;S w 2 7 15 9 12|P g 17 7 20 2 26 2 22 7" },
    { "dice", IC_HOUSE, "white", "Q A 2 2 14;E r 14 7 18 10;E k 5 13 8 16;E k 11 23 14 26;E k 8 18 11 21;E k 19 23 21 26;E k 24 14 26 17" },
    { "playing cards", IC_HOUSE, "white", "P A 2 6 14 2 21 23 9 28;P k 6 9 9 13 6 15 4 12|P A 13 5 29 8 25 29 9 26;P r 20 11 24 17 18 23 14 17" },
    { "coins", IC_HOUSE, "bright yellow", "E A 3 21 20 29|E A 3 17 20 25|E A 3 13 20 21|E A 3 9 20 17;O B 6 10 17 15|E A 13 19 30 28|E A 13 15 30 24;O B 16 16 27 22" },
    { "bank note", IC_HOUSE, "forest", "R A 1 8 30 24;L C 3 10 28 10 28 22 3 22 3 10;E w 11 10 20 22;T e 12 11 19 21 4 $" },
    { "credit card", IC_HOUSE, "blue", "R A 2 7 29 25;L C 2 24 2 7 29 7;R y 5 11 10 15;L w 5 19 20 19;~L w 5 22 14 22;E r 20 17 25 22;E y 23 17 28 22" },
    { "shopping cart", IC_HOUSE, "gray", "!k S d 2 1 5 6 5 11 23 27 23|P A 7 9 30 9 27 19 10 19;~L k 12 9 14 19;~L k 18 9 18 19;~L k 24 9 23 19;~L k 8 14 28 14|E k 10 25 14 29|E k 23 25 27 29" },
    { "gift", IC_HOUSE, "red", "R A 4 13 27 29;L C 4 13 4 28;R y 14 13 17 29|R A 2 9 29 13;L C 2 9 29 9;R y 14 9 17 13|!k E y 8 2 15 9;Z 10 4 13 7;E y 16 2 23 9;Z 18 4 21 7" },
    { "trophy", IC_HOUSE, "bright yellow", "!k W y 8 8 5 90 270 2;W y 23 8 5 270 450 2|P A 8 2 23 2 22 13 18 18 13 18 9 13;L C 10 4 11 13;L B 21 4 20 13|R A 14 18 17 25|R ro 8 25 23 30;~R y 12 27 19 28" },
    { "cactus", IC_HOUSE, "forest", "P A 12 4 14 2 17 2 19 4 19 26 12 26;P A 4 9 7 9 7 14 12 14 12 18 4 18;P A 27 6 24 6 24 12 19 12 19 16 27 16;L C 13 4 13 25;~X w 16 7 16 12 16 17 5 12 25 10|P ro 8 23 23 23 21 30 10 30" },
    { "trash can", IC_HOUSE, "gray", "P A 5 8 26 8 23 30 8 30;L C 8 11 10 28;~L B 13 11 13 28;~L B 17 11 17 28;L B 22 11 21 28|E s 3 4 28 10;E k 5 5 26 9" },
    { "full trash can", IC_HOUSE, "gray", "P w 6 9 9 2 14 5 18 1 23 4 26 9;~L b 10 5 12 7;~L b 17 4 20 6|P A 5 9 26 9 23 30 8 30;L C 7 10 9 28;~P e 15 14 20 20 10 20;~P A 15 17 17 19 13 19;L B 24 10 22 28" },
    { "door", IC_HOUSE, "brown", "R s 6 1 25 30;R A 8 3 23 30;L C 8 3 8 30;I A 11 6 20 14;I A 11 17 20 27;R y 21 16 22 17" },
    { "bricks", IC_HOUSE, "red", "R A 1 5 30 28;L s 1 10 30 10;L s 1 16 30 16;L s 1 22 30 22;L s 9 5 9 10;L s 20 5 20 10;L s 4 10 4 16;L s 15 10 15 16;L s 26 10 26 16;L s 9 16 9 22;L s 20 16 20 22;L s 4 22 4 28;L s 15 22 15 28;L s 26 22 26 28" },
    { "globe", IC_HOUSE, "blue", "E A 2 2 29 29;P g 8 5 14 4 17 6 13 10 14 13 10 15 9 20 6 17 4 11;P g 20 8 25 9 27 15 23 22 20 19 21 14 18 12;P g 13 22 18 23 16 27 13 26;~P w 10 4 16 3 13 6;~L B 28 18 24 25 17 28;~X w 7 7 6 9" },
    { "globe on a stand", IC_HOUSE, "blue", "E y 7 27 24 30;R y 14 24 17 28|!k W y 14 13 14 270 450 2|E A 3 2 25 24;P g 7 6 13 5 14 9 10 12 11 16 7 15;P g 17 9 22 11 21 18 17 17 18 13" },
    // program things
    { "window", IC_COMPUTER, "gray", "R A 1 3 30 28;L C 1 27 1 3 30 3;R n 3 5 28 9;~R s 25 6 27 8;~R s 21 6 23 8;~X w 5 7 7 7 9 7;I w 3 11 28 26" },
    { "program list", IC_COMPUTER, "gray", "R A 1 3 30 28;L C 1 27 1 3 30 3;R n 3 5 28 9;I w 3 11 28 26;R r 6 13 9 15;R b 14 13 17 15;R g 22 13 25 15;R c 6 20 9 22;R y 14 20 17 22;R p 22 20 25 22;~L k 5 17 10 17;~L k 13 17 18 17;~L k 21 17 26 17;~L k 5 24 10 24;~L k 13 24 18 24;~L k 21 24 26 24" },
    { "sliders", IC_COMPUTER, "gray", "R A 6 2 25 29;L C 6 28 6 2 25 2;L B 25 3 25 29 7 29;I w 9 5 22 10;L k 10 13 10 26;L k 15 13 15 26;L k 20 13 20 26;B A 8 21 12 24;B A 13 15 17 18;B A 18 18 22 21" },
    { "magic wand", IC_TOOLS, "black", "!k S A 3 4 28 18 13;S w 3 18 13 20 11|!n P y 25 1 26 5 30 6 26 7 25 11 24 7 20 6 24 5;X y 17 4 28 13 30 2 15 8" },
#define IC_MORE_OBJECTS
#include "icondata2.h"
#undef IC_MORE_OBJECTS
#include "icondata3.h"
#include "icondata4.h"
#include "icondata5.h"
#include "icondata6.h"
#include "icondata7.h"
#include "icondata8.h"
};
static const int NICO = cnt(ICOBJ), NIOBJ = NICO + NMOTIF;   // after the pixel objects come all the motifs of the web gifs
static const char* icName(int o) { return o < NICO ? ICOBJ[o].name : MOTIFS[o - NICO].name; }
static int icObj(const std::string& n) { for (int i = 0; i < NICO; i++) if (n == ICOBJ[i].name) return i; return -1; }
static const int OLD_ICO = icObj("club flyer");   // recipe codes from before icondata4.h stand on this number
static int icPaint(const char* n) { for (int i = 0; i < cnt(PAINTS); i++) if (!strcmp(PAINTS[i].name, n)) return i; return -1; }

// Compositions use the same language plus "@what x y size": 1 the main thing, 2 the helper, p somebody, any object by name (_ for a space); "@t which color x0 y0 x1 y1 face" letters (which: 0 all, 1 first word, 2 second), "@g kind" a gauge.
struct IcComp { int kind; const char *name, *paint, *art; };
#define HAND_ "|R b 0 24 5 31|P w 6 24 13 23 21 25 30 27 30 29 20 30 13 31 6 30"
#define PIPE_ "|R s 0 27 31 28|R y 13 25 18 30;L w 13 25 18 25"
#define BACK_ "P A 2 26 2 9 4 6 11 6 13 9 25 9 25 26;L C 3 24 3 10 24 10|"
#define FRONT_ "|P A 2 30 6 17 30 17 26 30;L C 4 28 7 18 28 18;L B 4 29 26 29 29 19"
static const IcComp ICOMP[] = {
    { KD_I_THING, "alone", "", "@1 0 0 32" },
    { KD_I_PAIR, "lower right", "", "@1 0 0 27|@2 13 13 19" }, { KD_I_PAIR, "lower left", "", "@1 5 0 27|@2 0 13 19" }, { KD_I_PAIR, "upper right", "", "@1 0 5 27|@2 14 0 18" }, { KD_I_PAIR, "in front", "", "@1 1 0 26|@2 8 14 18" }, { KD_I_PAIR, "on a string", "", "!n L r 9 8 16 4 24 8 26 14|@1 0 9 23|@2 16 12 16" },
    { KD_I_FOLDER, "closed", "yellow", "@folder 0 0 32|@1 7 10 17" }, { KD_I_FOLDER, "open", "yellow", BACK_ "@1 6 0 21" FRONT_ }, { KD_I_FOLDER, "with papers", "yellow", BACK_ "@blank_page 8 0 22|@1 13 6 12" FRONT_ }, { KD_I_FOLDER, "stacked", "yellow", "@folder 9 -2 23|@folder 5 3 23|@folder 0 8 24|@1 6 15 12" }, { KD_I_FOLDER, "in a box", "yellow", "@folder 3 -1 21|@folder 8 2 21|@1 13 7 11|K s 1 19 24 11 4;B s 9 22 18 26;L k 11 24 16 24" }, { KD_I_FOLDER, "program group", "yellow", "@folder 0 0 28|@window 10 12 21|@1 14 18 13" }, { KD_I_FOLDER, "shared", "yellow", "@folder 2 -2 28|@1 9 7 14" HAND_ }, { KD_I_FOLDER, "on the network", "yellow", "@folder 2 -3 28|@1 9 6 14" PIPE_ }, { KD_I_FOLDER, "with a helper", "yellow", "@folder 0 0 28|@1 4 8 14|@2 15 14 17" },
    { KD_I_PAPER, "page", "white", "@blank_page 0 0 32|@1 7 10 17" }, { KD_I_PAPER, "page with text", "white", "@blank_page 0 0 32|!n H b 9 5 16 8 2;H b 9 23 21 27 2|@1 9 10 13" }, { KD_I_PAPER, "wide page", "white", "P A 1 5 24 5 30 11 30 26 1 26;L B 29 13 29 25 2 25|!n P s 24 5 24 11 30 11;L k 24 4 24 11 31 11|@1 5 8 17" }, { KD_I_PAPER, "stack", "white", "P A 13 1 23 1 28 6 28 25 13 25|P A 9 3 19 3 24 8 24 28 9 28|P A 4 5 15 5 20 10 20 30 4 30|!n P s 15 5 15 10 20 10;L k 15 4 15 10 21 10|@1 5 13 14" }, { KD_I_PAPER, "notepad", "white", "R A 5 4 26 30;L B 26 5 26 30 6 30;H s 8 8 23 29 3|!n L k 7 1 7 5;L k 10 1 10 5;L k 13 1 13 5;L k 16 1 16 5;L k 19 1 19 5;L k 22 1 22 5;L k 25 1 25 5|@1 8 9 16" }, { KD_I_PAPER, "torn off", "cream", "P A 5 2 26 2 26 27 24 29 21 26 18 30 15 27 12 30 9 27 7 29 5 27|@1 7 5 18" }, { KD_I_PAPER, "book", "violet", "P w 9 27 27 22 28 25 11 30;~L s 11 28 27 24|P A 4 6 21 2 27 22 9 27;L C 6 7 21 3;L B 5 7 10 26|@1 9 7 14" }, { KD_I_PAPER, "letter", "yellow", "R A 1 8 29 26;L B 29 9 29 26 2 26;L k 1 8 15 18 29 8|@2 14 13 18" }, { KD_I_PAPER, "in an envelope", "cream", "P B 2 14 15 5 16 5 29 14 29 30 2 30|@1 5 0 21|P A 2 15 15 24 16 24 29 15 29 30 2 30;L B 3 29 12 22;L B 28 29 19 22" }, { KD_I_PAPER, "with a helper", "white", "@page 0 0 28|@2 12 13 19" }, { KD_I_PAPER, "form", "white", "@blank_page 0 0 32|!n L k 9 11 9 13;L b 12 12 21 12;L k 9 16 9 18;L b 12 17 21 17;L k 9 21 9 23;L b 12 22 19 22|@2 14 15 17" },
    { KD_I_WINDOW, "window", "gray", "@window 0 0 32|@1 8 11 16" }, { KD_I_WINDOW, "setup", "gray", "@window 8 -1 23|@1 13 5 14|@package 0 13 19" }, { KD_I_WINDOW, "wizard", "gray", "@window 0 7 26|@1 5 15 15|@magic_wand 14 0 18" }, { KD_I_WINDOW, "two windows", "gray", "@window 0 0 21|@window 9 10 23|@1 14 17 13" }, { KD_I_WINDOW, "dos box", "gray", "R s 1 3 30 28;L w 1 27 1 3 30 3;R n 3 5 28 8;R k 3 9 28 26;T w 4 11 14 16 3 C:|!n L w 16 16 18 16|@2 14 13 16" }, { KD_I_WINDOW, "message box", "gray", "R s 1 4 30 27;L w 1 26 1 4 30 4;R n 3 6 28 9;B s 11 22 21 26|!n L k 20 13 27 13;L k 20 16 27 16;L k 20 19 24 19|@2 3 9 15" }, { KD_I_WINDOW, "button", "gray", "!k B A 0 0 31 31;L C 1 30 1 1 30 1;L B 30 1 30 30 1 30|@1 4 4 24" }, { KD_I_WINDOW, "with a helper", "gray", "@window 0 0 27|@1 6 9 13|@2 14 14 18" }, { KD_I_WINDOW, "start menu", "gray", "R s 1 1 21 30;L w 1 29 1 1 21 1;R n 3 3 7 28;H k 11 5 18 27 4|@1 14 13 18" },
    { KD_I_MOVE, "to the corner", "", "@1 0 0 17|!n L b 19 5 26 5 26 11;L b 24 9 26 11 28 9|@2 15 15 17" }, { KD_I_MOVE, "over and back", "", "@1 0 0 17|!1 L r 19 5 26 5 26 11;L r 24 9 26 11 28 9|!2 L b 12 26 5 26 5 20;L b 3 22 5 20 7 22|@2 15 15 17" }, { KD_I_MOVE, "side by side", "", "@1 0 13 16|@2 16 13 16|!n L r 7 10 7 5 24 5 24 10;L r 22 8 24 10 26 8" }, { KD_I_MOVE, "flying sheets", "", "@1 0 14 17|@2 15 14 17|!1@page 0 3 10|!2@page 6 0 10|!3@page 13 0 10|!4@page 20 3 10" }, { KD_I_MOVE, "on the line", "", "@1 0 0 17|@2 15 15 17|!n X k 7 18 7 20 7 22 7 24 7 26 9 27 11 27 13 27|!1 R r 5 17 8 20|!2 R r 5 21 8 24|!3 R r 7 25 10 28|!4 R r 12 25 15 28" }, { KD_I_MOVE, "by cable", "", "!k S y 2 7 18 7 27 24 27 24 18|@1 0 2 17|@2 15 2 17" }, { KD_I_MOVE, "not allowed", "", "@1 0 0 18|@2 14 14 18|!n W r 15 15 8 0 360 2;S r 2 10 10 20 20" }, { KD_I_MOVE, "making a copy", "", "@1 0 0 20|@1 12 12 20|!n L r 22 4 27 4 27 9;L r 25 7 27 9 29 7" }, { KD_I_MOVE, "through the globe", "", "@globe 6 5 21|@1 0 0 14|@2 17 17 15" }, { KD_I_MOVE, "by phone", "", "@1 0 0 16|@2 16 0 16|@phone 7 15 17|!1 X r 4 18 5 20 6 22|!2 X r 26 18 25 20 24 22" }, { KD_I_MOVE, "by infrared", "", "!k R s 0 2 2 29|!k R s 29 2 31 29|!n E e 1 11 6 20;L g 3 13 4 13|!n E m 25 11 30 20;L r 26 13 27 13|!1 R r 9 13 10 18|!2 R r 14 13 15 18|!3 R r 19 13 20 18|@1 8 0 13|@2 11 19 13" }, { KD_I_MOVE, "big arrow", "", "@1 0 0 18|@2 14 14 18|P g 11 9 17 9 17 5 25 12 17 19 17 15 11 15" },
    { KD_I_DRIVE, "drive", "gray", "K A 2 19 24 9 4;R k 5 23 21 23;L C 5 24 21 24;X g 5 26|@1 7 0 18" }, { KD_I_DRIVE, "disc drive", "gray", "@disc_drive 0 0 32|@2 16 0 15" }, { KD_I_DRIVE, "network drive", "gray", "K A 3 14 22 8 4;R k 6 17 20 17;X g 6 20" PIPE_ "|@1 8 -1 16" }, { KD_I_DRIVE, "network drive, gone", "gray", "K A 3 14 22 8 4;R k 6 17 20 17;X d 6 20" PIPE_ "|S r 3 9 22 23 31;S r 3 23 22 9 31|@1 8 -1 16" }, { KD_I_DRIVE, "server", "gray", "K A 4 6 15 24 4;B A 5 8 17 11;B A 5 13 17 16;R k 7 15 15 15;X g 6 20;X r 8 20;~L d 6 24 16 24;~L d 6 26 16 26|@1 14 13 18" }, { KD_I_DRIVE, "expansion card", "green", "@circuit_card 0 0 32|@1 6 7 17" }, { KD_I_DRIVE, "shared", "gray", "K A 3 13 22 8 4;R k 6 16 20 16;X g 6 19|@1 8 -1 15" HAND_ }, { KD_I_DRIVE, "pipe", "gray", "@1 6 0 23" PIPE_ }, { KD_I_DRIVE, "neighborhood", "gray", "!n L k 7 15 7 18 24 18 24 15;L k 15 18 15 21|@computer 0 0 15|@computer 17 0 15|@1 8 16 16" }, { KD_I_DRIVE, "tray", "teal", "P B 4 13 27 13 30 22 1 22|@1 6 2 20|R A 1 21 30 27;L C 1 21 30 21;I A 11 23 20 25" },
    { KD_I_SCREEN, "monitor", "gray", "E A 7 25 24 30;R d 13 24 18 27|K A 2 4 24 20 3;I D 4 6 23 20;X g 22 22|@1 7 6 14" }, { KD_I_SCREEN, "computer", "gray", "K A 2 23 24 6 4;R k 16 25 23 26;X g 4 27|K A 4 4 20 17 4;I D 6 6 21 19|@1 7 6 14" }, { KD_I_SCREEN, "big picture", "gray", "R A 0 0 31 26;L C 0 25 0 0 31 0;L B 31 1 31 26 1 26;I D 2 2 29 23;X g 28 25|P A 12 27 19 27 22 31 9 31|@1 5 2 21" }, { KD_I_SCREEN, "laptop", "gray", "R A 5 1 26 19;L C 5 1 26 1;I D 7 3 24 17|P A 4 21 27 21 31 29 0 29;P B 6 22 25 22 27 26 4 26;~L C 5 24 26 24|@1 8 3 14" }, { KD_I_SCREEN, "compact", "cream", "K A 4 6 20 24 4;I c 6 8 21 20;L d 13 25 21 25;X r 7 27|@1 7 7 14" }, { KD_I_SCREEN, "with a helper", "gray", "@computer 0 0 28|@2 13 13 19" }, { KD_I_SCREEN, "television", "brown", "!n L k 10 1 15 6;L k 21 1 16 6|K A 2 9 23 19 3;I D 4 11 19 25;R k 22 12 23 13;R k 22 16 23 17|@1 5 11 14" }, { KD_I_SCREEN, "somebody at it", "gray", "@computer 10 0 22|@p 0 9 23" }, { KD_I_SCREEN, "handheld", "slate", "R A 6 1 25 30;L C 6 29 6 1 25 1;L B 25 2 25 30 7 30;I gw 8 4 23 21;B A 8 24 11 27;E d 14 23 18 27;B A 20 24 23 27|@1 9 5 14" },
    { KD_I_DISK, "floppy", "blue", "P A 2 1 28 1 30 3 30 30 2 30;L C 3 2 3 29|!n R w 6 1 26 18;L s 6 18 26 18|!n R s 9 22 23 30;L w 9 22 23 22;R k 18 24 21 29|@1 8 1 16" }, { KD_I_DISK, "disc", "gray", "@disc -1 -1 29|@1 14 14 18" }, { KD_I_DISK, "big floppy", "black", "R A 1 1 30 30;L C 1 29 1 1 30 1;R w 3 3 14 8;E d 11 11 20 20;Z 13 13 18 18;P k 14 24 17 24 17 29 14 29;R k 29 6 31 9|@2 14 14 18" }, { KD_I_DISK, "cassette", "gray", "@cassette 0 -2 32|@1 14 14 18" }, { KD_I_DISK, "cartridge", "gray", "P A 3 1 28 1 28 26 25 26 25 30 6 30 6 26 3 26;L C 3 25 3 1 28 1;~L B 5 3 5 6;~L B 26 3 26 6;R w 6 6 25 23|@1 7 6 18" }, { KD_I_DISK, "disc in a sleeve", "white", "@disc 5 -1 27|R A 1 9 23 30;L C 1 29 1 9 23 9;L B 23 10 23 30 2 30|@1 3 11 18" }, { KD_I_DISK, "pile of floppies", "gray", "@floppy 10 -1 21|@floppy 5 4 22|@floppy 0 9 23|@2 14 15 17" }, { KD_I_DISK, "smart card", "yellow", "R A 1 6 30 26;L C 1 25 1 6 30 6;L B 30 7 30 26 2 26;R y 4 11 11 17;L k 4 14 11 14;L k 7 11 7 17;L k 5 22 14 22|@1 14 8 16" },
    { KD_I_SIGN, "balloon", "white", "R A 1 4 30 23;R A 3 2 28 25;P A 20 25 27 25 27 31|@1 6 4 20" }, { KD_I_SIGN, "forbidden", "", "@1 3 3 26|!n W r 15 15 14 0 360 3;S r 3 6 6 25 25" }, { KD_I_SIGN, "crossed out", "", "@1 2 2 28|S r 3 4 4 27 27;S r 3 27 4 4 27" }, { KD_I_SIGN, "round button", "slate", "!k E A 0 0 31 31;E s 2 2 27 27|@1 5 5 21" }, { KD_I_SIGN, "road sign", "bright yellow", "P A 15 0 16 0 31 15 31 16 16 31 15 31 0 16 0 15;L k 15 2 29 15 16 29 2 15 15 2|@1 7 7 18" }, { KD_I_SIGN, "warning about", "bright yellow", "P A 15 0 16 0 31 28 30 30 1 30 0 28|!n L k 15 3 28 28 3 28 15 3|@1 8 13 16" }, { KD_I_SIGN, "postmark", "white", "!n L d 21 8 24 7 27 9 31 8;L d 22 13 25 12 28 14 31 13;L d 22 18 25 17 28 19 31 18|E A 0 4 21 25|@1 2 6 17" }, { KD_I_SIGN, "award", "red", "P A 8 18 14 20 12 31 8 28 4 30|P A 23 18 17 20 19 31 23 28 27 30|E y 4 0 27 22;E w 7 3 24 19|@1 8 4 15" }, { KD_I_SIGN, "spotlit", "", "!n P y 16 16 0 5 0 13;P y 16 16 31 5 31 13;P y 16 16 10 0 20 0;P y 16 16 5 31 14 31;P y 16 16 20 31 28 31;P y 16 16 0 20 0 27;P y 16 16 31 20 31 26|@1 5 5 22" }, { KD_I_SIGN, "flag", "red", "R d 2 1 4 31;L w 2 1 2 31|P A 5 2 13 4 21 2 30 4 30 22 21 20 13 22 5 20|@1 9 3 17" },
    { KD_I_LETTER, "two letters", "gray", "@t 1 A 0 0 20 20 4|@t 2 b 10 9 31 31 4" }, { KD_I_LETTER, "on a page", "white", "@blank_page 0 0 32|!n@t 1 D 8 9 22 27 4" }, { KD_I_LETTER, "stacked", "white", "!k@t 1 A 0 0 31 15 7|!k@t 2 A 0 16 31 31 7" }, { KD_I_LETTER, "on a tile", "navy", "R A 0 0 31 31;L C 0 30 0 0 31 0|!n@t 0 w 3 6 28 26 4" }, { KD_I_LETTER, "under a line", "white", "R A 1 1 30 30|!n@t 1 r 3 4 28 15 4;|!n R D 3 17 28 18|!n@t 2 k 3 21 28 28 7" }, { KD_I_LETTER, "on a ball", "blue", "E A 0 0 31 31;S w 2 7 10 11 6|!n@t 1 w 4 8 27 24 2" }, { KD_I_LETTER, "with a pencil", "white", "@blank_page 0 0 32|!n@t 1 D 8 9 20 22 4|@pencil 11 11 20" }, { KD_I_LETTER, "on a chip", "black", "!k R s 2 7 29 8;R s 2 12 29 13;R s 2 17 29 18;R s 2 22 29 23|R A 5 3 26 27;L C 6 4 25 4|!n@t 1 w 7 8 24 22 2" }, { KD_I_LETTER, "with a thing", "", "@1 0 0 26|@t 1 D 13 12 31 31 4" }, { KD_I_LETTER, "key cap", "cream", "P B 2 2 29 2 31 30 0 30|R A 5 3 26 24;L C 5 23 5 3 26 3|!n@t 1 k 8 6 23 21 2" },
    { KD_I_GAUGE, "battery", "gray", "@g 0" }, { KD_I_GAUGE, "levels", "gray", "@g 1" }, { KD_I_GAUGE, "needle", "", "@g 2" }, { KD_I_GAUGE, "volume", "cream", "@g 3" }, { KD_I_GAUGE, "loading", "gray", "@g 4" }, { KD_I_GAUGE, "signal", "", "@g 5" }, { KD_I_GAUGE, "clock", "gray", "@g 6" }, { KD_I_GAUGE, "disk space", "cyan", "@g 7" }, { KD_I_GAUGE, "equalizer", "black", "@g 8" }, { KD_I_GAUGE, "rating", "", "@g 9" }, { KD_I_GAUGE, "arrows", "", "@g 10" },
    { KD_I_PEOPLE, "with a thing", "", "@p 0 0 26|@1 13 13 19" }, { KD_I_PEOPLE, "program user", "gray", "@window 9 0 23|@1 15 7 12|@p 0 7 24" }, { KD_I_PEOPLE, "two of them", "", "@q 11 0 21|@p 0 6 25" }, { KD_I_PEOPLE, "papers of", "white", "@pages 9 0 23|@p 0 13 19" }, { KD_I_PEOPLE, "thinking of", "white", "E w 11 0 31 17|!k E w 12 18 15 21|@1 14 1 14|@p 0 13 19" }, { KD_I_PEOPLE, "id card", "white", "R A 1 5 30 27;L B 30 6 30 27 2 27;R D 1 5 30 8|!n H k 18 12 27 24 3|@p 2 9 16" }, { KD_I_PEOPLE, "a crowd", "", "@q 0 0 18|@p 14 0 18|@q 6 11 21" }, { KD_I_PEOPLE, "portrait", "brown", "R A 1 1 30 30;L C 1 29 1 1 30 1;I D 4 4 27 27|!n@p 5 5 22" }, { KD_I_PEOPLE, "alone", "", "@p 0 0 32" },
#define IC_MORE_COMPS
#include "icondata2.h"
#undef IC_MORE_COMPS
};
// little things on top, used on any icon
struct IcOver { const char *name, *art; };
static const IcOver OVERS[] = { { "none", "" }, { "shortcut", "!k R w 0 21 10 31;P k 3 23 8 23 8 28 6 26 4 29 3 28 5 25" }, { "shared", "R b 0 25 5 31|P w 6 25 13 24 21 26 30 28 30 30 20 31 6 31" }, { "input", "!k P m 1 3 3 1 7 5 9 3 10 10 3 9 5 7" }, { "forbidden", "!n W r 15 15 14 0 360 3;S r 3 6 6 25 25" }, { "crossed out", "!n S r 3 5 5 26 26;S r 3 26 5 5 26" }, { "error", "@stop 18 18 14" }, { "warning", "@warning 17 17 15" }, { "question", "@info 17 17 15" }, { "locked", "@padlock 18 17 14" }, { "done", "@check_mark 17 17 15" }, { "waiting", "@hourglass 18 16 15" }, { "new", "!n L y 6 0 6 12;L y 0 6 12 6;L y 2 2 10 10;L y 10 2 2 10;X w 6 6 5 6 7 6 6 5 6 7" }, { "starred", "@star 18 18 14" }, { "zipped", "!n X k 15 1 16 2 15 3 16 4 15 5 16 6 15 7 16 8 15 9 16 10 15 11 16 12;X y 16 1 15 2 16 3 15 4 16 5 15 6 16 7 15 8 16 9 15 10 16 11 15 12|!k R s 14 13 17 18" }, { "number 2", "!k E r 18 18 31 31;T w 21 20 28 29 2 2" }, { "on fire", "@fire 16 16 16" }, { "loved", "@heart 18 18 14" }, { "with cobwebs", "!n L w 0 12 12 0;L w 0 7 7 0;L w 0 0 10 10;L w 0 0 14 4;L w 0 0 4 14;X k 14 15 15 15 14 16 15 16 13 14 16 14 13 17 16 17" }, { "bitten off", "!n Z 22 -5 38 11" },
#define IC_MORE_OVERS
#include "icondata2.h"
#undef IC_MORE_OVERS
};
// the machine it was drawn for
enum { ER_95, ER_31, ER_98, ER_XP, ER_MAC7, ER_MAC1, ER_NEXT, ER_AMIGA, ER_PALM, ER_CGA, ER_EGA, ER_VBOY, ER_COUNT };
static const char* const ER_NAMES[] = { "Windows 95", "Windows 3.1", "Windows 98", "millennium", "System 7", "1984", "four grays", "Workbench", "handheld", "CGA", "DOS shell", "red screen" };
static_assert(cnt(ER_NAMES) == ER_COUNT, "a system has no name");
enum { IS_NORMAL, IS_PICKED, IS_GRAY, IS_CUT, IS_BUTTON, IS_TILE, IS_INVERT, IS_COUNT }; static const char* const IS_NAMES[] = { "normal", "selected", "grayed out", "cut", "on a button", "on a tile", "inverted" };
enum { IM_STILL, IM_SEARCH, IM_BLINK, IM_HOP, IM_STEPS, IM_BOUNCE, IM_GLINT, IM_TURN, IM_SHAKE, IM_SWING, IM_COUNT }; static const char* const IM_NAMES[] = { "still", "looking around", "blinking", "hopping", "step by step", "bouncing", "glint", "turning", "shaking", "rocking" };
static const char* const ICSHADOW[] = { "none", "gray", "speckled", "black" }; static const char* const ICLABEL[] = { "none", "white", "black", "selected" }; static const char* const ICLEVEL[] = { "empty", "low", "a third", "half", "high", "full" };
static_assert(cnt(IS_NAMES) == IS_COUNT && cnt(IM_NAMES) == IM_COUNT, "an icon state or movement has no name");
static const int ICSIZES[] = { 16, 24, 32, 48, 64 };
static const std::vector<int>& icComps(int k) { static const std::vector<std::vector<int>> V = [] { std::vector<std::vector<int>> o(KD_PHONE - KD_ICO); for (int i = 0; i < cnt(ICOMP); i++) o[ICOMP[i].kind - KD_ICO].push_back(i); return o; }(); return V[k - KD_ICO]; }
static const std::vector<const char*>& icOpts(int k) { static const std::vector<std::vector<const char*>> V = [] { std::vector<std::vector<const char*>> o(KD_PHONE - KD_ICO); for (auto& c : ICOMP) o[c.kind - KD_ICO].push_back(c.name); return o; }(); return V[k - KD_ICO]; }
// small things that work as a helper in the corner
static const char* const HELPERS[] = { "phone", "phone", "magnifier", "magnifier", "padlock", "key", "clock", "gear", "question", "pencil", "pencil", "warning", "stop", "globe", "star", "note", "pointing hand", "pointer", "plug", "wrench", "bulb", "hourglass", "speaker", "heart", "battery", "magic wand", "info", "check mark", "cross", "arrow", "disc", "floppy", "letter", "page", "mug", "bomb", "scissors", "brush", "coins", "umbrella", "hammer", "handset", "fire", "person",
#define IC_MORE_HELPERS
#include "icondata2.h"
#undef IC_MORE_HELPERS
};
static const int IC_ORDER[] = { R_KIND, R_LAYOUT, R_OBJ, R_OBJ2, R_PAINT, R_ERA, R_SIZE, R_LEVEL, R_OVER, R_ISTATE, R_ISHADOW, R_IMOVE, R_ILABEL, R_FRAMES, R_DELAY, R_SEED };   // rolled and listed in this order
static const char* const LETTERS[] = { "T T", "MS DUS", "A a", "B2 B", "X Y", "3D", "W !", "N C", "CD 2", "R U", "IP ?", "UN DO", "Q &A", "WI FI", "56 K", "Y 2K", "A Z", "SO DA", "HT ML", "E Z", "OK", "PC", "GO", "NO", "V 4", "@", "WWW", "F1", "&", "ZZ TOP", "DO S", "EX E", "BA T", "TX T", "32 BIT", "16 BIT", "ON OFF", "IN OUT", "HI LO", "AM FM",
#define IC_MORE_LETTERS
#include "icondata2.h"
#undef IC_MORE_LETTERS
};

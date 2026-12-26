// saverdata.h - what each screensaver is called and which options it has. Included by gen.h.
#pragma once

enum { U_M = 1, U_2 = 2, U_W = 4, U_I = 8, U_S = 16, U_A = 32, U_B = 64, U_N = 128, U_Z = 256, U_T = 512 };   // motif, 2nd motif, words and font, letter fill, solid, material and spin, background, amount, size, trails
struct SvDef { int use; std::vector<const char*> opts; float warm; };   // warm: seconds it has already been running when the gif starts
static const SvDef& svDef(int kind) {   // in the order of the kinds in styles.h
    static const SvDef S[] = {
        { U_M | U_2 | U_N | U_Z | U_T, { "out of the middle", "in a spiral", "out of a corner" }, 5 },
        { U_M | U_2 | U_B | U_N | U_Z, { "diagonal", "sideways", "rising", "falling" }, 3 },
        { U_N | U_Z | U_T, { "straight ahead", "spinning", "hyperspace", "nebula" }, 4 },
        { U_N | U_T, { "polygons", "single lines", "mirrored" }, 4 },
        { U_N | U_T, { "loops", "strings", "butterfly" }, 4 },
        { U_N | U_Z, { "plastic", "chrome", "candy cane", "thin", "ball joints" }, 5 },
        { U_M | U_B, { "red brick", "your background", "all wallpaper" }, 2 },
        { U_W | U_A | U_B | U_Z, { "bouncing around", "in the middle", "twins" }, 1 },
        { U_M | U_S | U_A | U_B | U_N | U_Z, { "bouncing around", "in a ring", "one giant" }, 1 },
        { U_M | U_W | U_I | U_B | U_Z, { "straight", "wavy", "opening crawl", "stacked" }, 3 },
        { U_M | U_W | U_I | U_B | U_Z | U_T, { "word", "motif", "motif and word", "in a badge" }, 2 },
        { U_W | U_N | U_Z, { "code", "zeros and ones", "your words" }, 4 },
        { U_M | U_N | U_Z | U_T, { "bursts", "rings", "motif shapes", "willow" }, 3 },
        { U_M | U_N | U_Z, { "reef", "deep sea", "strange guests" }, 3 },
        { U_Z, { "classic", "rings", "checkered", "liquid" }, 1 },
        { U_M | U_W | U_Z, { "bonfire", "burning word", "burning motif", "palette fire" }, 3 },
        { U_B, { "round", "square", "star", "twisting" }, 1 },
        { U_M | U_2 | U_B, { "six mirrors", "eight mirrors", "twelve mirrors", "square mirrors" }, 1 },
        { U_Z, { "cube and ball", "spikes", "twist", "donut" }, 1 },
        { U_N | U_Z, { "all over", "in a lamp", "outlines" }, 3 },
        { U_M | U_N, { "snow", "blizzard", "falling leaves", "rain" }, 4 },
        { U_M | U_B | U_N, { "raindrops", "a finger", "downpour" }, 2 },
        { U_M | U_W | U_B, { "drip", "falling blocks", "dissolve", "swirl" }, 1.6f },
        { U_M | U_W | U_B, { "desktop", "picture", "big motif" }, 3 },
        { U_M | U_W | U_B | U_Z, { "flashlight", "two beams", "magnifier" }, 1 },
        { U_Z, { "classic", "high life", "sparks", "maze" }, 3 },
        { U_Z, { "julia", "dive" }, 1 },
        { U_N, { "gears", "pendulum", "string art", "roses" }, 5 },
        { U_M | U_W | U_B | U_Z, { "analog", "digital", "flip cards" }, 0 },
        { 0, { "hills", "wireframe", "canyon", "islands" }, 1 },
        { U_M | U_W | U_B | U_N | U_Z, { "worms", "swarm", "eating the desktop" }, 3 },
        { U_M | U_N, { "clear night", "rainy night", "moonrise" }, 6 },
        { U_M | U_W | U_I | U_B, { "mixed", "wipes", "blinds", "dissolves", "pushes" }, 2 },
        { 0, { "defrag", "disk check", "format" }, 5 },
        { U_B | U_N | U_Z, { "bouncing", "floating", "checkered giant" }, 1 },
        { U_M, { "day and night", "stormy", "alien sky" }, 2 },
        { U_M, { "night highway", "desert", "along the sea", "snow pass" }, 1 },
        { U_M | U_N, { "steam freight", "night express", "toy train" }, 4 },
        { U_M, { "brick breaker", "paddle tennis", "snake", "falling blocks", "space battle" }, 6 },
        { U_N | U_Z, { "plasma globe", "thunderstorm", "tesla coils" }, 0 },
        { U_N, { "spectrum", "oscilloscope", "rings", "speakers" }, 2 },
        { U_N | U_Z, { "from above", "from the side", "one with rings" }, 1 },
        { U_M | U_N | U_Z, { "over a motif", "hourglass", "sand painting" }, 7 },
        { U_M | U_N, { "trees", "vines", "meadow", "frost" }, 3 },
        { U_M | U_W | U_B | U_N | U_Z, { "popping up", "dragged around", "bouncing" }, 5 },
        { U_Z, { "spiral", "rings", "swelling checks", "squares" }, 0 },
        { U_N | U_Z, { "in the dark", "a huge one", "a wall of them" }, 1 },
        { U_M | U_N, { "ant farm", "picnic" }, 1 } };
    static_assert(sizeof S / sizeof *S == KD_CAM - KD_SAVER, "a screensaver has no definition"); return S[clampv(kind - KD_SAVER, 0, KD_CAM - KD_SAVER - 1)];
}
static const char* const AMT_NAMES[] = { "a few", "some", "normal", "many", "way too many" };
static const char* const BIG_NAMES[] = { "tiny", "small", "normal", "big", "huge" };
static const char* const PACE_NAMES[] = { "sleepy", "slow", "normal", "fast", "frantic" };
static const char* const TRAIL_NAMES[] = { "none", "short", "long", "endless" };
static const int LINES[] = { 120, 160, 200, 240, 350, 480 };   // lines on the full screen; the pixels get as big as that needs
enum { SF_NONE, SF_SCAN, SF_TUBE, SF_GLOW, SF_NOISE, SF_BLEED, SF_COUNT };
static const char* const SF_NAMES[] = { "none", "scanlines", "curved tube", "glow", "snowy reception", "color bleed" };
static_assert(sizeof SF_NAMES / sizeof *SF_NAMES == SF_COUNT, "a monitor has no name");

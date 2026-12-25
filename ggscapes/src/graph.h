// graph.h - worlds out of nodes. Every node turns a place into a number; wires carry those numbers along until they reach the
// outputs: the height of the ground, its paint, and the things standing on it.
//
// Everything is worked out on the world's own 2 m lattice, by whole-number position, so a tile and its neighbor compute exactly the same
// value for the corners they share. Nodes that look around themselves (smooth, erosion, ...) get a margin as wide as they can see.
// In a loop every lattice wraps round after 512 m instead.
#pragma once
#include <deque>
#include <mutex>
#include "roads.h"
#include "grounds.h"
#include "shapes.h"
#include "things.h"

enum { F_SOURCE, F_CHANGE, F_MIX, F_OUT, F_LINK, F_THING, F_LOOK, F_COUNT }; // links: between the land, the sky and the things. Things: what is built. Look: the sky, the style, the layout
static bool ends(int fam) { return fam == F_OUT || fam == F_LOOK; } // it does something by itself, and hands no numbers on
static const int NI = 5; // most inputs a node has
enum { RAIN_SOFT = 2 }; // soft passes after the rain
enum { OPEN_FAR = 9 };  // how many corners daylight spreads out below a hole, twice
enum {
    N_NOISE, N_CELLS, N_WAVES, N_STAMPS, N_PATH, N_RAMP, N_VALUE, N_GROUND,
    N_WARP, N_LEVELS, N_CURVE, N_TERRACE, N_SMOOTH, N_EROSION, N_CRUMBLE, N_SLOPE, N_BAND, N_HOLLOWS, N_FLOW, N_SPREAD, N_CHANGE,
    N_MATH, N_BLEND,
    N_WORLD, N_PAINT, N_SCATTER, N_ROADS,
    N_SKY, N_SUN, N_NEAR, N_PRINT, N_WEATHER, N_ROOF, N_LIFE, N_AGAIN,
    N_SPOT, N_LINE, N_FORMULA, N_CITY, N_GLOBE, N_CLOCK,
    N_THING, N_JOIN, N_REPEAT, N_MOVE, N_KNOB, N_LAMP,
    N_PLACE, N_LANE, N_SLAB,
    N_SKYIS, N_SET, N_SKYCOLOR, N_ORB, N_STYLE, N_LAYOUT, N_COUNT // new ones only at the end: the number of a node is in its noise
};
enum { SR_CLOUDS, SR_GLOOM, SR_RAIN, SR_SNOW, SR_FALLS, SR_LIES, SR_WET, SR_FOG, SR_WIND, SR_NIGHT, SR_HIGH, SR_WARM, SR_BOLT, SR_AURORA, SR_N };
struct SkyIn { // what the nodes are told about the sky, 0 to 1 each
    float v[SR_N] = {};
    float az = .44f, el = .5f, wx = -.87f, wz = -.49f; // where the sun is, and where the wind comes from
    float time = 0;
    bool smoothly = false; // for the sky time runs on, for the land it goes in steps: each one grows it again
};
static const int NP = 22;
enum { ON_GROUND, ON_ROOF, ON_BOTH, ON_WATER, ON_WALL, ON_LAYER }; // where a scattered thing is fixed: it hangs from a roof, reaches from the floor up to it, floats, or sticks out of a wall
enum { LI_SHOAL, LI_REEF, LI_TUNA, LI_SHARK, LI_MANTA, LI_TURTLE, LI_WHALE, LI_JELLY, LI_SQUID, LI_BATS, LI_GLOW, LI_BUBBLES, LI_SPECKS, LI_DRIPS, LI_N };
struct NodeDef {
    const char *id, *name, *about;
    int fam, nIn;
    const char* in[NI];
    int nPar;
    ParamDef p[NP]; // a name that starts with # is a color: it and the next two
    float def[NP];
    const char* const* names[NP];
};
static const char* const NOISE_KINDS[] = { "hills", "soft", "ridges", "billows", "swirls" };
static const char* const CELL_KINDS[] = { "dots", "cracks", "plates", "walls" };
static const char* const STAMP_KINDS[] = { "mound", "cone", "crater", "mesa", "bowl", "ring", "volcano" };
static const char* const RAMP_KINDS[] = { "to the east", "to the south", "from the middle", "from the middle, square" };
static const char* const DIRS[] = { "south", "east" };
static const char* const SLOPE_KINDS[] = { "where it is steep", "where it is flat" };
static const char* const HOLLOW_KINDS[] = { "hollows", "tops" };
static const char* const CHANGE_KINDS[] = { "1 minus it", "minus it", "without sign", "squared", "root", "whole steps", "fold" };
static const char* const MATH_KINDS[] = { "a + b", "a - b", "a x b", "lower of the two", "higher of the two", "average", "difference", "a to the b" };
static const char* const SKY_READS[SR_N] = { "clouds", "gloom", "falling rain", "falling snow", "anything falling", "lying snow", "wet ground", "fog", "wind", "night", "height of the sun", "warmth", "lightning", "aurora" };
static const char* const SUN_KINDS[] = { "slopes in the sun", "in the shade", "slopes in the wind", "out of the wind" };
static const char* const NEAR_KINDS[] = { "close to it", "away from it" };
static const char* const WEATHER_KINDS[] = { "Clear", "Fair", "Wisps", "Cloudy", "Overcast", "Fog", "Rain", "Storm", "Hail", "Snow", "Blizzard", "Sandstorm", "Ash", "Petals", "Leaves" }; // the same as WEATHERS in weather.h
static const char* const AGAIN_KINDS[] = { "in place of the first", "added to the first", "the higher of the two", "the lower of the two", "the two multiplied" };
static const char* const YESNO[] ={ "no", "yes" };
static const char* const WATERS[] = { "above and below", "only above", "only below" };
static const char* const HOLDS[] = { "stands on the ground", "hangs from the roof", "from floor to roof", "floats on the water", "on the walls and cliffs", "on a layer above" };
static const char* const SPOT_KINDS[] = { "round", "square" };
static const char* const LINE_GIVES[] = { "1 on it, 0 past it", "how far along it, 0 to 1", "how far away it is, m" };
static const char* const LINE_KINDS[] = { "straight", "bent", "closed ring" };
static const char* const CLOCK_KINDS[] = { "round and round", "to and fro", "softly to and fro" };
static const char* const REPEAT_KINDS[] = { "in a row", "in a ring", "in a grid", "in a spiral", "in a pile", "on top of each other" };
static const char* const PLACE_KINDS[] = { "the ground", "a layer above", "the water", "nothing: its own height" };
static const char* const FINE_KINDS[] = { "2 m", "1 m", "half a meter" };
static const char* const SKY_COLOR[10] = { "far horizon", "horizon at the sun", "overhead", "below", "the sun", "clouds, dark side", "clouds, bright side", "sunlight", "light off the ground", "light from above" };
static const char* const LAY_KINDS[] = { "a loop", "endless", "around a surface", "a set piece" };
static const char* const SURF_KINDS[] = { "tube", "ball", "ring" };
static const char* const BLOCK_KINDS[] = { "no", "1 m", "2 m", "4 m", "8 m" };
static const char* const ROCKS[] = { "limestone", "lava", "full of crystals", "cut by hand", "sandstone", "ice" }; // the same as in shaders/rock.glsl
static const char* const LIVES[LI_N] = { "silver fish, in shoals", "reef fish", "tuna", "sharks", "manta rays", "sea turtles", "whales", "jellyfish", "squid", "bats", "glowing specks", "bubbles", "drifting specks", "dripping water" };
static const char* const* groundNames() {
    static std::vector<const char*> v;
    if (v.empty())
        for (const grounds::Ground& g : grounds::ALL) v.push_back(g.name);
    return v.data();
}
#define P_SEED { "seed", 0, 999, 1, 0 }
#define P_LOW(a, b, c) { "low", a, b, c, 0 }
#define P_HIGH(a, b, c) { "high", a, b, c, 0 }
#define P_AT(a) { a, -4096, 4096, 1, 0 }
#define P_AT3(a) { a, -200, 200, .05f, 0 }
#define P_DOTS P_AT("-"), P_AT("-"), P_AT("-"), P_AT("-"), P_AT("-"), P_AT("-"), P_AT("-"), P_AT("-"), P_AT("-"), P_AT("-"), P_AT("-"), P_AT("-"), P_AT("-"), P_AT("-"), P_AT("-"), P_AT("-")
static const NodeDef NODES[N_COUNT] = {
    { "noise", "Noise", "Random hills. Size is how far apart they are, detail how many smaller ones ride on top.", F_SOURCE, 0, {}, 8,
      { { "kind", 0, 4, 1, 0 }, { "size, m", 4, 512, 1, 0 }, { "detail", 1, 8, 1, 0 }, { "roughness", .1f, .9f, .01f, 0 }, { "stretch", .2f, 5, .01f, 0 }, P_LOW(-200, 200, .01f), P_HIGH(-200, 200, .01f), P_SEED }, { 0, 170, 5, .5f, 1, 0, 1, 1 }, { NOISE_KINDS } },
    { "cells", "Cells", "Splits the land into cells, like dried mud or paving. Plates gives every cell a height of its own.", F_SOURCE, 0, {}, 6,
      { { "kind", 0, 3, 1, 0 }, { "size, m", 4, 256, 1, 0 }, { "disorder", 0, 1, .01f, 0 }, P_LOW(-200, 200, .01f), P_HIGH(-200, 200, .01f), P_SEED }, { 0, 64, 1, 0, 1, 1 }, { CELL_KINDS } },
    { "waves", "Waves", "Rows of dunes or ripples. Sharpness gives them a steep side.", F_SOURCE, 0, {}, 7,
      { { "length, m", 4, 256, 1, 0 }, { "direction", 0, 180, 1, 0 }, { "sharpness", 0, 1, .01f, 0 }, { "wobble", 0, 1, .01f, 0 }, P_LOW(-200, 200, .01f), P_HIGH(-200, 200, .01f), P_SEED }, { 48, 25, .5f, .4f, 0, 1, 1 }, {} },
    { "stamps", "Stamps", "Drops craters, mounds, mesas or volcanoes here and there. One every 512 m, always, with no disorder gives one per tile, in the middle.", F_SOURCE, 0, {}, 9,
      { { "kind", 0, 6, 1, 0 }, { "one every, m", 16, 512, 1, 0 }, { "how often", 0, 1, .01f, 0 }, { "smallest radius", 1, 240, 1, 0 }, { "largest radius", 1, 240, 1, 0 }, { "disorder", 0, 1, .01f, 0 }, { "height", -200, 200, .01f, 0 }, { "varied", 0, 1, .01f, 0 }, P_SEED },
      { 0, 128, .7f, 20, 50, 1, 1, .4f, 1 }, { STAMP_KINDS } },
    { "path", "Path", "A river or trail that winds across. 1 on it, falling to 0 past the banks: subtract it to dig a bed, or paint with it.", F_SOURCE, 0, {}, 7,
      { { "runs", 0, 1, 1, 0 }, { "per tile", 1, 4, 1, 0 }, { "width, m", 1, 120, .5f, 0 }, { "banks, m", .5f, 200, .5f, 0 }, { "wander, m", 0, 200, 1, 0 }, { "bends, m", 32, 512, 1, 0 }, P_SEED }, { 0, 1, 12, 24, 60, 170, 1 }, { DIRS } },
    { "ramp", "Ramp", "Rises evenly from one value to the other. In a loop it comes back down again on the way round.", F_SOURCE, 0, {}, 4,
      { { "goes", 0, 3, 1, 0 }, { "over, m", 8, 2048, 1, 0 }, P_LOW(-500, 500, .01f), P_HIGH(-500, 500, .01f) }, { 2, 256, 0, 1 }, { RAMP_KINDS } },
    { "value", "Number", "The same number everywhere.", F_SOURCE, 0, {}, 1, { { "value", -500, 500, .01f, 0 } }, { 1 }, {} },
    { "ground", "Game ground", "The ground of one of the other projects, by its own formula. With seed 0 and size 1 it is the very place from the game.", F_SOURCE, 0, {}, 6,
      { { "which", 0, (float)grounds::N - 1, 1, 0 }, { "size", .05f, 8, .01f, 0 }, { "height", 0, 5, .01f, 0 }, { "raise, m", -1000, 500, .5f, 0 }, { "east, m", -20000, 20000, 1, 0 }, { "south, m", -20000, 20000, 1, 0 } }, { 0, 1, 1, 0, 0, 0 }, { groundNames() } },

    { "warp", "Warp", "Pushes its input around, so straight things bend. Plug something into push to decide where.", F_CHANGE, 2, { "in", "push" }, 3,
      { { "strength, m", 0, 200, .5f, 0 }, { "size, m", 8, 512, 1, 0 }, P_SEED }, { 30, 120, 1 }, {} },
    { "levels", "Levels", "Takes one range and turns it into another. Kept inside means nothing gets out of the new range.", F_CHANGE, 1, { "in" }, 6,
      { { "from", -200, 200, .01f, 0 }, { "to", -200, 200, .01f, 0 }, P_LOW(-200, 200, .01f), P_HIGH(-200, 200, .01f), { "bend", .2f, 5, .01f, 0 }, { "kept inside", 0, 1, 1, 0 } }, { 0, 1, 0, 1, 1, 1 }, { 0, 0, 0, 0, 0, YESNO } },
    { "curve", "Curve", "Draw what comes out for what goes in. Drag the five points in the picture.", F_CHANGE, 1, { "in" }, 9,
      { { "from", -200, 200, .01f, 0 }, { "to", -200, 200, .01f, 0 }, { "at 0", 0, 1, .01f, 0 }, { "at 1/4", 0, 1, .01f, 0 }, { "at 1/2", 0, 1, .01f, 0 }, { "at 3/4", 0, 1, .01f, 0 }, { "at 1", 0, 1, .01f, 0 }, P_LOW(-200, 200, .01f), P_HIGH(-200, 200, .01f) },
      { 0, 1, 0, .1f, .5f, .9f, 1, 0, 1 }, {} },
    { "terrace", "Terraces", "Cuts slopes into steps.", F_CHANGE, 1, { "in" }, 3, { { "step", .05f, 60, .05f, 0 }, { "sharpness", 0, 1, .01f, 0 }, { "how much", 0, 1, .01f, 0 } }, { 8, .8f, 1 }, {} },
    { "smooth", "Smooth", "Takes the edges off.", F_CHANGE, 1, { "in" }, 1, { { "radius, m", 2, 60, 1, 0 } }, { 10 }, {} },
    { "erosion", "Rain", "Lets it rain: water runs down, digs gullies and leaves what it carried in the valleys. Wants heights in meters.", F_CHANGE, 1, { "height" }, 4,
      { { "how long", 1, 44, 1, 0 }, { "digging", 0, 3, .01f, 0 }, { "settling", 0, 1, .01f, 0 }, { "how much", 0, 1, .01f, 0 } }, { 30, 1, .3f, 1 }, {} },
    { "crumble", "Crumble", "Whatever is steeper than this falls down and makes a slope at the bottom. Wants heights in meters.", F_CHANGE, 1, { "height" }, 2, { { "holds up to, degrees", 5, 80, 1, 0 }, { "how long", 1, 40, 1, 0 } }, { 38, 20 }, {} },
    { "slope", "Steepness", "1 where the ground is steep, 0 where it is not. For cliffs, or for trees that want level ground.", F_CHANGE, 1, { "height" }, 3, { { "gives 1", 0, 1, 1, 0 }, { "from, degrees", 0, 85, 1, 0 }, { "to, degrees", 1, 90, 1, 0 } }, { 0, 28, 42 }, { SLOPE_KINDS } },
    { "band", "Between", "1 where the input is between two values. For beaches, snow lines, tree lines.", F_CHANGE, 1, { "in" }, 3, { { "from", -300, 1000, .05f, 0 }, { "to", -300, 1000, .05f, 0 }, { "soft edge", 0, 100, .05f, 0 } }, { 0, 3, 1 }, {} },
    { "hollows", "Hollows", "1 in the dips, or on the tops, compared with the ground around.", F_CHANGE, 1, { "height" }, 3, { { "gives 1", 0, 1, 1, 0 }, { "looks around, m", 4, 60, 1, 0 }, { "strength", .05f, 5, .01f, 0 } }, { 0, 24, 1 }, { HOLLOW_KINDS } },
    { "flow", "Where water runs", "Follows the rain downhill. Close to 1 in stream beds, 0 on the ridges. Trees like it.", F_CHANGE, 1, { "height" }, 2, { { "how far", 4, 90, 1, 0 }, { "strength", .1f, 3, .01f, 0 } }, { 50, 1 }, {} },
    { "spread", "Spread", "Starts as scattered dots, as many as the input says, that then join up or die out by their neighbors. Caves, lichen, patches.", F_CHANGE, 1, { "chance" }, 4,
      { { "chance", 0, 1, .01f, 0 }, { "how long", 0, 16, 1, 0 }, { "neighbors wanted", 3, 6, 1, 0 }, P_SEED }, { .5f, 5, 5, 1 }, {} },
    { "change", "Change", "One small sum on the input.", F_CHANGE, 1, { "in" }, 1, { { "gives", 0, 6, 1, 0 } }, { 0 }, { CHANGE_KINDS } },

    { "math", "Combine", "Two inputs into one. With nothing plugged into b, the number below is used.", F_MIX, 2, { "a", "b" }, 3, { { "gives", 0, 7, 1, 0 }, { "b", -300, 300, .01f, 0 }, { "soft edge", 0, 40, .1f, 0 } }, { 0, 0, 0 }, { MATH_KINDS } },
    { "blend", "Blend", "a where the mask is 0, b where it is 1.", F_MIX, 3, { "a", "b", "mask" }, 3, { { "a", -300, 300, .01f, 0 }, { "b", -300, 300, .01f, 0 }, { "mask", 0, 1, .01f, 0 } }, { 0, 1, .5f }, {} },

    { "world", "World", "The land itself. Height in meters goes in here. Clear water is something to dive into: say how far you see in it.", F_OUT, 1, { "height" }, 13,
      { { "times", 0, 200, .01f, "ground" }, { "raise, m", -500, 500, .1f, 0 }, { "#bare ground", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "water", 0, 1, 1, "water" }, { "level, m", -200, 500, .1f, 0 }, { "#water color", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "glows", 0, 1, 1, 0 }, { "clear, one sees so far, m", 0, 200, 1, 0 }, { "dark from this deep, m", 5, 500, 1, 0 } },
      { 1, 0, .42f, .48f, .27f, 0, 0, .16f, .36f, .44f, 0, 0, 60 },{ 0, 0, 0, 0, 0, YESNO, 0, 0, 0, 0, YESNO } },
    { "paint", "Paint", "Colors the ground wherever the mask is 1. The second input goes from the one color to the other.", F_OUT, 2, { "mask", "one to other" }, 9,
      { { "#one color", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "#other color", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "covers", 0, 1, .01f, 0 }, { "patchy", 0, 1, .01f, 0 }, { "layer", 0, 20, 1, 0 } },
      { .40f, .47f, .24f, .58f, .53f, .28f, 1, .3f, 5 }, {} },
    { "scatter", "Scatter", "Puts things on the ground where the mask is 1: any object, or something of your own. Size goes from the smallest at 0 to the largest at 1. Turns into: at 1 they are another object, and in between something of both. A thing out of nodes goes in at thing.", F_OUT, 5, { "mask", "size", "turns into", "thing", "other thing" }, 17,
      { { "how often", 0, 1, .01f, "where" }, { "one every, m", 1.5f, 256, .5f, 0 }, { "in groups", 0, 1, .01f, 0 }, { "steepest, degrees", 0, 90, 1, 0 }, { "water", 0, 2, 1, 0 }, { "keeps clear, m", 0, 30, .5f, 0 }, { "smallest", .1f, 10, .01f, "how" }, { "largest", .1f, 10, .01f, 0 }, { "sinks in, m", -10, 10, .05f, 0 },
        { "leans with the ground", 0, 1, .01f, 0 }, { "#tint", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "varied color", 0, 1, .01f, 0 }, P_SEED, { "floats up to, m", 0, 250, .5f, "in the air" }, { "held by", 0, 5, 1, 0 } },
      { .5f, 12, .3f, 35, 1, 1, .8f, 1.3f, .1f, 0, 1, 1, 1, .3f, 1, 0, 0 }, { 0, 0, 0, 0, WATERS, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, HOLDS } },
    { "roads", "Roads", "Paths or roads that look for their own way from place to place, round the hills and over the water. Power and phone lines go straight. Places lie where the mask is 1.", F_OUT, 1, { "places" }, 6,
      { { "places to join", 1, 16, 1, "where to" }, { "more ways round", 0, 1, .01f, 0 }, { "on to the next tile", 0, 1, .01f, 0 }, { "goes round hills", 0, 1, .01f, 0 }, P_SEED, { "more traffic", 0, 1, .01f, 0 } }, { 5, .3f, .8f, .5f, 1, 0 }, {} },

    { "sky", "Sky", "A number out of the sky you chose: how much snow lies, how strong the wind is. The land grows again when you change it there.", F_LINK, 0, {}, 3,
      { { "reads", 0, SR_N - 1, 1, 0 }, P_LOW(-200, 200, .01f), P_HIGH(-200, 200, .01f) }, { SR_LIES, 0, 1 }, { SKY_READS } },
    { "sun", "Sun and wind", "1 on the slopes the sun shines on, or in the shade, or where the wind does not get to. It follows the sun of your sky. For moss, snowdrifts, vines.", F_LINK, 1, { "height" }, 3,
      { { "gives 1", 0, 3, 1, 0 }, { "looks around, m", 4, 120, 1, 0 }, { "strength", .1f, 4, .01f, 0 } }, { 1, 40, 1 }, { SUN_KINDS } },
    { "near", "Near", "1 close to something, 0 far from it. Plug in Roads, Scatter, or World for its water. Any other node counts where it is over a half.", F_LINK, 1, { "what" }, 3,
      { { "gives 1", 0, 1, 1, 0 }, { "up to, m", 0, 40, .5f, 0 }, { "soft edge, m", .5f, 28, .5f, 0 } }, { 0, 4, 8 }, { NEAR_KINDS } },
    { "print", "Shape of a thing", "Any object as a hill: its height seen from above, as large as you like. Add it to the ground.", F_LINK, 1, { "thing" }, 8,
      { { "one every, m", 16, 512, 1, 0 }, { "how often", 0, 1, .01f, 0 }, { "smallest", .1f, 200, .1f, 0 }, { "largest", .1f, 200, .1f, 0 }, { "height", -5, 5, .01f, 0 }, { "disorder", 0, 1, .01f, 0 }, { "turned any way", 0, 1, 1, 0 }, P_SEED },
      { 256, 1, 20, 40, 1, .7f, 1, 1 }, { 0, 0, 0, 0, 0, 0, YESNO } },
    { "weather", "Weather", "The weather where the mask is 1. It comes up as you get there and goes when you leave; elsewhere it is the sky you chose.", F_OUT, 1, { "where" }, 2,
      { { "kind", 0, 14, 1, 0 }, { "how much", 0, 1, .01f, 0 } }, { 9, 1 }, { WEATHER_KINDS } },
    { "roof", "Cave roof", "Puts a roof over the land, so that it is a cave. Height in meters, like World. Where the ground is higher than the roof there is solid rock. Holes: 1 where the sky looks in. The rock knobs also go for the walls and the floor.", F_OUT, 2, { "height", "holes" }, 21,
      { { "times", 0, 200, .01f, "roof" }, { "raise, m", -500, 500, .1f, 0 }, { "#rock", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "#rock in patches", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "thickness at the holes, m", 0, 60, .5f, 0 },
        { "how dark", 0, 1, .01f, "light" }, { "your lamp", 0, 2, .01f, 0 }, { "dust in the air", 0, 1, .01f, 0 }, { "damp", 0, 1, .01f, 0 },
        { "kind of rock", 0, 5, 1, "rock up close" }, { "how rough", 0, 1.5f, .01f, 0 }, { "veins", 0, 1, .01f, 0 }, { "#veins", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "moss and lichen", 0, 1, .01f, 0 }, { "veins glow", 0, 1, .01f, 0 } },
      { 1, 0, .40f, .36f, .32f, .30f, .27f, .25f, 8, .8f, .6f, .3f, .3f, 0, .9f, .25f, .82f, .78f, .70f, .15f, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ROCKS } },
    { "life", "Creatures", "Who swims or flies about where the mask is 1. Fish need clear water in World.", F_OUT, 1, { "where" }, 9,
      { { "who", 0, LI_N - 1, 1, 0 }, { "how many", 0, 60, 1, 0 }, { "size", .2f, 6, .01f, 0 }, { "how high up", 0, 1, .01f, 0 }, { "speed", 0, 4, .01f, 0 }, { "#color", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, P_SEED },
      { LI_SHOAL, 5, 1, .5f, 1, 1, 1, 1, 1 }, { LIVES } },
    { "again", "Round again", "Lets things go round in a circle. It gives out the first input to begin with, then the land is grown again and again, and each time it gives out what came back from the time before.", F_LINK, 2, { "first", "comes back" }, 5,
      { { "times round", 1, 12, 1, 0 }, { "goes in", 0, 4, 1, 0 }, { "how much of it", 0, 1, .01f, 0 }, { "keeps of the time before", 0, .9f, .01f, 0 }, { "first, if nothing is plugged in", -300, 300, .01f, 0 } }, { 3, 0, 1, 0, 0 }, { 0, AGAIN_KINDS } },

    { "spot", "Exact spot", "1 around one place you point at, 0 away from it. Drag the dot on the map.", F_SOURCE, 0, {}, 8,
      { P_AT("east, m"), P_AT("south, m"), { "radius, m", 0, 400, .5f, 0 }, { "soft edge, m", 0, 400, .5f, 0 }, { "shape", 0, 1, 1, 0 }, { "in every tile", 0, 1, 1, 0 }, P_LOW(-300, 300, .01f), P_HIGH(-300, 300, .01f) },
      { 256, 256, 30, 20, 0, 1, 0, 1 }, { 0, 0, 0, 0, SPOT_KINDS, YESNO } },
    { "line", "Exact line", "A line through dots you put down on the map: a river bed, a wall, a ridge, a border.", F_SOURCE, 0, {}, 22,
      { { "dots", 2, 8, 1, 0 }, { "width, m", 0, 200, .5f, 0 }, { "soft edge, m", .5f, 200, .5f, 0 }, { "gives", 0, 2, 1, 0 }, { "runs", 0, 2, 1, 0 }, { "in every tile", 0, 1, 1, 0 }, P_DOTS },
      { 3, 12, 16, 0, 1, 1, 90, 160, 256, 300, 420, 240, 440, 120, 300, 80, 200, 60, 120, 60, 60, 100 }, { 0, 0, 0, LINE_GIVES, LINE_KINDS, YESNO } },
    { "formula", "Formula", "Your own sum. x and z are meters east and south, a b c what is plugged in, p q r s the numbers below. Knows sin cos abs sqrt floor fract sign exp log min max mod atan noise hills cells clamp mix smooth if, and < and >.", F_MIX, 3, { "a", "b", "c" }, 5,
      { { "p", -300, 300, .01f, 0 }, { "q", -300, 300, .01f, 0 }, { "r", -300, 300, .01f, 0 }, { "s", -300, 300, .01f, 0 }, P_SEED }, { 1, 1, 1, 1, 1 }, {} },
    { "city", "Whole city", "One of the lands with a program of their own: hangtown, standing or hanging, or Fort Worth. Gives the height of its ground, for World, and puts its houses and streets there, where the mask is 1.", F_SOURCE, 1, { "where" }, 4,
      { { "place", 0, 19, 1, 0 }, { "seed", 0, 99999, 1, 0 }, { "with what stands there", 0, 1, 1, 0 }, { "with the colors of its ground", 0, 1, 1, 0 } }, { 0, 1, 1, 1 }, { 0, 0, YESNO, YESNO } },
    { "globe", "Real Earth", "A piece of the real Earth, out of its height map. Gives meters. The map has a height every 20 km, so take a tile of 200 km or more; what is smaller is worked out.", F_SOURCE, 0, {}, 6,
      { { "north, degrees", -89, 89, .01f, 0 }, { "east, degrees", -180, 180, .01f, 0 }, { "a tile is so many km", 1, 4000, 1, 0 }, { "heights times", 0, 20, .01f, 0 }, { "raise, m", -500, 500, .5f, 0 }, { "sea floor too", 0, 1, 1, 0 } }, { 46, 9.3f, 430, 15, 0, 1 }, { 0, 0, 0, 0, 0, YESNO } },
    { "clock", "Clock", "A number that changes by itself. The sky follows it smoothly. The land grows again at every step, so give it few.", F_LINK, 0, {}, 6,
      { { "once round takes, s", 4, 3600, 1, 0 }, { "goes", 0, 2, 1, 0 }, { "steps, for the land", 2, 24, 1, 0 }, P_LOW(-300, 300, .01f), P_HIGH(-300, 300, .01f), { "starts at", 0, 1, .01f, 0 } }, { 120, 0, 8, 0, 1, 0 }, { 0, CLOCK_KINDS } },

    { "thing", "A thing", "Any model or object, to build with. Plug it into Together, Repeat, Scatter or Put here.", F_THING, 0, {}, 13,
      { P_AT3("east, m"), P_AT3("up, m"), P_AT3("south, m"), { "turned", -180, 180, 1, 0 }, { "leans forward", -180, 180, 1, 0 }, { "leans sideways", -180, 180, 1, 0 }, { "size", .01f, 100, .01f, "how large" }, { "times wide", .01f, 100, .01f, 0 }, { "times tall", .01f, 100, .01f, 0 }, { "times deep", .01f, 100, .01f, 0 },
        { "#tint", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 } }, { 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1 }, {} },
    { "join", "Together", "Up to four things become one.", F_THING, 4, { "one", "two", "three", "four" }, 0, {}, {}, {} },
    { "repeat", "Repeat", "The same thing again and again. Each can be higher, turned further and larger than the one before.", F_THING, 2, { "thing", "how many" }, 10,
      { { "stand", 0, 5, 1, 0 }, { "how many", 1, 200, 1, 0 }, { "apart, m", 0, 200, .05f, 0 }, { "each one higher, m", -20, 20, .01f, 0 }, { "each one turned", -180, 180, 1, 0 }, { "each one so much larger", .8f, 1.25f, .001f, 0 }, { "untidy", 0, 1, .01f, 0 }, { "each a little different", 0, 1, 1, 0 }, { "leaves out", 0, 1, .01f, 0 }, P_SEED },
      { 1, 8, 4, 0, 0, 1, 0, 0, 0, 1 }, { REPEAT_KINDS, 0, 0, 0, 0, 0, 0, YESNO } },
    { "move", "Move", "Moves, turns, stretches or tints a whole thing. Turn: 1 is once round. Size multiplies.", F_THING, 3, { "thing", "turn", "size" }, 14,
      { P_AT3("east, m"), P_AT3("up, m"), P_AT3("south, m"), { "turned", -180, 180, 1, 0 }, { "leans forward", -180, 180, 1, 0 }, { "leans sideways", -180, 180, 1, 0 }, { "size", .01f, 100, .01f, "how large" }, { "times wide", .01f, 100, .01f, 0 }, { "times tall", .01f, 100, .01f, 0 }, { "times deep", .01f, 100, .01f, 0 },
        { "#tint", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "and mirrored", 0, 1, 1, 0 } }, { 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, YESNO } },
    { "knob", "Turn a knob", "Turns one of the knobs of whatever is grown in a thing: how tall a tree is, how rusty a machine. 0 is its lowest, 1 its highest.", F_THING, 2, { "thing", "how far" }, 1, { { "how far", 0, 1, .01f, 0 } }, { .5f }, {} },
    { "lamp", "Lamp on it", "Hangs a light on a thing, that glows at night.", F_THING, 1, { "thing" }, 3, { P_AT3("east, m"), P_AT3("up, m"), P_AT3("south, m") }, { 0, 3, 0 }, {} },

    { "place", "Put here", "Puts one thing exactly where you say. Drag the dot on the map. Turn: 1 is once round. Size multiplies.", F_OUT, 3, { "thing", "turn", "size" }, 12,
      { P_AT("east, m"), P_AT("south, m"), { "turned", -180, 180, 1, 0 }, { "size", .01f, 100, .01f, 0 }, { "off the ground, m", -100, 500, .05f, 0 }, { "in every tile", 0, 1, 1, 0 }, { "stands on", 0, 3, 1, 0 }, { "leans with the ground", 0, 1, .01f, 0 }, { "keeps clear, m", 0, 60, .5f, 0 }, { "#tint", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 } },
      { 256, 256, 0, 1, 0, 1, 0, 0, 4, 1, 1, 1 }, { 0, 0, 0, 0, 0, YESNO, PLACE_KINDS } },
    { "lane", "Exact road", "One road, path or power line through dots you put down on the map.", F_OUT, 0, {}, 22,
      { { "dots", 2, 8, 1, 0 }, { "more traffic", 0, 1, .01f, 0 }, { "closed ring", 0, 1, 1, 0 }, { "-", 0, 1, 1, 0 }, { "-", 0, 1, 1, 0 }, { "in every tile", 0, 1, 1, 0 }, P_DOTS },
      { 3, 0, 0, 0, 0, 1, 90, 160, 256, 300, 420, 240, 440, 120, 300, 80, 200, 60, 120, 60, 60, 100 }, { 0, 0, YESNO, 0, 0, YESNO } },
    { "layer", "Layer above", "A second ground over the first, where the mask is over a half: arches, ledges, bridges, floating islands, floors. Use as many as you like. Scatter can stand things on it.", F_OUT, 3, { "height", "thickness", "mask" }, 17,
      { { "height, m", -200, 500, .1f, 0 }, { "thickness, m", .1f, 200, .1f, 0 }, { "mask", 0, 1, .01f, 0 }, { "measured from the ground", 0, 1, 1, 0 }, { "how fine", 0, 2, 1, 0 }, { "thin at the edge", 0, 1, .01f, 0 }, { "rough underneath, m", 0, 40, .1f, 0 },
        { "#top", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "#top in patches", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "#sides and below", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, P_SEED },
      { 20, 5, 1, 1, 1, .6f, 1.5f, .42f, .48f, .27f, .50f, .47f, .32f, .46f, .41f, .36f, 1 }, { 0, 0, 0, YESNO, FINE_KINDS } },

    { "skyis", "This sky", "Which sky hangs over the land. What you change in the sky panel afterwards stays.", F_LOOK, 0, {}, 0, {}, {}, {} },
    { "set", "Turn a sky knob", "Any knob of the sky, the universe or the style, turned by a number: 0 is its lowest, 1 its highest. Plug in a Clock for a day that passes.", F_LOOK, 1, { "how far" }, 3, { { "from", 0, 1, .001f, 0 }, { "to", 0, 1, .001f, 0 }, { "how far", 0, 1, .001f, 0 } }, { 0, 1, .5f }, {} },
    { "skycolor", "Sky color", "One of the ten colors of the sky. The input goes from the one to the other.", F_LOOK, 1, { "one to other" }, 8,
      { { "which", 0, 9, 1, 0 }, { "#one color", 0, 2, .001f, 0 }, { "", 0, 2, .001f, 0 }, { "", 0, 2, .001f, 0 }, { "#other color", 0, 2, .001f, 0 }, { "", 0, 2, .001f, 0 }, { "", 0, 2, .001f, 0 }, { "how far", 0, 1, .01f, 0 } }, { 0, .85f, .55f, .40f, .20f, .24f, .45f, 0 }, { SKY_COLOR } },
    { "orb", "Sun or planet", "One more sun, planet or moon in the sky, up to eight.", F_LOOK, 2, { "direction", "height" }, 19,
      { { "kind", 0, ORB_KINDS - 1, 1, 0 }, { "direction", -180, 180, .5f, 0 }, { "height", -40, 90, .5f, 0 }, { "size, degrees", .5f, 90, .5f, 0 }, { "light it gives", 0, 1.5f, .01f, 0 }, { "glow around it", 0, 1, .01f, 0 }, { "faded by the air", 0, 1, .01f, 0 }, { "brightness of its night", 0, 1, .01f, 0 }, { "tilt", -90, 90, 1, 0 }, { "leaning to you", -90, 90, 1, 0 },
        { "rings", 0, 3, .05f, 0 }, { "spin, degrees a second", 0, 20, .1f, 0 }, P_SEED, { "#one color", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "#other color", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 }, { "", 0, 1, .001f, 0 } },
      { ORB_GAS, 40, 24, 26, 0, .25f, .12f, .02f, 18, 12, 2, 1, 7, .91f, .82f, .66f, .66f, .39f, .24f }, { ORB_NAME } },
    { "style", "This style", "Which style the land is turned into. Turn its knobs with the style panel, or with Turn a sky knob.", F_LOOK, 0, {}, 0, {}, {}, {} },
    { "layout", "Layout", "How the land is laid out: a loop, endless, around a tube, ball or ring, or a piece cut out; and in blocks or not.", F_LOOK, 0, {}, 10,
      { { "laid out as", 0, 3, 1, 0 }, { "surface", 0, 2, 1, 0 }, { "tiles around", 1, 4, 1, 0 }, { "on the inside", 0, 1, 1, 0 }, { "piece is round", 0, 1, 1, 0 }, { "piece, east", 0, 512, 1, 0 }, { "piece, south", 0, 512, 1, 0 }, { "piece, size", 16, 512, 1, 0 }, { "piece, thickness", 0, 200, 1, 0 }, { "in blocks", 0, 4, 1, 0 } },
      { 0, 1, 1, 0, 0, 256, 256, 128, 14, 0 }, { LAY_KINDS, SURF_KINDS, 0, YESNO, YESNO, 0, 0, 0, 0, BLOCK_KINDS } },
};
static bool comesBack(int type, int slot) { return type == N_AGAIN && slot == 1; } // the one wire that may close a circle
static bool isStand(int type) { return type == N_SCATTER || type == N_PLACE; } // it puts things down
static bool isLane(int type) { return type == N_ROADS || type == N_LANE; }
static bool feeds(int type) { return !ends(NODES[type].fam) || type == N_WORLD || isStand(type) || isLane(type); } // can a wire start there?
static bool wantsThing(int type, int slot) { // a thing goes in there, not a number
    if (type == N_JOIN) return true;
    if (type == N_SCATTER) return slot > 2;
    return slot == 0 && (type == N_PRINT || type == N_REPEAT || type == N_MOVE || type == N_KNOB || type == N_LAMP || type == N_PLACE);
}
static const int DOTS_AT = 6; // where the dots of a line or a road start among its numbers
static int dotsOf(int type, const float* v) { return type == N_SPOT || type == N_PLACE ? 1 : type == N_LINE || type == N_LANE ? tmax(2, tmin(8, (int)v[0])) : 0; }
static int dotAt(int type) { return type == N_SPOT || type == N_PLACE ? 0 : DOTS_AT; }
static float clockAt(const float* v, float time, bool smoothly) {
    float t = time / tmax(v[0], .1f) + v[5];
    t -= floorf(t);
    if (!smoothly) t = floorf(t * v[2] + 1e-3f) / v[2];
    if (v[1] > 1.5f) t = .5f - .5f * cosf(t * 2 * PI);
    else if (v[1] > .5f) t = 1 - fabsf(2 * t - 1);
    return v[3] + (v[4] - v[3]) * t;
}
static int nodeType(const std::string& id) {
    for (int i = 0; i < N_COUNT; i++)
        if (id == NODES[i].id) return i;
    return -1;
}

struct Node {
    int type;
    float v[NP];
    int in[NI]; // the nodes plugged in, or -1
    float x, y; // on the board
    bool off;   // passes its first input on untouched; an output that is off does nothing
    std::string what;  // scatter: mesh:, object: or asset:. A formula, the name of a city, a sky, a knob, a style
    std::string into;  // scatter: what it turns into. A city: its knobs
    std::string label; // a name of your own for it
    const char* title() const { return label.empty() ? NODES[type].name : label.c_str(); }
};
static Node newNode(int type, float x = 0, float y = 0) {
    Node n;
    n.type = type;
    memcpy(n.v, NODES[type].def, sizeof n.v);
    for (int& i : n.in) i = -1;
    n.x = x;
    n.y = y;
    n.off = false;
    if (type == N_SCATTER) n.what = "mesh:pine";
    if (isLane(type)) n.what = "grown:country road";
    if (type == N_PRINT) n.what = "grown:mossy boulder";
    if (type == N_THING) n.what = "mesh:block";
    if (type == N_PLACE) n.what = "object:house";
    if (type == N_FORMULA) n.what = "8 * noise(x / 60, z / 60)";
    if (type == N_CITY) n.what = "hangtown-standing";
    if (type == N_KNOB) n.what = "height";
    if (type == N_SET) n.what = "sky:sun height";
    return n;
}
static bool laysLine(const std::string& what); // power lines, not a road
struct Graph {
    std::vector<Node> n;
    std::vector<AssetP> own; // things of yours that it scatters, carried along so that the world is complete by itself
    int find(int type) const {
        for (size_t i = 0; i < n.size(); i++)
            if (n[i].type == type) return (int)i;
        return -1;
    }
    bool uses(int a, int b) const { // does a depend on b?
        std::vector<char> seen(n.size(), 0);
        return leads(a, b, seen);
    }
    bool leads(int a, int b, std::vector<char>& seen) const {
        if (a == b) return true;
        if (seen[a]) return false;
        seen[a] = 1;
        const Node& q = n[a];
        for (int k = 0; k < NI; k++)
            if (q.in[k] >= 0 && !comesBack(q.type, k) && leads(q.in[k], b, seen)) return true;
        if (!isStand(q.type) && !isLane(q.type) && !(q.type == N_SLAB && q.v[3] > .5f)) return false;
        int w = find(N_WORLD); // these stand on the ground, so it has to be there first
        if (w >= 0 && leads(w, b, seen)) return true;
        if (onLayer(a)) // or on the layers over it
            for (size_t i = 0; i < n.size(); i++)
                if (n[i].type == N_SLAB && leads((int)i, b, seen)) return true;
        if (isLane(q.type) && laysLine(q.what)) // and power lines come after the roads
            for (size_t i = 0; i < n.size(); i++)
                if (isLane(n[i].type) && !laysLine(n[i].what) && leads((int)i, b, seen)) return true;
        return false;
    }
    bool onLayer(int a) const { return (n[a].type == N_SCATTER && (int)n[a].v[16] == ON_LAYER) || (n[a].type == N_PLACE && (int)n[a].v[6] == 1); }
    bool hangs() const { // it has a city in it that hangs from its ground
        for (const Node& q : n)
            if (q.type == N_CITY && !q.off)
                if (int c = cityOfName(q.what); c >= 0 && GENS[c].hang) return true;
        return false;
    }
    bool linked() const { // does anything look at where roads or things ended up?
        for (const Node& q : n)
            if ((q.type == N_NEAR && q.in[0] >= 0 && (isStand(n[q.in[0]].type) || isLane(n[q.in[0]].type))) || (q.type == N_AGAIN && !q.off && q.in[1] >= 0)) return true;
        return false;
    }
    bool fits(int from, int to, int slot) const { // is that a wire at all, circles aside?
        if (from < 0 || to < 0 || from == to || slot < 0 || slot >= NODES[n[to].type].nIn) return false;
        const int fam = NODES[n[from].type].fam;
        return wantsThing(n[to].type, slot) == (fam == F_THING) && (!ends(fam) || (feeds(n[from].type) && n[to].type == N_NEAR));
    }
    int slotFor(int from, int to) const { // the first free input of a node that this one goes into, or else the first at all, or -1
        int any = -1;
        for (int k = NODES[n[to].type].nIn - 1; k >= 0; k--)
            if (fits(from, to, k) && (any < 0 || n[to].in[k] < 0 || n[to].in[any] >= 0)) any = k;
        return any;
    }
    bool plug(int from, int to, int slot) { // false: it would run in a circle, or there is nothing to plug
        if (!fits(from, to, slot) || (!comesBack(n[to].type, slot) && uses(from, to))) return false;
        n[to].in[slot] = from;
        return true;
    }
    int weave(int from, int to, int slot) { // a wire that closes a circle: puts the Round again node in that it takes. Says which one it is, or -1
        if (!fits(from, to, slot) || wantsThing(n[to].type, slot)) return -1;
        const std::vector<Node> was = n;
        const int at = (int)n.size();
        Node q = newNode(N_AGAIN, n[to].x - 40, n[to].y + 124);
        const int in = isStand(n[from].type) || isLane(n[from].type) || n[from].type == N_WORLD ? to : from;
        q.in[1] = in;
        if (in == from) { // what was plugged in so far is where it starts
            q.in[0] = n[to].in[slot];
            if (q.in[0] < 0 && NODES[n[to].type].fam == F_OUT && n[to].type != N_WORLD && n[to].type != N_ROOF && n[to].type != N_SLAB) q.v[4] = 1; // no mask is everywhere
            n.push_back(q);
            n[to].in[slot] = at;
        } else { // things only go into Near, so the circle is cut behind that one
            std::vector<std::pair<int, int>> cut;
            for (int i = 0; i < at; i++)
                for (int k = 0; k < NI; k++)
                    if (n[i].in[k] == to && !comesBack(n[i].type, k) && uses(from, i)) cut.push_back(std::make_pair(i, k));
            q.v[4] = n[to].v[0]; // nothing is near to begin with
            n.push_back(q);
            for (auto& c : cut) n[c.first].in[c.second] = at;
            n[to].in[slot] = from;
        }
        if (in == to && uses(from, to)) {
            n = was;
            return -1;
        }
        return at;
    }
    void erase(int k) {
        int through = NODES[n[k].type].nIn && !ends(NODES[n[k].type].fam) && wantsThing(n[k].type, 0) == (NODES[n[k].type].fam == F_THING) ? n[k].in[0] : -1; // whoever it fed gets what it was fed
        for (Node& m : n)
            for (int& i : m.in) {
                if (i == k) i = through;
                if (i > k) i--;
            }
        n.erase(n.begin() + k);
    }
    // Every node to the right of what it needs, wires as short as a few passes can make them.
    void tidy() {
        std::vector<int> col(n.size(), 0);
        int last = 0;
        for (size_t pass = 0; pass < n.size() + 1; pass++)
            for (size_t i = 0; i < n.size(); i++)
                for (int s = 0; s < NI; s++)
                    if (n[i].in[s] >= 0 && !comesBack(n[i].type, s)) col[i] = tmax(col[i], col[n[i].in[s]] + 1);
        for (int c : col) last = tmax(last, c);
        std::vector<int> want = col;
        for (int pass = 0; pass < last + 1; pass++) // a source stands just before whoever uses it
            for (size_t i = 0; i < n.size(); i++) {
                int lo = 1000;
                for (size_t j = 0; j < n.size(); j++)
                    for (int s = 0; s < NI; s++)
                        if (n[j].in[s] == (int)i && !comesBack(n[j].type, s)) lo = tmin(lo, want[j] - 1);
                if (lo < 1000) want[i] = tmax(col[i], lo);
                if (ends(NODES[n[i].type].fam) && lo == 1000) want[i] = last;
            }
        std::vector<std::vector<int>> at(last + 1);
        for (size_t i = 0; i < n.size(); i++) at[want[i]].push_back((int)i);
        std::vector<float> row(n.size(), 0);
        for (auto& c : at)
            for (size_t i = 0; i < c.size(); i++) row[c[i]] = (float)i;
        for (int pass = 0; pass < 8; pass++)
            for (int c = pass & 1 ? 0 : last; c >= 0 && c <= last; c += pass & 1 ? 1 : -1) {
                std::vector<std::pair<float, int>> o;
                for (int i : at[c]) {
                    float s = 0;
                    int m = 0;
                    for (size_t j = 0; j < n.size(); j++)
                        for (int q = 0; q < NI; q++) {
                            if (n[j].in[q] == i) s += row[j] + q * .1f, m++;
                            if ((int)j == i && n[i].in[q] >= 0) s += row[n[i].in[q]], m++;
                        }
                    o.push_back(std::make_pair(m ? s / m : row[i], i));
                }
                std::stable_sort(o.begin(), o.end());
                for (size_t i = 0; i < o.size(); i++) {
                    at[c][i] = o[i].second;
                    row[o[i].second] = i - (o.size() - 1) * .5f;
                }
            }
        float x = 0;
        for (int c = 0; c <= last; c++) { // a tall column stands in two or three rows, like bricks
            int rows = ((int)at[c].size() + 4) / 5;
            for (size_t i = 0; i < at[c].size(); i++) {
                n[at[c][i]].x = x + (i % rows) * 172.0f;
                n[at[c][i]].y = (i - (at[c].size() - 1) * .5f) * 104.0f / rows;
            }
            x += 200 + (tmax(rows, 1) - 1) * 172.0f;
        }
    }
};
typedef std::shared_ptr<const Graph> GraphP;

// ---- working it out
typedef std::vector<float> Field;
struct Spots {
    std::vector<double> x, z;
};
// The big grounds take a while to work out, so the last ones are kept: changing a color or a tree does not dig the land again.
struct GroundMemo {
    struct Kept {
        unsigned long long key;
        std::shared_ptr<const std::vector<float>> h;
    };
    std::mutex m;
    std::deque<Kept> kept; // the ones used last come first
    static unsigned long long stir(unsigned long long h, const void* p, size_t bytes) {
        for (size_t i = 0; i + 4 <= bytes; i += 4) {
            u32 w;
            memcpy(&w, (const char*)p + i, 4);
            h = (h ^ w) * 1099511628211ull;
            h ^= h >> 29;
        }
        return h;
    }
    std::shared_ptr<const std::vector<float>> find(unsigned long long key) {
        std::lock_guard<std::mutex> l(m);
        for (size_t i = 0; i < kept.size(); i++)
            if (kept[i].key == key) {
                Kept k = kept[i];
                kept.erase(kept.begin() + i);
                kept.push_front(k);
                return k.h;
            }
        return nullptr;
    }
    void keep(unsigned long long key, const float* h, size_t n) {
        auto c = std::make_shared<const std::vector<float>>(h, h + n);
        std::lock_guard<std::mutex> l(m);
        kept.push_front({ key, c });
        if (kept.size() > 96) kept.pop_back();
    }
};
static GroundMemo& groundMemo() {
    static GroundMemo g;
    return g;
}
static float globeAt(double lat, double lon, bool sea, float cut); // in planet.h: how high the Earth is there, km
struct Eval {
    const Graph& g;
    u32 seed;
    bool loop;
    int n, mg, period; // samples along a side with the margin, the margin, samples round a loop
    double step;
    long long gx, gz; // which lattice point the first sample is
    Spots base;
    std::vector<std::shared_ptr<Field>> memo;
    SkyIn sky;
    const std::vector<RoadP>* lanes = 0; // the roads there are so far
    typedef std::vector<std::pair<float, float>> Places;
    std::function<void(int, float, Places&)> things; // where the things of a scatter node stand, those just over the border too

    // Going round (N_AGAIN): what came back the time before, how often that is, and how far around itself each of them has looked by then
    std::vector<std::shared_ptr<Field>> back;
    std::vector<int> looked;
    int rounds_ = 0;
    int calm = 0; // endless, and it cannot see far enough: so many samples from a border nothing comes back at all
    bool turns(int i) const { return g.n[i].type == N_AGAIN && !g.n[i].off && g.n[i].in[1] >= 0; }
    bool turned(int i, std::vector<char>& seen) const { // does it follow something that goes round?
        if (i < 0 || seen[i]) return false;
        seen[i] = 1;
        if (turns(i)) return true;
        for (int k : g.n[i].in)
            if (turned(k, seen)) return true;
        return (isStand(g.n[i].type) || isLane(g.n[i].type)) && turned(g.find(N_WORLD), seen);
    }
    bool still(int i, std::vector<char>& seen) const { // the same every time round
        if (i < 0 || seen[i]) return true;
        seen[i] = 1;
        if (g.n[i].type == N_AGAIN || g.n[i].type == N_NEAR) return false;
        for (int k : g.n[i].in)
            if (!still(k, seen)) return false;
        return true;
    }
    int widest(double st) const { // how much margin all of it takes
        std::vector<int> known(g.n.size(), -1);
        int m = 1;
        for (size_t i = 0; i < g.n.size(); i++) m = tmax(m, reach((int)i, st, known) + 1);
        return m;
    }
    bool onRoads() const { // do roads take part in a circle?
        for (size_t i = 0; i < g.n.size(); i++)
            for (size_t j = 0; turns((int)i) && j < g.n.size(); j++)
                if (isLane(g.n[j].type) && !g.n[j].off && g.uses(g.n[i].in[1], (int)j)) return true;
        return false;
    }
    void plan(int most) { // how often it can go round. In a loop as often as one likes: the land is its own neighbor
        looked.assign(g.n.size(), 0);
        int want = 0;
        for (size_t i = 0; i < g.n.size(); i++)
            if (turns((int)i)) want = tmax(want, (int)g.n[i].v[0]);
        if (!want || period != GN) return;
        rounds_ = want;
        if (loop) return;
        bool roads = onRoads();
        for (int r = 1; r <= want && !roads; r++) { // every time round it looks further, and a neighbor has to see the same
            const std::vector<int> was = looked;
            std::vector<int> known(g.n.size(), -1), next = looked;
            for (size_t i = 0; i < g.n.size(); i++)
                if (turns((int)i) && r <= (int)g.n[i].v[0]) next[i] = tmax(looked[i], reach(g.n[i].in[1], step, known));
            looked = next;
            if (widest(step) <= most) continue;
            looked = was;
            rounds_ = r - 1;
            roads = r == 1;
            break;
        }
        if (!roads) return;
        rounds_ = want;
        looked.assign(g.n.size(), 0);
        std::vector<int> known(g.n.size(), -1);
        for (size_t i = 0; i < g.n.size(); i++) {
            std::vector<char> seen(g.n.size(), 0);
            if (turned((int)i, seen)) calm = tmax(calm, reach((int)i, step, known) + 2);
        }
        calm = tmin(calm, GN / 4);
    }
    // How many samples around itself a node looks at, everything before it included.
    int reach(int i, double st, std::vector<int>& known) const {
        if (i < 0) return 0;
        if (known[i] >= 0) return known[i];
        const Node& q = g.n[i];
        int m = 0;
        if (q.type == N_AGAIN) return known[i] = tmax(reach(q.in[0], st, known), looked[i]);
        for (int k : q.in) m = tmax(m, reach(k, st, known));
        if (!q.off) switch (q.type) {
            case N_WARP: m += point(q.in[0]) ? 0 : (int)ceil(q.v[0] / st) + 1; break;
            case N_SMOOTH: m += cells(q.v[0], st) * 2; break;
            case N_EROSION: m += (int)q.v[0] * 2 + 1 + RAIN_SOFT; break;
            case N_CRUMBLE: m += (int)q.v[1] * 2; break;
            case N_SLOPE: m += 1; break;
            case N_HOLLOWS: m += cells(q.v[1], st) * 2; break;
            case N_FLOW: m += (int)q.v[0] + 1; break;
            case N_SPREAD: m += (int)q.v[1] + 1; break;
            case N_SUN: m += (int)ceil(q.v[1] / st) + 2; break;
            case N_ROOF: m += st < 3 ? OPEN_FAR * 2 + 1 : 1; break; // the daylight spreads out below a hole
            case N_NEAR:
                if (q.in[0] >= 0 && g.n[q.in[0]].type == N_SCATTER && g.find(N_WORLD) >= 0) m = tmax(m, reach(g.find(N_WORLD), st, known) + 2);
                for (size_t j = 0; q.in[0] >= 0 && g.onLayer(q.in[0]) && j < g.n.size(); j++)
                    if (g.n[j].type == N_SLAB) m = tmax(m, reach((int)j, st, known) + 2);
                m += (int)ceil((q.v[1] + q.v[2]) / st) + 2;
                break;
            }
        return known[i] = m;
    }
    static int cells(double meters, double st) { return tmax(1, (int)(meters / st * .5 + .5)); }
    bool point(int i) const { // can it be asked about any place, without its neighbors?
        if (i < 0) return true;
        const Node& q = g.n[i];
        if (q.type == N_AGAIN) return false;
        if (!q.off && (q.type == N_SMOOTH || q.type == N_EROSION || q.type == N_CRUMBLE || q.type == N_SLOPE || q.type == N_HOLLOWS || q.type == N_FLOW || q.type == N_SPREAD || q.type == N_SUN || q.type == N_NEAR)) return false;
        for (int k : q.in)
            if (!point(k)) return false;
        return true;
    }
    Eval(const Graph& graph, u32 sd, bool lp, int tx, int tz, int perTile) : g(graph), seed(sd), loop(lp) {
        step = TILE / (double)perTile;
        period = perTile;
        back.resize(g.n.size());
        plan(190);
        mg = tmin(widest(step), perTile == GN ? 190 : 24);
        n = perTile + 1 + 2 * mg;
        gx = (loop ? 0 : (long long)tx * perTile) - mg;
        gz = (loop ? 0 : (long long)tz * perTile) - mg;
        base.x.resize((size_t)n * n);
        base.z.resize((size_t)n * n);
        for (int j = 0; j < n; j++)
            for (int i = 0; i < n; i++) {
                base.x[(size_t)j * n + i] = wrap(gx + i) * step;
                base.z[(size_t)j * n + i] = wrap(gz + j) * step;
            }
        memo.resize(g.n.size());
    }
    long long wrap(long long k) const { return loop ? ((k % period) + period) % period : k; }
    int at(int x, int z) const { return (z + mg) * n + x + mg; } // a sample of the tile itself
    static int mod(int a, int m) { return ((a % m) + m) % m; }

    // ---- noise that can wrap
    float value(double x, double z, int per, u32 s) const {
        double fx = floor(x), fz = floor(z);
        int i = (int)(long long)fx, j = (int)(long long)fz, i1 = i + 1, j1 = j + 1;
        float u = (float)(x - fx), v = (float)(z - fz);
        if (per) i = mod(i, per), i1 = mod(i1, per), j = mod(j, per), j1 = mod(j1, per);
        u = u * u * u * (u * (u * 6 - 15) + 10);
        v = v * v * v * (v * (v * 6 - 15) + 10);
        auto h = [&](int a, int b) { return (hash2(a, b, s) >> 8) * (1 / 16777216.0f); };
        return lerpf(lerpf(h(i, j), h(i1, j), u), lerpf(h(i, j1), h(i1, j1), u), v);
    }
    float grad(double x, double z, int perX, int perZ, u32 s) const { // -1 .. 1, about
        double fx = floor(x), fz = floor(z);
        int i = (int)(long long)fx, j = (int)(long long)fz, i1 = i + 1, j1 = j + 1;
        float u = (float)(x - fx), v = (float)(z - fz);
        if (perX) i = mod(i, perX), i1 = mod(i1, perX);
        if (perZ) j = mod(j, perZ), j1 = mod(j1, perZ);
        static const float DX[16] = { 1, .924f, .707f, .383f, 0, -.383f, -.707f, -.924f, -1, -.924f, -.707f, -.383f, 0, .383f, .707f, .924f };
        auto d = [&](int a, int b, float p, float q) {
            u32 h = hash2(a, b, s) >> 9 & 15;
            return DX[h] * p + DX[(h + 12) & 15] * q;
        };
        float a = u * u * u * (u * (u * 6 - 15) + 10), b = v * v * v * (v * (v * 6 - 15) + 10);
        return lerpf(lerpf(d(i, j, u, v), d(i1, j, u - 1, v), a), lerpf(d(i, j1, u, v - 1), d(i1, j1, u - 1, v - 1), a), b) * 1.5f;
    }
    int rounds(double size) const { return tmax(1, (int)floor(TILE / size + .5)); } // how often a size fits a loop
    float layered(int kind, double x, double z, double sx, double sz, int oct, float rough, u32 s) const { // 0 .. 1, about
        double px = 0, pz = 0, u, v;
        if (loop) {
            px = tmax(kind == 1 ? 2 : 1, rounds(sx));
            pz = tmax(kind == 1 ? 2 : 1, rounds(sz));
            u = x / TILE * px;
            v = z / TILE * pz;
        } else {
            u = x / sx;
            v = z / sz;
        }
        float sum = 0, a = 1, tot = 0, w = 1;
        for (int o = 0; o < oct; o++) {
            double p = u + o * .37 + .21, q = v + o * .61 + .43; // so that the octaves do not all have a corner in the same place
            u32 so = s + o * 1013;
            float k;
            if (kind == 1) {
                k = loop ? wrapValue(p, q, (int)px, (int)pz, so) : value(p, q, 0, so);
            } else {
                k = grad(p, q, (int)px, (int)pz, so);
                if (kind == 2) {
                    k = 1 - fabsf(k) * 1.6f;
                    k = tmax(0.0f, k);
                    k = k * k * w;
                    w = clampf(k * 1.7f, 0, 1);
                } else if (kind == 3) k = fabsf(k) * 1.7f;
                else k = k * .5f + .5f;
            }
            sum += k * a;
            tot += a;
            a *= rough;
            u *= 2;
            v *= 2;
            px *= 2;
            pz *= 2;
        }
        return sum / tot;
    }
    float wrapValue(double x, double z, int px, int pz, u32 s) const {
        double fx = floor(x), fz = floor(z);
        int i = (int)fx, j = (int)fz;
        float u = (float)(x - fx), v = (float)(z - fz);
        u = u * u * u * (u * (u * 6 - 15) + 10);
        v = v * v * v * (v * (v * 6 - 15) + 10);
        auto h = [&](int a, int b) { return (hash2(mod(a, px), mod(b, pz), s) >> 8) * (1 / 16777216.0f); };
        return lerpf(lerpf(h(i, j), h(i + 1, j), u), lerpf(h(i, j + 1), h(i + 1, j + 1), u), v);
    }

    // ---- one node at any places
    float slot(const Node& q, int k, const Field* f, size_t i) const { return f ? (*f)[i] : q.v[k]; }
    std::shared_ptr<Field> get(int i) { // on the lattice, remembered
        if (!memo[i]) {
            memo[i] = std::make_shared<Field>();
            run(i, base, *memo[i], true);
        }
        return memo[i];
    }
    float between(const Field& f, double x, double z) const { // a place somewhere on the lattice, near the tile
        double lx = x / step - gx, lz = z / step - gz;
        if (loop) {
            // the nearest copy that lies on the board
            if (lx >= n - 1) lx -= period;
            if (lz >= n - 1) lz -= period;
            if (lx < 0) lx += period;
            if (lz < 0) lz += period;
        }
        lx = tmin(tmax(lx, 0.0), n - 1.0001);
        lz = tmin(tmax(lz, 0.0), n - 1.0001);
        int a = (int)lx, b = (int)lz;
        float u = (float)(lx - a), v = (float)(lz - b);
        const float* p = &f[(size_t)b * n + a];
        return lerpf(lerpf(p[0], p[1], u), lerpf(p[n], p[n + 1], u), v);
    }
    void run(int id, const Spots& s, Field& o, bool lattice) {
        const Node& q = g.n[id];
        const NodeDef& d = NODES[q.type];
        const float* v = q.v;
        size_t N = s.x.size();
        o.resize(N);
        std::shared_ptr<Field> in[NI];
        if (d.fam == F_THING || d.fam == F_LOOK) { // no numbers come out of these
            std::fill(o.begin(), o.end(), 0.0f);
            return;
        }
        for (int k = 0; k < d.nIn; k++) {
            if (q.in[k] < 0 || comesBack(q.type, k) || wantsThing(q.type, k) || (q.type == N_WARP && k == 0 && !q.off)) continue;
            if (lattice) in[k] = get(q.in[k]);
            else {
                in[k] = std::make_shared<Field>();
                run(q.in[k], s, *in[k], false);
            }
        }
        if (q.off) {
            if (in[0]) o = *in[0];
            else std::fill(o.begin(), o.end(), 0.0f);
            return;
        }
        u32 sd = seed * 7919u + q.type * 104729u; // which node it is does not matter, so a copy looks like the original
        switch (q.type) {
        case N_NOISE: {
            int kind = (int)v[0], oct = (int)v[2];
            u32 ss = sd + (u32)v[7] * 2657u;
            for (size_t i = 0; i < N; i++) {
                double x = s.x[i], z = s.z[i];
                if (kind == 4) {
                    double a = layered(0, x, z, v[1] * 1.3, v[1] * 1.3, 2, .5f, ss + 71) - .5, b = layered(0, x, z, v[1] * 1.3, v[1] * 1.3, 2, .5f, ss + 72) - .5;
                    x += a * v[1] * 2.2;
                    z += b * v[1] * 2.2;
                }
                float k = layered(kind == 4 ? 0 : kind, x, z, v[1], v[1] * v[4], oct, v[3], ss);
                o[i] = v[5] + (v[6] - v[5]) * k;
            }
            break;
        }
        case N_CELLS: {
            int kind = (int)v[0], per = loop ? tmax(2, rounds(v[1])) : 0;
            double sz = loop ? TILE / (double)per : v[1];
            u32 ss = sd + (u32)v[5] * 2657u;
            for (size_t i = 0; i < N; i++) {
                double x = s.x[i] / sz, z = s.z[i] / sz;
                int cx = (int)floor(x), cz = (int)floor(z);
                float f1 = 9, f2 = 9, own = 0;
                for (int b = -1; b <= 1; b++)
                    for (int a = -1; a <= 1; a++) {
                        int px = cx + a, pz = cz + b;
                        u32 h = per ? hash2(mod(px, per), mod(pz, per), ss) : hash2(px, pz, ss);
                        float dx = (float)(px + .5 + ((h & 1023) / 1023.0 - .5) * v[2] - x), dz = (float)(pz + .5 + ((h >> 10 & 1023) / 1023.0 - .5) * v[2] - z), dd = dx * dx + dz * dz;
                        if (dd < f1) f2 = f1, f1 = dd, own = (h >> 20) / 4095.0f;
                        else if (dd < f2) f2 = dd;
                    }
                f1 = sqrtf(f1);
                f2 = sqrtf(f2);
                float e = clampf((f2 - f1) * 1.6f, 0, 1), k = kind == 0 ? clampf(1 - f1 * 1.2f, 0, 1) : kind == 1 ? smooth(0, .22f, e) : kind == 2 ? own : 1 - smooth(.05f, .5f, e);
                o[i] = v[3] + (v[4] - v[3]) * k;
            }
            break;
        }
        case N_WAVES: {
            double a = v[1] * PI / 180, kx = cos(a) / v[0], kz = sin(a) / v[0];
            if (loop) {
                kx = floor(kx * TILE + .5) / TILE;
                kz = floor(kz * TILE + .5) / TILE;
                if (kx == 0 && kz == 0) kx = 1 / TILE;
            }
            u32 ss = sd + (u32)v[6] * 2657u;
            for (size_t i = 0; i < N; i++) {
                double p = s.x[i] * kx + s.z[i] * kz + v[3] * 1.6 * (layered(0, s.x[i], s.z[i], 150, 150, 3, .5f, ss) - .5);
                float t = (float)(p - floor(p)), top = lerpf(.5f, .86f, v[2]), k = t < top ? t / top : (1 - t) / (1 - top);
                k = lerpf(k * k * (3 - 2 * k), powf(k, 1.4f), v[2]) * lerpf(1, .55f + .9f * (layered(0, s.x[i], s.z[i], 200, 200, 2, .5f, ss + 5) - .05f), v[3]);
                o[i] = v[4] + (v[5] - v[4]) * k;
            }
            break;
        }
        case N_STAMPS: {
            int kind = (int)v[0], per = loop ? rounds(v[1]) : 0;
            double sz = loop ? TILE / (double)per : v[1];
            u32 ss = sd + (u32)v[8] * 2657u;
            int look = tmin(3, 1 + (int)(tmax(v[3], v[4]) / sz));
            for (size_t i = 0; i < N; i++) {
                double x = s.x[i] / sz, z = s.z[i] / sz;
                int cx = (int)floor(x), cz = (int)floor(z);
                float best = 0;
                for (int b = -look; b <= look; b++)
                    for (int a = -look; a <= look; a++) {
                        int px = cx + a, pz = cz + b;
                        u32 h = per ? hash2(mod(px, per), mod(pz, per), ss) : hash2(px, pz, ss), h2 = h * 2654435761u;
                        if ((h2 >> 20) / 4096.0f >= v[2]) continue;
                        float dx = (float)((px + .5 + ((h & 1023) / 1023.0 - .5) * v[5] - x) * sz), dz = (float)((pz + .5 + ((h >> 10 & 1023) / 1023.0 - .5) * v[5] - z) * sz), R = lerpf(v[3], v[4], (h >> 20) / 4095.0f), r = sqrtf(dx * dx + dz * dz) / R, k = 0;
                        if (r > 1.6f) continue;
                        if (kind == 0) k = r < 1 ? (1 - r * r) * (1 - r * r) : 0;
                        else if (kind == 1) k = tmax(0.0f, 1 - r);
                        else if (kind == 2) k = r < .8f ? -.62f + .97f * (r / .8f) * (r / .8f) : .35f * smooth(1.6f, .8f, r);
                        else if (kind == 3) k = smooth(1, .72f, r);
                        else if (kind == 4) k = r < 1 ? -(1 - r * r) : 0;
                        else if (kind == 5) k = expf(-(r - .75f) * (r - .75f) * 40) * (r < 1.5f ? 1.0f : 0.0f);
                        else {
                            float an = atan2f(dz, dx), up = clampf((1 - r) / .87f, 0, 1), rib = sinf(an * 9 + (h & 63)) * .5f + sinf(an * 14 + (h >> 6 & 63)) * .3f;
                            k = powf(up, 1.7f) + rib * .10f * up * (1 - up) * 4 - .38f * smooth(.13f, .05f, r);
                        }
                        k *= 1 - v[7] * ((h2 >> 8 & 1023) / 1023.0f);
                        if (fabsf(k) > fabsf(best)) best = k;
                    }
                o[i] = best * v[6];
            }
            break;
        }
        case N_PATH: {
            int count = (int)v[1];
            double apart = TILE / (double)count;
            u32 ss = sd + (u32)v[6] * 2657u;
            int per = loop ? tmax(2, rounds(v[5])) : 0;
            double wl = loop ? TILE / (double)per : v[5];
            auto line = [&](int k, double along) { // where river number k is
                u32 h = ss + (u32)(loop ? mod(k, count) : k) * 131u;
                float a = value(along / wl, .5, per, h) - .5f, b = value(along / wl * 2, .5, per * 2, h + 7) - .5f;
                return (k + .5) * apart + v[4] * (a * 1.7 + b * .55);
            };
            for (size_t i = 0; i < N; i++) {
                double u = v[0] > .5f ? s.z[i] : s.x[i], w = v[0] > .5f ? s.x[i] : s.z[i];
                int k = (int)floor(u / apart);
                double best = 1e9;
                for (int a = -2; a <= 2; a++) {
                    double p = line(k + a, w), sl = (line(k + a, w + 2) - p) * .5;
                    best = tmin(best, fabs(u - p) / sqrt(1 + sl * sl));
                }
                o[i] = 1 - smooth(v[2] * .5f, v[2] * .5f + v[3], (float)best);
            }
            break;
        }
        case N_RAMP:
            for (size_t i = 0; i < N; i++) {
                double x = s.x[i], z = s.z[i], t;
                int k = (int)v[0];
                if (k == 0) t = loop ? 1 - fabs(x / 256 - 1) : x / v[1];
                else if (k == 1) t = loop ? 1 - fabs(z / 256 - 1) : z / v[1];
                else if (k == 2) t = sqrt((x - 256) * (x - 256) + (z - 256) * (z - 256)) / v[1];
                else t = tmax(fabs(x - 256), fabs(z - 256)) / v[1];
                if (k >= 2) t = tmin(t, 1.0);
                o[i] = (float)(v[2] + (v[3] - v[2]) * t);
            }
            break;
        case N_VALUE: std::fill(o.begin(), o.end(), v[0]); break;
        case N_GROUND: {
            const grounds::Ground& gr = grounds::ALL[tmax(0, tmin((int)v[0], grounds::N - 1))];
            double c = gr.centered ? 256 : 0, k = 1 / (double)v[1], fits = gr.loops > 0 ? TILE * k / gr.loops : 0;
            u32 ss = gr.seed + seed;
            bool seamless = !loop || (fits > .5 && fabs(fits - floor(fits + .5)) < 1e-3);
            auto f = [&](double x, double z) { return gr.f((x - c - v[4]) * k, (z - c - v[5]) * k, ss); };
            unsigned long long key = 0;
            if (gr.f == grounds::bryce && N > 256) {
                double what[4] = { v[1], v[4], v[5], loop ? 1.0 : 0.0 };
                key = GroundMemo::stir(GroundMemo::stir(GroundMemo::stir(14695981039346656037ull ^ ss, what, sizeof what), s.x.data(), N * 8), s.z.data(), N * 8);
                if (auto h = groundMemo().find(key)) {
                    for (size_t i = 0; i < N; i++) o[i] = (*h)[i] * v[2] + v[3];
                    break;
                }
            }
            for (size_t i = 0; i < N; i++) o[i] = seamless ? f(s.x[i], s.z[i]) : folded(f, s.x[i], s.z[i]);
            if (key) groundMemo().keep(key, o.data(), N);
            for (size_t i = 0; i < N; i++) o[i] = o[i] * v[2] + v[3];
            break;
        }
        case N_WARP: {
            Spots t;
            t.x.resize(N);
            t.z.resize(N);
            u32 ss = sd + (u32)v[2] * 2657u;
            for (size_t i = 0; i < N; i++) {
                double x = s.x[i], z = s.z[i], a, b;
                if (in[1]) { // one number decides which way: round the compass
                    double p = (*in[1])[i] * 2 * PI;
                    a = cos(p);
                    b = sin(p);
                } else {
                    a = clampf((layered(0, x, z, v[1], v[1], 3, .5f, ss) - .5f) * 3, -1, 1);
                    b = clampf((layered(0, x, z, v[1], v[1], 3, .5f, ss + 99) - .5f) * 3, -1, 1);
                }
                t.x[i] = x + a * v[0];
                t.z[i] = z + b * v[0];
            }
            if (q.in[0] < 0) std::fill(o.begin(), o.end(), 0.0f);
            else if (point(q.in[0])) {
                if (loop)
                    for (size_t i = 0; i < N; i++) {
                        t.x[i] -= floor(t.x[i] / TILE) * TILE;
                        t.z[i] -= floor(t.z[i] / TILE) * TILE;
                    }
                run(q.in[0], t, o, false);
            } else {
                std::shared_ptr<Field> f = get(q.in[0]);
                for (size_t i = 0; i < N; i++) o[i] = between(*f, t.x[i], t.z[i]);
            }
            break;
        }
        case N_LEVELS:
            for (size_t i = 0; i < N; i++) {
                float w = v[1] - v[0], t = ((in[0] ? (*in[0])[i] : 0) - v[0]) / (fabsf(w) < 1e-5f ? 1e-5f : w);
                if (v[5] > .5f) t = clampf(t, 0, 1);
                if (v[4] != 1) t = t < 0 ? -powf(-t, v[4]) : powf(t, v[4]);
                o[i] = v[2] + (v[3] - v[2]) * t;
            }
            break;
        case N_CURVE:
            for (size_t i = 0; i < N; i++) {
                float w = v[1] - v[0], t = clampf(((in[0] ? (*in[0])[i] : 0) - v[0]) / (fabsf(w) < 1e-5f ? 1e-5f : w), 0, 1);
                o[i] = v[7] + (v[8] - v[7]) * curve(v + 2, t);
            }
            break;
        case N_TERRACE:
            for (size_t i = 0; i < N; i++) {
                float a = in[0] ? (*in[0])[i] : 0, t = a / v[0], f = floorf(t), e = smooth(v[1] * .94f, 1, t - f);
                o[i] = lerpf(a, (f + e) * v[0], v[2]);
            }
            break;
        case N_CHANGE:
            for (size_t i = 0; i < N; i++) {
                float a = in[0] ? (*in[0])[i] : 0;
                switch ((int)v[0]) {
                case 0: a = 1 - a; break;
                case 1: a = -a; break;
                case 2: a = fabsf(a); break;
                case 3: a = a * a; break;
                case 4: a = sqrtf(tmax(a, 0.0f)); break;
                case 5: a = floorf(a + .5f); break;
                default: a = 1 - fabsf(2 * (a - floorf(a)) - 1);
                }
                o[i] = a;
            }
            break;
        case N_BAND:
            for (size_t i = 0; i < N; i++) {
                float a = in[0] ? (*in[0])[i] : 0, w = tmax(v[2], .001f);
                o[i] = smooth(v[0] - w, v[0], a) * smooth(v[1] + w, v[1], a);
            }
            break;
        case N_MATH:
            for (size_t i = 0; i < N; i++) {
                float a = in[0] ? (*in[0])[i] : 0, b = slot(q, 1, in[1].get(), i);
                int k = (int)v[0];
                if (k == 3 || k == 4) { // rounded where the two meet
                    float w = v[2], m = k == 3 ? tmin(a, b) : tmax(a, b);
                    if (w > .01f) {
                        float t = tmax(w - fabsf(a - b), 0.0f) / w;
                        m += (k == 3 ? -1 : 1) * t * t * w * .25f;
                    }
                    a = m;
                } else
                    a = k == 0 ? a + b : k == 1 ? a - b : k == 2 ? a * b : k == 5 ? (a + b) * .5f : k == 6 ? fabsf(a - b) : powf(tmax(a, 0.0f), b);
                o[i] = a;
            }
            break;
        case N_BLEND:
            for (size_t i = 0; i < N; i++) o[i] = lerpf(slot(q, 0, in[0].get(), i), slot(q, 1, in[1].get(), i), clampf(slot(q, 2, in[2].get(), i), 0, 1));
            break;
        case N_WORLD:
        case N_ROOF:
            for (size_t i = 0; i < N; i++) o[i] = (in[0] ? (*in[0])[i] : 0) * v[0] + v[1];
            break;
        case N_PAINT:
        case N_SCATTER:
        case N_ROADS:
        case N_WEATHER:
        case N_LIFE:
        case N_PLACE:
        case N_LANE:
            for (size_t i = 0; i < N; i++) o[i] = in[0] ? clampf((*in[0])[i], 0, 1) : 1;
            break;
        case N_SKY: std::fill(o.begin(), o.end(), v[1] + (v[2] - v[1]) * sky.v[tmax(0, tmin((int)v[0], SR_N - 1))]); break;
        case N_PRINT: {
            const AssetP a_ = q.in[0] >= 0 ? thing(q.in[0]) : assetFor(q.what, &g.own, 0);
            std::shared_ptr<const Print> pr = a_ ? printOf(a_) : std::shared_ptr<const Print>();
            std::fill(o.begin(), o.end(), 0.0f);
            if (!pr) break;
            int per = loop ? rounds(v[0]) : 0;
            double sz = loop ? TILE / (double)per : v[0];
            u32 ss = sd + (u32)v[7] * 2657u;
            const int look = tmin(4, 1 + (int)(pr->reach * tmax(v[2], v[3]) / sz));
            for (size_t i = 0; i < N; i++) {
                double x = s.x[i] / sz, z = s.z[i] / sz;
                int cx = (int)floor(x), cz = (int)floor(z);
                for (int b = -look; b <= look; b++)
                    for (int a = -look; a <= look; a++) {
                        int px = cx + a, pz = cz + b;
                        u32 h = per ? hash2(mod(px, per), mod(pz, per), ss) : hash2(px, pz, ss), h2 = h * 2654435761u;
                        if ((h2 >> 20) / 4096.0f >= v[1]) continue;
                        float R = lerpf(v[2], v[3], (h >> 20) / 4095.0f), dx = (float)((px + .5 + ((h & 1023) / 1023.0 - .5) * v[5] - x) * sz) / R, dz = (float)((pz + .5 + ((h >> 10 & 1023) / 1023.0 - .5) * v[5] - z) * sz) / R;
                        if (dx * dx + dz * dz > pr->reach * pr->reach * 2) continue;
                        float an = v[6] > .5f ? (h2 & 4095) / 4096.0f * 2 * PI : 0, ca = cosf(an), sa = sinf(an);
                        o[i] = tmax(o[i], pr->at(-dx * ca - dz * sa, dx * sa - dz * ca) * R);
                    }
                o[i] *= v[4];
            }
            break;
        }
        case N_NEAR: nearTo(q, in[0].get(), o); break;
        case N_SLAB: // 1 where it is
            for (size_t i = 0; i < N; i++) o[i] = in[2] ? clampf((*in[2])[i], 0, 1) : v[2];
            break;
        case N_CLOCK: std::fill(o.begin(), o.end(), clockAt(v, sky.time, sky.smoothly)); break;
        case N_SPOT:
        case N_LINE: exact(q, s, o); break;
        case N_FORMULA: {
            const Formula f = formulaOf(q.what);
            const Field* p[3] = { in[0].get(), in[1].get(), in[2].get() };
            const u32 ss = sd + (u32)v[4] * 2657u;
            for (size_t i = 0; i < N; i++) {
                auto at_ = [&](double x, double z) { return solve(f, v, p, i, x, z, ss); };
                o[i] = loop && f.place ? folded(at_, s.x[i], s.z[i]) : at_(s.x[i], s.z[i]);
            }
            break;
        }
        case N_CITY: {
            std::fill(o.begin(), o.end(), 0.0f);
            Recipe r;
            if (!cityRecipe(q.what, q.into, v, r)) break;
            std::map<std::pair<int, int>, TileP> near_;
            TileP d;
            int lx = 1 << 30, lz = 0;
            for (size_t i = 0; i < N; i++) {
                const int tx = loop ? 0 : (int)floor(s.x[i] / TILE), tz = loop ? 0 : (int)floor(s.z[i] / TILE);
                if (tx != lx || tz != lz) {
                    TileP& k = near_[std::make_pair(lx = tx, lz = tz)];
                    if (!k) k = cityTile(r, !loop, tx, tz);
                    d = k;
                }
                o[i] = d->ground((float)(s.x[i] - floor(s.x[i] / TILE) * TILE), (float)(s.z[i] - floor(s.z[i] / TILE) * TILE));
            }
            break;
        }
        case N_GLOBE: {
            const double km = v[2] / TILE, cl = tmax(.02, (double)cosf(v[0] * PI / 180));
            const float cut = tmax(.02f, v[2] / GN), up = v[3] / (float)(km); // so many meters here for a kilometer there
            unsigned long long key = 0;
            if (N > 256) {
                double what[5] = { v[0], v[1], v[2], v[5], loop ? 3.0 : 2.0 };
                key = GroundMemo::stir(GroundMemo::stir(GroundMemo::stir(88172645463325252ull, what, sizeof what), s.x.data(), N * 8), s.z.data(), N * 8);
                if (auto h = groundMemo().find(key)) {
                    for (size_t i = 0; i < N; i++) o[i] = (*h)[i] * up + v[4];
                    break;
                }
            }
            auto f = [&](double x, double z) {
                double lat = v[0] - (z - 256) * km / 111.2, lon = v[1] + (x - 256) * km / 111.2 / cl;
                return globeAt(clampf((float)lat, -89.9f, 89.9f), lon, v[5] > .5f, cut);
            };
            for (size_t i = 0; i < N; i++) o[i] = loop ? folded(f, s.x[i], s.z[i]) : f(s.x[i], s.z[i]);
            if (key) groundMemo().keep(key, o.data(), N);
            for (size_t i = 0; i < N; i++) o[i] = o[i] * up + v[4];
            break;
        }
        case N_AGAIN: {
            const Field* b = back[id].get();
            const int k = (int)v[1];
            for (size_t i = 0; i < N; i++) {
                const float a = in[0] ? (*in[0])[i] : v[4];
                o[i] = a;
                if (!b) continue;
                const float c = (*b)[i], m = k == 1 ? a + c : k == 2 ? tmax(a, c) : k == 3 ? tmin(a, c) : k == 4 ? a * c : c;
                float much = v[2];
                if (calm) { // close to a border the neighbor could not know what came back
                    const int x = mod((int)(i % n) - mg, GN), z = mod((int)(i / n) - mg, GN);
                    much *= smooth((float)calm, calm + 24.0f, (float)tmin(tmin(x, GN - x), tmin(z, GN - z)));
                }
                o[i] = lerpf(a, m, much);
            }
            break;
        }
        default: around(q, in[0].get(), o, sd);
        }
        for (float& x : o)
            if (!(fabsf(x) < 1e6f)) x = x > 0 ? 1e6f : x < 0 ? -1e6f : 0; // whatever is plugged in, nothing gets endless
    }
    template <class F> static float folded(const F& f, double x, double z) { // near the far edges of a loop it turns into what lies before the near ones
        const double B = 144;
        x -= floor(x / TILE) * TILE;
        z -= floor(z / TILE) * TILE;
        const float tx = smooth((float)(TILE - B), TILE, (float)x), tz = smooth((float)(TILE - B), TILE, (float)z);
        float h = f(x, z);
        if (tx > 0) h = lerpf(h, f(x - TILE, z), tx);
        if (tz > 0) {
            float h2 = f(x, z - TILE);
            if (tx > 0) h2 = lerpf(h2, f(x - TILE, z - TILE), tx);
            h = lerpf(h, h2, tz);
        }
        return h;
    }
    float solve(const Formula& f, const float* v, const Field* const* in, size_t i, double x, double z, u32 ss) const {
        float s[64];
        int n_ = 0;
        s[0] = 0;
        for (const Formula::Step& q : f.s) {
            if (q.op == Formula::NUM) s[n_++] = q.k;
            else if (q.op == Formula::VAR) {
                const int k = (int)q.k;
                s[n_++] = k < 3 ? (in[k] ? (*in[k])[i] : 0) : k == FV_X ? (float)x : k == FV_Z ? (float)z : k < 9 ? v[k - 5] : k == 9 ? (float)seed + v[4] : PI;
            } else if (q.op == Formula::NEG) s[n_ - 1] = -s[n_ - 1];
            else if (q.op < Formula::NEG || q.op == Formula::LESS || q.op == Formula::MORE) {
                const float b = s[--n_];
                float& a = s[n_ - 1];
                switch (q.op) {
                case Formula::ADD: a += b; break;
                case Formula::SUB: a -= b; break;
                case Formula::MUL: a *= b; break;
                case Formula::DIV: a = b != 0 ? a / b : 0; break;
                case Formula::POW: a = a < 0 ? (b == floorf(b) ? powf(a, b) : 0) : powf(a, b); break;
                case Formula::LESS: a = a < b ? 1.0f : 0.0f; break;
                default: a = a > b ? 1.0f : 0.0f;
                }
            } else {
                const int k = q.op - Formula::FN;
                n_ -= FORMULA_FN[k].takes - 1;
                float &a = s[n_ - 1], b = FORMULA_FN[k].takes > 1 ? s[n_] : 0, c = FORMULA_FN[k].takes > 2 ? s[n_ + 1] : 0;
                switch (k) {
                case FF_SIN: a = sinf(a); break;
                case FF_COS: a = cosf(a); break;
                case FF_ABS: a = fabsf(a); break;
                case FF_SQRT: a = sqrtf(tmax(a, 0.0f)); break;
                case FF_FLOOR: a = floorf(a); break;
                case FF_FRACT: a -= floorf(a); break;
                case FF_SIGN: a = a > 0 ? 1.0f : a < 0 ? -1.0f : 0.0f; break;
                case FF_EXP: a = expf(tmin(a, 80.0f)); break;
                case FF_LOG: a = logf(tmax(a, 1e-20f)); break;
                case FF_MIN: a = tmin(a, b); break;
                case FF_MAX: a = tmax(a, b); break;
                case FF_MOD: a = b != 0 ? a - floorf(a / b) * b : 0; break;
                case FF_ATAN: a = atan2f(a, b); break;
                case FF_NOISE: a = fabsf(a) < 1e8f && fabsf(b) < 1e8f ? grad(a, b, 0, 0, ss) : 0; break;
                case FF_HILLS: {
                    float sum = 0, w = .5f, X = a, Z = b;
                    for (int o = 0; o < 5 && fabsf(a) < 1e7f && fabsf(b) < 1e7f; o++, w *= .5f, X = X * 2 + .37f, Z = Z * 2 + .61f) sum += (grad(X, Z, 0, 0, ss + 1013 * o) * .5f + .5f) * w;
                    a = sum;
                    break;
                }
                case FF_CELLS: {
                    float d = 9;
                    const int cx = (int)floorf(clampf(a, -1e8f, 1e8f)), cz = (int)floorf(clampf(b, -1e8f, 1e8f));
                    for (int j = -1; j <= 1; j++)
                        for (int k2 = -1; k2 <= 1; k2++) {
                            const u32 h = hash2(cx + k2, cz + j, ss);
                            const float dx = cx + k2 + (h & 1023) / 1023.0f - a, dz = cz + j + (h >> 10 & 1023) / 1023.0f - b;
                            d = tmin(d, dx * dx + dz * dz);
                        }
                    a = sqrtf(d);
                    break;
                }
                case FF_CLAMP: a = tmax(b, tmin(c, a)); break;
                case FF_MIX: a = lerpf(a, b, c); break;
                case FF_SMOOTH: a = a == b ? (c < a ? 0.0f : 1.0f) : smooth(a, b, c); break;
                default: a = a > 0 ? b : c;
                }
            }
        }
        return s[0];
    }
    void exact(const Node& q, const Spots& s, Field& o) const { // a dot, or a line through dots
        const float* v = q.v;
        const size_t N = o.size();
        const bool every = v[5] > .5f, spot = q.type == N_SPOT;
        auto from = [&](double x, int c) { return every ? x - floor(x / TILE) * TILE : x; }; // the tile it is in, or the whole world
        const int near_ = every || loop ? 1 : 0;
        if (spot) {
            const float cx = every ? v[0] - floorf(v[0] / TILE) * TILE : v[0], cz = every ? v[1] - floorf(v[1] / TILE) * TILE : v[1];
            for (size_t i = 0; i < N; i++) {
                float best = 1e9f;
                for (int b = -near_; b <= near_; b++)
                    for (int a = -near_; a <= near_; a++) {
                        const float dx = (float)fabs(from(s.x[i], 0) - cx + a * TILE), dz = (float)fabs(from(s.z[i], 1) - cz + b * TILE);
                        best = tmin(best, v[4] > .5f ? tmax(dx, dz) : sqrtf(dx * dx + dz * dz));
                    }
                o[i] = v[6] + (v[7] - v[6]) * (1 - smooth(v[2], v[2] + tmax(v[3], .01f), best));
            }
            return;
        }
        std::vector<Dot2> d = lineThrough(v + DOTS_AT, dotsOf(q.type, v), (int)v[4]);
        std::vector<float> far_(1, 0);
        if ((int)v[4] == 2 && d.size() == 2) d.push_back(d[0]);
        vec3 lo = V(1e9f, 1e9f, 0), hi = -lo;
        for (size_t i = 0; i < d.size(); i++) {
            if (i) far_.push_back(far_.back() + sqrtf((d[i].x - d[i - 1].x) * (d[i].x - d[i - 1].x) + (d[i].z - d[i - 1].z) * (d[i].z - d[i - 1].z)));
            lo = V(tmin(lo.x, d[i].x), tmin(lo.y, d[i].z), 0), hi = V(tmax(hi.x, d[i].x), tmax(hi.y, d[i].z), 0);
        }
        const int gives = (int)v[3];
        const float R = gives ? 1e9f : v[1] * .5f + v[2];
        for (size_t i = 0; i < N; i++) {
            float best = 1e9f, along = 0;
            for (int b = -near_; b <= near_; b++)
                for (int a = -near_; a <= near_; a++) {
                    const float x = (float)from(s.x[i], 0) + a * TILE, z = (float)from(s.z[i], 1) + b * TILE;
                    if (x < lo.x - R || z < lo.y - R || x > hi.x + R || z > hi.y + R) continue;
                    for (size_t k = 1; k < d.size(); k++) {
                        const float ex = d[k].x - d[k - 1].x, ez = d[k].z - d[k - 1].z, l2 = tmax(1e-6f, ex * ex + ez * ez), t = clampf(((x - d[k - 1].x) * ex + (z - d[k - 1].z) * ez) / l2, 0, 1);
                        const float dx = x - d[k - 1].x - ex * t, dz = z - d[k - 1].z - ez * t, dd = dx * dx + dz * dz;
                        if (dd < best) best = dd, along = lerpf(far_[k - 1], far_[k], t);
                    }
                }
            best = sqrtf(best);
            o[i] = gives == 1 ? along / tmax(far_.back(), .01f) : gives == 2 ? best : 1 - smooth(v[1] * .5f, v[1] * .5f + tmax(v[2], .01f), best);
        }
    }

    // ---- things
    std::vector<AssetP> built;
    float mid(int i) { return i < 0 ? 0 : (*get(i))[at(period / 2, period / 2)]; } // things are the same all over a tile: what counts for them is its middle
    AssetP thing(int id, int variant = 0) { // what a node builds, or null
        if (id < 0 || NODES[g.n[id].type].fam != F_THING) return AssetP();
        built.resize(g.n.size());
        if (!built[id]) {
            auto o = std::make_shared<Asset>(build(g.n[id]));
            o->name = g.n[id].title();
            built[id] = o;
        }
        return built[id]->pieces.size() > 80 ? built[id] : variantOf(built[id], variant);
    }
    Asset build(const Node& q) {
        const float *v = q.v, D = PI / 180;
        Asset o;
        const AssetP a = q.type == N_THING ? assetFor(q.what, &g.own, 0) : thing(q.in[0]);
        if (q.type == N_JOIN) {
            for (int k = 0; k < (q.off ? 1 : 4); k++)
                if (AssetP b = thing(q.in[k])) addMoved(o, *b, xfIdent(), V(1, 1, 1), V(1, 1, 1));
            return o;
        }
        if (!a) return o;
        if (q.off) return q.type == N_THING ? o : *a;
        if (q.type == N_THING || q.type == N_MOVE) {
            const float size = v[6] * (q.type == N_MOVE && q.in[2] >= 0 ? tmax(.001f, mid(q.in[2])) : 1), turn = q.type == N_MOVE ? mid(q.in[1]) * 360 : 0;
            addMoved(o, *a, turnXf(V(v[0], v[1], v[2]), (v[3] + turn) * D, v[4] * D, v[5] * D), V(v[7], v[8], v[9]) * size, V(v[10], v[11], v[12]));
            return q.type == N_MOVE && v[13] > .5f ? mirrored(o) : o;
        }
        if (q.type == N_REPEAT) {
            const int n_ = tmax(0, tmin(400, (int)floorf((q.in[1] >= 0 ? mid(q.in[1]) : v[1]) + .5f))), how = (int)v[0], side = (int)ceilf(sqrtf((float)tmax(n_, 1)));
            const float w = v[2], levels = tmax(1.0f, cbrtf((float)n_));
            u32 r = hash2((int)v[9], 77, seed + 919) | 1;
            for (int i = 0; i < n_; i++) {
                float luck[5];
                for (float& l : luck) l = rnd01(r);
                if (luck[4] < v[8]) continue;
                const float size = powf(v[5], (float)i), an = 2 * PI * i / tmax(n_, 1), ga = i * 2.399963f;
                float yaw = v[4] * i;
                vec3 p = V(i * w, 0, 0);
                if (how == 1) {
                    const float R = n_ > 1 ? w * .5f / sinf(PI / n_) : 0;
                    p = V(sinf(an) * R, 0, -cosf(an) * R);
                    yaw += an / D;
                } else if (how == 2) p = V((i % side - (side - 1) * .5f) * w, 0, (i / side - (tmax(n_ - 1, 0) / side) * .5f) * w);
                else if (how == 3) p = V(sinf(ga) * w * sqrtf((float)i) * .6f, 0, -cosf(ga) * w * sqrtf((float)i) * .6f), yaw += ga / D;
                else if (how == 4) {
                    const float l = floorf((1 - cbrtf(1 - (i + .5f) / n_)) * levels), R = w * .55f * sqrtf(n_ * 1.6f) / sqrtf(levels) * (1 - l / levels) * sqrtf(luck[0]);
                    p = V(sinf(ga) * R, l * w * .62f, -cosf(ga) * R), yaw += luck[1] * 360;
                } else if (how == 5) p = V(0, i * w, 0);
                p.y += v[3] * i;
                p += V(luck[0] - .5f, 0, luck[1] - .5f) * (w * v[6] * .8f);
                yaw += (luck[2] - .5f) * 180 * v[6];
                const AssetP b = v[7] > .5f && a->pieces.size() <= 80 ? variantOf(a, i % 5) : a;
                addMoved(o, *b, turnXf(p, yaw * D, 0, 0), V(1, 1, 1) * (size * (1 + (luck[3] - .5f) * .6f * v[6])), V(1, 1, 1));
            }
            return o;
        }
        o = flat(*a);
        if (q.type == N_KNOB) turnKnob(o, q.what, q.in[1] >= 0 ? mid(q.in[1]) : v[0]);
        else o.lamps.push_back(V(v[0], v[1], v[2]));
        return o;
    }
    static float curve(const float* p, float t) { // through five points, without bumps in between
        float x = t * 4;
        int i = tmin(3, (int)x);
        x -= i;
        auto m = [&](int k) {
            if (k == 0) return p[1] - p[0];
            if (k == 4) return p[4] - p[3];
            float a = p[k] - p[k - 1], b = p[k + 1] - p[k];
            return a * b <= 0 ? 0.0f : 2 * a * b / (a + b);
        };
        float a = p[i], b = p[i + 1], c = m(i), d = m(i + 1), x2 = x * x, x3 = x2 * x;
        return a * (2 * x3 - 3 * x2 + 1) + c * (x3 - 2 * x2 + x) + b * (3 * x2 - 2 * x3) + d * (x3 - x2);
    }

    // ---- nodes that look at their neighbors: always on the lattice. What the edge of the margin gets wrong stays in the margin
    void blur(Field& f, int r) const {
        Field t(f.size());
        for (int pass = 0; pass < 2; pass++) {
            float k = 1.0f / (2 * r + 1);
            for (int j = 0; j < n; j++)
                for (int i = 0; i < n; i++) {
                    float a = 0;
                    for (int c = -r; c <= r; c++) a += f[(size_t)j * n + tmin(n - 1, tmax(0, i + c))];
                    t[(size_t)j * n + i] = a * k;
                }
            for (int j = 0; j < n; j++) {
                float* o = &f[(size_t)j * n];
                std::fill(o, o + n, 0.0f);
                for (int c = -r; c <= r; c++) {
                    const float* a = &t[(size_t)tmin(n - 1, tmax(0, j + c)) * n];
                    for (int i = 0; i < n; i++) o[i] += a[i];
                }
                for (int i = 0; i < n; i++) o[i] *= k;
            }
        }
    }
    void around(const Node& q, const Field* src, Field& o, u32 sd) {
        const float* v = q.v;
        size_t N = o.size();
        static const int DX[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, DZ[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
        static const float DL[8] = { 1, 1, 1, 1, .70711f, .70711f, .70711f, .70711f };
        if (src) o = *src;
        else std::fill(o.begin(), o.end(), q.type == N_SPREAD ? v[0] : 0.0f);
        float st = (float)step;
        if (q.type == N_SMOOTH) blur(o, cells(v[0], step));
        else if (q.type == N_SLOPE) {
            Field h = o;
            float a = tanf(clampf(tmin(v[1], v[2] - 1), 0, 88) * PI / 180), b = tanf(clampf(v[2], 1, 89) * PI / 180);
            for (int j = 0; j < n; j++)
                for (int i = 0; i < n; i++) {
                    int l = tmax(i - 1, 0), r = tmin(i + 1, n - 1), u = tmax(j - 1, 0), d = tmin(j + 1, n - 1);
                    float x = (h[(size_t)j * n + r] - h[(size_t)j * n + l]) / (2 * st), z = (h[(size_t)d * n + i] - h[(size_t)u * n + i]) / (2 * st), k = smooth(a, b, sqrtf(x * x + z * z));
                    o[(size_t)j * n + i] = v[0] > .5f ? 1 - k : k;
                }
        } else if (q.type == N_HOLLOWS) {
            Field h = o;
            blur(o, cells(v[1], step));
            for (size_t i = 0; i < N; i++) o[i] = clampf((v[0] > .5f ? h[i] - o[i] : o[i] - h[i]) * v[2] * 6 / v[1], 0, 1);
        } else if (q.type == N_CRUMBLE) {
            float hold = tanf(v[0] * PI / 180) * st;
            Field h;
            for (int it = 0; it < (int)v[1]; it++) {
                h = o;
                auto falls = [&](int i, int j, int k) { // how much slides from here toward neighbor k
                    float a = h[(size_t)j * n + i], sum = 0, top = 0, mine = 0;
                    for (int c = 0; c < 8; c++) {
                        float e = a - h[(size_t)(j + DZ[c]) * n + i + DX[c]] - hold / DL[c];
                        if (e <= 0) continue;
                        sum += e;
                        top = tmax(top, e);
                        if (c == k) mine = e;
                    }
                    return mine > 0 ? top * .45f * mine / sum : 0;
                };
                for (int j = 2; j < n - 2; j++)
                    for (int i = 2; i < n - 2; i++) {
                        float d = 0;
                        for (int c = 0; c < 8; c++) {
                            size_t p = (size_t)(j + DZ[c]) * n + i + DX[c];
                            float e = h[(size_t)j * n + i] - h[p], lim = hold / DL[c];
                            if (e > lim) d -= falls(i, j, c);
                            else if (-e > lim) d += falls(i + DX[c], j + DZ[c], c ^ (c < 4 ? 1 : 3));
                        }
                        o[(size_t)j * n + i] = h[(size_t)j * n + i] + d;
                    }
            }
        } else if (q.type == N_FLOW) {
            // each place passes what it gets to the lower ones around it, more to the steepest
            Field h = o, w(N, 1), nx(N), part(N * 8, 0);
            for (int j = 1; j < n - 1; j++)
                for (int i = 1; i < n - 1; i++) {
                    float sum = 0, e[8];
                    for (int c = 0; c < 8; c++) {
                        e[c] = tmax(0.0f, (h[(size_t)j * n + i] - h[(size_t)(j + DZ[c]) * n + i + DX[c]]) * DL[c]);
                        e[c] *= e[c];
                        sum += e[c];
                    }
                    for (int c = 0; c < 8; c++) part[((size_t)j * n + i) * 8 + c] = sum > 1e-9f ? e[c] / sum : 0;
                }
            for (int it = 0; it < (int)v[0]; it++) {
                for (int j = 1; j < n - 1; j++)
                    for (int i = 1; i < n - 1; i++) {
                        float a = 1;
                        for (int c = 0; c < 8; c++) {
                            size_t p = (size_t)(j + DZ[c]) * n + i + DX[c];
                            a += w[p] * part[p * 8 + (c ^ (c < 4 ? 1 : 3))];
                        }
                        nx[(size_t)j * n + i] = a;
                    }
                w.swap(nx);
            }
            for (size_t i = 0; i < N; i++) o[i] = smooth(1.2f, 6.5f, log2f(tmax(w[i], 1.0f)) * v[1]);
        } else if (q.type == N_SPREAD) {
            u32 ss = sd + (u32)v[3] * 2657u;
            Field a(N);
            for (int j = 0; j < n; j++)
                for (int i = 0; i < n; i++) a[(size_t)j * n + i] = (hash2((int)wrap(gx + i), (int)wrap(gz + j), ss) >> 8) * (1 / 16777216.0f) < o[(size_t)j * n + i] ? 1.0f : 0.0f;
            for (int it = 0; it <= (int)v[1]; it++) { // the last round only takes the corners off
                o = a;
                for (int j = 1; j < n - 1; j++)
                    for (int i = 1; i < n - 1; i++) {
                        size_t p = (size_t)j * n + i;
                        float k = 0;
                        for (int c = 0; c < 8; c++) k += o[p + DZ[c] * n + DX[c]];
                        a[p] = it == (int)v[1] ? (k + o[p] * 2) / 10 : k + o[p] >= v[2] ? 1.0f : 0.0f;
                    }
            }
            o = a;
        } else if (q.type == N_EROSION) rain(v, o, st);
        else if (q.type == N_SUN) {
            const Field h = o;
            const bool wind = v[0] > 1.5f, off = ((int)v[0] & 1) != 0;
            const float dx = wind ? sky.wx : sinf(sky.az), dz = wind ? sky.wz : -cosf(sky.az), low = wind ? .06f : tanf(clampf(sky.el, .12f, 1.5f)), w = .4f / v[2];
            auto toward = [&](int i, int j, float t) { // so many meters that way
                const float x = clampf(i + dx * t / st, 0, n - 1.001f), z = clampf(j + dz * t / st, 0, n - 1.001f);
                const int a = (int)x, b = (int)z;
                const float* p = &h[(size_t)b * n + a];
                return lerpf(lerpf(p[0], p[1], x - a), lerpf(p[n], p[n + 1], x - a), z - b);
            };
            for (int j = 0; j < n; j++)
                for (int i = 0; i < n; i++) {
                    const float y = h[(size_t)j * n + i], f = (toward(i, j, -st) - toward(i, j, st)) / (2 * st); // over 0: it looks that way
                    float hid = 0;
                    for (int k = 1; k <= 10; k++) {
                        float t = tmax(st, v[1] * k / 10);
                        hid = tmax(hid, (toward(i, j, t) - y) / t - low);
                    }
                    hid = smooth(0, .25f / v[2], hid);
                    o[(size_t)j * n + i] = off ? tmax(smooth(.03f, w + .03f, -f), hid) : smooth(.03f, w + .03f, f) * (1 - hid);
                }
        }
    }
    void mark(Field& d, float x, float z, float r, float less) const { // how far everything around is from there
        const int c = loop ? 1 : 0;
        const float st = (float)step;
        for (int b = -c; b <= c; b++)
            for (int a = -c; a <= c; a++) {
                const float X = (x + a * TILE) / st + mg, Z = (z + b * TILE) / st + mg, R = (r + less) / st;
                for (int j = tmax(0, (int)ceilf(Z - R)); j <= tmin(n - 1, (int)floorf(Z + R)); j++)
                    for (int i = tmax(0, (int)ceilf(X - R)); i <= tmin(n - 1, (int)floorf(X + R)); i++) {
                        float& q = d[(size_t)j * n + i];
                        q = tmin(q, tmax(0.0f, sqrtf((i - X) * (i - X) + (j - Z) * (j - Z)) * st - less));
                    }
            }
    }
    void nearTo(const Node& q, const Field* src, Field& o) {
        const float* v = q.v;
        const float R = v[1] + v[2], st = (float)step;
        const int from = q.in[0], type = from < 0 ? -1 : g.n[from].type;
        std::fill(o.begin(), o.end(), R);
        if (type < 0 || (NODES[type].fam == F_OUT && g.n[from].off)) {
        } else if (isStand(type)) {
            Places p;
            if (things) things(from, R, p);
            for (auto& k : p) mark(o, k.first, k.second, R, 0);
        } else if (isLane(type)) nearRoads(from, R, o);
        else {
            const int r = (int)ceilf(R / st);
            const bool water = type == N_WORLD;
            const float over = !water ? .5f : g.n[from].v[5] > .5f ? g.n[from].v[6] : -1e9f;
            Field a(o.size());
            for (int j = 0; j < n; j++) { // along the rows first, then across them
                float k = 1e6f;
                for (int i = 0; i < n; i++) {
                    const size_t p = (size_t)j * n + i;
                    k = (water ? (*src)[p] < over : (*src)[p] >= over) ? 0 : k + 1;
                    a[p] = k;
                }
                for (int i = n - 2; i >= 0; i--) a[(size_t)j * n + i] = tmin(a[(size_t)j * n + i], a[(size_t)j * n + i + 1] + 1);
            }
            for (int j = 0; j < n; j++)
                for (int c = tmax(-r, -j); c <= tmin(r, n - 1 - j); c++)
                    for (int i = 0; i < n; i++) {
                        const float k = a[(size_t)(j + c) * n + i];
                        if (k <= r) o[(size_t)j * n + i] = tmin(o[(size_t)j * n + i], sqrtf(k * k + (float)(c * c)) * st);
                    }
        }
        for (float& x : o) {
            x = 1 - smooth(v[1], v[1] + tmax(v[2], .01f), x);
            if (v[0] > .5f) x = 1 - x;
        }
    }
    void nearRoads(int from, float R, Field& o) const {
        const float st = (float)step;
        struct Out { // where one leaves the tile
            int side;
            float at, half;
        };
        std::vector<Out> outs;
        for (size_t l = 0; lanes && l < lanes->size(); l++) {
            const Road& rd = *(*lanes)[l];
            if (rd.node != from) continue;
            FlowP f = flowOf(rd);
            const int skip = tmax(1, (int)(1.5f / f->step)), many = (int)f->s.size();
            for (int k = 0; k < many; k++) {
                if (k % skip && k + 1 < many) continue;
                float x = f->s[k].x, z = f->s[k].z;
                if (loop) x -= TILE * floorf(x / TILE), z -= TILE * floorf(z / TILE);
                mark(o, x, z, R, f->half);
            }
            for (int c = 0; c < 2; c++) {
                if (!(c ? rd.borderB : rd.borderA)) continue;
                const vec3 p = c ? rd.dots.back() : rd.dots.front();
                const float d[4] = { fabsf(p.x), fabsf(p.x - TILE), fabsf(p.z), fabsf(p.z - TILE) };
                int side = 0;
                for (int k = 1; k < 4; k++)
                    if (d[k] < d[side]) side = k;
                Out u = { side, side < 2 ? p.z : p.x, f->half };
                outs.push_back(u);
            }
        }
        if (loop) return;
        // The neighbor cannot see the roads here, only where they cross: right at the border nothing else counts
        for (int j = 0; j < n; j++)
            for (int i = 0; i < n; i++) {
                const float x = clampf((i - mg) * st, 0, TILE), z = clampf((j - mg) * st, 0, TILE), d[4] = { x, TILE - x, z, TILE - z }, w = smooth(0, 30, tmin(tmin(d[0], d[1]), tmin(d[2], d[3])));
                if (w >= 1) continue;
                float c = R;
                for (const Out& u : outs)
                    if (d[u.side] < 30) c = tmin(c, tmax(0.0f, fabsf((u.side < 2 ? z : x) - u.at) - u.half));
                float& k = o[(size_t)j * n + i];
                k = lerpf(c, k, w);
            }
    }
    void rain(const float* v, Field& o, float st) const {
        static const int DX[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, DZ[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
        static const float DL[8] = { 1, 1, 1, 1, .70711f, .70711f, .70711f, .70711f };
        size_t N = o.size();
        Field first = o, w(N, 0), mud(N, 0), w2(N), m2(N), out(N), steep(N), share(N * 8), dug(N);
        for (int it = 0; it < (int)v[0]; it++) {
            for (size_t i = 0; i < N; i++) w[i] = w[i] * .97f + .02f;
            for (int j = 1; j < n - 1; j++) // who gets what
                for (int i = 1; i < n - 1; i++) {
                    size_t p = (size_t)j * n + i;
                    float me = o[p] + w[p], sum = 0, top = 0, e[8];
                    for (int c = 0; c < 8; c++) {
                        size_t q = p + DZ[c] * n + DX[c];
                        e[c] = tmax(0.0f, (me - o[q] - w[q]) * DL[c]);
                        top = tmax(top, e[c]);
                        sum += e[c];
                    }
                    out[p] = tmin(w[p], top * .5f);
                    steep[p] = top / st;
                    for (int c = 0; c < 8; c++) share[p * 8 + c] = sum > 1e-9f ? e[c] / sum : 0;
                }
            for (int j = 1; j < n - 1; j++) // it goes there, and the mud goes with it
                for (int i = 1; i < n - 1; i++) {
                    size_t p = (size_t)j * n + i;
                    float a = w[p] - out[p], b = mud[p] * (w[p] > 1e-9f ? 1 - out[p] / w[p] : 1);
                    for (int c = 0; c < 8; c++) {
                        size_t q = p + DZ[c] * n + DX[c];
                        int back = c ^ (c < 4 ? 1 : 3);
                        float t = out[q] * share[q * 8 + back];
                        a += t;
                        if (t > 0) b += mud[q] * t / w[q];
                    }
                    w2[p] = a;
                    m2[p] = b;
                }
            w.swap(w2);
            mud.swap(m2);
            for (size_t i = 0; i < N; i++) dug[i] = o[i] - first[i];
            for (int j = 1; j < n - 1; j++)
                for (int i = 1; i < n - 1; i++) { // fast water digs, slow water drops what it has
                    size_t p = (size_t)j * n + i;
                    float can = v[1] * 14 * out[p] * tmin(steep[p], 2.0f), d = can - mud[p];
                    d = d > 0 ? tmin(d * .5f, steep[p] * st * .10f) : d * v[2];
                    // the banks give way a little, or single points would be left standing like needles
                    float bank = ((dug[p - 1] + dug[p + 1] + dug[p - n] + dug[p + n]) * .15f + (dug[p - n - 1] + dug[p - n + 1] + dug[p + n - 1] + dug[p + n + 1]) * .10f - dug[p]) * .30f;
                    o[p] += bank - d;
                    mud[p] += d;
                }
        }
        // teeth two or three points wide are left between gullies: soften what the rain changed, not the land
        for (size_t i = 0; i < N; i++) dug[i] = o[i] + mud[i] - first[i];
        for (int it = 0; it < RAIN_SOFT; it++) {
            m2 = dug;
            for (int j = 1; j < n - 1; j++)
                for (int i = 1; i < n - 1; i++) {
                    size_t p = (size_t)j * n + i;
                    dug[p] = m2[p] * .25f + (m2[p - 1] + m2[p + 1] + m2[p - n] + m2[p + n]) * .125f + (m2[p - n - 1] + m2[p - n + 1] + m2[p + n - 1] + m2[p + n + 1]) * .0625f;
                }
        }
        for (size_t i = 0; i < N; i++) o[i] = first[i] + dug[i] * v[3];
    }
};

// ---- roads that find their own way
#ifdef _MSC_VER
#pragma optimize("st", off) // small rather than fast
#pragma optimize("gs", on)
#endif
static bool roadStyle(const std::string& what, grow::Made& q) { // "grown:country road", or "mesh:" and a whole recipe
    size_t c = what.find(':');
    if (c == std::string::npos) return false;
    std::string n = what.substr(c + 1);
    if (const grow::Preset* p = grow::preset(n)) q = grow::madeOf(*p);
    else if (!grow::parse(n, q)) return false;
    return grow::isLaid(q);
}
static bool laysLine(const std::string& what) {
    grow::Made q;
    return roadStyle(what, q) && grow::isLine(q);
}
// Plans them: which places are joined, and by which way. What they do to the ground comes later, in layRoads.
static void growLanes(const Graph& g, u32 seed, bool endless, int tx, int tz, Eval& e, TileData& o) {
    const float wrap = endless ? 0 : TILE, B = 30; // so far in from the border a road runs straight
    std::vector<FlowP> flows;
    auto H = [&](float x, float z, float& y) {
        if (!endless) x -= TILE * floorf(x / TILE), z -= TILE * floorf(z / TILE);
        else if (x < B - .1f || z < B - .1f || x > TILE - B + .1f || z > TILE - B + .1f) return false;
        y = o.ground(x, z);
        return true;
    };
    std::vector<int> over[4]; // where something crosses each border already
    std::vector<int> ord;     // whoever looks at another road comes after it
    std::vector<char> queued(g.n.size(), 0);
    std::function<void(int)> queue = [&](int i) {
        if (queued[i]) return;
        queued[i] = 1;
        for (size_t j = 0; g.n[i].type == N_ROADS && j < g.n.size(); j++)
            if (g.n[j].type == N_ROADS && !queued[j] && g.uses(i, (int)j)) queue((int)j);
        ord.push_back(i);
    };
    for (size_t i = 0; i < g.n.size(); i++) // those laid by hand come first: the others join them
        if (g.n[i].type == N_LANE) queue((int)i);
    for (size_t i = 0; i < g.n.size(); i++) queue((int)i);
    for (size_t turn = 0; turn < 2 * g.n.size(); turn++) { // roads first, then the power lines: those keep off them
        const size_t gi = ord[turn % g.n.size()];
        for (size_t i = 0; turn == g.n.size() && i < flows.size(); i++) // no road stops a few steps before another
            for (int c = 0; c < 2; c++) {
                const Road& me = *o.lanes[i];
                if ((c ? me.borderB : me.borderA) || flows[i]->closed) continue;
                const vec3 p = c ? me.dots.back() : me.dots.front();
                vec3 to = p;
                float best = 11, y;
                bool joined = false;
                for (size_t j = 0; j < flows.size(); j++) {
                    float s = 0, of = 0, d = j == i ? 11 : flows[j]->nearest(p.x, p.z, wrap, 11, s, of);
                    joined = joined || d < flows[j]->half + 1;
                    if (d >= best) continue;
                    best = d;
                    auto k = flows[j]->at(s);
                    float dx = k.x - p.x, dz = k.z - p.z;
                    if (!endless) dx -= TILE * floorf(dx / TILE + .5f), dz -= TILE * floorf(dz / TILE + .5f);
                    to = V(p.x + dx, 1, p.z + dz);
                }
                if (joined || best >= 11 || !H(to.x, to.z, y)) continue;
                auto rd = std::make_shared<Road>(me);
                rd->dots.insert(c ? rd->dots.end() : rd->dots.begin(), to);
                flows[i] = flowOf(*rd);
                o.lanes[i] = rd;
            }
        const Node& nd = g.n[gi];
        grow::Made style;
        if (!isLane(nd.type) || nd.off || !roadStyle(nd.what, style)) continue;
        const bool wires = grow::isLine(style);
        if (wires != (turn >= g.n.size())) continue;
        if (nd.type == N_LANE) {
            const bool every = nd.v[5] > .5f;
            const int n_ = dotsOf(nd.type, nd.v);
            if (!wires) style.v[grow::RD_TRAFFIC] = tmin(1.0f, style.v[grow::RD_TRAFFIC] + nd.v[1]);
            auto rd = std::make_shared<Road>();
            rd->q = style, rd->node = (int)gi, rd->tx = tx, rd->tz = tz;
            bool in = false;
            for (int i = 0; i < n_; i++) {
                vec3 p = V(nd.v[DOTS_AT + i * 2], 1, nd.v[DOTS_AT + i * 2 + 1]);
                if (endless && !every) p.x -= tx * TILE, p.z -= tz * TILE;
                in = in || (p.x >= 0 && p.x <= TILE && p.z >= 0 && p.z <= TILE);
                if (endless) p.x = clampf(p.x, 0, TILE), p.z = clampf(p.z, 0, TILE); // a road stays on its tile
                if (rd->dots.empty() || len(p - rd->dots.back()) > .5f) rd->dots.push_back(p);
            }
            if ((endless && !in) || rd->dots.size() < 2) continue;
            const bool ring = nd.v[2] > .5f && rd->dots.size() > 2;
            if (ring) rd->dots.push_back(rd->dots.front());
            auto edge = [&](vec3 p) { return endless && !ring && (p.x <= 0 || p.z <= 0 || p.x >= TILE || p.z >= TILE); };
            rd->borderA = edge(rd->dots.front()), rd->borderB = edge(rd->dots.back());
            FlowP f = flowOf(*rd);
            if (f->len < 8) continue;
            o.lanes.push_back(rd);
            flows.push_back(f);
            continue;
        }
        if (!wires) style.v[grow::RD_TRAFFIC] = tmin(1.0f, style.v[grow::RD_TRAFFIC] + nd.v[5]);
        std::shared_ptr<Field> m = e.get((int)gi);
        const u32 ss = seed * 6151u + (u32)nd.v[4] * 3571u + 9173u;
        u32 r = hash2(endless ? tx : 0, endless ? tz : 0, ss) | 1;
        const int want = (int)(nd.v[0] + .5f);
        const float climb = style.v[grow::RD_CLIMB] / 100 * lerpf(1.3f, .3f, nd.v[3]);
        struct Stop {
            float x, z, bx, bz; // bx, bz: where on the border it leads out, if it does
            bool out, used;
        };
        std::vector<Stop> st;
        auto dist = [&](const Stop& a, const Stop& b) {
            float dx = b.x - a.x, dz = b.z - a.z;
            if (!endless) dx -= TILE * floorf(dx / TILE + .5f), dz -= TILE * floorf(dz / TILE + .5f);
            return sqrtf(dx * dx + dz * dz);
        };
        if (endless) // the ways out: both tiles look at the same border, and choose the same spot
            for (int s = 0; s < 4; s++) {
                bool ew = s < 2, high = s & 1;
                u32 q = hash2(tx + (ew && high), tz + (!ew && high), ss + (ew ? 11 : 29)) | 1;
                if (rnd01(q) >= nd.v[2]) continue;
                float best = 1e9f;
                int at = -1, edge = high ? GN : 0;
                for (int c = 0; c < 9; c++) {
                    int i = 36 + (int)(rnd01(q) * (GN - 72));
                    auto h = [&](int k) { return ew ? o.h[k * GW + edge] : o.h[edge * GW + k]; };
                    float bad = fabsf(h(i + 4) - h(i - 4)) + (h(i) < o.water + .8f ? 40 : 0) + c * .05f;
                    for (int w : over[s])
                        if (wires && abs(w - i) * GCELL < 20) bad += 100; // a road goes out there, and the neighbor knows that too
                    if (bad < best) best = bad, at = i;
                }
                over[s].push_back(at);
                float p = at * GCELL, in = high ? TILE - B : B, out = high ? TILE : 0;
                Stop k = { ew ? in : p, ew ? p : in, ew ? out : p, ew ? p : out, true, false };
                st.push_back(k);
            }
        struct Try {
            float score, x, z;
        };
        std::vector<Try> tr;
        for (int i = 0; i < 260; i++) {
            float x = endless ? lerpf(56, TILE - 56, rnd01(r)) : rnd01(r) * TILE, z = endless ? lerpf(56, TILE - 56, rnd01(r)) : rnd01(r) * TILE, luck = rnd01(r);
            int c = tmin(GN, (int)(x / GCELL)), d = tmin(GN, (int)(z / GCELL));
            float k = clampf((*m)[e.at(c, d)], 0, 1), y = o.ground(x, z);
            int c0 = tmax(2, tmin(GN - 2, c)), d0 = tmax(2, tmin(GN - 2, d));
            float rough = fabsf(o.h[d0 * GW + c0 + 2] - o.h[d0 * GW + c0 - 2]) + fabsf(o.h[(d0 + 2) * GW + c0] - o.h[(d0 - 2) * GW + c0]);
            if (k < .3f || y < o.water + .6f) continue;
            Try t = { k * (1 / (1 + rough * .35f)) + luck * .5f, x, z };
            tr.push_back(t);
        }
        std::stable_sort(tr.begin(), tr.end(), [](const Try& a, const Try& b) { return a.score > b.score; });
        const float apart = tmax(22.0f, TILE * sqrtf(tr.size() / 260.0f / (want + 1)) * .72f); // closer together where there is less room
        int have = 0;
        for (const Try& t : tr) {
            Stop k = { t.x, t.z, 0, 0, false, false };
            bool ok = have < want;
            for (const Stop& q : st) ok = ok && dist(k, q) > apart;
            for (size_t f = 0; wires && ok && f < flows.size(); f++) { // no pole on a road
                float s = 0, of = 0, reach = flows[f]->all + style.v[grow::LN_W] * .5f + 2;
                ok = grow::isLine(flows[f]->q) || !flowNear(*flows[f], t.x, t.z, reach, wrap) || flows[f]->nearest(t.x, t.z, wrap, reach, s, of) >= reach;
            }
            if (ok) st.push_back(k), have++;
        }
        if (st.size() < 2) continue;
        // join every place to its nearest, until all hang together; then a few more, so that there are ways round
        struct Link {
            float d;
            int a, b;
        };
        std::vector<Link> all, take;
        for (int a = 0; a < (int)st.size(); a++)
            for (int b = a + 1; b < (int)st.size(); b++) {
                Link l = { dist(st[a], st[b]), a, b };
                all.push_back(l);
            }
        std::stable_sort(all.begin(), all.end(), [](const Link& a, const Link& b) { return a.d < b.d; });
        std::vector<int> grp(st.size());
        for (size_t i = 0; i < grp.size(); i++) grp[i] = (int)i;
        for (const Link& l : all) {
            int ga = grp[l.a], gb = grp[l.b];
            if (ga != gb) {
                for (int& q : grp)
                    if (q == gb) q = ga;
                take.push_back(l);
            } else if (rnd01(r) < nd.v[1] * .5f && l.d < apart * 2.2f)
                take.push_back(l);
        }
        std::stable_sort(take.begin(), take.end(), [](const Link& a, const Link& b) { return a.d > b.d; });
        const float half = grow::roadHalf(style);
        auto near_ = [&](float x, float z, vec3& mid) { // is there a road already? mid: its middle there
            float best = 1e9f;
            for (const FlowP& f : flows) {
                float s = 0, of = 0, reach = f->half + half + 3;
                if (!flowNear(*f, x, z, reach, wrap)) continue;
                float d = f->nearest(x, z, wrap, reach, s, of);
                if (d >= reach || d >= best) continue;
                best = d;
                auto k = f->at(s);
                mid = V(x + k.dz * of, 1, z - k.dx * of);
                if (!f->closed && (s < .01f || s > f->len - .01f)) { // beyond its end: that is where to go on from, not next to it
                    float dx = k.x - x, dz = k.z - z;
                    if (!endless) dx -= TILE * floorf(dx / TILE + .5f), dz -= TILE * floorf(dz / TILE + .5f);
                    mid = V(x + dx, 1, z + dz);
                }
            }
            return best < 1e8f;
        };
        const size_t first = flows.size();
        auto put = [&](std::vector<vec3> dots, bool a, bool b) {
            for (int e = 0; e < 2; e++) { // where just two of them end at the same spot it is one road that bends, not a corner
                if (e ? b : a) continue;
                vec3 p = e ? dots.back() : dots.front();
                int hit = -1, ends = 0;
                bool far_ = false;
                for (size_t i = 0; i < flows.size(); i++)
                    for (int c = 0; c < 2 && grow::isLine(flows[i]->q) == wires; c++) {
                        const auto& q = c ? flows[i]->s.back() : flows[i]->s.front();
                        float dx = q.x - p.x, dz = q.z - p.z;
                        if (!endless) dx -= TILE * floorf(dx / TILE + .5f), dz -= TILE * floorf(dz / TILE + .5f);
                        float d = sqrtf(dx * dx + dz * dz);
                        if (d < 24) ends++;
                        if (d < 2.5f && i >= first && !(c ? flows[i]->borderB : flows[i]->borderA)) hit = (int)i, far_ = c != 0;
                    }
                if (hit < 0 || ends != 1) continue;
                std::vector<vec3> o1 = o.lanes[hit]->dots, d1 = dots;
                bool oa = o.lanes[hit]->borderA, ob = o.lanes[hit]->borderB;
                if (!far_) std::reverse(o1.begin(), o1.end()), std::swap(oa, ob);
                bool na = a, nb = b;
                if (e) std::reverse(d1.begin(), d1.end()), std::swap(na, nb);
                vec3 off = o1.back() - d1.front(), u = norm(o1.back() - o1[o1.size() - 2]), w = norm(d1[1] - d1[0]);
                if (dot(u, w) < -.5f) continue;
                off.y = 0;
                for (size_t i = 1; i < d1.size(); i++) o1.push_back(d1[i] + off);
                dots = o1;
                a = oa;
                b = nb;
                o.lanes.erase(o.lanes.begin() + hit);
                flows.erase(flows.begin() + hit);
                e = -1; // and the other end may meet one as well
            }
            auto rd = std::make_shared<Road>();
            rd->q = style;
            rd->node = (int)gi;
            if (!wires) rd->q.seed = style.seed + (u32)o.lanes.size() * 13;
            rd->tx = tx;
            rd->tz = tz;
            rd->dots = dots;
            rd->borderA = a;
            rd->borderB = b;
            FlowP f = flowOf(*rd);
            if (f->len < 8) return;
            o.lanes.push_back(rd);
            flows.push_back(f);
        };
        auto stub = [&](const Stop& s) { // from the border in
            std::vector<vec3> d;
            for (int i = 0; i < 3; i++) d.push_back(mix(V(s.bx, 1, s.bz), V(s.x, 1, s.z), i / 3.0f));
            return d;
        };
        if (wires) { // straight from place to place
            for (const Link& l : take) {
                const Stop &A = st[l.a], &Z = st[l.b];
                vec3 a = A.out ? V(A.bx, 0, A.bz) : V(A.x, 0, A.z), b = Z.out ? V(Z.bx, 0, Z.bz) : V(Z.x, 0, Z.z);
                if (!endless) b.x -= TILE * floorf((b.x - a.x) / TILE + .5f), b.z -= TILE * floorf((b.z - a.z) / TILE + .5f);
                put({ a, b }, A.out, Z.out);
            }
            continue;
        }
        for (const Link& l : take) {
            Stop &A = st[l.a], &Z = st[l.b];
            vec3 a = V(A.x, 0, A.z), b = V(Z.x, 0, Z.z), mid = a;
            if (!endless) b.x -= TILE * floorf((b.x - a.x) / TILE + .5f), b.z -= TILE * floorf((b.z - a.z) / TILE + .5f);
            std::vector<vec3> way;
            if (!findWay(a, b, climb, o.water, H, [&](float x, float z) {
                    vec3 q;
                    return near_(x, z, q);
                }, way)) continue;
            way.insert(way.begin(), a);
            way.push_back(b);
            grow::Flow f;
            grow::trace(way, f);
            if (f.s.size() < 2) continue;
            const int n = (int)f.s.size(), gap = tmax(1, (int)(16 / f.step));
            std::vector<char> on(n);
            for (int i = 0; i < n; i++) on[i] = near_(f.s[i].x, f.s[i].z, mid);
            for (int i = 0; i < n;) { // only what is not a road yet, from one to the next
                if (on[i]) {
                    i++;
                    continue;
                }
                int j = i;
                while (j + 1 < n && !on[j + 1]) j++;
                if ((j - i) * f.step > 14 || i == 0 || j == n - 1) {
                    std::vector<vec3> d;
                    bool ba = false, bb = false;
                    if (i > 0 && near_(f.s[i - 1].x, f.s[i - 1].z, mid)) d.push_back(mid);
                    else if (i == 0 && A.out && !A.used) d = stub(A), ba = A.used = true;
                    int last = (j - i) / gap;
                    for (int k = i > 0 ? 1 : 0; k <= last; k++)
                        if (k < last || j == n - 1) d.push_back(V(f.s[tmin(i + k * gap, j)].x, 1, f.s[tmin(i + k * gap, j)].z));
                    if (j < n - 1 && near_(f.s[j + 1].x, f.s[j + 1].z, mid)) d.push_back(mid);
                    else if (j == n - 1) {
                        d.push_back(V(f.s[j].x, 1, f.s[j].z));
                        if (Z.out && !Z.used) {
                            std::vector<vec3> q = stub(Z);
                            for (float ox = f.s[j].x - Z.x, oz = f.s[j].z - Z.z; !q.empty(); q.pop_back()) d.push_back(q.back() + V(ox, 0, oz));
                            bb = Z.used = true;
                        }
                    }
                    if (d.size() > 1) put(d, ba, bb);
                }
                i = j + 1;
            }
        }
        for (Stop& s : st) { // a way out that ended up on another road before it got there
            vec3 mid;
            if (!s.out || s.used) continue;
            std::vector<vec3> d = stub(s);
            d.push_back(near_(s.x, s.z, mid) ? mid : V(s.x, 1, s.z));
            put(d, true, false);
        }
        if (!first || flows.size() == first) continue;
        // a net of its own is joined to what was there before, where the two are closest
        bool joined = false;
        float best = 1e9f;
        vec3 from = V(0, 0, 0), to = from;
        for (size_t i = first; i < flows.size(); i++)
            for (size_t j = 0; j < first; j++) {
                const grow::Flow &a = *flows[i], &b = *flows[j];
                for (size_t p = 0; p < a.s.size(); p += 6)
                    for (size_t q = 0; q < b.s.size(); q += 6) {
                        float dx = b.s[q].x - a.s[p].x, dz = b.s[q].z - a.s[p].z, y;
                        if (!endless) dx -= TILE * floorf(dx / TILE + .5f), dz -= TILE * floorf(dz / TILE + .5f);
                        float d = sqrtf(dx * dx + dz * dz);
                        if (d < a.half + b.half + 6) joined = true;
                        if (d >= best || !H(a.s[p].x, a.s[p].z, y) || !H(a.s[p].x + dx, a.s[p].z + dz, y)) continue;
                        best = d;
                        from = V(a.s[p].x, 0, a.s[p].z);
                        to = from + V(dx, 0, dz);
                    }
            }
        std::vector<vec3> way;
        if (joined || best > TILE || !findWay(from, to, climb, o.water, H, std::function<bool(float, float)>(), way)) continue;
        way.insert(way.begin(), from);
        way.push_back(to);
        put(way, false, false);
    }
}

#include "layers.h"
#ifdef _MSC_VER
#pragma optimize("st", off) // small rather than fast, until the end of the file
#pragma optimize("gs", on)
#endif

// ---- a whole tile
struct Rounds { // what one time round hands to the next
    std::vector<std::shared_ptr<Field>> back, memo;
};
// once: this is not the last time round, so only what goes into the circle has to be known afterwards. False: nothing changed any more
static bool growOnce(const Graph& g, u32 seed, bool endless, int tx, int tz, TileData& o, const SkyIn& sky, Eval* small_, Eval& e, Rounds* turn, int round, bool once) {
    o.reset();
    int wi = g.find(N_WORLD);
    e.sky = sky;
    e.things = nullptr; // the last round's are gone
    if (turn) {
        e.back = turn->back;
        e.memo = turn->memo;
    }
    e.lanes = &o.lanes;
    static const Node plain = newNode(N_WORLD);
    const Node& w = wi < 0 ? plain : g.n[wi];
    Field flat((size_t)e.n * e.n, 0);
    std::shared_ptr<Field> hf = wi < 0 ? std::make_shared<Field>(flat) : e.get(wi);
    if (w.v[5] > .5f) {
        o.water = w.v[6];
        o.waterCol = V(w.v[7], w.v[8], w.v[9]);
        o.glow = w.v[10] > .5f;
        o.see = o.glow ? 0 : w.v[11];
        o.deepDark = w.v[12];
    }
    // the roof of a cave, and the walls: where the ground goes up into it
    int ri = -1;
    for (size_t i = 0; i < g.n.size() && ri < 0; i++)
        if (g.n[i].type == N_ROOF && !g.n[i].off) ri = (int)i;
    std::shared_ptr<Field> rf;
    const std::shared_ptr<Field> whole = hf; // before the roof cuts it off: the light falls on this one, or every wall would have a dark foot
    if (ri >= 0) {
        const Node& q = g.n[ri];
        rf = e.get(ri);
        const Field& R = *rf;
        const int n = e.n;
        Field M((size_t)n * n, 0), S;
        if (q.in[1] >= 0) M = *e.get(q.in[1]);
        for (float& x : M) x = clampf(x, 0, 1);
        auto cut = std::make_shared<Field>(*hf);
        for (size_t i = 0; i < cut->size(); i++) (*cut)[i] = tmin((*cut)[i], R[i] + 3 + (M[i] > 0 ? 500 * smooth(0, .5f, M[i]) : 0));
        hf = cut;
        S = M;
        for (int pass = 0; pass < 4; pass++) { // spread out, twice each way
            const Field T = S;
            const int st = pass & 1 ? n : 1;
            for (int z = 0; z < n; z++)
                for (int x = 0; x < n; x++) {
                    float a = 0;
                    const int at = pass & 1 ? z : x;
                    for (int k = -OPEN_FAR; k <= OPEN_FAR; k++) {
                        int c = at + k;
                        if (!endless && e.mg < OPEN_FAR * 2 + 1) c = Eval::mod(c - e.mg, GN) + e.mg;
                        a += T[(size_t)z * n + x + (tmax(0, tmin(n - 1, c)) - at) * st];
                    }
                    S[(size_t)z * n + x] = a / (2 * OPEN_FAR + 1);
                }
        }
        o.roof.resize(GW * GW);
        o.hole.resize(GW * GW);
        o.open.resize(GW * GW);
        o.roofGpu.resize(GW * GW);
        o.dark = q.v[9];
        o.lamp = q.v[10];
        o.mist = q.v[11];
        o.damp = q.v[12];
        o.rock = q.v[13];
        o.rough = q.v[14];
        o.veins = q.v[15];
        o.veinCol = V(q.v[16], q.v[17], q.v[18]);
        o.moss = q.v[19];
        o.veinGlow = q.v[20];
        const vec3 a = V(q.v[2], q.v[3], q.v[4]), b = V(q.v[5], q.v[6], q.v[7]);
        auto up = [&](int p) { return R[p] + q.v[8] * smooth(0, .5f, M[p]); };
        for (int z = 0; z < GW; z++)
            for (int x = 0; x < GW; x++) {
                const int k = z * GW + x, p = e.at(x, z);
                o.roof[k] = R[p];
                o.hole[k] = M[p];
                o.open[k] = clampf(S[p] * 1.7f, 0, 1);
                const vec3 nn = norm(V(up(p + 1) - up(p - 1), -2 * GCELL, up(p + n) - up(p - n)));
                const float s = smooth(.35f, .65f, e.layered(0, e.base.x[p], e.base.z[p], 40, 40, 4, .6f, 5151));
                GroundV v = { up(p), M[p], 0, packSn(nn.x, nn.z), packCol(mix(a, b, s)) };
                o.roofGpu[k] = v;
            }
    }
    const Field& H = *hf;
    o.h.resize(GW * GW);
    o.road.assign(GW * GW, 14);
    o.town.assign(GW * GW, 0);
    o.wood.assign(GW * GW, 0);
    o.gpu.resize(GW * GW);
    o.lo = 1e9f;
    o.hi = -1e9f;
    std::vector<vec3> col(GW * GW, V(w.v[2], w.v[3], w.v[4])), nor(GW * GW);
    for (int z = 0; z < GW; z++)
        for (int x = 0; x < GW; x++) {
            int k = z * GW + x, p = e.at(x, z);
            o.h[k] = H[p];
            o.lo = tmin(o.lo, H[p]);
            o.hi = tmax(o.hi, H[p]);
            const Field& W = *whole;
            nor[k] = norm(V(W[p - 1] - W[p + 1], 2 * GCELL, W[p - e.n] - W[p + e.n]));
        }
    // things, one patch of ground at a time: a patch belongs to one tile, so no two tiles ever argue over it
    std::vector<u8> taken(GN * GN, 0);
    struct Sprout {
        float x, z, size, yaw, shade, hue, y, room = 1e4f; // room: how far up the roof is
        u32 which;
        int k, p; // the corner it stands at, here and among the numbers
        vec3 n = V(0, 1, 0); // on a wall: which way that looks
    };
    struct Kinds {
        AssetP a[3];
        float thin;
    };
    std::shared_ptr<Field> layer; // the tops of the layers above, as soon as somebody asks
    auto tops = [&]() -> const Field* {
        if (!layer) layer = layerTops(g, e, H);
        return layer.get();
    };
    auto oneOf = [&](const Node& q, bool other, int variant) {
        const int in = q.in[other ? 4 : 3];
        return in >= 0 ? e.thing(in, variant) : assetFor(other ? q.into : q.what, &g.own, variant);
    };
    auto kindsOf = [&](const Node& q) {
        Kinds k = { { oneOf(q, false, 0), oneOf(q, false, 1), oneOf(q, false, 2) }, 1 };
        if (!k.a[0] || k.a[0]->pieces.empty()) k.a[0].reset();
        else {
            const int per = tmax(1, (int)(TILE / q.v[1] + .5f));
            k.thin = tmin(1.0f, 24000.0f / k.a[0]->pieces.size() / tmax(1.0f, per * per * q.v[0])); // too many to draw: fewer, but everywhere
        }
        return k;
    };
    // Does something grow in this patch? dx, dz: of a neighbor, as far as it can be seen from here
    auto sprout = [&](const Node& q, const Field& m, const Field* sizes, float thin, int dx, int dz, int cx, int cz, Sprout& t) {
        const float* v = q.v;
        const int per = tmax(1, (int)(TILE / v[1] + .5f));
        const float cell = TILE / per, steep = cosf(clampf(v[3], 0, 90) * PI / 180);
        const u32 ss = seed * 7919u + (u32)v[14] * 2657u + 31337u;
        int wx = endless ? (tx + dx) * per + cx : cx, wz = endless ? (tz + dz) * per + cz : cz;
        u32 r = hash2(wx, wz, ss) | 1;
        t.x = (cx + .12f + .76f * rnd01(r)) * cell;
        t.z = (cz + .12f + .76f * rnd01(r)) * cell;
        const float roll = rnd01(r), luck = rnd01(r);
        t.size = lerpf(v[6], v[7], luck);
        t.yaw = rnd01(r) * 2 * PI;
        t.shade = rnd01(r);
        t.hue = rnd01(r);
        t.which = rnd32(r);
        const int kx = tmin(GN, (int)(t.x / GCELL + .5f)), kz = tmin(GN, (int)(t.z / GCELL + .5f)), ex = kx + dx * GN, ez = kz + dz * GN;
        if (tmin(ex, ez) < 1 - e.mg || tmax(ex, ez) > GN + e.mg - 2) {
            if (dx || dz) return false;
        }
        t.k = kz * GW + kx;
        t.p = e.at(ex, ez);
        if (sizes) t.size = lerpf(v[6], v[7], clampf((*sizes)[t.p] * .8f + luck * .2f, 0, 1));
        float chance = v[0] * thin * m[t.p];
        if (v[2] > 0) chance *= lerpf(1, 2.4f * smooth(.46f, .62f, e.layered(0, (endless ? (tx + dx) * TILE : 0) + t.x, (endless ? (tz + dz) * TILE : 0) + t.z, 56, 56, 3, .6f, ss + 9)), v[2]);
        const Field* T = v[16] > 4.5f ? tops() : 0;
        if (v[16] > 4.5f && !T) return false;
        const Field& U = T ? *T : rf && v[16] > .5f && v[16] < 1.5f ? *rf : H; // how steep it is where it holds on
        const bool wall = v[16] > 3.5f && !T;
        if (!wall && (roll >= chance || norm(V(U[t.p - 1] - U[t.p + 1], 2 * GCELL, U[t.p - e.n] - U[t.p + e.n])).y < steep)) return false;
        const float gx = clampf(t.x / GCELL, 0, GN - .001f), gz = clampf(t.z / GCELL, 0, GN - .001f);
        float fx = gx - (int)gx, fz = gz - (int)gz; // the way TileData::ground does it
        const float* c = &H[e.at((int)gx + dx * GN, (int)gz + dz * GN)];
        t.y = fx + fz <= 1 ? c[0] + (c[1] - c[0]) * fx + (c[e.n] - c[0]) * fz : c[e.n + 1] + (c[e.n] - c[e.n + 1]) * (1 - fx) + (c[1] - c[e.n + 1]) * (1 - fz);
        const bool one = fx + fz <= 1;
        if (T) {
            const float* k = &(*T)[e.at((int)gx + dx * GN, (int)gz + dz * GN)];
            if (tmin(tmin(k[0], k[1]), tmin(k[e.n], k[e.n + 1])) < NO_LAYER * .5f) return false; // too close to its edge
            const float y = lerpf(lerpf(k[0], k[1], fx), lerpf(k[e.n], k[e.n + 1], fx), fz);
            if (y < t.y) return false; // it is under the ground there
            t.y = y;
            t.n = norm(V(k[0] - k[1], GCELL, k[0] - k[e.n]));
            return !rf || y + 1.2f < (*rf)[t.p];
        }
        if (wall || rf) t.n = norm(V(one ? c[0] - c[1] : c[e.n] - c[e.n + 1], GCELL, one ? c[0] - c[e.n] : c[1] - c[e.n + 1])); // the triangle it is on
        if (rf && v[16] < .5f && v[9] > .5f && t.n.y < steep - .04f) return false; // the corner next to it may be level, but this is a wall
        if (wall) { // a wall is higher than it is wide from above, so more grow in a patch of it
            if (t.n.y > (v[9] > .5f ? .74f : .55f) || roll >= chance * tmin(3.5f, 1 / tmax(.1f, t.n.y))) return false;
            // toward the middle of that triangle: past its edge the wall bends away, and things would stand in the air or stick in the rock
            const float at = one ? 1 / 3.0f : 2 / 3.0f, ux = lerpf(fx, at, .6f), uz = lerpf(fz, at, .6f);
            fx = ux, fz = uz;
            t.x = ((int)gx + ux) * GCELL, t.z = ((int)gz + uz) * GCELL;
            t.y = one ? c[0] + (c[1] - c[0]) * ux + (c[e.n] - c[0]) * uz : c[e.n + 1] + (c[e.n] - c[e.n + 1]) * (1 - ux) + (c[1] - c[e.n + 1]) * (1 - uz);
        }
        if (rf) {
            const float* r1 = &(*rf)[e.at((int)gx + dx * GN, (int)gz + dz * GN)];
            const float top = lerpf(lerpf(r1[0], r1[1], fx), lerpf(r1[e.n], r1[e.n + 1], fx), fz);
            const std::shared_ptr<Field> mk = g.n[ri].in[1] >= 0 ? e.get(g.n[ri].in[1]) : std::shared_ptr<Field>();
            const bool sky_ = mk && (*mk)[t.p] > .1f;
            t.room = sky_ && (*mk)[t.p] > .45f ? 1e4f : top - t.y;
            if (t.room < (wall ? 1.7f : 1.2f)) return false; // solid rock
            if (v[16] > .5f && v[16] < 2.5f) {
                if (sky_) return false;
                if (v[16] < 1.5f) t.y = top;
            }
        } else if (v[16] > .5f && v[16] < 2.5f) return false;
        if (v[16] > 2.5f && !wall) { // on the water, where it is deep enough
            if (o.water <= NO_WATER * .5f || t.y > o.water - .25f) return false;
            t.room -= o.water - t.y;
            t.y = o.water;
            return t.room > .5f;
        }
        if (v[4] > 1.5f) return t.y < o.water - .3f && (v[16] < .5f || o.water > NO_WATER * .5f);
        return !(v[4] > .5f && t.y < o.water + .15f);
    };
    std::vector<char> state(g.n.size(), 0); // 1: at it, 2: done
    std::vector<Eval::Places> stand(g.n.size());
    std::vector<std::pair<vec3, float>> arts; // where something is painted on a wall, and how large
    auto paints = [&](const Kinds& k) {
        grow::Made q;
        return k.a[0] && grow::parse(lib().m[k.a[0]->pieces[0].mesh].name, q) && q.kind == grow::K_NOOK && (int)q.v[grow::NO_WHAT] == grow::NK_HANDS;
    };
    std::function<void(int)> place = [&](int i) {
        const Node& q = g.n[i];
        if (state[i] || q.type != N_SCATTER || q.off) return;
        state[i] = 1;
        const Kinds kd = kindsOf(q);
        const AssetP* kinds = kd.a;
        if (!kinds[0]) return;
        const float* v = q.v;
        std::shared_ptr<Field> m = e.get(i), sizes, turns;
        if (q.in[1] >= 0) sizes = e.get(q.in[1]);
        if (q.in[2] >= 0 && (!q.into.empty() || q.in[4] >= 0)) turns = e.get(q.in[2]);
        const bool hangs_ = o.hang; // all of it, from a city that does
        AssetP other[5][3]; // from the one to the other in five steps
        bool tried[5][3] = {};
        const int per = tmax(1, (int)(TILE / v[1] + .5f));
        const float away = v[5];
        const int holds = (int)v[16];
        const bool isArt = holds == ON_WALL && paints(kd);
        float tall[3] = { 0, 0, 0 }; // how high each of them is, where there is a roof to hit
        bool down[3] = { false, false, false }; // made hanging already: a lamp, a stalactite. Anything else is turned over
        float back[3] = { 0, 0, 0 };            // how far each reaches behind its middle: on a wall that is where it touches
        for (int k = 0; k < 3 && (rf || holds == ON_WALL); k++) {
            if (!kinds[k]) continue;
            grow::Made how;
            down[k] = kinds[k]->pieces.size() == 1 && grow::parse(lib().m[kinds[k]->pieces[0].mesh].name, how) && grow::hangs(how);
            for (const Piece& p : kinds[k]->pieces) {
                const grow::Verts mv = grow::vertsOf(p.mesh);
                float top = 0;
                float rear = 0;
                for (u32 j = 0; j < mv.n; j++) top = tmax(top, mv.p[j].p[1]), rear = tmin(rear, mv.p[j].p[2]);
                tall[k] = tmax(tall[k], p.p.y + top * p.s.y);
                back[k] = tmin(back[k], p.p.z + rear * p.s.z);
            }
        }
        for (int cz = 0; cz < per; cz++)
            for (int cx = 0; cx < per && o.parts.size() < 90000; cx++) {
                Sprout t;
                if (!sprout(q, *m, sizes.get(), kd.thin, 0, 0, cx, cz, t)) continue;
                const u32 which = t.which;
                const float x = t.x, z = t.z, high = rf || holds == ON_WALL ? tall[kinds[which % 3] ? which % 3 : 0] : 0;
                if (high > 0 && holds != ON_BOTH && !(holds == ON_WALL && v[9] > .5f) && high * t.size > t.room * .92f) { // it has to fit in
                    t.size = t.room * .92f / high;
                    if (t.size < v[6] * .45f) continue;
                }
                const float size = t.size;
                const int c0 = tmin(GN - 1, (int)(x / GCELL)), c1 = tmin(GN - 1, (int)(z / GCELL)), rad = (int)(away * size / GCELL + .5f);
                if (away > 0) {
                    if (taken[c1 * GN + c0]) continue;
                    for (int b = tmax(0, c1 - rad); b <= tmin(GN - 1, c1 + rad); b++)
                        for (int a = tmax(0, c0 - rad); a <= tmin(GN - 1, c0 + rad); a++)
                            if ((a - c0) * (a - c0) + (b - c1) * (b - c1) <= rad * rad + 1) taken[b * GN + a] = 1;
                }
                const float hold = (holds == ON_ROOF) != hangs_ ? -1.0f : 1.0f;
                float lift = v[15] > 0 ? v[15] * (.25f + .75f * (hash2((int)(which & 0xffff), 5, 77) % 1000) / 1000.0f) : 0; // each at a height of its own
                if (lift > 0 && v[4] > 1.5f) lift = tmin(lift, tmax(0.0f, o.water - t.y - 1.5f * size)); // it stays in the water
                if (lift > 0) lift = tmin(lift, t.room * .8f);
                Xf at = turnXf(V(x, t.y + (lift - (holds == ON_WATER ? 0 : v[8] * size)) * hold, z), t.yaw, 0, 0);
                if (holds == ON_WALL) { // flat against it, or with "leans" standing straight out of it
                    const int w = kinds[which % 3] ? which % 3 : 0;
                    const float k = clampf(v[9], 0, 1), turn = k > .5f ? t.yaw : (t.yaw - PI) * .05f;
                    const vec3 n = t.n, wu = norm(V(0, 1, 0) - n * n.y), y0 = norm(mix(wu, n, k)), z1 = mix(n, -wu, k), z0 = norm(z1 - y0 * dot(z1, y0)), x0 = cross(y0, z0);
                    if (k <= .5f && high * size > 1.5f) { // as high as it is, there has to be wall behind it
                        const vec3 b = V(x, t.y, z) + y0 * (high * size * .85f) - n * 1.5f;
                        if (n.y > .42f || H[e.at(tmax(0, tmin(GN, (int)(b.x / GCELL + .5f))), tmax(0, tmin(GN, (int)(b.z / GCELL + .5f))))] < b.y) continue;
                    }
                    if (k > .5f) at.y = y0, at.x = x0 * cosf(turn) + z0 * sinf(turn), at.z = z0 * cosf(turn) - x0 * sinf(turn);
                    else at.z = z0, at.x = x0 * cosf(turn) + y0 * sinf(turn), at.y = y0 * cosf(turn) - x0 * sinf(turn);
                    at.t = V(x, t.y, z) - n * (size * (v[8] + back[w] * (1 - k))) - at.y * (down[w] ? high * size : 0);
                } else if (holds == ON_ROOF && down[kinds[which % 3] ? which % 3 : 0]) at.t.y -= high * size;
                else if (holds == ON_ROOF) at.x = -at.x, at.y = -at.y;
                else if (v[9] > 0 && holds != ON_WATER) {
                    vec3 up = norm(mix(V(0, 1, 0), holds == ON_LAYER || (rf && holds == ON_GROUND) ? t.n : nor[t.k], v[9])), f = norm(cross(up, at.x));
                    at.z = f * -1.0f;
                    if (dot(at.z, turnXf(V(0, 0, 0), t.yaw, 0, 0).z) < 0) at.z = -at.z;
                    at.y = up;
                    at.x = norm(cross(at.y, at.z));
                }
                if (hangs_) at.y = -at.y, at.z = -at.z;
                const float dk = 1 + (t.shade - .5f) * .7f * v[13], h2 = (t.hue - .5f) * .35f * v[13];
                const vec3 tint = V(v[10] * dk * (1 + h2), v[11] * dk, v[12] * dk * (1 - h2));
                AssetP a = kinds[which % 3] ? kinds[which % 3] : kinds[0];
                if ((holds == ON_WALL || (!arts.empty() && holds == ON_GROUND)) && !a->pieces.empty()) { // nothing grows over a painting
                    const vec3 c = at.t + at.y * (high * size * .5f);
                    const float r = tmin(lib().m[a->pieces[0].mesh].reach * size, 2.5f) * .7f;
                    bool hides = false;
                    for (auto& k : arts) hides = hides || len(k.first - c) < k.second + r;
                    if (hides) continue;
                    if (isArt) arts.push_back(std::make_pair(c, r));
                }
                if (turns) {
                    const float share = clampf((*turns)[t.p], 0, 1), luck = hash2((int)(which & 0xffff), 9, 78) % 1000 / 1000.0f;
                    const int w = which % 3, st = tmax(0, tmin(4, (int)floorf(share * 4 + .5f + (share > .02f && share < .98f ? luck - .5f : 0))));
                    if (st && !tried[st][w]) {
                        tried[st][w] = true;
                        AssetP b = oneOf(q, true, w);
                        other[st][w] = st == 4 ? b : between(a, b, st / 4.0f);
                    }
                    if (st && other[st][w]) a = other[st][w];
                    else if (st && luck < share) // nothing in between: the one or the other
                        if (AssetP b = oneOf(q, true, w)) a = b;
                }
                if (a->pieces.empty()) continue;
                const size_t first = o.parts.size();
                stamp(*a, at, size, tint, (float)(which % 997), o);
                if (holds == ON_BOTH && high > 0) { // drawn out until it reaches the roof
                    const float f = (t.room + v[8] * size + 1) / (high * size);
                    for (size_t k = first; k < o.parts.size(); k++) {
                        Part& p = o.parts[k];
                        p.p.y = at.t.y + (p.p.y - at.t.y) * f;
                        p.s.y *= f;
                        p.bound *= tmax(1.0f, f);
                    }
                }
                stand[i].push_back(std::make_pair(x, z));
                if (!q.what.compare(0, 6, "object") && a->pieces.size() > 6) o.nBuild++;
                else if ((lib().m[a->pieces[0].mesh].grown && lib().m[a->pieces[0].mesh].name.find("grow:tree") == 0) || q.what.find("tree") != std::string::npos || q.what.find("pine") != std::string::npos || q.what.find("palm") != std::string::npos || q.what.find("wood") != std::string::npos || q.what.find("birch") != std::string::npos) o.nTree++;
            }
        state[i] = 2;
    };
    const bool all = once && endless; // what comes back has to be the same numbers next door, all the way in: count whatever could grow
    auto spotOf = [&](const Node& q, vec3& p) { // where a Put here is, from the corner of this tile. False: on another one
        p = V(q.v[0], 0, q.v[1]);
        if (endless && q.v[5] < .5f) p.x -= tx * TILE, p.z -= tz * TILE;
        else p.x -= floorf(p.x / TILE) * TILE, p.z -= floorf(p.z / TILE) * TILE;
        return p.x >= 0 && p.z >= 0 && p.x < TILE && p.z < TILE;
    };
    e.things = [&](int i, float R, Eval::Places& p) {
        if (g.n[i].type == N_PLACE) {
            vec3 a;
            const bool here = spotOf(g.n[i], a), every = endless && g.n[i].v[5] > .5f;
            for (int k = every ? 0 : 4; k < (every ? 9 : 5); k++)
                if (!g.n[i].off && (here || endless) && fabsf(a.x) < 1e5f && fabsf(a.z) < 1e5f) p.push_back(std::make_pair(a.x + (k % 3 - 1) * TILE, a.z + (k / 3 - 1) * TILE));
            return;
        }
        if (!all) place(i);
        if (all ? g.n[i].off || g.n[i].type != N_SCATTER || !kindsOf(g.n[i]).a[0] : state[i] != 2) return;
        if (!endless) {
            p = stand[i];
            return;
        }
        // Close to a border both sides have to see the same things: there it is whatever could grow, even where something else was first
        const Node& q = g.n[i];
        const Kinds kd = kindsOf(q);
        std::shared_ptr<Field> m = e.get(i);
        const int per = tmax(1, (int)(TILE / q.v[1] + .5f));
        const float cell = TILE / per, M = tmin((e.mg - 2) * GCELL, TILE);
        auto inner = [&](float x, float z) { return !all && tmin(tmin(x, TILE - x), tmin(z, TILE - z)) > R; };
        for (auto& k : stand[i])
            if (inner(k.first, k.second)) p.push_back(k);
        for (int dz = -1; dz <= 1; dz++)
            for (int dx = -1; dx <= 1; dx++) {
                auto from = [&](int d) { return d < 0 ? tmax(0, (int)((TILE - M) / cell) - 1) : 0; }; // the patches of that tile that lie close enough
                auto to = [&](int d) { return d > 0 ? tmin(per - 1, (int)(M / cell) + 1) : per - 1; };
                for (int cz = from(dz); cz <= to(dz); cz++)
                    for (int cx = from(dx); cx <= to(dx); cx++) {
                        Sprout t;
                        if (!all && !dx && !dz && tmin(tmin(cx, per - 1 - cx), tmin(cz, per - 1 - cz)) * cell > R) continue;
                        if (!sprout(q, *m, 0, kd.thin, dx, dz, cx, cz, t)) continue;
                        if (!dx && !dz && inner(t.x, t.z)) continue;
                        p.push_back(std::make_pair(t.x + dx * TILE, t.z + dz * TILE));
                    }
            }
    };
    // whole cities, and the things that have a place of their own: everything else keeps away from them
    std::vector<float> covered(GW * GW, 1); // how much of the ground is painted, and not hangtown's grass and streets
    std::vector<TileP> whose(GW * GW);
    for (size_t i = 0; i < g.n.size(); i++)
        if (g.n[i].type == N_CITY && !g.n[i].off) putCity(g.n[i], g.n[i].in[0] >= 0 ? e.get(g.n[i].in[0]).get() : 0, e, endless, tx, tz, o, w.v[5] > .5f, taken, col, covered, whose);
    for (size_t i = 0; i < g.n.size(); i++) {
        const Node& q = g.n[i];
        vec3 p;
        if (q.type != N_PLACE || q.off || !spotOf(q, p)) continue;
        const AssetP a = q.in[0] >= 0 ? e.thing(q.in[0]) : assetFor(q.what, &g.own, 0);
        if (!a || a->pieces.empty()) continue;
        const int R = (int)(q.v[8] / GCELL + .5f), cx = (int)(p.x / GCELL), cz = (int)(p.z / GCELL), k = (int)(p.z / GCELL + .5f) * GW + (int)(p.x / GCELL + .5f);
        for (int z = tmax(0, cz - R); z <= tmin(GN - 1, cz + R) && q.v[8] > 0; z++)
            for (int x = tmax(0, cx - R); x <= tmin(GN - 1, cx + R); x++)
                if ((x - cx) * (x - cx) + (z - cz) * (z - cz) <= R * R + 1) taken[z * GN + x] = 1;
        p.y = o.ground(p.x, p.z);
        vec3 up = nor[k];
        if ((int)q.v[6] == 1 && tops())
            if (const float y = (*tops())[e.at(k % GW, k / GW)]; y > NO_LAYER * .5f) p.y = tmax(p.y, y), up = V(0, 1, 0);
        if ((int)q.v[6] == 2 && o.water > NO_WATER * .5f) p.y = tmax(p.y, o.water), up = V(0, 1, 0);
        if ((int)q.v[6] == 3) p.y = 0, up = V(0, 1, 0);
        p.y += q.v[4] * (o.hang ? -1 : 1);
        Xf at = turnXf(p, q.v[2] * PI / 180 + (q.in[1] >= 0 ? e.mid(q.in[1]) * 2 * PI : 0), 0, 0);
        if (q.v[7] > 0) {
            at.y = norm(mix(V(0, 1, 0), up, q.v[7]));
            at.z = norm(at.z - at.y * dot(at.z, at.y));
            at.x = cross(at.y, at.z);
        }
        if (o.hang) at.y = -at.y, at.z = -at.z;
        stamp(*a, at, q.v[3] * (q.in[2] >= 0 ? tmax(.001f, e.mid(q.in[2])) : 1), V(q.v[9], q.v[10], q.v[11]), 0, o);
        if (!q.what.compare(0, 6, "object")) o.nBuild++;
    }
    if (!once || e.onRoads()) growLanes(g, seed, endless, tx, tz, e, o);
    if (once) {
        const int n = e.n;
        bool news = false;
        std::vector<std::shared_ptr<Field>> next = turn->back;
        for (size_t i = 0; i < g.n.size(); i++) {
            if (!e.turns((int)i) || round > (int)g.n[i].v[0]) continue;
            const Field& f = *e.get(g.n[i].in[1]);
            const Field* was = turn->back[i].get();
            auto to = std::make_shared<Field>(f.size());
            const float keep = was ? g.n[i].v[3] : 0;
            for (int z = 0; z < n; z++)
                for (int x = 0; x < n; x++) {
                    const size_t p = (size_t)z * n + x, q = endless ? p : (size_t)e.at(Eval::mod(x - e.mg, GN), Eval::mod(z - e.mg, GN)); // the margin of a loop is its other side
                    (*to)[p] = keep > 0 ? lerpf(f[q], (*was)[p], keep) : f[q];
                }
            news = news || !was || *was != *to;
            next[i] = to;
        }
        turn->back = next;
        turn->memo.assign(g.n.size(), std::shared_ptr<Field>());
        for (size_t i = 0; i < g.n.size(); i++) {
            std::vector<char> seen(g.n.size(), 0);
            if (e.still((int)i, seen)) turn->memo[i] = e.memo[i];
        }
        return news;
    }
    std::vector<int> coats;
    for (size_t i = 0; i < g.n.size(); i++)
        if (g.n[i].type == N_PAINT && !g.n[i].off) coats.push_back((int)i);
    std::stable_sort(coats.begin(), coats.end(), [&](int a, int b) { return g.n[a].v[8] < g.n[b].v[8]; });
    for (int c : coats) {
        const Node& q = g.n[c];
        std::shared_ptr<Field> m = e.get(c), t = q.in[1] >= 0 ? e.get(q.in[1]) : std::shared_ptr<Field>();
        vec3 a = V(q.v[0], q.v[1], q.v[2]), b = V(q.v[3], q.v[4], q.v[5]);
        for (int z = 0; z < GW; z++)
            for (int x = 0; x < GW; x++) {
                int k = z * GW + x, p = e.at(x, z);
                double X = e.base.x[p], Z = e.base.z[p];
                float n1 = q.v[7] > 0 || !t ? e.layered(0, X, Z, 32, 32, 3, .6f, 4243) : .5f, s = t ? clampf((*t)[p], 0, 1) : clampf((n1 - .5f) * 2.4f + .5f, 0, 1), cover = (*m)[p];
                cover = lerpf(cover, smooth(.3f, .7f, cover + (n1 - .5f) * 1.2f), q.v[7]) * q.v[6];
                cover = clampf(cover, 0, 1);
                const float sum = cover + (1 - cover) * covered[k];
                if (cover <= 0) continue;
                col[k] = mix(col[k], mix(a, b, s), covered[k] >= 1 ? cover : cover / sum);
                covered[k] = sum;
                whose[k].reset();
            }
    }
    for (int k = 0; k < GW * GW; k++) {
        const float up = o.hang ? -1.0f : 1.0f;
        GroundV v = { o.h[k], o.road[k], packUn(o.town[k], o.wood[k]), packSn(nor[k].x * up, nor[k].z * up), packCol(col[k], covered[k]) };
        if (whose[k]) v = whose[k]->gpu[k];
        o.gpu[k] = v;
    }
    for (size_t i = 0; i < g.n.size(); i++)
        if (g.n[i].type == N_SLAB && !g.n[i].off) growLayer(e, g.n[i], H, endless, tx, tz, o);
    for (size_t i = 0; i < g.n.size(); i++) // paintings first: the rest keeps away from them
        if (g.n[i].type == N_SCATTER && !g.n[i].off && (int)g.n[i].v[16] == ON_WALL && paints(kindsOf(g.n[i]))) place((int)i);
    for (size_t i = 0; i < g.n.size(); i++) place((int)i);
    for (size_t i = 0; i < g.n.size(); i++) {
        const Node& q = g.n[i];
        if (q.type != N_WEATHER || q.off || q.v[1] <= 0) continue;
        std::shared_ptr<Field> m = e.get((int)i);
        AirMask a;
        a.kind = (int)q.v[0];
        const int N = AirMask::N, each = GN / (N - 1);
        a.f.resize(N * N);
        for (int z = 0; z < N; z++)
            for (int x = 0; x < N; x++) a.f[z * N + x] = (*m)[e.at(x * each, z * each)] * q.v[1];
        o.air.push_back(a);
    }
    for (size_t i = 0; i < g.n.size(); i++) {
        const Node& q = g.n[i];
        if (q.type != N_LIFE || q.off || q.v[1] < .5f) continue;
        std::shared_ptr<Field> m = e.get((int)i);
        Life a;
        a.kind = tmax(0, tmin((int)q.v[0], LI_N - 1));
        a.many = q.v[1];
        a.size = q.v[2];
        a.high = q.v[3];
        a.speed = q.v[4];
        a.c = V(q.v[5], q.v[6], q.v[7]);
        a.seed = (int)hash2((int)q.v[8] + (int)i * 1000, endless ? tx * 7919 + tz : 0, seed + 55) & 0xfffff;
        const int N = AirMask::N, each = GN / (N - 1);
        a.f.resize(N * N);
        for (int z = 0; z < N; z++)
            for (int x = 0; x < N; x++) a.f[z * N + x] = (*m)[e.at(x * each, z * each)];
        o.life.push_back(a);
    }
    if (small_)
        for (size_t i = 0; i < g.n.size(); i++) {
            std::shared_ptr<Field> f = e.get((int)i);
            Eval& s = *small_;
            auto to = std::make_shared<Field>((size_t)s.n * s.n);
            for (int z = 0; z < s.n; z++)
                for (int x = 0; x < s.n; x++) {
                    const int a = tmax(0, tmin(e.n - 1, (int)((x - s.mg) * s.step / e.step + e.mg + .5))), b = tmax(0, tmin(e.n - 1, (int)((z - s.mg) * s.step / e.step + e.mg + .5)));
                    (*to)[(size_t)z * s.n + x] = (*f)[(size_t)b * e.n + a];
                }
            s.memo[i] = to;
        }
    return true;
}
static void growGraph(const Graph& g, u32 seed, bool endless, int tx, int tz, TileData& o, const SkyIn& sky = SkyIn(), Eval* small_ = 0) { // small_: gets every node's numbers too, for the pictures
    Eval e(g, seed, !endless, tx, tz, GN);
    if (!e.rounds_) {
        growOnce(g, seed, endless, tx, tz, o, sky, small_, e, 0, 0, false);
        return;
    }
    Rounds turn;
    turn.back.resize(g.n.size());
    turn.memo.resize(g.n.size());
    for (int r = 1; r <= e.rounds_; r++)
        if (!growOnce(g, seed, endless, tx, tz, o, sky, 0, e, &turn, r, true)) break;
    growOnce(g, seed, endless, tx, tz, o, sky, small_, e, &turn, 0, false);
}
// Small pictures of what every node puts out, SK x SK each.
static const int SK = 64;
static void sketchGraph(const Graph& g, u32 seed, bool endless, int tx, int tz, std::vector<u8>& out, std::vector<vec3>& range, const SkyIn& sky = SkyIn()) {
    out.assign(g.n.size() * SK * SK * 4, 255);
    range.assign(g.n.size(), V(0, 0, 0));
    Eval e(g, seed, !endless, tx, tz, SK);
    e.sky = sky;
    if (g.linked()) { // only the whole tile knows where everything ended up
        TileData all;
        growGraph(g, seed, endless, tx, tz, all, sky, &e);
    }
    for (size_t i = 0; i < g.n.size(); i++) {
        const Node& q = g.n[i];
        std::shared_ptr<Field> f = e.get((int)i), t;
        if (q.type == N_PAINT && q.in[1] >= 0) t = e.get(q.in[1]);
        float lo = 1e9f, hi = -1e9f;
        for (int z = 0; z < SK; z++)
            for (int x = 0; x < SK; x++) {
                float a = (*f)[e.at(x, z)];
                lo = tmin(lo, a);
                hi = tmax(hi, a);
            }
        range[i] = V(lo, hi, 0);
        if (hi - lo < 1e-5f) hi = lo + 1;
        for (int z = 0; z < SK; z++)
            for (int x = 0; x < SK; x++) {
                int p = e.at(x, z);
                float a = ((*f)[p] - lo) / (hi - lo);
                vec3 c = V(1, 1, 1) * (.10f + .85f * a);
                if (NODES[q.type].fam == F_OUT) a = (*f)[p];
                if (q.type == N_WORLD) {
                    float l = clampf(.62f + ((*f)[p + 1] - (*f)[p - 1] + (*f)[p + e.n] - (*f)[p - e.n]) / (4 * (float)e.step) * -1.1f, .12f, 1);
                    c = q.v[5] > .5f && a < q.v[6] ? V(q.v[7], q.v[8], q.v[9]) : V(q.v[2], q.v[3], q.v[4]) * (l * 1.7f);
                } else if (q.type == N_PAINT) c = mix(V(.80f, .84f, .83f), mix(V(q.v[0], q.v[1], q.v[2]), V(q.v[3], q.v[4], q.v[5]), t ? clampf((*t)[p], 0, 1) : .3f + .4f * e.layered(0, e.base.x[p], e.base.z[p], 32, 32, 2, .6f, 4243)), clampf(a * q.v[6], 0, 1));
                else if (q.type == N_ROADS) { // where they lead, with a bend of road over it
                    float bend = 32 + 11 * sinf(z * .13f), way = tmin(fabsf(x - bend), fabsf(z - 20 - .3f * x) + (x < bend ? 0 : 40));
                    c = mix(V(.80f, .84f, .83f), V(.62f, .72f, .52f), clampf(a, 0, 1));
                    if (way < 3.2f) c = way < .6f ? V(.95f, .93f, .86f) : V(.36f, .36f, .38f);
                } else if (q.type == N_LANE || q.type == N_PLACE) c = V(.62f, .72f, .52f);
                else if (q.type == N_SLAB) c = mix(V(.80f, .84f, .83f), mix(V(q.v[7], q.v[8], q.v[9]), V(q.v[10], q.v[11], q.v[12]), (x ^ z) & 8 ? .7f : .3f), a > .5f ? 1.0f : 0.0f);
                else if (q.type == N_SKYCOLOR) c = mix(V(q.v[1], q.v[2], q.v[3]), V(q.v[4], q.v[5], q.v[6]), x / (SK - 1.0f));
                else if (q.type == N_ORB) {
                    const float dx = (x - 31.5f) / 20, dz = (z - 31.5f) / 20, r = sqrtf(dx * dx + dz * dz);
                    c = r < 1 ? mix(V(q.v[13], q.v[14], q.v[15]), V(q.v[16], q.v[17], q.v[18]), .5f + .5f * sinf(dz * 8)) * (q.v[0] < .5f ? 1.0f : clampf(1.1f - .4f * (dx + dz + 1), .15f, 1)) : V(.06f, .08f, .14f);
                } else if (NODES[q.type].fam == F_LOOK) c = mix(V(.30f, .48f, .72f), V(.86f, .84f, .78f), z / (SK - 1.0f));
                else if (q.type == N_ROOF) c = mix(V(q.v[5], q.v[6], q.v[7]), V(q.v[2], q.v[3], q.v[4]) * 1.3f, clampf(((*f)[p] - lo) / (hi - lo), 0, 1));
                else if (q.type == N_LIFE) c = mix(V(.55f, .70f, .76f), V(.10f, .30f, .42f), clampf(a, 0, 1));
                else if (q.type == N_WEATHER) c = mix(V(.55f, .72f, .88f), V(.36f, .40f, .47f), clampf(a * q.v[1], 0, 1));
                else if (q.type == N_SCATTER) c = mix(V(.80f, .84f, .83f), V(.20f, .36f, .24f), (hash2(x, z, 5) & 255) / 255.0f < a * (.25f + q.v[0] * .6f) ? 1.0f : a * .25f);
                u8* o = &out[(i * SK * SK + z * SK + x) * 4];
                o[0] = (u8)(clampf(c.x, 0, 1) * 255);
                o[1] = (u8)(clampf(c.y, 0, 1) * 255);
                o[2] = (u8)(clampf(c.z, 0, 1) * 255);
            }
        if (NODES[q.type].fam == F_THING || q.type == N_PLACE)
            if (AssetP a = NODES[q.type].fam == F_THING ? e.thing((int)i) : q.in[0] >= 0 ? e.thing(q.in[0]) : assetFor(q.what, &g.own, 0)) portrait(*a, SK, &out[i * SK * SK * 4]);
        if (q.type == N_LANE) { // where it runs, on the tile
            const std::vector<Dot2> d = lineThrough(q.v + DOTS_AT, dotsOf(q.type, q.v), q.v[2] > .5f ? 2 : 1);
            for (size_t k = 1; k < d.size(); k++)
                for (int t = 0; t < 24; t++) {
                    const int x = (int)(lerpf(d[k - 1].x, d[k].x, t / 24.0f) / TILE * SK), z = (int)(lerpf(d[k - 1].z, d[k].z, t / 24.0f) / TILE * SK);
                    for (int b = z - 1; b <= z + 1; b++)
                        for (int a = x - 1; a <= x + 1; a++)
                            if (a >= 0 && b >= 0 && a < SK && b < SK) memset(&out[(i * SK * SK + b * SK + a) * 4], 92, 3);
                }
        }
    }
}

// ---- as text
static std::string graphText(const Graph& g) {
    std::string o;
    char b[256];
    for (const AssetP& a : g.own) o += "own=1\n" + assetText(*a);
    for (size_t i = 0; i < g.n.size(); i++) {
        const Node& q = g.n[i];
        const NodeDef& d = NODES[q.type];
        snprintf(b, sizeof b, "node=%s %.6g %.6g %d\n", d.id, q.x, q.y, (int)q.off);
        o += b;
        for (int k = 0; k < d.nPar; k++) {
            snprintf(b, sizeof b, "set=%d %.9g\n", k, q.v[k]);
            o += b;
        }
        for (int k = 0; k < d.nIn; k++)
            if (q.in[k] >= 0) {
                snprintf(b, sizeof b, "wire=%d %d\n", k, q.in[k]);
                o += b;
            }
        if (!q.what.empty()) o += "what=" + q.what + "\n";
        if (!q.into.empty()) o += "into=" + q.into + "\n";
        if (!q.label.empty()) o += "called=" + q.label + "\n";
    }
    return o;
}
static bool graphLine(Graph& g, const std::string& k, const std::string& v) { // false: not a line of a graph
    if (k == "node") {
        char id[64];
        float x, y;
        int off;
        if (sscanf(v.c_str(), "%63s %f %f %d", id, &x, &y, &off) != 4) return true;
        int t = nodeType(id);
        g.n.push_back(newNode(t < 0 ? (int)N_VALUE : t, x, y));
        g.n.back().off = off != 0;
        return true;
    }
    if (g.n.empty()) return false;
    Node& q = g.n.back();
    const NodeDef& d = NODES[q.type];
    int a, b;
    float f;
    if (k == "set") {
        if (sscanf(v.c_str(), "%d %f", &a, &f) == 2 && a >= 0 && a < d.nPar) q.v[a] = clampf(f, d.p[a].lo, d.p[a].hi);
        return true;
    }
    if (k == "wire") {
        if (sscanf(v.c_str(), "%d %d", &a, &b) == 2 && a >= 0 && a < d.nIn) q.in[a] = b;
        return true;
    }
    if (k == "what" || k == "called" || k == "into") {
        (k == "what" ? q.what : k == "into" ? q.into : q.label) = v;
        return true;
    }
    return false;
}
static void checkGraph(Graph& g) { // after reading a file: no wire to nowhere, none in circles
    std::vector<Node> was = g.n;
    for (Node& q : g.n)
        for (int& i : q.in) i = -1;
    for (size_t i = 0; i < was.size(); i++)
        for (int k = 0; k < NI; k++)
            if (was[i].in[k] >= 0 && was[i].in[k] < (int)was.size()) g.plug(was[i].in[k], (int)i, k);
}
#ifdef _MSC_VER
#pragma optimize("", on)
#endif

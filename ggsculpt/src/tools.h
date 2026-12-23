// tools.h - the tool rack. Every tool is a shape, a way of working, and a set of knobs; the numbers here are what they start at.
#pragma once
#include "piece.h"

#define SIZE KNOB_SIZE // windows.h has a type called SIZE; nothing here needs it
enum Knob { SIZE, LENGTH, HEIGHT, DEPTH, TILT, TWIST, ROUND, PLOW, DRAG, RAGGED, STRENGTH, GRIT, SOFT, TEETH, PITCH, RATE, JITTER, SPACING, WATER, BLEND, CREVICE, NKNOB };
struct KnobDef { const char* name; float lo, hi; const char* fmt; float curve; const char* about; };
static const KnobDef KNOB[NKNOB] = {
    { "Width", .3f, 120, "%.1f mm", 2.5f, "How wide the tool is" }, { "Length", .3f, 160, "%.1f mm", 2.5f, "How long the edge or pad is, along the stroke" }, { "Thickness", .3f, 120, "%.1f mm", 2.5f, "How tall or thick the tool is" }, { "Depth", .02f, 30, "%.2f mm", 2.5f, "How deep it goes at full pressure" }, { "Lean", -75, 75, "%.0f deg", 1, "Leans the tool back or forward along the stroke" }, { "Turn", -90, 90, "%.0f deg", 1, "Turns the edge away from square to the stroke" }, { "Edge radius", .01f, 10, "%.2f mm", 2.5f, "Small is a freshly sharpened edge, large a worn one" },
    { "Pushes aside", 0, 1, "%.2f", 1, "0 takes the clay away, 1 pushes all of it aside, where it rises" }, { "Drag marks", 0, 1.5f, "%.2f mm", 2, "Lines that nicks in the edge leave along the stroke" }, { "Ragged", 0, 3, "%.2f mm", 2, "How unevenly the material breaks" }, { "Strength", .01f, 1, "%.2f", 1.5f, "How much each pass does" }, { "Grit", 0, 8, "", 1, "Coarse cuts fast and scratches, fine polishes. Skip a step and the scratches stay" }, { "Soft edge", 0, 1, "%.2f", 1, "0 stops sharply at the rim of the tool" },
    { "Teeth", 0, 6, "%.2f mm", 2, "How deep the teeth or the relief are" }, { "Tooth spacing", .4f, 20, "%.1f mm", 2, "Distance from tooth to tooth" }, { "Blows", 1, 40, "%.0f a second", 1.5f, "How often it strikes or how fast it flows" }, { "Unsteady", 0, 1, "%.2f", 1, "How much every touch differs from the last" }, { "Spacing", .03f, 1.5f, "%.2f", 1.5f, "Distance between touches, in widths" }, { "Moisture", 0, 1, "%.2f", 1, "How wet it is" }, { "Joins in", 0, 12, "%.1f mm", 2, "How softly new material flows into the old" }, { "Reach", .3f, 25, "%.1f mm", 2, "How wide a hollow or ridge it looks for" } };
static const char* GRITN[9] = { "36", "60", "80", "120", "220", "400", "800", "1500", "3000" };
static const float GRITMM[9] = { .5f, .26f, .19f, .12f, .065f, .035f, .02f, .01f, .005f }, GRITFIN[9] = { .16f, .24f, .31f, .42f, .56f, .7f, .82f, .92f, .98f };
static const char* RELIEF[9] = { "Rope", "Leaf", "Basket", "Rosette", "Scales", "Honeycomb", "Cloth", "Spiral", "Star" };

enum { D_HANDS, D_BLADES, D_STONE, D_POWER, D_BUILD, D_COLOR, ND };
static const char* DRAWER[ND] = { "Hands", "Blades", "Stone", "Power", "Build", "Color" };
enum Way { W_CUT, W_ADD, W_GRAB, W_PINCH, W_TWIST, W_SMOOTH, W_FLAT, W_ABRADE, W_COAT, W_HEAT, W_WIRE, W_RINSE, W_BLAST };
enum { HOLD = 1, BLOWS = 2, STAMPS = 4, ONCE = 8, ACROSS = 16 }; // works while held still; strikes; has a relief; one touch for each click; edge along the stroke
struct ToolDef { const char* name; int drawer; Way way; int shape; float cap, finish; int flags, extra; std::vector<std::pair<Knob, float>> k; const char* about; };
static const std::vector<ToolDef> TOOL = {
    { "Thumb", D_HANDS, W_CUT, S_BALL, .27f, .35f, 0, 0, { { SIZE, 18 }, { LENGTH, 22 }, { HEIGHT, 16 }, { DEPTH, 2.5f }, { TILT, 0 }, { PLOW, 1 }, { DRAG, .05f }, { JITTER, .1f }, { SPACING, .2f } }, "Presses clay in. What it pushes away rises around it." },
    { "Pull", D_HANDS, W_GRAB, S_BALL, .3f, 0, 0, 0, { { SIZE, 26 }, { STRENGTH, .9f } }, "Takes hold of the clay and moves it with your hand. Clay cannot be squeezed smaller, so it thins as it stretches." },
    { "Pinch", D_HANDS, W_PINCH, S_BALL, .3f, 0, HOLD, 0, { { SIZE, 16 }, { STRENGTH, .35f }, { TWIST, 0 } }, "Squeezes from two sides, and the clay rises between the fingers." },
    { "Twist", D_HANDS, W_TWIST, S_BALL, .3f, 0, HOLD, 0, { { SIZE, 24 }, { STRENGTH, .3f } }, "Turns the clay around the spot under the pointer. Hold Alt to turn the other way." },
    { "Wet finger", D_HANDS, W_SMOOTH, S_BALL, .32f, .85f, HOLD, 1, { { SIZE, 16 }, { STRENGTH, .55f }, { SOFT, .7f }, { WATER, .5f } }, "Smooths clay and leaves it a little wetter." },
    { "Lump", D_HANDS, W_ADD, S_BALL, 1, 0, ONCE, 0, { { SIZE, 24 }, { LENGTH, 24 }, { HEIGHT, 20 }, { WATER, .5f }, { BLEND, 2 }, { RAGGED, .15f } }, "Presses on a lump of new material." },
    { "Coil", D_HANDS, W_ADD, S_BALL, 1, .2f, 0, 0, { { SIZE, 9 }, { HEIGHT, 9 }, { WATER, .5f }, { BLEND, 1.2f }, { JITTER, .1f } }, "Rolls out a coil along the stroke." },
    { "Slab", D_HANDS, W_ADD, S_BOX, 1, .3f, ONCE, 0, { { SIZE, 50 }, { LENGTH, 50 }, { HEIGHT, 6 }, { TWIST, 0 }, { TILT, 0 }, { ROUND, 1 }, { WATER, .45f }, { BLEND, .6f } }, "Lays down a rolled slab." },
    { "Paddle", D_HANDS, W_FLAT, S_BOX, .34f, .3f, ONCE, 0, { { SIZE, 45 }, { LENGTH, 60 }, { DEPTH, 2 }, { TWIST, 0 }, { PLOW, 1 }, { SOFT, .15f } }, "Beats clay flat. It spreads to the sides." },

    { "Loop, round", D_BLADES, W_CUT, S_BALL, .5f, .22f, 0, 0, { { SIZE, 10 }, { LENGTH, 6 }, { HEIGHT, 10 }, { DEPTH, 3 }, { DRAG, .12f }, { PLOW, .12f }, { TILT, 0 }, { SPACING, .15f }, { JITTER, .05f } }, "A wire loop that takes out a round groove." },
    { "Loop, square", D_BLADES, W_CUT, S_BOX, .5f, .24f, 0, 0, { { SIZE, 12 }, { LENGTH, 2 }, { HEIGHT, 12 }, { DEPTH, 2 }, { ROUND, .4f }, { DRAG, .12f }, { PLOW, .1f }, { TWIST, 0 }, { TILT, 0 } }, "Shaves flat ribbons." },
    { "V gouge", D_BLADES, W_CUT, S_WEDGE, .56f, .3f, 0, 0, { { SIZE, 8 }, { LENGTH, 3 }, { HEIGHT, 8 }, { DEPTH, 2 }, { ROUND, .15f }, { PLOW, .15f }, { DRAG, .04f }, { TILT, 0 } }, "Cuts a line that is wider the deeper it goes." },
    { "Knife", D_BLADES, W_CUT, S_BOX, .56f, .4f, 0, 0, { { SIZE, .7f }, { LENGTH, 9 }, { HEIGHT, 40 }, { DEPTH, 8 }, { ROUND, .1f }, { TILT, 0 }, { PLOW, 0 } }, "A thin blade that follows the stroke. Cut right round a part and it comes off." },
    { "Needle", D_BLADES, W_CUT, S_CONE, .5f, .2f, 0, 0, { { SIZE, 2.5f }, { HEIGHT, 14 }, { DEPTH, 1.2f }, { ROUND, .15f }, { PLOW, .9f }, { RAGGED, .05f }, { TILT, 0 }, { SPACING, .3f } }, "Scratches and pricks. Through paint it shows the clay below." },
    { "Steel rib", D_BLADES, W_FLAT, S_BOX, .45f, .55f, 0, 0, { { SIZE, 32 }, { LENGTH, 8 }, { DEPTH, .5f }, { TWIST, 0 }, { PLOW, .6f }, { SOFT, .25f } }, "Scrapes down the high places and fills the low ones." },
    { "Toothed rib", D_BLADES, W_FLAT, S_BOX, .5f, .12f, 0, 0, { { SIZE, 28 }, { LENGTH, 5 }, { DEPTH, 1.2f }, { TEETH, .9f }, { PITCH, 2.2f }, { TWIST, 0 }, { PLOW, .3f }, { SOFT, .1f } }, "Scores the surface, so that what you add will hold." },
    { "Wire", D_BLADES, W_WIRE, S_SLAB, .52f, .5f, 0, 0, { { HEIGHT, .5f } }, "Draw a line right across: the wire goes straight through, and what is no longer attached comes off." },
    { "Sponge", D_BLADES, W_SMOOTH, S_BALL, .36f, .6f, HOLD, 1, { { SIZE, 34 }, { STRENGTH, .3f }, { SOFT, .8f }, { WATER, 1 } }, "Wipes and wets a wide patch." },
    { "Stamp", D_BLADES, W_CUT, S_BOX, .34f, .4f, STAMPS | ONCE, 1, { { SIZE, 24 }, { LENGTH, 24 }, { HEIGHT, 12 }, { DEPTH, 2 }, { TEETH, 1.6f }, { ROUND, .8f }, { TWIST, 0 }, { PLOW, 1 } }, "Presses a relief into the clay." },
    { "Roller", D_BLADES, W_CUT, S_BOX, .34f, .4f, STAMPS, 1, { { SIZE, 18 }, { LENGTH, 3 }, { HEIGHT, 12 }, { DEPTH, 1.4f }, { TEETH, 1.2f }, { ROUND, .5f }, { PLOW, .8f } }, "Rolls a band of relief along the stroke." },

    { "Pitching tool", D_STONE, W_CUT, S_BOULDER, .93f, .02f, BLOWS, 0, { { SIZE, 26 }, { LENGTH, 22 }, { HEIGHT, 22 }, { DEPTH, 9 }, { RAGGED, 1.4f }, { RATE, 3 }, { JITTER, .5f }, { TILT, 25 } }, "Knocks off big pieces. For the first shape of a block." },
    { "Point chisel", D_STONE, W_CUT, S_CONE, .97f, .05f, BLOWS, 0, { { SIZE, 9 }, { HEIGHT, 9 }, { DEPTH, 3.5f }, { ROUND, 1 }, { RAGGED, .8f }, { RATE, 9 }, { JITTER, .4f }, { TILT, 35 } }, "Leaves furrows. Takes stone away fast." },
    { "Tooth chisel", D_STONE, W_CUT, S_BOX, .9f, .1f, BLOWS, 0, { { SIZE, 14 }, { LENGTH, 6 }, { HEIGHT, 10 }, { DEPTH, 1.6f }, { TEETH, 1.1f }, { PITCH, 2.8f }, { ROUND, .3f }, { RAGGED, .3f }, { RATE, 12 }, { JITTER, .25f }, { TILT, 0 }, { TWIST, 0 } }, "Evens out what the point left, in small parallel grooves." },
    { "Flat chisel", D_STONE, W_CUT, S_BOX, .88f, .2f, BLOWS, 0, { { SIZE, 12 }, { LENGTH, 5 }, { HEIGHT, 10 }, { DEPTH, .9f }, { ROUND, .25f }, { RAGGED, .15f }, { RATE, 14 }, { JITTER, .2f }, { TILT, 0 }, { TWIST, 0 } }, "Makes clean planes and edges." },
    { "Round gouge", D_STONE, W_CUT, S_BALL, .88f, .2f, BLOWS, 0, { { SIZE, 9 }, { LENGTH, 7 }, { HEIGHT, 9 }, { DEPTH, 1.4f }, { RAGGED, .15f }, { RATE, 14 }, { JITTER, .2f } }, "For folds and hollows." },
    { "Bush hammer", D_STONE, W_CUT, S_BOX, .97f, .06f, BLOWS | HOLD, 0, { { SIZE, 24 }, { LENGTH, 24 }, { HEIGHT, 20 }, { DEPTH, .7f }, { TEETH, .8f }, { PITCH, 3.4f }, { ROUND, .8f }, { RAGGED, .3f }, { RATE, 12 }, { JITTER, .7f } }, "Crushes the surface into an even, pecked skin." },
    { "Hand saw", D_STONE, W_CUT, S_BOX, .72f, .28f, 0, 0, { { SIZE, 2.4f }, { LENGTH, 60 }, { HEIGHT, 120 }, { DEPTH, 14 }, { ROUND, .1f }, { DRAG, .1f }, { TILT, 0 } }, "Deep, straight, narrow cuts. Two that meet take a piece off." },
    { "Rasp", D_STONE, W_ABRADE, S_BOX, .8f, .15f, 0, 0, { { SIZE, 18 }, { LENGTH, 40 }, { STRENGTH, .4f }, { SOFT, .3f }, { TWIST, 0 }, { GRIT, 0 }, { ROUND, 1 } }, "Files the high places down and leaves scratches." },
    { "Riffler", D_STONE, W_ABRADE, S_BALL, .85f, .2f, 0, 0, { { SIZE, 5 }, { LENGTH, 9 }, { STRENGTH, .3f }, { SOFT, .5f }, { GRIT, 1 }, { ROUND, .5f } }, "A small file for tight places." },
    { "Sandpaper", D_STONE, W_ABRADE, S_BALL, 1, 0, 0, 1, { { SIZE, 26 }, { LENGTH, 26 }, { STRENGTH, .3f }, { GRIT, 4 }, { SOFT, .6f }, { ROUND, 1.5f } }, "Go through the grits in order, 60 to 3000, for a mirror polish." },
    { "Polishing felt", D_STONE, W_ABRADE, S_BALL, 1, 1, HOLD, 2, { { SIZE, 34 }, { LENGTH, 34 }, { STRENGTH, .5f }, { SOFT, .8f } }, "Brings the shine out of a surface that is already finely sanded." },

    { "Angle grinder", D_POWER, W_CUT, S_WHEEL, .96f, .2f, 0, 0, { { SIZE, 4 }, { HEIGHT, 90 }, { DEPTH, 6 }, { ROUND, .5f }, { DRAG, .25f }, { TILT, 0 }, { TWIST, 0 } }, "A spinning disc, edge along the stroke. Cuts slots through anything." },
    { "Burr", D_POWER, W_CUT, S_BALL, .96f, .3f, HOLD, 0, { { SIZE, 6 }, { LENGTH, 6 }, { HEIGHT, 6 }, { DEPTH, 1 }, { DRAG, .06f }, { SPACING, .12f } }, "A small ball cutter for details in stone and ice." },
    { "Drill", D_POWER, W_CUT, S_CYL, .97f, .2f, ONCE, 0, { { SIZE, 6 }, { HEIGHT, 200 }, { DEPTH, 30 }, { ROUND, .2f }, { TILT, 0 }, { DRAG, .05f } }, "One click, one hole. For depths over 30 mm drill again." },
    { "Chainsaw", D_POWER, W_CUT, S_BOX, .6f, .1f, 0, 0, { { SIZE, 7 }, { LENGTH, 40 }, { HEIGHT, 120 }, { DEPTH, 25 }, { ROUND, 1 }, { RAGGED, .5f }, { DRAG, .8f }, { TILT, 0 } }, "For blocks of ice and snow." },
    { "Sandblaster", D_POWER, W_BLAST, S_BALL, 1, .3f, HOLD, 0, { { SIZE, 20 }, { STRENGTH, .3f }, { SOFT, .8f }, { RATE, 20 } }, "Eats soft layers faster than hard ones." },
    { "Heat gun", D_POWER, W_HEAT, S_BALL, 1, 0, HOLD, 0, { { SIZE, 26 }, { STRENGTH, .3f }, { SOFT, .9f }, { RATE, 20 } }, "Melts ice, snow and wax to a smooth skin. Dries wet clay in one spot." },
    { "Hot iron", D_POWER, W_FLAT, S_BOX, .47f, .97f, 0, 0, { { SIZE, 40 }, { LENGTH, 40 }, { DEPTH, 1 }, { TWIST, 0 }, { SOFT, .1f } }, "Melts ice and wax flat, clear as glass." },

    { "Sand bucket", D_BUILD, W_ADD, S_FRUSTUM, 1, .2f, ONCE, M_SAND + 1, { { SIZE, 46 }, { LENGTH, 36 }, { HEIGHT, 48 }, { WATER, .5f }, { BLEND, .5f }, { RAGGED, .35f } }, "Turns out a bucket of damp sand. Width is at the bottom, length at the top." },
    { "Pour sand", D_BUILD, W_ADD, S_BOULDER, 1, 0, HOLD, M_SAND + 1, { { SIZE, 14 }, { LENGTH, 14 }, { HEIGHT, 10 }, { WATER, 0 }, { RATE, 12 }, { JITTER, .5f }, { RAGGED, .3f } }, "Dry sand from the hand. It slides until its slope is 33 degrees." },
    { "Lay a brick", D_BUILD, W_ADD, S_BOX, 1, .05f, ONCE, M_BRICK + 1, { { SIZE, 72 }, { LENGTH, 34 }, { HEIGHT, 22 }, { TWIST, 0 }, { ROUND, 1.2f }, { RAGGED, .35f } }, "Sets a brick on whatever is there." },
    { "Mortar", D_BUILD, W_ADD, S_BOULDER, 1, .1f, 0, M_MORTAR + 1, { { SIZE, 14 }, { LENGTH, 14 }, { HEIGHT, 5 }, { BLEND, 1.5f }, { RAGGED, .4f }, { JITTER, .3f } }, "Holds bricks and stones together." },
    { "Trowel", D_BUILD, W_FLAT, S_BOX, .3f, .5f, 0, 0, { { SIZE, 28 }, { LENGTH, 14 }, { DEPTH, .8f }, { TWIST, 0 }, { PLOW, .8f }, { SOFT, .15f } }, "Smooths sand, mortar and clay." },
    { "Straw", D_BUILD, W_CUT, S_BALL, .09f, 0, HOLD, 0, { { SIZE, 6 }, { LENGTH, 6 }, { HEIGHT, 6 }, { DEPTH, 1.2f }, { PLOW, .3f }, { RAGGED, .3f } }, "Blows away loose sand." },
    { "Water spray", D_BUILD, W_COAT, S_BALL, 1, 0, HOLD, 5, { { SIZE, 50 }, { STRENGTH, .3f }, { SOFT, .9f }, { RATE, 15 } }, "Wets clay and sand. On ice it freezes into a clear new layer." },

    { "Brush", D_COLOR, W_COAT, S_BALL, 1, 0, 0, 0, { { SIZE, 8 }, { LENGTH, 6 }, { STRENGTH, .8f }, { SOFT, .35f }, { SPACING, .15f } }, "Lays the color on, with the marks of its hairs." },
    { "Wash", D_COLOR, W_COAT, S_BALL, 1, 0, 0, 10, { { SIZE, 26 }, { LENGTH, 26 }, { STRENGTH, .6f }, { SOFT, .6f }, { CREVICE, 4 } }, "Thin color that runs into the hollows and leaves the heights bare." },
    { "Dry brush", D_COLOR, W_COAT, S_BALL, 1, 0, 0, 20, { { SIZE, 22 }, { LENGTH, 16 }, { STRENGTH, .35f }, { SOFT, .7f }, { CREVICE, 4 } }, "Hardly any color: only edges and ridges take it." },
    { "Color sponge", D_COLOR, W_COAT, S_BALL, 1, 0, 0, 30, { { SIZE, 20 }, { LENGTH, 20 }, { STRENGTH, .7f }, { SOFT, .3f }, { SPACING, .7f } }, "Dabs of broken color." },
    { "Airbrush", D_COLOR, W_COAT, S_BALL, 1, 0, HOLD, 40, { { SIZE, 24 }, { STRENGTH, .12f }, { SOFT, 1 }, { RATE, 25 } }, "A soft cone of mist. What stands in the way casts a shadow in it." },
    { "Spatter", D_COLOR, W_COAT, S_BALL, 1, 0, HOLD, 50, { { SIZE, 45 }, { STRENGTH, .9f }, { SOFT, .5f }, { PITCH, 2.5f }, { RATE, 6 } }, "Flicks drops. Tooth spacing sets how large." },
    { "Rinse", D_COLOR, W_RINSE, S_BALL, 1, 0, HOLD, 0, { { SIZE, 26 }, { STRENGTH, .5f }, { SOFT, .6f } }, "Washes off paint and glaze that has not been fired." },
};
static int NTOOL() { return (int)TOOL.size(); }
struct Setting { float v[NKNOB]; u32 has; int relief; };
static Setting usual(int t) { Setting s = {}; for (auto& k : TOOL[t].k) { s.v[k.first] = k.second; s.has |= 1u << k.first; } auto def = [&](Knob k, float v) { if (!(s.has >> k & 1)) s.v[k] = v; }; def(LENGTH, s.v[SIZE]); def(HEIGHT, s.v[SIZE]); def(DEPTH, 1); def(ROUND, .3f); def(STRENGTH, 1); def(SOFT, .3f); def(PITCH, 3); def(RATE, 15); def(SPACING, .2f); def(CREVICE, 4); s.relief = 3; return s; }

// What goes on: paint, ceramic color, glaze, varnish or leaf
struct GlazeDef { const char* name; float temp; u32 swatch; const char* about; };
static const GlazeDef GLAZE[13] = { { "Clear", 1060, 0xffe8e6e0, "Shows what is under it" }, { "Celadon", 1240, 0xff8fb8a0, "Jade green where it pools. Wants reduction" }, { "Tenmoku", 1250, 0xff3a1c10, "Near black, breaking to rust on the edges" }, { "Cobalt", 1220, 0xff1c3a8a, "Deep blue" }, { "Copper red", 1250, 0xffa01c18, "Red in reduction, pale green in oxidation" }, { "Titanium white", 1220, 0xfff0ede4, "Covers. Warm where it is thin" }, { "Shino", 1230, 0xffe0b890, "Thick and satin, orange at the edges" }, { "Copper green", 1060, 0xff2c7a50, "Runs a little" }, { "Mirror black", 1200, 0xff0c0c0e, "Glossy black" }, { "Honey", 1060, 0xffb87418, "Amber, darker in the hollows" }, { "Turquoise", 1040, 0xff2aa0a8, "Bright, for low fire" }, { "Satin white", 1220, 0xffece8de, "Matte and even" }, { "Wood ash", 1240, 0xff8a9068, "Runs in streams" } };
static const char* LEAFN[4] = { "Gold", "Silver", "Copper", "Bronze" };
struct Color { const char* name; float r, g, b; }; // linear light
static const Color TUBES[24] = { { "Titanium white", .88f, .88f, .85f }, { "Ivory black", .012f, .011f, .012f }, { "Burnt umber", .08f, .035f, .018f }, { "Burnt sienna", .27f, .07f, .025f }, { "Yellow ocher", .56f, .33f, .07f }, { "Raw sienna", .42f, .2f, .05f }, { "Cadmium yellow", .85f, .5f, .01f }, { "Lemon", .85f, .72f, .04f }, { "Cadmium orange", .82f, .2f, .01f }, { "Vermilion", .7f, .06f, .02f }, { "Crimson", .33f, .01f, .03f }, { "Rose", .68f, .12f, .24f }, { "Dioxazine violet", .07f, .015f, .16f }, { "Ultramarine", .02f, .035f, .38f }, { "Cobalt blue", .02f, .1f, .5f }, { "Cerulean", .03f, .27f, .5f }, { "Prussian blue", .007f, .035f, .11f }, { "Turquoise", .02f, .38f, .36f }, { "Viridian", .01f, .17f, .1f }, { "Sap green", .08f, .16f, .02f }, { "Olive", .16f, .16f, .035f }, { "Flesh", .7f, .4f, .27f }, { "Slate", .12f, .15f, .19f }, { "Ivory", .82f, .74f, .56f } };
struct Coat { int kind = 0; float r = .02f, g = .1f, b = .5f, thick = .3f, gloss = .8f; int glaze = 1, leaf = 0; }; // kind: 0 acrylic, 1 ceramic color, 2 glaze, 3 varnish, 4 leaf

// ---- the hand -----------------------------------------------------------------------------------------------------------
struct Hand {
    Piece& p; std::vector<Setting> set; int tool = 0; Coat coat; bool spin = false, mirror = false; int around = 1; float press = 1; int addMat = -1; bool cutDone = false;
    bool on = false, away = false, bites = true, bitten = false; v3 last = {}, lastN = { 0, 1, 0 }, way = { 1, 0, 0 }; float owed = 0; v3 low = {}, high = {}; int dabs = 0; float hit = 0; // hit: hardness under the tool
    Hand(Piece& q) : p(q) { for (int i = 0; i < NTOOL(); i++) set.push_back(usual(i)); }
    const ToolDef& def() const { return TOOL[tool]; } Setting& s() { return set[tool]; }
    static float rnd(u32& x) { x = x * 1664525u + 1013904223u; return (x >> 8) / 16777216.0f; }

    // Mirrored and repeated copies of one touch
    void emit(Op o, bool work = true) {
        const int n = spin ? 1 : tmax(1, around); for (int i = 0; i < n; i++) for (int m = 0; m < (mirror && !spin ? 2 : 1); m++) { Op q = o; auto map = [&](float* v) { v3 a = { v[0], v[1], v[2] }; if (m) a.x = -a.x; a = turn(a, { 0, 1, 0 }, 6.2831853f * i / n); v[0] = a.x; v[1] = a.y; v[2] = a.z; }; for (float* v : { q.pos, q.nrm, q.dir, q.axis, q.side, q.drag }) map(v); if (m && q.id[0] == K_WARP && q.fl[1] == 2) q.drag[3] = -q.drag[3]; if (spin) q.fl[0] |= F_SPIN; p.apply(q); /* moved clay has to have true distances again before it is moved further */ if (bites && (((q.id[0] == K_CUT || q.id[0] == K_FLAT) && q.p0[0] > 0) || q.id[0] == K_SMOOTH || q.id[0] == K_SLUMP || q.id[0] == K_WARP)) { Op t = p.make(K_REINIT, S_BALL, { q.pos[0], q.pos[1], q.pos[2] }); t.axis[3] = q.axis[3] + q.pos[3] + q.dim[0]; t.fl[0] = q.fl[0] & F_SPIN; p.apply(t); } grow({ q.pos[0], q.pos[1], q.pos[2] }, q.axis[3] + q.pos[3]); } dabs++;
    }
    void grow(v3 c, float r) { v3 a = c - v3{ r, r, r }, b = c + v3{ r, r, r }; if (dabs == 0) { low = a; high = b; } low = { tmin(low.x, a.x), tmin(low.y, a.y), tmin(low.z, a.z) }; high = { tmax(high.x, b.x), tmax(high.y, b.y), tmax(high.z, b.z) }; }
    static float reachOf(const Op& o) { const float *d = o.dim; const float up = 2 * d[2]; return sqrtf(d[0] * d[0] + d[1] * d[1] + up * up) + 1; }
    float hardAt(const Hit& h) const { return h.t > 0 ? hardness(h.mat() == M_MASON ? M_BRICK : h.mat(), h.wet(), h.heat()) : .05f; }

    // One touch at place c on a surface facing n, having moved there from `from`
    void touch(v3 c, v3 n, v3 from, v3 dir, float pr, const Hit& h) {
        const ToolDef& d = def(); Setting& k = s(); const float* v = k.v; const float half = v[SIZE] / 2; const float travel = len(c - from); u32 r = p.seed ^ (u32)(dabs * 7919); const float jit = v[JITTER], big = 1 + (rnd(r) - .5f) * jit; hit = hardAt(h); /* a tool that is too soft for what is under it slides over it and changes nothing */ bites = hit <= d.cap + .1f || d.way == W_ADD || d.way == W_COAT || d.way == W_RINSE; bitten |= bites; dir = norm(dir - n * dot(dir, n), norm(cross(n, fabsf(n.y) < .9f ? v3{ 0, 1, 0 } : v3{ 1, 0, 0 })));
        v3 side = norm(cross(dir, n)); side = turn(side, n, v[TWIST] * RAD); v3 axis = turn(n, side, -v[TILT] * RAD); if (d.flags & BLOWS) { c = c + side * ((rnd(r) - .5f) * jit * half) + dir * ((rnd(r) - .5f) * jit * half); axis = norm(axis + side * ((rnd(r) - .5f) * jit * .5f)); }
        const float depth = v[DEPTH] * pr * big;
        switch (d.way) {
        case W_CUT: { Op o = p.make(K_CUT, d.shape, c, n, axis, side); o.nrm[3] = depth; Piece::put(o.dim, { half * big, v[LENGTH] / 2, v[HEIGHT] / 2 }, v[TEETH]); if (d.shape == S_WHEEL) o.dim[1] = o.dim[2]; if (d.shape == S_BOX && !(d.flags & (ONCE | BLOWS | STAMPS)) && v[SIZE] > v[LENGTH] * 3) o.dim[1] = tmax(o.dim[1], p.vs);
            o.side[3] = v[ROUND]; o.dir[3] = v[PITCH]; if (travel > 1e-3f && !(d.flags & (BLOWS | ONCE))) { Piece::put(o.dir, norm(c - from), v[PITCH]); o.pos[3] = travel; } else if (d.flags & STAMPS) Piece::put(o.dir, dir, v[PITCH]);
            // soft things give in more under a blow than hard ones
            if (d.flags & BLOWS) o.nrm[3] *= clampv(1.35f - hit, .35f, 1.2f); o.p0[0] = v[PLOW]; o.p0[1] = d.cap; o.p0[2] = v[DRAG]; o.p0[3] = v[RAGGED]; o.p1[2] = d.finish; o.fl[0] = F_CUT | (v[PLOW] > 0 ? F_GROW : 0); if (d.flags & STAMPS) { o.fl[1] = k.relief; if (!(d.flags & ONCE)) o.p1[3] = 2; } o.axis[3] = reachOf(o); cutDone = true; emit(o); break; }
        case W_ADD: { Op o = p.make(K_ADD, d.shape, c, n, axis, side); Piece::put(o.dim, { half * big, v[LENGTH] / 2 * big, v[HEIGHT] / 2 * big }, 0); const bool rest = d.shape == S_BOX || d.shape == S_FRUSTUM; if (rest && d.drawer == D_BUILD) { Piece::put(o.nrm, { 0, 1, 0 }, 0); Piece::put(o.axis, { 0, 1, 0 }, 1); v3 sd = norm(v3{ side.x, 0, side.z }, { 1, 0, 0 }); Piece::put(o.side, sd, 0); } o.nrm[3] = rest ? .3f : v[HEIGHT] * .35f; if (tool == 6) { o.dim[1] = o.dim[0]; o.nrm[3] = v[HEIGHT] * .2f; if (travel > 1e-3f) { Piece::put(o.dir, norm(c - from), 1); o.pos[3] = travel; } } o.side[3] = v[ROUND]; o.p0[3] = v[RAGGED]; o.p1[2] = d.finish; o.p1[3] = v[BLEND];
            int m = d.extra ? d.extra - 1 : addMat >= 0 ? addMat : p.mainMat; if (m == M_MASON) m = M_BRICK; o.id[2] = m; o.col[3] = m == M_SAND || isClay(m) ? v[WATER] : 0; o.fl[0] = 0; o.axis[3] = reachOf(o) + 2; emit(o); if (m == M_SAND) { const float R = v[SIZE] * 1.6f + 8; for (int i = 0; i < 4; i++) { Op q = p.make(K_SLUMP, S_BALL, c); q.axis[3] = R; q.fl[0] = F_CUT | F_GROW; q.p1[0] = .5f; emit(q); } } break; }
        case W_GRAB: { if (travel < 1e-3f) return; Op o = p.make(K_WARP, S_BALL, from, n); Piece::put(o.drag, (c - from) * (v[STRENGTH] * clampv(1.5f - hit * 5, 0.0f, 1.0f)), 0); o.dim[0] = half; o.axis[3] = v[SIZE] * 1.6f; o.fl[0] = F_CUT | F_GROW; o.fl[1] = 0; emit(o); break; }
        case W_PINCH: case W_TWIST: { Op o = p.make(K_WARP, S_BALL, c, n, n, side); o.dim[0] = half; o.axis[3] = v[SIZE] * 1.4f; o.fl[0] = F_CUT | F_GROW; o.fl[1] = d.way == W_PINCH ? 1 : 2; o.drag[3] = v[STRENGTH] * pr * .22f * clampv(1.5f - hit * 5, 0.0f, 1.0f) * (GetKeyState(VK_MENU) < 0 && d.way == W_TWIST ? -1 : 1); if (d.way == W_PINCH) Piece::put(o.nrm, n, 0); emit(o); break; }
        case W_SMOOTH: { Op o = p.make(K_SMOOTH, S_BALL, c, n, n, side); o.dim[0] = o.dim[1] = half; o.axis[3] = half * 1.15f; o.fl[0] = F_CUT | F_GROW; o.p0[0] = 1; o.p0[1] = d.cap; o.p1[0] = v[STRENGTH] * pr; o.p1[2] = d.finish; o.p1[3] = v[SOFT]; o.col[3] = v[WATER]; for (int i = 0; i < 2; i++) emit(o); break; }
        case W_FLAT: { Op o = p.make(K_FLAT, S_BOX, c, n, n, side); o.nrm[3] = depth; o.dim[0] = half; o.dim[1] = v[LENGTH] / 2; o.dim[3] = v[TEETH]; o.dir[3] = v[PITCH]; o.axis[3] = tmax(half, v[LENGTH] / 2) * 1.3f; if (travel > 1e-3f && !(d.flags & ONCE)) { Piece::put(o.dir, norm(c - from), v[PITCH]); o.pos[3] = travel; } o.fl[0] = F_CUT | F_GROW; o.p0[0] = v[PLOW]; o.p0[1] = d.cap; o.p1[2] = d.finish; o.p1[3] = v[SOFT]; cutDone = true; emit(o); break; }
        case W_ABRADE: { const int gr = clampv((int)(v[GRIT] + .5f), 0, 8); const bool felt = d.extra == 2; Op o = p.make(K_ABRADE, d.shape, c, n, n, side); o.dim[0] = half; o.dim[1] = v[LENGTH] / 2; o.axis[3] = tmax(half, v[LENGTH] / 2) * 1.1f; Piece::put(o.dir, dir, 1); o.pos[3] = travel; o.nrm[3] = v[ROUND] * .3f; o.p0[0] = v[ROUND]; o.p0[1] = d.cap; o.p1[0] = (felt ? .003f : (d.extra ? 1.1f : 2.2f) * tmin(GRITMM[gr], .3f)) * v[STRENGTH] * 2 * pr; o.p1[1] = felt ? .003f : GRITMM[gr] * (d.extra ? 1 : 1.6f); o.p1[2] = felt ? 1 : GRITFIN[gr]; if (felt && h.t > 0 && h.finish() < .8f) o.p1[2] = tmin(1.0f, h.finish() + .05f); o.p1[3] = v[SOFT]; o.fl[0] = F_CUT; emit(o); break; }
        case W_COAT: { Op o = p.make(K_COAT, S_BALL, c, n, norm(n + (d.flags & HOLD ? v3{ 0, 0, 0 } : dir * -.15f)), side); o.dim[0] = half; o.dim[1] = v[LENGTH] / 2; o.dim[3] = v[CREVICE]; o.axis[3] = tmax(half, v[LENGTH] / 2) * 1.5f; Piece::put(o.dir, dir, 1); if (!(d.flags & HOLD) && d.extra != 30) o.pos[3] = travel; const int pat = d.extra == 5 ? 5 : d.extra == 0 ? 1 : d.extra == 10 ? 3 : d.extra == 20 ? 4 : d.extra == 30 ? 2 : d.extra == 40 ? 5 : 6; if (pat >= 5) o.axis[3] = v[SIZE] * 1.4f; o.fl[1] = pat; o.p1[0] = v[STRENGTH] * pr; o.p1[1] = v[PITCH]; o.p1[3] = v[SOFT];
            if (d.extra == 5) o.fl[2] = 5; else dress(o); emit(o); break; }
        case W_HEAT: { Op o = p.make(K_MELT, S_BALL, c, n, n, side); o.dim[0] = o.dim[1] = half; o.axis[3] = v[SIZE]; o.fl[0] = F_CUT; o.p1[0] = v[STRENGTH] * pr * .35f; o.p1[3] = v[SOFT]; cutDone = true; emit(o); break; }
        case W_BLAST: { Op o = p.make(K_ABRADE, S_BALL, c, n, n, side); o.dim[0] = o.dim[1] = half; o.axis[3] = v[SIZE]; Piece::put(o.dir, dir, 1); o.nrm[3] = v[SIZE] * .25f; o.p0[0] = v[SIZE] * .3f; o.p0[1] = 1; o.p1[0] = v[STRENGTH] * pr * .25f; o.p1[1] = .3f; o.p1[2] = d.finish; o.p1[3] = v[SOFT]; o.fl[0] = F_CUT; cutDone = true; emit(o); break; }
        case W_RINSE: { Op o = p.make(K_RINSE, S_BALL, c, n, n, side); o.dim[0] = o.dim[1] = half; o.axis[3] = v[SIZE]; o.p1[0] = v[STRENGTH] * pr; o.p1[3] = v[SOFT]; emit(o); break; }
        case W_WIRE: break; }
    }
    void dress(Op& o) const { const Coat& c = coat; o.fl[2] = c.kind <= 1 ? 0 : c.kind == 2 ? 1 : c.kind == 3 ? 2 : 3; o.col[0] = c.r; o.col[1] = c.g; o.col[2] = c.b; o.col[3] = c.kind == 2 ? c.thick * .5f : c.gloss; o.fl[3] = c.kind == 1 ? 1 : c.kind == 2 ? c.glaze : c.kind == 4 ? c.leaf : 0; }
    // The whole piece at once: dipped in glaze, or painted all over. foot: this much at the bottom stays bare
    void dip(float foot) { Op o = p.all(K_COAT); o.fl[1] = 7; o.p1[0] = 1; dress(o); if (coat.kind == 2) o.col[3] = coat.thick; o.drag[0] = foot; p.apply(o); }

    float step() { const float* v = s().v; const ToolDef& d = def(); const float w = d.way == W_GRAB ? 6 * p.vs : tmax(p.vs * 1.5f, (d.way == W_ADD ? .25f : d.way == W_CUT && !(d.flags & BLOWS) ? tmax(.15f, v[SPACING]) : v[SPACING]) * tmin(v[SIZE], d.way == W_CUT || d.way == W_COAT ? 1e9f : v[LENGTH])); return d.flags & BLOWS ? tmax(v[SIZE] * .22f, w) : w; }
    void begin(const Hit& h, float pr) { on = true; away = false; dabs = 0; owed = 0; cutDone = bitten = false; last = h.p; lastN = h.n; const ToolDef& d = def(); if (d.way == W_GRAB || d.way == W_WIRE) { hit = hardAt(h); return; } if (h.t > 0 || d.way == W_ADD) touch(h.p, h.n, h.p, way, pr, h); }
    // The pointer is over another place now. dt: seconds since the last call
    void move(const Hit& h, float pr, float dt) {
        if (!on) return; const ToolDef& d = def(); if (d.way == W_WIRE || (d.flags & ONCE)) return; if (h.t == 0) { away = true; return; } if (h.t < 0 && d.way != W_ADD && d.way != W_GRAB) { away = true; return; } if (away) { away = false; last = h.p; lastN = h.n; }
        const v3 go = h.p - last; const float l = len(go), st = step(); const Setting& k = s(); if (l > tmax(k.v[SIZE] * 3, 30.0f) && d.way != W_GRAB) { last = h.p; lastN = h.n; return; }
        if (l >= st || (d.way == W_GRAB && l > p.vs * 2)) { const int n = d.way == W_GRAB ? (int)ceilf(l / tmax(k.v[SIZE] * .16f, p.vs * 3)) : clampv((int)(l / st), 1, 40); way = norm(go, way); for (int i = 1; i <= n; i++) { const v3 c = last + go * ((float)i / n), nn = norm(lastN + (h.n - lastN) * ((float)i / n)); touch(c, nn, last + go * ((float)(i - 1) / n), way, pr, h); } last = h.p; lastN = h.n; owed = 0; }
        else if (d.flags & HOLD) { owed += dt * k.v[RATE]; for (int i = 0; i < 4 && owed >= 1; i++) { owed -= 1; touch(h.p, h.n, h.p, way, pr, h); } }
    }
    // Finishes the stroke. True when something may have come off.
    bool end() { if (!on) return false; on = false; if (dabs) { const v3 c = (low + high) * .5f; const Way w = def().way; if (w != W_COAT && w != W_RINSE && bitten) p.tidy(c, len(high - low) * .5f, spin); p.weigh(); } return cutDone && dabs && bitten; }
    // The wire: a cut through everything along the line from a to b as seen from eye
    void wire(v3 eye, v3 a, v3 b) { v3 n = norm(cross(a - eye, b - eye)); Op o = p.make(K_CUT, S_SLAB, a, n, n, norm(b - a)); o.dim[0] = o.dim[1] = 1; o.dim[2] = tmax(s().v[HEIGHT] / 2, p.vs * 2.2f); o.nrm[3] = 0; o.pos[0] -= n.x * o.dim[2]; o.pos[1] -= n.y * o.dim[2]; o.pos[2] -= n.z * o.dim[2]; o.axis[3] = 2000; o.p0[1] = def().cap; o.p0[2] = .06f; o.p1[2] = .5f; o.fl[0] = F_CUT; p.apply(o); cutDone = true; dabs = 1; }
};

// gem.h - stones as real solids. A Stone is a list of facet planes; grinding one on the lap adds a plane, and everything
// that is no longer part of the surface drops away. Girdle radius is 1, z points up through the table.
#pragma once
#include "mesh.h"

enum { FAM_PURPLE, FAM_YELLOW, FAM_RED, FAM_WHITE, FAM_GREEN, FAM_BLUE, FAM_PINK, FAM_N };
static const char* FAM_NAME[FAM_N] = { "purple", "yellow", "red", "colorless", "green", "blue", "pink" };
struct Species { const char* name; float n, disp; vec3 tint; int price, tier, fam, habit, pav; const char* fact; };   // tint: what is left of white light after crossing one radius
static Species GEMS[] = {
    { "Amethyst",         1.544f, .013f, { .62f, .28f, .86f }, 18,  0, FAM_PURPLE, 0, 43, "Quartz, n 1.544. Six-sided prisms." },
    { "Citrine",          1.544f, .013f, { .98f, .74f, .22f }, 16,  0, FAM_YELLOW, 0, 43, "Quartz, n 1.544. Golden to burnt orange." },
    { "Garnet",           1.790f, .024f, { .80f, .10f, .10f }, 26,  0, FAM_RED,    1, 41, "Almandine, n 1.79. Grows as twelve-faced balls." },
    { "White topaz",      1.620f, .014f, { .97f, .97f, .98f }, 24,  0, FAM_WHITE,  0, 42, "Topaz, n 1.62. Cleaves if you look at it wrong." },
    { "Peridot",          1.670f, .020f, { .62f, .88f, .22f }, 48,  1, FAM_GREEN,  2, 42, "Gem olivine, n 1.67. Born in lava." },
    { "Aquamarine",       1.577f, .014f, { .58f, .88f, .95f }, 60,  1, FAM_BLUE,   0, 43, "Beryl, n 1.577. Sea water, held still." },
    { "Pink tourmaline",  1.630f, .017f, { .96f, .40f, .62f }, 66,  1, FAM_PINK,   0, 42, "Tourmaline, n 1.63. Long striped crystals." },
    { "Emerald",          1.580f, .014f, { .12f, .74f, .38f }, 150, 2, FAM_GREEN,  0, 43, "Beryl, n 1.58. The flaws are called its garden." },
    { "Sapphire",         1.770f, .018f, { .14f, .28f, .86f }, 160, 2, FAM_BLUE,   3, 41, "Corundum, n 1.77. Hardness nine." },
    { "Ruby",             1.770f, .018f, { .90f, .08f, .18f }, 190, 2, FAM_RED,    3, 41, "Corundum, n 1.77. Red sapphire, strictly speaking." },
    { "Tanzanite",        1.695f, .021f, { .42f, .34f, .92f }, 140, 2, FAM_PURPLE, 2, 42, "Zoisite, n 1.695. Found in one place on Earth." },
    { "Yellow sapphire",  1.770f, .018f, { .98f, .86f, .26f }, 150, 2, FAM_YELLOW, 3, 41, "Corundum, n 1.77." },
    { "Diamond",          2.417f, .044f, { .985f, .985f, .99f }, 420, 3, FAM_WHITE, 4, 41, "Carbon, n 2.417. Nothing here is harder." },
    // from here on: only in the cut lab, never sold in the shop
    { "Rock crystal",     1.544f, .013f, { .97f, .97f, .97f }, 0, 9, FAM_WHITE,  0, 43, "Clear quartz. Tidy, quiet, a little sleepy." },
    { "Morganite",        1.585f, .014f, { .97f, .72f, .66f }, 0, 9, FAM_PINK,   0, 43, "Beryl again, in peach." },
    { "Red spinel",       1.718f, .020f, { .94f, .16f, .26f }, 0, 9, FAM_RED,    4, 42, "Passed for ruby in crowns for centuries." },
    { "Blue zircon",      1.950f, .039f, { .36f, .80f, .92f }, 0, 9, FAM_BLUE,   0, 41, "A natural stone with nearly the fire of diamond." },
    { "Tsavorite",        1.740f, .028f, { .16f, .80f, .30f }, 0, 9, FAM_GREEN,  1, 41, "A green garnet from East Africa." },
    { "Demantoid",        1.888f, .057f, { .46f, .84f, .28f }, 0, 9, FAM_GREEN,  1, 41, "Green garnet with more fire than diamond." },
    { "Sphene",           1.950f, .051f, { .84f, .86f, .26f }, 0, 9, FAM_YELLOW, 2, 41, "Titanite. Soft, rare in rings, very lively." },
    { "Sphalerite",       2.370f, .156f, { .97f, .62f, .16f }, 0, 9, FAM_YELLOW, 1, 41, "Zinc ore with three times the fire of diamond." },
    { "Moissanite",       2.650f, .104f, { .97f, .98f, .95f }, 0, 9, FAM_WHITE,  0, 41, "Silicon carbide. First found in a meteor crater." },
    { "Cubic zirconia",   2.160f, .060f, { .985f, .985f, .985f }, 0, 9, FAM_WHITE, 4, 41, "Grown in a skull of its own powder. Very heavy." },
    { "Strontium titanate", 2.410f, .190f, { .98f, .98f, .97f }, 0, 9, FAM_WHITE, 4, 41, "Bends light like diamond, throws color like a disco." },
    { "Synthetic rutile", 2.616f, .280f, { .98f, .95f, .82f }, 0, 9, FAM_WHITE,  0, 41, "Sold as Titania in 1948. The most fire of anything here." },
    { "Fluorite",         1.434f, .007f, { .36f, .86f, .72f }, 0, 9, FAM_GREEN,  4, 45, "Hardly any fire at all. Lenses are made of it." },
    { "Window glass",     1.520f, .010f, { .84f, .95f, .90f }, 0, 9, FAM_WHITE,  0, 44, "What the fakes are made of." },
    { "Lead crystal",     1.620f, .030f, { .97f, .97f, .97f }, 0, 9, FAM_WHITE,  0, 42, "Glass with lead in it: chandeliers and rhinestones." },
    { "Fire opal",        1.450f, .010f, { .98f, .42f, .10f }, 0, 9, FAM_RED,    0, 45, "The clear orange kind, from Mexico." },
    { "Amber",            1.540f, .010f, { .96f, .58f, .12f }, 0, 9, FAM_YELLOW, 0, 43, "Tree resin, very old. Floats in salt water." },
    { "Obsidian",         1.490f, .010f, { .20f, .17f, .16f }, 0, 9, FAM_PURPLE, 0, 44, "Volcanic glass, thin enough to see into." },
    { "Ice",              1.310f, .006f, { .90f, .96f, .98f }, 0, 9, FAM_WHITE,  0, 50, "Bends light so little that most of it falls through." },
    // the second shelf: things that do something odd with light (see matFx)
    { "Alexandrite",      1.746f, .015f, { .22f, .72f, .42f }, 0, 9, FAM_GREEN,  0, 41, "Green by day, red by candle. Try both lights." },
    { "Watermelon",       1.630f, .017f, { .96f, .34f, .52f }, 0, 9, FAM_PINK,   0, 42, "Tourmaline that grew pink first, then green." },
    { "Ametrine",         1.544f, .013f, { .58f, .26f, .84f }, 0, 9, FAM_PURPLE, 0, 43, "Amethyst and citrine in a single crystal." },
    { "Iolite",           1.540f, .017f, { .30f, .30f, .84f }, 0, 9, FAM_BLUE,   0, 43, "Violet one way, straw yellow the other. Turn it." },
    { "Andalusite",       1.640f, .016f, { .60f, .72f, .28f }, 0, 9, FAM_GREEN,  0, 42, "Olive and rust at once, by direction." },
    { "Black opal",       1.440f, .008f, { .34f, .36f, .42f }, 0, 9, FAM_PURPLE, 0, 45, "Stacked glass beads split light into patches." },
    { "Crystal opal",     1.440f, .008f, { .94f, .94f, .92f }, 0, 9, FAM_WHITE,  0, 45, "The same beads in a clear body." },
    { "Moonstone",        1.520f, .012f, { .80f, .84f, .90f }, 0, 9, FAM_WHITE,  0, 44, "Thin layers inside float a blue sheen." },
    { "Labradorite",      1.560f, .012f, { .42f, .44f, .44f }, 0, 9, FAM_BLUE,   0, 43, "Gray, until the angle is right." },
    { "Rutilated quartz", 1.544f, .013f, { .97f, .96f, .93f }, 0, 9, FAM_WHITE,  0, 43, "Golden needles of rutile, sealed inside." },
    { "Goldstone",        1.530f, .010f, { .74f, .34f, .12f }, 0, 9, FAM_RED,    0, 43, "Glass full of tiny copper crystals." },
    { "Paraiba",          1.630f, .017f, { .08f, .88f, .86f }, 0, 9, FAM_BLUE,   0, 42, "Copper-bearing tourmaline. Looks plugged in." },
    { "Benitoite",        1.770f, .046f, { .30f, .46f, .94f }, 0, 9, FAM_BLUE,   0, 41, "California's gem. Glows under black light." },
    { "Uranium glass",    1.530f, .012f, { .80f, .94f, .30f }, 0, 9, FAM_GREEN,  0, 43, "Grandma's candy dish. Try the black light." },
    { "Kunzite",          1.660f, .017f, { .92f, .66f, .90f }, 0, 9, FAM_PINK,   0, 42, "Lilac. Glows orange under black light." },
    { "Moldavite",        1.490f, .010f, { .46f, .66f, .28f }, 0, 9, FAM_GREEN,  0, 44, "Splashed out of Germany by a meteorite." },
    { "Gold",             1.500f, .000f, { .98f, .74f, .30f }, 0, 9, FAM_YELLOW, 0, 41, "Solid, faceted. Check the weight." },
    { "Bismuth",          1.500f, .000f, { .80f, .52f, .74f }, 0, 9, FAM_PINK,   0, 41, "A skin of oxide a few hundred atoms thick." },
    { "Pyrite",           1.500f, .000f, { .80f, .72f, .46f }, 0, 9, FAM_YELLOW, 0, 41, "Fool's gold. Grows its own facets." },
    { "Hematite",         1.500f, .000f, { .34f, .34f, .38f }, 0, 9, FAM_PURPLE, 0, 41, "Iron ore with a black mirror finish." },
    { "Frozen mercury",   1.500f, .000f, { .80f, .82f, .85f }, 0, 9, FAM_WHITE,  0, 41, "Please keep below minus 39 degrees." },
    { "Malachite",        1.850f, .000f, { .12f, .62f, .38f }, 0, 9, FAM_GREEN,  0, 41, "Copper ore, laid down in bands." },
    { "Lapis lazuli",     1.500f, .000f, { .12f, .22f, .74f }, 0, 9, FAM_BLUE,   0, 43, "Ultramarine paint, before the grinding." },
    { "Pearl",            1.530f, .000f, { .94f, .89f, .84f }, 0, 9, FAM_WHITE,  0, 43, "Faceting one is a real thing people do." },
    { "Water",            1.333f, .006f, { .93f, .98f, .99f }, 0, 9, FAM_BLUE,   0, 49, "Hold very still." },
    { "Honey",            1.490f, .010f, { .97f, .62f, .08f }, 0, 9, FAM_YELLOW, 0, 44, "Will not hold an edge for long." },
    { "Cola",             1.345f, .006f, { .46f, .17f, .05f }, 0, 9, FAM_RED,    0, 49, "Flat, unfortunately. That is the joke." },
    { "Gummy candy",      1.500f, .010f, { .97f, .16f, .20f }, 0, 9, FAM_RED,    0, 44, "Cloudy, so light soaks in and wanders." },
    { "Germanium",        4.000f, .020f, { .98f, .58f, .50f }, 0, 9, FAM_RED,    0, 41, "Solid gray to us. This is how infrared sees it." },
    { "Aerogel",          1.020f, .000f, { .985f, .985f, .97f }, 0, 9, FAM_BLUE, 0, 45, "Frozen smoke. Nearly all of it is air." },
    { "Air bubble",       .7500f, .003f, { .99f, .99f, .99f }, 0, 9, FAM_WHITE,  0, 43, "A stone-shaped hole, seen underwater." },
    { "Negative glass",   -1.500f, .013f, { .84f, .78f, .97f }, 0, 9, FAM_PURPLE, 0, 43, "Bends light backward. Not in any shop yet." },
    // the third shelf: crystals people grow, for lasers, optics or passing as diamond
    { "Blue rutile",      2.616f, .280f, { .34f, .56f, .90f }, 0, 9, FAM_BLUE,   0, 41, "Rutile pulled from the furnace short of oxygen." },
    { "Red rutile",       2.616f, .280f, { .92f, .24f, .10f }, 0, 9, FAM_RED,    0, 41, "The same fire, seen through embers." },
    { "Lead molybdate",   2.380f, .200f, { .98f, .93f, .66f }, 0, 9, FAM_YELLOW, 0, 41, "Lab-grown wulfenite. Steers laser beams with sound." },
    { "Lithium niobate",  2.290f, .130f, { .97f, .97f, .94f }, 0, 9, FAM_WHITE,  0, 41, "Sold as Linobate. Also hiding in phone radios." },
    { "Lithium tantalate",2.180f, .087f, { .97f, .97f, .97f }, 0, 9, FAM_WHITE,  0, 41, "Niobate's heavier, calmer cousin." },
    { "Barium titanate",  2.400f, .180f, { .96f, .92f, .82f }, 0, 9, FAM_WHITE,  0, 41, "Found in nearly every circuit, rarely in a ring." },
    { "Potassium tantalate",2.240f, .120f, { .97f, .97f, .97f }, 0, 9, FAM_WHITE, 0, 41, "Rainbows, and a surprising weight." },
    { "Paratellurite",    2.260f, .150f, { .97f, .97f, .92f }, 0, 9, FAM_WHITE,  0, 41, "Tellurium oxide. Splits light hard." },
    { "Yttrium vanadate", 1.990f, .080f, { .97f, .97f, .94f }, 0, 9, FAM_WHITE,  0, 41, "Grown to sort light by polarization." },
    { "Europium vanadate",1.990f, .080f, { .97f, .93f, .90f }, 0, 9, FAM_WHITE,  0, 41, "The red of old color televisions. Try black light." },
    { "YAG",              1.833f, .028f, { .97f, .97f, .97f }, 0, 9, FAM_WHITE,  0, 41, "The fake diamond of 1970. Clean, a little sleepy." },
    { "Cerium YAG",       1.833f, .028f, { .93f, .92f, .16f }, 0, 9, FAM_YELLOW, 0, 41, "The yellow inside every white LED." },
    { "GGG",              1.970f, .045f, { .97f, .96f, .93f }, 0, 9, FAM_WHITE,  0, 41, "Gadolinium garnet. Twice the weight of diamond." },
    { "Zincite",          2.013f, .127f, { .96f, .46f, .07f }, 0, 9, FAM_YELLOW, 0, 41, "Grew by accident in Polish zinc chimneys." },
    { "Zinc selenide",    2.600f, .180f, { .96f, .80f, .16f }, 0, 9, FAM_YELLOW, 0, 41, "The yellow lens in a laser cutter." },
    { "Cadmium sulfide",  2.500f, .200f, { .97f, .42f, .04f }, 0, 9, FAM_RED,    0, 41, "Cadmium yellow paint, as a crystal. Do not lick." },
    { "Gallium phosphide",3.300f, .250f, { .96f, .40f, .10f }, 0, 9, FAM_RED,    0, 41, "What early LEDs were made of. Bends light like mad." },
    { "Bismuth germanate",2.150f, .080f, { .96f, .97f, .97f }, 0, 9, FAM_WHITE,  0, 41, "Flashes when radiation hits it. Used in scanners." },
    { "Green moissanite", 2.650f, .104f, { .34f, .74f, .52f }, 0, 9, FAM_GREEN,  0, 41, "Silicon carbide, before they learned to grow it clear." },
    { "Lavender zirconia",2.160f, .060f, { .74f, .50f, .92f }, 0, 9, FAM_PURPLE, 0, 41, "Cubic zirconia with a pinch of neodymium." },
    { "Neodymium glass",  1.550f, .010f, { .66f, .56f, .92f }, 0, 9, FAM_PURPLE, 0, 43, "Lilac by day, rosy by candle. Real lasers use it." },
    { "Titanium sapphire",1.762f, .018f, { .94f, .34f, .40f }, 0, 9, FAM_PINK,   0, 41, "Makes the shortest laser pulses there are." },
    { "Cobalt spinel",    1.727f, .020f, { .10f, .22f, .92f }, 0, 9, FAM_BLUE,   0, 41, "The blue in old class rings. Hides a red glow." },
    { "Pink lab diamond", 2.417f, .044f, { .97f, .60f, .70f }, 0, 9, FAM_PINK,   0, 41, "Missing atoms make the pink, and an orange glow." },
    // the fourth shelf: what lies about in the ground. The opaque ones wear the patterns in stone.glsl
    { "Banded agate",     1.540f, .000f, { .62f, .34f, .20f }, 0, 9, FAM_RED,    0, 43, "Quartz that lined a bubble in lava, coat by coat." },
    { "Blue lace agate",  1.540f, .000f, { .62f, .74f, .90f }, 0, 9, FAM_BLUE,   0, 43, "The same thing, in sky and cream." },
    { "Crazy lace agate", 1.540f, .000f, { .80f, .60f, .42f }, 0, 9, FAM_YELLOW, 0, 43, "From Mexico. Nobody ironed it." },
    { "Sardonyx",         1.540f, .000f, { .42f, .16f, .12f }, 0, 9, FAM_RED,    0, 43, "Straight bands. Romans carved cameos out of it." },
    { "Moss agate",       1.540f, .000f, { .42f, .62f, .44f }, 0, 9, FAM_GREEN,  0, 43, "Not moss. Iron minerals pretending." },
    { "Carnelian",        1.540f, .010f, { .97f, .46f, .16f }, 0, 9, FAM_RED,    0, 43, "Cloudy orange quartz. Wax never sticks to it." },
    { "Chrysoprase",      1.540f, .010f, { .55f, .93f, .64f }, 0, 9, FAM_GREEN,  0, 43, "Apple green, from a trace of nickel." },
    { "Blue chalcedony",  1.540f, .010f, { .76f, .86f, .97f }, 0, 9, FAM_BLUE,   0, 43, "Fog, if fog were a stone." },
    { "Jade",             1.660f, .012f, { .46f, .84f, .50f }, 0, 9, FAM_GREEN,  0, 42, "Tangled fibers. Tougher than steel to break." },
    { "Rose quartz",      1.544f, .013f, { .97f, .80f, .85f }, 0, 9, FAM_PINK,   0, 43, "Milky pink. Comes in lumps, hardly ever as crystals." },
    { "Smoky quartz",     1.544f, .013f, { .62f, .48f, .36f }, 0, 9, FAM_YELLOW, 0, 43, "Rock crystal, browned by a little radiation." },
    { "Tiger's eye",      1.540f, .000f, { .78f, .50f, .16f }, 0, 9, FAM_YELLOW, 0, 43, "Silky threads turned to stone. Watch the band move." },
    { "Hawk's eye",       1.540f, .000f, { .30f, .44f, .60f }, 0, 9, FAM_BLUE,   0, 43, "Tiger's eye before it rusted." },
    { "Pietersite",       1.540f, .000f, { .40f, .32f, .30f }, 0, 9, FAM_BLUE,   0, 43, "Tiger's eye, shattered and healed. A storm in a stone." },
    { "Turquoise",        1.610f, .000f, { .26f, .76f, .76f }, 0, 9, FAM_BLUE,   0, 42, "With the brown web of the rock it grew in." },
    { "Howlite",          1.590f, .000f, { .92f, .92f, .90f }, 0, 9, FAM_WHITE,  0, 42, "White, gray veins. Often dyed and sold as turquoise." },
    { "Red jasper",       1.540f, .000f, { .66f, .22f, .15f }, 0, 9, FAM_RED,    0, 43, "Quartz full of rust." },
    { "Picture jasper",   1.540f, .000f, { .74f, .54f, .36f }, 0, 9, FAM_YELLOW, 0, 43, "Every slice is a desert with a sky." },
    { "Ocean jasper",     1.540f, .000f, { .46f, .62f, .50f }, 0, 9, FAM_GREEN,  0, 43, "Little balls with rings. Dug at low tide in Madagascar." },
    { "Bloodstone",       1.540f, .000f, { .14f, .34f, .22f }, 0, 9, FAM_GREEN,  0, 43, "Dark green with red drops." },
    { "Rhodonite",        1.730f, .000f, { .84f, .44f, .52f }, 0, 9, FAM_PINK,   0, 42, "Pink, with black manganese in the cracks." },
    { "Rhodochrosite",    1.700f, .000f, { .90f, .52f, .54f }, 0, 9, FAM_PINK,   0, 42, "Cut across a stalactite, it looks like bacon." },
    { "Charoite",         1.550f, .000f, { .50f, .28f, .70f }, 0, 9, FAM_PURPLE, 0, 43, "Swirling violet, from one river in Siberia." },
    { "Sodalite",         1.480f, .000f, { .18f, .26f, .62f }, 0, 9, FAM_BLUE,   0, 44, "Lapis's cousin. Some of it glows orange." },
    { "Larimar",          1.600f, .000f, { .56f, .82f, .88f }, 0, 9, FAM_BLUE,   0, 42, "Light on the floor of a swimming pool." },
    { "Amazonite",        1.530f, .000f, { .36f, .78f, .70f }, 0, 9, FAM_GREEN,  0, 43, "Blue-green feldspar with pale streaks." },
    { "Unakite",          1.590f, .000f, { .58f, .52f, .32f }, 0, 9, FAM_GREEN,  0, 42, "Pistachio and salmon. Granite that got cooked." },
    { "Dalmatian stone",  1.540f, .000f, { .86f, .80f, .70f }, 0, 9, FAM_WHITE,  0, 43, "Good dog." },
    { "Zebra stone",      1.540f, .000f, { .60f, .59f, .57f }, 0, 9, FAM_WHITE,  0, 43, "Black and white, and wavy about it." },
    { "Snowflake obsidian", 1.490f, .000f, { .26f, .26f, .28f }, 0, 9, FAM_PURPLE, 0, 44, "Volcanic glass, slowly turning into crystals." },
    { "Petrified wood",   1.540f, .000f, { .62f, .36f, .20f }, 0, 9, FAM_YELLOW, 0, 43, "A tree, swapped for quartz one cell at a time." },
    { "Ammolite",         1.600f, .000f, { .70f, .56f, .30f }, 0, 9, FAM_RED,    0, 42, "The shell of an ammonite, 70 million years later." },
    { "Your own invention", 2.000f, .100f, { .80f, .62f, .96f }, 0, 9, FAM_WHITE, 0, 41, "Whatever you mixed on the Mix tab." },   // always last; the lab rewrites it, see Mix
};
// what a material does beyond bending and tinting. The numbers match gem.frag; anything from FX_METAL up lets no light in.
enum { FX_NONE, FX_CHANGE, FX_ZONES, FX_PLEO, FX_OPAL, FX_SHEEN, FX_NEEDLES, FX_HAZE, FX_METAL, FX_SOLID };
struct MatFx { int kind; float p; vec3 c2, glow; float split; };   // p: which variant or how strong. c2: the second color. glow: under black light. split: how far apart the two indexes of a doubling crystal are
static MatFx matFx(int m) {
    MatFx f = { FX_NONE, 0, { 1, 1, 1 }, { 0, 0, 0 }, 0 }; auto is = [&](const char* n) { return !strcmp(GEMS[m].name, n); }; auto set = [&](int k, float p, vec3 c) { f.kind = k; f.p = p; f.c2 = c; };
    if (is("Alexandrite")) set(FX_CHANGE, 0, V(.84f, .12f, .30f)); if (is("Watermelon")) set(FX_ZONES, 0, V(.16f, .72f, .30f)); if (is("Ametrine")) set(FX_ZONES, 1, V(.98f, .72f, .16f)); if (is("Iolite")) set(FX_PLEO, 0, V(.90f, .82f, .52f)); if (is("Andalusite")) set(FX_PLEO, 0, V(.82f, .28f, .14f));
    if (is("Black opal")) set(FX_OPAL, 1.5f, V(.012f, .014f, .030f)); if (is("Crystal opal")) set(FX_OPAL, .35f, V(.30f, .32f, .36f)); if (is("Moonstone")) set(FX_SHEEN, 0, V(.34f, .62f, 1.0f)); if (is("Labradorite")) set(FX_SHEEN, 1, V(.2f, .6f, 1)); if (is("Rutilated quartz")) set(FX_NEEDLES, 0, V(1.0f, .66f, .22f));
    if (is("Gummy candy")) set(FX_HAZE, 1.5f, V(.85f, .07f, .08f)); if (is("Aerogel")) set(FX_HAZE, .38f, V(.42f, .62f, 1.0f)); if (is("Gold")) set(FX_METAL, 0, V(1.0f, .60f, .17f)); if (is("Bismuth")) set(FX_METAL, 1, V(.8f, .7f, .75f)); if (is("Pyrite")) set(FX_METAL, 0, V(.74f, .64f, .38f)); if (is("Hematite")) set(FX_METAL, 0, V(.24f, .24f, .27f)); if (is("Frozen mercury")) set(FX_METAL, 0, V(.78f, .79f, .80f));
    if (is("Malachite")) set(FX_SOLID, 0, V(.1f, .5f, .3f)); if (is("Lapis lazuli")) set(FX_SOLID, 1, V(.03f, .07f, .4f)); if (is("Pearl")) set(FX_SOLID, 2, V(.42f, .37f, .33f)); if (is("Goldstone")) set(FX_SOLID, 3, V(.24f, .08f, .02f));
    static const struct { const char* n; int k; float p; vec3 c; } NA[] = { { "Banded agate", FX_SOLID, 4, { .4f, .2f, .1f } }, { "Blue lace agate", FX_SOLID, 5, { .4f, .5f, .7f } }, { "Crazy lace agate", FX_SOLID, 6, { .5f, .3f, .2f } }, { "Sardonyx", FX_SOLID, 7, { .3f, .1f, .1f } }, { "Moss agate", FX_SOLID, 8, { .2f, .3f, .2f } }, { "Carnelian", FX_HAZE, 3, { .74f, .16f, .03f } }, { "Chrysoprase", FX_HAZE, 5, { .18f, .66f, .30f } }, { "Blue chalcedony", FX_HAZE, 3, { .46f, .58f, .82f } }, { "Jade", FX_HAZE, 7, { .11f, .46f, .16f } }, { "Rose quartz", FX_HAZE, 2.2f, { .86f, .54f, .60f } },   // haze above 2: how thick
        { "Tiger's eye", FX_SOLID, 9, { .52f, .25f, .045f } }, { "Hawk's eye", FX_SOLID, 9, { .10f, .19f, .30f } }, { "Pietersite", FX_SOLID, 10, { .2f, .1f, .1f } }, { "Turquoise", FX_SOLID, 11, { .055f, .48f, .47f } }, { "Howlite", FX_SOLID, 12, { .7f, .7f, .7f } }, { "Red jasper", FX_SOLID, 13, { .3f, .05f, .02f } }, { "Picture jasper", FX_SOLID, 14, { .4f, .2f, .1f } }, { "Ocean jasper", FX_SOLID, 15, { .2f, .3f, .2f } }, { "Bloodstone", FX_SOLID, 16, { .02f, .08f, .04f } }, { "Rhodonite", FX_SOLID, 17, { .6f, .2f, .3f } }, { "Rhodochrosite", FX_SOLID, 18, { .7f, .3f, .3f } }, { "Charoite", FX_SOLID, 19, { .2f, .1f, .4f } },
        { "Sodalite", FX_SOLID, 20, { .03f, .06f, .24f } }, { "Larimar", FX_SOLID, 21, { .3f, .6f, .7f } }, { "Amazonite", FX_SOLID, 22, { .1f, .5f, .4f } }, { "Unakite", FX_SOLID, 23, { .3f, .2f, .1f } }, { "Dalmatian stone", FX_SOLID, 24, { .6f, .5f, .4f } }, { "Zebra stone", FX_SOLID, 25, { .3f, .3f, .3f } }, { "Snowflake obsidian", FX_SOLID, 26, { .1f, .1f, .1f } }, { "Petrified wood", FX_SOLID, 27, { .3f, .1f, .05f } }, { "Ammolite", FX_SOLID, 28, { .4f, .3f, .1f } } }; for (auto& a : NA) if (is(a.n)) set(a.k, a.p, a.c); if (is("Sodalite")) f.glow = V(.85f, .32f, .05f);
    static const struct { const char* n; vec3 g; } GL[] = { { "Diamond", { .05f, .14f, .55f } }, { "Ruby", { 1.5f, .05f, .10f } }, { "Red spinel", { 1.1f, .05f, .08f } }, { "Alexandrite", { .75f, .03f, .06f } }, { "Emerald", { .16f, .02f, .02f } }, { "Fluorite", { .16f, .22f, 1.7f } }, { "Amber", { .22f, .50f, .60f } }, { "Lead crystal", { .06f, .12f, .42f } }, { "Benitoite", { .25f, .60f, 2.0f } }, { "Uranium glass", { .30f, 2.1f, .14f } }, { "Kunzite", { 1.5f, .50f, .10f } }, { "Crystal opal", { .24f, .60f, .34f } }, { "Sphalerite", { .60f, .24f, .02f } }, { "Pearl", { .20f, .26f, .50f } }, { "Honey", { .18f, .30f, .12f } } };
    static const struct { const char* n; vec3 g; } GL2[] = { { "Europium vanadate", { 2.0f, .12f, .05f } }, { "Cerium YAG", { 1.1f, 1.5f, .08f } }, { "Bismuth germanate", { .30f, .95f, .90f } }, { "Cobalt spinel", { 1.3f, .05f, .05f } }, { "Pink lab diamond", { 1.6f, .42f, .08f } } };
    static const struct { const char* n; float s; } SP[] = { { "Synthetic rutile", .287f }, { "Blue rutile", .287f }, { "Red rutile", .287f }, { "Moissanite", .043f }, { "Green moissanite", .043f }, { "Blue zircon", .059f }, { "Sphene", .120f }, { "Peridot", .036f }, { "Lead molybdate", -.100f }, { "Lithium niobate", -.086f }, { "Barium titanate", -.060f }, { "Paratellurite", .150f }, { "Yttrium vanadate", .220f }, { "Europium vanadate", .220f }, { "Zincite", .016f }, { "Cadmium sulfide", .018f }, { "Benitoite", .047f } };
    if (is("Neodymium glass")) set(FX_CHANGE, 0, V(.94f, .50f, .66f)); for (auto& s : SP) if (is(s.n)) f.split = s.s;
    for (auto& g : GL2) if (is(g.n)) f.glow = g.g; for (auto& g : GL) if (is(g.n)) f.glow = g.g; return f;
}
static MatFx& fxOf(int m) { static MatFx T[sizeof GEMS / sizeof GEMS[0]]; static bool made = false; if (!made) { for (int i = 0; i < (int)(sizeof GEMS / sizeof GEMS[0]); i++) T[i] = matFx(i); made = true; } return T[m]; }
static bool opaque(int m) { return fxOf(m).kind >= FX_METAL; }
static const int NGEM = 13, NMAT = sizeof GEMS / sizeof GEMS[0], MIX = NMAT - 1, NATURAL = 88;   // NATURAL: where the fourth shelf starts. the shop's stones, everything the lab can cut, and the one you invent yourself
static const float DENSITY[] = { 2.65f, 2.65f, 4.05f, 3.55f, 3.34f, 2.72f, 3.06f, 2.72f, 4.00f, 4.00f, 3.35f, 4.00f, 3.52f, 2.65f, 2.75f, 3.60f, 4.69f, 3.61f, 3.84f, 3.53f, 4.09f, 3.22f, 5.80f, 5.13f, 4.25f, 3.18f, 2.50f, 3.60f, 2.00f, 1.08f, 2.40f, .917f,
    3.73f, 3.06f, 2.65f, 2.61f, 3.15f, 2.10f, 2.10f, 2.56f, 2.69f, 2.65f, 2.60f, 3.06f, 3.65f, 2.80f, 3.18f, 2.35f, 19.3f, 9.78f, 5.00f, 5.26f, 14.2f, 3.90f, 2.75f, 2.70f, 1.00f, 1.42f, 1.04f, 1.35f, 5.32f, .10f, .0012f, 2.50f,
    4.25f, 4.25f, 6.70f, 4.64f, 7.46f, 6.02f, 7.01f, 6.00f, 4.24f, 4.24f, 4.55f, 4.55f, 7.08f, 5.68f, 5.27f, 4.82f, 4.14f, 7.13f, 3.22f, 5.80f, 2.80f, 3.98f, 3.64f, 3.52f,
    2.60f, 2.60f, 2.60f, 2.60f, 2.60f, 2.60f, 2.60f, 2.60f, 3.33f, 2.65f, 2.65f, 2.65f, 2.65f, 2.60f, 2.76f, 2.58f, 2.65f, 2.60f, 2.60f, 2.61f, 3.60f, 3.60f, 2.60f, 2.28f, 2.80f, 2.56f, 2.90f, 2.60f, 2.70f, 2.45f, 2.60f, 2.75f, 4.00f };   // grams per cubic centimeter
static_assert(sizeof DENSITY / sizeof DENSITY[0] == NMAT, "every material needs a density");

static const int MAXPL = 96;
struct Stone { int n, species; float pl[MAXPL][4]; float rough[MAXPL]; };
struct Poly { int id; std::vector<vec3> p; };
static vec3 plN(const Stone& s, int i) { return V(s.pl[i][0], s.pl[i][1], s.pl[i][2]); }
static bool addPlane(Stone& s, vec3 n, float d, float rough) { if (s.n >= MAXPL) return false; s.pl[s.n][0] = n.x; s.pl[s.n][1] = n.y; s.pl[s.n][2] = n.z; s.pl[s.n][3] = d; s.rough[s.n++] = rough; return true; }
static void clipPoly(std::vector<vec3>& p, vec3 n, float d) { static thread_local std::vector<vec3> q; q.clear(); size_t k = p.size(); for (size_t i = 0; i < k; i++) { vec3 a = p[i], b = p[(i + 1) % k]; float da = dot(n, a) - d, db = dot(n, b) - d; if (da <= 0) q.push_back(a); if ((da < 0 && db > 0) || (da > 0 && db < 0)) q.push_back(a + (b - a) * (da / (da - db))); } p.swap(q); }
static void buildPolys(const Stone& s, std::vector<Poly>& out) {
    out.clear(); for (int i = 0; i < s.n; i++) { vec3 n = plN(s, i), a = norm(cross(n, fabsf(n.z) > .8f ? V(1, 0, 0) : V(0, 0, 1))), b = cross(n, a), c = n * s.pl[i][3]; Poly P; P.id = i; P.p = { c + (a + b) * 5, c + (b - a) * 5, c - (a + b) * 5, c + (a - b) * 5 };
        for (int j = 0; j < s.n && P.p.size() > 2; j++) if (j != i) clipPoly(P.p, plN(s, j), s.pl[j][3] + 1e-6f); if (P.p.size() > 2) out.push_back(P); }
}
static float support(const Stone& s, vec3 n) { std::vector<Poly> P; buildPolys(s, P); float d = -9; for (auto& p : P) for (vec3 v : p.p) d = tmax(d, dot(v, n)); return d; }
static float polyArea(const Poly& p) { vec3 a = V(0, 0, 0); for (size_t i = 2; i < p.p.size(); i++) a += cross(p.p[i - 1] - p.p[0], p.p[i] - p.p[0]); return len(a) * .5f; }
static void prune(Stone& s, int keep = -1) { std::vector<Poly> P; buildPolys(s, P); bool live[MAXPL] = { false }; for (auto& p : P) if (polyArea(p) > 1e-6f) live[p.id] = true; int k = 0; for (int i = 0; i < s.n; i++) if (live[i] || i == keep) { memmove(s.pl[k], s.pl[i], 16); s.rough[k++] = s.rough[i]; } s.n = k; }

// ---------------------------------------------------------------- cut diagrams
enum { CUT_ROSE, CUT_SINGLE, CUT_STEP, CUT_TRILL, CUT_ROUND, NCUT };
static const char* CUT_NAME[NCUT] = { "Rose cut", "Single cut", "Step cut", "Trilliant", "Round brilliant" };
static const char* CUT_FACT[NCUT] = { "Flat back, domed top. Candlelight, 1700s.", "Eight below, eight above, one table.", "Long flat steps. Shows color, hides nothing.", "Three sides, sharp and loud.", "Fifty-six facets and a table. The full argument." };
static const float CUT_MUL[NCUT] = { 1.0f, 1.1f, 1.4f, 1.5f, 2.1f };
struct Facet { float az, rho, z; };                                // azimuth, and a point the facet passes through: radius rho at height z (its own side counted positive)
struct Tier { const char* name; int side; float ang; std::vector<Facet> f; };   // side: -1 pavilion, 0 girdle, 1 crown
static vec3 facetN(int side, float ang, float az) { float t = ang * PI / 180; if (side == 0) return V(cosf(az), sinf(az), 0); return V(sinf(t) * cosf(az), sinf(t) * sinf(az), side * cosf(t)); }
static float facetD(int side, float ang, const Facet& f) { float t = ang * PI / 180; if (side == 0) return f.rho; return f.rho * sinf(t) + f.z * cosf(t); }
static const float GZ = .035f;
static void cutDiagram(int cut, int species, std::vector<Tier>& T) {
    T.clear(); float P = (float)GEMS[species].pav; auto fan = [&](const char* nm, int side, float ang, int n, float off, float rho, float z) { Tier t; t.name = nm; t.side = side; t.ang = ang; for (int i = 0; i < n; i++) { Facet f = { (i + off) * TAU / n, rho, z }; t.f.push_back(f); } T.push_back(t); };
    auto tn = [](float a) { return tanf(a * PI / 180); };
    if (cut == CUT_ROSE) { fan("Girdle", 0, 90, 12, 0, 1, 0); fan("Flat back", -1, 0, 1, 0, 0, .10f); fan("Lower dome", 1, 52, 12, 0, 1, GZ); fan("Upper dome", 1, 28, 6, .5f, .72f, GZ + .28f * tn(52)); }
    if (cut == CUT_SINGLE) { fan("Girdle", 0, 90, 16, 0, 1, 0); fan("Pavilion", -1, P, 8, 0, 1, GZ); fan("Crown", 1, 35, 8, 0, 1, GZ); fan("Table", 1, 0, 1, 0, 0, GZ + .40f * tn(35)); }
    if (cut == CUT_ROUND) { fan("Girdle", 0, 90, 16, .5f, 1, 0); fan("Pavilion mains", -1, P, 8, 0, 1, GZ); fan("Lower halves", -1, P + 2, 16, .5f, .985f, GZ); fan("Crown mains", 1, 34, 8, 0, 1, GZ); fan("Upper halves", 1, 40, 16, .5f, .985f, GZ); fan("Table", 1, 0, 1, 0, 0, GZ + .44f * tn(34)); fan("Stars", 1, 22, 8, .5f, .570f, GZ + .44f * tn(34)); }
    if (cut == CUT_TRILL) {
        Tier g; g.name = "Girdle"; g.side = 0; g.ang = 90; for (int i = 0; i < 3; i++) { Facet a = { i * TAU / 3, .62f, 0 }, b = { (i + .5f) * TAU / 3, 1.0f, 0 }; g.f.push_back(a); g.f.push_back(b); } T.push_back(g);
        auto wings = [&](const char* nm, int side, float ang, float rho) { Tier t; t.name = nm; t.side = side; t.ang = ang; for (int i = 0; i < 3; i++) for (int k = -1; k <= 1; k += 2) { Facet f = { (i + .5f) * TAU / 3 + k * .30f, rho, GZ }; t.f.push_back(f); } T.push_back(t); };
        fan("Pavilion sides", -1, 50, 3, 0, .62f, GZ); wings("Pavilion wings", -1, P - 1, .90f); fan("Crown sides", 1, 38, 3, 0, .62f, GZ); wings("Crown wings", 1, 31, .90f); fan("Table", 1, 0, 1, 0, 0, GZ + .20f);
    }
    if (cut == CUT_STEP) {
        static const float D[8] = { .74f, 1.06f, 1.0f, 1.06f, .74f, 1.06f, 1.0f, 1.06f }; Tier g; g.name = "Girdle"; g.side = 0; g.ang = 90; for (int i = 0; i < 8; i++) { Facet f = { i * TAU / 8, D[i], 0 }; g.f.push_back(f); } T.push_back(g);
        auto step = [&](const char* nm, int side, float ang, float inset, float z) { Tier t; t.name = nm; t.side = side; t.ang = ang; for (int i = 0; i < 8; i++) { Facet f = { i * TAU / 8, D[i] - inset, z }; t.f.push_back(f); } T.push_back(t); };
        step("Pavilion step 1", -1, P + 14, 0, GZ); step("Pavilion step 2", -1, P, .20f, GZ + .20f * tn(P + 14)); step("Crown step 1", 1, 46, 0, GZ); step("Crown step 2", 1, 32, .13f, GZ + .13f * tn(46)); fan("Table", 1, 0, 1, 0, 0, GZ + .13f * tn(46) + .17f * tn(32));
    }
}
static Stone idealStone(int cut, int species, float rough = 0) { Stone s = {}; s.species = species; std::vector<Tier> T; cutDiagram(cut, species, T); for (auto& t : T) for (auto& f : t.f) addPlane(s, facetN(t.side, t.ang, f.az), facetD(t.side, t.ang, f), rough); prune(s); return s; }
static Stone roughCrystal(int species, u32 seed) {   // the shape the mineral really grows in, a little battered, big enough to hold the finished stone
    Stone s = {}; s.species = species; u32 r = seed * 2654435761u + 99; rnd32(r); auto P = [&](vec3 n, float d) { vec3 j = V(rnd01(r) - .5f, rnd01(r) - .5f, rnd01(r) - .5f) * .05f; addPlane(s, norm(norm(n) + j), d * (1 + .06f * rnd01(r)), .95f); };
    switch (GEMS[species].habit) {
    case 0: for (int i = 0; i < 6; i++) { float a = i * PI / 3; P(V(cosf(a), sinf(a), 0), 1.08f); P(V(cosf(a) * .78f, sinf(a) * .78f, .62f), 1.28f); P(V(cosf(a) * .78f, sinf(a) * .78f, -.62f), 1.42f); } break;     // hexagonal prism with a point: quartz, beryl
    case 1: for (int a = 0; a < 3; a++) for (int k = 0; k < 4; k++) { float p = k & 1 ? 1.f : -1.f, q = k & 2 ? 1.f : -1.f; P(a == 0 ? V(p, q, 0) : a == 1 ? V(p, 0, q) : V(0, p, q), 1.14f); } break;                       // rhombic dodecahedron: garnet
    case 2: for (int i = 0; i < 4; i++) { float a = i * PI / 2; P(V(cosf(a), sinf(a), 0), 1.10f); P(V(cosf(a + .785f), sinf(a + .785f), 0), 1.18f); P(V(cosf(a), sinf(a), .9f), 1.30f); P(V(cosf(a), sinf(a), -.9f), 1.36f); } break;   // orthorhombic: olivine, zoisite
    case 3: for (int i = 0; i < 6; i++) { float a = i * PI / 3; P(V(cosf(a), sinf(a), .22f), 1.10f); P(V(cosf(a), sinf(a), -.22f), 1.10f); } P(V(0, 0, 1), 1.0f); P(V(0, 0, -1), 1.15f); break;                          // corundum barrel
    default: for (int k = 0; k < 8; k++) P(V(k & 1 ? 1.f : -1.f, k & 2 ? 1.f : -1.f, k & 4 ? 1.f : -1.f), 1.13f); break;                                                                                                     // diamond octahedron
    }
    prune(s); return s;
}
// how much of the light falling on the crown comes back out of it, traced through the stone as cut
static float lightReturn(const Stone& s) {
    float sum = 0; int cnt = 0; float n = GEMS[s.species].n; for (int y = 0; y < 22; y++) for (int x = 0; x < 22; x++) {
        vec3 d = norm(V(.05f, .03f, -1)), p = V((x - 10.5f) / 11.f, (y - 10.5f) / 11.f, 0) - d * 4; float t0 = -1e9f, t1 = 1e9f; int hit = -1; for (int i = 0; i < s.n; i++) { vec3 N = plN(s, i); float dn = dot(N, d), q = s.pl[i][3] - dot(N, p); if (fabsf(dn) < 1e-7f) { if (q < 0) { t0 = 1; t1 = 0; } continue; } float t = q / dn; if (dn < 0) { if (t > t0) { t0 = t; hit = i; } } else t1 = tmin(t1, t); }
        if (t0 > t1 || hit < 0) continue; cnt++; p += d * t0; auto refr = [](vec3 I, vec3 N, float e, vec3& o) { float c = -dot(N, I), k = 1 - e * e * (1 - c * c); if (k < 0) return false; o = I * e + N * (e * c - sqrtf(k)); return true; }; vec3 o; if (!refr(d, plN(s, hit), 1 / n, o)) continue; d = o; float a = 1;
        for (int b = 0; b < 8 && a > .02f; b++) { float t = 1e9f; int h = -1; for (int i = 0; i < s.n; i++) { float dn = dot(plN(s, i), d); if (dn > 1e-6f) { float q = tmax(0.f, (s.pl[i][3] - dot(plN(s, i), p)) / dn); if (q < t) { t = q; h = i; } } } if (h < 0) break; p += d * t; vec3 N = plN(s, h); if (refr(d, -N, n, o)) { if (o.z > .15f) sum += a * .93f; a *= .07f; } d = d - N * (2 * dot(d, N)); }
    }
    return cnt ? sum / cnt : 0;
}
static vec3 absorbOf(vec3 t) { return V(-logf(t.x), -logf(t.y), -logf(t.z)) * .62f; }
static vec3 gemAbsorb(int sp) { vec3 t = GEMS[sp].tint; return V(-logf(t.x), -logf(t.y), -logf(t.z)) * .62f; }
// for the traced stone in the cut lab: how the index runs with wavelength, and which wavelengths are swallowed
struct Optics { float S, C, band[3][3]; };
static Optics opticsOf(int m) {
    Optics o = {}; const float n = fabsf(GEMS[m].n), want = GEMS[m].disp; const float D = .5893f * .5893f, F = .4308f * .4308f, H = .6867f * .6867f; float lo = 0, hi = .15f;   // one resonance in the ultraviolet, placed so that n and the spread between violet and red both come out as listed
    auto at = [&](float C, float l2) { float S = (n * n - 1) * (D - C) / D; return sqrtf(tmax(.01f, 1 + S * l2 / (l2 - C))); }; for (int i = 0; i < 40; i++) { float C = (lo + hi) / 2; if (fabsf(at(C, F) - at(C, H)) < want) lo = C; else hi = C; } o.C = want > 0 ? lo : 0; o.S = (n * n - 1) * (D - o.C) / D;
    static const struct { const char* n; float b[3][3]; } B[] = {   // center and width in nanometers, and strength across one radius
        { "Ruby", { { 415, 42, 2.4f }, { 550, 42, 2.0f }, { 480, 34, 1.2f } } }, { "Red spinel", { { 410, 48, 2.0f }, { 540, 46, 1.9f }, { 480, 30, .6f } } }, { "Emerald", { { 430, 32, 1.1f }, { 610, 45, 1.1f } } }, { "Sapphire", { { 575, 50, 1.1f }, { 700, 50, .7f }, { 450, 8, .25f } } }, { "Alexandrite", { { 422, 36, 1.9f }, { 576, 36, 2.3f } } },
        { "Amethyst", { { 540, 48, .85f } } }, { "Garnet", { { 505, 45, 1.6f }, { 575, 30, 1.4f }, { 420, 40, 1.4f } } }, { "Peridot", { { 400, 50, 1.1f }, { 650, 50, .35f } } }, { "Cobalt spinel", { { 545, 22, 1.2f }, { 585, 22, 1.6f }, { 630, 20, 1.4f } } }, { "Neodymium glass", { { 583, 7, 3.0f }, { 526, 6, 1.0f }, { 740, 10, 1.5f } } },
        { "Lavender zirconia", { { 583, 7, 1.6f }, { 526, 6, .6f }, { 560, 40, .25f } } }, { "Titanium sapphire", { { 490, 45, .9f }, { 550, 35, .45f } } }, { "Tanzanite", { { 590, 45, .8f }, { 530, 30, .45f } } }, { "Kunzite", { { 540, 45, .22f } } }, { "Paraiba", { { 700, 70, 1.6f } } }, { "Uranium glass", { { 420, 25, 1.0f } } },
        { "Cerium YAG", { { 455, 28, 2.2f } } }, { "Tsavorite", { { 430, 30, 1.3f }, { 605, 35, 1.2f } } }, { "Blue zircon", { { 640, 70, .6f }, { 653, 4, .5f } } }, { "Pink lab diamond", { { 550, 45, .35f }, { 637, 3, .4f } } }, { "Aquamarine", { { 750, 110, .55f } } } };
    for (auto& b : B) if (!strcmp(b.n, GEMS[m].name)) memcpy(o.band, b.b, sizeof o.band); return o;
}
static bool g_mixed;   // the invented material has changed since it was last drawn
static void drawStoneP(FrameDesc& F, const Stone& s, const std::vector<Poly>& P, const X3& x, float size, int hl = -1, float glow = 0, float dirt = 0) {   // with its facets already worked out
    GemInst g; int gi = (int)F.gems.size(), base = (int)F.planes.size() / 8; vec3 ab = gemAbsorb(s.species); const MatFx& fx = fxOf(s.species); vec3 c2 = fx.kind >= FX_CHANGE && fx.kind <= FX_PLEO ? absorbOf(fx.c2) : fx.c2;
    if (fx.kind == FX_CHANGE) ab = mix(ab, c2, F.light == 2 ? 1.f : 0.f);   // warm light brings out the second color
    g.fx[0] = (float)fx.kind; g.fx[1] = fx.p; g.fx[2] = fx.split; g.fx[3] = 0; g.c2[0] = c2.x; g.c2[1] = c2.y; g.c2[2] = c2.z; g.c2[3] = 0; g.gl[0] = fx.glow.x; g.gl[1] = fx.glow.y; g.gl[2] = fx.glow.z; g.gl[3] = 0;
    g.r0[0] = x.x.x; g.r0[1] = x.y.x; g.r0[2] = x.z.x; g.r0[3] = x.p.x; g.r1[0] = x.x.y; g.r1[1] = x.y.y; g.r1[2] = x.z.y; g.r1[3] = x.p.y; g.r2[0] = x.x.z; g.r2[1] = x.y.z; g.r2[2] = x.z.z; g.r2[3] = x.p.z;
    g.ab[0] = ab.x; g.ab[1] = ab.y; g.ab[2] = ab.z; g.ab[3] = GEMS[s.species].n; g.info[0] = (float)s.n; g.info[1] = (float)base; g.info[2] = GEMS[s.species].disp; g.info[3] = size; g.ex[0] = (float)hl; g.ex[1] = glow; g.ex[2] = dirt; g.ex[3] = 0;
    { static Optics T[NMAT]; static bool known[NMAT]; if (g_mixed && s.species == MIX) { known[MIX] = false; g_mixed = false; } if (!known[s.species]) { T[s.species] = opticsOf(s.species); known[s.species] = true; } const Optics& o = T[s.species]; float reach = 0; for (auto& p : P) for (vec3 v : p.p) reach = tmax(reach, len(v)); g.sell[0] = o.S; g.sell[1] = o.C; g.sell[2] = GEMS[s.species].n < 0 ? -1.f : 1.f; g.sell[3] = reach; for (int i = 0; i < 3; i++) { for (int k = 0; k < 3; k++) g.band[i][k] = o.band[i][k]; g.band[i][3] = 0; } }
    F.gems.push_back(g);
    for (int i = 0; i < s.n; i++) { for (int k = 0; k < 4; k++) F.planes.push_back(s.pl[i][k]); F.planes.push_back(s.rough[i]); F.planes.push_back(0); F.planes.push_back(0); F.planes.push_back(0); }
    for (auto& p : P) { auto Q = [&](vec3 v) { return MB::raw(v, V(0, 0, 1), V(1, 1, 1), 0, 0, 0, 0, (float)gi, (float)p.id); }; for (size_t i = 2; i < p.p.size(); i++) { F.gem.push_back(Q(p.p[0])); F.gem.push_back(Q(p.p[i - 1])); F.gem.push_back(Q(p.p[i])); } }
}
static void drawStone(FrameDesc& F, const Stone& s, const X3& x, float size, int hl = -1, float glow = 0, float dirt = 0) { static std::vector<Poly> P; buildPolys(s, P); drawStoneP(F, s, P, x, size, hl, glow, dirt); }

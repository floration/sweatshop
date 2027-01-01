// draw.h - how things get colored: fills for shapes and letters, backgrounds, flames, fonts and word art
#pragma once
#include "gif.h"

enum { F_CLIP, F_FLAT, F_GRAD, F_BEVEL, F_CHROME, F_GOLD, F_LIQUID, F_GEL, F_NEON, F_LINE, F_INK, F_HALFTONE, F_DITHER, F_GLITTER, F_CRAYON, F_HOLO, F_RAINBOW, F_FIRE, F_ICE, F_BLOOD, F_MARBLE, F_STRIPES, F_CHECK, F_LEOPARD, F_SPACE, F_MATRIX, F_STATIC,
       F_DOTS, F_ZIGZAG, F_ZEBRA, F_TIGER, F_CAMO, F_BRICK, F_PLAID, F_HEARTS, F_STARP, F_FLOWERP, F_HONEY, F_HOUND, F_MAZE, F_CIRCUIT, F_WATER, F_PLASMA, F_OPART, F_BARS,
       F_WOODG, F_STONE, F_COPPER, F_ROSEG, F_SLIME, F_LAVA, F_SUNSET, F_CANDY, F_DFADE, F_MOSAIC, F_GLASS, F_PEARL, F_SCANF, F_XRAY, F_FUR, F_SNOWCAP, F_BRUSHED, F_OIL, F_KNITF, F_EMBER, F_BLOCKF, F_LAVALAMP, F_COW, F_GIRAFFE, F_SNAKE, F_DISCO, F_BOLTS, F_TRUCHET, F_SPLATS, F_POOL,
       F_STIPPLEF, F_WORN, F_PIXEDGE, F_INLINE, F_SHARDS, F_HATCHF, F_AIRBRUSH, F_BLACKLIGHT, F_SPLITF, F_SPEEDF, F_SEVENTYF, F_HARLEQF, F_QUARTERF, F_SPIKEF, F_HALFWAVEF, F_DRIPF, F_SYMBOLF, F_FLAMEF, F_EYEF, F_DOMEF, F_TWISTF, F_DRAPEF, F_MEDALF, F_BURSTF,
       F_ECHO, F_MISPRINT, F_FLASH, F_COMIC, F_NIGHTCUT, F_WOVEN, F_MESH, F_GLOWGRAIN, F_LABYF, F_WORMF, F_CELLF, F_KRACKF, F_LATTICEF, F_STEPF, F_DAISYF, F_SCATTERF, F_LEDF, F_SPECTRUMF, F_HEXSTARF, F_COILF, F_EARF, F_FACETF, F_MINIMAZEF, F_TENDRILF,
       F_STICKER, F_MARKER, F_TWOTONE, F_GUMSHADE, F_DUSTPIX, F_WOBBLE, F_SMILEF, F_FACEF, F_TOOTHF, F_SCALLOPF, F_GEOMIXF, F_ARCF, F_GEESEF, F_LEAFSTEMF, F_MOSAICF, F_BEADF, F_SQUIGGLEF, F_CHARTF, F_HATCHBLOCKF, F_PIEF, F_GOOGLYF, F_WIGGLEF,
       F_THROWUP, F_GRAINF, F_SKETCH, F_SOFTTOY, F_SPRAYF, F_SKINF, F_MOIREF, F_WIREBODY, F_DOODLEF, F_INKSTARF, F_BUBBLEF, F_TOYF, F_TUBEF, F_BLOBF, F_BLOCKCLOUDF, F_CRASHF, F_SMEARF, F_ATOMF, F_BOOMERF, F_ATOMWINF, F_STRINGF, F_PAINTDRIPF, F_TALLYF,
       F_DARKCHROME, F_CANDYCHROME, F_BICPEN, F_FLATTIP, F_ADDOTS, F_DUOLINE, F_ENGRAVED, F_HOTRODF, F_LIQUIDBG, F_SPARKF, F_THORNF, F_POINTYF, F_HANDTAGF, F_ADSF, F_COINF, F_TAPEF, F_WARNF, F_ORBITF, F_FATSTARF, F_LETTERF, F_TRIBALF, F_BARBEDF, F_MAILF, F_MOLECULEF, F_PULSEF, F_FOILF,
       F_NEEDLE, F_ETCHING, F_KNIFE, F_MARKERART, F_PENCILART, F_AIRART, F_SCREEN, F_RENDER, F_GOUACHE, F_XEROX, F_PENART, F_ONEINK, F_COUNT };
static const char* const F_NAMES[] = { "clipart", "flat", "gradient", "bevel", "chrome", "gold", "liquid metal", "gel", "neon", "line art", "woodcut", "halftone", "1-bit dither", "glitter", "crayon", "hologram", "rainbow", "fire", "ice", "blood", "marble", "stripes", "checker", "leopard", "space", "code rain", "static",
    "polka dots", "zigzag", "zebra", "tiger", "camo", "bricks", "plaid", "heart print", "star print", "flower print", "honeycomb", "houndstooth", "maze", "circuit", "water", "plasma", "op art", "color bars",
    "wood", "stone", "copper", "rose gold", "slime", "lava", "sunset", "candy cane", "dithered fade", "mosaic", "stained glass", "pearl", "scanlines", "x-ray", "fur", "snow cap", "brushed steel", "oil slick", "knitted", "embers", "toy bricks", "lava lamp", "cow print", "giraffe print", "snakeskin", "disco tiles", "bolt print", "loops", "paint splats", "swimming pool",
    "stippled", "worn ink", "pixel edge", "inline", "shards", "cross-hatched", "airbrush", "black light paint", "cut-up", "speed lines", "seventies bands", "harlequin", "quarter circles", "spikes", "halftone waves", "rainbow drips", "symbols", "flame rows", "rows of eyes", "half suns", "twisted squares", "draped stripes", "medallions", "starbursts",
    "echo rings", "misprint", "tattoo flash", "comic ink", "night cut", "woven", "wire mesh", "glow grain", "labyrinth", "worms", "cell net", "space crackle", "lattice", "stairs", "daisies", "loose pixels", "led readout", "spectrum grid", "hexagon stars", "scaly coils", "cat ears", "facets", "pixel maze", "tendrils",
    "sticker", "marker pen", "two-tone", "chewing gum", "pixel dust", "wobbly rings", "smiley rows", "little faces", "teeth", "scallops", "toy tiles", "corner arcs", "flying geese", "leaf stems", "tiny tiles", "bead curtain", "squiggles", "shape chart", "marker blocks", "quarter pies", "googly eyes", "wobbly net",
    "bubble letter", "grainy glow", "scratched ink", "soft toy", "spray fade", "skin lines", "moire bands", "wire body", "pen signs", "ink stars", "bubble wall", "toy pieces", "toy tubes", "blob chains", "block clouds", "crash text", "scan smear", "atomic stars", "boomerangs", "tv windows", "string art", "paint drips", "tally marks",
    "dark chrome", "candy chrome", "ballpoint", "flat marker", "ad dots", "double outline", "engraved", "hot rod", "liquid chrome", "chrome sparkles", "thorn lace", "pointy esses", "hand tags", "small ads", "hypno coins", "measuring tapes", "warning signs", "orbit logos", "fat stars", "letter blocks", "tribal claws", "barbed wire", "chain mail", "molecules", "heartbeat", "holo foil",
    "needle and ink", "etching", "woodblock print", "marker drawing", "pencil drawing", "airbrush painting", "screen print", "cd-rom render", "gouache", "photocopy", "pen drawing", "one-ink flash" };
enum { B_NONE, B_SOLID, B_GRAD, B_STARS, B_MARBLE, B_CLOUDS, B_GRID, B_CHECKER, B_STRIPES, B_HALFTONE, B_PLASMA, B_BURST, B_STATIC, B_MATRIX, B_BUBBLES, B_SWIRL, B_LEOPARD, B_WATER, B_CIRCUIT, B_CAMO, B_STEEL, B_PAPER, B_GRAPH, B_WARP, B_TUNNEL, B_CONFETTI, B_BRICK, B_FIRE, B_RIBBONS, B_CONTOUR, B_OPART, B_PLAID, B_HEARTS,
       B_DOTS, B_ZIGZAG, B_SCALES, B_HONEY, B_ZEBRA, B_TIGER, B_WOOD, B_SUNSET, B_CITY, B_MOUNT, B_SEA, B_RAIN, B_SNOW, B_LIGHTNING, B_GALAXY, B_MAZE, B_BLOCKS, B_ARGYLE, B_HOUND, B_BARS, B_BULLSEYE, B_MOIRE, B_BASKET, B_STARP, B_TERRAZZO,
       B_LAVA, B_MEADOW, B_EMBOSS, B_FLOWERP, B_PLATE, B_CURTAIN, B_BOKEH, B_DAMASK, B_BLUEPRINT, B_NOTEBOOK, B_PUZZLE, B_RIPPLES, B_DIGICAMO, B_EYES, B_FENCE, B_DENIM, B_CORK, B_VHS, B_SPOTS, B_LEDS, B_FLOOR, B_KALEIDO,
       B_AURORA, B_DISCO, B_ISO, B_COW, B_GIRAFFE, B_TRUCHET, B_LAVALAMP, B_POOL, B_CHALK, B_NEWSPRINT, B_STAVES, B_HYPNOSQ, B_BOLTS, B_SPLATS, B_SNAKE, B_RADAR, B_GLITTERBG, B_TROPIC, B_SYNTHSUN, B_CHECKWAVE,
       B_P0, B_PGRAY = B_P0, B_PBOXES, B_PCARGO, B_PBUTTONS, B_PCOBBLE, B_PWHEEL, B_PCRITTER, B_PDAISY, B_PDIAMOND, B_PDIZZY, B_PKEY, B_PSTAIRS, B_PPAISLEY, B_PQUILT, B_PROUND, B_PDOG, B_PTHATCH, B_PTULIP, B_PWAFFLE, B_PSAILS, B_PGINGHAM, B_PPLUS, B_PWEAVE, B_PPAWS,
       B_RIVETS, B_RINGS, B_PARQUET, B_BUBWALL, B_GREEK, B_BIGHOUND, B_PINSTRIPE, B_STRAW, B_CUBES, B_CLAY, B_PYRAMID, B_DOTWAVE, B_LINKS, B_GOLDW, B_SAND, B_KNIT, B_PAVERS, B_FOREST, B_PLASTER, B_SETUPKEYS, B_SETUPBLOCKS, B_SETUPFADE, B_WINSKY, B_WINAQUA, B_RUG, B_ARCHES, B_CASTLE, B_LEAVES, B_FLOCK,
       B_FLYWIN, B_PIPES, B_MYSTIFY, B_MAZE3D, B_DEFRAG, B_MINES, B_CARDBACK, B_CUP, B_ARCADE, B_BUSSEAT, B_FOIL, B_GRANITE, B_TIEDYE, B_DROPS, B_VGA,
       B_N0, B_CORRIDOR = B_N0, B_SPIKES, B_BULGE, B_DRAPES, B_TWIST, B_CHAMFER, B_LENS, B_QUARTERS, B_LEAFTILE, B_EYEROWS, B_FANS, B_SCALERINGS, B_DRIPS, B_MEDALS, B_CLOTHCHECK, B_DOMES, B_HATCH, B_INKWASH, B_HARLEQ, B_RIBBONSPACE, B_WHIPSUN, B_MOONFACES, B_SHROOMS, B_FLAMEROW, B_SYMBOLS, B_PINWHEELS, B_NESTEDSQ, B_BURSTGRID, B_FOLDS, B_CUTCIRCLES, B_WAVECOLS, B_ORBITS, B_STALACT, B_BARCODES, B_STIPPLE, B_TOWERS, B_GLOBES, B_PETALS4, B_SEVENTY, B_HALFWAVE,
       B_O0, B_ECHOFRAMES = B_O0, B_MISLINES, B_LABY, B_WORMS, B_CELLNET, B_KRACKLE, B_TENDRILS, B_GRIDROOM, B_WIRESKY, B_MONITORS, B_LEDTEXT, B_DISCRAYS, B_LATTICE, B_STEPS, B_DAISYROW, B_BLOBEYES, B_DIAMONDSTARS, B_DOORS, B_PIXSCATTER, B_GLOWFRAME, B_HEXSTAR, B_SCALEDOTS, B_COILS, B_CIRCEYES, B_FACETS, B_EARS, B_PETALRAYS, B_RIVER, B_BEAMS, B_CAPSULES, B_CONES, B_SPECTRUM, B_DOTWORLD, B_WINGSPOTS, B_TIGERDOTS, B_MINIMAZE, B_RIDGE, B_INKROCK, B_DARTS, B_RAINSTEPS, B_JETS, B_TAGS,
       B_Q0, B_SMILEROWS = B_Q0, B_SMILERING, B_FACEGRID, B_TEETH, B_MOUTHROWS, B_SCALLOPGRID, B_GEOMIX, B_CORNERARCS, B_GEESE, B_SPLITCIRC, B_LEAFSTEMS, B_BOWLTOWERS, B_MOSAICBG, B_RETROPETALS, B_BEADS, B_WAVYPILLARS, B_SQUIGGLES, B_SHAPECHART, B_SCRIBBLE, B_MARKERHATCH, B_LIGHTRAYS, B_PIXBURST, B_PIXGRID, B_MELTTOP, B_PAPERBITS, B_TONGUES, B_ARCHROWS, B_ARCHHILLS, B_QUARTERPIE, B_LOOPLINE, B_BIGMOUTH, B_SPROUTSUN, B_WIGGLEGRID, B_TULIPROWS, B_GOOGLE, B_PICKETS, B_ZIGPIX,
       B_R0, B_DOODLESIGNS = B_R0, B_INKSTARS, B_BUBBLEWALL, B_SPRAYWALL, B_TOYPIECES, B_TOYTUBES, B_BLOBCHAIN, B_GRAINGLOW, B_TILELAND, B_BLOCKCLOUDS, B_CRASHHILLS, B_CRASHTEXT, B_MOIRESMOKE, B_MOIREWARP, B_SCANSMEAR, B_ATOMSTARS, B_BOOMERANGS, B_ATOMWINDOWS, B_ATOMSTICKS, B_ATOMDIAMONDS, B_STRINGART, B_SKINLINES, B_WIREROOM, B_POLARPLOT, B_WIRESADDLE, B_PAINTDRIPS, B_TALLY,
       B_T0, B_CHROMESPARK = B_T0, B_LIQUIDCHROME, B_THORNS, B_POINTYS, B_LINEDDOODLE, B_CUBEDOODLE, B_HANDTAGS, B_GATE, B_SMALLADS, B_HYPNOCOIN, B_CAPTIONS, B_TAPES, B_ENGRAVE, B_WARNINGS, B_HAZWEAVE, B_ORBITLOGOS, B_GRAINFADE, B_FATSTARS, B_LETTERBLOCKS, B_HOTROD, B_TRIBALBG, B_BARBEDBG, B_CREASED, B_CHAINMAIL, B_MOLECULES, B_PULSE, B_LASERDAY, B_STUDIO, B_HOLOFOIL, B_TECHPANELS, B_COUNT };
static const char* const B_NAMES[] = { "none", "solid", "gradient", "stars", "marble", "clouds", "horizon grid", "checker", "stripes", "halftone", "plasma", "sunburst", "tv static", "code rain", "bubbles", "swirl", "leopard", "water", "circuit", "camo", "steel", "paper", "graph paper", "warp speed", "tunnel", "confetti", "bricks", "fire", "ribbons", "contours", "op art", "plaid", "hearts",
    "polka dots", "zigzag", "scales", "honeycomb", "zebra", "tiger", "wood", "sunset sky", "night city", "mountains", "deep sea", "rain", "snowfall", "lightning", "galaxy", "maze", "color noise", "argyle", "houndstooth", "color bars", "bullseye", "moire", "basket weave", "star print", "terrazzo",
    "lava", "meadow", "embossed tile", "flower print", "diamond plate", "curtain", "bokeh", "damask", "blueprint", "notebook", "jigsaw", "ripples", "pixel camo", "eye print", "chain link", "denim", "cork", "vhs", "spotlights", "led wall", "floor tiles", "kaleidoscope",
    "aurora", "disco floor", "stacked cubes", "cow print", "giraffe print", "loops", "lava lamp", "swimming pool", "chalkboard", "newsprint", "sheet music", "hypno squares", "lightning bolts", "paint splats", "snakeskin", "radar", "glitter", "tropical leaves", "sunset grid", "wavy checker",
    "win gray", "win boxes", "win cargo", "win buttons", "win cobbles", "win pinwheels", "win critters", "win daisies", "win diamonds", "win dizzy", "win tiny key", "win stairs", "win paisley", "win quilt", "win beads", "win terriers", "win thatch", "win tulips", "win waffle", "win sails", "win gingham", "win pluses", "win weave", "win paws",
    "win rivets", "win circles", "win parquet", "win bubbles", "win greek key", "win houndstooth", "win pinstripe", "win straw mat", "win red blocks", "win clay tiles", "win pyramids", "win dot waves", "win metal links", "win gold weave", "win sandstone", "win knit", "win pavers", "win forest", "win plaster", "win setup keys", "win setup cubes", "win setup fade", "win sky", "win aquarium", "win rug", "win arches", "win castle", "win leaves", "win flock",
    "flying windows", "3D pipes", "mystify", "3D maze", "defrag", "minefield", "card back", "paper cup", "arcade carpet", "bus seat", "crumpled foil", "granite", "tie dye", "water drops", "vga dither",
    "checker corridor", "spike rows", "bulging lines", "draped stripes", "twisted squares", "slanted blocks", "line lenses", "quarter circles", "leaf mosaic", "rows of eyes", "fans", "ring scales", "rainbow drips", "medallions", "warped cloth", "half suns", "hatched blocks", "worn ink", "harlequin", "rainbow ribbons", "wavy sun", "moon faces", "mushroom rows", "flame rows", "symbol grid", "pinwheels", "nested squares", "starburst grid", "folded ribbons", "sliced circles", "wavy columns", "thin orbits", "stalactites", "barcode strips", "stippled hills", "little towers", "wire globes", "four petals", "seventies bands", "halftone waves",
    "echo frames", "misprinted lines", "labyrinth", "worms", "cell net", "space crackle", "energy tendrils", "grid room", "wire sky", "monitor wall", "led readout", "checker tunnel", "lattice", "stairs", "daisies", "watching blobs", "diamond stars", "doors in doors", "loose pixels", "glow frame", "hexagon stars", "stippled scales", "scaly coils", "circuit eyes", "facets", "cat ears", "petal rays", "checker river", "light beams", "capsules", "speaker cones", "spectrum grid", "dotted world", "moth wings", "stippled tiger", "pixel maze", "space ridge", "ink rock", "darts", "rainbow stairs", "fountains", "price tags",
    "smiley rows", "smiley rings", "little faces", "teeth", "rows of mouths", "scallops", "toy tiles", "corner arcs", "flying geese", "split circles", "leaf stems", "bowl towers", "tiny tiles", "seventies flowers", "bead curtain", "wavy pillars", "squiggles", "shape chart", "scribble", "marker blocks", "smiley rays", "pixel sunburst", "pixel dust", "melting top", "paper bits", "tongues out", "rows of arches", "arch hills", "quarter pies", "loop line", "big mouth", "morning smiley", "wobbly net", "tulip rows", "googly eyes", "picket people", "pixel zigzag",
    "pen signs", "ink stars", "bubble wall", "sprayed wall", "toy pieces", "toy tubes", "blob chains", "grainy glow", "cut-up landscape", "block clouds", "crashed hills", "crash text", "moire smoke", "moire bands", "scan smear", "atomic stars", "boomerangs", "tv windows", "atomic sticks", "atomic diamonds", "string art", "skin lines", "wire room", "polar plot", "wire saddle", "paint drips", "tally marks",
    "chrome sparkles", "liquid chrome", "thorn lace", "pointy esses", "doodled binder", "doodled cubes", "hand tags", "roll-down gate", "small ads", "hypno coins", "captioned cells", "measuring tapes", "engraving", "warning signs", "hazard weave", "orbit logos", "grainy fade", "fat stars", "letter blocks", "hot rod flames", "tribal claws", "barbed wire", "creased paper", "chain mail", "molecules", "heartbeat", "picture day lasers", "studio backdrop", "holo foil", "tech panels" };
static_assert(sizeof F_NAMES / sizeof *F_NAMES == F_COUNT && sizeof B_NAMES / sizeof *B_NAMES == B_COUNT, "a fill or background has no name");

struct Sty { int fill = F_FLAT; C4 a = { 1, 1, 1, 1 }, b = { 0, 0, 0, 1 }, ink = { 0, 0, 0, 1 }; float ow = 0, t = 0, S = 3; int seed = 0, pad = 0; bool motif = false; C4 pal[6]; };
static const C4 FIRE_RAMP[] = { { .25f, 0, 0, 1 }, { .7f, .03f, 0, 1 }, { 1, .25f, 0, 1 }, { 1, .62f, .04f, 1 }, { 1, .93f, .25f, 1 }, { 1, 1, .85f, 1 } };
static C4 chromeAt(float e, int kind) {
    static const C4 A[] = { { 1, 1, 1, 1 }, { .62f, .76f, .95f, 1 }, { .2f, .36f, .66f, 1 }, { .07f, .08f, .14f, 1 }, { .5f, .4f, .3f, 1 }, { .96f, .88f, .72f, 1 }, { 1, 1, 1, 1 } };
    static const C4 B[] = { { 1, 1, 1, 1 }, { .82f, .85f, .9f, 1 }, { .42f, .46f, .54f, 1 }, { .05f, .06f, .09f, 1 }, { .45f, .48f, .56f, 1 }, { .93f, .95f, .98f, 1 }, { 1, 1, 1, 1 } };
    static const C4 G[] = { { 1, .98f, .8f, 1 }, { 1, .82f, .3f, 1 }, { .72f, .42f, .06f, 1 }, { .24f, .1f, .01f, 1 }, { .75f, .48f, .1f, 1 }, { 1, .86f, .4f, 1 }, { 1, .97f, .75f, 1 } };
    static const C4 U[] = { { 1, .93f, .82f, 1 }, { .97f, .66f, .42f, 1 }, { .66f, .3f, .12f, 1 }, { .22f, .07f, .03f, 1 }, { .68f, .33f, .16f, 1 }, { .98f, .72f, .5f, 1 }, { 1, .92f, .82f, 1 } };
    static const C4 R[] = { { 1, .96f, .95f, 1 }, { .98f, .78f, .76f, 1 }, { .8f, .46f, .46f, 1 }, { .34f, .12f, .15f, 1 }, { .82f, .5f, .5f, 1 }, { 1, .82f, .78f, 1 }, { 1, .95f, .94f, 1 } };
    return ramp(kind == 4 ? R : kind == 3 ? U : kind == 2 ? G : kind == 1 ? A : B, 7, e);
}
static C4 hueShift(C4 c, float h) {   // turns around the color wheel, keeping brightness
    float a = h * TAU, k = cosf(a), s = sinf(a), l = lum(c), y = (c.r + c.g + c.b) / 3, q = (1 - k) * y; C4 o = { c.r * k + q + (c.b - c.g) * s * .577f, c.g * k + q + (c.r - c.b) * s * .577f, c.b * k + q + (c.g - c.r) * s * .577f, c.a }; o = satc(o); float m = lum(o); return m > .01f ? satc(mulc(o, 1 + (l / m - 1) * .6f)) : o;
}
static C4 bgColor(int k, int x, int y, int W, int H, float t, const C4* pal, int sd);
static bool matrixBit(int x, int y, int s) { int gx = imod(x, 5), gy = imod(y, 7); if (gx == 4 || gy > 4) return false; int m = gx > 1 ? 3 - gx : gx; return hashf((int)floorf(x / 5.f) * 4 + (hash2((int)floorf(x / 5.f), (int)floorf(y / 7.f), s) & 1 ? gx : m), y, s) < .55f; }
static float leopard(float x, float y, int px, int py, int s) {   // 0 ground, .5 spot middle, 1 ring
    float best = 9, ang = 0; int ix = (int)floorf(x), iy = (int)floorf(y), id = 0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int cx = imod(ix + i, px), cy = imod(iy + j, py); float dx = ix + i + .2f + .6f * hashf(cx, cy, s) - x, dy = iy + j + .2f + .6f * hashf(cx, cy, s + 1) - y, d = sqrtf(dx * dx + dy * dy * 1.3f); if (d < best) { best = d; ang = atan2f(dy, dx); id = cx * 31 + cy; } }
    float r = .4f + .035f * sinf(ang * 5 + id); if (best > r) return 0; if (best > r - .17f && sinf(ang * (2 + id % 2) + id * 2.1f) > -.8f) return 1; return .5f;
}

static C4 fillColor(const Sty& s, const Reg& r, int x, int y, float d) {
    if (s.fill >= F_NEEDLE && s.fill <= F_ONEINK) { static const int PLAIN[] = { F_FLASH, F_ENGRAVED, F_INK, F_FLATTIP, F_SKETCH, F_AIRBRUSH, F_HALFTONE, F_BEVEL, F_CRAYON, F_WORN, F_BICPEN, F_HATCHF }; Sty z = s; z.fill = PLAIN[s.fill - F_NEEDLE]; return fillColor(z, r, x, y, d); }   // as a mere pattern
    float u = (float)(x - s.pad) / std::max(1, r.w - 2 * s.pad), v = (float)(y - s.pad) / std::max(1, r.h - 2 * s.pad), S = s.S; int X = (int)((x + r.x0) / S), Y = (int)((y + r.y0) / S);
    float nx = 0, ny = 0, bw = std::min(r.dmax, 3.2f * S); auto normal = [&](float w) { if (d < w) { int k = std::max(1, (int)(S * .5f)); nx = r.D(x - k, y) - r.D(x + k, y); ny = r.D(x, y - k) - r.D(x, y + k); float l = sqrtf(nx * nx + ny * ny); if (l > 0) { nx /= l; ny /= l; } } };
    C4 a = s.a, o = a; float t = s.t;
    switch (s.fill) {
    case F_FLAT: break;
    case F_GRAD: o = mixc(s.a, s.b, v); break;
    case F_CLIP: { normal(r.dmax); float k = r.dmax > 2 * S ? 1.f : .4f; o = mulc(a, 1.13f - .4f * v * k); float hl = -nx * .5f - ny * .8f; if (d > S * .8f && d < S * 1.9f && hl > .75f && r.dmax > 3.5f * S) o = mixc(o, { 1, 1, 1, 1 }, .6f); else if (hl < -.6f && d < r.dmax * .45f && r.dmax > 3 * S) o = mulc(o, .82f); break; }
    case F_BEVEL: { normal(bw); float k = 1 - d / bw, l = (-nx * .6f - ny * .8f) * sat(k * 1.4f); o = mulc(a, 1.02f - .18f * v); o = l > 0 ? mixc(o, { 1, 1, 1, 1 }, l * .75f) : mulc(o, 1 + l * .68f); break; }
    case F_CHROME: case F_GOLD: case F_COPPER: case F_ROSEG: { normal(bw); float k = sat(1 - d / bw), e = .1f + v * .72f - ny * k * -.38f + .05f * sinf(u * 9 + TAU * t); o = chromeAt(e, s.fill == F_GOLD ? 2 : s.fill == F_COPPER ? 3 : s.fill == F_ROSEG ? 4 : s.seed & 1); float gl = fractf(u * .6f + v * .25f - t * 1.f); if (gl < .07f) o = mixc(o, { 1, 1, 1, 1 }, .7f); if (nx * k > .5f) o = mulc(o, .7f); if (s.motif) o = mixc(mulc(o, .3f + .75f * lum(a)), a, .12f); break; }
    case F_LIQUID: { normal(1e9f); float h = d / r.dmax, e = .5f + .5f * sinf(h * 7.f + nx * 2.2f + ny * 3.1f + TAU * t + s.seed); e = e * e * (3 - 2 * e); o = ramp(std::initializer_list<C4>{ { .02f, .02f, .04f, 1 }, { .3f, .32f, .4f, 1 }, { .8f, .84f, .92f, 1 }, { 1, 1, 1, 1 } }.begin(), 4, e); if (e > .35f && e < .7f) o = mixc(o, s.pal[3], .35f); if (d < S * .9f) o = mulc(o, .35f); if (s.motif) o = mulc(o, .45f + .6f * lum(a)); break; }
    case F_GEL: { normal(bw); float edge = sat(1 - d / (r.dmax * .55f + 1)); o = mixc(mulc(a, .72f), mixc(a, { 1, 1, 1, 1 }, .45f), v * v); o = mulc(o, 1 - edge * .35f); float gy = .46f + .05f * cosf((u - .5f) * 5); if (v < gy && d > S * 1.1f) o = mixc(o, { 1, 1, 1, 1 }, .82f - v * 1.1f); if (v > .7f && d > S && d < S * 2.2f && ny < 0) o = mixc(o, { 1, 1, 1, 1 }, .35f); break; }
    case F_NEON: { float k = fabsf(d - S * .9f) / S, fl = hashf((int)(t * 12), s.seed, 3) < .09f ? .45f : 1.f; if (k < .55f) o = mixc(mulc(a, fl), { 1, 1, 1, 1 }, .75f * fl); else { o = mulc(a, sat(1.1f - k * .28f) * fl * .75f); o.a = s.motif ? .9f : .8f; } break; }
    case F_LINE: o = d < S * 1.05f ? a : s.b; break;
    case F_INK: { normal(1e9f); float sh = nx * .5f + ny * .7f; o = a; int k = imod((int)((x + r.x0 + (y + r.y0) * .6f) / (S * .9f)), 3); if (sh > .2f && d < r.dmax * (.35f + .4f * sh) && k == 0) o = s.ink; if (sh > .75f && d < r.dmax * .22f) o = s.ink; break; }
    case F_HALFTONE: { float cs = S * 3, gx = (x + r.x0) * .7071f + (y + r.y0) * .7071f, gy = (y + r.y0) * .7071f - (x + r.x0) * .7071f, dx = fractf(gx / cs) - .5f, dy = fractf(gy / cs) - .5f; float q = sat(v * .85f + .1f) * .66f; o = dx * dx + dy * dy < q * q ? (s.motif ? mulc(s.pal[5], 1.f) : s.b) : a; break; }
    case F_DITHER: { normal(r.dmax); float L = lum(a) * (1.25f - .55f * v) + (-nx * .3f - ny * .35f) * .5f * sat(1 - d / r.dmax); bool on = L > (BAYER[imod(Y, 8)][imod(X, 8)] + .5f) / 64.f; o = on ? mixc(s.pal[4], { 1, 1, 1, 1 }, .3f) : s.ink; break; }
    case F_GLITTER: { float n = hashf(X, Y, s.seed), ph = hashf(X, Y, s.seed + 1), tw = fractf(ph + t); o = mulc(a, .55f + .75f * n); if (n > .62f && tw < .34f) o = mixc(a, { 1, 1, 1, 1 }, .9f); if (n < .1f && tw > .5f) o = mulc(a, .35f); break; }
    case F_CRAYON: { float n = pnoise((x + r.x0) / S * .9f + (y + r.y0) / S * .5f, (y + r.y0) / S * .16f - (x + r.x0) / S * .1f, 4096, 4096, s.seed + (int)(t * 3)); o = mixc(a, { 1, 1, 1, 1 }, n > .62f ? .65f : n * .3f); break; }
    case F_HOLO: { normal(bw); o = hsv(u * .8f + v * .7f + t + nx * .12f, .5f, 1); float b = fractf(u * 1.5f - v + t); if (b < .16f) o = mixc(o, { 1, 1, 1, 1 }, .75f); if (d < S) o = mulc(o, .75f); if (s.motif) o = mulc(o, .35f + .7f * lum(a)); break; }
    case F_RAINBOW: o = hsv((s.seed & 1 ? u : v) * .9f - t, .95f, 1); if (s.seed & 2) { normal(bw); o = mulc(o, 1 - .35f * (nx * .5f + ny * .7f)); } break;
    case F_FIRE: { float n = pnoise(X * .18f, Y * .16f + t * 4, 256, 4, s.seed); o = ramp(FIRE_RAMP, 6, .35f + v * .5f + (n - .5f) * .5f); if (d < S) o = mulc(o, .75f); break; }
    case F_ICE: { normal(bw); float n = pfbm(X * .16f, Y * .16f, 256, 256, s.seed, 3); o = mixc({ .86f, .96f, 1, 1 }, { .22f, .55f, .88f, 1 }, sat(v * .8f + (n - .5f) * 1.6f)); if (fabsf(n - .5f) < .025f) o = { 1, 1, 1, 1 }; float l = -nx * .6f - ny * .8f; if (d < bw * .7f) o = l > 0 ? mixc(o, { 1, 1, 1, 1 }, l * .7f) : mulc(o, 1 + l * .3f); break; }
    case F_BLOOD: { normal(bw); o = mixc({ .82f, .02f, .03f, 1 }, { .32f, 0, .01f, 1 }, v); float l = -nx * .6f - ny * .8f; if (l > .55f && d > S * .7f && d < S * 1.9f) o = { 1, .72f, .7f, 1 }; break; }
    case F_MARBLE: { normal(bw); float n = pfbm(X * .07f, Y * .07f, 256, 256, s.seed), k = fabsf(sinf((X * .05f + Y * .03f + n * 3.2f) * 3)); o = mixc(mulc(a, .5f), mixc(a, { 1, 1, 1, 1 }, .55f), powf(k, .45f)); float l = (-nx * .6f - ny * .8f) * sat(1.2f - d / bw); o = l > 0 ? mixc(o, { 1, 1, 1, 1 }, l * .7f) : mulc(o, 1 + l * .6f); break; }
    case F_STRIPES: o = imod((int)floorf((x + r.x0 + y + r.y0) / (S * 3.5f) - t * 4), 2) ? s.a : s.b; break;
    case F_CHECK: o = (imod((int)floorf((x + r.x0) / (S * 4) + t * 2), 2) ^ imod((int)floorf((y + r.y0) / (S * 4)), 2)) ? s.a : s.b; break;
    case F_LEOPARD: { float k = leopard((x + r.x0) / (S * 7), (y + r.y0) / (S * 7), 512, 512, s.seed); o = k == 1 ? hex(0x1A0D05) : k > 0 ? mulc(mixc(a, hex(0xC07020), .5f), .8f) : mixc(a, hex(0xFFD890), .5f); break; }
    case F_SPACE: { float n = pfbm(X * .06f, Y * .06f, 256, 256, s.seed); o = mixc({ .02f, .01f, .1f, 1 }, mixc(s.pal[1], s.pal[3], sat(n * 2 - .6f)), smooth(.42f, .75f, n)); if (hashf(X, Y, s.seed + 3) > .96f) o = mixc(o, { 1, 1, 1, 1 }, fractf(hashf(X, Y, 9) + t) < .6f ? 1.f : .3f); if (d < S * .9f) o = mixc(o, { 1, 1, 1, 1 }, .7f); break; }
    case F_MATRIX: { int cx = (int)floorf(X / 5.f); float hd = fractf(Y / 48.f - t - hashf(cx, 0, s.seed)); o = matrixBit(X, Y, s.seed) ? mixc(mulc(a, .2f + .9f * hd), { 1, 1, 1, 1 }, hd > .92f ? .8f : 0.f) : mulc(a, .1f); break; }
    case F_STATIC: { float n = hashf(X, Y, (int)(t * 16) * 7 + 1); o = { n, n, n, 1 }; break; }
#include "fills2.h"
#include "fills3.h"
#include "fills4.h"
#include "fills5.h"
#include "fills6.h"
#include "fills7.h"
    }
    return satc(o);
}
static void shade(Cv& cv, const Reg& r, const Sty& s) {
    bool dist = !r.d.empty(); float glow = s.fill == F_NEON ? s.S * 4.5f : 0;
    for (int y = 0; y < r.h; y++) for (int x = 0; x < r.w; x++) {
        size_t k = (size_t)y * r.w + x; bool in = r.m[k] != 0; float d = dist ? r.d[k] : in ? 99.f : -99.f;
        if (in) cv.put(x + r.x0, y + r.y0, fillColor(s, r, x, y, d)); else if (-d < s.ow) cv.put(x + r.x0, y + r.y0, s.ink); else if (-d < glow) { C4 g = s.a; g.a = powf(1 + d / glow, 1.7f) * .75f; cv.put(x + r.x0, y + r.y0, g); }
    }
}
static bool fillNeedsDist(int f) { return (f >= F_NEEDLE && f <= F_ONEINK) || !(f == F_FLAT || f == F_GRAD || f == F_RAINBOW || f == F_STRIPES || f == F_CHECK || f == F_LEOPARD || f == F_MATRIX || f == F_STATIC || f == F_HALFTONE || f == F_GLITTER || f == F_CRAYON || (f >= F_DOTS && f <= F_BARS) || f == F_LAVA || f == F_SUNSET || f == F_DFADE || f == F_MOSAIC || f == F_SCANF || f == F_SNOWCAP || f == F_KNITF || (f >= F_LAVALAMP && f <= F_POOL) || f == F_WORN || (f >= F_SPLITF && f <= F_BURSTF) || f == F_WOVEN || (f >= F_LABYF && f <= F_TENDRILF) || f == F_DUSTPIX || (f >= F_SMILEF && f <= F_WIGGLEF) || (f >= F_DOODLEF && f <= F_TALLYF) || f >= F_LIQUIDBG); }
#include "inks.h"
static void paintPath(Cv& cv, const Path& p, const M23& m, Sty s) {
    if (g_parts) { s.pad = (int)(s.ow + 1.5f); const Reg r = fillPath(p, m, cv.w, cv.h, s.pad, s.fill != F_FLAT || s.ow > 0); if (r.ok()) capture(r, s); return; }
    if (isInkFill(s.fill)) {   // letters and lone shapes, drawn by hand the same way
        const int f = s.fill, pad = (int)(s.S * 7); s.pad = 0; Reg r = fillPath(p, m, cv.w, cv.h, pad, true); if (!r.ok()) return; const int x0 = r.x0, y0 = r.y0; Parts P(r.w, r.h); P.cap = std::max(2.f, r.dmax * .9f); r.x0 = r.y0 = 0; Sty c = s; c.fill = F_CLIP; c.ow = 0; g_parts = &P; capture(r, c); g_parts = nullptr; s.fill = f; inkDraw(cv, x0, y0, P, s, clampv(r.dmax / s.S * 6, 30.f, 160.f), (float)x0, (float)y0); return;
    }
    s.pad = (int)(s.ow + 1.5f + (s.fill == F_NEON ? s.S * 4.5f : 0)); Reg r = fillPath(p, m, cv.w, cv.h, s.pad, s.ow > 0 || fillNeedsDist(s.fill)); if (r.ok()) shade(cv, r, s); }

// flames that rise from whatever is in the mask
static void flames(Cv& cv, const Reg& r, float t, float S, float H, int seed, const C4* rp = FIRE_RAMP) {
    int up = (int)(H * 1.3f), y0 = std::max(0, r.y0 - up), h = r.y0 + r.h - y0, off = r.y0 - y0, side = (int)(S * 2), x0 = std::max(0, r.x0 - side), w = std::min(cv.w, r.x0 + r.w + side) - x0; if (w < 1 || h < 1) return; std::vector<float> low((size_t)w * h, 1e6f);
    for (int x = 0; x < w; x++) { float k = 1e6f; for (int y = h - 1; y >= 0; y--) { int mx = x + x0 - r.x0, my = y - off; bool in = my >= 0 && mx >= 0 && mx < r.w && r.m[(size_t)my * r.w + mx]; k = in ? 0 : k + 1; low[(size_t)y * w + x] = k; } }
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float X = (x + x0) / S, Y = (y + y0) / S, lw = low[(size_t)y * w + x]; float sway = (pnoise(X * .12f, Y * .14f + t * 2, 256, 2, seed + 5) - .5f) * S * 7 * sat(lw / H); int qx = clampv((int)(x + sway), 0, w - 1); float hh = low[(size_t)y * w + qx]; if (hh > H * 1.4f) continue;
        float n = pnoise(X * .3f, Y * .2f + t * 4, 256, 4, seed) * .7f + pnoise(X * .6f, Y * .4f + t * 8, 256, 8, seed + 1) * .3f, I = 1 - hh / (H * (.12f + 1.25f * n * n * 1.5f)); if (I < .06f) continue; cv.put(x + x0, y + y0, ramp(rp, 6, sat(I * .95f)));
    }
}

// ------------------------------------------------------------------ backgrounds, evaluated once per finished pixel; all of them tile and loop
#include "winbgs.h"
#include "bgs4.h"
#include "bgs5.h"
#include "bgs6.h"
#include "bgs7.h"
#include "bgs8.h"
static C4 bgColor(int k, int x, int y, int W, int H, float t, const C4* pal, int sd) {
    if (k >= B_T0) return lateColor(k, x, y, W, H, t, pal, sd);
    if (k >= B_R0) return sheetColor(k, x, y, W, H, t, pal, sd);
    if (k >= B_Q0) return shapeColor(k, x, y, W, H, t, pal, sd);
    if (k >= B_O0) return posterColor(k, x, y, W, H, t, pal, sd);
    if (k >= B_N0) return printColor(k, x, y, W, H, t, pal, sd);
    if (k >= B_P0) return winColor(k, x, y, W, H, t, pal, sd);
    float u = (x + .5f) / W, v = (y + .5f) / H; C4 A = pal[0], M = pal[1], N = pal[2], C = pal[3], L = pal[4], I = pal[5]; float cx = (x + .5f - W / 2.f) / H, cy = v - .5f, rad = sqrtf(cx * cx + cy * cy), ang = atan2f(cy, cx) / TAU; int nx = std::max(1, (int)(W / 16.f + .5f)), ny = std::max(1, (int)(H / 16.f + .5f)); auto fb = [&](int f, int s, float ox = 0, float oy = 0) { return pfbm(u * nx * f / 2.f + ox, v * ny * f / 2.f + oy, std::max(1, nx * f / 2), std::max(1, ny * f / 2), sd + s); };
    switch (k) {
    case B_SOLID: return A;
    case B_GRAD: return mixc(M, A, v);
    case B_STARS: { C4 o = mixc(mulc(A, .25f), mulc(M, .34f), smooth(.52f, .95f, fb(2, 0))); float h = hashf(x, y, sd); if (h > .985f) { float tw = fractf(hashf(x, y, sd + 1) + t); o = mixc(o, h > .995f ? C : hex(0xFFFFFF), tw < .5f ? 1.f : .35f); } return o; }
    case B_MARBLE: { float n = fb(2, 0); return mixc(mulc(A, .55f), mixc(A, L, .55f), powf(fabsf(sinf((n * 3.4f + .0f) * 5)), .5f)); }
    case B_CLOUDS: { float n = fb(2, 0, t * std::max(1, nx)); return mixc(mixc(M, A, v * .6f), hex(0xFFFFFF), smooth(.45f, .68f, n)); }
    case B_GRID: { if (v < .5f) { C4 o = mixc(mulc(A, .5f), M, v * 2 * v * 2); if (hashf(x, y, sd) > .99f) o = L; return o; } float z = .5f / (v - .5f + .004f), gx = fabsf(fractf(cx * z * 1.2f + .5f) - .5f), gz = fabsf(fractf(z * 1.1f + t) - .5f), wd = .03f + .012f * z; return gx > .5f - wd * .9f || gz > .5f - wd ? mixc(C, M, sat(z * .1f)) : mulc(A, .45f); }
    case B_CHECKER: { float p = std::max(4.f, floorf(H / 8.f)); int c = imod((int)floorf(x / p + t * 2), 2) ^ imod((int)floorf(y / p + t * 2), 2); return c ? A : M; }
    case B_STRIPES: { int p = std::max(4, H / 6); return imod((int)floorf((x + y) / (float)p - t * 2), 2) ? A : M; }
    case B_HALFTONE: { float dx = fractf((x + y) / 7.07f) - .5f, dy = fractf((x - y) / 7.07f) - .5f, q = .12f + .6f * (.5f + .5f * sinf(TAU * (v + t))); return dx * dx + dy * dy < q * q * .6f ? M : A; }
    case B_PLASMA: { float p = sinf(u * TAU + TAU * t) + sinf((v + u) * TAU + 1) + sinf(rad * 9 - TAU * t) + sinf(v * TAU * 2 + 2); C4 r[5] = { A, M, C, N, A }; return ramp(r, 5, fractf(p * .25f + 1)); }
    case B_BURST: return fractf(ang * 12 + t) < .5f ? A : mixc(M, A, sat(rad * .6f));
    case B_STATIC: { float n = hashf(x, y, (int)(t * 16) * 13 + 5) * (.75f + .25f * sinf(TAU * (v * 2 - t))); return { n, n, n, 1 }; }
    case B_MATRIX: { int gx = x / 5; float hd = fractf(v - t - hashf(gx, 0, sd)); return matrixBit(x, y, sd) ? mixc(mulc(M, .15f + .85f * hd * hd), hex(0xFFFFFF), hd > .93f ? .7f : 0.f) : mulc(A, .2f); }
    case B_BUBBLES: { C4 o = mixc(M, A, v); for (int i = 0; i < 9; i++) { float r = 2 + hashf(i, 1, sd) * H * .12f, bx = hashf(i, 2, sd) * W, by = fractf(hashf(i, 3, sd) - t) * (H + 2 * r) - r, dx = x - bx - 2 * sinf(TAU * t + i), dy = y - by, d = sqrtf(dx * dx + dy * dy); if (d < r) o = d > r - 1.2f ? mixc(o, L, .75f) : dx + dy < -r * .7f ? hex(0xFFFFFF) : mixc(o, L, .22f); } return o; }
    case B_SWIRL: return fractf(ang * 3 + rad * 2.6f - t) < .5f ? A : M;
    case B_LEOPARD: { int px = std::max(1, W / 14), py = std::max(1, H / 13); float q = leopard(u * px, v * py, px, py, sd); return q == 1 ? I : q > 0 ? M : A; }
    case B_WATER: { float a = u * nx, b = v * ny * 1.5f; int q = std::max(1, (int)(ny * 1.5f)); b = v * q; float n = fabsf(pnoise(a, b + t * q, nx, q, sd) - pnoise(a + .5f, b - t * q, nx, q, sd + 1)); return mixc(L, mixc(M, A, fb(2, 4)), smooth(0, .16f, n)); }
    case B_CIRCUIT: { int cx2 = x / 8, cy2 = y / 8, lx = x % 8, ly = y % 8, cw = std::max(1, W / 8), ch = std::max(1, H / 8); auto e = [&](int a, int b, int d) { return hashf(imod(a, cw), imod(b, ch), sd + d) < .52f; }; bool on = (lx == 4 && (ly <= 4 ? e(cx2, cy2, 0) : e(cx2, cy2 + 1, 0))) || (ly == 4 && (lx <= 4 ? e(cx2, cy2, 1) : e(cx2 + 1, cy2, 1))); int q = abs(lx - 4) + abs(ly - 4); float h = hashf(imod(cx2, cw), imod(cy2, ch), sd + 2); if (h < .25f && q <= 2) return q < 1 ? A : fractf(h * 4 + t) < .3f ? hex(0xFFFFFF) : C; return on ? M : mulc(A, .6f); }
    case B_CAMO: { float n = fb(2, 0), m = fb(3, 9); return n > .56f ? M : m > .55f ? N : n < .4f ? I : A; }
    case B_STEEL: { float n = hashf(y, 0, sd) * .5f + hashf(y, x / 14, sd) * .5f; C4 o = mulc(mixc(A, hex(0xC0C4CC), .65f), .72f + .3f * n + .18f * sinf(TAU * u + 1)); return satc(o); }
    case B_PAPER: { float n = fb(4, 0) * .5f + hashf(x, y, sd) * .5f; return satc(mulc(L, .82f + .2f * n)); }
    case B_GRAPH: { int p = 10; return x % p == 0 || y % p == 0 ? mixc(A, M, .55f) : A; }
    case B_WARP: { float a = ang * 90; int i = (int)floorf(a); float h = hashf(imod(i, 90), 0, sd), z = fractf(h * 7 - rad * 1.1f + t); return h > .45f && z < .22f && rad > .05f ? mixc(L, h > .8f ? C : M, z * 3) : mulc(A, .22f); }
    case B_TUNNEL: { float z = .3f / (rad + .03f) + t * 2; int c = imod((int)floorf(z), 2) ^ imod((int)floorf(ang * 10 + .15f * z), 2); return mulc(c ? M : A, sat(rad * 2.6f)); }
    case B_CONFETTI: { int cs = 14, gx = x / cs, gy = y / cs, gw = std::max(1, W / cs), gh = std::max(1, H / cs); if (gx >= gw || gy >= gh) return A; float h = hashf(gx, gy, sd), lx = x % cs - 6.5f, ly = y % cs - 6.5f, an = hashf(gx, gy, sd + 1) * TAU + (h > .5f ? 1 : -1) * TAU * t * (h > .8f), rx = lx * cosf(an) - ly * sinf(an), ry = lx * sinf(an) + ly * cosf(an); C4 q[4] = { M, N, C, I }; C4 c = q[hash2(gx, gy, sd + 2) & 3]; int kind = (int)(h * 7); bool on = kind == 0 ? fabsf(rx) < 5 && fabsf(ry) < 1.2f : kind == 1 ? rx * rx + ry * ry < 9 : kind == 2 ? fabsf(sqrtf(rx * rx + ry * ry) - 3.4f) < .9f : kind == 3 ? ry < 3 && ry > -4 && fabsf(rx) < (ry + 4) * .55f : kind == 4 ? fabsf(ry - 2 * sinf(rx * 1.3f)) < 1 && fabsf(rx) < 6 : kind == 5 ? (fabsf(rx) < 1 || fabsf(ry) < 1) && fabsf(rx) < 4 && fabsf(ry) < 4 : false; return on ? c : A; }
    case B_BRICK: { int bh = 8, bw = 16, r = y / bh, xx = imod(x + (r & 1) * bw / 2, std::max(bw, W / bw * bw)); if (y % bh == 0 || xx % bw == 0) return mulc(L, .7f); return mulc(M, .7f + .25f * hashf(xx / bw, r, sd) + .12f * hashf(x, y, sd) + (y % bh == 1 ? .15f : 0.f)); }
    case B_FIRE: { float n = pnoise(u * nx * 2, v * 4 + t * 4, nx * 2, 4, sd) * .65f + pnoise(u * nx * 4, v * 8 + t * 8, nx * 4, 8, sd + 1) * .35f; float i = v * 1.25f + n - .85f; return i < .02f ? hex(0x080000) : ramp(FIRE_RAMP, 6, i); }
    case B_RIBBONS: { C4 o = mixc(L, M, v); for (int i = 0; i < 4; i++) { float yy = .3f + .15f * i + .12f * sinf(TAU * (u + t * (i & 1 ? 1 : -1)) + i * 1.7f), w = .05f + .05f * sinf(TAU * u + i * 2.3f + 1), d = v - yy; if (d > 0 && d < w + .03f) o = mixc(o, i & 1 ? C : hex(0xFFFFFF), .6f * (1 - d / (w + .04f))); } return o; }
    case B_CONTOUR: { float n = fb(1, 0) * .7f + fb(2, 3) * .3f, q = fractf(n * 11 + t), g = .11f; return q < g ? M : A; }
    case B_OPART: { float q = u * 6 + .35f * sinf(TAU * (v + t)) + .2f * sinf(TAU * v * 2); return fractf(q) < .5f ? A : M; }
    case B_PLAID: { auto b = [&](int q) { q = imod(q, 24); return q < 8 ? 1.f : q == 12 || q == 18 ? 2.f : 0.f; }; float a = b(x), c = b(y); C4 o = mixc(A, M, ((a == 1) + (c == 1)) * .5f); if (a == 2 || c == 2) o = mixc(o, C, .75f); return ((x + y) & 1) ? o : mulc(o, .93f); }
    case B_HEARTS: { int cs = 16; float yy = (float)y; int row = (int)floorf(yy / cs); float lx = (imod(x + (row & 1) * 8, cs) - 7.5f) / 6.f, ly = (imod(y, cs) - 7.f) / 6.f; ly = -ly; float p = .85f + .2f * sinf(TAU * t + row); lx /= p; ly /= p; float q = lx * lx + ly * ly - .55f; return q * q * q - lx * lx * ly * ly * ly < 0 ? M : A; }
#include "bgs2.h"
#include "bgs3.h"
    }
    return { 0, 0, 0, 0 };
}
static void drawBg(Cv& cv, int S, int k, float x0, float y0, float w, float h, float t, const C4* pal, int sd, const Reg* clip = nullptr) {
    if (k == B_NONE) return; int X0 = (int)(x0 / S), Y0 = (int)(y0 / S), W = std::max(1, (int)(w / S + .5f)), H = std::max(1, (int)(h / S + .5f));
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { C4 c = satc(bgColor(k, x, y, W, H, t, pal, sd)); c.a = 1; for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) { int px = (X0 + x) * S + i, py = (Y0 + y) * S + j; if (clip) { int mx = px - clip->x0, my = py - clip->y0; if (mx < 0 || my < 0 || mx >= clip->w || my >= clip->h || !clip->m[(size_t)my * clip->w + mx]) continue; } cv.put(px, py, c); } }
}

// ------------------------------------------------------------------ fonts
#include "hand.h"
struct FontDef { std::string name; std::wstring face; int weight; bool italic; int pen = -1, who = 0; float shake = 0; };   // pen: one of our own in hand.h; who: written by hand, and how
static std::vector<FontDef> g_fonts;
static const HandFont* handFont(const std::string& n) { for (auto& f : HAND_FONTS) if (n == f.name) return &f; return nullptr; }
static int fontId(const std::string& n) { for (size_t i = 0; i < g_fonts.size(); i++) if (g_fonts[i].name == n) return (int)i; return -1; }
static std::string ttfFace(const u8* d, size_t N) {   // family name out of a font file
    auto b16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto b32 = [&](size_t o) { return b16(o) << 16 | b16(o + 2); }; if (N < 12) return ""; std::wstring face; int best = 0; u32 nt = b16(4);
    for (u32 i = 0; i < nt; i++) {
        size_t r = 12 + 16 * i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue; size_t t = b32(r + 8); u32 cnt = b16(t + 2), so = b16(t + 4);
        for (u32 k = 0; k < cnt; k++) { size_t e = t + 6 + 12 * k; u32 plat = b16(e), lang = b16(e + 4), nid = b16(e + 6), ln = b16(e + 8); size_t s = t + so + b16(e + 10); if (nid != 1 || s + ln > N) continue; int sc = plat == 3 ? (lang == 0x409 ? 4 : 3) : plat == 0 ? 2 : 1; if (sc <= best) continue; best = sc; face.clear(); if (plat == 1) for (u32 q = 0; q < ln; q++) face.push_back(d[s + q]); else for (u32 q = 0; q + 1 < ln; q += 2) face.push_back((wchar_t)b16(s + q)); }
    }
    return narrow(face);
}
static bool unpackFont(const u8* p, size_t n, std::vector<u8>& out) {   // what pack.cpp made during the build
    typedef BOOL(WINAPI * MakeFn)(DWORD, void*, HANDLE*); typedef BOOL(WINAPI * OpenFn)(HANDLE, const void*, SIZE_T, void*, SIZE_T, SIZE_T*); static HANDLE h = 0; static OpenFn open_ = nullptr; static bool tried = false;
    if (!tried) { tried = true; if (HMODULE cab = LoadLibraryW(L"cabinet.dll")) { MakeFn mk = (MakeFn)(void*)GetProcAddress(cab, "CreateDecompressor"); open_ = (OpenFn)(void*)GetProcAddress(cab, "Decompress"); if (!mk || !open_ || !mk(5, 0, &h)) open_ = nullptr; } }
    if (!open_ || n < 9 || memcmp(p, "GZF1", 4)) return false; u32 raw; memcpy(&raw, p + 4, 4); if (raw > 1u << 26) return false; out.resize(raw); SIZE_T got = 0; return open_(h, p + 8, n - 8, out.data(), raw, &got) && got == raw;
}
static std::wstring g_userFonts;   // the fonts folder next to the program; .flf files in it are for the ASCII tab
static BOOL CALLBACK resFont(HMODULE m, LPCWSTR type, LPWSTR name, LONG_PTR) {
    if (!IS_INTRESOURCE(name) && !_wcsicmp(name, L"FIGLET")) return TRUE;
    HRSRC r = FindResourceW(m, name, type); if (!r) return TRUE; HGLOBAL h = LoadResource(m, r); std::vector<u8> d; if (!unpackFont((const u8*)LockResource(h), SizeofResource(m, r), d)) return TRUE; const u8* p = d.data(); DWORD n = (DWORD)d.size(), cnt = 0; std::string f = ttfFace(p, n); if (f.empty() || !AddFontMemResourceEx((void*)p, n, 0, &cnt)) return TRUE;
    std::string key; for (const wchar_t* c = name; *c; c++) key += (char)tolower(*c); const HandFont* hw = handFont(key); FontDef d2{ key, widen(f), key == "determination" || hw ? FW_NORMAL : FW_BOLD, false }; if (hw) { d2.who = hw->who; d2.shake = hw->shake; } g_fonts.push_back(d2); return TRUE;
}
static int CALLBACK faceSeen(const LOGFONTW*, const TEXTMETRICW*, DWORD, LPARAM l) { *(bool*)l = true; return 0; }
static void userFonts(const std::wstring& userDir) {   // .ttf and .otf files somebody put in the fonts folder
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((userDir + L"\\*.*").c_str(), &fd); if (h == INVALID_HANDLE_VALUE) return;
    do { std::wstring f = fd.cFileName; size_t dot = f.rfind(L'.'); if (dot == std::wstring::npos) continue; std::wstring e = f.substr(dot); if (_wcsicmp(e.c_str(), L".ttf") && _wcsicmp(e.c_str(), L".otf")) continue; std::string key = "*" + narrow(f.substr(0, dot)); if (fontId(key) >= 0) continue; std::wstring full = userDir + L"\\" + f; FILE* q = _wfopen(full.c_str(), L"rb"); if (!q) continue; std::vector<u8> d; u8 bf[65536]; size_t n; while ((n = fread(bf, 1, sizeof bf, q)) > 0) d.insert(d.end(), bf, bf + n); fclose(q); std::string face = ttfFace(d.data(), d.size()); if (!face.empty() && AddFontResourceExW(full.c_str(), FR_PRIVATE, 0)) g_fonts.push_back({ key, widen(face), 400, false }); } while (FindNextFileW(h, &fd)); FindClose(h);
}
static void loadFonts(const std::wstring& userDir) {
    g_userFonts = userDir; EnumResourceNamesW(0, (LPCWSTR)RT_RCDATA, resFont, 0); std::sort(g_fonts.begin(), g_fonts.end(), [](const FontDef& a, const FontDef& b) { return a.name < b.name; });
    std::vector<FontDef> hands; for (size_t i = 0; i < g_fonts.size();) if (g_fonts[i].who) { hands.push_back(g_fonts[i]); g_fonts.erase(g_fonts.begin() + i); } else i++;   // the handwriting stays together at the end of the list
    for (int i = 0; i < NHANDPEN; i++) { FontDef d{ HAND_PENS[i].name, L"", 400, false }; d.pen = i; if (const HandFont* hw = handFont(d.name)) d.who = hw->who; hands.push_back(d); }
    static const struct { const char* n; const wchar_t* f; int w; bool i; } SYS[] = { { "arial", L"Arial", 700, false }, { "arialblack", L"Arial Black", 400, false }, { "arialitalic", L"Arial", 700, true }, { "times", L"Times New Roman", 400, false }, { "timesbold", L"Times New Roman", 700, false }, { "timesitalic", L"Times New Roman", 700, true }, { "courier", L"Courier New", 700, false }, { "comicsans", L"Comic Sans MS", 700, false }, { "impact", L"Impact", 400, false }, { "verdana", L"Verdana", 700, false }, { "georgia", L"Georgia", 700, true }, { "tahoma", L"Tahoma", 700, false },
        { "trebuchet", L"Trebuchet MS", 700, false }, { "palatino", L"Palatino Linotype", 700, true }, { "garamond", L"Garamond", 700, false }, { "centurygothic", L"Century Gothic", 700, false }, { "franklin", L"Franklin Gothic Medium", 400, false }, { "lucidaconsole", L"Lucida Console", 400, false }, { "consolas", L"Consolas", 700, false }, { "segoescript", L"Segoe Script", 700, false }, { "segoeprint", L"Segoe Print", 700, false }, { "gabriola", L"Gabriola", 400, false }, { "inkfree", L"Ink Free", 400, false }, { "bahnschrift", L"Bahnschrift", 700, false }, { "sylfaen", L"Sylfaen", 400, false }, { "cambria", L"Cambria", 700, false }, { "georgiaroman", L"Georgia", 700, false }, { "yugothic", L"Yu Gothic", 700, false }, { "msgothic", L"MS Gothic", 400, false }, { "meiryo", L"Meiryo", 700, false } };
    HDC dc = GetDC(0); for (auto& s : SYS) { LOGFONTW lf = {}; lf.lfCharSet = DEFAULT_CHARSET; wcsncpy(lf.lfFaceName, s.f, 31); bool ok = false; EnumFontFamiliesExW(dc, &lf, faceSeen, (LPARAM)&ok, 0); if (ok) g_fonts.push_back({ s.n, s.f, s.w, s.i }); } ReleaseDC(0, dc); g_fonts.insert(g_fonts.end(), hands.begin(), hands.end()); userFonts(userDir);
}
struct Glyph { Path p; float adv = 0; };
static std::mutex g_gm; static std::map<u32, Glyph> g_gc;
static float fx(FIXED f) { return f.value + f.fract / 65536.f; }
static Glyph glyph(int font, wchar_t ch, int k = 0) {   // k: which version of the letter, for the pens that have several
    std::lock_guard<std::mutex> lk(g_gm); u32 key = (u32)(k & 7) << 28 | (u32)font << 16 | ch; auto it = g_gc.find(key); if (it != g_gc.end()) return it->second; Glyph g; const FontDef& fd = g_fonts[font]; if (fd.pen >= 0) { g.p = handGlyph(fd.pen, ch, k & 7, g.adv); g_gc[key] = g; return g; }
    HDC dc = CreateCompatibleDC(0); HFONT f = CreateFontW(-1000, 0, 0, 0, fd.weight, fd.italic, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, 0, ANTIALIASED_QUALITY, 0, fd.face.c_str()); HGDIOBJ of = SelectObject(dc, f); GLYPHMETRICS gm = {}; MAT2 id = { { 0, 1 }, { 0, 0 }, { 0, 0 }, { 0, 1 } }; DWORD n = GetGlyphOutlineW(dc, ch, GGO_NATIVE, &gm, 0, 0, &id);
    if (n != GDI_ERROR) {
        g.adv = gm.gmCellIncX / 1000.f; std::vector<u8> b(n + 4); if (n && GetGlyphOutlineW(dc, ch, GGO_NATIVE, &gm, n, b.data(), &id) != GDI_ERROR) for (DWORD o = 0; o + sizeof(TTPOLYGONHEADER) <= n;) {
            auto* h = (TTPOLYGONHEADER*)&b[o]; Ring r; auto P = [&](const POINTFX& q) { return V2{ fx(q.x) / 1000, -fx(q.y) / 1000 }; }; V2 at = P(h->pfxStart); r.push_back(at); DWORD q = o + sizeof(TTPOLYGONHEADER);
            while (q < o + h->cb) { auto* c = (TTPOLYCURVE*)&b[q]; if (c->wType == TT_PRIM_LINE) for (int i = 0; i < c->cpfx; i++) { at = P(c->apfx[i]); r.push_back(at); } else if (c->wType == TT_PRIM_QSPLINE) for (int i = 0; i + 1 < c->cpfx; i++) { V2 k = P(c->apfx[i]), e = P(c->apfx[i + 1]); if (i + 2 < c->cpfx) e = { (k.x + e.x) / 2, (k.y + e.y) / 2 }; bez2(r, at, k, e, 4); at = e; } else for (int i = 0; i + 2 < c->cpfx; i += 3) { V2 e = P(c->apfx[i + 2]); bez3(r, at, P(c->apfx[i]), P(c->apfx[i + 1]), e, 6); at = e; } q += sizeof(TTPOLYCURVE) + (c->cpfx - 1) * sizeof(POINTFX); }
            g.p.c.push_back(r); o += h->cb;
        }
    }
    SelectObject(dc, of); DeleteObject(f); DeleteDC(dc); g_gc[key] = g; return g;
}
struct Run { struct It { Path p; float x, adv; }; std::vector<It> g; float w = 0, y0 = 0, y1 = 0; };
static Run shapeText(const std::string& s_, int font) { const std::string s = ed(s_);
    Run r; std::wstring w = widen(s); float x = 0, lo = 1e9f, hi = -1e9f, xl = 1e9f, xh = -1e9f; const FontDef& fd = g_fonts[clampv(font, 0, (int)g_fonts.size() - 1)]; int at_ = 0; for (wchar_t c : w) { const int n_ = at_++; Glyph g = glyph(font, c, fd.pen >= 0 ? (n_ * 5 + c * 3 + (int)w.size()) & 7 : 0); V2 a, b;
        if (fd.shake > 0 && g.p.bounds(a, b)) { const int q = n_ * 31 + c; const float an = (hashf(q, 1, 77) - .5f) * .1f * fd.shake, k = 1 + (hashf(q, 2, 77) - .5f) * .12f * fd.shake, cs = cosf(an) * k, sn = sinf(an) * k, cx = (a.x + b.x) / 2; g.p.xf({ cs, sn, -sn, cs, cx - cs * cx, -sn * cx + (hashf(q, 3, 77) - .5f) * .05f * fd.shake }); }   // nobody writes the same letter twice
 if (g.p.bounds(a, b)) { lo = std::min(lo, a.y); hi = std::max(hi, b.y); xl = std::min(xl, a.x + x); xh = std::max(xh, b.x + x); } r.g.push_back({ g.p, x, g.adv }); x += g.adv; }
    if (hi < lo) { lo = -1; hi = 0; xl = 0; xh = 1; } for (auto& g : r.g) g.x -= xl; r.w = std::max(.01f, xh - xl); r.y0 = lo; r.y1 = hi; return r;
}
#include "handtext.h"

enum { LM_NONE, LM_WAVE, LM_BOUNCE, LM_SPIN, LM_TYPE, LM_JITTER, LM_POP, LM_DROP, LM_ROLL, LM_SWING, LM_SIZE, LM_SCATTER, LM_CHASE, LM_SPREAD, LM_COUNT };
enum { WP_NONE, WP_ARCH, WP_BULGE, WP_PINCH, WP_RISE, WP_PERSP, WP_WAVE, WP_SLANT, WP_SMILE, WP_FALL, WP_BACK, WP_SHRINK, WP_CRAWL, WP_FLAG, WP_STAIRS, WP_DOME, WP_BOWL, WP_ZIGZAG, WP_BOWTIE, WP_FISHEYE, WP_COUNT };
static const char* const WP_NAMES[] = { "straight", "arch", "bulge", "pinch", "rise", "perspective", "wavy", "slant", "smile", "falling", "back slant", "shrinking", "opening crawl", "flag", "stairs", "dome", "bowl", "zigzag", "bow tie", "fisheye" };
static_assert(sizeof WP_NAMES / sizeof *WP_NAMES == WP_COUNT, "a letter shape has no name");
struct TextOpt { int lm = 0, warp = 0; float stretch = 1.35f, t = 0; int align = 0, lines = 0; };   // lines: 0 picks one or two, whichever comes out bigger
static bool splitTwo(const std::string& s, std::string& a, std::string& b) { int best = -1; for (int i = 1; i + 1 < (int)s.size(); i++) if (s[i] == ' ' && (best < 0 || abs(2 * i - (int)s.size()) < abs(2 * best - (int)s.size()))) best = i; if (best < 0) return false; a = s.substr(0, best); b = s.substr(best + 1); return true; }
// letters laid into a box (canvas units), ready to paint
static Path textPath(const std::string& s_, int font, float x, float y, float w, float h, const TextOpt& o) {
    const std::string s = ed(s_); Raw raw_; Path out; if (font < 0 || font >= (int)g_fonts.size() || s.empty()) return out; Run r = shapeText(s, font); std::string l1, l2;
    if (o.lines != 1 && splitTwo(s, l1, l2)) {
        Run a = shapeText(l1, font), b = shapeText(l2, font); float h1 = std::max(.05f, r.y1 - r.y0), k1 = std::min(w / r.w, h / h1), k2 = std::min(w / std::max(a.w, b.w), h / (h1 * 2.15f));
        if (o.lines == 2 || k2 > k1 * 1.25f) { TextOpt q = o; q.lines = 1; Path p = textPath(l1, font, x, y, w, h * .48f, q); p.add(textPath(l2, font, x, y + h * .52f, w, h * .48f, q)); return p; }
    } float rh = std::max(.05f, r.y1 - r.y0); float px = 0, py = 0;
    if (o.lm == LM_WAVE || o.lm == LM_BOUNCE || o.lm == LM_DROP) py = h * .13f; if (o.lm == LM_POP || o.lm == LM_JITTER) { px = w * .04f; py = h * .07f; } if (o.lm == LM_ROLL || o.lm == LM_SWING || o.lm == LM_SCATTER) { px = w * .04f; py = h * .12f; } if (o.warp == WP_SLANT || o.warp == WP_BACK) px += h * .12f; x += px; w -= 2 * px; y += py; h -= 2 * py; if (w < 2 || h < 2) return out;
    float k = std::min(w / r.w, h / rh), sx = std::min(w / r.w, k * o.stretch), sy = std::min(h / rh, k * o.stretch), ox = x + (o.align < 0 ? 0 : o.align > 0 ? w - r.w * sx : (w - r.w * sx) / 2), oy = y + (h - rh * sy) / 2, W = r.w * sx, H = rh * sy; int n = (int)r.g.size();
    for (int i = 0; i < n; i++) {
        auto& g = r.g[i]; if (g.p.c.empty()) continue; float ph = (float)i / std::max(1, n), cx = g.x + g.adv / 2, cy = (r.y0 + r.y1) / 2, dx = 0, dy = 0, kx = 1, ky = 1, an = 0; float q = fractf(o.t - ph * .8f);
        switch (o.lm) { case LM_WAVE: dy = -sinf(TAU * (o.t - ph)) * .14f * rh; break; case LM_BOUNCE: dy = -fabsf(sinf(TAU * (o.t + ph) * .5f)) * .24f * rh + .12f * rh; break; case LM_SPIN: kx = std::max(.12f, fabsf(cosf(TAU / 2 * (o.t - ph)))); break; case LM_TYPE: if (ph > o.t * 1.35f) continue; break; case LM_JITTER: dx = (hashf(i, (int)(o.t * 12), 1) - .5f) * .09f; dy = (hashf(i, (int)(o.t * 12), 2) - .5f) * .12f * rh; break; case LM_POP: kx = ky = q < .3f ? 1 + .22f * sinf(q / .3f * TAU / 2) : 1; break; case LM_DROP: { float e = sat(o.t * 2.2f - ph); dy = -(1 - e * e) * .5f * rh; if (o.t * 2.2f - ph < -.1f) continue; break; }
            case LM_ROLL: an = q < .4f ? q / .4f * TAU : 0; break; case LM_SWING: an = .28f * sinf(TAU * (o.t - ph)); break; case LM_SIZE: kx = ky = .8f + .2f * sinf(TAU * (o.t - ph)); break; case LM_CHASE: if (imod(i - (int)(o.t * 4), 4) == 0) { kx = ky = 1.14f; dy = -.06f * rh; } break; case LM_SPREAD: dx = (cx - r.w / 2) * -.35f * (.5f + .5f * cosf(TAU * o.t)); break;
            case LM_SCATTER: { float e = 1 - smooth(0, .5f, o.t - ph * .25f) + smooth(.9f, 1, o.t); dx = (hashf(i, 1, 5) - .5f) * 1.6f * e; dy = (hashf(i, 2, 5) - .5f) * 1.4f * rh * e; an = (hashf(i, 3, 5) - .5f) * 6 * e; break; } }
        for (auto& c : g.p.c) {
            Ring z; size_t m = c.size(); for (size_t a = 0; a < m; a++) { V2 p = c[a], b = c[(a + 1) % m]; int sub = o.warp ? std::max(1, (int)(std::max(fabsf(b.x - p.x), fabsf(b.y - p.y)) / .07f)) : 1; for (int j = 0; j < sub; j++) { float f = (float)j / sub; z.push_back({ mixf(p.x, b.x, f), mixf(p.y, b.y, f) }); } }
            for (auto& p : z) {
                float ax = (p.x + g.x - cx) * kx, ay = (p.y - cy) * ky, ca = cosf(an), sa = sinf(an), gx = ax * ca - ay * sa + cx + dx, gy = ax * sa + ay * ca + cy + dy, u = gx / r.w, v = (gy - r.y0) / rh;
                switch (o.warp) { case WP_ARCH: v = v * .68f + .32f * (1 - sinf(u * TAU / 2)); break; case WP_BULGE: v = .5f + (v - .5f) * (.5f + .5f * sinf(sat(u) * TAU / 2)); break; case WP_PINCH: v = .5f + (v - .5f) * (1 - .5f * sinf(sat(u) * TAU / 2)); break; case WP_RISE: v = v * .7f + .3f * (1 - u); break; case WP_PERSP: v = .5f + (v - .5f) * (.42f + .58f * u); u = u * (.55f + .45f * u); break; case WP_WAVE: v = v * .76f + .12f + .12f * sinf(TAU * (u + o.t)); break; case WP_SLANT: u += (.5f - v) * .24f * H / W; break;
                case WP_SMILE: v = v * .68f + .32f * sinf(u * TAU / 2); break; case WP_FALL: v = v * .7f + .3f * u; break; case WP_BACK: u -= (.5f - v) * .24f * H / W; break; case WP_SHRINK: v = .5f + (v - .5f) * (1 - .58f * u); u = 1 - (1 - u) * (.55f + .45f * (1 - u)); break; case WP_CRAWL: u = .5f + (u - .5f) * (.5f + .5f * v); break;
                case WP_FLAG: v = v * .74f + .13f + .13f * sinf(TAU * (u * 1.5f - o.t)) * sat(u * 1.4f + .2f); break; case WP_STAIRS: v = v * .62f + .38f * (1 - floorf(sat(cx / r.w) * 4.99f) / 4); break; case WP_DOME: v = 1 - (1 - v) * (.5f + .5f * sinf(sat(u) * TAU / 2)); break; case WP_BOWL: v = v * (.5f + .5f * sinf(sat(u) * TAU / 2)); break;
                case WP_ZIGZAG: v = v * .74f + .26f * fabsf(fractf(u * 2) * 2 - 1); break; case WP_BOWTIE: v = .5f + (v - .5f) * (.45f + .55f * fabsf(u * 2 - 1)); break; case WP_FISHEYE: { float a = u * 2 - 1, k2 = 1 - a * a; u = .5f + .5f * a * (1 + .28f * k2); v = .5f + (v - .5f) * (.62f + .38f * k2); break; } }
                p = { ox + u * W, oy + v * H };
            }
            out.c.push_back(z);
        }
    }
    return out;
}
enum { DP_NONE, DP_SHADOW, DP_EXTRUDE, DP_DOUBLE, DP_LONG, DP_ECHO, DP_RISO, DP_STICKER, DP_GLOW, DP_UP, DP_DEEP, DP_SOFT, DP_COUNT };
static const char* const DP_NAMES[] = { "none", "hard shadow", "extruded", "double outline", "long shadow", "echo", "misprint", "sticker edge", "glow", "raised left", "deep block", "dithered shadow" };
static_assert(sizeof DP_NAMES / sizeof *DP_NAMES == DP_COUNT, "a depth has no name");
static void paintWord(Cv& cv, const Path& p, Sty s, int depth, C4 side) {
    M23 id; float S = s.S;
    if (s.fill == F_FIRE || s.fill == F_BLOOD) {
        Reg r = fillPath(p, id, cv.w, cv.h, 1, false); if (r.ok() && s.fill == F_FIRE) flames(cv, r, s.t, S, std::max(5 * S, r.h * .5f), s.seed);
        else if (r.ok()) { Path dr; int n = std::max(4, r.w / (int)(S * 7)); for (int i = 0; i < n; i++) { int x = clampv((int)((i + hashf(i, 1, s.seed)) / n * r.w), 0, r.w - 1), y = r.h - 1; while (y > 0 && !r.m[(size_t)y * r.w + x]) y--; if (y < r.h / 3) continue; float ph = fractf(s.t + hashf(i, 2, s.seed)), ln = r.h * (.1f + .3f * hashf(i, 3, s.seed)) * (.55f + .45f * ph), w = S * (1.1f + 1.3f * hashf(i, 4, s.seed)), X = (float)x + r.x0, Y = (float)y + r.y0 - S; Path l; l.c.push_back({ { X, Y }, { X, Y + ln } }); dr.add(stroke(l, w)); dr.add(pEll(X, Y + ln, w * .85f, w * 1.15f, 12)); if (ph > .7f) dr.add(pEll(X, Y + ln + (ph - .7f) * r.h * 1.2f, w * .6f, w * .9f, 10)); } Path q = p; q.add(dr); paintPath(cv, q, id, s); return; }
    }
    if (depth == DP_SHADOW) { Sty q = s; q.fill = F_FLAT; q.a = side; q.ink = side; paintPath(cv, p, { 1, 0, 0, 1, 2 * S, 2 * S }, q); }
    if (depth == DP_EXTRUDE) { int n = 4; Sty q = s; q.fill = F_FLAT; q.ink = s.ink; q.a = s.ink; paintPath(cv, p, { 1, 0, 0, 1, (n + .2f) * S, (n + .2f) * S }, q); q.ow = 0; for (int i = n * 2; i >= 1; i--) { q.a = mulc(side, .55f + .45f * (1 - (float)i / (n * 2))); paintPath(cv, p, { 1, 0, 0, 1, i * S / 2, i * S / 2 }, q); } }
    if (depth == DP_DOUBLE) { Sty q = s; q.fill = F_FLAT; q.a = q.ink = s.ink; q.ow = s.ow + 3.2f * S; paintPath(cv, p, id, q); q.a = q.ink = side; q.ow = s.ow + 2.1f * S; paintPath(cv, p, id, q); }
    if (depth == DP_LONG || depth == DP_DEEP) { int n = depth == DP_LONG ? 12 : 9; Sty q = s; q.fill = F_FLAT; q.ow = 0; for (int i = n; i >= 1; i--) { q.a = depth == DP_LONG ? mulc(side, .5f) : mulc(side, .4f + .5f * (1 - (float)i / n)); paintPath(cv, p, { 1, 0, 0, 1, i * S * .7f, i * S * .7f }, q); } }
    if (depth == DP_ECHO) for (int i = 3; i >= 1; i--) { Sty q = s; q.fill = F_FLAT; q.a = i & 1 ? side : s.pal[4]; q.ow = s.ow * .7f; paintPath(cv, p, { 1, 0, 0, 1, i * 2 * S, i * 1.6f * S }, q); }
    if (depth == DP_RISO) { Sty q = s; q.fill = F_FLAT; q.ow = 0; q.a = s.pal[3]; paintPath(cv, p, { 1, 0, 0, 1, -1.6f * S, -1 * S }, q); q.a = side; paintPath(cv, p, { 1, 0, 0, 1, 1.8f * S, 1.2f * S }, q); s.ow = 0; }
    if (depth == DP_STICKER) { Sty q = s; q.fill = F_FLAT; q.a = q.ink = { .1f, .1f, .12f, 1 }; q.ow = s.ow + 3 * S; paintPath(cv, p, { 1, 0, 0, 1, S * .9f, S * .9f }, q); q.a = q.ink = { 1, 1, 1, 1 }; paintPath(cv, p, id, q); }
    if (depth == DP_GLOW || depth == DP_SOFT) {
        bool soft = depth == DP_SOFT; Reg r = fillPath(p, soft ? M23{ 1, 0, 0, 1, 1.6f * S, 1.8f * S } : id, cv.w, cv.h, (int)(5 * S), true);
        if (r.ok()) for (int y = 0; y < r.h; y++) for (int x = 0; x < r.w; x++) { float d = -r.d[(size_t)y * r.w + x] / S; if (d > (soft ? 3.2f : 4.2f)) continue; int X = (int)((x + r.x0) / S), Y = (int)((y + r.y0) / S); if (soft) { if (sat(1 - d / 3.2f) * 64 > BAYER[imod(Y, 8)][imod(X, 8)] + .5f) cv.put(x + r.x0, y + r.y0, { .06f, .06f, .1f, 1 }); } else if (d < 2.6f || ((X + Y) & 1)) cv.put(x + r.x0, y + r.y0, d < 2 ? mixc(side, { 1, 1, 1, 1 }, .35f) : side); }
    }
    if (depth == DP_UP) { int n = 4; Sty q = s; q.fill = F_FLAT; q.a = q.ink = s.ink; paintPath(cv, p, { 1, 0, 0, 1, -(n + .2f) * S, (n + .2f) * S }, q); q.ow = 0; for (int i = n * 2; i >= 1; i--) { q.a = mulc(side, .55f + .45f * (1 - (float)i / (n * 2))); paintPath(cv, p, { 1, 0, 0, 1, -i * S / 2, i * S / 2 }, q); } }
    paintPath(cv, p, id, s);
}

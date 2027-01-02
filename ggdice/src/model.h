// model.h - shapes, numbering, the look of a die, a whole set, ready-made looks, and the save format
#pragma once
#include "shapes.h"

// ---- the look of a die ----
// files and the shader count on this order: only ever add behind the last one
enum { F_OPA_A, F_OPA_B, F_PATTERN, F_PSCALE, F_SWIRL, F_CONTRAST, F_TINT, F_IOR, F_GLIT, F_GLITSZ, F_HOLO, F_FOIL, F_FOILSZ, F_ROUGH, F_IRID, F_DISP, F_METAL, F_ROUND, F_CORE, F_CORESZ, F_INKMETAL, F_INKGLOW, F_TRIM, F_NUMSZ, F_LIQUID, F_PGLOW, F_EDGE, F_HOLLOW,
       F_GLOW, F_UV, F_CHANGE, F_RATE, F_STONE, F_CAGE, F_RAISED, F_DICHRO, F_CRACK, F_SOFT, F_GRATE, F_INCL, F_INCLK, F_MAGNET, F_HOVER, F_ACTS, NF };
enum { K_A, K_B, K_GLIT, K_FOIL, K_CORE, K_INK, K_NEON, K_SHIFT, K_GLOW, K_INCL, NK };
static const int NF2 = 24, NK2 = 6, NF3 = 28, NK3 = 7, NF4 = 43, NK4 = 10;   // how many of each the files of version 1 and 2, those of version 3 and those of version 4 have
enum { P_SOLID, P_SWIRL, P_MARBLE, P_FADE, P_LAYERS, P_SMOKE, P_SPECKLE, P_RIBBONS, P_CIRCUIT, P_RINGS, P_HEX, P_DATA, P_WOOD, P_DAMASCUS, P_MOKUME, P_METEOR, P_ABALONE, P_GEODE, P_OCEAN, P_FLORAL, P_NEBULA, P_SPLIT, P_STAINED, P_OPAL, P_SHEEN, P_RIND, P_STONE, PATS };
static const char* PATTERNS[PATS] = { "Solid", "Swirl", "Marble", "Fade", "Layers", "Smoke", "Speckle", "Ribbons", "Circuit", "Rings", "Hex mesh", "Data", "Wood grain", "Damascus", "Mokume gane", "Meteorite", "Abalone", "Geode", "Ocean wave", "Painted flowers", "Nebula", "Split pour", "Stained glass", "Opal fire", "Blue sheen", "Rind", "Natural stone" };
enum { CO_NONE, CO_PEARL, CO_EYE, CO_PLANET, CO_EMBER, CO_METAL, CO_REACTOR, CO_LIQUID, CO_POTION, CO_HOURGLASS, CO_DIE, CO_FLOATING, CO_LED, CO_HOLE, CO_BEETLE, CO_SPIDER, CO_OCTOPUS, CO_AMMONITE, CO_TRILOBITE, CO_SKULL, CO_FLOWER, CO_COIN, CORS, CO_TESS = CORS, CO_STORM, CO_BULB, CO_MOEBIUS, CO_MORPH, CORS_ALL };   // from CO_TESS on: what the impossible dice are made of (shapes.h, ST_TESS and up). Never in the list, the style of the die puts them in
static const char* CORES[CORS] = { "Nothing", "Pearl", "Eyeball", "Planet", "Ember", "Liquid metal", "Reactor", "Liquid core", "Potion", "Hourglass", "Smaller die", "Floating die", "LED lights", "Black hole", "Beetle", "Spider", "Octopus", "Ammonite", "Trilobite", "Skull", "Flower", "Old coin" };
// ---- other numbers on the six sides. Files hold these numbers: only ever add behind the last one
enum { NS_PLAIN, NS_EFRON_A, NS_EFRON_B, NS_EFRON_C, NS_EFRON_D, NS_SICHER_A, NS_SICHER_B, NS_MIWIN_3, NS_MIWIN_4, NS_MIWIN_5, NS_FUDGE, SCHEMES };
static const char* SCHEME[SCHEMES] = { "1 to 6", "Efron A: 4 4 4 4 0 0", "Efron B: 3 3 3 3 3 3", "Efron C: 6 6 2 2 2 2", "Efron D: 5 5 5 1 1 1", "Sicherman: 1 2 2 3 3 4", "Sicherman: 1 3 4 5 6 8", "Miwin III: 1 2 5 6 7 9", "Miwin IV: 1 3 4 5 8 9", "Miwin V: 2 3 4 6 7 8", "Fudge: + + blank blank - -" };
static const char* SCHEME_TIP[SCHEMES] = { "", "Beats B two times in three", "Beats C two times in three", "Beats D two times in three", "Beats A two times in three", "With its partner the totals come as often as with two normal dice", "With its partner the totals come as often as with two normal dice", "Beats IV 17 times in 36", "Beats V 17 times in 36", "Beats III 17 times in 36", "Plus, nothing or minus, a third each" };
static const int SCHEME_V[SCHEMES][6] = { { 1, 2, 3, 4, 5, 6 }, { 0, 0, 4, 4, 4, 4 }, { 3, 3, 3, 3, 3, 3 }, { 2, 2, 2, 2, 6, 6 }, { 1, 1, 1, 5, 5, 5 }, { 1, 2, 2, 3, 3, 4 }, { 1, 3, 4, 5, 6, 8 }, { 1, 2, 5, 6, 7, 9 }, { 1, 3, 4, 5, 8, 9 }, { 2, 3, 4, 6, 7, 8 }, { -1, -1, 0, 0, 1, 1 } };   // what stands where a normal die has its 1 to 6
static const int STONES = 29; static const char* STONE[STONES] = { "Malachite", "Lapis lazuli", "Pearl", "Goldstone", "Banded agate", "Blue lace agate", "Crazy lace agate", "Sardonyx", "Moss agate", "Tiger's eye", "Pietersite", "Turquoise", "Howlite", "Red jasper", "Picture jasper", "Ocean jasper", "Bloodstone", "Rhodonite", "Rhodochrosite", "Charoite", "Sodalite", "Larimar", "Amazonite", "Unakite", "Dalmatian stone", "Zebra stone", "Snowflake obsidian", "Petrified wood", "Ammolite" };   // in the order of rock() in stone.glsl
enum { CH_NEVER, CH_ANGLE, CH_FADE, CH_CYCLE, CH_LAMP, CHANGES }; static const char* CHANGE[CHANGES] = { "Never", "By view angle", "Slowly over time", "Through all colors", "By lamp color" };
enum { IN_NEEDLES, IN_BUBBLES, IN_PETALS, INCLS }; static const char* INCL[INCLS] = { "Needles", "Bubbles", "Petals" };
// ---- how a material behaves on the table. Files hold these numbers: only ever add behind the last one
enum { AC_LOOK, AC_RESIN, AC_GLASS, AC_GEM, AC_STONE, AC_CERAMIC, AC_WOOD, AC_HARDWOOD, AC_CORK, AC_BONE, AC_STEEL, AC_TITANIUM, AC_ALUMINUM, AC_BRASS, AC_SILVER, AC_GOLD, AC_TUNGSTEN, AC_RUBBER, AC_SILICONE, AC_JELLY, AC_LEATHER, AC_WAX, AC_ICE, AC_AEROGEL, ACTS };
static const char* ACT[ACTS] = { "What it is made of", "Resin", "Glass", "Gemstone", "Stone", "Ceramic", "Wood", "Hardwood", "Cork", "Bone", "Steel", "Titanium", "Aluminum", "Brass", "Silver", "Gold", "Tungsten", "Rubber", "Silicone", "Jelly", "Leather", "Wax", "Ice", "Aerogel" };
struct Acts { float dens = 1.2f, bounce = 1, grip = 1, roll = 0, drag = .12f, pitch = 1, ring = 1, dull = 0, loud = 1; };   // g per cubic cm; bounce and grip next to resin; what slows it down while it rolls, and in the air; the sound: how high, how long, how much of a thud, how loud
static const Acts ACTING[ACTS] = {
    {}, {}, { 2.5f, .99f, .75f, 0, .08f, 1.55f, 2.2f, 0, 1 }, { 3.6f, 1.00f, .70f, 0, .07f, 1.75f, 1.6f, 0, 1 }, { 2.7f, .82f, 1.15f, .15f, .08f, .85f, .8f, .3f, 1.1f }, { 2.4f, .92f, 1, .05f, .08f, 1.35f, 2.6f, 0, 1.05f },
    { .65f, .74f, 1.35f, .35f, .16f, .52f, .7f, .6f, .85f }, { 1.05f, .84f, 1.2f, .2f, .13f, .66f, .9f, .4f, .95f }, { .22f, .80f, 1.9f, 1.f, .55f, .30f, .4f, .9f, .35f }, { 1.9f, .84f, 1.05f, .1f, .10f, .95f, .8f, .2f, .9f },
    { 7.8f, 1.00f, .85f, 0, .04f, 1.30f, 5, .1f, 1.25f }, { 4.5f, 1.04f, .85f, 0, .06f, 1.50f, 4, 0, 1.1f }, { 2.7f, .95f, .9f, 0, .08f, 1.65f, 3, 0, 1 }, { 8.5f, .78f, 1, .1f, .04f, 1.05f, 6, .1f, 1.25f }, { 10.4f, .66f, 1, .2f, .03f, .95f, 7, .1f, 1.25f }, { 19.3f, .36f, 1.1f, .6f, .02f, .55f, 1.6f, .8f, 1.4f }, { 19.2f, .72f, .9f, .1f, .02f, 1.1f, 2.5f, .7f, 1.4f },
    { 1.15f, 1.55f, 1.8f, 0, .12f, .20f, .4f, 1, .55f }, { 1.1f, 1.30f, 1.9f, .3f, .12f, .24f, .35f, .9f, .4f }, { 1.05f, .60f, 1.9f, 2.f, .13f, .16f, .3f, 1, .4f }, { .9f, .46f, 1.9f, 1.f, .14f, .26f, .3f, 1, .45f }, { .92f, .40f, 1.6f, .7f, .14f, .40f, .35f, .8f, .5f }, { .92f, .72f, .30f, 0, .13f, 1.25f, .9f, 0, .85f }, { .1f, .62f, 1.4f, .3f, 2.f, 1.1f, .3f, 0, .22f } };
struct Look {
    float f[NF] = { .05f, .5f, 0, 3, .5f, .5f, .5f, 1.56f, 0, .4f, 0, 0, .5f, 0, 0, 0, 0, .25f, 0, .5f, 1, 0, 0, .8f, 0, 0, 0, 0, 0, 0, 0, .4f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; u32 c[NK] = { 0x8A2BE2, 0xF4F0FF, 0xFFE9B0, 0xFFC24A, 0xF6EEE6, 0xFFD27A, 0x20E0FF, 0x20D0C0, 0x60FF90, 0xF0C060 };
};
static const float LO[NF] = { 0, 0, 0, 1, 0, 0, 0, 1.02f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, .15f, 0, 0, 0, .4f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, HI[NF] = { 1, 1, PATS - 1, 9, 1, 1, 1, 4, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, CORS - 1, 1, 1, 1, 1, 1.1f, 1, 1, 1, 1, 1, 1, CHANGES - 1, 1, STONES - 1, 1, 1, 1, 1, 1, 1, 1, INCLS - 1, 1, 1, ACTS - 1 };
static Acts actsOf(const Look& k) {   // how a die with this look behaves
    const float* f = k.f; const int a = (int)(f[F_ACTS] + .5f), p = (int)(f[F_PATTERN] + .5f), co = (int)(f[F_CORE] + .5f); const bool metal = f[F_METAL] > .5f; int m = a;
    if (!a) m = metal ? AC_STEEL : p == P_WOOD ? AC_WOOD : p == P_STONE || p == P_GEODE ? AC_STONE : p == P_ABALONE ? AC_BONE : p == P_OPAL || p == P_SHEEN || p == P_RIND ? AC_GEM : p == P_STAINED || f[F_CRACK] > .5f || f[F_DICHRO] > .5f ? AC_GLASS : f[F_IOR] > 1.59f && f[F_OPA_A] < .5f ? AC_GEM : AC_RESIN;
    Acts q = ACTING[m]; if (!a && m == AC_RESIN && f[F_SOFT] > 0) { const Acts& r = ACTING[AC_RUBBER]; float s = f[F_SOFT]; q.bounce += (r.bounce - q.bounce) * s; q.grip += (r.grip - q.grip) * s; q.pitch += (r.pitch - q.pitch) * s; q.ring += (r.ring - q.ring) * s; q.dull += s; q.loud += (r.loud - q.loud) * s; }   // the Rubber dial
    if (f[F_CAGE] > .005f) { q.dens *= .35f; q.pitch *= 1.25f; q.loud *= .8f; } else if (!metal && (co == CO_LIQUID || co == CO_POTION)) q.roll += .9f; else if (!metal && co == CO_METAL) q.dens += 3; return q;   // hollow is light, and what sloshes about inside takes the swing out of it
}
static int actsNamed(const char* n) {   // the materials that have a name
    static const struct { int a; const char* n; } T[] = { { AC_GOLD, "|Yellow gold|Rose gold|White gold|Black gold|Platinum|Gold|" }, { AC_SILVER, "|Sterling silver|Frozen mercury|Lead|" }, { AC_BRASS, "|Copper|Brass|Bronze|Copper patina|Mokume gane|Bismuth|" }, { AC_TITANIUM, "|Blue titanium|Rainbow titanium|" }, { AC_STEEL, "|Steel|Brushed steel|Damascus steel|Meteorite|" }, { AC_ALUMINUM, "|Aluminum|" }, { AC_TUNGSTEN, "|Tungsten|" },
        { AC_WOOD, "|Walnut|Maple|Oak|Cherry|Birch|Bamboo|" }, { AC_HARDWOOD, "|Ebony|Purpleheart|Rosewood|" }, { AC_CORK, "|Cork|" }, { AC_GLASS, "|Clear glass|Bottle glass|Cobalt glass|Crackle glass|Dichroic glass|Milk glass|Window glass|Lead crystal|Uranium glass|Neodymium glass|Goldstone|Obsidian|Moldavite|Forged carbon|" }, { AC_CERAMIC, "|Porcelain|Painted porcelain|Celadon ceramic|Raku ceramic|Terracotta|Stoneware|" },
        { AC_BONE, "|Abalone|Mother of pearl|Bone|Pearl|" }, { AC_RUBBER, "|Rubber|Red rubber|Blue rubber|" }, { AC_SILICONE, "|Silicone|" }, { AC_RESIN, "|Clear resin|Solid resin|Amber|Acrylic|" }, { AC_JELLY, "|Water|Honey|Cola|Gummy candy|" }, { AC_ICE, "|Ice|" }, { AC_AEROGEL, "|Aerogel|" }, { AC_LEATHER, "|Leather|" }, { AC_WAX, "|Wax|" }, { AC_STONE, "|Concrete|White marble|Black marble|Pyrite|Hematite|Germanium|" } };
    std::string s = std::string("|") + n + "|"; for (auto& t : T) if (strstr(t.n, s.c_str())) return t.a; return 0;
}

enum { FK_NUMBER, FK_PIPS, FK_TEXT, FK_SYMBOL, FK_DRAWN, FK_BLANK, FK_RUNE, FKS };
static const char* FACE_KIND[FKS] = { "Number", "Pips", "Text", "Symbol", "Drawn", "Blank", "Runes" };
static const int DRAW = 96;   // hand-drawn faces are DRAW x DRAW
struct FaceArt { int kind = FK_NUMBER, sym = 0; std::string text; std::vector<u8> px; };
struct DieDef { int shape = D20; float size = 1; Look look; std::string font = "Georgia"; bool bold = true, spin = false; std::vector<FaceArt> face; int scheme = 0, opt = 0; };   // spin: spindown, the numbers follow each other around the die. scheme: other numbers on a die with six sides (NS_). opt: a lightning die is struck opt + 1 times
static const float MM = 16, SIZE_LO = 5 / MM, SIZE_HI = 80 / MM;   // a die of size 1 is 16 mm
static bool schemed(const DieDef& d) { return d.scheme > 0 && d.scheme < SCHEMES && g_shape[d.shape].sides == 6 && !zeroBased(d.shape); }
static int numOf(const DieDef& d, int f) { const Shape& s = g_shape[d.shape]; const int v = d.spin ? s.spin[f] : s.num[f]; return schemed(d) && v >= 1 && v <= 6 ? SCHEME_V[d.scheme][v - 1] : v; }

// ---- lamps ----
enum { LK_BOX, LK_ROUND, LK_RING, LK_WINDOW, LK_BALL, LK_CANDLE, LKS };
static const char* LAMP_KIND[LKS] = { "Soft box", "Round lamp", "Ring light", "Window", "Glow ball", "Candle" };
struct LampDef { int kind = LK_BOX; bool on = true; float az = 0, el = 45, w = .4f, h = .4f, roll = 0, soft = .12f, power = 8, x = 0, z = 0; u32 col = 0xFFFFFF; bool local() const { return kind >= LK_BALL; } };   // distant: degrees and size seen from one unit away. On the table: w is the size of the glow, h how high it stands
struct Box { float az, el, hw, hh; u32 col; float k; };
struct Lighting { const char* name; u32 top, hor, bot; float amb, expo; std::vector<Box> b; };
static const int LIGHTINGS = 9;
static const Lighting LIGHTS[LIGHTINGS] = {
    { "Soft boxes", 0xA8B0C8, 0x8890A8, 0x40404C, .5f, 1.0f, { {-48,50,.42f,.42f,0xFFF6EC,10}, {62,38,.22f,.6f,0xE4EEFF,7}, {168,33,.8f,.05f,0xFFFFFF,9}, {20,80,.3f,.3f,0xFFFFFF,4} } },
    { "Golden hour", 0x6888C0, 0xF0A868, 0x60402C, .55f, 1.0f, { {-68,24,.24f,.24f,0xFFB050,30}, {110,55,.5f,.4f,0xA0C0FF,2.2f}, {172,30,.6f,.05f,0xFFC890,9} } },
    { "Neon", 0x141028, 0x2A1850, 0x100818, .8f, 1.15f, { {-70,34,.1f,.8f,0xFF20A0,26}, {70,34,.1f,.8f,0x20B0FF,26}, {176,30,.8f,.035f,0x9040FF,26}, {0,78,.22f,.22f,0xFFFFFF,5} } },
    { "Moonlight", 0x1C2C50, 0x283C60, 0x080C14, .7f, 1.3f, { {40,55,.16f,.16f,0xC8DCFF,40}, {-120,30,.6f,.3f,0x4870C0,2.5f} } },
    { "Gallery", 0xF4F2F0, 0xE8E4E0, 0xA8A098, .62f, .85f, { {-30,62,.5f,.2f,0xFFFFFF,9}, {30,62,.5f,.2f,0xFFFFFF,9}, {180,40,.6f,.07f,0xFFFFFF,7} } },
    { "Candle glow", 0x281408, 0x3C1C0C, 0x140804, .8f, 1.25f, { {-55,26,.09f,.17f,0xFFB060,80}, {48,20,.07f,.14f,0xFFA850,60}, {170,24,.08f,.15f,0xFFC070,50} } },
    { "Chrome lab", 0x5A6484, 0x10101C, 0x181422, .9f, 1.05f, { {-32,58,.75f,.13f,0xF4F8FF,12}, {-82,24,.12f,.9f,0xFF2E9A,17}, {82,24,.12f,.9f,0x27E0FF,17}, {170,34,.9f,.06f,0xC8D4FF,11}, {40,74,.10f,.5f,0xFFFFFF,10} } },
    { "Black light", 0x1A0840, 0x241058, 0x0C0420, .7f, 1.2f, { {-50,46,.12f,.8f,0x5A20FF,13}, {55,40,.12f,.8f,0x5A20FF,11}, {172,30,.8f,.04f,0x8050FF,12} } },
    { "Lights out", 0x0C1018, 0x10141E, 0x05060A, .6f, 1.4f, { {30,60,.2f,.2f,0x90A8D8,4}, {-130,28,.7f,.06f,0x6080C0,3} } } };
static const int MAXLAMP = 8;

// ---- props ----
enum { MT_FELT, MT_WOOD, MT_MARBLE, MT_LACQUER, MT_LEATHER, MT_METAL, MT_STONE, MT_CLEAR, MT_BLOCKS, MT_CONCRETE, MT_BAMBOO, MT_RUST, MT_VERDI, MT_CARBON, MT_TERRAZZO, MT_NEON, MTS, MT_WAX = MTS };   // files and the shader use these numbers; the wax is never saved and always comes last
static const char* MATERIAL[MTS] = { "Felt", "Wood", "Marble", "Lacquer", "Leather", "Metal", "Brick", "Clear plastic", "Castle stone", "Concrete", "Bamboo", "Rusty iron", "Old copper", "Carbon fiber", "Terrazzo", "Neon glow" };
static const u32 MAT_COL[MTS + 1] = { 0x7A1828, 0x7A4A2A, 0xE8E4E0, 0x140C1A, 0x5A2C1A, 0xD8A850, 0x8A8480, 0xBFE4FF, 0xA09A8C, 0xA8A8A4, 0xC8A858, 0xA0522A, 0x5FA890, 0x30343A, 0xE8E0D4, 0x30E0FF, 0xF6E8D0 };
static const float MAT_GLOSS[MTS + 1] = { 0, .6f, .92f, .97f, .45f, .86f, .1f, 1, .08f, .1f, .62f, .2f, .35f, .95f, .93f, 0, .3f }, MAT_DARK[MTS + 1] = { .55f, .32f, .3f, 1, .5f, .8f, .5f, 1, .5f, .6f, .4f, .25f, .4f, .25f, .6f, 1, 1 };
enum { PR_TOWER, PR_CUP, PR_TRAY, PRS };
static const char* PROP_KIND[PRS] = { "Dice tower", "Dice cup", "Dice tray" };
static const int PSTYLES[PRS] = { 6, 3, 3 }; enum { IN_RAMPS, IN_SPIRAL, IN_FREE, INS };
static const char* INSIDE[INS] = { "Zigzag ramps", "Winding ramps", "Free fall" };
static const char* PROP_STYLE[PRS][6] = { { "Plain", "Castle", "Deco", "Pagoda", "Gothic", "Clock" }, { "Classic", "Banded", "Goblet" }, { "Square", "Round", "Hexagon" } };
struct PropDef { int kind = PR_TOWER, style = 0; bool on = true, front = false, tray = false, moved = false; int matA = MT_WOOD, matB = MT_METAL, floor = MT_FELT; u32 colA = 0x7A4A2A, colB = 0xD8A850, colF = 0x7A1828; float size = 1, x = 0, z = 0, yaw = 0; int matC = MT_WOOD, inside = IN_RAMPS; u32 colC = 0x7A4A2A; float tall = 1, wide = 1; };   // matC, inside, tall, wide: only towers, their ramps. moved: put somewhere by hand instead of finding its own spot
static const int MAXPROP = 6;
static PropDef newProp(int kind) {
    PropDef p; p.kind = kind; if (kind == PR_TOWER) { p.style = 1; p.matA = MT_STONE; p.matB = MT_WOOD; } if (kind == PR_CUP) { p.matA = MT_LEATHER; p.matB = MT_METAL; } p.colA = MAT_COL[p.matA]; p.colB = MAT_COL[p.matB]; return p;
}
static LampDef newLamp(int kind) { LampDef l; l.kind = kind; if (kind == LK_ROUND) l.w = l.h = .3f; if (kind == LK_RING) { l.w = l.h = .45f; l.power = 14; } if (kind == LK_WINDOW) { l.w = .5f; l.h = .6f; l.az = -60; l.el = 38; l.soft = .04f; } if (kind == LK_BALL) { l.w = .7f; l.h = 1.4f; l.power = 12; l.col = 0x60C8FF; } if (kind == LK_CANDLE) { l.w = .24f; l.h = 2.2f; l.power = 70; l.col = 0xFFB060; } return l; }

struct SceneDef {
    int light = 0, table = 1; float turn = 0, bright = 1, lens = .25f, glare = .5f, gloss = .5f; u32 col = 0x5A3A24; u32 sky[3]; float amb, expo, uv = 0; std::vector<LampDef> lamp; std::vector<PropDef> prop; SceneDef() { lighting(0); }
    void lighting(int k) { const Lighting& L = LIGHTS[k]; light = k; sky[0] = L.top; sky[1] = L.hor; sky[2] = L.bot; amb = L.amb; expo = L.expo; uv = k == 7; std::vector<LampDef> keep; for (auto& l : lamp) if (l.local()) keep.push_back(l); lamp.clear(); for (auto& b : L.b) { LampDef l; l.az = b.az; l.el = b.el; l.w = b.hw; l.h = b.hh; l.col = b.col; l.power = b.k; lamp.push_back(l); } for (auto& l : keep) if ((int)lamp.size() < MAXLAMP) lamp.push_back(l); }
};
struct SetDef { std::vector<DieDef> d; SceneDef s; int game = -1; };   // game: which of the ready-made games (games.h), -1 none
static int gameIndex(const std::string& key); static const char* gameKey(int i);
static DieDef newDie(int shape, const DieDef* like = nullptr) { needShape(shape); DieDef d; if (like) { d.look = like->look; d.font = like->font; d.bold = like->bold; d.spin = like->spin; d.scheme = like->scheme; d.opt = like->opt; } d.shape = shape; d.face.assign(g_shape[shape].sides, FaceArt()); if (shape == D6 && !like) for (auto& f : d.face) f.kind = FK_PIPS; return d; }
static int faceTotal(const SetDef& s) { int n = 0; for (auto& d : s.d) n += (int)d.face.size(); return n; }
static std::string faceName(const DieDef& d, int f) { const FaceArt& a = d.face[f]; extern const char* SYM_NAME[]; int v = numOf(d, f); if (a.kind == FK_TEXT) return a.text.empty() ? "blank" : a.text; if (a.kind == FK_SYMBOL) return SYM_NAME[a.sym]; if (a.kind == FK_DRAWN) return "drawing"; if (a.kind == FK_BLANK) return "blank"; if (schemed(d) && d.scheme == NS_FUDGE) return v > 0 ? "+" : v < 0 ? "-" : "blank"; if (d.shape == D100) return v ? std::to_string(v * 10) : "00"; return std::to_string(v); }
static bool faceCounts(const DieDef& d, int f) { return d.face[f].kind <= FK_PIPS || d.face[f].kind == FK_RUNE; }

// ---- ready-made looks ----
struct Preset { const char* name; Look k; std::string font; };
static std::vector<Preset> g_presets; static int Y2K0 = 0, FX0 = 0, INS0 = 0, MAT0 = 0;   // where the chrome and neon looks begin, the special effects, the ones with something inside, the materials
static int presetIndex(const char* n) { for (int i = 0; i < (int)g_presets.size(); i++) if (!strcmp(g_presets[i].name, n)) return i; return 0; }
static void makePresets() {
    auto add = [](const char* n, const char* font, u32 a, u32 b, u32 ink, std::initializer_list<std::pair<int, float>> fs, std::initializer_list<std::pair<int, u32>> cs = {}) { Preset p; p.name = n; p.font = font; p.k.c[K_A] = a; p.k.c[K_B] = b; p.k.c[K_INK] = ink; for (auto& f : fs) p.k.f[f.first] = f.second; for (auto& c : cs) p.k.c[c.first] = c.second; g_presets.push_back(p); };
    add("Amethyst", "Georgia", 0x9A3CF0, 0xE9C8FF, 0xFFD27A, { {F_PATTERN,5},{F_OPA_A,.04f},{F_OPA_B,.42f},{F_PSCALE,3},{F_TINT,.55f} });
    add("Dragon hoard", "Georgia", 0xB01020, 0xFF7A20, 0xFFD88A, { {F_PATTERN,1},{F_OPA_A,.05f},{F_OPA_B,.3f},{F_FOIL,.62f},{F_FOILSZ,.45f},{F_TINT,.6f} }, { {K_FOIL,0xFFC040} });
    add("Mermaid", "Georgia", 0x18C8C0, 0x7A50FF, 0xF4F8FF, { {F_PATTERN,3},{F_OPA_A,.08f},{F_OPA_B,.12f},{F_GLIT,.75f},{F_GLITSZ,.35f},{F_HOLO,.7f},{F_SWIRL,.8f},{F_TINT,.45f} }, { {K_GLIT,0xC8FFF4} });
    add("Diamond", "Times New Roman", 0xF6FBFF, 0xFFFFFF, 0x30343C, { {F_OPA_A,0},{F_TINT,.1f},{F_IOR,2.2f},{F_DISP,.8f},{F_ROUND,.06f},{F_INKMETAL,1} });
    add("Black gold", "Georgia", 0x08080A, 0xD8A030, 0xFFD070, { {F_PATTERN,2},{F_OPA_A,1},{F_OPA_B,1},{F_PSCALE,3.4f},{F_CONTRAST,.8f},{F_TRIM,.5f} });
    add("Watcher", "Times New Roman", 0xF8E8D8, 0xC02020, 0xB01818, { {F_OPA_A,.02f},{F_TINT,.15f},{F_CORE,2},{F_CORESZ,.95f},{F_INKMETAL,0} }, { {K_CORE,0x3CA050} });
    add("Galaxy", "Georgia", 0x101040, 0xB040E0, 0xE8F0FF, { {F_PATTERN,5},{F_OPA_A,.2f},{F_OPA_B,.45f},{F_GLIT,.55f},{F_GLITSZ,.2f},{F_HOLO,.35f},{F_PSCALE,3.6f},{F_TINT,.5f} }, { {K_GLIT,0xFFFFFF} });
    add("Rose gold", "Georgia", 0xF0A890, 0xF8D0C0, 0x4A1A20, { {F_METAL,1},{F_INKMETAL,0},{F_ROUND,.35f} });
    add("Sea glass", "Palatino Linotype", 0x7AE0C0, 0xFFFFFF, 0xFFFFFF, { {F_OPA_A,.1f},{F_ROUGH,.55f},{F_ROUND,.7f},{F_INKMETAL,0},{F_TINT,.5f} });
    add("Bubblegum", "Arial Black", 0xFF6AB4, 0xFFFFFF, 0xFFFFFF, { {F_PATTERN,1},{F_OPA_A,.75f},{F_OPA_B,.95f},{F_CONTRAST,.75f},{F_ROUND,.55f},{F_INKMETAL,0},{F_IRID,.25f} });
    add("Oil slick", "Impact", 0x9AA0B4, 0x505060, 0xF0F0F8, { {F_METAL,1},{F_IRID,1},{F_ROUND,.2f},{F_INKMETAL,0} });
    add("Ember heart", "Georgia", 0x301008, 0xFF5010, 0xFF9030, { {F_PATTERN,5},{F_OPA_A,.12f},{F_OPA_B,.2f},{F_CORE,4},{F_CORESZ,.75f},{F_INKGLOW,.5f},{F_TINT,.3f} }, { {K_CORE,0xFF4A10} });
    add("Emerald", "Times New Roman", 0x08A050, 0x80FFB0, 0xFFE08A, { {F_OPA_A,.03f},{F_TINT,.75f},{F_IOR,1.75f},{F_ROUND,.08f},{F_DISP,.25f},{F_TRIM,.35f} });
    add("Pearl", "Palatino Linotype", 0xFBF4EC, 0xF0DCE8, 0xC89850, { {F_PATTERN,1},{F_OPA_A,1},{F_OPA_B,1},{F_IRID,.65f},{F_CONTRAST,.2f},{F_ROUND,.5f} });
    add("Nebula core", "Georgia", 0xE8F0FF, 0x3050FF, 0xFFFFFF, { {F_PATTERN,5},{F_OPA_A,0},{F_OPA_B,.3f},{F_CORE,3},{F_CORESZ,.8f},{F_TINT,.25f},{F_GLIT,.35f},{F_GLITSZ,.1f} }, { {K_CORE,0xE07030},{K_GLIT,0xFFFFFF} });
    add("Honey", "Georgia", 0xFFA818, 0xFFD870, 0x5A2A08, { {F_PATTERN,5},{F_OPA_A,.05f},{F_OPA_B,.22f},{F_TINT,.65f},{F_ROUND,.6f},{F_INKMETAL,0},{F_FOIL,.18f},{F_FOILSZ,.1f} }, { {K_FOIL,0xFFE8A0} });
    add("Casino red", "Arial", 0xE01020, 0xFF8080, 0xFFFFFF, { {F_OPA_A,.02f},{F_TINT,.7f},{F_ROUND,.05f},{F_INKMETAL,0} });
    add("Jade", "Palatino Linotype", 0x50B080, 0xD8F0D8, 0xFFE0A0, { {F_PATTERN,2},{F_OPA_A,.5f},{F_OPA_B,.7f},{F_CONTRAST,.2f},{F_PSCALE,2.6f},{F_ROUND,.4f} });
    add("Unicorn", "Georgia", 0xFFA0E0, 0x90D8FF, 0xFFFFFF, { {F_PATTERN,4},{F_OPA_A,.22f},{F_OPA_B,.3f},{F_GLIT,.6f},{F_HOLO,1},{F_IRID,.4f},{F_SWIRL,.7f},{F_PSCALE,2},{F_TINT,.4f} });
    add("Gunmetal", "Impact", 0x70747C, 0xC0C4CC, 0xFF5020, { {F_METAL,1},{F_PATTERN,4},{F_PSCALE,6},{F_SWIRL,1},{F_ROUND,.12f},{F_INKMETAL,0},{F_CONTRAST,.6f} });
    add("Toxic", "Impact", 0x90FF10, 0x103008, 0xE8FF60, { {F_PATTERN,1},{F_OPA_A,.12f},{F_OPA_B,.8f},{F_CONTRAST,.85f},{F_INKGLOW,.6f},{F_INKMETAL,0},{F_TINT,.5f} });
    add("Mercury drop", "Times New Roman", 0xEAF2FF, 0xFFFFFF, 0x9AB0D0, { {F_OPA_A,0},{F_TINT,.12f},{F_CORE,5},{F_CORESZ,.7f},{F_DISP,.4f},{F_IOR,1.6f} }, { {K_CORE,0xD8E0F0} });
    add("Bone", "Palatino Linotype", 0xE8D8B8, 0x8A6A48, 0x2A1A10, { {F_PATTERN,6},{F_OPA_A,1},{F_OPA_B,1},{F_PSCALE,6},{F_ROUGH,.35f},{F_ROUND,.65f},{F_INKMETAL,0},{F_CONTRAST,.1f} });
    add("Night glitter", "Georgia", 0x06060C, 0x202040, 0xE0E8FF, { {F_OPA_A,.3f},{F_GLIT,1},{F_GLITSZ,.5f},{F_HOLO,.8f},{F_TINT,.35f} }, { {K_GLIT,0xD0E0FF} });
    Y2K0 = (int)g_presets.size();   // chrome, neon and gel. Only ever add behind the last one: scenes and games count from the front
    add("Liquid chrome", "Megacorp", 0xE6ECF6, 0xFFFFFF, 0x0A0A10, { {F_METAL,1},{F_LIQUID,.75f},{F_ROUND,.5f},{F_INKMETAL,0} });
    add("Hot pink chrome", "Nebula Soft", 0xDDE4F0, 0xFFFFFF, 0xFF1E8C, { {F_METAL,1},{F_LIQUID,.3f},{F_ROUND,.3f},{F_INKMETAL,0},{F_INKGLOW,.75f},{F_EDGE,.35f} }, { {K_NEON,0xFF1E8C} });
    add("Black chrome", "Quasar Grid", 0x3C424E, 0x9AA4B4, 0x20E8FF, { {F_METAL,1},{F_LIQUID,.6f},{F_ROUND,.25f},{F_INKMETAL,0},{F_INKGLOW,.8f} });
    add("Petrol spill", "Megacorp", 0x8088A8, 0x505060, 0xFFFFFF, { {F_METAL,1},{F_LIQUID,.9f},{F_IRID,1},{F_ROUND,.6f},{F_INKMETAL,0},{F_INKGLOW,.15f} });
    add("Neon tube", "Synthskin", 0x181030, 0x402080, 0xFF2EA8, { {F_OPA_A,.1f},{F_TINT,.35f},{F_ROUND,.12f},{F_EDGE,.7f},{F_INKMETAL,0},{F_INKGLOW,.8f} }, { {K_NEON,0x20E0FF} });
    add("Motherboard", "Quasar Grid", 0x07100E, 0x20FF9A, 0xE8FFF4, { {F_PATTERN,8},{F_OPA_A,1},{F_OPA_B,1},{F_PSCALE,3.6f},{F_CONTRAST,1},{F_PGLOW,.55f},{F_ROUND,.15f},{F_INKMETAL,1} });
    add("Hologram", "Voidrunner", 0xE8F4FF, 0x70E0FF, 0xFFFFFF, { {F_PATTERN,9},{F_OPA_A,.02f},{F_OPA_B,.12f},{F_PSCALE,3.2f},{F_CONTRAST,.7f},{F_PGLOW,.3f},{F_IRID,1},{F_DISP,.5f},{F_TINT,.15f},{F_ROUND,.1f},{F_INKMETAL,0},{F_INKGLOW,.3f} });
    add("Acid drop", "Black ICE", 0xB8FF10, 0xF0FFB0, 0x0C1004, { {F_OPA_A,.06f},{F_TINT,.55f},{F_CORE,5},{F_CORESZ,.72f},{F_ROUND,.55f},{F_INKMETAL,0} }, { {K_CORE,0xE4F0E0} });
    add("Force field", "Voidrunner", 0x081838, 0x40A0FF, 0xD0F0FF, { {F_PATTERN,10},{F_OPA_A,.12f},{F_OPA_B,.35f},{F_PSCALE,3.4f},{F_CONTRAST,.95f},{F_PGLOW,.6f},{F_TINT,.5f},{F_EDGE,.25f},{F_ROUND,.12f},{F_INKMETAL,0},{F_INKGLOW,.7f} }, { {K_NEON,0x40A0FF} });
    add("Data leak", "Megacorp", 0x0C0A0A, 0xFF7A18, 0xFFE0B8, { {F_PATTERN,11},{F_OPA_A,1},{F_OPA_B,1},{F_PSCALE,4},{F_CONTRAST,1},{F_PGLOW,.6f},{F_ROUND,.2f},{F_INKMETAL,1} });
    add("Reactor", "Synthskin", 0xD8E8FF, 0xFFFFFF, 0xB060FF, { {F_OPA_A,0},{F_TINT,.15f},{F_CORE,6},{F_CORESZ,.78f},{F_ROUND,.1f},{F_IOR,1.6f},{F_EDGE,.3f},{F_INKMETAL,0},{F_INKGLOW,.7f} }, { {K_CORE,0x9040FF},{K_NEON,0x9040FF} });
    add("Bondi gel", "Nebula Soft", 0x10B0D8, 0xC0F4FF, 0xF6FCFF, { {F_PATTERN,3},{F_OPA_A,.12f},{F_OPA_B,.3f},{F_TINT,.6f},{F_ROUND,.85f},{F_SWIRL,.2f},{F_INKMETAL,1},{F_TRIM,.3f} });
    FX0 = (int)g_presets.size();   // special effects
    const char *G = "Georgia", *T = "Times New Roman", *L = "Palatino Linotype", *I = "Impact", *R = "Arial Black"; const std::pair<int, float> plain = { F_INKMETAL, 0.f };
    add("Glow in the dark", R, 0xD8F0C8, 0xFFFFFF, 0x1C3018, { {F_OPA_A,.5f},{F_TINT,.2f},{F_GLOW,.8f},{F_ROUND,.5f},plain }, { {K_GLOW,0x50FF80} });
    add("Black light jelly", R, 0xF4E8FF, 0xFFFFFF, 0x30104A, { {F_OPA_A,.35f},{F_TINT,.15f},{F_UV,1},{F_ROUND,.4f},plain }, { {K_GLOW,0xFF30C0} });
    add("Chameleon", G, 0x7A20D0, 0xFFFFFF, 0xFFFFFF, { {F_OPA_A,1},{F_CHANGE,CH_ANGLE},{F_RATE,1},{F_IRID,.35f},{F_ROUND,.35f},plain }, { {K_SHIFT,0x10D090} });
    add("Color cycler", G, 0xF02860, 0xFFFFFF, 0xFFFFFF, { {F_OPA_A,.12f},{F_TINT,.55f},{F_CHANGE,CH_CYCLE},{F_RATE,.15f},{F_ROUND,.25f},plain });
    add("Mood", L, 0x2040C0, 0xFFFFFF, 0xFFF0D0, { {F_OPA_A,.3f},{F_TINT,.5f},{F_CHANGE,CH_FADE},{F_RATE,0},{F_ROUND,.45f} }, { {K_SHIFT,0xE05020} });
    add("Dichroic glass", T, 0xF4F8FF, 0xFFFFFF, 0xF4F4F8, { {F_OPA_A,0},{F_TINT,.05f},{F_DICHRO,1},{F_IOR,1.6f},{F_ROUND,.06f},plain });
    add("Holographic", R, 0xE8ECF4, 0xFFFFFF, 0x14141C, { {F_GRATE,1},{F_OPA_A,1},{F_ROUND,.15f},plain });
    add("Crackle glass", L, 0x90E0F0, 0xFFFFFF, 0xF4FBFF, { {F_OPA_A,.02f},{F_TINT,.35f},{F_CRACK,.9f},{F_ROUND,.3f},plain });
    add("Stained glass", T, 0xC01828, 0xE8A010, 0xD8C080, { {F_PATTERN,P_STAINED},{F_OPA_A,0},{F_TINT,.1f},{F_PSCALE,3},{F_ROUND,.05f} }, { {K_SHIFT,0x1840B0} });
    add("Split pour", G, 0x101018, 0xF4F0E8, 0xE8B850, { {F_PATTERN,P_SPLIT},{F_OPA_A,1},{F_OPA_B,1},{F_SWIRL,.25f},{F_CONTRAST,1},{F_ROUND,.2f} }, { {K_FOIL,0xFFC040} });
    add("Ocean wave", L, 0x0880A8, 0xFFFFFF, 0xFFFFFF, { {F_PATTERN,P_OCEAN},{F_OPA_A,.1f},{F_OPA_B,.9f},{F_TINT,.5f},{F_ROUND,.2f},plain }, { {K_SHIFT,0xE0C090} });
    add("Nebula", G, 0x18104A, 0xF050B0, 0xF0F4FF, { {F_PATTERN,P_NEBULA},{F_OPA_A,.16f},{F_OPA_B,.42f},{F_PSCALE,2.6f},{F_PGLOW,.35f},{F_GLIT,.5f},{F_GLITSZ,.05f},{F_TINT,.4f} }, { {K_SHIFT,0x30B0F0},{K_GLIT,0xFFFFFF} });
    add("Opal fire", L, 0xE8ECF0, 0xFFFFFF, 0xC89040, { {F_PATTERN,P_OPAL},{F_OPA_A,.3f},{F_PSCALE,3},{F_TINT,.1f},{F_ROUND,.45f} });
    add("Iridescent swirl", G, 0x30A0C0, 0xF0C0F0, 0xFFFFFF, { {F_PATTERN,P_SWIRL},{F_OPA_A,.5f},{F_OPA_B,.95f},{F_SWIRL,1},{F_CONTRAST,.6f},{F_IRID,1},{F_ROUND,.35f},plain });
    add("Shimmer", G, 0xB03070, 0xFFD0E0, 0xFFF0D0, { {F_PATTERN,P_SMOKE},{F_OPA_A,.12f},{F_OPA_B,.3f},{F_GLIT,.95f},{F_GLITSZ,.02f},{F_HOLO,.25f},{F_TINT,.5f},{F_ROUND,.3f} }, { {K_GLIT,0xFFE8F0} });
    add("Hover", "Megacorp", 0x20242C, 0xFFFFFF, 0x40E0FF, { {F_METAL,1},{F_HOVER,1},{F_EDGE,.3f},{F_ROUND,.15f},{F_INKGLOW,.7f},plain }, { {K_NEON,0x40E0FF} });
    add("Magnet", R, 0xD01818, 0x1838C8, 0xF4F4F4, { {F_PATTERN,P_SPLIT},{F_OPA_A,1},{F_OPA_B,1},{F_SWIRL,0},{F_CONTRAST,1},{F_MAGNET,1},{F_ROUND,.25f},plain }, { {K_FOIL,0xD0D4DC} });
    add("Razor edge", T, 0x48B8C8, 0xFFFFFF, 0xF0F4F8, { {F_OPA_A,.02f},{F_TINT,.3f},{F_ROUND,0},{F_IOR,1.65f},{F_DISP,.35f} });
    add("Raised numbers", G, 0xC8A060, 0xFFFFFF, 0x7A3818, { {F_METAL,1},{F_RAISED,1},{F_ROUND,.25f},{F_ROUGH,.1f},{F_TRIM,.4f} });
    add("Needles", T, 0xF6F4F0, 0xFFFFFF, 0xC88830, { {F_OPA_A,0},{F_TINT,.1f},{F_INCL,.8f},{F_INCLK,IN_NEEDLES},{F_ROUND,.03f} }, { {K_INCL,0xF0B040} });
    add("Soda bubbles", R, 0xFF5090, 0xFFFFFF, 0xFFFFFF, { {F_OPA_A,.02f},{F_TINT,.35f},{F_INCL,.7f},{F_INCLK,IN_BUBBLES},{F_ROUND,.5f},plain });
    add("Pressed petals", L, 0xFBF6EE, 0xFFFFFF, 0xB07828, { {F_OPA_A,.02f},{F_TINT,.1f},{F_INCL,.6f},{F_INCLK,IN_PETALS},{F_FOIL,.12f},{F_FOILSZ,.05f},{F_ROUND,.25f} }, { {K_INCL,0xE86098} });
    INS0 = (int)g_presets.size();   // something inside
    add("Liquid core", G, 0xF4F8FF, 0xFFFFFF, 0xE8EEF8, { {F_OPA_A,0},{F_TINT,.05f},{F_CORE,CO_LIQUID},{F_CORESZ,1},{F_ROUND,.1f} }, { {K_CORE,0x8020E0} });
    add("Potion", L, 0xF4F0E4, 0xFFFFFF, 0xC89040, { {F_OPA_A,0},{F_TINT,.05f},{F_CORE,CO_POTION},{F_CORESZ,1},{F_ROUND,.15f} }, { {K_CORE,0xE01838} });
    add("Hourglass", T, 0xF4F0E4, 0xFFFFFF, 0xA87030, { {F_OPA_A,0},{F_TINT,.05f},{F_CORE,CO_HOURGLASS},{F_CORESZ,1},{F_ROUND,.1f} }, { {K_CORE,0xF0C060} });
    add("Dice in dice", G, 0xD8F0FF, 0xFFFFFF, 0xF4F8FF, { {F_OPA_A,0},{F_TINT,.12f},{F_CORE,CO_DIE},{F_CORESZ,1},{F_ROUND,.08f},plain }, { {K_CORE,0xE02040} });
    add("Held by magnets", G, 0xE8F0F8, 0xFFFFFF, 0xF4F8FF, { {F_OPA_A,0},{F_TINT,.05f},{F_CORE,CO_FLOATING},{F_CORESZ,1},{F_ROUND,.08f},plain }, { {K_CORE,0xE0B040} });
    add("LED lights", "Voidrunner", 0xF0F4FF, 0xFFFFFF, 0xF8FAFF, { {F_OPA_A,.16f},{F_TINT,.05f},{F_CORE,CO_LED},{F_CORESZ,.7f},{F_ROUND,.3f},plain }, { {K_CORE,0xFF3040} });
    add("Black hole", "Megacorp", 0xC8D0FF, 0xFFFFFF, 0xFFE0B0, { {F_OPA_A,0},{F_TINT,.15f},{F_CORE,CO_HOLE},{F_CORESZ,1},{F_ROUND,.1f},{F_GLIT,.35f},{F_GLITSZ,0},plain }, { {K_CORE,0xFF9030},{K_GLIT,0xFFFFFF} });
    add("Beetle in amber", L, 0xFFC860, 0xFFFFFF, 0x3C1C08, { {F_OPA_A,.02f},{F_TINT,.3f},{F_CORE,CO_BEETLE},{F_CORESZ,1},{F_INCL,.15f},{F_INCLK,IN_BUBBLES},{F_ROUND,.5f},plain }, { {K_CORE,0x18A050} });
    add("Spider in amber", L, 0xFFBC50, 0xFFFFFF, 0x3C1C08, { {F_OPA_A,.02f},{F_TINT,.3f},{F_CORE,CO_SPIDER},{F_CORESZ,1},{F_INCL,.2f},{F_INCLK,IN_BUBBLES},{F_ROUND,.5f},plain }, { {K_CORE,0x7A4C30} });
    add("Octopus", G, 0x40B8D8, 0xFFFFFF, 0xFFFFFF, { {F_OPA_A,.02f},{F_TINT,.3f},{F_CORE,CO_OCTOPUS},{F_CORESZ,1},{F_INCL,.25f},{F_INCLK,IN_BUBBLES},{F_ROUND,.25f},plain }, { {K_CORE,0xF06030} });
    add("Ammonite fossil", L, 0xF2EADA, 0xFFFFFF, 0x8A5A28, { {F_OPA_A,.02f},{F_TINT,.15f},{F_CORE,CO_AMMONITE},{F_CORESZ,1},{F_ROUND,.2f} }, { {K_CORE,0xC08850} });
    add("Trilobite fossil", L, 0xE8E0D0, 0xFFFFFF, 0x5A4028, { {F_OPA_A,.02f},{F_TINT,.2f},{F_CORE,CO_TRILOBITE},{F_CORESZ,1},{F_ROUND,.2f},plain }, { {K_CORE,0x705840} });
    add("Skull relic", T, 0x203028, 0xFFFFFF, 0xD8C890, { {F_OPA_A,0},{F_TINT,.12f},{F_CORE,CO_SKULL},{F_CORESZ,1},{F_ROUND,.1f},{F_FOIL,.15f},{F_FOILSZ,.1f} }, { {K_CORE,0xE8D8B0} });
    add("Flower inside", L, 0xF4FBFF, 0xFFFFFF, 0xE8A8C0, { {F_OPA_A,0},{F_TINT,.05f},{F_CORE,CO_FLOWER},{F_CORESZ,1},{F_INCL,.12f},{F_INCLK,IN_BUBBLES},{F_ROUND,.2f} }, { {K_CORE,0xF070A8} });
    add("Coin relic", T, 0xE8F0E8, 0xFFFFFF, 0xC89838, { {F_OPA_A,0},{F_TINT,.1f},{F_CORE,CO_COIN},{F_CORESZ,1},{F_ROUND,.1f} }, { {K_CORE,0xE0A838} });
    add("Floating eye", T, 0xD8E8E0, 0xFFFFFF, 0xF4F0E4, { {F_CAGE,.35f},{F_METAL,1},{F_ROUND,.2f},{F_CORE,CO_EYE},{F_CORESZ,.95f},plain }, { {K_CORE,0xC03818} });
    MAT0 = (int)g_presets.size();   // materials
    add("Steel cage", I, 0xC8CCD4, 0xFFFFFF, 0x101014, { {F_METAL,1},{F_CAGE,.4f},{F_ROUND,.15f},plain });
    add("Golden cage", T, 0xFFC860, 0xFFFFFF, 0x3A1408, { {F_METAL,1},{F_CAGE,.25f},{F_ROUND,.2f},{F_CORE,CO_EMBER},{F_CORESZ,.6f},plain }, { {K_CORE,0xFF4A10} });
    add("Damascus steel", T, 0xC8CCD2, 0x50545C, 0x14161A, { {F_METAL,1},{F_PATTERN,P_DAMASCUS},{F_PSCALE,3.4f},{F_SWIRL,.6f},{F_CONTRAST,.55f},{F_ROUND,.12f},plain });
    add("Mokume gane", L, 0xE09060, 0xD8D4CC, 0x24140C, { {F_METAL,1},{F_PATTERN,P_MOKUME},{F_PSCALE,3},{F_SWIRL,.7f},{F_CONTRAST,.8f},{F_ROUND,.25f},plain }, { {K_SHIFT,0xA05030} });
    add("Meteorite", T, 0xB8B6B0, 0x605E5A, 0x101012, { {F_METAL,1},{F_PATTERN,P_METEOR},{F_PSCALE,3},{F_CONTRAST,.8f},{F_ROUND,.15f},plain });
    add("Brass", G, 0xF0C060, 0xFFFFFF, 0x2A1808, { {F_METAL,1},{F_ROUND,.2f},{F_TRIM,.3f},plain });
    add("Copper patina", L, 0xE08858, 0x50A890, 0x20140C, { {F_METAL,1},{F_PATTERN,P_SMOKE},{F_PSCALE,2.6f},{F_CONTRAST,.8f},{F_ROUND,.3f},plain });
    add("Walnut", G, 0x8A5630, 0x3A1E0E, 0xF0D8A0, { {F_PATTERN,P_WOOD},{F_OPA_A,1},{F_OPA_B,1},{F_PSCALE,3},{F_SWIRL,.5f},{F_CONTRAST,.35f},{F_SOFT,.35f},{F_ROUND,.35f},plain });
    add("Maple", G, 0xE8C48C, 0xB07C42, 0x3A1C0C, { {F_PATTERN,P_WOOD},{F_OPA_A,1},{F_OPA_B,1},{F_PSCALE,4},{F_SWIRL,.3f},{F_CONTRAST,.1f},{F_SOFT,.45f},{F_ROUND,.4f},plain });
    add("Bottle glass", L, 0x58B078, 0xFFFFFF, 0xF0F4E8, { {F_OPA_A,0},{F_TINT,.32f},{F_IOR,1.52f},{F_ROUND,.35f},{F_INCL,.12f},{F_INCLK,IN_BUBBLES},plain });
    add("Abalone", L, 0x30A898, 0xE070B0, 0xF4F0E8, { {F_PATTERN,P_ABALONE},{F_OPA_A,1},{F_OPA_B,1},{F_PSCALE,3},{F_SWIRL,.7f},{F_ROUND,.3f} });
    add("Mother of pearl", L, 0xF4F0EA, 0xE8D8F0, 0xB08848, { {F_PATTERN,P_ABALONE},{F_OPA_A,1},{F_OPA_B,1},{F_PSCALE,2.2f},{F_SWIRL,.4f},{F_CONTRAST,.05f},{F_ROUND,.4f},{F_IRID,.2f} });
    add("Porcelain", T, 0xF8F8F4, 0x1838A0, 0x1838A0, { {F_PATTERN,P_FLORAL},{F_OPA_A,1},{F_OPA_B,1},{F_PSCALE,2.4f},{F_CONTRAST,.9f},{F_ROUND,.5f},{F_TRIM,.25f},plain });
    add("Raku ceramic", L, 0xD8E0D0, 0x182018, 0x201810, { {F_OPA_A,1},{F_CRACK,1},{F_ROUND,.55f},plain });
    add("Rubber", R, 0x18181C, 0xFFFFFF, 0xF0F0F0, { {F_OPA_A,1},{F_SOFT,1},{F_ROUND,.6f},plain });
    add("Silicone", R, 0xFF7858, 0xFFFFFF, 0xFFF4E8, { {F_OPA_A,.62f},{F_SOFT,.75f},{F_ROUND,.8f},plain });
    add("Geode", L, 0x7030B0, 0xE8E0F0, 0xE8C060, { {F_PATTERN,P_GEODE},{F_OPA_A,1},{F_OPA_B,1},{F_PSCALE,3},{F_ROUND,.15f} }, { {K_SHIFT,0x484450} });
    add("Malachite", T, 0x18A060, 0x083820, 0xF0D080, { {F_PATTERN,P_STONE},{F_STONE,0},{F_OPA_A,1},{F_OPA_B,1},{F_ROUND,.2f} });
    add("Tiger's eye", T, 0x401C08, 0xE0A038, 0xF8E8C0, { {F_PATTERN,P_STONE},{F_STONE,9},{F_OPA_A,1},{F_OPA_B,1},{F_ROUND,.25f} });
    add("Moonstone", L, 0xE0E6F0, 0x60A0FF, 0x8090B0, { {F_PATTERN,P_SHEEN},{F_OPA_A,.36f},{F_TINT,.1f},{F_ROUND,.5f} });
    for (auto& p : g_presets) p.k.f[F_ACTS] = (float)actsNamed(p.name);
}
static Look randomLook(Rng& r) {
    Look k; auto hsv = [](float h, float s, float v) { h = fractf(h) * 6; auto q = [&](float n) { float t = fmodf(n + h, 6.f); return v - v * s * std::max(0.f, std::min(std::min(t, 4 - t), 1.f)); }; return (u32)(q(5) * 255) << 16 | (u32)(q(3) * 255) << 8 | (u32)(q(1) * 255); };
    float h = r.f(), h2 = h + (r.chance(.5f) ? r.range(.05f, .2f) : r.range(.35f, .65f)); k.c[K_A] = hsv(h, r.range(.55f, 1), r.range(.35f, 1)); k.c[K_B] = hsv(h2, r.range(.1f, .95f), r.range(.6f, 1)); k.c[K_GLIT] = r.chance(.5f) ? 0xFFFFFF : hsv(h2, .35f, 1); k.c[K_FOIL] = r.chance(.6f) ? 0xFFC24A : r.chance(.5f) ? 0xE8ECF4 : 0xF0A088; k.c[K_CORE] = hsv(h2 + .1f, .7f, 1);
    static const u32 inks[6] = { 0xFFD27A, 0xF2F4FA, 0xFFFFFF, 0xF0A890, 0x101014, 0xE8F8FF }; k.c[K_INK] = inks[r.i(6)]; k.f[F_INKMETAL] = r.chance(.65f) ? 1.f : 0.f; k.f[F_PATTERN] = (float)r.i(r.chance(.35f) ? PATS : 8);
    k.f[F_OPA_A] = r.chance(.7f) ? r.range(0, .15f) : r.range(.6f, 1); k.f[F_OPA_B] = r.range(.1f, r.chance(.5f) ? .4f : 1); k.f[F_PSCALE] = r.range(1.8f, 5); k.f[F_SWIRL] = r.f(); k.f[F_CONTRAST] = r.range(.2f, .9f); k.f[F_TINT] = r.range(.2f, .7f);
    if (r.chance(.4f)) { k.f[F_GLIT] = r.range(.35f, .95f); k.f[F_GLITSZ] = r.f() * .7f; k.f[F_HOLO] = r.chance(.5f) ? r.f() : 0; } if (r.chance(.25f)) { k.f[F_FOIL] = r.range(.25f, .75f); k.f[F_FOILSZ] = r.f(); } if (r.chance(.3f)) k.f[F_IRID] = r.f(); if (r.chance(.25f)) { k.f[F_DISP] = r.range(.3f, 1); k.f[F_IOR] = r.range(1.5f, 2.2f); }
    if (r.chance(.08f)) k.f[F_METAL] = 1; if (r.chance(.2f)) { k.f[F_CORE] = 1.f + r.i(5); k.f[F_CORESZ] = r.range(.5f, .95f); k.f[F_OPA_A] *= .3f; k.f[F_OPA_B] = std::min(k.f[F_OPA_B], .25f); } if (r.chance(.12f)) k.f[F_ROUGH] = r.range(.2f, .7f); if (r.chance(.2f)) k.f[F_TRIM] = r.range(.2f, .8f); if (r.chance(.12f)) k.f[F_INKGLOW] = r.f(); k.f[F_ROUND] = r.chance(.5f) ? .1f : r.range(.2f, .7f);
    if (r.chance(.15f)) k.f[F_METAL] = 1; if (k.f[F_METAL] > .5f && r.chance(.6f)) k.f[F_LIQUID] = r.range(.2f, 1); int p = (int)k.f[F_PATTERN]; if (p >= P_CIRCUIT && p <= P_DATA) { k.f[F_PGLOW] = r.range(.3f, .8f); k.f[F_CONTRAST] = r.range(.8f, 1); } if (r.chance(.2f)) { k.f[F_EDGE] = r.range(.2f, .8f); k.c[K_NEON] = hsv(h2, .85f, 1); }
    k.c[K_SHIFT] = hsv(h2 + r.range(.2f, .5f), .8f, .9f); k.c[K_GLOW] = hsv(h2, .7f, 1); k.c[K_INCL] = r.chance(.5f) ? 0xF0C060 : hsv(h2 + .3f, .5f, .9f); if (p == P_STONE) k.f[F_STONE] = (float)r.i(STONES); if (p == P_WOOD || (p >= P_ABALONE && p <= P_GEODE) || p == P_FLORAL || p == P_STONE) k.f[F_OPA_A] = k.f[F_OPA_B] = 1; if (p >= P_DAMASCUS && p <= P_METEOR) k.f[F_METAL] = 1;
    const bool clear = k.f[F_METAL] < .5f && k.f[F_OPA_A] < .3f; if (clear && r.chance(.3f)) { k.f[F_CORE] = (float)(CO_LIQUID + r.i(CORS - CO_LIQUID)); k.f[F_CORESZ] = 1; if (p) { k.f[F_PATTERN] = 0; k.f[F_OPA_A] = .02f; } } if (clear && r.chance(.15f)) { k.f[F_INCL] = r.range(.2f, .8f); k.f[F_INCLK] = (float)r.i(INCLS); } if (r.chance(.12f)) { k.f[F_CHANGE] = 1.f + r.i(CHANGES - 1); k.f[F_RATE] = k.f[F_CHANGE] == CH_ANGLE ? 1.f : .15f; } if (r.chance(.1f)) k.f[F_CRACK] = r.range(.4f, 1); if (r.chance(.07f)) k.f[F_DICHRO] = r.range(.5f, 1); if (r.chance(.05f)) k.f[F_GRATE] = r.range(.5f, 1); if (r.chance(.07f)) k.f[F_CAGE] = r.range(.2f, .5f); if (r.chance(.1f)) k.f[F_GLOW] = r.range(.3f, .9f); if (r.chance(.12f)) k.f[F_RAISED] = 1; return k;
}

// ---- files: plain text ----
static std::string saveText(const SetDef& s) {
    std::string o = "ggdice 5\n"; char b[256]; snprintf(b, sizeof b, "scene %d %d %g %g %g %g %g %06X\n", s.s.light, s.s.table, s.s.turn, s.s.bright, s.s.lens, s.s.glare, s.s.gloss, s.s.col); o += b;
    snprintf(b, sizeof b, "room %06X %06X %06X %g %g %g\n", s.s.sky[0], s.s.sky[1], s.s.sky[2], s.s.amb, s.s.expo, s.s.uv); o += b;
    if (s.game >= 0) o += std::string("game ") + gameKey(s.game) + "\n";
    for (auto& l : s.s.lamp) { snprintf(b, sizeof b, "lamp %d %d %g %g %g %g %g %g %g %g %g %06X\n", l.kind, l.on, l.az, l.el, l.w, l.h, l.roll, l.soft, l.power, l.x, l.z, l.col); o += b; }
    for (auto& p : s.s.prop) { snprintf(b, sizeof b, "prop %d %d %d %d %d %d %d %d %d %06X %06X %06X %g %g %g %g %d %06X %d %g %g\n", p.kind, p.style, p.on, p.front, p.tray, p.moved, p.matA, p.matB, p.floor, p.colA, p.colB, p.colF, p.size, p.x, p.z, p.yaw, p.matC, p.colC, p.inside, p.tall, p.wide); o += b; }
    for (auto& d : s.d) {
        snprintf(b, sizeof b, "die %d %g %d ", d.shape, d.size, d.bold + 2 * d.spin); o += b + d.font + "\nlook"; for (float f : d.look.f) { snprintf(b, sizeof b, " %g", f); o += b; } for (u32 c : d.look.c) { snprintf(b, sizeof b, " %06X", c); o += b; } o += "\n"; if (d.scheme || d.opt) { snprintf(b, sizeof b, "more %d %d\n", d.scheme, d.opt); o += b; }
        for (size_t i = 0; i < d.face.size(); i++) { const FaceArt& a = d.face[i]; if (a.kind == FK_NUMBER && a.text.empty() && a.px.empty()) continue; snprintf(b, sizeof b, "face %d %d %d ", (int)i, a.kind, a.sym); o += b + a.text + "\n"; if (!a.px.empty()) { o += "draw "; for (size_t k = 0; k + 3 < a.px.size(); k += 4) o += "0123456789ABCDEF"[a.px[k] * 8 + a.px[k + 1] * 4 + a.px[k + 2] * 2 + a.px[k + 3]]; o += "\n"; } }
    }
    return o;
}
static float okf(float v, float a, float b, float def) { return v >= a && v <= b ? v : def; }   // also refuses NaN
static bool loadText(const std::string& t, SetDef& out) {
    if (t.compare(0, 7, "ggdice ") || t.size() < 8 || t[7] < '1' || t[7] > '5') return false; SetDef s; const bool v1 = t[7] == '1'; const int nf = t[7] == '5' ? NF : t[7] == '4' ? NF4 : t[7] == '3' ? NF3 : NF2, nk = t[7] == '5' ? NK : t[7] == '4' ? NK4 : t[7] == '3' ? NK3 : NK2; auto in = [](int v, int n) { return v >= 0 && v < n; }; size_t p = 0; FaceArt* last = nullptr;
    while (p < t.size()) {
        size_t e = t.find('\n', p); if (e == std::string::npos) e = t.size(); std::string l = t.substr(p, e - p); p = e + 1; if (!l.empty() && l.back() == '\r') l.pop_back(); int n = 0;
        if (!l.compare(0, 6, "scene ")) { SceneDef q; unsigned c = 0; if (sscanf(l.c_str(), "scene %d %d %f %f %f %f %f %x", &q.light, &q.table, &q.turn, &q.bright, &q.lens, &q.glare, &q.gloss, &c) != 8) return false; q.light = std::max(0, std::min(LIGHTINGS - 1, q.light)); q.table = std::max(0, std::min(6, q.table)); q.turn = okf(q.turn, -1, 1, 0); q.bright = okf(q.bright, .2f, 3, 1); q.lens = okf(q.lens, 0, 1, 0); q.glare = okf(q.glare, 0, 1, .5f); q.gloss = okf(q.gloss, 0, 1, .5f); q.col = c & 0xFFFFFF; q.lighting(q.light); if (!v1) q.lamp.clear(); s.s = q; }
        else if (!l.compare(0, 5, "room ")) { unsigned a, b, c; float m, x, uv = 0; if (sscanf(l.c_str(), "room %x %x %x %f %f %f", &a, &b, &c, &m, &x, &uv) < 5) return false; s.s.uv = okf(uv, 0, 1, 0); s.s.sky[0] = a & 0xFFFFFF; s.s.sky[1] = b & 0xFFFFFF; s.s.sky[2] = c & 0xFFFFFF; s.s.amb = okf(m, 0, 2, .5f); s.s.expo = okf(x, .2f, 4, 1); }
        else if (!l.compare(0, 5, "game ")) s.game = gameIndex(l.substr(5));
        else if (!l.compare(0, 5, "lamp ")) { LampDef q; int on; unsigned c; if ((int)s.s.lamp.size() >= MAXLAMP || sscanf(l.c_str(), "lamp %d %d %f %f %f %f %f %f %f %f %f %x", &q.kind, &on, &q.az, &q.el, &q.w, &q.h, &q.roll, &q.soft, &q.power, &q.x, &q.z, &c) != 12 || !in(q.kind, LKS)) return false; q.on = on != 0; q.az = okf(q.az, -180, 180, 0); q.el = okf(q.el, 0, 90, 45); q.w = okf(q.w, .02f, 2, .4f); q.h = okf(q.h, .02f, 8, .4f); q.roll = okf(q.roll, -90, 90, 0); q.soft = okf(q.soft, 0, 1, .12f); q.power = okf(q.power, 0, 100, 8); q.x = okf(q.x, -40, 40, 0); q.z = okf(q.z, -40, 40, 0); q.col = c & 0xFFFFFF; s.s.lamp.push_back(q); }
        else if (!l.compare(0, 5, "prop ")) { PropDef q; int o, f, y, m; unsigned a, b, c, e2 = 0; const int got = sscanf(l.c_str(), "prop %d %d %d %d %d %d %d %d %d %x %x %x %f %f %f %f %d %x %d %f %f", &q.kind, &q.style, &o, &f, &y, &m, &q.matA, &q.matB, &q.floor, &a, &b, &c, &q.size, &q.x, &q.z, &q.yaw, &q.matC, &e2, &q.inside, &q.tall, &q.wide); if (got >= 16 && got < 21) { q.matC = q.matB; e2 = b; q.inside = 0; q.tall = q.wide = 1; } /* before the ramps had a material of their own */
            if ((int)s.s.prop.size() >= MAXPROP || got < 16 || !in(q.kind, PRS) || !in(q.style, PSTYLES[q.kind]) || !in(q.matC, MTS) || !in(q.inside, INS) || !in(q.matA, MTS) || !in(q.matB, MTS) || !in(q.floor, MTS)) return false; q.on = o != 0; q.front = f != 0; q.tray = y != 0; q.moved = m != 0; q.colA = a & 0xFFFFFF; q.colB = b & 0xFFFFFF; q.colF = c & 0xFFFFFF; q.colC = e2 & 0xFFFFFF; q.tall = okf(q.tall, .75f, 2.5f, 1); q.wide = okf(q.wide, 1, 2, 1); q.size = okf(q.size, 1, 2, 1); q.x = okf(q.x, -60, 60, 0); q.z = okf(q.z, -60, 60, 0); q.yaw = okf(q.yaw, -7, 7, 0); s.s.prop.push_back(q); }
        else if (!l.compare(0, 4, "die ")) { int sh = 0, bo = 0; float sz = 1; if (sscanf(l.c_str(), "die %d %f %d %n", &sh, &sz, &bo, &n) < 3 || !shapeOk(sh) || s.d.size() >= 12) return false; DieDef d = newDie(sh); for (auto& f : d.face) f = FaceArt(); d.size = okf(sz, SIZE_LO, SIZE_HI, 1); d.bold = (bo & 1) != 0; d.spin = (bo & 2) != 0; d.font = n > 0 && n < (int)l.size() ? l.substr(n, 60) : "Georgia"; s.d.push_back(d); last = nullptr; }
        else if (!l.compare(0, 4, "look") && !s.d.empty()) { const char* q = l.c_str() + 4; char* z; Look k; for (int i = 0; i < nf; i++) { float v = strtof(q, &z); if (z == q) return false; q = z; k.f[i] = okf(v, LO[i], HI[i], k.f[i]); } for (int i = 0; i < nk; i++) { u32 v = strtoul(q, &z, 16); if (z == q) return false; q = z; k.c[i] = v & 0xFFFFFF; } s.d.back().look = k; }
        else if (!l.compare(0, 5, "more ") && !s.d.empty()) { int a = 0, b = 0; sscanf(l.c_str(), "more %d %d", &a, &b); s.d.back().scheme = in(a, SCHEMES) ? a : 0; s.d.back().opt = in(b, 3) ? b : 0; }
        else if (!l.compare(0, 5, "face ") && !s.d.empty()) { int i, k, y; if (sscanf(l.c_str(), "face %d %d %d%n", &i, &k, &y, &n) < 3 || i < 0) return false; const int have = (int)s.d.back().face.size(); if (i >= have && i < 2 * have && g_shape[s.d.back().shape].odd) { last = nullptr; continue; } /* odd dice used to have every number twice */ if ( i >= (int)s.d.back().face.size() || k < 0 || k >= FKS || y < 0) return false; last = &s.d.back().face[i]; last->kind = k; last->sym = y % 24; last->text = n + 1 < (int)l.size() ? l.substr(n + 1, 12) : ""; }
        else if (!l.compare(0, 5, "draw ") && last) { if (l.size() != 5 + DRAW * DRAW / 4) return false; last->px.assign(DRAW * DRAW, 0); for (int i = 0; i < DRAW * DRAW / 4; i++) { char c = l[5 + i]; int v = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : 0; for (int b = 0; b < 4; b++) last->px[i * 4 + b] = v >> (3 - b) & 1; } }
    }
    if (s.d.empty() || faceTotal(s) > 256) return false; out = s; return true;
}
static SetDef starterSet(int preset) {
    SetDef s; static const int order[7] = { D4, D6, D8, D10, D100, D12, D20 }; for (int k : order) { DieDef d = newDie(k); d.look = g_presets[preset].k; d.font = g_presets[preset].font; for (auto& f : d.face) f.kind = FK_NUMBER; s.d.push_back(d); } return s;
}
// File > New
static const int TEMPS = 26;
static const char* TEMPLATES[TEMPS] = { "Roleplaying set of 7", "Two D6 for board games", "Six D6", "Twelve small D6 (12 mm)", "Ten D10 pool", "Percentile pair", "D20 ladder, 10 to 40 mm", "One giant D20", "Tavern table: tower, cup, tray, candle", "Empty table with one D6", "Y2K set: chrome, neon and gel", "Mini set, 7 mm", "Chonk dice, 60 mm", "Spindown D20, for counting down", "Zocchihedron, the hundred-sided one", "Odd shapes", "Special effects set", "Creatures and relics", "Runic set", "Pills, tops and other styles", "Efron's dice: each one beats the next", "Sicherman dice", "Miwin's dice", "Four Fudge dice", "Ancient dice: knucklebones, sticks, teetotum", "Impossible dice" };
static SetDef makeTemplate(int k) {
    if (k == 0) return starterSet(0); SetDef s; auto add = [&](int shape, int preset, float size = 1) { DieDef d = newDie(shape); d.look = g_presets[preset].k; d.font = g_presets[preset].font; d.size = size; s.d.push_back(d); };
    if (k == 1) { add(D6, 16); add(D6, 13); } if (k == 2) for (int i = 0; i < 6; i++) add(D6, i & 1 ? 4 : 16); if (k == 3) for (int i = 0; i < 12; i++) add(D6, 2, .75f); if (k == 4) for (int i = 0; i < 10; i++) add(D10, i < 7 ? 12 : 1); if (k == 5) { add(D100, 6); add(D10, 6); } if (k == 6) { static const float Z[5] = { 10, 14, 20, 28, 40 }; for (int i = 0; i < 5; i++) add(D20, 2, Z[i] / MM); } if (k == 7) add(D20, 1, 40 / MM);
    if (k == 8) { s = starterSet(1); s.s.table = 1; s.s.lighting(1); s.s.prop.push_back(newProp(PR_TOWER)); s.s.prop.push_back(newProp(PR_CUP)); PropDef t = newProp(PR_TRAY); t.style = 2; s.s.prop.push_back(t); s.s.lamp.push_back(newLamp(LK_CANDLE)); } if (k == 9) add(D6, 13);
    if (k == 10) { static const int L[7] = { 4, 1, 11, 5, 8, 10, 0 }, SH[7] = { D4, D6, D8, D10, D100, D12, D20 }; for (int i = 0; i < 7; i++) { add(SH[i], Y2K0 + L[i]); for (auto& f : s.d.back().face) f.kind = FK_NUMBER; } s.s.lighting(6); s.s.table = 3; s.s.col = 0x07070C; s.s.gloss = .8f; s.s.glare = .75f; }
    auto look = [](const char* n) { return presetIndex(n); }; if (k == 11) { s = starterSet(2); for (auto& d : s.d) d.size = 7 / MM; } if (k == 12) { add(D20, look("Shimmer"), 60 / MM); add(D6, look("Silicone"), 60 / MM); s.d[0].look.f[F_ROUND] = .7f; } if (k == 13) { add(D20, 4, 22 / MM); s.d[0].spin = true; } if (k == 14) add(DZ, 13, 45 / MM);
    if (k == 15) { static const int SH[12] = { D2, D3, PRISM5, PRISM7, D14, D16, D18, D24, DR12, DC6, DC8, D48 }; static const char* N[12] = { "Brass", "Bubblegum", "Silicone", "Mother of pearl", "Shimmer", "Emerald", "Copper patina", "Opal fire", "Tiger's eye", "Amethyst", "Dichroic glass", "Porcelain" }; for (int i = 0; i < 12; i++) { add(SH[i], look(N[i])); for (auto& f : s.d.back().face) f.kind = FK_NUMBER; } }
    static const int SEVEN[7] = { D4, D6, D8, D10, D100, D12, D20 }; static const char* FX[2][7] = { { "Dichroic glass", "Ocean wave", "Holographic", "Glow in the dark", "Crackle glass", "Stained glass", "Black hole" }, { "Coin relic", "Beetle in amber", "Skull relic", "Trilobite fossil", "Flower inside", "Octopus", "Ammonite fossil" } }; if (k == 16 || k == 17) for (int i = 0; i < 7; i++) { add(SEVEN[i], look(FX[k - 16][i]), 1.25f); for (auto& f : s.d.back().face) f.kind = FK_NUMBER; }
    if (k == 19) { static const int ST[10][2] = { { ST_PILL, 6 }, { ST_TOP, 5 }, { ST_DOUBLE, 6 }, { ST_BALL, 6 }, { ST_TWIST, 8 }, { ST_TOP, 8 }, { ST_BALL, 7 }, { ST_PILL, 7 }, { ST_DOUBLE, 10 }, { ST_CRYSTAL, 4 } }; static const char* N[10] = { "Bubblegum", "Brass", "Emerald", "Mother of pearl", "Amethyst", "Copper patina", "Shimmer", "Opal fire", "Dichroic glass", "Porcelain" }; for (int i = 0; i < 10; i++) { add(dieOf(ST[i][0], ST[i][1]), look(N[i])); for (auto& f : s.d.back().face) f.kind = FK_NUMBER; } }
    auto six = [&](int scheme, const char* n) { add(D6, look(n)); s.d.back().scheme = scheme; for (auto& f : s.d.back().face) f.kind = scheme == NS_EFRON_B || scheme <= NS_EFRON_D ? FK_PIPS : FK_NUMBER; };
    if (k == 20) { six(NS_EFRON_A, "Casino red"); six(NS_EFRON_B, "Emerald"); six(NS_EFRON_C, "Honey"); six(NS_EFRON_D, "Sea glass"); } if (k == 21) { six(NS_SICHER_A, "Pearl"); six(NS_SICHER_B, "Black gold"); } if (k == 22) { six(NS_MIWIN_3, "Casino red"); six(NS_MIWIN_4, "Honey"); six(NS_MIWIN_5, "Emerald"); } if (k == 23) for (int i = 0; i < 4; i++) six(NS_FUDGE, i & 1 ? "Pearl" : "Black gold");
    if (k == 24) { static const int ST[9][2] = { { ST_BONE, 4 }, { ST_BONE, 4 }, { ST_BONE, 4 }, { ST_BONE, 4 }, { ST_THROW, 2 }, { ST_THROW, 2 }, { ST_THROW, 2 }, { ST_STICK, 4 }, { ST_TOP, 6 } }; for (int i = 0; i < 9; i++) { add(dieOf(ST[i][0], ST[i][1]), look(i < 4 ? "Bone" : i < 7 ? "Walnut" : i == 7 ? "Maple" : "Brass")); for (auto& f : s.d.back().face) f.kind = i == 7 ? FK_PIPS : FK_NUMBER; } s.s.lighting(5); }
    if (k == 25) { static const int ST[7][2] = { { ST_TESS, 24 }, { ST_FRACTAL, 8 }, { ST_STORM, 6 }, { ST_MORPH, 10 }, { ST_MOEBIUS, 6 }, { ST_STAR, 20 }, { ST_SPHERE, 12 } }; static const char* N[7] = { "Reactor", "Amethyst", "Diamond", "Liquid chrome", "Hot pink chrome", "Black gold", "Emerald" }; for (int i = 0; i < 7; i++) { add(dieOf(ST[i][0], ST[i][1]), look(N[i]), 1.25f); for (auto& f : s.d.back().face) f.kind = FK_NUMBER; } s.d[2].opt = 1; s.s.lighting(6); s.s.table = 3; s.s.col = 0x07070C; s.s.gloss = .7f; }
    if (k == 18) { s = starterSet(look("Raised numbers")); for (auto& d : s.d) for (auto& f : d.face) f.kind = FK_RUNE; } return s;
}

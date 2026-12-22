// flowers.h - the sixteen kinds of flower, and which of them grows where. Included by details.h; drawFlowers (grass.h)
// draws them, swaying and flattened along with the grass.
#pragma once

enum { FL_DAISY, FL_POPPY, FL_TULIP, FL_SUNFLOWER, FL_DANDELION, FL_CORNFLOWER, FL_BLUEBELL, FL_FOXGLOVE, FL_LUPIN, FL_DAFFODIL, FL_IRIS, FL_MARIGOLD, FL_CROCUS, FL_LILY, FL_EDELWEISS, FL_DESERT, FL_COUNT };
enum { FS_STAR, FS_CUP, FS_SPIKE, FS_BELLS, FS_POM };   // how it's put together
struct Bloom { const char* name; u8 shape, petals; float h0, h1, r, cup; vec3 mid; u8 ncol; vec3 col[4]; };   // height, size across from the middle, how far the petals curl up, the color in the middle, and the colors it comes in
static const Bloom BLOOMS[FL_COUNT] = {
    { "daisy",       FS_STAR,  9, 0.24f, 0.36f, 0.11f, 0.10f, { 0.62f, 0.45f, 0.05f }, 1, { { 0.60f, 0.60f, 0.56f } } },
    { "poppy",       FS_CUP,   5, 0.36f, 0.54f, 0.14f, 0.55f, { 0.06f, 0.05f, 0.06f }, 2, { { 0.62f, 0.07f, 0.05f }, { 0.64f, 0.16f, 0.05f } } },
    { "tulip",       FS_CUP,   6, 0.34f, 0.46f, 0.10f, 1.70f, { 0.50f, 0.42f, 0.08f }, 4, { { 0.62f, 0.07f, 0.10f }, { 0.64f, 0.48f, 0.06f }, { 0.62f, 0.26f, 0.42f }, { 0.38f, 0.14f, 0.46f } } },
    { "sunflower",   FS_STAR, 13, 1.25f, 1.75f, 0.30f, 0.12f, { 0.22f, 0.12f, 0.05f }, 1, { { 0.64f, 0.46f, 0.04f } } },
    { "dandelion",   FS_POM,   8, 0.18f, 0.28f, 0.08f, 0.35f, { 0.64f, 0.46f, 0.04f }, 1, { { 0.62f, 0.52f, 0.05f } } },
    { "cornflower",  FS_POM,   8, 0.38f, 0.55f, 0.10f, 0.45f, { 0.24f, 0.12f, 0.46f }, 1, { { 0.14f, 0.24f, 0.62f } } },
    { "bluebell",    FS_BELLS, 5, 0.30f, 0.42f, 0.07f, 0.00f, { 0.30f, 0.30f, 0.60f }, 1, { { 0.26f, 0.28f, 0.62f } } },
    { "foxglove",    FS_SPIKE, 9, 0.80f, 1.20f, 0.10f, 0.00f, { 0.60f, 0.45f, 0.55f }, 2, { { 0.58f, 0.18f, 0.44f }, { 0.60f, 0.54f, 0.54f } } },
    { "lupin",       FS_SPIKE,10, 0.55f, 0.85f, 0.09f, 0.00f, { 0.50f, 0.40f, 0.60f }, 4, { { 0.32f, 0.20f, 0.58f }, { 0.60f, 0.26f, 0.42f }, { 0.20f, 0.28f, 0.60f }, { 0.62f, 0.46f, 0.12f } } },
    { "daffodil",    FS_STAR,  6, 0.32f, 0.44f, 0.12f, 0.05f, { 0.64f, 0.32f, 0.04f }, 2, { { 0.63f, 0.54f, 0.08f }, { 0.60f, 0.59f, 0.48f } } },
    { "iris",        FS_CUP,   6, 0.50f, 0.70f, 0.14f, 0.35f, { 0.62f, 0.48f, 0.08f }, 2, { { 0.30f, 0.16f, 0.56f }, { 0.20f, 0.24f, 0.60f } } },
    { "marigold",    FS_POM,  10, 0.22f, 0.32f, 0.11f, 0.40f, { 0.60f, 0.20f, 0.03f }, 2, { { 0.64f, 0.32f, 0.03f }, { 0.64f, 0.44f, 0.05f } } },
    { "crocus",      FS_CUP,   6, 0.14f, 0.20f, 0.08f, 1.50f, { 0.64f, 0.40f, 0.04f }, 3, { { 0.38f, 0.20f, 0.58f }, { 0.60f, 0.58f, 0.56f }, { 0.63f, 0.48f, 0.08f } } },
    { "lily",        FS_STAR,  6, 0.55f, 0.80f, 0.17f, 0.40f, { 0.58f, 0.30f, 0.06f }, 3, { { 0.62f, 0.34f, 0.44f }, { 0.61f, 0.60f, 0.54f }, { 0.64f, 0.34f, 0.08f } } },
    { "edelweiss",   FS_STAR,  8, 0.16f, 0.24f, 0.10f, 0.08f, { 0.52f, 0.48f, 0.20f }, 1, { { 0.56f, 0.58f, 0.54f } } },
    { "desert gold", FS_STAR,  7, 0.22f, 0.40f, 0.11f, 0.15f, { 0.50f, 0.26f, 0.04f }, 2, { { 0.63f, 0.48f, 0.05f }, { 0.60f, 0.20f, 0.36f } } },
};
enum { FW_GARDEN, FW_PARK, FW_WILD };
// a drift of flowers is mostly one kind and one color, a couple of dozen metres across; the roll picks the odd ones out
static int pickFlower(int where, const Bio& b, double wx, double wz, float y, u32 roll, u8& color) {
    static const u8 GARDEN[] = { FL_TULIP, FL_DAFFODIL, FL_MARIGOLD, FL_IRIS, FL_LILY, FL_DAISY, FL_FOXGLOVE, FL_LUPIN, FL_TULIP, FL_SUNFLOWER }, PARK[] = { FL_TULIP, FL_DAISY, FL_DAFFODIL, FL_CROCUS, FL_DANDELION, FL_MARIGOLD, FL_LILY, FL_POPPY, FL_IRIS, FL_CORNFLOWER };
    static const u8 MEADOW[] = { FL_POPPY, FL_DAISY, FL_CORNFLOWER, FL_LUPIN, FL_DANDELION, FL_POPPY, FL_FOXGLOVE }, FOREST[] = { FL_BLUEBELL, FL_BLUEBELL, FL_FOXGLOVE, FL_CROCUS, FL_BLUEBELL, FL_DAFFODIL }, HILL[] = { FL_EDELWEISS, FL_LUPIN, FL_CROCUS, FL_EDELWEISS, FL_DAISY }, FARM[] = { FL_POPPY, FL_CORNFLOWER, FL_POPPY, FL_DAISY }, COAST[] = { FL_LILY, FL_IRIS, FL_DAISY };
    const u8* L = MEADOW; int n = sizeof MEADOW; u32 f = roll;
    if (where == FW_GARDEN) { L = GARDEN; n = sizeof GARDEN; }
    else { if (b.desert > 0.5f) { color = (u8)(roll >> 4); return FL_DESERT; }
        if (where == FW_PARK) { L = PARK; n = sizeof PARK; } else if (b.mount > 0.3f) { L = HILL; n = sizeof HILL; } else if (y < 5) { L = COAST; n = sizeof COAST; } else if (b.farm > 0.4f) { L = FARM; n = sizeof FARM; } else if (b.forest > 0.4f) { L = FOREST; n = sizeof FOREST; }
        double q = 24; f = hash2((int)floor((wx + (vnoise(wx / 11, wz / 11, g_seed + 691) - 0.5) * q) / q), (int)floor((wz + (vnoise(wx / 11, wz / 11, g_seed + 692) - 0.5) * q) / q), g_seed + 693); if (roll % 5 == 0) f = roll >> 3; }
    color = (u8)((f >> 16) & 255); return L[(f & 0xffff) % n];
}

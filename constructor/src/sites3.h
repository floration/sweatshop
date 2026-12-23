// sites3.h - the seven-story midrise: a cast concrete frame with everything inside it that a real one has. Same
// conventions as sites2.h (inches around g_org, x along the front, +z is the street side).
#pragma once

// colors for painted and upholstered things, by a piece's `look`
enum { TN_NONE, TN_WHITE, TN_CREAM, TN_SAGE, TN_NAVY, TN_RUST, TN_CHAR, TN_WALNUT, TN_BIRCH, TN_STAINLESS, TN_SCREEN, TN_TILE, TN_STONE, TN_MUSTARD, TN_TEAL, TN_DOOR,
    TN_BLUE, TN_YELLOW, TN_BARN, TN_GREEN, TN_SLATE, TN_BROWN, TN_CLAY, TN_RED, TN_BLACK, TN_GRAY, TN_ORANGE, TN_LEAF, TN_SKY, TN_PLUM, TINT_COUNT };   // 32 at most
static const vec3 TINTS[TINT_COUNT] = { { 0, 0, 0 }, { .93f, .92f, .9f }, { .87f, .8f, .68f }, { .53f, .6f, .47f }, { .2f, .27f, .42f }, { .66f, .33f, .2f }, { .27f, .28f, .3f }, { .36f, .23f, .15f },
    { .8f, .66f, .46f }, { .62f, .64f, .66f }, { .05f, .055f, .07f }, { .74f, .79f, .8f }, { .4f, .39f, .38f }, { .8f, .6f, .2f }, { .2f, .46f, .47f }, { .85f, .84f, .8f },
    { .42f, .55f, .66f }, { .9f, .78f, .48f }, { .56f, .14f, .1f }, { .19f, .35f, .24f }, { .29f, .32f, .37f }, { .42f, .3f, .21f }, { .74f, .37f, .22f }, { .76f, .12f, .1f }, { .09f, .09f, .1f }, { .6f, .6f, .58f },
    { .92f, .45f, .08f }, { .25f, .43f, .17f }, { .3f, .55f, .8f }, { .45f, .22f, .42f } };

static const float MR_BX = 240, MR_D = 624, MR_CH = 94, MR_BD = 20, MR_SL = 6, MR_FH = 120;   // bay, depth, column, beam, slab, floor to floor
// one apartment's own frame: X is its left party wall, z runs from the street facade line at 624 back to the corridor at 360;
// apartments on the north side are the same thing mirrored front to back
struct Flat { float X, Y; bool north; float W, E; };
static int flatPut(const Flat& f, int item, int tint, float x0, float y0, float z0, float x1, float y1, float z1, int mode) {
    float a = f.north ? MR_D - z1 : z0, b = f.north ? MR_D - z0 : z1; int pi = putIn(item, f.X + x0, f.Y + y0, a, f.X + x1, f.Y + y1, b, mode); g_P[pi].look = tint; return pi;
}
// a partition in panels up to 4' wide; ax 0 runs along x, 2 along z
static void flatWall(const Flat& f, int ax, float u0, float u1, float t, float y0, float y1) {
    int n = tmax(1, (int)ceilf((u1 - u0) / 50)); float w = (u1 - u0) / n;
    for (int k = 0; k < n; k++) { float a = u0 + k * w, b = a + w; if (ax == 0) flatPut(f, IT_PARTITION, 0, a, y0, t - 2.25f, b, y1, t + 2.25f, FM_SCREWS); else flatPut(f, IT_PARTITION, 0, t - 2.25f, y0, a, t + 2.25f, y1, b, FM_SCREWS); }
}
static void flatDoorWall(const Flat& f, int ax, float u0, float u1, float t, float H, float d0, float d1) {
    flatWall(f, ax, u0, d0, t, 0, H); flatWall(f, ax, d1, u1, t, 0, H); flatWall(f, ax, d0, d1, t, 81, H);
}

static void furnishFlat(const Flat& f, int style, bool balcony) {
    const float W = f.W, E = f.E, H = 113.75f, y = 0.5f;   // y: on top of the flooring
    static const int SOFA[6] = { TN_NAVY, TN_RUST, TN_CHAR, TN_SAGE, TN_MUSTARD, TN_TEAL }, CAB[4] = { TN_WHITE, TN_SAGE, TN_NAVY, TN_BIRCH }, WOOD[3] = { TN_WALNUT, TN_BIRCH, TN_CHAR };
    int sofa = SOFA[style % 6], cab = CAB[(style / 2) % 4], wood = WOOD[(style / 3) % 3];
    // walls: to the corridor, around the bath, between living room and bedroom
    flatDoorWall(f, 0, 8.25f, 231.75f, 360, MR_CH - 0.25f, 40, 76);
    flatDoorWall(f, 2, 362.25f, 458, 140, H, 412, 442);
    flatWall(f, 0, 137.75f, E - 0.25f, 460.25f, 0, H);
    flatDoorWall(f, 2, 462.5f, 619.75f, 130, H, 470, 500);
    // doors, standing open on their hinges
    flatPut(f, IT_DOOR, TN_DOOR, 76, 0.5f, 362.25f, 77.75f, 80.5f, 397, FM_SCREWS);
    flatPut(f, IT_DOOR, TN_DOOR, 142.25f, 0.75f, 442.25f, 171, 80.5f, 444, FM_SCREWS);
    flatPut(f, IT_DOOR, TN_DOOR, 132.25f, 0.75f, 467.75f, 161, 80.5f, 469.5f, FM_SCREWS);
    // floors: oak in the rooms, tile in the bath (each sheet stays on one slab)
    flatPut(f, IT_FLOORING, 0, W + 0.5f, 0, 370, 119.75f, 0.5f, 619, FM_NAILS); flatPut(f, IT_FLOORING, 0, 120.25f, 0, 462.75f, 127.5f, 0.5f, 619, FM_NAILS);
    flatPut(f, IT_FLOORING, 0, 132.5f, 0, 470, E - 0.5f, 0.5f, 619, FM_NAILS); flatPut(f, IT_FLOORING, TN_TILE, 142.5f, 0, 369, E - 0.5f, 0.5f, 457.75f, FM_NAILS);
    // kitchen along the party wall
    flatPut(f, IT_APPLIANCE, TN_STAINLESS, W + 0.75f, y, 371, W + 29, y + 68, 401, FM_NONE);
    flatPut(f, IT_CABINET, cab, W + 0.75f, y, 402, W + 25, y + 34.5f, 426, FM_NONE); flatPut(f, IT_APPLIANCE, TN_STAINLESS, W + 0.75f, y, 427, W + 26, y + 36, 457, FM_NONE); flatPut(f, IT_CABINET, cab, W + 0.75f, y, 458, W + 25, y + 34.5f, 488, FM_NONE);
    flatPut(f, IT_TABLETOP, TN_STONE, W + 0.75f, y + 34.5f, 402, W + 26, y + 36, 426, FM_GLUE); flatPut(f, IT_TABLETOP, TN_STONE, W + 0.75f, y + 34.5f, 458, W + 26, y + 36, 488, FM_GLUE);
    const float wf = W > 3 ? 4.0f : W;   // the wall's face: brick and block are 8" thick, partitions 4-1/2"
    flatPut(f, IT_CABINET, cab, wf, 56, 402, wf + 12, 86, 426, FM_LAGS); flatPut(f, IT_CABINET, cab, wf, 56, 458, wf + 12, 86, 488, FM_LAGS);
    // bath
    flatPut(f, IT_APPLIANCE, TN_WHITE, E - 31, y, 384, E - 1, y + 20, 444, FM_NONE);
    flatPut(f, IT_APPLIANCE, TN_WHITE, 176, y, 372, 191, y + 16, 394, FM_NONE); flatPut(f, IT_APPLIANCE, TN_WHITE, 174, y + 16, 372, 193, y + 31, 379, FM_GLUE);
    flatPut(f, IT_CABINET, cab, 143, y, 370, 163, y + 31, 400, FM_NONE); flatPut(f, IT_TABLETOP, TN_WHITE, 143, y + 31, 370, 164, y + 32.5f, 400, FM_GLUE);
    // dining: a table and two chairs
    flatPut(f, IT_CABINET, wood, 72, y, 446, 80, y + 28, 454, FM_NONE); flatPut(f, IT_TABLETOP, wood, 58, y + 28, 432, 94, y + 29.5f, 468, FM_SCREWS);
    for (int k = 0; k < 2; k++) { float z = k ? 471.0f : 412.0f; flatPut(f, IT_CABINET, wood, 68, y, z, 84, y + 17, z + 16, FM_NONE); float b = k ? z + 14.5f : z; flatPut(f, IT_TABLETOP, wood, 68, y + 17, b, 84, y + 34, b + 1.5f, FM_SCREWS); }
    // living room: sofa, coffee table, television on its stand, a full bookcase
    flatPut(f, IT_MATTRESS, sofa, W + 4, y, 512, W + 38, y + 16, 590, FM_NONE); flatPut(f, IT_MATTRESS, sofa, W + 4, y + 16, 520, W + 13, y + 33, 582, FM_GLUE);
    for (int k = 0; k < 2; k++) flatPut(f, IT_MATTRESS, sofa, W + 4, y + 16, k ? 582.0f : 512.0f, W + 38, y + 24, k ? 590.0f : 520.0f, FM_GLUE);
    flatPut(f, IT_CABINET, wood, 62, y, 540, 70, y + 14, 562, FM_NONE); flatPut(f, IT_TABLETOP, wood, 56, y + 14, 528, 76, y + 15.5f, 574, FM_SCREWS);
    flatPut(f, IT_CABINET, wood, 100, y, 520, 116, y + 20, 580, FM_NONE); flatPut(f, IT_APPLIANCE, TN_SCREEN, 106, y + 20, 526, 109, y + 50, 574, FM_GLUE);
    flatPut(f, IT_CABINET, wood, 100, y, 585, 114, y + 72, 617, FM_NONE);
    // bedroom: a queen bed, nightstand, wardrobe, dresser
    flatPut(f, IT_CABINET, wood, E - 84, y, 520, E - 4, y + 10, 580, FM_NONE); flatPut(f, IT_MATTRESS, TN_WHITE, E - 84, y + 10, 520, E - 4, y + 20, 580, FM_GLUE);
    flatPut(f, IT_MATTRESS, sofa, E - 84, y + 20, 520, E - 28, y + 22.5f, 580, FM_GLUE); for (int k = 0; k < 2; k++) flatPut(f, IT_MATTRESS, TN_CREAM, E - 22, y + 20, 524 + k * 28.0f, E - 6, y + 25, 548 + k * 28.0f, FM_GLUE);
    flatPut(f, IT_TABLETOP, wood, E - 4, y, 520, E - 2.5f, y + 42, 580, FM_SCREWS);
    flatPut(f, IT_CABINET, wood, E - 22, y, 586, E - 4, y + 24, 604, FM_NONE); flatPut(f, IT_CABINET, TN_WHITE, 172, y, 471, 216, y + 78, 493, FM_NONE); flatPut(f, IT_CABINET, wood, 133, y, 540, 149, y + 34, 588, FM_NONE);
    if (!balcony) return;
    // the balcony, cantilevered off the slab, with a glass rail
    float zb = MR_D + 8; int pi = putIn(IT_SLAB6, f.X + 14, f.Y - 6, zb, f.X + 114, f.Y, zb + 48, FM_NAILS, true); (void)pi;
    for (int k = 0; k < 3; k++) flatPut(f, IT_MULLION, TN_CHAR, 14 + k * 49.0f, 0, zb + 46, 16 + k * 49.0f, 40, zb + 48, FM_THRUBOLT);
    flatPut(f, IT_MULLION, TN_CHAR, 14, 40, zb + 45, 114, 42, zb + 48, FM_THRUBOLT);
    for (int k = 0; k < 2; k++) { flatPut(f, IT_GLASS, 0, 16 + k * 49.0f, 3, zb + 46.75f, 63 + k * 49.0f, 38, zb + 47, FM_GLUE); float x = k ? 112.0f : 14.0f; flatPut(f, IT_MULLION, TN_CHAR, x, 40, zb, x + 2, 42, zb + 45, FM_THRUBOLT); }
}

static void buildMidrise(vec3 o) {
    g_org = o; const int NX = 5, NS = 7; const float B = MR_BX, D = MR_D, CH = MR_CH, BD = MR_BD; const float ZL[4] = { 0, 264, 360, 624 };
    // footings under every column, slab on grade between them
    for (int i = 0; i <= NX; i++) { for (int j = 0; j < 4; j++) putIn(IT_PIER, i * B - 48, 0, ZL[j] - 48, i * B + 48, 18, ZL[j] + 48, FM_NAILS, true);
        if (i == NX) break; for (int j = 0; j < 4; j++) putIn(IT_SLAB6, i * B + 48, 0, ZL[j] - 48, (i + 1) * B - 48, 18, ZL[j] + 48, FM_NAILS, true); }
    for (int i = 0; i < NX; i++) for (int j = 0; j < 2; j++) putIn(IT_SLAB6, i * B - (i ? 0 : 48), 0, j ? 408.0f : 48.0f, (i + 1) * B + (i == NX - 1 ? 48 : 0), 18, j ? 576.0f : 216.0f, FM_NAILS, true);
    for (int k = 0; k < 2; k++) putIn(IT_SLAB, 2 * B + 60, 0, D + 48 + k * 14, 3 * B - 60, 12 - k * 6.0f, D + 62 + k * 14, FM_NAILS, true);   // front steps
    int style = 0;
    for (int s = 0; s < NS; s++) { const float Y = 18 + s * MR_FH, YB = Y + CH, YS = YB + BD, YT = YS + MR_SL; const bool top = s == NS - 1;
        // ---- the frame
        for (int i = 0; i <= NX; i++) for (int j = 0; j < 4; j++) putIn(IT_COLUMN, i * B - 8, Y, ZL[j] - 8, i * B + 8, YB, ZL[j] + 8, FM_NAILS, true);
        for (int j = 0; j < 4; j++) for (int i = 0; i < NX; i++) putIn(IT_BEAM, i * B - (i ? 0 : 8), YB, ZL[j] - 8, (i + 1) * B + (i == NX - 1 ? 8 : 0), YS, ZL[j] + 8, FM_NAILS, true);
        for (int i = 0; i <= NX; i++) for (int j = 0; j < 3; j++) putIn(IT_BEAM, i * B - 4, YB, ZL[j] + 8, i * B + 4, YS, ZL[j + 1] - 8, FM_NAILS, true);
        // ---- floors: two slabs to a bay; the north middle bay is the stair and elevator core
        for (int i = 0; i < NX; i++) for (int h = 0; h < 2; h++) { float a = i * B + h * 120 - (i + h ? 0 : 8), b = i * B + h * 120 + 120 + (i == NX - 1 && h ? 8 : 0); bool core = i == 2 && !top;
            if (!core) { float a2 = a + (i == 3 && !h && !top ? -4 : 0), b2 = b + (i == 1 && h && !top ? 4 : 0); putIn(IT_SLAB6, a2, YS, -8, b2, YT, 264, FM_NAILS, true); }
            putIn(IT_SLAB6, a, YS, core ? 256.0f : 264.0f, b, YT, 360, FM_NAILS, true); putIn(IT_SLAB6, a, YS, 360, b, YT, D + 8, FM_NAILS, true); }
        const float cx0 = 2 * B + 4, cxm = 2 * B + 120, cx1 = 3 * B - 4;
        // ---- the core: block walls on three lines, a scissor stair in one half, the elevator in the other
        Hole ed[1] = { { cxm + 36, cxm + 78, Y, Y + 84 } };
        blockWall(IT_CMU, 2, 8.25f, 255.75f, 2 * B - 4, 2 * B + 4, Y, 5, 48, (CH - 0.25f) / 5, 0, 0, true); blockWall(IT_CMU, 2, 8.25f, 255.75f, 3 * B - 4, 3 * B + 4, Y, 5, 48, (CH - 0.25f) / 5, 0, 0, true);
        blockWall(IT_CMU, 2, 8.25f, 255.75f, cxm - 4, cxm + 4, Y, 6, 48, (top ? MR_FH - MR_SL - 0.25f : MR_FH) / 6, 0, 0, true);
        blockWall(IT_CMU, 0, cxm + 4.25f, cx1 - 0.25f, 110, 118, Y, 6, 48, (MR_FH - MR_SL - 0.25f) / 6, ed, 1, true);
        if (!top) {
            putIn(IT_SLAB6, cxm + 4, YS, 110, cx1, YT, 256, FM_NAILS, true); putIn(IT_SLAB6, cx0, YS, -8, cx1, YT, 8, FM_NAILS, true);
            putIn(IT_SLAB6, cx0, YT - 12, 200, cxm - 4, YT, 256, FM_NAILS, true); putIn(IT_SLAB6, cx0, Y + 48, 79, cxm - 4, Y + 60, 123, FM_NAILS, true);   // landings
            for (int k = 0; k < 7; k++) { putIn(IT_SLAB, cx0 + 2, Y + 7.5f * (k + 1) - 11, 200 - 11.0f * (k + 1), cx0 + 52, Y + 7.5f * (k + 1), 200 - 11.0f * k, FM_NAILS, true);
                putIn(IT_SLAB, cxm - 56, Y + 60 + 7.5f * (k + 1) - 11, 123 + 11.0f * k, cxm - 6, Y + 60 + 7.5f * (k + 1), 123 + 11.0f * (k + 1), FM_NAILS, true); } }
        { Flat c = { 2 * B, Y, false, 0, 0 }; flatWall(c, 0, 8.25f, 40, 264, 0, CH - 0.25f); flatWall(c, 0, 76, 111, 264, 0, CH - 0.25f); flatWall(c, 0, 40, 76, 264, 81, CH - 0.25f); }
        // ---- the outside: brick between the columns, a window or a glass door in every room
        const float ch = (CH - 0.25f) / 4; const int NC = 4;
        for (int side = 0; side < 2; side++) for (int i = 0; i < NX; i++) { float a = i * B + 8.25f, b = (i + 1) * B - 8.25f, z = side ? D : 0; bool lobby = side && s == 0 && i == 2, core = !side && i == 2;
            if (lobby) { for (int k = 0; k < 6; k++) { float g = a + 2 + k * 37.0f; putIn(IT_MULLION, g - 2, Y, z - 2, g, YB - 0.25f, z + 2, FM_THRUBOLT); if (k < 5 && k != 2) putIn(IT_GLASS, g, Y, z - 0.125f, g + 35, YB - 1, z + 0.125f, FM_GLUE); } continue; }
            Hole w[2] = { { i * B + 34, i * B + 94, Y + (side && s ? 0 : ch), Y + CH }, { i * B + 155, i * B + 215, Y + ch, Y + CH } }; if (core) w[0] = { i * B + 30, i * B + 90, Y + 2 * ch, Y + CH };
            blockWall(IT_BRICK, 0, a, b, z - 4, z + 4, Y, NC, 48, ch, w, core ? 1 : 2, false);
            for (int k = 0; k < (core ? 1 : 2); k++) paneIn(0, w[k].u0, w[k].u1, w[k].y0, Y + CH - 0.25f, z - 0.125f); }
        for (int i = 0; i <= NX; i += NX) for (int j = 0; j < 3; j++) { float a = ZL[j] + 8.25f, b = ZL[j + 1] - 8.25f, m = j == 0 ? 60.0f : j == 2 ? 564.0f : 312.0f, hw = j == 1 ? 20.0f : 24.0f;
            Hole w[1] = { { m - hw, m + hw, Y + ch, Y + CH } }; blockWall(IT_BRICK, 2, a, b, i * B - 4, i * B + 4, Y, NC, 48, ch, w, 1, false); paneIn(2, m - hw, m + hw, Y + ch, Y + CH - 0.25f, i * B - 0.125f); }
        // ---- party walls, then the apartments
        for (int i = 1; i < NX; i++) for (int side = 0; side < 2; side++) { if (!side && (i == 2 || i == 3)) continue; Flat f = { i * B, Y, !side, 0, 0 }; flatWall(f, 2, 368.25f, 615.75f, 0, 0, CH - 0.25f); }
        for (int side = 0; side < 2; side++) for (int i = 0; i < NX; i++) { if (i == 2 && (!side || s == 0)) continue; Flat f = { i * B, Y, !side, i == 0 || (!side && i == 3) ? 4.25f : 2.25f, i == NX - 1 || (!side && i == 1) ? 235.75f : 237.5f }; furnishFlat(f, style, side && s > 0); style += 5; }
        for (int i = 0; i < NX; i++) for (int h = 0; h < 2; h++) { int pi = putIn(IT_FLOORING, i * B + h * 120 + (h ? 0.25f : 9), Y, 274, i * B + h * 120 + (h ? 111 : 119.75f), Y + 0.5f, 350, FM_NAILS); g_P[pi].look = TN_STONE; }   // corridor
        if (s == 0) {   // the lobby
            Flat f = { 2 * B, Y, false, 0, 0 }; flatPut(f, IT_FLOORING, TN_TILE, 4, 0, 372, 119.75f, 0.5f, 612, FM_NAILS); flatPut(f, IT_FLOORING, TN_TILE, 120.25f, 0, 372, 235, 0.5f, 612, FM_NAILS);
            flatPut(f, IT_CABINET, TN_WALNUT, 24, 0.5f, 430, 48, 40, 520, FM_NONE); flatPut(f, IT_TABLETOP, TN_STONE, 22, 40, 428, 50, 41.5f, 522, FM_SCREWS); flatPut(f, IT_APPLIANCE, TN_STAINLESS, 4, 0.5f, 540, 20, 60, 600, FM_NONE);
            for (int k = 0; k < 2; k++) { float z = 420 + k * 90.0f; flatPut(f, IT_MATTRESS, TN_TEAL, 196, 0.5f, z, 230, 17, z + 76, FM_NONE); flatPut(f, IT_MATTRESS, TN_TEAL, 221, 17, z, 230, 34, z + 76, FM_GLUE); }
            // the elevator car, parked at the bottom
            float ex = cxm + 12, ez = 14; putIn(IT_PLATE, ex, Y, ez, ex + 88, Y + 2, ez + 86, FM_THRUBOLT);
            for (int k = 0; k < 2; k++) putIn(IT_APPLIANCE, ex + k * 86, Y + 2, ez, ex + 2 + k * 86, Y + 90, ez + 86, FM_THRUBOLT); putIn(IT_APPLIANCE, ex + 2, Y + 2, ez, ex + 86, Y + 90, ez + 2, FM_THRUBOLT); putIn(IT_APPLIANCE, ex, Y + 90, ez, ex + 88, Y + 92, ez + 86, FM_THRUBOLT); }
    }
    // ---- the roof: a brick parapet, the stair head and the air handlers
    float R = 18 + NS * MR_FH; blockWall(IT_BRICK, 0, -8, NX * B + 8, D, D + 8, R, 2, 48, 18, 0, 0, false); blockWall(IT_BRICK, 0, -8, NX * B + 8, -8, 0, R, 2, 48, 18, 0, 0, false);
    blockWall(IT_BRICK, 2, 0, D, -8, 0, R, 2, 48, 18, 0, 0, false); blockWall(IT_BRICK, 2, 0, D, NX * B, NX * B + 8, R, 2, 48, 18, 0, 0, false);
    Hole pd[1] = { { 2 * B + 40, 2 * B + 80, R, R + 84 } }; blockWall(IT_CMU, 0, 2 * B - 4, 3 * B + 4, 248, 256, R, 5, 48, 21, pd, 1, true); blockWall(IT_CMU, 0, 2 * B - 4, 3 * B + 4, 60, 68, R, 5, 48, 21, 0, 0, true);
    blockWall(IT_CMU, 2, 68, 248, 2 * B - 4, 2 * B + 4, R, 5, 48, 21, 0, 0, true); blockWall(IT_CMU, 2, 68, 248, 3 * B - 4, 3 * B + 4, R, 5, 48, 21, 0, 0, true);
    for (int h = 0; h < 2; h++) putIn(IT_SLAB6, 2 * B - 4 + h * 124, R + 105, 60, 2 * B + 120 + h * 124, R + 111, 256, FM_NAILS, true);
    for (int k = 0; k < 4; k++) { float x = 60 + (k & 1) * 80 + (k / 2) * 860.0f; int pi = putIn(IT_APPLIANCE, x, R, 440, x + 56, R + 50, 520, FM_THRUBOLT); g_P[pi].look = TN_STAINLESS; }
}

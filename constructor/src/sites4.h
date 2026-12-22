// sites4.h - the 102-story tower: a full-size art deco office tower in the manner of the 1930s ones. A five-bay deep base,
// four setbacks, limestone piers running up between strips of windows, a mast and a spire, 1,450' to the tip. Same
// conventions as sites2.h (inches around g_org, x along the front, +z is the street side).
#pragma once

static const float TW_BX = 388, TW_BZ = 446, TW_FH = 146, TW_Y0 = 48, TW_HW = 14;   // bays, floor to floor, top of the mat, half width of the girder lines
static const int TW_NX = 13, TW_NZ = 5;
static const vec3 TW_ORG = { -64.06f, 0, -70.7f };
struct TowerTier { int x0, x1, z0, z1, lifts; };   // which bays, and how many two-story lifts
static const TowerTier TW_TIER[6] = { { 0, 13, 0, 5, 3 }, { 2, 11, 1, 4, 7 }, { 3, 10, 1, 4, 5 }, { 4, 9, 1, 4, 25 }, { 5, 8, 1, 4, 3 }, { 6, 7, 2, 3, 8 } };
static float towerColumn(int lift) { return lift < 3 ? 27.4f : lift < 10 ? 26.0f : lift < 15 ? 24.0f : lift < 23 ? 22.0f : lift < 31 ? 20.0f : lift < 40 ? 16.0f : 14.0f; }   // side of the square columns

static void buildTower102(vec3 o) {
    g_org = o; const float BX = TW_BX, BZ = TW_BZ, FH = TW_FH, HW = TW_HW;
    // the mat: 4' of concrete, one pour per column
    for (int i = 0; i <= TW_NX; i++) for (int j = 0; j <= TW_NZ; j++) putIn(IT_FOOTING, i ? (i - 0.5f) * BX : -72, 0, j ? (j - 0.5f) * BZ : -72, i < TW_NX ? (i + 0.5f) * BX : TW_NX * BX + 72, TW_Y0, j < TW_NZ ? (j + 0.5f) * BZ : TW_NZ * BZ + 72, FM_NAILS, true);
    for (int k = 0; k < 3; k++) putIn(IT_FOOTING, 6 * BX, 0, TW_NZ * BZ + 72 + k * 16, 7 * BX, 36 - k * 12.0f, TW_NZ * BZ + 88 + k * 16, FM_NONE, true);   // front steps
    int lift = 0; float Y = TW_Y0;
    for (int t = 0; t < 6; t++) { const TowerTier& T = TW_TIER[t];
        for (int s = 0; s < T.lifts; s++, lift++) { const float hc = towerColumn(lift) * 0.5f, YT = Y + 2 * FH;
            // ---- steel: columns two stories long, girders framed into their sides at both floors
            g_jointOverride = lift ? J_MOMENT : J_WELD;
            for (int i = T.x0; i <= T.x1; i++) for (int j = T.z0; j <= T.z1; j++) putIn(IT_BUILTUP, i * BX - hc, Y, j * BZ - hc, i * BX + hc, YT, j * BZ + hc, FM_NAILS);
            g_jointOverride = J_MOMENT;
            for (int f = 1; f <= 2; f++) { const float L = Y + f * FH;
                for (int j = T.z0; j <= T.z1; j++) for (int i = T.x0; i < T.x1; i++) putIn(IT_W24, i * BX + hc, L - 24.1f, j * BZ - HW, (i + 1) * BX - hc, L, j * BZ + HW, FM_NAILS);
                for (int i = T.x0; i <= T.x1; i++) for (int j = T.z0; j < T.z1; j++) putIn(IT_W24, i * BX - (i == T.x0 ? HW : 4.5f), L - 30.1f, j * BZ + hc, i * BX + (i == T.x1 ? HW : 4.5f), L - 6, (j + 1) * BZ - hc, FM_NAILS); }
            g_jointOverride = -1;
            // ---- floors, bolted to the girders with shear studs
            for (int f = 1; f <= 2; f++) { const float L = Y + f * FH;
                for (int i = T.x0; i < T.x1; i++) for (int j = T.z0; j < T.z1; j++) putIn(IT_SLAB6, i * BX - (i == T.x0 ? HW - 0.25f : 0), L - 6, j * BZ + HW, (i + 1) * BX + (i == T.x1 - 1 ? HW - 0.25f : 0), L, (j + 1) * BZ - HW, FM_THRUBOLT, true); }
            // ---- the skin. d is the distance out from the face of the edge girders
            for (int face = 0; face < 4; face++) { const bool ax = face < 2; const int n0 = ax ? T.x0 : T.z0, n1 = ax ? T.x1 : T.z1; const float B = ax ? BX : BZ;
                const float pl = face == 0 ? T.z1 * BZ + HW : face == 1 ? T.z0 * BZ - HW : face == 2 ? T.x1 * BX + HW : T.x0 * BX - HW, sg = face == 0 || face == 2 ? 1.0f : -1.0f;
                auto put = [&](int item, float u0, float u1, float y0, float y1, float d0, float d1, int mode, int tint) { float a = pl + sg * d0, b = pl + sg * d1; if (a > b) { float q = a; a = b; b = q; }
                    int pi = ax ? putIn(item, u0, y0, a, u1, y1, b, mode) : putIn(item, a, y0, u0, b, y1, u1, mode); g_P[pi].look = tint; };
                for (int k = n0; k <= n1; k++) { float over = ax ? HW + 8 : HW; put(IT_LIME, k * B - (k == n0 ? over : 36), k * B + (k == n1 ? over : 36), Y + 0.25f, YT, 0, 8, FM_THRUBOLT, 0); }   // a limestone pier on every column
                for (int k = n0; k < n1; k++) { const float a = k * B + 36.25f, b = (k + 1) * B - 36.25f; const bool door = face == 0 && lift == 0 && k == 6;
                    if (!s && t) put(IT_MULLION, a, b, Y + 0.25f, Y + 24, 0, 4, FM_THRUBOLT, TN_CHAR);
                    for (int f = 1; f <= 2; f++) { const float L = Y + f * FH; put(IT_MULLION, a, b, L - 30, L + 24, 0, 4, FM_THRUBOLT, TN_CHAR);   // metal spandrels at each floor
                        if (!(door && f == 1)) put(IT_GLASS, a + 0.25f, b - 0.25f, L - FH + (f == 1 && !t && !s ? 0 : 24), L - 30.5f, 2, 2.25f, FM_GLUE, 0); }
                    for (int m = 1; m <= 2; m++) { float c = a + (b - a) * m / 3; put(IT_LIME, c - 20, c + 20, door ? Y + FH - 30 : Y + 0.25f, YT, 4, 10, FM_THRUBOLT, 0); } } }   // and two slim ones over each strip of windows
            // ---- inside: a clay tile elevator core, a few offices
            if (t < 5) for (int f = 0; f < 2; f++) { const float L = Y + f * FH, H = 115;
                for (int k = 0; k < 2; k++) for (int h = 0; h < 2; h++) { float m = 2 * BZ + h * BZ * 0.5f, c = 6 * BX + h * BX * 0.5f, x = k ? 7 * BX - 5 : 6 * BX + 1, z = (2 + k) * BZ;
                    putIn(IT_TILE, x, L, m + (h ? 0.25f : HW + 1), x + 4, L + H, m + BZ * 0.5f - (h ? HW + 1 : 0.25f), FM_NAILS);
                    if (!(h == 0 && k)) putIn(IT_TILE, c + (h ? 0.25f : HW + 1), L, z - 2, c + BX * 0.5f - (h ? HW + 1 : 0.25f), L + H, z + 2, FM_NAILS); }
                for (int k = 0; k < 2; k++) { const int i = k ? T.x1 - 1 : T.x0, j = k ? T.z1 - 1 : T.z0; const float x = i * BX + 110, z = j * BZ + 130;
                    putIn(IT_PARTITION, x + 130, L, z - 80, x + 134.5f, L + 108, z + 120, FM_NAILS);
                    int d = putIn(IT_CABINET, x, L, z, x + 60, L + 28, z + 26, FM_NONE); g_P[d].look = TN_WALNUT; d = putIn(IT_TABLETOP, x - 6, L + 28, z - 2, x + 66, L + 29.5f, z + 34, FM_SCREWS); g_P[d].look = TN_WALNUT; } }
            Y = YT; } }
    // ---- the top: three stepped metal drums and the spire
    const float cx = 6.5f * BX, cz = 2.5f * BZ; auto drum = [&](int item, float hx, float hz, float h) { int pi = putIn(item, cx - hx, Y, cz - hz, cx + hx, Y + h, cz + hz, FM_THRUBOLT); g_P[pi].look = TN_STAINLESS; Y += h; };
    g_jointOverride = J_MOMENT; drum(IT_APPLIANCE, 0.5f * BX + 6, 0.5f * BZ + 6, 84); drum(IT_APPLIANCE, 130, 130, 84); drum(IT_APPLIANCE, 72, 72, 84);
    drum(IT_W14, 14, 14, 720); drum(IT_W14, 9, 9, 720); drum(IT_HSS6, 4, 4, 720); g_jointOverride = -1;
    { int d = putIn(IT_MARBLE, 6 * BX + 120, TW_Y0, 4 * BZ + 60, 7 * BX - 120, TW_Y0 + 42, 4 * BZ + 90, FM_NONE); (void)d; }   // the lobby desk
}

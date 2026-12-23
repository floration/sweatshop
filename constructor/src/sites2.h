// sites2.h - twenty more sites to wreck. Same conventions as the others in main.cpp: inches around g_org,
// x along the front, z toward the player (the front of a building is its +z side), y up.
#pragma once

// four walls of blocks around a rectangle; the hole heights are measured from this wall's own bottom
static void ringWall(int item, float x0, float x1, float z0, float z1, float T, float yb, int nc, float bl, float bh,
                     const Hole* hf, int nf, const Hole* hb, int nb, const Hole* hw, int nw, const Hole* he, int ne) {
    auto up = [&](const Hole* h, int n, Hole* out) { for (int i = 0; i < n; i++) { out[i] = h[i]; out[i].y0 += yb; out[i].y1 += yb; } };
    Hole a[16], b[16], c[16], d[16]; up(hf, nf, a); up(hb, nb, b); up(hw, nw, c); up(he, ne, d);
    blockWall(item, 0, x0, x1, z1 - T, z1, yb, nc, bl, bh, a, nf, false);
    blockWall(item, 0, x0, x1, z0, z0 + T, yb, nc, bl, bh, b, nb, false);
    blockWall(item, 2, z0 + T, z1 - T, x0, x0 + T, yb, nc, bl, bh, c, nw, false);
    blockWall(item, 2, z0 + T, z1 - T, x1 - T, x1, yb, nc, bl, bh, d, ne, false);
}
// glass standing in an opening, glued at the sill and jambs, an inch of slack under the head
static void paneIn(int ax, float u0, float u1, float y0, float y1, float tm) {
    if (u1 - u0 > 50) { float m = (u0 + u1) * 0.5f; paneIn(ax, u0, m, y0, y1, tm); paneIn(ax, m, u1, y0, y1, tm); return; }
    if (ax == 0) putIn(IT_GLASS, u0, y0, tm, u1, y1 - 1, tm + 0.25f, FM_GLUE); else putIn(IT_GLASS, tm, y0, u0, tm + 0.25f, y1 - 1, u1, FM_GLUE);
}
// 12" footings under the four walls of a rectangle, w wide and centred on walls T thick
static void ringFooting(float x0, float x1, float z0, float z1, float T, float w) {
    float o = (w - T) * 0.5f;
    putIn(IT_FOOTING, x0 - o, 0, z0 - o, x1 + o, 12, z0 + T + o, FM_NAILS, true); putIn(IT_FOOTING, x0 - o, 0, z1 - T - o, x1 + o, 12, z1 + o, FM_NAILS, true);
    putIn(IT_FOOTING, x0 - o, 0, z0 + T + o, x0 + T + o, 12, z1 - T - o, FM_NAILS, true); putIn(IT_FOOTING, x1 - T - o, 0, z0 + T + o, x1 + o, 12, z1 - T - o, FM_NAILS, true);
}

// 1. three two-story brick row houses with party walls, concrete floors and brick chimneys
static void buildRowHouses(vec3 o) {
    g_org = o; const float L = 720, D = 288, T = 8, BL = 32, BH = 16; const int NC = 9; const float SH = NC * BH;
    ringFooting(0, L, 0, D, T, 24); for (int k = 1; k < 3; k++) putIn(IT_FOOTING, k * 240.0f - 12, 0, 16, k * 240.0f + 12, 12, D - 16, FM_NAILS, true);
    float yb = 12;
    for (int s = 0; s < 2; s++) {
        Hole hf[9]; int nf = 0; Hole hb[6]; int nb = 0;
        for (int i = 0; i < 3; i++) { float x = i * 240.0f;
            if (s == 0) { hf[nf++] = { x + 28, x + 64, 0, SH }; hf[nf++] = { x + 104, x + 140, 32, SH }; hf[nf++] = { x + 176, x + 212, 32, SH }; }
            else { hf[nf++] = { x + 32, x + 68, 32, SH }; hf[nf++] = { x + 104, x + 140, 32, SH }; hf[nf++] = { x + 176, x + 212, 32, SH }; }
            hb[nb++] = { x + 56, x + 92, 32, SH }; hb[nb++] = { x + 148, x + 184, 32, SH }; }
        ringWall(IT_BRICK, 0, L, 0, D, T, yb, NC, BL, BH, hf, nf, hb, nb, 0, 0, 0, 0);
        for (int k = 1; k < 3; k++) blockWall(IT_BRICK, 2, T, D - T, k * 240.0f - 4, k * 240.0f + 4, yb, NC, BL, BH, 0, 0, false);   // party walls
        for (int i = 0; i < nf; i++) if (hf[i].y0 > 0) paneIn(0, hf[i].u0, hf[i].u1, yb + hf[i].y0, yb + hf[i].y1, D - T * 0.5f - 0.125f);
        for (int i = 0; i < nb; i++) paneIn(0, hb[i].u0, hb[i].u1, yb + hb[i].y0, yb + hb[i].y1, T * 0.5f - 0.125f);
        float yf = yb + SH;
        for (int i = 0; i < 3; i++) for (int r = 0; r < 3; r++) putIn(IT_SLAB6, i * 240.0f, yf, r * 96.0f, i * 240.0f + 240, yf + 6, r * 96.0f + 96, FM_NAILS, true);
        yb = yf + 6; }
    ringWall(IT_BRICK, 0, L, 0, D, T, yb, 1, BL, BH, 0, 0, 0, 0, 0, 0, 0, 0);   // parapet
    for (int k = 1; k < 3; k++) for (int c = 0; c < 4; c++) putIn(IT_BRICK, k * 240.0f - 16, yb + c * 16.0f, 120, k * 240.0f + 16, yb + 16 + c * 16.0f, 152, FM_NAILS);   // chimneys
    for (int i = 0; i < 3; i++) for (int st = 0; st < 3; st++) putIn(IT_LIME, i * 240.0f + 22, st * 4.0f, D + 36 - st * 12.0f, i * 240.0f + 70, st * 4.0f + 4, D + 48 - st * 12.0f, FM_NONE);   // stoops
}

// 2. a steel water tower: four HSS legs braced at every level, a W12 grillage and a welded plate tank
static void buildWaterTower(vec3 o) {
    g_org = o; const float S = 144, TOP = 492;
    for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) putIn(IT_PIER, i * S - 30, 0, j * S - 30, i * S + 30, 12, j * S + 30, FM_NAILS, true);
    g_jointOverride = J_BOLT;
    for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) putIn(IT_HSS6, i * S - 3, 12, j * S - 3, i * S + 3, TOP, j * S + 3, FM_NAILS);
    for (int lv = 0; lv < 4; lv++) { float y = 120 + lv * 120.0f; if (y + 8 > TOP) y = TOP - 8;
        for (int j = 0; j < 2; j++) putIn(IT_W8, 3, y, j * S - 2.625f, S - 3, y + 8, j * S + 2.625f, FM_NAILS);
        for (int i = 0; i < 2; i++) putIn(IT_W8, i * S - 2.625f, y, 3, i * S + 2.625f, y + 8, S - 3, FM_NAILS); }
    for (int j = 0; j < 2; j++) putIn(IT_W12, -24, TOP, j * S - 3.25f, S + 24, TOP + 12.25f, j * S + 3.25f, FM_NAILS);
    float yg = TOP + 12.25f; for (int k = 0; k < 4; k++) { float x = -12 + k * 56.0f; putIn(IT_W12, x - 3.25f, yg, -24, x + 3.25f, yg + 12.25f, S + 24, FM_NAILS); }
    g_jointOverride = J_WELD;
    float yt = yg + 12.25f, a = -30, b = S + 30, H = 120;
    putIn(IT_PLATE, a, yt, a, b, yt + 1, b, FM_NAILS);
    putIn(IT_PLATE, a, yt + 1, a, b, yt + 1 + H, a + 0.75f, FM_NAILS); putIn(IT_PLATE, a, yt + 1, b - 0.75f, b, yt + 1 + H, b, FM_NAILS);
    putIn(IT_PLATE, a, yt + 1, a + 0.75f, a + 0.75f, yt + 1 + H, b - 0.75f, FM_NAILS); putIn(IT_PLATE, b - 0.75f, yt + 1, a + 0.75f, b, yt + 1 + H, b - 0.75f, FM_NAILS);
    putIn(IT_PLATE, a, yt + 1 + H, a, b, yt + 1.75f + H, b, FM_NAILS);
    g_jointOverride = -1;
    // a ladder up one leg: steel rungs welded straight to it
    g_jointOverride = J_WELD; for (float y = 30; y < TOP - 8; y += 18) if (fmodf(y - 120, 120) > 10) putIn(IT_HSS, S + 3, y, S - 2, S + 15, y + 2, S + 2, FM_NAILS); g_jointOverride = -1;
}

// 3. a three-span steel girder bridge: concrete abutments and piers, W24 girders, precast deck, jersey barriers
static void buildBridge(vec3 o) {
    g_org = o; const float SP = 480, W = 384, YT = 240; const int NS = 3;
    putIn(IT_CWALL, -60, 0, -12, 0, YT, W + 12, FM_NAILS, true); putIn(IT_CWALL, NS * SP, 0, -12, NS * SP + 60, YT, W + 12, FM_NAILS, true);
    for (int p = 1; p < NS; p++) { float x = p * SP;
        for (int c = 0; c < 2; c++) { float z = c ? W - 72 : 72; putIn(IT_PIER, x - 48, 0, z - 48, x + 48, 12, z + 48, FM_NAILS, true); putIn(IT_COLUMN, x - 18, 12, z - 18, x + 18, YT - 36, z + 18, FM_NAILS, true); }
        putIn(IT_BEAM, x - 24, YT - 36, -12, x + 24, YT, W + 12, FM_NAILS, true); }
    float zg[4] = { 48, 144, 240, 336 };
    for (int s = 0; s < NS; s++) { float x0 = s == 0 ? -40.0f : s * SP, x1 = s == NS - 1 ? NS * SP + 40 : (s + 1) * SP;
        for (int g = 0; g < 4; g++) putIn(IT_W24, x0, YT, zg[g] - 4.5f, x1, YT + 24.1f, zg[g] + 4.5f, FM_NAILS); }
    float yd = YT + 24.1f;
    for (float x = -40; x < NS * SP + 39.9f; x += 96) { float x1 = tmin(x + 96, NS * SP + 40.0f) - 0.125f; putIn(IT_SLAB6, x + 0.125f, yd, -12, x1, yd + 6, W + 12, FM_NONE, true); }
    for (float x = -36; x + 120 <= NS * SP + 40; x += 121) { putIn(IT_JERSEY, x, yd + 6, -12, x + 120, yd + 38, 8, FM_NONE); putIn(IT_JERSEY, x, yd + 6, W - 8, x + 120, yd + 38, W + 12, FM_NONE); }
}

// 4. a brick lighthouse with a gallery, a glass lantern and a keeper's cottage
static void buildLighthouse(vec3 o) {
    g_org = o; const float S = 168, T = 16; const int NC = 36;
    putIn(IT_FOOTING, -24, 0, -24, S + 24, 12, S + 24, FM_NAILS, true);
    Hole hf[4] = { { 66, 102, 0, 96 }, { 72, 96, 200, 232 }, { 72, 96, 360, 392 }, { 72, 96, 488, 520 } }, hs[2] = { { 72, 96, 280, 312 }, { 72, 96, 424, 456 } };
    ringWall(IT_BRICK, 0, S, 0, S, T, 12, NC, 32, 16, hf, 4, 0, 0, hs, 2, hs, 2);
    float yt = 12 + NC * 16.0f;
    putIn(IT_SLAB6, -30, yt, -30, S + 30, yt + 6, S + 30, FM_NAILS, true); float yg = yt + 6;
    for (int k = 0; k < 4; k++) { bool ax = k < 2; float t = (k & 1) ? S + 29.5f : -30; if (ax) putIn(IT_PLATE, -30, yg, t, S + 30, yg + 36, t + 0.5f, FM_NAILS); else putIn(IT_PLATE, t, yg, -29.5f, t + 0.5f, yg + 36, S + 29.5f, FM_NAILS); }
    // the lantern: 96" square of aluminum mullions and glass, a copper roof, a brass lamp inside
    float a = 36, b = S - 36, LH = 84;
    for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) { float x = i ? b - 4 : a, z = j ? b - 4 : a; putIn(IT_MULLION, x, yg, z, x + 4, yg + LH, z + 4, FM_NAILS); }
    putIn(IT_GLASS, a + 4, yg, a + 1.875f, b - 4, yg + LH - 1, a + 2.125f, FM_GLUE); putIn(IT_GLASS, a + 4, yg, b - 2.125f, b - 4, yg + LH - 1, b - 1.875f, FM_GLUE);
    putIn(IT_GLASS, a + 1.875f, yg, a + 4, a + 2.125f, yg + LH - 1, b - 4, FM_GLUE); putIn(IT_GLASS, b - 2.125f, yg, a + 4, b - 1.875f, yg + LH - 1, b - 4, FM_GLUE);
    putIn(IT_PLATE, a - 6, yg + LH, a - 6, b + 6, yg + LH + 1, b + 6, FM_NAILS); putIn(IT_COPPER, a + 12, yg + LH + 1, a + 12, b - 12, yg + LH + 13, b - 12, FM_SCREWS);
    putIn(IT_COPPER, S * 0.5f - 12, yg, S * 0.5f - 12, S * 0.5f + 12, yg + 30, S * 0.5f + 12, FM_SCREWS);
    // the keeper's cottage
    float cx = S + 96; ringFooting(cx, cx + 240, 0, 168, 8, 24);
    Hole cf[3] = { { cx + 30, cx + 66, 0, 96 }, { cx + 108, cx + 144, 32, 96 }, { cx + 180, cx + 216, 32, 96 } }, cb[1] = { { cx + 102, cx + 138, 32, 96 } };
    ringWall(IT_BRICK, cx, cx + 240, 0, 168, 8, 12, 6, 32, 16, cf, 3, cb, 1, 0, 0, 0, 0);
    paneIn(0, cx + 108, cx + 144, 44, 108, 163.875f); paneIn(0, cx + 180, cx + 216, 44, 108, 163.875f); paneIn(0, cx + 102, cx + 138, 44, 108, 3.875f);
    for (int k = 0; k < 2; k++) putIn(IT_SLAB6, cx, 108, k * 84.0f, cx + 240, 114, k * 84.0f + 84, FM_NAILS, true);
}

// 5. four 50' concrete silos with a corrugated head house on top
static void buildSilos(vec3 o) {
    g_org = o; const float S = 144, G = 24, T = 8; const int NL = 5; const float LH = 120;
    for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) { float x0 = i * (S + G), z0 = j * (S + G);
        putIn(IT_FOOTING, x0 - 18, 0, z0 - 18, x0 + S + 18, 12, z0 + S + 18, FM_NAILS, true);
        for (int l = 0; l < NL; l++) { float y = 12 + l * LH;
            putIn(IT_CWALL, x0, y, z0, x0 + S, y + LH, z0 + T, FM_NAILS, true); putIn(IT_CWALL, x0, y, z0 + S - T, x0 + S, y + LH, z0 + S, FM_NAILS, true);
            putIn(IT_CWALL, x0, y, z0 + T, x0 + T, y + LH, z0 + S - T, FM_NAILS, true); putIn(IT_CWALL, x0 + S - T, y, z0 + T, x0 + S, y + LH, z0 + S - T, FM_NAILS, true); } }
    float yt = 12 + NL * LH, E = 2 * S + G;
    for (int k = 0; k < 4; k++) putIn(IT_SLAB6, k * E / 4, yt, 0, (k + 1) * E / 4, yt + 6, E, FM_NAILS, true);
    float yh = yt + 6, a = E * 0.5f - 96, b = E * 0.5f + 96, c = E * 0.5f - 72, d = E * 0.5f + 72, H = 120;
    g_jointOverride = J_BOLT;
    for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) { float x = i ? b - 6 : a, z = j ? d - 6 : c; putIn(IT_HSS6, x, yh, z, x + 6, yh + H, z + 6, FM_NAILS); }
    for (int j = 0; j < 2; j++) { float z = j ? d - 6 : c; putIn(IT_W8, a - 6, yh + H, z + 0.375f, b + 6, yh + H + 8, z + 5.625f, FM_NAILS); }
    g_jointOverride = -1;
    for (float x = a - 6; x < b + 5.9f; x += 26) putIn(IT_CORR, x, yh + H + 8, c - 12, tmin(x + 26, b + 6), yh + H + 8.75f, d + 12, FM_SCREWS);
    for (float x = a + 6; x < b - 6.1f; x += 26) { float x1 = tmin(x + 26, b - 6); putIn(IT_CORR, x, yh, c - 0.75f, x1, yh + H, c, FM_SCREWS); putIn(IT_CORR, x, yh, d, x1, yh + H, d + 0.75f, FM_SCREWS); }
    // a steel stair tower up the side, landing by landing
    float sx = -96; for (int l = 0; l < 6; l++) { float y = l * 104.0f;
        for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) putIn(IT_HSS, sx + i * 56, y + (l ? 0.0f : 12.0f), 40 + j * 56, sx + i * 56 + 4, y + 100, 44 + j * 56, FM_NAILS);
        if (!l) for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) putIn(IT_PIER, sx + i * 56 - 10, 0, 40 + j * 56 - 10, sx + i * 56 + 14, 12, 40 + j * 56 + 14, FM_NAILS, true);
        putIn(IT_PLATE, sx - 2, y + 100, 38, sx + 62, y + 104, 102, FM_NAILS); }
}

// 6. a brick church: nave with tall windows, glulam roof, and a brick tower with a stepped timber spire
static void buildChurch(vec3 o) {
    g_org = o; const float W = 360, Lz = 600, T = 12; const int NC = 15; const float WH = NC * 16.0f;
    ringFooting(0, W, 0, Lz, T, 30);
    Hole hs[5]; for (int k = 0; k < 5; k++) hs[k] = { 42 + 120.0f * k, 78 + 120.0f * k, 48, WH };
    Hole hf[3] = { { 150, 210, 0, WH }, { 60, 96, 64, WH }, { 264, 300, 64, WH } }, hb[1] = { { 156, 204, 96, WH } };
    ringWall(IT_BRICK, 0, W, 0, Lz, T, 12, NC, 32, 16, hf, 3, hb, 1, hs, 5, hs, 5);
    for (int k = 0; k < 5; k++) { paneIn(2, hs[k].u0, hs[k].u1, 60, 12 + WH, T * 0.5f - 0.125f); paneIn(2, hs[k].u0, hs[k].u1, 60, 12 + WH, W - T * 0.5f - 0.125f); }
    paneIn(0, 156, 204, 108, 12 + WH, T * 0.5f - 0.125f);
    float yr = 12 + WH; float gz[6] = { 0, 110, 230, 350, 470, Lz - 5.125f };
    for (int k = 0; k < 6; k++) putIn(IT_GLULAM, -6, yr, gz[k], W + 6, yr + 18, gz[k] + 5.125f, FM_NAILS);
    float yj = yr + 18;
    for (int b = 0; b < 5; b++) for (float x = 0; x < W - 1; x += 24) { float xx = tmin(x, W - 1.5f); putIn(IT_2X10, xx, yj, gz[b] + 2.5625f, xx + 1.5f, yj + 9.25f, gz[b + 1] + 2.5625f, FM_NAILS); }
    float yp = yj + 9.25f; for (float x = -6; x < W + 5.9f; x += 48) for (float z = 0; z < Lz - 0.1f; z += 96) putIn(IT_PLY, x, yp, z, tmin(x + 48, W + 6.0f), yp + 0.75f, tmin(z + 96, Lz), FM_NAILS);
    // pews and an altar
    for (int r = 0; r < 8; r++) for (int s = 0; s < 2; s++) { float z = 150 + r * 48.0f, x0 = s ? 204.0f : 36.0f; putIn(IT_GLULAM, x0, 12, z, x0 + 120, 24, z + 5.125f, FM_NONE); putIn(IT_GLULAM, x0, 24, z + 8, x0 + 120, 29.125f, z + 20, FM_NONE); }
    putIn(IT_MARBLE, 144, 12, 48, 216, 48, 72, FM_NAILS);
    // the tower in front of the nave, and the spire
    const float tx = 120, tz = Lz, TS = 120; const int TN = 30;
    putIn(IT_FOOTING, tx - 18, 0, tz + 9, tx + TS + 18, 12, tz + TS + 18, FM_NAILS, true);
    Hole tf[1] = { { tx + 44, tx + 76, 0, TN * 16.0f } }, ts[1] = { { tz + 36, tz + 84, 384, TN * 16.0f } };
    ringWall(IT_BRICK, tx, tx + TS, tz, tz + TS, T, 12, TN, 32, 16, tf, 1, tf, 1, ts, 1, ts, 1);
    float yt = 12 + TN * 16.0f; putIn(IT_SLAB6, tx - 6, yt, tz - 6, tx + TS + 6, yt + 6, tz + TS + 6, FM_NAILS, true);
    float y = yt + 6, cx = tx + TS * 0.5f, cz = tz + TS * 0.5f; const float CT = 6.875f;
    for (int tier = 0; tier < 2; tier++) { float h = tier ? 36 : 48, H = 96;
        putIn(IT_CLT, cx - h, y, cz - h, cx + h, y + H, cz - h + CT, FM_SCREWS); putIn(IT_CLT, cx - h, y, cz + h - CT, cx + h, y + H, cz + h, FM_SCREWS);
        putIn(IT_CLT, cx - h, y, cz - h + CT, cx - h + CT, y + H, cz + h - CT, FM_SCREWS); putIn(IT_CLT, cx + h - CT, y, cz - h + CT, cx + h, y + H, cz + h - CT, FM_SCREWS);
        putIn(IT_CLT, cx - h, y + H, cz - h, cx + h, y + H + CT, cz + h, FM_SCREWS); y += H + CT; }
    putIn(IT_OAK8, cx - 20, y, cz - 20, cx + 20, y + 96, cz + 20, FM_NAILS); y += 96;
    putIn(IT_OAK8, cx - 9, y, cz - 9, cx + 9, y + 84, cz + 9, FM_NAILS); y += 84;
    putIn(IT_COPPER, cx - 2, y, cz - 2, cx + 2, y + 40, cz + 2, FM_SCREWS); putIn(IT_COPPER, cx - 14, y + 26, cz - 2, cx - 2, y + 30, cz + 2, FM_SCREWS); putIn(IT_COPPER, cx + 2, y + 26, cz - 2, cx + 14, y + 30, cz + 2, FM_SCREWS);
}

// 7. a gas station: a steel canopy over pump islands, a block kiosk, a price sign
static void buildGasStation(vec3 o) {
    g_org = o; const float CH = 192;
    g_jointOverride = J_BOLT;
    for (int i = 0; i < 3; i++) for (int j = 0; j < 2; j++) { float x = i * 240.0f, z = j * 240.0f; putIn(IT_PIER, x - 15, 0, z - 15, x + 15, 12, z + 15, FM_NAILS, true); putIn(IT_HSS6, x - 3, 12, z - 3, x + 3, CH, z + 3, FM_NAILS); }
    for (int j = 0; j < 2; j++) putIn(IT_W12, -36, CH, j * 240.0f - 3.25f, 516, CH + 12.25f, j * 240.0f + 3.25f, FM_NAILS);
    float yb = CH + 12.25f; for (int k = 0; k < 6; k++) { float x = -30 + k * 108.0f; putIn(IT_W12, x - 3.25f, yb, -36, x + 3.25f, yb + 12.25f, 276, FM_NAILS); }
    g_jointOverride = -1;
    float yr = yb + 12.25f; for (int k = 0; k < 5; k++) for (int r = 0; r < 2; r++) putIn(IT_CORR, -36 + k * 108.0f + 0.01f, yr, r ? 120.0f : -36.0f, -36 + (k + 1) * 108.0f, yr + 0.75f, r ? 276.0f : 120.0f, FM_SCREWS);
    putIn(IT_MULLION, -38, yr - 18, -38, 518, yr + 6, -36, FM_NAILS); putIn(IT_MULLION, -38, yr - 18, 276, 518, yr + 6, 278, FM_NAILS);   // fascia
    // pump islands
    for (int i = 0; i < 2; i++) { float x = 120 + i * 240.0f; putIn(IT_SLAB6, x - 24, 0, 60, x + 24, 6, 180, FM_NAILS, true);
        for (int p = 0; p < 2; p++) { float z = 76 + p * 60.0f; putIn(IT_MULLION, x - 12, 6, z, x + 12, 66, z + 30, FM_NAILS); } }
    // the kiosk: 8" block, a glass front, a steel and corrugated roof
    float kz0 = -312, kz1 = -120, kx0 = 120, kx1 = 360;
    ringFooting(kx0, kx1, kz0, kz1, 8, 24);
    Hole kf[2] = { { kx0 + 24, kx0 + 60, 0, 96 }, { kx0 + 84, kx1 - 24, 32, 96 } };
    ringWall(IT_CMU, kx0, kx1, kz0, kz1, 8, 12, 12, 16, 8, kf, 2, 0, 0, 0, 0, 0, 0);
    paneIn(0, kx0 + 84, kx1 - 24, 44, 108, kz1 - 4.125f);
    for (float x = kx0 + 4; x < kx1; x += 48) { float xx = tmin(x, kx1 - 8.25f); putIn(IT_W8, xx, 108, kz0 - 6, xx + 5.25f, 116, kz1 + 6, FM_NAILS); }
    for (float x = kx0 - 6; x < kx1 + 5.9f; x += 26) putIn(IT_CORR, x, 116, kz0 - 8, tmin(x + 26, kx1 + 6), 116.75f, kz1 + 8, FM_SCREWS);
    // the price sign
    putIn(IT_PIER, 640, 0, 160, 700, 18, 200, FM_NAILS, true);
    g_jointOverride = J_BOLT; for (int k = 0; k < 2; k++) putIn(IT_HSS, 646 + k * 44.0f, 18, 178, 650 + k * 44.0f, 260, 182, FM_NAILS);
    putIn(IT_MULLION, 630, 200, 182, 710, 260, 186, FM_NAILS); g_jointOverride = -1;
}

// 8. a suburban street: three framed ranch houses with plywood roofs, a garage and picket fences
static void ranchHouse(vec3 o, int variant) {
    g_org = o; const float LX = 288, LZ = 240, H = 97.125f + 4.5f; putIn(IT_SLAB, 0, 0, 0, LX, 4, LZ, FM_NAILS);
    float yb = 4; Open sf[3] = { { 40, 76, 0, 82, false }, { 128, 164, 36, 80, true }, { 216, 252, 36, 80, true } }, sb[2] = { { 64, 100, 36, 80, true }, { 188, 224, 36, 80, true } }, se[1] = { { 100, 136, 36, 80, true } };
    if (variant == 1) { sf[0].u0 = 200; sf[0].u1 = 236; sf[2].u0 = 40; sf[2].u1 = 76; }
    studWall(0, 0, LX, LZ - 3.5f, yb, H, sf, 3); studWall(0, 0, LX, 0, yb, H, sb, 2);
    studWall(2, 3.5f, LZ - 3.5f, 0, yb, H, 0, 0); studWall(2, 3.5f, LZ - 3.5f, LX - 3.5f, yb, H, se, 1);
    studWall(0, 3.5f, LX - 3.5f, LZ * 0.5f - 1.75f, yb, H, 0, 0);
    int sid = variant == 2 ? IT_PLY12 : IT_OSB; float st = variant == 2 ? 0.5f : 0.4375f;
    sheathWall(sid, 0, -st, LX + st, yb + 1.5f, yb + H, LZ, LZ + st, sf, 3, yb); sheathWall(sid, 0, -st, LX + st, yb + 1.5f, yb + H, -st, 0, sb, 2, yb);
    sheathWall(sid, 2, 0, LZ, yb + 1.5f, yb + H, -st, 0, 0, 0, yb); sheathWall(sid, 2, 0, LZ, yb + 1.5f, yb + H, LX, LX + st, se, 1, yb);
    float yj = yb + H; for (int h = 0; h < 2; h++) for (int k = 0; k <= 18; k++) { float x = k == 18 ? LX - 5.5f : 3.5f + k * 15.5f; float z0 = h ? LZ * 0.5f : 0, z1 = h ? LZ : LZ * 0.5f; putIn(IT_2X10, x, yj, z0, x + 1.5f, yj + 9.25f, z1, FM_NAILS); }
    for (int s = 0; s < 6; s++) for (int r = 0; r < 3; r++) { float z0 = r * 96.0f - 12, z1 = tmin(z0 + 96, LZ + 12); putIn(IT_PLY, s * 48.0f, yj + 9.25f, z0, s * 48.0f + 48, yj + 10.0f, z1, FM_NAILS); }
}
static void buildSuburb(vec3 o) {
    for (int h = 0; h < 3; h++) ranchHouse(o + V(h * 11.2f, 0, 0), h);
    // a detached garage behind the middle house
    g_org = o + V(12.6f, 0, -8.5f); const float GH = 97.125f + 4.5f; putIn(IT_SLAB, 0, 0, 0, 240, 4, 240, FM_NAILS);
    Open gd[1] = { { 36, 204, 0, 84, false } }; studWall(0, 0, 240, 236.5f, 4, GH, gd, 1); studWall(0, 0, 240, 0, 4, GH, 0, 0); studWall(2, 3.5f, 236.5f, 0, 4, GH, 0, 0); studWall(2, 3.5f, 236.5f, 236.5f, 4, GH, 0, 0);
    sheathWall(IT_OSB, 0, 0, 240, 5.5f, 4 + GH, 240, 240.4375f, gd, 1, 4); sheathWall(IT_OSB, 0, 0, 240, 5.5f, 4 + GH, -0.4375f, 0, 0, 0, 4);
    for (float x = 0; x < 239; x += 16) { float xx = tmin(x, 238.5f); putIn(IT_2X12, xx, 4 + GH, 0, xx + 1.5f, 15.25f + GH, 240, FM_NAILS); }
    for (int s = 0; s < 5; s++) for (int r = 0; r < 3; r++) putIn(IT_PLY, s * 48.0f, 15.25f + GH, r * 80.0f, s * 48.0f + 48, 16 + GH, r * 80.0f + 80, FM_NAILS);
    // picket fences along the front yards
    g_org = o + V(-1.5f, 0, 9.5f);
    for (int k = 0; k < 16; k++) { float x = k * 96.0f; putIn(IT_4X4, x, 0, 0, x + 3.5f, 42, 3.5f, FM_NAILS); if (k == 15) break;
        for (int r = 0; r < 2; r++) putIn(IT_2X4, x + 3.5f, 10 + r * 22.0f, 3.5f, x + 96, 13.5f + r * 22.0f, 5, FM_NAILS);
        for (float p = x + 6; p < x + 94; p += 6) putIn(IT_1X6, p, 4, 5, p + 3.5f, 40, 5.75f, FM_NAILS); }
}

// 9. a granite castle gate: two hollow towers, a curtain wall split by the gate, a timber walk and battlements
static void buildCastle(vec3 o) {
    g_org = o; const float TS = 192, T = 36, BL = 48, BH = 24; const int TN = 18, WN = 15; const float GX0 = 384, GX1 = 480, L = 864;
    for (int t = 0; t < 2; t++) { float x0 = t ? L - TS : 0; putIn(IT_FOOTING, x0 - 12, 0, -12, x0 + TS + 12, 12, TS + 12, FM_NAILS, true);
        ringWall(IT_STONE, x0, x0 + TS, 0, TS, T, 12, TN, BL, BH, 0, 0, 0, 0, 0, 0, 0, 0);
        float yt = 12 + TN * BH;
        for (int f = 0; f < 4; f++) for (int k = 0; k < 4; k++) { float u = (f < 2 ? 24.0f : 60.0f) + k * 48.0f; if (u + 24 > (f < 2 ? TS - 24 : TS - T) + 0.1f) continue;   // merlons
            if (f == 0) putIn(IT_STONE, x0 + u, yt, 0, x0 + u + 24, yt + 24, T, FM_NAILS); else if (f == 1) putIn(IT_STONE, x0 + u, yt, TS - T, x0 + u + 24, yt + 24, TS, FM_NAILS);
            else if (f == 2) putIn(IT_STONE, x0, yt, u, x0 + T, yt + 24, u + 24, FM_NAILS); else putIn(IT_STONE, x0 + TS - T, yt, u, x0 + TS, yt + 24, u + 24, FM_NAILS); } }
    const float wz0 = 78, wz1 = wz0 + T;
    putIn(IT_FOOTING, TS, 0, wz0 - 18, GX0, 12, wz1 + 18, FM_NAILS, true); putIn(IT_FOOTING, GX1, 0, wz0 - 18, L - TS, 12, wz1 + 18, FM_NAILS, true);
    blockWall(IT_STONE, 0, TS, GX0, wz0, wz1, 12, WN, BL, BH, 0, 0, false); blockWall(IT_STONE, 0, GX1, L - TS, wz0, wz1, 12, WN, BL, BH, 0, 0, false);
    float yw = 12 + WN * BH;
    for (int k = 0; k < 5; k++) { float z = wz0 + k * 7.5f; if (z + 7.5f > wz1 + 0.1f) break; putIn(IT_OAK8, GX0 - 36, yw, z, GX1 + 36, yw + 7.5f, z + 7.5f, FM_NAILS); }
    for (float x = TS + 12; x + 24 <= GX0 - 36; x += 48) putIn(IT_STONE, x, yw, wz1 - 12, x + 24, yw + 24, wz1, FM_NAILS);
    for (float x = GX1 + 36; x + 24 <= L - TS - 12; x += 48) putIn(IT_STONE, x, yw, wz1 - 12, x + 24, yw + 24, wz1, FM_NAILS);
    // the gate: two leaves of oak planks standing in the opening
    for (float x = GX0 + 1; x < GX1 - 1; x += 7.5f) putIn(IT_OAK8, x, 12, wz1 - 4, tmin(x + 7.5f, GX1 - 1), 156, wz1, FM_NAILS);
    putIn(IT_FOOTING, GX0, 0, wz0 - 18, GX1, 12, wz1 + 18, FM_NAILS, true);
}

// 10. an aircraft hangar: five steel portal frames spanning 80', corrugated skin, and a light plane inside
static void buildHangar(vec3 o) {
    g_org = o; const float SPAN = 960, BAY = 240, CH = 240; const int NF = 5;
    for (int f = 0; f < NF; f++) { float z = f * BAY;
        for (int s = 0; s < 2; s++) { float x = s ? SPAN : 0; putIn(IT_PIER, x - 30, 0, z - 30, x + 30, 18, z + 30, FM_NAILS, true); }
        g_jointOverride = J_MOMENT;
        for (int s = 0; s < 2; s++) { float x = s ? SPAN : 0; putIn(IT_W14, x - 7.25f, 18, z - 7, x + 7.25f, 18 + CH + 24.1f, z + 7, FM_NAILS); }
        putIn(IT_W24, 7.25f, 18 + CH, z - 4.5f, SPAN - 7.25f, 18 + CH + 24.1f, z + 4.5f, FM_NAILS);
        g_jointOverride = -1; }
    float yp = 18 + CH + 24.1f; const float L = (NF - 1) * BAY;
    g_jointOverride = J_BOLT;
    for (int k = 0; k <= 8; k++) { float x = clampf(k * 120.0f, 2.625f, SPAN - 2.625f); putIn(IT_W8, x - 2.625f, yp, -12, x + 2.625f, yp + 8, L + 12, FM_NAILS); }
    // girts on the sides and the back, for the cladding
    for (int s = 0; s < 2; s++) for (int g = 0; g < 2; g++) { float x = s ? SPAN + 7.25f : -7.25f - 5.25f, y = 90 + g * 100.0f; putIn(IT_W8, x, y, -7, x + 5.25f, y + 8, L + 7, FM_NAILS); }
    for (int k = 1; k < 8; k++) { float x = k * 120.0f; putIn(IT_PIER, x - 12, 0, -24, x + 12, 18, 0, FM_NAILS, true); putIn(IT_HSS6, x - 3, 18, -10, x + 3, 18 + CH, -4, FM_NAILS); }
    g_jointOverride = -1;
    float yr = yp + 8;
    for (int k = 0; k < 8; k++) for (int r = 0; r < 4; r++) putIn(IT_CORR, k * 120.0f + 0.01f, yr, r * BAY - 12.0f * (r == 0), (k + 1) * 120.0f, yr + 0.75f, (r + 1) * BAY + (r == 3 ? 12.0f : 0.0f), FM_SCREWS);
    for (int k = 0; k < 8; k++) putIn(IT_CORR, k * 120.0f + 0.01f, 18, -10.75f, (k + 1) * 120.0f, 18 + CH, -10, FM_SCREWS);
    for (int s = 0; s < 2; s++) for (int f = 0; f < NF - 1; f++) { float x = s ? SPAN + 12.5f : -13.25f; putIn(IT_CORR, x, 30, f * BAY + 7, x + 0.75f, 18 + CH, (f + 1) * BAY - 7, FM_SCREWS); }
    // the plane: aluminum fuselage, wings and tail on oak-wheeled gear
    float cx = SPAN * 0.5f, z0 = 300;
    for (int k = 0; k < 3; k++) { float z = z0 + 40 + k * 160.0f; putIn(IT_OAK8, cx - 30, 0, z, cx + 30, 49, z + 30, FM_NONE); }   // the plane sits on oak cribbing
    putIn(IT_MULLION, cx - 36, 49, z0, cx + 36, 121, z0 + 420, FM_NAILS);
    putIn(IT_MULLION, cx - 24, 61, z0 + 420, cx + 24, 109, z0 + 456, FM_NAILS);
    putIn(IT_MULLION, cx - 336, 100, z0 + 200, cx - 36, 106, z0 + 290, FM_NAILS); putIn(IT_MULLION, cx + 36, 100, z0 + 200, cx + 336, 106, z0 + 290, FM_NAILS);
    for (int s = 0; s < 2; s++) { float x = s ? cx + 240 : cx - 264; putIn(IT_OAK8, x, 0, z0 + 230, x + 24, 100, z0 + 254, FM_NONE); }   // wing stands
    putIn(IT_MULLION, cx - 108, 104, z0 + 4, cx - 36, 108, z0 + 52, FM_NAILS); putIn(IT_MULLION, cx + 36, 104, z0 + 4, cx + 108, 108, z0 + 52, FM_NAILS);
    putIn(IT_MULLION, cx - 2, 121, z0 + 4, cx + 2, 193, z0 + 64, FM_NAILS);
    putIn(IT_GLASS, cx - 30, 121, z0 + 330, cx + 30, 133, z0 + 380, FM_GLUE);
}

// 11. a stepped limestone pyramid, dry laid
static void buildPyramid(vec3 o) {
    g_org = o; const float B = 48, BH = 24;
    for (int lv = 0; lv < 6; lv++) { int n = 12 - 2 * lv; float off = lv * B;
        for (int c = 0; c < 2; c++) { float y = (lv * 2 + c) * BH;
            for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) { float x = off + i * B, z = off + j * B; putIn(IT_LIME, x, y, z, x + B, y + BH, z + B, FM_NONE); } } }
    putIn(IT_MARBLE, 5 * B + 12, 12 * BH, 5 * B + 12, 7 * B - 12, 12 * BH + 36, 7 * B - 12, FM_NONE);
}

// 12. two giant wooden block-stacking towers, some blocks already pulled out
static void jengaTower(float x0, float z0, int levels, int seed) {
    const float BL = 45, BH = 9, BW = 15;
    for (int l = 0; l < levels; l++) { float y = l * BH; int skip = -1;
        if (l > 2 && l < levels - 3 && ((l * 7 + seed) % 3) != 0) skip = (l * 5 + seed * 3) % 3;
        for (int k = 0; k < 3; k++) { if (k == skip) continue;
            if (l & 1) putIn(IT_GLULAM, x0 + k * BW, y, z0, x0 + k * BW + BW, y + BH, z0 + BL, FM_NONE);
            else putIn(IT_GLULAM, x0, y, z0 + k * BW, x0 + BL, y + BH, z0 + k * BW + BW, FM_NONE); } }
}
static void buildJenga(vec3 o) { g_org = o; jengaTower(0, 0, 30, 1); jengaTower(180, 60, 22, 2); jengaTower(330, -40, 16, 3); }

// 13. a run of 90-odd granite dominoes snaking across the lot into a giant one and a brick wall
static void buildDominoes() {
    std::vector<vec3> P; const float X = 13, R = 3.5f; const int ROWS = 4;
    auto line = [&](float x0, float x1, float z) { int n = (int)(fabsf(x1 - x0) / 0.05f); for (int i = 0; i <= n; i++) P.push_back(V(x0 + (x1 - x0) * i / n, 0, z)); };
    auto arc = [&](vec3 c, float a0, float a1) { int n = (int)(fabsf(a1 - a0) * R / 0.05f); for (int i = 0; i <= n; i++) { float a = a0 + (a1 - a0) * i / n; P.push_back(c + V(cosf(a), 0, sinf(a)) * R); } };
    for (int r = 0; r < ROWS; r++) { float z = -10 - r * 2 * R; bool east = (r & 1) == 0;
        line(east ? -X : X, east ? X : -X, z);
        if (r < ROWS - 1) { if (east) arc(V(X, 0, z - R), PI * 0.5f, -PI * 0.5f); else arc(V(-X, 0, z - R), PI * 0.5f, PI * 1.5f); } }
    const float sp = 64 * INCH; float acc = sp; vec3 h = V(48, 24, 6) * INCH;
    for (size_t i = 1; i < P.size(); i++) { acc += len(P[i] - P[i - 1]); if (acc < sp) continue; acc = 0;
        vec3 d = norm(P[tmin(i + 1, P.size() - 1)] - P[i - 1]); vec3 c0 = V(0, 1, 0), c2 = d, c1 = cross(c2, c0);
        placePiece(IT_STONE, h, P[i] + V(0, h.x, 0), matq(M3(c0, c1, c2)), false, FM_NONE, true); }
    vec3 e = P.back(); float zr = e.z;
    { vec3 c0 = V(0, 1, 0), c2 = V(-1, 0, 0), c1 = cross(c2, c0); vec3 hb = V(96, 48, 12) * INCH; placePiece(IT_STONE, hb, V(e.x - 1.9f, hb.x, zr), matq(M3(c0, c1, c2)), false, FM_NONE, true); }
    g_org = V(e.x - 6.4f, 0, zr - 2.4f); putIn(IT_FOOTING, -12, 0, -6, 20, 12, 192, FM_NAILS, true); blockWall(IT_BRICK, 2, 0, 186, 0, 8, 12, 8, 32, 16, 0, 0, false);
}

// 14. stadium bleachers: precast concrete treads on HSS columns, aluminum benches, a press box and light towers
static void buildBleachers(vec3 o) {
    g_org = o; const float L = 720, TD = 36, RISE = 18; const int NR = 10;
    for (int k = 0; k <= 5; k++) for (int r = 0; r < NR; r++) { float x = k * 144.0f, z = -TD * r - TD * 0.5f; putIn(IT_PIER, x - 9, 0, z - 9, x + 9, 12, z + 9, FM_NAILS, true); }
    g_jointOverride = J_BOLT;
    for (int k = 0; k <= 5; k++) for (int r = 0; r < NR; r++) { float x = k * 144.0f, z = -TD * r - TD * 0.5f; putIn(IT_HSS6, x - 3, 12, z - 3, x + 3, 24 + RISE * r, z + 3, FM_NAILS); }
    g_jointOverride = -1;
    for (int r = 0; r < NR; r++) { float y = 24 + RISE * r; putIn(IT_PLANK, -24, y, -TD * (r + 1), L + 24, y + 8, -TD * r, FM_NAILS, true);
        putIn(IT_MULLION, -12, y + 8, -TD * (r + 1) + 4, L + 12, y + 18, -TD * (r + 1) + 14, FM_NAILS); }
    // the press box on its own posts behind the top row
    float py = 24 + RISE * NR, z0 = -TD * NR - 84, z1 = -TD * NR - 6;
    for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) { float x = 216 + i * 288.0f, z = j ? z1 - 6 : z0; putIn(IT_PIER, x - 9, 0, z - 9, x + 15, 12, z + 15, FM_NAILS, true); putIn(IT_HSS6, x, 12, z, x + 6, py, z + 6, FM_NAILS); }
    putIn(IT_SLAB6, 204, py, z0 - 6, 516, py + 6, z1 + 6, FM_NAILS, true);
    { vec3 keep = g_org; g_org = keep + V(216, py + 6, z0) * INCH; Open fo[3] = { { 24, 96, 36, 84, true }, { 108, 180, 36, 84, true }, { 192, 264, 36, 84, true } };
      studWall(0, 0, 288, 74.5f, 0, 97.125f, fo, 3); studWall(0, 0, 288, 0, 0, 97.125f, 0, 0); studWall(2, 3.5f, 74.5f, 0, 0, 97.125f, 0, 0); studWall(2, 3.5f, 74.5f, 284.5f, 0, 97.125f, 0, 0);
      sheathWall(IT_PLY12, 0, 0, 288, 1.5f, 97.125f, -0.5f, 0, 0, 0, 0); for (int k = 0; k < 6; k++) putIn(IT_PLY, k * 48.0f, 97.125f, 0, k * 48.0f + 48, 97.875f, 78, FM_NAILS); g_org = keep; }
    // light towers
    for (int s = 0; s < 2; s++) { float x = s ? L + 120 : -120, z = -TD * NR * 0.5f; putIn(IT_PIER, x - 24, 0, z - 24, x + 24, 18, z + 24, FM_NAILS, true);
        g_jointOverride = J_BOLT; putIn(IT_HSS6, x - 3, 18, z - 3, x + 3, 618, z + 3, FM_NAILS); putIn(IT_MULLION, x - 48, 618, z - 3, x + 48, 654, z + 3, FM_NAILS); g_jointOverride = -1; }
}

// 15. an 80' lattice cell tower with antennas, on a pad, beside a block equipment shelter
static void buildCellTower(vec3 o) {
    g_org = o; const float S = 60, SEC = 120; const int NSEC = 8;
    putIn(IT_FOOTING, -36, 0, -36, S + 36, 24, S + 36, FM_NAILS, true);
    g_jointOverride = J_BOLT;
    for (int s = 0; s < NSEC; s++) { float y = 24 + s * SEC;
        for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) putIn(IT_HSS, i * (S - 4), y, j * (S - 4), i * (S - 4) + 4, y + SEC, j * (S - 4) + 4, FM_NAILS);
        for (int g = 0; g < 2; g++) { float yy = y + 30 + g * 60.0f;
            for (int j = 0; j < 2; j++) putIn(IT_HSS, 4, yy, j * (S - 4), S - 4, yy + 4, j * (S - 4) + 4, FM_NAILS);
            for (int i = 0; i < 2; i++) putIn(IT_HSS, i * (S - 4), yy + 4, 4, i * (S - 4) + 4, yy + 8, S - 4, FM_NAILS); } }
    float yt = 24 + NSEC * SEC; putIn(IT_PLATE, -18, yt, -18, S + 18, yt + 1, S + 18, FM_NAILS);
    for (int k = 0; k < 3; k++) { float u = -12 + k * 33.0f; putIn(IT_MULLION, u, yt + 1, -18, u + 12, yt + 73, -12, FM_NAILS); putIn(IT_MULLION, u, yt + 1, S + 12, u + 12, yt + 73, S + 18, FM_NAILS); }
    putIn(IT_HSS, S * 0.5f - 2, yt + 1, S * 0.5f - 2, S * 0.5f + 2, yt + 97, S * 0.5f + 2, FM_NAILS);
    g_jointOverride = -1;
    // the shelter
    float sx = 156; ringFooting(sx, sx + 144, 0, 96, 8, 24); Hole sd[1] = { { sx + 54, sx + 90, 0, 80 } };
    ringWall(IT_CMU, sx, sx + 144, 0, 96, 8, 12, 11, 16, 8, sd, 1, 0, 0, 0, 0, 0, 0); putIn(IT_SLAB6, sx - 6, 100, -6, sx + 150, 106, 102, FM_NAILS, true);
}

// 16. a marble temple: three limestone steps, 28 drum columns, a concrete entablature, a cella and pediments
static void buildTemple(vec3 o) {
    g_org = o; const float W = 528, D = 888, CS = 96; const int NX = 6, NZ = 10;
    for (int st = 0; st < 3; st++) { float in = 24.0f * (2 - st) - 24, y = st * 12.0f; float x0 = -in - 24, x1 = W + in + 24, z0 = -in - 24, z1 = D + in + 24;
        int nx = 4, nz = 6; for (int i = 0; i < nx; i++) for (int j = 0; j < nz; j++) putIn(IT_LIME, x0 + (x1 - x0) * i / nx, y, z0 + (z1 - z0) * j / nz, x0 + (x1 - x0) * (i + 1) / nx, y + 12, z0 + (z1 - z0) * (j + 1) / nz, FM_NAILS); }
    const float yb = 36; const int ND = 10; float yc = yb + ND * 24.0f;
    auto column = [&](float x, float z) { for (int d = 0; d < ND; d++) putIn(IT_DRUM, x, yb + d * 24.0f, z, x + 24, yb + 24 + d * 24.0f, z + 24, FM_NAILS); };
    for (int i = 0; i < NX; i++) { float x = i * (W - 24) / (NX - 1); column(x, 0); column(x, D - 24); }
    for (int j = 1; j < NZ - 1; j++) { column(0, j * CS); column(W - 24, j * CS); }
    for (int k = 0; k < NX - 1; k++) { float a = k * (W - 24) / (NX - 1) + (k ? 12.0f : 0.0f), b = (k + 1) * (W - 24) / (NX - 1) + (k < NX - 2 ? 12.0f : 24.0f);
        putIn(IT_BEAM, a, yc, 0, b, yc + 18, 24, FM_NAILS, true); putIn(IT_BEAM, a, yc, D - 24, b, yc + 18, D, FM_NAILS, true); }
    for (int j = 0; j < NZ - 1; j++) { float a = j ? j * CS + 12.0f : 24.0f, b = j < NZ - 2 ? (j + 1) * CS + 12.0f : D - 24;
        putIn(IT_BEAM, 0, yc, a, 24, yc + 18, b, FM_NAILS, true); putIn(IT_BEAM, W - 24, yc, a, W, yc + 18, b, FM_NAILS, true); }
    // the cella: limestone walls up to the roof, a door in front, a marble statue inside
    float cx0 = 144, cx1 = 384, cz0 = 96, cz1 = 792; Hole cd[1] = { { 240, 288, 0, yc + 18 - yb } };
    ringWall(IT_LIME, cx0, cx1, cz0, cz1, 24, yb, 16, 48, (yc + 18 - yb) / 16, cd, 1, 0, 0, 0, 0, 0, 0);
    putIn(IT_LIME, 240, yb, 360, 288, yb + 24, 408, FM_NAILS); putIn(IT_MARBLE, 248, yb + 24, 368, 280, yb + 120, 400, FM_NAILS);
    float yr = yc + 18; for (int k = 0; k < 10; k++) { float z0 = k * D / 10, z1 = (k + 1) * D / 10; putIn(IT_SLAB6, -12, yr, z0, W + 12, yr + 6, z1, FM_NAILS, true); }
    float yp = yr + 6; for (int e = 0; e < 2; e++) { float z0 = e ? D - 24 : 0;
        for (int l = 0; l < 6; l++) { float in = l * 44.0f; putIn(IT_MARBLE, in, yp + l * 16.0f, z0, W - in, yp + 16 + l * 16.0f, z0 + 24, FM_NAILS); } }
}

// 17. warehouse pallet racks loaded with block, sandbags and straw, on a slab
static void buildRacks(vec3 o) {
    g_org = o; const float BAY = 96, DEP = 42, AISLE = 108; const int NB = 6, NR = 4, NLV = 3;
    for (int i = 0; i < 4; i++) for (int j = 0; j < 3; j++) putIn(IT_SLAB, i * 168.0f - 24, 0, j * 200.0f - 24, i * 168.0f + 144, 4, j * 200.0f + 176, FM_NAILS, true);
    for (int r = 0; r < NR; r++) { float z0 = r * (DEP + AISLE);
        g_jointOverride = J_BOLT;
        for (int i = 0; i <= NB; i++) for (int s = 0; s < 2; s++) { float x = i * BAY, z = z0 + s * DEP; putIn(IT_HSS, x - 2, 4, z - 2, x + 2, 196, z + 2, FM_NAILS); }
        for (int i = 0; i <= NB; i++) for (int t = 0; t < 3; t++) { float x = i * BAY, y = 28 + t * 52.0f; putIn(IT_HSS, x - 2, y, z0 + 2, x + 2, y + 4, z0 + DEP - 2, FM_NAILS); }
        for (int i = 0; i < NB; i++) for (int lv = 0; lv < NLV; lv++) for (int s = 0; s < 2; s++) { float y = 48 + lv * 52.0f, z = z0 + s * DEP; putIn(IT_W8, i * BAY + 2, y, z - 2.625f, (i + 1) * BAY - 2, y + 8, z + 2.625f, FM_NAILS); }
        g_jointOverride = -1;
        for (int i = 0; i < NB; i++) for (int lv = 0; lv < NLV; lv++) for (int p = 0; p < 2; p++) { float x0 = i * BAY + 6 + p * 44.0f, y = 56 + lv * 52.0f; int kind = (i + lv + r + p) % 3;
            putIn(IT_PLY, x0, y, z0 - 1, x0 + 40, y + 0.75f, z0 + DEP + 1, FM_NONE); float yl = y + 0.75f;
            if (kind == 0) { for (int a = 0; a < 2; a++) for (int b = 0; b < 2; b++) for (int c = 0; c < 2; c++) putIn(IT_CMU, x0 + 4 + a * 16.0f, yl + c * 8.0f, z0 + 4 + b * 16.0f, x0 + 20 + a * 16.0f, yl + 8 + c * 8.0f, z0 + 12 + b * 16.0f, FM_NONE); }
            else if (kind == 1) { for (int c = 0; c < 3; c++) for (int b = 0; b < 2; b++) putIn(IT_SANDBAG, x0 + 2, yl + c * 5.0f, z0 + 4 + b * 16.0f, x0 + 38, yl + 5 + c * 5.0f, z0 + 18 + b * 16.0f, FM_NONE); }
            else putIn(IT_STRAW, x0 + 2, yl, z0 + 3, x0 + 38, yl + 14, z0 + 39, FM_NONE); } }
}

// 18. a strip mall: block walls with a concrete bond beam, aluminum and glass storefronts, steel roof, parking curbs
static void buildStripMall(vec3 o) {
    g_org = o; const float L = 1152, D = 480, T = 8, UW = 288; const int NC = 12; const float WH = NC * 16.0f;
    ringFooting(0, L, 0, D, T, 24);
    // back and side walls; the front is piers between the stores
    blockWall(IT_CMU, 0, 0, L, 0, T, 12, NC, 32, 16, 0, 0, false);
    Hole sd[1] = { { 300, 336, 12, 12 + 84 } };
    blockWall(IT_CMU, 2, T, D - T, 0, T, 12, NC, 32, 16, sd, 1, false); blockWall(IT_CMU, 2, T, D - T, L - T, L, 12, NC, 32, 16, 0, 0, false);
    for (int k = 0; k <= 4; k++) { float x = tmin(tmax(k * UW - 16, 0.0f), L - 32); blockWall(IT_CMU, 0, x, x + 32, D - T, D, 12, NC, 32, 16, 0, 0, false); }
    for (int k = 1; k < 4; k++) { float x = k * UW; putIn(IT_FOOTING, x - 12, 0, 16, x + 12, 12, D - 16, FM_NAILS, true); blockWall(IT_CMU, 2, T, D - T, x - 4, x + 4, 12, NC, 32, 16, 0, 0, false); }
    float yb = 12 + WH;
    putIn(IT_BEAM, 0, yb, 0, L, yb + 12.25f, T, FM_NAILS, true); putIn(IT_BEAM, 0, yb, T, T, yb + 12.25f, D - T, FM_NAILS, true); putIn(IT_BEAM, L - T, yb, T, L, yb + 12.25f, D - T, FM_NAILS, true);
    g_jointOverride = J_ANCHOR; putIn(IT_W12, 0, yb, D - 6.5f, L, yb + 12.25f, D, FM_NAILS); g_jointOverride = -1;
    // storefronts: mullions and glass between the piers, a door gap in each
    for (int k = 0; k < 4; k++) { float a = k * UW + (k ? 16.0f : 32.0f), b = (k + 1) * UW - (k < 3 ? 16.0f : 32.0f);
        int nm = 4; for (int m = 0; m <= nm; m++) { float u = a + (b - a) * m / nm; float u0 = tmin(tmax(u - 1, a), b - 2); putIn(IT_MULLION, u0, 12, D - 6, u0 + 2, yb - 0.5f, D - 2, FM_NAILS); }
        for (int m = 0; m < nm; m++) { if (m == 1) continue; float u0 = a + (b - a) * m / nm + 1, u1 = a + (b - a) * (m + 1) / nm - 1; if (m == 0) u0 += 1; if (m == nm - 1) u1 -= 1; putIn(IT_GLASS, u0, 12, D - 4.125f, u1, yb - 1.5f, D - 3.875f, FM_GLUE); }
        putIn(IT_MULLION, a, yb, D, b, yb + 30, D + 1, FM_NAILS); }
    // roof: W12 joists every 8', corrugated over them
    float yj = yb + 12.25f;
    g_jointOverride = J_ANCHOR; for (int k = 0; k < 12; k++) { float x = 48 + k * 96.0f; putIn(IT_W12, x - 3.25f, yj, -6, x + 3.25f, yj + 12.25f, D + 6, FM_NAILS); } g_jointOverride = -1;
    for (int k = 0; k < 11; k++) for (int r = 0; r < 2; r++) putIn(IT_CORR, 48 + k * 96.0f + 0.01f, yj + 12.25f, r ? 243.0f : -6.0f, 144 + k * 96.0f, yj + 13.0f, r ? D + 6 : 243.0f, FM_SCREWS);
    for (int r = 0; r < 2; r++) { putIn(IT_CORR, -6, yj + 12.25f, r ? 243.0f : -6.0f, 48, yj + 13.0f, r ? D + 6 : 243.0f, FM_SCREWS); putIn(IT_CORR, 1104.01f, yj + 12.25f, r ? 243.0f : -6.0f, L + 6, yj + 13.0f, r ? D + 6 : 243.0f, FM_SCREWS); }
    for (int k = 0; k < 8; k++) { float x = 40 + k * 140.0f; putIn(IT_JERSEY, x, 0, D + 240, x + 120, 16, D + 256, FM_NONE); }
}

// 19. a timber railroad trestle 24' up, with a flatcar of logs on it
static void buildTrestle(vec3 o) {
    g_org = o; const float BAY = 168, PH = 288; const int NB = 10; float pz[4] = { 0, 40, 80, 120 };
    for (int b = 0; b <= NB; b++) { float x = b * BAY;
        for (int p = 0; p < 4; p++) { putIn(IT_PIER, x - 12, 0, pz[p] - 8.25f, x + 12, 12, pz[p] + 15.75f, FM_NAILS, true); putIn(IT_OAK8, x - 3.75f, 12, pz[p], x + 3.75f, 12 + PH, pz[p] + 7.5f, FM_NAILS); }
        putIn(IT_OAK8, x - 3.75f, 12 + PH, -12, x + 3.75f, 19.5f + PH, 139.5f, FM_NAILS);
        for (int s = 0; s < 2; s++) { float xs = s ? x + 3.75f : x - 5.25f; putIn(IT_2X10, xs, 140, -4, xs + 1.5f, 149.25f, 131.5f, FM_NAILS); } }
    float ys = 19.5f + PH; float sz[2] = { 22, 78 };
    for (int b = 0; b < NB; b++) for (int r = 0; r < 2; r++) for (int k = 0; k < 3; k++) { float z = sz[r] + k * 5.125f; putIn(IT_GLULAM, b * BAY, ys, z, (b + 1) * BAY, ys + 12, z + 5.125f, FM_NAILS); }
    float yt = ys + 12; for (float x = -3; x < NB * BAY; x += 24) putIn(IT_6X6, x, yt, -6, x + 5.5f, yt + 5.5f, 133.5f, FM_NAILS);
    float yrl = yt + 5.5f; float rz[2] = { 29, 85 };
    for (int b = 0; b < NB; b++) for (int r = 0; r < 2; r++) putIn(IT_PLATE, b * BAY - 3, yrl, rz[r], (b + 1) * BAY - 3, yrl + 6, rz[r] + 3, FM_NAILS);
    // the flatcar: two steel trucks on the rails, a CLT deck, stakes and a load of pine logs
    float cx0 = 4 * BAY + 12, ytr = yrl + 6;
    for (int t = 0; t < 2; t++) { float x = cx0 + 60 + t * 300.0f; putIn(IT_PLATE, x, ytr, 24, x + 30, ytr + 6, 96, FM_NONE); }
    putIn(IT_CLT, cx0, ytr + 6, 0, cx0 + 420, ytr + 12.875f, 120, FM_SCREWS); float yd = ytr + 12.875f;
    for (int k = 0; k < 4; k++) for (int s = 0; s < 2; s++) { float x = cx0 + 20 + k * 120.0f; putIn(IT_4X4, x, yd, s ? 116.5f : 0.0f, x + 3.5f, yd + 36, s ? 120.0f : 3.5f, FM_NAILS); }
    for (int l = 0; l < 3; l++) for (int k = 0; k < 4 - l; k++) for (int e = 0; e < 2; e++) { float z = 40 + l * 5 + k * 10.0f, y = yd + l * 10.0f, x = cx0 + 12 + e * 200.0f; putIn(IT_LOG, x, y, z, x + 192, y + 10, z + 10, FM_NONE); }
}

// 21. a 32-story steel skyscraper: the high-rise frame carried all the way up on a 4' concrete mat, a glass curtain wall,
// a mechanical penthouse and a mast. About 460' to the tip.
static void buildSkyscraper(vec3 o) {
    g_org = o; const float B = 288; const int N = 3, NS = 32; const float H = 144;
    auto lo = [&](int i, float b, float e) { return i * b - (i == 0 ? e : 0); }; auto hi = [&](int i, int n, float b, float e) { return (i + 1) * b + (i == n - 1 ? e : 0); };
    // a 20' square cap under every column (each carries up to 7 MN), and a ground slab between them
    for (int i = 0; i <= N; i++) for (int j = 0; j <= N; j++) putIn(IT_PIER, i * B - 120, 0, j * B - 120, i * B + 120, 48, j * B + 120, FM_NAILS, true);
    for (int i = 0; i < N; i++) putIn(IT_FOOTING, i * B + 120.25f, 0, -120, (i + 1) * B - 120.25f, 48, N * B + 120, FM_NONE, true);
    for (int i = 0; i <= N; i++) for (int j = 0; j < N; j++) putIn(IT_FOOTING, i * B - 120, 0, j * B + 120.25f, i * B + 120, 48, (j + 1) * B - 120.25f, FM_NONE, true);
    float yb = 48;
    for (int s = 0; s < NS; s++) {
        float yt = yb + H + 24.1f, yg = yb + H;
        // the columns run up through the floor and splice column to column; the bottom ones are cast into their caps
        g_jointOverride = s == 0 ? J_WELD : J_MOMENT;
        // (the inner four carry three times the floor of the corner ones: built-up plate sections in the lower three quarters)
        for (int i = 0; i <= N; i++) for (int j = 0; j <= N; j++) putIn(s < 25 && i % N && j % N ? IT_BUILTUP : IT_W14, i * B - 7.25f, yb, j * B - 7, i * B + 7.25f, yt + 6, j * B + 7, FM_NAILS);
        g_jointOverride = J_MOMENT;
        for (int j = 0; j <= N; j++) for (int i = 0; i < N; i++) putIn(IT_W24, i * B + 7.25f, yg, j * B - 4.5f, (i + 1) * B - 7.25f, yt, j * B + 4.5f, FM_NAILS);
        for (int i = 0; i <= N; i++) for (int j = 0; j < N; j++) putIn(IT_W24, i * B - 4.5f, yg, j * B + 7, i * B + 4.5f, yt, (j + 1) * B - 7, FM_NAILS);
        for (int i = 0; i < N; i++) for (int k = 1; k < 3; k++) for (int j = 0; j < N; j++) { float x = i * B + k * B / 3; putIn(IT_W12, x - 3.25f, yt - 12.25f, j * B + 4.5f, x + 3.25f, yt, (j + 1) * B - 4.5f, FM_NAILS); }
        g_jointOverride = -1;
        float ys = yt;
        // a steel spandrel beam runs the full length of each face at the slab edge: the whole curtain wall of the floor above
        // stands on these, so it rides on one rigid edge per side instead of on a patchwork of slab pieces
        // (bolted to the columns only, x faces flush on the flanges and z faces on the edges; the slabs stop 1/8" short,
        // so the floors can sag without bending them)
        const float E0 = -13.75f, E1 = -7.25f, F0 = N * B + 7.25f, F1 = N * B + 13.75f, Z0 = -13.5f, Z1 = -7, G0 = N * B + 7, G1 = N * B + 13.5f;
        // the floor is poured around the columns: a narrow strip over each girder line between columns, three wide strips between
        for (int i = 0; i < N; i++) for (int j = 0; j <= N; j++) {
            float z0 = j == 0 ? Z1 + 0.125f : j * B - 7.125f, z1 = j == N ? G0 - 0.125f : j * B + 7.125f;
            putIn(IT_SLAB6, i * B + 7.375f, ys, z0, (i + 1) * B - 7.375f, ys + 6, z1, FM_NAILS, true);   // composite: shear studs welded through the deck into the steel
            if (j < N) for (int m = 0; m < 3; m++) { float a = m == 0 ? j * B + 7.25f : j * B + m * B / 3 + 0.125f, b = m == 2 ? (j + 1) * B - 7.25f : j * B + (m + 1) * B / 3 - 0.125f;
                putIn(IT_SLAB6, i == 0 ? E1 + 0.125f : i * B + 0.125f, ys, a, i == N - 1 ? F0 - 0.125f : (i + 1) * B - 0.125f, ys + 6, b, FM_NAILS, true); } }
        g_jointOverride = J_MOMENT;   // (after the slabs, so the spandrels bolt to the slab edges and the columns)
        for (int k = 0; k < N; k++) {   // one per bay, split at the column centerlines
            float za = k == 0 ? Z0 : k * B + 0.125f, zb = k == N - 1 ? G1 : (k + 1) * B - 0.125f, xa = k == 0 ? E1 : k * B + 0.125f, xb = k == N - 1 ? F0 : (k + 1) * B - 0.125f;
            putIn(IT_W12, E0, ys - 6.25f, za, E1, ys + 6, zb, FM_NAILS); putIn(IT_W12, F0, ys - 6.25f, za, F1, ys + 6, zb, FM_NAILS);
            putIn(IT_W12, xa, ys - 6.25f, Z0, xb, ys + 6, Z1, FM_NAILS); putIn(IT_W12, xa, ys - 6.25f, G0, xb, ys + 6, G1, FM_NAILS); }
        g_jointOverride = -1;
        float top = ys - 6.75f; const float W = B / 3;
        for (int f = 0; f < 4; f++) { bool alongX = f < 2; float pl = (f & 1) ? N * B + 7.5f : -11.5f;
            // a split mullion over each column line, so every bay's glass rides on its own spandrel
            auto mul = [&](float a, float b) { if (alongX) putIn(IT_MULLION, a, yb, pl, b, top, pl + 4, FM_NAILS); else putIn(IT_MULLION, pl, yb, a, pl + 4, top, b, FM_NAILS); };
            auto split = [&](int k) { return k > 0 && k < N * 3 && k % 3 == 0; };
            for (int k = 0; k <= N * 3; k++) { float u = k * W; if (split(k)) { mul(u - 2.125f, u - 0.125f); mul(u + 0.125f, u + 2.125f); } else mul(u - 1, u + 1); }
            for (int k = 0; k < N * 3; k++) { float u0 = k * W + (split(k) ? 2.125f : 1), u1 = (k + 1) * W - (split(k + 1) ? 2.125f : 1); if (s == 0 && f == 1 && (k == 4 || k == 3 || k == 5)) continue;   // the lobby doors
                float gp = pl + 1.875f, g0 = yb + 0.25f, g1 = top - 0.25f; if (alongX) putIn(IT_GLASS, u0, g0, gp, u1, g1, gp + 0.25f, FM_GLUE); else putIn(IT_GLASS, gp, g0, u0, gp + 0.25f, g1, u1, FM_GLUE); } }
        yb = ys + 6; }
    // the roof: antenna masts welded straight onto the four inner column tops, one of them 40' tall
    g_jointOverride = J_WELD;
    for (int k = 0; k < 4; k++) { float x = (1 + (k & 1)) * B, z = (1 + (k >> 1)) * B;
        if (k == 0) { putIn(IT_HSS6, x - 3, yb, z - 3, x + 3, yb + 240, z + 3, FM_NAILS); putIn(IT_HSS, x - 2, yb + 240, z - 2, x + 2, yb + 480, z + 2, FM_NAILS); }
        else putIn(IT_HSS, x - 2, yb, z - 2, x + 2, yb + 96 + 48 * k, z + 2, FM_NAILS); }
    g_jointOverride = -1;
}

// 20. a five-story concrete frame apartment block with brick infill and windows
static void buildApartments(vec3 o) {
    g_org = o; const float B = 240; const int NX = 3, NZ = 2, NS = 5; const float CH = 102, BD = 18;
    auto lo = [](int i, float b) { return i * b - (i == 0 ? 8.0f : 0.0f); }; auto hi = [](int i, int n, float b) { return (i + 1) * b + (i == n - 1 ? 8.0f : 0.0f); };
    for (int i = 0; i <= NX; i++) for (int j = 0; j <= NZ; j++) putIn(IT_PIER, i * B - 48, 0, j * B - 48, i * B + 48, 18, j * B + 48, FM_NAILS, true);
    for (int j = 0; j <= NZ; j += NZ) for (int i = 0; i < NX; i++) putIn(IT_FOOTING, i * B + 48, 0, j * B - 12, (i + 1) * B - 48, 18, j * B + 12, FM_NAILS, true);   // grade beams under the walls
    for (int i = 0; i <= NX; i += NX) for (int j = 0; j < NZ; j++) putIn(IT_FOOTING, i * B - 12, 0, j * B + 48, i * B + 12, 18, (j + 1) * B - 48, FM_NAILS, true);
    float yb = 18;
    for (int s = 0; s < NS; s++) {
        for (int i = 0; i <= NX; i++) for (int j = 0; j <= NZ; j++) putIn(IT_COLUMN, i * B - 8, yb, j * B - 8, i * B + 8, yb + CH, j * B + 8, FM_NAILS, true);
        for (int j = 0; j <= NZ; j++) for (int i = 0; i < NX; i++) putIn(IT_BEAM, lo(i, B), yb + CH, j * B - 8, hi(i, NX, B), yb + CH + BD, j * B + 8, FM_NAILS, true);
        for (int i = 0; i < NX; i++) for (int j = 0; j < NZ; j++) putIn(IT_SLAB6, lo(i, B), yb + CH + BD, lo(j, B), hi(i, NX, B), yb + CH + BD + 6, hi(j, NZ, B), FM_NAILS, true);
        // brick infill: on the long faces up to just under the beams, on the ends up to the slab
        for (int j = 0; j <= NZ; j += NZ) for (int i = 0; i < NX; i++) { float a = i * B + 8.25f, b = (i + 1) * B - 8.25f, m = (a + b) * 0.5f;
            Hole w[1] = { { m - 36, m + 36, yb + 30, yb + CH } }; if (s == 0 && j == NZ && i == 1) w[0] = { m - 24, m + 24, yb, yb + CH };
            blockWall(IT_BRICK, 0, a, b, j * B - 4, j * B + 4, yb, 6, 32, (CH - 0.25f) / 6, w, 1, false);
            if (!(s == 0 && j == NZ && i == 1)) paneIn(0, m - 36, m + 36, yb + 30, yb + CH - 0.25f, j * B - 0.125f); }
        for (int i = 0; i <= NX; i += NX) for (int j = 0; j < NZ; j++) { float a = j * B + 8.25f, b = (j + 1) * B - 8.25f, m = (a + b) * 0.5f;
            Hole w[1] = { { m - 30, m + 30, yb + 30, yb + CH + BD } };
            blockWall(IT_BRICK, 2, a, b, i * B - 4, i * B + 4, yb, 7, 32, (CH + BD - 0.25f) / 7, w, 1, false); paneIn(2, m - 30, m + 30, yb + 30, yb + CH + BD - 0.25f, i * B - 0.125f); }
        yb += CH + BD + 6; }
}

// tiles.h - what buildings are made of up close. A tile is 4 x 4 m of outside wall, 3 m deep, in voxels of 25 cm: u runs along the
// wall, v goes up, d goes in (0 is furthest out). Most walls stand at d = 4, so balconies and awnings have a meter to stick out.
// Roof tiles are the same thing lying down: d is the height above the roof.
#pragma once
#include "base.h"

enum Mat { AIR, WALL, TRIM, ACC, GLASS, FRAME, STEEL, DARK, LIGHT, SIGN, PLANT, WOOD, CLOTH, WALL2, GREY, REDL, WHITE, CONC, ROOF, CORE, PIPE, SOLAR, SAFETY, NEON, CARPET, PLASTER, CEIL, SCREEN, MARBLE, LDOOR, MATS };

enum TileId {
    T_PLAIN, T_CURTAIN, T_CURTAIN_B, T_FIN, T_FIN_B, T_PUNCH, T_PUNCH_B, T_SASH, T_SASH_B, T_AC, T_BALC, T_BALC_B, T_BALC_C, T_RIBBON, T_RIBBON_B, T_DECO, T_DECO_B, T_DECO_PIER,
    T_CAPSULE, T_CAPSULE_B, T_LOUVER, T_BANDL, T_SKYL, T_SKYL_B, T_SHOP, T_SHOP_DOOR, T_SHOP_B, T_SHOP_SHUT, T_DINER, T_LOBBY, T_LOBBY_DOOR, T_LOBBY_UP, T_GARAGE, T_GARAGE_IN,
    T_BRUT, T_BRUT_B, T_DOCK, T_DOCK_B, T_FAB, T_FAB_PIPE, T_FAB_DUCT, T_FAB_WIN, T_FAB_FAN, T_FAB_DOOR, T_CORNICE, T_CROWN, T_ESCAPE, T_PIER, T_PIERL, T_TRUSS, T_GARDEN, T_GARDEN_B, T_SOLARW,
    T_HEX, T_HEX_B, T_STOOP, T_OFFICE, T_OFFICE_B,
    R_BARE, R_AC, R_DUCT, R_SKYL, R_VENT, R_SOLAR, R_GREEN, R_HUT, R_FANS, R_PIPES, // box.glsl knows where the roofs begin: new walls go behind them
    T_LOFT, T_ARCH, T_BAY, T_SHUT, T_PANEL, T_PANEL_B, T_DIAG, T_DIAG_B, T_SLAT, T_GREENW, T_SCALLOP, T_LED, T_DARKG, T_HOUSE, T_HOUSE_DOOR, T_DATA, T_MALL, T_MALL_DOOR, T_ENTRY,
    T_BOARD, T_BROKEN, T_LAUNDRY, T_BARS, T_TIN, T_TIN_B, T_PILA, T_PILA_B, T_GRAND, T_BOUT, // the poor quarters and the rich ones
    I_DESK, I_DESKS, I_MEET, I_SOFA, I_BED, I_KITCHEN, I_DINE, I_SHELF, I_PLANT, I_RACK, I_MACH, I_CRATE, I_COUNTER, I_GOODS, I_TREES, I_BENCH, I_RECEP, I_PALLET, // what stands in rooms, lying down like the roofs. box.glsl knows T_ENTRY and I_DESK
    TILES
};
static_assert(R_BARE == 58 && T_ENTRY == 86 && I_DESK == 97 && MATS == 30, "box.glsl has these numbers too");
static const int FAR_TILES = I_DESK; // only these have pictures for far away
static const int TW = 16, TD = 12;
struct Tile { u8 c[TD][TW][TW]; };
static Tile g_tile[TILES];

struct TileMaker {
    Tile* t;
    void box(int u0, int u1, int v0, int v1, int d0, int d1, int m) {
        for (int d = tmax(0, d0); d < tmin(TD, d1); d++)
            for (int v = tmax(0, v0); v < tmin(TW, v1); v++)
                for (int u = tmax(0, u0); u < tmin(TW, u1); u++) t->c[d][v][u] = (u8)m;
    }
    void on(int id) { t = &g_tile[id]; memset(t, 0, sizeof *t); }
    void wall(int id, int m = WALL) { on(id); box(0, 16, 0, 16, 4, 12, m); }
    void win(int u0, int u1, int v0, int v1, int deep) { box(u0, u1, v0, v1, 0, deep, AIR); box(u0, u1, v0, v1, deep, 12, GLASS); }
    void rail(int v, int d, int m) { box(0, 16, v + 3, v + 4, d, d + 1, m); for (int u = 0; u < 16; u += 2) box(u, u + 1, v, v + 3, d, d + 1, m); }
    void bush(int u0, int u1, int v0, int v1, int d0, int d1, u32 s) {
        for (int d = d0; d < d1; d++) for (int v = v0; v < v1; v++) for (int u = u0; u < u1; u++)
            if (u >= 0 && u < 16 && v < 16 && hf(u + v * 16, d, s) < 1.05f - 0.75f * (v - v0) / (float)(v1 - v0)) t->c[d][v][u] = PLANT;
    }
    void all() {
        wall(T_PLAIN);
        // ---- glass towers
        for (int i = 0; i < 2; i++) {
            on(i ? T_CURTAIN_B : T_CURTAIN); box(0, 16, 0, 16, 5, 12, GLASS); box(0, 16, 0, 3, 4, 12, i ? ACC : TRIM); box(0, 1, 0, 16, 4, 12, FRAME); box(8, 9, 3, 16, 4, 5, FRAME);
            if (i) box(9, 16, 10, 11, 4, 5, FRAME); else box(0, 16, 3, 4, 3, 5, FRAME);
            on(i ? T_FIN_B : T_FIN); box(0, 16, 0, 16, 6, 12, GLASS); box(0, 16, 0, 2, 5, 12, TRIM); box(0, 1, 0, 16, 1, 12, STEEL); box(8, 9, 0, 16, i ? 1 : 4, 6, STEEL); if (i) box(4, 5, 0, 16, 3, 6, STEEL), box(12, 13, 0, 16, 3, 6, STEEL); else box(0, 16, 15, 16, 2, 6, STEEL);
        }
        // ---- masonry
        for (int i = 0; i < 2; i++) {
            wall(i ? T_PUNCH_B : T_PUNCH); win(3, 13, 5, 13, 6); box(8, 9, 5, 13, 5, 6, FRAME); box(2, 14, 4, 5, 2, 5, TRIM); box(2, 14, 13, 14, 3, 5, TRIM); if (i) { box(3, 8, 9, 13, 5, 6, WHITE); box(4, 12, 5, 7, 3, 4, FRAME); bush(4, 12, 5, 8, 2, 3, 3); }
            wall(i ? T_SASH_B : T_SASH); for (int k = 0; k < 2; k++) { int u = 2 + k * 7; win(u, u + 5, 4, 13, 6); box(u, u + 5, 8, 9, 5, 6, WHITE); box(u - 1, u + 6, 3, 4, 3, 5, TRIM); box(u - 1, u + 6, 13, 14, 3, 5, i ? TRIM : WALL2); if (i && k) box(u, u + 5, 9, 13, 5, 6, WHITE); } if (!i) box(0, 16, 15, 16, 3, 4, WALL2);
        }
        wall(T_AC); win(4, 12, 4, 13, 6); box(4, 12, 8, 9, 5, 6, WHITE); box(5, 11, 4, 8, 2, 6, GREY); box(6, 10, 5, 7, 2, 3, FRAME); box(3, 13, 3, 4, 3, 5, TRIM);
        // ---- flats with balconies
        for (int i = 0; i < 3; i++) {
            wall(i == 0 ? T_BALC : i == 1 ? T_BALC_B : T_BALC_C); box(1, 15, 1, 15, 0, 9, AIR); box(1, 15, 1, 13, 9, 12, GLASS); box(7, 8, 1, 13, 8, 10, FRAME); box(1, 15, 13, 15, 8, 12, WALL); box(0, 16, 0, 1, 0, 12, CONC); box(0, 1, 0, 16, 0, 4, i == 2 ? WALL : AIR);
            if (i == 1) box(0, 16, 1, 5, 0, 1, GLASS), box(0, 16, 5, 6, 0, 1, STEEL); else rail(1, 0, i ? WHITE : FRAME); box(6, 10, 14, 15, 5, 7, LIGHT);
            if (i == 0) box(2, 5, 1, 4, 5, 8, WOOD), box(11, 14, 1, 5, 6, 8, GREY); if (i == 1) box(11, 14, 1, 3, 3, 6, ACC), bush(11, 14, 3, 9, 3, 6, 7); if (i == 2) box(2, 12, 9, 10, 2, 3, STEEL), box(3, 6, 5, 9, 2, 3, WHITE), box(7, 10, 6, 9, 2, 3, ACC);
        }
        // ---- bands of windows
        for (int i = 0; i < 2; i++) { wall(i ? T_RIBBON_B : T_RIBBON, i ? TRIM : WALL); win(0, 16, 6, 13, 6); box(0, 1, 6, 13, 5, 6, FRAME); box(5, 6, 6, 13, 5, 6, FRAME); box(11, 12, 6, 13, 5, 6, FRAME); box(0, 16, 5, 6, 3, 5, i ? ACC : TRIM); if (i) box(0, 6, 9, 13, 6, 7, WHITE); else box(0, 16, 13, 14, 2, 5, WALL); }
        for (int i = 0; i < 2; i++) {
            wall(i ? T_OFFICE_B : T_OFFICE); win(1, 15, 4, 14, 7); box(5, 6, 4, 14, 6, 7, FRAME); box(10, 11, 4, 14, 6, 7, FRAME); box(0, 16, 0, 1, 2, 5, TRIM); box(0, 1, 0, 16, 2, 5, TRIM); if (i) box(1, 15, 10, 14, 6, 8, WHITE);
        }
        // ---- jazz age, and what it turned into
        for (int i = 0; i < 2; i++) {
            wall(i ? T_DECO_B : T_DECO); box(0, 3, 0, 16, 2, 5, WALL); box(13, 16, 0, 16, 2, 5, WALL); box(7, 9, 0, 16, 3, 5, TRIM); win(4, 7, 5, 15, 6); win(9, 12, 5, 15, 6);
            for (int u = 0; u < 5; u++) { int h = 1 + (i ? 4 - u : u); box(3 + u, 4 + u, 0, h, 3, 5, i ? TRIM : ACC); box(12 - u, 13 - u, 0, h, 3, 5, i ? TRIM : ACC); }
        }
        wall(T_DECO_PIER); box(1, 15, 0, 16, 2, 5, WALL); box(3, 13, 0, 16, 1, 5, WALL); box(6, 10, 0, 16, 0, 5, TRIM); box(7, 9, 2, 14, 0, 1, ACC);
        // ---- plugged-in rooms
        for (int i = 0; i < 2; i++) {
            wall(i ? T_CAPSULE_B : T_CAPSULE, FRAME); box(1, 15, 1, 15, 0, 5, i ? ACC : WHITE); for (int e = 0; e < 4; e++) box(e & 1 ? 14 : 1, e & 1 ? 15 : 2, e & 2 ? 14 : 1, e & 2 ? 15 : 2, 0, 5, AIR);
            for (int v = 3; v < 13; v++) for (int u = 3; u < 13; u++) { float r = (u - 7.5f) * (u - 7.5f) + (v - 7.5f) * (v - 7.5f); if (r < 17) box(u, u + 1, v, v + 1, 0, 2, AIR), box(u, u + 1, v, v + 1, 2, 12, GLASS); else if (r < 26) box(u, u + 1, v, v + 1, 0, 1, STEEL); } box(11, 14, 1, 2, 0, 1, GREY);
        }
        for (int i = 0; i < 2; i++) { // six-sided windows, two tiles make the pattern
            wall(i ? T_HEX_B : T_HEX); for (int v = 0; v < 16; v++) { int k = abs(v - 8), in = tmax(0, k - 3); box(1 + in, 15 - in, v, v + 1, 1, 12, k < 8 ? AIR : WALL); if (k < 8) box(1 + in, 15 - in, v, v + 1, i ? 8 : 6, 12, GLASS), box(1 + in, 2 + in, v, v + 1, 1, 8, TRIM), box(14 - in, 15 - in, v, v + 1, 1, 8, TRIM); } box(0, 16, 0, 1, 3, 12, WALL); if (i) box(5, 11, 1, 2, 2, 5, PLANT);
        }
        // ---- between the floors
        wall(T_LOUVER, DARK); for (int v = 0; v < 16; v += 2) box(0, 16, v, v + 1, 3, 6, STEEL); box(0, 1, 0, 16, 2, 6, FRAME); box(0, 16, 0, 1, 2, 12, TRIM); box(0, 16, 15, 16, 2, 12, TRIM);
        wall(T_BANDL, TRIM); box(0, 16, 6, 10, 3, 5, NEON); box(0, 16, 3, 5, 2, 5, TRIM); box(0, 16, 11, 13, 2, 5, TRIM);
        for (int i = 0; i < 2; i++) { // floors that are open to the wind
            on(i ? T_SKYL_B : T_SKYL); box(0, 16, 0, 1, 1, 12, CONC); box(0, 16, 14, 16, 2, 12, TRIM); box(0, 16, 1, 14, 11, 12, GLASS); box(0, 2, 1, 14, 4, 6, TRIM); rail(1, 2, STEEL); box(4, 12, 13, 14, 6, 9, LIGHT); if (i) box(5, 13, 1, 3, 4, 7, CONC), bush(5, 13, 3, 10, 4, 7, 11); else box(5, 11, 1, 2, 7, 9, WOOD), box(5, 11, 2, 3, 8, 9, WOOD);
        }
        // ---- the street
        for (int i = 0; i < 2; i++) {
            wall(i ? T_SHOP_B : T_SHOP); win(1, 15, 3, 11, 6); box(0, 16, 0, 3, 3, 5, WALL2); box(8, 9, 3, 11, 5, 6, FRAME); box(0, 16, 12, 16, 3, 5, i ? FRAME : TRIM);
            if (i) box(2, 14, 13, 15, 2, 3, SIGN); else { for (int d = 0; d < 4; d++) box(0, 16, 10 + d / 2, 11 + d / 2, d, d + 1, CLOTH); box(3, 13, 13, 15, 2, 3, SIGN); }
        }
        wall(T_SHOP_DOOR); box(1, 6, 1, 11, 0, 8, AIR); box(1, 6, 1, 10, 8, 12, WOOD); box(2, 5, 4, 9, 8, 9, GLASS); box(5, 6, 5, 6, 7, 8, STEEL); win(7, 15, 3, 11, 6); box(0, 16, 12, 16, 3, 5, TRIM); box(2, 5, 11, 12, 5, 7, LIGHT); box(8, 14, 13, 15, 2, 3, SIGN); box(1, 6, 0, 1, 3, 9, CONC);
        wall(T_SHOP_SHUT); box(1, 15, 1, 11, 4, 6, AIR); for (int v = 1; v < 11; v++) box(1, 15, v, v + 1, 6 - (v & 1), 12, GREY); box(1, 15, 11, 13, 3, 6, FRAME); for (int k = 0; k < 40; k++) { int u = 2 + (int)(hf(k, 1, 5) * 12), v = 2 + (int)(hf(k, 2, 5) * 7); if (k < 30) for (int d = 4; d < 7; d++) if (t->c[d][v][u] == GREY) { t->c[d][v][u] = k & 1 ? ACC : SAFETY; break; } }
        wall(T_DINER, STEEL); win(0, 16, 4, 10, 6); box(0, 16, 2, 3, 3, 5, REDL); box(0, 16, 11, 12, 2, 5, NEON); box(0, 16, 12, 14, 3, 5, WHITE); box(0, 1, 4, 10, 5, 6, STEEL); box(0, 16, 3, 4, 3, 5, STEEL);
        for (int i = 0; i < 2; i++) {
            on(i ? T_LOBBY_DOOR : T_LOBBY); box(0, 16, 0, 16, 7, 12, GLASS); box(0, 2, 0, 16, 2, 12, TRIM); box(0, 16, 15, 16, 4, 12, TRIM); box(9, 10, 0, 16, 6, 7, FRAME); box(0, 16, 0, 1, 4, 12, TRIM);
            if (i) { box(2, 16, 10, 12, 0, 7, STEEL); box(3, 15, 10, 11, 1, 6, LIGHT); box(3, 4, 1, 10, 6, 8, STEEL); box(14, 15, 1, 10, 6, 8, STEEL); box(8, 9, 4, 7, 5, 6, STEEL); box(10, 11, 4, 7, 5, 6, STEEL); }
        }
        on(T_LOBBY_UP); box(0, 16, 0, 16, 7, 12, GLASS); box(0, 2, 0, 16, 2, 12, TRIM); box(0, 16, 0, 1, 6, 12, FRAME); box(9, 10, 0, 16, 6, 7, FRAME);
        wall(T_STOOP); win(9, 14, 4, 13, 6); box(9, 14, 8, 9, 5, 6, WHITE); box(8, 15, 3, 4, 3, 5, TRIM); box(2, 7, 1, 12, 4, 6, AIR); box(2, 7, 1, 12, 6, 12, WOOD); box(1, 8, 12, 13, 1, 5, TRIM); box(2, 7, 1, 2, 0, 6, CONC); box(6, 7, 6, 7, 5, 6, SAFETY); box(4, 5, 13, 14, 3, 5, LIGHT);
        on(T_GARAGE); box(0, 16, 0, 2, 2, 12, CONC); box(0, 16, 2, 6, 3, 4, WALL); box(0, 2, 0, 16, 3, 7, CONC); box(0, 16, 14, 16, 3, 12, CONC); box(0, 16, 2, 14, 11, 12, DARK); box(6, 8, 13, 14, 8, 10, LIGHT); box(4, 11, 2, 6, 7, 11, ACC); box(5, 10, 6, 8, 8, 11, DARK);
        wall(T_GARAGE_IN, CONC); box(1, 15, 1, 12, 0, 11, AIR); box(1, 15, 1, 12, 11, 12, DARK); box(0, 16, 12, 14, 2, 5, SAFETY); box(1, 8, 5, 6, 5, 6, REDL); box(1, 2, 1, 6, 5, 6, SAFETY); box(6, 10, 11, 12, 8, 10, LIGHT);
        // ---- raw concrete
        for (int i = 0; i < 2; i++) { wall(i ? T_BRUT_B : T_BRUT); box(0, 16, 0, 3, 1, 5, WALL); box(0, 3, 0, 16, 1, 5, WALL); win(3, 16, 3, 16, 8); box(3, 16, 13, 16, i ? 1 : 3, 9, WALL2); box(9, 10, 3, 13, 7, 8, FRAME); if (i) box(3, 9, 3, 6, 4, 8, WALL); }
        // ---- works
        wall(T_FAB); for (int u = 0; u < 16; u += 4) box(u, u + 2, 0, 16, 3, 5, WALL); box(0, 16, 0, 1, 3, 5, TRIM);
        wall(T_FAB_PIPE); for (int u = 0; u < 16; u += 4) box(u, u + 2, 0, 16, 3, 5, WALL); box(3, 6, 0, 16, 0, 3, PIPE); box(9, 11, 0, 16, 1, 3, STEEL); box(12, 13, 0, 16, 2, 3, SAFETY); box(2, 7, 7, 8, 0, 4, FRAME); box(8, 14, 7, 8, 1, 4, FRAME);
        wall(T_FAB_DUCT); box(0, 16, 4, 11, 0, 4, STEEL); box(0, 1, 3, 12, 0, 4, GREY); box(8, 9, 3, 12, 0, 4, GREY); box(3, 5, 0, 4, 2, 4, FRAME);
        wall(T_FAB_WIN); win(0, 16, 7, 12, 6); for (int u = 0; u < 16; u += 4) box(u, u + 1, 7, 12, 5, 6, FRAME); box(0, 16, 6, 7, 3, 5, TRIM);
        wall(T_FAB_FAN); for (int v = 1; v < 15; v++) for (int u = 1; u < 15; u++) { float r = (u - 7.5f) * (u - 7.5f) + (v - 7.5f) * (v - 7.5f); if (r < 36) { box(u, u + 1, v, v + 1, 3, 7, AIR); box(u, u + 1, v, v + 1, 7, 12, DARK); if (abs(u - 7) < 1 || abs(v - 7) < 1 || r < 4) box(u, u + 1, v, v + 1, 5, 6, STEEL); } else if (r < 49) box(u, u + 1, v, v + 1, 2, 5, STEEL); }
        for (int i = 0; i < 2; i++) { // where trucks back in
            wall(i ? T_DOCK_B : T_DOCK); box(2, 14, 4, 15, 4, 7, AIR); for (int v = 4; v < 15; v++) box(2, 14, v, v + 1, v % 3 ? 7 : 6, 12, i ? GREY : WHITE); box(0, 2, 4, 15, 1, 5, DARK); box(14, 16, 4, 15, 1, 5, DARK); box(0, 16, 1, 4, 2, 5, CONC); box(1, 3, 2, 4, 1, 2, SAFETY); box(13, 15, 2, 4, 1, 2, SAFETY); if (i) box(2, 14, 4, 9, 6, 12, DARK); box(7, 9, 15, 16, 2, 4, LIGHT);
        }
        wall(T_FAB_DOOR); for (int u = 8; u < 16; u += 4) box(u, u + 2, 0, 16, 3, 5, WALL); box(2, 6, 1, 10, 4, 5, AIR); box(2, 6, 1, 10, 5, 12, ACC); box(5, 6, 5, 6, 4, 5, STEEL); box(3, 5, 11, 12, 3, 4, LIGHT); box(8, 12, 6, 9, 3, 4, SAFETY); box(1, 7, 0, 1, 1, 5, CONC);
        // ---- edges
        wall(T_CORNICE); box(0, 16, 12, 16, 0, 5, TRIM); box(0, 16, 10, 12, 2, 5, TRIM); for (int u = 0; u < 16; u += 4) box(u, u + 2, 8, 12, 1, 5, TRIM); win(4, 7, 1, 7, 6); win(9, 12, 1, 7, 6);
        on(T_CROWN); box(0, 16, 0, 16, 6, 12, NEON); for (int u = 0; u < 16; u += 4) box(u, u + 2, 0, 16, 2, 12, TRIM); box(0, 16, 0, 2, 2, 12, TRIM); box(0, 16, 14, 16, 1, 12, TRIM);
        wall(T_ESCAPE); win(3, 7, 4, 13, 6); win(9, 13, 4, 13, 6); box(1, 15, 2, 3, 0, 4, FRAME); box(1, 15, 5, 6, 0, 1, FRAME); for (int u = 1; u < 16; u += 3) box(u, u + 1, 3, 5, 0, 1, FRAME); for (int k = 0; k < 13; k++) box(1 + k, 3 + k, 3 + k, 4 + k, 1, 2, FRAME);
        wall(T_PIER); box(2, 14, 0, 16, 1, 5, WALL); box(6, 10, 0, 16, 0, 5, TRIM);
        wall(T_PIERL); box(1, 15, 0, 16, 1, 5, TRIM); box(7, 9, 0, 16, 0, 2, NEON);
        on(T_TRUSS); box(0, 16, 0, 16, 10, 12, DARK); box(0, 2, 0, 16, 3, 5, STEEL); box(0, 16, 0, 2, 3, 5, STEEL); for (int k = 0; k < 16; k++) box(k, k + 2, k, k + 1, 3, 5, STEEL), box(14 - k, 16 - k, k, k + 1, 4, 6, STEEL);
        for (int i = 0; i < 2; i++) { wall(i ? T_GARDEN_B : T_GARDEN); box(0, 16, 1, 15, 0, 9, AIR); box(0, 16, 1, 15, 9, 12, GLASS); box(0, 1, 1, 15, 8, 10, FRAME); box(0, 16, 0, 1, 0, 12, WALL); box(0, 16, 1, 4, 0, 1, WALL); box(0, 16, 1, 3, 1, 4, WOOD); bush(0, 16, 3, i ? 13 : 7, 1, 4, 20 + i); if (!i) for (int u = 0; u < 16; u++) if (hf(u, 3, 9) < 0.6f) { t->c[0][3][u] = PLANT; t->c[0][2][u] = PLANT; } }
        wall(T_SOLARW, FRAME); for (int v = 2; v < 15; v++) box(1, 15, v, v + 1, 1 + v / 4, 5, SOLAR); box(7, 8, 0, 16, 1, 5, STEEL); box(0, 16, 0, 1, 1, 5, STEEL);
        // ---- what the other parts of town are made of
        wall(T_LOFT); win(1, 15, 3, 15, 6); for (int k = 4; k < 15; k += 4) box(k, k + 1, 3, 15, 5, 6, FRAME), box(1, 15, k + 2, k + 3, 5, 6, FRAME); box(0, 16, 15, 16, 3, 5, TRIM); box(0, 16, 2, 3, 3, 5, TRIM);
        wall(T_ARCH); for (int v = 3; v < 14; v++) { int in = v > 9 ? (v - 9) * (v - 9) / 4 : 0; win(3 + in, 13 - in, v, v + 1, 6); box(2 + in, 3 + in, v, v + 1, 3, 5, TRIM); box(13 - in, 14 - in, v, v + 1, 3, 5, TRIM); } box(8, 9, 3, 13, 5, 6, FRAME); box(3, 13, 8, 9, 5, 6, FRAME); box(2, 14, 2, 3, 2, 5, TRIM); box(6, 10, 13, 15, 3, 5, TRIM);
        wall(T_BAY); box(2, 14, 1, 15, 1, 5, WALL); box(3, 13, 4, 13, 1, 12, GLASS); box(7, 9, 4, 13, 1, 3, WALL); box(3, 13, 8, 9, 1, 2, WHITE); box(2, 14, 14, 15, 0, 5, TRIM); box(2, 14, 1, 2, 0, 5, TRIM); box(2, 14, 0, 1, 2, 5, AIR);
        wall(T_SHUT); win(5, 11, 4, 13, 6); box(8, 9, 4, 13, 5, 6, WHITE); box(5, 11, 9, 10, 5, 6, WHITE); for (int v = 4; v < 13; v++) box(2, 5, v, v + 1, v & 1 ? 3 : 2, 4, ACC), box(11, 14, v, v + 1, v & 1 ? 3 : 2, 4, ACC); box(4, 12, 3, 4, 2, 5, TRIM); bush(5, 11, 4, 6, 2, 4, 31);
        for (int i = 0; i < 2; i++) { wall(i ? T_PANEL_B : T_PANEL, TRIM); int u = i ? 8 : 0; box(u, u + 7, 1, 16, 3, 5, i ? WALL : ACC); win(i ? 1 : 9, i ? 7 : 15, 3, 14, 6); box(i ? 1 : 9, i ? 7 : 15, 8, 9, 5, 6, FRAME); if (!i) box(1, 6, 9, 14, 2, 4, WALL2); }
        for (int i = 0; i < 2; i++) { on(i ? T_DIAG_B : T_DIAG); box(0, 16, 0, 16, 7, 12, GLASS); box(0, 16, 0, 2, 5, 12, TRIM); box(8, 9, 0, 16, 6, 7, FRAME); for (int v = 0; v < 16; v++) { int u = i ? 14 - v : v - 1; box(u, u + 3, v, v + 1, 2, 6, STEEL); } }
        on(T_SLAT); box(0, 16, 0, 16, 7, 12, GLASS); box(0, 16, 0, 1, 2, 12, TRIM); box(0, 16, 15, 16, 2, 12, TRIM); for (int u = 0; u < 16; u += 2) box(u, u + 1, 1, 15, 2 + (u / 2 & 1), 5, WOOD); box(5, 11, 4, 12, 0, 6, AIR);
        wall(T_GREENW); win(5, 11, 4, 13, 6); box(4, 12, 3, 4, 2, 5, TRIM); for (int v = 0; v < 16; v++) for (int u = 0; u < 16; u++) if (u < 4 || u > 11 || v < 3 || v > 13) box(u, u + 1, v, v + 1, 1 + (int)(hf(u, v, 41) * 3.5f), 5, PLANT);
        wall(T_SCALLOP); box(0, 16, 1, 15, 0, 9, AIR); box(0, 16, 1, 14, 9, 12, GLASS); box(5, 6, 1, 14, 8, 10, FRAME); box(0, 1, 1, 14, 8, 10, WHITE); for (int u = 0; u < 16; u++) { float q = (u - 7.5f) / 8; int d = (int)(6 - 6 * sqrtf(tmax(0.f, 1 - q * q))); box(u, u + 1, 0, 1, d, 12, WHITE); box(u, u + 1, 1, 4, d, d + 1, GLASS); box(u, u + 1, 4, 5, d, d + 1, WHITE); } box(10, 13, 1, 3, 4, 7, ACC);
        wall(T_LED, DARK); win(1, 15, 2, 14, 6); box(0, 16, 0, 1, 2, 5, NEON); box(4, 5, 1, 16, 3, 6, NEON); box(11, 12, 1, 16, 3, 6, NEON); box(0, 1, 0, 16, 3, 5, STEEL);
        on(T_DARKG); box(0, 16, 0, 16, 5, 12, GLASS); box(0, 16, 0, 3, 4, 12, DARK); box(0, 16, 9, 10, 4, 5, STEEL); box(0, 1, 0, 16, 4, 6, DARK); box(0, 16, 3, 4, 3, 5, STEEL);
        for (int i = 0; i < 2; i++) { wall(i ? T_HOUSE_DOOR : T_HOUSE); for (int v = 0; v < 16; v += 2) box(0, 16, v, v + 1, 4, 5, WALL2); if (i) { box(4, 11, 1, 13, 3, 5, WHITE); box(5, 10, 1, 12, 3, 6, AIR); box(5, 10, 1, 12, 6, 12, ACC); box(9, 10, 6, 7, 5, 6, SAFETY); box(3, 12, 0, 1, 0, 6, CONC); box(12, 13, 9, 11, 3, 4, LIGHT); } else { box(4, 12, 4, 13, 3, 5, WHITE); win(5, 11, 5, 12, 6); box(8, 9, 5, 12, 5, 6, WHITE); box(5, 11, 8, 9, 5, 6, WHITE); } }
        wall(T_DATA); for (int v = 2; v < 14; v += 2) box(2, 14, v, v + 1, 4, 6, DARK); box(0, 1, 0, 16, 2, 5, TRIM); box(14, 15, 3, 4, 3, 4, LIGHT); box(14, 15, 7, 8, 3, 4, NEON); box(14, 15, 11, 12, 3, 4, NEON); box(0, 16, 15, 16, 3, 5, TRIM);
        for (int i = 0; i < 2; i++) { on(i ? T_MALL_DOOR : T_MALL); box(0, 16, 0, 16, 7, 12, GLASS); box(0, 1, 0, 16, 3, 12, STEEL); box(0, 16, 11, 16, 3, 12, WALL); box(2, 14, 12, 15, 2, 3, SIGN); box(8, 9, 0, 11, 6, 7, FRAME); box(0, 16, 0, 1, 5, 12, TRIM); if (i) box(0, 16, 10, 11, 0, 7, TRIM), box(2, 14, 9, 10, 2, 5, LIGHT), box(6, 8, 4, 7, 5, 6, STEEL), box(9, 11, 4, 7, 5, 6, STEEL); }
        // ---- the way in, 2 m wide and open all the way through
        wall(T_ENTRY); box(2, 14, 0, 13, 3, 12, TRIM); box(4, 12, 1, 11, 0, 12, AIR); box(0, 16, 0, 1, 0, 12, CONC); box(1, 15, 12, 13, 0, 5, STEEL); box(5, 11, 11, 12, 4, 9, LIGHT); box(3, 4, 1, 11, 2, 3, LIGHT); box(12, 13, 1, 11, 2, 3, LIGHT);
        // ---- where nobody repairs anything
        wall(T_BOARD); win(3, 13, 4, 13, 6); box(3, 13, 4, 13, 6, 7, DARK); box(2, 14, 3, 4, 3, 5, TRIM); for (int k = 0; k < 4; k++) box(2 + (k & 1), 13 + (k & 1), 4 + k * 2 + k / 2, 6 + k * 2 + k / 2, 3, 5, WOOD); for (int k = 0; k < 9; k++) box(3 + k, 5 + k, 4 + k, 5 + k, 2, 4, WOOD);
        wall(T_BROKEN); for (int k = 0; k < 2; k++) { const int u = 2 + k * 7; win(u, u + 5, 4, 13, 6); box(u, u + 5, 8, 9, 5, 6, WHITE); box(u - 1, u + 6, 3, 4, 3, 5, TRIM); } box(2, 7, 9, 13, 5, 6, CLOTH); box(9, 14, 4, 8, 6, 12, DARK); box(9, 11, 6, 8, 6, 7, GLASS); box(12, 14, 4, 5, 6, 7, GLASS); box(10, 13, 9, 11, 2, 6, GREY); box(7, 8, 0, 3, 3, 4, PIPE);
        wall(T_LAUNDRY); for (int k = 0; k < 2; k++) { const int u = 2 + k * 7; win(u, u + 5, 5, 13, 6); box(u, u + 5, 9, 10, 5, 6, WHITE); box(u - 1, u + 6, 4, 5, 3, 5, TRIM); } box(0, 1, 6, 7, 0, 4, STEEL); box(15, 16, 6, 7, 0, 4, STEEL); box(0, 16, 6, 7, 0, 1, STEEL); box(2, 5, 2, 6, 0, 1, WHITE); box(6, 8, 3, 6, 0, 1, ACC); box(9, 12, 1, 6, 0, 1, CLOTH); box(13, 15, 3, 6, 0, 1, WHITE);
        wall(T_BARS); box(0, 16, 0, 3, 3, 5, WALL2); win(4, 12, 10, 14, 6); for (int u = 4; u < 12; u += 2) box(u, u + 1, 10, 14, 4, 5, FRAME); box(3, 13, 9, 10, 3, 5, TRIM); box(14, 15, 0, 16, 3, 4, PIPE);
        for (int i = 0; i < 2; i++) { // sheets of tin, whatever there was
            on(i ? T_TIN_B : T_TIN); box(0, 16, 0, 16, 5, 12, WALL); box(0, 6, 0, 16, 5, 6, ACC); box(6, 11, 9, 16, 5, 6, PIPE); box(11, 16, 0, 7, 5, 6, GREY); for (int u = 0; u < 16; u += 2) box(u, u + 1, 0, 16, 4, 5, u < 6 ? ACC : u < 11 ? WALL2 : GREY); box(0, 16, 15, 16, 3, 5, WOOD); box(0, 1, 0, 16, 3, 5, WOOD);
            if (i) { box(5, 11, 0, 11, 0, 7, AIR); box(5, 11, 0, 11, 7, 12, DARK); box(5, 11, 2, 11, 6, 7, CLOTH); box(4, 12, 11, 13, 3, 5, WOOD); } else { box(5, 12, 5, 11, 0, 7, AIR); box(5, 12, 5, 11, 7, 12, GLASS); box(4, 13, 4, 5, 3, 5, WOOD); box(4, 13, 11, 12, 1, 5, PIPE); box(8, 9, 5, 11, 6, 7, WOOD); }
        }
        // ---- where somebody polishes the handles
        for (int i = 0; i < 2; i++) {
            wall(i ? T_PILA_B : T_PILA); box(0, 2, 0, 16, 2, 5, TRIM); box(14, 16, 0, 16, 2, 5, TRIM); win(4, 12, 1, 13, 6); box(7, 9, 1, 13, 5, 6, WHITE); box(4, 12, 9, 10, 5, 6, WHITE); box(3, 13, 13, 14, 2, 5, TRIM); box(5, 11, 14, 15, 3, 5, TRIM); box(0, 16, 0, 1, 1, 5, TRIM);
            if (i) { for (int d = 0; d < 4; d++) box(3, 13, 11 + d / 2, 12 + d / 2, d + 1, d + 2, ACC); box(4, 12, 1, 3, 2, 4, TRIM); bush(4, 12, 3, 6, 2, 4, 51); } else { box(3, 13, 0, 1, 0, 5, TRIM); box(3, 13, 4, 5, 0, 1, FRAME); for (int u = 3; u < 13; u += 2) box(u, u + 1, 1, 4, 0, 1, FRAME); }
        }
        wall(T_GRAND, TRIM); for (int v = 3; v < 16; v += 4) box(0, 16, v, v + 1, 4, 5, AIR); for (int v = 1; v < 14; v++) { const int in = v > 9 ? (v - 9) * (v - 9) / 4 : 0; win(4 + in, 12 - in, v, v + 1, 6); } box(7, 9, 1, 13, 5, 6, FRAME); box(4, 12, 9, 10, 5, 6, FRAME); box(3, 13, 0, 1, 2, 5, MARBLE); box(1, 3, 8, 11, 2, 4, LIGHT); box(1, 3, 11, 12, 2, 5, FRAME); box(0, 16, 15, 16, 2, 5, TRIM);
        wall(T_BOUT, MARBLE); win(2, 14, 1, 11, 7); box(2, 14, 1, 11, 6, 7, AIR); box(2, 3, 1, 11, 5, 7, SAFETY); box(13, 14, 1, 11, 5, 7, SAFETY); box(2, 14, 10, 11, 5, 7, SAFETY); box(3, 13, 9, 10, 7, 8, LIGHT); box(0, 16, 12, 15, 3, 5, DARK); box(4, 12, 13, 14, 2, 3, SAFETY); box(0, 16, 15, 16, 2, 5, MARBLE); box(0, 2, 0, 1, 2, 5, DARK); box(14, 16, 0, 1, 2, 5, DARK);
        // ---- in the rooms. d is the height above the floor, and 0.75 m all around stay free to walk
        on(I_DESK); box(3, 13, 5, 9, 2, 3, WOOD); box(3, 4, 5, 9, 0, 2, STEEL); box(12, 13, 5, 9, 0, 2, STEEL); box(6, 10, 5, 6, 3, 6, DARK); box(6, 10, 6, 7, 4, 6, SCREEN); box(7, 9, 10, 12, 1, 2, DARK); box(7, 9, 12, 13, 1, 5, DARK); box(7, 8, 11, 12, 0, 1, STEEL); box(11, 13, 6, 8, 3, 4, WHITE);
        on(I_DESKS); box(3, 13, 5, 11, 2, 3, WHITE); box(3, 13, 7, 9, 0, 2, STEEL); box(3, 13, 8, 9, 3, 5, ACC); for (int k = 0; k < 2; k++) { const int u = 4 + k * 5; box(u, u + 3, 7, 8, 3, 5, DARK); box(u, u + 3, 6, 7, 4, 5, SCREEN); box(u, u + 3, 9, 10, 3, 5, DARK); box(u, u + 3, 10, 11, 4, 5, SCREEN); box(u, u + 2, 3, 5, 1, 2, DARK); box(u, u + 2, 3, 4, 2, 4, DARK); box(u, u + 2, 11, 13, 1, 2, DARK); box(u, u + 2, 12, 13, 2, 4, DARK); }
        on(I_MEET); box(4, 12, 5, 11, 2, 3, WOOD); box(7, 9, 7, 9, 0, 2, STEEL); for (int k = 0; k < 3; k++) { const int u = 4 + k * 3; box(u, u + 2, 3, 5, 0, 2, ACC); box(u, u + 2, 3, 4, 2, 4, ACC); box(u, u + 2, 11, 13, 0, 2, ACC); box(u, u + 2, 12, 13, 2, 4, ACC); } box(6, 8, 7, 8, 3, 4, WHITE);
        on(I_SOFA); box(3, 12, 10, 13, 0, 2, CLOTH); box(3, 12, 12, 13, 2, 4, CLOTH); box(3, 5, 6, 10, 0, 2, CLOTH); box(3, 4, 6, 13, 2, 4, CLOTH); box(7, 11, 6, 8, 1, 2, WOOD); box(8, 9, 6, 8, 0, 1, WOOD); box(12, 13, 12, 13, 0, 6, STEEL); box(11, 13, 11, 13, 6, 8, LIGHT);
        on(I_BED); box(4, 11, 4, 13, 0, 2, WOOD); box(4, 11, 4, 12, 2, 3, WHITE); box(4, 11, 4, 9, 2, 3, CLOTH); box(4, 11, 12, 13, 2, 5, WOOD); box(5, 7, 10, 12, 3, 4, WHITE); box(8, 10, 10, 12, 3, 4, WHITE); box(11, 13, 11, 13, 0, 2, WOOD); box(11, 13, 11, 13, 3, 5, LIGHT); box(12, 13, 12, 13, 2, 3, STEEL);
        on(I_KITCHEN); box(3, 13, 10, 13, 0, 3, WHITE); box(3, 13, 10, 13, 3, 4, WOOD); box(3, 6, 10, 13, 0, 8, STEEL); box(8, 10, 11, 12, 3, 4, DARK); box(7, 13, 12, 13, 6, 9, WHITE); box(5, 11, 4, 7, 3, 4, WOOD); box(6, 10, 5, 6, 0, 3, WHITE); box(5, 7, 3, 4, 0, 2, ACC); box(9, 11, 3, 4, 0, 2, ACC);
        on(I_DINE); box(5, 11, 5, 11, 2, 3, WOOD); box(7, 9, 7, 9, 0, 2, STEEL); for (int k = 0; k < 4; k++) { const int u = k == 0 ? 3 : k == 1 ? 11 : 7, w = k == 2 ? 3 : k == 3 ? 11 : 7; box(u, u + 2, w, w + 2, 0, 2, CLOTH); } box(6, 7, 6, 7, 3, 4, WHITE); box(9, 10, 9, 10, 3, 4, WHITE);
        on(I_SHELF); box(3, 13, 11, 13, 0, 9, WOOD); for (int v = 1; v < 9; v += 2) for (int u = 4; u < 12; u++) if (hf(u, v, 61) < .85f) box(u, u + 1, 11, 12, v, v + 1, hf(u, v, 62) < .35f ? ACC : hf(u, v, 62) < .6f ? CLOTH : hf(u, v, 62) < .8f ? WHITE : DARK); box(6, 10, 4, 8, 0, 2, CLOTH); box(6, 10, 4, 5, 2, 4, CLOTH);
        on(I_PLANT); box(6, 10, 6, 10, 0, 2, WHITE); bush(4, 12, 4, 12, 2, 7, 71); box(7, 9, 7, 9, 2, 5, WOOD);
        for (int d = 2; d < 8; d++) for (int v = 4; v < 12; v++) for (int u = 4; u < 12; u++) { const float r = (u - 7.5f) * (u - 7.5f) + (v - 7.5f) * (v - 7.5f); t->c[d][v][u] = (u8)(r < 14 - (d - 5) * (d - 5) * 1.6f && hf(u + v * 16, d, 72) < .8f ? PLANT : r < 2 && d < 5 ? WOOD : AIR); }
        on(I_RACK); for (int k = 0; k < 2; k++) { const int v = 3 + k * 6; box(3, 13, v, v + 4, 0, 9, DARK); for (int u = 4; u < 12; u += 2) for (int d = 1; d < 8; d++) { if (hf(u, d, 81 + k) < .55f) box(u, u + 1, v, v + 1, d, d + 1, hf(u, d, 83 + k) < .5f ? SCREEN : NEON); if (hf(u, d, 85 + k) < .55f) box(u, u + 1, v + 3, v + 4, d, d + 1, hf(u, d, 87 + k) < .5f ? SCREEN : NEON); } }
        on(I_MACH); box(3, 13, 4, 12, 0, 5, STEEL); box(3, 13, 4, 12, 1, 2, SAFETY); box(4, 8, 5, 11, 5, 8, ACC); box(9, 12, 6, 10, 5, 10, GREY); box(10, 11, 7, 9, 10, 12, PIPE); box(5, 7, 3, 4, 2, 4, SCREEN); box(8, 9, 3, 4, 3, 4, REDL); box(5, 7, 7, 9, 8, 12, PIPE);
        on(I_CRATE); box(3, 8, 4, 9, 0, 5, WOOD); box(8, 13, 5, 10, 0, 4, WOOD); box(4, 8, 5, 9, 5, 9, WOOD); box(3, 8, 6, 7, 0, 5, STEEL); box(8, 13, 7, 8, 0, 4, STEEL); box(9, 12, 10, 13, 0, 3, SAFETY);
        on(I_COUNTER); box(3, 13, 9, 11, 0, 4, WOOD); box(3, 13, 8, 11, 4, 5, MARBLE); box(3, 13, 12, 13, 0, 8, DARK); for (int u = 4; u < 12; u += 2) box(u, u + 1, 12, 13, 5, 7, u & 2 ? ACC : LIGHT), box(u, u + 1, 5, 6, 0, 3, STEEL), box(u, u + 1, 5, 6, 2, 3, CLOTH); box(4, 6, 9, 10, 5, 6, STEEL);
        on(I_GOODS); for (int k = 0; k < 2; k++) { const int v = 4 + k * 5; box(3, 13, v, v + 3, 0, 1, GREY); box(3, 13, v + 1, v + 2, 0, 7, GREY); for (int d = 1; d < 7; d += 2) for (int u = 3; u < 13; u++) for (int s = 0; s < 2; s++) { const float q = hf(u / 2 + s * 8, d + k * 16, 91); if (q < .88f) box(u, u + 1, v + s * 2, v + 1 + s * 2, d, d + 1, q < .25f ? ACC : q < .5f ? CLOTH : q < .66f ? WHITE : q < .8f ? SAFETY : REDL); } }
        for (int d = 1; d < 7; d++) for (int v = 0; v < 16; v++) for (int u = 0; u < 16; u++) if (t->c[d][v][u] == REDL) t->c[d][v][u] = PIPE;
        on(I_TREES); box(4, 12, 4, 12, 0, 2, CONC); box(5, 11, 5, 11, 1, 2, PLANT); box(7, 9, 7, 9, 2, 7, WOOD); for (int d = 5; d < 12; d++) for (int v = 3; v < 13; v++) for (int u = 3; u < 13; u++) { const float r = (u - 7.5f) * (u - 7.5f) + (v - 7.5f) * (v - 7.5f); if (r < 27 - (d - 8) * (d - 8) * 2.2f && hf(u + v * 16, d, 73) < .82f) t->c[d][v][u] = PLANT; }
        on(I_BENCH); box(3, 13, 6, 8, 1, 2, WOOD); box(4, 5, 6, 8, 0, 1, STEEL); box(11, 12, 6, 8, 0, 1, STEEL); box(3, 13, 8, 9, 2, 4, WOOD); box(3, 5, 11, 13, 0, 2, CONC); box(3, 5, 11, 13, 2, 5, PLANT);
        on(I_RECEP); box(3, 13, 6, 8, 0, 4, WOOD); box(3, 13, 5, 8, 4, 5, MARBLE); box(3, 5, 8, 11, 0, 4, WOOD); box(8, 11, 8, 9, 4, 6, DARK); box(8, 11, 9, 10, 4, 6, SCREEN); box(5, 11, 5, 6, 2, 3, LIGHT);
        on(I_PALLET); box(3, 11, 4, 12, 0, 1, WOOD); box(4, 10, 5, 11, 1, 4, GREY); box(4, 8, 5, 9, 4, 6, WHITE); box(12, 13, 4, 5, 0, 10, SAFETY); box(12, 13, 11, 12, 0, 10, SAFETY); box(12, 13, 4, 12, 9, 10, SAFETY);
        // ---- roofs: here v is the other way across, and d the height
        on(R_BARE);
        on(R_AC); box(3, 13, 3, 12, 1, 2, FRAME); box(3, 13, 3, 12, 2, 7, GREY); box(5, 11, 5, 10, 7, 8, DARK); box(7, 9, 5, 10, 8, 9, STEEL); box(3, 4, 4, 11, 3, 6, FRAME);
        on(R_DUCT); box(0, 16, 6, 10, 2, 5, STEEL); box(4, 5, 5, 11, 1, 6, GREY); box(12, 13, 5, 11, 1, 6, GREY);
        on(R_SKYL); box(2, 14, 2, 14, 1, 3, WHITE); box(3, 13, 3, 13, 3, 4, LIGHT); box(8, 9, 2, 14, 3, 5, WHITE);
        on(R_VENT); box(3, 5, 3, 5, 1, 6, STEEL); box(2, 6, 2, 6, 6, 8, STEEL); box(10, 12, 9, 11, 1, 9, PIPE); box(9, 13, 8, 12, 9, 10, STEEL);
        on(R_SOLAR); for (int k = 0; k < 2; k++) for (int j = 0; j < 6; j++) box(1, 15, 1 + k * 8 + j, 2 + k * 8 + j, 1 + j / 2, 2 + j / 2, SOLAR);
        on(R_GREEN); box(1, 15, 1, 15, 1, 3, CONC); for (int u = 2; u < 14; u++) for (int v = 2; v < 14; v++) box(u, u + 1, v, v + 1, 3, 4 + (int)(hf(u, v, 8) * hf(u / 3, v / 3, 9) * 8), PLANT);
        on(R_HUT); box(2, 14, 2, 14, 1, 11, WALL); box(1, 15, 1, 15, 11, 12, TRIM); box(6, 10, 1, 3, 1, 9, WOOD);
        on(R_FANS); for (int k = 0; k < 2; k++) { box(1 + k * 8, 7 + k * 8, 4, 12, 1, 6, GREY); box(2 + k * 8, 6 + k * 8, 5, 11, 6, 7, DARK); box(3 + k * 8, 5 + k * 8, 5, 11, 7, 8, STEEL); }
        on(R_PIPES); box(0, 16, 3, 5, 2, 4, PIPE); box(0, 16, 7, 8, 2, 3, SAFETY); box(0, 16, 10, 13, 1, 4, STEEL); box(6, 7, 2, 14, 1, 5, FRAME);
    }
};

// ---- the same tiles, seen from further away. For every tile, nine directions and every voxel of its front: what one would look at.
static const int DIRS = 9;
static const float DIR_T[3] = { -1.6f, 0, 1.6f }; // sideways and up, per step inwards
static vec3 matColor(int m) { // of what has the same color everywhere. Also in common.glsl
    static const float C[MATS][3] = { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { .085f, .09f, .10f }, { .50f, .52f, .54f }, { .03f, .03f, .035f }, { 1, .86f, .62f }, { 1, 1, 1 }, { .13f, .27f, .07f }, { .30f, .17f, .08f }, { .5f, .5f, .5f }, { 0, 0, 0 }, { .38f, .39f, .39f }, { 1, .08f, .04f }, { .74f, .73f, .70f }, { .40f, .39f, .37f }, { .27f, .26f, .25f }, { .2f, .2f, .2f }, { .46f, .19f, .08f }, { .02f, .035f, .09f }, { .80f, .52f, .04f }, { 1, 1, 1 }, { .2f, .2f, .24f }, { .62f, .6f, .56f }, { .7f, .7f, .68f }, { .3f, .6f, 1 }, { .62f, .58f, .52f }, { .5f, .44f, .34f } };
    return V(C[m][0], C[m][1], C[m][2]);
}
struct Baked { std::vector<u8> a, b, c; int layers; }; // a: how much is wall, trim, accent, glass. b: other colors, and how much of it shines. c: which way it faces, and how open it is
static Baked bakeTiles() {
    TileMaker().all();
    Baked o;
    o.layers = FAR_TILES * DIRS;
    o.a.resize((size_t)o.layers * 256 * 4);
    o.b = o.c = o.a;
    spread(FAR_TILES, [&](int id) {
        const Tile& t = g_tile[id];
        auto at = [&](int u, int v, int d) { return d < 0 ? 0 : d >= TD ? (id == T_ENTRY ? (int)LIGHT : (int)CORE) : (int)t.c[d][v & 15][u & 15]; };
        for (int dir = 0; dir < DIRS; dir++)
            for (int v = 0; v < 16; v++)
                for (int u = 0; u < 16; u++) {
                    float A[4] = {}, B[4] = {}, C[4] = {};
                    for (int s = 0; s < 4; s++) {
                        float du = DIR_T[dir % 3], dv = DIR_T[dir / 3], x = u + .25f + .5f * (s & 1) - du * 4, y = v + .25f + .5f * (s >> 1) - dv * 4, z = 0;
                        int c[3] = { ifloor(x), ifloor(y), 0 }, m = at(c[0], c[1], 0), ax = 2;
                        for (int i = 0; i < 90 && !m; i++) {
                            float tx = du > 0 ? (c[0] + 1 - x) / du : du < 0 ? (c[0] - x) / du : 1e9f, ty = dv > 0 ? (c[1] + 1 - y) / dv : dv < 0 ? (c[1] - y) / dv : 1e9f, tz = c[2] + 1 - z;
                            if (tx < ty && tx < tz) ax = 0, c[0] += du > 0 ? 1 : -1; else if (ty < tz) ax = 1, c[1] += dv > 0 ? 1 : -1; else ax = 2, c[2]++;
                            m = at(c[0], c[1], c[2]);
                        }
                        float nx = ax == 0 ? (du > 0 ? -1.f : 1.f) : 0, ny = ax == 1 ? (dv > 0 ? -1.f : 1.f) : 0;
                        int shut = 0, f[3] = { c[0] + (int)nx, c[1] + (int)ny, c[2] - (ax == 2) };
                        for (int k = 0; k < 9; k++) { int p = k % 3 - 1, q = k / 3 - 1; shut += at(f[0] + (ax == 0 ? 0 : p), f[1] + (ax == 1 ? 0 : ax == 0 ? p : q), f[2] + (ax == 2 ? 0 : q)) != 0; }
                        if (m == WALL || m == CORE) A[0] += 1; else if (m == WALL2) A[0] += .72f; else if (m == TRIM) A[1] += 1; else if (m == ACC || m == CLOTH) A[2] += 1; else if (m == GLASS) A[3] += 1;
                        else { vec3 k = matColor(m); if (m == SIGN || m == NEON) k = V(0, 0, 0), A[2] += .15f; B[0] += k.x; B[1] += k.y; B[2] += k.z; if (m == LIGHT || m == SIGN || m == REDL || m == NEON) B[3] += 1; }
                        C[0] += nx; C[1] += ny; C[2] += 1 - shut / 9.0f * .75f; C[3] += clampf(c[2] / 12.0f, 0, 1);
                    }
                    size_t i = ((size_t)(id * DIRS + dir) * 256 + v * 16 + u) * 4;
                    for (int k = 0; k < 4; k++) {
                        o.a[i + k] = (u8)(clampf(A[k] / 4, 0, 1) * 255 + .5f);
                        o.b[i + k] = (u8)(clampf(k < 3 ? sqrtf(B[k] / 4) : B[k] / 4, 0, 1) * 255 + .5f);
                        o.c[i + k] = (u8)(clampf(k < 2 ? C[k] / 8 + .5f : C[k] / 4, 0, 1) * 255 + .5f);
                    }
                }
    });
    return o;
}

#pragma once
// The fourth lot of packs: Bit Tiles (Marceles, CC BY 4.0), Meus Tiles (a cave), Unity Black White and the GB Adventure
// Environment demo (both gray). Four more sheets after AGEGB, and with them the scenes that use the parts of all the
// other sheets that no room had used before.
static const std::string BITS = "assets\\GBStudioBasicTiles\\GBStudioBasicTiles\\", MEUSD = "assets\\Meus_Tiles\\", BW = "assets\\Unity_Black_White\\Unity_Black_White\\", ENVD = "assets\\GB_Adventure_Environment_-_Demo\\GB Adventure Environment - Demo\\";
static const int SCENE_MAP = 104;
static Img g_cavern; static std::map<Key, int> g_cavePool; static u16 g_tint[4];   // the cave's map; the gray sheets in blue, gold, red and moss

static bool fourSheets() {
    Img bit, tt, trab, bw[5], env; struct { const std::string p; Img* m; } L[] = { { BITS + "BasicTileset_organized.png", &bit }, { MEUSD + "TileTeste 5.png", &tt }, { MEUSD + "untitled3.png", &g_cavern }, { MEUSD + "Tiles Trabalho Completo 2.png", &trab }, { ENVD + "tiles.png", &env },
        { BW + "enviroment_tileset_1.png", &bw[0] }, { BW + "enviroment_tileset_2.png", &bw[1] }, { BW + "enviroment_tileset_3.png", &bw[2] }, { BW + "enviroment_tileset_4.png", &bw[3] }, { BW + "enviroment_tileset_5.png", &bw[4] } };
    for (auto& e : L) if (!loadPNG(e.p, *e.m)) { printf("packs: %s is missing, so the test scenes are left out\n", e.p.c_str()); return false; }
    std::set<u32> gc; addColors(g_sheet[SH_GREEN], gc); for (Img* m : { &bit, &tt, &g_cavern, &trab }) recolor(*m, gc);
    g_sheet[SH_BASIC].blit(bit, 0, 0, bit.w, bit.h, 0, 0); g_sheet[SH_SHADE].blit(env, 0, 0, env.w, env.h, 0, 0); static const int AT[5][2] = { { 0, 0 }, { 64, 0 }, { 176, 0 }, { 0, 64 }, { 120, 64 } }; for (int i = 0; i < 5; i++) g_sheet[SH_MONO].blit(bw[i], 0, 0, bw[i].w, bw[i].h, AT[i][0], AT[i][1]);
    // MEUS: the trees without their backdrop, the cave pieces, then what only the cave's map has
    Img& M = g_sheet[SH_MEUS]; u32 bg = trab.at(0, 0); { std::vector<u8> out((size_t)trab.w * trab.h); std::vector<int> q{ 195 * trab.w + 238 }; for (int x = 0; x < trab.w; x++) { q.push_back(x); q.push_back((trab.h - 1) * trab.w + x); } for (int y = 0; y < trab.h; y++) { q.push_back(y * trab.w); q.push_back(y * trab.w + trab.w - 1); } while (!q.empty()) { int k = q.back(); q.pop_back(); if (out[k] || trab.px[k] != bg) continue; out[k] = 1; int x = k % trab.w, y = k / trab.w; if (x) q.push_back(k - 1); if (x + 1 < trab.w) q.push_back(k + 1); if (y) q.push_back(k - trab.w); if (y + 1 < trab.h) q.push_back(k + trab.w); } for (size_t k = 0; k < out.size(); k++) if (out[k]) trab.px[k] = CLEAR; }
    M.blit(trab, 0, 80, 400, 120, 0, 0); M.blit(tt, 0, 0, tt.w, tt.h, 0, 120); for (int y = 120; y < 184; y += 8) for (int x = 0; x < 120; x += 8) g_cavePool.emplace(keyOf(M, x, y), tileId(SH_MEUS, x, y));
    std::vector<std::pair<int, int>> spare; for (int y = 120; y < 192; y += 8) for (int x = y < 184 ? 120 : 0; x < 400; x += 8) spare.push_back({ x, y }); size_t n = 0;
    for (int y = 0; y + 8 <= g_cavern.h; y += 8) for (int x = 0; x + 8 <= g_cavern.w; x += 8) { Key k = keyOf(g_cavern, x, y); if (g_cavePool.count(k)) continue; if (n >= spare.size()) { printf("packs: MEUS is full\n"); y = 9999; break; } for (int i = 0; i < 64; i++) M.set(spare[n].first + i % 8, spare[n].second + i / 8, k[i]); g_cavePool[k] = tileId(SH_MEUS, spare[n].first, spare[n].second); n++; }
    printf("packs: the cave's map adds %d cells to MEUS\n", (int)n);
    static const char* N[4] = { "BASIC", "MEUS", "MONO", "SHADE" }; int first[4]; for (int i = 0; i < 4; i++) { first[i] = (int)P.pals.size(); bakeSheet(SH_BASIC + i, N[i]); printf("packs: %s uses %d palettes\n", N[i], (int)P.pals.size() - first[i]); }
    // tints for the gray sheets: the same order from light to dark as their own palettes
    static const struct { const char* n; u32 c[4]; } T[4] = { { "TINT BLUE", { 0xD8F0F8, 0x101838, 0x305088, 0x70A8D0 } }, { "TINT GOLD", { 0xF8E8B0, 0x281808, 0x784818, 0xC89040 } }, { "TINT RED", { 0xF8D0B8, 0x200810, 0x781828, 0xC85048 } }, { "TINT MOSS", { 0xE0F0B0, 0x101C10, 0x385828, 0x80A848 } } };
    for (int i = 0; i < 4; i++) { Pal p; p.name = T[i].n; memcpy(p.c, T[i].c, sizeof p.c); g_tint[i] = (u16)P.pals.size(); P.pals.push_back(p); }
    for (int s = SH_BASIC; s <= SH_SHADE; s++) for (int y = 0; y < SHEETS[s].rows * 8; y += 8) for (int x = 0; x < SHEETS[s].cols * 8; x += 8) {
        int lo = 0, dk = 0, n2 = 0; for (int i = 0; i < 64; i++) { u32 c = g_sheet[s].at(x + i % 8, y + i / 8); if (c == CLEAR) continue; n2++; int l = lum(c); lo += l > 1200; dk += l < 420; }
        P.tiles[tileId(s, x, y)].col = (u8)(!n2 ? C_OPEN : s == SH_MEUS ? (dk > 40 ? C_OPEN : C_SOLID) : lo > n2 * 3 / 4 && dk < 12 ? C_OPEN : C_SOLID); }
    rect(SH_MEUS, 0, 120, 64, 24, C_WATER); rect(SH_MEUS, 88, 144, 16, 16, C_SOLID); rect(SH_SHADE, 64, 64, 16, 16, C_PIT); return true;
}
#include "scenes.h"

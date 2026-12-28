// sprites.h - the enemies, your guns and the items are pictures: unpacked from the exe at startup into one buffer the shaders read (bill.frag, ui.frag).
#pragma once
#include "render.h"
#include "guncodec.h"
#include "soldier.inc"
#include "masked.inc"
#include "orange.inc"
#include "white.inc"
#include "guns.inc"
#include "icons.inc"

static const int GUNS_N = sizeof GUN_SPR / sizeof *GUN_SPR;
static std::vector<u32> g_spr; static u32 g_gunAt[GUNS_N];   // fourteen palettes, the soldier, the guns, the items, the masked man, the two hazmat suits. g_gunAt: where each gun's pixels start, from the first gun's
static const u8* resource(int id, size_t* n) { HRSRC r = FindResourceA(0, MAKEINTRESOURCEA(id), (LPCSTR)RT_RCDATA); if (!r) fatal("resource %d is missing from the exe", id); *n = SizeofResource(0, r); return (const u8*)LockResource(LoadResource(0, r)); }
static void loadSprites() {
    static_assert(GUNS_N == 9, "the shaders count on nine guns"); static_assert(MSK_PX == 192 && SOL_PX == 128, "bill.frag counts on these sizes"); const int PALS = 3584; const size_t sol = (size_t)SOL_POSES * SOL_VIEWS * SOL_PX * SOL_PX, msk = (size_t)MSK_POSES * MSK_VIEWS * MSK_PX * MSK_PX, icons = (size_t)ICON_W * ICON_H; size_t guns = 0; for (int g = 0; g < GUNS_N; g++) { g_gunAt[g] = (u32)guns; guns += GUN_SPR[g].pixels; }
    const size_t atIcons = sol + guns, atMsk = atIcons + icons, atOrange = atMsk + msk, atWhite = atOrange + sol; g_spr.assign(PALS + (atWhite + sol + 3) / 4, 0); u8* px = (u8*)&g_spr[PALS]; const ULONGLONG t0 = GetTickCount64();
    auto pal = [](int at, const unsigned char (*c)[3], int lr = -1, int lg = 0, int lb = 0) { for (int i = 1; i < 256; i++) g_spr[at + i] = c[i][0] | c[i][1] << 8 | c[i][2] << 16 | (c[i][0] == lr && c[i][1] == lg && c[i][2] == lb ? 0xfe000000u : 0xff000000u); };   // the last three: the color of the lamps in his mask (RED in tools/sprites.py)
    pal(0, SOL_PAL, 255, 26, 15); for (int g = 0; g < GUNS_N; g++) pal((g + 1) * 256, GUN_PAL[g]); pal(2816, MSK_PAL); pal(3072, ORANGE_PAL, 255, 204, 20); pal(3328, WHITE_PAL, 184, 46, 255);
    for (size_t i = 0; i < sizeof ICON_PAL / 4; i++) g_spr[2560 + i] = ICON_PAL[i] | 0xff000000u; g_spr[0] = (u32)sol; g_spr[256] = (u32)atIcons; g_spr[512] = (u32)atMsk; g_spr[768] = (u32)atOrange; g_spr[1024] = (u32)atWhite;
    size_t n; const u8* d = resource(102, &n); if (n != icons) fatal("the items' pictures are broken"); memcpy(px + atIcons, d, n); struct Sheet { int id; size_t at; int views, px, poses; const unsigned char (*pal)[3]; const char* who; };
    const Sheet SH[4] = { { 100, 0, SOL_VIEWS, SOL_PX, SOL_POSES, SOL_PAL, "soldier" }, { 103, atMsk, MSK_VIEWS, MSK_PX, MSK_POSES, MSK_PAL, "masked man" }, { 104, atOrange, SOL_VIEWS, SOL_PX, SOL_POSES, ORANGE_PAL, "orange suit" }, { 105, atWhite, SOL_VIEWS, SOL_PX, SOL_POSES, WHITE_PAL, "white suit" } };   // the suits are laid out exactly like the soldier
    std::vector<std::thread> T; bool good[4] = {}; for (int i = 0; i < 4; i++) { size_t m; const u8* from = resource(SH[i].id, &m); T.emplace_back([=, &SH, &good] { const Sheet& s = SH[i]; good[i] = sprUnpack(from, m, px + s.at, s.views, s.px, s.poses, s.pal); }); }   // everything at once
    d = resource(101, &n);
    for (int g = 0; g < GUNS_N; g++) T.emplace_back([=] { const GunSprite& s = GUN_SPR[g]; GunClip c[3]; for (int k = 0; k < 3; k++) c[k] = { s.clip[k].frames, s.clip[k].w, s.clip[k].h }; SprReader in(d + s.at, s.size); gunCode(px + sol + g_gunAt[g], c, 3, GUN_PAL[g], [&](int p, int) { return in.bit(p); }); });
    for (auto& t : T) t.join(); for (int i = 0; i < 4; i++) if (!good[i]) fatal("the %s's pictures are broken", SH[i].who); LOG("sprites: %u of each soldier, %u of the masked man, %.1f MB unpacked in %d ms", (u32)(SOL_POSES * SOL_VIEWS), (u32)(MSK_POSES * MSK_VIEWS), (atWhite + sol) / 1048576.0, (int)(GetTickCount64() - t0));
}

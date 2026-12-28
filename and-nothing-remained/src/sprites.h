// sprites.h - the enemies, your guns and the items are pictures: unpacked from the exe at startup into one buffer the shaders read (bill.frag, ui.frag).
#pragma once
#include "render.h"
#include "guncodec.h"
#include "soldier.inc"
#include "masked.inc"
#include "guns.inc"
#include "icons.inc"

static const int GUNS_N = sizeof GUN_SPR / sizeof *GUN_SPR;
static std::vector<u32> g_spr; static u32 g_gunAt[GUNS_N];   // twelve palettes, the enemies, the guns, the items, the masked man. g_gunAt: where each gun's pixels start, from the first gun's
static const u8* resource(int id, size_t* n) { HRSRC r = FindResourceA(0, MAKEINTRESOURCEA(id), (LPCSTR)RT_RCDATA); if (!r) fatal("resource %d is missing from the exe", id); *n = SizeofResource(0, r); return (const u8*)LockResource(LoadResource(0, r)); }
static void loadSprites() {
    static_assert(GUNS_N == 9, "the shaders count on nine guns"); static_assert(MSK_PX == 192 && SOL_PX == 128, "bill.frag counts on these sizes"); const int PALS = 3072; const size_t sol = (size_t)SOL_POSES * SOL_VIEWS * SOL_PX * SOL_PX, msk = (size_t)MSK_POSES * MSK_VIEWS * MSK_PX * MSK_PX, icons = (size_t)ICON_W * ICON_H; size_t guns = 0; for (int g = 0; g < GUNS_N; g++) { g_gunAt[g] = (u32)guns; guns += GUN_SPR[g].pixels; } g_spr.assign(PALS + (sol + guns + icons + msk + 3) / 4, 0); u8* px = (u8*)&g_spr[PALS];
    auto pal = [](int at, const unsigned char (*c)[3]) { for (int i = 1; i < 256; i++) g_spr[at + i] = c[i][0] | c[i][1] << 8 | c[i][2] << 16 | 0xff000000u; }; pal(0, SOL_PAL); for (int g = 0; g < GUNS_N; g++) pal((g + 1) * 256, GUN_PAL[g]); pal(2816, MSK_PAL);
    for (size_t i = 0; i < sizeof ICON_PAL / 4; i++) g_spr[2560 + i] = ICON_PAL[i] | 0xff000000u; g_spr[0] = (u32)sol; g_spr[256] = (u32)(sol + guns); g_spr[512] = (u32)(sol + guns + icons);
    size_t n; const u8* d = resource(102, &n); if (n != icons) fatal("the items' pictures are broken"); memcpy(px + sol + guns, d, n); d = resource(100, &n); if (!sprUnpack(d, n, px, SOL_VIEWS, SOL_PX, SOL_POSES, SOL_PAL)) fatal("the enemies' pictures are broken"); d = resource(103, &n); if (!sprUnpack(d, n, px + sol + guns + icons, MSK_VIEWS, MSK_PX, MSK_POSES, MSK_PAL)) fatal("the masked man's pictures are broken");
    d = resource(101, &n); std::vector<std::thread> T;
    for (int g = 0; g < GUNS_N; g++) T.emplace_back([=] { const GunSprite& s = GUN_SPR[g]; GunClip c[3]; for (int k = 0; k < 3; k++) c[k] = { s.clip[k].frames, s.clip[k].w, s.clip[k].h }; SprReader in(d + s.at, s.size); gunCode(px + sol + g_gunAt[g], c, 3, GUN_PAL[g], [&](int p, int) { return in.bit(p); }); });
    for (auto& t : T) t.join(); LOG("sprites: %u of the soldier, %u of the masked man, %.1f MB unpacked", (u32)(SOL_POSES * SOL_VIEWS), (u32)(MSK_POSES * MSK_VIEWS), (sol + guns + msk) / 1048576.0);
}

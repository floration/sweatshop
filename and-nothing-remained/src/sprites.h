// sprites.h - the enemies, your guns and the items are pictures: unpacked from the exe at startup into one buffer the shaders read (bill.frag, ui.frag).
#pragma once
#include "render.h"
#include "guncodec.h"
#include "soldier.inc"
#include "guns.inc"
#include "icons.inc"

static const int GUNS_N = sizeof GUN_SPR / sizeof *GUN_SPR;
static std::vector<u32> g_spr; static u32 g_gunAt[GUNS_N];   // eleven palettes, the enemies, the guns, the items. g_gunAt: where each gun's pixels start, from the first gun's
static const u8* resource(int id, size_t* n) { HRSRC r = FindResourceA(0, MAKEINTRESOURCEA(id), (LPCSTR)RT_RCDATA); if (!r) fatal("resource %d is missing from the exe", id); *n = SizeofResource(0, r); return (const u8*)LockResource(LoadResource(0, r)); }
static void loadSprites() {
    static_assert(GUNS_N == 9, "the shaders count on nine guns"); const int PALS = 2816; const size_t sol = (size_t)SOL_POSES * SOL_VIEWS * SOL_PX * SOL_PX, icons = (size_t)ICON_W * ICON_H; size_t guns = 0; for (int g = 0; g < GUNS_N; g++) { g_gunAt[g] = (u32)guns; guns += GUN_SPR[g].pixels; } g_spr.assign(PALS + (sol + guns + icons + 3) / 4, 0); u8* px = (u8*)&g_spr[PALS];
    for (int p = 0; p <= GUNS_N; p++) for (int i = 1; i < 256; i++) { const u8* c = p ? GUN_PAL[p - 1][i] : SOL_PAL[i]; g_spr[p * 256 + i] = c[0] | c[1] << 8 | c[2] << 16 | 0xff000000u; } for (size_t i = 0; i < sizeof ICON_PAL / 4; i++) g_spr[2560 + i] = ICON_PAL[i] | 0xff000000u; g_spr[0] = (u32)sol; g_spr[256] = (u32)(sol + guns);
    size_t n; const u8* d = resource(102, &n); if (n != icons) fatal("the items' pictures are broken"); memcpy(px + sol + guns, d, n); d = resource(100, &n); if (!sprUnpack(d, n, px, SOL_VIEWS, SOL_PX, SOL_POSES, SOL_PAL)) fatal("the enemies' pictures are broken");
    d = resource(101, &n); std::vector<std::thread> T;
    for (int g = 0; g < GUNS_N; g++) T.emplace_back([=] { const GunSprite& s = GUN_SPR[g]; GunClip c[3]; for (int k = 0; k < 3; k++) c[k] = { s.clip[k].frames, s.clip[k].w, s.clip[k].h }; SprReader in(d + s.at, s.size); gunCode(px + sol + g_gunAt[g], c, 3, GUN_PAL[g], [&](int p, int) { return in.bit(p); }); });
    for (auto& t : T) t.join(); LOG("sprites: %u of the soldier, %.1f MB unpacked", (u32)(SOL_POSES * SOL_VIEWS), (sol + guns) / 1048576.0);
}

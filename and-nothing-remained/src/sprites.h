// sprites.h - the enemies and your guns are pictures: unpacked from the exe at startup into one buffer the shaders read (bill.frag).
#pragma once
#include "render.h"
#include "guncodec.h"
#include "soldier.inc"
#include "guns.inc"

static std::vector<u32> g_spr; static u32 g_gunAt[8];   // nine palettes, the enemies, the guns. g_gunAt: where each gun's pixels start, from the first gun's
static const u8* resource(int id, size_t* n) { HRSRC r = FindResourceA(0, MAKEINTRESOURCEA(id), (LPCSTR)RT_RCDATA); if (!r) fatal("resource %d is missing from the exe", id); *n = SizeofResource(0, r); return (const u8*)LockResource(LoadResource(0, r)); }
static void loadSprites() {
    const size_t sol = (size_t)SOL_POSES * SOL_VIEWS * SOL_PX * SOL_PX; size_t guns = 0; for (int g = 0; g < 8; g++) { g_gunAt[g] = (u32)guns; guns += GUN_SPR[g].pixels; } g_spr.assign(2304 + (sol + guns + 3) / 4, 0); u8* px = (u8*)&g_spr[2304];
    for (int p = 0; p < 9; p++) for (int i = 1; i < 256; i++) { const u8* c = p ? GUN_PAL[p - 1][i] : SOL_PAL[i]; g_spr[p * 256 + i] = c[0] | c[1] << 8 | c[2] << 16 | 0xff000000u; } g_spr[0] = (u32)sol;
    size_t n; const u8* d = resource(100, &n); if (!sprUnpack(d, n, px, SOL_VIEWS, SOL_PX, SOL_POSES, SOL_PAL)) fatal("the enemies' pictures are broken");
    d = resource(101, &n); std::vector<std::thread> T;
    for (int g = 0; g < 8; g++) T.emplace_back([=] { const GunSprite& s = GUN_SPR[g]; GunClip c[3]; for (int k = 0; k < 3; k++) c[k] = { s.clip[k].frames, s.clip[k].w, s.clip[k].h }; SprReader in(d + s.at, s.size); gunCode(px + sol + g_gunAt[g], c, 3, GUN_PAL[g], [&](int p, int) { return in.bit(p); }); });
    for (auto& t : T) t.join(); LOG("sprites: %u of the soldier, %.1f MB unpacked", (u32)(SOL_POSES * SOL_VIEWS), (sol + guns) / 1048576.0);
}

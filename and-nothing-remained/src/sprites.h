// sprites.h - the enemies, your guns and the items are pictures: unpacked from the exe at startup into one buffer the shaders read (bill.frag, ui.frag).
#pragma once
#include "render.h"
#include "guncodec.h"
#include "soldier.inc"
#include "masked.inc"
#include "orange.inc"
#include "white.inc"
#include "warden.inc"
#include "enforcer.inc"
#include "torso.inc"
#include "centipede.inc"
#include "spider.inc"
#include "burner.inc"
#include "diver.inc"
#include "rat.inc"
#include "bigrat.inc"
#include "dog.inc"
#include "bones.inc"
#include "guns.inc"
#include "icons.inc"

static const int GUNS_N = sizeof GUN_SPR / sizeof *GUN_SPR;
static std::vector<u32> g_spr; static u32 g_gunAt[GUNS_N];   // thirty-two palettes (twenty used), the soldier, the guns, the items, the masked man, the two hazmat suits, the iron warden, the enforcer, the flying torsos, the centipedes, the spiders, the burning man, the mine diver. g_gunAt: where each gun's pixels start, from the first gun's
static const u8* resource(int id, size_t* n) { HRSRC r = FindResourceA(0, MAKEINTRESOURCEA(id), (LPCSTR)RT_RCDATA); if (!r) fatal("resource %d is missing from the exe", id); *n = SizeofResource(0, r); return (const u8*)LockResource(LoadResource(0, r)); }
static const int SPOTS = 48; static std::vector<u8> g_spots[15];   // for every picture of every kind of enemy: 48 places on him (across, down, in 1/256 of the picture), half of them along his outline. Electricity crawls from one to the next
static void findSpots(const u8* px, int views, int size, int poses, std::vector<u8>& out) {
    out.assign((size_t)poses * views * SPOTS * 2, 0); std::vector<int> all, edge; u32 r = 77; for (int p = 0; p < poses * views; p++) { const u8* a = px + (size_t)p * size * size; all.clear(); edge.clear(); for (int y = 1; y < size - 1; y++) for (int x = 1; x < size - 1; x++) { const u8* q = a + y * size + x; if (!*q) continue; all.push_back(y * size + x); if (!q[-1] || !q[1] || !q[-size] || !q[size]) edge.push_back(y * size + x); }
        if (all.empty()) continue; for (int i = 0; i < SPOTS; i++) { const std::vector<int>& from = i & 1 && !edge.empty() ? edge : all; const int at = from[rnd32(r) % from.size()]; u8* o = &out[((size_t)p * SPOTS + i) * 2]; o[0] = (u8)(at % size * 256 / size); o[1] = (u8)(at / size * 256 / size); } } }
static void loadSprites() {
    static_assert(GUNS_N == 9, "the shaders count on nine guns"); static_assert(MSK_PX == 192 && SOL_PX == 128 && WAR_PX == 160 && ENF_PX == 192 && TOR_PX == 160 && CEN_PX == 192 && SPI_PX == 144 && BUR_PX == 192 && DIV_PX == 192 && RAT_PX == 96 && BRT_PX == 192 && DOG_PX == 192 && BON_PX == 96, "bill.frag counts on these sizes"); static_assert(BON_POSES == 34 && BN_COUNT == 10 && BN_LIMB == 2 && BN_HEAP == 9, "bones.h counts on these"); const int PALS = 8192; const size_t bon = (size_t)BON_POSES * BON_VIEWS * BON_PX * BON_PX, dog = (size_t)DOG_POSES * DOG_VIEWS * DOG_PX * DOG_PX, rat = (size_t)RAT_POSES * RAT_VIEWS * RAT_PX * RAT_PX, brt = (size_t)BRT_POSES * BRT_VIEWS * BRT_PX * BRT_PX, div_ = (size_t)DIV_POSES * DIV_VIEWS * DIV_PX * DIV_PX, bur = (size_t)BUR_POSES * BUR_VIEWS * BUR_PX * BUR_PX, tor = (size_t)TOR_POSES * TOR_VIEWS * TOR_PX * TOR_PX, cen = (size_t)CEN_POSES * CEN_VIEWS * CEN_PX * CEN_PX, spi = (size_t)SPI_POSES * SPI_VIEWS * SPI_PX * SPI_PX, enf = (size_t)ENF_POSES * ENF_VIEWS * ENF_PX * ENF_PX, war = (size_t)WAR_POSES * WAR_VIEWS * WAR_PX * WAR_PX, sol = (size_t)SOL_POSES * SOL_VIEWS * SOL_PX * SOL_PX, msk = (size_t)MSK_POSES * MSK_VIEWS * MSK_PX * MSK_PX, icons = (size_t)ICON_W * ICON_H; size_t guns = 0; for (int g = 0; g < GUNS_N; g++) { g_gunAt[g] = (u32)guns; guns += GUN_SPR[g].pixels; }
    const size_t atIcons = sol + guns, atMsk = atIcons + icons, atOrange = atMsk + msk, atWhite = atOrange + sol, atWar = atWhite + sol, atEnf = atWar + war, atTor = atEnf + enf, atCen = atTor + tor, atSpi = atCen + cen, atBur = atSpi + spi, atDiv = atBur + bur, atRat = atDiv + div_, atBrt = atRat + rat, atDog = atBrt + brt, atBones = atDog + dog, all = atBones + bon; g_spr.assign(PALS + (all + 3) / 4, 0); u8* px = (u8*)&g_spr[PALS]; const ULONGLONG t0 = GetTickCount64();
    auto pal = [](int at, const unsigned char (*c)[3], int lr = -1, int lg = 0, int lb = 0) { for (int i = 1; i < 256; i++) g_spr[at + i] = c[i][0] | c[i][1] << 8 | c[i][2] << 16 | (c[i][0] == lr && c[i][1] == lg && c[i][2] == lb ? 0xfe000000u : 0xff000000u); };   // the last three: the color of the lamps in his mask (RED in tools/sprites.py)
    pal(0, SOL_PAL, 255, 26, 15); for (int g = 0; g < GUNS_N; g++) pal((g + 1) * 256, GUN_PAL[g]); pal(2816, MSK_PAL); pal(3072, ORANGE_PAL, 255, 204, 20); pal(3328, WHITE_PAL, 184, 46, 255); pal(3584, WAR_PAL, 255, 158, 26); pal(3840, ENF_PAL); pal(4096, TOR_PAL); pal(4352, CEN_PAL); pal(4608, SPI_PAL); pal(4864, BUR_PAL, 255, 128, 26); g_spr[4864] = (u32)atBur; pal(5120, DIV_PAL, 255, 204, 92); g_spr[5120] = (u32)atDiv; pal(5376, RAT_PAL, 255, 26, 15); g_spr[5376] = (u32)atRat; pal(5632, BRT_PAL, 255, 26, 15); g_spr[5632] = (u32)atBrt; pal(5888, DOG_PAL, 255, 237, 184); g_spr[5888] = (u32)atDog; pal(6144, BON_PAL); g_spr[6144] = (u32)atBones; g_spr[1792] = (u32)atTor; g_spr[2048] = (u32)atCen; g_spr[2304] = (u32)atSpi;
    for (size_t i = 0; i < sizeof ICON_PAL / 4; i++) g_spr[2560 + i] = ICON_PAL[i] | 0xff000000u; g_spr[0] = (u32)sol; g_spr[256] = (u32)atIcons; g_spr[512] = (u32)atMsk; g_spr[768] = (u32)atOrange; g_spr[1024] = (u32)atWhite; g_spr[1280] = (u32)atWar; g_spr[1536] = (u32)atEnf;
    size_t n; const u8* d = resource(102, &n); if (n != icons) fatal("the items' pictures are broken"); memcpy(px + atIcons, d, n); struct Sheet { int id; size_t at; int views, px, poses; const unsigned char (*pal)[3]; const char* who; };
    const int SHN = 15; const Sheet SH[SHN] = { { 100, 0, SOL_VIEWS, SOL_PX, SOL_POSES, SOL_PAL, "soldier" }, { 103, atMsk, MSK_VIEWS, MSK_PX, MSK_POSES, MSK_PAL, "masked man" }, { 104, atOrange, SOL_VIEWS, SOL_PX, SOL_POSES, ORANGE_PAL, "orange suit" }, { 105, atWhite, SOL_VIEWS, SOL_PX, SOL_POSES, WHITE_PAL, "white suit" }, { 106, atWar, WAR_VIEWS, WAR_PX, WAR_POSES, WAR_PAL, "iron warden" }, { 107, atEnf, ENF_VIEWS, ENF_PX, ENF_POSES, ENF_PAL, "enforcer" }, { 108, atTor, TOR_VIEWS, TOR_PX, TOR_POSES, TOR_PAL, "flying torso" }, { 109, atCen, CEN_VIEWS, CEN_PX, CEN_POSES, CEN_PAL, "bone centipede" }, { 110, atSpi, SPI_VIEWS, SPI_PX, SPI_POSES, SPI_PAL, "infant spider" }, { 111, atBur, BUR_VIEWS, BUR_PX, BUR_POSES, BUR_PAL, "burning man" }, { 112, atDiv, DIV_VIEWS, DIV_PX, DIV_POSES, DIV_PAL, "mine diver" }, { 113, atRat, RAT_VIEWS, RAT_PX, RAT_POSES, RAT_PAL, "rat" }, { 114, atBrt, BRT_VIEWS, BRT_PX, BRT_POSES, BRT_PAL, "giant rat" }, { 115, atDog, DOG_VIEWS, DOG_PX, DOG_POSES, DOG_PAL, "rabid dog" }, { 117, atBones, BON_VIEWS, BON_PX, BON_POSES, BON_PAL, "bone" } };   // the suits are laid out exactly like the soldier
    Jobs jobs; std::atomic<int> left[SHN]; std::vector<SprPart> parts[SHN]; const Sheet* sh = SH; std::atomic<int>* lf = left; int poses = 0; for (int i = 0; i < SHN; i++) poses += SH[i].poses; g_loadAll = poses + GUNS_N * 20 + LOAD_PIPE * LOAD_PIPES + LOAD_REST;
    for (int i = 0; i < SHN; i++) { size_t m; const u8* from = resource(SH[i].id, &m); if (!sprParts(from, m, SH[i].poses, parts[i])) fatal("the %s's pictures are broken", SH[i].who); left[i] = (int)parts[i].size();
        for (const SprPart& h : parts[i]) jobs.add(h.size, [=] { const Sheet& s = sh[i]; sprPart(from, h, px + s.at, s.views, s.px, s.pal, [] { g_loadPart++; }); if (!--lf[i]) findSpots(px + s.at, s.views, s.px, s.poses, g_spots[i]); }); }
    d = resource(101, &n);
    for (int g = 0; g < GUNS_N; g++) jobs.add(GUN_SPR[g].size, [=] { const GunSprite& s = GUN_SPR[g]; GunClip c[6]; for (int k = 0; k < 6; k++) c[k] = { s.clip[k].frames, s.clip[k].w, s.clip[k].h }; SprReader in(d + s.at, s.size); gunCode(px + sol + g_gunAt[g], c, 6, GUN_PAL[g], [&](int p, int) { return in.bit(p); }); g_loadPart += 20; });
    jobs.run(); LOG("sprites: %u of each soldier, %u of the masked man, %.1f MB unpacked in %d ms, %d pieces", (u32)(SOL_POSES * SOL_VIEWS), (u32)(MSK_POSES * MSK_VIEWS), all / 1048576.0, (int)(GetTickCount64() - t0), (int)jobs.all.size());
}
static u64 g_sprHash;   // of everything unpacked, only made for the self-test "boot"
static void hashSprites() { u64 h = 1469598103934665603ull; for (u32 v : g_spr) h = (h ^ v) * 1099511628211ull; for (auto& s : g_spots) for (u8 v : s) h = (h ^ v) * 1099511628211ull; g_sprHash = h; }

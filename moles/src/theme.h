#pragma once
// Themes swap the art, the texts and the size of the map; the rules stay the same.
//   0  MOLES   the mole on its hill, 22 colors
//   1  SPIDER  a white mechanical spider with a human skull for a body, in a shaft ten layers deep, 8 colors per layer
#include <thread>
#include <atomic>
static int g_theme = 1, g_hero = 0;   // the game starts in theme 1. g_hero, in theme 1: 0 the skull spider, 1 the centipede

// The palettes of theme 1, from the surface down, each from its darkest color to its lightest. Nothing else decides the
// colors of a layer, so this table is the only thing to edit. They all belong to the sky (SKY_PAL in sky.h): the dark half
// starts in its purple black and passes through wine, and only the tint on top of that changes on the way down.
static const int ZONES = 10;
static const uint32_t PAL8[ZONES][8] = {
    { HX(0x0a0209), HX(0x190a17), HX(0x2b1524), HX(0x442533), HX(0x664045), HX(0x936860), HX(0xc4a08a), HX(0xf0dcc4) },   // grave earth under a red night
    { HX(0x0b0207), HX(0x1d0813), HX(0x33101d), HX(0x4f1d28), HX(0x753635), HX(0xa25f50), HX(0xd0977a), HX(0xf3d6b4) },   // dried blood and old skin
    { HX(0x080408), HX(0x160c14), HX(0x261a1e), HX(0x383026), HX(0x54502f), HX(0x7d7744), HX(0xada468), HX(0xe4d8a4) },   // gangrene
    { HX(0x0d0309), HX(0x210c15), HX(0x361820), HX(0x502b2f), HX(0x734a44), HX(0xa67e6a), HX(0xdcbd9c), HX(0xf8e8cc) },   // stained bone
    { HX(0x060311), HX(0x0f0920), HX(0x1c1333), HX(0x2e2148), HX(0x493860), HX(0x745c80), HX(0xac94a8), HX(0xe4d2d4) },   // drowned flesh
    { HX(0x0a0210), HX(0x1a0720), HX(0x2d0d30), HX(0x45133d), HX(0x66204a), HX(0x96405c), HX(0xcc8488), HX(0xf4d2c8) },   // raw nerve
    { HX(0x0b0306), HX(0x1d090c), HX(0x341011), HX(0x501a14), HX(0x742a1a), HX(0xa24a2c), HX(0xd08a5c), HX(0xf4d2a8) },   // rust and blood
    { HX(0x0b0406), HX(0x1c0b0b), HX(0x321a0e), HX(0x4e2f10), HX(0x745014), HX(0xa67c20), HX(0xd4b040), HX(0xf6e69a) },   // bile
    { HX(0x100208), HX(0x240410), HX(0x3c0921), HX(0x5c0b20), HX(0x7d0f1f), HX(0xb4302e), HX(0xec9074), HX(0xfcdcc0) },   // open meat, the reds of the sky
    { HX(0x130310), HX(0x270616), HX(0x4a0a1a), HX(0x7d0f1f), HX(0xb4201a), HX(0xe0501a), HX(0xf49a2a), HX(0xffe66e) },   // embers in the dark
};
// Four accent colors more for each layer, dark to light, for what can't be destroyed and nothing else: always a hue that its
// soil doesn't have, so that rock is told apart by color and not by brightness. Drawn as the shades TK(8) to TK(11).
static const uint32_t ACCENT[ZONES][4] = {
    { HX(0x0c2326), HX(0x17484a), HX(0x2f7a74), HX(0x86d6bc) },   // verdigris
    { HX(0x101c30), HX(0x22405e), HX(0x44749a), HX(0x9cd0e4) },   // cold steel
    { HX(0x200f33), HX(0x43205f), HX(0x744096), HX(0xc894e0) },   // bruise
    { HX(0x10183a), HX(0x263a70), HX(0x4a68ac), HX(0xa0bcec) },   // dead blue
    { HX(0x2e1606), HX(0x62330c), HX(0xa2621a), HX(0xf0b850) },   // old brass
    { HX(0x14260a), HX(0x2f4f12), HX(0x5c8a20), HX(0xb8e05a) },   // venom
    { HX(0x06262c), HX(0x0e4f58), HX(0x228a90), HX(0x7ce6dc) },   // corroded copper
    { HX(0x1c0c3a), HX(0x3c2070), HX(0x6844ac), HX(0xb898f0) },   // amethyst
    { HX(0x08282c), HX(0x12504e), HX(0x2c8c7c), HX(0x96ecc8) },   // jade
    { HX(0x0a1a38), HX(0x16406e), HX(0x2c78aa), HX(0x8cdcf4) },   // ice
};
static const char* const ZONE_NAME[ZONES] = { "The Graveyard", "The Catacombs", "The Rot", "The Ossuary", "The Drowned Vault", "The Crystal Nerve", "The Ironworks", "The Sulfur Pits", "The Marrow", "The Furnace" };

// Theme 1 draws with shades, 0 (darkest) to 7, instead of colors; the 22 named colors count as shades too. Which of the
// ten palettes a shade is looked up in is decided last, pixel by pixel. A pixel that is done has an alpha of 0.
static constexpr uint32_t TK(int i) { return 0xFE000000u | (uint32_t)i; }
static const uint32_t PURE = 0x00FFFFFF;
// The spider keeps the same colors in every layer: white and two tones of dirty bone, then goochie's nine reds, darkest first.
// Written as finished pixels (alpha 0), so no layer palette touches them.
static constexpr uint32_t RAW(uint32_t c) { return HX(c) & 0xFFFFFF; }
static const uint32_t SPIDER_PAL[12] = { PURE, RAW(0xd6c6ae), RAW(0x8c7266),
    RAW(0x130310), RAW(0x1d0518), RAW(0x270721), RAW(0x3c0921), RAW(0x520b20), RAW(0x7d0f1f), RAW(0xa8141d), RAW(0xd3181c), RAW(0xff252b) };
static const uint32_t ACID_PAL[4] = { RAW(0xd4ff7a), RAW(0x74f02a), RAW(0x37b51c), RAW(0x1a6614) };   // the acid spray, the same in every layer too
static uint8_t g_shade[64]; static uint32_t g_magic;
// The centipedes of the archipelago, one palette like SPIDER_PAL for each player, made from
// one bright color: nine steps of it from nearly black, and bones with a tint of it. The 13th color is for their names.
static const int PLAYERS = 8;
static const char* const HUE_NAME[PLAYERS] = { "Red", "Blue", "Yellow", "Green", "Pink", "Cyan", "Orange", "Violet" };
static uint32_t HUE_PAL[PLAYERS][13]; static const uint32_t* g_hue = SPIDER_PAL;   // g_hue: what the centipede is drawn with right now
static void initHues() {
    static const uint32_t C[PLAYERS] = { 0xff252b, 0x2f78ff, 0xffd420, 0x35e04a, 0xff4fc8, 0x28ecec, 0xff8418, 0x9a48ff }; static const float STEP[9] = { .05f, .09f, .13f, .20f, .28f, .43f, .62f, .82f, 1 };
    auto mix = [](uint32_t a, uint32_t b, float t) { uint32_t o = 0; for (int s = 0; s < 24; s += 8) o |= (uint32_t)((a >> s & 255) * (1 - t) + (b >> s & 255) * t + .5f) << s; return RAW(o); };
    for (int i = 0; i < PLAYERS; i++) { for (int k = 0; k < 12; k++) HUE_PAL[i][k] = SPIDER_PAL[k]; { static const uint32_t B[3] = { 0xffffff, 0xd6c6ae, 0x8c7266 }; for (int k = 0; k < 3; k++) HUE_PAL[i][k] = mix(B[k], C[i], .20f + k * .12f); for (int k = 0; k < 9; k++) HUE_PAL[i][3 + k] = mix(0x0c0410, C[i], STEP[k]); } HUE_PAL[i][12] = mix(0xffffff, C[i], .55f); }
}
static void initTheme() {
    initHues();
    static const uint8_t S[22] = { 6, 5, 4, 3, 2, 1, 0, 1, 1, 2, 3, 4, 5, 6, 6, 5, 4, 3, 6, 5, 7, 7 };   // in the order of PALETTE
    for (g_magic = 0x9E3779B1u;; g_magic += 0x6A09E667u * 2) { uint64_t used = 0; bool ok = true; for (uint32_t c : PALETTE) { uint64_t b = 1ull << (c * g_magic >> 26); if (used & b) ok = false; used |= b; } if (ok) break; }
    for (int i = 0; i < 22; i++) g_shade[PALETTE[i] * g_magic >> 26] = S[i];
}
static inline int shadeOf(uint32_t c) { return c >> 24 == 0xFE ? (int)(c & 15) : g_shade[c * g_magic >> 26]; }
static inline uint32_t toPal(uint32_t c, int zone) { if (!(c >> 24)) return c; int k = shadeOf(c); return (k < 8 ? PAL8[zone][k] : ACCENT[zone][k & 3]) & 0xFFFFFF; }

// Runs f(0) .. f(n-1) on up to eight threads.
template <class F> static void par(int n, F f) {
    int k = tclamp((int)std::thread::hardware_concurrency() / 2, 1, 8); std::atomic<int> next(0); std::vector<std::thread> t;
    auto run = [&] { for (int i; (i = next++) < n;) f(i); }; for (int i = 1; i < k; i++) t.emplace_back(run); run(); for (auto& h : t) h.join();
}

#pragma once
// Themes swap the art, the texts and the size of the map; the rules stay the same.
//   0  MOLES   the mole on its hill, 22 colors
//   1  SPIDER  a white mechanical spider with a human skull for a body, in a shaft ten layers deep, 8 colors per layer
#include <thread>
#include <atomic>
static int g_theme = 0;

// The palettes of theme 1, from the surface down, each from its darkest color to its lightest. Nothing else decides the
// colors of a layer, so this table is the only thing to edit.
static const int ZONES = 10;
static const uint32_t PAL8[ZONES][8] = {
    { HX(0x14121f), HX(0x26253b), HX(0x3a4466), HX(0x4f6d7a), HX(0x6b9080), HX(0xa4c3a2), HX(0xdfe8c8), HX(0xfbf9ef) },
    { HX(0x1a0f24), HX(0x33193f), HX(0x5a2a5c), HX(0x8a3b6e), HX(0xbf5577), HX(0xe6827c), HX(0xf7bd94), HX(0xfdeed0) },
    { HX(0x0b1a18), HX(0x12332c), HX(0x1d5540), HX(0x2f7d4a), HX(0x5fa84b), HX(0xa2cc55), HX(0xdfe979), HX(0xfbfbd0) },
    { HX(0x23150f), HX(0x43281a), HX(0x6b4326), HX(0x97683a), HX(0xc09255), HX(0xdfbd7c), HX(0xf3e0ae), HX(0xfffbe8) },
    { HX(0x07142a), HX(0x0c2b4b), HX(0x124d6e), HX(0x1a7a8c), HX(0x33a9a0), HX(0x72d1ae), HX(0xb9edc5), HX(0xf2fff0) },
    { HX(0x130c33), HX(0x281960), HX(0x45319b), HX(0x6a53cf), HX(0x9482ee), HX(0xbdb2f8), HX(0xe0dcfd), HX(0xffffff) },
    { HX(0x17161b), HX(0x2e2c33), HX(0x4b474c), HX(0x6f6361), HX(0x9a7a66), HX(0xc49a74), HX(0xe3c69b), HX(0xf7edd5) },
    { HX(0x10140a), HX(0x232e10), HX(0x41521a), HX(0x6d7c1d), HX(0xa3a826), HX(0xd8cf3b), HX(0xf4ec83), HX(0xfffde0) },
    { HX(0x0f0a1e), HX(0x2b0f45), HX(0x5a1470), HX(0x971c86), HX(0xd6327f), HX(0xff6a6e), HX(0xffb074), HX(0xffe9a8) },
    { HX(0x330d10), HX(0x4d130f), HX(0x732017), HX(0x992817), HX(0xbf481d), HX(0xd97e16), HX(0xe5be22), HX(0xf2e749) },   // goochie's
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
static uint8_t g_shade[64]; static uint32_t g_magic;
static void initTheme() {
    static const uint8_t S[22] = { 6, 5, 4, 3, 2, 1, 0, 1, 1, 2, 3, 4, 5, 6, 6, 5, 4, 3, 6, 5, 7, 7 };   // in the order of PALETTE
    for (g_magic = 0x9E3779B1u;; g_magic += 0x6A09E667u * 2) { uint64_t used = 0; bool ok = true; for (uint32_t c : PALETTE) { uint64_t b = 1ull << (c * g_magic >> 26); if (used & b) ok = false; used |= b; } if (ok) break; }
    for (int i = 0; i < 22; i++) g_shade[PALETTE[i] * g_magic >> 26] = S[i];
}
static inline int shadeOf(uint32_t c) { return c >> 24 == 0xFE ? (int)(c & 7) : g_shade[c * g_magic >> 26]; }
static inline uint32_t toPal(uint32_t c, const uint32_t* pal) { return c >> 24 ? pal[shadeOf(c)] & 0xFFFFFF : c; }

// Runs f(0) .. f(n-1) on up to eight threads.
template <class F> static void par(int n, F f) {
    int k = tclamp((int)std::thread::hardware_concurrency() / 2, 1, 8); std::atomic<int> next(0); std::vector<std::thread> t;
    auto run = [&] { for (int i; (i = next++) < n;) f(i); }; for (int i = 1; i < k; i++) t.emplace_back(run); run(); for (auto& h : t) h.join();
}

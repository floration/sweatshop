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
    { HX(0x0b090e), HX(0x1b171c), HX(0x302a2b), HX(0x4b423c), HX(0x6e6352), HX(0x988a6c), HX(0xc6b992), HX(0xeae2c4) },   // grave earth
    { HX(0x0c080d), HX(0x1f151c), HX(0x37272e), HX(0x553f42), HX(0x7a5d56), HX(0xa58470), HX(0xd0b28e), HX(0xf0dfbd) },   // dust and old skin
    { HX(0x080b07), HX(0x151e10), HX(0x263019), HX(0x3e4722), HX(0x5f642f), HX(0x8c8a44), HX(0xbdb56c), HX(0xe8e0aa) },   // mold
    { HX(0x100b08), HX(0x251a13), HX(0x3e2d21), HX(0x5f4835), HX(0x886c4e), HX(0xb29873), HX(0xd8c49e), HX(0xf4ebcf) },   // bone meal
    { HX(0x05090d), HX(0x0d1a20), HX(0x172c32), HX(0x274546), HX(0x40645e), HX(0x6a8c7c), HX(0xa1b89f), HX(0xdae3c8) },   // black water
    { HX(0x0a0712), HX(0x1a1229), HX(0x2e2242), HX(0x4a3660), HX(0x6e5180), HX(0x9d7ba4), HX(0xcbafc8), HX(0xf0e4e8) },   // bruise
    { HX(0x0b0909), HX(0x1f1614), HX(0x38241c), HX(0x5b3522), HX(0x874e2b), HX(0xb4733f), HX(0xd6a470), HX(0xf1dfba) },   // rust
    { HX(0x0c0b05), HX(0x1e1b0b), HX(0x363111), HX(0x565019), HX(0x7e7323), HX(0xaa9b38), HX(0xd4c66a), HX(0xf3ecb8) },   // bile
    { HX(0x100509), HX(0x280b13), HX(0x46121d), HX(0x6c1f2a), HX(0x98393a), HX(0xc26156), HX(0xe29e82), HX(0xf8dabd) },   // meat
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

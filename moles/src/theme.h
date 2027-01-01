#pragma once
// All colors of the game. A map is made of one of ten soils, and each soil has 8 colors.
#include <thread>
#include <atomic>
#include <mutex>
#include <condition_variable>

// The palettes of the soils, each from its darkest color to its lightest. Nothing else decides the colors of a soil, so
// this table is the only thing to edit. They all belong to the sky (SKY_PAL in sky.h): the dark half starts in its
// purple black and passes through wine, and only the tint on top of that is different.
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
static const char* const ZONE_NAME[ZONES] = { "The Graveyard", "The Catacombs", "The Rot", "The Ossuary", "The Drowned Vault", "The Crystal Nerve", "The Ironworks", "The Sulfur Pits", "The Marrow", "The Furnace" };

// Most things are drawn with shades, 0 (darkest) to 7, instead of colors. Which of the ten palettes a shade is looked up in is decided
// last (paintShades in terrain.h). A pixel that is done has an alpha of 0.
static constexpr uint32_t TK(int i) { return 0xFE000000u | (uint32_t)i; }
static inline int shadeOf(uint32_t c) { return (int)(c & 7); }
static inline uint32_t toPal(uint32_t c, int zone) { return c >> 24 ? PAL8[zone][c & 7] & 0xFFFFFF : c; }
static const uint32_t PURE = 0x00FFFFFF;
// Bone and blood are the same in every soil: white and two tones of dirty bone, then goochie's nine reds, darkest first.
// Written as finished pixels (alpha 0), so no layer palette touches them.
static constexpr uint32_t RAW(uint32_t c) { return HX(c) & 0xFFFFFF; }
static const uint32_t SPIDER_PAL[12] = { PURE, RAW(0xd6c6ae), RAW(0x8c7266),
    RAW(0x130310), RAW(0x1d0518), RAW(0x270721), RAW(0x3c0921), RAW(0x520b20), RAW(0x7d0f1f), RAW(0xa8141d), RAW(0xd3181c), RAW(0xff252b) };
static const uint32_t GOLD[8] = { RAW(0x120603), RAW(0x3a1504), RAW(0x722f06), RAW(0xb0560a), RAW(0xe08812), RAW(0xf8ba2c), RAW(0xffe478), RAW(0xfffbe0) };   // the frame of the health bar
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

// Runs f(0) .. f(n-1) on up to eight threads, this one included. The others are made once and then wait for work, so that a frame can
// hand out pieces of itself many times. Whoever isn't awake before the work is gone doesn't hold anybody up
struct Crew {
    std::mutex m; std::condition_variable go, done; void (*work)(void*, int) = 0; void* ctx = 0; int n = 0, inside = 0, hands = 0; bool open = false; std::atomic<int> next{ 0 }; std::atomic<bool> busy{ false };
    Crew() { hands = tclamp((int)std::thread::hardware_concurrency() / 2, 1, 8) - 1; for (int i = 0; i < hands; i++) std::thread([this] { help(); }).detach(); }
    void some() { for (int i; (i = next++) < n;) work(ctx, i); }
    void help() { std::unique_lock<std::mutex> l(m); for (;;) { go.wait(l, [&] { return open && next < n; }); inside++; l.unlock(); some(); l.lock(); if (!--inside) done.notify_one(); } }
    void run(int count, void (*w)(void*, int), void* c) {
        if (count < 2 || !hands || busy.exchange(true)) { for (int i = 0; i < count; i++) w(c, i); return; }   // busy: work inside of work, or from a second thread
        { std::lock_guard<std::mutex> l(m); work = w; ctx = c; n = count; next = 0; open = true; } if (count > hands) go.notify_all(); else for (int i = 1; i < count; i++) go.notify_one();
        some(); { std::unique_lock<std::mutex> l(m); open = false; done.wait(l, [&] { return !inside; }); } busy = false;
    }
};
static Crew& crew() { static Crew& c = *new Crew; return c; }   // never deleted: its threads are still there when the game ends
template <class F> static void par(int n, F f) { crew().run(n, [](void* c, int i) { (*(F*)c)(i); }, &f); }

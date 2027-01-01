#pragma once
// All colors of the game. A map is made of one of eighteen soils, and each soil has 8 colors.
#include <thread>
#include <atomic>
#include <mutex>
#include <condition_variable>

// The palettes of the soils, each from its darkest color to its lightest. Nothing else decides the colors of a soil, so
// this table is the only thing to edit. The first ten belong to the red sky (SKY_PAL in sky.h): the dark half starts in its
// purple black and passes through wine, and only the tint on top of that is different. The others go further away from it.
static const int ZONES = 18;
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
    { HX(0x04060f), HX(0x0b1122), HX(0x141e36), HX(0x20304e), HX(0x34506e), HX(0x567c94), HX(0x90b4c0), HX(0xdaeef0) },   // frozen through
    { HX(0x040a08), HX(0x0a1812), HX(0x12281c), HX(0x1c3c28), HX(0x2e5a38), HX(0x4e8450), HX(0x88b47c), HX(0xd4ecbc) },   // moss and pond water
    { HX(0x020a0e), HX(0x06161c), HX(0x0c262e), HX(0x143a42), HX(0x20585e), HX(0x388486), HX(0x74b8b0), HX(0xcceee0) },   // the bottom of the sea
    { HX(0x060608), HX(0x101014), HX(0x1c1c22), HX(0x2c2d34), HX(0x46484e), HX(0x6c6e74), HX(0xa0a2a4), HX(0xe2e2de) },   // what is left after a fire
    { HX(0x0a0506), HX(0x1a0d0c), HX(0x2c1a14), HX(0x3a3022), HX(0x3c5040), HX(0x4c7c66), HX(0x82b49a), HX(0xd6f0d8) },   // rust that turns to copper green
    { HX(0x10040a), HX(0x240a16), HX(0x3c1424), HX(0x5c2236), HX(0x864050), HX(0xb46c74), HX(0xe0a49c), HX(0xfce0d0) },   // pink and raw
    { HX(0x07040f), HX(0x130a22), HX(0x231438), HX(0x3c2048), HX(0x5c344e), HX(0x866048), HX(0xb89c52), HX(0xece6a0) },   // a bruise with pus in it
    { HX(0x04060a), HX(0x0a1012), HX(0x121e1a), HX(0x1c3424), HX(0x2a5a2c), HX(0x48922e), HX(0x8ad040), HX(0xe4ffa0) },   // green fire in black rock
};
static const char* const ZONE_NAME[ZONES] = { "The Graveyard", "The Catacombs", "The Rot", "The Ossuary", "The Drowned Vault", "The Crystal Nerve", "The Ironworks", "The Sulfur Pits", "The Marrow", "The Furnace",
    "The Permafrost", "The Mire", "The Abyss", "The Ash Fields", "The Verdigris", "The Womb", "The Abscess", "The Witchfire" };

// Most things are drawn with shades, 0 (darkest) to 7, instead of colors. Which of the palettes a shade is looked up in is decided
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

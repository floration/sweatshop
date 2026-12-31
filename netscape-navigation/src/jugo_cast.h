// jugo_cast.h - everybody and everything in Jugo's five games, painted with the brush of jugo_art.h: himself from behind and running, his
// Yugo, the uncle, goats, guards, his mother-in-law. Every painter has a space of its own (W x H, y down) and can be used at any scale.
#pragma once
#include "dragana.h"

namespace jugo {
static const Dye CARRED = { rgb(0x5C0C10), rgb(0xC02820), rgb(0xF05840), rgb(0xFFD0C0), .8f }, PANE = { rgb(0x101828), rgb(0x284060), rgb(0x6090B8), rgb(0xE0F0FF), .8f }, TIRE = { rgb(0x080808), rgb(0x1C1C20), rgb(0x3C3C44), rgb(0x606068), 0 }, CHROME = { rgb(0x404858), rgb(0x98A0B0), rgb(0xE8F0F8), rgb(0xFFFFFF), 1 }, OLIVE = { rgb(0x243018), rgb(0x586838), rgb(0x90A058), rgb(0xC0D088), .2f }, CREAM = { rgb(0x887850), rgb(0xD8C890), rgb(0xF8F0C8), rgb(0xFFFFFF), .7f }, WOODS = { rgb(0x3C2010), rgb(0x885024), rgb(0xC88848), rgb(0xF0C080), .1f }, STONE = { rgb(0x403C48), rgb(0x807C84), rgb(0xC0BCB8), rgb(0xF0ECE0), .1f }, LAMPY = { rgb(0xC08820), rgb(0xF8E070), rgb(0xFFFFC0), rgb(0xFFFFFF), 1 }, UNIFORM = { rgb(0x101C38), rgb(0x2C4470), rgb(0x5478A8), rgb(0x90B0D8), .15f }, FURS = { rgb(0x30180C), rgb(0x7C4820), rgb(0xB87C40), rgb(0xE8B878), .1f }, GOATY = { rgb(0x787080), rgb(0xD0CCC8), rgb(0xFFFCF0), rgb(0xFFFFFF), 0 }, KAFTAN = { rgb(0x0C080C), rgb(0x241C28), rgb(0x4C4058), rgb(0x807090), 0 }, SCARF = { rgb(0x700818), rgb(0xC82038), rgb(0xF06070), rgb(0xFFC0C0), 0 }, FLOWER = { rgb(0x606898), rgb(0xB8C0E0), rgb(0xF0F4FF), rgb(0xFFFFFF), 0 }, KASHK = { rgb(0xA86410), rgb(0xF0B428), rgb(0xFFE070), rgb(0xFFFFD8), .5f }, CARDB = { rgb(0x6C4420), rgb(0xB88048), rgb(0xE0B078), rgb(0xF8D8A8), 0 };
static Path slab(float x, float y, float w, float h, float in = 0) { return { { x + in, y }, { x + w - in, y }, { x + w, y + h }, { x, y + h } }; }      // a box; in: how much narrower it is at the top
static void plate(Canvas& c, const Path& p, const Dye& d, float t = 2, float round = 14) { c.put(Blob(p, round, false), d, t); }
static void ball(Canvas& c, float x, float y, float rx, float ry, const Dye& d, float t = 2) { c.put(Oval(x, y, rx, ry), d, t); }

// ------------------------------------------------------------------ Jugo from behind, in his own space (420 x 560). step: -1 the left foot is up, 1 the right one. arms: 0 they hang, 1 they are up
struct Back { float step = 0, arms = 0, crouch = 0; };
static void openHand(Canvas& c, float x, float y, float inward, const Dye& d = SKIN) {      // up in the air, four fingers and a thumb towards the head
    for (int i = 0; i < 4; i++) { const float u = (i - 1.5f) * 11 - inward * 3; c.put(Limb({ { x + u * .7f, y - 6 }, { x + u, y - 25 }, { x + u * 1.25f, y - 40 + fabsf(i - 1.5f) * 4 } }, { 7, 6.6f, 5.6f }), d, 2); } c.put(Limb({ { x + inward * 10, y + 3 }, { x + inward * 24, y - 5 }, { x + inward * 33, y - 16 } }, { 8, 7.5f, 6 }), d, 2); c.fill(Oval(x, y, 18, 17), d);
}
static void backView(Canvas& c, const Back& b) {
    const float dn = b.crouch * 46; for (int f = 0; f < 2; f++) {
        const float m = f ? 1.f : -1.f, up = std::max(0.f, b.step * m), X = 210 + m * (50 + b.crouch * 16), Y = 520 - up * 46 + b.crouch * 0; const Limb leg({ { 210 + m * 36, 436 + dn }, { 210 + m * (50 + b.crouch * 34), 478 - up * 20 + dn * .5f }, { X, Y - 14 } }, { 42, 35, 27 }); c.put(leg, PANTS, 3);
        for (int k = 0; k < 2; k++) c.fill(Limb({ { 210 + m * (72.f - k * 9), 436 + dn }, { 210 + m * (80.f - k * 9 + b.crouch * 34), 478 - up * 20 + dn * .5f }, { X + m * (22 - k * 8), Y } }, { 2.6f, 2.6f, 2.2f }), WHITE, &leg);
        c.put(Limb({ { X, Y - 10 }, { X, Y + 6 } }, { 20, 19 }), WHITE); if (up > .2f) { c.put(Oval(X, Y + 16, 25, 13 + up * 14), RUBBER); for (int k = -1; k <= 1; k++) c.hair({ { X - 14, Y + 16 + k * 7 }, { X, Y + 18 + k * 7 }, { X + 14, Y + 16 + k * 7 } }, 1.4f, 1.2f, rgb(0x601010)); } else c.put(Limb({ { X - 15, Y + 17 }, { X + 15, Y + 17 } }, { 9, 9 }), RUBBER);
    }
    c.put(Oval(210, 436 + dn, 90, 38), PANTS, 3); c.hair({ { 210, 428 + dn }, { 211, 446 + dn }, { 210, 466 + dn } }, 2, .8f, rgb(0x101840)); c.oy -= dn;
    const Blob body(mirrored({ { 210, 256 }, { 254, 262 }, { 292, 280 }, { 310, 312 }, { 324, 350 }, { 332, 392 }, { 318, 424 }, { 270, 434 }, { 210, 436 } }), 96); c.put(body, SKIN, 3); c.hair({ { 210, 414 }, { 211, 424 }, { 210, 434 } }, 2.2f, 1, rgb(0x9C4A32));
    const Blob shirt(mirrored({ { 210, 304 }, { 232, 298 }, { 248, 280 }, { 254, 262 }, { 278, 270 }, { 284, 306 }, { 308, 330 }, { 326, 372 }, { 326, 398 }, { 314, 408 }, { 210, 414 } }), 90); c.put(shirt, SHIRT, 2.6f); c.air(214, 344, 40, 52, rgb(0x98A0C0), .7f, shirt); c.hair({ { 206, 320 }, { 210, 360 }, { 207, 396 } }, 1.6f, .5f, rgb(0x7078A0)); c.air(300, 380, 50, 50, rgb(0x7880A8), .45f, shirt);
    Rng g(9); for (int i = 0; i < 46; i++) { const float x = 210 + g.r(-34, 34), y = g.r(272, 300) - fabsf(x - 210) * .3f; c.hair({ { x, y }, { x + g.r(-3, 3), y + 5 }, { x + g.r(-5, 5), y + 10 } }, 1.1f, .4f, rgb(0x20100F)); }
    for (int f = 0; f < 2; f++) {
        const float m = f ? 1.f : -1.f, a = b.arms, sw = b.step * m * 12 * (1 - a); auto P = [&](float x, float y) { return Pt{ 210 + m * x, y }; }; const Limb arm({ P(88, 294), P(mixf(124, 142, a), mixf(346, 250, a) + sw), P(mixf(122, 150, a), mixf(404, 186, a) + sw * 2) }, { 25, 22, 16 }); c.put(arm, SKIN, 3); fur(c, arm, 60, 10, 31 + f); const Pt h = P(mixf(121, 151, a), mixf(414, 172, a) + sw * 2);
        if (a > .5f) openHand(c, h.x, h.y, -m); else { ball(c, h.x, h.y, 18, 20, SKIN); for (int i = 0; i < 4; i++) c.hair({ { h.x - 13 + i * 8.f, h.y + 3 }, { h.x - 12 + i * 8.f, h.y + 11 }, { h.x - 10 + i * 7.f, h.y + 17 } }, 1.5f, 1, rgb(0x9C4A32)); }
    }
    // the head: a horseshoe of curls, and the three that stand up
    ball(c, 210, 262, 72, 26, SKIN, 2.6f); c.hair({ { 160, 262 }, { 210, 272 }, { 260, 262 } }, 2, .8f, rgb(0x9C4A32)); for (int k = 0; k < 2; k++) { auto X = [&](float x) { return k ? 420 - x : x; }; const Blob ear({ { X(294), 148 }, { X(318), 120 }, { X(346), 104 }, { X(361), 114 }, { X(355), 148 }, { X(334), 182 }, { X(312), 196 }, { X(294), 194 } }, 17); c.put(ear, SKIN, 3); }
    cigarette(c, true);                                      // from here one sees it in front of the ear
    const Blob skull(mirrored({ { 210, 46 }, { 254, 54 }, { 288, 88 }, { 300, 130 }, { 306, 176 }, { 300, 214 }, { 280, 244 }, { 250, 258 }, { 210, 262 } }), 74); c.put(skull, SKIN, 3); c.air(176, 82, 46, 28, rgb(0xFFF4E0), .8f, skull);
    const Blob hair(mirrored({ { 210, 150 }, { 262, 138 }, { 294, 104 }, { 308, 130 }, { 314, 176 }, { 306, 218 }, { 282, 246 }, { 246, 252 }, { 210, 254 } }), 30); c.put(hair, { rgb(0x080608), rgb(0x181014), rgb(0x342830), rgb(0x54444C), 0 }, 2); for (int i = 0; i < 70; i++) { const float a = g.r(0, TAU), u = g.r(-1, 1), x = 210 + u * 94, y = mixf(158 - fabsf(u) * 34, 240 - u * u * 24, g.r(0, 1)), r = g.r(4, 7); Path p; for (int k = 0; k < 7; k++) p.push_back({ x + cosf(a + k * .85f) * r * (1 - k * .1f), y + sinf(a + k * .85f) * r * (1 - k * .1f) }); c.hair(p, 1.4f, .7f, rgb(i % 3 ? 0x5C4C58 : 0x8C7C88)); }
    for (int i = 0; i < 5; i++) c.hair({ { 128.f + i * 4, 104 - i * 5.f }, { 180, 62 + i * 5.f }, { 250, 58 + i * 5.f }, { 292 - i * 3.f, 96 - i * 4.f } }, 1.8f, 1, rgb(0x120A0C)); c.hair({ { 216, 47 }, { 224, 30 }, { 236, 22 }, { 244, 27 } }, 2.3f, .6f); c.hair({ { 209, 46 }, { 208, 26 }, { 216, 11 }, { 226, 9 } }, 2.4f, .6f); c.hair({ { 202, 47 }, { 191, 32 }, { 177, 30 }, { 173, 38 } }, 2.3f, .6f); c.oy += dn;
}

// ------------------------------------------------------------------ Jugo runs towards us
enum Stride { RUN_A, RUN_B, RUN_JUMP, RUN_DUCK };
static void runner(Canvas& c, Stride how) {
    const bool jump = how == RUN_JUMP, duck = how == RUN_DUCK; const float dn = duck ? 86.f : 0;
    for (int f = 0; f < 2; f++) {
        const float m = f ? 1.f : -1.f; const bool up = jump || (how == RUN_A && !f) || (how == RUN_B && f); auto P = [&](float x, float y) { return Pt{ 210 + m * x, y }; };
        if (duck) { c.put(Limb({ P(36, 486), P(98, 478), P(84, 520) }, { 38, 34, 26 }), PANTS, 3); c.put(Limb({ P(84, 512), P(84, 526) }, { 19, 19 }), WHITE); c.put(Limb({ P(72, 538), P(108, 540) }, { 10, 10 }), RUBBER); continue; }
        if (!up) { c.put(Limb({ P(36, 436), P(46, 480), P(44, 512) }, { 42, 34, 26 }), PANTS, 3); c.put(Limb({ P(44, 506), P(46, 526) }, { 19, 18 }), WHITE); c.put(Limb({ P(36, 537), P(60, 540) }, { 10, 11 }), RUBBER); continue; }
        // the knee comes towards us, under it the sole of a slide
        c.put(Limb({ P(56, 488), P(62, 512) }, { 25, 20 }), PANTS, 3); c.put(Oval(210 + m * 64, 520, 27, 24, m * .2f), RUBBER, 3); for (int k = -1; k <= 1; k++) c.hair({ P(46, 519.f + k * 9), P(64, 522.f + k * 9), P(82, 518.f + k * 9) }, 1.8f, 1.6f, rgb(0x601010)); c.put(Limb({ P(38, 438), P(54, 470) }, { 42, 38 }), PANTS, 3); c.hair({ P(38, 470), P(54, 482), P(72, 472) }, 1.6f, .5f, rgb(0x101840));
    }
    if (!duck) c.put(Oval(210, 440, 84, 34), PANTS, 3); c.oy -= dn; trunk(c);
    for (int f = 0; f < 2; f++) {
        const float m = f ? 1.f : -1.f; auto P = [&](float x, float y) { return Pt{ 210 + m * x, y }; }; const bool front_ = how == RUN_A ? f == 1 : how == RUN_B ? f == 0 : false;
        if (jump || duck) { const Limb a({ P(88, 296), P(140, 250), P(152, 190) }, { 24, 22, 16 }); c.put(a, SKIN, 3); fur(c, a, 60, 10, 41 + f); openHand(c, 210 + m * 153, 176, -m); continue; }
        const Limb a = front_ ? Limb({ P(88, 296), P(150, 344), P(112, 318) }, { 24, 22, 17 }) : Limb({ P(88, 296), P(142, 336), P(154, 372) }, { 24, 22, 16 }); c.put(a, SKIN, 3); fur(c, a, 60, 10, 41 + f); const Pt h = front_ ? P(100, 308) : P(156, 382);
        // a fist: four knuckles, the thumb lies over them
        for (int i = 0; i < 4; i++) c.put(Oval(h.x - 13 + i * 9.f, h.y + 5, 7, 10), SKIN, 1.8f); c.put(Oval(h.x, h.y - 5, 19, 13), SKIN, 0.1f); c.put(Limb({ { h.x - m * 16, h.y - 6 }, { h.x - m * 4, h.y + 2 }, { h.x + m * 6, h.y + 2 } }, { 6.5f, 6.5f, 5.5f }), SKIN, 1.8f);
    }
    Look f = SHOCK; if (duck) f.shut = true; head(c, f); c.oy += dn;
}

// ------------------------------------------------------------------ 1. on the road. All cars are 200 wide and stand on 170 (the truck on 230)
static void wheels(Canvas& c, float y, float in = 26) { for (int k = 0; k < 2; k++) plate(c, slab(k ? 200 - in - 26 : in, y - 34, 26, 34), TIRE, 2, 8); }
static void yugo(Canvas& c) {                               // 45 horses, most of them asleep
    ball(c, 100, 168, 92, 7, { rgb(0x181418), rgb(0x181418), rgb(0x242024), rgb(0x242024), 0 }, 0.1f); wheels(c, 170); plate(c, { { 36, 70 }, { 50, 26 }, { 58, 20 }, { 142, 20 }, { 150, 26 }, { 164, 70 } }, CARRED, 3); const Blob glass({ { 49, 66 }, { 60, 33 }, { 140, 33 }, { 151, 66 } }, 20, false); c.put(glass, PANE, 1.5f);
    c.fill(Oval(75, 58, 17, 20), { rgb(0x181014), rgb(0x241A1C), rgb(0x44343C), rgb(0x54444C), 0 }, &glass); c.fill(Oval(75, 46, 14, 12), SKIN, &glass); for (int k = 0; k < 2; k++) c.fill(Oval(k ? 94.f : 56.f, 54, 6, 7), SKIN, &glass); c.hair({ { 75, 36 }, { 78, 33 } }, 1, 1); ball(c, 118, 60, 5, 5, { rgb(0xF8F8F8), rgb(0xF8F8F8), rgb(0xFFFFFF), rgb(0xFFFFFF), 0 }, .5f);      // he drives. The ball in the back is for the uncle's dog
    c.hair({ { 128, 36 }, { 140, 62 } }, 1.2f, 1.2f, rgb(0xE0F0FF)); plate(c, { { 28, 74 }, { 34, 68 }, { 166, 68 }, { 172, 74 }, { 178, 132 }, { 22, 132 } }, CARRED, 3, 20); c.hair({ { 40, 76 }, { 100, 78 }, { 160, 76 } }, 1.4f, 1.4f, rgb(0xFF9880)); c.hair({ { 46, 72 }, { 44, 128 } }, 1, 1, rgb(0x5C0C10)); c.hair({ { 154, 72 }, { 156, 128 } }, 1, 1, rgb(0x5C0C10));
    for (int k = 0; k < 2; k++) { const float x = k ? 150.f : 26.f; plate(c, slab(x, 86, 24, 26), { rgb(0x700808), rgb(0xE82018), rgb(0xFF8060), rgb(0xFFFFFF), .6f }, 1.6f, 6); c.fill(Blob(slab(x, 104, 24, 8), 4, false), LAMPY); } plate(c, slab(72, 92, 56, 18), WHITE, 1.5f, 3); for (int i = 0; i < 5; i++) c.hair({ { 80.f + i * 10, 97 }, { 80.f + i * 10 + (i & 1 ? 4 : 0), 105 } }, 1.4f, 1.4f, rgb(0x101820));
    plate(c, slab(16, 126, 168, 16), { rgb(0x101014), rgb(0x34343C), rgb(0x64646C), rgb(0xA0A0A8), .3f }, 2, 6); c.put(Limb({ { 146, 146 }, { 160, 150 } }, { 4.5f, 4.5f }), CHROME, 1.4f); c.fill(Oval(161, 150, 3, 4), BLACK); c.hair({ { 60, 116 }, { 72, 120 }, { 66, 124 } }, 1.2f, .4f, rgb(0x5C0C10)); c.fill(Oval(140, 118, 6, 4), { rgb(0x68342C), rgb(0x8C5040), rgb(0xA86C50), rgb(0xA86C50), 0 });
    for (int k = 0; k < 2; k++) c.put(Limb({ { k ? 140.f : 60.f, 20 }, { k ? 140.f : 60.f, 11 } }, { 2, 2 }), CHROME, 1); plate(c, { { 38, 0 }, { 162, 0 }, { 164, 12 }, { 36, 12 } }, FLOWER, 1.8f, 6); for (int i = 0; i < 7; i++) c.fill(Blob(slab(46.f + i * 17, 1, 7, 10), 3, false), { rgb(0x2850A0), rgb(0x4078D0), rgb(0x78A8F0), rgb(0xFFFFFF), 0 });      // the mattress on the roof is for the next game
}
static void uncle(Canvas& c) {                              // he overtakes here because he always overtakes here
    ball(c, 100, 168, 96, 7, { rgb(0x181418), rgb(0x181418), rgb(0x242024), rgb(0x242024), 0 }, 0.1f); wheels(c, 170, 18); plate(c, { { 36, 68 }, { 54, 22 }, { 62, 16 }, { 138, 16 }, { 146, 22 }, { 164, 68 } }, CREAM, 3); const Blob glass({ { 46, 64 }, { 62, 25 }, { 138, 25 }, { 154, 64 } }, 20, false); c.put(glass, PANE, 1.5f);
    c.put(Oval(124, 50, 15, 17), SKIN, 1.2f); c.put(Limb({ { 108, 38 }, { 124, 33 }, { 140, 38 } }, { 5, 8, 5 }), KAFTAN, 1); c.put(Limb({ { 113, 56 }, { 124, 53 }, { 135, 56 } }, { 2.5f, 5, 2.5f }), { rgb(0x606068), rgb(0xA0A0A8), rgb(0xE0E0E0), rgb(0xFFFFFF), 0 }, 1); for (int k = 0; k < 2; k++) c.fill(Oval(118.f + k * 12, 45, 3, 3), BLACK); c.hair({ { 112, 40 }, { 122, 43 } }, 1.6f, 1.2f); c.hair({ { 136, 40 }, { 126, 43 } }, 1.6f, 1.2f);
    plate(c, { { 24, 74 }, { 34, 66 }, { 166, 66 }, { 176, 74 }, { 184, 132 }, { 16, 132 } }, CREAM, 3, 22); plate(c, { { 70, 80 }, { 130, 80 }, { 134, 122 }, { 66, 122 } }, CHROME, 2, 6); for (int i = 0; i < 8; i++) c.hair({ { 74.f + i * 7.4f, 85 }, { 72.f + i * 8, 119 } }, 1.4f, 1.4f, rgb(0x202830)); c.put(Limb({ { 100, 66 }, { 100, 57 } }, { 1.6f, 1.6f }), CHROME, 1); c.put(Oval(100, 53, 6, 6), GOLD, 1.4f); c.fill(Oval(100, 53, 2.6f, 2.6f), BLACK);
    for (int k = 0; k < 2; k++) { ball(c, k ? 154.f : 46.f, 98, 15, 16, CHROME); ball(c, k ? 154.f : 46.f, 98, 11, 12, LAMPY, 1); } plate(c, slab(10, 126, 180, 15), CHROME, 2, 6); plate(c, slab(74, 128, 52, 15), WHITE, 1.5f, 3); for (int i = 0; i < 4; i++) c.hair({ { 84.f + i * 10, 132 }, { 86.f + i * 10, 139 } }, 1.4f, 1.4f, rgb(0x101820));
    const Limb arm({ { 158, 60 }, { 182, 56 }, { 188, 34 } }, { 8, 8, 6 }); c.put(arm, WHITE, 2); ball(c, 188, 26, 10, 10, SKIN); for (int i = 0; i < 3; i++) c.hair({ { 182.f + i * 5, 23 }, { 182.f + i * 5, 31 } }, 1, 1, rgb(0x9C4A32)); c.put(Limb({ { 181, 31 }, { 192, 32 } }, { 3.4f, 3.2f }), SKIN, 1.2f);      // his opinion of us
}
static void truck(Canvas& c) {
    ball(c, 100, 228, 98, 7, { rgb(0x181418), rgb(0x181418), rgb(0x242024), rgb(0x242024), 0 }, 0.1f); wheels(c, 230, 14); plate(c, { { 8, 4 }, { 192, 4 }, { 196, 190 }, { 4, 190 } }, OLIVE, 3, 20); for (int i = 0; i < 5; i++) c.hair({ { 12, 24.f + i * 34 }, { 100, 28.f + i * 34 }, { 188, 24.f + i * 34 } }, 1.4f, 1.4f, rgb(0x243018)); plate(c, { { 24, 48 }, { 176, 48 }, { 184, 200 }, { 16, 200 } }, NAVY, 3, 20); const Blob glass(slab(34, 62, 132, 48, 4), 20, false); c.put(glass, PANE, 2); c.hair({ { 100, 62 }, { 100, 110 } }, 2.4f, 2.4f, rgb(0x0C1840));
    c.put(Oval(136, 92, 14, 17), SKIN, 1.2f); c.put(Limb({ { 126, 101 }, { 136, 98 }, { 146, 101 } }, { 2.5f, 5, 2.5f }), HAIR, 1); for (int k = 0; k < 2; k++) c.fill(Oval(131.f + k * 11, 89, 2.6f, 2.6f), BLACK); c.hair({ { 124, 83 }, { 148, 83 } }, 2.4f, 2.4f);
    plate(c, slab(48, 128, 104, 42), CHROME, 2, 6); for (int i = 0; i < 5; i++) c.hair({ { 52, 134.f + i * 7 }, { 148, 134.f + i * 7 } }, 1.6f, 1.6f, rgb(0x202830)); for (int k = 0; k < 2; k++) ball(c, k ? 164.f : 36.f, 150, 12, 12, LAMPY); plate(c, slab(8, 188, 184, 18), { rgb(0x601008), rgb(0xD03018), rgb(0xF87850), rgb(0xFFFFFF), .2f }, 2, 6); for (int i = 0; i < 6; i++) c.fill(Blob({ { 16.f + i * 30, 205 }, { 26.f + i * 30, 189 }, { 38.f + i * 30, 189 }, { 28.f + i * 30, 205 } }, 5, false), WHITE);
    for (int i = 0; i < 9; i++) c.fill(Oval(40.f + i * 15, 58.f + (i & 1) * 3, 3, 3), i % 3 ? GOLD : RUBBER);      // a string of beads over the window
}
}
#include "jugo_crowd.h"

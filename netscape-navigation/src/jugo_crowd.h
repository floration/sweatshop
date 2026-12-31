// jugo_crowd.h - the rest of the cast of Jugo's games: beside the road, in the bay, in front of the cheese, in the cellar and at customs.
// Belongs to jugo_cast.h, which has the brushes.
#pragma once

namespace jugo {
static const Dye SHADE = { rgb(0x181418), rgb(0x181418), rgb(0x242024), rgb(0x242024), 0 }, UDDER = { rgb(0xB06068), rgb(0xF0A8A0), rgb(0xFFD0C8), rgb(0xFFFFFF), .3f };

// ------------------------------------------------------------------ 1. beside the road
static void goat(Canvas& c, bool other) {                   // 170 x 140, it stands on 136 and looks at us
    for (int i = 0; i < 4; i++) { const float x = i < 2 ? 38.f + i * 14 : 98.f + (i - 2) * 14, s = ((i & 1) != 0) == other ? 9.f : -5.f; c.put(Limb({ { x, 84 }, { x + s * .4f, 108 }, { x + s, 128 } }, { 8, 5.5f, 4.5f }), GOATY, 2.4f); c.put(Limb({ { x + s - 2, 132 }, { x + s + 4, 132 } }, { 4, 4 }), TIRE, 1.4f); }
    c.put(Limb({ { 26, 62 }, { 16, 52 }, { 18, 42 } }, { 5, 5, 3 }), GOATY, 2.4f); const Blob body({ { 24, 60 }, { 50, 50 }, { 90, 50 }, { 122, 44 }, { 130, 70 }, { 118, 92 }, { 80, 100 }, { 40, 98 }, { 24, 84 } }, 30); c.put(body, GOATY, 3);
    Rng g(3); for (int i = 0; i < 60; i++) { const float x = g.r(30, 122), y = g.r(58, 96); if (body.at(x, y).d < -4) c.hair({ { x, y }, { x + 1, y + 4 }, { x + 3, y + 9 } }, 1.2f, .5f, rgb(i % 3 ? 0xA8A0A4 : 0x787080)); } c.fill(Oval(62, 72, 15, 11), FURS, &body); c.fill(Oval(92, 64, 9, 7), FURS, &body);
    c.put(Limb({ { 118, 62 }, { 132, 42 } }, { 15, 12 }), GOATY, 2.6f); for (int k = 0; k < 2; k++) { c.put(Limb({ { k ? 146.f : 128.f, 20 }, { k ? 156.f : 116.f, 6 }, { k ? 166.f : 104.f, 8 } }, { 5, 4, 1.5f }), WOODS, 2); c.put(Limb({ { k ? 150.f : 124.f, 28 }, { k ? 164.f : 110.f, 34 } }, { 5, 3 }), GOATY, 2); }
    c.put(Limb({ { 137, 62 }, { 138, 80 } }, { 5, 1.5f }), GOATY, 1.8f); c.put(Blob({ { 124, 22 }, { 137, 16 }, { 150, 22 }, { 150, 42 }, { 146, 62 }, { 137, 66 }, { 128, 62 }, { 124, 42 } }, 15), GOATY, 2.6f); for (int k = 0; k < 2; k++) { ball(c, k ? 146.f : 128.f, 32, 5.5f, 5, LAMPY, 1.4f); c.hair({ { k ? 143.f : 125.f, 32 }, { k ? 149.f : 131.f, 32 } }, 1.6f, 1.6f); c.fill(Oval(k ? 140.f : 134.f, 54, 2, 1.6f), BLACK); } c.hair({ { 131, 60 }, { 137, 61.5f }, { 144, 58 } }, 1.4f, 1);
}
static void jerrycan(Canvas& c) {                           // 80 x 94
    c.fill(Oval(40, 88, 30, 5), SHADE); c.put(Limb({ { 22, 16 }, { 26, 6 }, { 44, 6 }, { 46, 16 } }, { 4, 4, 4, 4 }), CARRED, 2); plate(c, { { 14, 18 }, { 54, 18 }, { 66, 30 }, { 66, 86 }, { 14, 86 } }, CARRED, 3, 14); c.put(Limb({ { 58, 20 }, { 66, 12 } }, { 6, 6 }), LAMPY, 2); c.hair({ { 24, 34 }, { 56, 76 } }, 3, 3, rgb(0x780C10)); c.hair({ { 56, 34 }, { 24, 76 } }, 3, 3, rgb(0x780C10));
}
static void pothole(Canvas& c) {                            // 120 x 40
    const Blob h({ { 6, 20 }, { 26, 8 }, { 60, 5 }, { 96, 9 }, { 114, 20 }, { 98, 32 }, { 58, 36 }, { 20, 32 } }, 14); c.put(h, { rgb(0x080808), rgb(0x141418), rgb(0x302C30), rgb(0x302C30), 0 }, 3); c.fill(Oval(60, 25, 34, 6), { rgb(0x283848), rgb(0x486880), rgb(0x90B0C8), rgb(0xFFFFFF), .8f }, &h); for (int i = 0; i < 7; i++) c.fill(Oval(12.f + i * 16, i & 1 ? 8.f : 33.f, 4, 2.4f), STONE);
}
static void cypress(Canvas& c, u32 seed) {                  // 80 x 192
    static const Dye G = { rgb(0x0C2014), rgb(0x1C4820), rgb(0x487C30), rgb(0x80A848), 0 }; c.put(Limb({ { 40, 190 }, { 40, 160 } }, { 6, 5 }), WOODS, 2); const Blob b({ { 40, 4 }, { 54, 50 }, { 64, 110 }, { 60, 160 }, { 40, 174 }, { 20, 160 }, { 16, 110 }, { 26, 50 } }, 26); c.put(b, G, 3);
    Rng g(seed); for (int i = 0; i < 120; i++) { const float x = g.r(16, 64), y = g.r(12, 170); if (b.at(x, y).d < -3) c.hair({ { x, y }, { x + (x - 40) * .06f, y - 5 }, { x + (x - 40) * .04f, y - 11 } }, 1.6f, .6f, rgb(x + g.r(-14, 14) < 36 ? 0x78A048 : 0x0C2014)); }
}
static void boulder(Canvas& c) {                            // 124 x 92
    c.fill(Oval(62, 84, 56, 7), SHADE); const Blob b({ { 12, 72 }, { 16, 40 }, { 36, 18 }, { 66, 10 }, { 96, 22 }, { 112, 48 }, { 110, 76 }, { 78, 86 }, { 34, 86 } }, 30); c.put(b, STONE, 3); c.hair({ { 40, 24 }, { 52, 44 }, { 46, 62 } }, 2, .6f, rgb(0x504C58)); c.hair({ { 52, 44 }, { 72, 50 }, { 82, 70 } }, 1.8f, .5f, rgb(0x504C58)); for (int i = 0; i < 9; i++) c.fill(Oval(28.f + i * 8, 30.f + i * 17 % 40, 5, 3), { rgb(0x506030), rgb(0x78903C), rgb(0xA0B850), rgb(0xA0B850), 0 }, &b);
}
static void cottage(Canvas& c) {                            // 190 x 150. The upper floor will be finished next year
    plate(c, slab(20, 62, 150, 86), { rgb(0xA08868), rgb(0xE8D8B0), rgb(0xFFF8DC), rgb(0xFFFFFF), 0 }, 3, 30); plate(c, { { 34, 26 }, { 156, 26 }, { 182, 64 }, { 8, 64 } }, { rgb(0x80301C), rgb(0xD05830), rgb(0xF89060), rgb(0xFFC0A0), 0 }, 3, 20); for (int i = 0; i < 9; i++) c.hair({ { 42.f + i * 13, 28 }, { 20.f + i * 18.6f, 62 } }, 1.4f, 1.4f, rgb(0x80301C)); plate(c, slab(118, 10, 18, 26), { rgb(0x803820), rgb(0xB86040), rgb(0xD88860), rgb(0xD88860), 0 }, 2, 6);
    for (int k = 0; k < 2; k++) { const float x = k ? 122.f : 36.f; plate(c, slab(x, 82, 30, 30), PANE, 2.4f, 12); c.hair({ { x + 15, 82 }, { x + 15, 112 } }, 1.6f, 1.6f, rgb(0xF8F8F0)); for (int j = 0; j < 2; j++) plate(c, slab(x + (j ? 31 : -11), 80, 10, 34), { rgb(0x104028), rgb(0x288050), rgb(0x58B078), rgb(0x58B078), 0 }, 1.8f, 5); } plate(c, slab(80, 96, 28, 52), WOODS, 2.6f, 10); c.fill(Oval(102, 124, 2.4f, 2.4f), GOLD);
}
static void signpost(Canvas& c, bool burek) {               // 80 x 112
    c.put(Limb({ { 40, 110 }, { 40, 50 } }, { 3.4f, 3.4f }), CHROME, 2); plate(c, slab(4, 8, 72, 44), burek ? LABEL : NAVY, 2.6f, 10); if (burek) { c.put(Oval(40, 32, 24, 11), BREAD, 1.6f); c.put(Limb({ { 22, 32 }, { 34, 24 }, { 54, 28 }, { 52, 36 }, { 36, 36 } }, { 3, 3, 3, 3 }), { rgb(0x905018), rgb(0xD89040), rgb(0xF8C878), rgb(0xFFE8B0), .4f }, 1); return; }
    c.hair({ { 18, 42 }, { 30, 20 }, { 44, 40 }, { 58, 18 } }, 4, 4, rgb(0xF8F8F8)); c.hair({ { 48, 18 }, { 59, 17 }, { 60, 28 } }, 3, 3, rgb(0xF8F8F8));
}

// ------------------------------------------------------------------ 3. in the bay
static void mattress(Canvas& c, int color) {                // 120 x 50, seen from behind and above; its pillow is far away
    static const Dye A[4] = { { rgb(0x801830), rgb(0xE84868), rgb(0xFF90A0), rgb(0xFFFFFF), .7f }, { rgb(0x104888), rgb(0x3090E0), rgb(0x80C8FF), rgb(0xFFFFFF), .7f }, { rgb(0x906008), rgb(0xF0B820), rgb(0xFFE870), rgb(0xFFFFFF), .7f }, { rgb(0x187048), rgb(0x38C080), rgb(0x98F0B8), rgb(0xFFFFFF), .7f } }; static const Dye W = { rgb(0x9098B8), rgb(0xE8ECF8), rgb(0xFFFFFF), rgb(0xFFFFFF), .7f };
    auto P = [](float u, float v) { return Pt{ 60 + (u - .5f) * (112 - 30 * v), 42 - 32 * v }; }; c.line(Blob({ P(-.02f, -.05f), P(1.02f, -.05f), P(1.02f, 1.05f), P(-.02f, 1.05f) }, 8, false), 4); for (int i = 0; i < 6; i++) { const float u = (i + .5f) / 6; c.put(Limb({ P(u, .02f), P(u, .80f) }, { 10.2f, 7.8f }), i & 1 ? W : A[color], .7f); }
    const Pt a = P(.07f, .90f), b = P(.93f, .90f), v = P(.96f, .06f); c.put(Limb({ a, { 60, a.y - 1 }, b }, { 7, 7.5f, 7 }), A[color], 2); c.put(Oval(v.x + 2, v.y, 3, 3), W, 1);
}
static void jetski(Canvas& c) {                             // 190 x 130, to the right, on 118. He is on holiday and nobody has explained anything to him
    c.put(Limb({ { 74, 40 }, { 66, 66 }, { 92, 80 }, { 100, 98 } }, { 14, 14, 12, 8 }), { rgb(0x604010), rgb(0xE8A020), rgb(0xFFD868), rgb(0xFFFFFF), 0 }, 2.4f); plate(c, { { 10, 88 }, { 60, 84 }, { 106, 74 }, { 132, 70 }, { 182, 96 }, { 160, 116 }, { 30, 118 } }, { rgb(0x105878), rgb(0x28B0D8), rgb(0x90E8FF), rgb(0xFFFFFF), .8f }, 3, 20); c.put(Limb({ { 20, 104 }, { 100, 104 }, { 168, 100 } }, { 4, 4, 2 }), { rgb(0x901850), rgb(0xF040A0), rgb(0xFFA0D0), rgb(0xFFFFFF), .4f }, 1); c.put(Limb({ { 118, 74 }, { 112, 56 }, { 122, 52 } }, { 5, 4, 4 }), TIRE, 2);
    c.put(Limb({ { 70, 84 }, { 98, 78 }, { 104, 96 } }, { 12, 11, 8 }), SKIN, 2.4f); c.put(Blob({ { 60, 36 }, { 84, 32 }, { 90, 54 }, { 86, 74 }, { 60, 74 }, { 54, 54 } }, 14), { rgb(0x903008), rgb(0xF87018), rgb(0xFFB060), rgb(0xFFFFFF), .2f }, 2.6f); c.hair({ { 56, 56 }, { 88, 56 } }, 2, 2, rgb(0x202020)); c.put(Limb({ { 74, 44 }, { 94, 58 }, { 118, 54 } }, { 8, 7, 5.5f }), SKIN, 2.4f); ball(c, 120, 53, 7, 6, SKIN);
    ball(c, 76, 18, 15, 16, SKIN, 2.6f); c.put(Blob({ { 60, 14 }, { 66, 2 }, { 82, 0 }, { 92, 10 }, { 84, 8 }, { 72, 12 }, { 64, 22 } }, 8), { rgb(0x906010), rgb(0xE8C040), rgb(0xFFF090), rgb(0xFFFFFF), .3f }, 2); c.put(Limb({ { 80, 17 }, { 91, 17 } }, { 4, 4 }), BLACK, 1); c.hair({ { 80, 17 }, { 66, 16 } }, 1.4f, 1.4f); c.put(Blob({ { 78, 25 }, { 90, 24 }, { 87, 31 }, { 80, 31 } }, 4), WHITE, 1.4f);
}
static void parasol(Canvas& c) {                            // 160 x 172
    c.put(Limb({ { 80, 170 }, { 80, 30 } }, { 3.6f, 3.6f }), WHITE, 2); const Blob u({ { 4, 62 }, { 26, 28 }, { 80, 6 }, { 134, 28 }, { 156, 62 }, { 130, 54 }, { 106, 62 }, { 80, 54 }, { 54, 62 }, { 30, 54 } }, 24, false); c.put(u, RUBBER, 3); for (int k = -1; k < 2; k += 2) c.fill(Blob({ { 80 + k * 4.f, 8 }, { 80 + k * 24.f, 60 }, { 80 + k * 50.f, 55 } }, 12, false), WHITE, &u);
}

// ------------------------------------------------------------------ 5. in front of the cheese
static void cow(Canvas& c) {                                // 130 x 150, from the front. She was here first
    static const Dye FUR = { rgb(0x9890A0), rgb(0xE8E4E0), rgb(0xFFFFFF), rgb(0xFFFFFF), 0 }, SPOT = { rgb(0x0C080C), rgb(0x2C2024), rgb(0x584448), rgb(0x584448), 0 }; for (int k = 0; k < 2; k++) { c.put(Limb({ { k ? 88.f : 42.f, 96 }, { k ? 90.f : 40.f, 136 } }, { 12, 9 }), FUR, 2.6f); plate(c, slab(k ? 80.f : 30.f, 134, 20, 12), TIRE, 2, 6); }
    const Blob body({ { 65, 34 }, { 102, 46 }, { 112, 78 }, { 100, 112 }, { 65, 120 }, { 30, 112 }, { 18, 78 }, { 28, 46 } }, 40); c.put(body, FUR, 3); c.fill(Oval(34, 70, 20, 24, .3f), SPOT, &body); c.fill(Oval(96, 100, 18, 16), SPOT, &body);
    for (int k = 0; k < 2; k++) { auto X = [&](float x) { return k ? 130 - x : x; }; c.put(Limb({ { X(44), 24 }, { X(30), 14 }, { X(30), 2 } }, { 6, 5, 2 }), CREAM, 2); c.put(Limb({ { X(42), 34 }, { X(22), 34 }, { X(12), 42 } }, { 7, 9, 4 }), k ? SPOT : FUR, 2.4f); }
    const Blob h({ { 65, 18 }, { 88, 24 }, { 90, 50 }, { 84, 72 }, { 65, 78 }, { 46, 72 }, { 40, 50 }, { 42, 24 } }, 24); c.put(h, FUR, 3); c.fill(Oval(84, 38, 14, 18), SPOT, &h); c.put(Oval(65, 74, 25, 15), UDDER, 2.6f); for (int k = 0; k < 2; k++) { c.fill(Oval(k ? 74.f : 56.f, 72, 4, 3.4f), BLACK); ball(c, k ? 79.f : 51.f, 42, 7, 8, WHITE, 1.8f); c.fill(Oval(k ? 77.f : 53.f, 44, 4, 5), BLACK); }
    c.hair({ { 54, 83 }, { 65, 85 }, { 77, 81 } }, 1.8f, 1); c.hair({ { 76, 82 }, { 90, 86 }, { 98, 80 } }, 1.6f, .8f, rgb(0x589030)); c.put(Limb({ { 48, 92 }, { 65, 98 }, { 82, 92 } }, { 3, 3, 3 }), RUBBER, 1.6f); ball(c, 65, 104, 8, 8, GOLD);
}
static void trunkLog(Canvas& c) {                           // 340 x 60, all three lanes
    c.put(Limb({ { 22, 34 }, { 170, 36 }, { 318, 34 } }, { 18, 19, 18 }), WOODS, 3); for (int i = 0; i < 22; i++) c.hair({ { 40.f + i * 12, 22.f + i * 13 % 26 }, { 56.f + i * 12, 23.f + i * 13 % 26 }, { 74.f + i * 12, 21.f + i * 13 % 26 } }, 1.6f, .6f, rgb(i & 1 ? 0x3C2010 : 0xE0A868));
    ball(c, 22, 34, 11, 18, CREAM, 2.6f); for (int i = 1; i < 3; i++) { const Oval r(22, 34, 11 - i * 3.6f, 18 - i * 5.8f); c.line(r, .4f, rgb(0x885024)); c.fill(r, CREAM); } c.put(Limb({ { 230, 22 }, { 240, 6 } }, { 5, 3 }), WOODS, 2); c.put(Oval(246, 6, 8, 4, .4f), LEAF, 1.4f);
}
static void washing(Canvas& c) {                            // 340 x 170: two poles; the underwear hangs at the height of his face
    for (int k = 0; k < 2; k++) c.put(Limb({ { k ? 328.f : 12.f, 166 }, { k ? 328.f : 12.f, 8 } }, { 5, 4.5f }), WOODS, 2.6f); c.hair({ { 12, 14 }, { 170, 24 }, { 328, 14 } }, 1.8f, 1.8f, rgb(0x303038)); auto pin = [&](float x, float y) { c.put(Limb({ { x, y - 4 }, { x, y + 5 } }, { 2, 2 }), CREAM, 1); };
    plate(c, { { 34, 20 }, { 88, 23 }, { 92, 78 }, { 32, 74 } }, FLOWER, 2.4f, 16); for (int i = 0; i < 9; i++) c.fill(Oval(42.f + i % 3 * 18, 34.f + i / 3 * 15, 4, 4), i & 1 ? RUBBER : PLUM); pin(38, 20); pin(84, 23); plate(c, { { 104, 24 }, { 158, 25 }, { 164, 48 }, { 146, 74 }, { 116, 74 }, { 98, 48 } }, WHITE, 2.4f, 14); c.fill(Limb({ { 104, 28 }, { 158, 29 } }, { 3, 3 }), RUBBER); pin(108, 24); pin(154, 25);
    plate(c, { { 178, 25 }, { 198, 25 }, { 200, 36 }, { 222, 36 }, { 224, 24 }, { 244, 22 }, { 250, 80 }, { 172, 82 } }, SHIRT, 2.4f, 14); pin(188, 25); pin(234, 23); for (int k = 0; k < 2; k++) { const float x = 268.f + k * 26; c.put(Limb({ { x, 24 }, { x, 58 }, { x + 9, 66 } }, { 7, 7, 7 }), WHITE, 2.2f); c.fill(Limb({ { x - 6, 34 }, { x + 6, 34 } }, { 1.6f, 1.6f }), RUBBER); pin(x, 20); }
}

// ------------------------------------------------------------------ 6. his mother-in-law. 260 x 400
static void motherInLaw(Canvas& c) {
    for (int k = 0; k < 2; k++) c.put(Limb({ { k ? 160.f : 100.f, 372 }, { k ? 172.f : 88.f, 388 } }, { 14, 12 }), TIRE, 3); c.put(Blob({ { 130, 128 }, { 178, 138 }, { 206, 190 }, { 214, 280 }, { 226, 372 }, { 130, 384 }, { 34, 372 }, { 46, 280 }, { 54, 190 }, { 82, 138 } }, 60), KAFTAN, 3.4f); const Blob apron({ { 90, 214 }, { 170, 214 }, { 192, 350 }, { 130, 362 }, { 68, 350 } }, 40, false); c.put(apron, FLOWER, 2.6f);
    Rng g(5); for (int i = 0; i < 26; i++) { const float x = g.r(78, 184), y = g.r(222, 350); if (apron.at(x, y).d > -8) continue; for (int k = 0; k < 5; k++) c.fill(Oval(x + 4 * cosf(k * TAU / 5), y + 4 * sinf(k * TAU / 5), 3, 3), i & 1 ? RUBBER : PLUM); c.fill(Oval(x, y, 2.4f, 2.4f), LABEL); }
    // one hand on her hip, the other one has the rolling pin
    c.put(Limb({ { 72, 158 }, { 26, 206 }, { 62, 236 } }, { 24, 21, 16 }), KAFTAN, 3); for (int i = 3; i >= 0; i--) c.put(Limb({ { 72, 231.f + i * 6.5f }, { 94 - fabsf(i - 1.5f) * 2, 233.f + i * 6.5f } }, { 5, 4.4f }), SKIN, 1.6f); c.put(Oval(68, 240, 11, 14), SKIN, .1f); c.put(Limb({ { 188, 158 }, { 236, 168 }, { 222, 112 } }, { 24, 21, 15 }), KAFTAN, 3);
    c.put(Limb({ { 240, 104 }, { 152, 30 } }, { 5, 5 }), WOODS, 2.6f); c.put(Limb({ { 204, 74 }, { 170, 45 } }, { 14, 14 }), WOODS, 3); ball(c, 224, 98, 13, 12, SKIN); for (int i = 0; i < 4; i++) c.put(Limb({ { 236.f - i * 5.2f, 103.f - i * 5.6f }, { 226.f - i * 5.2f, 107.f - i * 5.4f } }, { 4.8f, 4.4f }), SKIN, 1.6f); c.put(Limb({ { 212, 104 }, { 204, 94 }, { 208, 84 } }, { 6, 5.6f, 4.6f }), SKIN, 1.8f);
    // the scarf, and a face that has seen what he did
    const Blob scarf({ { 130, 12 }, { 172, 24 }, { 190, 68 }, { 186, 112 }, { 164, 146 }, { 130, 156 }, { 96, 146 }, { 74, 112 }, { 70, 68 }, { 88, 24 } }, 40); c.put(scarf, SCARF, 3.4f); for (int i = 0; i < 16; i++) { const float a = i * TAU / 16; c.fill(Oval(130 + cosf(a) * 52, 82 + sinf(a) * 62, 4.4f, 4.4f), i & 1 ? LABEL : WHITE, &scarf); }
    c.put(Blob({ { 130, 40 }, { 160, 48 }, { 170, 80 }, { 164, 116 }, { 146, 136 }, { 130, 140 }, { 114, 136 }, { 96, 116 }, { 90, 80 }, { 100, 48 } }, 40), SKIN, 2.6f); c.put(Limb({ { 120, 150 }, { 104, 174 } }, { 8, 4 }), SCARF, 2.2f); c.put(Limb({ { 140, 150 }, { 154, 176 } }, { 8, 4 }), SCARF, 2.2f); ball(c, 130, 149, 9, 8, SCARF);
    for (int k = 0; k < 2; k++) { auto X = [&](float x) { return k ? 260 - x : x; }; ball(c, X(113), 80, 11, 10, WHITE, 2); c.fill(Oval(X(117), 82, 4.4f, 5), BLACK); c.put(Limb({ { X(98), 62 }, { X(113), 65 }, { X(125), 74 } }, { 3.5f, 5, 4.5f }), { rgb(0x606068), rgb(0xA0A0A8), rgb(0xE0E0E0), rgb(0xFFFFFF), 0 }, 1.6f); c.hair({ { X(100), 92 }, { X(110), 96 }, { X(120), 93 } }, 1.4f, .4f, rgb(0x9C4A32)); c.hair({ { X(108), 104 }, { X(102), 114 }, { X(105), 124 } }, 1.5f, .4f, rgb(0x9C4A32)); }
    c.put(Blob({ { 130, 78 }, { 138, 92 }, { 146, 104 }, { 130, 110 }, { 114, 104 }, { 122, 92 } }, 12), NOSE, 2); c.fill(Oval(143, 101, 2.6f, 2.4f), BLACK); c.put(Blob({ { 112, 126 }, { 130, 118 }, { 148, 126 }, { 144, 131 }, { 130, 125 }, { 116, 131 } }, 5), MOUTH, 1.8f); for (int i = 0; i < 9; i++) c.hair({ { 114.f + i * 4, 115 }, { 113.f + i * 4, 118 } }, 1, .6f, rgb(0x54444C)); c.fill(Blob(slab(121, 121, 6, 5), 2, false), GOLD);
}

// ------------------------------------------------------------------ 9. at customs
enum Nap { SNORES, STIRS, LOOKS };
static void guard(Canvas& c, Nap m) {                     // 150 x 190 on a plastic chair
    static const Dye CHAIR = { rgb(0x888C98), rgb(0xE8E8E8), rgb(0xFFFFFF), rgb(0xFFFFFF), .2f }; const float nod = m == SNORES ? 12.f : m == STIRS ? 5.f : 0; const bool up = m == LOOKS;
    for (int k = 0; k < 2; k++) c.put(Limb({ { k ? 118.f : 32.f, 120 }, { k ? 126.f : 24.f, 184 } }, { 4.5f, 4 }), CHAIR, 2.2f); plate(c, { { 34, 46 }, { 116, 46 }, { 122, 130 }, { 28, 130 } }, CHAIR, 2.4f, 12);
    for (int k = 0; k < 2; k++) { auto X = [&](float x) { return k ? 150 - x : x; }; c.put(Limb({ { X(56), 126 }, { X(42), 142 }, { X(44), 170 } }, { 17, 16, 11 }), UNIFORM, 2.8f); c.put(Limb({ { X(46), 178 }, { X(34), 182 } }, { 8, 8 }), TIRE, 2.4f); }
    c.put(Blob({ { 75, 56 }, { 102, 62 }, { 114, 96 }, { 108, 132 }, { 75, 140 }, { 42, 132 }, { 36, 96 }, { 48, 62 } }, 34), UNIFORM, 3); c.hair({ { 75, 66 }, { 76, 100 }, { 75, 136 } }, 1.4f, 1.4f, rgb(0x101C38)); for (int i = 0; i < 4; i++) c.fill(Oval(75, 78.f + i * 14, 2.6f, 2.6f), GOLD); c.put(Limb({ { 42, 122 }, { 75, 128 }, { 108, 122 } }, { 4, 4, 4 }), TIRE, 1.4f); c.put(Blob(slab(69, 122, 12, 11), 4, false), GOLD, 1.2f);
    // asleep his hands lie on his belly, awake he points with one of them
    c.put(up ? Limb({ { 110, 74 }, { 136, 88 }, { 130, 58 } }, { 13, 11, 8 }) : Limb({ { 110, 74 }, { 124, 100 }, { 92, 111 } }, { 13, 11, 8 }), UNIFORM, 2.6f); c.put(up ? Limb({ { 40, 74 }, { 26, 100 }, { 44, 116 } }, { 13, 11, 8 }) : Limb({ { 40, 74 }, { 26, 100 }, { 60, 113 } }, { 13, 11, 8 }), UNIFORM, 2.6f);
    if (up) { c.put(Limb({ { 126, 50 }, { 124, 29 } }, { 4.4f, 3.6f }), SKIN, 1.8f); ball(c, 129, 50, 9.5f, 9, SKIN); c.put(Limb({ { 121, 54 }, { 130, 52 } }, { 3.6f, 3.4f }), SKIN, 1.4f); for (int i = 0; i < 2; i++) c.hair({ { 131.f + i * 4, 43 }, { 131.f + i * 4, 49 } }, 1.1f, .8f, rgb(0x9C4A32)); ball(c, 50, 118, 9, 8, SKIN); } else { ball(c, 84, 112, 10, 8.5f, SKIN); ball(c, 67, 115, 10, 8.5f, SKIN); }
    for (int i = 0; i < 3; i++) c.hair({ { up ? 50.f : 70.f, 114.f + i * 3.4f }, { up ? 58.f : 77.f, 114.f + i * 3.4f } }, 1, .7f, rgb(0x9C4A32));
    c.oy -= nod; const Oval skull(75, 34, 23, 25); c.put(skull, SKIN, 3); for (int k = 0; k < 2; k++) c.put(Oval(k ? 99.f : 51.f, 36, 5, 7), SKIN, 2); c.air(75, 52, 26, 12, rgb(0x50505C), .6f, skull); plate(c, { { 48, 14 }, { 56, 2 }, { 94, 2 }, { 102, 14 }, { 97, 22 }, { 53, 22 } }, UNIFORM, 2.6f, 10); c.put(Limb({ { 54, 23 }, { 75, 27 }, { 96, 23 } }, { 3, 4.5f, 3 }), BLACK, 1.4f); c.put(Oval(75, 11, 5, 5), GOLD, 1.2f);
    for (int k = 0; k < 2; k++) { const float x = k ? 85.f : 65.f; if (m == SNORES || (m == STIRS && k)) c.hair({ { x - 6, 33 }, { x, 36 }, { x + 6, 33 } }, 1.8f, 1.4f); else { ball(c, x, 33, 6.5f, 6.5f, WHITE, 1.6f); c.fill(Oval(x + (m == STIRS ? 2 : 0), 34, 2.8f, 2.8f), BLACK); } if (up) c.hair({ { x + (k ? 7 : -7), 25 }, { x + (k ? -5 : 5), 29 } }, 2.4f, 2); }
    ball(c, 75, 40, 7, 6, NOSE, 1.8f); if (m != STIRS) c.put(Oval(75, 56, up ? 7.f : 5.f, up ? 6.f : 4.f), MOUTH, 1.4f); c.put(Limb({ { 58, 49 }, { 75, 46 }, { 92, 49 } }, { 2.5f, 5.5f, 2.5f }), HAIR, 1.6f); if (m == SNORES) c.put(Oval(90, 45, 7, 7), { rgb(0x90C0D8), rgb(0xC0E8F8), rgb(0xF0FFFF), rgb(0xFFFFFF), 1 }, 1); c.oy += nod;
}
static void hound(Canvas& c, int how) {                     // 170 x 120 to the right, on 114. how: 0 and 1 walks, 2 eats
    const float hy = how == 2 ? 34.f : 0; for (int i = 0; i < 4; i++) { const float x = i < 2 ? 34.f + i * 16 : 96.f + (i - 2) * 16, s = how == 2 ? 0 : ((i & 1) != 0) == (how == 1) ? 12.f : -8.f; c.put(Limb({ { x, 66 }, { x + s * .3f, 90 }, { x + s, 108 } }, { 10, 7, 5.5f }), FURS, 2.6f); c.put(Oval(x + s + 3, 110, 8, 4.5f), FURS, 2); }
    c.put(Limb({ { 26, 54 }, { 10, 44 }, { 6, 24 } }, { 6, 5, 2.5f }), FURS, 2.4f); const Blob b({ { 22, 56 }, { 50, 46 }, { 92, 46 }, { 124, 44 }, { 130, 66 }, { 112, 82 }, { 70, 78 }, { 32, 82 } }, 24); c.put(b, FURS, 3); c.air(74, 50, 50, 14, rgb(0x180C08), .9f, b); c.oy -= hy;
    c.put(Limb({ { 116, 60 - hy * .6f }, { 132, 36 } }, { 15, 12 }), FURS, 2.6f); c.put(Limb({ { 112, 48 - hy * .4f }, { 128, 58 - hy * .4f } }, { 4, 4 }), RUBBER, 1.4f); c.put(Blob({ { 122, 18 }, { 140, 14 }, { 150, 24 }, { 168, 32 }, { 166, 42 }, { 146, 46 }, { 128, 44 }, { 120, 32 } }, 14), FURS, 2.8f); for (int k = 0; k < 2; k++) c.put(Blob({ { 124.f + k * 13, 20 }, { 126.f + k * 13, 0 }, { 136.f + k * 11, 16 } }, 6), { rgb(0x180C08), rgb(0x3C2010), rgb(0x70441C), rgb(0x70441C), 0 }, 2.2f);
    ball(c, 166, 33, 5, 4.4f, BLACK, 1); ball(c, 142, 26, 4, 4, LAMPY, 1.4f); c.fill(Oval(143, 27, 1.8f, 2), BLACK); c.hair({ { 164, 42 }, { 152, 42 }, { 146, 38 } }, 1.6f, 1); for (int i = 0; i < 3; i++) c.fill(Blob({ { 152.f + i * 4, 42 }, { 156.f + i * 4, 42 }, { 154.f + i * 4, 47 } }, 2, false), WHITE); c.oy += hy;
}
static void chest(Canvas& c) {                              // 120 x 110, a crate one can hide behind
    plate(c, { { 14, 4 }, { 106, 4 }, { 116, 26 }, { 4, 26 } }, { rgb(0x885024), rgb(0xC88848), rgb(0xF0C080), rgb(0xF0C080), 0 }, 3, 20); plate(c, slab(4, 26, 112, 80), WOODS, 3, 30); for (int i = 1; i < 4; i++) c.hair({ { 6, 26.f + i * 20 }, { 114, 26.f + i * 20 } }, 2, 2, rgb(0x3C2010)); c.put(Limb({ { 12, 100 }, { 108, 32 } }, { 6, 6 }), WOODS, 2); for (int k = 0; k < 2; k++) c.put(Limb({ { k ? 110.f : 10.f, 30 }, { k ? 110.f : 10.f, 102 } }, { 6, 6 }), WOODS, 2); for (int i = 0; i < 4; i++) c.fill(Oval(i & 1 ? 110.f : 10.f, i & 2 ? 96.f : 36.f, 2, 2), CHROME);
}
static void carton(Canvas& c) {                             // 90 x 60, ten packs of ten
    plate(c, { { 12, 2 }, { 78, 2 }, { 88, 16 }, { 2, 16 } }, WHITE, 2.4f, 12); plate(c, slab(2, 16, 86, 40), WHITE, 2.4f, 18); c.fill(Blob({ { 4, 18 }, { 86, 18 }, { 86, 36 }, { 45, 26 }, { 4, 36 } }, 8, false), { rgb(0x900C10), rgb(0xD81820), rgb(0xF05048), rgb(0xFFC0B0), .2f }); for (int i = 0; i < 6; i++) c.hair({ { 20.f + i * 10, 42 }, { 20.f + i * 10, 50 } }, 1.8f, 1.8f, rgb(0x101010)); c.hair({ { 20, 42 }, { 30, 50 } }, 1.8f, 1.8f, rgb(0x101010)); c.put(Limb({ { 45, 3 }, { 45, 15 } }, { 4, 4 }), CARDB, .8f);
}
static void tins(Canvas& c) {                               // 80 x 44, empty, and very loud
    for (int i = 0; i < 3; i++) { const float x = 8.f + i * 23, y = i == 1 ? 6.f : 12.f; plate(c, slab(x, y, 18, 28), i == 1 ? RUBBER : CHROME, 2.2f, 7); c.put(Oval(x + 9, y, 9, 4), CHROME, 1.8f); }
}
}

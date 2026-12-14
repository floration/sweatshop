// layouts.h - the hand-built part of each story level: where the shelves, stalls, pens, houses and exhibits go.
// Everything is laid out in metres around the start (the ball begins at the origin, facing +z). Small things are
// placed near the start and bigger ones further out, so the place opens up as the ball grows. Between and beyond
// them the usual spawner keeps topping the world up with this level's own things.
#pragma once
#include "game.h"

void Game::buildLevel(int lv) {
    SC O = { V(0, 0, 0), 0, 1 };
    auto tower = [&](float x, float z, int n, std::initializer_list<const char*> names, float mul = 1) {   // a stack of things, each standing on the last
        float y = 0; for (int i = 0; i < n; i++) { int t = tid(*(names.begin() + rndi((int)names.size()))); float sc = g_types[t].size * mul; vec3 p = V(x + rnd(-0.05f, 0.05f) * sc, y, z + rnd(-0.05f, 0.05f) * sc);
            addObj(t, p, rnd(-0.3f, 0.3f), sc, M_STILL); objs.back().perched = y > 0; y += g_types[t].height * sc; } };
    auto ringOf = [&](float cx, float cz, float rad, int n, const char* name, float mul = 1, bool face = true) { for (int i = 0; i < n; i++) { float a = i * 2 * PI / n; putI(name, cx + cosf(a) * rad, cz + sinf(a) * rad, face ? -a - PI * 0.5f : 999, mul); } };
    auto fence = [&](float cx, float cz, float w, float d) {   // a rectangle of fence panels (each 2 m)
        for (float x = -w * 0.5f + 1; x < w * 0.5f; x += 2) { putI("fence", cx + x, cz - d * 0.5f, 0); putI("fence", cx + x, cz + d * 0.5f, 0); }
        for (float z = -d * 0.5f + 1; z < d * 0.5f; z += 2) { putI("fence", cx - w * 0.5f, cz + z, PI * 0.5f); putI("fence", cx + w * 0.5f, cz + z, PI * 0.5f); } };
    switch (lv) {
    case 0: {   // the Mayor's desk
        for (int i = 0; i < 9; i++) dec(O, 0, 6, rnd(-1.2f, 1.2f), rnd(-0.6f, 1.6f), 0.21f, 0.297f, 0xFFFFFF, 0x8AB4FF, rnd(-0.6f, 0.6f));
        for (int i = 0; i < 14; i++) { u32 c = mixc(CV[rndi(12)], WHITE, 0.4f); dec(O, 0, 0, rnd(-1.5f, 1.5f), rnd(-1, 2), 0.076f, 0.076f, c, shade(c, 0.9f), rnd(-0.5f, 0.5f)); }
        dec(O, 1, 5, 0.6f, -0.5f, 0.09f, 0.09f, 0x8A5A3A, 0x6A3A2A);   // coffee ring
        sprinkle(0, 0, 0.06f, 0.5f, 70, 0.004f, 0.025f); sprinkle(0, 0, 0.3f, 1.4f, 80, 0.02f, 0.08f); sprinkle(0, 0, 1.0f, 2.8f, 60, 0.06f, 0.3f); sprinkle(0, 0, 2.5f, 5, 30, 0.25f, 0.9f);
        for (int i = 0; i < 8; i++) putI(i & 1 ? "pencil" : "crayon", -0.25f + i * 0.03f, 0.25f, PI * 0.5f);
        putI("computer monitor", 0, 1.3f, 0); putI("keyboard", 0, 0.85f, 0); putI("desk lamp", 0.95f, 1.1f); putI("desk phone", -0.85f, 0.95f, 0.3f); putI("globe", 1.4f, -0.3f);
        putI("trophy", -1.35f, 0.2f); putI("nameplate", 0.3f, 0.55f, 0); putI("in tray", -0.5f, 1.25f, 0); putI("\"VOTE DUCK\" mug", 0.42f, 0.32f); putI("\"WORLD'S BEST DUCK\" mug", -0.6f, -0.3f);
        for (int i = 0; i < 3; i++) putI("stack of papers", -1.0f + i * 0.35f, 1.6f); putI("snow globe", 0.7f, 0.6f); putI("desk plant", -1.6f, 1.2f); putI("calculator", 0.55f, 0.95f, 0.2f);
        putI("office chair", 0, -2.6f); putI("filing cabinet", 2.6f, 2.2f); putI("water cooler", -2.7f, 2.6f); putI("printer", 2.2f, -1.5f);
        tower(-0.35f, 0.6f, 4, { "book" }); tower(0.8f, -0.1f, 3, { "book" });
        break; }
    case 1: {   // petri dish: colonies of germs on jelly
        for (int c = 0; c < 18; c++) { float a = rnd(0, 2 * PI), d = rnd(0.002f, 0.04f); float cx = cosf(a) * d, cz = sinf(a) * d, rad = rnd(0.002f, 0.007f); u32 col = mixc(CV[rndi(12)], 0xFFF0D0, 0.55f);
            dec(O, 1, 7, cx, cz, rad * 2, rad * 2, col, shade(col, 0.85f)); int t = poolPick(rad * 0.02f, rad * 0.4f); if (t < 0) continue;
            for (int i = 0; i < 20; i++) { float aa = rnd(0, 2 * PI), dd = sqrtf(rnd(0, 1)) * rad; putAt(O, t, cx + cosf(aa) * dd, cz + sinf(aa) * dd); } }
        sprinkle(0, 0, 0.0004f, 0.004f, 90, 2e-5f, 2e-4f); sprinkle(0, 0, 0.002f, 0.015f, 130, 1e-4f, 8e-4f); sprinkle(0, 0, 0.01f, 0.045f, 130, 5e-4f, 3e-3f);
        break; }
    case 2: {   // the picnic
        dec(O, 0, 1, 0, 0.7f, 1.7f, 1.4f, 0xFF5A6A, 0xFFF4F4, 0.1f); dec(O, 0, 1, 3.2f, 4.5f, 1.8f, 1.5f, 0x5A8BFF, 0xF4F8FF, -0.4f); dec(O, 0, 1, -4, 3, 1.6f, 1.4f, 0xFFD040, 0xFFFFF0, 0.5f);
        sprinkle(0, 0.7f, 0.05f, 0.7f, 60, 0.01f, 0.12f); sprinkle(3.2f, 4.5f, 0, 0.8f, 30, 0.02f, 0.2f); sprinkle(-4, 3, 0, 0.8f, 30, 0.02f, 0.2f);
        putI("picnic basket", 0.55f, 1.0f); putI("thermos", -0.5f, 1.1f); putI("cake", 0, 0.75f); putI("frisbee", 1.2f, -0.6f);
        for (int i = 0; i < 24; i++) putI("ant", 1.0f + i * 0.05f, -0.4f - i * 0.03f + sinf(i * 0.7f) * 0.04f, 2.4f, 1, M_WALK);
        sprinkle(0, 0, 0.8f, 4, 80, 0.02f, 0.12f); sprinkle(0, 0, 2, 10, 70, 0.08f, 0.45f); sprinkle(0, 0, 6, 20, 50, 0.3f, 1.4f);
        for (int i = 0; i < 4; i++) { float a = i * 1.57f + 0.6f; int t = putI("picnic table", cosf(a) * 7, sinf(a) * 7 + 3, a); stock(t, { 0.43f }, 0.45f, 5, 0.04f, 0.3f, false, true); }
        for (int i = 0; i < 3; i++) { int t = putI("red folding table", -9 + i * 9.0f, -6, 0); stock(t, { 0.39f }, 0.4f, 4, 0.04f, 0.3f, false, true); }
        dec(O, 1, 3, 10, -8, 10, 10, 0x6EC8FF, 0xF4DCA0); for (int i = 0; i < 5; i++) putI("rubber duck", 10 + rnd(-3, 3), -8 + rnd(-3, 3), 999, 3);
        for (int i = 0; i < 14; i++) { float a = rnd(0, 2 * PI), d = rnd(14, 26); putI("tree", cosf(a) * d, sinf(a) * d); }
        for (int i = 0; i < 6; i++) { float a = rnd(0, 2 * PI), d = rnd(10, 20); putI("bench", cosf(a) * d, sinf(a) * d, -a); }
        sprinkle(0, 0, 15, 40, 40, 1, 5);
        break; }
    case 3: {   // grandma's kitchen
        int tb = putI("kitchen table", 0, 1.8f, 0); stock(tb, { 0.556f }, 0.6f, 6, 0.04f, 0.35f, false, true);
        { const char* CH[3] = { "orange kitchen chair", "teal kitchen chair", "white kitchen chair" }; for (int i = 0; i < 4; i++) { float a = i * 1.57f; putI(CH[i % 3], cosf(a) * 1.3f, 1.8f + sinf(a) * 0.85f, -a + PI * 0.5f); } }
        sprinkle(0, 0, 0.05f, 1.2f, 130, 0.004f, 0.045f); sprinkle(0, 0, 0.6f, 3.5f, 110, 0.02f, 0.3f);   // plenty of crumbs to get going
        for (int i = 0; i < 4; i++) { int t = putI("kitchen counter", -3.6f + i * 2.4f, 5.4f, PI); stock(t, { 0.445f }, 0.3f, 4, 0.05f, 0.45f, false, true); }
        for (int i = 0; i < 3; i++) { int t = putI("kitchen counter", -5.4f, 3.6f - i * 2.4f, PI * 0.5f); stock(t, { 0.445f }, 0.3f, 4, 0.05f, 0.45f, false, true); }
        for (int i = 0; i < 3; i++) { int t = putI("kitchen counter", 5.4f, 3.6f - i * 2.4f, -PI * 0.5f); stock(t, { 0.445f }, 0.3f, 4, 0.05f, 0.45f, false, true); }
        putI("teal fridge", 6.2f, 6.0f, PI); putI("white oven", -6.2f, 6.0f, PI); putI("red oven", -1.2f, 6.6f, PI);
        putI("pig cookie jar", -2, 3.5f); putI("duck cookie jar", 2.5f, 3.2f); putI("red stand mixer", -3.0f, 0.5f); putI("blue toaster", 3, -0.4f);
        sprinkle(0, 0, 2.5f, 8, 50, 0.2f, 0.9f); sprinkle(0, 0, 7, 16, 30, 0.8f, 2.2f);
        break; }
    case 4: {   // the Mega Market
        sprinkle(0, 0, 0.3f, 2.5f, 60, 0.02f, 0.12f);
        for (int i = 0; i < 4; i++) for (int j = 0; j < 2; j++) { int t = putI("produce stand", -4.5f + i * 3.0f, 2.2f + j * 3.2f, 0); stock(t, { 0.41f }, 0.44f, 7, 0.03f, 0.35f, false, true); }
        { const char* SH[4] = { "orange grocery shelf", "green grocery shelf", "purple grocery shelf", "black grocery shelf" };
          for (int a = 0; a < 6; a++) for (int k = 0; k < 8; k++) { int t = putI(SH[(a + k / 3) % 4], -10 + a * 4.0f, 12 + k * 2.35f, PI * 0.5f); stock(t, { SHELF_Y[0], SHELF_Y[1], SHELF_Y[2], SHELF_Y[3] }, SHELF_D, 4, 0.06f, 0.4f); } }
        for (int i = 0; i < 7; i++) { int t = putI("freezer case", -8 + i * 2.6f, 9.0f, 0); stock(t, { 0.37f }, 0.4f, 4, 0.05f, 0.3f, false, true); }
        for (int i = 0; i < 5; i++) { int t = putI("checkout counter", -8 + i * 4.0f, 34, 0); stock(t, { 0.41f }, 0.3f, 3, 0.05f, 0.3f, false, true); putI("person", -8 + i * 4.0f + 0.4f, 35.2f, PI); }
        sprinkleT(0, 18, 2, 18, 14, { "teal shopping cart", "purple shopping cart", "white shopping cart", "brown shopping cart" }); sprinkleT(0, 10, 1, 14, 10, { "red shopping basket", "green shopping basket", "pink shopping basket" });
        for (int i = 0; i < 6; i++) putI("price sign", -10 + i * 4.0f + 2, 10.5f, 0);
        sprinkleT(0, 20, 3, 18, 18, { "person", "jogger", "mom with a stroller", "grandpa", "toddler" }, 1, M_WALK);
        dec(O, 0, 2, 0, 50, 80, 18, 0x6A6A84, 0xFFD040); for (int i = 0; i < 16; i++) putI(i % 3 ? "car" : "red sedan", -36 + i * 4.8f, 44 + (i & 1) * 12.0f, PI * 0.5f);
        sprinkle(0, 0, 25, 60, 60, 1.5f, 8);
        break; }
    case 5: {   // the toy box
        dec(O, 1, 5, 0, 0.5f, 2.6f, 2.6f, 0xFFE0F0, 0xC8E8FF);
        sprinkle(0, 0, 0.2f, 1.5f, 60, 0.01f, 0.08f);
        tower(0.7f, 0.9f, 6, { "A block", "B block", "C block", "K block", "Z block", "Q block" }); tower(-0.8f, 1.2f, 5, { "D block", "U block", "C block", "K block" }); tower(0.2f, 2.0f, 8, { "M block", "O block", "P block", "S block" });
        { const char* TS[4] = { "yellow toy shelf", "teal toy shelf", "pink toy shelf", "brown toy shelf" }; for (int i = 0; i < 5; i++) { int t = putI(TS[i % 4], -5.6f + i * 2.8f, 4.5f, PI); stock(t, { SHELF_Y[0], SHELF_Y[1], SHELF_Y[2], SHELF_Y[3] }, SHELF_D, 4, 0.04f, 0.3f, false); } }
        putI("toy chest", -3, 2); putI("bunk bed", 4.5f, -2, 0.4f); putI("dollhouse", -4, -1.5f, 0.8f); putI("rocking horse", 2.5f, 2.6f); putI("pink beanbag chair", -2.2f, -3); putI("blue beanbag chair", 3, -4.5f);
        sprinkle(0, 0, 1, 4.5f, 80, 0.05f, 0.35f); sprinkle(0, 0, 3, 9, 50, 0.3f, 1.3f); sprinkle(0, 0, 8, 16, 30, 1, 2.5f);
        break; }
    case 6: {   // under the sea
        sprinkle(0, 0, 0.2f, 2, 50, 0.015f, 0.1f);
        for (int c = 0; c < 9; c++) { float a = c * 0.7f + 0.3f, d = rnd(1.2f, 5); float cx = cosf(a) * d, cz = sinf(a) * d + 1; int t = poolPick(0.15f, 0.5f); for (int i = 0; i < 8; i++) if (t >= 0) putAt(O, t, cx + rnd(-0.8f, 0.8f), cz + rnd(-0.8f, 0.8f)); }
        sprinkle(0, 0, 0.6f, 6, 70, 0.04f, 0.4f); sprinkle(0, 0, 4, 16, 70, 0.3f, 2);
        for (int i = 0; i < 46; i++) { float a = rnd(0, 2 * PI), d = rnd(11, 16); putI("kelp", cosf(a) * d, sinf(a) * d); }
        putI("shipwreck", 0, 42, 0.4f); for (int i = 0; i < 5; i++) putI("treasure chest", rnd(-10, 10), 34 + rnd(-6, 6)); putI("sunken statue", -16, 26); putI("anchor", 8, 30, 0.3f); putI("anchor", -6, 22);
        putI("yellow submarine", 22, 34, 0, 1, M_FLY); putI("blue whale", -40, 60, 0, 1, M_FLY); putI("humpback whale", 45, 50, 0, 1, M_FLY); putI("orca", -25, 35, 0, 1, M_FLY);
        sprinkle(0, 0, 14, 60, 70, 2, 16);
        break; }
    case 7: {   // the convention center
        sprinkle(0, 0, 0.2f, 2, 50, 0.01f, 0.08f);
        { const char* FT[4] = { "red folding table", "lime folding table", "blue folding table", "white folding table" };
          for (int side = -1; side <= 1; side += 2) for (int k = 0; k < 11; k++) { int t = putI(FT[(k + side + 2) % 4], side * 1.6f, 1 + k * 2.0f, PI * 0.5f); stock(t, { 0.39f }, 0.4f, 4, 0.02f, 0.25f, false, true); } }
        for (int side = -1; side <= 1; side += 2) for (int k = 0; k < 6; k++) putI(std::string(std::string(CN[(k * 5 + side + 12) % 12]) + " merch booth").c_str(), side * 5.0f, 2 + k * 4.5f, side > 0 ? -PI * 0.5f : PI * 0.5f);
        for (int side = -1; side <= 1; side += 2) for (int k = 0; k < 7; k++) { int t = putI("blue folding table", side * 12.0f, k * 4.0f, PI * 0.5f); stock(t, { 0.39f }, 0.4f, 4, 0.05f, 0.4f, false, true); }
        sprinkle(0, 0, 2, 24, 40, 1.5f, 1.9f, M_WALK);
        putI("blue stage", 0, 42, PI); putI("white jumbo screen", 0, 47, PI); putI("giant statue of Captain Cosmos", -20, 30, PI); putI("giant statue of The Honkinator", 20, 30, PI);
        putI("red giant mech", -26, 10, PI * 0.5f); putI("green giant mech", 26, 12, -PI * 0.5f);
        for (int i = 0; i < 6; i++) putI("blue arcade cabinet", -18 + i * 0.9f, -8, 0); for (int i = 0; i < 3; i++) putI("white claw machine", 14 + i * 1.2f, -8, 0);
        sprinkle(0, 0, 1, 10, 70, 0.08f, 0.6f); sprinkle(0, 0, 25, 60, 40, 3, 20);
        break; }
    case 8: {   // the farm
        { const char* CR[6] = { "cabbage", "pumpkin", "lettuce", "carrot", "corn", "cauliflower" }; for (int row = 0; row < 8; row++) { dec(O, 0, 7, 0, 1.2f + row * 1.0f, 9, 0.6f, 0x8A6A44, 0x6A4A2A); for (int i = 0; i < 14; i++) putI(CR[row % 6], -4.2f + i * 0.65f, 1.2f + row * 1.0f, 999); } }
        sprinkle(0, 0, 0.3f, 3, 50, 0.03f, 0.2f);
        putI("chicken coop", -7, 3, 0.5f); for (int i = 0; i < 10; i++) putI(i % 3 ? "hen" : "chick", -7 + rnd(-3, 3), 3 + rnd(-3, 3), 999, 1, M_WALK);
        fence(12, 12, 14, 12); for (int i = 0; i < 6; i++) putI(i & 1 ? "brown cow" : "holstein cow", 12 + rnd(-5, 5), 12 + rnd(-4, 4));
        fence(-13, 13, 12, 10); for (int i = 0; i < 8; i++) putI(i & 1 ? "fluffy sheep" : "black sheep", -13 + rnd(-4, 4), 13 + rnd(-3, 3));
        dec(O, 1, 7, 13, -6, 8, 8, 0x8A5A3A, 0x6A4028); for (int i = 0; i < 6; i++) putI(i & 1 ? "spotted pig" : "mud pig", 13 + rnd(-3, 3), -6 + rnd(-3, 3));
        putI("barn", 0, 24, PI); putI("grain silo", 9, 26); putI("farmhouse", -15, 28, 0.4f); putI("water tower", 22, 32); putI("combine harvester", -20, 8, 0.5f); putI("tractor", 6, -6, 1.2f);
        for (int i = 0; i < 8; i++) putI(i & 1 ? "hay bale" : "round hay bale", rnd(-20, 20), rnd(16, 30));
        for (int i = 0; i < 4; i++) putI(i & 1 ? "chestnut horse" : "white horse", -24 + rnd(-4, 4), 20 + rnd(-4, 4));
        sprinkle(0, 0, 3, 18, 80, 0.2f, 2.5f); sprinkle(0, 0, 25, 80, 50, 3, 25);
        break; }
    case 9: {   // the suburbs
        dec(O, 0, 2, 6, 60, 12, 220, 0x6A6A84, 0xFFD040, 0); dec(O, 0, 2, 6, 40, 220, 12, 0x6A6A84, 0xFFD040, 0);
        sprinkle(0, 0, 0.3f, 3, 60, 0.02f, 0.3f);
        { static const char* HS[6] = { "cottage", "bungalow", "two-storey house", "a-frame house", "townhouse", "ranch house" };
          for (int k = 0; k < 9; k++) for (int side = -1; side <= 1; side += 2) { float hx = 6 + side * 17.0f, hz = -20 + k * 17.0f; if (fabsf(hz - 40) < 9) continue;
              std::string nm = std::string(CN[rndi(12)]) + " " + HS[rndi(6)]; putI(nm.c_str(), hx, hz, side > 0 ? -PI * 0.5f : PI * 0.5f);
              putI("mailbox", 6 + side * 8.5f, hz + 3, 0); sprinkle(6 + side * 11.0f, hz, 0, 4, 6, 0.2f, 2); } }
        { static const char* CT[4] = { "hatchback", "sedan", "minivan", "station wagon" }; for (int i = 0; i < 14; i++) { std::string nm = std::string(CN[rndi(12)]) + " " + CT[rndi(4)]; putI(nm.c_str(), 6 + (i & 1 ? 2.5f : -2.5f), -10 + i * 10.0f, i & 1 ? PI : 0, 1, i % 3 == 0 ? M_DRIVE : M_STILL); } }
        for (int i = 0; i < 12; i++) putI((std::string(GNOMES[i]) + " the garden gnome").c_str(), rnd(-12, -3), rnd(-5, 15));
        sprinkleT(6, 40, 3, 40, 18, { "corgi", "poodle", "dachshund", "pug", "beagle", "tabby cat", "ginger cat", "squirrel" }, 1, M_WALK);
        sprinkleT(6, 40, 3, 40, 12, { "kid with a balloon", "kid in a cape", "jogger", "dog walker", "mail carrier", "grandma" }, 1, M_WALK);
        dec(O, 1, 3, -40, 40, 18, 18, 0x6EC8FF, 0xF4DCA0); for (int i = 0; i < 10; i++) { float a = rnd(0, 2 * PI); putI("tree", -40 + cosf(a) * rnd(12, 18), 40 + sinf(a) * rnd(12, 18)); }
        sprinkle(0, 0, 3, 30, 90, 0.3f, 4); sprinkle(0, 0, 40, 120, 60, 6, 60);
        break; }
    case 10: {  // the dinosaur museum
        sprinkle(0, 0, 0.3f, 3, 50, 0.03f, 0.25f);
        { const char* TS[4] = { "yellow toy shelf", "teal toy shelf", "pink toy shelf", "brown toy shelf" }; for (int i = 0; i < 4; i++) { int t = putI(TS[i], -4.5f + i * 3.0f, -3.5f, 0); stock(t, { SHELF_Y[0], SHELF_Y[1], SHELF_Y[2], SHELF_Y[3] }, SHELF_D, 3, 0.05f, 0.35f, false); } }
        putI("museum guard", 2.5f, 1.5f, PI, 1, M_STILL); putI("museum bench", -2, 3, 0); putI("info plaque", 1.5f, 4);
        { static const char* DN[] = { "compsognathus", "velociraptor", "protoceratops", "dodo", "pachycephalosaurus", "kentrosaurus", "styracosaurus", "dilophosaurus", "gallimimus", "ankylosaurus", "carnotaurus",
              "triceratops", "stegosaurus", "allosaurus", "maiasaura", "parasaurolophus", "iguanodon", "therizinosaurus", "pterodactyl", "edmontosaurus", "quetzalcoatlus", "tyrannosaurus", "spinosaurus", "apatosaurus", "brachiosaurus", "diplodocus" };
          float z = 6; for (int i = 0; i < 26; i++) { const char* n = DN[i]; std::string sk = strcmp(n, "dodo") ? std::string(n) + " skeleton" : "dodo"; int t = tid(sk.c_str()); float sz = g_types[t].size;
              float x = (i & 1) ? sz * 0.5f + 3 : -sz * 0.5f - 3; z += sz * 0.45f + 2; putI(sk.c_str(), x, z, (i & 1) ? -PI * 0.5f : PI * 0.5f); dec(O, 1, 0, x, z, sz * 1.25f, sz * 1.25f, 0xE8E0D0, 0xC02040);
              putI("info plaque", x * 0.4f, z, 0); if (i % 3 == 0) putI(i % 2 ? "velvet rope" : "display case", (i & 1) ? 2 : -2, z + 1); } }
        for (int i = 0; i < 8; i++) { int t = putI("museum plinth", (i & 1) ? -9 : 9, 2 + i * 1.0f * 4, 0); stock(t, { 0.32f }, 1, 2, 0.3f, 1.2f, false, true); }
        putI("woolly mammoth", -14, 8, 0.5f); putI("giant sloth", 15, 6, -0.5f); putI("sabertooth cat", -10, 16); putI("totem of ducks", 0, 2.5f * 0 + 70);
        sprinkle(0, 0, 2, 14, 70, 0.2f, 2); sprinkle(0, 0, 14, 60, 60, 2, 20);
        break; }
    case 11: {  // the beach
        dec(O, 0, 3, 0, 110, 500, 120, 0x5EC8FF, 0xFFFFFF);
        for (int i = 0; i < 9; i++) { u32 c = CV[rndi(12)]; dec(O, 0, 4, rnd(-12, 12), rnd(-3, 14), 1, 2, c, 0xFFFFFF, rnd(-0.5f, 0.5f)); }
        sprinkle(0, 0, 0.3f, 3, 60, 0.03f, 0.3f);
        for (int i = 0; i < 9; i++) putI("beach umbrella", rnd(-14, 14), rnd(-2, 16));
        for (int i = 0; i < 10; i++) putI(i & 1 ? "sandcastle" : "red sand bucket", rnd(-10, 10), rnd(-6, 10));
        for (int i = 0; i < 8; i++) putI("beach hut", -28 + i * 8.0f, -16, 0); for (int i = 0; i < 4; i++) putI("lifeguard tower", -36 + i * 24.0f, 36, PI);
        for (int i = 0; i < 14; i++) putI("palm tree", rnd(-60, 60), rnd(-34, -22));
        putI("giant sandcastle", 12, 22); for (int i = 0; i < 12; i++) putI("seagull", rnd(-20, 20), rnd(-5, 25), 999, 1, M_WALK);
        for (int i = 0; i < 10; i++) putI(i % 3 == 0 ? "sailboat" : i % 3 == 1 ? "rowboat" : "jet ski", rnd(-60, 60), rnd(55, 140));
        putI("banana boat", 18, 60, 0.4f); putI("pirate ship", -40, 150, 0.3f);
        sprinkle(0, 0, 2, 25, 90, 0.2f, 3); sprinkle(0, 0, 25, 90, 60, 3, 40);
        break; }
    case 12: {  // the theme park
        dec(O, 0, 0, 0, 40, 10, 110, 0xF0DCB0, 0xE0C898); dec(O, 1, 5, 0, 70, 70, 70, 0xFFE0A0, 0xFFC8D8);
        sprinkle(0, 0, 0.5f, 6, 70, 0.1f, 1.2f);
        for (int i = 0; i < 6; i++) { static const char* ST[6] = { "cotton candy stand", "popcorn cart", "corn dog stand", "snow cone cart", "churro cart", "ticket booth" }; putI(ST[i], (i & 1) ? 7 : -7, 6 + i * 5.0f, (i & 1) ? -PI * 0.5f : PI * 0.5f); }
        { static const char* RI[] = { "carousel", "teacup ride", "swing ride", "pirate ship ride", "haunted house", "fun house", "giant slide", "teacup ride", "bumper car", "ring toss game" };
          for (int i = 0; i < 10; i++) { float a = i * 2 * PI / 10; putI(RI[i], cosf(a) * 32, 70 + sinf(a) * 32, -a); } }
        for (int i = 0; i < 6; i++) { float a = i * 2 * PI / 6 + 0.3f; putI("roller coaster loop", cosf(a) * 110, 120 + sinf(a) * 90, -a); }
        putI("drop tower", 70, 160); putI("ferris wheel", 0, 170, 0); putI("castle", 0, 290, PI);
        for (int i = 0; i < 8; i++) { static const char* MA[8] = { "Chompy the Hot Dog", "Mister Fizz the Soda", "Twirly the Cotton Candy", "Sir Loopy the Coaster", "Princess Popcorn", "Captain Churro", "Benny the Bumper Car", "Dizzy the Teacup" }; putI(MA[i], rnd(-20, 20), rnd(10, 80), 999, 1, M_WALK); }
        sprinkle(0, 0, 3, 40, 80, 1, 12, M_WALK); sprinkle(0, 0, 30, 150, 80, 8, 60); sprinkle(0, 0, 150, 400, 50, 40, 300);
        break; }
    case 13: {  // downtown
        for (int i = -10; i <= 10; i++) { dec(O, 0, 2, 0, i * 70.0f + 35, 1500, 16, 0x5A5A70, 0xFFD040); dec(O, 0, 2, i * 70.0f + 35, 0, 1500, 16, 0x5A5A70, 0xFFD040, PI * 0.5f); }
        sprinkle(0, 0, 1, 10, 70, 0.2f, 2.5f); putI("hot dog cart", 4, 3); for (int i = 0; i < 12; i++) putI("pigeon", rnd(-6, 6), rnd(-6, 8), 999, 1, M_WALK);
        for (int bx = -6; bx <= 6; bx++) for (int bz = -6; bz <= 6; bz++) { float cx = bx * 70.0f, cz = bz * 70.0f; float d = sqrtf(cx * cx + cz * cz);
            if (d < 40) continue; int n = d < 120 ? 3 : 2;   // buildings get bigger block by block away from the start
            for (int k = 0; k < n; k++) { float x = cx + rnd(-20, 20), z = cz + rnd(-20, 20);
                if (d < 160) { int t = poolPick(4, 12); if (t >= 0) putAt(O, t, x, z, 0); }
                else if (d < 330) { int t = poolPick(12, 45); if (t >= 0) putAt(O, t, x, z, 0); }
                else if (k == 0 && (bx + bz) % 2 == 0) { int t = poolPick(30, 120); if (t >= 0) putAt(O, t, x, z, 0); } } }
        for (int i = 0; i < 30; i++) { bool alongZ = i & 1; float lane = (rndi(21) - 10) * 70.0f + 35 + (alongZ ? 4 : -4); float p = rnd(-500, 500);
            static const char* VV[] = { "taxi", "police car", "city bus", "double-decker bus", "delivery van", "garbage truck", "hot dog truck", "taco truck" };
            if (alongZ) putI(VV[rndi(8)], lane, p, 0, 1, M_DRIVE); else putI(VV[rndi(8)], p, lane, PI * 0.5f, 1, M_DRIVE); }
        putI("suspension bridge", 0, 800, PI * 0.5f); putI("stadium", -420, 420); putI("skyscraper", 300, 300); putI("Quackmore Tower", -200, -250);
        sprinkle(0, 0, 8, 120, 80, 2, 20); sprinkle(0, 0, 400, 2000, 60, 100, 1500);
        break; }
    case 14: {  // the moon and beyond
        for (int i = 0; i < 26; i++) { float a = rnd(0, 2 * PI), d = sqrtf(rnd(0, 1)) * 30000; float rr = expf(rnd(logf(80.0f), logf(6000.0f))); dec(O, 1, 5, cosf(a) * d, sinf(a) * d, rr, rr, 0xA8A8B8, 0x8A8A9A); }
        sprinkle(0, 0, 150, 2500, 80, 20, 600); sprinkle(0, 0, 1500, 20000, 80, 400, 1.2e4f); sprinkle(0, 0, 1e4f, 2e5f, 70, 5e3f, 1.5e5f);
        sprinkle(0, 0, 1e5f, 2e6f, 60, 5e4f, 1.5e6f); sprinkle(0, 0, 1e6f, 2e7f, 50, 4e5f, 6e6f); sprinkle(0, 0, 8e6f, 6e7f, 40, 3e6f, 1.4e8f);
        { int t = putI("gold statue of Councillor Goose", 0, 1.2e7f, PI); if (t >= 0) objs[t].gold = true; }
        break; }
    }
}

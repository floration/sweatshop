// wagon_art.h - the pictures of The Wagon Queen. The game is 320 x 200 dots, shown twice as large. Every picture is drawn with the
// brushes of cardbacks.h (area, disc, path, shadeOf): flat colors, ordered dithering, no gradients. The upper WG_PH lines are the picture.
#pragma once

static const int WG_W = 320, WG_H = 200, WG_PH = 108, WG_ROAD = 92;   // WG_ROAD: where the wheels stand
static const u32 WG_NIGHTSKY = 0x0C1030;

static void wgRect(int x, int y, int w, int h, u32 fill, u32 edge) { fillB(x, y, w, h, edge); fillB(x + 1, y + 1, w - 2, h - 2, fill); }
// Letters of 3 x 5 dots, for signs and for the side of the car. big: the size of one dot
static bool wgFlip = false;
static int wgLetters(int x, int y, const char* s, u32 c, int big = 1) {
    static const struct { char c; const char* r[5]; } L[] = {
        { 'A', { ".#.", "#.#", "###", "#.#", "#.#" } }, { 'B', { "##.", "#.#", "##.", "#.#", "##." } }, { 'C', { ".##", "#..", "#..", "#..", ".##" } }, { 'D', { "##.", "#.#", "#.#", "#.#", "##." } },
        { 'E', { "###", "#..", "##.", "#..", "###" } }, { 'F', { "###", "#..", "##.", "#..", "#.." } }, { 'G', { ".##", "#..", "#.#", "#.#", ".##" } }, { 'H', { "#.#", "#.#", "###", "#.#", "#.#" } }, { 'I', { "#", "#", "#", "#", "#" } },
        { 'K', { "#.#", "#.#", "##.", "#.#", "#.#" } }, { 'L', { "#..", "#..", "#..", "#..", "###" } }, { 'M', { "#...#", "##.##", "#.#.#", "#...#", "#...#" } }, { 'N', { "#..#", "##.#", "#.##", "#..#", "#..#" } }, { 'O', { ".#.", "#.#", "#.#", "#.#", ".#." } },
        { 'P', { "##.", "#.#", "##.", "#..", "#.." } }, { 'Q', { ".##.", "#..#", "#..#", "#.#.", ".#.#" } }, { 'R', { "##.", "#.#", "##.", "#.#", "#.#" } }, { 'S', { ".##", "#..", ".#.", "..#", "##." } }, { 'T', { "###", ".#.", ".#.", ".#.", ".#." } },
        { 'U', { "#.#", "#.#", "#.#", "#.#", "###" } }, { 'V', { "#.#", "#.#", "#.#", "#.#", ".#." } }, { 'W', { "#...#", "#...#", "#.#.#", "##.##", "#...#" } }, { 'X', { "#.#", "#.#", ".#.", "#.#", "#.#" } }, { 'Y', { "#.#", "#.#", ".#.", ".#.", ".#." } },
        { '1', { ".#", "##", ".#", ".#", ".#" } }, { '2', { "##.", "..#", ".#.", "#..", "###" } }, { '4', { "#.#", "#.#", "###", "..#", "..#" } }, { '$', { ".##", "##.", ".#.", ".##", "##." } }, { '\'', { "#", "#", ".", ".", "." } }, { '!', { "#", "#", "#", ".", "#" } } };
    int ends = x;                                           // for a picture that gets turned over: the letters are turned over first
    if (wgFlip) { wgFlip = false; const Box o = SF->c; SF->c = { 0, 0, 0, 0 }; ends = wgLetters(x, y, s, 0, big) - big; SF->c = o; wgFlip = true; }
    const int left = x;
    for (; *s; s++) {
        if (*s == ' ') { x += 3 * big; continue; }
        for (auto& l : L) if (l.c == *s) {
            const int w = (int)strlen(l.r[0]);
            for (int j = 0; j < 5; j++) for (int i = 0; i < w; i++) if (l.r[j][i] == '#') {
                const int px = x + i * big;
                fillB(wgFlip ? left + ends - px - big : px, y + j * big, big, big, c);
            }
            x += (w + 1) * big;
        }
    }
    return x;
}
static int wgWide(const char* s, int big = 1) { const Box o = SF->c; SF->c = { 0, 0, 0, 0 }; const int w = wgLetters(0, 0, s, 0, big); SF->c = o; return w - big; }
static void wgSign(int cx, int y, const char* s, u32 board, u32 ink, int post, int big = 1) {   // on two posts that are so long
    const int w = wgWide(s, big) + 8; if (post) { fillB(cx - w / 3, y + 8, 2, post, 0x5A4028); fillB(cx + w / 3 - 1, y + 8, 2, post, 0x5A4028); }
    wgRect(cx - w / 2, y, w, 5 * big + 6, board, 0x201810); wgLetters(cx - w / 2 + 4, y + 3, s, ink, big);
}

// ------------------------------------------------------------------ the family
static u32 wgHair(int who) { static const u32 H[] = { 0x4A2C14, 0xB05020, 0xE8C858, 0x201818, 0xC8C8D0 }; return H[who]; }
static void wgHead(float x, float y, float r, int who, bool ill, bool sad) {   // from the side, looking to the right
    const u32 skin = ill ? 0xA8C878 : 0xF0B888; disc(x, y, r, r * 1.1f, wgHair(who)); disc(x + r * .3f, y + r * .2f, r * .78f, r * .9f, skin);
    const int px = std::max(1, (int)(r / 4)); fillB((int)(x + r * .55f), (int)(y - r * .05f), px, px + (r > 6), 0x181010); fillB((int)(x + r * .98f), (int)(y + r * .2f), px + 1, px, skin);
    if (who == 0) { fillB((int)(x + r * .35f), (int)(y + r * .45f), (int)(r * .7f), std::max(1, px), 0x4A2C14); fillB((int)(x - r), (int)(y - r * 1.05f), (int)(r * 2), (int)(r * .6f), 0xD04838); fillB((int)(x + r * .5f), (int)(y - r * .6f), (int)(r * .9f), std::max(1, px), 0xA02818); }   // the mustache, and the cap
    else if (r > 6) fillB((int)(x + r * .45f), (int)(y + r * (sad ? .62f : .55f)), (int)(r * .45f), 1, 0xA04838);
}
// The portrait on the page about the family: from the front
static void wgFace(int x, int y, int who, const WgPerson& p) {
    wgRect(x, y, 26, 26, p.alive ? 0x9CC8E0 : 0x686870, 0x101010); ClipTo k(meet(SF->c, { x + 1, y + 1, 24, 24 }));
    if (!p.alive) { disc(x + 13.f, y + 13.f, 7, 7, 0x9898A0); fillB(x + 6, y + 13, 15, 12, 0x9898A0); fillB(x + 12, y + 10, 2, 9, 0x585860); fillB(x + 9, y + 12, 8, 2, 0x585860); return; }
    const u32 skin = p.ill ? 0xA8C878 : 0xF0B888, hair = wgHair(who); static const u32 SHIRT[] = { 0xE8E0C0, 0xD86890, 0x3878C8, 0xE8A030, 0x7858A8 };
    fillB(x + 5, y + 21, 17, 5, SHIRT[who]); disc(x + 13.f, y + 12.f, 8, 9, hair); if (who == 3) fillB(x + 5, y + 10, 17, 12, hair); disc(x + 13.f, y + 14.f, 6.4f, 7.4f, skin); fillB(x + 11, y + 20, 5, 2, skin);
    if (who == 2) fillB(x + 7, y + 7, 13, 2, hair); if (who == 4) { fillB(x + 7, y + 11, 6, 5, 0x404040); fillB(x + 14, y + 11, 6, 5, 0x404040); fillB(x + 8, y + 12, 4, 3, 0xD0E8F0); fillB(x + 15, y + 12, 4, 3, 0xD0E8F0); }
    fillB(x + 9, y + 13, 2, 2, 0x101010); fillB(x + 16, y + 13, 2, 2, 0x101010); fillB(x + 13, y + 15, 1, 2, 0xC88058);
    if (who == 0) { fillB(x + 9, y + 17, 9, 2, hair); fillB(x + 5, y + 3, 17, 5, 0xD04838); fillB(x + 5, y + 8, 17, 1, 0xA02818); }
    if (p.hp > 65 && !p.ill) { fillB(x + 11, y + 19, 5, 1, 0x903828); dot1(x + 10, y + 18, 0x903828); dot1(x + 16, y + 18, 0x903828); } else if (p.hp > 30) fillB(x + 11, y + 19, 5, 1, 0x903828); else { fillB(x + 11, y + 18, 5, 1, 0x903828); dot1(x + 10, y + 19, 0x903828); dot1(x + 16, y + 19, 0x903828); }
}

// ------------------------------------------------------------------ the Wagon Queen
// x: her back end, ground: under the wheels, k: how large (1 is 106 dots long). roll: how far the wheels have turned. left: she drives to the left
struct WgCar { float k = 1; float roll = 0; int bounce = 0; bool lights = false, sad = false; const WgTrip* t = nullptr; };
static void wgWagon(int x, int ground, const WgCar& q) {
    const float k = q.k; auto X = [&](float u) { return x + u * k; }; auto Y = [&](float v) { return ground - q.bounce + v * k; };
    auto shape = [&](std::initializer_list<PV> p, u32 c) { std::vector<PV> v; for (auto& a : p) v.push_back({ X(a.x), Y(a.y) }); area(v, c); };
    auto rect = [&](float u, float v, float w, float h, u32 c) { const int x0 = (int)roundf(X(u)), y0 = (int)roundf(Y(v)); fillB(x0, y0, std::max(1, (int)roundf(X(u + w)) - x0), std::max(1, (int)roundf(Y(v + h)) - y0), c); };
    const u32 GREEN = 0x6C9C48, LIGHT = 0x98C468, DEEP = 0x3C6428, DARK = 0x182010, WOOD = 0xA8662C, GRAIN = 0x7C4418, CREAM = 0xF0E0B0, CHROME = 0xD8E0E8;
    disc(X(53), (float)ground, 54 * k, 2.5f * k, 0x383838);
    // what they take along
    rect(10, -44, 50, 1, CHROME); for (float u : { 12.f, 34.f, 57.f }) rect(u, -43, 1, 3, 0x788088);
    rect(12, -53, 17, 9, 0xB83830); rect(12, -50, 17, 1, 0x7C2018); rect(19, -54, 4, 1, 0x501410); rect(30, -51, 13, 7, 0x3868A8); rect(30, -48, 13, 1, 0x204878); rect(35, -52, 3, 1, 0x183050);
    rect(44, -50, 14, 6, 0xE0A838); rect(46, -50, 1, 6, 0x906018); rect(55, -50, 1, 6, 0x906018); rect(16, -57, 24, 4, 0x58A090); rect(20, -57, 1, 4, 0x2C6058); rect(34, -57, 1, 4, 0x2C6058);
    path({ { X(46), Y(-51) }, { X(49), Y(-61) } }, 0xE8E8E8, std::max(1, (int)k)); path({ { X(55), Y(-51) }, { X(52), Y(-61) } }, 0xE8E8E8, std::max(1, (int)k)); rect(47, -58, 8, 2, 0xD85888);   // a garden chair on its back
    // the roof and the windows
    shape({ { 4, -24 }, { 8, -41 }, { 64, -41 }, { 78, -24 } }, DARK); shape({ { 5, -24 }, { 9, -40 }, { 63, -40 }, { 76, -24 } }, GREEN); rect(9, -40, 54, 1, LIGHT);
    const u32 GLASS = q.lights ? 0x50483C : 0x9CD0E0; shape({ { 8, -26 }, { 11, -37 }, { 27, -37 }, { 27, -26 } }, GLASS); rect(30, -37, 16, 11, GLASS); shape({ { 49, -26 }, { 49, -37 }, { 61, -37 }, { 71, -26 } }, GLASS);
    {   // who is still in it
        const Box b = { (int)X(7), (int)Y(-37), (int)(66 * k), (int)(11 * k) }; ClipTo c(b); static const float AT[] = { 58, 50.5f, 41, 34, 20 };
        for (int i = WG_FAMILY - 1; i >= 0; i--) if (!q.t || q.t->who[i].alive) wgHead(X(AT[i]), Y(i > 1 && i < 4 ? -29.5f : -31.f), (i > 1 && i < 4 ? 3.6f : 4.2f) * k, i, q.t && q.t->who[i].ill, q.sad);
        rect(27, -37, 3, 11, GREEN); rect(46, -37, 3, 11, GREEN);
    }
    // the body
    shape({ { 1, -9 }, { 0, -14 }, { 1, -26 }, { 78, -26 }, { 103, -23 }, { 106, -18 }, { 106, -8 }, { 1, -8 } }, DARK); shape({ { 2, -9 }, { 1, -14 }, { 2, -25 }, { 78, -25 }, { 102, -22 }, { 105, -18 }, { 105, -9 } }, GREEN);
    shape({ { 2, -25 }, { 78, -25 }, { 102, -22 }, { 78, -23 }, { 2, -23 } }, LIGHT); rect(2, -11, 103, 2, DEEP);
    rect(3, -22, 76, 11, CREAM); rect(4, -21, 74, 9, WOOD); for (int i = 0; i < 9; i++) rect(5 + i * 8 + (i & 1) * 2.f, -20.f + i % 4 * 2, 6, 1 / k, GRAIN); for (float u : { 28.f, 47.f }) { rect(u, -25, 1, 15, DARK); rect(u + 2, -24, 4, 1, CHROME); }
    {   // her name, between the two wheels
        const int big = (int)std::max(1.f, k), nx = (int)X(52.5f) - wgWide("WAGON QUEEN", big) / 2, ny = (int)Y(-19.5f);
        wgLetters(nx, ny, "WAGON QUEEN", 0x501C08, big); wgLetters(nx, ny - 1, "WAGON QUEEN", 0xFFF0C0, big);
    }
    rect(103, -20, 3, 4, q.lights ? 0xFFFFA0 : 0xF0F0E0); rect(1, -21, 2, 5, 0xD02820); rect(-1, -12, 6, 3, CHROME); rect(100, -12, 8, 3, CHROME); rect(-1, -10, 6, 1, 0x788088); rect(100, -10, 8, 1, 0x788088);
    for (float u : { 20.f, 85.f }) {
        disc(X(u), Y(-8.5f), 10.5f * k, 10 * k, DARK); disc(X(u), ground - 7.5f * k, 8 * k, 7.6f * k, 0x181818); disc(X(u), ground - 7.5f * k, 5 * k, 4.8f * k, 0xF0F0F0); disc(X(u), ground - 7.5f * k, 4 * k, 3.8f * k, 0xA8B0B8);
        for (int i = 0; i < 3; i++) { const float a = q.roll + i * TAU / 6; path({ { X(u) - cosf(a) * 3 * k, ground - 7.5f * k - sinf(a) * 3 * k }, { X(u) + cosf(a) * 3 * k, ground - 7.5f * k + sinf(a) * 3 * k } }, 0x586068); }
        disc(X(u), ground - 7.5f * k, 1.2f * k, 1.2f * k, 0xE8E8E8);
    }
    if (q.lights) for (int i = 0; i < 46; i++) for (int j = -i / 6; j <= i / 5; j++) if ((i + j) & 1 && i < 46) dot1((int)X(107) + i, (int)Y(-18) + j + i / 10, 0xF8F0A0);
}
static void wgBinny(int x, int ground, float t) {            // the trash can at every stop. It is the same one
    const u32 A = 0xB8C4CC, B = 0x808C98, C = 0x485058, K = 0x101418; const int lift = fmodf(t, 5) < .5f ? 2 : 0;
    area({ { x + 0.f, ground - 21.f }, { x + 18.f, ground - 21.f }, { x + 16.f, (float)ground }, { x + 2.f, (float)ground } }, K); area({ { x + 1.f, ground - 20.f }, { x + 17.f, ground - 20.f }, { x + 15.f, ground - 1.f }, { x + 3.f, ground - 1.f } }, B);
    for (int i = 0; i < 3; i++) fillB(x + 4 + i * 4, ground - 19, 2, 17, i ? C : A); wgRect(x - 1, ground - 25 - lift, 21, 5, A, K); fillB(x + 6, ground - 28 - lift, 7, 3, K); fillB(x + 7, ground - 27 - lift, 5, 1, B);
    for (int e : { 4, 10 }) { disc(x + e + 2.f, ground - 14.f, 3, 3.4f, K); disc(x + e + 2.f, ground - 14.f, 2.2f, 2.6f, 0xFFFFFF); fillB(x + e + 2 + (fmodf(t, 4) < 2 ? -1 : 1), ground - 14, 1, 2, K); } fillB(x + 4, ground - 19, 4, 1, K); fillB(x + 11, ground - 19, 4, 1, K);
}

// ------------------------------------------------------------------ the country
struct WgLand { u32 sky0, sky1, far_, hill, ground, grass; };
static WgLand wgLand(float miles) {
    if (miles < 400) return { 0x58A8E8, 0xC8E8F8, 0x88B0C8, 0x58A050, 0x78B848, 0x489030 };       // where they live
    if (miles < 1000) return { 0x50A0E8, 0xF0F0D0, 0xA0B8A8, 0xB8A040, 0xD8B848, 0xA88420 };      // corn
    if (miles < 1300) return { 0x5098D8, 0xD0E8F0, 0x7890A8, 0x3C7848, 0x589048, 0x2C6030 };      // woods
    if (miles < 1890) return { 0x4090D8, 0xF8E0B0, 0xC08868, 0xC87848, 0xE0B070, 0xB88048 };      // desert
    return { 0x6888C0, 0xF0D8B0, 0x907868, 0x885830, 0xA87840, 0x684018 };                         // gravy
}
static int wgLight(int hour) { return hour >= 21 || hour < 6 ? 2 : hour >= 19 ? 1 : 0; }   // 0 day, 1 evening, 2 night
static u32 wgDim(u32 c, int light) { return light == 2 ? mixu(c, 0x101848, .66f) : light == 1 ? mixu(c, 0xC05030, .28f) : c; }
static void wgSky(WgLand l, int light, float drift) {
    if (light == 1) { l.sky0 = 0x504888; l.sky1 = 0xF8A060; } if (light == 2) { l.sky0 = WG_NIGHTSKY; l.sky1 = 0x283068; }
    for (int y = 0; y < 72; y++) for (int x = 0; x < WG_W; x++) dot1(x, y, shadeOf(y / 72.f, { l.sky0, mixu(l.sky0, l.sky1, .5f), l.sky1 }, x, y));
    if (light == 2) { for (int i = 0; i < 50; i++) dot1(hash2(i, 1, 9) % WG_W, hash2(i, 2, 9) % 60, i % 5 ? 0x7880B8 : 0xFFFFFF); disc(262, 17, 9, 9, 0xF8F0C8); disc(258, 14, 8, 8, l.sky0); }
    else for (int i = 0; i < 4; i++) { const float x = fmodf(hashf(i, 3, 9) * 420 + 420 - fmodf(drift * .1f, 420), 420) - 50, y = 10.f + i * 9; const u32 c = light ? 0xF8C0A0 : 0xFFFFFF, d = light ? 0xC88080 : 0xC8E0F0; disc(x, y + 1, 17, 4, d); disc(x, y, 16, 3.4f, c); disc(x - 5, y - 3, 7, 4, c); disc(x + 5, y - 2, 6, 3.4f, c); }
}
static void wgHills(float scroll, float size, int base, int tall, u32 c, u32 edge, int seed) {
    for (int x = 0; x < WG_W; x++) { const float n = pnoise((x + scroll) / size, .5f, 4096, 4096, seed) * .7f + pnoise((x + scroll) / size * 2.7f, 1.5f, 4096, 4096, seed) * .3f; const int y = base - (int)(n * tall); fillB(x, y, 1, WG_PH - y, c); dot1(x, y, edge); }
}
static void wgHouse(int x, int y, u32 wall, u32 roof, int light) {
    fillB(x, y - 20, 34, 20, wgDim(wall, light)); area({ { x - 3.f, y - 20.f }, { x + 17.f, y - 33.f }, { x + 37.f, y - 20.f } }, wgDim(roof, light)); fillB(x + 14, y - 12, 7, 12, wgDim(0x6C3818, light));
    for (int e : { 4, 24 }) { fillB(x + e, y - 15, 7, 7, light ? 0xF8D860 : 0x9CD0E8); fillB(x + e + 3, y - 15, 1, 7, wgDim(0xF0F0F0, light)); } fillB(x + 26, y - 33, 4, 8, wgDim(0x984830, light));
}
static void wgTree(int x, int y, bool pine, int light) {
    fillB(x - 1, y - 9, 3, 9, wgDim(0x6C4420, light)); const u32 a = wgDim(0x2C6C38, light), b = wgDim(0x489850, light);
    if (pine) for (int i = 0; i < 3; i++) { area({ { x - 9.f + i * 2, y - 7.f - i * 7 }, { x + 9.f - i * 2, y - 7.f - i * 7 }, { (float)x, y - 20.f - i * 7 } }, a); path({ { x - 6.f + i * 2, y - 9.f - i * 7 }, { (float)x, y - 19.f - i * 7 } }, b); }
    else { disc((float)x, y - 17.f, 10, 9, a); disc(x - 3.f, y - 20.f, 6, 5, b); }
}
static void wgCactus(int x, int y, int light) {
    const u32 a = wgDim(0x3C8048, light), b = wgDim(0x68B060, light); fillB(x - 2, y - 25, 5, 25, a); fillB(x - 9, y - 18, 3, 9, a); fillB(x - 9, y - 11, 8, 3, a); fillB(x + 7, y - 22, 3, 9, a); fillB(x + 2, y - 15, 8, 3, a); fillB(x - 1, y - 25, 1, 25, b); fillB(x - 9, y - 18, 1, 9, b); fillB(x + 7, y - 22, 1, 9, b);
}
static void wgCow(int x, int y, int light) {
    const u32 w = wgDim(0xF0F0F0, light), k = wgDim(0x282020, light); fillB(x, y - 13, 18, 8, w); for (int i : { 1, 4, 13, 16 }) fillB(x + i, y - 5, 2, 5, w); fillB(x + 3, y - 12, 5, 4, k); fillB(x + 11, y - 10, 4, 4, k); fillB(x + 17, y - 17, 7, 6, w); fillB(x + 22, y - 14, 3, 3, wgDim(0xE8A0A0, light)); dot1(x + 20, y - 15, k); fillB(x + 16, y - 18, 2, 1, k);
}
// what stands beside the road, one thing for every 74 dots
static void wgBeside(int i, int x, float miles, int light) {
    const int y = 78, r = hash2(i, 7, 3) % 12; static const char* const AD[] = { "GRAVYLAND", "TEETH", "LAST GAS", "THE HOLE $4", "SHRIMP", "TURN BACK", "EAT", "YARN", "ARE YOU SURE", "HELLO KEVIN" };
    if (r == 0 || r == 7) { const char* s = AD[hash2(i, 9, 3) % 10]; wgSign(x, y - 27, s, wgDim(r ? 0xF8F0D8 : 0xF0D048, light), 0x801818, 19); return; }
    if (miles < 400) { if (r < 7) wgHouse(x - 17, y, r & 1 ? 0xE8D8B8 : r & 2 ? 0xB8D0D8 : 0xE0B0A0, r & 1 ? 0x984838 : 0x586078, light); else wgTree(x, y, false, light); }
    else if (miles < 1000) { if (r == 3) wgCow(x, y, light); else if (r == 5) { fillB(x - 13, y - 21, 27, 21, wgDim(0xA83028, light)); area({ { x - 16.f, y - 20.f }, { x - 8.f, y - 31.f }, { x + 9.f, y - 31.f }, { x + 17.f, y - 20.f } }, wgDim(0x584848, light)); wgRect(x - 5, y - 13, 11, 13, wgDim(0x882018, light), wgDim(0xF0E8D8, light)); }
        else for (int c = -30; c < 34; c += 5) { fillB(x + c, y - 13 - (c & 3), 1, 14, wgDim(0x588028, light)); fillB(x + c - 2, y - 9, 5, 1, wgDim(0x78A038, light)); fillB(x + c + 1, y - 13, 2, 4, wgDim(0xF8D850, light)); } }
    else if (miles < 1300) { for (int c = -1; c < 2; c++) wgTree(x + c * 19 + r, y + (c & 1), (r + c) % 3 != 0, light); }
    else if (miles < 1890) { if (r < 8) wgCactus(x, y, light); else { area({ { x - 16.f, (float)y }, { x - 11.f, y - 8.f }, { x + 3.f, y - 11.f }, { x + 14.f, (float)y } }, wgDim(0xA86840, light)); if (r == 9) { disc(x + 24.f, y - 3.f, 4, 3, wgDim(0xF0E8D8, light)); fillB(x + 22, y - 4, 1, 1, 0); fillB(x + 26, y - 4, 1, 1, 0); } } }
    else { disc((float)x, y - 1.f, 14, 5, wgDim(0x7C4820, light)); disc(x - 2.f, y - 3.f, 8, 2.5f, wgDim(0xB87840, light)); }
}
static void wgRoadBed(int light, float scroll) {
    fillB(0, 82, WG_W, 22, wgDim(0x606068, light)); fillB(0, 82, WG_W, 1, wgDim(0xC8C0B0, light)); fillB(0, 103, WG_W, 1, wgDim(0xC8C0B0, light)); const int s = (int)scroll % 36;
    for (int x = -s; x < WG_W; x += 36) fillB(x, 98, 18, 1, wgDim(0xF8E060, light));
}
// the car on the road, somewhere on the way
static void wgOnRoad(const WgTrip& t, float scroll, float time, bool goes) {
    const WgLand l = wgLand(t.miles); const int light = wgLight(t.hour); wgSky(l, light, scroll);
    wgHills(scroll * .12f, 46, 74, 34, wgDim(l.far_, light), wgDim(mixu(l.far_, 0xFFFFFF, .25f), light), 21); wgHills(scroll * .35f, 60, 80, 20, wgDim(l.hill, light), wgDim(mixu(l.hill, 0xFFFFFF, .2f), light), 22);
    fillB(0, 76, WG_W, WG_PH - 76, wgDim(l.ground, light)); for (int i = 0; i < 90; i++) { const int x = imod((int)(hash2(i, 4, 5) % 400) - (int)scroll % 400, 400), y = i % 3 ? 77 + i % 5 : 104 + i % 4; fillB(x, y, 2, 1, wgDim(l.grass, light)); }
    for (int i = (int)(scroll / 110) - 1; i < (int)(scroll / 110) + 5; i++) { const int x = (int)(i * 110 - scroll); fillB(x, 40, 2, 42, wgDim(0x583C24, light)); fillB(x - 6, 43, 14, 1, wgDim(0x583C24, light)); for (int e : { -5, 6 }) bend({ (float)x + e, 42 }, { x + 55.f + e, 54 }, { x + 110.f + e, 42 }, wgDim(0x383838, light)); }
    const int first = (int)floorf(scroll / 74) - 1; for (int i = first; i < first + 8; i++) wgBeside(i, (int)(i * 74 - scroll) + 20 + hash2(i, 6, 3) % 20, t.miles, light);
    wgRoadBed(light, scroll); WgCar c; c.t = &t; c.roll = scroll / 7.6f; c.bounce = goes && fmodf(time, .5f) < .12f; c.lights = light == 2; c.sad = t.morale < 35; wgWagon(96, WG_ROAD + 6, c);
    if (goes) for (int i = 0; i < 3; i++) { const float f = fractf(time * 1.6f + i / 3.f); disc(92 - f * 26, WG_ROAD - 4 - f * 8, 1 + f * 4, 1 + f * 3, wgDim(0xC8C8C8, light)); }
}

// ------------------------------------------------------------------ the stops
static void wgPump(int x, int y) { wgRect(x, y - 24, 12, 24, 0xD83830, 0x201010); fillB(x + 2, y - 21, 8, 6, 0xF0F0E0); fillB(x + 3, y - 19, 6, 1, 0x202020); fillB(x + 3, y - 12, 6, 2, 0xF8F0C0); path({ { x + 12.f, y - 16.f }, { x + 16.f, y - 12.f }, { x + 15.f, y - 4.f }, { x + 12.f, y - 6.f } }, 0x181818); }
static void wgStation(const char* name, int light, bool poor) {
    fillB(178, 42, 130, 40, wgDim(poor ? 0xC8A880 : 0xF0E8D8, light)); fillB(178, 42, 130, 4, wgDim(0xD83830, light)); fillB(178, 46, 130, 1, 0x501010); for (int i = 0; i < 3; i++) { wgRect(188 + i * 28, 53, 22, 17, light ? 0xF8D860 : 0x98C8D8, 0x282828); path({ { 191.f + i * 28, 66 }, { 199.f + i * 28, 56 } }, 0xE8F8FF); } wgRect(278, 52, 17, 30, 0x487898, 0x182838); fillB(291, 66, 2, 2, 0xF8E060);
    if (poor) { path({ { 180, 60 }, { 186, 66 }, { 183, 74 } }, 0x584028); fillB(216, 53, 22, 3, 0x886040); path({ { 217, 69 }, { 237, 54 } }, 0x886040, 2); }
    fillB(24, 28, 124, 7, wgDim(0xF0F0F0, light)); fillB(24, 34, 124, 2, wgDim(0xD83830, light)); fillB(34, 36, 3, 46, 0x888888); fillB(134, 36, 3, 46, 0x888888); wgSign(86, 12, name, 0xF8E048, 0xA01818, 0, 2); wgPump(66, 82); wgPump(98, 82);
}
static void wgGround(const WgLand& l, int light) { wgSky(l, light, 0); wgHills(100, 46, 74, 30, wgDim(l.far_, light), wgDim(mixu(l.far_, 0xFFFFFF, .25f), light), 21); wgHills(40, 60, 80, 18, wgDim(l.hill, light), wgDim(mixu(l.hill, 0xFFFFFF, .2f), light), 22); fillB(0, 78, WG_W, 30, wgDim(l.ground, light)); }
static void wgFountain(float t) {                            // the only one
    disc(236, 80, 58, 11, 0x585058); disc(236, 78, 56, 10, 0xD8D0C8); disc(236, 78, 51, 8, 0x8C4C18); disc(228, 77, 30, 4, 0xB87030);
    fillB(231, 40, 11, 38, 0xC8C0B8); fillB(231, 40, 3, 38, 0xF0E8E0); disc(236, 42, 25, 5, 0xA8A098); disc(236, 40, 24, 5, 0xE0D8D0); disc(236, 40, 20, 3, 0x9C5820); fillB(233, 22, 7, 17, 0xC8C0B8);
    area({ { 224, 13 }, { 248, 13 }, { 254, 9 }, { 250, 19 }, { 243, 24 }, { 229, 24 }, { 222, 19 } }, 0x504848); area({ { 225, 14 }, { 247, 14 }, { 252, 11 }, { 249, 18 }, { 242, 23 }, { 230, 23 }, { 223, 18 } }, 0xF0E8E0);   // a gravy boat on top
    for (int s : { -1, 1 }) for (int i = 0; i < 26; i++) { const float f = fractf(i / 26.f + t * .8f), x = 236 + s * (6 + f * 34), y = 24 - 12 * f + 60 * f * f; disc(x, y, 1.8f, 2.2f, i % 3 ? 0x9C5820 : 0xD89048); }
}
static void wgStopPicture(int stop, const WgTrip& t, float time) {
    const float m = (float)WG_STOPS[stop].mile; const WgLand l = wgLand(m < 1 ? 0 : m); const int light = wgLight(t.hour); wgGround(l, light); int car = 24; bool road = true;
    switch (stop) {
    case 0: wgHouse(214, 80, 0xE8D8B8, 0x984838, light); fillB(248, 58, 34, 22, 0xE8D8B8); wgRect(251, 62, 28, 18, 0xF8F8F0, 0x908070); for (int i = 0; i < 3; i++) fillB(252, 66 + i * 5, 26, 1, 0xB0A890); wgTree(300, 80, false, light); wgHouse(12, 78, 0xB8D0D8, 0x586078, light); fillB(188, 74, 2, 8, 0x584028); wgRect(184, 68, 11, 7, 0x3868A8, 0x101828);
        disc(64, 60, 3, 3, 0xF0B888); fillB(61, 63, 7, 10, 0xD86850); fillB(61, 73, 2, 6, 0x384878); fillB(66, 73, 2, 6, 0x384878); path({ { 68, 65 }, { 73, 60 + sinf(time * 5) * 3 } }, 0xF0B888, 2); break;
    case 1: wgStation("GAS 'N' REGRET", light, false); break;
    case 2: {   // the bridge goes on and on
        fillB(0, 66, WG_W, 42, 0x3878B8); for (int i = 0; i < 40; i++) { const int y = 68 + hash2(i, 1, 6) % 38; fillB((hash2(i, 2, 6) + (int)(time * 6)) % WG_W, y, 7, 1, 0x88C0E8); } fillB(0, 62, 60, 46, l.ground);
        for (int i = 0; i < 9; i++) { const float x = 60 + i * 34.f - i * i * .6f, h = 34 - i * 3.f; fillB((int)x, (int)(60 - h), 3, (int)h + 30 - i * 2, 0xB04030); if (i < 8) { const float n = 60 + (i + 1) * 34.f - (i + 1) * (i + 1) * .6f; bend({ x + 1, 60 - h }, { (x + n) / 2, 58 - h * .2f }, { n + 1, 63 - h }, 0xD86048); } }
        fillB(40, 82, 280, 22, 0x606068); fillB(40, 81, 280, 2, 0xB04030); fillB(40, 103, 280, 2, 0x702018); wgRect(176, 44, 30, 40, 0xF0E0A0, 0x402010); wgRect(181, 51, 20, 14, 0x304050, 0x101010); disc(191, 60, 4, 4.5f, 0xF0B888); fillB(186, 54, 10, 3, 0x283860); fillB(172, 38, 38, 7, 0xD83830); wgLetters(182, 39, "TOLL", 0xFFFFFF); for (int i = 0; i < 9; i++) fillB(206 + i * 7, 72, 7, 3, i & 1 ? 0xF8F8F8 : 0xD83830); break; }
    case 3: {   // yarn
        for (int y = -36; y <= 36; y++) for (int x = -36; x <= 36; x++) if (x * x + y * y < 1290) { const float u = x / 36.f, v = y / 36.f; const int band = (int)floorf((u * .8f + v * .5f + 3) * 1.6f), s = band % 3 == 0 ? x * 2 + y : band % 3 == 1 ? x - y * 2 : x + y; const float b = ballLight(u, v); dot1(236 + x, 46 + y, imod(s, 5) == 0 ? shadeOf(b, { 0x601030, 0x982048, 0xC03060 }, x, y) : shadeOf(b, { 0x982048, 0xD84070, 0xF07898, 0xFFC0D0 }, x, y)); }
        bend({ 262, 74 }, { 296, 88 }, { 312, 74 }, 0xD84070, 2); fillB(188, 80, 96, 3, 0x806040); wgSign(166, 56, "NO. 2", 0xF8F0D8, 0x801818, 18); break; }
    case 4: wgHouse(196, 80, 0xF0C8D0, 0x785088, light); fillB(230, 54, 66, 26, wgDim(0xF0C8D0, light)); area({ { 226, 55 }, { 236, 44 }, { 290, 44 }, { 300, 55 } }, wgDim(0x785088, light)); for (int i = 0; i < 3; i++) { wgRect(238 + i * 19, 60, 13, 11, 0xF8E8A0, 0xFFFFFF); fillB(238 + i * 19, 60, 3, 9, 0xE880A0); fillB(248 + i * 19, 60, 3, 9, 0xE880A0); }
        for (int i = 0; i < 9; i++) { const int x = 150 + i * 17; disc((float)x, 80, 3, 2, 0x388038); disc((float)x, 77, 2.2f, 2.2f, i % 3 ? 0xF05080 : 0xF8E050); } disc(180, 66, 3.4f, 3.6f, 0xF0B888); disc(180, 63, 5, 4, 0xC8C8D0); fillB(175, 70, 11, 11, 0xE05898); break;
    case 5: {   // the road goes under a bridge, and so does the water
        fillB(140, 30, 180, 26, 0xA8A098); fillB(140, 30, 180, 3, 0xD0C8C0); fillB(140, 55, 180, 2, 0x585450); for (int i = 0; i < 9; i++) fillB(146 + i * 20, 22, 2, 8, 0x787878); fillB(140, 22, 180, 2, 0x989898); fillB(140, 56, 18, 52, 0x888078); fillB(302, 56, 18, 52, 0x888078); fillB(158, 57, 144, 51, 0x181C28);
        const int top = 100 - (int)(t.feet * 6); for (int y = top; y < WG_PH; y++) for (int x = 126 + (y - top) / 2; x < WG_W; x++) dot1(x, y, imod(x + y * 3 + (int)(time * 7), 23) < 5 && y % 4 == 0 ? 0xA0C8C0 : y == top ? 0x90B8B0 : 0x4C7870);
        wgRect(231 - wgWide("MAX 12 FT") / 2 - 5, 38, wgWide("MAX 12 FT") + 10, 13, 0xF8D848, 0x201808); wgLetters(231 - wgWide("MAX 12 FT") / 2, 42, "MAX 12 FT", 0x201808); path({ { 262, top - 9.f }, { 266, top + 2.f }, { 286, top + 2.f }, { 290, top - 9.f }, { 262, top - 9.f } }, 0xC0C8D0); for (int i = 0; i < 4; i++) path({ { 268.f + i * 5, top - 9.f }, { 269.f + i * 4, top + 2.f } }, 0xC0C8D0); road = false; car = 10;
        fillB(0, 82, 128, 22, 0x606068); for (int x = 0; x < 120; x += 36) fillB(x, 98, 18, 1, 0xF8E060); break; }
    case 6: {
        wgRect(160, 36, 150, 46, wgDim(0xE8C890, light), 0x402818); area({ { 152, 38 }, { 170, 20 }, { 300, 20 }, { 318, 38 } }, wgDim(0xA83028, light)); wgSign(235, 22, "ALL YOU CAN", 0xF8F0D8, 0xA01818, 0); wgSign(235, 6, "BUFFET", 0xF8E048, 0xA01818, 0, 2); for (int i = 0; i < 4; i++) { wgRect(168 + i * 27, 46, 20, 16, light ? 0xF8D860 : 0xA0D0E0, 0x402818); } wgRect(280, 46, 20, 36, 0x487898, 0x182838);
        for (int i = 0; i < 5; i++) disc(174.f + i * 27, 58, 3, 3, 0xF0B888); break; }
    case 7: disc(236, 78, 66, 16, 0x9C5C34); disc(236, 80, 60, 13, 0x603018); disc(236, 82, 54, 10, 0x180808); for (int i = 0; i < 15; i++) { const int x = 162 + i * 11; if (abs(x - 236) > 68) continue; const int y = 62 - (int)(4 * sinf(i * .21f)); fillB(x, y, 1, 9, 0xF0F0F0); fillB(x, y + 2, 11, 1, 0xC8C8C8); } wgSign(166, 42, "THE HOLE", 0xF8F0D8, 0x801818, 22); fillB(292, 54, 18, 24, 0xA83028); fillB(290, 51, 22, 4, 0xF0F0F0); wgLetters(296, 60, "$4", 0xF8F0C0, 1); break;
    case 8: {
        wgRect(150, 26, 160, 56, 0x58B8D8, 0x184858); fillB(150, 26, 160, 9, 0xF8F8F8); for (int i = 0; i < 16; i++) fillB(151 + i * 10, 27, 5, 7, 0xE04890); wgSign(230, 10, "CAR WASH", 0xF8E048, 0x1848A0, 0, 2); wgRect(164, 40, 60, 42, 0x101820, 0x184858);
        for (int i = 0; i < 6; i++) { const float x = 170 + i * 10 + 2 * sinf(time * 6 + i); fillB((int)x, 41, 6, 40, i & 1 ? 0xE04890 : 0x3868C8); fillB((int)x + 1, 41, 1, 40, 0xF8F8F8); } for (int i = 0; i < 24; i++) { const float f = fractf(time * .3f + hashf(i, 3, 3)); disc(156 + hashf(i, 1, 3) * 90, 82 - f * 50, 1.f + i % 3, 1.f + i % 3, 0xE8F8FF); } wgRect(240, 46, 56, 20, 0xF8F8F8, 0x184858); wgLetters(247, 50, "WINDOWS!", 0xC01818); wgLetters(250, 58, "DELUXE $4", 0x1848A0); break; }
    case 9: wgStation("LAST GAS", light, true); wgCactus(162, 82, light); break;
    case 10: {
        disc(226, 80, 92, 24, 0x606068); disc(226, 80, 90, 22, 0x707078); disc(226, 78, 46, 11, 0x508838); disc(226, 76, 44, 10, 0x68A848); for (int i = 0; i < 24; i++) { const float a = i * TAU / 24; fillB((int)(226 + 69 * cosf(a)), (int)(80 + 17 * sinf(a)), 5, 1, 0xF8F8F8); }
        wgRect(219, 56, 15, 19, 0xB0A8A0, 0x484440); fillB(222, 38, 9, 18, 0x88A090); disc(226, 34, 4.4f, 4.8f, 0x88A090); path({ { 230, 42 }, { 239, 34 }, { 234, 32 } }, 0x88A090, 2); fillB(227, 33, 2, fmodf(time, 3) < .2f ? 1 : 2, 0x182018); for (int i = 0; i < 4; i++) { const int x = 150 + i * 50; wgSign(x, 40 + (i & 1) * 6, "EXIT", 0x207848, 0xFFFFFF, 14); } road = false; break; }
    case 11: wgFountain(time); wgRect(8, 14, 142, 24, 0xA83028, 0x401008); wgLetters(20, 19, "GRAVYLAND", 0x401008, 3); wgLetters(19, 18, "GRAVYLAND", 0xF8E8A0, 3); fillB(14, 38, 4, 42, 0xD8D0C8); fillB(140, 38, 4, 42, 0xD8D0C8); for (int i = 0; i < 12; i++) { static const u32 SHIRT[] = { 0xD04848, 0x4878C8, 0xE8B040, 0x58A058 }; const float x = 158 + i * 13.f, y = 80; disc(x, y - 9, 2.6f, 2.8f, i % 4 == 1 ? 0xB07850 : 0xF0B888); fillB((int)x - 3, (int)y - 6, 6, 8, SHIRT[i & 3]); } break;
    }
    if (road) wgRoadBed(light, 9); if (stop == 2) fillB(40, 103, 280, 2, 0x702018);
    WgCar c; c.t = &t; c.sad = t.morale < 35; c.lights = light == 2; wgWagon(car, WG_ROAD + 6, c); if (stop != 11) wgBinny(stop == 5 ? 118 : 138, stop == 5 ? 84 : 100, time);
}
static void wgTurned(const WgTrip& t, float time) {          // she goes home. The picture is the road in a mirror
    static std::vector<u32> q; q.resize(WG_W); WgTrip u = t; u.hour = 19; wgFlip = true; wgOnRoad(u, time * 90, time, true); wgFlip = false;
    for (int y = 0; y < WG_PH; y++) { u32* r = SF->p + (size_t)y * SF->w; std::reverse(r, r + WG_W); }
}
static void wgStone(const WgGrave& g, const str& typed, bool typing, float time) {   // the whole screen
    for (int y = 0; y < WG_H; y++) for (int x = 0; x < WG_W; x++) dot1(x, y, y < 128 ? shadeOf(y / 128.f, { 0x283060, 0x605890, 0xD08878 }, x, y) : (hash2(x / 2, y, 4) % 7 ? 0x48783C : 0x386030));
    fillB(0, 118, WG_W, 10, 0x606068); fillB(0, 122, WG_W, 1, 0xC8B850); wgSign(284, 88, ("MI" + str("LE")).c_str(), 0x207848, 0xFFFFFF, 20); ut(284 - textW(UIB(), num(g.mile)) / 2, 74, num(g.mile), 0xFFFFFF, true);
    disc(160, 170, 104, 12, 0x2C4828); auto slab = [](int in, u32 c) { disc(160, 62.f, 86.f - in, 44.f - in, c); fillB(74 + in, 62, 173 - in * 2, 106 - in, c); }; slab(0, 0x383840); slab(1, 0xC8C8D0); { ClipTo k({ 78, 20, 165, 150 }); slab(4, 0xA0A0AC); }
    for (int i = 0; i < 160; i++) { const int x = 80 + hash2(i, 1, 7) % 160, y = 40 + hash2(i, 2, 7) % 126; fillB(x, y, 1 + i % 2, 1, i & 1 ? 0x9090A0 : 0xB4B4C0); } path({ { 232, 60 }, { 226, 70 }, { 230, 78 }, { 225, 86 } }, 0x686874);
    auto mid = [](int y, const str& s, u32 c, bool b) { const int w = textW(b ? UIB() : UI(), s); ut(161 - w / 2, y + 1, s, 0xD8D8E0, b); ut(160 - w / 2, y, s, c, b); };
    mid(40, "HERE LIES", 0x303038, false); mid(56, fitText(UIB(), g.name, 156), 0x181820, true); mid(74, fitText(UI(), "died of " + g.cause, 158), 0x303038, false); fillB(110, 92, 100, 1, 0x686874);
    int y = 102; for (auto& l : wrapText(UI(), typed + (typing && fmodf(time, .8f) < .5f ? "_" : ""), 154)) { mid(y, l, 0x181820, false); y += 14; }
    for (int i = 0; i < 5; i++) { const float x = 86.f + i * 37; path({ { x, 170 }, { x + 1, 162 } }, 0x386030); disc(x + 1, 161, 2.4f, 2.4f, i & 1 ? 0xF8E050 : 0xF080A0); }
}

// ------------------------------------------------------------------ the buffet
static void wgFood(int f, int x, int y) {                    // y: where it stands
    switch (f) {
    case WF_HOTDOG: disc((float)x, y - 4.f, 11, 4, 0x804818); disc((float)x, y - 4.f, 10, 3.2f, 0xE0A858); disc((float)x, y - 6.f, 11, 2.4f, 0xB83828); path({ { x - 8.f, y - 6.f }, { x - 4.f, y - 7.f }, { (float)x, y - 6.f }, { x + 4.f, y - 7.f }, { x + 8.f, y - 6.f } }, 0xF8D830); break;
    case WF_EGG: disc((float)x, y - 3.f, 9, 3, 0xB0B0A8); disc((float)x, y - 4.f, 8, 2.8f, 0xF8F8F0); disc((float)x, y - 5.f, 3.4f, 2, 0xF8A820); dot1(x - 1, y - 6, 0xFFE8A0); break;
    case WF_PIE: area({ { x - 11.f, y - 7.f }, { x + 11.f, y - 7.f }, { x + 8.f, (float)y }, { x - 8.f, (float)y } }, 0x906030); disc((float)x, y - 7.f, 11, 4, 0xD89848); for (int i = -6; i <= 6; i += 4) path({ { x + i - 2.f, y - 6.f }, { x + i + 2.f, y - 9.f } }, 0x982040); break;
    case WF_JELLO: disc((float)x, y - 1.f, 10, 2, 0xD8D8E0); area({ { x - 8.f, y - 1.f }, { x - 5.f, y - 12.f }, { x + 5.f, y - 12.f }, { x + 8.f, y - 1.f } }, 0xC01838); path({ { x - 5.f, y - 3.f }, { x - 3.f, y - 11.f } }, 0xFF90A0, 2); break;
    case WF_CHICKEN: disc((float)x, y - 6.f, 10, 7, 0x8C4818); disc(x - 2.f, y - 7.f, 7, 5, 0xD08838); path({ { x + 7.f, y - 6.f }, { x + 13.f, y - 11.f } }, 0xF8F0E0, 2); disc(x + 14.f, y - 11.f, 1.6f, 1.6f, 0xF8F0E0); break;
    case WF_SALAD: disc((float)x, y - 8.f, 10, 4, 0xF8F0C0); disc(x - 4.f, y - 10.f, 3, 2, 0xE8D888); disc(x + 3.f, y - 9.f, 3, 2, 0xFFFFF0); area({ { x - 11.f, y - 7.f }, { x + 11.f, y - 7.f }, { x + 6.f, (float)y }, { x - 6.f, (float)y } }, 0x3868A8); dot1(x, y - 11, 0x388038); break;
    case WF_SHRIMP: bend({ x + 7.f, y - 10.f }, { x - 15.f, y - 12.f }, { x + 1.f, y - 1.f }, 0x58A030, 4); bend({ x + 7.f, y - 10.f }, { x - 13.f, y - 11.f }, { x + 1.f, y - 2.f }, 0xA0D858, 1); dot1(x + 7, y - 10, 0x101010); path({ { x + 9.f, y - 9.f }, { x + 14.f, y - 13.f } }, 0x58A030); break;
    case WF_OLDEGG: disc((float)x, y - 3.f, 9, 3, 0x889078); disc((float)x, y - 4.f, 8, 2.8f, 0xC8D8A0); disc((float)x, y - 5.f, 3.4f, 2, 0x487828); break;
    default: disc((float)x, y - 5.f, 10, 6, 0x486028); disc(x - 2.f, y - 6.f, 7, 4, 0x789038); disc(x + 3.f, y - 8.f, 2, 2, 0xF8F8E0); dot1(x + 3, y - 8, 0x101010); break;
    }
}
static void wgBuffetPicture(const WgBuffet& b, float time) {
    for (int y = 0; y < 46; y++) for (int x = 0; x < WG_W; x++) dot1(x, y, x % 24 < 12 ? 0xE8C080 : 0xD8A868); fillB(0, 44, WG_W, 2, 0x804818);
    // the man, and what he reads
    const bool looks = b.man == WgBuffet::LOOKS; disc(160, 27, 11, 12, 0xE0A878); fillB(149, 13, 23, 8, 0xF8F8F8); fillB(147, 20, 27, 2, 0xC8C8C8); fillB(153, 26, 5, 4, 0xFFFFFF); fillB(163, 26, 5, 4, 0xFFFFFF); const int e = looks ? (b.hx < 130 ? -1 : b.hx > 190 ? 1 : 0) : 0; fillB(155 + e, 27, 2, 3, 0x101010); fillB(165 + e, 27, 2, 3, 0x101010); fillB(152, 23, 7, 2, 0x402818); fillB(162, 23, 7, 2, 0x402818); fillB(156, 34, 9, 1, 0x803020);
    const int shake = b.man == WgBuffet::RUSTLES ? ((int)(time * 30) & 1 ? 1 : -1) : 0, py = looks ? 36 : 14 + (b.man == WgBuffet::RUSTLES ? 4 : 0); fillB(128 + shake, py, 64, 32, 0x484038); fillB(129 + shake, py + 1, 62, 31, 0xF0ECE0); fillB(159 + shake, py + 1, 2, 31, 0xB8B0A0); wgLetters(134 + shake, py + 4, "NEWS", 0x181818); for (int i = 0; i < 6; i++) { fillB(134 + shake, py + 12 + i * 3, 21, 1, 0x908878); fillB(165 + shake, py + 5 + i * 4, 21 - i % 3 * 4, 1, 0x908878); }
    fillB(0, 46, WG_W, WG_H - 46, 0x8890A0);
    for (int r = 0; r < 3; r++) { const int y = b.rowY(r); fillB(0, y - 30, WG_W, 30, 0x384050); for (int x = 0; x < WG_W; x += 4) dot1(x + (y & 1), y - 29, 0xF8D880); fillB(0, y, WG_W, 6, 0xC8D0D8); fillB(0, y, WG_W, 1, 0xFFFFFF); fillB(0, y + 5, WG_W, 3, 0x505868); const int s = imod((int)(b.t * b.speed(r)), 12); for (int x = s - 12; x < WG_W; x += 12) fillB(x, y + 2, 6, 1, 0x8890A0); }
    for (auto& i : b.v) wgFood(i.food, (int)i.x, b.rowY(i.row));
    for (int r = 0; r < 3; r++) for (int i = 0; i < 5; i++) { const float f = fractf(time * .4f + i * .23f + r * .4f); const int x = 30 + i * 66 + (int)(3 * sinf(f * 9)), y = (int)(b.rowY(r) - 12 - f * 16); dot1(x, y, 0xC0C8D8); dot1(x, y - 1, 0xC0C8D8); }
    fillB(0, 164, WG_W, 36, 0x282830); fillB(0, 164, WG_W, 1, 0x686878);
    // the tongs
    const int x = (int)b.hx, y = (int)b.hy, open = b.snap > 0 ? 2 : 6; const u32 c = b.busy > .4f ? 0xD04040 : 0xE8F0F8; for (int s : { -1, 1 }) { path({ { (float)x, y - 34.f }, { x + s * (open + 4.f), y - 12.f }, { x + s * (float)open, (float)y } }, 0x282830, 3); path({ { (float)x, y - 34.f }, { x + s * (open + 4.f), y - 12.f }, { x + s * (float)open, (float)y } }, c, 2); }
    if (b.held >= 0) wgFood(b.held, x, y + 6);
}

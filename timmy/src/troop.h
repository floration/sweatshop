#pragma once
#include "paper.h"
// Included by art.h: every tower, hero, legend and merger. They are the staff and the office machines of a balloon factory, molded in plastic.
// The rules here are strict, because a tower is about 40 pixels tall in a game:
//   - One figure, one big thing that says what it does. The thing is at least as big as the head.
//   - Bodies stay upright and look at you. Only what they hold turns toward the target.
//   - One main color per tower. No decoration, and nothing thinner than 2 units.
//   - An upgrade changes the big thing (size, metal, number) or adds one clear piece.
// ---------------------------------------------------------------- plain plastic
static void card(float x, float y, float w, float h, Col c, float rot = 0) { ell(x, y, w, h, light(c, 0.07f), dark(c, 0.26f), 0, OW, rot); }
static void plank(float x, float y, float w, float h, Col c, float r = 1.5f, float rot = 0) { box(x, y, w, h, r, light(c, 0.07f), dark(c, 0.26f), 0, OW, rot); }
static void rod(float ax, float ay, float bx, float by, float w, Col c) { line(ax, ay, bx, by, w, c, 0, OW); }
static void spike(float x, float y, float w, float h, float rot, Col c) { tri(x, y, w, h, c, dark(c, 0.15f), M_FOLD, OW, rot); }
static void chrome(float x, float y, float w, float h, float r = 3) { box(x, y, w, h, r, K(0xE4ECF8), K(0x8894AC), M_METAL, OW); }
static void zigzag(float x, float y, float s, float w, Col c) { const float q[4][2] = {{0.4f, -1}, {-0.4f, 0.1f}, {0.4f, -0.1f}, {-0.4f, 1}}; for (int k = 0; k < 2; k++) for (int i = 0; i < 3; i++) line(x + q[i][0] * s, y + q[i][1] * s, x + q[i + 1][0] * s, y + q[i + 1][1] * s, k ? w : w + 2.4f, k ? c : INK); }
static void drop(float x, float y, float s, Col c) { tri(x, y - s * 0.75f, s * 0.62f, s * 0.75f, light(c, 0.1f), c, 0, OW); ell(x, y + s * 0.2f, s * 0.72f, s * 0.72f, c, dark(c, 0.25f), 0, OW); tri(x, y - s * 0.62f, s * 0.5f, s * 0.7f, light(c, 0.1f), c); ell(x - s * 0.2f, y + s * 0.1f, s * 0.18f, s * 0.26f, light(c, 0.6f), light(c, 0.6f)); }
static void coat(float w, Col c) { trap(0, 11, w, 8, 0.62f, light(c, 0.06f), dark(c, 0.26f), 0, OW); }
static void necktie(float y, float s, Col c) { tri(0, y + s * 0.9f, s * 0.62f, s, c, dark(c, 0.2f), 0, 1.1f, PI); tri(0, y, s * 0.45f, s * 0.35f, c, dark(c, 0.2f), 0, 1.1f, PI); }
static void mug(float x, float y, float s, Col c) { ring(x + s * 0.95f, y, s * 0.5f, s * 0.32f, c, 4, 0, 1.1f); plank(x, y, s * 0.82f, s, c, s * 0.25f); ell(x, y - s * 0.86f, s * 0.68f, s * 0.24f, K(0x54301C), K(0x34180C)); }
// A face on a ball: two half shut eyes and a mouth that has given up. That is all of it.
static void face(float x, float y, float r, Col skin, float gap = 0.37f, float er = 0.31f) {
    card(x, y, r, r * 0.97f, skin); for (int i = -1; i <= 1; i += 2) bead(x + i * r * gap, y - r * 0.03f, r * er, i * -0.10f, skin, rgb(0xFFFFFF));
    const Col m = dark(skin, 0.72f); line(x - r * 0.24f, y + r * 0.62f, x, y + r * 0.56f, r * 0.11f, m); line(x, y + r * 0.56f, x + r * 0.24f, y + r * 0.62f, r * 0.11f, m);
}
static void worker(Col shirt, Col skin, float y = -3, float r = 11) { coat(13, shirt); face(0, y, r, skin); }
static void cap(float y, float r, Col c, bool peak = true) { trap(0, y, r, r * 0.42f, 0.78f, light(c, 0.07f), dark(c, 0.25f), 0, OW); if (peak) ell(0, y + r * 0.44f, r * 0.94f, r * 0.19f, dark(c, 0.35f), dark(c, 0.5f), 0, OW); }
static void specs(float y, float gap, float r, Col rim, Col glass) { rod(-gap, y, gap, y, 1.6f, rim); for (int i = -1; i <= 1; i += 2) { card(i * gap, y, r, r * 0.92f, rim); ell(i * gap, y, r * 0.66f, r * 0.6f, light(glass, 0.35f), glass, M_CUT); } }
static void glove(float x, float y, float r) { card(x, y, r, r, rgb(0xFFFFFF)); }
// What is held turns, whoever holds it doesn't. Forward is up the page. It goes behind the body when it points away from you.
static const float REACH = 6, SHOP_TILT = 0.62f;  // held out this far, so a head never hides it; and in menus held rather upright, so it stays off the words
template <class W, class B> static void pose(bool shop, float ang, float shopRot, W weapon, B body) {
    const float rot = ang + PI / 2 + (shop ? shopRot * SHOP_TILT : 0); const bool behind = cosf(rot) > -0.15f; auto w = [&] { Push p(at(sinf(rot) * REACH, 2 - cosf(rot) * REACH, rot)); weapon(); }; if (behind) w(); body(); if (!behind) w();
}

// ---------------------------------------------------------------- the heroes: a dodgeball, a burning coal, a lamp, a purse, a hammer, an alarm clock
static int g_heroArt = -1;  // which hero to draw, when it isn't the one in this game
static void heroRing(float time, Col c) { for (int i = 0; i < 3; i++) { const float an = time * 1.6f + i * TAU / 3; star(cosf(an) * 25, sinf(an) * 25, 5, 5, 2.6f, light(c, 0.2f), c, M_FOLD, OW); } }
static void drawHero(int hk, int lv, bool shop, float ang, float kick, float time) {
    const Col gild = K(0xFFC838), white = rgb(0xFFFFFF);
    switch (hk) {
    case H_MARROW: {  // Coach Brenda: a red dodgeball, a tracksuit, a whistle
        const int n = lv >= 9 ? 3 : lv >= 7 ? 2 : 1; const Col suit = K(0x2468D0), hair = K(0x5C3020);
        pose(shop, ang, 0.72f, [&] { for (int i = 0; i < n; i++) { Push q(at(0, 0, (i - (n - 1) * 0.5f) * 0.72f)); rod(0, -4, 0, -13, 4.6f, suit); if (kick < 0.5f || shop) ball(0, -22, lv >= 10 ? 9.4f : lv >= 8 ? 8.8f : 8.f); glove(0, -14, 3.8f); } },
            [&] { for (int i = -1; i <= 1; i += 2) card(i * 10.5f, 0, 4.4f, 5.6f, hair); worker(suit, K(0xC88054)); for (int i = -1; i <= 1; i += 2) line(i * 4.6f, 6, i * 8.f, 18, 2, white); cap(-11, 10.6f, lv >= 5 ? gild : K(0xE83830)); if (lv >= 4) specs(-3, 4.3f, 4.4f, K(0x202430), rgb(0x60E880)); card(0, 12, 3.4f, 3, gild); plank(3.4f, 11, 2.4f, 1.5f, gild, 0.5f); });
        if (lv >= 10) heroRing(time, gild); } break;
    case H_CINDER: {  // Grill Gary: an apron, and a hot coal in a pair of tongs
        const float s = lv >= 8 ? 8.6f : 7.2f, rot = ang + PI / 2 + (shop ? 0.72f * SHOP_TILT : 0); const int n = lv >= 7 ? 2 : 1; const Col skin = K(0xF09878);
        pose(shop, ang, 0.72f, [&] { for (int i = 0; i < n; i++) { Push q(at(0, 0, n == 2 ? (i ? 0.6f : -0.6f) : 0)); for (int k = -1; k <= 1; k += 2) rod(k * 1.5f, -4, k * 4.f, -19, 2.6f, K(0xD0D8E8)); card(0, -23, s, s * 0.9f, K(0x34282C)); ell(0, -23, s * 0.55f, s * 0.5f, rgb(0xFFD060), rgb(0xF05018), M_CUT); glove(0, -10, 3.8f); } },
            [&] { trap(0, 10, 16, 9, 0.7f, K(0xD83828), K(0x8C1818), 0, OW); trap(0, 12, 10, 7.6f, 0.72f, white, K(0xC8C8D0), 0, OW); flame(0, 13, lv >= 5 ? 6.f : 4.4f, time); face(0, -4, 11, skin); trap(0, -14, 9, 4.6f, 1.2f, white, K(0xD0D4DC), 0, OW); plank(0, -10.6f, 9.6f, 2.4f, lv >= 5 ? gild : white, 1); if (lv >= 4) specs(-4, 4.2f, 4.2f, K(0x202430), rgb(0xFFA030)); });
        for (int i = 0; i < n; i++) { const float r2 = rot + (n == 2 ? (i ? 0.6f : -0.6f) : 0); flame(sinf(rot) * REACH + sinf(r2) * 24, 2 - cosf(rot) * REACH - cosf(r2) * 24 - 8 - kick * 3, s * 0.95f, time + i); }
        if (lv >= 10) for (int i = 0; i < 4; i++) { const float an = time * 1.5f + i * TAU / 4; flame(cosf(an) * 26, sinf(an) * 24, 6, time + i); } } break;
    case H_TALLOW: {  // Lampshade Phil: he is a lamp. The shade is where a head should be
        const float w = lv >= 7 ? 19.f : lv >= 5 ? 17.f : 15.f, on = 0.75f + 0.25f * sinf(time * 2.2f) + kick * 0.3f; glow(0, -4, 34 + lv * 1.5f, rgb(0xFFD060, tmin(1.f, on))); plank(0, 18, 11, 2.6f, K(0x8C5C34), 1.2f); trap(0, 11, 9.5f, 7, 0.6f, K(0x3C7C78), K(0x1C4844), 0, OW); necktie(7, 5, K(0xE8A030)); rod(0, 4, 0, -4, 4, gild);
        if (lv >= 8) card(0, 4, 5, 5, rgb(0xFFF8C0)); trap(0, -7, w, 11, 0.56f, rgb(0xFFF0A8), rgb(0xFFC040), 0, OW); plank(0, 3.4f, w + 0.6f, 1.8f, K(0xD87838), 0.8f); plank(0, -17.6f, w * 0.58f, 1.6f, K(0xD87838), 0.8f); const Col sk = rgb(0xFFD868); for (int i = -1; i <= 1; i += 2) bead(i * 4.4f, -7, 3.6f, i * -0.1f, sk, white); line(-2.6f, -0.6f, 2.6f, -0.6f, 1.3f, K(0x7C4810)); rod(w * 0.6f, 3, w * 0.6f, 11, 1.4f, gild); card(w * 0.6f, 12, 2.2f, 2.2f, gild);
        if (lv >= 10) heroRing(time, rgb(0xFFE070)); } break;
    case H_PENNY: {  // Coupon Carol: a purse as big as she is
        const float s = lv >= 9 ? 13.f : lv >= 7 ? 12.f : lv >= 2 ? 11.f : 9.5f; const Col hair = K(0xB060C0), bag = lv >= 9 ? gild : K(0xD83860); for (int i = -1; i <= 1; i += 2) card(-3 + i * 9.f, -5, 6, 7, hair); card(-3, -11, 9.6f, 6, hair); { Push m(at(-3, 0)); worker(K(0x48A078), K(0xF4C8A4), -3, 10); } { Push m(at(-3, 0)); specs(-3.4f, 4, 3.6f, lv >= 4 ? gild : K(0x7C3890), lv >= 4 ? rgb(0x80F0A0) : rgb(0xD0E8FF)); }
        ring(12, 9 - s * 0.75f, s * 0.62f, s * 0.2f, gild, PI / 2, 0, OW); if (kick > 0) gold(12, -4 - kick * 12, 5); trap(12, 11, s * 0.95f, s * 0.68f, 0.76f, light(bag, 0.07f), dark(bag, 0.25f), 0, OW); plank(12, 11 - s * 0.6f, s * 0.74f, 1.8f, gild, 0.8f); card(12, 11 - s * 0.6f, 2.2f, 2.2f, gild); textInk(12, 12 - s * 0.45f, "%", s * 0.95f, white, 0, 1.6f); if (lv >= 10) for (int i = 0; i < 4; i++) { const float an = time * 1.6f + i * TAU / 4; gold(cosf(an) * 27, sinf(an) * 25, 4); } } break;
    case H_AXE: {  // Demolition Doug: a hard hat and one very heavy hammer
        const float s = lv >= 8 ? 31.f : lv >= 2 ? 28.f : 25.f; const Col hat = lv >= 9 ? gild : K(0xF8A020);
        pose(shop, ang, 0.72f, [&] { if (lv >= 7) { { Push a(at(-5, 0, -0.62f - kick * 0.7f)); axe(s * 0.8f, true, lv >= 10); } Push b(at(5, 0, 0.62f + kick * 0.7f)); axe(s * 0.8f, true, lv >= 10); } else { Push a(at(0, 0, kick * 0.9f)); axe(s, lv >= 5, false); } glove(0, -10, 4); },
            [&] { trap(0, 11, 17, 9, 0.66f, K(0xF87820), K(0xA84810), 0, OW); for (int i = -1; i <= 1; i += 2) plank(i * 6.f, 12, 1.7f, 7, rgb(0xFFF060), 0.6f); face(0, -2, 11.4f, K(0x945C3C)); pie(0, -7, 12, PI / 2, -PI / 2, light(hat, 0.1f), dark(hat, 0.2f), M_PLASTIC, OW); plank(0, -7, 13.6f, 2, hat, 1); plank(0, -14, 2, 5.4f, light(hat, 0.15f), 1); if (lv >= 4) specs(-2, 4.4f, 4.2f, K(0x202430), rgb(0xFF7040)); }); } break;
    case H_NANA: {  // Nana Snooze: a bun, glasses, and an alarm clock in her lap
        const Col hair = K(0xD8DCE8); card(0, -17, 5.6f, 5, hair); card(0, -8, 12.4f, 9, hair); coat(15, K(0x9068B8)); face(0, -4, 10.4f, K(0xF4D0B8)); for (int i = -1; i <= 1; i += 2) { ring(i * 4.f, -4.2f, 3.8f, 1.2f, gild, 4, 0, 0.8f); if (lv < 4) ell(i * 4.f, -3.6f, 2.8f, 2.4f, K(0xF0C8B0), K(0xE0B098)); } if (lv < 4) for (int i = -1; i <= 1; i += 2) line(i * 4.f - 2.2f, -2.6f, i * 4.f + 2.2f, -2.6f, 1.2f, K(0x5C3828));
        if (lv >= 7) glow(0, 12, 26, rgb(0x90A8E0, 0.8f)); const float r = (lv >= 7 ? 11.6f : 10.f) * (1 + kick * 0.1f), t = G.cdCry > HE[H_NANA].cd[0] - 5 ? 0.6f : floorf(time); alarmClock(0, 12, r, t, lv >= 5 ? gild : K(0xE84840)); if (lv >= 10) heroRing(time, K(0xA0B8F0)); } break;
    }
}

// ---------------------------------------------------------------- the towers
static bool g_noDisc = false;  // mergers bring their own ring to stand in
static void drawTower(int type, int a, int b, float ang, float kick, float time, int lv = 1, float orb = 0, bool inShop = false) {
    Vivid vv(0.72f); const float rot = ang + PI / 2, R0 = TD[type].r; const Col white = rgb(0xFFFFFF), gild = K(0xFFC838), steel = K(0xD0DCEC), iron = K(0x5C6478), red = K(0xE83830), dk = K(0x2C3040);
    shadow(2, 8, R0 * 1.2f, R0 * 0.95f); if (!inShop && !g_noDisc) { ell(0, 6, R0 * 1.18f, R0 * 1.06f, rgb(0xD0D4E0), rgb(0x8C90A8), 0, OW); ell(0, 6, R0 * 1.04f, R0 * 0.92f, rgb(0x4C5478), rgb(0x343A58)); }  // a rubber mat, so nobody is lost on dark ground
    switch (type) {
    case T_DART: {  // an intern in a shirt and tie, and a dart as long as he is
        const Col sh = a >= 4 ? gild : a >= 3 ? steel : K(0x3C88E0), tp = a >= 4 ? rgb(0xFFE480) : K(0xE8F0FC), fl = a >= 4 ? rgb(0xFFF0A0) : a >= 3 ? K(0xF8D030) : red; const float L = a >= 3 ? 34.f : a >= 1 ? 29.f : 24.f, W = a >= 3 ? 6.4f : 4.6f; const int n = b >= 3 ? 3 : b >= 2 ? 2 : 1;
        pose(inShop, ang, 0.72f, [&] { if (kick < 0.5f || inShop) for (int i = 0; i < n; i++) { Push q(at(0, 0, (i - (n - 1) * 0.5f) * 0.52f)); rod(0, -5, 0, -L + 5, a >= 3 ? 5.f : 4.f, sh); for (int k = -1; k <= 1; k += 2) tri(k * (a >= 3 ? 4.4f : 3.4f), -7, a >= 3 ? 4.4f : 3.4f, a >= 3 ? 7.f : 5.6f, fl, dark(fl, 0.2f), 0, OW, k * 0.3f); spike(0, -L, W, W * 1.6f, 0, tp); } glove(0, -13, 4.2f); },
            [&] { worker(b >= 4 ? K(0x34407C) : rgb(0xF4F8FF), K(0xF8C494)); necktie(8, 6, b >= 4 ? gild : red); card(0, -12, 7, 3.4f, K(0x8C5428)); spike(4, -14, 3, 3.6f, 0.9f, K(0x8C5428)); if (a >= 2) specs(-3.2f, 4.4f, 4.6f, K(0xF87820), rgb(0xB0F0FF)); if (b >= 1) mug(-13, 10, 5.4f, white); });
    } break;
    case T_TACK: {  // a lawn sprinkler that was filled with nails
        const bool hot = a >= 3, saw = b >= 3; const Col c = K(hot ? 0xE85020 : saw ? 0x4878C8 : 0x38A848); const int n = b >= 2 ? 16 : b >= 1 ? 12 : 8; const float len = saw ? 8.f : 6.4f, w = saw ? 4.6f : n > 12 ? 2.4f : 3;
        { Push s(at(0, 0, time * (saw ? b >= 4 ? 4.f : 1.8f : 0.6f + a * 0.5f), 1 + kick * 0.10f)); for (int i = 0; i < n; i++) { const float an = i * TAU / n; if (!saw) rod(cosf(an) * 9, sinf(an) * 9, cosf(an) * 15, sinf(an) * 15, n > 12 ? 3.2f : 4.4f, light(c, 0.2f)); spike(cosf(an) * (saw ? 18.f : 20.f), sinf(an) * (saw ? 18.f : 20.f), w, len, an + PI / 2, steel); } if (b >= 4 && !hot) star(0, 0, 15, 10, 3, steel, dark(steel, 0.3f), M_METAL, OW); }
        card(0, 0, 12, 12, c); if (hot) { flame(0, -4, 11, time); if (a >= 4) for (int i = 0; i < 8; i++) { const float an = i * TAU / 8 + time * 0.8f; flame(cosf(an) * 19, sinf(an) * 19, 7.5f, time + i, an + PI / 2); } } else { card(0, 0, 6, 6, a >= 2 ? gild : K(0xF8D030)); if (a >= 1) for (int k = 0; k < a; k++) { const float an = time * 2.4f + k * PI; card(cosf(an) * 7, sinf(an) * 7, 3.2f, 3.2f, gild); } }
    } break;
    case T_RANG: {  // a clerk with a headset, and what somebody brought back
        const Col rc = a >= 2 ? K(0xB8C4DC) : b >= 4 ? gild : b >= 3 ? K(0x40B0F0) : K(0xF88020); const float s = a >= 1 ? 19.f : 16.f;
        pose(inShop, ang, 0.72f, [&] { if (a < 4 && (inShop || kick < 0.5f)) for (int i = 0; i < (b >= 2 ? 2 : 1); i++) { Push q(at(0, 0, b >= 2 ? (i ? 0.62f : -0.62f) : 0)); rang(0, -22, s, rc, 0, b >= 3); } glove(0, -12, 4.2f); },
            [&] { worker(K(0x20A0A0), K(0xB87850)); card(0, -12.4f, 8, 3.2f, K(0x241C24)); ring(0, -4, 11.6f, 2.2f, dk, PI / 2, 0, OW); for (int i = -1; i <= 1; i += 2) card(i * 11.f, -3, 3.4f, 4.4f, b >= 4 ? gild : dk); rod(10, 0, 5, 5, 1.6f, dk); card(4.4f, 5, 1.9f, 1.6f, red); plank(-5, 13, 3.4f, 2.4f, b >= 1 ? K(0xF8D030) : white, 0.6f); });
        if (a >= 4) for (int i = 0; i < 3; i++) { const float an = time * 2 + i * TAU / 3; rang(cosf(an) * 21, sinf(an) * 21, 12, K(i == 0 ? 0xF88020 : i == 1 ? 0x40B0F0 : 0xFFD040), an, false); }
    } break;
    case T_CANNON: {  // a chrome toaster with a bomb in it
        const bool two = b >= 4; const Col c = b >= 3 ? K(0x58B050) : a >= 3 ? red : steel; const float pop = kick * 12, br = (a >= 3 ? 9.4f : 8.f) * (two ? 0.86f : 1); if (b >= 1) for (int i = 0; i < 3; i++) ring(0, 15.f + i * 2.6f, 9, 2, K(0x98A4BC), 4, 0, 1);
        for (int i = 0; i < (two ? 2 : 1); i++) { const float x = two ? (i ? 8.4f : -8.4f) : 0, y = -10 - pop; card(x, y, br, br, dk); if (a >= 2) for (int k = -1; k <= 1; k++) spike(x + k * br * 0.8f, y - br * (k ? 0.7f : 1.05f), 2, 3.6f, k * 0.8f, steel); if (b >= 3) ring(x, y, br * 0.6f, 2.6f, K(0xF0C080)); rod(x + 3, y - br * 0.8f, x + 5, y - br - 4, 1.8f, white); flame(x + 5, y - br - 6, 4.4f, time + i); }
        box(0, 7, 19, 12, 6, light(c, 0.2f), dark(c, 0.35f), 0, OW); line(-13, 1, 10, 1, 2.2f, light(c, 0.7f)); line(14, 1, 14.4f, 1, 2.2f, light(c, 0.7f)); box(0, -3.6f, 14, 2, 1.6f, a >= 3 ? rgb(0xFF9030) : INK, a >= 3 ? rgb(0xF05018) : INK); plank(0, 18, 15, 2, dk, 1); box(18.6f, 7, 1.6f, 8, 1, INK, INK); plank(20, 1 + kick * 10, 4, 2.6f, red, 1); ell(-9, 11, 3.4f, 3.4f, dk, dk, 0, 1); line(-9, 11, -7, 9, 1.4f, white); if (a >= 1) for (int i = 0; i < 4; i++) card(-13.f + i * 8.6f, 20.f + (i & 1) * 2, 2.4f, 1.8f, K(0xB87838)); if (b >= 2) { card(8, 8, 5, 5, gild); card(8, 8, 1.6f, 1.6f, dk); }
    } break;
    case T_SNOW: {  // a desk fan
        const float R = (b >= 4 ? 23.f : b >= 3 ? 21.f : b >= 1 ? 19.f : 17.f) * (1 + kick * 0.05f); const Col bl = K(b >= 2 ? 0x3070E0 : 0x50B8F8), rim = a >= 4 ? K(0xB8F0FF) : steel; const int n = a >= 1 ? 5 : 3; if (b >= 3) glow(0, -3, R * 1.7f, rgb(0x90E0FF, 0.7f));
        if (b >= 1) { rod(8, 19, 18, 21, 2, dk); rod(18, 21, 21, 15, 2, dk); plank(21, 12, 2.8f, 3, white, 0.8f); } rod(0, 8, 0, 18, 6, dk); plank(0, 20, 12, 3, dk, 2.4f);
        ell(0, -3, R, R, K(0x344870), K(0x1C2844), 0, OW); { Push f(at(0, -3, time * (b >= 3 ? 11.f : 6.f))); for (int i = 0; i < n; i++) { Push q(at(0, 0, i * TAU / n)); ell(R * 0.12f, -R * 0.48f, R * (n > 3 ? 0.24f : 0.34f), R * 0.42f, light(bl, 0.25f), bl, 0, 1.1f, 0.4f); } }
        ring(0, -3, R * 0.98f, 3, rim, 4, 0, OW); ring(0, -3, R * 0.62f, 1.4f, rim); for (int i = 0; i < 3; i++) { const float an = i * PI / 3; line(-cosf(an) * R, -3 - sinf(an) * R, cosf(an) * R, -3 + sinf(an) * R, 1.3f, rim); } card(0, -3, 4.6f, 4.6f, b >= 2 ? red : white);
        if (a >= 2) for (int i = -2; i <= 2; i++) spike(i * R * 0.36f, -3 + R * (0.98f - abs(i) * 0.10f) + 3, 2.6f, (i & 1 ? 4.4f : 6.4f) + a * 0.5f, PI, K(0xD0F4FF)); if (a >= 3) for (int i = -1; i <= 1; i += 2) { const float s = a >= 4 ? 7.f : 5; box(i * 16.f, 15, s, s, 1.6f, K(0xE8FBFF), K(0x80C8F0), M_PLASTIC, OW, i * 0.2f); ell(i * 16.f - 1.6f, 12.6f, 1.8f, 1.2f, white, white); }
    } break;
    case T_SAP: {  // a pump bottle. The spout turns, the bottle doesn't
        const Col s = a >= 4 ? rgb(0xE83878) : a >= 2 ? rgb(0x90D038) : rgb(0xF89C20); const int n = b >= 4 ? 3 : 1; const float nz = b >= 1 ? 6.4f : 5.f, w = a >= 1 ? 13.f : 11.f; if (b >= 3) for (int i = -1; i <= 1; i += 2) { plank(i * 17.f, 9, 5, 9, s, 4); plank(i * 17.f, -1, 3, 2, white, 0.8f); }
        const float r2 = rot + (inShop ? 1.1f : 0), py = -13 + kick * 4; auto spout = [&] { for (int i = 0; i < n; i++) { Push q(at(0, py, r2 + (i - (n - 1) * 0.5f) * 0.6f)); rod(0, 0, 0, -16, nz, white); drop(0, -22, a >= 1 ? 5.6f : 4.6f, s); } }; const bool behind = cosf(r2) > 0.3f; if (behind) spout();
        rod(0, -4, 0, py, 4, steel); plank(0, 8, w, 12.4f, s, 5); plank(0, -4.6f, 6, 2.6f, white, 1); plank(0, 9, w - 3, 6.6f, white, 1.6f); if (a >= 3) { plank(0, 9, 4.6f, 1.6f, red, 0.4f); plank(0, 9, 1.6f, 4.6f, red, 0.4f); box(0, 9, 4.6f, 1.6f, 0.4f, red, red); } else drop(0, 9.4f, 4.4f, s); if (a >= 2) for (int i = 0; i < 3; i++) { const float t = fmodf(time * 0.7f + i * 0.33f, 1.f); ell(-w * 0.8f + sinf(i * 3.f) * 2, 16 - t * 20, 1.5f, 1.5f, light(s, 0.6f), light(s, 0.4f)); } card(0, py, 6.6f, 5, white); if (b >= 2) card(0, py - 1, 3.4f, 2.6f, red); if (!behind) spout();
    } break;
    case T_SNIPER: {  // a guard in a peaked cap, and a gun that goes on and on
        const Col m = a >= 4 ? gild : a >= 2 ? K(0x90B0E0) : iron, u = K(0x2C4C9C); const float L = a >= 3 ? 41.f : a >= 1 ? 37.f : 32.f;
        pose(inShop, ang, 0.78f, [&] { Push q(at(0, kick * 5)); for (int i = 0; i < (b >= 4 ? 2 : 1); i++) { const float x = b >= 4 ? (i ? 3.4f : -3.4f) : 0; rod(x, -10, x, -L, a >= 3 ? 5.4f : 4.4f, m); if (a >= 3) plank(x, -L, 4, 3.4f, m, 0.8f); } plank(0, -7, 4.4f, 8, K(0x9C5C30), 1.5f); if (b >= 1) { plank(6.8f, -15, 3.8f, 5.6f, dk, 1.5f); ell(6.8f, -18.6f, 2.8f, 2.6f, rgb(0xC0FFB0), rgb(0x30C860), M_CUT); } if (b >= 2) plank(-6, -11, 3, 4.4f, red, 0.8f); glove(0, -14, 4); },
            [&] { worker(u, K(0xF0B088)); cap(-11.5f, 11.6f, u); star(0, -12.4f, 4, 5, 2.6f, gild, gild, 0, 0.9f); if (b >= 3) { gold(-9, 13, 5.8f); textInk(-9, 9.8f, "$", 6.4f, K(0x7C3C10), 0, 1.6f); } });
    } break;
    case T_BOAT: {  // a rubber duck. The guns turn, the duck looks at you
        const Col y = K(b >= 4 ? 0xF8A828 : 0xFFD830), gun = K(0x6C7890), bk = K(0xF87820); const int side = b >= 4 ? 3 : b >= 3 ? 2 : b >= 2 ? 2 : 1; ring(0, 9, 25 + sinf(time * 2) * 1.2f, 2, K(0xE8FAFF, 0.6f)); Push fl(at(0, sinf(time * 2.2f + orb)));
        const float gl = a >= 1 ? 26.f : 21.f; auto guns = [&] { Push p(at(0, 4, rot + (inShop ? 0.5f : 0))); for (int i = 0; i < side; i++) for (int j = -1; j <= 1; j += 2) { Push q(at(j * (15.f - i * 4), kick * 3, j * (i * 0.42f))); rod(0, 2, 0, -gl + i * 3, b >= 3 ? 5.4f : 4.6f, gun); if (b >= 1) plank(0, -gl + 5 + i * 3, 3.6f, 1.8f, gild, 0.6f); } }; const bool behind = cosf(rot) > -0.15f; if (behind) guns();
        if (a >= 3) for (int i = 0; i < (a >= 4 ? 2 : 1); i++) for (int j = -1; j <= 1; j += 2) { const float x = j * (19.f + i * 6), y0 = 13.f - i * 4; plank(x, y0, 3, 7.6f, K(0x50B048), 3); spike(x, y0 - 8, 3, 3.4f, 0, red); }
        spike(0, -1, 6, 8, 0, y); card(0, 9, 19, 12, y); for (int i = -1; i <= 1; i += 2) card(i * 14.f, 8, 5.4f, 8, light(y, 0.1f), i * 0.4f); card(0, -8, 11.6f, 11, y); for (int i = -1; i <= 1; i += 2) bead(i * 5.4f, -10, 3.7f, i * 0.12f, y, white); ell(0, -3.4f, 7, 3.4f, light(bk, 0.1f), dark(bk, 0.15f), 0, OW); line(-5.4f, -3.2f, 5.4f, -3.2f, 1.2f, dark(bk, 0.6f));
        if (b >= 4) { pie(0, -13, 11.6f, PI / 2, -PI / 2, K(0x64785C), K(0x3C4C38), M_PLASTIC, OW); plank(0, -13, 12.6f, 1.8f, K(0x64785C), 0.9f); } if (a >= 2) { glow(0, -19, 16, rgb(0xFFF0A0)); card(0, -19, 4.4f, 4.4f, rgb(0xFFF4B0)); } if (!behind) guns();
    } break;
    case T_PLANE: {  // a landing pad: a big H in a ring
        plank(0, 3, 19, 17, K(0x506078), 3); ring(0, 3, 13, 2.4f, K(0xFFD040)); for (int i = -1; i <= 1; i += 2) line(i * 4.f, -3, i * 4.f, 9, 3, white); line(-4, 3, 4, 3, 3, white); for (int i = 0; i < tmin(a, 4); i++) card(-16.f, 16.f - i * 8, 2.2f, 2.2f, K(0x60E070)); for (int i = 0; i < tmin(b, 4); i++) card(16.f, 16.f - i * 8, 2.2f, 2.2f, red);
    } break;
    case T_MAGE: {  // somebody hired for a birthday: a paper hat, a cotton beard, a wand that works
        const bool hot = a >= 3, blue = b >= 3; const Col r = K(hot ? 0xE04020 : blue ? 0x2868E0 : 0x8840D0), o = a >= 1 ? rgb(0xFF9030) : blue ? rgb(0x80DCFF) : rgb(0xFFE050); const float s = b >= 1 ? 11.f : 9.f;
        pose(inShop, ang, 1.2f, [&] { rod(0, -3, 0, -21, 3.4f, dk); rod(0, -18, 0, -21, 3.4f, white); glow(0, -26, 24, fade(o, 0.8f)); star(0, -26 - kick * 3, s, 5, 2.6f, light(o, 0.5f), o, M_PLASTIC, OW, 0); glove(0, -11, 4); if (blue) { zigzag(-11, -25, 7, 2.6f, rgb(0xE0F8FF)); if (b >= 4) zigzag(11, -25, 7, 2.6f, rgb(0xE0F8FF)); } },
            [&] { coat(15, r); face(0, -2, 10.6f, K(0xF4B898)); for (int i = -1; i <= 1; i++) card(i * 5.4f, 6.4f - abs(i) * 2, 5, i ? 5.f : 7.6f, white); tri(0, -21, 10.6f, 12.4f, light(r, 0.07f), dark(r, 0.18f), 0, OW); ell(0, -9.4f, 14.6f, 3.6f, light(r, 0.1f), dark(r, 0.2f), 0, OW); if (b >= 2) { card(0, -17, 4.6f, 4.6f, rgb(0xB0F0E0)); ell(-1.2f, -18.4f, 1.3f, 1.3f, white, white); } else star(0, -17, 4.8f, 5, 2.6f, gild, gild, 0, 0.8f); { Push t(at(13, -4, 0.3f + sinf(time * 2) * 0.12f)); line(-2, -5, 0, 0, 1, dk); plank(0, 3, 3.4f, 4.4f, white, 0.6f); line(-1.6f, 2.4f, 1.6f, 2.4f, 1, red); line(-1.6f, 4.6f, 1.6f, 4.6f, 1, red); } });  // the rental tag is still on
        if (a >= 1) { const float q = rot + (inShop ? 1.2f * SHOP_TILT : 0); flame(sinf(q) * (26 + REACH), 2 - cosf(q) * (26 + REACH) - 7, s * 0.8f, time); } if (a >= 2) for (int i = -1; i <= 1; i += 2) flame(i * 16.f, 13, a >= 4 ? 12.f : a >= 3 ? 9.f : 7.f, time + i);
    } break;
    case T_MILL: {  // a vending machine that only has cactuses
        const Col c = a >= 3 ? K(0x7048C8) : red, g = a >= 2 ? K(0xA8BCD0) : K(0x48B050); const int ch = b >= 4 ? 5 : b >= 3 ? 3 : 1; plank(0, 0, 17, 20, c, 2.5f); box(-2.6f, -5, 11.6f, 11.6f, 1.5f, K(0xE8F8FF), K(0xA8D0E8), 0, OW);
        const int n = a >= 4 ? 1 : a >= 3 ? 2 : a >= 1 ? 6 : 4, cols = n >= 6 ? 3 : n >= 2 ? 2 : 1; const float s = a >= 4 ? 9.6f : a >= 3 ? 6.4f : n > 4 ? 3.5f : 4.2f; for (int i = 0; i < n; i++) { const int rows = (n + cols - 1) / cols; pricker(-2.6f + (i % cols - (cols - 1) * 0.5f) * (cols == 3 ? 7.4f : 11.f), -5 + (i / cols - (rows - 1) * 0.5f) * 11, s, g, i == 0 ? kick * 0.3f : 0); }
        plank(12.8f, -8, 2.2f, 3, dk, 0.6f); for (int i = 0; i < 2; i++) card(12.8f, -1.f + i * 4.6f, 1.6f, 1.6f, gild); for (int i = 0; i < ch; i++) { const float x = (i - (ch - 1) * 0.5f) * (ch > 3 ? 6.8f : 10.f); box(x, 13, ch > 3 ? 2.7f : ch > 1 ? 4.f : 9.f, 3.4f, 1, INK, INK, 0, OW); } if (b >= 1) gear(17, 14, b >= 4 ? 8.f : 6.6f, time * (b >= 2 ? 3.f : 1.5f), b >= 4 ? gild : steel); if (b >= 2) gear(-17, 14, 6.6f, -time * 3, b >= 4 ? gild : steel);
    } break;
    case T_DRUMS: {  // one big loudspeaker
        const float bt = powf(fabsf(sinf(time * (a >= 2 ? 6.3f : 3.9f))), 4), w = a >= 1 ? 17.f : 15.f; const Col c = a >= 4 ? K(0xE8A020) : K(0x343848), cn = K(a >= 3 ? 0x40C8F0 : 0xF86030);
        if (b >= 4) { for (int i = 0; i < 2; i++) { const float f = fmodf(time * 0.7f + i * 0.5f, 1.f); ring(0, 0, 20 + f * 18, 2.6f, K(0x90F0D0, 0.8f * (1 - f))); } rod(-10, -18, -14, -32, 2.4f, steel); card(-14, -33, 3, 3, red); } if (a >= 2) for (int i = -1; i <= 1; i += 2) { plank(i * (w + 6), 10, 6, 10, c, 2); card(i * (w + 6), 11, 4.8f, 4.8f, cn); ell(i * (w + 6), 11, 2, 2, dk, dk); }
        if (b >= 3) { Push m(at(8, -25, 0.25f)); trap(4, 0, 9, 8, 0.36f, white, K(0xC8CCD8), 0, OW, -PI / 2); plank(-6, 0, 3.4f, 4, red, 1); } plank(0, 0, w, 20, c, 3); card(0, -11, 5, 5, cn); ell(0, -11, 2, 2, dk, dk); const float r = w * (0.76f + 0.05f * bt); card(0, 6, w * 0.84f, w * 0.84f, steel); card(0, 6, r, r, cn); ell(0, 6, r * 0.6f, r * 0.6f, dark(cn, 0.35f), dark(cn, 0.5f)); card(0, 6, r * (0.34f + 0.05f * bt), r * (0.34f + 0.05f * bt), dk);
        if (b >= 1) { glow(-w + 4, -15, 10, rgb(0x60FF80)); card(-w + 4, -15, 2.8f, 2.8f, rgb(0x80FF90)); } if (b >= 2) { Push t(at(w - 1, 15, 0.25f)); plank(0, 0, 6.4f, 4.4f, K(0xFFE050), 1); textInk(0, -4, "%", 7.6f, K(0xA01818), 0, 1.6f); }
    } break;
    case T_FRUIT: {  // a piggy bank
        const Col p = a >= 4 ? gild : a >= 3 ? steel : K(0xF890A8), d = dark(p, 0.30f); const float s = a >= 2 ? 1.12f : a >= 1 ? 1.02f : 0.9f; Push z(at(0, 2, 0, s)); for (int i = -1; i <= 1; i += 2) { plank(i * 9.f, 15, 4, 4.4f, d, 1.4f); spike(i * 11.f, -11, 5.4f, 6, i * 0.5f, p); } card(0, 2, 18.5f, 15.5f, p);
        const float cy = -17.5f - fabsf(sinf(time * 1.6f)) * 2 - kick * 6; gold(0, cy, 6.4f); textInk(0, cy - 4, "$", 7.2f, K(0x8C4C10), 0, 1.8f); ell(0, -11.6f, 6.4f, 2.2f, INK, INK); ell(0, -8.6f, 8.6f, 3, light(p, 0.07f), p);
        for (int i = -1; i <= 1; i += 2) bead(i * 7.6f, -2, 3.8f, i * -0.1f, p, white); card(0, 5, 7.6f, 5.4f, light(p, 0.15f)); for (int i = -1; i <= 1; i += 2) ell(i * 2.7f, 5, 1.4f, 2, d, dark(d, 0.4f)); for (int i = 0; i < tmin(a, 4); i++) gold(-15.f + i * 10, 18.f + (i & 1) * 2, 4.6f);
        if (b >= 3) { ring(15, 6, 4.4f, 2.4f, steel, PI / 2, 0, OW); plank(15, 11, 6.6f, 5.4f, b >= 4 ? gild : iron, 1.4f); ell(15, 11, 1.8f, 2, INK, INK); } else if (b >= 1) { plank(15, 11, 5, 6.4f, K(0x3878D8), 1); box(15, 8.4f, 3, 1, 0.3f, white, white); } if (b >= 2) put(S_HEART, 0, -15, 10, b >= 4 ? 8.4f : 6.4f, b >= 4 ? 8.f : 6.f, K(0xF04048), K(0xB02030), OW);
    } break;
    case T_TITAN: {  // the regional manager: mostly shoulders
        const Col f = K(a >= 4 ? 0x5C2C80 : 0x44506C), m = a >= 3 ? gild : iron, lc = a >= 4 ? rgb(0x80F0FF) : a >= 3 ? rgb(0xFFE880) : a >= 2 ? rgb(0xE070FF) : a >= 1 ? rgb(0xFF4030) : INK, skin = K(0xF08C78); const float L = b >= 1 ? 32.f : 26.f; if (b >= 4) star(0, 5, 34, 9, 2.6f, K(0x9C8474), K(0x5C4840), M_FOLD, OW, 0.3f);
        pose(inShop, ang, 0, [&] { for (int i = -1; i <= 1; i += 2) { Push q(at(i * 17.f, kick * 2)); plank(0, -L * 0.5f, 6.4f, L * 0.5f, m, 2); plank(0, -L, 7.6f, 3, light(m, 0.12f), 1); if (a >= 1) glow(0, -L, 16, fade(lc, 0.8f)); card(0, -L - 1.6f, 5.4f, 3.4f, lc); if (a >= 1) ell(0, -L - 1.6f, 3, 1.8f, light(lc, 0.7f), light(lc, 0.5f)); } },
            [&] { trap(0, 10, 25, 13, 1.0f, light(f, 0.07f), dark(f, 0.25f), 0, OW); for (int i = -1; i <= 1; i += 2) { card(i * 20.f, 3, 8, 8, f); card(i * 20.f, 14, b >= 3 ? 8.6f : 6.4f, b >= 3 ? 8.6f : 6.4f, b >= 3 ? red : skin); } tri(0, 7, 9, 10, white, K(0xD8DCE8), 0, OW, PI); necktie(7, 8, a >= 3 ? gild : red); face(0, -8, 12.6f, skin); card(0, -18, 8, 3, K(0x5C4434)); if (b >= 2) specs(-8.4f, 4.8f, 4.8f, dk, rgb(0x90FFA0)); }); if (a >= 4) for (int i = -1; i <= 1; i++) spike(i * 7.f, -23 - (i ? 0.f : 1.f), 3.6f, i ? 4.4f : 6, i * 0.12f, gild);
    } break;
    case T_HERO: drawHero(g_heroArt >= 0 ? g_heroArt : heroKind(), lv, inShop, ang, kick, time); break;
    case T_HOUND: {  // false teeth with a key in them
        const int n = a >= 4 ? 4 : a >= 3 ? 3 : a >= 1 ? 2 : 1; const float ch = fabsf(sinf(time * (a >= 2 ? 11.f : 6.f))) * 0.5f + 0.35f + kick * 0.3f; if (b >= 4) glow(0, 4, 34, rgb(0xFF6020, 0.9f)); static const float q[4][4][3] = {{{0, 2, 1.25f}}, {{7, -7, 0.88f}, {-6, 8, 0.98f}}, {{0, -11, 0.8f}, {10, 8, 0.82f}, {-10, 7, 0.82f}}, {{-10, -9, 0.74f}, {10, -10, 0.74f}, {10, 9, 0.8f}, {-10, 10, 0.8f}}};
        for (int i = 0; i < n; i++) { const float* e = q[n - 1][i]; Push p(at(e[0], e[1], 0, e[2])); chatter(ch + 0.15f * sinf(time * 3 + i * 2), b, time * 3 + i, true); }
    } break;
    case T_JAR: {  // a box with a slot, and what people put in it
        const Col c = b >= 3 ? red : K(0x3C78D8); const float w = a >= 1 ? 17.f : 14.f; const int n = a >= 4 ? 4 : a >= 3 ? 3 : 1; if (a >= 3) glow(0, -8, 34, fade(b >= 3 ? rgb(0xFF7050) : rgb(0xFFF0A0), 0.7f));
        for (int i = 0; i < n; i++) { const float t = i - (n - 1) * 0.5f; Push q(at(t * 8.4f, -12 - (1 - fabsf(t) * 0.4f) * 3 - kick * 6 + sinf(time * 2 + i * 2) * 1.2f, t * 0.24f)); envelope(n > 1 ? 7.4f : 9.f, b, 1); } plank(0, 7, w, 13, c, 2); box(0, -2, w - 3.4f, 2.2f, 1, INK, INK, 0, 1); plank(0, -6.4f, w + 1.4f, 2, light(c, 0.1f), 1); plank(0, 10, 9.4f, 6.4f, white, 1); textInk(0, 3.4f, "!", 13, K(0xC01818), 0, 2.2f); if (b >= 1) plank(0, 21, w + 1, 1.8f, steel, 0.8f);
        if (b >= 2) for (int i = -1; i <= 1; i += 2) card(i * (w - 3), 16, 1.8f, 1.8f, gild); if (a >= 2) { Push k(at(w + 1, 6, 0.5f)); rod(0, 5, 0, -7, 3, K(0xF8D030)); spike(0, 7, 1.8f, 2.4f, PI, dk); } if (b >= 4) for (int i = -1; i <= 1; i += 2) { rod(i * (w + 1), -2, i * (w + 5), -12, 2.6f, steel); card(i * (w + 5), -14, 4, 4, rgb(0xFF5030)); }
    } break;
    case T_HOOK: {  // a claw machine: a lit window, prizes, and a claw that has let go of better things than you
        const Col c = b >= 4 ? K(0x5C6478) : b >= 2 ? K(0xD03878) : K(0xF050A0), hc = a >= 4 ? gild : steel; plank(0, 13, 17, 8.6f, c, 2); box(0, -5, 15.6f, 14, 1.5f, rgb(0xB8F0FF), rgb(0x5890D8), 0, OW); glow(0, -4, 24, rgb(0xD0F8FF, 0.5f)); static const int pc[5] = {0xF84040, 0xFFD040, 0x50C850, 0x4080F0, 0xF88020}; for (int i = 0; i < 5; i++) card(-10.4f + i * 5.2f, 5.f - (i & 1) * 2.4f, 4, 4, K(pc[i]));
        plank(0, -20, 18, 4, c, 2); for (int i = 0; i < 5; i++) ell(-13.f + i * 6.5f, -20, 1.7f, 1.7f, fmodf(time * 2 + i * 0.4f, 1.f) < 0.5f ? rgb(0xFFF8B0) : rgb(0xF0A030), rgb(0xF0A030), M_CUT, 0.8f); for (int i = -1; i <= 1; i += 2) plank(i * 15.8f, -5, 1.8f, 14, light(c, 0.12f), 0.8f);
        if (kick < 0.45f || inShop) { Push q(at(sinf(time * 0.9f) * 5, -7, 0, a >= 3 ? 1.35f : 1.1f)); line(0, -9, 0, -3, 2, dk); claw(hc, b >= 1 ? 1.f : 0.f, 0.5f + 0.2f * sinf(time * 2)); } rod(-9, 11, -9, 6, 2.6f, dk); card(-9, 5.4f, 3.2f, 3.2f, red); box(6, 14, 6, 4, 1, INK, INK, 0, 1); if (a >= 1) for (int i = 0; i < tmin(a, 3); i++) ring(18.6f, 4.f + i * 5, 3, 1.6f, steel, 4, 0, 1); if (b >= 3) for (int i = -1; i <= 1; i += 2) spike(i * 12.f, -27, 3.4f, 5, 0, steel);
    } break;
    case T_GATE: {  // a striped arm on a post
        const Col post = a >= 4 ? K(0x5C6478) : K(0xF8C020); const int n = a >= 2 ? 2 : 1; const float th = a >= 3 ? 4.6f : a >= 1 ? 4.f : 3.2f; plank(-14, 8, 6, 13, post, 1.5f); plank(-14, 21, 8, 2, dk, 0.8f); if (a >= 3) plank(15, 12, 3.4f, 9, post, 1);
        for (int i = n - 1; i >= 0; i--) { Push g(at(-14, 1.f - i * 11, -0.10f - i * 0.2f - kick * 0.9f)); boom(0, 34, th, a >= 3 ? steel : white, b >= 3 ? K(0xF87820) : red); if (b >= 1) for (int k = 0; k < 4; k++) spike(8.f + k * 7.5f, th + (b >= 2 ? 4.f : 3.f), b >= 3 ? 3.4f : 2.6f, b >= 3 ? 6.4f : b >= 2 ? 5 : 3.6f, PI, b >= 4 ? red : steel); card(0, 0, 4.6f, 4.6f, dk); }
        const float bl = sinf(time * 5) > 0 ? 1.f : 0.3f; glow(-14, -9, 14, rgb(0xFF4020, bl)); card(-14, -9 - (n > 1 ? 5.f : 0.f), 4, 4, mixc(K(0x8C1810), rgb(0xFF6040), bl)); plank(-14, 11, 3.6f, 3.4f, K(0x3878D8), 0.8f); textInk(-14, 7.4f, "P", 7, white, 0, 1.7f); if (b >= 4) for (int i = 0; i < 2; i++) gear(4.f + i * 13, 18, 6, time * 4 * (i ? -1 : 1), steel);
    } break;
    case T_OMEN: {  // one eye on a stalk, dressed for work
        const Col ir = a >= 4 ? rgb(0xFF4020) : a >= 3 ? rgb(0xF0A020) : a >= 1 ? rgb(0x30B0E0) : rgb(0x48A848), suit = K(0x3C4458); const int n = b >= 4 ? 5 : b >= 3 ? 3 : b >= 2 ? 2 : 1; const float r2 = inShop ? rot + 0.9f : rot, ex = inShop ? 0 : sinf(r2), ey = inShop ? 0.25f : -cosf(r2);
        static const float q[5][5][3] = {{{0, -9, 13.5f}}, {{-9.6f, -8, 9.6f}, {9.6f, -11, 9.6f}}, {{0, -18, 8.6f}, {-12, -4, 8.6f}, {12, -5, 8.6f}}, {}, {{0, -7, 9}, {-13, -15, 6.6f}, {13, -16, 6.6f}, {-16, 1, 6.2f}, {16, 0, 6.2f}}};
        for (int i = n - 1; i >= 0; i--) { const float* e = q[n - 1][i]; rod(0, 8, e[0] * 0.8f, e[1] + e[2] * 0.6f, 4.6f, K(0xF0A8A0)); } coat(12.5f, suit); tri(0, 8, 5, 5, white, K(0xD8DCE8), 0, 1, PI); necktie(7, 6, a >= 3 ? red : K(0x3878D8));
        for (int i = n - 1; i >= 0; i--) { const float *e = q[n - 1][i], R = e[2] * (1 + kick * 0.06f), x = e[0], y = e[1]; if (a >= 3) glow(x, y, R * 1.9f, fade(ir, 0.6f)); card(x, y, R, R, white); ell(x + ex * R * 0.34f, y + ey * R * 0.34f, R * 0.52f, R * 0.52f, light(ir, 0.2f), dark(ir, 0.2f), 0, 0.8f); ell(x + ex * R * 0.42f, y + ey * R * 0.42f, R * 0.26f, R * 0.28f, INK, INK); ell(x - R * 0.3f, y - R * 0.34f, R * 0.13f, R * 0.13f, white, white); if (b >= 1) ring(x, y, R * 1.02f, 2, a >= 4 ? red : gild, 4, 0, 1); pie(x, y - R * 0.1f, R * 1.04f, 1.05f, -PI / 2,K(0xF0A8A0), K(0xC87870), 0, 1); }
    } break;
    case T_BELL: {  // the bell on every counter
        const float S = a >= 3 ? 1.16f : 1; const Col m = a >= 4 ? K(0xF03828) : steel; if (b >= 1) { const float f = fmodf(time * 0.45f, 1.f); ring(0, 2, 18 + f * 18, 2.4f, K(0xD8E8FF, 0.6f * (1 - f))); } Push z(at(0, 3, sinf(time * 40) * kick * 0.08f, S)); if (a >= 4) glow(0, -2, 38, rgb(0xFF5030, 0.8f));
        plank(0, 14, 20, 3.4f, dk, 1.6f); pie(0, 11, 17.5f, PI / 2, -PI / 2, light(m, 0.25f), dark(m, 0.25f), 0, OW); plank(0, 11, 18.6f, 1.9f, light(m, 0.1f), 1); rod(0, -6, 0, -10 + kick * 3, 3.4f, steel); card(0, -11 + kick * 3, 5, 3.4f, a >= 4 ? gild : a >= 1 ? red : dk); if (a >= 2) { ell(-7, 3, 4, 3, dark(m, 0.4f), dark(m, 0.2f), 0, 0, 0.5f); zigzag(7, 3, 5, 1.6f, dark(m, 0.6f)); } ell(-7.5f, 0, 2, 3.8f, white, white, 0, 0, 0.6f);
        if (b >= 2) { Push t(at(0, 14)); for (int i = -1; i <= 1; i += 2) tri(i * 4.6f, 0, 3.4f, 4.6f, K(0x3878D8), K(0x1C4C9C), 0, 1.1f, i * -PI / 2); card(0, 0, 2, 2, K(0x3878D8)); } if (b >= 3) { rod(16, 10, 16, -8, 2.4f, gild); plank(16, -12, 8.4f, 5.4f, white, 1); textInk(16, -16, b >= 4 ? "99" : "12", 8.4f, K(0xC01818), 0, 1.6f); }
    } break;
    case T_MAW: {  // a shark in a swimming pool. orb: how full it is
        const float full = tclamp(orb, 0.f, 1.f), chew = full > 0.95f ? 0.10f + 0.10f * sinf(time * 9) : 0, op = tmax(0.16f, 1 - full * 0.8f - kick * 0.3f + chew); const Col g = K(b >= 4 ? 0x5C4C8C : 0x5C88B8), be = K(0xE8F4FC); if (a >= 4) { const float f = fmodf(time * 0.6f, 1.f); ring(0, 4, 36 - f * 16, 2.6f, K(0xA0F0FC, 0.8f * f)); } ring(0, 9, 24 + sinf(time * 2) * 1.2f, 2, K(0xE8FAFF, 0.6f));
        const float w = a >= 1 ? 20.f : 18.f; for (int i = -1; i <= 1; i += 2) spike(i * (w + 2), 10, 5.4f, 9, i * 2.0f, g); spike(0, -21, 6.4f, 10, 0.1f, g); card(0, 1, w, 17.5f, g); ell(0, 9, w - 3, 9.4f, be, dark(be, 0.12f)); for (int i = -1; i <= 1; i += 2) bead(i * 9.f, -9, b >= 4 ? 4.6f : 4.f, i * 0.26f, g, b >= 4 ? rgb(0xFFE060) : white); ell(0, 5, w - 4, 9.4f * op + 1, INK, INK, 0, 1); ell(0, 6.4f, w - 7, 7 * op, rgb(0xE84058), rgb(0x9C1830));
        const int n = b >= 2 ? 6 : b >= 1 ? 5 : 4; const float W = w - 4, tw = (W - 1) / n, th = (b >= 3 ? 7.f : 5.4f) * (0.4f + 0.6f * op); for (int s = -1; s <= 1; s += 2) for (int i = 0; i < n; i++) { const float x = (i - (n - 1) * 0.5f) * tw * 2, e = sqrtf(tmax(0.f, 1 - x * x / (W * W))); tri(x, 5 + s * (9.4f * op * e - th * 0.55f), tw * 0.9f, th * (0.5f + e * 0.5f), white, K(0xD8E0EC), 0, 1, s > 0 ? 0 : PI); }
        if (b >= 3) { cap(-15, 9, K(0xF83848)); } if (a >= 2) for (int i = -1; i <= (a >= 3 ? 1 : -1); i += 2) { Push m(at(i * 19.f, 17, 0, 0.42f)); card(0, 0, 16, 13, g); ell(0, 3, 12, 7, INK, INK); for (int k = -1; k <= 1; k++) tri(k * 7.f, -1, 3.4f, 4, white, white, 0, 0, PI); }
    } break;
    }
}
// ---------------------------------------------------------------- everything on top of a tower
// A legend stands in front of one golden rosette.
static void legendBack(float r, float time) { glow(0, 0, r * 3.0f, rgb(0xE8B040, 0.75f)); star(0, 3, r + 15, 12, 2.4f, rgb(0xFFD048), rgb(0xE09820), M_FOLD, OW, time * 0.3f); }
// The third path is one sign at the tower's foot. It grows with every upgrade, glows from the third on, and the fourth puts one on each side.
static void thirdSign(int type, float time) {
    const Col white = rgb(0xFFFFFF), steel = K(0xD0DCEC), gild = K(0xFFC838), red = K(0xE83830), dk = K(0x2C3040);
    switch (type) {
    case T_DART: drop(0, 0, 6.5f, rgb(0x60D8F0)); break;
    case T_TACK: rod(-5, -5, 5, -5, 3, steel); for (int i = -1; i <= 1; i += 2) rod(i * 5.f, -5, i * 5.f, 6, 3, steel); break;  // a staple
    case T_RANG: plank(0, 0, 5, 8, white, 0.8f); for (int i = 0; i < 3; i++) line(-3, -4.f + i * 3.6f, 3, -4.f + i * 3.6f, 1.2f, i == 2 ? red : dk); break;  // a receipt
    case T_CANNON: card(0, 3, 6.4f, 3.4f, K(0xFFE070)); flame(0, -3, 7, time); break;
    case T_SNOW: box(0, 0, 6, 6, 1.4f, K(0xE8FBFF), K(0x80C8F0), M_PLASTIC, OW, 0.3f); break;
    case T_SAP: ring(0, 0, 5, 4, K(0xF070A8), 4, 0, OW); for (int i = 0; i < 5; i++) { const float an = i * TAU / 5; line(cosf(an) * 5 - 1, sinf(an) * 5, cosf(an) * 5 + 1, sinf(an) * 5, 1.2f, i & 1 ? gild : white); } break;  // a doughnut
    case T_SNIPER: ell(0, 0, 6.6f, 6.6f, rgb(0xF4F8FF), rgb(0x7888A8), M_METAL, OW); break;
    case T_BOAT: for (int i = 0; i < 2; i++) ring(-4.f + i * 8, 1, 4.4f, 3, K(0x50C8F0), 1.6f, 0, OW); break;
    case T_PLANE: stapler(0, 0, 0.62f, 0); break;
    case T_MAGE: plank(0, 0, 5.4f, 7.6f, white, 1.4f, 0.2f); star(0, 0, 4, 5, 2.6f, red, red, 0, 0, 0.2f); break;
    case T_MILL: pricker(0, 0, 6.4f, K(0x48B050), 0); break;
    case T_DRUMS: rod(-4, 8, -4, -10, 2.6f, steel); tri(2, -5, 5, 6.4f, red, dark(red, 0.3f), 0, OW, PI / 2); break;
    case T_FRUIT: plank(0, 0, 8, 5.4f, K(0xFFE050), 1, -0.15f); textInk(0, -4.6f, "%", 9, K(0xA01818), 0, 1.7f); break;
    case T_TITAN: mug(-1, 0, 6.4f, red); break;
    case T_HOUND: for (int i = -1; i <= 1; i += 2) zigzag(i * 4.f, 0, 6, 2.2f, rgb(0xFFE050)); break;
    case T_JAR: card(0, 0, 7, 7, red); textInk(0, -5.6f, "!", 11.5f, white, 0, 2.2f); break;
    case T_HOOK: { Push q(at(0, -1, 0, 0.95f)); claw(steel, 0, 0.5f); } break;
    case T_GATE: plank(0, 0, 5.4f, 7.4f, K(0xFFE050), 0.8f, 0.12f); textInk(0, -5, "$", 9.6f, dk, 0, 1.8f); break;
    case T_OMEN: rod(-4, 8, -4, -10, 2.4f, dk); plank(2, -5, 5.4f, 4, red, 0.6f); break;
    case T_BELL: { Push q(at(0, 0, 0, 0.5f)); alarmClock(0, 0, 12, floorf(time), gild); } break;
    case T_MAW: for (int i = 2; i >= 0; i--) ring(0, 0, 2.f + i * 3, 1.8f, i & 1 ? white : K(0x50C8F0), 2.4f, time * 4 + i, 0.8f); break;
    }
}
static void drawThird(int type, int c, float time) {
    if (c <= 0) return; Vivid vv(0.72f); static const int gc[T_COUNT] = {0x60E0FF, 0xC0D0FF, 0xFFF0C0, 0xFF8030, 0x90E0FF, 0xFF90C0, 0xE0E8FF, 0x50D0F8, 0xFF8040, 0xFF8080, 0x70E060, 0xFF5040, 0xFFE040, 0xFF6040, 0, 0xFFE060, 0xFF5040, 0xC0D0FF, 0xFFE060, 0xFF5040, 0xFFD050, 0x50D0F8}; const float r = TD[type].r, s = c == 1 ? 0.66f : c == 2 ? 1.f : c == 3 ? 1.08f : 1.16f;
    for (int i = -1; i <= (c >= 4 ? 1 : -1); i += 2) { Push p(at(i * (r + 3), r * 0.72f, 0, s)); if (c >= 3) glow(0, 0, 19, K(gc[type], 0.85f)); thirdSign(type, time + i); }
}
// A finished path number five: one burst behind the tower. Gold for the first path, steel for the second, green for the third.
static void drawFifth(int p, float r, float time) {
    if (p < 0) return; Vivid vv(0.72f); static const int gc[] = {0xFFB030, 0xE0ECFF, 0x70FF90}; glow(0, 0, r * 2.4f, K(gc[p], 0.55f));
    static const int a[] = {0xFFD850, 0xE0ECFF, 0x70E070}, b[] = {0xE08020, 0x90A0C0, 0x1C9840}; static const float n[] = {9, 16, 6}; star(0, 3, r + (p == 2 ? 18 : 14), n[p], p == 1 ? 4.f : p ? 2.4f : 2.6f, K(a[p]), K(b[p]), M_FOLD, OW, p ? time * 0.5f : 0);
}
// A merger: a gear as wide as a table with the tower in the middle, and four arms made of pipe that end in white gloves. Two warning lamps on top.
static const int HCOL[T_COUNT] = {0xFF4030, 0x50C850, 0xF89030, 0xFF8020, 0x70D0FF, 0xF8A020, 0x4078F0, 0xFFD830, 0xFF5030, 0xA050F0, 0x50B850, 0xFF6040, 0xFF90B0, 0xF04030, 0, 0xFF7090, 0x4080F0, 0xF050A0, 0xF8C020, 0x50B8A0, 0xC8D4E8, 0x5090D8};
static void horrorBack(int type, float r, float time) {
    Vivid vv(0.8f); const Col g = K(HCOL[type]), pipe = K(0x98A4BC); glow(0, 0, r * 4.2f, fade(g, 0.55f + 0.12f * sinf(time * 2.3f)));
    for (int i = 0; i < 4; i++) { const float an = PI / 4 + i * TAU / 4 + sinf(time * 1.3f + i * 2.1f) * 0.12f, R1 = r * 1.9f, R2 = r * 2.5f + sinf(time * 2.3f + i * 1.7f) * 3, bend = (i & 1 ? 1 : -1) * 0.3f, ex = cosf(an + bend) * R1, ey = 4 + sinf(an + bend) * R1, hx = cosf(an) * R2, hy = 4 + sinf(an) * R2; rod(cosf(an) * r, 4 + sinf(an) * r, ex, ey, 7, pipe); rod(ex, ey, hx, hy, 6, pipe); card(ex, ey, 5.4f, 5.4f, g); boneHand(hx, hy, 1.7f, atan2f(hy - ey, hx - ex) + PI / 2); }
    { Push s(at(0, 5, time * 0.25f)); for (int i = 0; i < 12; i++) { const float an = i * TAU / 12; box(cosf(an) * r * 1.72f, sinf(an) * r * 1.6f, r * 0.20f, r * 0.20f, 1.5f, light(g, 0.1f), dark(g, 0.25f), 0, OW, an); } } ell(0, 5, r * 1.68f, r * 1.5f, light(g, 0.15f), dark(g, 0.3f), 0, 2); ell(0, 5, r * 1.44f, r * 1.26f, rgb(0x2C3040), rgb(0x1C2030));
    for (int i = 0; i < 16; i++) if (i & 1) { const float an = i * TAU / 16; Push q(at(cosf(an) * r * 1.56f, 5 + sinf(an) * r * 1.38f, an + 0.5f)); box(0, 0, r * 0.14f, r * 0.17f, 0.5f, rgb(0x1C2030), rgb(0x1C2030)); }  // hazard stripes
}
static void horrorFront(float r) { const float on = fmodf(g_faceT * 1.6f, 1.f); for (int i = -1; i <= 1; i += 2) { const bool lit = (on < 0.5f) == (i < 0); const float x = i * r * 1.0f, y = -r * 1.75f; rod(x, y + r * 0.7f, x, y, 4, K(0x98A4BC)); if (lit) glow(x, y - 3, r * 1.3f, rgb(0xFF5020)); card(x, y - 2, r * 0.30f, r * 0.34f, lit ? rgb(0xFF8050) : K(0xA02818)); plank(x, y + r * 0.26f, r * 0.34f, 2, K(0x2C3040), 0.8f); } }
static void drawPlane(int a, int b, float ang, float time);
// The whole tower with everything it has. Shop, sidebar, handbook and map all come through here.
static void drawFull(int type, const int* up, float ang, float kick, float time, int lv, float orb, bool inShop, bool legend, bool horror) {
    const float r = TD[type].r; g_faceT = time; Push size(at(0, 0, 0, inShop ? 1.f : 1.1f)); if (horror) horrorBack(type, r, time); else { if (legend) legendBack(r, time); if (type != T_HERO) for (int p = 2; p >= 0; p--) if (up[p] >= 5) { drawFifth(p, r, time); if (p < 2) break; } }
    { Push big(at(0, 0, 0, horror ? 1.22f : 1)); g_noDisc = horror; drawTower(type, up[0], up[1], ang, kick, time, lv, orb, inShop); g_noDisc = false; if (!horror) drawThird(type, up[2], time); }  // a merger has arms and lamps already: with the signs on top nobody could tell what it was made of
    if (horror) horrorFront(r);
}
static void drawPlane(int a, int b, float ang, float time) {  // the flying part, drawn above the balloons: four rotors and whatever it is delivering
    Vivid vv(0.72f); Push p(at(0, 0, ang + PI / 2)); const Col c = K(b >= 3 ? 0xE83830 : a >= 3 ? 0x3478E8 : 0xF0F4FC), arm = K(0x4C5468), white = rgb(0xFFFFFF), tip = a >= 4 ? K(0xFFD040) : K(0x60C8F8);
    if (b >= 3) for (int i = -1; i <= 1; i += 2) for (int k = 0; k < (b >= 4 ? 2 : 1); k++) { const float x = i * (8.f + k * 6); plank(x, 1, 2.8f, 8, white, 2); spike(x, -9, 2.8f, 4, 0, K(0xE83830)); }
    for (int i = -1; i <= 1; i += 2) for (int j = -1; j <= 1; j += 2) { const float x = i * 14.f, y = j * 12.f; rod(0, 0, x, y, 4, arm); card(x, y, 3.4f, 3.4f, arm); Push q(at(x, y, time * 26 * i * j)); ell(0, 0, 9.4f, 9.4f, fade(light(tip, 0.5f), 0.35f), fade(tip, 0.35f)); box(0, 0, 9, 1.5f, 1, tip, tip, 0, 0.9f); }
    if (b >= 1 && b < 3) { plank(0, 6, b >= 2 ? 9.f : 7.f, b >= 2 ? 8.f : 6.4f, K(0xD09858), 1); line(0, b >= 2 ? -1.f : 0.f, 0, b >= 2 ? 13.f : 12.f, 2.4f, K(0xF0E0B0)); } plank(0, -2, 7.4f, 8.4f, c, 4); if (a >= 1) plank(0, 1, 4, 2, tip, 1); if (a >= 2) { card(0, -10, 4, 4, arm); ell(0, -10.4f, 2.2f, 2.2f, rgb(0xB0FFB0), rgb(0x30D060), M_CUT); } else card(0, -9, 2.8f, 2.2f, K(0xE83830));
}

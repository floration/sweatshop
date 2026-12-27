#pragma once
#include "paper.h"
// Included by art.h: every tower, hero, legend and horror. The rules here are strict, because a tower is about 40 pixels tall in a game:
//   - One figure, one big thing that says what it does. The thing is at least as big as the head.
//   - Bodies stay upright and look at you. Only what they hold turns toward the target.
//   - Plain card in one main color per tower. No fringes, frills, rows of holes or anything thinner than 2 units.
//   - An upgrade changes the big thing (size, metal, number) or adds one clear piece. It never adds decoration.
// ---------------------------------------------------------------- plain card
static void card(float x, float y, float w, float h, Col c, float rot = 0) { ell(x, y, w, h, light(c, 0.07f), dark(c, 0.26f), 0, OW, rot); }
static void plank(float x, float y, float w, float h, Col c, float r = 1.5f, float rot = 0) { box(x, y, w, h, r, light(c, 0.07f), dark(c, 0.26f), 0, OW, rot); }
static void rod(float ax, float ay, float bx, float by, float w, Col c) { line(ax, ay, bx, by, w, c, 0, OW); }
static void spike(float x, float y, float w, float h, float rot, Col c) { tri(x, y, w, h, c, dark(c, 0.15f), M_FOLD, OW, rot); }
static void crownUp(float y, float w, float h, Col c) { for (int i = -1; i <= 1; i++) spike(i * w * 0.66f, y - h * 0.8f, w * 0.38f, i ? h * 0.8f : h * 1.1f, i * 0.12f, c); plank(0, y, w, 2.2f, c, 0.6f); }
static void zigzag(float x, float y, float s, float w, Col c) { const float q[4][2] = {{0.4f, -1}, {-0.4f, 0.1f}, {0.4f, -0.1f}, {-0.4f, 1}}; for (int k = 0; k < 2; k++) for (int i = 0; i < 3; i++) line(x + q[i][0] * s, y + q[i][1] * s, x + q[i + 1][0] * s, y + q[i + 1][1] * s, k ? w : w + 2.4f, k ? c : INK); }
static void drop(float x, float y, float s, Col c) { tri(x, y - s * 0.75f, s * 0.62f, s * 0.75f, light(c, 0.1f), c, 0, OW); ell(x, y + s * 0.2f, s * 0.72f, s * 0.72f, c, dark(c, 0.25f), 0, OW); tri(x, y - s * 0.62f, s * 0.5f, s * 0.7f, light(c, 0.1f), c); ell(x - s * 0.2f, y + s * 0.1f, s * 0.18f, s * 0.26f, light(c, 0.6f), light(c, 0.6f)); }
// A face that looks at you: skull, two ears, a pale mask, two slanted eyes and a shut mouth. That is all of it.
static void scowl(float x, float y, float gap, float w, float h, Col c) { for (int i = -1; i <= 1; i += 2) ell(x + i * gap, y, w, h, c, c, 0, 0, i * -0.38f); }
static void ape(float y, float r, int fur, int mask, float ear) {
    const Col f = K(fur), m = K(mask), m1 = dark(m, 0.16f); if (ear > 0) for (int i = -1; i <= 1; i += 2) { card(i * r * 1.02f, y - r * 0.05f, r * ear, r * ear, f); ell(i * r * 1.04f, y - r * 0.05f, r * ear * 0.5f, r * ear * 0.5f, m1, m1); }
    card(0, y, r, r * 0.96f, f); for (int i = -1; i <= 1; i += 2) ell(i * r * 0.32f, y - r * 0.02f, r * 0.40f, r * 0.38f, m, m); ell(0, y + r * 0.42f, r * 0.58f, r * 0.42f, m, m1);
    if (shareware()) for (int i = -1; i <= 1; i += 2) bead(i * r * 0.34f, y + r * 0.02f, r * 0.28f, i * -0.32f, f, rgb(0xFFFFFF)); else scowl(0, y + r * 0.02f, r * 0.33f, r * 0.23f, r * 0.115f, INK); line(-r * 0.22f, y + r * 0.58f, r * 0.22f, y + r * 0.58f, r * 0.10f, dark(m, 0.65f));
}
static void lid(float x, float y, float r, int side, Col c) { ell(x - side * r * 0.1f, y - r * 0.72f, r * 1.05f, r * 0.62f, c, dark(c, 0.12f), 0, 0, side * -0.42f); }  // a heavy lid over a big eye: a stare, not a surprise
static void coat(float w, Col c) { trap(0, 11, w, 8, 0.62f, light(c, 0.06f), dark(c, 0.26f), 0, OW); }
// What is held turns, whoever holds it doesn't. Forward is up the page. It goes behind the body when it points away from you.
static const float REACH = 6, SHOP_TILT = 0.62f;  // held out this far, so a head never hides it; and in menus held rather upright, so it stays off the words
template <class W, class B> static void pose(bool shop, float ang, float shopRot, W weapon, B body) {
    const float rot = ang + PI / 2 + (shop ? shopRot * SHOP_TILT : 0); const bool behind = cosf(rot) > -0.15f; auto w = [&] { Push p(at(sinf(rot) * REACH, 2 - cosf(rot) * REACH, rot)); weapon(); }; if (behind) w(); body(); if (!behind) w();
}

// ---------------------------------------------------------------- the heroes: a slingshot, a fire, a candle, a sack of money, an axe, a clock
static int g_heroArt = -1;  // which hero to draw, when it isn't the one in this game
static void heroRing(float time, Col c) { for (int i = 0; i < 3; i++) { const float an = time * 1.6f + i * TAU / 3; star(cosf(an) * 25, sinf(an) * 25, 5, 5, 2.6f, light(c, 0.2f), c, M_FOLD, OW); } }
static void drawHero(int hk, int lv, bool shop, float ang, float kick, float time) {
    const Col gild = K(0xFFC838), bone = rgb(0xF0E4C8);
    switch (hk) {
    case H_MARROW:
        pose(shop, ang, 0.72f, [&] { const Col w = K(0xC08848); rod(0, -6, 0, -17, 4.6f, w); for (int i = -1; i <= 1; i += 2) { rod(0, -17, i * 8.f, -24, 4.2f, w); rod(i * 8.f, -24, i * 8.f, -29, 4.2f, w); line(i * 8.f, -28, 0, -21 + kick * 9, 1.8f, K(0xD83028)); } card(0, -21 + kick * 9, 4.6f, 4.6f, K(0x8C4C24)); },
            [&] { if (lv >= 7) trap(0, 12, 18, 9, 0.6f, K(0xD83828), K(0x8C1818), 0, OW); coat(13, K(0x2C58A8)); ape(0, 11.5f, 0x8C7C70, 0xF4DCC0, 0.40f); if (lv >= 4) { line(-11, -5, 9, 3, 1.8f, INK); ell(3.8f, 0.2f, 3.8f, 3.4f, INK, INK); }
                const Col h = K(0x2C58A8), tr = lv >= 5 ? gild : bone; card(0, -8.5f, 17, 5.4f, tr); tri(0, -14.5f, 13, 9.5f, light(h, 0.05f), dark(h, 0.25f), 0, OW); ell(0, -8.6f, 14, 3.2f, dark(h, 0.15f), dark(h, 0.3f)); skull(0, -14, 5); });
        break;
    case H_CINDER: {
        auto fire = [&](float s) { rod(0, -6, 0, -17, 3, K(0xC89040)); card(0, -20, 6.4f, 5, K(0xB07830)); }; const float s = lv >= 9 ? 12.f : 9.5f; const float rot = ang + PI / 2 + (shop ? 0.72f * SHOP_TILT : 0);
        auto lit = [&](float r2) { flame(sinf(rot) * REACH + sinf(r2) * 24, 2 - cosf(rot) * REACH - cosf(r2) * 24 - 5 - kick * 3, s, time + r2); };
        pose(shop, ang, 0.72f, [&] { if (lv >= 7) { { Push a(at(0, 0, -0.6f)); fire(s); } Push b(at(0, 0, 0.6f)); fire(s); } else fire(s); }, [&] { coat(14, K(0x34242E)); const Col v = K(0x34242E); card(0, -2, 13.5f, 13.5f, v); card(0, 0, 10.2f, 10.4f, bone); ape(1, 8.8f, 0xB03C28, 0xE08060, 0); if (lv >= 5) scowl(0, 1.2f, 2.9f, 2.2f, 1.2f, rgb(0xFFC040)); });
        if (lv >= 7) { lit(rot - 0.6f); lit(rot + 0.6f); } else lit(rot); if (lv >= 10) for (int i = 0; i < 4; i++) { const float an = time * 1.5f + i * TAU / 4; flame(cosf(an) * 26, sinf(an) * 24, 6, time + i); } } break;
    case H_TALLOW: {
        coat(14, K(0x8C5C34)); card(0, -2, 13.5f, 13.5f, K(0x8C5C34)); ape(1, 9.8f, 0xA88C68, 0xF8E8C8, 0); for (int i = -1; i <= 1; i += 2) ell(i * 3.4f, 1, 3.4f, 3, K(0x5C4030), K(0x4C3424)); scowl(0, 1, 3.4f, 2.4f, 1.4f, rgb(0xFFC860)); line(-9, 12, 9, 12, 2.4f, bone);
        auto cand = [&](float x, float y, float h, float w) { glow(x, y - h, 26, rgb(0xF0B048, 0.7f)); plank(x, y - h / 2, w, h / 2, bone, 1); flame(x, y - h - 6, w * 1.7f, time + x); }; if (lv >= 7) cand(-15, 17, lv >= 10 ? 26.f : 18.f, 3.6f); cand(15, 17, lv >= 5 ? 26.f : 20.f, lv >= 5 ? 5.f : 4.2f); card(12.5f, 9, 3.4f, 3.4f, K(0xA88C68)); } break;
    case H_PENNY: {
        const float s = lv >= 9 ? 12.f : lv >= 7 ? 11.f : lv >= 2 ? 10.f : 8.5f; coat(13, K(0x5C4888)); ape(1, 10.8f, 0x54392C, 0xF4DCB0, 0.36f); if (lv >= 4) ring(3.6f, 1.2f, 4.2f, 1.6f, gild, 4, 0, 0.8f); const Col h = K(0x382C48); plank(0, -8, 14.5f, 2.6f, h, 2); plank(0, -17, 9.4f, 8, h, 1.5f); plank(0, -11.6f, 9.6f, 2.2f, lv >= 5 ? gild : K(0xC03028), 0.5f);
        tri(14, 10 - s, s * 0.62f, s * 0.5f, K(0xD8A860), K(0x9C6C34), 0, OW, PI); card(14, 11, s * 0.95f, s * 0.9f, K(0xD0A058)); textInk(14, 11 - s * 0.55f, "$", s * 1.05f, K(0x7C1C18), 0, 1.7f); if (kick > 0) gold(14, -4 - kick * 10, 4.6f); if (lv >= 10) for (int i = 0; i < 4; i++) { const float an = time * 1.6f + i * TAU / 4; gold(cosf(an) * 27, sinf(an) * 25, 4); } } break;
    case H_AXE:
        pose(shop, ang, 0.72f, [&] { const float s = lv >= 8 ? 31.f : lv >= 2 ? 29.f : 26.f; if (lv >= 7) { { Push a(at(-5, 0, -0.62f - kick * 0.7f)); axe(s * 0.8f, true, lv >= 10); } Push b(at(5, 0, 0.62f + kick * 0.7f)); axe(s * 0.8f, true, lv >= 10); } else { Push a(at(0, 0, kick * 0.9f)); axe(s, lv >= 5, false); } },
            [&] { trap(0, 11, 17, 9, 0.62f, K(0xD86C28), K(0x8C3C14), 0, OW); const Col h = K(0x2C2630); tri(0, -12, 8, 8, light(h, 0.08f), h, 0, OW); card(0, 0, 12.5f, 12.5f, h); tri(0, -10, 6.6f, 6.6f, light(h, 0.08f), light(h, 0.04f)); scowl(0, 0.5f, 4.6f, 3.4f, 1.6f, lv >= 4 ? rgb(0xFF7030) : rgb(0xFFD080)); if (lv >= 9) skull(0, 14, 5.4f); });
        break;
    case H_NANA: {
        coat(14, K(0x4058A8)); for (int i = -1; i <= 1; i += 2) card(i * 12.f, -6, 5, 4, K(0xB08C64), i * -0.5f); card(0, -4, 12.5f, 11, K(0xC09C70)); for (int i = -1; i <= 1; i += 2) { card(i * 5.6f, -4.5f, 6.2f, 6.2f, K(0x54382A)); ell(i * 5.6f, -4.f, 4.4f, lv >= 4 ? 2.3f : 1.5f, rgb(0xFFD070), rgb(0xE09030), 0, 0, i * -0.32f); }
        if (lv >= 7) glow(0, 12, 26, rgb(0x90A8E0, 0.8f)); const float r = (lv >= 7 ? 12.f : 10.5f) * (1 + kick * 0.1f), t = G.cdCry > HE[H_NANA].cd[0] - 5 ? 0.6f : floorf(time); card(0, 12, r, r, K(0xD8A038)); ell(0, 12, r * 0.76f, r * 0.76f, rgb(0xFFF4D8), rgb(0xF0DCB0)); const float h = t * 0.17f, m = t * -0.52f; line(0, 12, sinf(h) * r * 0.38f, 12 - cosf(h) * r * 0.38f, 2.4f, INK); line(0, 12, sinf(m) * r * 0.58f, 12 - cosf(m) * r * 0.58f, 1.8f, K(0xB01C18)); } break;
    }
    if (lv >= 10 && (hk == H_MARROW || hk == H_NANA)) heroRing(time, hk == H_NANA ? K(0xA0B8F0) : gild);
}

// ---------------------------------------------------------------- the towers
static bool g_noDisc = false;  // horrors bring their own hole to stand in
static void hog(float x, float y, float s, bool fire, bool grey, int teeth) {  // a hound's head, seen from the front
    Push p(at(x, y, 0, s)); const Col f = K(fire ? 0x8C2418 : grey ? 0x5C6078 : 0x8C5C38), li = fire ? rgb(0xFFD040) : rgb(0xFFC860); for (int i = -1; i <= 1; i += 2) spike(i * 6.f, -8, 3.6f, 6.5f, i * 0.30f, dark(f, 0.15f)); card(0, 0, 8.6f, 8, f); card(0, 6, 5, 5.4f, light(f, 0.10f)); ell(0, 3.2f, 2.4f, 1.6f, INK, INK); scowl(0, -1, 4, 2.4f, 1.2f, li);
    if (teeth) for (int i = -1; i <= 1; i += 2) for (int k = 0; k < (teeth >= 2 ? 2 : 1); k++) tri(i * (3.2f - k * 0.2f), 6.2f + k * 3.f, 1.3f, teeth >= 3 ? 2.9f : 2.3f, rgb(0xFFF4DC), rgb(0xE8D8B8), 0, 0.7f, PI + i * 0.25f);  // along the lips: under the chin they were tusks
}
static void drawTower(int type, int a, int b, float ang, float kick, float time, int lv = 1, float orb = 0, bool inShop = false) {
    Vivid vv(0.72f); const float rot = ang + PI / 2, R0 = TD[type].r; const Col bone = rgb(0xF4E8CC), gild = K(0xFFC838), steel = K(0xC4D0E4), wood = K(0xB87C44), iron = K(0x5C6478);
    shadow(2, 8, R0 * 1.2f, R0 * 0.95f); if (!inShop && !g_noDisc) { ell(0, 6, R0 * 1.18f, R0 * 1.06f, rgb(0xC8A070), rgb(0x8C6440), 0, OW); ell(0, 6, R0 * 1.06f, R0 * 0.95f, rgb(0x54385C), rgb(0x3A2844)); }  // a plain base, so nobody is lost on dark ground
    switch (type) {
    case T_DART: {  // a chimp and a dart as long as he is
        const Col sh = a >= 4 ? gild : a >= 3 ? steel : wood, tp = a >= 4 ? rgb(0xFFE480) : bone, fl = K(b >= 4 ? 0x30A050 : 0xD03828); const float L = a >= 3 ? 33.f : a >= 1 ? 28.f : 24.f, W = a >= 3 ? 6.2f : 5.2f; const int n = b >= 3 ? 3 : b >= 2 ? 2 : 1;
        pose(inShop, ang, 0.72f, [&] { if (kick < 0.5f || inShop) for (int i = 0; i < n; i++) { Push q(at(0, 0, (i - (n - 1) * 0.5f) * 0.52f)); rod(0, -5, 0, -L + 5, 3.4f, sh); for (int k = -1; k <= 1; k += 2) tri(k * 3.f, -8, 3, 5, fl, dark(fl, 0.2f), 0, OW, k * 0.3f); spike(0, -L, W, W * 1.5f, 0, tp); } card(0, -12, 4, 4, K(0xF0C898)); },
            [&] { coat(13, fl); ape(-1, 11.8f, 0x8C5430, 0xF0C898, 0.42f); plank(0, -9, 10, 2.6f, b >= 1 ? K(0x3880D8) : fl, 1.2f); if (a >= 2) for (int i = -1; i <= 1; i += 2) { card(i * 4.4f, -0.8f, 4.6f, 4.4f, K(0x3C3438)); ell(i * 4.4f, -0.8f, 3, 2.8f, rgb(0xB8FFA0), rgb(0x40C868)); } if (b >= 4) crownUp(-11.5f, 9, 6, gild); });
    } break;
    case T_TACK: {  // a wheel of nails
        const bool hot = a >= 3, saw = b >= 3; const Col c = K(hot ? 0x5C2C2C : saw ? 0x4878C8 : 0xD84034); const int n = b >= 2 ? 16 : b >= 1 ? 12 : 8; const float len = saw ? 9.f : 7.5f, w = saw ? 4.4f : n > 12 ? 3.f : n > 8 ? 3.6f : 4.4f;
        { Push s(at(0, 0, saw ? time * (b >= 4 ? 4.f : 1.2f) : 0, 1 + kick * 0.10f)); for (int i = 0; i < n; i++) { const float an = i * TAU / n; spike(cosf(an) * 18, sinf(an) * 18, w, len, an + PI / 2, saw ? steel : bone); } card(0, 0, 14, 14, c); ell(0, 0, 9.4f, 9.4f, dark(c, 0.45f), dark(c, 0.55f)); }
        if (b >= 4 && !hot) { star(0, 0, 10, 8, 3, steel, dark(steel, 0.3f), M_FOLD, OW, time * 4); } if (hot) { flame(0, -2, 11, time); if (a >= 4) for (int i = 0; i < 8; i++) { const float an = i * TAU / 8 + time * 0.8f; flame(cosf(an) * 19, sinf(an) * 19, 7.5f, time + i, an + PI / 2); } } else { hole(0, 0, 5, 5); for (int i = 0; i < tmin(a, 2); i++) { Push k(at(0, 0, time * 2.4f + i * PI)); rod(0, 0, 0, -10, 3.4f, gild); card(0, -10, 3.4f, 3.4f, gild); } }  // a crank for every upgrade
    } break;
    case T_RANG: {  // a hooded lemur with a scythe
        const Col cl = K(0x34304C), rc = a >= 2 ? K(0xA8B4C8) : b >= 4 ? gild : b >= 3 ? K(0xDCE8F8) : K(0xA84C34); const float s = a >= 1 ? 19.f : 16.f;
        pose(inShop, ang, 0.72f, [&] { if (a < 4 && (inShop || kick < 0.5f)) for (int i = 0; i < (b >= 2 ? 2 : 1); i++) { Push q(at(0, 0, b >= 2 ? (i ? 0.5f : -0.5f) : 0)); rod(0, -4, 0, -22, 3.4f, wood); rang(0, -24, s, rc, 0, b >= 3); } card(0, -11, 3.8f, 3.8f, K(0x9C98A8)); },
            [&] { coat(13, cl); tri(0, -14, 8, 8, light(cl, 0.07f), cl, 0, OW); card(0, -1, 13, 13, cl); tri(0, -12, 6.6f, 6.6f, light(cl, 0.07f), light(cl, 0.04f)); ell(0, 1.5f, 8.8f, 8.2f, rgb(0xE4E0DC), rgb(0xB8B4BC)); for (int i = -1; i <= 1; i += 2) ell(i * 3.9f, 0.5f, 3.7f, 3.2f, K(0x241E30), K(0x241E30), 0, 0, i * 0.3f); scowl(0, 0.5f, 3.9f, 2.6f, 1.3f, rgb(0xFF9830)); tri(0, 7, 3.4f, 4.4f, K(0x8C8490), K(0x5C5464), 0, 0.8f, PI); ell(0, 10.6f, 1.6f, 1.1f, INK, INK); if (b >= 1) plank(0, 12.5f, 9, 2, K(0x3880D8), 1); if (b >= 4) crownUp(-9, 9, 6, gild); });
        if (a >= 4) for (int i = 0; i < 3; i++) { const float an = time * 2 + i * TAU / 3; rang(cosf(an) * 21, sinf(an) * 21, 12, K(i == 0 ? 0xB83C2C : i == 1 ? 0x8CA4C8 : 0xE8E0C8), an, false); }
    } break;
    case T_CANNON: {  // a barrel, two wheels and a fuse
        Push p(at(0, 0, rot)); const Col c = b >= 3 ? K(0x5C9444) : a >= 3 ? K(0xC84430) : iron, rim = a >= 1 ? gild : steel; const float w = a >= 3 ? 11.f : 9.f, L = b >= 1 ? 42.f : 35.f; rod(-16, 5, 16, 5, 5, wood); for (int i = -1; i <= 1; i += 2) plank(i * 18.f, 5, 3.4f, 11, K(0xD8A058), 3);
        const int bars = b >= 4 ? 2 : 1; for (int i = 0; i < bars; i++) { const float bw = bars == 2 ? w * 0.72f : w; Push q(at(bars == 2 ? (i ? 7.4f : -7.4f) : 0, kick * 5)); if (a >= 2) for (int k = -1; k <= 1; k += 2) spike(k * (bw + 2.6f), 9 - L, 3.4f, 5.4f, k * PI / 2, bone); card(0, 10, bw + 1.4f, bw + 1, c); trap(0, 10 - L * 0.5f, bw + 0.6f, L * 0.5f, 0.76f, light(c, 0.08f), dark(c, 0.2f), 0, OW); plank(0, 2, bw + 1.6f, 2.2f, rim, 0.8f); if (b >= 2) plank(0, -9, bw + 0.4f, 2.2f, rim, 0.8f); plank(0, 10 - L, bw * 0.98f, 3.6f, rim, 1.4f); ell(0, 8 - L, bw * 0.70f, 2.6f, a >= 4 ? rgb(0xFFC050) : K(0x181420), a >= 4 ? rgb(0xF05018) : K(0x181420)); }
        rod(0, 20, 0, 23, 2.8f, bone); flame(0, 27, 5.4f, time, PI);
    } break;
    case T_SNOW: {  // a snow monkey on one big snowflake
        const Col ic = K(0xDCF4FF), id = K(0x70B8E8); const float R = (b >= 1 ? 27.f : 23.f) * (1 + kick * 0.08f); if (b >= 3) card(0, 4, R * 0.86f, R * 0.80f, id); if (a >= 3) star(0, 4, R + (a >= 4 ? 5 : 1), a >= 4 ? 12.f : 6.f, 3.4f, ic, id, M_FOLD, OW, 0);
        for (int i = 0; i < 6; i++) { Push s(at(0, 4, i * TAU / 6)); rod(0, 0, 0, -R, 4, ic); for (int k = -1; k <= 1; k += 2) rod(0, -R * 0.66f, k * 5.f, -R * 0.94f, 3, ic); if (a >= 1) spike(0, -R - 1, 3.4f, 4.4f, 0, ic); if (a == 2) { Push t(at(0, 0, PI / 6)); spike(0, -19, 3.6f, 6, 0, id); } }
        if (b >= 2) { const Col hood = K(0x2C4C84); trap(0, 11, 16, 8, 0.62f, light(hood, 0.06f), dark(hood, 0.26f), 0, OW); tri(0, -15, 8, 7, light(hood, 0.07f), hood, 0, OW); card(0, -1, 16.4f, 15.6f, hood); } else coat(12, bone);  // dressed for a longer winter
        card(0, -1, b >= 2 ? 12.4f : 14.f, b >= 2 ? 12.f : 13.5f, K(0xF4F0EC)); ape(0, 10.4f, 0xE8E0DC, 0xF07860, 0); if (b >= 4) crownUp(-10.5f, 10, 7, K(0x80D8FF));
    } break;
    case T_SAP: {  // a tamarin with a tank of glue and a nozzle
        const bool bad = a >= 2; const Col s = bad ? rgb(0x90D038) : rgb(0xF8AC28); const float nz = b >= 1 ? 9.f : 7.f; const int n = b >= 4 ? 3 : 1; if (b >= 3) for (int i = -1; i <= 1; i += 2) { plank(i * 14.f, 4, 5, 10, s, 4); plank(i * 14.f, -6, 4, 2, steel, 0.6f); }
        pose(inShop, ang, 0.78f, [&] { for (int i = 0; i < n; i++) { Push q(at(0, kick * 3, (i - (n - 1) * 0.5f) * 0.6f)); rod(0, -4, 0, -22, 5.4f, steel); trap(0, -24, nz, 4, 0.5f, gild, dark(gild, 0.25f), 0, OW, PI); } card(0, -13, a >= 1 ? 8.4f : 7.f, a >= 1 ? 8.4f : 7.f, s); ell(-2.4f, -15.4f, 1.8f, 2.4f, light(s, 0.6f), light(s, 0.6f)); if (a >= 4) skull(0, -13, 5.6f); if (b >= 2) rod(8, -13, 14 - kick * 5, -13, 4, K(0xD83028)); drop(0, -31, a >= 1 ? 5.4f : 4.4f, s); },
            [&] { coat(11, K(0x3C8040)); star(0, -2, 17, 12, 4, K(0xFFA030), K(0xD86818), 0, OW); ape(-1, 9.4f, 0xE88830, 0xFCE4C0, 0); if (a >= 3) for (int i = -1; i <= 1; i += 2) { card(i * 3.8f, -1, 4, 3.8f, K(0x2C2A28)); ell(i * 3.8f, -1, 2.6f, 2.4f, s, s); } trap(0, 6.2f, 8.8f, 4.8f, 0.62f, K(0x5C6C50), K(0x34402C), 0, OW, PI); line(-6.6f, 4.6f, 6.6f, 4.6f, 1.2f, K(0x8C9C78)); });  // a rag over the mouth: whoever brews this doesn't breathe it
    } break;
    case T_SNIPER: {  // a baboon in a green hood behind a very long gun
        const Col m = a >= 4 ? gild : a >= 2 ? K(0x90B0E0) : iron, g = K(0x70AC50); const float L = a >= 3 ? 39.f : a >= 1 ? 35.f : 30.f;
        pose(inShop, ang, 0.78f, [&] { Push q(at(0, kick * 5)); for (int i = 0; i < (b >= 4 ? 2 : 1); i++) { const float x = b >= 4 ? (i ? 3.2f : -3.2f) : 0; rod(x, -10, x, -L, a >= 3 ? 5.f : 4.f, m); if (a >= 3) plank(x, -L, 3.8f, 3.6f, m, 0.8f); } plank(0, -8, 4, 8, wood, 1.5f); plank(b >= 1 ? 6.4f : 5.2f, -15, b >= 1 ? 4.f : 2.6f, 5.4f, K(0x2C3040), 1.5f); if (b >= 1) ell(6.4f, -18, 2.6f, 2.4f, rgb(0xC0FFB0), rgb(0x30C860)); if (b >= 2) plank(-6, -11, 3, 4.4f, gild, 0.8f); card(0, -13, 3.6f, 3.6f, K(0xB07C60)); },
            [&] { coat(13, g); card(0, -2, 13.5f, 13, g); ell(0, 0.5f, 9, 9, K(0xB8A070), K(0x8C7448)); ell(0, 5, 5.6f, 7.4f, K(0xD09880), K(0xA06C58), 0, 1); scowl(0, -0.6f, 4.6f, 2.8f, 1.4f, INK); for (int i = -1; i <= 1; i += 2) ell(i * 1.7f, 9, 1.1f, 0.9f, INK, INK); if (b >= 3) { gold(-10, 13, 5.6f); textInk(-10, 9.8f, "$", 6.4f, K(0x7C3C10), 0, 1.6f); } });
    } break;
    case T_BOAT: {  // a gunboat with a hooded man at the back
        ring(0, 3, 24 + sinf(time * 2) * 1.2f, 1.8f, K(0xD8F4FF, 0.45f)); Push p(at(0, sinf(time * 2.2f + orb), rot)); const Col h = K(a >= 4 ? 0x2C5CA0 : b >= 4 ? 0x4C586C : 0xC83C2C), d = K(0xE8C890), gun = K(0x6C7890); const int side = b >= 4 ? 3 : b >= 3 ? 2 : b >= 2 ? 1 : 0;
        for (int i = 0; i < side; i++) for (int j = -1; j <= 1; j += 2) { const float y = 12.f - i * 8; rod(j * 8.f, y, j * 17.f, y - 3, 5, gun); } if (a >= 3) for (int i = 0; i < (a >= 4 ? 2 : 1); i++) for (int j = -1; j <= 1; j += 2) { const float x = j * (15.f + i * 6), y = -4.f + i * 7; plank(x, y, 2.8f, 8, K(0x58B048), 2.8f); spike(x, y + 8, 3.4f, 3, 0, K(0xD83028)); }
        // a long red hull with a sharp bow and a pale deck. Two guns, and somebody in a hood at the back
        tri(0, -17, 14, 15, light(h, 0.07f), light(h, 0.03f), 0, OW); plank(0, 9, 14, 13, h, 5); tri(0, -15.4f, 12.4f, 14.4f, light(h, 0.07f), light(h, 0.03f)); tri(0, -11, 8.6f, 11, d, d); box(0, 9, 9.6f, 9.6f, 3, d, dark(d, 0.15f));
        const float gl = a >= 1 ? 24.f : 18.f; { Push q(at(0, kick * 3)); for (int i = -1; i <= 1; i += 2) rod(i * 3.6f, -4, i * 3.6f, -4 - gl, 4.6f, gun); if (b >= 1) plank(0, -14, 7.4f, 2, gild, 0.6f); } card(0, -3, 7.4f, 6, gun);
        Push m(at(0, 12, -rot)); const Col k = K(0x34303C); card(0, 0, 7.4f, 7.2f, k); ell(0, 1, 4.8f, 4.4f, INK, INK); scowl(0, 1, 2.4f, 2, 1, rgb(0xFFC860)); if (a >= 2) lantern(-9.5f, 0, 5, rgb(0xFFD060), time, false);
    } break;
    case T_PLANE: {  // a landing strip
        plank(0, 2, 15, 18, K(0x3C3C50), 3); for (int i = 0; i < 3; i++) box(0, -9.f + i * 11, 1.8f, 3.6f, 0.6f, bone, bone); for (int i = 0; i < tmin(a, 4); i++) box(-10, 14.f - i * 8, 2, 2, 0.6f, gild, gild); for (int i = 0; i < tmin(b, 4); i++) ell(10, 14.f - i * 8, 2.2f, 2.2f, K(0xE03828), K(0xB02018));
    } break;
    case T_MAGE: {  // a mandrill under a tall hat, with a glowing staff
        const bool red = a >= 3, blue = b >= 3; const Col r = K(red ? 0xD03C24 : blue ? 0x3470D8 : 0x8044C0), o = a >= 1 ? rgb(0xFF9030) : blue ? rgb(0x80DCFF) : rgb(0xD880FF); const float s = b >= 1 ? 8.4f : 6.8f;
        pose(inShop, ang, 1.2f, [&] { rod(0, -3, 0, -20, 3.6f, wood); glow(0, -25, 24, fade(o, 0.8f)); card(0, -25 - kick * 3, s, s, o); ell(0, -25 - kick * 3, s * 0.5f, s * 0.5f, light(o, 0.7f), light(o, 0.5f)); card(0, -11, 3.6f, 3.6f, K(0x8C7044)); if (blue) { zigzag(-10, -25, 7, 2.6f, rgb(0xE0F8FF)); if (b >= 4) zigzag(10, -25, 7, 2.6f, rgb(0xE0F8FF)); } },
            [&] { coat(14, r); ape(2, 11, 0x74582C, 0x5C94E8, 0); box(0, 4.4f, 1.9f, 5.4f, 1.6f, K(0xF04028), K(0xD03020)); tri(0, -19, 10, 14, light(r, 0.07f), dark(r, 0.18f), 0, OW); card(0, -6, 17, 4.6f, r); tri(0, -18, 8.6f, 12, light(r, 0.07f), dark(r, 0.12f)); if (b >= 2) { ell(0, -14, 5, 3.6f, INK, INK); ell(0, -14, 4, 2.6f, rgb(0xC8FFB0), rgb(0x40D870)); ell(0, -14, 1.1f, 2.4f, INK, INK); } else { ell(0, -14, 2.6f, 5.4f, INK, INK); ell(0, -14, 1.5f, 4.2f, rgb(0xF0B8FF), rgb(0xA858E0)); } });
        if (a >= 1) { const float q = rot + (inShop ? 1.2f * SHOP_TILT : 0); flame(sinf(q) * (25 + REACH), 2 - cosf(q) * (25 + REACH) - 7, s, time); } if (a >= 2) for (int i = -1; i <= 1; i += 2) flame(i * 15.f, 10, a >= 4 ? 13.f : a >= 3 ? 9.f : 7.f, time + i);
    } break;
    case T_MILL: {  // a crate full of stakes, with a chute
        const Col c = a >= 3 ? K(0xC83C2C) : wood, st = a >= 2 ? steel : K(0xF0CC88); const int n = a >= 1 ? 5 : 3, ch = b >= 4 ? 5 : b >= 3 ? 3 : 1; const float h = a >= 4 ? 14.f : 11.f;
        for (int i = 0; i < n; i++) { const float t = i - (n - 1) * 0.5f; spike(t * (n > 3 ? 6.f : 8.f), -10 - (i & 1 ? 3.f : 0) - kick * 2, n > 3 ? 3.8f : 4.6f, h, t * 0.10f, st); }
        for (int i = 0; i < ch; i++) { const float x = (i - (ch - 1) * 0.5f) * (ch > 3 ? 7.f : 10.f); trap(x, 18, ch > 3 ? 3.4f : 5.f, 4.4f, 0.7f, iron, dark(iron, 0.3f), 0, OW); }
        plank(0, 4, 17, 11, c, 1.5f); for (int i = -1; i <= 1; i += 2) line(-16, 4 + i * 3.8f, 16, 4 + i * 3.8f, 1.6f, dark(c, 0.45f)); if (b >= 1) gear(15, 6, b >= 4 ? 9.f : 7.5f, time * (b >= 2 ? 3.f : 1.5f), b >= 4 ? gild : steel); if (b >= 2) gear(-15, 6, 7, -time * 3, b >= 4 ? gild : steel); if (a >= 3) spike(0, 4, 5, 7.4f, 0, st);
    } break;
    case T_DRUMS: {  // one big drum and two sticks
        const float bt = powf(fabsf(sinf(time * (a >= 2 ? 6.3f : 3.9f))), 6); const Col c = K(a >= 4 ? 0xB47C20 : 0x7C2C28); if (a >= 2) for (int i = -1; i <= 1; i += 2) { plank(i * 19.f, 12, 6, 6.4f, c, 2); card(i * 19.f, 5.4f, 6.8f, 3.4f, K(0xB88C40)); ell(i * 19.f, 5, 5.2f, 2.2f, rgb(0xE0D0B0), rgb(0xC0A880)); }  // a pair of small ones joins in
        if (b >= 4) for (int i = 0; i < 2; i++) { const float f = fmodf(time * 0.7f + i * 0.5f, 1.f); ring(0, 2, 20 + f * 18, 2.6f, K(0x90F0D0, 0.8f * (1 - f))); }
        if (b >= 3) { rod(-15, -2, -15, -30, 3.2f, wood); tri(-5, -23, 7, 10, K(0x8C48D0), K(0x5C2C94), 0, OW, PI / 2); } const float w = a >= 1 ? 18.f : 16.f; plank(0, 7, w, 10, c, 4); for (int i = 0; i < 4; i++) { const float x = -w * 0.75f + i * w * 0.5f; line(x - w * 0.25f, 1, x, 15, 1.6f, K(0xB89868)); line(x, 15, x + w * 0.25f, 1, 1.6f, K(0xB89868)); } card(0, -3, w + 1.4f, 7.6f, K(0xB88C40)); ell(0, -3.6f, w - 1.6f, 5.6f, rgb(0xE8D8B8), rgb(0xC8AC80));
        if (a >= 3) zigzag(0, 7, 8, 3.2f, rgb(0x70D0FF)); if (b >= 2 && a < 3) gold(0, 8, 6); for (int i = -1; i <= 1; i += 2) { const float l = (i > 0 ? bt : 1 - bt) * 7; rod(i * 20.f, -19 - l, i * 6.f, -8 - l, 2.8f, wood); card(i * 6.f, -8 - l, 4.4f, 3.8f, K(0x4C3038)); }  // heads wrapped in dark felt: white ones were lollipops
 if (b >= 1) lantern(17, 4, 6, rgb(0x80E860), time, false);
    } break;
    case T_FRUIT: {  // a stall that sells one thing: money
        const Col aw = K(a >= 4 ? 0xD89C28 : a >= 3 ? 0x2C7444 : 0x7C2C3C), aw2 = K(0x342C40); for (int i = -1; i <= 1; i += 2) rod(i * 15.f, -8, i * 15.f, 14, 3.4f, wood); plank(0, 12, 18, 7, wood, 1.5f); if (b >= 3) { plank(0, 12, 8, 6.4f, iron, 1); ring(0, 12, 3.4f, 1.8f, gild); }
        const int n = tmin(a, 4) + 1; for (int i = 0; i < n; i++) { const float x = (i - (n - 1) * 0.5f) * (n > 3 ? 6.f : 8.f); gold(x, 5.f - (i & 1) * 2.f, n > 1 ? 6.2f : 8.f); } if (n == 1) textInk(0, 0.2f, "$", 9.6f, K(0x8C4C10), 0, 2.f);
        for (int i = 0; i < 5; i++) { const Col c = i & 1 ? aw2 : aw; const float x = -15.6f + i * 7.8f; ell(x, -8.4f, 4, 3.6f, c, dark(c, 0.2f), 0, OW); trap(x * 0.94f, -16, 4.3f, 7.6f, 0.86f, light(c, 0.05f), dark(c, 0.1f), 0, OW, x * -0.006f); }
        if (b >= 1) { plank(-15, 13, 5, 6, K(0x9C2424), 1); box(-15, 9.6f, 2.8f, 0.9f, 0.4f, INK, INK); } if (b >= 2) put(S_HEART, 0, 15, 10, b >= 4 ? 8.4f : 6.4f, b >= 4 ? 8.f : 6.f, K(0xF04048), K(0xB02030), OW);
    } break;
    case T_TITAN: {  // a gorilla with a cannon on each arm
        const Col f = K(0x4C5474), m = a >= 3 ? gild : iron, lc = a >= 4 ? rgb(0x80F0FF) : a >= 3 ? rgb(0xFFE880) : a >= 2 ? rgb(0xE070FF) : a >= 1 ? rgb(0xFF4030) : INK; const float L = b >= 1 ? 32.f : 26.f; if (b >= 4) star(0, 5, 34, 9, 2.6f, K(0x9C6C44), K(0x5C3C28), M_FOLD, OW, 0.3f);
        pose(inShop, ang, 0, [&] { for (int i = -1; i <= 1; i += 2) { Push q(at(i * 17.f, kick * 2)); plank(0, -L * 0.5f, 6.4f, L * 0.5f, m, 2); plank(0, -L, 7.6f, 3, light(m, 0.12f), 1); if (a >= 1) glow(0, -L, 16, fade(lc, 0.8f)); card(0, -L - 1.6f, 5.4f, 3.4f, lc); if (a >= 1) ell(0, -L - 1.6f, 3, 1.8f, light(lc, 0.7f), light(lc, 0.5f)); } },
            [&] { card(0, 8, 23, 13, f); for (int i = -1; i <= 1; i += 2) { card(i * 19.f, 11, b >= 3 ? 9.6f : 7.8f, b >= 3 ? 9.6f : 8.f, b >= 3 ? K(0xD03828) : light(f, 0.06f)); if (b >= 3) for (int k = -1; k <= 1; k += 2) spike(i * 19.f + k * 4.f, 20, 2.8f, 4, PI, bone); } card(0, -13, 7.6f, 8, dark(f, 0.1f)); ape(-3, 13.5f, 0x4C5474, 0xB4BCD4, 0.24f); if (b >= 2) { plank(0, -2.6f, 12, 3.6f, INK, 1.5f); box(0, -2.6f, 10, 2, 1, rgb(0xB0FFA8), rgb(0x30D060)); } if (a >= 4) star(0, 13, 8, 5, 2.6f, rgb(0xF0FFFF), lc, M_FOLD, OW); });
    } break;
    case T_HERO: drawHero(g_heroArt >= 0 ? g_heroArt : heroKind(), lv, inShop, ang, kick, time); break;
    case T_HOUND: {  // a kennel, and who lives in it
        const bool fire = b >= 4; const Col w = K(0xA87040), rf = K(fire ? 0x3C2028 : 0xB83428); plank(0, 7, 16, 12, w, 1); tri(0, -14, 22, 11, light(rf, 0.07f), dark(rf, 0.2f), 0, OW); card(0, 7, 12, 12, INK); box(0, 13, 12, 5.6f, 0, INK, INK); const int n = a >= 3 ? 3 : a >= 1 ? 2 : 1; if (a >= 4) glow(0, 6, 34, rgb(0x90B0FF, 0.8f));
        if (n == 3) for (int i = -1; i <= 1; i += 2) hog(i * 11.5f, 7, 0.78f, fire, b >= 3 || a >= 4, b); if (n == 2) for (int i = -1; i <= 1; i += 2) hog(i * 7.5f, 7 - kick * i * 2, 0.86f, fire, b >= 3 || a >= 4, b); else hog(0, 7 - kick * 3, a >= 3 ? 1.05f : 1.2f, fire, b >= 3 || a >= 4, b); if (a >= 2) skull(0, -13, 5); if (fire) for (int i = -1; i <= 1; i += 2) flame(i * 13.f, -17, 9, time + i);
    } break;
    case T_JAR: {  // a ghost in a jar
        const Col g = b >= 3 ? rgb(0xE05038) : rgb(0x40B8A8), gh = b >= 3 ? rgb(0xF0D0C0) : rgb(0xC4ECDC); const float w = a >= 1 ? 16.f : 14.f; glow(0, 2, 38 + kick * 14, fade(g, 0.6f)); plank(0, 4, w, 14, g, 6); box(0, 4, w - 3, 11.4f, 4.5f, dark(g, 0.35f), dark(g, 0.55f)); const int n = a >= 4 ? 3 : a >= 3 ? 2 : 1;
        for (int i = 0; i < n; i++) { const float s = n == 1 ? 1.f : n == 2 ? 0.76f : 0.62f, x = (i - (n - 1) * 0.5f) * (n == 2 ? 13.f : 9.6f); Push q(at(x, 3 + sinf(time * 2 + i * 2) * 1.6f, 0, s)); for (int k = -1; k <= 1; k++) tri(k * 4.2f, 8.f + (k == 0) * 1.6f, 3.4f, 5, gh, dark(gh, 0.3f), 0, 0, PI - k * 0.12f); tri(0, -7, 5.4f, 5, gh, gh); card(0, -1, 7.4f, 7.6f, gh); ell(0, 0.6f, 5.4f, 5, rgb(b >= 3 ? 0x3C1418 : 0x123430), rgb(b >= 3 ? 0x240C10 : 0x0A201E)); scowl(0, 0.4f, 2.6f, 1.9f, 0.9f, rgb(0xF0FFF8)); }  // a shade in a hood. It was a cartoon ghost saying boo
        if (a >= 2) { Push l(at(13, -14, 0.6f)); plank(0, 0, w * 0.8f, 3.4f, wood); } else plank(0, -11.6f, w * 0.86f, 3.6f, wood); ell(-w * 0.62f, -1, 1.8f, 5.6f, fade(bone, 0.7f), fade(bone, 0.4f)); if (b >= 1) plank(0, 13, w + 1, 2.4f, steel, 1); if (b >= 2) { ring(0, 8.6f, 3.4f, 2.2f, steel, 4, 0, OW); plank(0, 13, 5, 4.4f, gild, 1); } if (b >= 4) { zigzag(-9, 0, 8, 2, bone); zigzag(9, 2, 8, 2, bone); }
    } break;
    case T_HOOK: {  // a colobus, black face in a white mane, and one huge hook on a rope
        const Col hc = a >= 4 ? gild : b >= 2 ? K(0xD83C30) : steel; const float L = a >= 1 ? 24.f : 20.f, s = a >= 3 ? 1.5f : 1.2f;
        pose(inShop, ang, 0.72f, [&] { rod(0, -4, 0, -L + 4, 3, K(0xD8B070)); if (kick < 0.45f || inShop) { Push q(at(0, -L, 0, s)); spike(12, 0, 3.6f, 5.4f, PI, hc); ring(6, -5, 6, 4, hc, 1.6f, -PI / 2, OW); rod(0, 8, 0, -4, 4, hc); if (b >= 1) spike(-4.4f, -5, 2.6f, 4.4f, -1.2f, hc); } card(0, -11, 3.8f, 3.8f, K(0x3C3850)); },
            [&] { coat(12, K(0x2C2838)); card(0, -1, 15.5f, 14.5f, bone); ape(0, 10.6f, 0x2C2838, 0x7C7488, 0); if (b >= 3) { trap(0, 14, 9, 5.4f, 0.8f, bone, dark(bone, 0.15f), 0, OW); ell(2, 14, 4, 2.8f, K(0xC82020), K(0xA01818)); } if (a >= 2) plank(0, -8.4f, 9.6f, 2.4f, a >= 4 ? gild : K(0xB87440), 1); if (b >= 4) { Push c(at(-19, 4, -0.2f)); rod(0, 11, 0, 3, 4, wood); plank(1, -5, 6.4f, 8.4f, steel, 0.8f); } });
    } break;
    case T_GATE: {  // two posts, a roof, iron bars
        const Col post = K(a >= 3 ? 0x9490AC : 0xA06C3C), bar = K(a >= 4 ? 0xF08838 : a >= 1 ? 0xC4D0E4 : 0x8C6850), rf = K(0x3C4878); box(0, 5, 13, 13, 0, a >= 4 ? rgb(0xA82010) : rgb(0x18121E), a >= 4 ? rgb(0x5C0C08) : rgb(0x0C0810)); if (a >= 4) glow(0, 6, 30, rgb(0xF05020, 0.6f));
        { Push g(at(0, kick * 7)); const float w = a >= 1 ? 4.2f : 3.2f; for (int i = -1; i <= 1; i++) { rod(i * 7.2f, -8, i * 7.2f, 8, w, bar); spike(i * 7.2f, 13, b >= 1 ? 3.6f : 2.8f, b >= 2 ? 6.f : 4.4f, PI, b >= 3 ? K(0xD83024) : b >= 1 ? bone : bar); } rod(-12, 1, 12, 1, w * 0.8f, bar); }
        for (int i = -1; i <= 1; i += 2) { plank(i * 15.f, 4, 4.6f, 15, post, 1); if (b >= 2) for (int k = 0; k < 2; k++) spike(i * 22.f, 0.f + k * 10, 3, 4, i * PI / 2, bone); if (a >= 3) spike(i * 15.f, -24, 5, 10, 0, post); if (a >= 2) plank(i * 15.f, 5, 5.4f, 2.4f, gild, 0.6f); } trap(0, -14, 23, 7, 0.6f, light(rf, 0.10f), dark(rf, 0.2f), 0, OW); if (b >= 3) skull(0, -13, b >= 4 ? 8.6f : 6.4f);
    } break;
    case T_OMEN: {  // an aye-aye: ears, eyes, and one finger that is much too long
        const Col f = K(0x483850), nail = a >= 4 ? rgb(0xFF6028) : a >= 3 ? rgb(0xA0D838) : bone, sk = K(0xE8CCA0); const float L = a >= 1 ? 36.f : 31.f; const int n = b >= 4 ? 5 : b >= 3 ? 3 : b >= 2 ? 2 : 1;
        pose(inShop, ang, 0.78f, [&] { for (int i = 0; i < n; i++) { Push q(at(0, -kick * 2, (i - (n - 1) * 0.5f) * (n > 3 ? 0.42f : 0.5f))); rod(0, -4, 0, -15, 4.4f, f); if (a >= 3) glow(0, -L, 16, fade(nail, 0.8f)); rod(0, -16, 0, -L + 5, 3.8f, sk); spike(0, -L, 3, 5.4f, 0, nail); if (a >= 2) plank(0, -22, 3, 1.6f, K(0xD83028), 0.5f); card(0, -16, 4.4f, 4.4f, sk); } },
            [&] { coat(12, f); for (int i = -1; i <= 1; i += 2) { tri(i * 14.f, -10, 7.4f, 13, light(f, 0.07f), dark(f, 0.2f), 0, OW, i * 0.72f); tri(i * 13.4f, -8.6f, 4.2f, 8.6f, K(0x7C4448), K(0x4C2834), 0, 0, i * 0.72f); } card(0, -1, 11.6f, 11.4f, f); tri(0, 6.4f, 4.6f, 5, K(0x9C8878), K(0x74645C), 0, 0, PI); ell(0, 9.4f, 1.5f, 1.2f, INK, INK); for (int i = -1; i <= 1; i += 2) { ell(i * 4.8f, -1, 4.8f, 3.2f, INK, INK, 0, 0, i * -0.38f); ell(i * 4.8f, -0.8f, 3.6f, 1.5f, rgb(0xFFD850), rgb(0xE8A028), 0, 0, i * -0.38f); }  // torn ears and a thin snout: round ones made it a teddy bear
 if (b >= 1) { ell(0, -8, 4, 3, INK, INK); ell(0, -8, 3.1f, 2, rgb(0xFF7048), rgb(0xD83020)); ell(0, -8, 0.8f, 1.8f, INK, INK); } });
    } break;
    case T_BELL: {  // a bell in a frame
        const float sw = sinf(time * 7) * kick * 0.45f + sinf(time * 1.1f) * 0.03f, S = a >= 3 ? 1.22f : 1.06f; if (b >= 1) { const float f = fmodf(time * 0.45f, 1.f); ring(0, 2, 18 + f * 18, 2.4f, K(0xD8E8FF, 0.6f * (1 - f))); } for (int i = -1; i <= 1; i += 2) rod(i * 17.f, 17, i * 14.f, -17, 5, wood);
        { Push s(at(0, -15, sw, S)); if (a >= 4) glow(0, 14, 34, rgb(0xF06020, 0.8f)); const Col m = K(a >= 4 ? 0x4C3440 : 0xE8AC38); { Push c(at(0, 0, sw * -1.7f)); card(0, a >= 1 ? 25.f : 23.f, a >= 1 ? 7.f : 4.f, a >= 1 ? 7.f : 4.f, iron); } card(0, 8, 8, 7.4f, m); trap(0, 13.5f, 11.5f, 7.4f, 0.66f, m, dark(m, 0.2f), 0, OW); box(0, 7.4f, 7, 3.6f, 0, light(m, 0.05f), m); plank(0, 20.5f, 13, 2.4f, light(m, 0.08f), 1.2f); if (a >= 2) zigzag(3, 13, 6, 1.8f, a >= 4 ? rgb(0xFF9030) : rgb(0x5C3008)); if (a >= 4) skull(-3, 12, 5.6f); }
        plank(0, -18, 20, 3.4f, wood, 1); if (b >= 2) for (int i = -1; i <= 1; i += 2) card(i * 14.f, -18, 4, 4, steel); if (b >= 3) for (int i = -1; i <= 1; i += 2) trap(i * 17.f, -8, 4.4f, 8, 0.85f, bone, dark(bone, 0.2f), 0, OW); if (b >= 4) for (int i = -1; i <= 1; i++) flame(i * 12.f, -25, 6, time + i);
    } break;
    case T_MAW: {  // a mouth with teeth. orb: how full it is
        const float full = tclamp(orb, 0.f, 1.f), chew = full > 0.95f ? 0.10f + 0.10f * sinf(time * 9) : 0, op = tmax(0.16f, 1 - full * 0.8f - kick * 0.3f + chew); const Col g = K(0x5C9440); if (a >= 4) { const float f = fmodf(time * 0.6f, 1.f); ring(0, 4, 36 - f * 16, 2.6f, K(0xA0F0DC, 0.8f * f)); }
        if (b >= 3) for (int i = -1; i <= 1; i += 2) curl(i * 15.f, -20, 9, 6, bone, 0.95f, i * 2.36f, -i, OW); if (a >= 2) for (int i = -1; i <= (a >= 3 ? 1 : -1); i += 2) { card(i * 17.f, 14, 8, 6.4f, g); ell(i * 17.f, 14, 5, 3.6f, rgb(0x5C1018), rgb(0x3C0810)); }
        for (int i = -1; i <= 1; i += 2) { card(i * 8.f, -13, 6.4f, 6.4f, g); ell(i * 8.f, -13, 5, 3.4f, INK, INK, 0, 0, i * -0.38f); ell(i * 8.f, -12.8f, 3.8f, 1.5f, b >= 4 ? rgb(0xFF6038) : rgb(0xFFE060), b >= 4 ? rgb(0xE02010) : rgb(0xE8A820), 0, 0, i * -0.38f); } const float w = a >= 1 ? 20.f : 18.f; card(0, 3, w, 15, g); ell(0, 4, w - 3.6f, 11 * op + 0.8f, INK, INK); ell(0, 5, w - 6, 8.6f * op, rgb(0xA82830), rgb(0x5C1018));
        const int n = b >= 2 ? 6 : b >= 1 ? 5 : 4; const float tw = (w - 5) / n, th = (b >= 3 ? 7.4f : 5.8f) * (0.4f + 0.6f * op); for (int s = -1; s <= 1; s += 2) for (int i = 0; i < n; i++) { const float x = (i - (n - 1) * 0.5f) * tw * 2, e = sqrtf(tmax(0.f, 1 - x * x / (w * w))); tri(x, 4 + s * (11 * op * e - th * 0.55f), tw * 0.9f, th * (0.5f + e * 0.5f), b >= 4 ? rgb(0xF89070) : bone, bone, 0, 1, s > 0 ? 0 : PI); }
    } break;
    }
}
// ---------------------------------------------------------------- everything on top of a tower
// A legend stands in front of one golden sun.
static void legendBack(float r, float time) { glow(0, 0, r * 3.0f, rgb(0xE8B040, 0.75f)); star(0, 3, r + 15, 12, 2.4f, rgb(0xE8B848), rgb(0xD89028), M_FOLD, OW, time * 0.3f); }
// The third path is one sign at the tower's foot. It grows with every upgrade, glows from the third on, and the fourth puts one on each side.
static void thirdSign(int type, float time) {
    const Col bone = rgb(0xF4E8CC), steel = K(0xC4D0E4);
    switch (type) {
    case T_DART: drop(0, 0, 6.5f, rgb(0x70D030)); break;
    case T_TACK: case T_HOOK: { Push h(at(-2, 0, 0, 1.0f)); hookAt(0xC4D0E4, false); } break;
    case T_RANG: skull(0, 0, 7); break;
    case T_CANNON: card(0, 2, 6.6f, 6.6f, K(0x34303C)); flame(0, -7, 5.4f, time); break;
    case T_SNOW: spike(0, -1, 4, 9.5f, 0, K(0x90DCFF)); break;
    case T_SAP: drop(0, 0, 6.5f, rgb(0xFFC030)); ell(0, 1.6f, 1.8f, 2.6f, INK, INK); break;  // something has been in the amber a long time
    case T_SNIPER: for (int i = -1; i <= 1; i += 2) { plank(i * 3.4f, 2, 2.4f, 5, K(0xF0B838), 0.6f); spike(i * 3.4f, -6, 2.4f, 3.4f, 0, K(0xD87838)); } break;
    case T_BOAT: tentacle(0, 6, -PI / 2, 19, time, K(0x40A090)); break;
    case T_PLANE: plank(0, 2, 4, 6, K(0x5C6478), 1); rod(0, -4, 0, -10, 3, steel); break;
    case T_MAGE: glow(0, 0, 15, rgb(0xC890FF)); ell(0, 0, 7, 7, rgb(0xC890FF), rgb(0x9050D8), 0, OW); ell(0, 0, 4.8f, 4.8f, INK, INK); break;
    case T_MILL: case T_FRUIT: boneHand(0, 2, 1.8f, 0); if (type == T_FRUIT) gold(0, -6, 4.4f); break;
    case T_DRUMS: case T_BELL: rod(-4, 8, -4, -10, 2.6f, K(0x8C5428)); tri(2, -5, 5, 6.4f, K(type == T_BELL ? 0x7C40A0 : 0xD82828), K(type == T_BELL ? 0x5C2C7C : 0x9C1818), 0, OW, PI / 2); break;
    case T_TITAN: for (int i = -1; i <= 1; i++) line(i * 4.5f + 2, -7, i * 4.5f - 2, 7, 3, rgb(0xFF4028), 0, OW); break;
    case T_HOUND: trap(0, 0, 6.4f, 7.4f, 0.35f, bone, dark(bone, 0.25f), 0, OW, 0.5f); break;
    case T_JAR: drop(0, 0, 6.5f, rgb(0x80B8FF)); break;
    case T_GATE: lantern(0, 0, 6.4f, rgb(0x80C0F8), time, false); break;
    case T_OMEN: { const Col k = rgb(0x2C2636); for (int i = -1; i <= 1; i += 2) spike(i * 4.4f, -7, 2.8f, 4.4f, i * 0.2f, k); card(0, 0, 7.4f, 6.6f, k); scowl(0, -0.4f, 3.2f, 2.2f, 1.2f, rgb(0xD8FF50)); } break;  // the black cat
    case T_MAW: tentacle(0, -5, PI / 2, 18, time, K(0xE05850)); break;
    }
}
static void drawThird(int type, int c, float time) {
    if (c <= 0) return; Vivid vv(0.72f); static const int gc[T_COUNT] = {0x80F040, 0xC0D0FF, 0xFF5030, 0xFF8030, 0x90E0FF, 0xFFC040, 0xFFC040, 0x50E0C8, 0xFF8040, 0xC080FF, 0xE09050, 0xFF3030, 0xFFD040, 0xFF3018, 0, 0xFFD090, 0x80B8FF, 0xC0D0FF, 0x80C0FF, 0xC0FF40, 0xB060E0, 0xFF6050}; const float r = TD[type].r, s = c == 1 ? 0.66f : c == 2 ? 1.f : c == 3 ? 1.08f : 1.16f;
    for (int i = -1; i <= (c >= 4 ? 1 : -1); i += 2) { Push p(at(i * (r + 3), r * 0.72f, 0, s)); if (c >= 3) glow(0, 0, 19, K(gc[type], 0.85f)); thirdSign(type, time + i); }
}
// A finished path number five: one wreath behind the tower. Gold for the first path, steel for the second, witch fire for the third.
static void drawFifth(int p, float r, float time) {
    if (p < 0) return; Vivid vv(0.72f); static const int gc[] = {0xFFB030, 0xE0ECFF, 0x70FF90}; glow(0, 0, r * 2.4f, K(gc[p], 0.55f));
    static const int a[] = {0xFFD850, 0xE0ECFF, 0x70E070}, b[] = {0xE08020, 0x90A0C0, 0x1C7840}; static const float n[] = {9, 16, 6}; star(0, 3, r + (p == 2 ? 18 : 14), n[p], p == 1 ? 4.f : p ? 2.4f : 2.6f, K(a[p]), K(b[p]), M_FOLD, OW, p ? time * 0.5f : 0);
}
// A horror: a hole full of fangs with the tower standing in it, four long arms reaching out, and a pair of horns.
static const int HCOL[T_COUNT] = {0xFF3018, 0xFF6010, 0xB8C8FF, 0xFF8020, 0xA0E8FF, 0xB8E020, 0xFFE060, 0x40E0C0, 0xFF4030, 0xC060FF, 0xE09040, 0xFF2040, 0xFFC020, 0xFF3010, 0, 0xFF7030, 0x60FFD8, 0xE8E0FF, 0xFF5020, 0xA8E040, 0xF0C070, 0x40D8A0};
static void horrorBack(int type, float r, float time) {
    Vivid vv(0.8f); const Col g = K(HCOL[type]), arm_ = rgb(0x4C1C34); glow(0, 0, r * 4.2f, fade(g, 0.55f + 0.12f * sinf(time * 2.3f)));
    for (int i = 0; i < 4; i++) { const float an = PI / 4 + i * TAU / 4 + sinf(time * 1.3f + i * 2.1f) * 0.12f, R1 = r * 1.9f, R2 = r * 2.5f + sinf(time * 2.3f + i * 1.7f) * 3, bend = (i & 1 ? 1 : -1) * 0.3f, ex = cosf(an + bend) * R1, ey = 4 + sinf(an + bend) * R1, hx = cosf(an) * R2, hy = 4 + sinf(an) * R2; rod(cosf(an) * r, 4 + sinf(an) * r, ex, ey, 7, arm_); rod(ex, ey, hx, hy, 5.4f, light(arm_, 0.08f)); boneHand(hx, hy, 1.9f, atan2f(hy - ey, hx - ex) + PI / 2); }
    ell(0, 5, r * 1.75f, r * 1.52f, light(g, 0.15f), dark(g, 0.35f), 0, 2); ell(0, 5, r * 1.52f, r * 1.30f, rgb(0x200A16), rgb(0x100608)); for (int i = 0; i < 12; i++) { const float an = i * TAU / 12 + 0.13f, L = r * 0.32f; spike(cosf(an) * (r * 1.60f - L * 0.6f), 5 + sinf(an) * (r * 1.38f - L * 0.6f), r * 0.20f, L, an - PI / 2, rgb(0xF8ECD0)); }
}
static void horrorFront(float r) { for (int i = -1; i <= 1; i += 2) curl(i * r * 1.15f, -r * 1.55f, r * 0.72f, r * 0.42f, rgb(0xF4E4C0), 0.95f, i * 2.36f, -i, OW); }
static void drawPlane(int a, int b, float ang, float time);
// The whole tower with everything it has. Shop, sidebar, handbook and map all come through here.
static void drawFull(int type, const int* up, float ang, float kick, float time, int lv, float orb, bool inShop, bool legend, bool horror) {
    const float r = TD[type].r; Push size(at(0, 0, 0, inShop ? 1.f : 1.1f)); if (horror) horrorBack(type, r, time); else { if (legend) legendBack(r, time); if (type != T_HERO) for (int p = 2; p >= 0; p--) if (up[p] >= 5) { drawFifth(p, r, time); if (p < 2) break; } }
    { Push big(at(0, 0, 0, horror ? 1.22f : 1)); g_noDisc = horror; drawTower(type, up[0], up[1], ang, kick, time, lv, orb, inShop); g_noDisc = false; if (!horror) drawThird(type, up[2], time); }  // a horror has arms and horns already: with the signs on top nobody could tell what it was made of
    if (horror) horrorFront(r);
}
static void drawPlane(int a, int b, float ang, float time) {  // the flying part, drawn above the balloons: a vulture from above. Two wings, a tail, a bald head
    Vivid vv(0.72f); Push p(at(0, 0, ang + PI / 2)); const Col c = K(b >= 3 ? 0xD03828 : a >= 3 ? 0x3470C8 : 0xD8942C), tip = a >= 4 ? K(0xFFDC60) : a >= 1 ? rgb(0xF4E8CC) : dark(c, 0.25f), bone = rgb(0xF4E8CC); const float fl = sinf(time * 5) * 0.10f;
    for (int i = -1; i <= 1; i += 2) { Push w(at(i * 3.f, 0, i * fl)); for (int k = 0; k < 3; k++) spike(i * (13.f + k * 5.f), 6.f - k * 1.5f, 4.2f, 8, PI - i * (0.15f + k * 0.28f), tip); tri(i * 13.f, -1, 8, 14, light(c, 0.06f), dark(c, 0.15f), 0, OW, i * PI / 2); if (b >= 3) for (int k = 0; k < (b >= 4 ? 2 : 1); k++) { const float x = i * (9.f + k * 8); plank(x, -6, 2.8f, 7, bone, 2); spike(x, -14, 2.8f, 4, 0, K(0xE03828)); } }
    spike(0, 16, 6, 7, PI, dark(c, 0.12f)); card(0, 2, 6, 12, c); if (b >= 1 && b < 3) for (int i = -1; i <= 1; i += 2) card(i * 7.f, 8, b >= 2 ? 5.f : 3.8f, b >= 2 ? 5.f : 3.8f, K(0x34303C)); card(0, -7, 5.6f, 4, bone); card(0, -11, 4.8f, 5, K(0xE07860)); spike(0, -17, 2.8f, 4.4f, 0, K(0xF0B838)); scowl(0, -11.4f, 2.4f, 1.5f, 0.9f, a >= 2 ? rgb(0x80FF80) : INK);
}

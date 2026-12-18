// art.h - every sprite. Captain Murica comes from goochie's picture (assets/captain.png, baked into src/captain_img.inc),
// keyed off its green, scaled down and cut at the waist so a handful of keyframes can be made from it:
// shooting (recoil + muzzle kick), reloading (barrel flipped down) and dying (falling over backwards).
// Everything else is clipart drawn from filled shapes with black outlines.
#pragma once
#include "canvas.h"
#include "roster.h"

static const u32 CAPTAIN_RAW[] = {
#include "captain_img.inc"
};

enum CapFrame { CF_IDLE, CF_SHOOT0, CF_SHOOT1, CF_RELOAD0, CF_RELOAD1, CF_DIE0, CF_DIE1, CF_DIE2, CF_DIE3, CF_COUNT };
struct Captain {
    Img base;                  // the standing sprite
    Img full;                  // the picture at its own size (title screen)
    Img fr[CF_COUNT];          // keyframes, all the same size; the standing sprite's top-left sits at (ox, oy) in each
    float mx[CF_COUNT], my[CF_COUNT];   // muzzle, in standing-sprite coordinates
    int ox, oy, w, h;          // w/h: standing sprite size
    float waistX, waistY;
    int hitX0, hitX1;          // body columns (for the hitbox)
};
static Captain g_cap;
static const float CAPT_SCALE = 0.6f;

static void buildCaptain() {
    Img src; int sw = (int)CAPTAIN_RAW[0], sh = (int)CAPTAIN_RAW[1];
    if (sw <= 0 || sh <= 0 || sw > 4096 || sh > 4096) { sw = 8; sh = 8; }
    src.make(sw, sh); for (int i = 0; i < sw * sh; i++) src.p[i] = CAPTAIN_RAW[2 + i] | 0xff000000u;
    u32 bg = src.p[0];
    for (auto& c : src.p) {
        int dr = cR(c) - cR(bg), dg = cG(c) - cG(bg), db = cB(c) - cB(bg);
        bool green = cG(c) > 90 && cG(c) > cR(c) + 50 && cG(c) > cB(c) + 50;
        if (dr * dr + dg * dg + db * db < 50 * 50 || green) c = 0;
    }
    int x0 = sw, y0 = sh, x1 = -1, y1 = -1; for (int y = 0; y < sh; y++) for (int x = 0; x < sw; x++) if (src.p[(size_t)y * sw + x]) { x0 = tmin(x0, x); y0 = tmin(y0, y); x1 = tmax(x1, x); y1 = tmax(y1, y); }
    if (x1 < 0) { x0 = y0 = 0; x1 = sw - 1; y1 = sh - 1; }
    int cw = x1 - x0 + 1, chh = y1 - y0 + 1;
    g_cap.full.make(cw, chh); for (int y = 0; y < chh; y++) for (int x = 0; x < cw; x++) g_cap.full.p[(size_t)y * cw + x] = src.at(x0 + x, y0 + y);
    // the picture is 2x pixel art (every art pixel is an exact 2x2 block), so the real sprite is one sample per block:
    // no averaging, no new colours, every pixel is one of goochie's pixels
    int gx = x0 & ~1, gy = y0 & ~1; int W = (x1 - gx) / 2 + 1, H = (y1 - gy) / 2 + 1; Img& b = g_cap.base; b.make(W, H);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) b.p[(size_t)y * W + x] = src.at(gx + x * 2, gy + y * 2);
    g_cap.w = W; g_cap.h = H;
    // muzzle: rightmost pixel in the top half
    int mxx = 0, myy = H / 3; for (int y = 0; y < H * 6 / 10; y++) for (int x = W - 1; x >= 0; x--) if (b.p[(size_t)y * W + x]) { if (x > mxx) { mxx = x; myy = y; } break; }
    // body columns: where the boots are (bottom rows)
    int bx0 = W, bx1 = 0; for (int y = H - 8; y < H; y++) for (int x = 0; x < W; x++) if (b.p[(size_t)y * W + x]) { bx0 = tmin(bx0, x); bx1 = tmax(bx1, x); }
    if (bx1 <= bx0) { bx0 = W / 4; bx1 = W / 2; }
    g_cap.hitX0 = bx0 + 2; g_cap.hitX1 = bx1 - 2;
    int wy = (int)(H * 0.58f); g_cap.waistX = (bx0 + bx1) * 0.5f; g_cap.waistY = (float)wy;
    // the barrel: walk left from the muzzle while the opaque column stays thin; where it thickens, the front hand starts
    int cut = mxx; for (int x = mxx; x > W / 2; x--) { int n = 0; for (int y = 0; y < wy; y++) if (b.p[(size_t)y * W + x]) n++; if (n > 6) break; cut = x; }
    int piy = myy; { int s = 0, n = 0; for (int y = 0; y < wy; y++) if (b.p[(size_t)y * W + cut]) { s += y; n++; } if (n) piy = s / n; }
    Img barrel, body; barrel.make(W, H); body = b;
    for (int y = 0; y < wy; y++) for (int x = cut; x < W; x++) { size_t i = (size_t)y * W + x; barrel.p[i] = b.p[i]; body.p[i] = 0; }
    // every keyframe is whole-pixel moves of those parts, plus nearest-pixel turns of the thin barrel (no blending, no new colours)
    int S = (int)(tmax(W, H) * 2.2f); g_cap.ox = S / 2 - W / 2; g_cap.oy = S / 2 - H / 2 - 10; int OX = g_cap.ox, OY = g_cap.oy;
    auto rows = [&](Img& f, const Img& s, int r0, int r1, int dx, int dy) { for (int y = tmax(0, r0); y < tmin(H, r1); y++) for (int x = 0; x < W; x++) { u32 v = s.p[(size_t)y * W + x]; if (v) f.pset(OX + x + dx, OY + y + dy, v); } };
    auto muzzle = [&](int id, int dx, int dy, float ang) { float c = cosf(ang), s = sinf(ang), rx = (float)(mxx - cut), ry = (float)(myy - piy); g_cap.mx[id] = cut + dx + c * rx - s * ry; g_cap.my[id] = piy + dy + s * rx + c * ry; };
    // standing poses: legs stay put, the upper body slides by whole pixels, the barrel turns about the front hand
    auto stand = [&](int id, int ux, int uy, float ang) {
        Img& f = g_cap.fr[id]; f.make(S, S);
        rows(f, body, wy, H, 0, 0); rows(f, body, 0, wy, ux, uy);
        stampRot(f, barrel, 0, wy, (float)cut + .5f, (float)piy + .5f, OX + cut + ux + .5f, OY + piy + uy + .5f, ang);
        muzzle(id, ux, uy, ang);
    };
    stand(CF_IDLE, 0, 0, 0);
    stand(CF_SHOOT0, -2, 0, -0.09f);    // the kick: shoved back two pixels, barrel jumps
    stand(CF_SHOOT1, -1, 0, 0);         // settling
    stand(CF_RELOAD0, 0, 1, 0.55f);     // barrel tips down to load
    stand(CF_RELOAD1, -1, 2, 1.05f);    // pointing at the ground, shoulders dipped
    // dying: hit (knocked back), knees go, then flat on his back (an exact quarter turn, head behind him, rifle to the sky)
    stand(CF_DIE0, -3, -1, -0.35f);
    { Img& f = g_cap.fr[CF_DIE1]; f.make(S, S); rows(f, body, wy + 8, H, 0, 0); rows(f, body, 0, wy, -4, 8);
      stampRot(f, barrel, 0, wy, (float)cut + .5f, (float)piy + .5f, OX + cut - 4 + .5f, OY + piy + 8 + .5f, -0.8f); muzzle(CF_DIE1, -4, 8, -0.8f); }
    auto lying = [&](int id, int lift) {   // (x, y) -> (y, W-1-x): top goes left, front goes up
        Img& f = g_cap.fr[id]; f.make(S, S); int lx = OX, ly = OY + H - W - lift;
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { u32 v = b.p[(size_t)y * W + x]; if (v) f.pset(lx + y, ly + (W - 1 - x), v); }
        g_cap.mx[id] = (float)(lx - OX + myy); g_cap.my[id] = (float)(ly - OY + W - 1 - mxx);
    };
    lying(CF_DIE2, 5); lying(CF_DIE3, 0);
    LOG("captain %dx%d native (src %dx%d is 2x art), muzzle %d,%d, barrel from x %d (y %d), boots %d..%d", W, H, sw, sh, mxx, myy, cut, piy, bx0, bx1);
}

// ---------------------------------------------------------------- clipart
static const u32 C_SKIN = 0xffffee99u, C_RED = 0xffaa0000u, C_BLUE = 0xff0000bbu, C_GOLD = 0xffffbb22u, C_BROWN = 0xffaa5500u;
struct Anim { Img f[4]; int n; };
enum SprId { SP_BALLOON_R, SP_BALLOON_W, SP_BALLOON_B, SP_BALLOON_G, SP_VULTURE, SP_BEE, SP_REDCOAT, SP_UFO, SP_TAXMAN, SP_DRONE, SP_BLIMP, SP_MOTHER, SP_KING, SP_EAGLE,
    SP_COIN, SP_BILL, SP_BAG, SP_FEATHER, SP_AMMO, SP_BADGE, SP_FORM, SP_ROCKET, SP_SHELL, SP_STAR,
    SP_TRASH, SP_CAMPOLE, SP_TLIGHT, SP_BURGER, SP_CLOWN, SP_SCOOTER, SP_FRENCH, SP_BEETLE,
    SP_HOTDOG, SP_COUCH, SP_JELLO, SP_SQUARE, SP_MIL, SP_CHICKEN,
    SP_HAT, SP_LONGHORN, SP_FRIED, SP_TEA, SP_SODA, SP_COP, SP_STOCK, SP_BULL, SP_BEAR, SP_DONKEY, SP_ELEPHANT, SP_CONST,
    SP_WASH, SP_LINCOLN, SP_TEDDY, SP_DOLLAR, SP_ROCKETSHIP, SP_LANDER, SP_ASTRO, SP_SNOWMAN, SP_GINGER, SP_SLEIGH, SP_XTREE, SP_TURKEY, SP_PIE,
    SP_CRACKER, SP_BOTTLE, SP_BELL, SP_SAM,
    SP_GOLD, SP_SILVER, SP_FLAG, SP_BASEBALL, SP_PITCHER, SP_FOOTBALL, SP_LINEBACKER, SP_HOLLY, SP_APIE, SP_PICKUP,
    SP_B2, SP_F22, SP_F35, SP_CHINOOK, SP_SR71, SP_CART, SP_CHICKSAND,
    SP_GRILL, SP_R66, SP_SMORE, SP_PBJ, SP_RANCH, SP_DOGCART, SP_PYRAMID, SP_BASS,
#define X(ID, ...) SP_##ID,
    ROSTER(X)
#undef X
    SP_COUNT };
static Anim g_spr[SP_COUNT];

static void drawBalloon(Img& m, u32 col, int fr) {
    m.make(26, 46); m.oEllipse(13, 14, 10, 13, col); m.ellipse(9, 9, 2.5f, 4, mixc(col, WHITE, 0.7f));
    float k[] = { 10, 27, 16, 27, 13, 31 }; m.oPoly(k, 3, col);
    for (int y = 31; y < 46; y++) m.pset(13 + (int)roundf(sinf(y * 0.5f + fr * 2.0f) * 1.6f), y, 0xff303030u);
}
static void drawVulture(Img& m, int fr) {
    m.make(66, 46); u32 body = 0xff3c2a20u, wing = 0xff2c1e18u;
    float tail[] = { 46, 20, 63, 15, 64, 30, 46, 28 }; m.oPoly(tail, 4, wing);
    if (fr == 0) { float w[] = { 26, 22, 30, 4, 44, 0, 52, 4, 46, 20 }; m.oPoly(w, 5, wing); for (int i = 0; i < 3; i++) m.line(34 + i * 5, 5, 36 + i * 4, 18, 0xff5a4436u); }
    m.oEllipse(34, 25, 17, 9, body);
    if (fr == 1) { float w[] = { 26, 27, 30, 44, 44, 45, 52, 41, 46, 28 }; m.oPoly(w, 5, wing); for (int i = 0; i < 3; i++) m.line(34 + i * 5, 42, 36 + i * 4, 30, 0xff5a4436u); }
    m.oEllipse(20, 21, 6, 6, 0xffe8e0d0u);
    m.oEllipse(12, 16, 7, 5.5f, 0xffd88070u);
    float bk[] = { 6, 14, 0, 17, 2, 21, 7, 19 }; m.oPoly(bk, 4, 0xffe8c040u);
    m.rect(10, 13, 3, 3, WHITE); m.pset(10, 14, BLACK); m.pset(11, 14, BLACK);
    m.line(9, 11, 14, 13, BLACK);   // angry brow
    m.line(30, 33, 28, 38, 0xffe8c040u); m.line(36, 33, 35, 38, 0xffe8c040u);
}
static void drawBee(Img& m, int fr) {
    m.make(24, 18); u32 wg = 0xffe0f0ffu;
    if (fr == 0) m.oEllipse(11, 4, 4, 3, wg); else m.oEllipse(13, 5, 5, 2, wg);
    m.oEllipse(12, 11, 8, 5, 0xfff0d020u);
    for (int y = 6; y <= 16; y++) for (int x = 9; x <= 16; x++) if ((x == 10 || x == 11 || x == 14 || x == 15) && (m.at(x, y) == 0xfff0d020u)) m.pset(x, y, BLACK);
    m.oEllipse(4, 10, 3.5f, 3.5f, 0xff202020u); m.pset(3, 9, WHITE);
    float st[] = { 19, 10, 23, 11, 19, 12 }; m.oPoly(st, 3, 0xff202020u);
}
static void drawRedcoat(Img& m, int fr) {
    m.make(66, 100);
    // envelope with stripes
    float cx = 33, cy = 30, rx = 27, ry = 28;
    m.ellipse(cx, cy, rx + 1, ry + 1, BLACK);
    float neck[] = { 13, 46, 53, 46, 42, 64, 24, 64 }; m.poly(neck, 4, BLACK);
    float neck2[] = { 15, 46, 51, 46, 41, 63, 25, 63 };
    m.ellipse(cx, cy, rx, ry, C_RED); m.poly(neck2, 4, C_RED);
    for (int y = 0; y < 66; y++) for (int x = 0; x < 66; x++) if (m.at(x, y) == C_RED) { float u = (x - cx) / (rx * (0.35f + 0.65f * sqrtf(clampf(1 - ((y - cy) / 40.0f) * ((y - cy) / 40.0f), 0.05f, 1)))); int band = (int)floorf(u * 3.0f + 10); if (band & 1) m.pset(x, y, 0xfff8f0e0u); }
    m.ellipseA(22, 16, 4, 7, WHITE, 0.4f);
    m.line(25, 64, 23, 78, BLACK); m.line(41, 64, 43, 78, BLACK);
    if (fr == 1) { float fl[] = { 30, 64, 33, 56, 36, 64 }; m.poly(fl, 3, 0xffffa020u); }
    // the redcoat
    m.oEllipse(33, 71, 5, 5, C_SKIN); m.pset(31, 70, BLACK); m.rect(29, 73, 4, 1, 0xff802020u);
    float hat[] = { 25, 68, 33, 61, 41, 68 }; m.oPoly(hat, 3, 0xff202020u); m.line(26, 67, 40, 67, 0xffd0b060u);
    m.oRect(25, 76, 16, 6, C_RED); m.line(25, 76, 40, 81, WHITE); m.line(40, 76, 25, 81, WHITE);
    m.line(30, 78, 4, 73, BLACK, 3); m.line(30, 78, 4, 73, 0xff8a5a30u, 1.5f); m.line(14, 75, 4, 73, 0xff909090u, 1.5f);
    m.oRect(20, 80, 26, 15, 0xffb07a40u); for (int y = 83; y < 95; y += 4) m.line(20, y, 45, y, 0xff80522au); for (int x = 24; x < 46; x += 6) m.line(x, 80, x, 94, 0xff80522au);
}
static void drawUfoAt(Img& m, float cx, float cy, float s, int fr, bool big) {
    m.ellipse(cx, cy - 7 * s, 12 * s + 1, 10 * s + 1, BLACK); m.ellipse(cx, cy - 7 * s, 12 * s, 10 * s, 0xff90e8f0u);
    m.oEllipse(cx, cy - 7 * s, 5 * s, 5 * s, 0xff60c040u); m.ellipse(cx - 2 * s, cy - 8 * s, 1.4f * s, 2 * s, BLACK); m.ellipse(cx + 2 * s, cy - 8 * s, 1.4f * s, 2 * s, BLACK);
    m.ellipseA(cx - 4 * s, cy - 12 * s, 2 * s, 2.5f * s, WHITE, 0.75f);
    m.oEllipse(cx, cy + 2 * s, 28 * s, 8 * s, 0xffb4b4c4u); m.ellipse(cx, cy, 24 * s, 3 * s, 0xffd8d8e4u);
    m.oEllipse(cx, cy + 6 * s, 18 * s, 4 * s, 0xff70707cu);
    int nL = big ? 9 : 5; for (int i = 0; i < nL; i++) { float a = (i + .5f) / nL; float x = cx - 24 * s + 48 * s * a; m.oEllipse(x, cy + 3 * s, 1.6f * s, 1.6f * s, ((i + fr) & 1) ? 0xffffe040u : 0xffff4040u); }
}
static void drawTaxman(Img& m, int fr) {
    m.make(46, 66);
    float fl[] = { 27, 40, 37, 40, 32, 52.0f + fr * 8 }; m.poly(fl, 3, 0xffff8020u); float fl2[] = { 29, 40, 35, 40, 32, 47.0f + fr * 5 }; m.poly(fl2, 3, 0xffffe060u);
    m.oRect(26, 18, 12, 22, 0xff9098a0u); m.rect(28, 20, 3, 18, 0xffc0c8d0u);
    m.oRect(15, 42, 6, 13, 0xff202028u); m.oRect(23, 42, 6, 13, 0xff202028u); m.oRect(11, 55, 10, 4, BLACK); m.oRect(21, 55, 10, 4, BLACK);
    float torso[] = { 12, 21, 31, 21, 31, 43, 13, 43 }; m.oPoly(torso, 4, 0xff26262eu);
    float shirt[] = { 18, 21, 25, 21, 21.5f, 31 }; m.poly(shirt, 3, WHITE); m.line(21, 22, 21, 31, C_RED, 2);
    m.oEllipse(21, 12, 7, 8, C_SKIN); m.rect(15, 11, 13, 2, BLACK); m.oRect(15, 10, 4, 3, 0xffc0e0ffu); m.oRect(21, 10, 4, 3, 0xffc0e0ffu);
    float vis[] = { 12, 7, 26, 4, 30, 7, 13, 9 }; m.oPoly(vis, 4, 0xff20a040u);
    m.line(17, 16, 22, 17, 0xff802020u);
    m.line(14, 26, 7, 34, BLACK, 3); m.line(14, 26, 7, 34, 0xff26262eu, 1.5f);
    m.oRect(1, 34, 14, 10, 0xff8a5020u); m.frame(5, 31, 6, 4, BLACK); m.line(1, 38, 14, 38, 0xff5a3010u);
}
static void drawDrone(Img& m, int fr) {
    m.make(42, 26);
    m.line(14, 10, 6, 6, BLACK, 2); m.line(28, 10, 36, 6, BLACK, 2);
    float rw = fr ? 8.0f : 5.0f; m.ellipseA(6, 5, rw, 1.8f, 0xffc8c8d0u, 0.8f); m.ellipseA(36, 5, rw, 1.8f, 0xffc8c8d0u, 0.8f); m.rect(5, 4, 3, 3, BLACK); m.rect(35, 4, 3, 3, BLACK);
    m.oRect(10, 9, 22, 9, 0xff505860u); m.rect(12, 10, 18, 2, 0xff7a8490u);
    m.oEllipse(13, 13.5f, 3, 3, fr ? 0xffff2020u : 0xffa00000u); m.pset(12, 12, WHITE);
    m.line(14, 19, 12, 24, BLACK); m.line(28, 19, 30, 24, BLACK);
}
static void drawBlimp(Img& m, int fr) {
    m.make(156, 70);
    float fin1[] = { 120, 18, 150, 2, 154, 4, 140, 24 }; m.oPoly(fin1, 4, 0xff5a6448u);
    float fin2[] = { 120, 34, 150, 52, 154, 50, 140, 30 }; m.oPoly(fin2, 4, 0xff5a6448u);
    m.oEllipse(76, 27, 70, 24, 0xff7c8a62u); m.ellipse(70, 18, 52, 8, 0xff98a67cu);
    for (int x = 20; x < 136; x += 18) for (int y = 5; y < 50; y++) if (m.at(x, y) == 0xff7c8a62u) m.pset(x, y, 0xff6a7652u);
    if (g_pf.ok) { text(m, 50, 22, "TAX", C_RED, 2, true); }
    m.oRect(56, 51, 34, 11, 0xff404040u); for (int i = 0; i < 4; i++) m.rect(59 + i * 8, 54, 5, 4, 0xffffe080u);
    m.line(62, 50, 60, 46, BLACK); m.line(84, 50, 86, 46, BLACK);
    m.oRect(146, 24, 4, 6, 0xff505050u); if (fr) m.rect(150, 16, 3, 22, 0xffa0a0a0u); else m.rect(150, 25, 3, 4, 0xffa0a0a0u);
}
static void drawKing(Img& m, int fr) {
    m.make(230, 186); u32 purple = 0xff8a2ea0u;
    m.oEllipse(115, 110, 105, 70, purple); m.ellipse(100, 80, 70, 22, 0xffa648bcu);
    float crown[] = { 55, 52, 55, 12, 78, 34, 96, 4, 115, 30, 134, 4, 152, 34, 175, 12, 175, 52 }; m.oPoly(crown, 9, C_GOLD);
    m.rect(56, 44, 119, 8, 0xffe0a010u); for (int i = 0; i < 5; i++) m.oEllipse(68 + i * 24.0f, 48, 4, 3, i & 1 ? 0xff2060ffu : 0xffff2040u);
    m.oEllipse(55, 12, 4, 4, 0xffff2040u); m.oEllipse(96, 5, 4, 4, 0xff2060ffu); m.oEllipse(134, 5, 4, 4, 0xff2060ffu); m.oEllipse(175, 12, 4, 4, 0xffff2040u);
    // eyes, brows, monocle
    m.oEllipse(82, 92, 15, 12, WHITE); m.oEllipse(148, 92, 15, 12, WHITE); m.oEllipse(78, 94, 6, 7, 0xffd00000u); m.oEllipse(144, 94, 6, 7, 0xffd00000u);
    m.disc(78, 94, 2.5f, BLACK); m.disc(144, 94, 2.5f, BLACK);
    m.line(62, 70, 98, 84, BLACK, 6); m.line(132, 84, 168, 70, BLACK, 6);
    m.ring(148, 92, 19, 3, C_GOLD); m.line(166, 100, 176, 140, C_GOLD, 2);
    // mouth / cannon, then the mustache
    if (fr) { m.oEllipse(115, 140, 30, 20, 0xff300010u); m.rect(96, 122, 38, 6, WHITE); m.oEllipse(115, 146, 12, 8, 0xffc02040u); }
    else { m.oEllipse(115, 136, 26, 7, 0xff300010u); m.rect(98, 131, 34, 4, WHITE); }
    float mL[] = { 115, 118, 98, 114, 76, 120, 60, 134, 78, 128, 98, 126, 115, 124 }; m.oPoly(mL, 7, 0xff201010u);
    float mR[] = { 115, 118, 132, 114, 154, 120, 170, 134, 152, 128, 132, 126, 115, 124 }; m.oPoly(mR, 7, 0xff201010u);
    if (g_pf.ok) { text(m, 30, 112, "$", 0xff40c040u, 3, true); text(m, 186, 112, "$", 0xff40c040u, 3, true); }
}
static void drawEagle(Img& m, int fr, u32 body, u32 head) {
    m.make(50, 38);
    float tail[] = { 2, 16, 12, 13, 12, 22, 2, 23 }; m.oPoly(tail, 4, head);
    if (fr == 0) { float w[] = { 16, 16, 20, 1, 34, 2, 30, 16 }; m.oPoly(w, 4, shade(body, 0.8f)); m.line(22, 4, 24, 14, shade(body, 1.3f)); m.line(28, 4, 28, 14, shade(body, 1.3f)); }
    m.oEllipse(24, 19, 13, 7, body);
    if (fr == 1) { float w[] = { 16, 20, 20, 36, 34, 35, 30, 21 }; m.oPoly(w, 4, shade(body, 0.8f)); m.line(22, 33, 24, 23, shade(body, 1.3f)); m.line(28, 33, 28, 23, shade(body, 1.3f)); }
    m.oEllipse(38, 14, 7, 6, head);
    float bk[] = { 43, 12, 49, 15, 46, 19, 42, 17 }; m.oPoly(bk, 4, 0xffffc020u);
    m.pset(40, 12, BLACK); m.pset(41, 12, BLACK); m.line(37, 10, 42, 11, BLACK);
    m.line(22, 26, 24, 30, 0xffffc020u); m.line(27, 26, 29, 30, 0xffffc020u);
}
// ---- street-level menaces (all face left, like everything else that comes at you)
static void drawTrash(Img& m, int fr) {   // a dented bin; frame 1 the lid lifts and something peeks out
    m.make(32, 46); u32 body = 0xffaaaaaau, dark = 0xff555555u;
    float bd[] = { 5, 14, 27, 14, 25, 44, 7, 44 }; m.oPoly(bd, 4, body);
    for (int x = 10; x <= 22; x += 4) m.line((float)x, 16, (float)x - (x - 16) * 0.08f, 42, dark);
    m.oRect(4, 13, 24, 3, dark);
    float ly = fr ? 5.0f : 10.0f; m.oEllipse(16, ly, 13, 3, body); m.oRect(13, (int)ly - 4, 6, 2, dark);
    if (fr) { m.rect(6, 8, 20, 4, BLACK); m.rect(10, 9, 3, 2, 0xffffff44u); m.rect(18, 9, 3, 2, 0xffffff44u); m.pset(11, 9, BLACK); m.pset(19, 9, BLACK); }
    m.oEllipse(12, 30, 2, 3, 0xff005500u);   // a stain, for character
}
static void drawCamPole(Img& m, int fr) {   // a tall grey pole with a CCTV box on top, red light blinking
    m.make(46, 160); u32 grey = 0xffaaaaaau, dark = 0xff555555u;
    m.oRect(28, 20, 6, 138, grey); m.line(29, 22, 29, 156, WHITE);
    m.oRect(22, 154, 18, 5, dark);
    m.oRect(26, 16, 10, 6, dark);                                   // the bracket
    float box[] = { 6, 6, 34, 4, 36, 18, 8, 20 }; m.oPoly(box, 4, WHITE);
    m.line(9, 8, 33, 6, grey); m.oRect(1, 8, 6, 10, dark); m.oEllipse(3, 13, 2, 3, 0xff000055u); m.pset(2, 12, 0xff33ffffu);
    m.oEllipse(30, 9, 2, 2, fr ? 0xffff2222u : 0xff550000u);
    float hood[] = { 4, 4, 36, 1, 38, 5, 6, 7 }; m.oPoly(hood, 4, grey);
}
static void drawTLight(Img& m, int lit) {   // lit: 0 green, 1 yellow, 2 red
    m.make(30, 118); u32 house = 0xffffbb22u;
    m.oRect(12, 70, 6, 46, 0xff555555u); m.oRect(7, 114, 16, 3, BLACK);
    m.oRect(4, 2, 22, 66, house); m.rect(6, 4, 3, 62, 0xffffee99u);
    const u32 on[3] = { 0xff33ff22u, 0xffffff44u, 0xffaa0000u }, off[3] = { 0xff003322u, 0xffaa5500u, 0xff550000u };
    for (int i = 0; i < 3; i++) { int k = 2 - i; float cy = 13.0f + i * 21; m.oRect(5, (int)cy - 9, 20, 3, BLACK); m.oEllipse(15, cy, 7, 7, lit == k ? on[k] : off[k]);
        if (lit == k) { m.ring(15, cy, 7, 1, k == 2 ? 0xffff7722u : WHITE); m.rect(12, (int)cy - 4, 2, 2, WHITE); } }
}
static void drawBurger(Img& m, int fr) {   // a double cheeseburger with googly eyes; frame 1 it chomps
    m.make(40, 36); int o = fr ? 3 : 0;
    m.oEllipse(20, 30, 16, 4, 0xffaa5500u);                            // bottom bun
    m.oEllipse(20, 25, 17, 4, 0xff550000u);                            // patty
    float ch[] = { 4, 22, 36, 22, 30, 26, 26, 23, 14, 23, 9, 27 }; m.oPoly(ch, 6, 0xffffbb22u);   // cheese drips
    for (int x = 4; x <= 34; x += 5) m.oEllipse((float)x, 20.0f - o, 3, 2, 0xff33ff22u);          // lettuce
    m.oEllipse(20, 13.0f - o, 17, 10, 0xffaa5500u); m.ellipse(14, 9.0f - o, 6, 3, 0xffff7722u);
    for (int i = 0; i < 6; i++) m.rect(9 + i * 4 + (i & 1), (i & 1 ? 6 : 10) - o, 2, 1, 0xffffee99u);   // sesame
    m.oEllipse(12, 13.0f - o, 5, 5, WHITE); m.oEllipse(24, 13.0f - o, 5, 5, WHITE);
    m.rect(9 + fr, 13 - o, 3, 3, BLACK); m.rect(21 + fr, 14 - o, 3, 3, BLACK);
    m.line(7, 7.0f - o, 15, 9.0f - o, BLACK); m.line(19, 9.0f - o, 28, 6.0f - o, BLACK);   // angry brows
}
static void drawClown(Img& m, int fr) {   // propeller-beanie clown with a pie; frame 1 the arm winds up
    m.make(44, 60);
    m.line(20, 2, 20, 6, BLACK); m.rect(fr ? 12 : 16, 1, fr ? 17 : 9, 2, 0xff5555ffu);         // propeller
    m.oEllipse(20, 9, 7, 4, 0xffaa0000u); m.rect(13, 9, 15, 2, 0xffffff44u);                   // beanie
    m.oEllipse(9, 15, 5, 5, 0xff33ffffu); m.oEllipse(31, 15, 5, 5, 0xff33ffffu);               // hair tufts
    m.oEllipse(20, 18, 9, 9, WHITE);                                                            // face
    m.rect(14, 15, 2, 3, BLACK); m.rect(22, 15, 2, 3, BLACK); m.line(13, 12, 17, 13, BLACK); m.line(25, 12, 21, 13, BLACK);
    m.oEllipse(11, 19, 3, 3, 0xffff2222u);                                                      // nose (he faces left)
    m.line(14, 23, 22, 24, 0xffaa0000u, 2);
    float suit[] = { 9, 27, 31, 27, 34, 50, 6, 50 }; m.oPoly(suit, 4, 0xffffbb22u);
    for (int y = 30; y < 50; y += 6) for (int x = 10; x < 32; x += 8) m.oEllipse((float)x + ((y / 6) & 1) * 4, (float)y, 2, 2, (x / 8 + y / 6) & 1 ? 0xffff2222u : 0xff0000bbu);
    m.oEllipse(20, 28, 7, 2, WHITE);                                                            // ruffle
    m.oRect(8, 50, 9, 5, 0xff0000bbu); m.oRect(23, 50, 9, 5, 0xff0000bbu);
    m.oEllipse(9, 57, 7, 2, 0xffff2222u); m.oEllipse(27, 57, 7, 2, 0xffff2222u);                // big shoes
    float ax = fr ? 4.0f : 2.0f, ay = fr ? 22.0f : 34.0f; m.line(12, 31, ax + 2, ay, BLACK, 3); m.line(12, 31, ax + 2, ay, 0xffffbb22u, 1.5f);
    m.oEllipse(ax, ay, 6, 3, 0xffaa5500u); m.ellipse(ax, ay - 2, 5, 2, 0xffffee99u);           // the pie
}
static void drawScooter(Img& m, int fr) {   // a big guy on a mobility scooter, basket out front, flag on a whip
    m.make(80, 62);
    m.line(70, 30, 74, 2, BLACK); float flg[] = { 74, 2, 62, 5, 74, 9 }; m.oPoly(flg, 3, 0xffff7722u);
    m.oRect(6, 44, 64, 8, 0xffaa0000u); m.rect(8, 45, 60, 2, 0xffff2222u);                    // deck
    m.oRect(4, 28, 14, 12, 0xffaaaaaau); for (int x = 6; x < 18; x += 3) m.line((float)x, 29, (float)x, 39, 0xff555555u);   // basket
    m.line(16, 44, 22, 22, BLACK, 3); m.line(14, 22, 26, 22, BLACK, 2);                         // tiller + bars
    m.oEllipse(44, 30, 22, 17, 0xff5555ffu); m.ellipse(38, 24, 10, 6, 0xff33ffffu);              // the belly in a blue tee
    m.oEllipse(36, 40, 12, 6, 0xff0000bbu);                                                      // shorts
    m.line(30, 26, 22, 22, BLACK, 4); m.line(30, 26, 22, 22, 0xffffee99u, 2);                    // arm on the bar
    m.oEllipse(46, 10, 9, 9, 0xffffee99u); m.oEllipse(43, 16, 6, 3, 0xffffee99u);               // head + chins
    m.rect(39, 8, 3, 2, BLACK); m.line(38, 14, 42, 14, 0xffaa0000u);
    float cap[] = { 37, 6, 55, 6, 55, 1, 40, 1 }; m.oPoly(cap, 4, 0xffaa0000u); m.rect(31, 5, 8, 2, 0xffaa0000u);   // cap, bill forward
    int sp = fr ? 1 : 0; m.oEllipse(16, 54, 6, 6, 0xff555555u); m.oEllipse(60, 54, 6, 6, 0xff555555u);
    m.rect(15, 53 - sp, 2, 2 + sp * 0, WHITE); m.rect(59, 54 + sp, 2, 2, WHITE);
}
static void drawFrench(Img& m, int fr) {   // beret, pencil mustache, Breton stripes, a baguette ready to throw
    m.make(44, 62);
    m.oRect(14, 44, 6, 13, BLACK); m.oRect(23, 44, 6, 13, BLACK); m.oRect(10, 56, 10, 3, 0xff555555u); m.oRect(21, 56, 10, 3, 0xff555555u);
    float torso[] = { 11, 22, 32, 22, 31, 45, 12, 45 }; m.oPoly(torso, 4, WHITE);
    for (int y = 25; y < 45; y += 4) for (int x = 12; x < 32; x++) if (m.at(x, y) == WHITE) { m.pset(x, y, 0xff0000bbu); m.pset(x, y + 1, 0xff0000bbu); }
    float sc[] = { 15, 20, 27, 20, 21, 27 }; m.oPoly(sc, 3, 0xffaa0000u);            // neckerchief
    m.oEllipse(21, 13, 7, 8, 0xffffee99u);
    m.rect(16, 11, 2, 2, BLACK); m.line(14, 16, 20, 16, BLACK); m.line(14, 16, 13, 15, BLACK);   // eye, pencil mustache (faces left)
    m.oEllipse(13, 14, 2, 2, 0xffffee99u);                                              // nose
    m.oEllipse(22, 6, 9, 3, BLACK); m.rect(22, 1, 2, 3, BLACK);                        // beret + stalk
    // arm with the baguette: frame 0 held down, frame 1 wound back over the head
    if (fr == 0) { m.line(14, 26, 8, 36, BLACK, 3); m.line(14, 26, 8, 36, WHITE, 1.5f); m.line(2, 44, 16, 26, BLACK, 5); m.line(2, 44, 16, 26, 0xffaa5500u, 3); for (int i = 0; i < 3; i++) m.pset(5 + i * 4, 40 - i * 5, 0xffffee99u); }
    else { m.line(28, 25, 34, 12, BLACK, 3); m.line(28, 25, 34, 12, WHITE, 1.5f); m.line(28, 2, 42, 20, BLACK, 5); m.line(28, 2, 42, 20, 0xffaa5500u, 3); for (int i = 0; i < 3; i++) m.pset(31 + i * 4, 6 + i * 5, 0xffffee99u); }
}
static void drawBeetle(Img& m, int fr) {   // a round little bug car, headlight first, flower on the door
    m.make(78, 44); u32 body = 0xff33ffffu, shade2 = 0xff00aaaau;
    m.oEllipse(18, 34, 9, 6, shade2); m.oEllipse(60, 34, 9, 6, shade2);               // fenders
    float sh[] = { 6, 34, 10, 18, 22, 6, 46, 3, 62, 8, 72, 22, 74, 34 }; m.oPoly(sh, 7, body);
    m.rect(7, 31, 66, 4, shade2);
    float w1[] = { 22, 9, 34, 7, 34, 19, 16, 19 }; m.oPoly(w1, 4, 0xff5555ffu);         // windscreen + window
    float w2[] = { 38, 7, 52, 8, 60, 19, 38, 19 }; m.oPoly(w2, 4, 0xff5555ffu); m.line(24, 11, 28, 10, WHITE);
    m.line(36, 20, 36, 31, shade2); m.rect(30, 23, 4, 1, BLACK);                         // door + handle
    m.oEllipse(46, 26, 3, 3, 0xffffbb22u); for (int i = 0; i < 5; i++) { float a = i * 1.2566f + fr; m.oEllipse(46 + cosf(a) * 4, 26 + sinf(a) * 4, 1.5f, 1.5f, WHITE); }   // the flower
    m.oEllipse(8, 26, 3, 4, 0xffffff44u);                                               // headlight
    m.oRect(2, 33, 10, 2, 0xffaaaaaau); m.oRect(68, 33, 8, 2, 0xffaaaaaau);              // bumpers
    m.oEllipse(18, 37, 6, 6, BLACK); m.oEllipse(60, 37, 6, 6, BLACK); m.ellipse(18, 37, 2.5f, 2.5f, 0xffaaaaaau); m.ellipse(60, 37, 2.5f, 2.5f, 0xffaaaaaau);
    m.pset(fr ? 16 : 20, 37, BLACK); m.pset(fr ? 58 : 62, 37, BLACK);                   // hubcap spin
    if (fr) { m.rect(76, 30, 2, 2, 0xffaaaaaau); }                                       // a puff of exhaust
}
// ---- the 1960s dad-joke division
static void drawHotdog(Img& m, int fr) {   // a dachshund in a bun with a mustard squiggle, legs going like mad
    m.make(46, 24); u32 dog = 0xffaa5500u, bun = 0xffffbb22u;
    for (int i = 0; i < 4; i++) { int x = 11 + i * 8; int k = ((i + fr) & 1) ? 2 : -1; m.line((float)x, 16, (float)x + k, 22, BLACK, 2); }
    m.line(38, 10, 45, fr ? 4.0f : 8.0f, BLACK, 2);                                            // tail, wagging
    m.oEllipse(24, 15, 18, 5, bun);                                                             // the bun
    m.oEllipse(24, 11, 16, 4.5f, dog);                                                          // the dog
    for (int x = 12; x < 36; x += 4) m.line((float)x, 9, (float)x + 2, 11, 0xffffff44u);       // mustard
    m.oEllipse(7, 9, 5, 4, dog); m.oEllipse(2, 10, 3, 2, dog); m.pset(0, 9, BLACK); m.pset(0, 10, BLACK);   // head, snout, nose
    m.oEllipse(10, 8, 2, 4, 0xff550000u);                                                       // floppy ear
    m.rect(5, 7, 2, 2, WHITE); m.pset(5, 8, BLACK);
    m.line(4, 12, 1, 14, 0xffaa0000u);                                                          // tongue out
}
static void drawCouch(Img& m, int fr) {   // a potato on a floating sofa, remote in hand, soda on the armrest
    m.make(66, 48); u32 sofa = 0xffaa0000u, lite = 0xffff7722u;
    m.oRect(54, 30, 8, 4, 0xff555555u); m.rect(62, 31, fr ? 4 : 2, 2, 0xffffff44u);             // a little thruster, it never gets up
    m.oRect(14, 8, 44, 22, sofa); m.rect(16, 10, 40, 3, lite);                                  // back
    m.oEllipse(32, 22, 11, 14, 0xffaa5500u);                                                    // the potato
    for (int i = 0; i < 5; i++) m.pset(26 + (i * 7) % 13, 14 + (i * 5) % 16, 0xff550000u);     // eyes on the potato (the spud kind)
    m.oEllipse(26, 16, 3, 3, WHITE); m.oEllipse(33, 16, 3, 3, WHITE); m.rect(24, 13, 5, 3, 0xffaa5500u); m.rect(31, 13, 5, 3, 0xffaa5500u);   // half-lidded
    m.pset(25, 17, BLACK); m.pset(32, 17, BLACK); m.line(24, 24, 30, 24, 0xff550000u);
    m.oRect(4, 28, 56, 10, sofa); m.rect(6, 29, 52, 2, lite);                                    // seat
    m.oEllipse(6, 26, 5, 8, sofa); m.oEllipse(58, 24, 5, 9, sofa);                              // armrests
    m.oRect(56, 11, 4, 6, 0xff0000bbu); m.rect(57, 12, 2, 1, WHITE);                            // soda can
    m.oRect(8, 38, 4, 5, 0xff550000u); m.oRect(52, 38, 4, 5, 0xff550000u);                      // legs
    float hx = fr ? 14.0f : 18.0f, hy = fr ? 10.0f : 22.0f; m.line(24, 22, hx, hy, BLACK, 3); m.line(24, 22, hx, hy, 0xffaa5500u, 1.5f);
    m.oRect((int)hx - 5, (int)hy - 2, 7, 4, BLACK); m.pset((int)hx - 4, (int)hy - 1, 0xffaa0000u);   // the remote
}
static void drawJello(Img& m, int fr, bool small) {   // a green gelatin mold with fruit suspended in it, wobbling on a plate
    float s = small ? 0.55f : 1.0f; int W = small ? 24 : 42, H = small ? 22 : 38; m.make(W, H);
    float cx = W * 0.5f, base = H - 4.0f * s - 1, k = (fr ? 2.5f : -2.5f) * s;
    m.oEllipse(cx, base + 1, 19 * s, 3 * s + 1, WHITE);                                         // plate
    float body[] = { cx - 16 * s, base, cx + 16 * s, base, cx + 11 * s + k, base - 22 * s, cx - 11 * s + k, base - 22 * s }; m.oPoly(body, 4, 0xff33ff22u);
    m.oEllipse(cx + k, base - 22 * s, 11 * s, 4 * s, 0xff33ff22u);
    for (int i = -2; i <= 2; i++) m.line(cx + i * 6 * s, base - 1, cx + i * 4.2f * s + k, base - 21 * s, 0xff00aa00u);   // the fluting
    m.line(cx - 12 * s + k * 0.8f, base - 18 * s, cx - 13 * s + k * 0.3f, base - 6 * s, WHITE);   // shine
    if (!small) { m.rect((int)(cx + 7), (int)(base - 8), 3, 3, 0xffaa0000u); m.rect((int)(cx - 4 + k * 0.5f), (int)(base - 16), 3, 2, 0xffffbb22u); }   // fruit bits
    m.rect((int)(cx - 9 * s + k * 0.6f), (int)(base - 14 * s), 2, 2, BLACK); m.rect((int)(cx - 2 * s + k * 0.6f), (int)(base - 14 * s), 2, 2, BLACK);   // beady eyes
    m.line(cx - 8 * s + k * 0.5f, base - 9 * s, cx - 3 * s + k * 0.5f, base - 9 * s + (fr ? 1 : 0), 0xff003322u);
}
static void drawSquare(Img& m, int fr) {   // a real square: square head, flat-top, horn rims, bow tie, pocket protector
    m.make(40, 60); u32 suit = 0xff555555u;
    m.oRect(11, 46, 7, 11, 0xff000055u); m.oRect(22, 46, 7, 11, 0xff000055u); m.oRect(8, 56, 10, 3, BLACK); m.oRect(22, 56, 10, 3, BLACK);
    m.oRect(6, 24, 28, 24, suit);                                                               // a perfectly square suit
    float sh[] = { 15, 24, 25, 24, 20, 34 }; m.poly(sh, 3, WHITE);
    float b1[] = { 14, 23, 20, 26, 14, 29 }; m.oPoly(b1, 3, 0xffaa0000u); float b2[] = { 26, 23, 20, 26, 26, 29 }; m.oPoly(b2, 3, 0xffaa0000u);   // bow tie
    m.oRect(24, 31, 6, 6, WHITE); m.line(25, 28, 25, 32, 0xff0000bbu); m.line(27, 28, 27, 32, 0xffaa0000u); m.line(29, 29, 29, 32, BLACK);   // pocket protector
    m.oRect(8, 2, 24, 21, 0xffffee99u); m.rect(8, 2, 24, 5, BLACK);                               // square head, flat-top
    m.oRect(9, 10, 9, 6, BLACK); m.oRect(21, 10, 9, 6, BLACK); m.rect(10, 11, 7, 4, WHITE); m.rect(22, 11, 7, 4, WHITE); m.line(18, 12, 21, 12, BLACK);   // horn rims
    m.rect(11, 12, 2, 2, BLACK); m.rect(23, 12, 2, 2, BLACK);
    m.line(14, 19, 24, 19, 0xffaa0000u);                                                         // dead straight mouth
    if (fr) { m.line(8, 28, 1, 20, BLACK, 3); m.line(8, 28, 1, 20, suit, 1.5f); m.oRect(0, 15, 6, 6, 0xffffee99u); }   // "hold it right there"
    else { m.line(8, 28, 3, 40, BLACK, 3); m.line(8, 28, 3, 40, suit, 1.5f); m.oRect(0, 40, 10, 8, 0xff550000u); m.rect(3, 38, 4, 2, BLACK); }   // briefcase
}
static void drawMIL(Img& m, int fr) {   // the mother-in-law: curlers, cat-eye glasses, housecoat, slippers, rolling pin
    m.make(42, 66); u32 coat = 0xff5555ffu;
    m.oRect(13, 54, 6, 6, 0xffffee99u); m.oRect(23, 54, 6, 6, 0xffffee99u);
    m.oEllipse(14, 61, 7, 3, 0xffffbb22u); m.oEllipse(26, 61, 7, 3, 0xffffbb22u);                 // fuzzy slippers
    float dress[] = { 12, 24, 30, 24, 34, 56, 8, 56 }; m.oPoly(dress, 4, coat);
    for (int y = 28; y < 54; y += 6) for (int x = 11; x < 32; x += 6) m.oEllipse((float)x + ((y / 6) & 1) * 3, (float)y, 1.5f, 1.5f, WHITE);   // flowers
    m.oRect(13, 40, 16, 4, 0xffffee99u);                                                         // apron string
    m.oEllipse(21, 17, 8, 9, 0xffffee99u);
    m.oEllipse(23, 9, 10, 6, 0xffaaaaaau);                                                       // set hair
    for (int i = 0; i < 4; i++) m.oRect(15 + i * 5, 4 + (i & 1) * 2, 4, 3, 0xffff7722u);         // curlers
    float g1[] = { 12, 14, 20, 13, 19, 18, 13, 18 }; m.oPoly(g1, 4, WHITE); m.line(11, 13, 21, 12, 0xffaa0000u, 2);   // cat-eye glasses
    m.rect(14, 15, 2, 2, BLACK); m.oEllipse(13, 20, 2, 2, 0xffffee99u);                          // eye, nose (faces left)
    m.line(14, 24, 19, 23, 0xffaa0000u, 2);                                                       // pursed lips
    if (fr == 0) { m.line(14, 28, 7, 38, BLACK, 3); m.line(14, 28, 7, 38, coat, 1.5f); m.line(0, 38, 14, 38, BLACK, 5); m.line(1, 38, 13, 38, 0xffffee99u, 3); m.rect(0, 37, 2, 3, 0xffaa5500u); m.rect(13, 37, 2, 3, 0xffaa5500u); }
    else { m.line(28, 27, 34, 14, BLACK, 3); m.line(28, 27, 34, 14, coat, 1.5f); m.line(30, 4, 40, 18, BLACK, 5); m.line(31, 5, 39, 17, 0xffffee99u, 3); m.rect(29, 3, 2, 3, 0xffaa5500u); m.rect(39, 17, 2, 3, 0xffaa5500u); }
}
static void drawChicken(Img& m, int fr) {   // a rubber chicken: limp yellow body, scrawny neck, beak wide open
    m.make(38, 30); u32 y = 0xffffff44u;
    m.line(26, 20, 27, 28, 0xffff7722u, 2); m.line(30, 19, 32, 27, 0xffff7722u, 2);              // dangly legs
    m.oEllipse(26, 14, 10, 6, y);
    m.line(17, 12, 8, 6, BLACK, 4); m.line(17, 12, 8, 6, y, 2);                                    // neck
    m.oEllipse(7, 6, 4, 4, y); m.rect(5, 4, 2, 2, BLACK); m.line(4, 3, 6, 5, BLACK);              // head, X eye
    float bk1[] = { 3, 6, 0, 5, 3, 8 }; m.oPoly(bk1, 3, 0xffff7722u); float bk2[] = { 3, 8, 0, 11, 4, 10 }; m.oPoly(bk2, 3, 0xffff7722u);   // squawk
    m.oEllipse(7, 1, 3, 2, 0xffaa0000u);                                                           // comb
    if (fr == 0) { float w[] = { 22, 12, 26, 1, 32, 4, 30, 13 }; m.oPoly(w, 4, y); }
    else { float w[] = { 22, 15, 26, 26, 32, 22, 30, 15 }; m.oPoly(w, 4, y); }
    m.line(35, 12, 37, 9, BLACK); m.line(35, 14, 37, 15, BLACK);                                   // tail
}
// ---- the americana division
static void drawHat(Img& m, int fr) {   // a ten-gallon hat, star on the band; frame 1 it tips
    m.make(44, 24); u32 felt = 0xffaa5500u, dark = 0xff550000u; int o = fr ? 1 : 0;
    float brim[] = { 1, 17.0f - o, 8, 13, 36, 13, 43, 17.0f + o, 36, 20, 8, 20 }; m.oPoly(brim, 6, felt);
    float crown[] = { 10, 15, 12, 4, 18, 2, 22, 6, 26, 2, 32, 4, 34, 15 }; m.oPoly(crown, 7, felt);
    m.line(22, 6, 22, 11, dark); m.rect(11, 11, 23, 3, dark); m.oEllipse(22, 12, 2, 2, 0xffffbb22u);
    m.line(14, 6, 13, 12, 0xffff7722u);   // a bit of shine
}
static void drawLonghorn(Img& m, int fr) {   // a Texas longhorn steer, horns wider than it is
    m.make(74, 42); u32 hide = 0xffaa5500u, horn = 0xffffee99u;
    for (int i = 0; i < 4; i++) { float x = 30.0f + i * 10, k = ((i + fr) & 1) ? 3.0f : -3.0f; m.line(x, 28, x + k, 40, BLACK, 4); m.line(x, 28, x + k, 39, hide, 2); }
    m.line(66, 16, 72, 30, BLACK, 2); m.rect(70, 29, 3, 4, BLACK);                               // tail
    m.oEllipse(46, 21, 22, 11, hide); m.oEllipse(54, 18, 7, 5, WHITE); m.oEllipse(38, 26, 5, 3, WHITE);   // body + patches
    m.oEllipse(17, 20, 8, 9, hide); m.oRect(11, 12, 6, 14, WHITE);                                // head, white blaze
    m.oEllipse(11, 27, 5, 4, 0xffffee99u); m.pset(8, 27, BLACK); m.pset(8, 28, BLACK);            // muzzle, nostril
    m.rect(14, 16, 3, 3, fr ? 0xffaa0000u : BLACK);                                                // eye (red when it means it)
    m.line(19, 11, 4, 3, BLACK, 5); m.line(19, 11, 4, 3, horn, 3); m.line(4, 3, 0, 6, BLACK, 3); m.line(4, 3, 1, 6, horn, 1.5f);   // near horn, swept forward
    m.line(20, 11, 36, 2, BLACK, 5); m.line(20, 11, 36, 2, horn, 3); m.line(36, 2, 40, 4, BLACK, 3);   // far horn, swept back
}
static void drawFried(Img& m, int fr) {   // a red-and-white bucket of fried chicken, mad about it
    m.make(42, 48);
    float bk[] = { 5, 18, 37, 18, 33, 46, 9, 46 }; m.oPoly(bk, 4, WHITE);
    for (int y = 19; y < 46; y++) for (int x = 6; x < 37; x++) if (m.at(x, y) == WHITE && ((x / 5) & 1)) m.pset(x, y, 0xffaa0000u);   // stripes
    m.oRect(4, 15, 34, 5, 0xffaa0000u);
    for (int i = 0; i < 3; i++) { float x = 11.0f + i * 10; m.oEllipse(x, 12, 6, 6, 0xffaa5500u); m.pset((int)x - 2, 10, 0xffffbb22u); m.pset((int)x + 2, 13, 0xffffbb22u); }   // drumsticks in the bucket
    if (fr) { m.line(10, 6, 4, -2, BLACK, 4); m.line(10, 6, 4, -2, 0xffffee99u, 2); m.oEllipse(13, 6, 6, 5, 0xffaa5500u); }   // winding one up
    else { m.line(30, 6, 36, 0, BLACK, 4); m.line(30, 6, 36, 1, 0xffffee99u, 2); }
    m.oRect(11, 26, 7, 6, WHITE); m.oRect(24, 26, 7, 6, WHITE); m.rect(12, 28, 3, 3, BLACK); m.rect(25, 28, 3, 3, BLACK);   // eyes
    m.line(10, 24, 18, 27, BLACK, 2); m.line(32, 24, 24, 27, BLACK, 2);
    m.oRect(15, 36, 12, 4, BLACK); m.rect(16, 37, 10, 1, WHITE);                                   // gritted teeth
}
static void drawTea(Img& m, int fr) {   // a mason jar of sweet tea: ice, lemon, striped straw
    m.make(30, 46); u32 glass = 0xffaaaaaau, tea = 0xffaa5500u;
    m.line(18, 0, 22, 12, BLACK, 4); m.line(18, 1, 22, 12, WHITE, 2); for (int i = 0; i < 3; i++) m.pset(19 + i, 3 + i * 3, 0xffaa0000u);   // straw
    m.oRect(4, 10, 22, 5, glass); m.line(5, 12, 24, 12, 0xff555555u);                                // lid ring
    m.oRect(3, 15, 24, 29, glass); m.rect(5, 18, 20, 24, tea);                                       // jar, tea
    m.rect(7, 20 + fr, 5, 5, WHITE); m.rect(15, 23 - fr, 5, 5, WHITE); m.rect(9, 30 + fr, 5, 4, WHITE);   // ice
    m.oEllipse(4, 18, 4, 4, 0xffffff44u); m.line(1, 18, 7, 18, 0xffffee99u);                         // lemon on the rim
    m.rect(6, 36, 2, 2, BLACK); m.rect(12, 36, 2, 2, BLACK); m.line(6, 40, 13, 40, BLACK);          // smug face
    m.line(24, 17, 24, 40, WHITE);                                                                    // glint
}
static void drawSoda(Img& m, int fr) {   // "Doc Soda": a maroon can with a doctor's head mirror; frame 1 it's fizzing
    m.make(26, 44); u32 can = 0xff550000u;
    if (fr) for (int i = 0; i < 6; i++) m.rect(4 + i * 3, i & 1 ? 0 : 2, 2, 2, WHITE);
    m.oRect(4, 6, 18, 36, can); m.rect(5, 6, 16, 3, 0xffaaaaaau); m.rect(5, 39, 16, 3, 0xffaaaaaau);   // can, rims
    m.oEllipse(13, 21, 7, 8, WHITE); if (g_pf.ok) text(m, 9, 16, "DR", 0xffaa0000u);                 // label
    m.oEllipse(12, 7, 4, 2, 0xffaaaaaau); m.disc(12, 7, 1.5f, WHITE);                               // head mirror
    m.rect(7, 31, 2, 2, WHITE); m.rect(13, 31, 2, 2, WHITE); m.line(7, 35, 14, 35, WHITE);          // face
    m.line(20, 9, 20, 38, 0xffaa0000u);
}
static void drawCop(Img& m, int fr) {   // a black-and-white with the light bar going
    m.make(86, 46);
    m.oRect(36, 2, 16, 5, BLACK); m.rect(37, 3, 7, 3, fr ? 0xffaa0000u : 0xff550000u); m.rect(44, 3, 7, 3, fr ? 0xff000055u : 0xff5555ffu);   // lights
    float cab[] = { 20, 20, 30, 7, 62, 7, 70, 20 }; m.oPoly(cab, 4, WHITE);
    float w1[] = { 24, 19, 32, 10, 44, 10, 44, 19 }; m.oPoly(w1, 4, 0xff5555ffu); float w2[] = { 48, 10, 60, 10, 66, 19, 48, 19 }; m.oPoly(w2, 4, 0xff5555ffu);
    m.oEllipse(38, 14, 4, 4, 0xffffee99u); m.rect(34, 9, 8, 3, 0xff000055u); m.rect(33, 13, 5, 2, BLACK);   // the officer: cap, shades
    m.oRect(2, 19, 82, 16, BLACK); m.oRect(28, 19, 36, 16, WHITE); m.line(46, 20, 46, 34, 0xffaaaaaau);   // body, white doors
    m.oEllipse(39, 27, 5, 5, 0xffffbb22u); m.pset(39, 27, 0xffaa5500u);                                 // badge on the door
    m.rect(2, 22, 4, 4, 0xffffff44u); m.rect(80, 22, 4, 4, 0xffaa0000u);                                 // head/tail lights
    m.line(30, 14, 22, 15, BLACK, 3); m.rect(16, 13, 7, 3, BLACK);                                        // arm out the window, sidearm
    m.oEllipse(18, 36, 7, 7, BLACK); m.oEllipse(68, 36, 7, 7, BLACK); m.disc(18, 36, 3, 0xffaaaaaau); m.disc(68, 36, 3, 0xffaaaaaau);
    m.pset(fr ? 16 : 20, 36, BLACK); m.pset(fr ? 66 : 70, 36, BLACK);
}
static void drawStock(Img& m, int fr) {   // the stock market: a ticker screen with a mind of its own (frame 0 up, 1 down)
    m.make(54, 42); m.oRect(0, 0, 54, 36, 0xff555555u); m.rect(3, 3, 48, 30, BLACK);
    for (int x = 9; x < 51; x += 8) m.line((float)x, 4, (float)x, 32, 0xff003322u); for (int y = 9; y < 33; y += 8) m.line(4, (float)y, 50, (float)y, 0xff003322u);
    u32 c = fr ? 0xffff2222u : 0xff33ff22u; const float up[] = { 6, 28, 14, 22, 20, 25, 28, 14, 34, 18, 44, 7 }, dn[] = { 6, 8, 14, 12, 20, 9, 28, 20, 34, 16, 44, 29 };
    const float* p = fr ? dn : up; for (int i = 0; i < 5; i++) m.line(p[i * 2], p[i * 2 + 1], p[i * 2 + 2], p[i * 2 + 3], c, 2);
    if (fr) { float a[] = { 40, 26, 49, 31, 46, 22 }; m.poly(a, 3, c); } else { float a[] = { 40, 10, 49, 5, 46, 14 }; m.poly(a, 3, c); }
    m.oRect(22, 36, 10, 5, 0xff555555u);
}
static void drawBull(Img& m, int fr) {   // a charging bull: head down, nose ring, steam
    m.make(66, 42); u32 hide = 0xff550000u;
    for (int i = 0; i < 4; i++) { float x = 26.0f + i * 10, k = ((i + fr) & 1) ? 4.0f : -4.0f; m.line(x, 28, x + k, 40, BLACK, 4); m.line(x, 28, x + k, 39, hide, 2); }
    m.oEllipse(42, 21, 21, 12, hide); m.oEllipse(28, 16, 9, 9, hide);                              // body + hump
    m.oEllipse(13, 24, 9, 8, hide); m.oEllipse(7, 29, 5, 3, 0xffaa5500u);                          // head down, snout
    m.ring(6, 32, 2.5f, 1, 0xffffbb22u); m.rect(11, 21, 3, 3, 0xffaa0000u);                        // nose ring, mean eye
    m.line(16, 17, 8, 9, BLACK, 4); m.line(16, 17, 8, 9, 0xffffee99u, 2); m.line(18, 17, 24, 8, BLACK, 4); m.line(18, 17, 24, 8, 0xffffee99u, 2);   // horns
    m.line(62, 14, 65, 24, BLACK, 2);
    if (fr) { m.ellipse(2, 27, 2, 2, WHITE); m.ellipse(0, 31, 2, 2, 0xffaaaaaau); }                // steam
}
static void drawBear(Img& m, int fr) {   // a grizzly on all fours; frame 1 it takes a swipe
    m.make(62, 44); u32 fur = 0xffaa5500u, dk = 0xff550000u;
    m.oEllipse(36, 22, 22, 13, fur); m.oEllipse(44, 16, 10, 7, fur);
    m.oRect(46, 28, 8, 14, fur); m.oRect(32, 28, 8, 14, fur); m.oRect(22, 28, 8, 14, fur);
    m.oEllipse(14, 20, 10, 9, fur); m.oEllipse(8, 23, 5, 4, 0xffffee99u); m.pset(4, 22, BLACK); m.pset(4, 23, BLACK);   // head, muzzle, nose
    m.oEllipse(17, 11, 3, 3, fur); m.rect(11, 17, 2, 2, BLACK); m.line(7, 27, 11, 27, dk);
    if (fr) { m.line(20, 26, 6, 34, BLACK, 7); m.line(20, 26, 6, 34, fur, 5); for (int i = 0; i < 3; i++) m.line(5.0f, 31.0f + i * 2, 1, 30.0f + i * 3, WHITE); }   // swipe, claws out
    else { m.oRect(14, 28, 8, 14, fur); }
}
static void drawDonkey(Img& m, int fr) {   // a stubborn donkey in a star blanket; frame 1 it bucks
    m.make(62, 48); u32 c = 0xffaaaaaau, dk = 0xff555555u;
    float by = fr ? -3.0f : 0.0f;
    m.line(40, 30, 40, 46, BLACK, 4); m.line(40, 30, 40, 45, c, 2); m.line(28, 30, 28, 46, BLACK, 4); m.line(28, 30, 28, 45, c, 2);   // front legs
    if (fr) { m.line(50, 26 + by, 60, 20, BLACK, 4); m.line(50, 26 + by, 60, 20, c, 2); m.line(54, 28 + by, 61, 28, BLACK, 4); m.line(54, 28 + by, 61, 28, c, 2); }   // kicking
    else { m.line(50, 30, 52, 46, BLACK, 4); m.line(50, 30, 52, 45, c, 2); m.line(54, 30, 57, 46, BLACK, 4); m.line(54, 30, 57, 45, c, 2); }
    m.oEllipse(42, 24 + by, 17, 9, c);
    m.oRect(32, 15 + (int)by, 20, 12, 0xff0000bbu); for (int i = 0; i < 3; i++) m.pset(36 + i * 6, 19 + (int)by + (i & 1) * 3, WHITE);   // blanket with stars
    m.line(26, 20, 16, 10, BLACK, 7); m.line(26, 20, 16, 10, c, 5);                                     // neck
    m.oEllipse(12, 12, 8, 6, c); m.oEllipse(5, 14, 4, 4, dk); m.pset(3, 14, BLACK);                    // head, muzzle
    m.oEllipse(16, 2, 2, 6, c); m.oEllipse(21, 3, 2, 6, c); m.rect(11, 9, 2, 2, BLACK);                 // long ears
    m.line(59, 20 + by, 61, 30 + by, BLACK, 2);
}
static void drawElephant(Img& m, int fr) {   // an elephant in a red star blanket; frame 1 the trunk comes up to spray
    m.make(84, 60); u32 c = 0xffaaaaaau, dk = 0xff555555u;
    for (int i = 0; i < 4; i++) m.oRect(30 + i * 12, 40, 9, 18, c);
    m.oEllipse(50, 30, 30, 18, c);
    m.oRect(38, 15, 28, 18, 0xffaa0000u); m.rect(38, 15, 28, 4, 0xff0000bbu); for (int i = 0; i < 3; i++) m.pset(44 + i * 8, 25 + (i & 1) * 3, WHITE);   // blanket
    m.oEllipse(22, 26, 14, 14, c); m.oEllipse(30, 24, 9, 12, dk); m.oEllipse(29, 24, 7, 10, c);   // head, big ear
    m.rect(15, 22, 3, 3, BLACK);
    if (fr) { m.line(10, 32, 6, 20, BLACK, 7); m.line(10, 32, 6, 20, c, 5); m.line(6, 20, 2, 12, BLACK, 5); m.line(6, 20, 2, 13, c, 3); }   // trunk up
    else { m.line(10, 32, 6, 46, BLACK, 7); m.line(10, 32, 6, 46, c, 5); m.line(6, 46, 3, 52, BLACK, 5); m.line(6, 46, 3, 51, c, 3); }
    m.line(14, 34, 8, 38, BLACK, 3); m.line(14, 34, 8, 38, WHITE, 1.5f);                                 // tusk
    m.line(80, 26, 83, 36, BLACK, 2);
}
static void drawConst(Img& m, int fr) {   // the Constitution: a parchment scroll with a quill
    m.make(44, 56); u32 pa = 0xffffee99u, sh = 0xffaa5500u;
    m.oRect(5, 6, 34, 44, pa);
    m.oEllipse(22, 6, 19, 4, pa); m.line(4, 6, 40, 6, sh); m.oEllipse(22, 50, 19, 4, pa); m.line(4, 50, 40, 50, sh);   // rolled ends
    if (g_pf.ok) { text(m, 9, 12, "We the", BLACK); text(m, 9, 22, "People", BLACK); }
    for (int i = 0; i < 4; i++) m.line(9, 34.0f + i * 4, 35.0f - (i == 3 ? 10 : 0), 34.0f + i * 4, 0xff555555u);
    float q[] = { 34, 40, 44, 18.0f + fr * 2, 40, 18.0f + fr * 2 }; m.oPoly(q, 3, WHITE); m.line(34, 40, 30, 46, BLACK, 2);   // quill
}
// ---- presidents, money, NASA and the holidays
static void starPolyImg(Img& m, float x, float y, float r, float r2, u32 col) {
    float st[20]; for (int i = 0; i < 10; i++) { float a = -PI / 2 + i * PI / 5, rr = (i & 1) ? r2 : r; st[i * 2] = x + cosf(a) * rr; st[i * 2 + 1] = y + sinf(a) * rr; } m.oPoly(st, 10, col);
}
static void armLine(Img& m, float x0, float y0, float x1, float y1, u32 c) { m.line(x0, y0, x1, y1, BLACK, 3); m.line(x0, y0, x1, y1, c, 1.5f); }
static void drawWash(Img& m, int fr) {   // George Washington: powdered wig, tricorn, blue coat, hatchet
    m.make(42, 64); u32 coat = 0xff0000bbu, buff = 0xffffee99u;
    m.oRect(13, 46, 6, 12, buff); m.oRect(22, 46, 6, 12, buff); m.oRect(10, 57, 10, 4, BLACK); m.oRect(21, 57, 10, 4, BLACK);
    float c[] = { 10, 24, 31, 24, 33, 48, 8, 48 }; m.oPoly(c, 4, coat); m.oRect(17, 25, 8, 20, buff); m.line(21, 26, 21, 44, 0xffffbb22u);
    m.oEllipse(21, 15, 7, 8, 0xffffee99u); m.oEllipse(25, 12, 8, 7, WHITE); m.oEllipse(27, 19, 3, 3, WHITE); m.oEllipse(29, 21, 3, 4, WHITE);   // wig and curls
    m.oEllipse(21, 15, 6, 7, 0xffffee99u); m.rect(16, 13, 2, 2, BLACK); m.line(15, 20, 20, 20, 0xffaa0000u);
    float hat[] = { 10, 9, 22, 2, 34, 9, 22, 7 }; m.oPoly(hat, 4, BLACK);
    if (fr) { armLine(m, 12, 27, 6, 14, coat); m.line(6, 14, 6, 2, BLACK, 3); m.line(6, 14, 6, 3, 0xffaa5500u, 1.5f); float ax[] = { 6, 2, 0, 4, 6, 8 }; m.oPoly(ax, 3, 0xffaaaaaau); }
    else { armLine(m, 12, 27, 6, 38, coat); m.line(6, 38, 2, 46, BLACK, 3); float ax[] = { 2, 46, 0, 50, 6, 48 }; m.oPoly(ax, 3, 0xffaaaaaau); }
}
static void drawLincoln(Img& m, int fr) {   // Abe Lincoln: stovepipe hat, chin beard, black suit
    m.make(40, 76); u32 suit = 0xff000055u;
    m.oRect(13, 56, 6, 14, BLACK); m.oRect(22, 56, 6, 14, BLACK); m.oRect(10, 69, 10, 4, BLACK); m.oRect(21, 69, 10, 4, BLACK);
    float c[] = { 10, 32, 31, 32, 32, 58, 9, 58 }; m.oPoly(c, 4, suit); float sh[] = { 16, 32, 25, 32, 20.5f, 42 }; m.poly(sh, 3, WHITE); m.rect(18, 32, 6, 2, BLACK);
    m.oEllipse(20, 23, 7, 9, 0xffffee99u); m.rect(15, 20, 2, 2, BLACK); m.line(14, 18, 18, 18, BLACK);
    float beard[] = { 13, 24, 15, 32, 21, 34, 27, 30, 27, 24, 24, 28, 17, 28 }; m.oPoly(beard, 7, BLACK);
    m.oRect(11, 12, 19, 3, BLACK); m.oRect(14, 0, 13, 13, BLACK); m.rect(15, 9, 11, 2, 0xff555555u);   // stovepipe
    if (fr) { armLine(m, 12, 35, 3, 30, suit); m.disc(2, 30, 3, 0xffaa5500u); m.disc(2, 30, 2, 0xffffbb22u); }   // a penny, held out
    else armLine(m, 12, 35, 8, 50, suit);
}
static void drawTeddy(Img& m, int fr) {   // Teddy Roosevelt: rough rider hat, specs, mustache, teeth, big stick
    m.make(48, 58); u32 kh = 0xffaa5500u;
    m.oRect(17, 42, 6, 12, kh); m.oRect(26, 42, 6, 12, kh); m.oRect(15, 53, 9, 4, BLACK); m.oRect(25, 53, 9, 4, BLACK);
    float c[] = { 13, 22, 36, 22, 37, 44, 12, 44 }; m.oPoly(c, 4, 0xffffbb22u); m.line(14, 30, 36, 30, kh); m.oRect(13, 36, 24, 3, kh);
    m.oEllipse(25, 14, 9, 9, 0xffffee99u);
    m.ring(20, 12, 3, 1, BLACK); m.ring(28, 12, 3, 1, BLACK); m.line(23, 12, 25, 12, BLACK);
    float mu[] = { 15, 17, 25, 15, 34, 17, 30, 20, 25, 18, 20, 20 }; m.oPoly(mu, 6, kh); m.rect(19, 20, 12, 3, WHITE); m.line(19, 23, 30, 23, BLACK);   // the grin
    m.oEllipse(25, 6, 15, 3, kh); m.oRect(17, 0, 16, 6, kh); m.line(25, 0, 25, 5, 0xff550000u);
    if (fr) { m.line(14, 26, 2, 4, BLACK, 7); m.line(14, 26, 2, 4, 0xff550000u, 5); } else { m.line(14, 26, 0, 40, BLACK, 7); m.line(14, 26, 0, 40, 0xff550000u, 5); }   // the big stick
    armLine(m, 15, 25, 12, 28, 0xffffbb22u);
}
static void drawDollar(Img& m, int fr) {   // a one-dollar bill flapping like a bird
    m.make(50, 26); int k = fr ? 4 : -4;
    float b[] = { 2, 13.0f + k, 25, 4, 48, 13.0f + k, 25, 22 }; m.oPoly(b, 4, 0xff33ff22u);
    float in[] = { 7, 13.0f + k * 0.8f, 25, 7, 43, 13.0f + k * 0.8f, 25, 19 }; m.poly(in, 4, 0xff00aa00u);
    m.oEllipse(25, 13, 6, 6, WHITE); m.oEllipse(25, 13, 3, 4, 0xff005500u);   // the portrait
    if (g_pf.ok) { text(m, 9, 9 + k / 2, "1", 0xff005500u); text(m, 37, 9 + k / 2, "1", 0xff005500u); }
}
static void drawRocketShip(Img& m, int fr) {   // a moon rocket climbing on a column of fire
    m.make(24, 66);
    float nose[] = { 12, 0, 18, 12, 6, 12 }; m.oPoly(nose, 3, 0xffaa0000u);
    m.oRect(6, 11, 12, 42, WHITE); m.rect(7, 22, 10, 3, BLACK); m.rect(7, 38, 10, 3, BLACK); m.rect(9, 27, 6, 8, 0xff0000bbu);
    float f1[] = { 6, 40, 0, 54, 6, 52 }; m.oPoly(f1, 3, 0xffaa0000u); float f2[] = { 18, 40, 24, 54, 18, 52 }; m.oPoly(f2, 3, 0xffaa0000u);
    m.oRect(8, 52, 8, 3, 0xff555555u);
    float fl[] = { 8, 55, 16, 55, 12, fr ? 66.0f : 61.0f }; m.poly(fl, 3, 0xffff7722u); float fl2[] = { 10, 55, 14, 55, 12, fr ? 62.0f : 59.0f }; m.poly(fl2, 3, 0xffffff44u);
}
static void drawLander(Img& m, int fr) {   // the lunar module: gold foil, spindly legs, a thruster
    m.make(46, 46);
    m.line(10, 26, 2, 40, BLACK, 2); m.line(36, 26, 44, 40, BLACK, 2); m.rect(0, 40, 6, 2, BLACK); m.rect(40, 40, 6, 2, BLACK);
    m.oRect(9, 18, 28, 14, 0xffffbb22u); for (int x = 12; x < 36; x += 5) m.line((float)x, 19, (float)x + 2, 31, 0xffaa5500u);
    float top[] = { 13, 18, 16, 6, 30, 6, 33, 18 }; m.oPoly(top, 4, 0xffaaaaaau);
    m.oRect(17, 9, 5, 5, BLACK); m.oRect(25, 9, 5, 5, BLACK); m.line(23, 6, 23, 1, BLACK); m.oEllipse(23, 1, 3, 1, 0xffaaaaaau);
    m.oRect(19, 32, 8, 4, 0xff555555u);
    if (fr) { float fl[] = { 19, 36, 27, 36, 23, 46 }; m.poly(fl, 3, 0xffff7722u); }
}
static void drawAstro(Img& m, int fr) {   // an astronaut in a white suit, gold visor, flag patch
    m.make(32, 40); u32 s = WHITE;
    m.oRect(20, 12, 8, 16, 0xffaaaaaau);                                                  // backpack
    if (fr) { armLine(m, 10, 16, 2, 8, s); armLine(m, 20, 16, 28, 8, s); } else { armLine(m, 10, 16, 3, 24, s); armLine(m, 20, 16, 27, 24, s); }
    m.oRect(8, 12, 15, 16, s); m.rect(10, 15, 4, 3, 0xffaa0000u); m.rect(10, 15, 2, 1, 0xff0000bbu);   // body, flag patch
    m.oRect(9, 28, 5, 9, s); m.oRect(17, 28, 5, 9, s); m.oRect(8, 36, 7, 3, 0xffaaaaaau); m.oRect(16, 36, 7, 3, 0xffaaaaaau);
    m.oEllipse(14, 7, 8, 7, s); m.oEllipse(12, 7, 5, 4, 0xffffbb22u); m.rect(9, 5, 2, 2, WHITE);  // helmet, gold visor
}
static void drawSnowman(Img& m, int fr) {   // three snowballs, a carrot, a top hat and a scarf
    m.make(36, 56);
    m.oEllipse(18, 44, 13, 11, WHITE); m.oEllipse(18, 26, 10, 9, WHITE); m.oEllipse(18, 12, 8, 7, WHITE);
    for (int i = 0; i < 3; i++) m.disc(18, 22.0f + i * 5, 1.2f, BLACK);
    m.rect(13, 10, 2, 2, BLACK); m.rect(19, 10, 2, 2, BLACK); float car[] = { 15, 13, 5, 14, 15, 15 }; m.oPoly(car, 3, 0xffff7722u);
    m.oRect(10, 17, 17, 3, 0xffaa0000u); m.oRect(22, 18, 4, 9, 0xffaa0000u);              // scarf
    m.oRect(11, 4, 15, 2, BLACK); m.oRect(13, 0, 11, 5, BLACK);                              // hat
    if (fr) { m.line(10, 24, 2, 12, BLACK, 2); m.disc(2, 10, 3, WHITE); } else m.line(10, 24, 1, 30, BLACK, 2);
    m.line(26, 24, 35, 18, BLACK, 2);
}
static void drawGinger(Img& m, int fr) {   // a gingerbread man, mid-sprint
    m.make(28, 36); u32 c = 0xffaa5500u;
    if (fr) { armLine(m, 13, 24, 5, 34, c); armLine(m, 15, 24, 24, 32, c); } else { armLine(m, 13, 24, 8, 34, c); armLine(m, 15, 24, 20, 34, c); }
    m.oRect(8, 13, 12, 13, c); armLine(m, 9, 15, 1, fr ? 10.0f : 20.0f, c); armLine(m, 19, 15, 27, fr ? 20.0f : 10.0f, c);
    m.oEllipse(14, 7, 7, 7, c); m.rect(10, 5, 2, 2, WHITE); m.rect(15, 5, 2, 2, WHITE); m.line(10, 10, 16, 10, WHITE);
    m.disc(14, 17, 1.5f, 0xffaa0000u); m.disc(14, 22, 1.5f, 0xff33ff22u); m.line(9, 13, 19, 13, WHITE);
}
static void drawSleigh(Img& m, int fr) {   // Santa's sleigh with one reindeer out front
    m.make(96, 40);
    m.line(30, 26, 44, 26, BLACK, 2);                                                         // harness
    for (int i = 0; i < 4; i++) { float x = 8.0f + i * 5, k = ((i + fr) & 1) ? 3.0f : -3.0f; m.line(x, 26, x + k, 36, BLACK, 2); }   // reindeer legs
    m.oEllipse(16, 22, 13, 7, 0xffaa5500u); m.oEllipse(4, 14, 5, 4, 0xffaa5500u); m.disc(0, 15, 2.5f, fr ? 0xffff2222u : 0xffaa0000u);   // body, head, nose
    m.line(6, 10, 2, 2, 0xff550000u, 2); m.line(7, 10, 12, 2, 0xff550000u, 2); m.line(4, 5, 8, 4, 0xff550000u);   // antlers
    float sl[] = { 44, 14, 88, 14, 92, 30, 50, 30 }; m.oPoly(sl, 4, 0xffaa0000u); m.line(44, 33, 92, 33, 0xffffbb22u, 2); m.line(44, 33, 42, 28, 0xffffbb22u, 2);   // sleigh + runner
    m.oEllipse(80, 10, 9, 8, 0xff00aa00u); m.line(76, 4, 84, 4, 0xffffbb22u);                // the sack
    m.oRect(56, 6, 14, 10, 0xffaa0000u); m.oEllipse(58, 4, 5, 5, 0xffffee99u); m.oEllipse(57, 8, 5, 4, WHITE); m.oEllipse(60, -1, 6, 3, 0xffaa0000u); m.disc(66, -1, 2, WHITE);   // Santa
    m.line(56, 10, 44, 22, BLACK, 2);
}
static void drawXTree(Img& m, int fr) {   // a decorated Christmas tree in a pot; frame 1 the lights twinkle
    m.make(42, 86);
    for (int t = 0; t < 3; t++) { float y0 = 8.0f + t * 18, w = 9.0f + t * 5; float tr[] = { 21, y0, 21 + w + 5, y0 + 26, 21 - w - 5, y0 + 26 }; m.oPoly(tr, 3, t & 1 ? 0xff005500u : 0xff00aa00u); }
    m.oRect(17, 70, 8, 6, 0xff550000u); m.oRect(10, 75, 22, 10, 0xffaa0000u);
    starPolyImg(m, 21, 7, 7, 3, 0xffffff44u);
    const u32 OC[4] = { 0xffaa0000u, 0xff5555ffu, 0xffffbb22u, WHITE };
    for (int i = 0; i < 12; i++) { int x = 21 + (int)(((i * 37) % 21) - 10) * (i / 4 + 2) / 4, y = 20 + i * 4; if (m.at(x, y)) m.disc((float)x, (float)y, 1.8f, OC[(i + fr) & 3]); }
}
static void drawTurkey(Img& m, int fr) {   // a turkey with a full fan of tail feathers, running for it
    m.make(46, 42); const u32 F[4] = { 0xffaa0000u, 0xffff7722u, 0xffffbb22u, 0xffaa5500u };
    for (int i = 0; i < 7; i++) { float a = -2.6f + i * 0.45f; m.line(30, 20, 30 + cosf(a) * 15, 20 + sinf(a) * 15, BLACK, 7); m.line(30, 20, 30 + cosf(a) * 14, 20 + sinf(a) * 14, F[i & 3], 5); }
    m.line(24, 30, fr ? 20.0f : 26.0f, 40, 0xffff7722u, 2); m.line(28, 30, fr ? 31.0f : 25.0f, 40, 0xffff7722u, 2);
    m.oEllipse(26, 24, 11, 9, 0xff550000u); m.line(17, 20, 10, 8, BLACK, 5); m.line(17, 20, 10, 8, 0xffaa5500u, 3);
    m.oEllipse(9, 7, 5, 5, 0xffaaaaaau); m.rect(7, 5, 2, 2, BLACK); float bk[] = { 4, 6, 0, 8, 4, 9 }; m.oPoly(bk, 3, 0xffffbb22u);
    m.oEllipse(6, 12, 2, 3, 0xffaa0000u);                                                      // wattle
}
static void drawPie(Img& m, int fr) {   // a pumpkin pie with a dollop of cream, spinning like a discus
    m.make(38, 16); float ry = fr ? 4.0f : 5.5f;
    m.oEllipse(19, 9, 17, ry + 1.5f, 0xffaa5500u); m.ellipse(19, 8, 14, ry - 0.5f, 0xffff7722u);
    for (int i = 0; i < 8; i++) { float a = i * 0.785f + fr * 0.4f; m.pset((int)(19 + cosf(a) * 16), (int)(9 + sinf(a) * (ry + 1)), 0xffffbb22u); }
    m.oEllipse(19, 5, 4, 3, WHITE); m.pset(19, 2, WHITE);
}
static void drawCracker(Img& m, int fr) {   // a firecracker with a lit fuse and a bad attitude, on little legs
    m.make(20, 36);
    m.line(10, 6, 12, 1, BLACK, 2); if (fr) { m.rect(11, 0, 3, 2, 0xffffff44u); m.pset(14, 1, 0xffff7722u); } else m.rect(12, 0, 2, 2, 0xffff7722u);
    m.oRect(4, 6, 12, 22, 0xffaa0000u); m.rect(5, 12, 10, 3, WHITE); m.rect(5, 22, 10, 2, 0xffffbb22u);
    m.rect(6, 17, 2, 2, BLACK); m.rect(11, 17, 2, 2, BLACK); m.line(5, 15, 8, 16, BLACK); m.line(14, 15, 11, 16, BLACK);
    m.line(7, 28, fr ? 4.0f : 6.0f, 35, BLACK, 2); m.line(13, 28, fr ? 15.0f : 13.0f, 35, BLACK, 2);
}
static void drawBottle(Img& m, int fr) {   // a bottle rocket: striped tube on a long stick, sparks out the back
    m.make(38, 12);
    m.line(14, 6, 36, 6, 0xffaa5500u, 1.5f);
    float n[] = { 0, 6, 5, 2, 5, 10 }; m.oPoly(n, 3, 0xffff2222u);
    m.oRect(4, 2, 12, 8, WHITE); m.rect(7, 3, 2, 6, 0xff0000bbu); m.rect(11, 3, 2, 6, 0xffaa0000u);
    if (fr) { m.rect(16, 3, 3, 2, 0xffffff44u); m.rect(18, 7, 2, 2, 0xffff7722u); } else { m.rect(17, 5, 3, 2, 0xffff7722u); }
}
static void drawBell(Img& m, int fr) {   // the Liberty Bell on its yoke, crack and all
    m.make(50, 56); u32 br = 0xffaa5500u;
    m.oRect(4, 0, 42, 7, 0xff550000u); m.oRect(22, 6, 6, 6, 0xff555555u);
    float b[] = { 14, 12, 36, 12, 38, 26, 42, 42, 46, 46, 4, 46, 8, 42, 12, 26 }; m.oPoly(b, 8, br);
    m.line(18, 14, 16, 40, 0xffffbb22u, 2); m.rect(6, 41, 38, 3, 0xffffbb22u);
    m.line(28, 46, 30, 38, BLACK); m.line(30, 38, 27, 32, BLACK); m.line(27, 32, 30, 24, BLACK);   // the crack
    m.disc(25.0f + (fr ? 4 : -4), 50, 4, 0xff555555u);                                           // clapper
}
static void drawSam(Img& m, int fr) {   // Uncle Sam: starry top hat, white goatee, pointing at YOU
    m.make(44, 80); u32 coat = 0xff0000bbu;
    m.oRect(15, 56, 6, 16, WHITE); m.oRect(24, 56, 6, 16, WHITE); m.rect(16, 58, 4, 13, 0xffaa0000u); m.rect(25, 58, 4, 13, 0xffaa0000u);
    m.oRect(12, 71, 10, 4, BLACK); m.oRect(23, 71, 10, 4, BLACK);
    float c[] = { 12, 34, 33, 34, 35, 58, 10, 58 }; m.oPoly(c, 4, coat); float sh[] = { 18, 34, 27, 34, 22.5f, 44 }; m.poly(sh, 3, WHITE); m.rect(19, 34, 7, 2, 0xffaa0000u);
    m.oEllipse(22, 25, 7, 8, 0xffffee99u); m.rect(17, 22, 2, 2, BLACK); m.line(15, 20, 19, 21, WHITE, 2);
    float gt[] = { 17, 29, 22, 40, 26, 29 }; m.oPoly(gt, 3, WHITE); m.oEllipse(25, 20, 4, 4, WHITE);   // goatee, white hair
    m.oRect(11, 14, 23, 3, coat); m.oRect(14, 0, 17, 15, WHITE); for (int x = 16; x < 31; x += 4) m.rect(x, 1, 2, 13, 0xffaa0000u);
    m.oRect(14, 9, 17, 4, coat); m.pset(18, 11, WHITE); m.pset(22, 11, WHITE); m.pset(26, 11, WHITE);
    if (fr) { armLine(m, 14, 38, 2, 32, coat); m.oEllipse(1, 32, 2, 2, 0xffffee99u); } else armLine(m, 14, 38, 10, 54, coat);
}
// ---- treasure, sports, Hollywood and the open road
static void drawGold(Img& m, int fr) {   // a gold ingot, stamped, with a glint
    m.make(44, 22);
    float top[] = { 8, 2, 36, 2, 42, 10, 2, 10 }; m.oPoly(top, 4, 0xffffff44u);
    m.oRect(2, 10, 40, 10, 0xffffbb22u); m.line(3, 18, 41, 18, 0xffaa5500u);
    if (g_pf.ok) text(m, 14, 11, "999", 0xffaa5500u);
    int gx = fr ? 30 : 12; m.line((float)gx - 3, 6, (float)gx + 3, 6, WHITE); m.line((float)gx, 3, (float)gx, 9, WHITE);
}
static void drawSilver(Img& m, int fr) {   // a silver dollar, spinning (frame 1 edge-on-ish)
    m.make(28, 28); float rx = fr ? 6.0f : 12.0f;
    m.oEllipse(14, 14, rx, 12, 0xffaaaaaau); m.ellipse(14, 14, rx - 2, 10, WHITE); m.ellipse(14, 14, rx - 4, 8, 0xffaaaaaau);
    if (!fr && g_pf.ok) text(m, 11, 10, "$", 0xff555555u);
}
static void drawFlag(Img& m, int fr) {   // Old Glory on a pole, rippling
    m.make(56, 40);
    m.line(1, 0, 1, 40, BLACK, 3); m.line(1, 0, 1, 40, 0xffaaaaaau, 1); m.disc(1, 1, 2, 0xffffbb22u);
    for (int x = 0; x < 50; x++) { float off = sinf(x * 0.25f + fr * 1.6f) * 2.5f; for (int y = 0; y < 26; y++) {
        int yy = (int)(4 + y + off); u32 c = ((y / 2) & 1) ? WHITE : 0xffaa0000u; if (x < 22 && y < 14) c = ((x + y) % 5 == 0) ? WHITE : 0xff0000bbu; m.pset(4 + x, yy, c); } }
    for (int x = 0; x < 50; x++) { float off = sinf(x * 0.25f + fr * 1.6f) * 2.5f; m.pset(4 + x, (int)(3 + off), BLACK); m.pset(4 + x, (int)(30 + off), BLACK); }
}
static void drawBaseball(Img& m, int fr) {   // a baseball with red stitches, spinning
    m.make(16, 16); m.oEllipse(8, 8, 6.5f, 6.5f, WHITE);
    float o = fr ? 1.5f : -1.5f; for (int i = -2; i <= 2; i++) { m.pset((int)(4 + o + fabsf((float)i) * 0.5f), 8 + i * 2, 0xffaa0000u); m.pset((int)(12 + o - fabsf((float)i) * 0.5f), 8 + i * 2, 0xffaa0000u); }
}
static void drawPitcher(Img& m, int fr) {   // a pitcher in pinstripes and a cap; frame 1 the wind-up
    m.make(42, 60);
    m.oRect(13, 40, 6, 14, WHITE); m.oRect(22, 40, 6, 14, WHITE); m.rect(13, 50, 6, 4, 0xffaa0000u); m.rect(22, 50, 6, 4, 0xffaa0000u);
    m.oRect(10, 53, 10, 4, BLACK); m.oRect(21, 53, 10, 4, BLACK);
    m.oRect(11, 20, 20, 22, WHITE); for (int x = 13; x < 31; x += 3) m.line((float)x, 21, (float)x, 41, 0xffaaaaaau);
    if (g_pf.ok) text(m, 15, 24, "42", 0xff0000bbu);
    m.oEllipse(20, 12, 7, 8, 0xffffee99u); m.rect(15, 11, 2, 2, BLACK); m.line(15, 16, 19, 16, BLACK);
    m.oEllipse(21, 6, 8, 4, 0xff0000bbu); m.rect(8, 7, 8, 3, 0xff0000bbu);                     // cap, bill forward
    if (fr) { armLine(m, 28, 23, 36, 8, WHITE); m.disc(37, 6, 3, WHITE); } else { armLine(m, 13, 23, 6, 32, WHITE); m.oEllipse(5, 33, 5, 4, 0xffaa5500u); }   // ball back / glove
}
static void drawFootball(Img& m, int fr) {   // a pigskin in a spiral
    m.make(30, 18); m.oEllipse(15, 9, 13, 7, 0xffaa5500u);
    m.line(9, 9, 21, 9, WHITE); for (int i = 0; i < 4; i++) m.line(11.0f + i * 3, 7, 11.0f + i * 3, 11, WHITE);
    m.line(fr ? 4.0f : 26.0f, 6, fr ? 5.0f : 25.0f, 12, 0xff550000u);
}
static void drawLinebacker(Img& m, int fr) {   // helmet, face mask, shoulder pads, the works
    m.make(46, 56); u32 jer = 0xffaa0000u;
    for (int i = 0; i < 2; i++) { float x = 15.0f + i * 10, k = ((i + fr) & 1) ? 4.0f : -4.0f; m.line(x, 38, x + k, 52, BLACK, 7); m.line(x, 38, x + k, 51, 0xffffbb22u, 5); m.rect((int)(x + k) - 4, 51, 9, 4, BLACK); }
    m.oEllipse(24, 22, 17, 9, jer); m.oRect(12, 22, 24, 18, jer); if (g_pf.ok) text(m, 17, 26, "54", WHITE);
    m.oEllipse(19, 11, 9, 9, 0xff0000bbu); m.oRect(9, 10, 8, 7, 0xffffee99u); m.rect(11, 11, 2, 2, BLACK);   // helmet, face
    m.line(8, 10, 8, 18, 0xffaaaaaau, 2); m.line(8, 13, 14, 13, 0xffaaaaaau); m.line(8, 16, 14, 16, 0xffaaaaaau);   // face mask
    m.line(22, 3, 26, 3, WHITE, 2);
    armLine(m, 13, 26, 3, fr ? 22.0f : 32.0f, jer);
}
static void drawHolly(Img& m, int fr) {   // the big white letters on a brown hillside, spotlights sweeping
    m.make(200, 38);
    float hill[] = { 0, 38, 30, 22, 80, 16, 130, 18, 170, 24, 200, 38 }; m.oPoly(hill, 6, 0xffaa5500u);
    for (int i = 0; i < 2; i++) { float sx = 40.0f + i * 120, a = (fr ? 0.3f : -0.3f) * (i ? -1 : 1); m.line(sx, 30, sx + sinf(a) * 40, 0, 0xffffff44u, 3); }
    if (g_pf.ok) { text(m, 12, 6, "HOLLYWOOD", BLACK, 2, true); text(m, 10, 4, "HOLLYWOOD", WHITE, 2, true); }
    for (int x = 14; x < 190; x += 20) m.line((float)x, 26, (float)x, 30, 0xff555555u);
}
static void drawApplePie(Img& m, int fr) {   // a lattice-top apple pie in its tin
    m.make(40, 24);
    float tin[] = { 2, 10, 38, 10, 34, 22, 6, 22 }; m.oPoly(tin, 4, 0xffaaaaaau);
    m.oEllipse(20, 10, 18, 6, 0xffffbb22u);
    for (int i = -3; i <= 3; i++) { m.line(20.0f + i * 5 - 3, 5, 20.0f + i * 5 + 3, 15, 0xffaa5500u); m.line(20.0f + i * 5 + 3, 5, 20.0f + i * 5 - 3, 15, 0xffaa5500u); }
    m.rect(12, 9, 3, 2, 0xffaa0000u); m.rect(26, 11, 3, 2, 0xffaa0000u);
    m.rect(13, 15, 2, 2, BLACK); m.rect(24, 15, 2, 2, BLACK); m.line(16, 19, 22, 19 - fr, BLACK);   // a smug face on the tin
}
static void drawPickup(Img& m, int fr) {   // a lifted pickup with a flag on the bed and a dog riding in the back
    m.make(90, 50);
    m.line(70, 22, 70, 2, BLACK, 2); float fl[] = { 70, 2, 84, 4, 70, 10 }; m.poly(fl, 3, 0xffaa0000u); m.rect(70, 2, 6, 4, 0xff0000bbu);   // flag
    m.oRect(4, 22, 80, 14, 0xffaa0000u); m.rect(6, 23, 76, 3, 0xffff7722u);
    float cab[] = { 18, 22, 22, 8, 44, 8, 46, 22 }; m.oPoly(cab, 4, 0xffaa0000u); float w[] = { 21, 21, 24, 11, 34, 11, 34, 21 }; m.oPoly(w, 4, 0xff5555ffu);
    m.oEllipse(58, 18, 6, 5, 0xffaa5500u); m.oEllipse(54, 14, 4, 3, 0xffaa5500u); m.pset(51, 14, BLACK); m.oEllipse(57, 12, 2, 3, 0xff550000u);   // the dog
    m.rect(2, 26, 4, 4, 0xffffff44u); m.oRect(0, 32, 8, 4, 0xffaaaaaau);                       // headlight, bumper
    m.line(16, 36, 16, 40, BLACK, 3); m.line(72, 36, 72, 40, BLACK, 3);                        // lift kit
    m.oEllipse(16, 41, 9, 9, BLACK); m.oEllipse(72, 41, 9, 9, BLACK); m.disc(16, 41, 4, 0xffaaaaaau); m.disc(72, 41, 4, 0xffaaaaaau);
    m.pset(fr ? 14 : 18, 41, BLACK); m.pset(fr ? 70 : 74, 41, BLACK);
}
// ---- the air force, and lunch (all planes face left)
static void drawB2(Img& m, int fr) {   // a flying wing with a sawtooth trailing edge; frame 1 is the stealth ghost
    m.make(104, 24);
    float w[] = { 2, 18, 52, 2, 102, 18, 92, 22, 82, 16, 72, 22, 62, 16, 52, 22, 42, 16, 32, 22, 22, 16, 12, 22 };
    if (fr) { for (int i = 0; i < 12; i++) { int j = (i + 1) % 12; m.line(w[i * 2], w[i * 2 + 1], w[j * 2], w[j * 2 + 1], 0xff005500u); } return; }
    m.oPoly(w, 12, 0xff555555u); m.line(20, 14, 84, 14, 0xffaaaaaau); m.line(46, 8, 58, 8, 0xff000055u, 2);
}
static void drawF22(Img& m, int fr) {   // the Raptor, afterburners lit
    m.make(64, 20);
    float b[] = { 0, 10, 14, 7, 40, 6, 52, 3, 58, 3, 56, 8, 62, 9, 62, 12, 56, 13, 58, 17, 52, 17, 40, 14, 14, 13 }; m.oPoly(b, 13, 0xffaaaaaau);
    float wg[] = { 24, 10, 42, 10, 50, 18, 40, 18 }; m.oPoly(wg, 4, 0xff555555u);
    m.oEllipse(16, 8, 5, 2, 0xffffbb22u);
    m.rect(62, 8, fr ? 2 : 1, 5, 0xffff7722u); m.disc(64, 10, fr ? 2.0f : 1.0f, 0xffffff44u);
}
static void drawF35(Img& m, int fr) {   // the Lightning; frame 1 hovering with lift fan and nozzle swiveled down
    m.make(58, 30);
    float b[] = { 0, 12, 12, 9, 36, 8, 46, 4, 52, 4, 50, 10, 56, 11, 56, 15, 44, 16, 12, 15 }; m.oPoly(b, 10, 0xff555555u);
    float wg[] = { 22, 12, 38, 12, 44, 20, 34, 20 }; m.oPoly(wg, 4, 0xff555555u);
    m.oEllipse(14, 10, 5, 2, 0xffffbb22u);
    if (fr) { m.rect(20, 16, 6, 3, BLACK); m.line(23, 19, 23 + (fr ? 1 : 0), 28, 0xffffff44u, 3); m.rect(48, 15, 5, 5, BLACK); m.line(50, 20, 50, 29, 0xffff7722u, 3); }
    else m.disc(57, 13, 2, 0xffff7722u);
}
static void drawChinook(Img& m, int fr) {   // twin rotors, banana body, back ramp
    m.make(92, 34);
    float r0 = fr ? 40.0f : 26.0f; m.line(14 - r0 * 0.5f, 3, 14 + r0 * 0.5f, 3, BLACK, 2); m.line(76 - r0 * 0.5f, 1, 76 + r0 * 0.5f, 1, BLACK, 2);
    m.rect(12, 3, 4, 6, BLACK); m.rect(74, 2, 4, 8, BLACK);
    float b[] = { 4, 16, 10, 9, 80, 8, 88, 12, 88, 24, 78, 26, 10, 26, 4, 22 }; m.oPoly(b, 8, 0xff005500u);
    m.rect(4, 13, 8, 5, 0xff5555ffu); for (int x = 22; x < 70; x += 10) m.rect(x, 13, 5, 4, BLACK);
    m.oEllipse(26, 29, 3, 3, BLACK); m.oEllipse(66, 29, 3, 3, BLACK);
    m.disc(46, 20, 3, WHITE); m.pset(46, 20, 0xff0000bbu);
}
static void drawSR71(Img& m, int fr) {   // the Blackbird: long, black, flat, a pair of hot nacelles
    m.make(84, 14);
    float b[] = { 0, 7, 20, 5, 50, 4, 74, 2, 82, 3, 82, 11, 74, 12, 50, 10, 20, 9 }; m.oPoly(b, 9, 0xff000055u);
    m.line(22, 7, 72, 7, 0xff555555u); m.line(70, 1, 76, 1, BLACK, 2);
    m.disc(83, 4, fr ? 2.0f : 1.0f, 0xff33ffffu); m.disc(83, 10, fr ? 1.0f : 2.0f, 0xff33ffffu);
}
static void drawCart(Img& m, int fr) {   // a warehouse-club cart heaped with bulk buys
    m.make(52, 48);
    m.oRect(4, 2, 20, 16, WHITE); m.rect(6, 4, 16, 3, 0xff0000bbu); if (g_pf.ok) text(m, 6, 8, "TP", 0xff0000bbu);     // 48-pack of TP
    m.oRect(24, 6, 18, 12, 0xffaa0000u); if (g_pf.ok) text(m, 26, 7, "XL", WHITE);                                      // giant box
    m.oEllipse(14, 18, 6, 4, 0xffffee99u); m.oRect(30, 12, 6, 7, 0xffffbb22u);                                          // rotisserie chicken, mayo jar
    m.oRect(2, 18, 44, 16, 0xffaaaaaau); for (int x = 6; x < 44; x += 5) m.line((float)x, 19, (float)x, 33, 0xff555555u);
    m.line(46, 18, 50, 12, BLACK, 2); m.line(48, 12, 51, 12, 0xffaa0000u, 3);
    if (g_pf.ok) { text(m, 6, 23, "BULK", 0xffaa0000u); }
    m.line(6, 34, 6, 40, BLACK, 2); m.line(42, 34, 42, 40, BLACK, 2); m.line(4, 40, 44, 40, BLACK, 2);
    m.disc(6, 44, 3, BLACK); m.disc(42, 44, 3, BLACK); m.pset(fr ? 5 : 7, 44, 0xffaaaaaau);
}
static void drawChickSand(Img& m, int fr) {   // a fried chicken sandwich: buns flap like a mouth, two pickles for eyes
    m.make(38, 30); float o = fr ? 4.0f : 0;
    m.oEllipse(19, 7 - o * 0.5f, 16, 6, 0xffffbb22u); m.pset(12, 4 - (int)o / 2, 0xffffee99u); m.pset(24, 3 - (int)o / 2, 0xffffee99u);
    m.oEllipse(19, 14, 18, 4, 0xffaa5500u); for (int x = 4; x < 36; x += 4) m.pset(x, 13, 0xffff7722u);
    m.oEllipse(13, 12 - o * 0.5f, 3, 2, 0xff00aa00u); m.oEllipse(25, 12 - o * 0.5f, 3, 2, 0xff00aa00u); m.pset(13, 12 - (int)o / 2, BLACK); m.pset(25, 12 - (int)o / 2, BLACK);
    m.oEllipse(19, 21 + o * 0.3f, 15, 4, 0xffffbb22u);
    m.line(32, 22, 36, 28, BLACK); m.line(6, 22, 2, 28, BLACK);
}
// ---- the cookout and the open road
static void drawGrill(Img& m, int fr) {   // a black kettle grill on legs, lid propped, ribs on, flames licking
    m.make(44, 52);
    m.oEllipse(22, 8, 16, 7, BLACK); m.line(22, 1, 22, 4, 0xffaaaaaau, 2);                   // lid
    m.oEllipse(22, 24, 18, 10, BLACK); m.rect(5, 15, 34, 9, BLACK);                          // bowl
    m.line(5, 16, 39, 16, 0xffaaaaaau); m.oRect(10, 12, 24, 4, 0xff550000u); for (int x = 13; x < 33; x += 4) m.line((float)x, 12, (float)x, 15, 0xffaa5500u);   // ribs on the grate
    for (int i = 0; i < 4; i++) { int fx = 9 + i * 8; m.line((float)fx, 18, (float)fx + (fr ? 1 : -1), 13 - (i & 1) * 2.0f, 0xffff7722u, 2); }
    m.rect(14, 22, 3, 3, 0xffaa0000u); m.rect(27, 22, 3, 3, 0xffaa0000u); m.line(17, 29, 27, 29, 0xffaa0000u);   // glowing coal-eyes and grin
    m.line(10, 32, 6, 46, BLACK, 2); m.line(34, 32, 38, 46, BLACK, 2); m.line(22, 34, 22, 46, BLACK, 2);
    m.disc(6, 47, 3, 0xff555555u); m.disc(38, 47, 3, 0xff555555u);
}
static void drawR66(Img& m, int fr) {   // the US highway shield: white with black border, ROUTE / 66
    m.make(36, 36);
    float sh[] = { 2, 4, 8, 2, 18, 5, 28, 2, 34, 4, 33, 18, 28, 28, 18, 34, 8, 28, 3, 18 }; m.oPoly(sh, 10, WHITE);
    m.line(3, 12, 33, 12, BLACK);
    if (g_pf.ok) { text(m, 7, 4, "US", BLACK); text(m, 8, 14, "66", BLACK, 1, true); }
    m.line(fr ? 6.0f : 30.0f, 35, fr ? 2.0f : 34.0f, 35, 0xffaaaaaau);   // a little dust trail under it
}
static void drawSmore(Img& m, int fr) {   // a marshmallow on a stick: frame 0 toasty, frame 1 on fire
    m.make(24, 48);
    m.line(12, 22, 13, 47, 0xffaa5500u, 2);
    m.oRect(4, 6, 16, 16, fr ? 0xffaa5500u : WHITE); m.rect(5, 18, 14, 3, 0xffffbb22u);
    m.rect(8, 11, 2, 2, BLACK); m.rect(14, 11, 2, 2, BLACK); m.line(9, 16, 15, 16, BLACK);
    if (fr) { for (int i = 0; i < 4; i++) { float x = 6.0f + i * 4; m.line(x, 6, x + 1, 0, 0xffff7722u, 2); } m.line(8, 6, 9, 2, 0xffffff44u); m.line(16, 6, 15, 2, 0xffffff44u); }
}
static void drawPBJ(Img& m, int fr) {   // a sandwich, cut on the diagonal, jelly oozing out
    m.make(36, 32);
    float b[] = { 2, 2, 34, 2, 2, 30 }; m.oPoly(b, 3, 0xffffee99u);
    m.line(4, 4, 30, 4, 0xffaa5500u); m.line(4, 4, 4, 26, 0xffaa5500u);
    m.line(30, 6, 6, 28, 0xffaa5500u, 2); m.line(32, 4, 4, 30, 0xff550000u, 2);
    m.disc(18 + fr, 18, 2, 0xff550000u); m.disc(10, 26 + fr, 2, 0xff550000u);
    m.rect(9, 9, 2, 2, BLACK); m.rect(16, 9, 2, 2, BLACK); m.line(10, 15, 16, 14 - fr, BLACK);
}
static void drawRanch(Img& m, int fr) {   // a squeeze bottle of ranch with a little cartoon face
    m.make(24, 48);
    float cap[] = { 9, 0, 15, 0, 17, 8, 7, 8 }; m.oPoly(cap, 4, 0xff00aa00u);
    m.oRect(4, 8, 16, 36, WHITE); m.oRect(4, 18, 16, 14, 0xff00aa00u);
    if (g_pf.ok) text(m, 5, 20, "RNC", WHITE);
    m.rect(8, 11, 2, 2, BLACK); m.rect(14, 11, 2, 2, BLACK); m.line(9, 15 + fr, 15, 15, BLACK);
    if (fr) { m.line(0, 24, 4, 24, WHITE); }
}
static void drawDogCart(Img& m, int fr) {   // a hot dog stand: striped umbrella, steamer, a giant dog on the sign
    m.make(66, 66);
    float um[] = { 4, 18, 33, 2, 62, 18 }; m.oPoly(um, 3, 0xffffff44u);
    for (int i = 0; i < 4; i++) { float x0 = 4 + i * 14.5f; float u[] = { x0, 18, 33, 2, x0 + 7.25f, 18 }; m.poly(u, 3, 0xffaa0000u); }
    m.line(33, 18, 33, 34, BLACK, 2);
    m.oRect(6, 34, 54, 20, 0xffaaaaaau); m.rect(8, 36, 50, 2, WHITE);
    m.oEllipse(33, 45, 14, 5, 0xffaa5500u); m.oEllipse(33, 43, 12, 3, 0xffaa0000u); m.line(24, 42, 42, 43, 0xffffff44u);   // the sign dog
    m.line(48 + fr * 2.0f, 30, 50 + fr * 2.0f, 24, 0xffaaaaaau);   // steam
    m.disc(16, 58, 6, BLACK); m.disc(16, 58, 3, 0xffaaaaaau); m.disc(50, 58, 6, BLACK); m.disc(50, 58, 3, 0xffaaaaaau);
    m.line(60, 38, 65, 34, BLACK, 2);
}
static void drawPyramid(Img& m, int fr) {   // a giant glass pyramid megastore: steel-gray panels, glowing observation deck at the tip
    m.make(152, 112);
    float p[] = { 76, 2, 150, 110, 2, 110 }; m.oPoly(p, 3, 0xff00aaaau);
    float sh[] = { 76, 2, 150, 110, 76, 110 }; m.poly(sh, 3, 0xff555555u);   // the shady side
    for (int i = 1; i < 8; i++) { float y = 2 + i * 13.5f, hw = (y - 2) * 74 / 108; m.line(76 - hw, y, 76 + hw, y, BLACK); }
    for (int i = -3; i <= 3; i++) m.line(76, 2, 76 + i * 22.0f, 110, BLACK);
    for (int i = 0; i < 5; i++) { int wy = 30 + i * 14; float hw = (wy - 2) * 74 / 108.0f; m.pset((int)(76 - hw * 0.5f), wy + 6, (i + fr) & 1 ? 0xffffff44u : 0xff33ffffu); m.pset((int)(76 - hw * 0.25f), wy + 6, 0xffffff44u); }
    m.oRect(70, 6, 12, 7, 0xffffff44u); m.disc(76, 3, 3, fr ? WHITE : 0xffffbb22u);       // observation deck + beacon
    m.oRect(54, 80, 44, 14, 0xff550000u);                                                  // the sign over the entrance
    if (g_pf.ok) text(m, 59, 81, "BAIT", 0xffffbb22u, 1, true);
    m.oRect(64, 96, 24, 14, 0xff5555ffu); m.line(76, 96, 76, 110, BLACK);
}
static void drawBass(Img& m, int fr) {   // a largemouth bass, flopping (faces left)
    m.make(32, 18); float t = fr ? 3.0f : -3.0f;
    float tail[] = { 24, 9, 31, 3 + t, 31, 15 + t }; m.oPoly(tail, 3, 0xff005500u);
    m.oEllipse(14, 9, 12, 6, 0xff00aa00u); m.ellipse(14, 11, 10, 3, 0xffaaaaaau);
    m.line(6, 7, 22, 9, 0xff005500u);
    m.oEllipse(4, 10, 3, 3, BLACK); m.rect(2, 10, 3, 2, 0xffaa0000u);   // big open mouth
    m.disc(8, 6, 2, WHITE); m.pset(8, 6, BLACK);
    float fin[] = { 10, 3, 18, 0, 20, 4 }; m.oPoly(fin, 3, 0xff005500u);
}
static void drawBadge(Img& m) {
    m.make(28, 28); m.oEllipse(14, 14, 12, 12, C_BLUE); m.ring(14, 14, 12, 2, WHITE);
    float st[20]; for (int i = 0; i < 10; i++) { float a = -PI / 2 + i * PI / 5, r = (i & 1) ? 3.6f : 8.5f; st[i * 2] = 14 + cosf(a) * r; st[i * 2 + 1] = 14.5f + sinf(a) * r; } m.poly(st, 10, WHITE);
}

// ---------------------------------------------------------------- the roster (roster.h): one sprite each, 2 frames, facing left
namespace rc { static const u32 K = 0xff000000u, W = 0xffffffffu, DG = 0xff555555u, LG = 0xffaaaaaau, SK = 0xffffee99u, MR = 0xff550000u, RD = 0xffaa0000u, BR = 0xffaa5500u,
    OR = 0xffff7722u, GD = 0xffffbb22u, DGR = 0xff005500u, LM = 0xff33ff22u, YL = 0xffffff44u, NV = 0xff000055u, BL = 0xff0000bbu, LB = 0xff5555ffu, TL = 0xff00aaaau, CY = 0xff33ffffu;
static void eyes(Img& m, int x, int y, int gap = 5) { m.rect(x, y, 2, 2, K); m.rect(x + gap, y, 2, 2, K); }
static void wheel(Img& m, float x, float y, float r, int fr) { m.disc(x, y, r, K); m.disc(x, y, r * 0.5f, LG); m.pset((int)(x + (fr ? 1 : -1) * r * 0.7f), (int)y, DG); }
static void sp_LUMBER(Img& m, int fr) {   // plaid, beard, axe overhead
    m.make(36, 60);
    m.oRect(11, 40, 7, 15, BL); m.oRect(19, 40, 7, 15, BL); m.oRect(9, 54, 10, 5, K); m.oRect(18, 54, 10, 5, K);
    m.oRect(9, 20, 20, 22, RD); for (int y = 24; y < 41; y += 5) m.line(10, (float)y, 28, (float)y, K); for (int x = 13; x < 28; x += 5) m.line((float)x, 21, (float)x, 41, K);
    m.oEllipse(18, 12, 7, 8, SK); m.oEllipse(16, 17, 7, 5, BR); eyes(m, 13, 9, 5); m.oRect(10, 2, 15, 5, RD); m.rect(15, 0, 5, 2, W);
    float hx = fr ? 4.0f : 2.0f, hy = fr ? 2.0f : 10.0f; armLine(m, 10, 24, hx + 2, hy + 6, RD); m.line(hx, hy, hx + 8, hy + 16, BR, 2);
    float ax[] = { hx - 4, hy - 2, hx + 4, hy - 4, hx + 3, hy + 5, hx - 3, hy + 6 }; m.oPoly(ax, 4, LG);
}
static void sp_WBOMB(Img& m, int fr) {   // round black bomb, little legs, lit fuse
    m.make(28, 36);
    m.oEllipse(14, 16, 12, 12, 0xff202020u); m.ellipse(9, 11, 3, 2, DG); m.rect(11, 3, 6, 4, DG);
    m.line(14, 3, 18, 0, BR, 2); m.disc(19, 0, 2, fr ? YL : OR);
    m.rect(6, 13, 4, 4, W); m.rect(14, 13, 4, 4, W); m.rect(6, 14, 2, 2, K); m.rect(14, 14, 2, 2, K); m.line(8, 21, 16, 22, W);
    float k = fr ? 3.0f : -3.0f; m.line(10, 27, 10 + k, 33, K, 2); m.line(18, 27, 18 - k, 33, K, 2); m.oRect((int)(6 + k), 32, 7, 3, RD); m.oRect((int)(15 - k), 32, 7, 3, RD);
}
static void sp_KANGA(Img& m, int fr) {   // headband, red gloves, big feet; frame 1 a flying kick
    m.make(40, 56);
    m.oEllipse(22, 30, 10, 14, BR); m.oEllipse(22, 33, 6, 9, SK);
    float tail[] = { 30, 38, 39, 52, 34, 53 }; m.oPoly(tail, 3, BR);
    if (fr) { m.line(18, 42, 4, 46, BR, 5); m.oEllipse(3, 46, 4, 3, BR); m.line(25, 42, 28, 54, BR, 4); }
    else { m.line(18, 42, 16, 53, BR, 4); m.line(25, 42, 26, 53, BR, 4); m.oEllipse(13, 54, 6, 2, BR); m.oEllipse(24, 54, 6, 2, BR); }
    m.oEllipse(14, 12, 8, 7, BR); m.oEllipse(7, 15, 5, 3, BR); m.pset(3, 14, K); m.rect(10, 9, 2, 2, K);
    float e1[] = { 16, 6, 18, -2, 21, 6 }; m.oPoly(e1, 3, BR); float e2[] = { 20, 7, 24, 0, 25, 8 }; m.oPoly(e2, 3, BR);
    m.rect(8, 7, 14, 3, RD); m.line(22, 8, 27, 12, RD, 2);
    m.oEllipse(fr ? 6.0f : 10.0f, 24, 5, 4, RD); m.oEllipse(16, 26, 4, 4, RD);
}
static void sp_MOWER(Img& m, int fr) {   // a red riding mower with a seat and a steering wheel
    m.make(52, 40);
    m.oRect(4, 18, 44, 12, RD); m.rect(6, 19, 40, 3, OR); m.oRect(2, 28, 34, 4, DG);
    m.oRect(32, 8, 10, 11, K); m.rect(33, 9, 8, 4, DG); m.line(14, 18, 18, 8, K, 2); m.line(13, 8, 21, 8, K, 2);
    wheel(m, 10, 33, 5, fr); wheel(m, 40, 31, 8, fr);
    for (int i = 0; i < 3; i++) m.pset(1 - fr + i * 2, 30 + (i & 1), LM);
}
static void sp_GNOME(Img& m, int fr) {   // pointy red hat, white beard, blue coat
    m.make(22, 30);
    float hat[] = { 11, 0, 18, 11, 4, 11 }; m.oPoly(hat, 3, RD);
    m.oEllipse(11, 13, 6, 4, SK); m.rect(8, 12, 2, 2, K); m.disc(7, 15, 2, 0xffffaaaau);
    float b[] = { 5, 14, 17, 14, 11, 23 }; m.oPoly(b, 3, W);
    m.oRect(5, 18, 12, 7, BL); m.oRect(fr ? 4 : 6, 25, 5, 4, BR); m.oRect(fr ? 13 : 11, 25, 5, 4, BR);
}
static void sp_FLAMINGO(Img& m, int fr) {   // plastic flamingo on a wire leg
    m.make(24, 48);
    m.line(14, 30, 14, 47, K); m.line(14, 38, 17, 34, K);
    m.oEllipse(14, 24, 8, 6, OR); m.line(10, 22, 6, 8, OR, 3); m.oEllipse(6, 6, 4, 3, OR); m.rect(4, 5, 2, 2, K);
    float bk[] = { 2, 6, -1, 10, 3, 9 }; m.oPoly(bk, 3, K); m.line(16, 22, 22, 20 + fr * 2.0f, OR, 2);
}
static void sp_MAILBOX(Img& m, int fr) {   // a blue street mailbox on stubby legs
    m.make(28, 44);
    m.oRect(3, 12, 22, 24, BL); m.oEllipse(14, 12, 11, 7, BL); m.rect(4, 12, 20, 6, BL);
    m.oRect(6, 14, 16, 3, DG); if (g_pf.ok) text(m, 6, 22, "USA", W);
    m.rect(8, fr ? 14 : 15, 12, 2, K); eyes(m, 9, 30, 8);
    m.oRect(5, 36, 4, 6, K); m.oRect(19, 36, 4, 6, K);
}
static void sp_JUKEBOX(Img& m, int fr) {   // an arched diner jukebox with bubble tubes
    m.make(40, 56);
    m.oRect(2, 16, 36, 38, BR); m.oEllipse(20, 16, 18, 14, BR); m.rect(3, 16, 34, 6, BR);
    m.oEllipse(20, 16, 13, 10, fr ? YL : OR); m.oRect(8, 26, 24, 10, LB); for (int x = 10; x < 31; x += 4) m.rect(x, 28, 2, 6, W);
    m.line(5, 14, 5, 52, fr ? CY : YL, 2); m.line(35, 14, 35, 52, fr ? YL : CY, 2);
    m.oRect(10, 40, 20, 10, DG); for (int x = 12; x < 29; x += 3) m.line((float)x, 41, (float)x, 49, K);
}
static void sp_MUSCLE(Img& m, int fr) {   // a red fastback with racing stripes and a blower
    m.make(68, 28);
    float b[] = { 2, 16, 8, 12, 22, 11, 30, 4, 46, 4, 54, 11, 66, 12, 66, 22, 2, 22 }; m.oPoly(b, 9, RD);
    m.line(4, 15, 64, 15, W, 2); m.line(4, 18, 64, 18, W, 1);
    float w[] = { 32, 6, 44, 6, 48, 11, 30, 11 }; m.oPoly(w, 4, LB);
    m.oRect(16, 6, 8, 6, LG); m.rect(1, 17, 3, 3, YL);
    wheel(m, 14, 22, 6, fr); wheel(m, 54, 22, 6, fr);
    m.line(66, 20, 68, 20, LG); if (fr) m.disc(67, 22, 2, DG);
}
static void sp_BIGRIG(Img& m, int fr) {   // cab facing left, long trailer, chrome stacks
    m.make(116, 56);
    m.oRect(30, 4, 84, 38, W); m.rect(32, 6, 80, 4, LG); if (g_pf.ok) { text(m, 50, 18, "HAULIN'", RD, 1, true); }
    m.oRect(4, 18, 28, 24, RD); float c[] = { 8, 18, 12, 8, 30, 8, 30, 18 }; m.oPoly(c, 4, RD); m.oRect(12, 10, 10, 8, LB);
    m.line(28, 2, 28, 18, LG, 3); m.rect(27, 0, 3, 3, DG); m.rect(1, 30, 4, 5, YL); m.oRect(0, 38, 12, 4, LG);
    wheel(m, 12, 46, 7, fr); wheel(m, 34, 46, 7, fr); wheel(m, 90, 46, 7, fr); wheel(m, 106, 46, 7, fr);
}
static void sp_CORNDOG(Img& m, int fr) {
    m.make(32, 16);
    m.line(20, 8, 31, 8 + (fr ? 2 : -2), BR, 2); m.oEllipse(12, 8, 11, 6, GD); m.ellipse(9, 6, 4, 2, YL); eyes(m, 5, 6, 5); m.line(6, 11, 10, 11, K);
}
static void sp_DONUTS(Img& m, int fr) {   // an open pink-lidded box of donuts
    m.make(40, 24);
    m.oRect(2, 10, 36, 12, W); float lid[] = { 2, 10, 38, 10, 34, fr ? 0.0f : 2.0f, 6, fr ? 0.0f : 2.0f }; m.oPoly(lid, 4, OR);
    u32 ic[3] = { OR, BR, W }; for (int i = 0; i < 3; i++) { float x = 9.0f + i * 11; m.oEllipse(x, 14, 5, 4, GD); m.ellipse(x, 13, 4, 3, ic[i]); m.disc(x, 14, 1.5f, W); m.pset((int)x - 2, 12, LB); m.pset((int)x + 2, 13, LM); }
}
static void sp_POPCORN(Img& m, int fr) {   // striped bucket overflowing
    m.make(32, 40);
    float b[] = { 4, 12, 28, 12, 24, 38, 8, 38 }; m.oPoly(b, 4, W); for (int i = 0; i < 3; i++) { float x = 8.0f + i * 7; float s[] = { x, 12, x + 3, 12, x + 2, 38, x - 1, 38 }; m.poly(s, 4, RD); }
    for (int i = 0; i < 9; i++) m.oEllipse(6.0f + (i % 5) * 5 + (i / 5) * 2, 9.0f - (i / 5) * 4 - ((i + fr) & 1), 3, 3, i % 3 ? W : YL);
    eyes(m, 11, 22, 7); m.line(12, 29, 19, 29, K);
}
static void sp_SHAKE(Img& m, int fr) {   // tall glass, whipped cream, cherry, striped straw
    m.make(24, 44);
    float g[] = { 3, 14, 21, 14, 17, 40, 7, 40 }; m.oPoly(g, 4, 0xffffaaaau); m.oRect(6, 40, 12, 3, LG);
    m.oEllipse(12, 12, 9, 5, W); m.oEllipse(12, 7, 6, 4, W); m.disc(12, 3, 3, RD); m.line(12, 1, 14, -2, DGR);
    m.line(16, 10, 21, 0, W, 2); m.line(17, 8, 20, 2, RD);
    eyes(m, 8, 22, 6); m.line(9, 28 + fr, 15, 28, K);
}
static void sp_PIZZA(Img& m, int fr) {   // a slice pointing left, crust on the right
    m.make(32, 32);
    float s[] = { 2, 16, 28, 2, 28, 30 }; m.oPoly(s, 3, GD); m.oRect(26, 2, 5, 28, BR);
    m.disc(16, 12, 3, RD); m.disc(20, 21, 3, RD); m.disc(12, 18, 2.5f, RD); m.line(6, 17, 6, 22 + fr * 2.0f, YL, 2);
    eyes(m, 17, 15, 5);
}
static void sp_PANCAKE(Img& m, int fr) {   // a tall stack, butter pat, syrup drips
    m.make(36, 36);
    for (int i = 0; i < 5; i++) m.oEllipse(18, 30.0f - i * 5, 16, 4, i & 1 ? GD : BR);
    m.oRect(14, 5, 8, 5, YL); m.line(6, 12, 6, 20 + fr * 2.0f, MR, 2); m.line(30, 12, 30, 18 + (1 - fr) * 2.0f, MR, 2); m.oEllipse(18, 10, 14, 3, MR);
    eyes(m, 12, 20, 8); m.line(14, 26, 20, 26, K);
}
static void sp_BOWLING(Img& m, int fr) {
    m.make(26, 26); m.oEllipse(13, 13, 11, 11, NV); m.ellipse(9, 8, 3, 2, LB);
    float a = fr ? 0.9f : 0.0f; for (int i = 0; i < 3; i++) m.disc(13 + cosf(a + i * 0.6f) * 5, 13 + sinf(a + i * 0.6f) * 5, 1.6f, K);
}
static void sp_TUMBLE(Img& m, int fr) {
    m.make(28, 28); float a0 = fr ? 0.4f : 0.0f;
    for (int i = 0; i < 9; i++) { float a = a0 + i * 0.7f; m.line(14 + cosf(a) * 11, 14 + sinf(a) * 11, 14 + cosf(a + 2.4f) * 11, 14 + sinf(a + 2.4f) * 11, BR, 1); }
    m.ring(14, 14, 11, 1, BR); m.ring(14, 14, 6, 1, MR);
}
static void sp_CACTUS(Img& m, int fr) {   // a saguaro with arms
    m.make(32, 64);
    m.oRect(11, 4, 10, 60, DGR); m.oEllipse(16, 5, 5, 4, DGR);
    m.oRect(2, 20, 6, 18, DGR); m.oRect(2, 34, 10, 6, DGR); m.oRect(24, 12, 6, 16, DGR); m.oRect(20, 24, 10, 6, DGR);
    for (int y = 8; y < 60; y += 6) { m.pset(10, y, W); m.pset(21, y + 3, W); }
    eyes(m, 13, 16, 4); m.line(14, 22, 18, 22, K); if (fr) m.disc(16, 2, 2, OR);
}
static void sp_RATTLER(Img& m, int fr) {   // coiled S, rattle on the tail, tongue out
    m.make(40, 18);
    for (int x = 4; x < 36; x++) { float y = 9 + sinf(x * 0.35f + fr * 1.5f) * 4; m.disc((float)x, y, 3, x & 4 ? BR : GD); }
    m.oEllipse(4, 9 + sinf(4 * 0.35f + fr * 1.5f) * 4, 4, 3, BR); m.pset(3, 8, K); m.line(0, 10, -2, 12, RD);
    for (int i = 0; i < 3; i++) m.oEllipse(36.0f + i * 1.5f, 9 + sinf(36 * 0.35f + fr * 1.5f) * 4, 1.5f, 2, SK);
}
static void sp_ARMADILLO(Img& m, int fr) {   // curled into a ball
    m.make(26, 22);
    m.oEllipse(13, 11, 11, 9, LG); for (int i = -2; i <= 2; i++) m.line(13.0f + i * 4, 3, 13.0f + i * 4 + (fr ? 2 : -2), 19, DG);
    m.oEllipse(4, 12, 3, 3, SK); m.pset(3, 11, K);
}
static void sp_RACCOON(Img& m, int fr) {   // bandit mask, ringed tail
    m.make(34, 28);
    m.oEllipse(16, 16, 10, 7, DG); for (int i = 0; i < 3; i++) m.oEllipse(28.0f + i * 2, 12.0f - i * 3, 3, 3, i & 1 ? K : LG);
    m.oEllipse(8, 10, 7, 6, LG); m.rect(3, 8, 10, 3, K); m.rect(4, 9, 2, 1, W); m.rect(9, 9, 2, 1, W); m.disc(2, 12, 1.5f, K);
    m.oEllipse(5, 4, 2, 3, DG); m.oEllipse(11, 4, 2, 3, DG);
    for (int i = 0; i < 2; i++) m.line(12.0f + i * 8, 22, 12.0f + i * 8 + (fr ? 2 : -2), 27, K, 2);
}
static void sp_SKUNK(Img& m, int fr) {
    m.make(34, 28);
    m.oEllipse(16, 17, 10, 7, 0xff202020u); m.line(8, 13, 24, 13, W, 2);
    float t[] = { 24, 16, 30, 2, 34, 6, 30, 20 }; m.oPoly(t, 4, 0xff202020u); m.line(27, 14, 31, 4, W, 2);
    m.oEllipse(7, 13, 6, 5, 0xff202020u); m.line(6, 8, 6, 12, W); m.pset(3, 12, W); m.disc(1, 15, 1.5f, K);
    for (int i = 0; i < 2; i++) m.line(12.0f + i * 8, 22, 12.0f + i * 8 + (fr ? 2 : -2), 27, K, 2);
    if (fr) { m.disc(33, 2, 2, LM); }
}
static void sp_GATOR(Img& m, int fr) {   // long, low, jaws open on frame 1
    m.make(64, 22);
    m.oEllipse(36, 13, 22, 6, DGR); float t[] = { 54, 10, 64, 14, 54, 16 }; m.oPoly(t, 3, DGR);
    for (int x = 22; x < 54; x += 4) m.pset(x, 7, LM);
    float jt[] = { 2, fr ? 2.0f : 9.0f, 20, 8, 20, 12 }; m.oPoly(jt, 3, DGR); float jb[] = { 2, fr ? 16.0f : 12.0f, 20, 12, 20, 16 }; m.oPoly(jb, 3, DGR);
    for (int x = 5; x < 19; x += 3) { m.pset(x, fr ? 6 + (19 - x) / 6 : 10, W); }
    m.oEllipse(18, 6, 3, 2, DGR); m.pset(18, 5, YL);
    m.line(26, 18, 24, 21, DGR, 3); m.line(46, 18, 48, 21, DGR, 3);
}
static void sp_BISON(Img& m, int fr) {   // shaggy hump, horns, head down
    m.make(56, 48);
    m.oEllipse(32, 24, 20, 14, BR); m.oEllipse(22, 18, 14, 14, MR); for (int i = 0; i < 6; i++) m.pset(14 + i * 4, 10 + (i & 1) * 3, BR);
    m.oEllipse(10, 28, 8, 8, MR); m.line(6, 21, 2, 16, W, 2); m.line(14, 21, 16, 16, W, 2); m.rect(5, 26, 2, 2, K); m.oEllipse(8, 36, 4, 4, MR);
    for (int i = 0; i < 4; i++) { float x = 18.0f + i * 9, k = ((i + fr) & 1) ? 3.0f : -3.0f; m.line(x, 34, x + k, 46, MR, 4); }
    m.line(52, 22, 55, 32, MR, 2);
}
static void sp_SKEETER(Img& m, int fr) {
    m.make(16, 12);
    m.line(4, 6, 14, 7, DG, 2); m.disc(4, 6, 2.5f, DG); m.line(0, 7, 3, 6, K); m.pset(3, 5, RD);
    float w = fr ? 0.0f : 4.0f; m.oEllipse(8, 3 + w * 0.3f, 3, 2, 0xffd0d0d0u); m.oEllipse(11, 3 + w * 0.3f, 3, 2, 0xffd0d0d0u);
    for (int i = 0; i < 3; i++) m.line(6.0f + i * 3, 8, 5.0f + i * 3, 11, K);
}
static void sp_HYDRANT(Img& m, int fr) {
    m.make(24, 36);
    m.oRect(5, 10, 14, 22, RD); m.oEllipse(12, 10, 7, 5, RD); m.oRect(10, 2, 4, 4, RD); m.oRect(2, 32, 20, 4, RD);
    m.oRect(0, 16, 5, 6, RD); m.oRect(19, 16, 5, 6, RD); m.oRect(9, 18, 6, 6, LG);
    eyes(m, 8, 12, 6); if (fr) m.disc(0, 19, 2, CY);
}
static void sp_VENDING(Img& m, int fr) {   // a tall machine with a glass front and a coin slot
    m.make(36, 60);
    m.oRect(2, 2, 32, 56, BL); m.oRect(5, 5, 18, 38, LB);
    for (int r = 0; r < 4; r++) for (int c = 0; c < 3; c++) m.oRect(7 + c * 6, 8 + r * 9, 4, 6, (r + c) & 1 ? RD : GD);
    m.oRect(25, 8, 6, 14, LG); m.rect(27, 10, 2, 5, K); m.rect(26, 26, 4, 4, fr ? YL : DG);
    m.oRect(6, 46, 16, 7, K); if (g_pf.ok) text(m, 24, 44, "$", W);
}
static void sp_SLOTS(Img& m, int fr) {   // three reels, a lever, a light on top
    m.make(36, 56);
    m.oRect(2, 10, 28, 44, GD); m.oEllipse(16, 10, 14, 6, RD); m.disc(16, 4, 3, fr ? YL : W);
    m.oRect(5, 20, 22, 12, W); for (int i = 0; i < 3; i++) { m.line(5.0f + i * 7.33f, 20, 5.0f + i * 7.33f, 32, K); if (g_pf.ok) text(m, 6 + i * 7, 22, fr ? "7" : "$", RD); }
    m.line(31, fr ? 30.0f : 16.0f, 33, 34, LG, 2); m.disc(33, fr ? 30.0f : 14.0f, 3, RD); m.line(30, 34, 33, 34, LG, 2);
    m.oRect(8, 40, 16, 8, DG); m.rect(10, 44, 12, 2, K);
}
static void sp_RUSHMORE(Img& m, int fr) {   // a granite mountain with four great faces
    m.make(184, 68);
    float mt[] = { 0, 68, 14, 24, 40, 8, 90, 2, 140, 6, 170, 22, 184, 68 }; m.oPoly(mt, 7, LG);
    for (int i = 0; i < 4; i++) { float x = 34.0f + i * 38, y = 32.0f + (i == 3 ? 4 : 0); m.oEllipse(x, y, 13, 17, 0xffc8c8c8u);
        m.rect((int)x - 7, (int)y - 6, 4, 3, fr ? RD : DG); m.rect((int)x + 3, (int)y - 6, 4, 3, fr ? RD : DG); m.line(x, y - 2, x - 1, y + 6, DG); m.line(x - 5, y + 10, x + 5, y + 10, DG);
        if (i == 0) m.oEllipse(x, y - 14, 12, 5, 0xffc8c8c8u); if (i == 3) m.line(x - 6, y + 3, x + 6, y + 3, DG, 2); }
    for (int x = 4; x < 180; x += 9) m.pset(x, 62 - (x % 5), DG);
}
static void sp_SCARECROW(Img& m, int fr) {   // straw hat, patched overalls, arms on a pole
    m.make(40, 60);
    m.line(20, 20, 20, 60, BR, 3); m.line(2, 26, 38, 26, BR, 3);
    m.oRect(12, 24, 16, 22, BL); m.rect(16, 30, 5, 5, RD); m.rect(13, 24, 3, 10, BL);
    for (int i = 0; i < 3; i++) { m.line(2, 26, (float)(i * 2), 31.0f + i, GD); m.line(38, 26, 38.0f + i - 1, 31.0f + i + fr, GD); }
    m.oEllipse(20, 15, 7, 8, SK); eyes(m, 16, 12, 6); m.line(16, 19, 24, 19, K); m.pset(18, 20, K); m.pset(22, 20, K);
    m.oEllipse(20, 7, 14, 3, GD); m.oRect(14, 0, 12, 7, GD); m.rect(14, 5, 12, 2, RD);
}
static void sp_TRACTOR(Img& m, int fr) {   // a lime-green farm tractor, big back wheel
    m.make(56, 48);
    m.oRect(4, 22, 30, 14, LM); m.oRect(8, 16, 18, 8, LM); m.rect(2, 26, 4, 4, YL);
    m.oRect(30, 4, 18, 22, LM); m.oRect(33, 7, 12, 10, LB); m.line(12, 16, 12, 6, K, 3); if (fr) m.disc(12, 3, 2, LG);
    wheel(m, 12, 40, 7, fr); m.disc(42, 34, 13, K); m.disc(42, 34, 7, GD); for (int i = 0; i < 6; i++) { float a = i * 1.047f + fr * 0.5f; m.pset((int)(42 + cosf(a) * 11), (int)(34 + sinf(a) * 11), DG); }
}
static void sp_HAYBALE(Img& m, int fr) {   // a round bale, rolling
    m.make(32, 28);
    m.oEllipse(16, 14, 14, 12, GD); m.ring(16, 14, 8, 1, BR); m.ring(16, 14, 4, 1, BR);
    float a = fr ? 0.8f : 0.0f; m.line(16 + cosf(a) * 13, 14 + sinf(a) * 11, 16 - cosf(a) * 13, 14 - sinf(a) * 11, RD);
}
static void sp_PIG(Img& m, int fr) {   // a prize pig wearing its ribbon
    m.make(36, 28);
    m.oEllipse(19, 14, 14, 9, SK); m.oEllipse(6, 12, 6, 6, SK); m.oEllipse(1, 13, 2, 3, 0xffffaaaau); m.pset(1, 12, K); m.pset(1, 14, K);
    m.rect(5, 9, 2, 2, K); float ear[] = { 6, 6, 9, 1, 11, 7 }; m.oPoly(ear, 3, SK);
    m.line(33, 12, 35, 10 + fr * 2.0f, SK); m.disc(18, 14, 3, BL); m.line(17, 16, 15, 21, BL, 2); m.line(19, 16, 21, 21, BL, 2);
    for (int i = 0; i < 4; i++) { float x = 9.0f + i * 7; m.line(x, 21, x + (((i + fr) & 1) ? 1 : -1), 27, SK, 3); }
}
static void sp_RIBBON(Img& m, int fr) {   // a blue rosette with tails
    m.make(28, 40);
    m.line(10, 24, 6, 39, BL, 4); m.line(18, 24, 22, 39, BL, 4);
    for (int i = 0; i < 12; i++) { float a = i * 0.5236f + fr * 0.2f; m.disc(14 + cosf(a) * 9, 14 + sinf(a) * 9, 4, BL); }
    m.disc(14, 14, 7, GD); if (g_pf.ok) text(m, 12, 9, "1", BL, 1, true);
}
static void sp_FERRIS(Img& m, int fr) {   // a big wheel on an A-frame, gondolas swinging
    m.make(96, 96);
    m.line(48, 46, 20, 95, DG, 3); m.line(48, 46, 76, 95, DG, 3); m.line(20, 95, 76, 95, DG, 3);
    m.ring(48, 46, 42, 2, LG); m.ring(48, 46, 30, 1, LG);
    float a0 = fr ? 0.2f : 0.0f; u32 gc[4] = { RD, GD, LB, LM };
    for (int i = 0; i < 8; i++) { float a = a0 + i * 0.7854f; float x = 48 + cosf(a) * 42, y = 46 + sinf(a) * 42; m.line(48, 46, x, y, LG); m.oRect((int)x - 4, (int)y, 9, 7, gc[i & 3]); }
    m.disc(48, 46, 4, DG);
}
static void sp_COASTER(Img& m, int fr) {   // a red coaster car with riders' arms up
    m.make(48, 28);
    float b[] = { 2, 10, 46, 10, 42, 22, 6, 22 }; m.oPoly(b, 4, RD); m.line(4, 13, 44, 13, GD, 2);
    for (int i = 0; i < 2; i++) { float x = 16.0f + i * 16; m.oEllipse(x, 6, 4, 4, SK); m.line(x - 3, 4, x - 5, fr ? -2.0f : 0.0f, SK, 2); m.line(x + 3, 4, x + 5, fr ? 0.0f : -2.0f, SK, 2); }
    wheel(m, 12, 24, 3, fr); wheel(m, 36, 24, 3, fr);
}
static void sp_COTTON(Img& m, int fr) {   // a fluffy cloud on a paper cone
    m.make(24, 40);
    float c[] = { 8, 20, 16, 20, 12, 39 }; m.oPoly(c, 3, W);
    for (int i = 0; i < 7; i++) m.oEllipse(6.0f + (i % 3) * 6, 8.0f + (i / 3) * 5 + ((i + fr) & 1), 5, 5, i & 1 ? CY : LB);
}
static void sp_BRONCO(Img& m, int fr) {   // a bucking horse, saddle empty
    m.make(48, 48);
    float tilt = fr ? 6.0f : -6.0f;
    m.oEllipse(26, 22, 15, 9, BR); m.oRect(20, 12, 10, 5, MR);
    m.line(14, 18 - tilt * 0.5f, 6, 8 - tilt, BR, 6); m.oEllipse(5, 6 - tilt, 5, 4, BR); m.pset(3, 5 - (int)tilt, K); m.line(9, 3 - tilt, 13, 12 - tilt, K, 2);
    m.line(40, 18, 46, 26 + tilt * 0.3f, K, 2);
    m.line(16, 28, 12 + tilt * 0.4f, 44, BR, 3); m.line(22, 30, 20, 45, BR, 3); m.line(32, 29, 36 - tilt * 0.4f, 44, BR, 3); m.line(37, 27, 44, 38 + tilt, BR, 3);
}
static void sp_TORNADO(Img& m, int fr) {   // a gray funnel, debris swirling
    m.make(48, 84);
    for (int i = 0; i < 14; i++) { float y = 4.0f + i * 5.6f, w = 22 - i * 1.4f, x = 24 + sinf(i * 0.7f + fr * 1.2f) * (i * 0.5f); m.oEllipse(x, y, w, 4, i & 1 ? LG : DG); }
    m.rect(fr ? 6 : 38, 20, 4, 3, BR); m.rect(fr ? 36 : 10, 40, 3, 3, LG);
}
static void sp_COW(Img& m, int fr) {   // a Holstein, legs splayed, very surprised
    m.make(36, 28);
    m.oEllipse(19, 14, 13, 8, W); m.oEllipse(14, 12, 4, 3, K); m.oEllipse(24, 16, 4, 3, K);
    m.oEllipse(5, 10, 5, 5, W); m.oEllipse(3, 14, 4, 3, 0xffffaaaau); m.disc(4, 8, 2, W); m.pset(4, 8, K); m.line(4, 4, 2, 1, LG); m.line(8, 5, 10, 2, LG);
    float k = fr ? 4.0f : -4.0f; for (int i = 0; i < 4; i++) { float x = 10.0f + i * 6; m.line(x, 20, x + (i & 1 ? k : -k), 27, W, 3); }
    m.line(32, 12, 35, 6, K);
}
static void sp_GUITAR(Img& m, int fr) {   // a red flying-V, neck pointing left
    m.make(48, 24);
    float v[] = { 22, 12, 46, 2, 46, 8, 32, 12, 46, 16, 46, 22 }; m.oPoly(v, 6, RD);
    m.oRect(2, 10, 22, 4, BR); m.oRect(0, 9, 4, 6, K); for (int x = 6; x < 22; x += 4) m.pset(x, 11, W);
    for (int i = 0; i < 3; i++) m.line(4, 11.0f + i, 40, 11.0f + i, LG);
    if (fr) { m.line(28, 4, 30, 0, YL); m.line(34, 22, 36, 24, YL); }
}
static void sp_BANJO(Img& m, int fr) {
    m.make(22, 44);
    m.oRect(9, 0, 4, 24, BR); m.oRect(7, 0, 8, 4, K); m.oEllipse(11, 32, 10, 10, LG); m.oEllipse(11, 32, 8, 8, W);
    for (int i = 0; i < 4; i++) m.line(10.0f + i, 2, 10.0f + i, 38, DG); m.rect(7, 30 + fr, 8, 2, BR);
}
static void sp_FIREFLY(Img& m, int fr) {
    m.make(14, 12);
    m.oEllipse(5, 5, 4, 3, K); m.oEllipse(10, 6, 3, 3, fr ? YL : GD); if (fr) m.disc(10, 6, 5, YL);
    m.oEllipse(6, 2, 3, 1, LG);
}
static void sp_BIGFOOT(Img& m, int fr) {   // tall, shaggy, mid-stride, a little blurry
    m.make(40, 72);
    m.oEllipse(20, 30, 13, 18, MR); m.oEllipse(16, 12, 8, 9, MR); m.oEllipse(13, 14, 5, 5, BR); m.rect(11, 12, 2, 2, K);
    for (int i = 0; i < 6; i++) m.pset(10 + i * 4, 24 + (i & 1) * 6, BR);
    float k = fr ? 5.0f : -5.0f; m.line(15, 44, 13 + k, 66, MR, 7); m.line(25, 44, 27 - k, 66, MR, 7); m.oEllipse(11 + k, 68, 6, 3, MR); m.oEllipse(25 - k, 68, 6, 3, MR);
    m.line(9, 24, 4 - k * 0.5f, 44, MR, 5); m.line(31, 24, 35 + k * 0.5f, 42, MR, 5);
}
static void sp_JACKALOPE(Img& m, int fr) {   // a jackrabbit with antlers
    m.make(28, 32);
    m.oEllipse(15, 22, 9, 7, BR); m.oEllipse(7, 16, 5, 5, BR); m.pset(4, 15, K); m.disc(23, 20, 2, W);
    m.oEllipse(9, 8, 2, 6, BR); m.line(5, 10, 1, 1, SK, 2); m.line(3, 6, 0, 5, SK); m.line(12, 8, 15, 0, SK, 2); m.line(14, 4, 18, 2, SK);
    m.line(10, 28, fr ? 4.0f : 8.0f, 31, BR, 3); m.line(20, 28, fr ? 26.0f : 22.0f, 31, BR, 3);
}
static void sp_MOTHMAN(Img& m, int fr) {   // dark winged figure, two glowing red eyes
    m.make(48, 56);
    float w = fr ? 4.0f : -4.0f;
    float lw[] = { 22, 14, 2, 4 + w, 4, 34 + w, 18, 30 }; m.oPoly(lw, 4, 0xff202020u); float rw[] = { 26, 14, 46, 4 + w, 44, 34 + w, 30, 30 }; m.oPoly(rw, 4, 0xff202020u);
    m.oEllipse(24, 26, 8, 16, DG); m.oEllipse(24, 10, 7, 6, DG);
    m.disc(21, 10, 2.5f, RD); m.disc(27, 10, 2.5f, RD); m.pset(21, 10, OR); m.pset(27, 10, OR);
    m.line(21, 40, 19, 54, DG, 2); m.line(27, 40, 29, 54, DG, 2);
}
static void sp_ROVER(Img& m, int fr) {   // six wheels, solar deck, camera mast
    m.make(44, 36);
    m.oRect(6, 14, 32, 8, LG); m.oRect(4, 10, 36, 4, NV); for (int x = 6; x < 40; x += 5) m.line((float)x, 10, (float)x, 13, LB);
    m.line(12, 10, 12, 2, DG, 2); m.oRect(6, 0, 10, 4, W); m.disc(7, 2, 1.5f, fr ? RD : K);
    m.line(8, 22, 8, 28, DG); m.line(22, 22, 22, 28, DG); m.line(36, 22, 36, 28, DG);
    wheel(m, 8, 30, 4, fr); wheel(m, 22, 30, 4, fr); wheel(m, 36, 30, 4, fr);
}
static void sp_TAXI(Img& m, int fr) {   // a yellow cab with a roof light and checker stripe
    m.make(60, 30);
    float b[] = { 2, 16, 8, 12, 16, 11, 22, 4, 40, 4, 46, 11, 58, 12, 58, 24, 2, 24 }; m.oPoly(b, 9, YL);
    for (int x = 4; x < 56; x += 4) m.rect(x, 17 + ((x / 4) & 1) * 2, 2, 2, K);
    float w[] = { 24, 6, 38, 6, 42, 11, 22, 11 }; m.oPoly(w, 4, LB); m.oRect(27, 0, 8, 4, W); if (g_pf.ok) {}
    m.rect(1, 18, 3, 3, W); wheel(m, 14, 24, 5, fr); wheel(m, 48, 24, 5, fr);
}
static void sp_PIGEON(Img& m, int fr) {
    m.make(28, 22);
    m.oEllipse(15, 12, 10, 6, LG); m.oEllipse(6, 8, 5, 5, DG); m.ellipse(8, 12, 3, 3, TL); m.pset(4, 7, OR); m.pset(4, 7, K);
    float bk[] = { 1, 8, -2, 9, 1, 10 }; m.oPoly(bk, 3, DG);
    float wy = fr ? 2.0f : 12.0f; float wg[] = { 12, 10, 24, wy, 20, 13 }; m.oPoly(wg, 3, DG);
    m.line(25, 12, 28, 14, DG, 2); m.line(13, 18, 12, 21, OR); m.line(17, 18, 18, 21, OR);
}
static void sp_LAVA(Img& m, int fr) {   // a lava lamp, blobs rising
    m.make(20, 44);
    float g[] = { 6, 8, 14, 8, 18, 32, 2, 32 }; m.oPoly(g, 4, OR); m.oRect(5, 2, 10, 6, LG); float bs[] = { 2, 32, 18, 32, 16, 42, 4, 42 }; m.oPoly(bs, 4, LG);
    m.oEllipse(9, fr ? 14.0f : 18.0f, 3, 4, RD); m.oEllipse(12, fr ? 26.0f : 22.0f, 3, 3, RD); m.oEllipse(8, 29, 5, 2, RD);
}
static void sp_KETCHUP(Img& m, int fr) {   // a red squeeze bottle
    m.make(24, 48);
    float cap[] = { 9, 0, 15, 0, 17, 8, 7, 8 }; m.oPoly(cap, 4, W);
    m.oRect(4, 8, 16, 36, RD); m.oRect(4, 18, 16, 12, W); m.disc(12, 25, 4, RD); m.line(11, 20, 14, 21, DGR, 2);   // a tomato on the label
    eyes(m, 8, 11, 6); m.line(9, 15 + fr, 15, 15, K); if (fr) m.disc(9, 0, 2, RD);
}
static void sp_TOASTER(Img& m, int fr) {   // chrome toaster, two slices popping
    m.make(36, 32);
    for (int i = 0; i < 2; i++) m.oRect(9 + i * 10, fr ? 0 : 6, 8, 10, GD);
    m.oRect(2, 10, 32, 20, LG); m.oEllipse(18, 10, 16, 3, LG); m.line(4, 14, 32, 14, W);
    m.oRect(30, 16, 5, 3, K); eyes(m, 10, 18, 10); m.line(12, 25, 22, 25, K); m.oRect(4, 29, 4, 3, K); m.oRect(28, 29, 4, 3, K);
}
// ---- the state fair
static void sp_PUMPKIN(Img& m, int fr) {   // a 1,200-pound gourd wearing its blue ribbon
    m.make(64, 56);
    for (int i = -2; i <= 2; i++) m.oEllipse(32.0f + i * 9, 30, 14 - abs(i) * 2.0f, 24, OR);
    for (int i = -1; i <= 1; i++) m.line(32.0f + i * 14, 10, 32.0f + i * 16, 52, BR);
    m.oRect(29, 0, 6, 9, DGR); m.line(34, 4, 40, 1, DGR, 2);
    m.rect(18, 24, 6, 5, K); m.rect(38, 24, 6, 5, K); float mo[] = { 18, 38, 46, 38, 40, 46, 24, 46 }; m.oPoly(mo, 4, K); m.rect(28, 38, 6, 3, OR);
    m.disc(52, 14, 5, BL); m.disc(52, 14, 2, GD); m.line(50, 18, 48, 26 + fr, BL, 2); m.line(54, 18, 56, 26 - fr, BL, 2);
}
static void sp_MELON(Img& m, int fr) {   // a giant striped watermelon, a bite out of it
    m.make(44, 30);
    m.oEllipse(22, 15, 20, 13, DGR); for (int i = -3; i <= 3; i++) m.line(22.0f + i * 5, 3, 22.0f + i * 6, 27, LM);
    float bite[] = { 2, 8, 12, 15, 2, 22 }; m.oPoly(bite, 3, RD); m.line(2, 8, 12, 15, W); m.line(12, 15, 2, 22, W);
    m.pset(6, 13, K); m.pset(5, 17, K); eyes(m, 18, 11, 8); m.line(20, 19 + fr, 26, 19, K);
}
static void sp_ZUCCHINI(Img& m, int fr) {
    m.make(56, 20);
    m.oEllipse(28, 10, 26, 7, DGR); for (int x = 8; x < 48; x += 6) m.pset(x, 7 + (x / 6) % 3, LM); m.oRect(52, 7, 4, 5, BR); m.disc(4, 10, 2, GD);
    eyes(m, 12, 7, 6); m.line(13, 13, 18, 13 - fr, K);
    m.disc(40, 5, 3, BL); m.line(40, 8, 39, 13, BL);
}
static void sp_FBUTTER(Img& m, int fr) {   // a battered, fried stick of butter on a skewer
    m.make(20, 40);
    m.line(10, 24, 10, 39, BR, 2); m.oEllipse(10, 13, 8, 12, GD); m.rect(6, 4, 8, 6, YL); m.ellipse(7, 9, 2, 5, YL);
    eyes(m, 6, 12, 6); m.line(7, 18, 13, 18 - fr, K); if (fr) m.disc(17, 20, 1.5f, YL);
}
static void sp_FCOOKIE(Img& m, int fr) {   // three battered sandwich cookies on a paper boat, dusted with sugar
    m.make(32, 24);
    float boat[] = { 2, 12, 30, 12, 26, 22, 6, 22 }; m.oPoly(boat, 4, W); m.line(4, 15, 28, 15, RD);
    for (int i = 0; i < 3; i++) { float x = 8.0f + i * 8; m.oEllipse(x, 9 - (i == 1 ? 3 : 0), 6, 6, GD); m.disc(x, 9 - (i == 1 ? 3 : 0), 3, 0xff202020u); }
    for (int i = 0; i < 6; i++) m.pset(4 + i * 5, 3 + ((i + fr) & 1) * 2, W);
}
static void sp_CONE(Img& m, int fr) {   // three scoops on a waffle cone, one dripping
    m.make(24, 44);
    float c[] = { 4, 22, 20, 22, 12, 43 }; m.oPoly(c, 3, GD); for (int i = 0; i < 3; i++) { m.line(6.0f + i * 5, 22, 12, 40, BR); m.line(18.0f - i * 5, 22, 12, 40, BR); }
    m.oEllipse(12, 18, 9, 6, W); m.oEllipse(12, 11, 8, 6, BR); m.oEllipse(12, 5, 7, 5, 0xffffaaaau); m.line(5, 20, 5, 24 + fr * 2.0f, W, 2);
    eyes(m, 8, 10, 6); m.line(9, 14, 15, 14, K);
}
static void sp_FUNNEL(Img& m, int fr) {   // a tangle of fried dough on a paper plate
    m.make(40, 24);
    m.oEllipse(20, 16, 19, 6, W);
    for (int i = 0; i < 7; i++) { float a = i * 0.9f + fr * 0.3f; m.ring(20 + cosf(a) * 7, 12 + sinf(a) * 3, 5, 2, GD); }
    for (int i = 0; i < 8; i++) m.pset(8 + i * 3, 6 + ((i * 7 + fr) % 5), W);
}
static void sp_TURKEYLEG(Img& m, int fr) {   // a giant smoked turkey leg, bone first
    m.make(32, 18);
    m.oEllipse(20, 9, 11, 7, BR); m.ellipse(18, 7, 5, 2, OR);
    m.oRect(2, 7, 10, 4, W); m.disc(3, 6, 2.5f, W); m.disc(3, 12, 2.5f, W); m.pset(fr ? 26 : 14, 5, MR);
}
static void sp_GOAT(Img& m, int fr) {   // a white show goat, horns back, beard, wearing a halter
    m.make(40, 36);
    m.oEllipse(22, 18, 13, 8, W); m.oEllipse(8, 12, 6, 5, W); m.line(8, 16, 7, 22, LG, 2); m.pset(5, 11, K); m.line(6, 8, 12, 4, LG, 2); m.line(9, 8, 14, 5, LG, 2);
    m.line(4, 13, 12, 13, RD); m.line(34, 14, 37, 10, W, 2);
    float k = fr ? 3.0f : -3.0f; for (int i = 0; i < 4; i++) { float x = 13.0f + i * 6; m.line(x, 24, x + (i & 1 ? k : -k), 34, W, 3); m.pset((int)(x + (i & 1 ? k : -k)), 34, K); }
}
static void sp_BUTTERCOW(Img& m, int fr) {   // a life-size cow carved out of butter, in its refrigerated glass case
    m.make(64, 52);
    m.oRect(0, 0, 64, 52, 0xff33ffffu); m.rect(2, 2, 60, 48, 0xffaaaaaau); m.line(2, 2, 14, 14, W); m.line(50, 2, 62, 14, W);
    m.oEllipse(36, 26, 18, 11, YL); m.oEllipse(14, 20, 8, 7, YL); m.line(10, 14, 8, 10, GD, 2); m.line(17, 14, 19, 10, GD, 2); m.pset(11, 19, GD);
    for (int i = 0; i < 4; i++) { float x = 26.0f + i * 7; m.line(x, 34, x, 44, YL, 4); }
    m.line(53, 22, 58, 32, YL, 2); if (fr) m.pset(30, 22, W);
    m.oRect(4, 44, 56, 6, BR);
}
static void sp_ROOSTER(Img& m, int fr) {   // a prize rooster mid-crow
    m.make(32, 36);
    float tail[] = { 22, 14, 31, 2, 30, 20 }; m.oPoly(tail, 3, DGR); m.line(24, 14, 30, 8, BL, 2);
    m.oEllipse(17, 18, 10, 8, OR); m.ellipse(18, 20, 6, 4, BR); m.oEllipse(9, 9, 5, 6, OR);
    m.oRect(6, 1, 6, 4, RD); m.disc(6, 13, 2, RD); m.pset(8, 7, K);
    float bk[] = { 4, 8 - fr * 1.0f, 0, 9, 4, 11 }; m.oPoly(bk, 3, GD); if (fr) { float bk2[] = { 4, 10, 0, 12, 4, 12 }; m.oPoly(bk2, 3, GD); }
    m.line(15, 25, 14, 34, GD, 2); m.line(20, 25, 21, 34, GD, 2);
}
static void sp_SHEEP(Img& m, int fr) {   // a fluffed-up show sheep
    m.make(40, 30);
    for (int i = 0; i < 9; i++) m.oEllipse(12.0f + (i % 5) * 5, 10.0f + (i / 5) * 6, 6, 6, W);
    m.oEllipse(5, 12, 5, 5, 0xff202020u); m.pset(3, 11, W); m.oEllipse(9, 8, 2, 3, 0xff202020u);
    float k = fr ? 2.0f : -2.0f; for (int i = 0; i < 4; i++) m.line(12.0f + i * 6, 20, 12.0f + i * 6 + (i & 1 ? k : -k), 29, 0xff202020u, 2);
}
static void sp_RABBIT(Img& m, int fr) {   // a giant fluffy show rabbit, ears up
    m.make(32, 28);
    m.oEllipse(18, 18, 12, 9, W); m.oEllipse(8, 13, 6, 6, W); m.oEllipse(8, 4, 2, 6, W); m.oEllipse(13, 4, 2, 6, W); m.ellipse(13, 4, 1, 4, 0xffffaaaau);
    m.pset(5, 12, K); m.pset(3, 15, 0xffffaaaau); m.disc(30, 17, 2, W); m.oEllipse(fr ? 12.0f : 16.0f, 26, 5, 2, W);
}
static void sp_DUCKIE(Img& m, int fr) {   // a yellow rubber duck from the duck pond, number on the bottom
    m.make(20, 18);
    m.oEllipse(11, 12, 8, 5, YL); m.oEllipse(6, 6, 4, 4, YL); float b[] = { 2, 6, -1, 7, 2, 8 }; m.oPoly(b, 3, OR); m.pset(5, 5, K);
    m.line(1, 17, 19, 17, LB); m.pset(fr ? 4 : 16, 16, CY);
}
static void sp_STRIKER(Img& m, int fr) {   // the test-your-strength tower: a bell on top, a puck on the rail
    m.make(24, 96);
    m.oRect(8, 10, 8, 80, W); for (int y = 14; y < 88; y += 8) m.line(8, (float)y, 16, (float)y, RD);
    m.oEllipse(12, 7, 7, 6, GD); m.disc(12, 12, 2, K);
    int py = fr ? 16 : 70; m.oRect(5, py, 14, 5, RD);
    m.oRect(0, 88, 24, 8, BR); m.oRect(2, 84, 20, 4, DG);
}
static void sp_CAROUSEL(Img& m, int fr) {   // a painted carousel horse on its brass pole
    m.make(36, 56);
    m.line(18, 0, 18, 56, GD, 2);
    m.oEllipse(20, 28, 12, 7, W); m.line(10, 26, 6, 14, W, 5); m.oEllipse(6, 12, 5, 4, W); m.pset(4, 11, K); m.line(8, 9, 12, 20, RD, 2);
    m.oRect(16, 21, 8, 4, BL); m.disc(20, 23, 1.5f, GD);
    m.line(12, 33, fr ? 6.0f : 10.0f, 42, W, 3); m.line(28, 33, fr ? 34.0f : 30.0f, 42, W, 3); m.line(31, 26, 35, 34, GD, 2);
}
static void sp_PLUSH(Img& m, int fr) {   // the giant carnival prize bear, bow tie and all
    m.make(36, 40);
    m.oEllipse(18, 27, 12, 11, LB); m.oEllipse(18, 12, 9, 8, LB); m.disc(10, 5, 4, LB); m.disc(26, 5, 4, LB);
    m.oEllipse(18, 15, 4, 3, W); m.pset(18, 14, K); eyes(m, 14, 10, 6); float bt[] = { 13, 20, 18, 22, 13, 24 }; m.oPoly(bt, 3, RD); float bt2[] = { 23, 20, 18, 22, 23, 24 }; m.oPoly(bt2, 3, RD);
    m.oEllipse(7, 26 - fr * 2.0f, 4, 5, LB); m.oEllipse(29, 26 + fr * 2.0f, 4, 5, LB); m.oEllipse(12, 37, 5, 3, LB); m.oEllipse(24, 37, 5, 3, LB);
}
static void sp_BUMPER(Img& m, int fr) {   // a bumper car with its pole sparking on the ceiling grid
    m.make(44, 32);
    m.oEllipse(22, 24, 20, 7, LB); m.oRect(8, 16, 26, 8, LB); m.oRect(2, 22, 40, 4, K);
    m.oEllipse(20, 12, 4, 4, SK); m.rect(17, 10, 2, 2, K); m.line(14, 15, 10, 18, K, 2);
    m.line(34, 16, 36, 0, LG, 2); if (fr) { m.line(33, 0, 39, 2, YL); m.line(36, -1, 38, 4, W); }
}
static void sp_LEMONADE(Img& m, int fr) {   // a giant fresh-squeezed lemonade with a lemon wedge and a straw
    m.make(24, 40);
    float c[] = { 3, 6, 21, 6, 18, 39, 6, 39 }; m.oPoly(c, 4, YL); m.line(4, 10, 20, 10, W, 2);
    m.oRect(7, 14, 4, 4, CY); m.oRect(13, 20, 4, 4, CY); m.disc(19, 5, 4, GD); m.line(16, 6, 19, -2, RD, 2);
    eyes(m, 8, 26, 6); m.line(9, 31 + fr, 15, 31, K);
}
// ---- the working folks: one body, different uniforms. 36x60, facing left; head at (18,12), torso 9..27 x 20..42
static void dude(Img& m, int fr, u32 shirt, u32 pants, u32 shoe = 0xff000000u, u32 skin = 0xffffee99u, int w = 36, int h = 60) {
    m.make(w, h);
    float k = fr ? 2.0f : -2.0f;
    m.line(14, 40, 14 + k, 54, pants, 6); m.line(22, 40, 22 - k, 54, pants, 6); m.line(14, 40, 14 + k, 54, K, 1); m.line(22, 40, 22 - k, 54, K, 1);
    m.oRect((int)(9 + k), 54, 9, 5, shoe); m.oRect((int)(18 - k), 54, 9, 5, shoe);
    m.oRect(9, 20, 18, 22, shirt); m.oEllipse(18, 12, 7, 8, skin); m.rect(12, 10, 2, 2, K); m.line(12, 16, 16, 16, K);
}
static void sp_FIREMAN(Img& m, int fr) {
    dude(m, fr, 0xff202020u, 0xff202020u); m.line(10, 30, 26, 30, YL, 2); m.line(10, 36, 26, 36, YL, 2);
    m.oEllipse(18, 6, 10, 5, RD); m.rect(8, 7, 20, 3, RD); m.oRect(15, 2, 6, 5, GD);
    m.line(10, 26, 2, 30, 0xff202020u, 4); m.line(2, 30, -1, 30, LG, 3); m.line(24, 40, 34, 52, RD, 3); if (fr) m.disc(0, 30, 2, CY);
}
static void sp_LAWYER(Img& m, int fr) {
    dude(m, fr, DG, DG); m.rect(15, 20, 6, 10, W); m.line(18, 21, 18, 30, RD, 2);
    m.oRect(10, 2, 16, 4, BR); m.rect(9, 3, 4, 3, BR);
    m.line(10, 26, 4, 36, DG, 4); m.oRect(0, 34, 10, 8, BR); m.rect(4, 33, 3, 2, K);
    if (fr) { m.oRect(26, 24, 8, 10, W); m.line(27, 27, 32, 27, LG); m.line(27, 30, 32, 30, LG); }
}
static void sp_BULLRIDER(Img& m, int fr) {   // a cowboy on a bucking bull, one hand in the air
    m.make(52, 64); float tilt = fr ? 5.0f : -5.0f;
    m.oEllipse(28, 40, 20, 11, 0xff202020u); m.oEllipse(9, 36 - tilt, 7, 6, 0xff202020u); m.line(4, 31 - tilt, -1, 26 - tilt, W, 2); m.line(12, 31 - tilt, 16, 26 - tilt, W, 2); m.pset(6, 35 - (int)tilt, RD);
    for (int i = 0; i < 4; i++) { float x = 14.0f + i * 9; m.line(x, 48, x + (((i + fr) & 1) ? 3 : -3), 62, 0xff202020u, 4); }
    m.line(47, 36, 51, 46 + tilt, 0xff202020u, 2); m.line(18, 34, 40, 34, RD, 2);
    m.oRect(22, 16, 12, 14, LB); m.line(24, 28, 20, 38, BL, 4); m.line(32, 28, 34, 38, BL, 4);
    m.oEllipse(28, 10, 5, 6, SK); m.rect(25, 8, 2, 2, K); m.oEllipse(28, 4, 10, 2, BR); m.oRect(23, 0, 10, 4, BR);
    m.line(33, 18, 42, 4 + tilt, LB, 3); m.line(23, 20, 20, 32, LB, 3);
}
static void sp_OFFICER(Img& m, int fr) {
    dude(m, fr, BL, NV); m.disc(14, 25, 2, GD); m.line(9, 38, 27, 38, K, 2);
    m.oRect(10, 1, 16, 6, NV); m.rect(8, 6, 12, 2, K); m.disc(18, 3, 1.5f, GD);
    m.line(10, 26, 3, 30 - fr * 4.0f, BL, 4); m.oEllipse(2, 30 - fr * 4.0f, 4, 3, GD); m.disc(2, 30 - fr * 4.0f, 1.5f, BL);
}
static void sp_MEDIC(Img& m, int fr) {
    dude(m, fr, W, NV); m.rect(16, 23, 4, 10, RD); m.rect(13, 26, 10, 4, RD); m.line(9, 38, 27, 38, LB);
    m.oRect(26, 22, 8, 12, RD); m.rect(29, 25, 2, 6, W); m.rect(27, 27, 6, 2, W);
    m.line(10, 26, 4, 22 - fr * 2.0f, W, 4); m.disc(3, 21 - fr * 2.0f, 2, fr ? LM : SK);
}
static void sp_PLUMBER(Img& m, int fr) {
    dude(m, fr, LG, LG); m.line(9, 36, 27, 36, BR, 3); m.rect(22, 34, 3, 6, DG); m.rect(12, 34, 2, 6, YL);
    m.oRect(11, 2, 14, 5, BL); m.rect(6, 5, 7, 2, BL);
    m.line(10, 26, 3, 34, LG, 4); m.line(3, 34, 3, 18, BR, 2); m.oEllipse(3, 16, 4, 3, RD);
}
static void sp_HOOPS(Img& m, int fr) {   // jersey, shorts, a ball held up to shoot
    dude(m, fr, 0xffaa0000u, 0xffaa0000u, W, SK, 36, 66); m.rect(9, 20, 18, 3, W); if (g_pf.ok) text(m, 12, 26, "00", W, 1, true);
    m.rect(11, 5, 14, 2, W); m.line(12, 40, 12, 48, SK, 4); m.line(24, 40, 24, 48, SK, 4);
    m.line(10, 24, 6, 6 + fr * 4.0f, SK, 3); m.disc(5, 4 + fr * 4.0f, 5, OR); m.line(0, 4 + fr * 4.0f, 10, 4 + fr * 4.0f, K);
}
static void sp_SINGER(Img& m, int fr) {   // rhinestone suit, big hat, a mic on a cord
    dude(m, fr, W, W, BR); for (int i = 0; i < 6; i++) m.pset(11 + i * 3, 24 + (i & 1) * 8, i & 2 ? CY : GD); m.line(9, 42, 27, 42, GD);
    m.oEllipse(18, 5, 13, 3, W); m.oRect(12, 0, 12, 6, W); m.rect(12, 4, 12, 1, GD);
    m.line(10, 26, 5, 16, W, 4); m.oRect(2, 12, 4, 5, DG); m.line(4, 17, 10, 44, K);
    if (fr) { m.line(0, 8, -2, 4, K); m.disc(-2, 9, 1, K); }
}
static void sp_ACTOR(Img& m, int fr) {   // tux, shades, a pen for autographs
    dude(m, fr, 0xff202020u, 0xff202020u); m.rect(15, 20, 6, 12, W); float bt[] = { 15, 21, 18, 23, 15, 25 }; m.poly(bt, 3, K); float bt2[] = { 21, 21, 18, 23, 21, 25 }; m.poly(bt2, 3, K);
    m.rect(10, 9, 9, 3, K); m.oEllipse(19, 5, 8, 4, GD);
    m.line(10, 26, 3, 24 - fr * 3.0f, 0xff202020u, 4); m.line(1, 24 - fr * 3.0f, 3, 18 - fr * 3.0f, YL, 2); starPolyImg(m, 30, 8 + fr * 2.0f, 4, 2, GD);
}
static void sp_SOLDIER(Img& m, int fr) {
    dude(m, fr, DGR, DGR); for (int i = 0; i < 5; i++) m.rect(11 + (i * 7) % 15, 24 + (i * 5) % 14, 3, 3, BR);
    m.oEllipse(18, 6, 10, 6, DGR); m.rect(8, 7, 20, 2, DGR);
    m.line(10, 27, 0, 27, K, 3); m.line(10, 27, 18, 31, K, 3); m.line(4, 27, 4, 31, K, 2); if (fr) m.disc(-1, 27, 2, YL);
    m.line(10, 26, 6, 28, DGR, 4);
}
static void sp_FARMER(Img& m, int fr) {   // straw hat, plaid, overalls, pitchfork, egg basket
    dude(m, fr, RD, BL, BR); m.oRect(11, 26, 14, 16, BL); m.line(12, 20, 12, 26, BL, 2); m.line(24, 20, 24, 26, BL, 2); m.line(10, 22, 26, 22, MR);
    m.oEllipse(18, 6, 13, 3, GD); m.oRect(12, 0, 12, 6, GD); m.rect(12, 4, 12, 1, RD);
    m.line(30, 4, 30, 56, BR, 2); m.line(27, 4, 27, 0, LG); m.line(30, 4, 30, 0, LG); m.line(33, 4, 33, 0, LG); m.line(27, 4, 33, 4, LG);
    m.line(10, 26, 4, 34, RD, 4); m.oEllipse(4, 37, 6, 4, BR); m.disc(2, 34 - fr, 2, W); m.disc(6, 34, 2, W);
}
static void sp_BATTER(Img& m, int fr) {   // pinstripes, helmet, bat cocked or swung
    dude(m, fr, W, W); for (int x = 11; x < 27; x += 3) m.line((float)x, 21, (float)x, 41, LB);
    m.oEllipse(18, 7, 9, 6, NV); m.rect(8, 8, 6, 2, NV);
    if (fr) { m.line(10, 26, 0, 22, BR, 3); m.line(0, 22, -2, 21, BR, 4); } else { m.line(24, 24, 32, 4, BR, 3); m.line(31, 6, 33, 1, BR, 4); }
    m.line(12, 26, 18, 28, W, 3);
}
static void sp_QB(Img& m, int fr) {   // helmet, jersey, arm cocked back with the ball
    dude(m, fr, BL, W); if (g_pf.ok) text(m, 14, 26, "12", W, 1, true);
    m.oEllipse(17, 10, 9, 9, GD); m.oRect(8, 9, 7, 7, SK); m.rect(10, 10, 2, 2, K); m.line(7, 9, 7, 17, LG, 2); m.line(7, 13, 13, 13, LG);
    m.oEllipse(22, 22, 9, 4, BL);
    if (fr) { m.line(10, 26, 2, 20, BL, 4); } else { m.line(26, 24, 32, 8, BL, 4); m.oEllipse(32, 5, 4, 3, BR); m.line(31, 5, 33, 5, W); }
}
}   // namespace rc
static void buildArt() {
#define X(ID, ...) g_spr[SP_##ID].n = 2; for (int f = 0; f < 2; f++) rc::sp_##ID(g_spr[SP_##ID].f[f], f);
    ROSTER(X)
#undef X
    u32 bal[4] = { C_RED, 0xfff4f4f4u, C_BLUE, C_GOLD };
    for (int k = 0; k < 4; k++) { g_spr[SP_BALLOON_R + k].n = 2; for (int f = 0; f < 2; f++) drawBalloon(g_spr[SP_BALLOON_R + k].f[f], bal[k], f); }
    g_spr[SP_VULTURE].n = 2; for (int f = 0; f < 2; f++) drawVulture(g_spr[SP_VULTURE].f[f], f);
    g_spr[SP_BEE].n = 2; for (int f = 0; f < 2; f++) drawBee(g_spr[SP_BEE].f[f], f);
    g_spr[SP_REDCOAT].n = 2; for (int f = 0; f < 2; f++) drawRedcoat(g_spr[SP_REDCOAT].f[f], f);
    g_spr[SP_UFO].n = 2; for (int f = 0; f < 2; f++) { g_spr[SP_UFO].f[f].make(62, 36); drawUfoAt(g_spr[SP_UFO].f[f], 31, 20, 1, f, false); }
    g_spr[SP_MOTHER].n = 2; for (int f = 0; f < 2; f++) { g_spr[SP_MOTHER].f[f].make(200, 104); drawUfoAt(g_spr[SP_MOTHER].f[f], 100, 60, 3.3f, f, true); }
    g_spr[SP_TAXMAN].n = 2; for (int f = 0; f < 2; f++) drawTaxman(g_spr[SP_TAXMAN].f[f], f);
    g_spr[SP_DRONE].n = 2; for (int f = 0; f < 2; f++) drawDrone(g_spr[SP_DRONE].f[f], f);
    g_spr[SP_BLIMP].n = 2; for (int f = 0; f < 2; f++) drawBlimp(g_spr[SP_BLIMP].f[f], f);
    g_spr[SP_KING].n = 2; for (int f = 0; f < 2; f++) drawKing(g_spr[SP_KING].f[f], f);
    g_spr[SP_EAGLE].n = 4; for (int f = 0; f < 2; f++) { drawEagle(g_spr[SP_EAGLE].f[f], f, 0xff5a3418u, WHITE); drawEagle(g_spr[SP_EAGLE].f[2 + f], f, 0xffe0a010u, 0xfffff0a0u); }
    g_spr[SP_TRASH].n = 2; for (int f = 0; f < 2; f++) drawTrash(g_spr[SP_TRASH].f[f], f);
    g_spr[SP_CAMPOLE].n = 2; for (int f = 0; f < 2; f++) drawCamPole(g_spr[SP_CAMPOLE].f[f], f);
    g_spr[SP_TLIGHT].n = 3; for (int f = 0; f < 3; f++) drawTLight(g_spr[SP_TLIGHT].f[f], f);
    g_spr[SP_BURGER].n = 2; for (int f = 0; f < 2; f++) drawBurger(g_spr[SP_BURGER].f[f], f);
    g_spr[SP_CLOWN].n = 2; for (int f = 0; f < 2; f++) drawClown(g_spr[SP_CLOWN].f[f], f);
    g_spr[SP_SCOOTER].n = 2; for (int f = 0; f < 2; f++) drawScooter(g_spr[SP_SCOOTER].f[f], f);
    g_spr[SP_FRENCH].n = 2; for (int f = 0; f < 2; f++) drawFrench(g_spr[SP_FRENCH].f[f], f);
    g_spr[SP_BEETLE].n = 2; for (int f = 0; f < 2; f++) drawBeetle(g_spr[SP_BEETLE].f[f], f);
    g_spr[SP_HOTDOG].n = 2; for (int f = 0; f < 2; f++) drawHotdog(g_spr[SP_HOTDOG].f[f], f);
    g_spr[SP_COUCH].n = 2; for (int f = 0; f < 2; f++) drawCouch(g_spr[SP_COUCH].f[f], f);
    g_spr[SP_JELLO].n = 4; for (int f = 0; f < 4; f++) drawJello(g_spr[SP_JELLO].f[f], f & 1, f >= 2);   // 0-1 big, 2-3 little
    g_spr[SP_SQUARE].n = 2; for (int f = 0; f < 2; f++) drawSquare(g_spr[SP_SQUARE].f[f], f);
    g_spr[SP_MIL].n = 2; for (int f = 0; f < 2; f++) drawMIL(g_spr[SP_MIL].f[f], f);
    g_spr[SP_CHICKEN].n = 2; for (int f = 0; f < 2; f++) drawChicken(g_spr[SP_CHICKEN].f[f], f);
    void (*AM[12])(Img&, int) = { drawHat, drawLonghorn, drawFried, drawTea, drawSoda, drawCop, drawStock, drawBull, drawBear, drawDonkey, drawElephant, drawConst };
    for (int k = 0; k < 12; k++) { g_spr[SP_HAT + k].n = 2; for (int f = 0; f < 2; f++) AM[k](g_spr[SP_HAT + k].f[f], f); }
    void (*HM[17])(Img&, int) = { drawWash, drawLincoln, drawTeddy, drawDollar, drawRocketShip, drawLander, drawAstro, drawSnowman, drawGinger, drawSleigh, drawXTree, drawTurkey, drawPie,
        drawCracker, drawBottle, drawBell, drawSam };
    for (int k = 0; k < 17; k++) { g_spr[SP_WASH + k].n = 2; for (int f = 0; f < 2; f++) HM[k](g_spr[SP_WASH + k].f[f], f); }
    void (*GM[10])(Img&, int) = { drawGold, drawSilver, drawFlag, drawBaseball, drawPitcher, drawFootball, drawLinebacker, drawHolly, drawApplePie, drawPickup };
    for (int k = 0; k < 10; k++) { g_spr[SP_GOLD + k].n = 2; for (int f = 0; f < 2; f++) GM[k](g_spr[SP_GOLD + k].f[f], f); }
    void (*PM[7])(Img&, int) = { drawB2, drawF22, drawF35, drawChinook, drawSR71, drawCart, drawChickSand };
    for (int k = 0; k < 7; k++) { g_spr[SP_B2 + k].n = 2; for (int f = 0; f < 2; f++) PM[k](g_spr[SP_B2 + k].f[f], f); }
    void (*CM[6])(Img&, int) = { drawGrill, drawR66, drawSmore, drawPBJ, drawRanch, drawDogCart };
    for (int k = 0; k < 6; k++) { g_spr[SP_GRILL + k].n = 2; for (int f = 0; f < 2; f++) CM[k](g_spr[SP_GRILL + k].f[f], f); }
    for (int f = 0; f < 2; f++) { drawPyramid(g_spr[SP_PYRAMID].f[f], f); drawBass(g_spr[SP_BASS].f[f], f); } g_spr[SP_PYRAMID].n = g_spr[SP_BASS].n = 2;
    // pickups
    // the small drops are dollar bills tumbling end over end (4 frames: flat, turning, edge-on, turning back)
    Anim& co = g_spr[SP_COIN]; co.n = 4; const int bw[4] = { 14, 9, 2, 9 };
    for (int f = 0; f < 4; f++) { Img& m = co.f[f]; m.make(18, 12); int w = bw[f], x0 = 9 - w / 2 - 1;
        m.rect(x0, 2, w + 2, 9, BLACK);                                        // outline
        if (w > 2) { m.rect(x0 + 1, 3, w, 7, 0xff33ff22u); m.frame(x0 + 2, 4, w - 2, 5, 0xff005500u); }
        else m.rect(x0 + 1, 3, w, 7, 0xff005500u);                            // seen edge-on
        if (w >= 9) { int cx = x0 + 1 + w / 2; m.rect(cx - 1, 5, 2, 3, 0xff005500u); }   // the portrait blob
    }
    { Img& m = g_spr[SP_BILL].f[0]; g_spr[SP_BILL].n = 1; m.make(28, 15); m.oRect(1, 1, 26, 13, 0xff33ff22u); m.frame(3, 3, 22, 9, 0xff005500u); m.oEllipse(14, 7.5f, 4, 4, 0xffffee99u); if (g_pf.ok) text(m, 12, 3, "$", 0xff005500u); }
    { Img& m = g_spr[SP_BAG].f[0]; g_spr[SP_BAG].n = 1; m.make(24, 26); m.oEllipse(12, 16, 10, 9, 0xffd8b070u); float nk[] = { 8, 9, 16, 9, 19, 2, 5, 2 }; m.oPoly(nk, 4, 0xffd8b070u); m.line(7, 9, 17, 9, 0xff8a5020u, 2); if (g_pf.ok) text(m, 9, 12, "$", 0xff1a7a1au, 1, true); }
    { Img& m = g_spr[SP_FEATHER].f[0]; g_spr[SP_FEATHER].n = 1; m.make(16, 30);
      float v[] = { 8, 1, 13, 8, 13, 19, 9, 25, 3, 19, 3, 8 }; m.oPoly(v, 6, 0xfff8f8f0u); float tip[] = { 8, 1, 12, 6, 4, 6 }; m.poly(tip, 3, 0xff5a3418u);
      m.line(8, 3, 8, 29, 0xff8a6a40u); for (int i = 0; i < 4; i++) { m.line(8, 9 + i * 4, 4, 7 + i * 4, 0xffc8c0b0u); m.line(8, 9 + i * 4, 12, 7 + i * 4, 0xffc8c0b0u); } }
    { Img& m = g_spr[SP_AMMO].f[0]; g_spr[SP_AMMO].n = 1; m.make(34, 22); m.oRect(1, 1, 32, 20, 0xffa87038u); m.frame(3, 3, 28, 16, 0xff6a4018u); if (g_pf.ok) text(m, 4, 7, "AMMO", 0xff201000u); }
    { g_spr[SP_BADGE].n = 1; drawBadge(g_spr[SP_BADGE].f[0]); }
    { Img& m = g_spr[SP_FORM].f[0]; g_spr[SP_FORM].n = 1; m.make(12, 15); m.oRect(1, 1, 10, 13, 0xfff8f8f0u); for (int y = 4; y < 13; y += 2) m.line(3, y, 8, y, 0xff9090a0u); m.rect(3, 3, 4, 1, C_RED); }
    { Img& m = g_spr[SP_ROCKET].f[0]; g_spr[SP_ROCKET].n = 1; m.make(20, 9); m.oRect(3, 3, 13, 3, WHITE); float n[] = { 16, 2, 19, 4.5f, 16, 7 }; m.oPoly(n, 3, C_RED); float f1[] = { 2, 0, 6, 3, 2, 3 }; m.oPoly(f1, 3, C_BLUE); float f2[] = { 2, 9, 6, 6, 2, 6 }; m.oPoly(f2, 3, C_BLUE); }
    { Img& m = g_spr[SP_SHELL].f[0]; g_spr[SP_SHELL].n = 1; m.make(4, 7); m.rect(0, 0, 4, 7, BLACK); m.rect(1, 1, 2, 5, 0xffe0b030u); }
    { Img& m = g_spr[SP_STAR].f[0]; g_spr[SP_STAR].n = 1; m.make(18, 18); float st[20]; for (int i = 0; i < 10; i++) { float a = -PI / 2 + i * PI / 5, r = (i & 1) ? 3.4f : 8.0f; st[i * 2] = 9 + cosf(a) * r; st[i * 2 + 1] = 9.5f + sinf(a) * r; } m.oPoly(st, 10, WHITE); }
}

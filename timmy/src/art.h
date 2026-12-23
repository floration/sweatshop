#pragma once
#include "render.h"
#include "game.h"
// Pictures. Towers are drawn from above with "forward" pointing up, then turned toward their target.
// Every upgrade on every path leaves something you can see on the tower.
static const float OW = 1.8f;  // outline width at normal size
// All paint is old paint: every color is faded and dirtied on its way in. Balloons fade least, they have to be told apart.
static float g_vivid = 0.15f;
struct Vivid { float old; Vivid(float v) { old = g_vivid; g_vivid = v; } ~Vivid() { g_vivid = old; } };
static Col K(int h, float a = 1) {
    float r = (float)(h >> 16 & 255), g = (float)(h >> 8 & 255), b = (float)(h & 255), l = r * 0.3f + g * 0.59f + b * 0.11f, s = lerpf(0.66f, 0.98f, g_vivid), v = lerpf(0.72f, 0.98f, g_vivid);
    r = lerpf(l, r, s) * v; g = lerpf(l, g, s) * v * lerpf(0.94f, 1, g_vivid); b = lerpf(l, b, s) * v * lerpf(0.88f, 1, g_vivid); auto c = [](float x) { return (int)tclamp(x, 0.f, 255.f); }; return rgb(c(r) << 16 | c(g) << 8 | c(b), a);
}
static void ember(float x, float y, float r, int col = 0xF08020) {  // an eye: a black hole with something burning at the bottom
    ell(x, y, r * 1.05f, r, INK, INK, 0, 1.2f); glow(x, y, r * 1.5f, rgb(col, 0.55f)); ell(x, y, r * 0.42f, r * 0.42f, rgb(0xDCD483), rgb(col));
}
static void eyes(float x, float y, float gap, float r) { for (int i = -1; i <= 1; i += 2) ember(x + i * gap, y, r); }
// A skull with plain empty sockets. fill 0..1 soaks it in blood from the chin up.
static void skull(float x, float y, float r, float fill = 0) {
    Push o(at(x, y)); Col a = rgb(0xCBAD91), b = rgb(0x8B6D4C); float lvl = X.y + (0.95f - fill * 1.85f) * r * X.k; auto bone = [&](Prim& p) { if (fill > 0) { p.ex = 1; p.seed = lvl; } };
    bone(box(0, r * 0.56f, r * 0.47f, r * 0.36f, r * 0.16f, a, b, M_BONE, 1.6f)); bone(ell(0, -r * 0.18f, r * 0.84f, r * 0.76f, a, b, M_BONE, 1.6f)); for (int i = -1; i <= 1; i += 2) bone(ell(i * r * 0.50f, r * 0.30f, r * 0.24f, r * 0.17f, a, b, M_BONE));
    for (int i = -1; i <= 1; i += 2) ell(i * r * 0.35f, r * 0.03f, r * 0.25f, r * 0.27f, INK, INK, 0, 0, i * 0.25f); tri(0, r * 0.36f, r * 0.10f, r * 0.14f, INK, INK);
    for (int i = -2; i <= 2; i++) line(i * r * 0.155f, r * 0.62f, i * r * 0.155f, r * 0.84f, r * 0.05f, rgb(0x161314));
}
static void bones(float x, float y, float s, float rot) { Push o(at(x, y, rot)); for (int k = 0; k < 2; k++) { Push q(at(0, 0, k ? 0.9f : -0.4f)); line(-s, 0, s, 0, s * 0.30f, rgb(0xA8996B), M_BONE, 1); for (int i = -1; i <= 1; i += 2) for (int j = -1; j <= 1; j += 2) ell(i * s * 1.05f, j * s * 0.16f, s * 0.2f, s * 0.2f, rgb(0xAF9280), rgb(0x8B6D4C), M_BONE); } }
static void boneHand(float x, float y, float s, float rot);
static void pip(float x, float y, int col, float r = 4) { star(x, y, r, 5, 2.6f, K(col), K(col), 0, 1); }
static void gold(float x, float y, float r) { ell(x, y, r, r, K(0xFFE060), K(0xE8A020), M_PLASTIC, 1.1f); }
static void banana(float x, float y, float r, float rot) { ring(x, y, r, r * 0.62f, K(0xFFD830), 1.0f, rot, 1.2f, M_CLAY); }
static void flame(float x, float y, float s, float time, float rot = 0) {
    float w = 1 + sinf(time * 13 + x) * 0.14f; Vivid v(0.9f); glow(x, y, s * 1.9f, K(0xF07020, 0.45f)); tri(x, y, s * 0.62f, s * w, K(0xFF9A28), K(0xB82810), 0, 0, rot); tri(x - sinf(rot) * -s * 0.25f, y + cosf(rot) * s * 0.25f, s * 0.32f, s * 0.6f * w, K(0xFFF4A0), K(0xFFC030), 0, 0, rot);
}

// A monkey's head from above, looking up the page: ears, skull, leathery face, deep sockets with a glint, a closed mouth.
static void head(float r, int f0, int f1, int s0, int s1, float er, int iris = 0xD09030) {
    for (int i = -1; i <= 1; i += 2) { ell(i * r * 0.98f, r * 0.12f, er, er, K(f0), K(f1), M_FUR, OW); ell(i * r * 1.02f, r * 0.08f, er * 0.55f, er * 0.55f, K(s1), dark(K(s1), 0.4f), M_CLAY); }
    ell(0, 0, r, r * 0.96f, K(f0), K(f1), M_FUR, OW);
    for (int i = -1; i <= 1; i += 2) ell(i * r * 0.36f, -r * 0.34f, r * 0.46f, r * 0.46f, K(s1), K(s1), M_CLAY);
    ell(0, -r * 0.72f, r * 0.58f, r * 0.38f, K(s0), K(s1), M_CLAY, 1.2f);
    for (int i = -1; i <= 1; i += 2) { ell(i * r * 0.36f, -r * 0.33f, r * 0.27f, r * 0.23f, INK, INK, 0, 0, i * 0.3f); ell(i * r * 0.33f, -r * 0.37f, r * 0.09f, r * 0.09f, rgb(iris), rgb(iris)); ell(i * r * 0.12f, -r * 0.70f, r * 0.06f, r * 0.06f, INK, INK); line(i * r * 0.10f, -r * 0.16f, i * r * 0.62f, -r * 0.05f, r * 0.16f, K(f1), M_FUR); }
    line(-r * 0.28f, -r * 0.90f, r * 0.28f, -r * 0.90f, r * 0.09f, INK);
}
static void band(float r, Col c) { box(0, r * 0.16f, r * 0.99f, r * 0.17f, r * 0.1f, c, dark(c, 0.2f), M_PLASTIC, 1); }
static void dart(float x, float y, float len, Col shaft, Col tip, float w = 2.4f) {
    line(x, y + 4, x, y - len, w, shaft, 0, 1.1f); tri(x, y - len - w * 1.8f, w * 1.25f, w * 2, tip, dark(tip, 0.2f), 0, 1.1f); for (int i = -1; i <= 1; i += 2) line(x, y + 2, x + i * 3.2f, y + 6, 1.8f, K(0xE0282C), 0, 0.8f);
}
static void rang(float x, float y, float s, Col c, float rot, bool edge = false) {
    Push p(at(x, y, rot)); float w = s * 0.46f;
    for (int k = 0; k < (edge ? 3 : 2); k++) { float g = k == 0 ? w + 2.6f : k == 1 ? w : w * 0.3f; Col a = k == 0 ? INK : k == 1 ? c : K(0xF4F8FF); float o = k == 2 ? -w * 0.3f : 0; for (int i = -1; i <= 1; i += 2) line(0, -s * 0.35f + o, i * s * 0.86f, s * 0.42f + o, g, a, k == 1 ? M_PLASTIC : 0); }
}
static void nut(float x, float y, float r, int c0 = 0x9A6638, int c1 = 0x6A4020) { ell(x, y, r, r, K(c0), K(c1), M_FUR, 1.3f); for (int i = 0; i < 3; i++) ell(x + cosf(i * TAU / 3 - 1.6f) * r * 0.32f, y - r * 0.15f + sinf(i * TAU / 3 - 1.6f) * r * 0.32f, r * 0.14f, r * 0.14f, K(0x2C1A0C), K(0x2C1A0C)); }
static void gear(float x, float y, float r, float rot, Col c) { for (int i = 0; i < 8; i++) { float a = rot + i * TAU / 8; box(x + cosf(a) * r, y + sinf(a) * r, r * 0.24f, r * 0.2f, 0.5f, c, c, M_PLASTIC, 1, a); } ell(x, y, r * 0.86f, r * 0.86f, c, dark(c, 0.25f), M_METAL, 1.2f); ell(x, y, r * 0.3f, r * 0.3f, K(0x2C2420), K(0x2C2420)); }

static void cape(bool faces, Col a, Col b, bool trim) { Push p(at(0, faces ? -7.f : 14.f, faces ? PI : 0)); trap(0, 0, 16, 10.5f, 0.55f, a, b, M_FUR, OW); if (trim) box(0, 9, 14.5f, 1.8f, 1, K(0xFFD040), K(0xD89020), M_PLASTIC, 1.1f); }  // hangs down the picture when the troop looks at you
// A hound from above, running up the page. kind 1 burns, kind 2 is the black dog.
static void hound(float time, int kind, int teeth = 0) {
    Col f0 = kind == 2 ? K(0x24222C) : kind ? K(0x5C2418) : K(0x6C5848), f1 = kind == 2 ? K(0x0C0B10) : kind ? K(0x2C100C) : K(0x3C3028); float st = sinf(time * 22) * 3.2f; if (kind) glow(0, 0, 22, kind == 2 ? K(0x90B0FF, 0.5f) : K(0xFF6020, 0.7f));
    for (int i = -1; i <= 1; i += 2) { line(i * 3.4f, -4, i * 5.4f, -8 + i * st, 2.3f, f1, 0, 1); line(i * 3.4f, 7, i * 5.2f, 11 - i * st, 2.3f, f1, 0, 1); } line(0, 10, sinf(time * 9) * 3, 18, 1.8f, f0, 0, 1);
    ell(0, 3.5f, 4.3f, 8.5f, f0, f1, M_FUR, 1.4f); ell(0, -4, 5.2f, 5, f0, f1, M_FUR, 1.3f); for (int i = 0; i < 4; i++) line(-2.6f, 1.f + i * 2.4f, 2.6f, 1.f + i * 2.4f, 0.7f, dark(f1, 0.4f));  // ribs
    for (int i = -1; i <= 1; i += 2) tri(i * 3.2f, -9.5f, 1.8f, 3.4f, f0, f1, 0, 1, i * 2.4f); ell(0, -11, 3.7f, 4.2f, f0, f1, M_FUR, 1.2f); box(0, -15.4f, 1.9f, 3, 1.4f, f0, f1, M_FUR, 1.1f); ell(0, -18, 1.1f, 0.9f, INK, INK);
    for (int i = -1; i <= 1; i += 2) { ell(i * 1.7f, -12.4f, 0.8f, 0.8f, kind == 2 ? rgb(0xD0E0FF) : rgb(0xFFB040), rgb(0xE06018)); if (teeth >= 1) for (int k = 0; k < 2; k++) tri(i * 2.3f, -14.5f - k * 2.2f, 0.8f, teeth >= 3 ? 2.2f : 1.5f, rgb(0xF4ECD8), rgb(0xCBAD91), 0, 0.6f, i * 1.7f); }
    if (kind == 1) for (int i = 0; i < 3; i++) flame(0, 1.f + i * 4, 4.5f, time + i, PI);
}
static void hookAt(int col, bool barb) { Col c = K(col), d = dark(c, 0.4f); line(0, 7, 0, -4, 2.6f, c, M_METAL, 1.2f); ring(3.6f, -4, 3.7f, 2.8f, c, 1.6f, -PI / 2, 1.2f, M_METAL); tri(7.3f, -1.4f, 1.8f, 3, d, c, M_METAL, 1, PI + 0.1f); ring(0, 8.4f, 1.9f, 1.4f, c, 4, 0, 1, M_METAL); if (barb) { tri(5.2f, -1, 1, 2.4f, c, d, 0, 0.8f, -0.9f); tri(-2, -2, 1, 2.4f, c, d, 0, 0.8f, -1.2f); } }
// ---- the heroes besides the captain. Each has one thing you know it by from far away: a burning censer, a tall candle, a top hat, an axe, a clock.
static void axe(float s, bool blood, bool lit) {  // held at the origin, blade up the page
    if (lit) glow(0, -s * 0.8f, s * 0.9f, rgb(0xC02018, 0.7f)); line(0, s * 0.55f, 0, -s * 1.05f, s * 0.17f, K(0x7C5030), M_WOOD, 1.3f); Col m = K(0xA8B0BC), d = K(0x5C6472);
    for (int i = -1; i <= 1; i += 2) { Push p(at(0, -s * 0.74f, i * PI / 2)); trap(0, -s * 0.34f, s * 0.42f, s * 0.30f, 0.38f, m, d, M_METAL, 1.4f, PI); box(0, -s * 0.62f, s * 0.46f, s * 0.07f, 1, K(blood ? 0xB02820 : 0xE8ECF4), K(blood ? 0x701410 : 0xB0B8C8), 0, 0.8f); }
    box(0, -s * 0.74f, s * 0.13f, s * 0.24f, 1, d, dark(d, 0.4f), M_METAL, 1); tri(0, -s * 1.16f, s * 0.09f, s * 0.16f, m, d, M_METAL, 1);
}
static void clockFace(float r, float time, bool stopped) {
    ell(0, 0, r, r, K(0xC89838), K(0x7C5418), M_METAL, OW); ell(0, 0, r * 0.82f, r * 0.82f, K(0xE8DCC0), K(0xB8A078), M_BONE, 1); for (int i = 0; i < 12; i++) { float a = i * TAU / 12; line(cosf(a) * r * 0.62f, sinf(a) * r * 0.62f, cosf(a) * r * 0.74f, sinf(a) * r * 0.74f, i % 3 ? r * 0.05f : r * 0.11f, INK); }
    float t = stopped ? 0.6f : time; float h = -PI / 2 + floorf(t) * TAU / 60 * 5, m = -PI / 2 - floorf(t * 1.0f) * TAU / 12; line(0, 0, cosf(h * 0.37f) * r * 0.36f, sinf(h * 0.37f) * r * 0.36f, r * 0.12f, INK); line(0, 0, cosf(m) * r * 0.58f, sinf(m) * r * 0.58f, r * 0.08f, K(0x7C1414)); ell(0, 0, r * 0.09f, r * 0.09f, INK, INK);
}
static void candle(float x, float y, float h, float w, float time) {  // wax that has run down, and a flame that never stands still
    box(x, y - h / 2, w, h / 2, w * 0.4f, K(0xE8D8B0), K(0xA88C5C), M_BONE, 1.4f); for (int i = -1; i <= 1; i++) line(x + i * w * 0.7f, y - h + 1, x + i * w * 0.7f, y - h * (i ? 0.45f : 0.65f), w * 0.5f, K(0xF4E8C8)); line(x, y - h, x, y - h - 2.5f, 1.1f, INK); flame(x, y - h - 5, 5.2f, time + x);
}
static int g_heroArt = -1;  // which hero to draw, when it isn't the one in this game
static void drawHero(int hk, int lv, bool faces, float kick, float time) {
    switch (hk) {
    case H_CINDER: {  // a burnt habit, a bald red face, and a censer that swings
        ell(0, 7, 13, 10, K(0x3C3438), K(0x1C1618), M_FUR, OW); for (int i = -1; i <= 1; i++) line(i * 5.f, 5, i * 7.f, 15, 1.2f, K(0x141012)); if (lv >= 5) box(0, 15.2f, 9.5f, 1.4f, 1, K(0xD89830), K(0x905C18), M_PLASTIC, 0.9f);
        for (int i = lv >= 7 ? -1 : 1; i <= 1; i += 2) { float sw = sinf(time * 2.2f + i) * 3 + kick * i * 5, cx = i * 15.f + sw, cy = -16.f - kick * 5; line(i * 9.5f, 4, i * 12.f, -6, 5, K(0x3C3438), M_FUR, 1.3f); ell(i * 12.f, -7, 3.1f, 3.1f, K(0xA83C2C), K(0x702018), 0, 1.1f);
            line(i * 12.f, -8, cx, cy, 1.3f, K(0xA09078), M_METAL, 0.8f); glow(cx, cy, 15, rgb(0xE86820, 0.8f)); ell(cx, cy, 5, 5, K(0x8C7040), K(0x4C3818), M_METAL, 1.4f); for (int k = -1; k <= 1; k++) ell(cx + k * 2.6f, cy, 0.9f, 2, rgb(0xFFC860), rgb(0xE06018)); flame(cx, cy - 7, lv >= 9 ? 6.5f : 4.6f, time + i); }
        ell(0, 2.6f, 13.2f, 11.4f, K(0x34282C), K(0x181214), M_FUR, OW); ell(0, 0.6f, 11.2f, 10.2f, K(0xD8CCB8), K(0x94846C), M_FUR, 1.2f); head(9.4f, 0xA03828, 0x6C2018, 0xC05038, 0x8C2C20, 0.1f, 0xF0A030);  // the veil around it
        ell(0, 6.2f, 10.6f, 5.6f, K(0x34282C), K(0x181214), M_FUR, 1.3f); box(0, 5.4f, 1.1f, 3.6f, 0.4f, K(0xD89830), K(0x905C18), 0, 0.8f); box(0, 4.4f, 2.6f, 1, 0.4f, K(0xD89830), K(0x905C18), 0, 0.8f);
        if (lv >= 10) for (int i = 0; i < 5; i++) { float an = time * 1.5f + i * TAU / 5; flame(cosf(an) * 23, sinf(an) * 21, 5.5f, time + i); }
    } break;
    case H_TALLOW: {  // a slow loris under a brown hood, with a candle nearly as big as itself
        glow(0, -6, 44 + sinf(time * 7) * 2, rgb(0xE8A848, 0.55f)); ell(0, 7, 12.5f, 10, K(0x6C5034), K(0x3C2A1A), M_FUR, OW); line(-6, 12, 6, 12, 2, K(0xD8C8A0), 0, 1); line(4, 12, 5, 18, 1.6f, K(0xD8C8A0), 0, 1);
        for (int i = -1; i <= 1; i += 2) { line(i * 9.f, 5, i * 4.f, -12, 5, K(0x6C5034), M_FUR, 1.3f); }
        head(9.8f, 0x9C8468, 0x64503C, 0xE8D8BC, 0xB89C78, 2.6f, 0xE8A030); for (int i = -1; i <= 1; i += 2) ring(i * 3.6f, -3.2f, 4, 1.6f, K(0x4C3826), PI, 0, 0);
        ell(0, 5.2f, 12, 7.4f, K(0x6C5034), K(0x3C2A1A), M_FUR, OW); ell(0, 6.5f, 5, 3.8f, K(0xC8A888), K(0xA07C5C), M_CLAY, 1);  // a tonsure
        candle(0, -11, lv >= 5 ? 15.f : 11.f, 3.6f, time); for (int i = -1; i <= 1; i += 2) ell(i * 3.4f, -12.5f, 2.8f, 2.8f, K(0xC8A888), K(0xA07C5C), 0, 1.1f); if (lv >= 7) for (int i = -1; i <= 1; i += 2) { line(i * 3.f, -12, i * 11.f, -13, 2, K(0x9C7830), M_METAL, 1); candle(i * 11.f, -13, 8, 2.6f, time + i); }
        if (lv >= 10) for (int i = -2; i <= 2; i++) { float x = i * 4.6f, y = 7.5f - abs(i) * 1.6f; candle(x, y, 5, 1.6f, time + i * 0.7f); }
    } break;
    case H_PENNY: {  // a capuchin in a battered top hat, with a sack and a spade that has dug up more than potatoes
        line(-13, 16, -10, -14, 2.8f, K(0x8C5C34), M_WOOD, 1.2f); box(-9.4f, -18, 4.4f, 6, 2.4f, K(0x9098A4), K(0x545C68), M_METAL, 1.4f, 0.1f); ell(-9.2f, -21, 3, 2, K(0x5C4028), K(0x3C2818), M_DIRT);
        float sk = lv >= 9 ? 11.f : lv >= 7 ? 9.5f : lv >= 2 ? 8.f : 6.5f; ell(13, 9, sk, sk * 1.05f, K(0x9C7C50), K(0x5C4428), M_FUR, OW); tri(13, 9 - sk * 1.15f, sk * 0.42f, sk * 0.34f, K(0x9C7C50), K(0x5C4428), M_FUR, 1.2f, PI); line(13 - sk * 0.4f, 9 - sk * 0.92f, 13 + sk * 0.4f, 9 - sk * 0.92f, 1.6f, K(0xD8C8A0)); if (lv >= 7) for (int i = 0; i < 4; i++) gold(9.f + i * 3, 9 - sk - (i & 1) * 2.4f, 2.4f);
        ell(0, 6, 11.5f, 9, K(0x4C4458), K(0x282232), M_FUR, OW); line(-9, 4, -11, -6, 4.8f, K(0x4C4458), M_FUR, 1.3f); line(9, 4, 10, -7, 4.8f, K(0x4C4458), M_FUR, 1.3f); ell(-11, -7, 3, 3, K(0x5C4838), K(0x3C2C20), 0, 1.1f); ell(10, -8, 3, 3, K(0x5C4838), K(0x3C2C20), 0, 1.1f); gold(10, -11 - kick * 5, 3.4f);
        head(10, 0x4C3A30, 0x2C201A, 0xE8D0A8, 0xB89468, 3.0f); if (lv >= 4) { ring(3.6f, -3.4f, 3.4f, 1.5f, K(0xE0B040), PI, 0, 0.9f); line(6.6f, -2, 9, 5, 0.8f, K(0xE0B040)); }
        ell(0, 4.2f, 13.5f, 7.6f, K(0x34303C), K(0x1A161E), M_FUR, OW); ell(0, 6, 9, 6.4f, K(0x443E50), K(0x221E2A), M_FUR, 1.4f); ring(0, 6, 8.4f, 2, K(lv >= 5 ? 0xD8A030 : 0x8C2C28), PI, 0, 0); ell(0, 6.6f, 6, 4, K(0x544C62), K(0x342E40), M_FUR); if (lv >= 5) gold(0, 0.2f, 2.4f);
        if (lv >= 10) for (int i = 0; i < 6; i++) { float an = time * 1.6f + i * TAU / 6; gold(cosf(an) * 24, sinf(an) * 22, 3.2f); }
    } break;
    case H_AXE: {  // the biggest of them: orange fur, a black hood with two holes in it
        ell(0, 7, 16, 11, K(0xB05420), K(0x6C2C10), M_FUR, OW); for (int i = -3; i <= 3; i++) tri(i * 4.4f, 16.5f - abs(i) * 1.3f, 2.4f, 4.4f, K(0xA04C1C), K(0x642810), M_FUR, 1, PI); line(-12, 0, 11, 13, 3.4f, K(0x4C3424), M_WOOD, 1.2f);
        for (int i = -1; i <= 1; i += 2) { line(i * 14.f, 4, i * 14.f, -8, 6.6f, K(0xB05420), M_FUR, 1.4f); line(i * 14.8f, -3, i * 13.2f, -5, 7, K(0x3C2C24), M_WOOD, 1); }
        for (int i = lv >= 7 ? -1 : 1; i <= 1; i += 2) { Push p(at(i * 14.5f, -10 + kick * 5, i * (0.12f + kick * 0.7f), 1)); axe(lv >= 8 ? 20.f : lv >= 2 ? 18.f : 16.f, lv >= 5, lv >= 10); } for (int i = -1; i <= 1; i += 2) ell(i * 14.f, -9.5f, 3.8f, 3.8f, K(0x5C3A2C), K(0x3A2218), 0, 1.2f);
        ell(0, 0, 12, 11.4f, K(0x2C262C), K(0x121014), M_FUR, OW); tri(0, 13, 7, 7, K(0x2C262C), K(0x121014), M_FUR, 1.4f, PI); for (int i = -1; i <= 1; i += 2) { ell(i * 4.2f, -4.4f, 2.9f, 2.4f, K(0xC08860), K(0x8C5838), M_CLAY, 1.1f, i * 0.25f); ell(i * 4.2f, -4.4f, 2.0f, 1.7f, INK, INK, 0, 0, i * 0.25f); if (lv >= 4) ell(i * 4, -4.8f, 0.8f, 0.8f, rgb(0xF08030), rgb(0xC03010)); } line(0, -10, 0, 8, 0.9f, K(0x4C444C)); for (int i = 0; i < 4; i++) line(-1.6f, -2.f + i * 3, 1.6f, -2.f + i * 3, 0.8f, K(0x5C545C));
        if (lv >= 8) { skull(-9, 14, 4.6f); skull(9, 14, 4.6f); } if (lv >= 9) skull(0, 16, 5);
    } break;
    case H_NANA: {  // a tarsier in a night-blue shawl: mostly eyes, and a clock it holds in front like a tray
        ring(6, 16, 7, 2.4f, K(0x9C7C5C), 1.7f, 1.4f, 1); ell(0, 7, 12.5f, 9.5f, K(0x3C4468), K(0x1C2038), M_FUR, OW); for (int i = -3; i <= 3; i++) line(i * 3.4f, 13.5f, i * 3.8f, 17.5f - abs(i) * 0.7f, 1.2f, K(0x6C78A0), 0, 0.7f); if (lv >= 5) for (int i = 0; i < 5; i++) star(-8.f + i * 4, 10.f + (i & 1) * 2.5f, 1.5f, 4, 2.4f, K(0xE8E0C0), K(0xE8E0C0));
        for (int i = -1; i <= 1; i += 2) line(i * 9.f, 4, i * 7.f, -11, 4.2f, K(0x9C7C5C), M_FUR, 1.2f);
        { Push p(at(0, -17 - kick * 1.5f, 0, 1 + kick * 0.08f)); if (lv >= 7) glow(0, 0, 22, rgb(0x90A8E0, 0.7f)); clockFace(lv >= 7 ? 10.f : 8.5f, time, G.cdCry > HE[H_NANA].cd[0] - 5); } for (int i = -1; i <= 1; i += 2) { ell(i * 7.6f, -13.5f, 2, 3, K(0xC8A888), K(0x9C7858), 0, 1); }
        for (int i = -1; i <= 1; i += 2) { ell(i * 10.6f, 1, 5.2f, 3.4f, K(0x9C7C5C), K(0x6C5038), M_FUR, 1.4f, i * -0.5f); ell(i * 10.8f, 0.8f, 3.2f, 1.8f, K(0xC89C84), K(0x8C6450), M_CLAY, 0, i * -0.5f); } ell(0, 0, 10.6f, 9.6f, K(0xA88864), K(0x6C5038), M_FUR, OW);
        for (int i = -1; i <= 1; i += 2) { ell(i * 5.f, -3.4f, 5.4f, 5.4f, K(0x4C3828), K(0x2C2018), 0, 1); ell(i * 5.f, -3.6f, 4.5f, 4.5f, K(0xD89030), K(0x8C4C14), M_RUBBER); ell(i * 5.f, -3.6f, lv >= 4 ? 3.0f : 1.7f, lv >= 4 ? 3.0f : 1.7f, INK, INK); ell(i * 5.f - 1.4f, -5.4f, 0.8f, 0.8f, rgb(0xF4ECD8), rgb(0xF4ECD8)); } ell(0, -7.6f, 1.5f, 1.1f, INK, INK);
        ell(0, 6.4f, 10.6f, 5.6f, K(0x3C4468), K(0x1C2038), M_FUR, 1.5f); box(0, 1.8f, 8.8f, 1.5f, 1.4f, K(0x6C78A0), K(0x444C70), M_FUR, 1);  // the shawl over the back of the head
        if (lv >= 10) { ring(0, -2, 26, 1.6f, rgb(0x90A8E0, 0.8f)); for (int i = 0; i < 12; i++) { float an = i * TAU / 12 - floorf(time) * TAU / 60; ell(cosf(an) * 26, -2 + sinf(an) * 26, i % 3 ? 1.5f : 2.6f, i % 3 ? 1.5f : 2.6f, K(0xE8DCC0), K(0xC89838), M_BONE, 0.9f); } }
    } break;
    }
    (void)faces;
}
static void drawTower(int type, int a, int b, float ang, float kick, float time, int lv = 1, float orb = 0, bool inShop = false) {
    Vivid vv(0.38f); float rot = ang + PI / 2; bool faces = inShop && facesYou(type); if (faces) rot += PI;  // in the shop and the book, the troop looks at you
    Push lift(at(0, faces ? -4.f : 0)); shadow(2, 7, TD[type].r * 1.15f, TD[type].r * 0.95f);
    switch (type) {
    case T_DART: {
        Push p(at(0, 0, rot)); Push q(at(0, kick * 2)); Col f0 = K(0xA86E38), f1 = K(0x7A4A20);
        ring(8, 15, 6.5f, 3, f1, 1.7f, 2.2f, 1.1f);
        if (b >= 4) cape(faces, K(0x38A048), K(0x1C6C30), true);
        ell(0, 6, 11.5f, 9, f0, f1, M_FUR, OW); if (b >= 4) for (int i = -1; i <= 1; i += 2) ell(i * 11.f, 5, 4.4f, 3.6f, K(0xFFE060), K(0xD89020), M_PLASTIC, 1.2f);
        if (b >= 3) for (int i = -1; i <= 1; i += 2) { box(i * 12.5f, 9, 5, 6.5f, 2, K(0x5C80B8), K(0x38547F), M_PLASTIC, 1.4f); box(i * 12.5f, 7, 5, 1.6f, 0.5f, K(0xF4F0E4), K(0xF4F0E4), 0, 0.8f); for (int k = -1; k <= 1; k++) tri(i * 12.5f + k * 3, 17, 1.5f, 3, K(0xF0F4FC), K(0xA8B0C0), 0, 0.8f, PI); }  // dart bags
        Col sh = K(a >= 4 ? 0xFFD040 : a >= 3 ? 0xD0D8E4 : 0xC88C48), tp = K(a >= 4 ? 0xFFF0A0 : 0xF0F4FC); float L = a >= 3 ? 21.f : a >= 1 ? 14.f : 9.f, W = a >= 3 ? 3.6f : 2.6f;
        for (int i = b >= 2 ? -1 : 1; i <= 1; i += 2) { line(i * 10.f, 4, i * 13.5f, -7, 5, f0, M_FUR, 1.3f); if (kick < 0.5f || inShop) dart(i * 14.f, -9, L, sh, tp, W); ell(i * 13.5f, -8, 3.4f, 3.4f, K(0xF4CFA0), K(0xDDAE78), 0, 1.2f); if (a >= 1) line(i * 11.4f, -3.4f, i * 15.6f, -4.6f, 4.4f, K(a >= 4 ? 0xFFD040 : 0x38A8E0), 0, 1.1f); }
        head(10.5f, 0xA86E38, 0x7A4A20, 0xF4CFA0, 0xDDAE78, 4.6f);
        if (b >= 1) { Col cp = K(b >= 4 ? 0xFFC830 : 0x2A7AD8); ell(0, 4.6f, 10.6f, 7.2f, cp, dark(cp, 0.3f), M_PLASTIC, OW); box(0, -0.8f, 8.6f, 2.2f, 2, light(cp, 0.12f), dark(cp, 0.15f), M_PLASTIC, 1.3f); ell(0, 5, 1.6f, 1.6f, K(0xFFFFFF), K(0xE0E0E8), 0, 0.9f); }  // a baseball cap
        if (a >= 2) { box(0, -2.6f, 10, 1.5f, 1, K(0x3A3030), K(0x3A3030)); for (int i = -1; i <= 1; i += 2) ell(i * 3.8f, -3.6f, 3.7f, 3.5f, K(0x8CF0A0), K(0x30A850), M_RUBBER, 1.6f); }
        if (a >= 4) pip(0, 5.5f, 0xFFE060);
    } break;
    case T_TACK: {
        bool hot = a >= 3; Col c0 = K(hot ? 0x5A4A48 : b >= 3 ? 0x5C80B8 : 0xD85040), c1 = K(hot ? 0x342A2C : b >= 3 ? 0x38547F : 0x962C24);
        int n = b >= 2 ? 16 : b >= 1 ? 12 : 8; for (int i = 0; i < n; i++) { float an = i * TAU / n + 0.2f; Push s(at(cosf(an) * 14, 1 + sinf(an) * 14, an + PI / 2)); box(0, 0, n > 12 ? 2.f : 2.8f, 5.5f, 1, K(0xC8CED8), K(0x8890A0), M_METAL, 1.2f); if (b >= 3) tri(0, -7.5f, 3, 5, K(0xF4F8FF), K(0xA8B8D0), 0, 1); }
        for (int i = 0; i < tmin(a, 2); i++) { float sd = i ? -1.f : 1.f; Push k(at(sd * 17, 6, time * 2.4f)); line(0, 0, 0, -8, 2.6f, K(0x9098A8), 0, 1); ell(0, -8, 2.8f, 2.8f, K(0xC88C48), K(0x8C5A2C), M_WOOD, 1.1f); }
        ell(0, 2, 14, 13.5f, c1, dark(c1, 0.4f), M_PLASTIC, OW); float s = 1 + kick * 0.12f; Push p(at(0, 0, 0, s));
        ell(0, -1, 13, 12.5f, c0, c1, M_PLASTIC, OW); for (int i = 0; i < 6; i++) ell(cosf(i * TAU / 6) * 10, -1 + sinf(i * TAU / 6) * 9.6f, 1.2f, 1.2f, light(c0, 0.5f), light(c0, 0.5f));
        if (hot) { glow(0, -1, 17, K(0xFF7020, 0.8f)); ell(0, -1, 7.5f, 7.2f, K(0xFFD050), K(0xE84010), M_LAVA, 1.4f); int m = a >= 4 ? 9 : 4; float R = a >= 4 ? 13.f : 4.f; for (int i = 0; i < m; i++) { float an = i * TAU / m + time * 0.9f; flame(cosf(an) * R, -2 + sinf(an) * R, a >= 4 ? 7.f : 5.5f, time + i, a >= 4 ? an + PI / 2 : 0); } }
        else { ell(0, -1, 6.5f, 6.2f, K(0x4C4854), K(0x2C2A34), M_METAL, 1.4f); for (int i = 0; i < 3; i++) tri(-3.f + i * 3, -1.5f, 1.2f, 3.2f, K(0xF0F4FC), K(0xB0B8C8), 0, 0.7f); }
        if (b >= 4) { star(0, -1, 12, 12, 5, K(0xF0F4FC), K(0x98A8C0), M_METAL, 1.4f, time * 5); gold(0, -1, 4); }
    } break;
    case T_RANG: {
        Push p(at(0, 0, rot)); Push q(at(0, kick * 1.5f));
        for (int i = 0; i < 7; i++) { float t = i / 6.f, x = 3 + sinf(t * 3.2f) * 13, y = 10 + t * 13; ell(x, y, 4 - t * 0.8f, 3.4f, K(i & 1 ? 0x2C2A30 : 0xF4F2F0), K(i & 1 ? 0x1C1A20 : 0xD0CCD0), M_FUR, 1.2f); }
        ell(0, 6, 11, 9, K(0xB4B8C0), K(0x848892), M_FUR, OW); Col rc = K(a >= 2 ? 0x8C909C : b >= 4 ? 0xFFC830 : b >= 3 ? 0xC8D0DC : 0xE88A2C); float rs = a >= 1 ? 13.f : 8.f;
        for (int i = b >= 2 ? -1 : 1; i <= 1; i += 2) { line(i * 9.f, 4, i * 13.f, -7, 4.8f, K(0xB4B8C0), M_FUR, 1.3f); if (inShop || (a < 3 && kick < 0.5f)) rang(i * 15.f, -14, rs, rc, i * 0.5f, b >= 3); ell(i * 13.f, -8, 3.2f, 3.2f, K(0x3A363E), K(0x28242C), 0, 1.1f); if (b >= 1) line(i * 10.6f, -4.2f, i * 15.4f, -5.8f, 4.2f, K(b >= 4 ? 0xFFD040 : 0x38A8E0), 0, 1.1f); }
        head(10.5f, 0xBCC0C8, 0x8A8E98, 0xFAF8F4, 0xE0DCD8, 4.4f, 0xE07010);
        for (int i = -1; i <= 1; i += 2) { ell(i * 3.7f, -3.6f, 4.1f, 4.1f, K(0x2C2830), K(0x2C2830)); ell(i * 3.7f, -3.8f, 2.6f, 2.9f, K(0xFFB030), K(0xF08818), 0, 0.8f); ell(i * 3.5f, -4.4f, 1.2f, 1.6f, INK, INK); }
        ell(0, -8.8f, 1.8f, 1.3f, INK, INK);
        if (a >= 2) band(10.5f, K(0x7C808C)); if (a >= 3) ring(0, 0, 14.5f, 2, K(0x8CE0FF, 0.9f), 1.1f, time * 4); if (a >= 4) for (int i = 0; i < 3; i++) { float an = time * 2 + i * TAU / 3; rang(cosf(an) * 18, sinf(an) * 18, 5, K(i == 0 ? 0xE88A2C : i == 1 ? 0x38A8E0 : 0xFFD040), an); }
        if (b >= 4) { for (int i = -2; i <= 2; i++) tri(i * 3.8f, 4.5f, 2.2f, 4, K(0xFFE060), K(0xE8A020), M_PLASTIC, 1.1f, PI); box(0, 1.8f, 9.5f, 1.6f, 1, K(0xFFE060), K(0xE8A020), M_PLASTIC, 1); }
    } break;
    case T_CANNON: {
        ell(0, 2, 17, 16, K(0xA87440), K(0x7C5028), M_WOOD, OW);
        for (int i = 0; i < (a >= 3 ? 5 : 2); i++) nut(-13.f + (i % 3) * 5, 11.f - (i / 3) * 5, 3.6f);
        Push p(at(0, 0, rot)); for (int i = -1; i <= 1; i += 2) { ell(i * 14.f, 3, 4.5f, 8.5f, K(0x9C6A38), K(0x6C4420), M_WOOD, 1.4f); ell(i * 14.f, 3, 1.8f, 3, K(0xFFD040), K(0xD08820), 0, 0.8f); }
        float w = a >= 4 ? 11.f : 9.f, L = b >= 1 ? 19.f : 14.f; Col c0 = K(b >= 3 ? 0x6C8C48 : a >= 3 ? 0xC04830 : 0x60646E), c1 = K(b >= 3 ? 0x465E2C : a >= 3 ? 0x842C1C : 0x363A44);
        if (b >= 4) for (int i = -1; i <= 1; i += 2) { box(i * 10.f, -8, 3.4f, 12, 2, K(0x5C6068), K(0x3A3E48), M_METAL, 1.4f); tri(i * 10.f, -23, 3.4f, 4.5f, K(0xE0282C), K(0xA01C20), M_PLASTIC, 1.3f); }
        Push q(at(0, kick * 4)); box(0, -L * 0.45f, w, L, 5, c0, c1, M_PLASTIC, OW); box(0, -L * 1.4f, w + 2.2f, 3.4f, 2, K(a >= 1 ? 0xFFD040 : 0x8C929E), K(a >= 1 ? 0xD08820 : 0x5C626E), M_PLASTIC, 1.4f); ell(0, -L * 1.4f - 1, w * 0.66f, 2.3f, K(0x1A1614), K(0x1A1614));
        for (int i = 0; i < 2; i++) box(0, 3.f - i * 9, w + 0.6f, 1.5f, 0.5f, K(0xE0C48C), K(0xB8945C), 0, 0.9f);
        if (a >= 2) for (int i = 0; i < 4; i++) tri(-7.5f + i * 5, -12.5f, 2, 3.4f, K(0xF0F4FC), K(0xB8C0D0), 0, 0.8f);
        if (b >= 2) for (int i = -1; i <= 1; i += 2) for (int k = 0; k < 2; k++) ring(i * (11.f + k * 4), -L * 1.4f, 6, 1.7f, K(0xFFFFFF, 0.9f), 0.7f, i < 0 ? PI : 0, 0.7f);
        if (b >= 3) for (int i = -1; i <= 1; i++) line(i * 4.f - 3, -3, i * 4.f, -6, 2.2f, K(0xFFE060)); if (a >= 4) for (int i = -2; i <= 2; i++) ell(sinf(i * 0.6f) * 12, 9 + cosf(i * 0.6f) * 5, 3, 8, K(0x5CB83C), K(0x34801C), M_LEAF, 1.1f, -i * 0.6f);
        line(0, L * 0.5f, 3, L * 0.5f + 7, 2, K(0xF4E8D0), 0, 0.8f); glow(3, L * 0.5f + 8, 6 + sinf(time * 20) * 1.5f, K(0xFFB040));
    } break;
    case T_SNOW: {
        if (b >= 3) { star(0, 4, 21, 9, 4, K(0xC8ECFC), K(0x6CB4E0), M_PLASTIC, OW, 0.2f); } else ell(0, 6, b >= 1 ? 20.f : 17.f, b >= 1 ? 15.f : 13.f, K(0xFFFFFF), K(0xC4DCEC), M_SNOW, OW);
        if (a >= 2) { int n = a >= 3 ? 8 : 5; for (int i = 0; i < n; i++) { float an = i * TAU / n + (a >= 4 ? time * 0.8f : 0.3f), R = a >= 3 ? 19.f : 17.f; tri(cosf(an) * R, sinf(an) * R, a >= 3 ? 3.6f : 2.6f, a >= 3 ? 7.5f : 5.f, K(0xF0FCFF), K(0x78C0EC), M_PLASTIC, 1.1f, an + PI / 2); } }
        Push p(at(0, 0, rot)); float br = 1 + kick * 0.08f; ell(0, 6, (b >= 1 ? 14.f : 12.f) * br, 9.5f, K(0xF4EEE4), K(0xC8BCAC), M_FUR, OW);
        for (int i = -1; i <= 1; i += 2) line(i * 10.f, 4, i * 9.f, -7, 5, K(0xF4EEE4), M_FUR, 1.3f);
        ell(0, 0, 13, 12, K(0xFFFAF0), K(0xD8CCBC), M_FUR, OW); head(10, 0xF8F2E8, 0xD0C4B4, 0xF08C78, 0xD86450, 3.4f);
        if (b >= 2) { ell(0, 4, 10, 6.5f, K(0x3C78C0), K(0x28548C), M_FUR, 1.5f); box(0, -0.4f, 10.5f, 2, 2, K(0xFFFFFF), K(0xD8E4F0), M_FUR, 1.2f); ell(0, 10, 3, 3, K(0xFFFFFF), K(0xD8E4F0), M_FUR, 1.1f); }
        if (a >= 1) { float t = fmodf(time * 0.9f, 1.f); for (int i = -1; i <= 1; i++) { float d = 11 + t * 8 + abs(i) * -1.5f; ell(i * (3 + t * 4), -d, 2.4f + t * 1.6f, 2.4f + t * 1.6f, K(0xFFFFFF, 1 - t * 0.7f), K(0xD0ECFC, 1 - t * 0.7f), 0, 0.7f); } }
        if (b >= 4) for (int i = -2; i <= 2; i++) tri(i * 4.2f, 5.5f - abs(i), 2.5f, 6, K(0xF0FCFF), K(0x60B8F0), M_PLASTIC, 1.2f, PI + i * -0.16f);
        if (a >= 4) for (int i = 0; i < 6; i++) { float an = -time * 2 + i * TAU / 6; star(cosf(an) * 24, sinf(an) * 24, 3.4f, 6, 3, K(0xFFFFFF), K(0xFFFFFF), 0, 0.8f); }
    } break;
    case T_SAP: {
        Col s0 = K(a >= 2 ? 0xB0F060 : 0xFFC850), s1 = K(a >= 2 ? 0x58B020 : 0xD88818);
        ell(3, 9, 14, 8, s0, s1, M_RUBBER, 1.3f); Push p(at(0, 0, rot)); Push q(at(0, kick * 2.5f));
        ring(-8, 14, 6, 2.6f, K(0xC86818), 1.7f, 1.2f, 1.1f);
        if (b >= 3) for (int i = -1; i <= 1; i += 2) { box(i * 6.f, 12, 4.6f, 8, 4, s0, s1, M_RUBBER, 1.4f); box(i * 6.f, 5.4f, 3, 1.6f, 1, K(0x8C929E), K(0x5C626E), M_METAL, 1); }
        ell(0, 5, 10, 8, K(0xF09030), K(0xC06018), M_FUR, OW);
        for (int i = -1; i <= 1; i += 2) line(i * 9.f, 3, 5.f + i * 3, -9, 4.4f, K(0xF09030), M_FUR, 1.2f);
        float nz = b >= 4 ? 6.5f : b >= 1 ? 5.f : 3.2f; box(6, -12, 3.2f, 8, 1.5f, K(0x8C929E), K(0x5C626E), M_METAL, 1.3f); trap(6, -21, nz, 3.4f, 0.55f, K(0xFFD040), K(0xC88820), M_PLASTIC, 1.3f, PI); ell(6, -11, 4.6f, a >= 1 ? 6.f : 4.6f, s0, s1, M_RUBBER, 1.3f);
        if (b >= 2) { line(6, -13, 16 - kick * 4, -13, 2.6f, K(0x8C929E), 0, 1); box(16 - kick * 4, -13, 2, 5.5f, 1.5f, K(0xE0282C), K(0xA01C20), M_PLASTIC, 1.2f); }
        star(0, 0, 13.5f, 14, 8, K(0xFFA83C), K(0xD87018), M_FUR, OW); head(8.6f, 0xF89834, 0xD07018, 0xF8DCB8, 0xE0B484, 2.6f);
        if (a >= 1) { ell(-9, -6, 2.6f, 4, s0, s1, M_RUBBER, 1); ell(9, 5, 2.2f, 3.2f, s0, s1, M_RUBBER, 1); }
        if (a >= 2) for (int i = 0; i < 3; i++) { float t = fmodf(time * 0.7f + i * 0.33f, 1.f); ell(6 + sinf(i * 2.f + time * 2) * 5, -13 - t * 14, 2.4f * (1.1f - t), 2.4f * (1.1f - t), K(0xD0FF90), K(0x78D030), 0, 0.8f); }
        if (a >= 3) { box(0, -1, 8.6f, 1.3f, 1, K(0x3A3030), K(0x3A3030)); for (int i = -1; i <= 1; i += 2) ell(i * 3.1f, -3, 3.4f, 3.2f, K(0xD0FF90), K(0x58B020), M_RUBBER, 1.3f); }
        if (a >= 4) { ring(0, 0, 19, 2.4f, K(0xB0F060, 0.85f)); ell(0, 5, 7, 4, K(0xFFE040), K(0xD8A818), M_PLASTIC, 1.3f); tri(0, 5, 2.4f, 2.4f, INK, INK); } if (b >= 4) for (int i = 0; i < 2; i++) { float x = -3.f - i * 8; line(x, -9, x, -17, 4.6f, K(0x8C929E), M_PLASTIC, 1.3f); trap(x, -20, 5, 3.4f, 0.55f, K(0xFFD040), K(0xC88820), M_PLASTIC, 1.3f, PI); ell(x, -25, 2.2f, 3, s0, s1, M_RUBBER, 0.9f); }  // three nozzles
    } break;
    case T_SNIPER: {
        Push p(at(0, 0, rot)); Push q(at(0, kick * 3)); Col f0 = K(0x9C8A64), f1 = K(0x6C5C40);
        ring(9, 14, 6, 2.6f, f1, 1.7f, 2.2f, 1.1f); ell(0, 6, 13, 10, K(0x6C8448), K(0x48602C), M_FUR, OW);
        if (b >= 2) for (int i = 0; i < 6; i++) box(-8.f + i * 3.2f, 3.f + i * 1.9f, 1.3f, 2.4f, 0.8f, K(0xFFD040), K(0xC88820), M_PLASTIC, 0.8f, 0.5f);
        if (b >= 3) { ell(-11, 12, 5.5f, 5.5f, K(0xC89C5C), K(0x946830), M_FUR, 1.3f); text(-11, 9, "$", 6, K(0x5C3C14), 0, 1.3f); }
        float L = a >= 4 ? 25.f : a >= 1 ? 20.f : 14.f; Col g0 = K(a >= 4 ? 0xFFD040 : a >= 2 ? 0x8C96A8 : 0x5C5450), g1 = K(a >= 4 ? 0xC88820 : a >= 2 ? 0x586274 : 0x38302E); int bars = b >= 4 ? 2 : 1;
        for (int i = 0; i < bars; i++) { float x = 8 + (bars == 2 ? (i ? 2.6f : -2.6f) : 0); line(x, -8, x, -8 - L, a >= 3 ? 4.4f : 3.2f, g0, M_PLASTIC, 1.3f); if (a >= 3) box(x, -8 - L, 3.6f, 3.4f, 1, g0, g1, M_METAL, 1.2f); }
        if (b >= 2) { line(8, -13, 14.5f, -11, 2.4f, K(0xB0B8C8), 0, 1); ell(15, -10.8f, 2.7f, 2.7f, K(0xFFD040), K(0xC88820), M_PLASTIC, 1.1f); }
        box(8, -3, 3.4f, 8, 1.5f, K(0x9C6434), K(0x6C4020), M_WOOD, 1.3f); if (b >= 4) ell(8, -7, 5.5f, 4.5f, K(0x5C6068), K(0x3A3E48), M_METAL, 1.3f);
        for (int i = -1; i <= 1; i += 2) { line(i * 11.f, 4, i > 0 ? 9.f : 5.f, i > 0 ? 1.f : -11.f, 4.8f, K(0x6C8448), M_FUR, 1.3f); ell(i > 0 ? 9.f : 5.f, i > 0 ? 0.f : -12.f, 3, 3, K(0xD8A088), K(0xB87860), 0, 1.1f); }
        for (int i = -1; i <= 1; i += 2) ell(i * 9.f, -2, 5, 7, K(0xC0B088), K(0x8C7C54), M_FUR, OW, i * 0.35f);  // a baboon's side fur and long dark muzzle
        head(10, 0xA89670, 0x74643F, 0xB09078, 0x8C6C58, 3); ell(0, -9, 3.8f, 5.4f, K(0x7C6458), K(0x54423C), 0, 1.3f); for (int i = -1; i <= 1; i += 2) { ell(i * 1.3f, -12.6f, 0.7f, 0.6f, INK, INK); line(i * 1.6f, -5.2f, i * 6.4f, -6.2f, 1.9f, K(0x54452C)); }
        ell(0, 3.4f, 11.5f, 7.4f, K(0x5C7838), K(0x3C5424), M_FUR, OW); ell(-4, 4.5f, 3, 2, K(0x7C9850), K(0x7C9850)); ell(4, 2.4f, 2.6f, 1.8f, K(0x34481C), K(0x34481C)); ell(3, 7, 2.6f, 1.6f, K(0x7C9850), K(0x7C9850));
        if (b >= 1) { ell(3.5f, -4, 3.8f, 3.8f, K(0x3A3E48), K(0x24262E), M_METAL, 1.3f); ell(3.5f, -4.4f, 2.5f, 2.5f, K(0x90FFA8), K(0x28C050), M_RUBBER); glow(3.5f, -4.4f, 8, K(0x60FF80, 0.5f)); }
        if (a >= 2) { box(8, -11, 2.8f, 4.4f, 1.5f, K(0x3A3E48), K(0x24262E), M_METAL, 1.1f); ell(8, -15.4f, 2.8f, 1.8f, K(0x9CE0FF), K(0x48A0E0), 0, 1); }
        if (a >= 3) { Col cr = K(a >= 4 ? 0xFFE060 : 0xFFFFFF); ring(0, 4.4f, 3.4f, 1.5f, cr); line(-5.5f, 4.4f, 5.5f, 4.4f, 1.3f, cr); line(0, -1, 0, 9.8f, 1.3f, cr); } if (b >= 3) pip(-7, 7, 0xFFE060, 3.4f);
    } break;
    case T_BOAT: {
        ring(0, 2, 20 + sinf(time * 2) * 1.2f, 2, K(0xFFFFFF, 0.45f)); Push p(at(0, sinf(time * 2.2f + orb) * 1.0f, rot)); Push q(at(0, kick * 2));
        bool navy = a >= 4, steel = b >= 4; Col h0 = K(navy ? 0xF4F4F4 : steel ? 0x8C98A8 : 0xE85840), h1 = K(navy ? 0xC0C8D4 : steel ? 0x5C6878 : 0xA83020), d0 = K(navy ? 0x2C5090 : steel ? 0x5C6878 : 0xDCA868), d1 = K(navy ? 0x1C3460 : steel ? 0x48525F : 0xBC8444);
        box(0, 15, 9.5f, 7.5f, 2, h0, h1, M_PLASTIC, OW); put(S_BALLOON, M_PLASTIC, 0, -1, 12.5f, 24, h1, h0, OW, PI); box(0, 14.6f, 7.6f, 5.6f, 1, d0, d1, M_WOOD); put(S_BALLOON, M_PLASTIC, 0, 0, 9.6f, 20, d1, d0, 0, PI);  // pointed bow, flat stern
        for (int i = -1; i <= 1; i += 2) ring(i * 11.f, 13, 2.8f, 1.8f, K(0xFFFFFF), PI, 0, 1);
        int side = b >= 4 ? 4 : b >= 3 ? 3 : b >= 2 ? 1 : 0; for (int i = 0; i < side; i++) for (int j = -1; j <= 1; j += 2) { float y = 10.f - i * 6; line(j * 9.f, y, j * 16.f, y - 5, 3.4f, K(0x4C505A), M_PLASTIC, 1.1f); }
        if (a >= 3) for (int j = -1; j <= 1; j += 2) for (int k = 0; k < (a >= 4 ? 2 : 1); k++) { float x = j * (6.5f + k * 4.2f); box(x, 3.f + k * 3, 2.2f, 8, 2, K(0x58A048), K(0x346C28), M_PLASTIC, 1.1f); ell(x, -4.f + k * 3, 2.2f, 2.6f, K(0xE0282C), K(0xA01C20), 0, 1); }
        float gl = a >= 1 ? 13.f : 8.f; for (int i = -1; i <= 1; i += 2) line(i * 2.4f, -10, i * 2.4f, -10 - gl, 2.8f, K(0x5C626E), M_PLASTIC, 1.1f); ell(0, -9, 5.6f, 5.6f, K(0x8C96A8), K(0x586274), M_METAL, 1.4f);
        if (b >= 1) { box(0, -2.4f, 5, 2, 0.8f, K(0xFFD040), K(0xC88820), M_PLASTIC, 1); for (int i = -1; i <= 1; i++) ell(i * 3.f, -2.4f, 1.1f, 1.5f, K(0x5C3C14), K(0x5C3C14)); }
        { Push m(at(0, 8.5f, inShop ? PI : 0, 0.72f)); ell(0, 5, 11, 8, K(0xFFFFFF), K(0xC8D0DC), M_FUR, OW); head(10.5f, 0xA86E38, 0x7A4A20, 0xF4CFA0, 0xDDAE78, 4.6f); ell(0, 5, 8, 5, K(navy ? 0x2C5090 : 0xFFFFFF), K(navy ? 0x1C3460 : 0xD0D8E4), M_PLASTIC, OW); if (navy) pip(0, 5, 0xFFE060, 4.4f); }
        if (a >= 2) { ell(-6, -4, 3.4f, 3.4f, K(0xFFFCD0), K(0xFFE060), M_RUBBER, 1.2f); tri(-6, -18, 7, 12, K(0xFFF8B0, 0.35f), K(0xFFF8B0, 0.12f), 0, 0, PI); }
        if (a >= 4 || b >= 4) { line(0, 17, 0, 24, 1.8f, K(0xF4F0E4), 0, 0.9f); box(4.5f, 23, 4.5f, 2.6f, 0.5f, K(0xE0282C), K(0xA01C20), 0, 1); }
    } break;
    case T_PLANE: {
        box(0, 2, 17, 14, 4, K(0xC8A468), K(0xA48048), M_DIRT, OW); box(0, 2, 7, 14, 1, K(0x7C808A), K(0x646872), M_DIRT); for (int i = 0; i < 3; i++) box(0, -7.f + i * 9, 1.2f, 2.5f, 0.4f, K(0xFFFFFF), K(0xFFFFFF)); for (int i = -1; i <= 1; i += 2) for (int k = 0; k < 2; k++) ell(i * 9.5f, -8.f + k * 20, 1.8f, 1.8f, K(0xFFE060), K(0xFFE060), 0, 0.8f);
        if (a >= 1) for (int i = 0; i < tmin(a, 3); i++) dart(-13.f + i * 2.6f, 4, 5, K(0xC88C48), K(0xF0F4FC), 1.6f); if (b >= 1) for (int i = 0; i < tmin(b, 3); i++) nut(13, 9.f - i * 6, 2.8f);
    } break;
    case T_MAGE: {
        bool red = a >= 3, blue = b >= 3; Col r0 = K(red ? 0xE04828 : blue ? 0x3C78D8 : 0x8A50C0), r1 = K(red ? 0x98241C : blue ? 0x24488C : 0x5A2C88); Push p(at(0, 0, rot)); Push q(at(0, kick * 1.5f));
        if (a >= 4) for (int i = -1; i <= 1; i += 2) for (int k = 0; k < 3; k++) flame(i * (13.f + k * 4), 4.f + k * 3, 10.f - k * 1.5f, time + k, i * (1.0f + k * 0.25f));
        ell(0, 6, 13.5f, 10.5f, r0, r1, M_FUR, OW); line(10, 4, 12, -5, 5, r0, M_FUR, 1.3f); line(-10, 4, -8, -8, 5, r0, M_FUR, 1.3f);
        line(13, 6, 13, -15, 3, K(0x9C6434), M_WOOD, 1.1f); { float s = b >= 1 ? 6.f : 4.4f; Col o = K(a >= 1 ? 0xFF9030 : blue ? 0x70D0FF : 0xD880FF); glow(13, -18, s * 2.6f, fade(o, 0.8f)); if (a >= 1) flame(13, -20, 9 + s * 0.6f, time, faces ? PI : 0); else ell(13, -18, s, s, light(o, 0.5f), o, M_RUBBER, 1.3f); if (b >= 1) ring(13, -18, s + 2, 1.8f, K(0xFFD040), 1.9f, PI / 2, 0.9f); }
        star(0, 0, 13, 12, 7, K(0xF0B840), K(0xB88020), M_FUR, OW); head(10, 0x7C6844, 0x54462C, 0x68A8F0, 0x3C78D0, 3);
        box(0, -6.6f, 1.9f, 4.4f, 1.8f, K(0xF04830), K(0xC02818), 0, 0.9f); ell(0, -10.4f, 2.7f, 2, K(0xF04830), K(0xC02818), 0, 1); eyes(0, -3.6f, 3.9f, 2.3f);
        ell(0, 3, 13, 5, r0, r1, M_PLASTIC, OW); box(0, 5, 7, 1.8f, 1, K(0xFFD040), K(0xD89020), 0, 0.9f); tri(1.5f, 14, 7, 10, r1, r0, M_FUR, OW, PI - 0.12f); pip(0, 11, 0xFFE880, 3);
        if (a >= 2) for (int i = -1; i <= 1; i += 2) flame(i * 12.f, 0, 6, time + i, i * 0.5f); if (red) for (int i = -1; i <= 1; i += 2) tri(i * 9.f, 0.5f, 2.6f, 6, K(0xFFF0D0), K(0xD8B080), M_PLASTIC, 1.2f, i * 0.5f);
        if (b >= 2) { ell(0, 1.2f, 4, 2.8f, K(0xFFFFFF), K(0xD8FFD8), 0, 1.2f); ell(0, 0.8f, 1.9f, 1.9f, K(0x40E070), K(0x20A048)); glow(0, 1, 9, K(0x60FF90, 0.6f)); }
        if (blue) { int n = b >= 4 ? 5 : 2; for (int i = 0; i < n; i++) { float an = time * 2.5f + i * TAU / n, x = cosf(an) * 18, y = 1 + sinf(an) * 16; glow(x, y, 8, K(0x90E0FF)); line(x - 2, y - 4, x + 1.5f, y, 1.8f, K(0xFFFFFF)); line(x + 1.5f, y, x - 1.5f, y + 4, 1.8f, K(0xFFFFFF)); } }
    } break;
    case T_MILL: {
        bool danger = a >= 3; Col c0 = K(danger ? 0xD04834 : 0xB07C44), c1 = K(danger ? 0x8C2C20 : 0x7C5228);
        int ch = b >= 4 ? 5 : b >= 3 ? 3 : 1; for (int i = 0; i < ch; i++) { float an = PI / 2 + (i - (ch - 1) * 0.5f) * 0.62f; Push s(at(cosf(an) * 15, 2 + sinf(an) * 13, an - PI / 2)); trap(0, 2, 5, 4.5f, 0.7f, K(0x9CA4B4), K(0x646C7C), M_METAL, 1.3f); }
        box(0, 1, 16, 13, 3, c0, c1, danger ? M_PLASTIC : M_WOOD, OW); if (!danger) for (int i = -1; i <= 1; i++) line(i * 8.f, -11, i * 8.f, 13, 1.1f, K(0x5C3C1C, 0.7f));
        gear(-15, 4, 7, time * (b >= 1 ? 2.2f : 0.7f), K(b >= 4 ? 0xFFD040 : 0xC08848)); if (b >= 1) gear(-14, -8, 4.6f, -time * 3.2f, K(0xB0B8C8));
        if (b >= 2) { box(13, -10, 4, 5, 1, K(0xA85C44), K(0x74382C), M_PLASTIC, 1.4f); ell(13, -13, 3, 1.6f, K(0x2C2420), K(0x2C2420)); for (int i = 0; i < 3; i++) { float t = fmodf(time * 0.6f + i * 0.33f, 1.f); ell(13 + sinf(t * 5 + i) * 3, -15 - t * 14, 2.5f + t * 3, 2.5f + t * 3, K(0xFFFFFF, 0.8f - t * 0.7f), K(0xE0E4EC, 0.8f - t * 0.7f)); } }
        ell(1, -1, 10.5f, 9.5f, K(0x3A2A1C), K(0x24180F), 0, 1.4f); int n = a >= 1 ? 9 : 5; Col s0 = K(a >= 2 ? 0xF4F8FF : 0xE8C080), s1 = K(a >= 2 ? 0x98A8C0 : 0xA87434);
        for (int i = 0; i < n; i++) { float an = i * 2.4f, d = sqrtf(i / (float)n) * 7.5f; tri(1 + cosf(an) * d, -1 + sinf(an) * d - kick * 2 * (i & 1), 2.2f, 4, s0, s1, 0, 1, sinf(i * 1.7f) * 0.5f); }
        if (a >= 3) for (int i = 0; i < 6; i++) tri(-12.5f + i * 5, -14, 2.2f, 5, K(0xF4F8FF), K(0x98A8C0), 0, 1); if (a >= 4) { tri(8, 9, 7, 6, K(0xFFE040), K(0xF0B010), 0, 1.6f); line(8, 7, 8, 10, 2, INK); ell(8, 13, 1.1f, 1.1f, INK, INK); }
    } break;
    case T_DRUMS: {
        float bt = powf(fabsf(sinf(time * (a >= 2 ? 6.3f : 3.9f))), 6); box(0, 4, 20, 14, 5, K(0xC8A050), K(0x987030), M_WOOD, OW);
        if (a >= 1) for (int i = -1; i <= 1; i += 2) { box(i * 19.f, 5, 6, 9, 1.5f, K(0x4C505A), K(0x2C3038), M_PLASTIC, 1.5f); ell(i * 19.f, 8, 4, 4, K(0x8C929E), K(0x3A3E48), 0, 1); ell(i * 19.f, 0, 2.2f, 2.2f, K(0x8C929E), K(0x3A3E48), 0, 0.9f); }  // loudspeakers
        // a drum kit seen from the front: bass drum, two toms on top, a cymbal on each side, sticks going
        if (b >= 3) { line(-8, -30, 8, -30, 2.6f, K(0x9C6434), M_WOOD, 1.1f); box(0, -22, 7.5f, 8, 1, K(0x8C50D0), K(0x50288C), M_FUR, 1.5f); pip(0, -23, 0xFFE060, 5); }
        Col rim = K(a >= 4 ? 0xFFC830 : 0xE04030), sk = K(0xFFF6E4), sk1 = K(0xE0D0B0);
        for (int i = -1; i <= 1; i += 2) { line(i * 16.f, 12, i * 16.f, -11, 1.8f, K(0x9098A8), 0, 0.9f); float hitc = i > 0 ? bt : 1 - bt; ell(i * 16.f, -11, 7.5f, 2.6f, K(0xFFE880), K(0xC88C18), M_METAL, 1.3f, i * (0.15f + hitc * 0.15f)); }
        for (int i = -1; i <= 1; i += 2) { box(i * 6.6f, -7.4f, 6, 4.6f, 2, rim, dark(rim, 0.35f), M_PLASTIC, 1.5f); ell(i * 6.6f, -11, 6, 2.6f, sk, sk1, 0, 1.3f); }
        ell(0, 5, 11.5f, 11.5f, rim, dark(rim, 0.35f), M_PLASTIC, OW); ell(0, 5, 9, 9, sk, sk1, 0, 1.1f); ring(0, 5, 3 + bt * 5, 1.4f, K(0xB87840, 0.7f * (1 - bt) + 0.1f)); if (a < 3) banana(1.5f, 4.5f, 5, PI + 0.6f);
        if (a >= 3) { tri(1.8f, 1.2f, 3.4f, 5.4f, K(0x38A8E0), K(0x2070C0), 0, 0, 0.35f); tri(-1.8f, 8.4f, 3.4f, 5.4f, K(0x2070C0), K(0x38A8E0), 0, 0, PI + 0.35f); }
        int st = a >= 2 ? 2 : 1; for (int i = 0; i < st; i++) { float sd = i ? -1.f : 1.f, l = i ? 1 - bt : bt; line(sd * 15, -20 - l * 5, sd * 6, -12 - l * 5, 2.2f, K(0xF0C888), M_WOOD, 1); ell(sd * 6, -12 - l * 5, 1.7f, 1.7f, K(0xFFF0D0), K(0xE0B070), 0, 0.9f); }
        if (b >= 1) { tri(-10, -6, 9, 13, K(0xFFF8B0, 0.4f), K(0xFFF8B0, 0.08f), 0, 0, -0.5f); box(-17, -19, 4.4f, 5, 2, K(0x4C505A), K(0x2C3038), M_METAL, 1.3f, -0.5f); ell(-15, -15.4f, 4, 2, K(0xFFFCD0), K(0xFFE060), 0, 1, -0.5f); }
        if (b >= 2) { box(15, 12, 6.5f, 4.6f, 1, K(0x48B04C), K(0x2C7C30), M_PLASTIC, 1.3f); text(15, 8.6f, "$", 7, K(0xFFF4C0), 0, 1.4f); }
        if (a >= 4 || b >= 4) for (int i = 0; i < 3; i++) { float f = fmodf(time * 0.7f + i * 0.33f, 1.f); ring(0, 0, 18 + f * 16, 2.2f, K(b >= 4 ? 0x90F0D0 : 0xFFE060, 0.8f * (1 - f))); }
    } break;
    case T_FRUIT: {
        box(0, 6, 18, 9, 2, K(0xC08848), K(0x8C5C2C), M_WOOD, OW); int cr = 2 + tmin(a, 1); static const int fc[] = {0xFFD830, 0xF08020, 0xE03838};
        for (int i = 0; i < cr; i++) { float x = cr == 2 ? -7.f + i * 13 : -11.f + i * 10; box(x, 8, 5, 4.6f, 1, K(0xE0B070), K(0xA87840), M_WOOD, 1.1f); for (int k = 0; k < 4; k++) { float fx = x - 2.2f + (k & 1) * 4.2f, fy = 5.6f + (k >> 1) * 3.6f; if (i == 0) banana(fx + 1.5f, fy, 2.6f, PI + 0.5f); else ell(fx, fy, 2.1f, 2.1f, K(fc[i]), dark(K(fc[i]), 0.25f), M_RUBBER, 0.8f); } }
        if (a >= 2) { ell(4, 16, 3.8f, 4.6f, K(0xF058A0), K(0xB02870), M_LEAF, 1.1f); for (int i = -1; i <= 1; i++) tri(4 + i * 2.f, 11.5f, 1.3f, 2.6f, K(0x68C040), K(0x3C8C20), 0, 0.7f, i * 0.4f); ell(-4, 16, 3.8f, 4.8f, K(0xF8B830), K(0xC07C18), M_LEAF, 1.1f); for (int i = -1; i <= 1; i++) tri(-4 + i * 1.8f, 11, 1.3f, 3.2f, K(0x68C040), K(0x3C8C20), 0, 0.7f, i * 0.4f); }
        for (int i = -1; i <= 1; i += 2) line(i * 16.f, -8, i * 16.f, 8, 2.6f, K(0x9C6434), M_WOOD, 1); Col aw = K(a >= 4 ? 0xFFC828 : a >= 3 ? 0x48A83C : 0xE04030);
        for (int i = 0; i < 6; i++) { Col c = i & 1 ? K(0xFFF8E8) : aw; box(-16.5f + i * 6.6f, -9, 3.4f, 7.5f, 1.5f, c, dark(c, 0.16f), M_PLASTIC, 1.3f); ell(-16.5f + i * 6.6f, -1.8f, 3.3f, 2.4f, c, dark(c, 0.2f), 0, 0.9f); }
        if (a >= 3) { box(0, -17, 9, 4, 1.5f, K(0xF4E4BC), K(0xD0B478), M_WOOD, 1.2f); banana(1, -17.5f, 3, PI + 0.6f); } if (a >= 4) for (int i = 0; i < 6; i++) gold(12.f + (i % 3) * 3.4f, 16.f - (i / 3) * 3.5f, 2.9f);
        if (b >= 1) { box(-15, 14, 4, 5, 2, K(0xD8F4FF, 0.85f), K(0x98CCE8, 0.85f), M_PLASTIC, 1.2f); box(-15, 8.6f, 4.2f, 1.3f, 1, K(0xE04030), K(0xA02820), 0, 0.9f); for (int i = 0; i < 3; i++) gold(-16.4f + (i & 1) * 2.8f, 16.4f - i * 2, 1.7f); }
        if (b >= 2) { trap(12, 2, 5.5f, 3.4f, 1.25f, K(0xD8A050), K(0x94642C), M_WOOD, 1.2f); put(S_HEART, M_RUBBER, 12, -2.5f, 4, 3.8f, K(0xFF5058), K(0xC02030), 1.1f); } if (b >= 3) { box(-14, 1, 5, 4.4f, 1, K(0x8C98AC), K(0x586478), M_METAL, 1.3f); gold(-14, 1, 1.9f); }
        if (b >= 4) { ell(6, -19, 9, 4.4f, K(0xF4F4F8), K(0xB8C0D0), M_METAL, 1.2f); ell(6, -21, 5, 4, K(0xE08838), K(0xA85820), M_RUBBER, 1.1f); ell(0.5f, -20, 2, 2, K(0xE04030), K(0xA02820), M_RUBBER, 0.8f); ell(11.5f, -20, 2, 2, K(0x78C840), K(0x4C9020), M_RUBBER, 0.8f); }
    } break;
    case T_TITAN: {
        Push p(at(0, 0, rot)); Push q(at(0, kick * 1.2f)); Col f0 = K(0x5C6070), f1 = K(0x383A48), m0 = K(a >= 3 ? 0xFFC838 : 0x90A0B8), m1 = K(a >= 3 ? 0xB87818 : 0x5A6880); float ln = b >= 1 ? 6.f : 0;
        if (b >= 4) for (int i = 0; i < 7; i++) { float an = i * TAU / 7 + 0.3f; tri(cosf(an) * 23, 3 + sinf(an) * 21, 4, 7, K(0xA08C78), K(0x64503C), M_ROCK, 1.3f, an + PI / 2); }
        ell(0, 6, 19, 14, f0, f1, M_FUR, OW); ell(0, 9, 11, 9, K(0x8C90A0), K(0x646878), M_FUR); if (a >= 4) { glow(0, 11, 17, K(0x80E8FF, 0.9f)); star(0, 11, 8, 8, 3, K(0xFFFFFF), K(0x70D8FF), 0, 1.3f, time); } else box(0, 12, 6, 5, 2, m0, m1, M_METAL, 1.3f);
        for (int i = -1; i <= 1; i += 2) {
            line(i * 17.f, 3, i * 18.f, -8, 9, f0, M_FUR, 1.5f); Col lc = K(a >= 4 ? 0x70E8FF : a >= 3 ? 0xFFE060 : a >= 2 ? 0xE060FF : 0xFF4030);
            box(i * 18.f, -12 - ln * 0.5f, 5, 8 + ln * 0.5f, 2, m0, m1, M_METAL, 1.6f); if (a >= 1) { ell(i * 18.f, -21 - ln, 4, 3.4f, light(lc, 0.5f), lc, 0, 1.3f); glow(i * 18.f, -21 - ln, 10, fade(lc, 0.7f)); } else for (int k = -1; k <= 1; k++) line(i * 18.f + k * 2.8f, -20 - ln, i * 18.f + k * 2.8f, -24 - ln, 2.2f, K(0x3A3E48), 0, 1);
            if (a >= 2) for (int k = 0; k < 2; k++) box(i * 18.f, -15 - ln - k * 4.2f, 6.6f, 1.3f, 1, light(lc, 0.35f), lc, 0, 1.1f); if (a >= 3) box(i * 18.f, -8, 5.6f, 1.4f, 0.5f, K(0x3A3E48), K(0x3A3E48)); Col pc = K(b >= 3 ? 0xE04030 : 0x7888A0); ell(i * 15.f, 3, 7, 6.5f, pc, dark(pc, 0.35f), M_PLASTIC, 1.6f); if (b >= 3) for (int k = 0; k < 2; k++) tri(i * (14.f + k * 5), 1.f - k * 1, 2, 4.5f, K(0xF4F8FF), K(0x98A8C0), 0, 1, i * 0.5f); }
        head(12.5f, 0x646878, 0x3C3E4C, 0x9498A8, 0x70748A, 3.6f); for (int i = -1; i <= 1; i += 2) line(i * 1.5f, -1.4f, i * 9.f, -3.2f, 3.4f, K(0x30323E));
        ell(0, 5, 7.5f, 5.5f, K(0x747888), K(0x4C4E5C), M_FUR);
        if (b >= 2) { box(0, -4.6f, 11, 3, 2.5f, K(0x90FFA8), K(0x20B048), M_RUBBER, 1.5f); glow(0, -4.6f, 14, K(0x60FF80, 0.4f)); }
    } break;
    case T_HERO: {
        const int hk = g_heroArt >= 0 ? g_heroArt : heroKind(); Push p(at(0, 0, rot)); if (hk != H_MARROW) { drawHero(hk, lv, faces, kick, time); break; } Push q(at(0, kick * 2)); Col g = K(lv >= 5 ? 0xFFD040 : 0xF4F0E4);
        ring(-9, 15, 7, 3, K(0x7C7068), 1.8f, 1.0f, 1.1f); if (lv >= 7) cape(faces, K(0xE04030), K(0x9C2420), lv >= 9); ell(0, 6, 11.5f, 9, K(0x2C5CA8), K(0x1C3C74), M_FUR, OW); for (int i = -1; i <= 1; i += 2) ell(i * 9.5f, 4, 3.4f, 3, g, dark(g, 0.25f), M_PLASTIC, 1);
        line(-9, 3, -4, -13, 4.6f, K(0x2C5CA8), M_FUR, 1.2f); line(9, 3, 7, -13, 4.6f, K(0x2C5CA8), M_FUR, 1.2f);
        for (int i = -1; i <= 1; i += 2) { line(11, -17, 11 + i * 7.f, -22, 3.6f, K(0xD8A058), M_WOOD, 1.4f); line(11 + i * 7.f, -22, 11 + i * 7.f, -28, 3.6f, K(0xD8A058), M_WOOD, 1.4f); line(11 + i * 7.f, -26, 11, -19 + kick * -8, 1.4f, K(0x3A2A20)); } line(11, -6, 11, -17, 4.2f, K(0xD8A058), M_WOOD, 1.4f); ell(10, -9, 3.2f, 3.2f, K(0xF4CFA0), K(0xDDAE78), 0, 1.1f); nut(11, -20 + kick * -8, 3.4f);  // a slingshot, held up
        for (int i = -1; i <= 1; i += 2) { ell(i * 10.8f, 0.6f, 4.6f, 5, K(0xD8D0C8), K(0x9C9088), M_FUR, 1.3f); ell(i * 10.8f, 0.4f, 2.4f, 2.8f, K(0xF8DCC0), K(0xDCB08C)); }  // round pale ears
        head(10, 0x948478, 0x68594E, 0xF8DCC0, 0xDCB08C, 2.4f);
        for (int i = -1; i <= 1; i += 2) line(i * 5.6f, -5.6f, i * 7.4f, -7, 1.1f, INK);
        ell(0, 4.4f, 12.5f, 6.8f, K(0x2C5CA8), K(0x1C3C74), M_PLASTIC, OW); box(0, -0.6f, 11, 1.7f, 1.5f, g, dark(g, 0.2f), M_PLASTIC, 1); pip(0, 5, lv >= 5 ? 0xFFE060 : 0xFFFFFF, 4.6f);
        if (lv >= 2) { ell(0, -10.2f, 8.5f, 2.4f, K(0xE04030), K(0xA02820), M_FUR, 1.2f); ell(5.5f, -11.6f, 2, 3, K(0xE04030), K(0xA02820), M_FUR, 1.1f); } if (lv >= 4) { ring(-3.5f, -3.6f, 3.4f, 1.6f, K(0xFFD040), PI, 0, 0.9f); ell(-3.5f, -3.6f, 2.6f, 2.6f, K(0x90FFA8, 0.6f), K(0x28C050, 0.6f)); }  // scarf, then an eyepiece that sees camo
        if (lv >= 3) { ring(-13, 9, 6, 3.4f, K(0xF4E0B8), 1.3f, 0.4f, 1.1f, M_PLASTIC); gold(-8, 11.5f, 2); } if (lv >= 6) { line(12, 14, 12, 3, 2, K(0x9C6434), 0, 0.9f); box(16, 12, 4.5f, 3, 0.5f, K(0xFFD040), K(0xE8A020), 0, 1); } if (lv >= 10) for (int i = 0; i < 3; i++) { float an = time * 2 + i * TAU / 3; pip(cosf(an) * 21, sinf(an) * 21, 0xFFE060); }
    } break;
    case T_HOUND: {  // a red howler with a swollen throat, a chain in each fist, and what is on the chains
        Push p(at(0, 0, rot)); int dogs = a >= 4 ? 4 : a >= 3 ? 3 : a >= 1 ? 2 : 1, kind = b >= 4 ? 1 : 0;
        for (int i = 0; i < dogs; i++) { float x = dogs == 1 ? 13.f : (i - (dogs - 1) * 0.5f) * (dogs > 2 ? 11.f : 25.f), y = dogs > 2 && (i == 1 || i == dogs - 2) ? -13.f : -8.f; line(x * 0.55f, -2, x, y + 2, 1.6f, K(0x8C96A8), M_METAL, 0.9f); Push d(at(x, y, x * 0.012f, a >= 2 ? 0.92f : 0.8f)); hound(time * 0.4f + i * 0.7f, kind, b); }
        Push q(at(0, kick * 2 + 3)); ring(-7, 14, 7, 3, K(0x7C3418), 1.8f, 1.2f, 1.1f); ell(0, 6, 12.5f, 9.5f, K(0x9C4820), K(0x642810), M_FUR, OW);
        for (int i = -1; i <= 1; i += 2) { line(i * 10.f, 4, i * 9.f, -6, 5.2f, K(0x9C4820), M_FUR, 1.3f); ell(i * 9.f, -6.5f, 3.2f, 3.2f, K(0x4C3830), K(0x2C201C), 0, 1.1f); if (b >= 1) for (int k = -1; k <= 1; k++) tri(i * 10.6f + k * 2.2f, 1.2f, 1.1f, 2.6f, K(0xF4F8FF), K(0x98A8C0), 0, 0.8f); }
        head(10.5f, 0xA04C22, 0x682C12, 0x5C4840, 0x3A2C28, 2.8f); ell(0, -11.5f, 5.5f, 4.2f, K(0x8C4420), K(0x582410), M_FUR, 1.4f); ell(0, -12, 2.6f, 2.f, INK, INK);  // mid-howl
        for (int i = -2; i <= 2; i++) tri(i * 3.2f, 6.5f - abs(i) * 0.6f, 2.2f, 4.2f, K(0xB05828), K(0x742F12), M_FUR, 1, PI + i * -0.2f);
        if (b >= 3) for (int i = -3; i <= 3; i++) { float an = PI / 2 + i * 0.36f; tri(cosf(an) * 11, sinf(an) * 10, 1.7f, 3.6f, K(0xF4F8FF), K(0x98A8C0), M_METAL, 0.9f, an + PI / 2); }  // a spiked collar of his own
        if (a >= 4) { for (int i = -1; i <= 1; i += 2) for (int k = 0; k < 3; k++) line(i * 4.f, 1, i * (9.f + k * 2), 4.f - k * 5, 2.4f - k * 0.4f, rgb(0xCBAD91), M_BONE, 1.1f); }  // antlers
    } break;
    case T_JAR: {  // an urn as tall as a troop, with a cold light in it and faces that come to the glass
        int sg = b >= 3 ? 0xFF5038 : 0x70F0D8; Col gl = K(sg), g1 = K(b >= 3 ? 0x7C1810 : 0x18605C); float w = a >= 1 ? 14.f : 11.5f;
        ell(0, 14, 16, 6, K(0x6C6470), K(0x3C3640), M_ROCK, OW); glow(0, 0, 34 + sinf(time * 3) * 3 + kick * 14, fade(gl, 0.55f));
        ell(0, 3, w + 2, 14, K(0x4C5660, 0.95f), K(0x262C34, 0.95f), M_PLASTIC, OW); ell(0, 3, w, 12, g1, dark(g1, 0.5f), M_RUBBER, 1); int n = a >= 4 ? 5 : a >= 3 ? 4 : 2;
        for (int i = 0; i < n; i++) { float an = time * (0.7f + i * 0.13f) + i * TAU / n, x = cosf(an) * w * 0.48f, y = 3 + sinf(an * 1.3f) * 6.5f; glow(x, y, 9, fade(gl, 0.8f)); ell(x, y, 3.4f, 4.1f, light(gl, 0.55f), gl, 0); for (int k = -1; k <= 1; k += 2) ell(x + k * 1.3f, y - 0.6f, 0.8f, 1.1f, INK, INK); ell(x, y + 1.9f, 0.7f, 1.1f, INK, INK); }
        ell(-w * 0.55f, -2, 2, 5.5f, K(0xFFFFFF, 0.35f), K(0xFFFFFF, 0.08f), 0, 0, 0.25f); box(0, -10.5f, w * 0.72f, 3, 1.5f, K(0x9C7440), K(0x5C4020), M_WOOD, 1.5f);
        ell(0, -14, w * 0.78f, 3.6f, rgb(0xCBAD91), rgb(0x8B6D4C), M_BONE, 1.4f); ell(0, -14, w * 0.58f, 2.3f, INK, INK); if (kick > 0) glow(0, -16, 26 * kick, gl);
        if (a >= 2) for (int i = -2; i <= 2; i++) tri(i * w * 0.27f, -15.6f + abs(i) * 0.6f, 1.6f, 3.6f, rgb(0xEBDCC0), rgb(0x8B6D4C), M_BONE, 0.9f, i * 0.12f);  // it grew teeth
        if (b >= 1) for (int i = -1; i <= 1; i += 2) line(i * w, -6, i * (w + 1), 10, 2, K(0x8C96A8), M_METAL, 1); if (b >= 2) { box(0, 5, w + 1.5f, 1.8f, 0.6f, K(0x8C96A8), K(0x4C5464), M_METAL, 1); box(0, 6, 3.4f, 4, 1, K(0xC89840), K(0x7C5818), M_METAL, 1.1f); ell(0, 5.6f, 0.9f, 1.3f, INK, INK); }
        if (b >= 4) for (int i = 0; i < 4; i++) { float x = -9.f + i * 6; line(x, -6, x + sinf(i * 5.f) * 4, 2, 1.2f, K(0xFFC090)); line(x + sinf(i * 5.f) * 4, 2, x + sinf(i * 3.f) * 5, 11, 1.2f, K(0xFF7040)); }
        if (a >= 3) for (int i = -1; i <= 1; i += 2) skull(i * 15.f, 14, 4.6f);
    } break;
    case T_HOOK: {  // black fur, a white mantle, a coil of rope and one very big hook
        Push p(at(0, 0, rot)); Push q(at(0, kick * 2.5f)); for (int i = 0; i < 3; i++) ring(-12, 12, 6.5f - i * 1.8f, 1.8f, K(i & 1 ? 0xA88450 : 0xC8A068), 4, 0, 0.8f, M_WOOD);
        for (int i = -3; i <= 3; i++) tri(i * 4.f, 13.f - abs(i) * 1.4f, 3, 7, K(0xFFFFFF), K(0xB8B8C4), M_FUR, 1.2f, PI + i * -0.16f); ell(0, 5, 12, 9, K(0x34323C), K(0x1C1A22), M_FUR, OW);
        for (int i = -1; i <= 1; i += 2) { ell(i * 10.5f, 5, 4, 6.5f, K(0xF4F2EC), K(0xB4B0B4), M_FUR, 1.3f, i * 0.3f); line(i * 10.f, 3, i * 11.f, -8, 5, K(0x34323C), M_FUR, 1.3f); ell(i * 11.f, -9, 3.1f, 3.1f, K(0x5C5860), K(0x34323C), 0, 1.1f); }
        float hs = a >= 3 ? 1.5f : a >= 1 ? 1.2f : 1.f; if (kick < 0.45f || inShop) { Push h(at(12, -15, 0, hs)); hookAt(a >= 4 ? 0xE8C860 : b >= 2 ? 0xC04030 : 0xA8B0C0, b >= 1); } if (a >= 3) for (int i = 0; i < 4; i++) ring(-12, -12.f + i * 5, 2.6f, 1.5f, K(0x8C96A8), 4, 0, 0.9f, M_METAL);
        head(10, 0x3C3A44, 0x201E26, 0x6C6468, 0x443E44, 2.8f); for (int i = -5; i <= 5; i++) { float an = PI / 2 + i * 0.42f; ell(cosf(an) * 9.4f, 0.5f + sinf(an) * 9, 2.4f, 2.4f, K(0xFFFFFF), K(0xC8C4C8), M_FUR, 0.7f); }  // the white ruff
        if (a >= 2) for (int i = -1; i <= 1; i += 2) line(i * 9.4f, -3, i * 13.f, -4, 4.4f, K(a >= 4 ? 0xE8C860 : 0x8C5A2C), M_WOOD, 1); if (b >= 3) { box(0, 8, 8.5f, 5.5f, 1.5f, K(0xD8C8B0), K(0xA08C70), M_FUR, 1.3f); for (int i = 0; i < 4; i++) ell(-5.f + i * 3.4f, 7.f + (i & 1) * 3, 1.7f, 2.1f, K(0xB01C18), K(0x701010)); }  // a butcher's apron
        if (b >= 4) { Push c(at(-13, -13, -0.3f)); line(0, 6, 0, -2, 3, K(0x6C4020), M_WOOD, 1); box(2, -7, 5, 6, 1, K(0xD8E0EC), K(0x7C889C), M_METAL, 1.3f); ell(4, -4, 2, 3, K(0xB01C18), K(0x701010)); }
    } break;
    case T_GATE: {  // the roofed gate of a graveyard, with nothing behind it, and a portcullis that is let down somewhere else
        ell(0, 14, 19, 6, K(0x6C6470), K(0x3C3640), M_ROCK, OW); if (a >= 4) glow(0, 3, 30 + sinf(time * 6) * 2, rgb(0xE04818, 0.8f)); box(0, 3, 11, 11.5f, 1, a >= 4 ? rgb(0x5C1408) : INK, INK, 0, OW);
        if (b >= 4) { gear(-5, 6, 5.5f, time * 2.2f, K(0x98A0B0)); gear(5, 3, 5.5f, -time * 2.2f + 0.4f, K(0x98A0B0)); }
        { Push g(at(0, -4 + kick * 9)); const Col ir = K(a >= 4 ? 0xE08040 : a >= 1 ? 0x98A4B8 : 0x8C6C54); const float w = a >= 1 ? 2.6f : 1.6f; for (int i = -2; i <= 2; i++) { line(i * 4.2f, -6, i * 4.2f, 5, w, ir, M_METAL, 0.9f); tri(i * 4.2f, 7.6f, b >= 1 ? 2.1f : 1.5f, b >= 2 ? 4.6f : b >= 1 ? 3.6f : 2.2f, b >= 3 ? K(0xC02820) : b >= 1 ? K(0xD8DCE8) : ir, b >= 3 ? K(0x701410) : K(0x7C8494), M_METAL, 0.8f, PI); } for (int i = 0; i < 2; i++) line(-10, -3.f + i * 5, 10, -3.f + i * 5, w * 0.8f, ir, M_METAL, 0.9f); }
        for (int i = -1; i <= 1; i += 2) { box(i * 13.f, 3, 3.4f, 12.5f, 0.8f, K(a >= 3 ? 0xA09CA8 : 0x9C6C40), K(a >= 3 ? 0x5C5864 : 0x5C3C20), a >= 3 ? M_ROCK : M_WOOD, OW); if (b >= 2) for (int k = 0; k < 3; k++) tri(i * 18.f, -3.f + k * 6, 1.6f, 3, K(0xE8ECF4), K(0x7C8494), M_METAL, 0.8f, i * PI / 2); }
        if (a >= 3) for (int i = -1; i <= 1; i += 2) { tri(i * 13.f, -17, 3.6f, 9, K(0x8C94A8), K(0x4C5464), M_ROCK, 1.3f); ell(i * 13.f, -26, 1.4f, 1.4f, K(0xE8C860), K(0xA87820), M_METAL, 0.8f); }
        trap(0, -12, 20, 5.5f, 0.55f, K(0x5C6078), K(0x30323F), M_ROCK, OW); for (int i = -3; i <= 3; i++) line(i * 3.2f, -16.4f, i * 5.4f, -7.6f, 0.9f, K(0x282A36)); line(-11, -17.5f, 11, -17.5f, 2.6f, K(0x7C80A0), M_ROCK, 1.1f); line(-18, -6.8f, 18, -6.8f, 2.2f, K(0x9C6C40), M_WOOD, 1);
        if (a >= 2) for (int i = -1; i <= 1; i += 2) gear(i * 17.f, 7, 4.6f, time * 0.4f * i + kick * 4, K(0xB89040)); if (a >= 4) for (int i = -1; i <= 1; i += 2) { line(i * 9.f, -18, i * 14.f, -23, 3.4f, rgb(0xCBAD91), M_BONE, 1.2f); line(i * 14.f, -23, i * 12.f, -29, 2.2f, rgb(0xEBDCC0), M_BONE, 1.1f); }
        skull(0, -17.5f, b >= 3 ? 6.f : 4.4f, b >= 3 ? 0.6f : 0); if (b >= 3) for (int i = -1; i <= 1; i += 2) skull(i * 7.f, 13, 3.8f, 0.5f);
    } break;
    case T_OMEN: {  // an aye-aye: shaggy, all ears, and a finger that is much too long
        Push p(at(0, 0, rot)); Push q(at(0, kick * 1.2f)); const Col f0 = K(0x5C5048), f1 = K(0x2C2624), bone = rgb(0xCBAD91);
        for (int i = 0; i < 6; i++) { float t = i / 5.f; ell(5 + sinf(t * 2.4f) * 9, 11 + t * 9, 5.2f - t * 1.4f, 4.4f, f0, f1, M_FUR, 1.1f); }
        if (b >= 3) for (int i = 0; i < (b >= 4 ? 7 : 3); i++) { const int n = b >= 4 ? 7 : 3; float an = -PI / 2 + (i - (n - 1) * 0.5f) * (b >= 4 ? 0.52f : 0.75f), x = cosf(an) * 17, y = 3 + sinf(an) * 16; line(cosf(an) * 7, 3 + sinf(an) * 7, x, y, 2.8f, f0, M_FUR, 1.1f); boneHand(x, y, 0.95f, an + PI / 2 + sinf(time * 1.6f + i) * 0.12f); }
        ell(0, 6, 12, 9.5f, f0, f1, M_FUR, OW); for (int i = -3; i <= 3; i++) tri(i * 3.6f, 14.5f - abs(i) * 0.8f, 1.9f, 4.4f, f0, f1, M_FUR, 0.9f, PI + i * -0.18f);
        for (int i = b >= 2 ? -1 : 1; i <= 1; i += 2) {  // the arm, the hand, the finger
            const float fl = a >= 1 ? 17.f : 12.f, hx = i * 10.f, hy = -9; line(i * 10.f, 4, hx, hy, 4.4f, f0, M_FUR, 1.3f); if (a >= 3) glow(hx - i * 1.f, hy - fl * 0.8f, 16, rgb(a >= 4 ? 0xE03010 : 0x90C030, 0.8f)); ell(hx, hy, 3.1f, 2.9f, bone, rgb(0x8B6D4C), M_BONE, 1.1f); for (int k = -1; k <= 1; k += 2) line(hx, hy, hx + k * 3.6f, hy - 3.4f, 1.3f, bone, M_BONE, 0.8f);
            const Col fg = a >= 3 ? rgb(0x241C1C) : bone; line(hx, hy - 1, hx - i * 0.6f, hy - fl * 0.55f, 2.2f, fg, M_BONE, 1); ell(hx - i * 0.6f, hy - fl * 0.55f, 1.7f, 1.7f, fg, dark(fg, 0.3f), M_BONE, 0.9f); line(hx - i * 0.6f, hy - fl * 0.55f, hx - i * 1.4f, hy - fl, 1.7f, fg, M_BONE, 1); tri(hx - i * 1.5f, hy - fl - 2.6f, 1.1f, 3, a >= 4 ? rgb(0xFF7030) : rgb(0xEBDCC0), a >= 4 ? rgb(0xC02010) : rgb(0x8B6D4C), 0, 0.8f); if (a >= 2) for (int k = 0; k < 2; k++) line(hx - 1.9f, hy - 3.4f - k * 2.4f, hx + 1.9f, hy - 3.9f - k * 2.4f, 1.3f, rgb(0xB02020));
            if (a >= 4) flame(hx - i * 1.5f, hy - fl - 5, 5, time + i); }
        for (int i = -1; i <= 1; i += 2) { ell(i * 11.f, 1.5f, 7.2f, 5.4f, K(0x3C3430), K(0x201A1A), M_FUR, OW, i * -0.5f); ell(i * 11.4f, 1.2f, 4.8f, 3.2f, K(0x7C5850), K(0x4C302C), M_CLAY, 0, i * -0.5f); }
        ell(0, 0, 9.6f, 8.8f, f0, f1, M_FUR, OW); ell(0, -5.6f, 4.6f, 3.6f, K(0xC8BCA8), K(0x8C8070), M_FUR, 1); for (int i = -1; i <= 1; i += 2) { ell(i * 4.f, -2.4f, 3.8f, 3.6f, INK, INK); ell(i * 4.f, -2.6f, 3, 2.9f, rgb(0xF0B038), rgb(0xB05010), M_RUBBER); ell(i * 4.f, -2.8f, 1.f, 1.2f, INK, INK); } ell(0, -8.2f, 1.4f, 1, INK, INK); for (int i = -1; i <= 1; i += 2) line(i * 0.7f, -9.2f, i * 0.7f, -11, 1.1f, rgb(0xE8D8A0));
        if (b >= 1) { ell(0, 3.2f, 3.4f, 2.4f, INK, INK, 0, 0.8f); ell(0, 3.2f, 2.5f, 1.7f, rgb(0xE8E0C8), rgb(0xB8A080)); ell(0, 3.2f, 1.2f, 1.3f, rgb(0xC02818), INK); }
    } break;
    case T_BELL: {  // a gallows for a bell
        const float sw = sinf(time * 7) * kick * 0.45f + sinf(time * 1.1f) * 0.03f, S = a >= 3 ? 1.22f : 1.f; ell(0, 15, 18, 5.5f, K(0x6C6470), K(0x3C3640), M_ROCK, OW);
        if (b >= 1) for (int i = 0; i < 2; i++) { float f = fmodf(time * 0.45f + i * 0.5f, 1.f); ring(0, 2, 14 + f * 16, 1.6f, K(0xC8D8F0, 0.6f * (1 - f))); }
        for (int i = -1; i <= 1; i += 2) { line(i * 15.f, 15, i * 13.f, -17, 4.2f, K(0x8C6040), M_WOOD, 1.5f); line(i * 14.f, -7, i * 6.f, -17, 2.4f, K(0x7C5030), M_WOOD, 1); } line(-18, -18, 18, -18, 5, K(0x9C6C44), M_WOOD, 1.6f);
        { Push s(at(0, -15, sw, S)); if (a >= 4) glow(0, 14, 30, rgb(0xF06020, 0.8f)); const Col m0 = K(a >= 4 ? 0x5C4C4C : a >= 3 ? 0xF0C050 : 0xC89850), m1 = K(a >= 4 ? 0x241A1C : a >= 3 ? 0x8C5C14 : 0x6C4820); { Push c(at(0, 0, sw * -1.7f)); line(0, 8, 0, 21, 1.8f, K(0x4C4850), M_METAL, 0.9f); ell(0, 22, a >= 1 ? 4.2f : 2.9f, a >= 1 ? 4.2f : 2.9f, K(0x8C94A4), K(0x3C424E), M_METAL, 1.2f); }
            ring(0, 0.5f, 3, 2, m0, 4, 0, 1, M_METAL); ell(0, 7, 7.4f, 6, m0, m1, M_METAL, OW); trap(0, 12, 10.5f, 6.5f, 0.64f, m0, m1, M_METAL, OW); ell(0, 18, 11.5f, 2.8f, m0, m1, M_METAL, 1.4f); ell(0, 18.6f, 8.6f, 1.5f, a >= 4 ? rgb(0xFF9030) : INK, a >= 4 ? rgb(0xD03010) : INK); box(0, 9, 8.6f, 0.9f, 0.4f, light(m0, 0.3f), m0, M_METAL, 0.6f);
            if (a >= 3) box(0, 14.8f, 10.2f, 1, 0.4f, light(m0, 0.3f), m0, M_METAL, 0.6f); if (a >= 2) { static const float z[] = {3, 5, 1.4f, 9, 4, 12, 1.8f, 16.6f}; for (int i = 0; i < 3; i++) { line(z[i * 2], z[i * 2 + 1], z[i * 2 + 2], z[i * 2 + 3], 1.7f, INK); if (a >= 4) line(z[i * 2], z[i * 2 + 1], z[i * 2 + 2], z[i * 2 + 3], 0.8f, rgb(0xFFA040)); } } if (a >= 4) skull(-2.4f, 11.5f, 4.4f); }
        if (b >= 2) for (int i = -1; i <= 1; i += 2) { for (int k = 0; k < 3; k++) ring(i * 17.f, -14.f + k * 4, 2, 1.4f, K(0x98A0B0), 4, 0, 0.8f, M_METAL); ring(i * 17.f, -1.6f, 2, 1.4f, K(0x98A0B0), 2, i * 0.9f, 0.8f, M_METAL); }
        if (b >= 3) for (int i = -1; i <= 1; i += 2) trap(i * 10.5f, -11.5f, 3.6f, 6.5f, 0.8f, K(0xD8D4DC, 0.85f), K(0x8C88A0, 0.6f), M_FUR, 1.1f, sinf(time * 2 + i) * 0.12f); if (b >= 4) for (int i = -1; i <= 1; i++) candle(i * 11.f, -20, i ? 6.f : 9.f, 2.2f, time + i);
    } break;
    case T_MAW: {  // mostly mouth. orb: how full it is
        const float full = tclamp(orb, 0.f, 1.f), chew = full > 0.95f ? 0.10f + 0.10f * sinf(time * 9) : 0, op = tmax(0.16f, 1 - full * 0.8f - kick * 0.3f + chew); const Col g0 = K(0x6C7C50), g1 = K(0x2C3824);
        if (a >= 4) for (int i = 0; i < 3; i++) { float f = fmodf(time * 0.6f + i / 3.f, 1.f); ring(0, 2, 32 - f * 15, 2.2f, K(0x90C8B8, 0.7f * f)); } for (int i = 0; i < 2; i++) { float f = fmodf(time * 0.3f + i * 0.5f, 1.f); ring(0, 4, 17 + f * 9, 1.4f, K(0x90B8A8, 0.5f * (1 - f))); }
        if (a >= 2) for (int i = 0; i < (a >= 3 ? 3 : 1); i++) { static const float mx[] = {15, -15, 0}, my[] = {12, 12, 19}; Push s(at(mx[i], my[i], 0, 0.42f)); ell(0, 0, 17, 15, g0, g1, M_DIRT, 3); ell(0, 1, 12, 10 * op, INK, INK, 0, 2); for (int k = 0; k < 8; k++) { float an = k * TAU / 8; tri(cosf(an) * 10.5f, 1 + sinf(an) * 8.6f * op, 2.4f, 4.5f, rgb(0xEBDCC0), rgb(0x8B6D4C), M_BONE, 1.4f, an - PI / 2); } }
        ell(0, 1, 18, 16, g0, g1, M_DIRT, OW); for (int i = 0; i < 9; i++) { float an = i * 2.4f + 0.5f; ell(cosf(an) * 15.4f, 1 + sinf(an) * 13.6f, 2.2f + i % 3 * 0.7f, 1.9f + i % 3 * 0.5f, K(i & 1 ? 0x8C9C60 : 0x54683C), K(0x2C3C20), M_LEAF, 0.8f); }
        if (b >= 3) for (int i = -1; i <= 1; i += 2) { line(i * 12.f, -9, i * 18.f, -16, 4.6f, rgb(0xA8996B), M_BONE, 1.4f); line(i * 18.f, -16, i * 15.f, -24, 2.8f, rgb(0xCBAD91), M_BONE, 1.2f); }
        ell(0, 3, 13, 10.6f * op + 1.6f, K(0x9C4844), K(0x501C1C), M_CLAY, 1.3f); ell(0, 3, 11, 9.4f * op, INK, INK); if (op > 0.5f) ell(0, 7, 4.6f, 4.4f * op, K(0xB85048), K(0x6C2424), M_RUBBER, 0.8f);
        const int n = b >= 1 ? 14 : 9; const float th = b >= 3 ? 6.4f : b >= 1 ? 5.f : 4.f; for (int i = 0; i < n; i++) { float an = i * TAU / n + 0.2f; tri(cosf(an) * 10.6f, 3 + sinf(an) * (8.6f * op + 0.6f), b >= 3 ? 2.4f : 1.8f, th * (0.45f + 0.55f * op), b >= 4 ? rgb(0xD8A890) : rgb(0xEBDCC0), b >= 4 ? rgb(0x8C1814) : rgb(0x8B6D4C), M_BONE, 0.9f, an - PI / 2); }
        if (b >= 2) for (int i = 0; i < 9; i++) { float an = i * TAU / 9; tri(cosf(an) * 6.4f, 3 + sinf(an) * 5.2f * op, 1.3f, 3 * op, rgb(0xCBAD91), rgb(0x6B4D34), M_BONE, 0.7f, an - PI / 2); }
        if (a >= 1) for (int i = -1; i <= 1; i += 2) { ell(i * 13.4f, 4, 3.4f, 6.4f, g0, g1, M_DIRT, 1.2f); for (int k = 0; k < 2; k++) line(i * 12.f, 1.5f + k * 4, i * 15.4f, 1.f + k * 4, 1, K(0x20281A)); }
        for (int i = -1; i <= 1; i += 2) { ell(i * 6.6f, -11.5f, 4.6f, 4.4f, g0, g1, M_DIRT, 1.3f); ember(i * 6.6f, -12, 2.8f, b >= 4 ? 0xE02010 : 0xD8B020); } if (b >= 4) skull(0, -16, 4.6f, 0.8f);
    } break;
    }
}
// A legend stands in a slow wheel of gilded blades, with three flames going around it.
static void legendBack(float r, float time) {
    glow(0, 0, r * 3.1f, rgb(0xE8B040, 0.75f)); ring(0, 0, r + 9, 2.4f, rgb(0xE8C860), 4, 0, 1.2f, M_METAL);
    for (int i = 0; i < 8; i++) { float an = time * 0.35f + i * TAU / 8; tri(cosf(an) * (r + 13), sinf(an) * (r + 13), i & 1 ? 2.6f : 3.6f, i & 1 ? 4.f : 6.5f, rgb(0xF0DC90), rgb(0xA87820), M_METAL, 1.3f, an + PI / 2); }
}
static void legendFront(float r, float time) { for (int i = 0; i < 3; i++) { float an = -time * 0.9f + i * TAU / 3; flame(cosf(an) * (r + 9), sinf(an) * (r + 9), 6, time + i); } }
static void boneHand(float x, float y, float s, float rot) { Push o(at(x, y, rot, s)); line(0, 5, 0, 1, 2.2f, rgb(0xA8996B), M_BONE, 1); ell(0, 0, 2.6f, 2.3f, rgb(0xCBAD91), rgb(0x8B6D4C), M_BONE, 1); for (int i = -2; i <= 1; i++) line(i * 1.2f + 0.6f, -1, i * 2.1f + 1, -6.4f + fabsf(i + 0.5f), 1.2f, rgb(0xCBAD91), M_BONE, 0.8f); }
static void tentacle(float x, float y, float an, float len, float time, Col c) { for (int i = 0; i < 9; i++) { float t = i / 8.f, w = an + sinf(time * 2 + t * 4) * 0.55f * t; ell(x + cosf(w) * len * t, y + sinf(w) * len * t, 4.6f - t * 3.4f, 4.6f - t * 3.4f, light(c, 0.1f), dark(c, 0.3f), M_RUBBER, 1.1f); } }
// What the third path leaves on a tower: one more thing for every upgrade, drawn over the finished tower.
static void drawThird(int type, int c, float ang, float time, bool inShop) {
    if (c <= 0) return; Vivid vv(0.38f); bool faces = inShop && facesYou(type), turns = facesYou(type) || type == T_CANNON || type == T_BOAT; Push lift(at(0, faces ? -4.f : 0, turns ? ang + PI / 2 + (faces ? PI : 0) : 0)); Col g0 = K(0xA8F050), g1 = K(0x3C8C18);
    switch (type) {
    case T_DART: for (int i = -1; i <= 1; i += 2) { box(i * 8.f, 13, 2.2f, 3.4f, 1.5f, g0, g1, M_RUBBER, 1.1f); ell(i * 8.f, 9.4f, 1.2f, 1, K(0xC8A068), K(0x7C5C30), 0, 0.7f); }
        if (c >= 2) for (int i = 0; i < 3; i++) { float t = fmodf(time * 0.8f + i * 0.33f, 1.f); ell(14 + (i - 1) * 1.6f, -16 + t * 14, 1.7f * (1.2f - t), 2.4f * (1.2f - t), g0, g1, 0, 0.7f); } if (c >= 3) { line(-9, 9, 8, 0, 3, K(0x5C3C20), M_FUR, 1); for (int i = 0; i < 4; i++) ell(-7.f + i * 4.2f, 8.f - i * 2.2f, 1.6f, 1.9f, g0, g1, M_RUBBER, 0.8f); }
        if (c >= 4) { ring(0, 4, 17, 4.6f, K(0x4C9C28), 2.5f, 0.7f, 1.4f, M_RUBBER); float an = 0.7f - PI / 2 - 2.5f; ell(cosf(an) * 17, 4 + sinf(an) * 17, 4, 3.4f, g0, g1, M_RUBBER, 1.3f, an); glow(cosf(an) * 17, 4 + sinf(an) * 17, 8, fade(g0, 0.6f)); } break;  // a snake that has made itself at home
    case T_TACK: for (int i = 0; i < 4 + c * 2; i++) { Push h(at(cosf(i * TAU / (4 + c * 2)) * 17, 1 + sinf(i * TAU / (4 + c * 2)) * 17, i * TAU / (4 + c * 2) + PI / 2, 0.62f)); hookAt(0xA8B0C0, false); } if (c >= 2) for (int i = 0; i < 6; i++) ell(cosf(i * 1.05f + 0.4f) * 12.5f, 2 + sinf(i * 1.05f + 0.4f) * 12, 2.4f, 3.6f, K(0x1C1820), K(0x08070A), M_RUBBER, 0.6f);
        if (c >= 3) { ell(0, 0, 7.4f, 9, K(0x8C96A8), K(0x4C5464), M_METAL, 1.6f); for (int i = -1; i <= 1; i += 2) box(i * 2.8f, -2.4f, 1.7f, 1, 0.4f, INK, INK, 0, 0, i * 0.2f); line(0, -8, 0, 8, 0.9f, INK); for (int i = -1; i <= 1; i++) line(i * 1.6f, 3.4f, i * 1.6f, 6, 0.8f, INK); } if (c >= 4) { ell(0, 4.4f, 2.6f, 3.4f, INK, INK); for (int i = 0; i < 2; i++) { float f = fmodf(time * 0.8f + i * 0.5f, 1.f); ring(0, 1, 14 + f * 20, 2, K(0xE8E0F0, 0.7f * (1 - f))); } } break;  // the iron maiden's face, then her voice
    case T_RANG: for (int i = -1; i <= 1; i += 2) line(i * 15.f - 4, -14, i * 15.f + 2, -10, 1.6f, K(0xC01818)); if (c >= 2) skull(0, 13, 5); if (c >= 3) { ell(0, 4.6f, 11.5f, 8, K(0x2C2834), K(0x141218), M_FUR, OW); ring(0, -0.5f, 10.8f, 3.4f, K(0x2C2834), 2.2f, PI, 1.2f, M_FUR); }  // a hood
        if (c >= 4) for (int i = -1; i <= 1; i += 2) { line(i * 17.f, 18, i * 15.f, -16, 2.6f, K(0x6C4020), M_WOOD, 1.2f); ring(i * 7.f, -13, 10, 3, K(0xD8E0EC), 0.9f, i * 0.5f, 1.2f, M_METAL); } break;
    case T_CANNON: { box(-15, 12, 4.4f, 5.6f, 2, K(0x9C6434), K(0x5C3818), M_WOOD, 1.3f); line(-19, 12, -11, 12, 1.2f, K(0x8C96A8)); if (c >= 2) { ell(15, 13, 5, 4.4f, K(0x3A3E48), K(0x1C1E24), M_METAL, 1.3f); flame(15, 8, 7, time); } if (c >= 3) { ell(0, -6, 12, 12, K(0x5C606C), K(0x30343E), M_METAL, OW); ell(0, -6, 7.6f, 7.6f, INK, INK); for (int i = 0; i < 8; i++) ell(cosf(i * TAU / 8) * 9.8f, -6 + sinf(i * TAU / 8) * 9.8f, 1.1f, 1.1f, K(0xC8CED8), K(0x7C8494)); }
        if (c >= 4) { for (int i = -1; i <= 1; i += 2) { ell(i * 12.f, -13, 6.4f, 6.4f, K(0x5C606C), K(0x30343E), M_METAL, 1.4f); ell(i * 12.f, -13, 3.8f, 3.8f, INK, INK); } glow(0, -6, 13, K(0xFF7020, 0.7f)); } } break;
    case T_SNOW: { Col i0 = K(0xF0FCFF), i1 = K(0x70B8E8); for (int i = 0; i < 2 + c; i++) { float an = i * 2.4f + 0.4f; line(cosf(an) * 5, 6 + sinf(an) * 4, cosf(an + 0.3f) * 12, 6 + sinf(an + 0.3f) * 9, 1.3f, i0); } if (c >= 2) for (int i = -2; i <= 2; i++) tri(i * 4.f, 2.f - abs(i) * 0.8f, 1.9f, 5.4f, i0, i1, M_PLASTIC, 1, i * 0.18f);
        if (c >= 3) for (int i = 0; i < 6; i++) { float an = time * 0.9f + i * TAU / 6; tri(cosf(an) * 21, sinf(an) * 21, 2.4f, 5.5f, K(0xFFFFFF, 0.9f), K(0x90D8FF, 0.7f), 0, 1, an * 2); } if (c >= 4) { glow(0, 9, 18, K(0x90E0FF, 0.8f)); star(0, 9, 7.5f, 6, 3, i0, i1, M_PLASTIC, 1.4f, time * 0.5f); } } break;
    case T_SAP: { Col m0 = K(0xFFC040), m1 = K(0xB86008); for (int i = -1; i <= 1; i++) ell(i * 5.f, 7.f - abs(i), 2.4f, 2.8f, m0, m1, M_RUBBER, 1); if (c >= 2) { ell(-13, 11, 6, 5, fade(m0, 0.92f), fade(m1, 0.92f), M_RUBBER, 1.3f); ell(-13, 11, 1.6f, 2.2f, INK, INK); for (int i = -1; i <= 1; i += 2) line(-13, 11, -13 + i * 3.2f, 9, 0.8f, INK); }  // something has been in the amber a long time
        if (c >= 3) for (int i = 0; i < 6; i++) gold(12.f + (i % 3) * 3.6f, 15.f - (i / 3) * 3.4f, 2.6f); if (c >= 4) { for (int i = -2; i <= 2; i++) tri(i * 3.4f, 2.6f, 1.9f, 4.4f, K(0xFFE060), K(0xC88818), M_METAL, 1.1f, PI); box(0, -0.2f, 8.6f, 1.6f, 0.8f, K(0xFFE060), K(0xC88818), M_METAL, 1); glow(0, 8, 20, K(0xFFC030, 0.5f)); } } break;
    case T_SNIPER: { for (int i = 0; i < 2; i++) line(4.6f + i * 6.8f, -10, 3.4f + i * 9.2f, -20, 2, K(0x8C96A8), M_METAL, 1); if (c >= 2) for (int i = -1; i <= 1; i += 2) ember(i * 7.4f, 5, 2.2f); if (c >= 3) for (int i = 0; i < 3; i++) ember(-4.f + i * 4, 9.5f, 1.9f); if (c >= 4) for (int i = 0; i < 10; i++) { float an = time * 1.1f + i * TAU / 10; Push b(at(cosf(an) * 21, sinf(an) * 21, an)); box(0, 0, 1.5f, 2.8f, 0.8f, K(0xFFD040), K(0xA86C10), M_METAL, 0.9f); tri(0, -4, 1.5f, 1.8f, K(0xD08858), K(0x8C4C28), 0, 0.7f); } } break;
    case T_BOAT: { Col t = K(0x4C7C74); for (int i = 0; i < 2; i++) { float f = fmodf(time * 0.5f + i * 0.5f, 1.f); ring(0, 4, 26 - f * 12, 2, K(0x90E0E0, 0.6f * f)); } if (c >= 2) tentacle(9, 16, 0.5f, 19, time, t); if (c >= 3) tentacle(-9, 16, PI - 0.5f, 19, time + 1, t); if (c >= 4) { tentacle(9, -4, -0.4f, 20, time + 2, t); tentacle(-9, -4, PI + 0.4f, 20, time + 3, t); } } break;
    case T_PLANE: { for (int i = 0; i < tmin(c, 3); i++) line(-9.f + i * 9, 15, -9.f + i * 9, 8, 2.4f, K(0x8C96A8), M_METAL, 1.1f); if (c >= 4) skull(0, -13, 5); } break;
    case T_MAGE: { Col v = K(0xC890FF); ring(0, 2, 18, 1.5f, fade(v, 0.8f)); for (int i = 0; i < 2 + c; i++) { float an = -time * 0.6f + i * TAU / (2 + c); text(cosf(an) * 18, 2 + sinf(an) * 18 - 4, i % 3 == 0 ? "X" : i % 3 == 1 ? "V" : "Z", 7, light(v, 0.4f), 0, 1.4f, 1); }
        if (c >= 3) { glow(13, -18, 18, fade(v, 0.9f)); ell(13, -18, 6.6f, 6.6f, K(0xFFFFFF), v, 0, 1.2f); ell(13, -18, 4.8f, 4.8f, INK, INK); } if (c >= 4) for (int i = 0; i < 9; i++) { float an = i * TAU / 9 + time * 0.3f; tri(cosf(an) * 24, 1 + sinf(an) * 24, 2, 6, rgb(0x1C0C2C), rgb(0x9050D0), 0, 1.2f, an + PI / 2); } } break;
    case T_MILL: { for (int i = 0; i < 4; i++) line(-14.f + i * 9, 14, -11.f + i * 9, 9, 1.6f, K(0x6C4828), M_WOOD, 0.9f); if (c >= 2) for (int i = -1; i <= 1; i += 2) { box(i * 18.f, 9, 3.4f, 5, 3, K(0x9C98A0), K(0x5C5860), M_ROCK, 1.2f); line(i * 18.f, 6, i * 18.f, 11, 1, INK); line(i * 18.f - 1.6f, 8, i * 18.f + 1.6f, 8, 1, INK); }
        if (c >= 3) for (int i = 0; i < 3; i++) boneHand(-9.f + i * 9, -8.f + sinf(time * 2 + i * 2) * 2 - (i == 1 ? 3 : 0), 1.0f, (i - 1) * 0.3f); if (c >= 4) { ell(1, 2, 11, 7.5f, rgb(0x5C1010), INK, 0, 1.6f); for (int i = -3; i <= 3; i++) for (int k = -1; k <= 1; k += 2) tri(1 + i * 2.9f, 2 + k * (6.2f - abs(i) * 0.7f), 1.5f, 2.8f, rgb(0xEBDCC0), rgb(0x8B6D4C), M_BONE, 0.8f, k > 0 ? 0 : PI); } } break;
    case T_DRUMS: { Col r = K(0xD02020); for (int i = 0; i < 3 + c; i++) { float x = -9 + i * 18.f / (2 + c); ell(x, 10.f + (i & 1) * 3, 1.4f, 3.4f, r, dark(r, 0.4f), M_RUBBER, 0.6f); } if (c >= 2) for (int i = -1; i <= 1; i += 2) for (int k = 0; k < 3; k++) line(i * 4.f, 1.f + k * 3.4f, i * 8.f, k * 3.4f - 0.6f, 1.6f, r); if (c >= 3) for (int i = -1; i <= 1; i += 2) { line(i * 21.f, 12, i * 21.f, -24, 2, K(0x6C4020), M_WOOD, 1); trap(i * 21.f - i * 5, -16, 5, 7, 0.8f, r, dark(r, 0.5f), M_FUR, 1.2f, sinf(time * 3 + i) * 0.08f); } if (c >= 4) for (int i = -1; i <= 1; i += 2) skull(i * 21.f, -28, 5.4f); } break;
    case T_FRUIT: { line(18, 10, 18, -10, 1.8f, K(0xC89840), M_METAL, 1); line(12, -10, 24, -10, 1.6f, K(0xC89840), M_METAL, 1); for (int i = -1; i <= 1; i += 2) { line(18 + i * 6.f, -10, 18 + i * 6.f, -4, 0.8f, INK); pie(18 + i * 6.f, -5, 3.6f, PI / 2, PI, K(0xFFD860), K(0xB07818), M_METAL, 1); } if (c >= 2) { box(-17, 12, 5.4f, 6.4f, 1, K(0x7C1C1C), K(0x401010), M_FUR, 1.3f); box(-16.4f, 12, 3.8f, 5, 0.5f, K(0xE8D8B0), K(0xB8A078), M_PAPER); }
        if (c >= 3) boneHand(0, 14, 1.3f, PI); if (c >= 4) { skull(0, -21, 7); for (int i = -1; i <= 1; i++) tri(i * 3.4f, -28.f + abs(i), 1.9f, 3.6f, K(0xFFE060), K(0xC88818), M_METAL, 1); } } break;
    case T_TITAN: { for (int i = -1; i <= 1; i += 2) { glow(i * 4.5f, -4.4f, 7, rgb(0xFF2010, 0.9f)); ell(i * 4.5f, -4.4f, 1.7f, 1.7f, rgb(0xFFD0A0), rgb(0xFF3010)); } if (c >= 2) for (int i = 0; i < 4; i++) line(-9.f + i * 5, 9, -6.f + i * 5, 17, 1.7f, K(0xC82820), 0, 0.6f); if (c >= 3) for (int i = -1; i <= 1; i += 2) for (int k = 0; k < 4; k++) ring(i * (20.f + (k & 1) * 2), 4.f + k * 4.4f, 2.7f, 1.6f, K(0x8C96A8), 4, 0, 1, M_METAL);
        if (c >= 4) for (int i = -1; i <= 1; i += 2) { line(i * 8.f, -4, i * 15.f, -9, 5, rgb(0xCBAD91), M_BONE, 1.4f); line(i * 15.f, -9, i * 14.f, -17, 3.4f, rgb(0xCBAD91), M_BONE, 1.4f); flame(i * 14.f, -21, 5.5f, time + i); } } break;
    case T_HOUND: { for (int i = 0; i < c; i++) ell(-6.f + i * 4, 9, 1.6f, 1.6f, K(0xFFFFFF), K(0xB8B0A8), M_BONE, 0.8f); if (c >= 2) { ring(-11, 0, 6, 3.4f, rgb(0xCBAD91), 1.4f, -0.8f, 1.3f, M_BONE); ell(-13, -6, 3, 2, INK, INK, 0, 1); } if (c >= 3) for (int i = 0; i < 2; i++) { float f = fmodf(time * 0.9f + i * 0.5f, 1.f); ring(0, -12, 6 + f * 18, 2, K(0xE8E0D0, 0.8f * (1 - f)), 0.8f); } if (c >= 4) { Push d(at(0, 20, 0, 1.25f)); hound(time * 0.4f, 2, 3); } } break;
    case T_JAR: { Col m = K(0xB0D8FF); for (int i = 0; i < 2 + c; i++) { float t = fmodf(time * 0.35f + i * 0.21f, 1.f); ell(-12.f + i * 24.f / (1 + c), 4 + t * 12, 1.3f, 2.4f, fade(m, 1 - t), fade(m, 1 - t)); } if (c >= 2) ring(0, 3, 15, 1.6f, fade(m, 0.8f), 1.2f, PI); if (c >= 3) { glow(0, 2, 20, fade(m, 0.7f)); ell(0, 2, 7, 8.6f, K(0xF0F8FF, 0.9f), K(0x90B8E0, 0.8f), 0, 1); for (int i = -1; i <= 1; i += 2) ell(i * 2.7f, 0, 1.7f, 2.4f, INK, INK); ell(0, 6, 1.6f, 2.8f, INK, INK); } if (c >= 4) for (int i = -1; i <= 1; i += 2) boneHand(i * 13.f, -8, 1.2f, i * 0.5f); } break;
    case T_HOOK: { if (c < 3) { Push h(at(-13, -15)); hookAt(0xA8B0C0, false); } if (c >= 2) gear(-12, 12, 6.5f, time * 1.6f, K(0xC89840)); if (c >= 3) for (int i = 0; i < 5; i++) { float an = PI + (i + 0.5f) * PI / 5; Push h(at(cosf(an) * 20, sinf(an) * 20 + 2, an + PI / 2, 0.8f)); hookAt(0xA8B0C0, false); } if (c >= 4) { for (int i = 0; i < 8; i++) line(0, 14, cosf(i * TAU / 8) * 20, 6 + sinf(i * TAU / 8) * 20, 0.8f, K(0xE8E8F0, 0.7f)); for (int k = 1; k < 3; k++) ring(0, 8, k * 9.f, 0.9f, K(0xE8E8F0, 0.7f)); } } break;
    case T_GATE: { const Col bl = rgb(0x90C8F0); for (int i = -1; i <= 1; i += 2) { const float x = i * 20.f, y = -1 + sinf(time * 1.7f + i); line(i * 18.f, -7, x, y - 4, 1, K(0x6C6470)); glow(x, y, 13, fade(bl, 0.8f)); box(x, y, 2.6f, 3.6f, 0.8f, rgb(0xE0F4FF), bl, 0, 1.2f); } if (c >= 2) for (int i = -1; i <= 1; i += 2) boneHand(i * 10.5f, 5, 0.9f, i * -1.2f); if (c >= 3) { for (int i = 0; i < 5; i++) line(-14.f + i * 7, 13, -17.f + i * 8.5f, 18, 1.4f, INK); for (int i = -1; i <= 1; i += 2) { line(i * 7.f, -7, i * 7.f, -1, 1.2f, K(0x98A0B0), M_METAL, 0.8f); box(i * 7.f, 1, 3, 3.2f, 0.8f, K(0x6C7484), K(0x343A46), M_METAL, 1.1f); } } if (c >= 4) { glow(0, 4, 20, rgb(0x60A0E0, 0.8f)); for (int i = -1; i <= 1; i += 2) { ell(i * 4.2f, 2, 2.6f, 1.9f, rgb(0xF0FAFF), rgb(0x80B8E8), 0, 1, i * 0.35f); ell(i * 4.2f, 2, 0.8f, 1.6f, INK, INK); } } } break;  // somebody is home
    case T_OMEN: { { Push k(at(-15, 13, 0, 0.9f)); const Col bk = rgb(0x1C181E), b1 = rgb(0x0C0A0E); ring(5, 1, 5, 1.8f, bk, 1.5f, 0.4f + sinf(time * 2) * 0.2f, 0.9f); ell(0, 3, 4.4f, 5.4f, bk, b1, M_FUR, 1.2f); ell(0, -3, 3.8f, 3.4f, bk, b1, M_FUR, 1.2f); for (int i = -1; i <= 1; i += 2) { tri(i * 2.4f, -6.4f, 1.4f, 2.2f, bk, b1, 0, 0.9f, i * 0.25f); ell(i * 1.5f, -3.2f, 0.9f, 1, rgb(0xD0F050), rgb(0x80A020)); } } if (c >= 2) { glow(15, 12, 12, rgb(0xB0D0F0, 0.6f)); static const float sh[] = {12, 9, 0.3f, 17, 10, -0.5f, 14, 15, 1.2f, 18.5f, 15.5f, 2.2f}; for (int i = 0; i < 4; i++) tri(sh[i * 3], sh[i * 3 + 1], 2.6f, 3.6f, rgb(0xE0ECF8), rgb(0x7C90A8), M_METAL, 0.9f, sh[i * 3 + 2]); }
        if (c >= 3) { ell(0, 11, 6.5f, 3.6f, K(0xC8A060), K(0x7C5824), M_METAL, 1.1f); text(0, 9, "13", 6, INK, 0, 0); } if (c >= 4) for (int i = 0; i < 5; i++) { float an = PI * (0.12f + 0.19f * i), x = cosf(an) * 21, y = 4 + sinf(an) * 20; glow(x, y, 9, rgb(0x90C030, 0.7f)); skull(x, y, i == 2 ? 4.6f : 3.4f); } } break;
    case T_BELL: { for (int i = -1; i <= 1; i += 2) candle(i * 11.f, 18, 6, 2.2f, time + i); if (c >= 2) { ring(-17, 6, 6.5f, 3.4f, rgb(0xCBAD91), 1.4f, 0.8f, 1.3f, M_BONE); ell(-17, 12.4f, 2.6f, 3, INK, INK, 0, 1); } if (c >= 3) for (int i = -1; i <= 1; i += 2) trap(i * 21.f, -7, 4, 10, 0.85f, K(0x4C2C5C), K(0x1C1024), M_FUR, 1.2f, sinf(time * 2.4f + i) * 0.08f); if (c >= 4) for (int i = -2; i <= 2; i++) boneHand(i * 7.5f, 16.f + sinf(time * 2 + i * 1.7f) * 2, 1.05f, i * 0.16f); } break;
    case T_MAW: { tentacle(3, 6, 0.9f, 20, time, K(0xB85048)); if (c >= 2) { const float x = 12 + sinf(time * 1.4f) * 2, y = -22; line(4, -12, 8, -23, 1.6f, K(0x54683C), 0, 1); line(8, -23, x, y - 1, 1.4f, K(0x54683C), 0, 0.9f); glow(x, y + 3, 18, rgb(0xF0D860, 0.9f)); ell(x, y + 3, 3.2f, 3.6f, rgb(0xFFF8C0), rgb(0xE0A830), 0, 1.1f); }
        if (c >= 3) for (int i = 0; i < 2; i++) { float f = fmodf(time * 0.8f + i * 0.5f, 1.f); ring(0, 3, 30 - f * 12, 2, rgb(0xC05048, 0.7f * f)); } if (c >= 4) for (int i = 0; i < 5; i++) { float an = PI * (0.08f + 0.21f * i); boneHand(cosf(an) * 24, 3 + sinf(an) * 20, 1.1f, sinf(time * 1.8f + i * 2) * 0.25f); } } break;
    }
}
// A finished path number five: gilded blades, spiked iron, or witch fire, depending on which path it was.
static void drawFifth(int p, float r, float time) {
    if (p < 0) return; Vivid vv(0.5f); static const int gc[] = {0xFFB030, 0xFF3020, 0x70FF90}; glow(0, 0, r * 2.5f, K(gc[p], 0.55f)); const float R1 = r + 7;
    if (p == 0) for (int i = 0; i < 9; i++) { float an = -PI / 2 + (i - 4) * 0.36f, h = 8.5f - abs(i - 4) * 0.9f; tri(cosf(an) * (R1 + 2), sinf(an) * (R1 + 2), 2.7f, h, K(0xFFE878), K(0xB07010), M_METAL, 1.3f, an + PI / 2); }
    else if (p == 1) { ring(0, 0, R1, 4, K(0x7C8494), 4, 0, 1.3f, M_METAL); for (int i = 0; i < 10; i++) { float an = i * TAU / 10 + 0.15f; tri(cosf(an) * (R1 + 6), sinf(an) * (R1 + 6), 2.4f, 5.5f, K(0xE8ECF4), K(0x5C6478), M_METAL, 1.2f, an + PI / 2); } }
    else for (int i = 0; i < 9; i++) { float an = i * TAU / 9 - time * 0.5f, h = 7 + sinf(time * 9 + i * 2) * 1.6f; glow(cosf(an) * R1, sinf(an) * R1, 10, K(0x50FF80, 0.5f)); tri(cosf(an) * R1, sinf(an) * R1 - 2, 3, h, K(0xD0FFD0), K(0x209848)); }
}
// A horror: a hole in the ground with too many arms around it, and the tower standing in the middle, larger than it should be.
static const int HCOL[T_COUNT] = {0xFF3018, 0xFF6010, 0xB8C8FF, 0xFF8020, 0xA0E8FF, 0xB8E020, 0xFFE060, 0x40E0C0, 0xFF4030, 0xC060FF, 0xE09040, 0xFF2040, 0xFFC020, 0xFF3010, 0, 0xFF7030, 0x60FFD8, 0xE8E0FF, 0xFF5020, 0xA8E040, 0xF0C070, 0x40D8A0};
static void horrorBack(int type, float r, float time) {
    Vivid vv(0.6f); Col g = K(HCOL[type]); glow(0, 0, r * 4.4f, fade(g, 0.55f + 0.12f * sinf(time * 2.3f)));
    for (int i = 0; i < 7; i++) { float an = i * 0.9f + time * 0.3f; put(S_ELL, M_SMOKE, cosf(an) * r * 0.8f, sinf(an) * r * 0.7f + 4, r * 1.3f, r * 1.1f, rgb(0x120A10, 0.85f), 0).seed = i * 0.37f; }
    ell(0, 4, r * 1.65f, r * 1.4f, rgb(0x0A0508), rgb(0x0A0508), 0, 2); ring(0, 4, r * 1.55f, 2, fade(g, 0.9f));
    for (int i = 0; i < 9; i++) {  // the arms: shoulder, elbow, hand, each on its own slow beat
        float an = i * TAU / 9 + 0.2f + sinf(time * 1.3f + i * 2.1f) * 0.12f, R0 = r * 1.15f, R1 = r * 1.95f + sinf(time * 1.9f + i) * 2, R2 = r * 2.3f + sinf(time * 2.3f + i * 1.7f) * 4, bend = (i & 1 ? 1 : -1) * 0.34f;
        float ex = cosf(an + bend) * R1, ey = 4 + sinf(an + bend) * R1 * 0.92f, hx = cosf(an) * R2, hy = 4 + sinf(an) * R2 * 0.92f; line(cosf(an) * R0, 4 + sinf(an) * R0, ex, ey, 5.4f, rgb(0x4B2A2A), M_CLAY, 1.4f); ell(ex, ey, 3.4f, 3.4f, rgb(0x6C3C34), rgb(0x301414), M_CLAY, 1.1f); line(ex, ey, hx, hy, 3.8f, rgb(0x5B2C2D), M_CLAY, 1.3f); boneHand(hx, hy, 1.15f, atan2f(hy - ey, hx - ex) + PI / 2);
    }
}
static void horrorFront(int type, float r, float time) {
    Vivid vv(0.6f); Col g = K(HCOL[type]);
    for (int i = -1; i <= 1; i += 2) { float x0 = i * r * 0.55f, x1 = i * r * 1.25f, x2 = i * r * 1.05f; line(x0, -r * 0.8f, x1, -r * 1.35f, 6, rgb(0x8B6D4C), M_BONE, 1.6f); line(x1, -r * 1.35f, x2, -r * 2.15f, 3.8f, rgb(0xCBAD91), M_BONE, 1.5f); tri(x2 - i * 0.5f, -r * 2.4f, 1.9f, 4.5f, rgb(0xEBDCC0), rgb(0xCBAD91), M_BONE, 1.2f, i * -0.15f); }
    for (int i = 0; i < 4; i++) { float an = time * 0.8f + i * TAU / 4, x = cosf(an) * r * 1.75f, y = sinf(an) * r * 0.62f + r * 0.4f; glow(x, y, 13, fade(g, 0.7f)); skull(x, y, 5.4f); }
}
static void drawPlane(int a, int b, float ang, float time);
// The whole tower with everything it has. Shop, sidebar, handbook and map all come through here.
static void drawFull(int type, const int* up, float ang, float kick, float time, int lv, float orb, bool inShop, bool legend, bool horror) {
    float r = TD[type].r; if (horror) horrorBack(type, r, time); else { if (legend) legendBack(r, time); if (type != T_HERO) for (int p = 0; p < 3; p++) if (up[p] >= 5) drawFifth(p, r, time); }
    { Push big(at(0, 0, 0, horror ? 1.22f : 1)); int look[3] = {up[0], up[1], up[2]}; if (horror && type == T_MAGE) look[1] = 2; drawTower(type, look[0], look[1], ang, kick, time, lv, orb, inShop); drawThird(type, look[2], ang, time, inShop); }
    if (horror) horrorFront(type, r, time); else if (legend) legendFront(r, time);
}
static void drawPlane(int a, int b, float ang, float time) {  // the flying part, drawn above the balloons
    Vivid vv(0.38f); Push p(at(0, 0, ang + PI / 2)); Col c0 = K(b >= 3 ? 0xE04838 : a >= 3 ? 0x58A8E0 : 0xFFD040), c1 = K(b >= 3 ? 0x98281C : a >= 3 ? 0x2C6CA8 : 0xD89420), tr = K(b >= 3 ? 0xFFF0D0 : a >= 3 ? 0xFFFFFF : 0xE04030);
    if (a >= 1) for (int i = -2; i <= 2; i++) if (i) dart(i * 7.f, -3, a >= 4 ? 9.f : 6.f, K(0xC88C48), K(0xF0F4FC), a >= 4 ? 2.4f : 1.7f);
    if (b >= 3) for (int i = -1; i <= 1; i += 2) for (int k = 0; k < (b >= 4 ? 2 : 1); k++) { box(i * (9.f + k * 6), -5, 2.2f, 7, 2, K(0xF4F4F8), K(0xB0B8C8), M_PLASTIC, 1.1f); tri(i * (9.f + k * 6), -13, 2.2f, 3, K(0xE0282C), K(0xA01C20), 0, 1); }
    box(0, 0, 21, 5, 4.5f, c0, c1, M_PLASTIC, OW); for (int i = -1; i <= 1; i += 2) box(i * 16.f, 0, 2, 4.8f, 1, tr, tr); box(0, 16, 8.5f, 3, 2.5f, c0, c1, M_PLASTIC, 1.5f); put(S_BALLOON, M_PLASTIC, 0, 3, 5, 15, c1, c0, OW, PI); line(0, 13, 0, 19, 2.2f, tr, 0, 1);
    if (a >= 2) for (int i = -1; i <= 1; i += 2) { ell(i * 8.5f, 0, 3.6f, 3.6f, K(0x3A3E48), K(0x24262E), M_METAL, 1.1f); ell(i * 8.5f, -0.4f, 2.3f, 2.3f, K(0x90FFA8), K(0x28C050), M_RUBBER); }  // spotting lamps
    if (b >= 1) for (int i = -1; i <= 1; i += 2) nut(i * 5.5f, 8, b >= 2 ? 4.f : 2.8f);
    ell(0, 0, 3.6f, 3.4f, K(0xA86E38), K(0x7A4A20), M_FUR, 1.2f); if (a >= 2) box(0, -2, 3.6f, 1.4f, 1, K(0x90FFA8), K(0x28C050), 0, 0.9f); else box(0, -2, 3, 1.1f, 1, K(0xBCE8FF), K(0x78C0F0), 0, 0.7f);
    if (a >= 4 || b >= 4) for (int i = -1; i <= 1; i += 2) pip(i * 11.f, 0, 0xFFF0A0, 3.6f);
    ell(0, -12.5f, 9, 1.8f, K(0xFFFFFF, 0.5f), K(0xFFFFFF, 0.5f)); line(-8 * cosf(time * 40), -12.5f, 8 * cosf(time * 40), -12.5f, 1.8f, K(0x4C3820)); ell(0, -12.5f, 2, 2, K(0x5C626E), K(0x3A3E48), 0, 0.9f);
}

// ---------------------------------------------------------------- balloons
static float hullY(float x, float L, float H) { return H * sqrtf(tmax(0.f, 1 - x * x / (L * L))); }
static void hoop(float x, float w, float L, float H, Col c) { float h = hullY(fabsf(x) + w, L, H) - 0.8f; if (h > 1) box(x, 0, w, h, 2, c, c); }
// The five later modifiers. Each changes the outline or glows, and each has its own spot, so any of them can go together:
// horns on the sides of the head, fire on top, boils at the edges, chain across the middle, gold along the bottom.
static void modsBehind(int mods, float r, float wob, float time) {
    if (mods & MOD_CURSE) { glow(0, -r * 0.2f, r * 2.3f, rgb(0x8038C8, 0.75f)); for (int i = -1; i <= 1; i += 2) { line(i * r * 0.5f, -r * 0.62f, i * r * 1.06f, -r * 0.98f, r * 0.36f, K(0xD8C8A8), M_BONE, 1.4f); line(i * r * 1.06f, -r * 0.98f, i * r * 1.02f, -r * 1.42f, r * 0.24f, K(0xE8DCC0), M_BONE, 1.3f); tri(i * r * 0.97f, -r * 1.64f, r * 0.1f, r * 0.2f, K(0xF4ECD8), K(0xD8C8A8), M_BONE, 1.1f, -i * 0.25f); } }
    if (mods & MOD_WRATH) { glow(0, 0, r * 2.0f, rgb(0xE04818, 0.7f)); for (int i = -1; i <= 1; i++) flame(i * r * 0.36f, -r * (i ? 1.1f : 1.34f), r * (i ? 0.44f : 0.62f), time + wob + i, i * 0.35f); }
    if (mods & MOD_GILD) { glow(0, r * 0.3f, r * 1.9f, rgb(0xE8B030, 0.6f)); for (int i = 0; i < 3; i++) { float t = fmodf(time * 0.9f + i * 0.333f + wob, 1.f); ell(sinf(i * 2.4f + wob) * r * 0.5f, r * (0.9f + t * 1.0f), r * 0.15f * fabsf(cosf(time * 7 + i)) + 0.6f, r * 0.15f, K(0xFFE060, 1 - t), K(0xE8A020, 1 - t), M_PLASTIC, 0.8f); } }
    if (mods & MOD_BLOAT) glow(0, 0, r * 1.9f, rgb(0x90A830, 0.5f));
}
static void modsFront(int mods, float r, float wob, float time) {
    if (mods & MOD_WRATH) { static const float c[4][4] = {{-0.1f, -0.92f, 0.12f, -0.45f}, {0.12f, -0.45f, -0.2f, -0.05f}, {-0.2f, -0.05f, -0.62f, 0.2f}, {-0.2f, -0.05f, 0.42f, 0.38f}}; float a = 0.8f + 0.2f * sinf(time * 6 + wob); for (int k = 0; k < 2; k++) for (auto& q : c) line(q[0] * r, q[1] * r, q[2] * r, q[3] * r, r * (k ? 0.09f : 0.22f), k ? K(0xFFD060, a) : rgb(0x3A0C04)); }  // split skin with fire under it
    if (mods & MOD_BLOAT) { static const float q[6][3] = {{-0.86f, -0.32f, 0.25f}, {0.9f, 0.1f, 0.29f}, {-0.74f, 0.52f, 0.2f}, {0.46f, -0.72f, 0.21f}, {0.42f, 0.66f, 0.24f}, {-0.28f, -0.5f, 0.15f}}; for (int i = 0; i < 6; i++) { float w = r * q[i][2] * (1 + 0.1f * sinf(time * 4 + i * 1.7f + wob)); ell(q[i][0] * r, q[i][1] * r, w, w, K(0xC8D860), K(0x687820), M_RUBBER, 1.3f); ell(q[i][0] * r, q[i][1] * r, w * 0.36f, w * 0.36f, K(0xF4F0B0), K(0xD0C860)); } }
    if (mods & MOD_CHAIN) { Push p(at(0, 0, -0.42f)); for (int i = -2; i <= 2; i++) { float x = i * r * 0.41f; if (i & 1) box(x, 0, r * 0.23f, r * 0.08f, r * 0.08f, K(0xB0B8C4), K(0x68707C), M_METAL, 1.4f); else { ell(x, 0, r * 0.27f, r * 0.2f, K(0xC8D0DC), K(0x68707C), M_METAL, 1.4f); ell(x, 0, r * 0.13f, r * 0.08f, INK, INK); } } }
    if (mods & MOD_GILD) for (int i = 0; i < 5; i++) { float an = PI * (0.14f + 0.18f * i); gold(cosf(an) * r * 0.78f, sinf(an) * r * 0.76f, r * 0.2f); }
}
static void chainTo(float x, float y) {  // from here to the balloon in front, sagging a little
    float d = sqrtf(len2(x, y)), an = atan2f(y, x); int n = tmax(2, (int)(d / 8)); for (int i = 1; i < n; i++) { float t = (float)i / n; Push p(at(x * t, y * t + sinf(t * PI) * 5, an)); if (i & 1) box(0, 0, 6, 2, 1.8f, rgb(0xE8ECF4), rgb(0x98A0AC), M_METAL, 2); else { ell(0, 0, 6.2f, 4.6f, rgb(0xF0F4FA), rgb(0x98A0AC), M_METAL, 2); ell(0, 0, 2.8f, 1.7f, INK, INK); } }
}
static void drawBalloon(int type, int mods, float r, float wob, float time, float hpf = 1, int seg = 4, float dir = 0) {
    Vivid vv(isBlimp(type) ? 0.55f : 0.85f); bool camo = (mods & MOD_CAMO) != 0, big = isBlimp(type); float sw = big ? 0 : sinf(time * 2.4f + wob) * 0.09f; Col c = K(BCOL[type]), lo = dark(c, 0.24f);
    auto skin = [&](Prim& p) -> Prim& { p.seed = 0.13f + fmodf(fabsf(wob), 1.f) * 0.7f; p.ex = camo ? 1.f : 0.f; return p; };
    if (!big) {
        Push base(at(0, 0, sw)); bool bloat = (mods & MOD_BLOAT) != 0; Push fat(at(0, 0, 0, bloat ? 1.14f + 0.03f * sinf(time * 3 + wob) : 1)); modsBehind(mods, r, wob, time); bool heart = (mods & MOD_REGROW) != 0; int m = type == B_METAL ? M_METAL : type == B_STRIPED ? M_STRIPE : type == B_CLAY ? M_CLAY : type == B_STONE ? (camo ? M_CLAY : M_ROCK) : type == B_LEATHER || type == B_WAX ? M_CLAY : type == B_COFFIN ? M_WOOD : type == B_GLASS ? M_METAL : M_RUBBER; Col a = c, b = lo;
        if (type == B_ROCKET) for (int i = -1; i <= 1; i += 2) tri(i * r * 0.72f, r * 0.72f, r * 0.34f, r * 0.5f, K(0xF4F4F8), K(0xB4BCCC), M_PLASTIC, 1.4f, i * 0.35f);  // fins
        if (type == B_GLASS) { a = K(0x4C4858); b = K(0x201C28); } if (type == B_WAX) { b = K(0xA08048); line(0, -r * 1.0f, r * 0.08f, -r * 1.4f, r * 0.14f, K(0x3C3028), M_CLAY, 1); } if (type == B_COFFIN) { a = K(0x7C5430); b = K(0x3C2616); }
        if (type == B_METAL) { a = K(0xC0C8D8); b = K(0x707C94); } if (type == B_STRIPED) { a = K(0xF8F8FC); b = K(0x34323C); } if (type == B_WHITE) b = K(0xC4CCDC); if (type == B_BLACK) { a = K(0x4A4856); b = K(0x1E1C26); }
        Col kc = type == B_STRIPED ? K(0x34323C) : b; tri(0, r * (heart ? 1.06f : 1.14f), r * 0.24f, r * 0.17f, kc, dark(kc, 0.3f), M_CLAY, 1.3f); box(0, r * (heart ? 0.98f : 1.04f), r * 0.15f, r * 0.07f, r * 0.06f, K(0xC8A878), K(0x7C5830), M_CLAY, 0.8f);
        skin(heart ? put(S_HEART, m, 0, 0, r * 1.28f, r * 1.06f, a, b, OW) : put(S_BALLOON, m, 0, 0, r * (bloat ? 1.08f : 0.92f), r * 1.10f, a, b, OW));
        if (type == B_METAL) for (int i = -1; i <= 1; i += 2) for (int k = -1; k <= 1; k += 2) ell(i * r * 0.42f, (k * 0.42f - 0.05f) * r, r * 0.08f, r * 0.08f, K(0xF4F8FF), K(0x586478), 0, 0.7f);
        switch (type) {
        case B_SLICK: ring(0, -r * 0.08f, r * 0.56f, r * 0.14f, K(0x60F0E0, 0.85f), 0.65f, 0.7f); ring(0, -r * 0.08f, r * 0.36f, r * 0.10f, K(0xFF80E0, 0.8f), 0.6f, 0.7f);  // an oily sheen, and drips
            for (int i = 0; i < 3; i++) { float d = 0.16f * sinf(time * 1.6f + wob + i * 2); ell((i - 1) * r * 0.46f, r * (0.82f + (i == 1) * 0.2f + d), r * 0.13f, r * 0.24f, c, lo, M_RUBBER, 1.1f); } break;
        case B_ROCKET: box(0, r * 0.02f, r * 0.86f, r * 0.15f, 1, K(0xF4F4F8), K(0xC8D0DC), M_METAL, 1); ell(0, -r * 0.46f, r * 0.25f, r * 0.25f, K(0xB8ECFF), K(0x4C9CD0), M_RUBBER, 1.2f); break;
        case B_ZAPPER: tri(r * 0.13f, -r * 0.32f, r * 0.24f, r * 0.42f, K(0xFFF070), K(0xFFC818), 0, 1.3f, 0.35f); tri(-r * 0.13f, r * 0.28f, r * 0.24f, r * 0.42f, K(0xFFC818), K(0xFFF070), 0, 1.3f, PI + 0.35f); if (sinf(time * 13 + wob * 5) > 0.5f) for (int i = -1; i <= 1; i += 2) { line(i * r * 0.95f, -r * 0.3f, i * r * 1.2f, -r * 0.1f, 1.6f, K(0xFFF070)); line(i * r * 1.2f, -r * 0.1f, i * r * 1.0f, r * 0.12f, 1.6f, K(0xFFF070)); } break;
        case B_SMOKE: for (int i = 0; i < 5; i++) { static const float q[5][3] = {{-0.72f, 0.18f, 0.3f}, {0.74f, 0.12f, 0.32f}, {-0.5f, 0.66f, 0.36f}, {0.5f, 0.62f, 0.38f}, {0, 0.84f, 0.36f}}; float w = 1 + 0.08f * sinf(time * 2.3f + i * 1.9f + wob); ell(q[i][0] * r, q[i][1] * r, q[i][2] * r * w, q[i][2] * r * w, K(0xC4BCD0), K(0x8880A0), M_CLAY, 1.3f); } break;
        case B_BUBBLER: for (int i = 0; i < 4; i++) { static const float q[4][3] = {{-0.36f, 0.1f, 0.26f}, {0.34f, -0.18f, 0.32f}, {0.18f, 0.48f, 0.2f}, {-0.12f, -0.6f, 0.16f}}; ell(q[i][0] * r, q[i][1] * r, q[i][2] * r, q[i][2] * r, K(0xFFFFFF, 0.75f), K(0xB8F4FF, 0.55f), 0, 1); ell((q[i][0] - q[i][2] * 0.35f) * r, (q[i][1] - q[i][2] * 0.35f) * r, r * 0.06f, r * 0.06f, K(0xFFFFFF), K(0xFFFFFF)); } break;
        case B_MEDIC: box(0, 0, r * 0.56f, r * 0.2f, 1, K(0x189050), K(0x189050), M_PLASTIC, 1.5f); box(0, 0, r * 0.2f, r * 0.56f, 1, K(0x189050), K(0x189050), M_PLASTIC, 1.5f); break;
        case B_STONE: for (int i = 0; i < 3; i++) ell((i - 1) * r * 0.42f, -r * (i == 1 ? 0.92f : 0.74f), r * 0.34f, r * 0.2f, K(0x7CB848), K(0x4C8030), M_FUR, 1.1f); break;  // moss on top
        case B_TEAL: for (int i = -1; i <= 1; i += 2) ell(i * r * 0.36f, (0.02f + i * 0.14f) * r, r * 0.36f, r * 0.42f, K(0x58A8F4), K(0x1C549C), M_RUBBER, 1.2f, i * 0.12f); break;  // the two inside push against the skin
        case B_VIOLET: { static const float q[5][5] = {{-0.3f, -0.2f, 0.42f, 0.24f, 0.7f}, {-0.02f, -0.06f, 0.36f, 0.2f, -0.4f}, {-0.36f, 0.14f, 0.24f, 0.17f, 0.2f}, {0.42f, 0.4f, 0.24f, 0.15f, -0.7f}, {0.44f, -0.5f, 0.2f, 0.12f, 0.6f}}; for (int k = 0; k < 2; k++) for (auto& e : q) ell(e[0] * r, e[1] * r, e[2] * r * (k ? 0.78f : 1.12f), e[3] * r * (k ? 0.7f : 1.2f), k ? K(0x1C0C28, 0.85f) : K(0x9C8C40, 0.6f), k ? K(0x140818, 0.85f) : K(0x74682C, 0.6f), 0, 0, e[4]); } break;  // ragged bruises, dark with a yellow rim
        case B_LEATHER: { static const float q[4][2] = {{-0.12f, -0.98f}, {0.1f, -0.34f}, {-0.08f, 0.3f}, {0.08f, 0.92f}}; for (int i = 0; i < 3; i++) line(q[i][0] * r, q[i][1] * r, q[i + 1][0] * r, q[i + 1][1] * r, r * 0.12f, K(0x2C1A0C)); for (int i = 0; i < 5; i++) { float y = (-0.72f + i * 0.35f) * r; line(-r * 0.3f, y - r * 0.07f, r * 0.3f, y + r * 0.07f, r * 0.13f, K(0xF0DCB0), M_BONE, 0.8f); } } break;
        case B_GLASS: for (int i = 0; i < NGLASS; i++) { float an = -PI / 2 + i * TAU / NGLASS; Col g = K(BCOL[GLASS[i]]); ell(cosf(an) * r * 0.5f, sinf(an) * r * 0.54f, r * 0.33f, r * 0.29f, light(g, 0.25f), dark(g, 0.12f), M_PLASTIC, 1, an); } ell(0, 0, r * 0.2f, r * 0.2f, K(0xFFF0B0), K(0xE0A830), M_PLASTIC, 1); break;  // a rose window, one petal for each one inside
        case B_WAX: for (int k = 0; k < 2; k++) { static const float q[4][3] = {{-0.58f, -0.12f, 0.3f}, {-0.16f, 0.5f, 0.36f}, {0.26f, 0.02f, 0.26f}, {0.58f, 0.24f, 0.28f}}; const float o = k ? 0 : 0.1f * r; Col w = k ? K(0xF4DCA0) : K(0x5C4018); const int mt = k ? M_CLAY : 0; for (auto& e : q) line(e[0] * r, -r * 0.6f, e[0] * r, e[1] * r, e[2] * r + o, w, mt, 0); ell(0, -r * 0.62f, r * 0.66f + o * 0.5f, r * 0.36f + o * 0.5f, w, k ? K(0xE0C080) : w, mt); } break;  // one sheet of melted wax over the top, running down in four places
        case B_COFFIN: trap(0, -r * 0.5f, r * 0.46f, r * 0.26f, 0.6f, K(0xB08048), K(0x8C6034), M_WOOD, 1.2f); trap(0, r * 0.26f, r * 0.46f, r * 0.52f, 0.6f, K(0x8C6034), K(0xB08048), M_WOOD, 1.2f, PI); box(0, -r * 0.24f, r * 0.42f, r * 0.05f, 0, K(0x9C6E3C), K(0x9C6E3C), M_WOOD); box(0, 0, r * 0.08f, r * 0.42f, 1, K(0xF0E4C4), K(0xB8A078), M_BONE, 0.8f); box(0, -r * 0.16f, r * 0.24f, r * 0.08f, 1, K(0xF0E4C4), K(0xB8A078), M_BONE, 0.8f); for (int i = -1; i <= 1; i += 2) for (int k = -1; k <= 1; k += 2) ell(i * r * 0.68f, (k * 0.4f - 0.05f) * r, r * 0.08f, r * 0.08f, K(0xE8ECF4), K(0x586478), M_METAL, 0.7f); break;  // a lid, a cross, four nails
        case B_ORANGE: case B_LIME: case B_INDIGO: case B_CRIMSON: case B_CYAN: {  // a tear in the skin shows the color underneath, with the loose flap hanging off it
            Col u = K(BCOL[LADDER[rung(type) - 1]]); Push rip(at(r * 0.04f, r * 0.02f, 0.55f));
            // three times: the pale stretched lip of the skin, the black gap, and the layer inside. The split runs out into points: angle, reach, width
            static const float q[7][3] = {{0, 0.80f, 0.17f}, {0.95f, 0.56f, 0.13f}, {1.9f, 0.50f, 0.12f}, {2.7f, 0.66f, 0.12f}, {3.3f, 0.84f, 0.16f}, {4.3f, 0.54f, 0.13f}, {5.4f, 0.56f, 0.12f}};
            for (int k = 0; k < 2; k++) { const float o = k ? 0 : r * 0.055f; const Col a = k ? INK : light(c, 0.45f); ell(0, 0, r * 0.35f + o, r * 0.53f + o, a, a); for (auto& e : q) { const float l = e[1] * 0.5f * r; tri(sinf(e[0]) * l, -cosf(e[0]) * l, e[2] * r + o, l + o, a, a, 0, 0, e[0]); } }
            ell(0, 0, r * 0.28f, r * 0.46f, light(u, 0.2f), dark(u, 0.1f), M_RUBBER); break; }
        case B_DECOY: ell(0, -r * 0.08f, r * 0.66f, r * 0.66f, K(0xFFFFFF), K(0xE0E0E8), M_PLASTIC); ell(0, -r * 0.08f, r * 0.43f, r * 0.43f, K(0xF03038), K(0xC02028), M_PLASTIC); ell(0, -r * 0.08f, r * 0.2f, r * 0.2f, K(0xFFFFFF), K(0xF0F0F4), M_PLASTIC); break;
        }
        if (camo && type >= B_TEAL && type <= B_CYAN) { static const float q[6][5] = {{-0.46f, -0.44f, 0.36f, 0.22f, 0.4f}, {0.4f, -0.12f, 0.36f, 0.24f, -0.5f}, {-0.2f, 0.3f, 0.36f, 0.2f, -0.2f}, {0.2f, -0.76f, 0.3f, 0.15f, 0.2f}, {0.2f, 0.64f, 0.24f, 0.15f, 0.5f}, {-0.64f, 0.02f, 0.18f, 0.22f, 0}}; for (int i = 0; i < 6; i++) { auto& e = q[i]; Col g = K(i % 3 == 0 ? 0x34481C : i % 3 == 1 ? 0x7C6830 : 0x1C2814); ell(e[0] * r, e[1] * r, e[2] * r, e[3] * r, g, dark(g, 0.25f), M_FUR, 0, e[4]); } }  // these have something painted on, so the mold has to grow over it
        if (type == B_CLAY || type == B_STONE || type == B_COFFIN) for (int k = 0; k < 3; k++) if (hpf < 0.76f - k * 0.25f) { float x = (k - 1) * r * 0.42f, y = (k == 1 ? -0.6f : -0.25f) * r; for (int i = 0; i < 3; i++) { float nx = x + (i & 1 ? -0.17f : 0.2f) * r, ny = y + r * 0.27f; line(x, y, nx, ny, type == B_COFFIN ? 3.f : 1.9f, K(type == B_COFFIN ? 0x080404 : 0x4C2810)); x = nx; y = ny; } }
        if (mods & MOD_ARMOR && (type == B_METAL || type == B_CLAY || type == B_COFFIN)) for (int i = 0; i < 2; i++) { Push p(at(0, 0, i ? 0.7f : -0.7f)); box(0, 0, r * 0.92f, r * 0.17f, 1, K(0x7C8698), K(0x4C5464), M_METAL, 1.2f); for (int k = -1; k <= 1; k += 2) ell(k * r * 0.62f, 0, r * 0.07f, r * 0.07f, K(0xF4F8FF), K(0xF4F8FF)); }
        modsFront(mods, r, wob, time); return;
    }
    if (type == B_KING) {  // the king stays upright so his crown does too
        Push q(at(0, sinf(time * 1.6f) * 2, sinf(time * 1.3f) * 0.04f, r / 70)); int sk = (4 - seg) & 3; Col a = K(sk == 0 ? 0xF03834 : sk == 1 ? 0xD0D8E8 : sk == 2 ? 0x54525F : 0xFFFFFF), b = K(sk == 0 ? 0x9C1420 : sk == 1 ? 0x707C94 : sk == 2 ? 0x1C1A24 : 0xB8C4DA);
        tri(0, 70, 15, 10, b, dark(b, 0.3f), 0, 2); trap(0, 54, 50, 17, 0.62f, K(0x7C2C9C), K(0x501C6C), M_FUR, 2.2f); for (int i = 0; i < 7; i++) ell(-48.f + i * 16, 69, 9, 6.5f, K(0xFFFFFF), K(0xD8D8E4), M_FUR, 1.3f);
        put(S_BALLOON, sk == 1 ? M_METAL : M_RUBBER, 0, 0, 62, 66, a, b, 2.8f); if (sk == 1) for (int i = 0; i < 10; i++) ell(cosf(i * TAU / 10) * 49, -4 + sinf(i * TAU / 10) * 50, 2.8f, 2.8f, K(0xF4F8FF), K(0x586478), 0, 1);
        trap(0, -60, 36, 12, 1.2f, K(0xFFE060), K(0xD89018), M_METAL, 2.2f); for (int i = 0; i < 5; i++) { float x = -36.f + i * 18, h = i == 2 ? 17.f : 12.f; tri(x, -70 - h, 9, h, K(0xFFE880), K(0xF0B020), M_PLASTIC, 1.8f); ell(x, -72 - h * 2, 4.2f, 4.2f, K(i & 1 ? 0x38A8E0 : 0xE0282C), K(i & 1 ? 0x1C6CA8 : 0x98141C), M_RUBBER, 1.3f); }
        eyes(0, -14, 20, 11.5f); for (int i = -1; i <= 1; i += 2) { line(i * 9.f, -26, i * 33.f, -34, 6, sk == 2 ? K(0xD8D8E0) : INK); ell(i * 15.f, 14, 18, 6.5f, K(0xFFFFFF), K(0xC8C8D8), M_FUR, 1.6f, i * 0.35f); } ell(0, 28, 11, 7, K(0x3C1018), K(0x70202C), 0, 1.6f); return;
    }
    Push base(at(0, 0, dir + sinf(time * 1.7f + wob) * 0.03f, 1, type == B_PHANTOM && camo ? 0.38f : 1));    auto fin = [&](float x, float y, float w, float h, Col f, float an) { tri(x, y, w, h, light(f, 0.12f), f, M_PLASTIC, 2, an); };
    auto pod = [&](float x, float y, float s, Col f) { box(x, y, 8 * s, 3.6f * s, 3 * s, f, dark(f, 0.35f), M_PLASTIC, 1.6f); ell(x - 9 * s, y, 1.8f * s, 6 * s, K(0xFFFFFF, 0.5f), K(0xFFFFFF, 0.5f)); };
    switch (type) {
    case B_MINNOW: { Col f = K(0x188078); for (int i = -1; i <= 1; i += 2) { fin(-37, i * 15.f, 9, 15, f, -PI / 2 + i * 0.75f); pod(-6, i * 25.f, 0.9f, K(0xB8C0D0)); } skin(ell(0, 0, 43, 24, c, K(0x147068), M_RUBBER, 2.2f)); hoop(-20, 2, 43, 24, K(0xFFFFFF, 0.85f)); hoop(8, 2, 43, 24, K(0xFFFFFF, 0.85f)); box(-32, 0, 13, 2.4f, 2, f, f, M_PLASTIC, 1.6f);
        for (int i = -1; i <= 1; i += 2) { ember(28, i * 11.f, 4.4f); } } break;
    case B_WHALE: { Col f = K(0x283C80); box(-60, 0, 14, 8, 6, light(f, 0.1f), f, M_PLASTIC, 2); for (int i = -1; i <= 1; i += 2) { ell(-73, i * 17.f, 9, 21, light(f, 0.12f), f, M_PLASTIC, 2.2f, i * 0.45f); fin(4, i * 42.f, 12, 13, f, i > 0 ? PI - 0.5f : 0.5f - 1.0f); pod(-26, i * 38.f, 1.2f, K(0xB8C0D0)); } skin(ell(0, 0, 65, 39, c, K(0x20306C), M_RUBBER, 2.4f)); for (int i = 0; i < 3; i++) hoop(-40.f + i * 17, 2, 65, 39, K(0xB8CCF4, 0.6f)); for (int i = -2; i <= 2; i++) line(40, i * 7.f, 58 - abs(i) * 3.f, i * 6.f, 1.8f, K(0xB8CCF4, 0.7f));
        ell(20, 0, 5, 3.4f, K(0x101838), K(0x101838), 0, 1.4f); for (int i = 0; i < 3; i++) { float t = fmodf(time * 0.8f + i * 0.33f, 1.f); ell(20 - t * 20, sinf(t * 5 + i * 2) * 5, 3 + t * 5, 3 + t * 5, K(0xFFFFFF, 0.8f * (1 - t)), K(0xD8F0FF, 0.8f * (1 - t))); }  // blowhole and spout
        for (int i = -1; i <= 1; i += 2) { ember(49, i * 17.f, 5); } } break;
    case B_JELLY: { for (int i = 0; i < 7; i++) { float y = -26.f + i * 8.7f, x = -12, l = i & 1 ? 9.f : 13.f; for (int k = 0; k < 4; k++) { float nx = x - l, ny = y + sinf(time * 4 - k * 1.1f + i * 1.3f) * 5; line(x, y, nx, ny, 4.4f - k * 0.8f, K(i & 1 ? 0xFFC8A8 : 0xF07C60), 0, 1.1f); x = nx; y = ny; } }
        float pu = 1 + 0.04f * sinf(time * 4); for (int i = 0; i < 6; i++) ell(-13, (-27.5f + i * 11) * pu, 8, 7.4f, K(0xFFD0B4), K(0xE87C60), M_RUBBER, 1.6f); skin(ell(6, 0, 32, 36 * pu, c, K(0xC84C44), M_RUBBER, 2.2f)); for (int i = 0; i < 3; i++) { Push q(at(0.f + (i == 1) * 13, (i - 1) * 16.f, -dir)); put(S_BALLOON, M_RUBBER, 0, 0, 5.4f, 6.6f, K(0xFF90C8), K(0xD84890), 1.3f); }
        for (int i = -1; i <= 1; i += 2) { ember(27, i * 13.f, 4.8f, 0xD27FA3); } } break;
    case B_TURTLE: { if (seg) { float w = sinf(time * 2.2f + wob) * 0.25f; for (int i = -1; i <= 1; i += 2) { ell(24, i * 44.f, 9, 19, K(0xD8C878), K(0x9C8840), M_RUBBER, 2, i * (0.5f + w)); ell(-32, i * 37.f, 7, 13, K(0xD8C878), K(0x9C8840), M_RUBBER, 2, i * (-0.6f - w)); } ell(57, 0, 14, 12, K(0xE4D488), K(0xA89448), M_RUBBER, 2); for (int i = -1; i <= 1; i += 2) { ember(61, i * 6.5f, 3.6f); } }
        ell(0, 0, 52, 44, K(0xE0D090), K(0xA08C48), M_PLASTIC, 2.4f); skin(ell(0, 0, 45, 37, seg ? c : K(0x4C7C40), K(0x34682C), M_RUBBER, 1.8f)); for (int i = 0; i < 7; i++) { float an = i * TAU / 6, d = i == 6 ? 0.f : 24.f; star(cosf(an) * d * 1.18f, sinf(an) * d, 10.5f, 6, 2, K(seg ? 0x98D468 : 0x78A060), K(seg ? 0x5C9C40 : 0x44703C), M_PLASTIC, 1.6f); }
        if (!seg) ring(0, 0, 49, 3, K(0xFFFFFF, 0.55f + 0.3f * sinf(time * 9))); } break;
    case B_STINGRAY: { bool keep = camo; camo = true; float s = r / 30, w = sinf(time * 6 + wob) * 0.05f; line(-22 * s, 0, -48 * s, sinf(time * 7 + wob) * 6 * s, 3.4f * s, K(0x343A2C), 0, 1.4f); for (int i = -1; i <= 1; i += 2) { tri(-4 * s, i * 20 * s, 17 * s, 15 * s, K(0x586040), K(0x3C4430), M_PLASTIC, 2, i > 0 ? PI + w : -w); glow(-26 * s, i * 9 * s, 11 * s, K(0xFF7020, 0.9f)); ell(-23 * s, i * 9 * s, 5 * s, 4 * s, K(0x5C6068), K(0x3A3E48), M_METAL, 1.4f); } skin(ell(0, 0, 32 * s, 16 * s, K(0x6C7450), K(0x3E4630), M_RUBBER, 2.2f)); camo = keep;
        for (int i = -1; i <= 1; i += 2) { tri(20 * s, i * 6 * s, 3.4f * s, 5 * s, K(0xFF5030), K(0xFFB030), 0, 1.2f, PI / 2 + i * 0.3f); } } break;
    case B_LEVIATHAN: { Col f = K(0x701C2C); for (int i = -1; i <= 1; i += 2) { fin(-72, i * 26.f, 15, 25, f, -PI / 2 + i * 0.7f); for (int k = 0; k < 3; k++) { fin(-34.f + k * 30, i * 52.f, 9, 11, f, i > 0 ? PI + 0.35f : -0.35f); } pod(-44, i * 46.f, 1.5f, K(0x8C929E)); pod(20, i * 51.f, 1.5f, K(0x8C929E)); }
        skin(ell(0, 0, 84, 50, K(0xC84050), K(0x5C1424), M_RUBBER, 2.6f)); for (int i = 0; i < 6; i++) { float x = -58.f + i * 17; hoop(x, 2.6f, 84, 50, K(0xE8F0D0, 0.55f)); } box(-14, 0, 58, 4.5f, 4, K(0xE8F0D0), K(0xB8C8A0), M_PLASTIC, 1.6f); for (int i = 0; i < 7; i++) star(-66.f + i * 17, 0, 7, 4, 2.5f, K(0xE8F0D0), K(0xB8C8A0), 0, 1.2f);
        for (int i = -1; i <= 1; i += 2) { ell(52, i * 21.f, 10, 7.5f, K(0xFFE040), K(0xF09010), 0, 2, i * 0.35f); ell(54, i * 21.f, 2.4f, 6, INK, INK, 0, 0, i * 0.35f); line(42, i * 13.f, 64, i * 21.f, 4, INK); for (int k = 0; k < 3; k++) tri(76.f - k * 4 + 3, i * (6.f + k * 8), 3.6f, 6, K(0xFFFFFF), K(0xE0E8D0), 0, 1.2f, PI / 2 + i * k * 0.25f); } } break;
    case B_EEL: {  // a long back of ribs, winding, with a mouth full of needles
        auto wy = [&](float x) { return sinf(time * 4.5f + x * 0.055f + wob) * 9 * tclamp((52 - x) / 60, 0.f, 1.f); };
        for (int i = 13; i >= 0; i--) { float x = 40.f - i * 9, w = i < 3 ? 17.f + i * 0.8f : 19.f - (i - 3) * 1.45f; for (int k = -1; k <= 1; k += 2) if (i > 1 && i < 12) tri(x - 5, wy(x) + k * (w + 1), 3.4f, 5.5f, K(0xE0D8B0), K(0x98906C), M_BONE, 1.2f, k > 0 ? PI - 0.5f : 0.5f); Prim& q = ell(x, wy(x), 9.5f, w, i & 1 ? c : light(c, 0.12f), K(0x3C4C38), M_RUBBER, 1.8f); if (i == 4) skin(q); if (i > 1) line(x, wy(x) - w * 0.62f, x, wy(x) + w * 0.62f, 2.2f, K(0xE0D8B0), M_BONE, 1); }
        trap(54, 0, 14, 15, 0.55f, light(c, 0.1f), K(0x4C5C40), M_RUBBER, 2, PI / 2); ell(61, 0, 5, 9, INK, INK, 0, 1); for (int i = 0; i < 5; i++) tri(66, -8.f + i * 4, 1.6f, 5, K(0xF4F0E0), K(0xC0B898), M_BONE, 0.8f, PI / 2); for (int i = -1; i <= 1; i += 2) ember(47, i * 9.f, 4.2f);
    } break;
    case B_LANTERN: {  // an angler: nearly all jaw, and a light that is not for you
        Col f = K(0x1C3C44); glow(76, 0, 80, rgb(0x70E8D8, 0.55f)); for (int i = -1; i <= 1; i += 2) { fin(-54, i * 14.f, 11, 18, f, -PI / 2 + i * 0.6f); fin(-6, i * 46.f, 11, 13, f, i > 0 ? PI - 0.4f : 0.4f); }
        skin(ell(-4, 0, 50, 44, c, K(0x142C34), M_RUBBER, 2.4f)); for (int i = 0; i < 5; i++) tri(-40.f + i * 13, 0, 4, 8, K(0x88A8A0), K(0x446460), M_BONE, 1.3f, -PI / 2 - 0.3f);
        ell(28, 0, 23, 37, light(c, 0.08f), K(0x1C3C44), M_RUBBER, 2); ell(34, 0, 14, 29, INK, INK, 0, 1.2f); for (int i = 0; i < 7; i++) { float y = -24.f + i * 8, l = i & 1 ? 8.f : 12.f; tri(26 + sqrtf(tmax(0.f, 1 - y * y / 900)) * 16, y, 2.6f, l, K(0xF4F0E0), K(0xB8B090), M_BONE, 1.1f, -PI / 2); }
        for (int i = -1; i <= 1; i += 2) ember(4, i * 26.f, 5, 0x70E8D8);
        float ly = sinf(time * 1.9f + wob) * 7; line(2, 0, 44, ly * 0.6f - 4, 3.4f, K(0x587C7C), M_BONE, 1.3f); line(44, ly * 0.6f - 4, 72, ly, 2.8f, K(0x587C7C), M_BONE, 1.3f); ell(76, ly, 9, 9, rgb(0xF0FFF0), rgb(0x60D8C8), M_RUBBER, 1.4f); glow(76, ly, 30, rgb(0xA0FFF0, 0.8f));
    } break;
    case B_DIGGER: {  // a mole in a shroud, dragging a coffin, claws like shovels
        for (int i = -1; i <= 1; i += 2) line(-44, i * 9.f, -66, i * 6.f, 2.4f, K(0xA0A4AC), M_METAL, 1.2f);
        { Push q(at(-84, sinf(time * 1.6f) * 3)); trap(-4, 0, 16, 20, 0.62f, K(0x7C5030), K(0x442814), M_WOOD, 2, -PI / 2); trap(14, 0, 16, 9, 0.66f, K(0x7C5030), K(0x442814), M_WOOD, 2, PI / 2); box(-2, 0, 13, 1.8f, 1, K(0xD8B860), K(0x98782C), M_METAL, 1); box(3, 0, 1.8f, 7, 1, K(0xD8B860), K(0x98782C), M_METAL, 1); }
        float dg = sinf(time * 5) * 0.22f; for (int i = -1; i <= 1; i += 2) { Push q(at(30, i * 44.f, i * 0.2f + dg)); ell(0, 0, 18, 13, K(0x8C7058), K(0x4C3828), M_FUR, 2); for (int k = -2; k <= 2; k++) tri(24, k * 6.f, 3, 13, K(0xE8E0C8), K(0x908468), M_BONE, 1.4f, PI / 2 + k * 0.14f); }
        ell(-4, 0, 54, 44, K(0x7C6450), K(0x30241C), M_FUR, 2.6f); for (int i = 0; i < 3; i++) { float x = -36.f + i * 15; box(x, 0, 3.4f, hullY(fabsf(x + 4) + 4, 54, 44) - 2, 1, K(0xB8A888), K(0x786850), M_FUR, 1.3f); }  // strips of shroud
        ell(36, 0, 22, 22, K(0x8C7058), K(0x4C3828), M_FUR, 2); ell(57, 0, 8, 7, K(0xD08080), K(0x844048), M_RUBBER, 1.5f); for (int i = -1; i <= 1; i += 2) { ember(39, i * 11.f, 4.4f); line(52, i * 5.f, 64, i * 13.f, 1.2f, K(0xD0C8B0)); }
        { Push q(at(6, 0, -PI / 2)); skull(0, 0, 13); }
    } break;
    case B_BREATH: {  // no eyes, no fins: a pale lung around one black hole, and everything it ever breathed on, looking out
        for (int i = 0; i < 9; i++) { float t = fmodf(time * 0.45f + i / 9.f, 1.f), an = i * 2.4f; put(S_ELL, M_SMOKE, -30 - t * 80, sinf(an) * 40 * (1 - t * 0.3f), 30 + t * 18, 24 + t * 14, rgb(0xB0A8D0, 0.65f * (1 - t)), 0).seed = i * 0.37f; }
        glow(20, 0, 130, rgb(0x9080D0, 0.45f)); float br = 1 + 0.045f * sinf(time * 1.7f); Push q(at(0, 0, 0, br));
        for (int i = -1; i <= 1; i += 2) ell(-14, i * 30.f, 54, 36, K(0xB8B0C8), K(0x4C4464), M_CLAY, 2.6f); ell(4, 0, 64, 54, K(0xDCD6E4), K(0x685C80), M_CLAY, 2.6f);
        for (int k = 0; k < 7; k++) { float an = 1.15f + k * 0.66f; for (int j = 0; j < 4; j++) { float d0 = 34.f + j * 7, a0 = an + sinf(j * 2.1f + k) * 0.10f, a1 = an + sinf((j + 1) * 2.1f + k) * 0.10f; line(8 + cosf(a0) * d0, sinf(a0) * d0 * 0.86f, 8 + cosf(a1) * (d0 + 7), sinf(a1) * (d0 + 7) * 0.86f, 3.2f - j * 0.6f, K(0x6C3C68)); } }  // veins
        for (int k = 0; k < 5; k++) { float an = 1.9f + k * 0.6f; Push s(at(4 + cosf(an) * 46, sinf(an) * 40, an + PI / 2 + PI)); skull(0, 0, 7.5f); }
        float o = 1 + 0.12f * sinf(time * 1.7f + 1); ell(28, 0, 27 * o, 30 * o, K(0x8C5070), K(0x4C2038), M_RUBBER, 2); ell(28, 0, 21 * o, 24 * o, INK, INK, 0, 1); for (int i = 0; i < 14; i++) { float an = i * TAU / 14; tri(28 + cosf(an) * 17 * o, sinf(an) * 20 * o, 3, i & 1 ? 6.f : 9.f, K(0xF0E8D8), K(0xA89C88), M_BONE, 1, an - PI / 2); }
    } break;
    case B_KNOT: {  // every string that ever held a balloon, pulled into one lump. A loop comes undone with each quarter it loses.
        auto rope = [&](int k, float t, float& x, float& y) { float a = k * PI / 6 + sinf(time * 0.5f + k) * 0.05f, ex = cosf(t) * (70 + (k & 1) * 5), ey = sinf(t) * (25.f + k % 3 * 7); x = ex * cosf(a) - ey * sinf(a); y = (ex * sinf(a) + ey * cosf(a)) * 0.9f; };
        glow(0, 0, 135, rgb(0x902818, 0.45f)); int loops = 2 + seg;
        // the skins of those it lost trail behind
        for (int i = 0; i < 10; i++) {
            float an = PI + (i - 4.5f) * 0.26f, x = cosf(an) * 58, y = sinf(an) * 52, turn = an; Col bc = dark(K(BCOL[i * 5 % 8]), 0.25f);
            for (int j = 0; j < 4; j++) { turn += (PI - turn) * 0.3f + sinf(time * 1.8f + i * 1.7f - j) * 0.16f; float st = 7.f + i % 3 * 2.5f, nx = x + cosf(turn) * st, ny = y + sinf(turn) * st; line(x, y, nx, ny, 1.8f, K(0x98805C), M_FUR, 0.8f); x = nx; y = ny; }
            Push s(at(x + cosf(turn) * 12, y + sinf(turn) * 12, turn - PI / 2)); put(S_BALLOON, M_CLAY, 0, 0, 6.f + i % 2, 13, bc, dark(bc, 0.5f), 1.4f); for (int j = -1; j <= 1; j += 2) line(j * 2.f, -8, j * 3.f, 5, 1.1f, dark(bc, 0.6f));  // empty, creased, hanging
        }
        ell(0, 0, 60, 54, K(0x4C3424), K(0x1C120C), M_FUR, 2.6f);
        // twisted cord: short slanted strands laid across the line of the rope, in three batches so the loops go over and under each other
        for (int j = 0; j < 54; j++) for (int k = 0; k < loops; k++) { float x0, y0, x1, y1, t = (j + k * 9) * TAU / 54; rope(k, t, x0, y0); rope(k, t + 0.05f, x1, y1); float an = atan2f(y1 - y0, x1 - x0) + 0.75f, w = 6.5f - k % 2; Col c0 = K(k % 3 == 0 ? 0xC09860 : k % 3 == 1 ? 0x94703C : 0x8C4030); line(x0 - cosf(an) * w, y0 - sinf(an) * w, x0 + cosf(an) * w, y0 + sinf(an) * w, 5.5f, c0, M_FUR, 1.1f); }
        // loose ends
        for (int i = 0; i < 6 - loops; i++) { float an = 0.7f + i * 1.9f, x = cosf(an) * 56, y = sinf(an) * 50; for (int j = 0; j < 14; j++) { float tw = an + sinf(time * 3 - j * 0.4f + i) * 0.7f, w = 5.5f - j * 0.25f; x += cosf(tw) * 4.2f; y += sinf(tw) * 4.2f; line(x - cosf(tw + 0.75f) * w, y - sinf(tw + 0.75f) * w, x + cosf(tw + 0.75f) * w, y + sinf(tw + 0.75f) * w, 4.6f, K(0xC09860), M_FUR, 1.1f); } }
        ell(6, 0, 19, 17, INK, INK, 0, 1.5f); static const float sk[3][3] = {{-38, -20, 10}, {-26, 30, 9}, {40, 24, 8}}; for (int i = 0; i < 3; i++) { Push s(at(sk[i][0], sk[i][1], -PI / 2 + (i - 1) * 0.35f)); skull(0, 0, sk[i][2]); }
    } break;
    case B_FOGHORN: { Col f = K(0x8C5420); for (int i = -1; i <= 1; i += 2) { fin(-44, i * 19.f, 10, 16, f, -PI / 2 + i * 0.7f); } float blow = 1 + tmax(0.f, sinf(time * 5)) * 0.08f; static const float hp[4][3] = {{26, 26, 0.9f}, {26, -26, -0.9f}, {-14, 34, 1.5f}, {-14, -34, -1.5f}};
        for (int i = 0; i < 4; i++) { if (i >= seg) continue; Push h(at(hp[i][0], hp[i][1], hp[i][2], blow)); box(0, 0, 11, 4, 2, K(0xF0B840), K(0xA87018), M_METAL, 1.6f); trap(15, 0, 11, 7, 0.4f, K(0xA87018), K(0xFFE080), M_METAL, 1.8f, -PI / 2 + PI); ell(22, 0, 2.6f, 9, K(0x3A2410), K(0x3A2410)); }
        ell(0, 0, 50, 31, K(0xE8B050), K(0x9C5C20), M_RUBBER, 2.4f); hoop(-22, 3, 50, 31, K(0x6C3C14, 0.8f)); hoop(0, 3, 50, 31, K(0x6C3C14, 0.8f)); for (int i = -1; i <= 1; i += 2) { ember(27, i * 12.f, 6.6f); line(18, i * 4.f, 33, i * 9.f, 4, K(0x4C2810)); } gold(46, 0, 5); } break;
    case B_PHANTOM: { for (int i = 0; i < 5; i++) { float y = -26.f + i * 13, l = 24 + 9 * sinf(time * 3 + i * 1.7f); trap(-44 - l * 0.6f, y, 7, l, 0.25f, K(0x7060B8, 0.75f), K(0xB0A0F0, 0.9f), M_FUR, 1.6f, -PI / 2); }
        ell(0, 0, 62, 34, K(0xC0B0F8), K(0x6454AC), M_RUBBER, 2.4f); for (int i = 0; i < 3; i++) hoop(-34.f + i * 18, 1.8f, 62, 34, K(0x4C3C8C, 0.5f)); glow(34, 0, 40, K(0x90FFE8, 0.35f)); for (int i = -1; i <= 1; i += 2) { ell(36, i * 13.f, 10, 7.5f, K(0x281C50), K(0x281C50), 0, 1.6f, i * 0.4f); ell(38, i * 13.f, 4, 3.4f, K(0xA0FFF0), K(0x40E0D0)); glow(38, i * 13.f, 13, K(0x80FFE8, 0.8f)); } ell(54, 0, 4, 7, K(0x281C50), K(0x281C50)); } break;
    case B_GLUTTON: { float o = 0.55f + 0.2f * sinf(time * 3); Col f = K(0x642C58); for (int i = -1; i <= 1; i += 2) { fin(-50, i * 22.f, 12, 17, f, -PI / 2 + i * 0.8f); ell(0, i * 54.f, 14, 9, K(0xC060A8), f, M_PLASTIC, 2, i * 0.4f); } ell(0, 0, 57, 54, K(0xCC68B0), K(0x742C68), M_RUBBER, 2.6f); for (int i = 0; i < 6; i++) ell(-36.f + (i % 3) * 14, -30.f + (i * 37 % 60), 4.f + i % 3, 4.f + i % 3, K(0x8C3C7C, 0.7f), K(0x8C3C7C, 0.7f));
        pie(8, 0, 52, o + 0.06f, 0, INK, INK); pie(10, 0, 50, o, 0, K(0x30101C), K(0x601C30)); ell(34, 0, 12, 10, K(0xF06070), K(0xC03848), M_RUBBER, 1); for (int i = -1; i <= 1; i += 2) { for (int k = 0; k < 3; k++) { float d = 22.f + k * 12; tri(8 + cosf(o) * d + 1, i * (sinf(o) * d - 4), 4, 6, K(0xFFFFFF), K(0xE8E0D0), 0, 1.2f, i > 0 ? o * 0.4f : PI - o * 0.4f); } ember(5, i * 32.f, 8.4f, 0xBC4042); } } break;
    }
    if (!isBoss(type)) for (int k = 0; k < 3; k++) if (hpf < 0.75f - k * 0.25f) { float x = (k == 0 ? -0.30f : k == 1 ? 0.18f : -0.02f) * r, y = (k == 0 ? -0.22f : k == 1 ? 0.24f : 0.02f) * r; star(x, y, r * 0.17f, 7, 3, K(0x1C1410, 0.75f), K(0x1C1410, 0.75f), 0, 0, k * 1.3f); star(x, y, r * 0.09f, 6, 3, K(0xFF8030), K(0xFF8030), 0, 0, k); }  // burn holes as it is worn down
    if ((mods & MOD_ARMOR)) { float w = type == B_TURTLE ? 50.f : type == B_JELLY ? 33.f : type == B_WHALE ? 65.f : type == B_MINNOW ? 43.f : type == B_LEVIATHAN ? 84.f : type == B_LANTERN ? 50.f : 32.f, h = type == B_LANTERN ? 44.f : type == B_TURTLE ? 42.f : type == B_JELLY ? 34.f : type == B_WHALE ? 39.f : type == B_MINNOW ? 24.f : type == B_LEVIATHAN ? 50.f : 16.f; for (int i = -1; i <= 1; i += 2) { float x = i * w * 0.42f - 4, y = hullY(fabsf(x) + 5, w, h); box(x, 0, 6, y, 2, K(0x8C98AC), K(0x586478), M_METAL, 1.6f); for (int k = -2; k <= 2; k++) ell(x, k * y * 0.38f, 1.6f, 1.6f, K(0xF4F8FF), K(0xF4F8FF)); } }
}

// ---------------------------------------------------------------- the camp: what the balloons are after. Posts and bananas go as you lose lives.
static void drawCamp(float x, float y, float f, float time, float hurtT) {
    Push p(at(x + (hurtT > 0 ? sinf(time * 60) * 3 : 0), y)); shadow(3, 8, 48, 46); ell(0, 0, 43, 42, K(0xD8B070), K(0xB08848), M_DIRT, 2); int n = (int)ceilf(f * 18 - 0.001f);
    for (int i = 0; i < 18; i++) { float an = -PI / 2 + (i + 0.5f) * TAU / 18; bool up = i < n; float cx = cosf(an) * 39, cy = sinf(an) * 38; if (up) { box(cx, cy - 4, 5, 7, 3, K(0xC88C48), K(0x80542A), M_WOOD, 1.4f); tri(cx, cy - 13, 5, 3, K(0xE8C080), K(0xC88C48), 0, 1.3f); } else ell(cx, cy, 4, 2.4f, K(0x80542A), K(0x5C3A1A), 0, 1); }
    if (n == 0) {  // flattened: the tent lies in a heap, a few posts stick out, the flag is down
        for (int i = 0; i < 5; i++) { float an = i * 1.3f + 0.4f; line(cosf(an) * 34, sinf(an) * 32, cosf(an + 0.35f) * 24, sinf(an + 0.35f) * 24, 6, K(0x9C6838), M_WOOD, 1.4f); } trap(-4, 8, 25, 7, 0.7f, K(0xE8643C), K(0x9C3018), M_FUR, OW, 0.12f); trap(4, 0, 18, 7, 0.45f, K(0xFFF0D0), K(0xC8B088), M_FUR, OW, -0.3f); line(-20, 20, 12, 27, 2.6f, K(0x9C6434), M_WOOD, 1.1f); tri(18, 24, 5, 9, K(0xE04030), K(0xB02820), 0, 1.3f, PI / 2 + 0.6f); for (int i = 0; i < 3; i++) { float t = fmodf(time * 0.4f + i * 0.33f, 1.f); ell(sinf(t * 4 + i * 2) * 8, -8 - t * 32, 6 + t * 7, 6 + t * 7, K(0x4C4844, 0.6f * (1 - t)), K(0x4C4844, 0.6f * (1 - t))); } return; }
    line(0, -20, 0, -38, 2.4f, K(0x9C6434), M_WOOD, 1.1f); tri(8, -33, 4.6f, 7.5f, K(0xE04030), K(0xB02820), 0, 1.3f, PI / 2 + sinf(time * 5) * 0.12f);
    trap(0, -5, 25, 16, 0.12f, K(0xB87850), K(0x744028),M_FUR, OW); for (int i = -1; i <= 1; i += 2) line(i * 1.5f, -20, i * 12.f, 10, 1.6f, K(0x4C2814), 0, 0); tri(0, 3.5f, 5.5f, 7.5f, INK, INK, 0, 1.2f); skull(0, -9, 6.5f);  // a hide tent with a skull over the door
    int bn = (int)ceilf(f * 9); for (int i = 0; i < bn; i++) { int row = i < 5 ? 0 : i < 8 ? 1 : 2; float bx = row == 0 ? -16.f + i * 8 : row == 1 ? -12.f + (i - 5) * 8 : -4; banana(bx + 4, 23 - row * 5, 5, PI * 0.5f + 0.35f * ((i & 1) ? 1 : -1)); }
}

// ---------------------------------------------------------------- maps
static bool g_thumb = false;  // drawing a small picture for the map picker: leave out road beyond its edge
static bool offPic(float x, float y) { return g_thumb && (x < 14 || y < 24 || x > 986 || y > 700); }
static void strip(int k, float w, Col a, Col b, int m, float s0 = -1, float s1 = 1e9f, float ow = 0) {
    const PathLine& p = G.path[k]; int st = 4, n = (int)p.x.size();
    for (int i = 0; i + 1 < n; i += st) { float s = i * PathLine::STEP; if (s < s0 || s > s1 || offPic(p.x[i], p.y[i])) continue; int j = tmin(i + st, n - 1); float dx = p.x[j] - p.x[i], dy = p.y[j] - p.y[i], L = sqrtf(len2(dx, dy)); box((p.x[i] + p.x[j]) / 2, (p.y[i] + p.y[j]) / 2, L / 2 + w, w, w, a, b, m, ow, atan2f(dy, dx)); }
}
static void across(int k, float gap, float s0, float s1, void (*f)(float)) {  // something small drawn along the road, turned with it
    for (float s = s0; s < tmin(s1, G.path[k].len - 30); s += gap) { float x, y, x2, y2; pathAt(k, s, x, y); if (offPic(x, y)) continue; pathAt(k, s + 6, x2, y2); Push p(at(x, y, atan2f(y2 - y, x2 - x))); f(s); }
}
static void road(Col rim, Col a, Col b, int m) { for (int pass = 0; pass < 3; pass++) for (int k = 0; k < G.nPath; k++) strip(k, pass == 0 ? 26.f : pass == 1 ? 24.5f : 21.f, pass == 0 ? dark(rim, 0.45f) : pass == 1 ? rim : a, pass == 0 ? dark(rim, 0.45f) : pass == 1 ? rim : b, pass == 2 ? m : pass == 1 ? M_DIRT : 0); }
static void scatter(int n, float keep, void (*f)(int, float, float)) {
    auto in = [](const std::vector<Blob>& v, float x, float y) { for (auto& b : v) if (inBlob(b, x, y, 12)) return true; return false; }; const MapDef& m = MD[G.map];
    for (int i = 0; i < n; i++) { float x = 24 + fmodf(i * 377.7f + 90, 952), y = 24 + fmodf(i * 211.3f + 50, 676); if (distToPath(x, y) > keep && !in(m.water, x, y) && !in(m.solid, x, y) && len2(x - m.baseX, y - m.baseY) > 60 * 60) f(i, x, y); }
}
static void tree(float x, float y, float r, int c = 0x4CA83C) {
    shadow(x + 5, y + 9, r * 1.08f, r * 1.02f, 0.35f); for (int pass = 0; pass < 2; pass++) for (int i = 0; i < 7; i++) { float a = i * TAU / 7 + x, q = r * 0.58f; Prim& p = ell(x + cosf(a) * q, y + sinf(a) * q, r * 0.46f + (pass ? 0 : OW), r * 0.46f + (pass ? 0 : OW), pass ? K(c) : INK, pass ? dark(K(c), 0.3f) : INK, pass ? M_LEAF : 0); p.seed = i * 0.2f; }
    ell(x, y, r * 0.72f, r * 0.72f, K(c), dark(K(c), 0.18f), M_LEAF); ell(x - r * 0.18f, y - r * 0.2f, r * 0.42f, r * 0.4f, light(K(c), 0.22f), K(c), M_LEAF);
}
static void palm(float x, float y, float r) {
    shadow(x + 7, y + 11, r, r * 0.9f, 0.3f); for (int i = 0; i < 9; i++) { float a = i * TAU / 9 + x * 0.1f; Push p(at(x, y, a)); ell(r * 0.55f, 0, r * 0.52f, r * 0.17f, K(i & 1 ? 0x58B838 : 0x449C2C), K(i & 1 ? 0x348820 : 0x2C7420), M_LEAF, 1.4f); line(r * 0.1f, 0, r * 0.95f, 0, 1.2f, K(0xA0E070, 0.7f)); }
    ell(x, y, r * 0.16f, r * 0.16f, K(0x8C5A2C), K(0x64401C), 0, 1.2f); for (int i = 0; i < 3; i++) nut(x + cosf(i * 2.1f) * r * 0.2f, y + sinf(i * 2.1f) * r * 0.2f, r * 0.13f);
}
static void pine(float x, float y, float r) { shadow(x + 5, y + 9, r, r * 0.95f, 0.3f); for (int i = 0; i < 4; i++) star(x - i * 0.8f, y - i * 2.2f, r * (1 - i * 0.24f), 11, 3.4f, K(i == 3 ? 0xFFFFFF : i == 2 ? 0x54A878 : i == 1 ? 0x3C9064 : 0x2C7850), K(i == 3 ? 0xD4E6F4 : i == 2 ? 0x347C54 : 0x1C5C3C), i == 3 ? M_SNOW : M_LEAF, i == 3 ? 1.2f : OW, i * 0.28f + x); for (int i = 0; i < 6; i++) { float a = i * TAU / 6 + x * 0.3f; ell(x + cosf(a) * r * 0.66f, y + sinf(a) * r * 0.62f - 1, r * 0.13f, r * 0.085f, K(0xFFFFFF), K(0xDCECF8), 0, 0, a + PI / 2); } }
static void cactus(float x, float y, float r) { shadow(x + 5, y + 8, r * 0.9f, r * 0.8f, 0.3f); Col c = K(0x5CA848), d = K(0x3C7C2C); for (int i = -1; i <= 1; i += 2) { line(x + i * r * 0.3f, y, x + i * r * 0.85f, y, r * 0.4f, d, M_PLASTIC, 1.5f); line(x + i * r * 0.85f, y, x + i * r * 0.85f, y - r * 0.6f, r * 0.4f, c, M_PLASTIC, 1.5f); } box(x, y - r * 0.1f, r * 0.34f, r * 0.95f, r * 0.33f, c, d, M_PLASTIC, OW); for (int i = 0; i < 5; i++) line(x - 2, y - r * 0.8f + i * r * 0.36f, x + 2, y - r * 0.8f + i * r * 0.36f, 1.3f, K(0xE8FFC8)); star(x, y - r * 1.02f, 5, 6, 3, K(0xFF70A0), K(0xE04070), 0, 1); }
static void rock(float x, float y, float w, float h, int c, float glowing = 0) { shadow(x + 6, y + 10, w * 1.05f, h * 1.05f, 0.35f); box(x, y + 4, w, h, tmin(w, h) * 0.55f, dark(K(c), 0.3f), dark(K(c), 0.45f), M_ROCK, OW); Prim& p = box(x, y - 3, w * 0.94f, h * 0.86f, tmin(w, h) * 0.5f, light(K(c), 0.14f), K(c), M_ROCK); p.ex = glowing; box(x - w * 0.1f, y - h * 0.22f, w * 0.6f, h * 0.44f, tmin(w, h) * 0.3f, light(K(c), 0.3f), light(K(c), 0.1f), M_ROCK); }
static void hut(const Blob& b, int straw, bool snow = false) {
    boxShadow(b.x + 5, b.y + 9, b.a, b.b, 4); box(b.x, b.y + b.b * 0.3f, b.a * 0.92f, b.b * 0.7f, 2, K(0xA87440), K(0x74481F), M_WOOD, OW); box(b.x, b.y + b.b * 0.75f, b.a * 0.2f, b.b * 0.27f, 1, K(0x2C1A0C), K(0x2C1A0C));
    trap(b.x, b.y - b.b * 0.15f, b.a * 1.06f, b.b * 0.72f, 0.6f, K(straw), dark(K(straw), snow ? 0.1f : 0.3f), snow ? M_SNOW : M_WOOD, OW); if (snow) { box(b.x, b.y + b.b * 0.5f, b.a * 1.0f, 4, 4, K(0xFFFFFF), K(0xE4F0FA), M_SNOW); return; } for (int i = -3; i <= 3; i++) line(b.x + i * b.a * 0.17f, b.y - b.b * 0.78f, b.x + i * b.a * 0.29f, b.y + b.b * 0.48f, 1.3f, dark(K(straw), 0.35f)); line(b.x - b.a * 0.6f, b.y - b.b * 0.86f, b.x + b.a * 0.6f, b.y - b.b * 0.86f, 3.4f, dark(K(straw), 0.25f), 0, 1);
}
static void logs(const Blob& b, bool snow = false) { boxShadow(b.x + 5, b.y + 8, b.a, b.b, 6); int n = 3; float h = b.b / n; for (int i = 0; i < n; i++) { float y = b.y - b.b + h * (2 * i + 1), o = (i & 1) * 5.f; box(b.x + o - 2, y, b.a - 4, h, h, K(0xA87440), K(0x6C4420), M_WOOD, OW); ell(b.x + o + b.a - 7, y, h * 0.6f, h, K(0xE8C080), K(0xC89858), 0, 1.4f); ring(b.x + o + b.a - 7, y, h * 0.4f, 1.2f, K(0x9C6C38)); if (snow) box(b.x + o - 6, y - h * 0.55f, b.a - 12, h * 0.4f, 4, K(0xFFFFFF), K(0xDCE8F4), M_SNOW); } }
static void lava(const Blob& b, float time) {
    float hh = b.kind ? b.b : b.a, r = tmin(b.a, hh); auto sh = [&](float g, Col c, Col d, int m) { box(b.x, b.y, b.a + g, hh + g, b.kind ? r * 0.6f + g : b.a + g, c, d, m); }; glow(b.x, b.y, b.a * 2, K(0xFF6018, 0.35f + 0.05f * sinf(time * 2 + b.x))); sh(OW, INK, INK, 0); sh(0, K(0x4C3430), K(0x2C1C1C), M_ROCK); sh(-7, K(0xD83808), K(0xFFD840), M_LAVA);
}
static void pool(const std::vector<Blob>& w, Col rim, float rw, Col a, Col b) {
    // every pass covers all the circles before the next one starts, so a pool made of three circles has one shoreline
    for (int pass = 0; pass < 5; pass++) for (auto& q : w) { float g = pass == 0 ? rw + OW : pass == 1 ? rw : pass == 2 ? 3.f : pass == 3 ? 0.f : -9.f; Col c0 = pass == 0 ? dark(rim, 0.45f) : pass == 1 ? rim : pass == 2 ? dark(rim, 0.65f) : pass == 3 ? dark(a, 0.60f) : a, c1 = pass == 0 ? dark(rim, 0.45f) : pass == 1 ? dark(rim, 0.12f) : pass == 2 ? dark(rim, 0.65f) : pass == 3 ? dark(b, 0.60f) : b; int m = pass >= 3 ? M_WATER : pass == 1 ? M_DIRT : M_FLAT; Prim& p = q.kind == 0 ? ell(q.x, q.y, q.a + g, q.a + g, c0, c1, m) : box(q.x, q.y, q.a + g, q.b + g, 40 + g, c0, c1, m); if (pass >= 3) p.ex = 1; if (pass == 4) p.soft = 8 * X.k; }
}
static void lily(float x, float y, float r, bool flower) { pie(x, y, r, 2.7f, x, K(0x68C850), K(0x409C34), 0, 1.2f); if (flower) { star(x, y, r * 0.6f, 7, 3, K(0xFFD0E4), K(0xFF90B8), 0, 0.9f); ell(x, y, r * 0.18f, r * 0.18f, K(0xFFE060), K(0xFFE060)); } }
// furniture of the second six maps
static void deadTree(float x, float y, float r, float rot) {  // bare branches from above
    shadow(x + 5, y + 9, r * 0.8f, r * 0.7f, 0.3f); for (int i = 0; i < 5; i++) {  // crooked limbs of different lengths: even ones look like a spider
        static const float an[5] = {0, 1.0f, 2.6f, 3.5f, 5.1f}, ln[5] = {1, 0.62f, 0.95f, 0.55f, 0.82f}; float a = rot + an[i], l = r * ln[i], mx = x + cosf(a) * l * 0.5f, my = y + sinf(a) * l * 0.5f, a2 = a + (i & 1 ? 0.5f : -0.4f), ex = mx + cosf(a2) * l * 0.55f, ey = my + sinf(a2) * l * 0.55f; line(x, y, mx, my, r * 0.27f, K(0x6C5848), M_WOOD, 1.6f); line(mx, my, ex, ey, r * 0.16f, K(0x786454), M_WOOD, 1.4f);
        for (int k = 0; k < 3; k++) { float t = 0.25f + k * 0.35f, sx = lerpf(mx, ex, t), sy = lerpf(my, ey, t), a3 = a2 + (k & 1 ? 0.95f : -0.95f), q = l * (0.34f - k * 0.06f); line(sx, sy, sx + cosf(a3) * q, sy + sinf(a3) * q, r * 0.07f, K(0x84705C), M_WOOD, 1.1f); } }
    ell(x, y, r * 0.22f, r * 0.20f, K(0x7C6654), K(0x443428), M_WOOD, 1); ell(x, y, r * 0.10f, r * 0.09f, INK, INK);  // hollow
}
static void crow(float x, float y, float s, float rot) { Push p(at(x, y, rot, s)); shadow(2, 4, 7, 5); tri(-8, 0, 3, 5, K(0x24222C), K(0x100E14), M_FUR, 1, -PI / 2 + PI); ell(0, 0, 7, 4, K(0x34323E), K(0x14121A), M_FUR, 1.2f); ell(6, 0, 3.2f, 3, K(0x34323E), K(0x18161E), M_FUR, 1); tri(10.5f, 0, 1.3f, 2.6f, K(0xA88C50), K(0x6C5428), 0, 0.8f, PI / 2); }
static void rat(float x, float y, float rot) { Push p(at(x, y, rot)); line(-6, 0, -15, 3, 1.2f, K(0xA07070), 0, 0.7f); ell(0, 0, 7, 4, K(0x6C6058), K(0x382E2A), M_FUR, 1.2f); ell(7, 0, 3.4f, 2.7f, K(0x7C6E64), K(0x44382F), M_FUR, 1); for (int i = -1; i <= 1; i += 2) ell(5.4f, i * 2.6f, 1.5f, 1.5f, K(0xA07870), K(0x704840), 0, 0.7f); }
static void gravestone(float x, float y, float s, int i) { shadow(x + 3, y + s * 0.7f, s, s * 0.6f); if (i & 4) { box(x, y - s * 0.2f, s * 0.2f, s * 1.1f, 1, K(0x9C988C), K(0x5C584E), M_ROCK, 1.4f); box(x, y - s * 0.5f, s * 0.7f, s * 0.2f, 1, K(0x9C988C), K(0x5C584E), M_ROCK, 1.4f); return; } box(x, y, s * 0.7f, s, s * 0.6f, K(0x9C988C), K(0x54504A), M_ROCK, 1.5f, (i % 5 - 2) * 0.07f); for (int k = 0; k < 2; k++) line(x - s * 0.35f, y - s * 0.3f + k * s * 0.4f, x + s * 0.35f, y - s * 0.3f + k * s * 0.4f, 1, K(0x34302C)); }
static void toadstool(float x, float y, float r, int c) { box(x, y + r * 0.6f, r * 0.24f, r * 0.7f, 1, K(0xD0C4A8), K(0x887C64), M_CLAY, 1); ell(x, y - r * 0.2f, r, r * 0.68f, K(c), dark(K(c), 0.45f), M_CLAY, 1.3f); for (int k = 0; k < 3; k++) ell(x + (k - 1) * r * 0.45f, y - r * (0.2f + (k & 1) * 0.22f), r * 0.14f, r * 0.11f, K(0xE8DCC0), K(0xC8BCA0)); }
static void gibbet(float x, float y, float time) {  // a post, an arm, and an iron cage whose tenant left long ago
    shadow(x + 8, y + 34, 38, 14); box(x - 26, y, 5, 42, 1, K(0x7C5838), K(0x44301C), M_WOOD, OW); box(x - 2, y - 38, 30, 4.5f, 1, K(0x8C6440), K(0x503820), M_WOOD, OW); line(x - 24, y - 18, x - 6, y - 36, 4, K(0x6C4C30), M_WOOD, 1.3f);
    Push p(at(x + 18, y - 34, sinf(time * 0.9f) * 0.09f)); line(0, 0, 0, 14, 2, K(0x90949C), M_METAL, 1); ell(0, 36, 13, 21, K(0x100C10, 0.8f), K(0x100C10, 0.8f)); skull(0, 40, 8); for (int i = -2; i <= 2; i++) line(i * 3.f, 16, i * 5.6f, 54, 1.8f, K(0x8C8078), M_METAL, 0.9f); for (int i = 0; i < 3; i++) box(0, 18 + i * 18.f, i == 0 ? 7.f : 13.f, 1.8f, 1, K(0x9C8C80), K(0x5C5048), M_METAL, 1);
}
static void house(const Blob& b, int roof, int i, float time) {  // from above: two slopes of slate, a chimney, and a mark on the sick ones
    boxShadow(b.x + 6, b.y + 10, b.a, b.b, 2, 0.5f); box(b.x, b.y + 4, b.a, b.b, 1, K(0x5C5048), K(0x342C2C), M_WOOD, OW); bool wide = b.a >= b.b; Push p(at(b.x, b.y - 2, wide ? 0 : -PI / 2)); float w = wide ? b.a : b.b, h = wide ? b.b : b.a; Col c = K(roof);
    for (int sd = -1; sd <= 1; sd += 2) {  // rows of slates from the eaves up, each lying over the one below
        Col q = sd < 0 ? light(c, 0.18f) : dark(c, 0.28f); int rows = tmax(3, (int)(h / 9)), n = tmax(4, (int)(w / 7)); float rh = h / rows, tw = w / n;
        for (int r = rows - 1; r >= 0; r--) { box(0, sd * (r + 0.5f) * rh, w, rh * 0.5f + 1, 0, dark(q, 0.55f), dark(q, 0.55f)); for (int k = 0; k < n; k++) { Col e = dark(q, 0.05f * ((k * 7 + r * 5 + i) % 6)); box(-w + (2 * k + 1) * tw, sd * ((r + 0.5f) * rh + (k + r) % 2 * 0.8f), tw - 0.7f, rh * 0.5f + 0.4f, 2, e, dark(e, 0.15f), M_PLASTIC, 0.8f); } } }
    box(0, 0, w + 1, 2.6f, 1, light(c, 0.24f), dark(c, 0.2f), M_WOOD, 1.2f); float cx = w * (i & 1 ? 0.55f : -0.55f); box(cx, -h * 0.35f, 7, 6, 1, K(0x8C5C4C), K(0x503430), M_ROCK, 1.4f); box(cx, -h * 0.35f, 3.6f, 3, 1, INK, INK);
    if (i % 3 == 0) for (int k = -1; k <= 1; k += 2) { Push m(at(-cx * 0.5f, h * 0.45f, k * 0.75f)); box(0, 0, tmin(h * 0.34f, 12.f), 2, 1, rgb(0x9C1818), rgb(0x701010)); }
    else if (!g_thumb) for (int k = 0; k < 3; k++) { float t = fmodf(time * 0.3f + k * 0.33f + i * 0.21f, 1.f); put(S_ELL, M_SMOKE, cx + t * 14, -h * 0.35f - t * 22, 6 + t * 9, 6 + t * 9, rgb(0x5C5460, 0.6f * (1 - t)), 0).seed = k * 0.3f + i; }
}
static void scarecrow(float x, float y, float time) {
    shadow(x + 6, y + 14, 34, 18); float w = sinf(time * 1.3f) * 0.05f; Push p(at(x, y, w)); box(0, 6, 3.4f, 34, 1, K(0x7C5838), K(0x44301C), M_WOOD, OW); box(0, -8, 36, 3.4f, 1, K(0x7C5838), K(0x44301C), M_WOOD, OW); for (int i = -1; i <= 1; i += 2) for (int k = -1; k <= 1; k++) line(i * 32.f, -8, i * 43.f, -8 + k * 6.f, 1.8f, K(0xC8A860), M_FUR, 0.8f);
    trap(0, 8, 19, 20, 0.7f, K(0x5C4438), K(0x2C2024), M_FUR, OW); for (int i = -1; i <= 1; i += 2) box(i * 20.f, -8, 11, 6, 2, K(0x5C4438), K(0x34262A), M_FUR, 1.4f); ell(0, -22, 12, 12, K(0xC0A070), K(0x7C6040), M_FUR, OW); for (int i = -1; i <= 1; i += 2) ell(i * 4.4f, -22, 2.8f, 3.2f, INK, INK); for (int i = -2; i <= 2; i++) line(i * 2.4f, -16.4f, i * 2.4f, -13.6f, 1, INK); line(-5.5f, -15, 5.5f, -15, 1.1f, INK);
    ell(0, -30, 17, 5, K(0x4C3A2C), K(0x241A16), M_FUR, 1.5f); tri(1, -38, 9, 11, K(0x54402F), K(0x2C2019), M_FUR, 1.4f, 0.12f); crow(26, -15, 1.1f, 0.4f);
}
static void drawMapGround(float time) {
    const MapDef& m = MD[G.map]; auto full = [&](int mat, int a, int b, float ex = 0) { box(500, 360, 500, 360, 0, K(a), K(b), mat).ex = ex; }; auto& s = m.solid;
    switch (G.map) {
    case 0: full(M_GRASS, 0x4C6C34, 0x647C40); scatter(46, 36, [](int i, float x, float y) { if (i % 3 == 0) for (int k = 0; k < 3; k++) tri(x - 4 + k * 4.f, y, 2, 7.f - (k != 1) * 1.5f, K(0x6C8440), K(0x34481C), 0, 0, (k - 1) * 0.4f); else if (i % 11 == 1) { shadow(x + 2, y + 4, 9, 6); skull(x, y, 7); } else if (i % 7 == 2) bones(x, y, 7, i * 1.3f); else if (i % 3 == 1) for (int k = 0; k < 2; k++) { box(x + k * 6, y + 3 - k * 2, 1.3f, 3, 1, K(0xD8C8A8), K(0x9C8C70), M_CLAY, 0.8f); ell(x + k * 6, y - 1 - k * 2, 4.2f - k, 2.8f, K(0xB03C34), K(0x6C2020), M_CLAY, 1); } else rock(x, y, 5.f + i % 4, 4, 0x807870); });
        road(K(0x5C4630), K(0x9C7C54), K(0xB49468), M_DIRT); pool(m.water, K(0x8C7C5C), 7, K(0x20485C), K(0x387080)); lily(196, 214, 10, true); lily(228, 246, 7, false); lily(556, 390, 9, true); lily(580, 360, 6, false);
        for (int i = 0; i < 4 && !g_thumb; i++) { static const float c[4][3] = {{0, 0, 0.8f}, {1000, 0, 2.4f}, {0, 720, -0.8f}, {1000, 720, -2.4f}}; for (int k = -2; k <= 2; k++) { Push f(at(c[i][0], c[i][1], c[i][2] + k * 0.36f)); ell(38, 0, 44, 11, K(0x4CA438), K(0x2C7C24), M_LEAF, 1.4f); line(4, 0, 76, 0, 1.4f, K(0x90D868, 0.7f)); } }  // flat ferns in the corners
        hut(s[0], 0x5C6C7C); { Blob h = s[1]; h.x -= 6; h.a -= 6; hut(h, 0x7C4838); } logs(s[2]); tree(930, 610, 32); tree(60, 480, 25, 0x3C9438); break;
    case 1: full(M_SAND, 0x8C5434, 0xA46C44); for (int i = 0; i < 9; i++) { float x = 70 + fmodf(i * 331.3f, 860), y = 60 + fmodf(i * 187.7f, 600); Prim& p = ell(x, y, 70, 26, K(0x5C3020, 0.45f), K(0x5C3020, 0.45f)); p.soft = 14; }
        scatter(30, 36, [](int i, float x, float y) { if (i % 10 == 4) { shadow(x + 2, y + 5, 13, 8); skull(x, y, 10); for (int k = -1; k <= 1; k += 2) { line(x + k * 8.f, y - 5, x + k * 15.f, y - 8, 3.4f, K(0xD8C8A8), M_BONE, 1); line(x + k * 15.f, y - 8, x + k * 17.f, y - 14, 2.4f, K(0xD8C8A8), M_BONE, 1); } } else if (i % 8 == 2) bones(x, y, 8, i * 0.7f); else if (i & 1) rock(x, y, 5.f + i % 3, 4, 0xB8683C); else for (int k = -1; k <= 1; k++) line(x, y, x + k * 4.f, y - 6 + abs(k) * 2.f, 1.4f, K(0x9C8C40)); });
        pool(m.water, K(0x5C6838), 8, K(0x1C4C58), K(0x3C7880)); road(K(0x54301C), K(0xC09068), K(0xD0A880), M_DIRT); for (int sd = -1; sd <= 1; sd += 2) for (int i = 0; i + 4 < (int)G.path[0].x.size(); i += 4) { auto& P = G.path[0]; float x = P.x[i], y = P.y[i], x2 = P.x[i + 4], y2 = P.y[i + 4], a = atan2f(y2 - y, x2 - x); if (offPic(x, y)) continue; line(x - sinf(a) * 9 * sd, y + cosf(a) * 9 * sd, x2 - sinf(a) * 9 * sd, y2 + cosf(a) * 9 * sd, 3, K(0xB87C4C, 0.7f)); }
        rock(s[0].x, s[0].y, s[0].a, s[0].b, 0xC86838); rock(s[1].x, s[1].y, s[1].a, s[1].b, 0xB85830); cactus(950, 640, 26); cactus(360, 680, 18); cactus(60, 480, 22); palm(712, 300, 26); break;
    case 2: full(M_SAND, 0x8C7C60, 0xA49474); { static const float gr[5][3] = {{40, 560, 130}, {960, 700, 170}, {960, 20, 130}, {40, 60, 130}, {330, 720, 110}}; for (auto& g : gr) { if (g_thumb) break; ell(g[0], g[1], g[2], g[2] * 0.7f, K(0x4C6838), K(0x647C44), M_GRASS); } }
        scatter(34, 36, [](int i, float x, float y) { if (i % 3 == 0) { star(x, y, 6, 5, 3, K(0xF08050), K(0xD85C34), 0, 1.1f, (float)i); } else if (i % 3 == 1) { ell(x, y, 4.4f, 3.6f, K(0xFFF4EC), K(0xF0C8B8), 0, 1); for (int k = -1; k <= 1; k++) line(x, y + 2, x + k * 2.f, y - 2.4f, 0.8f, K(0xD09080)); } else ell(x, y, 3, 2.2f, K(0xC8AC74), K(0xA88C58)); });
        pool(m.water, K(0x6C5C44), 11, K(0x14485C), K(0x2C7480)); road(K(0x3C3024), K(0x54442F), K(0x54442F), 0); across(0, 13, 2, 1e9f, [](float d) { Prim& p = box(0, 0, 5.6f, 20.5f, 1.2f, K(0xE8D4B0), K(0xC4AC84), M_WOOD, 0.9f); p.seed = fmodf(d, 7); });  // bleached planks: brown ones hid the clay balloons
 palm(60, 70, 56); palm(940, 610, 60); palm(945, 60, 38);
        { auto& q = s[2]; boxShadow(q.x + 4, q.y + 7, q.a, q.b, 10); for (int i = 0; i < 2; i++) { Push p(at(q.x, q.y - 16 + i * 32.f, i ? 0.06f : -0.06f)); ell(0, 0, 58, 14, K(i ? 0x38A8D0 : 0xE85C40), K(i ? 0x1C709C : 0xA83420), M_PLASTIC, OW); ell(0, 0, 46, 8, K(0x6C4420), K(0x9C6C38), M_WOOD, 1.2f); for (int k = -1; k <= 1; k += 2) box(k * 18.f, 0, 4, 9, 1, K(0xE0B070), K(0xB88448), M_WOOD, 1); } } break;
    case 3: full(M_SNOW, 0x8C98AC, 0xB4C0CC); scatter(30, 36, [](int i, float x, float y) { if (i & 1) { ell(x, y, 9, 4, K(0xC0D4E8), K(0xE8F2FC), M_SNOW); } else { rock(x, y, 5.f + i % 3, 4, 0x8C9CB0); ell(x - 1, y - 3, 4, 2, K(0xFFFFFF), K(0xFFFFFF)); } });
        pool(m.water, K(0x6C7C90), 9, K(0x182C44), K(0x305470)); for (int i = 0; i < 6; i++) { float x = 110 + i * 56.f + sinf(time * 0.3f + i) * 5, y = 450 + fmodf(i * 67.f, 110) + cosf(time * 0.25f + i) * 4; Prim& p = star(x, y, 23.f - i % 3 * 5, 6 + i % 2, 2.25f, K(0xFFFFFF), K(0xC4E0F4), M_SNOW, 2, (float)i); (void)p; }
        road(K(0x2C3444), K(0x606C7C), K(0x788494), M_DIRT); pine(430, 90, 56); pine(630, 80, 43); pine(60, 200, 37); { Blob b = {1, s[2].x, s[2].y, s[2].a, s[2].b}; hut(b, 0xF4FAFF, true); box(b.x + 16, b.y - 44, 6, 8, 1, K(0x9C5C48), K(0x6C3C30), M_PLASTIC, 1.4f); for (int i = 0; i < 3; i++) { float t = fmodf(time * 0.35f + i * 0.33f, 1.f); ell(b.x + 16 + t * 10, b.y - 54 - t * 34, 5 + t * 7, 5 + t * 7, K(0xB8C4D4, 0.7f * (1 - t)), K(0xB8C4D4, 0.7f * (1 - t))); } } logs(s[3], true); break;
    case 4: full(M_GRASS, 0x34543C, 0x4C6C44); pool(m.water, K(0x5C6450), 8, K(0x103C40), K(0x246460)); road(K(0x343830), K(0x948C78), K(0xB4AC94), M_FLAGS);
        for (auto& l : m.land) if (l.kind) { boxShadow(l.x + 4, l.y + 9, l.a, l.b, 6, 0.45f); box(l.x, l.y + 6, l.a, l.b, 5, K(0x6C7058), K(0x4C503C), M_PLASTIC, OW); box(l.x, l.y, l.a, l.b, 5, K(0xB4B498), K(0x9C9C80), M_FLAGS, 1.2f); for (int i = -1; i <= 1; i += 2) for (int k = -1; k <= 1; k += 2) ell(l.x + i * (l.a - 6), l.y + k * (l.b - 5), 9, 6, K(0x5CB048), K(0x3C8430), M_LEAF, 1.1f); } else { shadow(l.x + 4, l.y + 9, l.a, l.a, 0.45f); ell(l.x, l.y + 5, l.a, l.a, K(0x6C7058), K(0x4C503C), 0, OW); ell(l.x, l.y, l.a, l.a, K(0xB4B498), K(0x9C9C80), M_FLAGS, 1.2f); ring(l.x, l.y, l.a - 7, 2.2f, K(0x74785C)); }
        lily(300, 175, 13, true); lily(640, 178, 11, false); lily(835, 430, 13, true); lily(300, 562, 12, false); lily(160, 420, 11, true); lily(680, 562, 10, true); { ell(940, 677, 31, 31, K(0x8C9078), K(0x5C6050), M_ROCK, OW); for (int i = -1; i <= 1; i += 2) { box(940 + i * 11.f, 670, 7, 4, 1, K(0x2C3024), K(0x2C3024)); ell(940 + i * 11.f, 670, 2.6f, 2.6f, K(0x70FFD0), K(0x30C898)); } tri(940, 680, 5, 6, K(0xB4B498), K(0x8C9078), 0, 1); box(940, 693, 13, 4, 1, K(0x2C3024), K(0x2C3024)); for (int i = -2; i <= 2; i++) box(940 + i * 5.f, 693, 1.8f, 3, 0.5f, K(0xD8D8BC), K(0xD8D8BC)); } break;
    case 5: full(M_ROCK, 0x3A2E30, 0x2C2224); if (!g_thumb) glow(500, 360, 760, K(0xFF5010, 0.12f)); ell(500, 360, 492, 352, K(0x94746C), K(0x6C5450), M_ROCK, 3); ell(500, 364, 474, 336, K(0x3C2C2C), K(0x3C2C2C)); ell(500, 367, 470, 333, K(0x5C4C4C), K(0x483A3C), M_ROCK).ex = 1;  // inside the rim
        scatter(26, 36, [](int i, float x, float y) { rock(x, y, 5.f + i % 4, 4.f + i % 2, 0x5C4848); }); road(K(0x2C2222), K(0x94807C), K(0xAC9890), M_DIRT);
        for (int i : {0, 1, 4, 5}) lava(s[i], time); rock(s[2].x, s[2].y, s[2].a, s[2].b, 0x6C5450); rock(s[3].x, s[3].y, s[3].a, s[3].b, 0x6C5450); for (int i = 6; i < 8; i++) { rock(s[i].x, s[i].y, 26, 25, 0x7C605C); tri(s[i].x, s[i].y - 14, 13, 20, K(0x9C7C74), K(0x5C4444), M_ROCK, OW); }
        for (int i = 0; i < 16; i++) { float t = fmodf(time * 0.13f + i * 0.137f, 1.f), x = 40 + fmodf(i * 331.3f, 920) + sinf(t * 9 + i) * 12, y = 700 - t * 690; if (!offPic(x, y)) glow(x, y, 5, K(0xFF9030, 0.9f * sinf(t * PI))); } break;
    case 6: full(M_GRASS, 0x58543C, 0x746C48); for (int i = 0; i < 5; i++) { float y = 130 + i * 140.f; Prim& p = ell(500, y, 620, 26, K(0x241C18, 0.40f), K(0x241C18, 0.40f)); p.soft = 18; }  // the hill rises in steps
        scatter(44, 36, [](int i, float x, float y) { if (i % 4 == 0) gravestone(x, y, 8.f + i % 3, i); else if (i % 9 == 1) crow(x, y, 1, i * 1.7f); else if (i % 7 == 3) bones(x, y, 7, i * 1.1f); else for (int k = 0; k < 3; k++) tri(x - 4 + k * 4.f, y, 1.8f, 7.f - (k != 1) * 1.5f, K(0x8C7C48), K(0x3C341C), 0, 0, (k - 1) * 0.4f); });
        pool(m.water, K(0x6C5C44), 8, K(0x1C343C), K(0x345C64)); road(K(0x4C3C2C), K(0x988468), K(0xB09C7C), M_DIRT);
        gibbet(s[0].x, s[0].y, time); deadTree(600, 384, 40, 0.4f); deadTree(60, 220, 46, 1.9f); hut(s[3], 0x8C6C64); { rock(330, 557, 19, 17, 0x6C6458); skull(330, 552, 9); } crow(604, 372, 1.2f, 0.8f); crow(46, 208, 1.2f, 2.4f); break;
    case 7: full(M_GRASS, 0x28402C, 0x485C3C); for (int i = 0; i < 8; i++) { float x = 60 + fmodf(i * 331.3f, 880), y = 60 + fmodf(i * 187.7f, 600); Prim& p = ell(x, y, 90, 46, K(0x101C18, 0.5f), K(0x101C18, 0.5f)); p.soft = 18; }
        scatter(52, 34, [](int i, float x, float y) { if (i % 4 == 0) toadstool(x, y, 6.f + i % 3, i & 4 ? 0x9C4438 : 0xA89858); else if (i % 4 == 1) for (int k = 0; k < 4; k++) { line(x + k * 4.f - 6, y + 4, x + k * 5.f - 7, y - 9.f - k % 2 * 4, 1.5f, K(0x6C7C48)); if (k & 1) ell(x + k * 5.f - 7, y - 12.f, 1.7f, 4, K(0x6C4428), K(0x3C2414), M_FUR, 0.8f); } else if (i % 11 == 2) skull(x, y, 7); else ell(x, y, 8, 5, K(0x4C6C3C), K(0x2C4428), M_LEAF); });
        pool(m.water, K(0x4C4C34), 9, K(0x14302C), K(0x2C5444)); road(K(0x2C2820), K(0x807860), K(0x989074), M_DIRT);
        for (int i = 0; i < 6; i++) { auto& w = m.water[i]; lily(w.x - w.a * 0.62f, w.y + w.a * 0.35f, 10, i % 2 == 0); lily(w.x + w.a * 0.40f, w.y - w.a * 0.62f, 7, false); for (int k = 0; k < 2; k++) { float t = fmodf(time * 0.4f + i * 0.37f + k * 0.5f, 1.f); ring(w.x + w.a * 0.1f + k * 22, w.y + w.a * 0.4f, 1 + t * 6, 1.2f, K(0x90B088, 0.7f * (1 - t))); } }
        deadTree(250, 685, 40, 0.2f); deadTree(945, 60, 48, 2.2f); deadTree(945, 685, 40, 1.1f); { shadow(615, 293, 21, 18); ell(610, 285, 20, 18, K(0x6C5038), K(0x3C2A1C), M_WOOD, OW); ell(610, 282, 14, 12, K(0xA88C60), K(0x7C6040), M_CLAY, 1.2f); ring(610, 282, 8, 1.4f, K(0x5C4028)); toadstool(626, 296, 7, 0x9C4438); } break;
    case 8: full(M_DIRT, 0x38302E, 0x4C423C); scatter(30, 32, [](int i, float x, float y) { if (i % 4 == 0) { shadow(x + 3, y + 5, 9, 7); ell(x, y, 8, 8, K(0x8C5C34), K(0x5C3A20), M_WOOD, 1.4f); ring(x, y, 8, 1.6f, K(0x6C6C74)); ell(x, y, 5, 5, INK, INK); } else if (i % 4 == 1) rat(x, y, i * 1.9f); else if (i % 4 == 2) { box(x, y, 8, 6, 1, K(0x9C7440), K(0x64481F), M_WOOD, 1.4f, i * 0.3f); } else ell(x, y, 11, 7, K(0x1C1A24, 0.6f), K(0x2C2C3C, 0.6f)); });
        road(K(0x1C1A20), K(0x8C8480), K(0xA89C94), M_FLAGS); { static const int rc[] = {0x6C3430, 0x44505C, 0x5C4430, 0x4C3C50, 0x6C3430, 0x44505C, 0x5C4430, 0x4C3C50, 0x44505C, 0x6C3430}; for (int i = 0; i < 10; i++) house(s[i], rc[i], i, time); }
        for (int i = 0; i < 4; i++) { static const float lp[4][2] = {{310, 330}, {570, 180}, {680, 540}, {440, 480}}; float x = lp[i][0], y = lp[i][1]; glow(x, y, 62 + sinf(time * 9 + i * 2) * 3, rgb(0xE09038, 0.40f)); } break;
    case 9: full(M_GRASS, 0x74643C, 0x90804C); scatter(70, 34, [](int i, float x, float y) { if (i % 9 == 4) crow(x, y, 1, i * 0.9f); else if (i % 13 == 6) bones(x, y, 7, i * 1.f); else for (int k = 0; k < 4; k++) { float o = (k - 1.5f) * 5; line(x + o, y + 6, x + o * 1.4f, y - 8, 1.4f, K(0xA88C4C)); ell(x + o * 1.45f, y - 10, 1.8f, 4, K(0xD0B064), K(0x8C6C30), M_FUR, 0.6f, o * 0.05f); } });  // wheat nobody will cut
        pool(m.water, K(0x6C5C3C), 9, K(0x20404C), K(0x38646C)); road(K(0x4C3824), K(0x9C8060), K(0xB49874), M_DIRT);
        for (int i = 1; i < 5; i++) { float r = s[i].a; shadow(s[i].x + 5, s[i].y + 8, r * 1.05f, r); ell(s[i].x, s[i].y, r, r * 0.94f, K(0xC09C54), K(0x7C5C28), M_FUR, OW); ell(s[i].x - r * 0.08f, s[i].y - r * 0.12f, r * 0.66f, r * 0.6f, K(0xD0B068), K(0x9C7C3C), M_FUR, 1.2f); line(s[i].x, s[i].y - r * 0.2f, s[i].x + r * 0.7f, s[i].y - r * 0.95f, 3, K(0x7C5430), M_WOOD, 1.2f); }
        scarecrow(545, 360, time); break;
    case 10: full(M_ROCK, 0x342E2C, 0x443C38); for (int i = 0; i < 5; i++) { static const float lp[5][2] = {{110, 560}, {330, 150}, {520, 100}, {860, 440}, {760, 200}}; glow(lp[i][0], lp[i][1], 170 + sinf(time * 8 + i * 2) * 5, rgb(0xC07830, 0.30f)); }
        scatter(40, 36, [](int i, float x, float y) { if (i % 5 == 0) { rock(x, y, 8, 6, 0x4C443C); for (int k = 0; k < 3; k++) gold(x - 3 + k * 3.f, y - 3 + (k & 1) * 3.f, 1.7f); } else if (i % 9 == 2) skull(x, y, 7); else if (i % 7 == 3) { line(x - 7, y + 6, x + 7, y - 6, 2.4f, K(0x8C6038), M_WOOD, 1); ring(x + 7, y - 6, 8, 2.6f, K(0x8C96A8), 1, 2.4f, 1, M_METAL); } else rock(x, y, 5.f + i % 5, 4.f + i % 3, 0x5C5048); });
        pool(m.water, K(0x3C3834), 9, K(0x0C2430), K(0x1C4C5C)); road(K(0x1C1816), K(0x7C6C5C), K(0x948270), M_DIRT); across(0, 19, 2, 1e9f, [](float) { box(0, 0, 3.6f, 17, 1, K(0x94704C), K(0x5C4028), M_WOOD, 1); });
        for (int sd = -1; sd <= 1; sd += 2) for (int i = 0; i + 4 < (int)G.path[0].x.size(); i += 4) { auto& P = G.path[0]; float x = P.x[i], y = P.y[i], x2 = P.x[i + 4], y2 = P.y[i + 4], a = atan2f(y2 - y, x2 - x); if (offPic(x, y)) continue; line(x - sinf(a) * 10 * sd, y + cosf(a) * 10 * sd, x2 - sinf(a) * 10 * sd, y2 + cosf(a) * 10 * sd, 2.6f, K(0xA8A8B0), M_METAL); }
        for (int i : {0, 2, 3, 4, 5}) { rock(s[i].x, s[i].y, s[i].a, s[i].a * 0.92f, 0x544A44); for (int k = 0; k < 3; k++) tri(s[i].x + (k - 1) * s[i].a * 0.45f, s[i].y - s[i].a * (k == 1 ? 0.55f : 0.2f), s[i].a * 0.26f, s[i].a * (k == 1 ? 0.75f : 0.5f), K(0x8C7C70), K(0x443A36), M_ROCK, OW); }
        { auto& q = s[1]; boxShadow(q.x + 5, q.y + 8, q.a, q.b, 4); box(q.x, q.y + 4, q.a - 4, q.b - 8, 4, K(0x787C88), K(0x484C58), M_METAL, OW); box(q.x, q.y - 4, q.a - 12, q.b - 16, 3, INK, INK, 0, 1); for (int i = 0; i < 9; i++) rock(q.x - 36 + i * 9.f, q.y - 6 - (i % 3) * 4.f, 8, 6, i % 3 == 1 ? 0xB08838 : 0x5C5048); for (int i = -1; i <= 1; i += 2) gear(q.x + i * 34.f, q.y + 24, 9, 0.3f, K(0x6C6C74)); }  // a cart nobody came back for
        break;
    case 11: full(M_ROCK, 0x602830, 0x7C3C40); for (int i = 0; i < 7; i++) { float y = 40 + i * 108.f + sinf(time * 0.8f - i * 0.7f) * 5; for (int sd = -1; sd <= 1; sd += 2) { Prim& p = ell(500 + sd * 330.f, y, 260, 20, K(0x2C0C14, 0.5f), K(0x2C0C14, 0.5f), 0, 0, sd * -0.22f); p.soft = 14; } }  // folds that keep swallowing
        scatter(34, 36, [](int i, float x, float y) { if (i % 8 == 0) skull(x, y, 8); else if (i % 8 == 4) bones(x, y, 8, i * 1.3f); else if (i % 3 == 1) for (int k = 0; k < 3; k++) ell(x + k * 6.f - 6, y + (k & 1) * 5.f, 4.6f - k * 0.7f, 4.2f - k * 0.7f, K(0xC07468), K(0x702C34), M_CLAY, 1); else { Prim& p = line(x - 16, y - 4, x + 14, y + 6 - i % 3 * 5, 2.4f, K(0x9C3848)); p.soft = 1; } });
        pool(m.water, K(0x8C4448), 10, K(0x4C5418), K(0x909430)); for (int i = 0; i < 12; i++) { auto& w = m.water[i & 1]; float t = fmodf(time * 0.5f + i * 0.17f, 1.f), a = i * 2.4f, r = w.a * (0.2f + 0.6f * (i % 5) / 5); ell(w.x + cosf(a) * r, w.y + sinf(a) * r, 1 + t * 5, 1 + t * 5, K(0xD0D068, 0.8f * (1 - t)), K(0x808428, 0.8f * (1 - t)), 0, 0.8f); }
        road(K(0x34101A), K(0xB47C74), K(0xC89488), M_DIRT); for (int i = 3; i < 9; i++) { auto& q = s[i]; float sd = q.x < 500 ? 1.f : -1.f; for (int k = 0; k < 4; k++) line(q.x - sd * 52 + sd * k * 27.f, q.y - k * k * 1.5f, q.x - sd * 52 + sd * (k + 1) * 27.f, q.y - (k + 1) * (k + 1) * 1.5f, 24.f - k * 5, K(0xD8C8A8), M_BONE, OW); }
        if (!g_thumb) for (int i = 0; i < 12; i++) { if (i == 5 || i == 6) continue; float x = 45 + i * 83.f; tri(x, 12, 26, 26.f + (i & 1) * 9, K(0xE4D8B8), K(0x9C8858), M_BONE, OW, PI); }  // it has not closed yet
        for (int i = 0; i < 3; i++) { float x = s[i].x, y = s[i].y, r = s[i].a * (1 + 0.03f * sinf(time * 2 + i)); shadow(x + 5, y + 8, r, r); ell(x, y, r, r * 0.95f, K(0xC06C64), K(0x682430), M_RUBBER, OW); for (int k = 0; k < 5; k++) { float a = k * TAU / 5 + i; ell(x + cosf(a) * r * 0.55f, y + sinf(a) * r * 0.5f, r * 0.24f, r * 0.22f, K(0xD88C78), K(0x8C3840), M_RUBBER, 1); } ell(x, y, r * 0.26f, r * 0.24f, INK, INK, 0, 1); } break;
    }
}
static void drawMapOver() {  // the tunnel hides what runs through it
    const MapDef& m = MD[G.map]; const bool mine = G.map == 10; for (int tn = 0; tn < 2; tn++) { if ((tn ? m.tun3 : m.tun1) <= 0) continue; float L = G.path[0].len, a = (tn ? m.tun2 : m.tun0) * L, b = (tn ? m.tun3 : m.tun1) * L;
    for (int pass = 0; pass < 4; pass++) { Col c = pass == 0 ? INK : pass == 1 ? K(mine ? 0x2C2620 : 0x8C4420) : pass == 2 ? K(mine ? 0x4C443C : 0xB85C30) : K(mine ? 0x6C6054 : 0xD87C48); float w = pass == 0 ? 37.f : pass == 1 ? 35.f : pass == 2 ? 28.f : 15.f; strip(0, w, c, pass ? light(c, 0.14f) : c, pass ? mine ? M_DIRT : M_SAND : 0, a + 10, b - 10); }  // world-space ground, so the pieces join without seams
    for (int i = 0; i < 2; i++) { float x, y, x2, y2; pathAt(0, i ? b - 2 : a + 2, x, y); pathAt(0, i ? b - 30 : a + 30, x2, y2); Push p(at(x, y, atan2f(y2 - y, x2 - x))); ell(-3, 0, 13, 23, K(0x1C100C), K(0x1C100C), 0, 1.6f); box(5, 0, 5, 29, 2, K(0x9C6434), K(0x6C4020), M_WOOD, OW); }  // a dark mouth, then a timber
    const int nr = mine ? 14 : 9; for (int i = 0; i < nr; i++) { float x, y, x2, y2, s = a + 44 + (b - a - 88) * i / (nr - 1); pathAt(0, s, x, y); pathAt(0, s + 6, x2, y2); float t = atan2f(y2 - y, x2 - x), o = (i & 1 ? 1 : -1) * (17.f + i % 3 * 5); if (!offPic(x, y)) rock(x - sinf(t) * o, y + cosf(t) * o, 8.f + i % 3 * 3, 6.f + i % 2 * 2, mine ? 0x5C5248 : 0xB85C30); }
    }
}

// ---------------------------------------------------------------- shots and effects
static void drawProj(const Proj& p, float time) {
    Push at0(at(p.x, p.y, p.a + PI / 2)); int a = G.tw[p.src].up[0], b = G.tw[p.src].up[1];
    switch (p.kind) {
    case PK_DART: if (a >= 3) dart(0, 3, 13, K(a >= 4 ? 0xFFD040 : 0xD0D8E4), K(a >= 4 ? 0xFFF0A0 : 0xF0F4FC), 3.4f); else dart(0, 2, 6, K(0xC88C48), K(0xF0F4FC)); break;
    case PK_TACK: ell(0, 3, 3.6f, 1.8f, K(0x9098A8), K(0x606878), 0, 1); tri(0, -2, 1.7f, 5, K(0xF4F8FF), K(0xB8C0D0), 0, 0.9f); break;
    case PK_BLADE: { Push z(at(0, 0, time * 20)); star(0, 0, 8, 4, 2.4f, K(0xF4F8FF), K(0x90A4C4), M_METAL, 1.2f); } break;
    case PK_RANG: rang(0, 0, p.s.r * 0.85f, K(a >= 2 ? 0x8C909C : b >= 4 ? 0xFFC830 : b >= 3 ? 0xC8D0DC : 0xE88A2C), time * 20, b >= 3); break;
    case PK_SHELL: case PK_BOMBLET: case PK_DROP: { float s = p.kind == PK_BOMBLET ? 0.62f : p.kind == PK_DROP ? 0.9f + p.life * 1.2f : 1; Push q(at(0, 0, 0, s)); if (p.kind == PK_SHELL && b >= 3) { box(0, 1, 4.8f, 9, 4, K(0x6C8C48), K(0x465E2C), M_PLASTIC, 1.4f); tri(0, -11, 4.6f, 5, K(0xE0282C), K(0xA01C20), 0, 1.2f); glow(0, 13, 9, K(0xFFA040)); } else { nut(0, 0, 7.5f); line(0, 7, 2, 12, 1.8f, K(0xF4E8D0)); glow(2, 13, 8, K(0xFFC040)); } } break;
    case PK_SAP: ell(0, 0, 5.5f, 7.5f, K(a >= 2 ? 0xC8F880 : 0xFFD870), K(a >= 2 ? 0x58B020 : 0xD88818), M_RUBBER, 1.3f); ell(0, 9, 2.4f, 3, K(a >= 2 ? 0x88D848 : 0xF0B040), K(a >= 2 ? 0x58B020 : 0xD88818), 0, 0.9f); break;
    case PK_PELLET: ell(0, 0, 4, 4.6f, K(0x6C727E), K(0x3A3E48), M_RUBBER, 1.3f); break;
    case PK_TORPEDO: case PK_ROCKET: box(0, 0, 3.8f, 9, 3.5f, K(p.kind == PK_ROCKET ? 0xF4F4F8 : 0x58A048), K(p.kind == PK_ROCKET ? 0xB0B8C8 : 0x346C28), M_PLASTIC, 1.3f); ell(0, -7, 3.6f, 4, K(0xE0282C), K(0xA01C20), 0, 1.1f); tri(0, 9, 6, 3.5f, K(0xE0282C), K(0xA01C20), 0, 1); glow(0, 14, 9, K(p.kind == PK_ROCKET ? 0xFFA040 : 0xFFFFFF, 0.8f)); break;
    case PK_PIN: dart(0, 1, 5, K(a >= 4 ? 0xE8C040 : 0xC88C48), K(0xF0F4FC), a >= 3 ? 2.4f : 1.8f); break;
    case PK_BOLT: glow(0, 0, 15, K(0xC070FF, 0.9f)); star(0, 0, 7, 4, 2.4f, K(0xFFFFFF), K(0xE0B0FF), 0, 0, time * 9); break;
    case PK_FIREBALL: glow(0, 0, 18, K(0xFF8030, 0.8f)); tri(0, 7, 5, 8, K(0xF05018), K(0xFF9030), 0, 0, PI); ell(0, 0, 6, 7, K(0xFFF0A0), K(0xF06020), 0, 1); break;
    case PK_FLAME: { float k = 1 - p.life / p.life0; glow(0, 0, 10 + k * 14, mixc(K(0xFFE070), K(0xF03818, 0.7f), k)); } break;
    case PK_WALL: for (int i = 0; i < 7; i++) { float x = sinf(i * 2.4f) * p.r * 0.7f, y = cosf(i * 1.9f) * p.r * 0.5f, h = (9 + sinf(time * 14 + i * 2) * 4) * (p.r / 32) * tmin(1.f, p.life * 2); Push q(at(x, y, -(p.a + PI / 2))); glow(0, 0, h * 1.7f, K(0xFF7020, 0.5f)); tri(0, -h * 0.5f, h * 0.45f, h, K(0xFFE070), K(0xF05020)); } break;
    case PK_SPIKES: { float k = tmin(1.f, (p.life0 - p.life) / 0.3f), al = tmin(1.f, p.life); float ox = lerpf(p.ox - p.x, 0, k), oy = lerpf(p.oy - p.y, 0, k) - sinf(k * PI) * 26; Push q(at(0, 0, -(p.a + PI / 2))); Push r(at(ox, oy, 0, 1, al)); int n = tclamp((p.pierce + 2) / 3, 1, 7); Col s0 = K(a >= 2 ? 0xF4F8FF : 0xE8C080), s1 = K(a >= 2 ? 0x8494B0 : 0x9C6830); float h = a >= 3 ? 8.5f : 6;
        ell(0, 3, 5 + n * 0.9f, 3 + n * 0.5f, K(0x2C1A0C, 0.35f), K(0x2C1A0C, 0.35f)); if (a >= 4) glow(0, 0, 15, K(0xFF3020, 0.55f)); for (int i = 0; i < n; i++) { float x = sinf(i * 2.4f + p.a) * 7.5f * (i > 0), y = cosf(i * 1.7f + p.a) * 5 * (i > 0); tri(x, y - h * 0.4f, a >= 3 ? 3.f : 3.2f, h, s0, s1, 0, 1.2f, sinf(i * 1.9f + p.a) * 0.45f); if (a >= 4) tri(x, y - h * 0.95f, 1.3f, h * 0.36f, K(0xE0282C), K(0xE0282C), 0, 0, sinf(i * 1.9f + p.a) * 0.45f); } } break;
    case PK_GATE: {  // across the road; they come from below. Upgrades of its tower show here as well
        const int c = G.tw[p.src].up[2]; const float d = tclamp(p.vy / 0.22f, 0.f, 1.f), hp = tclamp(p.oy / p.life0, 0.f, 1.f), W = 25; Push q(at(0, -40 * (1 - d * d), 0, 1.5f - 0.5f * d)); if (p.pierce) ell(0, 3, W + 4, 9, rgb(0x08060A, 0.5f), rgb(0x08060A, 0.5f)); if (a >= 4) glow(0, 0, 44, rgb(0xE04010, 0.7f)); if (c >= 1) glow(0, 0, 38, rgb(0x70A8E0, 0.5f));
        const Col ir = K(a >= 4 ? 0xD07038 : a >= 3 ? 0xA8B0C4 : a >= 1 ? 0x8C98AC : 0x8C6850), ir1 = dark(ir, 0.45f); const float w = a >= 3 ? 4.2f : a >= 1 ? 3.4f : 2.6f, sag = (1 - hp) * 4;
        for (int i = -3; i <= 3; i++) { const float x = i * 7.2f, bend = sinf(i * 2.7f) * sag; line(x, -8, x + bend, 7, w * 0.8f, ir, M_METAL, 1.2f); if (b >= 1) tri(x + bend, b >= 3 ? 12.f : 10.5f, b >= 3 ? 3.f : 2.1f, b >= 3 ? 6.f : b >= 2 ? 4.8f : 3.6f, b >= 3 ? K(0xE0E4F0) : K(0xC8A890), b >= 3 ? K(0xA02018) : K(0x7C4830), M_METAL, 1, PI); else tri(x + bend, 9, 1.8f, 2.4f, ir, ir1, M_METAL, 0.9f, PI); }
        line(-W, -5, W, -5, w, ir, M_METAL, 1.4f); line(-W, 2.5f, W, 2.5f + sag * 0.5f, w, ir, M_METAL, 1.4f); for (int i = -1; i <= 1; i += 2) { box(i * W, -1, a >= 3 ? 4.8f : 3.4f, a >= 3 ? 9.f : 8.f, 1, K(a >= 3 ? 0x9C98A8 : 0x8C6040), K(a >= 3 ? 0x54505C : 0x4C3018), a >= 3 ? M_ROCK : M_WOOD, OW); if (a >= 3) skull(i * W, -3, 4); }
        if (b >= 4) for (int i = -1; i <= 1; i++) gear(i * 14.f, 8, 5.4f, time * 5 * (i ? 1 : -1), K(0xC0C8D8)); if (c >= 4) for (int i = -1; i <= 1; i += 2) { glow(i * 6.f, -2, 9, rgb(0x90D0FF, 0.9f)); ell(i * 6.f, -2, 2.6f, 1.9f, rgb(0xF0FAFF), rgb(0x80B8E8), 0, 1); }
        if (p.pierce && hp < 0.995f) { Push u(at(0, 0, -(p.a + PI / 2))); box(0, -34, 20, 3.2f, 2.6f, INK, INK, 0, 1); box(-19 * (1 - hp), -34, 19 * hp, 2.2f, 1.8f, K(0xD8C8A0), K(0x9C8048)); }
    } break;
    case PK_BULLET: line(0, 4, 0, -4, 2.6f, K(0xFFD040), 0, 1.1f); break;
    case PK_LASER: { Col c = K(a >= 4 ? 0x70E8FF : a >= 3 ? 0xFFD848 : a >= 2 ? 0xE060FF : 0xFF4030); line(0, 10, 0, -10, a >= 3 ? 7.f : 5, fade(c, 0.45f)); line(0, 9, 0, -9, a >= 3 ? 3.4f : 2.4f, light(c, 0.6f)); } break;
    case PK_NUT: nut(0, 0, 5.2f, 0xC88C48, 0x8C5A2C); break;
    case PK_COIN: ell(0, 0, 4.8f * fabsf(cosf(time * 16 + p.ox)) + 1, 4.8f, K(0xFFE060), K(0xC88818), M_METAL, 1.2f); break;
    case PK_AXE: { Push z(at(0, 0, time * 17)); Push c(at(0, 5)); axe(15, p.s.badd >= 18, p.s.badd >= 260); } break;
    case PK_HOUND: { Push z(at(0, 0, 0, 0.95f)); hound(time + p.ox + p.pierce, G.tw[p.src].horror || b >= 4 ? 1 : G.tw[p.src].up[2] >= 4 ? 2 : 0, b); } break;
    case PK_GHOST: { Col g = K(b >= 3 ? 0xFF6048 : G.tw[p.src].up[2] >= 3 ? 0xB0D0FF : 0x80F8E0); float al = tmin(1.f, p.life * 2); glow(0, 0, 17, fade(g, 0.6f * al)); for (int i = 0; i < 4; i++) ell(sinf(time * 9 + i + p.life0 * 7) * i * 0.9f, 4.f + i * 4, 4.6f - i, 4, fade(g, (0.7f - i * 0.15f) * al), fade(g, 0.1f)); ell(0, 0, 5.4f, 6.2f, light(g, 0.6f), g, 0, 1); for (int i = -1; i <= 1; i += 2) ell(i * 2.f, -1.2f, 1.2f, 1.7f, INK, INK); ell(0, 2.8f, 1.1f, 1.8f, INK, INK); } break;
    }
}
static void drawFx(const Fx& f) {
    float k = f.t / f.life;
    switch (f.kind) {
    case FX_POP: { float r = f.a * (0.5f + k * 0.7f); glow(f.x, f.y, r * 1.5f, fade(light(f.c, 0.3f), 0.8f * (1 - k))); for (int i = 0; i < 7; i++) { float a = i * TAU / 7 + f.x, q = r * (0.6f + 0.25f * (i % 3)); tri(f.x + cosf(a) * q, f.y + sinf(a) * q, r * 0.2f * (1 - k), r * 0.42f * (1 - k), light(f.c, 0.25f), f.c, M_CLAY, 1, a + PI / 2 + k * 2 * (i & 1 ? 1 : -1)); } } break;
    case FX_BIT: { Push p(at(f.x, f.y, f.a + f.t * 9)); ell(0, 0, 3.8f, 2.1f, fade(f.c, 1 - k), fade(f.c, 1 - k)); tri(3, 0, 1.8f, 2, fade(f.c, 1 - k), fade(f.c, 1 - k), 0, 0, PI / 2); } break;
    case FX_BOOM: { float r = f.a * (0.5f + 0.5f * sqrtf(k)); glow(f.x, f.y, r * 1.35f, fade(f.c, 1 - k)); for (int i = 0; i < 6; i++) { float a = i * TAU / 6 + f.y, q = r * 0.55f; Col c = mixc(rgb(0xE08830), rgb(0x382A21), tmin(1.f, k * 1.5f)); put(S_ELL, M_SMOKE, f.x + cosf(a) * q, f.y + sinf(a) * q, r * 0.62f, r * 0.62f, fade(c, 0.95f * (1 - k)), c).seed = i * 0.37f + fmodf(f.x, 1.f); } glow(f.x, f.y, r * 0.8f, rgb(0xDCD483, tmax(0.f, 1 - k * 1.8f))); } break;
    case FX_TEXT: text(f.x, f.y, f.txt, 16, fade(f.c, tmin(1.f, 2 - 2 * k)), 0, 1.5f, 2.2f); break;
    case FX_RING: ring(f.x, f.y, f.a * sqrtf(k), 9 * (1 - k) + 1, fade(f.c, 1 - k)); break;
    case FX_SNOW: for (int i = 0; i < 12; i++) { float a = i * 2.4f + f.y, r = f.a * sqrtf((i + 1) / 12.0f) * (0.6f + 0.4f * k); star(f.x + cosf(a) * r, f.y + sinf(a) * r, 5, 6, 3, fade(f.c, 1 - k), fade(f.c, 1 - k), 0, 0, k * 2); } ring(f.x, f.y, f.a * (0.7f + 0.3f * k), 3, fade(f.c, 0.5f * (1 - k))); break;
    case FX_TRACER: line(f.x, f.y, f.vx, f.vy, 3.4f * (1 - k) + 0.4f, fade(f.c, 0.8f * (1 - k))); break;
    case FX_BOLT: { float px = f.x, py = f.y; for (int i = 1; i <= 5; i++) { float t = i / 5.0f, j = i < 5 ? 9.f : 0, x = lerpf(f.x, f.vx, t) + sinf(i * 7 + f.x + f.t * 90) * j, y = lerpf(f.y, f.vy, t) + cosf(i * 5 + f.y + f.t * 90) * j; line(px, py, x, y, 6, fade(f.c, 0.35f * (1 - k))); line(px, py, x, y, 2, fade(K(0xFFFFFF), 1 - k)); px = x; py = y; } } break;
    case FX_HOOK: { float dx = f.vx - f.x, dy = f.vy - f.y, L = sqrtf(len2(dx, dy)), out = k < 0.35f ? k / 0.35f : 1 - (k - 0.35f) / 0.65f; if (L < 1) break; float ex = f.x + dx * out, ey = f.y + dy * out; if (f.a > 0) { line(f.x, f.y, ex, ey, 6.5f, f.c, M_RUBBER, 1.4f); line(f.x, f.y, ex, ey, 1.6f, dark(f.c, 0.4f)); ell(ex, ey, 6.4f, 5.4f, light(f.c, 0.15f), f.c, M_RUBBER, 1.4f); break; } line(f.x, f.y, ex, ey, 1.8f, K(0xC8A068), M_WOOD, 1); Push h(at(ex, ey, atan2f(dy, dx) + PI / 2, 1.3f)); hookAt(0xC8D0DC, true); } break;
    case FX_AXE: { float d = tmin(1.f, k / 0.3f), al = tmin(1.f, (1 - k) * 2.5f), sz = 26 + f.a * 0.35f; if (k > 0.3f) ring(f.x, f.y, f.a + 50 * (k - 0.3f), 4 * (1 - k) + 1, fade(f.c, 1 - k)); Push q(at(f.x, f.y - 190 * (1 - d * d) - sz * 0.75f, PI, 1, al)); axe(sz, true, true); } break;  // out of nowhere, blade first
    case FX_TOLL: for (int i = 0; i < 3; i++) { const float q = tclamp(k * 1.25f - i * 0.10f, 0.f, 1.f); if (q > 0 && q < 1) ring(f.x, f.y, f.a * q, 5 - i * 1.3f, fade(f.c, 0.5f * (1 - q))); } break;
    case FX_TINK: star(f.x, f.y - k * 8, 11 * (1 - k) + 2, 4, 2.3f, K(0xFFFFFF, 1 - k), K(0xD8E4FF, 1 - k), 0, 0, 0.3f); break;
    case FX_SPLAT: for (int i = 0; i < 7; i++) { float a = i * TAU / 7 + f.x; ell(f.x + cosf(a) * f.a * 0.6f * sqrtf(k), f.y + sinf(a) * f.a * 0.6f * sqrtf(k), 6 * (1 - k) + 1, 5 * (1 - k) + 1, fade(f.c, 1 - k), fade(f.c, 1 - k)); } break;
    case FX_PUFF: for (int i = 0; i < 9; i++) { float a = i * TAU / 9; put(S_ELL, M_SMOKE, f.x + cosf(a) * f.a * k, f.y + sinf(a) * f.a * k * 0.7f, 30, 30, fade(f.c, 0.9f * (1 - k)), f.c).seed = i * 0.31f; } break;
    }
}
static void drawWorld(float time, int sel, bool ranges) {
    float sx = G.shake > 0 ? sinf(time * 71) * G.shake * 5 : 0, sy = G.shake > 0 ? cosf(time * 57) * G.shake * 5 : 0; Push sh(at(sx, sy));
    drawMapGround(time); const MapDef& m = MD[G.map]; drawCamp(m.baseX, m.baseY, (float)G.lives / G.livesMax, time, G.leakT);
    if (ranges && sel >= 0) { Tower& t = G.tw[sel]; if (t.s.range < 1000 && t.type != T_FRUIT) { ell(t.x, t.y, t.s.range, t.s.range, K(0xFFFFFF, 0.16f), K(0xFFFFFF, 0.16f)); ring(t.x, t.y, t.s.range, 2, K(0xFFFFFF, 0.7f)); } }
    if (G.hero == H_TALLOW) if (Tower* h = hero()) { float R1 = h->s.range + sinf(time * 5) * 1.5f, m = G.massT > 0 ? 2.6f : 1; ell(h->x, h->y, R1, R1, rgb(0xE8B050, 0.10f * m), rgb(0xE8A040, 0.05f * m)); ring(h->x, h->y, R1, 1.6f, rgb(0xF0C870, 0.35f * tmin(m, 2.f))); }  // who stands in the light is a rule, so the light has an edge
    for (auto& p : G.pr) if (p.kind == PK_SPIKES || p.kind == PK_WALL || (p.kind == PK_GATE && p.pierce)) drawProj(p, time);
    static std::vector<int> ord; ord.resize(G.tw.size()); for (size_t i = 0; i < ord.size(); i++) ord[i] = (int)i; std::sort(ord.begin(), ord.end(), [](int a, int b) { return G.tw[a].y < G.tw[b].y; });
    for (auto& t : G.tw) if (t.alive) glow(t.x, t.y, TD[t.type].r * 3.4f, rgb(0xE8C088, 0.85f));  // a little lamplight, so dark fur stands out from dark ground
    int toll = -1; if (const int e = tollEvery()) { const int r = G.round + (G.active ? 0 : 1), next = (r + e - 1) / e * e; if (next < finalRound() && next - r < 2) toll = tollVictim(); }  // marked, so nobody is surprised
    for (int i : ord) { Tower& t = G.tw[i]; if (!t.alive) continue; Push p(at(t.x, t.y)); if (i == sel) ring(0, 0, TD[t.type].r + 7, 3, K(0xFFE060)); if (G.vigilT > 0) { glow(0, 0, TD[t.type].r * 2.4f, rgb(0xF0D080, 0.8f)); ring(0, 0, TD[t.type].r + 5, 1.8f, rgb(0xF4E0A8, 0.9f)); } if (t.curse > 0) { glow(0, 0, TD[t.type].r * 2.8f, rgb(0x8038C8, 0.95f)); ring(0, 0, TD[t.type].r + 5, 2, rgb(0x9850D8, 0.9f)); } if (t.wakeT > 0) { glow(0, 0, TD[t.type].r * 2.6f, rgb(0xE8B840, 0.8f)); ring(0, 0, TD[t.type].r + 5, 1.8f, rgb(0xF4DC90, 0.9f)); }
        const int left = misFlag(MF_ROT) && t.type != T_HERO ? ROT_ROUNDS - t.age : 0; const bool last = left == 1 && G.round < finalRound() - (G.active ? 0 : 1); if (last) shadow(0, 4, TD[t.type].r * 1.5f, TD[t.type].r * 1.3f, 0.5f);
        { Push w(at(0, 0, last ? 0.27f + sinf(time * 5 + i) * 0.04f : 0)); drawFull(t.type, t.up, t.ang, t.kick, time, t.lv, t.type == T_MAW ? (float)t.locks.size() / tmax(1, t.s.shots) : (float)i, false, t.legend, t.horror); }
        if (left > 0) for (int k = 0; k < left; k++) { const float x = (k - (left - 1) * 0.5f) * 5.5f, y = -TD[t.type].r - 13; line(x, y - 3, x, y + 4, 2, last ? rgb(0xE04028) : K(0xB8A078), M_METAL, 1.1f); ell(x, y - 3.4f, 2.5f, 1.4f, last ? rgb(0xE04028) : K(0xD8C8A0), K(0x7C6840), M_METAL, 1.1f); }  // a nail for every round it still stands
        if (t.asleep) { ell(0, 0, TD[t.type].r + 6, TD[t.type].r + 5, rgb(0x141028, 0.62f), rgb(0x141028, 0.62f)); for (int k = 0; k < 3; k++) { const float f = fmodf(time * 0.4f + k / 3.f, 1.f); text(8 + f * 14 + sinf(f * 6) * 3, -14 - f * 26, "z", 11 + f * 9, rgb(0xB0B8F0, sinf(f * PI)), 0, 1.4f); } } if (i == toll) { float y = -TD[t.type].r - 20 + sinf(time * 4) * 2; glow(0, y, 24, rgb(0xC01010, 0.9f)); skull(0, y, 8); } if (t.curse > 0) for (int k = -1; k <= 1; k += 2) { line(k * 6.f, -TD[t.type].r - 5, k * 10.f, -TD[t.type].r - 10, 3.4f, K(0xD8C8A8), M_BONE, 1.2f); line(k * 10.f, -TD[t.type].r - 10, k * 8.f, -TD[t.type].r - 16, 2.4f, K(0xE8DCC0), M_BONE, 1.2f); } if (t.stun > 0) for (int k = 0; k < 3; k++) { float a = time * 5 + k * TAU / 3; star(cosf(a) * 15, -16 + sinf(a) * 5, 5, 5, 2.6f, K(0xFFE060), K(0xF7C531), 0, 1); } }
    // back of the queue first, so the leaders draw on top; blimps above the small ones
    ord.resize(G.b.size()); for (size_t i = 0; i < ord.size(); i++) ord[i] = (int)i; std::sort(ord.begin(), ord.end(), [](int a, int b) { bool x = isBlimp(G.b[a].type), y = isBlimp(G.b[b].type); return x != y ? !x : G.b[a].s < G.b[b].s; });
    for (int i : ord) {
        Balloon& b = G.b[i];
        if (!b.dead && b.type == B_EEL && b.shut && !inTun(MD[G.map], b.s, G.path[b.path].len)) for (int k = 5; k >= 0; k--) { float x, y; pathAt(b.path, tmax(0.f, b.s - k * 13), x, y); float w = (k ? 13.f - k * 1.2f : 15.f) + sinf(time * 14 + k * 2) * 1.2f; ell(x, y, w, w * 0.85f, K(0x9C7848), K(0x4C3420), M_DIRT, 1.6f); }  // a mound of earth on the move
        if (b.dead || b.hidden) continue; bool big = isBlimp(b.type); float r = BD[b.type].r, x2, y2, bx, by, ah = big ? r * 0.6f : 8; pathAt(b.path, tmin(b.s + ah, G.path[b.path].len), x2, y2); pathAt(b.path, big ? tmax(0.f, b.s - ah) : b.s, bx, by); Push p(at(b.x, b.y));
        shadow(big ? 9.f : 3.f, r * 0.9f + (big ? 12 : 4), r * (big ? 1.0f : 0.8f), r * 0.42f, 0.24f); if (b.dashT > 0) { glow(0, r * 1.6f, r * 1.5f, K(0xFF8020, 0.8f)); flame(0, r * 1.5f, r * 0.8f, time, PI); }
        if (b.type == B_LANTERN) { ell(0, 0, 140, 140, rgb(0x50C8B8, 0.10f), rgb(0x50C8B8, 0.10f)); ring(0, 0, 140, 2, rgb(0x90F0E0, 0.45f)); }
        if (b.shade) { glow(0, 0, r * 1.9f, rgb(0x60E0D0, 0.7f)); ring(0, 0, r * 1.3f, 1.6f, rgb(0xA0FFF0, 0.6f)); }
        if (b.rageT > 0) { glow(0, 0, r * 2.4f, rgb(0xFF4010, 0.8f)); for (int k = 0; k < 2; k++) flame((k - 0.5f) * r, r * 0.9f, r * 0.6f, time + k, PI); }
        drawBalloon(b.type, b.bareT > 0 ? b.mods & ~MOD_CAMO : b.mods, r, b.wob, time, b.hp / b.maxHp, b.seg, atan2f(y2 - by, x2 - bx));
        if (G.markT > 0 && big) { float y = -r - 26 + sinf(time * 5) * 2; glow(0, y, 26, rgb(0xC01010, 0.9f)); skull(0, y, 9); }
        if (b.linked) { float lx = b.lx - b.x, ly = b.ly - b.y; if (len2(lx, ly) > 14 * 14) chainTo(lx, ly); }  // over this one, under the one in front
        if (b.glueT > 0) { Col c = K(b.dotT > 0 ? 0xA8E068 : 0xFFC850, 0.92f); for (int k = 0; k < 3; k++) ell((k - 1) * r * 0.45f, r * (0.62f + 0.12f * (k % 2)), r * 0.22f, r * 0.34f, c, c, 0, 0.9f); }
        if (b.slowT > 0 || b.stunT > 0) { if (b.slowT > 0) for (int k = 0; k < 3; k++) star(cosf(k * 2.1f + time) * r * 0.9f, sinf(k * 2.1f + time) * r * 0.9f, 4, 6, 3, K(0xFFFFFF), K(0xC8E8FF), 0, 0.7f); if (b.stunT > 0 && !big) ell(0, 0, r * 1.05f, r * 1.12f, K(0xA8DCFF, 0.35f), K(0xD8F0FF, 0.5f)); }
        if (b.cloakT > 0 && b.bareT <= 0) { float al = tmin(1.f, b.cloakT * 2) * 0.72f; for (int k = 0; k < 4; k++) put(S_ELL, M_SMOKE, cosf(k * 1.6f + time * 0.8f) * r * 0.62f, sinf(k * 1.6f + time * 0.8f) * r * 0.6f, r * 0.95f, r * 0.9f, rgb(0x9188B4, al), 0).seed = k * 0.4f; }
        if (b.bub) { ell(0, 0, r * 1.38f, r * 1.38f, K(0xE8FCFF, 0.30f), K(0x80DCF8, 0.38f)); ring(0, 0, r * 1.36f, 2, K(0xE8FCFF, 0.95f)); ell(-r * 0.6f, -r * 0.75f, r * 0.24f, r * 0.13f, K(0xFFFFFF, 0.95f), K(0xFFFFFF, 0.95f), 0, 0, -0.7f); }
        if (big && !isBoss(b.type) && b.hp < b.maxHp) { box(0, -r - 10, 24, 3.5f, 3, INK, INK, 0, 1); float f = b.hp / b.maxHp; box(-23 * (1 - f), -r - 10, 23 * f, 2.5f, 2, K(0x7CE070), K(0x48B048)); }
    }
    for (auto& t : G.tw) if (t.alive && t.type == T_OMEN && G.active) for (auto& l : t.locks) for (auto& b : G.b) if (b.id == l.id && !b.dead && !b.hidden) {  // the look goes from sickly to furious
        const float h = tmin(1.f, l.heat / 5), r = BD[b.type].r, R1 = r * (1.9f - 0.5f * h); const Col c = mixc(rgb(0xA8C050), rgb(0xE03018), h); line(t.x, t.y, b.x, b.y, 1.2f + h * 3.4f, fade(c, 0.16f + 0.22f * h)); glow(b.x, b.y, r * (1.6f + h), fade(c, 0.35f + 0.5f * h)); ring(b.x, b.y, R1, 1.4f + h, fade(c, 0.85f));
        for (int k = 0; k < 4; k++) { const float an = k * PI / 2 + time * (0.6f + h * 3); tri(b.x + cosf(an) * R1, b.y + sinf(an) * R1, 1.8f, 3.4f + h * 2, c, dark(c, 0.3f), 0, 0.9f, an - PI / 2); } break; }
    drawMapOver();
    for (auto& t : G.tw) if (t.alive && t.type == T_RANG && t.up[0] >= 3) for (int k = 0; k < (t.up[0] >= 4 ? 3 : 1); k++) for (int j = 0; j < t.s.shots; j++) { float x, y; orbitPos(t, k, j, x, y); ell(x, y, t.s.r, t.s.r, K(0xFFFFFF, 0.18f), K(0xFFFFFF, 0.18f)); rang(x, y, t.s.r * 0.85f, K(k == 0 ? 0xE88A2C : k == 1 ? 0x38A8E0 : 0xFFD040), time * 18 * (k == 1 ? -1 : 1), t.up[1] >= 3); }
    for (auto& p : G.pr) { if (p.kind == PK_SPIKES || p.kind == PK_WALL || (p.kind == PK_GATE && p.pierce) || p.src < 0) continue; drawProj(p, time); }
    for (auto& t : G.tw) if (t.alive && t.type == T_PLANE) { bool up = t.px != 0 || t.py != 0; float x = up ? t.px : t.x, y = up ? t.py : t.y; shadow(x + 12, y + 26, 16, 10, 0.2f); Push p(at(x, y, 0, t.horror ? 1.9f : 1)); if (t.horror) { glow(0, 0, 60, rgb(0xFF2010, 0.6f)); for (int k = 0; k < 6; k++) { float an = t.ang + PI + (k - 2.5f) * 0.32f; tentacle(cosf(an) * 8, sinf(an) * 8, an, 26, time + k, K(0x6C2420)); } } drawPlane(t.up[0], t.up[1], t.ang, time); if (t.up[2] >= 1) { Push g(at(0, 0, t.ang + PI / 2)); for (int k = 0; k < tmin(t.up[2], 4); k++) { float gx = (k & 1 ? 1 : -1) * (4.f + k / 2 * 6); line(gx, -4, gx, -13, 2, K(0x8C96A8), M_METAL, 1); } } }
    for (auto& f : G.fx) drawFx(f);
    if (G.map == 3 && !g_thumb) for (int i = 0; i < 40; i++) { float t = fmodf(time * (0.05f + i % 3 * 0.015f) + i * 0.0731f, 1.f); ell(fmodf(i * 173.3f + sinf(time * 0.5f + i) * 14 + 1000, 1000), t * 720, 1.6f + i % 3 * 0.5f, 1.6f + i % 3 * 0.5f, K(0xFFFFFF, 0.8f), K(0xFFFFFF, 0.8f)); }
    if (G.map == 7) for (int i = 0; i < 7; i++) { float x = fmodf(i * 211.f + time * (5 + i % 3 * 2), 1400) - 200; put(S_ELL, M_SMOKE, x, 90 + (i * 173 % 560), 190, 62, rgb(0x5C6C60, 0.20f), 0).seed = i * 0.61f; }  // mist, thin enough to see through
    if (!g_thumb) box(500, 360, 500, 360, 0, rgb(0x08050A, G.map == 10 ? 0.80f : 0.62f), 0, M_VIGN);
    if (G.rallyT > 0) box(500, 360, 498, 358, 0, K(0xFFD040, 0.07f), K(0xFF8020, 0.07f));
    if (G.robT > 0) box(500, 360, 498, 358, 0, K(0xFFE060, 0.08f), K(0xC89020, 0.08f));
}

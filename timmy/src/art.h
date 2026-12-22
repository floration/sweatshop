#pragma once
#include "render.h"
#include "game.h"
// Pictures. Toys are drawn from above with "forward" pointing up, then turned toward their target.
// Every upgrade path leaves something you can see on the toy.
static const float OW = 1.8f;  // outline width at normal size
static Col K(int h, float a = 1) { return rgb(h, a); }
static void eyes(float x, float y, float gap, float r, float look = 0) {
    for (int i = -1; i <= 1; i += 2) { ell(x + i * gap, y, r, r * 1.15f, K(0xFFFFFF), K(0xFFFFFF), 0, 1.2f); ell(x + i * gap + look, y - r * 0.25f, r * 0.5f, r * 0.6f, K(0x38203A), K(0x38203A)); }
}
static void pip(float x, float y, int col) { star(x, y, 4, 5, 2.6f, K(col), K(col), 0, 1); }

static void drawTower(int type, int a, int b, float ang, float kick, float time, int lv = 1, float orb = 0, bool inShop = false) {
    float rot = ang + PI / 2; bool faces = inShop && facesYou(type); if (faces) rot += PI;  // in the shop and the book, toys with a face look at you
    Push lift(at(0, !faces ? 0 : type == T_TEDDY ? -9.f : -4.f)); shadow(2, 7, TD[type].r * 1.15f, TD[type].r * 0.95f);
    switch (type) {
    case T_ARMY: {
        ell(0, 3, 16, 13, K(0x4C7A3A), K(0x3C6630), M_PLASTIC, OW);
        if (b >= 4) { trap(0, 14, 13, 8, 1.25f, K(0xF7C531), K(0xE09A20), M_PLASTIC, OW); for (int i = -1; i <= 1; i++) ell(i * 7.f, 8, 4, 4, K(0x74A852), K(0x5C9040), M_PLASTIC, 1.2f); }
        if (b >= 3) for (int i = -1; i <= 1; i += 2) { ell(i * 13.f, 5, 6, 6, K(0x74A852), K(0x54883C), M_PLASTIC, 1.4f); line(i * 13.f, 1, i * 13.f, -8, 2.6f, K(0x3C5A30), 0, 1); }
        Push p(at(0, kick * 2, rot));
        int bars = b >= 2 ? 2 : 1; float L = a >= 1 ? 26.f : 19.f;
        for (int i = 0; i < bars; i++) { float o = bars == 2 ? (i ? 3.2f : -3.2f) : 0; Col c = a >= 4 ? K(0xF7C531) : a >= 3 ? K(0xC9D2E0) : K(0x47653A); line(5 + o, 0, 5 + o, -L, a >= 3 ? 5.f : 3.8f, c, M_PLASTIC, 1.3f); if (a >= 3) tri(5 + o, -L - 5, 3.6f, 7, K(0xEFF4FF), c, M_PLASTIC, 1.3f); }
        ell(0, 2, 13, 8, K(0x6A9C48), K(0x578A3C), M_PLASTIC, OW); line(-9, 0, 3, -9, 4.4f, K(0x6A9C48), M_PLASTIC, 1.2f);
        if (b >= 1) for (int i = 0; i < tmin(b, 3); i++) line(-12.f + i * 3, 2, -9.f + i * 3, 5, 1.6f, K(0xF7E27A));
        line(5, 3, 5, -5, 5.5f, K(0x8C5C34), M_WOOD, 1.2f);  // the wooden half of the rifle
        ell(-1, -2, 9, 9, K(0xB4DC84), K(0x90C060), M_PLASTIC, OW); eyes(-1, -5, 3.8f, 2.4f);
        ell(-1, 3, 10.5f, 7.5f, K(0x54783C), K(0x3E5E2C), M_PLASTIC, OW); ell(-6, 4, 3, 2, K(0x86A85C), K(0x86A85C)); ell(1, 7, 3.4f, 1.8f, K(0x86A85C), K(0x86A85C)); ell(4, 1.5f, 2.8f, 2, K(0x34502A), K(0x34502A)); ell(-2, 0, 2.4f, 1.6f, K(0x34502A), K(0x34502A));  // camouflage, so the helmet can't be taken for a mouth
        if (a >= 2) { for (int i = -1; i <= 1; i += 2) ell(-1 + i * 4.f, -5, 3.8f, 3.4f, K(0xFF5A4A), K(0xC82838), M_RUBBER, 1.2f); }
        if (a >= 4) pip(-1, 6, 0xF7C531);
    } break;
    case T_JACK: {
        Col c0 = K(a >= 3 ? 0xD8442C : b >= 3 ? 0x5878C8 : 0xE85A6A), c1 = K(a >= 3 ? 0x9C2820 : b >= 3 ? 0x3C5498 : 0xB83C58);
        box(0, 2, 15, 15, 3, c0, c1, M_PLASTIC, OW); for (int i = 0; i < 4; i++) { Push p(at(0, 2, i * PI / 2)); tri(0, -11, 4, 3, K(0xF7C531), K(0xF7C531)); }
        if (b >= 1) for (int i = 0; i < 4; i++) { float an = i * PI / 2 + PI / 4; ell(cosf(an) * 17, 2 + sinf(an) * 17, 3, 3, K(0xC9D2E0), K(0x9AA6BC), M_PLASTIC, 1.2f); }
        if (b >= 2) for (int i = 0; i < 8; i++) { float an = i * PI / 4 + 0.39f; tri(cosf(an) * 19, 2 + sinf(an) * 19, 2.4f, 4, K(0xEFF4FF), K(0xB8C4DA), 0, 1, an + PI / 2); }
        for (int i = 0; i < tmin(a, 2); i++) { float sd = i ? -1.f : 1.f; line(sd * 15, 4, sd * 20, 4, 3, K(0x9AA6BC), M_PLASTIC, 1); Push k(at(sd * 22, 4, time * 2)); for (int j = -1; j <= 1; j += 2) ell(0, j * 4.f, 2.6f, 3.6f, K(0xF7C531), K(0xE09A20), M_PLASTIC, 1.1f); }  // wind-up keys
        float s = 1 + kick * 0.45f; Push p(at(0, 0, sinf(time * 3 + orb) * 0.08f, s));
        for (int i = 0; i < 3; i++) ring(0, 3.f - i * 1.5f, 7.f - i, 2, K(0xC9D2E0), 4, 0, 0.8f);
        for (int i = 0; i < 3; i++) { float an = -PI / 2 + (i - 1) * 1.15f; line(cosf(an) * 5, -3 + sinf(an) * 4, cosf(an) * 13, -3 + sinf(an) * 12, 6, K(i == 1 ? 0x4FB84A : a >= 3 ? 0xF58A35 : 0x8A5BE0), M_RUBBER, 1.3f); ell(cosf(an) * 14, -3 + sinf(an) * 13, 2.6f, 2.6f, K(0xF7C531), K(0xE09A20), M_RUBBER, 1); }
        ell(0, -1, 9, 9, K(0xFFE2C4), K(0xF4C49C), M_RUBBER, OW); eyes(0, -3, 3.4f, 2.2f); ell(0, 1, 2.6f, 2.6f, K(0xE8384F), K(0xB82038), M_RUBBER, 0.8f); ring(0, 1.5f, 5, 1.4f, K(0x9C2840), 0.9f, PI / 2);
        if (a >= 3) { int n = a >= 4 ? 10 : 5; float R0 = a >= 4 ? 16.f : 13.f; for (int i = 0; i < n; i++) { float an = i * TAU / n + time * 2; tri(cosf(an) * R0, sinf(an) * R0, 3, a >= 4 ? 8.f : 6.f, K(a >= 4 ? 0xFFF4B0 : 0xFFD040), K(0xF05020), 0, a >= 4 ? 0.9f : 0, an + PI / 2); } }
        if (b >= 4) for (int i = -1; i <= 1; i += 2) { ell(i * 13.f, 9, 5.5f, 5.5f, K(0xFFE2C4), K(0xF4C49C), M_RUBBER, 1.3f); eyes(i * 13.f, 8, 2, 1.4f); }
    } break;
    case T_YOYO: {
        ell(0, 3, 14, 11, K(0x4878C8), K(0x345C9C), M_PLUSH, OW);
        Push p(at(0, 0, rot)); if (b >= 2) line(-10, 0, -15, -9, 5, K(0xFFD8B4), M_PLASTIC, 1.3f);
        line(10, 0, 15, -9, 5, K(0xFFD8B4), M_PLASTIC, 1.3f);
        if (!(a >= 3 && !inShop) && kick < 0.5f) { float yr = a >= 1 ? 10.f : 7.5f; line(15, -9, 17, -15, 1.4f, K(0xFFFFFF), 0, 0.7f); Push y(at(3, -4)); if (b >= 2) { line(-18, -5, -20, -11, 1.4f, K(0xFFFFFF), 0, 0.7f); ell(-21, -13, 6, 6, K(0x3D8BEA), K(0x2860B0), M_PLASTIC, 1.3f); star(-21, -13, 3.4f, 5, 2.7f, K(0xFFFFFF), K(0xFFFFFF)); } ell(15, -13, yr, yr, K(a >= 2 ? 0x383848 : 0xE8384F), K(a >= 2 ? 0x202030 : 0xB02038), M_PLASTIC, 1.3f); star(15, -13, yr * 0.55f, 5, 2.7f, K(0xFFFFFF), K(0xFFFFFF)); }
        if (b >= 1) line(11.5f, -3, 14.5f, -4.5f, 3.4f, K(0xF7E27A), M_PLUSH, 1);  // sweatband
        ell(0, 0, 10.5f, 10.5f, K(0xFFD8B4), K(0xF2BC90), M_PLASTIC, OW); eyes(0, -6, 3.8f, 2.2f); pie(0, 1, 10.5f, 1.6f, PI / 2, K(b >= 3 ? 0xF7C531 : 0xE8384F), K(b >= 3 ? 0xE09A20 : 0xB82840), M_PLASTIC, 1.3f); box(0, -1.5f, 8, 2.2f, 2, K(b >= 3 ? 0xF7C531 : 0xE8384F), K(b >= 3 ? 0xE09A20 : 0xB82840), M_PLASTIC, 1.2f); ell(0, 5, 2, 2, K(0xFFFFFF), K(0xFFFFFF));
        if (b >= 4) { star(0, 3, 6, 5, 2.6f, K(0xFFFFFF), K(0xFFF0B0), 0, 1); }
        if (a >= 4) ring(0, 0, 13, 2, K(0x9AE0FF, 0.9f));
    } break;
    case T_CANNON: {
        ell(0, 2, 17, 16, K(0xB87848), K(0x8C5430), M_WOOD, OW);
        Push p(at(0, 0, rot)); for (int i = -1; i <= 1; i += 2) { ell(i * 14.f, 3, 4.5f, 8.5f, K(0xF7C531), K(0xD08820), M_PLASTIC, 1.4f); }
        float w = a >= 4 ? 10.5f : b >= 3 ? 8.f : 9.f, L = b >= 1 ? 19.f : 14.f; Col c0 = K(b >= 3 ? 0x58A06C : a >= 3 ? 0xC84868 : 0x565C74), c1 = K(b >= 3 ? 0x346848 : a >= 3 ? 0x8C2848 : 0x343850);
        Push q(at(0, kick * 4)); box(0, -L * 0.45f, w, L, 5, c0, c1, M_PLASTIC, OW); box(0, -L * 1.4f, w + 2.2f, 3.4f, 2, K(a >= 4 ? 0xF7C531 : 0x7C84A0), K(a >= 4 ? 0xE09A20 : 0x565C74), M_PLASTIC, 1.4f); ell(0, -L * 1.4f - 1.5f, w * 0.6f, 2, K(0x201828), K(0x201828));
        if (a >= 1) box(0, -2, w + 1, 2, 1, K(0xF7C531), K(0xE09A20), M_PLASTIC, 1); if (a >= 2) for (int i = 0; i < 4; i++) tri(-7.5f + i * 5, -8, 2, 3.4f, K(0xEFF4FF), K(0xC9D2E0), 0, 0.8f);
        if (b >= 2) for (int i = -1; i <= 1; i += 2) ring(i * 13.f, -13, 6, 1.6f, K(0xFFFFFF, 0.8f), 0.7f, i < 0 ? PI : 0);
        if (b >= 4) star(0, 5, 7, 5, 2.6f, K(0xF7C531), K(0xF7C531), 0, 1); line(0, L * 0.5f, 3, L * 0.5f + 7, 2, K(0xF4E8D0), 0, 0.8f); glow(3, L * 0.5f + 8, 6 + sinf(time * 20) * 1.5f, K(0xFFB040));
    } break;
    case T_GLOBE: {
        ell(0, 5, 16.5f, 13, K(b >= 3 ? 0x5868B8 : 0xA86840), K(b >= 3 ? 0x384488 : 0x74442C), b >= 3 ? M_PLASTIC : M_WOOD, OW); float w = sinf(kick * 12) * kick * 3;
        Push p(at(w, 0)); float r = b >= 1 ? 16.f : 14.f; ell(0, -2, r, r, K(0xDDF2FF), K(0x8CC4EC), M_RUBBER, OW);
        pie(0, -2, r - 1.5f, 1.15f, PI / 2, K(0xFFFFFF), K(0xE4F0FA)); tri(-4, -2, 4.5f, 7, K(0x4F9C68), K(0x357850), 0, 0.8f); tri(5, 0, 3.6f, 5.5f, K(0x5CB078), K(0x357850), 0, 0.8f);
        for (int i = 0; i < 6; i++) { float t = time * 0.35f + i * 0.37f, f = t - floorf(t); ell(sinf(i * 2.4f + time * 0.6f) * r * 0.6f, -2 - r * 0.7f + f * r * 1.3f, 1.3f, 1.3f, K(0xFFFFFF), K(0xFFFFFF)); }
        if (a >= 2) for (int i = 0; i < (a >= 3 ? 8 : 5); i++) { float an = i * TAU / (a >= 3 ? 8 : 5) + (a >= 4 ? time * 0.6f : 0.3f); tri(cosf(an) * (r + 3), -2 + sinf(an) * (r + 3), a >= 3 ? 3.4f : 2.4f, a >= 3 ? 7.f : 4.f, K(0xEAF8FF), K(0x90C8F0), 0, 1, an + PI / 2); }
        if (a >= 1) for (int i = -1; i <= 1; i += 2) { ring(0, -2, r + 5, 2, K(0xFFFFFF, 0.9f), 0.45f, i < 0 ? PI : 0, 0.8f); }  // shake marks
        if (b >= 2) ring(0, -2, r + 1, 2, K(0xFFFFFF, 0.8f)); if (b >= 4) star(0, -r - 4, 6, 6, 3, K(0xFFFFFF), K(0xC8E8FF), 0, 1.1f, time * 0.5f); ell(-r * 0.4f, -2 - r * 0.45f, 3.4f, 2.2f, K(0xFFFFFF, 0.9f), K(0xFFFFFF, 0.9f), 0, 0, -0.7f);
    } break;
    case T_GLUE: {
        ell(0, 4, 14, 10, K(0xFFF6D8), K(0xE8D8A8), M_RUBBER, OW); Push p(at(0, kick * 3, rot)); Col c0 = K(a >= 3 ? 0x7CC848 : b >= 3 ? 0xF58A35 : 0xF7F2E8), c1 = K(a >= 3 ? 0x4C9030 : b >= 3 ? 0xC05820 : 0xD8CCB8);
        if (b >= 3) for (int i = -1; i <= 1; i += 2) box(i * 10.f, 4, 4, 8, 3, K(0x5878C8), K(0x3C5498), M_PLASTIC, 1.2f);
        box(0, 1, 9, 13, 4, c0, c1, M_PLASTIC, OW); box(0, 3, 9, 5, 0, K(0x3D8BEA), K(0x2C68B8)); eyes(0, 2, 3.4f, 2.1f);
        trap(0, -14, 7, 5, 0.45f, K(0xE8384F), K(0xB02038), M_PLASTIC, OW); if (b >= 2) box(0, -20, 2.6f, 5, 1.5f, K(0xE8384F), K(0xB02038), M_PLASTIC, 1.2f);
        if (b >= 1) for (int i = -1; i <= 1; i += 2) line(i * 3.f, -15, i * 7.f, -21, 3, K(0xE8384F), M_PLASTIC, 1);
        if (a >= 1) { ell(-6, -7, 3, 4.5f, K(0xFFF6D8), K(0xF0E0B0), M_RUBBER, 1); } if (a >= 2) for (int i = 0; i < 3; i++) ell(sinf(time * 2 + i * 2) * 8, 10 - fmodf(time * 8 + i * 7, 22), 1.8f, 1.8f, K(0x9CE060), K(0x9CE060), 0, 0.7f);
        if (a >= 4 || b >= 4) ring(0, 2, 17, 2.5f, K(a >= 4 ? 0x9CE060 : 0xFFF6D8, 0.7f));
    } break;
    case T_TEDDY: {
        ell(0, 5, 14, 11, K(0xB07C48), K(0x8C5C34), M_PLUSH, OW); Push p(at(0, kick * 2.5f, rot)); for (int i = -1; i <= 1; i += 2) ell(i * 9.f, 7.f - 14, 5, 5, K(0xB88450), K(0x9C6C3C), M_PLUSH, OW);
        float L = a >= 1 ? 27.f : 21.f; Col c0 = K(a >= 4 ? 0xF7C531 : a >= 3 ? 0x8A5BE0 : 0xC89858), c1 = K(a >= 4 ? 0xD08820 : a >= 3 ? 0x5C38A8 : 0x986C38);
        ell(0, 1, 12.5f, 11.5f, K(0xC8945C), K(0xA87444), M_PLUSH, OW); ell(0, -5, 5.5f, 4.5f, K(0xF0D4A8), K(0xE0BC8C), M_PLUSH, 1); ell(0, -8, 2.2f, 1.7f, K(0x38203A), K(0x38203A)); ell(-5.5f, -3, 1.9f, 2.2f, K(0x38203A), K(0x38203A));
        box(6, -8 - L * 0.2f, 3.4f, 7, 1.5f, c0, c1, M_PLASTIC, 1.4f); box(6, -14 - L * 0.4f, 4.4f, 7, 1.5f, c0, c1, M_PLASTIC, 1.4f); if (a >= 2) ell(6, -21 - L * 0.4f, 4.6f, 2.6f, K(0x9AE0FF), K(0x60A8E0), M_RUBBER, 1);
        if (b >= 1) { ell(-9, 6, 4, 4, K(0xFFF0A0), K(0xF7C531), M_RUBBER, 1.1f); glow(-9, 6, 11, K(0xFFF0A0, 0.6f)); } if (b >= 3) { trap(0, 10, 6, 5, 1.2f, K(0xF7B030), K(0xD08020), M_PLASTIC, 1.2f); } if (b >= 4) for (int i = -1; i <= 1; i += 2) box(i * 3.f + 6, -20 - L * 0.4f, 2, 9, 1, K(0x565C74), K(0x343850), M_PLASTIC, 1);
        if (b >= 2) for (int i = -1; i <= 1; i += 2) line(i * 12.f, 0, i * 14.f, -7, 5, K(0xB88450), M_PLUSH, 1.2f);
    } break;
    case T_DUCK: {
        ring(0, 2, 19 + sinf(time * 2) * 1.2f, 2, K(0xFFFFFF, 0.45f)); Push p(at(0, sinf(time * 2.2f + orb) * 1.0f + kick * 2, rot)); Col y0 = K(a >= 4 ? 0xF7F4EC : 0xFFD838), y1 = K(a >= 4 ? 0xD0CCE0 : 0xF0A820);
        for (int i = 0; i < (b >= 4 ? 3 : b >= 2 ? 1 : 0); i++) for (int j = -1; j <= 1; j += 2) line(j * (11.f + i * 3), 6.f - i * 5, j * (12.f + i * 3), -7.f - i * 5, 4, K(0x565C74), M_PLASTIC, 1.1f);
        ell(0, 5, 13.5f, 15, y0, y1, M_RUBBER, OW); tri(0, 20, 5, 4, y1, y1, 0, 1.2f, PI); for (int i = -1; i <= 1; i += 2) ell(i * 10.f, 7, 4.5f, 8.5f, y0, y1, M_RUBBER, 1.2f, i * -0.25f);
        box(0, -13, a >= 1 ? 6.f : 4.5f, a >= 1 ? 7.f : 5.f, 3, K(0xF58A35), K(0xD06018), M_PLASTIC, 1.3f); if (a >= 1) for (int i = 0; i < 2; i++) ring(0, -16, 9.f + i * 5, 1.8f, K(0xFFFFFF, 0.9f), 0.5f, -PI / 2, 0.6f); ell(0, -5, 9.5f, 9.5f, y0, y1, M_RUBBER, OW); eyes(0, -8, 4.6f, 2.3f);
        if (a >= 2) { line(6, 2, 6, -7, 3, K(0x7C84A0), M_PLASTIC, 1); ell(6, -9, 3, 3, K(0x9AE0FF), K(0x60A8E0), M_RUBBER, 1); } if (a >= 3) for (int i = -1; i <= 1; i += 2) box(i * 7.f, 12, 3, 8, 3, K(0xE8384F), K(0xB02038), M_PLASTIC, 1.2f);
        if (a >= 4) { box(0, -3, 9, 3.5f, 2, K(0x2C3C78), K(0x1C2850), M_PLASTIC, 1.3f); pip(0, -3, 0xF7C531); } else if (b >= 1) { ell(0, -2, 6, 4.5f, K(0xFFFFFF), K(0xD8E0F0), M_PLASTIC, 1.2f); if (b >= 3) pip(0, -2, 0xE8384F); }
    } break;
    case T_PLANE: {
        box(0, 2, 17, 13, 3, K(0x7888A8), K(0x586888), M_PLASTIC, OW); for (int i = 0; i < 3; i++) box(0, -6.f + i * 8, 1.4f, 2.5f, 0.5f, K(0xFFFFFF), K(0xFFFFFF)); for (int i = -1; i <= 1; i += 2) ell(i * 13.f, -7, 1.8f, 1.8f, K(0xFFE060), K(0xFFE060));
    } break;
    case T_BUNNY: {
        ell(0, 5, 14, 11, K(a >= 3 ? 0xC83828 : b >= 3 ? 0x3C54A8 : 0x6A48A8), K(a >= 3 ? 0x8C2018 : b >= 3 ? 0x283878 : 0x482C80), M_PLUSH, OW); Push p(at(0, kick * 1.5f, rot));
        line(11, 2, 14, -12, 3, K(0x38203A), 0, 0.8f); star(14, -15, b >= 1 ? 7.f : 5.f, 5, 2.6f, K(a >= 1 ? 0xFF9040 : 0xFFE060), K(a >= 1 ? 0xF05020 : 0xF7C531), 0, 1.1f, time * 1.5f);
        for (int i = -1; i <= 1; i += 2) { ell(i * 9.5f, 12, 4.3f, 10, K(0xFAF6FF), K(0xD8D0E4), M_PLUSH, 1.5f, i * -0.45f); ell(i * 9.5f, 12, 2, 7, K(0xF8B8C8), K(0xF8B8C8), 0, 0, i * -0.45f); }
        ell(0, -1, 10.5f, 10, K(0xFFFFFF), K(0xDCD4E8), M_PLUSH, OW); eyes(0, -5, 4, 2.1f); tri(0, -9, 1.8f, 1.4f, K(0xF07898), K(0xF07898), 0, 0, PI);
        Col h0 = K(a >= 3 ? 0xE84830 : b >= 3 ? 0x4878D8 : 0x38304C), h1 = K(a >= 3 ? 0xA82818 : b >= 3 ? 0x2C4C98 : 0x201830); box(0, 10, 5.5f, 6.5f, 1.5f, h0, h1, M_PLASTIC, 1.4f); box(0, 6.5f, 5.5f, 1.6f, 0, K(0xE8384F), K(0xB02038)); box(0, 3.5f, 9, 1.8f, 1.5f, h0, h1, M_PLASTIC, 1.4f);  // a top hat, lying back between the ears
        if (a >= 2) for (int i = -1; i <= 1; i += 2) tri(i * 9.f, 0, 3, 6, K(0xFFC040), K(0xF05020), 0, 1, i * 0.6f); if (a >= 4) for (int i = -1; i <= 1; i += 2) tri(i * 17.f, 4, 6, 12, K(0xFFD040), K(0xF04818), 0, 1.2f, i * 1.2f);
        if (b >= 2) ell(0, 11, 3.2f, 2.8f, K(0x9CFFB0), K(0x40C868), M_RUBBER, 1); if (b >= 3) for (int i = 0; i < (b >= 4 ? 4 : 2); i++) { float an = time * 2.5f + i * TAU / (b >= 4 ? 4 : 2); glow(cosf(an) * 17, 2 + sinf(an) * 15, 7, K(0x9AE0FF)); ell(cosf(an) * 17, 2 + sinf(an) * 15, 2, 2, K(0xFFFFFF), K(0xFFFFFF)); }
    } break;
    case T_BRICKS: {
        Col c0 = K(a >= 3 ? 0xE8384F : b >= 3 ? 0x8A5BE0 : 0x3D8BEA), c1 = K(a >= 3 ? 0xA82038 : b >= 3 ? 0x5C38A8 : 0x2860B0); box(0, 2, 17, 14, 3, c0, c1, M_PLASTIC, OW); box(0, 1, 13.5f, 10, 2, K(0x281830), K(0x382440));
        static const int bc[] = {0xE8384F, 0xF7C531, 0x4FB84A, 0x3D8BEA, 0xF58A35, 0xF4F0FF}; int n = 4 + a + b;
        for (int i = 0; i < n; i++) { float x = sinf(i * 2.4f + 1) * 9, y = cosf(i * 1.7f) * 6 - kick * 5 * (i % 2); Col c = a >= 2 && i % 2 ? K(0xC9D2E0) : K(bc[i % 6]); Push p(at(x, y, i * 0.9f)); box(0, 0, 5, 3.4f, 0.8f, c, dark(c, 0.2f), M_PLASTIC, 1.1f); ell(-2, 0, 1.3f, 1.3f, light(c, 0.35f), c); ell(2, 0, 1.3f, 1.3f, light(c, 0.35f), c); }
        for (int i = -1; i <= 1; i++) ell(i * 9.f, 13.5f, 2.6f, 1.8f, light(c0, 0.2f), c0, M_PLASTIC, 0.8f); if (a >= 3) for (int i = 0; i < 6; i++) tri(-13.f + i * 5.2f, -13, 2, 4, K(0xEFF4FF), K(0xB8C4DA), 0, 1);
        if (a >= 4 || b >= 4) star(0, 14, 6, 5, 2.6f, K(0xF7C531), K(0xF7C531), 0, 1.1f);
    } break;
    case T_BOOM: {
        float bt = fabsf(sinf(time * 6.3f)); if (a >= 1) for (int i = -1; i <= 1; i += 2) { box(i * 21.f, 4, 5, 9, 2, K(0x565C74), K(0x343850), M_PLASTIC, OW); ell(i * 22.f, 4, 3, 5 + bt, K(0x202438), K(0x343850), M_PLASTIC, 0.8f); }
        box(0, 2, 20, 12.5f, 4, K(a >= 3 ? 0x8A5BE0 : 0xF5679F), K(a >= 3 ? 0x5C38A8 : 0xB83C74), M_PLASTIC, OW); ring(0, -9, 11, 3, K(0x565C74), 1.5f, -PI / 2, 1);
        for (int i = -1; i <= 1; i += 2) { float r = 7.5f + bt * (a >= 1 ? 1.4f : 0.7f); ell(i * 11.f, 4, r, r, K(0x343850), K(0x202438), M_PLASTIC, 1.2f); ell(i * 11.f, 4, 3.5f + bt, 3.5f + bt, K(a >= 2 ? 0xF7C531 : 0x9AA6BC), K(a >= 2 ? 0xE09A20 : 0x6C7894), M_PLASTIC); }
        box(0, -4, 5, 2.5f, 1, K(0xBFF0D0), K(0x80D0A0), 0, 1); for (int i = 0; i < 3; i++) ell(-3.f + i * 3, 10, 1.1f, 1.1f, K(0xFFFFFF), K(0xFFFFFF));
        if (b >= 1) { ell(0, -17, 5.5f, 5.5f, K(0xDDE6F8), K(0x98A8C8), M_FOIL, 1.1f); for (int i = 0; i < 4; i++) { float an = time * 1.4f + i * PI / 2; glow(cosf(an) * 13, -15 + sinf(an) * 9, 5, K(BCOL[i])); } } if (b >= 2) box(14, -8, 5, 3, 1, K(0xFFF6D8), K(0xE8D8A8), 0, 1, 0.3f); if (b >= 3) star(-14, -9, 6, 5, 2.6f, K(0xF7C531), K(0xF7C531), 0, 1.1f);
        if (a >= 4 || b >= 4) for (int i = 0; i < 3; i++) { float t = time * 0.7f + i * 0.33f, f = t - floorf(t); ring(0, 0, 18 + f * 16, 2, K(0xFFE060, 0.7f * (1 - f))); }
    } break;
    case T_LEMON: {
        for (int i = -1; i <= 1; i += 2) line(i * 15.f, -8, i * 15.f, 10, 3, K(0xC89858), M_WOOD, 1.2f); box(0, 7, 18, 7.5f, 2, K(0xD8A868), K(0xA87848), M_WOOD, OW); box(0, 8, 10, 4, 1, K(0xFFF6D8), K(0xF0E0B0), 0, 0.8f); ell(0, 8, 3.6f, 2.8f, K(0xFFE040), K(0xF0B820), M_RUBBER, 0.8f);
        int n = 6; for (int i = 0; i < n; i++) box(-16.5f + i * 6.6f, -9, 3.4f, 7, 1.5f, K(i % 2 ? 0xFFFFFF : a >= 3 ? 0x4FB84A : 0xFFD838), K(i % 2 ? 0xE0E0EC : a >= 3 ? 0x34883A : 0xF0B020), M_PLASTIC, 1.3f);
        for (int i = 0; i < 1 + tmin(a, 3); i++) { float x = -11.f + i * 6; trap(x, -0.5f, 2.6f, 3.6f, 1.3f, K(0xFFF2A0), K(0xFFE040), M_PLASTIC, 1); } if (b >= 1) { box(12, -0.5f, 3.2f, 3.8f, 1, K(0xBFE8FF), K(0x90C8F0), M_PLASTIC, 1); ell(12, 0.5f, 1.8f, 1.8f, K(0xF7C531), K(0xF7C531)); }
        if (b >= 4) { box(13, 13, 8, 5, 2, K(0xFFF0F4), K(0xF898B8), M_PLASTIC, 1.3f); box(13, 6, 5, 3.5f, 1.5f, K(0xFFC8D8), K(0xF898B8), M_PLASTIC, 1.2f); ell(13, 1, 2, 2, K(0xE8384F), K(0xB02038), M_RUBBER, 0.8f); }
        if (b >= 2) { ell(0, -14, 5.5f, 4, K(0xF8A8C0), K(0xE07898), M_RUBBER, 1.1f); ell(0, -18, 1.8f, 1.8f, K(0xE8384F), K(0xE8384F), 0, 0.8f); } if (b >= 3) { ell(-14, 13, 5, 4, K(0xF8A8C0), K(0xE07898), M_RUBBER, 1.1f); } if (a >= 4) for (int i = 0; i < 3; i++) ell(13.f + i, 14.f - i * 3, 4, 2, K(0xF7C531), K(0xE09A20), M_PLASTIC, 0.9f);
    } break;
    case T_REX: {
        ell(0, 4, 21, 17, K(a >= 3 ? 0x68748C : 0x4C9C58), K(a >= 3 ? 0x444C64 : 0x347440), M_PLASTIC, OW); Push p(at(0, kick * 1.5f, rot)); Col c0 = K(a >= 3 ? 0xAAB6CC : 0x6CC078), c1 = K(a >= 3 ? 0x7C88A4 : 0x489858);
        line(0, 10, sinf(time * 3) * 6, 25, 8, c1, M_PLASTIC, 1.5f); { Push k(at(0, 13, time * 3)); box(-5, 0, 4, 2.4f, 2, K(0xF7C531), K(0xE09A20), M_PLASTIC, 1); box(5, 0, 4, 2.4f, 2, K(0xF7C531), K(0xE09A20), M_PLASTIC, 1); }
        for (int i = -1; i <= 1; i += 2) line(i * 12.f, 0, i * 13.f, -9, 4.5f, c0, M_PLASTIC, 1.3f); ell(0, 2, 14, 13, c0, c1, M_PLASTIC, OW); float n = b >= 1 ? 6.f : 0; if (n) line(0, -4, 0, -10, 13, c0, M_PLASTIC, OW);
        for (int i = 0; i < 4; i++) tri(0, 10.f - i * 7, 3.4f, 4, K(b >= 3 ? 0xE8384F : 0xF58A35), K(b >= 3 ? 0xB02038 : 0xD06018), 0, 1); box(0, -13 - n, 10, 11, 5, c0, c1, M_PLASTIC, OW); for (int i = 0; i < 4; i++) tri(-6.f + i * 4, -23 - n, 1.7f, 2.4f, K(0xFFFFFF), K(0xFFFFFF), 0, 0.7f);
        if (a >= 1) for (int i = -1; i <= 1; i += 2) { ell(i * 5.f, -13 - n, 3.5f, 3.5f, K(0xFF5A4A), K(0xE02030), M_RUBBER, 1.2f); glow(i * 5.f, -13 - n, 9, K(a >= 2 ? 0xFF60FF : 0xFF5040, 0.7f)); } else eyes(0, -13 - n, 5, 2.8f);
        if (b >= 2) ring(0, -13 - n, 12, 1.6f, K(0x9CFFB0, 0.9f), 1.2f, -PI / 2); if (a >= 4 || b >= 4) star(0, 1, 7, 5, 2.6f, K(0xF7C531), K(0xF7C531), 0, 1.2f);
    } break;
    case T_TIMMY: {
        ell(0, 4, 15, 11.5f, K(0xE8384F), K(0xB02840), M_PLUSH, OW); for (int i = -1; i <= 1; i++) box(0, 4.f + i * 5, 14 - abs(i) * 1.5f, 1.3f, 1, K(0xFFFFFF), K(0xF0E0E8)); Push p(at(0, kick * 2, rot));
        line(-10, 0, -6, -11, 5, K(0xFFD8B4), M_PLASTIC, 1.3f); line(10, 0, 5, -13, 5, K(0xFFD8B4), M_PLASTIC, 1.3f); line(5, -13, 5, -18, 3, K(0xA87848), M_WOOD, 1); line(5, -18, 1, -23, 2.6f, K(0xA87848), M_WOOD, 1); line(5, -18, 9, -23, 2.6f, K(0xA87848), M_WOOD, 1); line(1, -23, 5, -16 + kick * -8, 1.2f, K(0xE8384F)); line(9, -23, 5, -16 + kick * -8, 1.2f, K(0xE8384F));
        ell(0, 0, 11, 10.5f, K(0xFFDCBC), K(0xF4C096), M_PLASTIC, OW); eyes(0, -5, 4, 2.2f); pie(0, 1, 11, 1.75f, PI / 2, K(0xA85C30), K(0x7C3C20), M_PLUSH); for (int i = -1; i <= 1; i++) ell(i * 5.f, 0.5f, 3.6f, 2.8f, K(0xA85C30), K(0x9C5028), M_PLUSH);
        Push q(at(0, 9, PI, 0.8f)); tri(0, -2, 6.5f, 9, K(lv >= 7 ? 0xF7C531 : 0x3D8BEA), K(lv >= 7 ? 0xE09A20 : 0x8A5BE0), M_PLASTIC, 1.4f); for (int i = 0; i < 3; i++) ell(-1.5f + i * 1.7f, -5.f + i * 4, 1.4f, 1.4f, K(0xFFFFFF), K(0xFFFFFF)); ell(0, -11, 3, 3, K(0xFFE060), K(0xF7C531), M_RUBBER, 1); if (lv >= 10) for (int i = 0; i < 3; i++) { float an = time * 2 + i * TAU / 3; star(cosf(an) * 20, sinf(an) * 20, 4, 5, 2.6f, K(0xFFE060), K(0xFFE060), 0, 0.9f); }
    } break;
    }
}
static void drawPlane(int a, int b, float ang, float time) {  // the flying part, drawn above the balloons
    Push p(at(0, 0, ang + PI / 2)); Col c0 = K(b >= 3 ? 0xF07070 : a >= 3 ? 0xF7E27A : 0xFFFFFF), c1 = K(b >= 3 ? 0xC04050 : a >= 3 ? 0xE8B830 : 0xC8D4E8);
    tri(0, 0, 15, 17, c0, c1, 0, OW); tri(0, 2, 4.5f, 15, light(c1, 0.4f), dark(c1, 0.25f), 0, 1); if (a >= 2) ell(0, 0, 3, 3, K(0x9AE0FF), K(0x60A8E0), M_RUBBER, 1); if (b >= 1) { float z = b >= 2 ? 1.5f : 1; for (int i = -1; i <= 1; i += 2) ell(i * 8.5f, 10, 2.8f * z, 4 * z, K(0xE8384F), K(0xA82038), M_RUBBER, 1); } if (a >= 1) for (int i = 0; i < 4; i++) { float x = i < 2 ? -9.f - i * 3 : 3.f + i * 3; line(x, 16, x, 21, 1.4f, K(0xE4ECFA), 0, 0.8f); ell(x, 16, 1.8f, 1.8f, K(BCOL[i]), K(BCOL[i]), 0, 0.7f); } if (a >= 4 || b >= 4) star(0, 9, 5, 5, 2.6f, K(0xF7C531), K(0xF7C531), 0, 1); (void)time;
}

// ---------------------------------------------------------------- balloons
static void knot(float r, Col c) { tri(0, r * 1.12f, r * 0.24f, r * 0.16f, c, dark(c, 0.3f), 0, 1.3f); }
static void bstring(float r, float wob) { float px = 0, py = r * 1.25f; for (int i = 1; i <= 4; i++) { float x = sinf(wob + i * 1.1f) * 2.2f, y = py + 4; line(px, py, x, y, 1.1f, K(0xFFFFFF, 0.75f)); px = x; py = y; } }
static void drawBalloon(int type, int mods, float r, float wob, float time, float hpf = 1, int seg = 4, float dir = 0) {
    float sw = sinf(time * 2.4f + wob) * 0.09f; Col c = K(BCOL[type]), lo = dark(c, 0.22f);
    Push base(at(0, 0, sw, 1, (mods & MOD_SNEAKY) ? 0.55f : 1));
    switch (type) {
    case B_RED: case B_BLUE: case B_GREEN: case B_YELLOW:
        bstring(r, time * 4 + wob); knot(r, c); put(S_BALLOON, M_RUBBER, 0, 0, r * 0.90f, r * 1.08f, c, lo, OW);
        if (type == B_BLUE) { box(0, r * 0.12f, r * 0.84f, r * 0.17f, r * 0.1f, K(0xFFFFFF, 0.9f), K(0xD8E8FF, 0.9f)); }
        if (type == B_GREEN) { static const float d[5][2] = {{0, 0.05f}, {-0.45f, 0.18f}, {0.45f, -0.12f}, {0.12f, -0.62f}, {-0.05f, 0.62f}}; for (auto& q : d) ell(q[0] * r, q[1] * r, r * 0.17f, r * 0.17f, K(0xEFFFE0, 0.95f), K(0xD8F8C0, 0.95f)); }
        if (type == B_YELLOW) star(r * 0.05f, r * 0.12f, r * 0.52f, 5, 2.7f, K(0xF07820), K(0xE85A20)); break;
    case B_PINK: bstring(r, time * 4 + wob); knot(r, c); put(S_HEART, M_RUBBER, 0, 0, r * 1.25f, r * 1.05f, c, lo, OW); break;
    case B_CONFETTI: { bstring(r, time * 4 + wob); knot(r, K(0xE0D8F0)); Prim& p = put(S_BALLOON, M_CLEAR, 0, 0, r * 0.95f, r * 1.1f, K(0xFFFFFF), K(0xE0D8F8), OW); p.seed = wob * 0.16f; } break;
    case B_WATER: knot(r, c); put(S_BALLOON, M_RUBBER, 0, r * 0.05f, r * (1.02f + sinf(time * 7 + wob) * 0.05f), r * (1.02f - sinf(time * 7 + wob) * 0.05f), K(0x78E4E8), K(0x2094B0), OW); { float l = sinf(time * 5 + wob) * 0.16f; pie(0, r * 0.12f, r * 0.80f, 1.15f, PI / 2 + l, K(0x0C5C90, 0.75f), K(0x0C5C90, 0.75f)); for (int i = -1; i <= 1; i++) ell(i * r * 0.4f, r * (0.42f + i * l * 0.5f), r * 0.24f, r * 0.13f, K(0x48C0DC), K(0x48C0DC));  // dark water sloshing in a clear skin
            ell(r * 0.3f, -r * 0.1f, r * 0.12f, r * 0.12f, K(0xFFFFFF, 0.7f), K(0xFFFFFF, 0.7f)); ell(r * 0.08f, r * 0.05f, r * 0.07f, r * 0.07f, K(0xFFFFFF, 0.7f), K(0xFFFFFF, 0.7f)); } break;
    case B_FOIL: { bstring(r, time * 4 + wob); Prim& p = star(0, 0, r * 1.28f, 5, 2.9f, K(0xE8EEFA), K(0x98A4BC), M_FOIL, OW); p.seed = wob; } break;
    case B_TWISTY: { Col d = K(0xF58A35), h = K(0xFFA858); float s = r / 20, l = sinf(time * 9 + wob) * 3 * s; auto tube = [&](float ax, float ay, float bx, float by, float w) { line(ax * s, ay * s, bx * s, by * s, w * s, d, M_RUBBER, OW); };
        tube(-10, 4, -10 + l, 16, 7); tube(9, 4, 9 - l, 16, 7); tube(-16, 2, -21, -8, 6); tube(-12, 3, 9, 3, 11); tube(-7, 5, -7 - l, 17, 7); tube(12, 5, 12 + l, 17, 7); tube(11, 1, 13, -8, 8); tube(9, -14, 3, -20, 7); tube(16, -14, 14, -23, 7); line(11 * s, -11 * s, 23 * s, -9 * s, 9 * s, h, M_RUBBER, OW); ell(15 * s, -12 * s, 1.7f * s, 2 * s, INK, INK); ell(27 * s, -10 * s, 2 * s, 2 * s, INK, INK); } break;
    case B_PINATA: { float s = r / 20; auto f = [&](Prim& p, float sd) { p.seed = sd; }; for (int i = 0; i < 4; i++) f(box((-12 + i * 7.5f) * s, 13 * s, 3 * s, 8 * s, 1, c, c, M_FRINGE, OW, sinf(time * 8 + wob + i * 2) * 0.2f), 0.4f); line(-18 * s, -2 * s, -23 * s, 6 * s, 4 * s, K(0xF7C531), M_PLUSH, 1.2f); f(box(-2 * s, 2 * s, 17 * s, 9.5f * s, 4 * s, c, c, M_FRINGE, OW), 0);
        f(box(13 * s, -8 * s, 6 * s, 10 * s, 3 * s, c, c, M_FRINGE, OW, 0.35f), 0.7f); f(box(20 * s, -13 * s, 8.5f * s, 5.5f * s, 3 * s, c, c, M_FRINGE, OW, 0.25f), 0.2f); f(tri(11 * s, -22 * s, 3 * s, 6.5f * s, c, c, M_FRINGE, OW, -0.2f), 0.9f); f(tri(17 * s, -22 * s, 3 * s, 6.5f * s, c, c, M_FRINGE, OW, 0.15f), 0.9f); eyes(19 * s, -14 * s, 0, 2.8f * s);
        if (hpf < 0.67f) line(-8 * s, -5 * s, 0, 5 * s, 2, INK); if (hpf < 0.34f) line(2 * s, -6 * s, 8 * s, 7 * s, 2, INK); } break;
    case B_WHOOPEE: { Push p(at(0, 0, dir - sw)); float s = r / 40, pf = 1 + sinf(time * 5 + wob) * 0.03f; trap(-44 * s, 0, 13 * s, 13 * s, 0.55f, K(0xD05070), K(0xA83858), M_RUBBER, OW, PI / 2 + PI); ell(0, 0, 38 * s * pf, 35 * s * pf, K(0xF0809C), K(0xC84868), M_RUBBER, 2.2f); ring(0, 0, 32 * s, 2.4f * s, K(0xFFD0DC, 0.9f)); Push q(at(0, 0, -dir)); text(0, -11 * s, "POOT", 13 * s, K(0xFFF0F4), 0, 1.4f, 1.6f); eyes(0, -20 * s, 7 * s, 4.5f * s); ring(0, 10 * s, 9 * s, 3 * s, K(0x8C2848), 1.1f, PI / 2); } break;
    case B_CASTLE: { float s = r / 58, w = sinf(time * 3 + wob) * 1.5f; box(0, 14 * s, 50 * s, 32 * s, 12 * s, K(0xF7C531), K(0xE09020), M_RUBBER, 2.2f); for (int i = 0; i < 5; i++) box((-40 + i * 20) * s, 16 * s, 3 * s, 29 * s, 3 * s, K(0xE8384F, 0.85f), K(0xB82840, 0.85f)); ell(0, 30 * s, 15 * s, 18 * s, K(0x502848), K(0x301830), 0, 1.6f);
        for (int i = 0; i < 4; i++) { float x = (-45 + i * 30) * s, h = (i == 0 || i == 3 ? 34.f : 26.f) * s; box(x + w, -14 * s, 10 * s, h, 9 * s, K(i % 2 ? 0x3D8BEA : 0xE8384F), K(i % 2 ? 0x2860B0 : 0xA82038), M_RUBBER, 2); tri(x + w * 2, -14 * s - h - 7 * s, 10 * s, 10 * s, K(0x4FB84A), K(0x348838), M_RUBBER, 1.8f); } eyes(0, -2 * s, 13 * s, 7 * s); } break;
    case B_SCREAMER: { Push p(at(0, 0, dir - sw)); float s = r / 30; for (int i = 6; i >= 0; i--) { float x = (14 - i * 11) * s, y = sinf(time * 16 - i * 0.9f + wob) * (2 + i * 1.5f) * s; ell(x, y, (15 - i * 1.4f) * s, (14 - i * 1.4f) * s, K(i % 2 ? 0x6C40C8 : 0xA078F0), K(0x4C2898), M_RUBBER, 2); } ell(24 * s, 0, 7 * s, 9 * s, K(0x281028), K(0x481838), 0, 1.4f); for (int i = -1; i <= 1; i += 2) { ell(12 * s, i * 8 * s, 4 * s, 4 * s, K(0xFFFFFF), K(0xFFFFFF), 0, 1.2f); ell(14 * s, i * 8 * s, 1.8f * s, 1.8f * s, K(0xE8384F), K(0xE8384F)); } } break;
    case B_FLOAT: { float s = r / 74, e = sinf(time * 2 + wob) * 0.12f; for (int i = 0; i < 5; i++) line((-44 + i * 22) * s, 30 * s, (-60 + i * 30) * s, 84 * s, 1.4f, K(0xFFFFFF, 0.5f)); for (int i = 0; i < 4; i++) ell((-38 + i * 25) * s, 44 * s, 11 * s, 18 * s, K(0x46A4E4), K(0x2C74B0), M_RUBBER, 2.2f); ell(-10 * s, 10 * s, 60 * s, 42 * s, K(0x6CC4F8), K(0x3084C4), M_RUBBER, 2.4f); ell(-14 * s, -4 * s, 34 * s, 16 * s, K(0xE8384F), K(0xB02038), M_PLASTIC, 1.8f); star(-14 * s, -4 * s, 12 * s, 5, 2.6f, K(0xF7C531), K(0xF7C531), 0, 1.2f);
        ell(44 * s, -14 * s, 32 * s, 31 * s, K(0x7CD0FF), K(0x3C94D4), M_RUBBER, 2.4f); ell(24 * s, -14 * s, 15 * s, 24 * s, K(0x4CA8E8), K(0x2C78B8), M_RUBBER, 2.2f, e); for (int i = 0; i < 4; i++) ell((68 + i * 5) * s, (2 + i * 11) * s, (10 - i * 1.4f) * s, (10 - i) * s, K(0x6CC4F8), K(0x3084C4), M_RUBBER, 1.8f); eyes(54 * s, -22 * s, 8 * s, 5.5f * s); tri(44 * s, -52 * s, 13 * s, 16 * s, K(0xF5679F), K(0xB83C74), M_PLASTIC, 2); ell(44 * s, -68 * s, 5 * s, 5 * s, K(0xF7C531), K(0xF7C531), M_RUBBER, 1.4f); } break;
    case B_BINGO: { Push p(at(0, 20, sinf(time * 3.2f) * (0.12f + (1 - hpf) * 0.15f))); float s = r / 46; Push q(at(0, -20, 0, s)); ell(0, 30, 34, 20, K(0x3D8BEA), K(0x2858A0), M_RUBBER, 2.2f); ell(0, 12, 32, 32, K(0xE8384F), K(0xB02038), M_RUBBER, 2.2f); for (int i = 0; i < 3; i++) ell(0, 6.f + i * 12, 4, 4, K(0xF7C531), K(0xF7C531), M_RUBBER, 1.2f); for (int i = 0; i < 7; i++) ell(-24.f + i * 8, -4, 7, 6, K(i % 2 ? 0xFFFFFF : 0xF7C531), K(0xE0D8E8), M_RUBBER, 1.3f);
        for (int i = -1; i <= 1; i += 2) { ell(i * 25.f, -28, 12, 13, K(0xF58A35), K(0xD06018), M_PLUSH, 2); ell(i * 21.f, -38, 9, 9, K(0xF58A35), K(0xD06018), M_PLUSH, 2); } ell(0, -26, 24, 24, K(0xFFF4EC), K(0xF0D0C0), M_RUBBER, 2.2f); for (int i = -1; i <= 1; i += 2) tri(i * 9.f, -36, 5, 9, K(0x3D8BEA), K(0x3D8BEA)); eyes(0, -31, 9, 5.5f); ell(0, -21, 6.5f, 6.5f, K(0xE8384F), K(0xB02038), M_RUBBER, 1.6f); if (seg <= 2) ell(0, -10, 10, 6, K(0x8C1830), K(0xE8384F), 0, 1.4f); else ring(0, -19, 14, 4, K(0xE8384F), 1.0f, PI / 2); tri(2, -56, 9, 12, K(0x4FB84A), K(0x348838), M_PLASTIC, 1.8f, 0.15f); ell(4, -68, 4.5f, 4.5f, K(0xFFFFFF), K(0xFFFFFF), M_PLUSH, 1.2f); } break;
    case B_ZEPPELINA: { float s = r / 60; Push q(at(0, 0, 0, s)); for (int i = -1; i <= 1; i += 2) tri(-58, i * 16.f, 14, 18, K(0x8A2C60), K(0x702050), M_PLASTIC, 2, -PI / 2 + i * 0.4f); ell(0, 0, 64, 34, K(0xE070A8), K(0x9C3470), M_RUBBER, 2.4f); for (int i = -1; i <= 1; i++) ring(-14.f + i * 16, 0, 33 - abs(i) * 2, 2, K(0xF8C0DC, 0.5f), 1.25f, PI); box(-4, 40, 24, 9, 5, K(0x6A3048), K(0x482030), M_WOOD, 2); for (int i = 0; i < 3; i++) ell(-18.f + i * 14, 40, 4, 4, K(0xFFE8A0), K(0xFFD060), 0, 1);
        for (int i = -1; i <= 1; i += 2) { ell(34 + i * 10.f, -6, 7, 8, K(0xFFFFFF), K(0xFFFFFF), 0, 1.4f); ell(36 + i * 10.f, -5, 3.4f, 4.4f, K(0x4C2898), K(0x4C2898)); box(34 + i * 10.f, -11, 8, 4, 3, K(0x8A2C60), K(0x8A2C60)); for (int k = 0; k < 3; k++) line(34 + i * 10.f + (k - 1) * 4, -15, 34 + i * 10.f + (k - 1) * 7, -20, 1.6f, INK); } put(S_HEART, M_RUBBER, 38, 12, 9, 7, K(0xE8203C), K(0xA81028), 1.3f, 0.1f); ell(6, -32, 34, 7, K(0x382038), K(0x281428), M_PLUSH, 1.8f, -0.08f); box(4, -42, 17, 11, 5, K(0x4C2C4C), K(0x281428), M_PLUSH, 1.8f, -0.08f); line(14, -46, 38, -62, 6, K(0xF7C531), M_PLUSH, 1.4f); } break;
    case B_INFLATO: { float s = r / 58 * (1 + sinf(time * 2) * 0.03f); Push q(at(0, 0, 0, s)); for (int i = -1; i <= 1; i += 2) { tri(i * 40.f, 14, 30, 44, K(0xB01830), K(0x501020), M_PLUSH, 2.2f, i * 0.5f); tri(i * 34.f, -38, 14, 24, K(0x3C2050), K(0x281038), M_PLUSH, 2, i * 0.55f); } put(S_BALLOON, M_RUBBER, 0, 0, 48, 54, K(0xC8B0E8), K(0x8460B0), 2.4f); pie(0, -10, 44, 0.75f, -PI / 2, K(0x201028), K(0x301840)); tri(0, -14, 14, 12, K(0x281430), K(0x301840), 0, 0, PI);
        for (int i = -1; i <= 1; i += 2) { ell(i * 16.f, -2, 9, 8, K(0xFFF080), K(0xF7C531), 0, 1.6f); ell(i * 15.f, -1, 3, 5, K(0xB01020), K(0xB01020)); line(i * 6.f, -12, i * 27.f, -18, 4.5f, K(0x201028)); } ell(0, 24, 20, 9, K(0x401020), K(0x801830), 0, 1.8f); for (int i = -1; i <= 1; i += 2) tri(i * 10.f, 24, 4, 8, K(0xFFFFFF), K(0xE8E0F0), 0, 1, PI); tri(-14, 52, 10, 8, K(0xE8384F), K(0xB02038), 0, 1.6f, PI / 2); tri(14, 52, 10, 8, K(0xE8384F), K(0xB02038), 0, 1.6f, -PI / 2); } break;
    case B_HELIUM: { float s = r / 70; Push q(at(0, 0, 0, s)); int sk = (4 - seg) & 3; trap(0, 52, 46, 20, 0.6f, K(0xB02038), K(0x801028), M_PLUSH, 2.2f); for (int i = 0; i < 6; i++) ell(-42.f + i * 17, 70, 10, 7, K(0xFFFFFF), K(0xE0D8E8), M_PLUSH, 1.3f);
        if (sk == 1) put(S_BALLOON, M_FOIL, 0, 0, 58, 62, K(0xE8EEFA), K(0x98A4BC), 2.6f); else if (sk == 2) { ell(0, 0, 50, 54, K(0x8C7CB8, 0.7f), K(0x6C5C98, 0.7f)); put(S_BALLOON, M_CLEAR, 0, 0, 58, 62, K(0xFFFFFF), K(0xE0D8F8), 2.6f); } else put(S_BALLOON, M_RUBBER, 0, 0, 58, 62, K(sk == 3 ? 0x78E4E8 : 0xE8384F), K(sk == 3 ? 0x2094B0 : 0xA01C38), 2.6f);
        trap(0, -62, 34, 13, 1.25f, K(0xFFE060), K(0xE09A20), M_FOIL, 2.2f); for (int i = 0; i < 5; i++) { tri(-34.f + i * 17, -82, 8, 11, K(0xFFE060), K(0xF7C531), M_PLASTIC, 1.8f); ell(-34.f + i * 17, -93, 4, 4, K(i % 2 ? 0x3D8BEA : 0xE8384F), K(i % 2 ? 0x2860B0 : 0xA82038), M_RUBBER, 1.2f); } eyes(0, -14, 19, 11); for (int i = -1; i <= 1; i += 2) line(i * 8.f, -32, i * 32.f, -38 + i * 0.f, 6, INK); for (int i = -1; i <= 1; i += 2) ell(i * 15.f, 16, 17, 7, K(0xF4F0FF), K(0xC8C0D8), M_PLUSH, 1.6f, i * 0.35f); ell(0, 30, 10, 7, K(0x401020), K(0x801830), 0, 1.4f); } break;
    }
    if (mods & MOD_SNEAKY) { ring(0, 0, r * 1.45f + 1, 4.4f, K(0x38203A, 0.45f)); Prim& p = ell(0, 0, r * 1.45f, r * 1.45f, K(0, 0), K(0, 0)); p.shape = S_RING; p.mat = M_DASH; p.p[0] = 1.3f * X.k; p.p[1] = 4; p.p[2] = isBlimp(type) ? 16.f : 8.f; p.c0 = p.c1 = K(0xFFFFFF, 0.95f); }
    if (mods & MOD_PATCH) { Push p(at(r * 0.35f, -r * 0.35f, 0.7f)); box(0, 0, r * 0.52f, r * 0.2f, r * 0.18f, K(0xF8D8A8), K(0xE8BC88), 0, 1.2f); box(0, 0, r * 0.16f, r * 0.15f, 1, K(0xFFF4DC), K(0xFFF4DC)); }
    if ((mods & MOD_TAPED) && (type == B_FOIL || type >= B_PINATA)) for (int i = 0; i < 2; i++) box(0, 0, r * 0.95f, r * 0.13f, 1, K(0xA8B0BC), K(0x808896), 0, 1.2f, i ? 0.7f : -0.7f);
}

// ---------------------------------------------------------------- the cake: slices go as you lose
static void drawCake(float x, float y, float f, float time, float hurtT) {
    Push p(at(x + (hurtT > 0 ? sinf(time * 60) * 3 : 0), y)); shadow(3, 8, 48, 46); ell(0, 0, 44, 44, K(0xFFFFFF), K(0xD8DCEC), M_PLASTIC, 2); ring(0, 0, 40, 1.5f, K(0x9CC8F0));
    int n = (int)ceilf(f * 8 - 0.001f);
    for (int i = 0; i < n; i++) { float an = -PI / 2 + (i + 0.5f) * TAU / 8; pie(1, 4, 33, PI / 8, an, K(0xE8B878), K(0xC89050), 0, 1.4f); }
    for (int i = 0; i < n; i++) { float an = -PI / 2 + (i + 0.5f) * TAU / 8; pie(0, 0, 33, PI / 8 - 0.02f, an, K(0xFFC8D8), K(0xF898B8), M_PLASTIC); ell(cosf(an) * 26, sinf(an) * 26, 4.4f, 4.4f, K(0xFFFFFF), K(0xF0E0F0), M_RUBBER, 1); ell(cosf(an) * 26, sinf(an) * 26 - 1, 2.3f, 2.3f, K(0xE8384F), K(0xB02038), M_RUBBER); line(cosf(an + 0.15f) * 16, sinf(an + 0.15f) * 16, cosf(an + 0.15f) * 16 + 2, sinf(an + 0.15f) * 16 + 2, 1.8f, K(BCOL[i % 4 + 1])); }
    if (n == 0) for (int i = 0; i < 9; i++) ell(sinf(i * 2.4f) * 20, cosf(i * 3.1f) * 18, 2, 1.6f, K(0xE8B878), K(0xC89050));
    if (n > 0) { box(0, -5, 4, 10, 2, K(0x9AE0FF), K(0x5CA8E8), M_PLASTIC, 1.3f); text(0, -9, "8", 8, K(0xFFFFFF), 0, 1.3f); glow(0, -20, 15 + sinf(time * 13) * 1.5f, K(0xFFC060)); tri(sinf(time * 9) * 0.6f, -20, 3, 6, K(0xFFF0A0), K(0xFF9030), 0, 0.8f); }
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
static void tree(float x, float y, float r, int c = 0x4C9C58) { shadow(x + 4, y + 7, r * 1.05f, r); for (int i = 0; i < 5; i++) { float a = i * TAU / 5 + x; ell(x + cosf(a) * r * 0.5f, y + sinf(a) * r * 0.5f, r * 0.62f, r * 0.62f, K(c), dark(K(c), 0.25f), M_PLUSH, OW); } ell(x, y, r * 0.75f, r * 0.75f, light(K(c), 0.18f), K(c), M_PLUSH); }
static void house(const Blob& b, int roof) { boxShadow(b.x + 5, b.y + 8, b.a, b.b, 3); box(b.x, b.y, b.a, b.b, 3, K(roof), dark(K(roof), 0.25f), M_PLASTIC, OW); box(b.x, b.y + b.b * 0.5f, b.a, b.b * 0.5f, 2, dark(K(roof), 0.12f), dark(K(roof), 0.35f)); line(b.x - b.a, b.y, b.x + b.a, b.y, 2.5f, light(K(roof), 0.3f)); box(b.x + b.a * 0.5f, b.y - b.b * 0.45f, 5, 5, 1, K(0x9C5848), K(0x74403C), M_PLASTIC, 1.2f); }
static void crate(const Blob& b, int c, const char* label = 0) { boxShadow(b.x + 5, b.y + 8, b.a, b.b, 4); box(b.x, b.y, b.a, b.b, 4, K(c), dark(K(c), 0.25f), M_WOOD, OW); line(b.x - b.a, b.y - b.b * 0.35f, b.x + b.a, b.y - b.b * 0.35f, 2, dark(K(c), 0.45f)); if (label) text(b.x, b.y, label, 10, dark(K(c), 0.6f), 0, 1.2f); }
static void pool(const std::vector<Blob>& w, Col rim, float rw, Col a, Col b) {
    for (auto& q : w) if (q.kind == 0) ell(q.x + 3, q.y + 6, q.a + rw, q.a + rw, K(0x201028, 0.3f), K(0x201028, 0.3f)); else box(q.x + 3, q.y + 6, q.a + rw, q.b + rw, 26, K(0x201028, 0.3f), K(0x201028, 0.3f));
    for (int pass = 0; pass < 3; pass++) for (auto& q : w) { float g = pass == 0 ? rw + OW : pass == 1 ? rw : 0; Col c0 = pass == 0 ? INK : pass == 1 ? rim : a, c1 = pass == 0 ? INK : pass == 1 ? dark(rim, 0.15f) : b; int m = pass == 2 ? M_WATER : M_FLAT; if (q.kind == 0) ell(q.x, q.y, q.a + g, q.a + g, c0, c1, m); else box(q.x, q.y, q.a + g, q.b + g, 22 + g, c0, c1, m); }
}
static void drawMapGround(float time) {
    const MapDef& m = MD[G.map]; auto full = [&](int mat, int a, int b) { box(500, 360, 500, 360, 0, K(a), K(b), mat); };
    switch (G.map) {
    case 0: full(M_RUG, 0x86B98C, 0x9ACB98); for (int i = 0; i < 4; i++) { bool v = i & 1; box(i == 1 ? 992.f : i == 3 ? 8.f : 500, i == 0 ? 8.f : i == 2 ? 712.f : 360, v ? 8.f : 500, v ? 360.f : 8, 0, K(0xE0A050), K(0xD08C40), M_RUG); }
        for (int i = 0; i < 40; i++) { box(12.f + i * 25, 8, 6, 3, 1, K(0xB84848), K(0xB84848)); box(12.f + i * 25, 712, 6, 3, 1, K(0xB84848), K(0xB84848)); }
        for (int i = 0; i < 26; i++) { float x = 40 + fmodf(i * 377.7f, 920), y = 40 + fmodf(i * 211.3f, 640); if (distToPath(x, y) > 40) { ell(x, y, 4, 4, K(i % 2 ? 0xF7E27A : 0xF8B8C8), K(0xF0E0E0)); ell(x, y, 1.6f, 1.6f, K(0xFFFFFF), K(0xFFFFFF)); } }
        pool(m.water, K(0xE8DCB0), 6, K(0x5CB4DC), K(0x7CCCE8)); strip(0, 25, K(0xF0EAD4), K(0xF0EAD4), M_RUG); strip(0, 21, K(0x757C90), K(0x7F869A), M_RUG); across(0, 34, 20, 1e9f, [](float) { box(0, 0, 8, 1.6f, 1, K(0xF7E9A0), K(0xF7E9A0)); });
        house(m.solid[0], 0xD86858); house(m.solid[1], 0x5C8CC8); house(m.solid[2], 0xE0A848); tree(930, 610, 28); tree(60, 480, 22); break;
    case 1: full(M_COUNTER, 0x7CA878, 0x92B884); box(500, 360, 497, 357, 0, K(0, 0), K(0, 0), 0, 7).co = K(0x9C6C44);
        for (int i = 0; i < 9; i++) { float x = 70 + fmodf(i * 331.3f, 860), y = 60 + fmodf(i * 187.7f, 600); Prim& p = ell(x, y, 60, 34, K(0x6C9C6C, 0.5f), K(0x6C9C6C, 0.5f)); p.soft = 16; }
        pool(m.water, K(0xC8B48C), 7, K(0x4CA4CC), K(0x6CBCDC)); strip(0, 23, K(0xA08C74), K(0xA89478), M_DIRT); across(0, 15, 4, 1e9f, [](float s) { Prim& p = box(0, 0, 3.4f, 18, 1, K(0x8C6040), K(0x6C4830), M_WOOD, 0.8f); p.seed = fmodf(s, 7); });
        for (int sd = -1; sd <= 1; sd += 2) for (int i = 0; i + 4 < (int)G.path[0].x.size(); i += 4) { float x = G.path[0].x[i], y = G.path[0].y[i], x2 = G.path[0].x[i + 4], y2 = G.path[0].y[i + 4], a = atan2f(y2 - y, x2 - x); if (offPic(x, y)) continue; line(x - sinf(a) * 11 * sd, y + cosf(a) * 11 * sd, x2 - sinf(a) * 11 * sd, y2 + cosf(a) * 11 * sd, 3.4f, K(0xB8C2D4), 0, 0); }
        house(m.solid[0], 0xC85848); text(m.solid[0].x, m.solid[0].y + 8, "STATION", 8, K(0xFFF0D8), 0, 1.3f); house(m.solid[1], 0x7868B8); tree(950, 640, 30, 0x3C8850); tree(360, 680, 20, 0x5CA850); tree(60, 480, 24, 0x3C8850); break;
    case 2: full(M_LAWN, 0x74AC58, 0x8CC468); strip(0, 25, K(0x5C8844), K(0x5C8844), 0); strip(0, 21, K(0xC09C70), K(0xD4B488), M_DIRT);
        for (int i = 0; i < 40; i++) { float x = 20 + fmodf(i * 377.7f, 960), y = 20 + fmodf(i * 211.3f, 690); if (distToPath(x, y) > 34) { for (int k = 0; k < 5; k++) ell(x + cosf(k * TAU / 5) * 2.8f, y + sinf(k * TAU / 5) * 2.8f, 1.9f, 1.9f, K(0xFFFFFF), K(0xF0F0FF)); ell(x, y, 1.7f, 1.7f, K(0xF7C531), K(0xF7C531)); } }
        pool(m.water, K(0xF07888), 13, K(0x4CB8E0), K(0x74D0EC)); tree(60, 70, 54); tree(940, 610, 58); tree(945, 60, 34, 0x6CB050); { auto& s = m.solid[2]; boxShadow(s.x + 4, s.y + 6, s.a, s.b, 4); box(s.x, s.y, s.a, s.b, 5, K(0x4888C8), K(0x346498), M_PLASTIC, OW); box(s.x, s.y, s.a - 7, s.b - 7, 3, K(0xF0D8A0), K(0xE0C080), M_DIRT); trap(s.x - 20, s.y, 9, 8, 1.3f, K(0xE8384F), K(0xB02038), M_PLASTIC, 1.4f); } break;
    case 3: full(M_COUNTER, 0xDCD0BC, 0xCCBCA4); for (int k = 0; k < 2; k++) strip(k, 25, K(0xF8F0E4), K(0xF8F0E4), 0); for (int k = 0; k < 2; k++) strip(k, 21, K(0xF4E4DC), K(0xD8787C), M_GINGHAM); { auto& w = m.water[0]; boxShadow(w.x, w.y + 3, w.a + 20, w.b + 20, 24, 0.3f); box(w.x, w.y, w.a + 16, w.b + 16, 26, K(0xD8DEE8), K(0xA8B2C4), M_PLASTIC, OW); box(w.x, w.y, w.a, w.b, 18, K(0x5CB0D0), K(0x7CC8E0), M_WATER); line(w.x, w.y - w.b - 22, w.x, w.y - w.b + 30, 13, K(0xC4CCDC), M_PLASTIC, OW); }
        shadow(434, 98, 56, 54); line(480, 110, 545, 135, 12, K(0x383040), M_PLASTIC, OW); ell(430, 90, 52, 52, K(0x4C4858), K(0x302C3C), M_PLASTIC, OW); ell(430, 90, 42, 42, K(0x3C3848), K(0x2C2838)); ell(425, 88, 22, 18, K(0xFFFFFF), K(0xF0F0F0), 0, 1); ell(427, 88, 8, 8, K(0xF7B830), K(0xF09820), M_RUBBER);
        shadow(634, 88, 42, 40); ring(664, 80, 17, 8, K(0x3D8BEA), 4, 0, OW); ell(630, 80, 37, 37, K(0x5CA0F0), K(0x3878C8), M_PLASTIC, OW); ell(630, 80, 28, 28, K(0x6C4030), K(0x8C5840)); { auto& s = m.solid[2]; boxShadow(s.x + 4, s.y + 7, s.a, s.b, 12); box(s.x, s.y, s.a, s.b, 14, K(0xE86858), K(0xB84440), M_PLASTIC, OW); for (int i = -1; i <= 1; i += 2) { box(s.x + i * 14.f, s.y, 7, 48, 3, K(0x382838), K(0x201820), 0, 1); box(s.x + i * 14.f, s.y, 4, 40, 2, K(0xE8B878), K(0xC89050), M_DIRT); } }
        { auto& s = m.solid[3]; boxShadow(s.x + 3, s.y + 5, s.a, s.b, 6); box(s.x, s.y, s.a, s.b, 8, K(0xD8A868), K(0xB88448), M_WOOD, OW); for (int i = 0; i < 4; i++) ell(s.x - 26 + i * 15, s.y, 9, 11, K(0xF06050), K(0xC83838), M_RUBBER, 1.2f); } shadow(63, 206, 34, 32); ell(60, 200, 32, 31, K(0xE84848), K(0xA82038), M_RUBBER, OW); line(60, 192, 66, 178, 4, K(0x6C4830)); ell(76, 178, 10, 5, K(0x4FB84A), K(0x348838), 0, 1, -0.4f); break;
    case 4: full(M_COUNTER, 0xF0F0F4, 0xDCE0EA); { auto& w = m.water[0]; box(w.x, w.y, w.a + 8, w.b + 8, 90, K(0xB8C4D8), K(0xD0D8E8), 0, OW); box(w.x, w.y, w.a, w.b, 84, K(0x58BCD8), K(0x84D4E4), M_WATER); } strip(0, 24, K(0xDDF4FA), K(0xDDF4FA), 0); strip(0, 21, K(0xF4FBFF), K(0xE0F2FA), M_FOAM);
        for (auto& l : m.land) if (l.kind) { boxShadow(l.x + 3, l.y + 7, l.a, l.b, 16, 0.3f); box(l.x, l.y, l.a, l.b, 16, K(0xF0A8B8), K(0xDC8CA0), M_PLUSH, OW); for (float x = -l.a + 16; x < l.a - 8; x += 22) for (float y = -l.b + 14; y < l.b - 6; y += 20) ell(l.x + x, l.y + y, 4, 4, K(0xFFD0DC), K(0xF8B8C8)); } else { shadow(l.x + 3, l.y + 6, l.a, l.a, 0.25f); ell(l.x, l.y, l.a, l.a, K(0x9CD8B0), K(0x74B890), M_PLASTIC, OW); ell(l.x, l.y, l.a - 8, l.a - 8, K(0xB4E8C4), K(0x94D0A8), M_PLASTIC); }
        ell(940, 675, 30, 30, K(0xC4CCDC), K(0x949EB4), M_PLASTIC, OW); star(940, 675, 24, 8, 3, K(0xE8384F), K(0xB02038), M_PLASTIC, 1.4f); for (int i = 0; i < 26; i++) { float t = time * 0.12f + i * 0.21f; ell(60 + fmodf(i * 331.3f, 880) + sinf(t * 6) * 8, 60 + fmodf(i * 187.7f, 600), 4.f + i % 4, 4.f + i % 4, K(0xFFFFFF, 0.35f), K(0xFFFFFF, 0.15f), 0, 0.8f).co = K(0xFFFFFF, 0.7f); } break;
    case 5: full(M_ATTIC, 0x74584C, 0x5C443E); for (int k = 0; k < 2; k++) { strip(k, 25, K(0xC09448), K(0xA87C38), M_PLUSH); strip(k, 20, K(k ? 0x487898 : 0xA04450), K(k ? 0x406C8C : 0x903C48), M_RUG); } for (int k = 0; k < 2; k++) across(k, 44, 24, 1e9f, [](float) { star(0, 0, 8, 4, 2.6f, K(0xE8C878, 0.8f), K(0xE8C878, 0.8f)); });
        crate(m.solid[0], 0xB88858, "TOYS"); crate(m.solid[1], 0xA87850, "XMAS"); crate(m.solid[2], 0x8C6048); crate(m.solid[3], 0x9C6C50, "OLD TV"); shadow(74, 648, 40, 38); ell(70, 640, 38, 38, K(0xF0E0B0), K(0xC8A868), M_PLUSH, OW); ell(70, 640, 14, 14, K(0xFFF8D8), K(0xFFE8A0)); shadow(944, 78, 40, 38); ell(940, 70, 38, 38, K(0x5CA8D8), K(0x3878B0), M_RUBBER, OW); ell(930, 62, 14, 10, K(0x74C070), K(0x58A058)); ell(952, 84, 11, 13, K(0x74C070), K(0x58A058));
        for (int i = 3; i < 5; i++) { auto& s = m.solid[i + 3]; shadow(s.x + 3, s.y + 6, 27, 25); ell(s.x, s.y, 25, 25, K(i == 3 ? 0xD8D0C8 : 0xC85858), K(i == 3 ? 0xA8A098 : 0x983C40), M_PLASTIC, OW); ring(s.x, s.y, 17, 2, K(0x584048, 0.6f)); } glow(500, 360, 420, K(0xFFD890, 0.20f)); glow(70, 640, 190, K(0xFFE8A0, 0.25f)); break;
    }
}
static void drawMapOver() {  // the tunnel hides what runs through it
    const MapDef& m = MD[G.map]; if (m.tun1 <= 0) return; float L = G.path[0].len, a = m.tun0 * L, b = m.tun1 * L;
    for (int pass = 0; pass < 3; pass++) { Col c = pass == 0 ? INK : pass == 1 ? K(0x8C8478) : K(0xA8A090); float w = pass == 0 ? 37 : pass == 1 ? 35.f : 20; strip(0, w, c, c, pass ? M_DIRT : 0, a + 10, b - 10); }
    for (int i = 0; i < 6; i++) { float x, y; pathAt(0, lerpf(a + 26, b - 26, i / 5.0f), x, y); ell(x + sinf(i * 2.f) * 16, y + cosf(i * 3.f) * 12, 9, 7, K(0x6CA060), K(0x4C8048), M_PLUSH, 1.2f); }
}

// ---------------------------------------------------------------- shots and effects
static void drawProj(const Proj& p, float time) {
    Push at0(at(p.x, p.y, p.a + PI / 2)); int a = G.tw[p.src].up[0], b = G.tw[p.src].up[1];
    switch (p.kind) {
    case PK_DART: { float s = p.s.r > 6 ? 1.7f : p.s.pierce >= 10 ? 1.35f : 1; Push q(at(0, 0, 0, s)); line(0, 7, 0, -5, 2.2f, K(a >= 3 ? 0xC9D2E0 : 0xD8A868), 0, 1); tri(0, -8, 2.6f, 4, K(0xEFF4FF), K(0xB8C4DA), 0, 1); tri(0, 7, 3.4f, 3, K(0xE8384F), K(0xE8384F), 0, 1); } break;
    case PK_TACK: ell(0, 3, 3.6f, 1.8f, K(0xE8384F), K(0xB02038), 0, 1); tri(0, -2, 1.5f, 5, K(0xEFF4FF), K(0xC9D2E0), 0, 0.9f); break;
    case PK_BLADE: tri(0, 0, 4.5f, 9, K(0xFFFFFF), K(0xA8C0E8), 0, 1.2f); break;
    case PK_YOYO: { Push z(at(0, 0, time * 18)); Col c = K(a >= 2 ? 0x484858 : b >= 3 ? 0xF7C531 : 0xE8384F); ell(0, 0, p.s.r * 0.72f, p.s.r * 0.72f, c, dark(c, 0.25f), M_PLASTIC, OW); star(0, 0, p.s.r * 0.42f, 5, 2.7f, K(0xFFFFFF), K(0xFFFFFF)); } break;
    case PK_SHELL: case PK_BOMBLET: case PK_DROP: { float s = p.kind == PK_BOMBLET ? 0.65f : p.kind == PK_DROP ? 0.9f + p.life * 1.2f : 1; Push q(at(0, 0, 0, s)); ell(0, 0, 7.5f, 7.5f, K(b >= 3 ? 0x58A06C : 0xD83048), K(b >= 3 ? 0x346848 : 0x901830), M_RUBBER, 1.5f); line(0, 7, 2, 12, 1.8f, K(0x6CA050)); glow(2, 13, 8, K(0xFFC040)); } break;
    case PK_GLUE: ell(0, 0, 6, 7.5f, K(a >= 2 ? 0xB8E880 : 0xFFF6D8), K(a >= 2 ? 0x7CC848 : 0xE8D8A8), M_RUBBER, 1.3f); break;
    case PK_PELLET: ell(0, 0, 3.6f, 4.6f, K(0xFFF0A0), K(0xF7C531), M_RUBBER, 1.2f); break;
    case PK_TORPEDO: case PK_ROCKET: box(0, 0, 4, 9, 3.5f, K(0xF07070), K(0xB83040), M_PLASTIC, 1.3f); tri(0, 9, 6, 3.5f, K(0xF7C531), K(0xE09A20), 0, 1); glow(0, 14, 9, K(p.kind == PK_ROCKET ? 0xFFA040 : 0xFFFFFF, 0.8f)); break;
    case PK_PIN: line(0, 5, 0, -5, 1.6f, K(0xE4ECFA), 0, 1); ell(0, 5, 2.4f, 2.4f, K(BCOL[p.src % 5]), K(BCOL[p.src % 5]), 0, 1); break;
    case PK_BOLT: glow(0, 0, 15, K(0xD090FF, 0.8f)); star(0, 0, 6.5f, 4, 2.4f, K(0xFFFFFF), K(0xE0B0FF), 0, 0, time * 9); break;
    case PK_FIREBALL: glow(0, 0, 18, K(0xFF8030, 0.8f)); ell(0, 0, 6, 7.5f, K(0xFFE080), K(0xF06020), 0, 1); break;
    case PK_FLAME: { float k = 1 - p.life / p.life0; glow(0, 0, 10 + k * 14, mixc(K(0xFFE070), K(0xF03818, 0.7f), k)); } break;
    case PK_WALL: for (int i = 0; i < 7; i++) { float x = sinf(i * 2.4f) * p.r * 0.7f, y = cosf(i * 1.9f) * p.r * 0.5f, h = (9 + sinf(time * 14 + i * 2) * 4) * (p.r / 32) * tmin(1.f, p.life * 2); Push q(at(x, y, -(p.a + PI / 2))); glow(0, 0, h * 1.7f, K(0xFF7020, 0.5f)); tri(0, -h * 0.5f, h * 0.45f, h, K(0xFFE070), K(0xF05020)); } break;
    case PK_BRICK: { float k = tmin(1.f, (p.life0 - p.life) / 0.3f), al = tmin(1.f, p.life); float ox = lerpf(p.ox - p.x, 0, k), oy = lerpf(p.oy - p.y, 0, k) - sinf(k * PI) * 26; Push q(at(0, 0, -(p.a + PI / 2))); Push r(at(ox, oy, 0, 1, al)); int n = tclamp((p.pierce + 2) / 3, 1, 7); static const int bc[] = {0xE8384F, 0xF7C531, 0x4FB84A, 0x3D8BEA, 0xF58A35};
        for (int i = 0; i < n; i++) { Col c = a >= 2 && i % 2 == 0 ? K(0xC9D2E0) : K(bc[(i + (int)(p.a * 9)) % 5]); Push z(at(sinf(i * 2.4f + p.a) * 7.5f * (i > 0), cosf(i * 1.7f + p.a) * 6 * (i > 0), i * 1.1f + p.a)); box(0, 0, 5.2f, 3.6f, 0.8f, c, dark(c, 0.2f), M_PLASTIC, 1.2f); if (a >= 3) tri(0, 0, 2, 3.6f, K(0xFFFFFF), K(0xB8C4DA), 0, 0.8f); else { ell(-2, 0, 1.4f, 1.4f, light(c, 0.4f), c); ell(2, 0, 1.4f, 1.4f, light(c, 0.4f), c); } } } break;
    case PK_REXDART: line(0, 4, 0, -4, 2.4f, K(0xF7E27A), 0, 1); break;
    case PK_LASER: { Col c = K(a >= 4 ? 0xFFE060 : a >= 2 ? 0xFF70FF : 0xFF5040); line(0, 10, 0, -10, a >= 3 ? 7.f : 5, fade(c, 0.4f)); line(0, 9, 0, -9, a >= 3 ? 3.4f : 2.4f, light(c, 0.6f)); } break;
    case PK_MARBLE: ell(0, 0, 5.2f, 5.2f, K(0x9AE0FF), K(0x3D8BEA), M_RUBBER, 1.3f); break;
    }
}
static void drawFx(const Fx& f) {
    float k = f.t / f.life;
    switch (f.kind) {
    case FX_POP: { float r = f.a * (0.55f + k * 0.6f); star(f.x, f.y, r * 1.1f, 8, 3.4f, fade(K(0xFFFFFF), 1 - k), fade(light(f.c, 0.3f), 1 - k), 0, 0, f.x); } break;
    case FX_BIT: box(f.x, f.y, 3, 1.8f, 0.5f, fade(f.c, 1 - k), fade(f.c, 1 - k), 0, 0, f.a + f.t * 9); break;
    case FX_BOOM: { float r = f.a * (0.5f + 0.5f * sqrtf(k)); glow(f.x, f.y, r * 1.35f, fade(f.c, 1 - k)); star(f.x, f.y, r * 0.95f, 11, 4.5f, fade(K(0xFFF4C0), 0.9f * (1 - k)), fade(f.c, 0.9f * (1 - k)), 0, 0, f.y); ring(f.x, f.y, r, 3 * (1 - k) + 0.5f, fade(K(0xFFFFFF), 1 - k)); } break;
    case FX_TEXT: text(f.x, f.y, f.txt, 11, fade(f.c, tmin(1.f, 2 - 2 * k)), 0, 1.4f, 1.6f); break;
    case FX_RING: ring(f.x, f.y, f.a * sqrtf(k), 9 * (1 - k) + 1, fade(f.c, 1 - k)); break;
    case FX_SNOW: for (int i = 0; i < 12; i++) { float a = i * 2.4f + f.y, r = f.a * sqrtf((i + 1) / 12.0f) * (0.6f + 0.4f * k); star(f.x + cosf(a) * r, f.y + sinf(a) * r, 5, 6, 3, fade(f.c, 1 - k), fade(f.c, 1 - k), 0, 0, k * 2); } ring(f.x, f.y, f.a * (0.7f + 0.3f * k), 3, fade(f.c, 0.5f * (1 - k))); break;
    case FX_TRACER: line(f.x, f.y, f.vx, f.vy, 3.4f * (1 - k) + 0.4f, fade(f.c, 0.8f * (1 - k))); break;
    case FX_BOLT: { float px = f.x, py = f.y; for (int i = 1; i <= 5; i++) { float t = i / 5.0f, j = i < 5 ? 9.f : 0, x = lerpf(f.x, f.vx, t) + sinf(i * 7 + f.x + f.t * 90) * j, y = lerpf(f.y, f.vy, t) + cosf(i * 5 + f.y + f.t * 90) * j; line(px, py, x, y, 6, fade(f.c, 0.35f * (1 - k))); line(px, py, x, y, 2, fade(K(0xFFFFFF), 1 - k)); px = x; py = y; } } break;
    case FX_TINK: star(f.x, f.y - k * 8, 11 * (1 - k) + 2, 4, 2.3f, K(0xFFFFFF, 1 - k), K(0xD8E4FF, 1 - k), 0, 0, 0.3f); break;
    case FX_SPLAT: for (int i = 0; i < 7; i++) { float a = i * TAU / 7 + f.x; ell(f.x + cosf(a) * f.a * 0.6f * sqrtf(k), f.y + sinf(a) * f.a * 0.6f * sqrtf(k), 6 * (1 - k) + 1, 5 * (1 - k) + 1, fade(f.c, 1 - k), fade(f.c, 1 - k)); } break;
    case FX_PUFF: for (int i = 0; i < 9; i++) { float a = i * TAU / 9; ell(f.x + cosf(a) * f.a * k, f.y + sinf(a) * f.a * k * 0.7f, 18 * (1 - k), 18 * (1 - k), fade(f.c, 0.8f * (1 - k)), fade(f.c, 0.8f * (1 - k))); } break;
    }
}
static void drawWorld(float time, int sel, bool ranges) {
    float sx = G.shake > 0 ? sinf(time * 71) * G.shake * 5 : 0, sy = G.shake > 0 ? cosf(time * 57) * G.shake * 5 : 0; Push sh(at(sx, sy));
    drawMapGround(time); const MapDef& m = MD[G.map]; drawCake(m.cakeX, m.cakeY, (float)G.cake / G.cakeMax, time, G.leakT);
    if (ranges && sel >= 0) { Tower& t = G.tw[sel]; if (t.s.range < 1000 && t.type != T_LEMON) { ell(t.x, t.y, t.s.range, t.s.range, K(0xFFFFFF, 0.16f), K(0xFFFFFF, 0.16f)); ring(t.x, t.y, t.s.range, 2, K(0xFFFFFF, 0.7f)); } }
    for (auto& p : G.pr) if (p.kind == PK_BRICK || p.kind == PK_WALL) drawProj(p, time);
    static std::vector<int> ord; ord.resize(G.tw.size()); for (size_t i = 0; i < ord.size(); i++) ord[i] = (int)i; std::sort(ord.begin(), ord.end(), [](int a, int b) { return G.tw[a].y < G.tw[b].y; });
    for (int i : ord) { Tower& t = G.tw[i]; if (!t.alive) continue; Push p(at(t.x, t.y)); if (i == sel) ring(0, 0, TD[t.type].r + 7, 3, K(0xFFE060)); drawTower(t.type, t.up[0], t.up[1], t.ang, t.kick, time, t.lv, (float)i); if (t.stun > 0) for (int k = 0; k < 3; k++) { float a = time * 5 + k * TAU / 3; star(cosf(a) * 15, -16 + sinf(a) * 5, 5, 5, 2.6f, K(0xFFE060), K(0xF7C531), 0, 1); } }
    // back of the queue first, so the leaders draw on top; blimps above the small ones
    ord.resize(G.b.size()); for (size_t i = 0; i < ord.size(); i++) ord[i] = (int)i; std::sort(ord.begin(), ord.end(), [](int a, int b) { bool x = isBlimp(G.b[a].type), y = isBlimp(G.b[b].type); return x != y ? !x : G.b[a].s < G.b[b].s; });
    for (int i : ord) {
        Balloon& b = G.b[i]; if (b.dead || b.hidden) continue; float r = BD[b.type].r, x2, y2; pathAt(b.path, b.s + 8, x2, y2); float bx, by; pathAt(b.path, b.s, bx, by); Push p(at(b.x, b.y));
        shadow(3, r * 0.9f + 4, r * 0.8f, r * 0.42f, 0.22f); drawBalloon(b.type, b.mods, r, b.wob, time, b.hp / b.maxHp, b.seg, atan2f(y2 - by, x2 - bx));
        if (b.glueT > 0) { Col c = K(b.dotT > 0 ? 0xA8E068 : 0xFFF6D8, 0.92f); for (int k = 0; k < 3; k++) ell((k - 1) * r * 0.45f, r * (0.62f + 0.12f * (k % 2)), r * 0.22f, r * 0.34f, c, c, 0, 0.9f); }
        if (b.slowT > 0 || b.stunT > 0) { if (b.slowT > 0) for (int k = 0; k < 3; k++) star(cosf(k * 2.1f + time) * r * 0.9f, sinf(k * 2.1f + time) * r * 0.9f, 4, 6, 3, K(0xFFFFFF), K(0xC8E8FF), 0, 0.7f); if (b.stunT > 0 && !isBlimp(b.type)) ell(0, 0, r * 1.05f, r * 1.12f, K(0xA8DCFF, 0.35f), K(0xD8F0FF, 0.5f)); }
        if (isBlimp(b.type) && !isBoss(b.type) && b.hp < b.maxHp) { box(0, -r - 10, 24, 3.5f, 3, K(0x38203A), K(0x38203A), 0, 1); float f = b.hp / b.maxHp; box(-23 * (1 - f), -r - 10, 23 * f, 2.5f, 2, K(0x7CE070), K(0x48B048)); }
    }
    drawMapOver();
    for (auto& t : G.tw) if (t.alive && t.type == T_YOYO && t.up[0] >= 3) for (int k = 0; k < (t.up[0] >= 4 ? 3 : 1); k++) for (int j = 0; j < t.s.shots; j++) { float x, y; orbitPos(t, k, j, x, y); line(t.x, t.y, x, y, 1.2f, K(0xFFFFFF, 0.5f)); Push p(at(x, y, time * 15)); Col c = K(k == 0 ? 0xE8384F : k == 1 ? 0x3D8BEA : 0xF7C531); ell(0, 0, t.s.r * 0.72f, t.s.r * 0.72f, c, dark(c, 0.25f), M_PLASTIC, OW); star(0, 0, t.s.r * 0.4f, 5, 2.7f, K(0xFFFFFF), K(0xFFFFFF)); }
    for (auto& p : G.pr) { if (p.kind == PK_BRICK || p.kind == PK_WALL || p.src < 0) continue; if (p.kind == PK_YOYO) line(p.ox, p.oy, p.x, p.y, 1.2f, K(0xFFFFFF, 0.6f)); drawProj(p, time); }
    for (auto& t : G.tw) if (t.alive && t.type == T_PLANE) { bool up = t.px != 0 || t.py != 0; float x = up ? t.px : t.x, y = up ? t.py : t.y; shadow(x + 12, y + 26, 14, 10, 0.2f); Push p(at(x, y)); drawPlane(t.up[0], t.up[1], t.ang, time); }
    for (auto& f : G.fx) drawFx(f);
    if (G.map == 5) for (int i = 0; i < 4; i++) glow(i & 1 ? 1000.f : 0, i & 2 ? 720.f : 0, 430, K(0x100818, 0.55f));
    if (G.sugarT > 0) box(500, 360, 498, 358, 0, K(0xFF80C0, 0.06f), K(0xFFE060, 0.06f), 0, 0);
}

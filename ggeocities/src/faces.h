// faces.h - a face kit: 18 pairs of eyes, 24 mouths, 7 noses, brows and cheeks that go with each other, so there are thousands of faces. clip7.h puts them on things, the "with a face" arrangements put them on every motif.
#pragma once
#include "clip6.h"

enum { FE_PIE, FE_BLACK, FE_LASH, FE_LID, FE_THIN, FE_ANGRY, FE_SLEEP, FE_BAGS, FE_SPIRAL, FE_STAR, FE_HEART, FE_SMILEY, FE_X, FE_GOOGLY, FE_HAPPY, FE_BUTTON, FE_SLIT, FE_RINGS, FE_COUNT };
enum { FM_SMILE, FM_GRIN, FM_LAUGH, FM_LIPS, FM_LIPSOPEN, FM_WAVY, FM_FROWN, FM_SHOUT, FM_FANGS, FM_TONGUE, FM_BUCK, FM_MAW, FM_BEAK, FM_MUSTACHE, FM_TUSKS, FM_TENTACLES, FM_CAT, FM_DRIP, FM_WHISTLE, FM_GAP, FM_ZIP, FM_SMALL, FM_SMIRK, FM_GUM, FM_COUNT };
enum { FN_NONE, FN_BUTTON, FN_CURVE, FN_LONG, FN_PIG, FN_TRIANGLE, FN_CLOWN, FN_COUNT };
struct FaceK { int eye, mouth, nose, brow, cheek; };
static FaceK faceOf(int s) { auto h = [&](int n, int m) { return (int)(hash2(s, n, 77) % (u32)m); }; FaceK f = { h(1, FE_COUNT), h(2, FM_COUNT), h(3, FN_COUNT), h(4, 7), h(5, 6) }; if (f.mouth == FM_BEAK) f.nose = FN_NONE; if (f.eye == FE_ANGRY || f.eye == FE_HAPPY || f.eye == FE_LASH) f.brow = 0; if (f.nose == FN_LONG && f.mouth == FM_MUSTACHE) f.nose = FN_CURVE; return f; }
static const u32 FINK = 0x181014;

static void faceEye(G& g, int k, float X, float Y, int dir, float t, bool shut) {   // local x points away from the nose
    g.push(); g.mv(X, Y); g.sc((float)dir, 1); const float lx = 2.6f * W(t) * dir;
    if (shut && k != FE_SLEEP && k != FE_X && k != FE_HAPPY && k != FE_STAR && k != FE_HEART) { g.ln("M-11 2Q0 9 11 2", 3, FINK); g.pop(); return; }
    switch (k) {
    case FE_PIE: case FE_LASH: g.p(pEll(0, 0, 13, 20), 0xFFFFFF); g.flat(pEll(lx * 1.3f, 3, 8, 13), FINK); g.flat(poly4({ lx * 1.3f, 3 }, { lx * 1.3f + 9.f * dir, -6 }, { lx * 1.3f + 10.f * dir, 2 }, { lx * 1.3f, 3 }), 0xFFFFFF); if (k == FE_LASH) g.ln("M4 -19L8 -30M9 -15L17 -24M12 -9L22 -14", 2.4f, FINK); break;
    case FE_BLACK: g.flat(pEll(0, 0, 11, 19), FINK); g.flat(poly4({ lx, 2 }, { 12.f * dir, -9 }, { 12.f * dir, 0 }, { lx, 2 }), 0xFFFFFF); break;
    case FE_LID: { Path p = arcp(0, -2, 13, 17, 0, .5f); g.p(p, 0xFFFFFF); g.flat(arcp(lx, -2, 7, 11, 0, .5f), FINK); g.ln("M-15 -2H15", 3.4f, FINK); g.ln("M-10 -10Q0 -16 10 -10", 2, FINK); break; }
    case FE_THIN: g.p(pEll(0, -2, 8, 24), 0xFFFFFF); g.flat(pEll(lx * .7f, 4, 5, 15), FINK); g.flat(pEll(lx * .7f - 1.5f, -4, 1.6f, 3), 0xFFFFFF); break;
    case FE_ANGRY: g.p("M-13 -1L13 -15V7Q2 19 -12 10Z", 0xFFFFFF); g.flat(pEll(-3 + lx, 4, 6, 7.5f), FINK); g.flat(pEll(-5 + lx, 2, 1.8f, 2), 0xFFFFFF); g.ln("M-15 -3L14 -18", 4, FINK); break;
    case FE_SLEEP: g.ln("M-12 0Q0 11 12 0", 3, FINK); g.ln("M-6 6L-8 13M1 7V15M8 5L11 12", 2, FINK); break;
    case FE_BAGS: for (int i = 2; i >= 0; i--) { Path p = arcp(0, -4 + i * 6.f, 12 - i * .6f, 12, 0, .5f); g.p(p, 0xE8D8D0); } g.p(pEll(0, -6, 12, 9), 0xFFFFFF); g.flat(pEll(lx, -6, 4, 4.4f), FINK); g.ln("M-14 -12Q0 -20 14 -11", 2.4f, FINK); break;
    case FE_SPIRAL: g.p(pEll(0, 0, 15, 15), 0xFFFFFF); g.ln(bow(40, [&](float q) { return V2{ 12 * q * cosf(TAU * (q * 2.4f + t)), 12 * q * sinf(TAU * (q * 2.4f + t)) }; }), 2.6f, FINK); break;
    case FE_STAR: g.p(pStar(0, 0, 5, 16 + 2 * W(t * 2), 7.5f, TAU * .02f * W(t)), 0xF8D030); break;
    case FE_HEART: { At a(g, 0, 0, 0, 1 + .12f * W(t * 2), 1 + .12f * W(t * 2)); g.p("M0 15L-14 1Q-18 -13 -7 -13Q-1 -13 0 -7Q1 -13 7 -13Q18 -13 14 1Z", 0xF03048); break; }
    case FE_SMILEY: g.flat(pEll(0, 0, 6.5f, 15), FINK); break;
    case FE_X: g.ln("M-9 -10L9 10M9 -10L-9 10", 4.4f, FINK); break;
    case FE_GOOGLY: { const float r = dir > 0 ? 17.f : 12.f; g.p(pEll(0, 0, r, r), 0xFFFFFF); const float a = TAU * (t + (dir > 0 ? .3f : 0)); g.flat(pEll((r - 8) * cosf(a), (r - 8) * .8f * sinf(a) + 1, 6, 6), FINK); break; }
    case FE_HAPPY: g.ln("M-12 6Q0 -16 12 6", 4, FINK); break;
    case FE_BUTTON: g.p(pEll(0, 0, 13, 13), 0x3878D8); g.ln(pEll(0, 0, 9, 9), 1.4f, 0x183878); for (int i = 0; i < 4; i++) g.flat(pEll(i & 1 ? 3.f : -3.f, i & 2 ? 3.f : -3.f, 1.7f, 1.7f), FINK); break;
    case FE_SLIT: g.p(pEll(0, 0, 14, 13), 0xF0D838); g.flat(pEll(lx, 0, 2.6f, 11), FINK); break;
    default: g.p(pEll(0, 0, 15, 17), 0xFFFFFF); g.flat(pEll(lx, 0, 10, 12), 0x30A0A8); g.flat(pEll(lx, 0, 5.6f, 7), FINK); g.flat(pEll(lx - 3, -5, 2.6f, 3), 0xFFFFFF);
    }
    g.pop();
}
static void faceMouth(G& g, int k, float t) {   // around 50, 73
    const float o = .5f + .5f * W(t); const char* const BIG = "M25 62Q50 67 75 62Q73 89 50 90Q27 89 25 62Z"; const u32 red = 0xE84058, tong = 0xF07088, wt = 0xFFFFFF; auto ticks = [&] { g.ln("M21 64Q22 59 27 59M79 64Q78 59 73 59", 2.4f, FINK); };
    switch (k) {
    case FM_SMILE: g.ln("M26 65Q50 91 74 65", 3.4f, FINK); ticks(); break;
    case FM_GRIN: g.p(BIG, wt); g.ln("M29 75Q50 80 71 75", 1.8f, FINK); for (int i = 0; i < 5; i++) g.ln(seg(34.f + i * 8, 64, 35.5f + i * 7.3f, 87 - fabsf(i - 2.f) * 2), 1.8f, FINK); ticks(); break;
    case FM_LAUGH: { At a(g, 50, 63, 0, 1, .82f + .22f * o); g.p(BIG, 0x701828); g.flat(pEll(50, 84, 14, 7), tong); g.flat(svg("M30 65Q50 69 70 65L68 72Q50 75 32 72Z"), wt); } ticks(); break;
    case FM_LIPS: g.p("M26 72Q40 60 50 67Q60 60 74 72Q60 87 50 87Q40 87 26 72Z", red); g.ln("M28 72Q42 76 50 73Q58 76 72 72", 2.2f, 0x701828); g.flat(pEll(42, 69, 4, 1.6f), 0xFFB0C0); break;
    case FM_LIPSOPEN: { At a(g, 50, 74, 0, 1, .75f + .35f * o); g.p("M26 73Q38 56 50 64Q62 56 74 73Q62 92 50 92Q38 92 26 73Z", red); g.flat(svg("M33 73Q50 64 67 73Q50 84 33 73Z"), 0x501020); g.flat(svg("M40 70Q50 66 60 70L58 73H42Z"), wt); break; }
    case FM_WAVY: g.ln(bow(24, [&](float q) { return V2{ 27 + 46 * q, 74 + 4.5f * W(q * 2.5f + t) }; }), 3.4f, FINK); break;
    case FM_FROWN: g.ln("M28 82Q50 60 72 82", 3.4f, FINK); g.ln("M44 88H56", 2.2f, FINK); break;
    case FM_SHOUT: g.p(pEll(50, 75, 11 + 4 * o, 10 + 7 * o), 0x501020); g.flat(pEll(50, 80 + 5 * o, 7 + 2 * o, 4), tong); g.flat(pRect(43, 66 - 5 * o, 14, 4, 1.5f), wt); break;
    case FM_FANGS: g.p(BIG, 0x501020); g.flat(svg("M29 65L37 66L33 80ZM63 66L71 65L67 80Z"), wt); g.flat(pEll(50, 84, 11, 4), tong); ticks(); break;
    case FM_TONGUE: { g.ln("M26 66Q50 82 74 66", 3.4f, FINK); ticks(); At a(g, 58, 74, .03f * W(t)); g.p("M50 74Q58 77 67 72Q71 96 59 97Q49 96 50 74Z", tong); g.ln("M59 77L60 90", 1.8f, 0xB03050); break; }
    case FM_BUCK: g.ln("M27 67Q50 78 73 67", 3.2f, FINK); g.p("M39 73H49.500V89Q44 91 40 88Z", wt); g.p("M50.500 73H61L60 88Q56 91 50.500 89Z", wt); ticks(); break;
    case FM_MAW: { g.p(pEll(50, 75, 27, 15 + 3 * o), 0x58A040); g.flat(pEll(50, 75, 22, 11 + 3 * o), 0x401018); for (int i = 0; i < 6; i++) { const float x = 31.f + i * 7.6f, e = (11 + 3 * o) * sqrtf(std::max(.05f, 1 - (x - 50) * (x - 50) / 484)); g.flat(poly4({ x - 3.6f, 75 - e }, { x + 3.6f, 75 - e }, { x, 75 - e * .2f }, { x, 75 - e * .2f }), wt); g.flat(poly4({ x - 3.6f, 75 + e }, { x + 3.6f, 75 + e }, { x, 75 + e * .25f }, { x, 75 + e * .25f }), wt); } break; }
    case FM_BEAK: g.p("M32 72Q50 78 68 72L50 90Z", 0xE08018); { At a(g, 50, 70, 0, 1, 1 + .1f * o); g.p("M26 72Q36 58 50 50Q64 58 74 72Q50 80 26 72Z", 0xF8B028); } g.ln("M45 61L46 64M55 61L54 64", 2.2f, FINK); break;
    case FM_MUSTACHE: g.ln("M40 82Q50 89 60 82", 3, FINK); g.p("M50 66Q40 58 32 68Q26 74 18 68Q22 82 36 80Q46 78 50 72Q54 78 64 80Q78 82 82 68Q74 74 68 68Q60 58 50 66Z", 0x402418); break;
    case FM_TUSKS: g.ln("M24 74Q50 66 76 74", 3.4f, FINK); MIR g.p("M12 74Q11 56 18 50Q25 60 22 75Z", 0xF8F0D0); g.ln("M40 84Q50 80 60 84", 2.4f, FINK); break;
    case FM_TENTACLES: for (int i = 0; i < 5; i++) g.p(stroke(bow(12, [&](float q) { return V2{ 34 + i * 8.f + (i - 2) * 4 * q + 4 * q * W(q + t + i * .2f), 64 + 32 * q }; }), 7), i & 1 ? 0x9050C0 : 0x7038A0); break;
    case FM_CAT: g.ln("M30 68Q34 82 50 70Q66 82 70 68", 3.4f, FINK); g.ln("M22 70L4 66M22 76L5 80M78 70L96 66M78 76L95 80", 2, FINK); break;
    case FM_DRIP: { g.p("M27 64Q50 72 73 64Q72 80 50 80Q28 80 27 64Z", 0x501020); const float d = 4 * o; Path p = svg("M38 72Q50 76 64 70L65 82Q64 86 62 82L60 90Q57 95 55 88L52 84L49 92Q45 97 44 90L42 82Q38 82 38 72Z"); for (auto& v : p.c[0]) if (v.y > 84) v.y += d; g.p(p, tong); ticks(); break; }
    case FM_WHISTLE: g.p(pEll(54, 76, 6, 7), 0xF0A0A0); g.flat(pEll(54, 76, 3, 3.6f), FINK); { const float q = fractf(t * 2); g.ln(seg(66 + 16 * q, 70 - 10 * q, 66 + 16 * q, 60 - 10 * q), 2.2f, FINK); g.flat(pEll(64 + 16 * q, 71 - 10 * q, 3.4f, 2.6f), FINK); } break;
    case FM_GAP: g.p(BIG, 0x401018); for (int i = 0; i < 3; i++) g.flat(pRect(33.f + i * 13, 65.5f, 8, 8 + (i & 1) * 2.f, 2), wt); g.flat(pRect(40, 80, 7, 8, 2), wt); g.flat(pRect(54, 80, 8, 8, 2), wt); ticks(); break;
    case FM_ZIP: g.r(25, 70, 50, 8, 0xB0B8C0, 2); for (int i = 0; i < 8; i++) g.flat(pRect(28.f + i * 5.8f, 71.5f, 2.4f, 5), FINK); g.r(26 + 40 * o, 67, 7, 16, 0xF0B820, 2); break;
    case FM_SMALL: g.ln("M43 73Q50 79 57 73", 3, FINK); break;
    case FM_SMIRK: g.ln("M32 78Q58 84 74 64", 3.4f, FINK); g.ln("M69 61Q76 60 78 66", 2.4f, FINK); g.p("M54 79L62 75L60 84Z", wt); break;
    default: { const float r = 4 + 11 * sat(t * 1.15f); g.ln("M38 73H62", 3, FINK); if (t < .9f) { g.p(pEll(52, 75, r, r), 0xF898D0); g.flat(pEll(52 - r * .35f, 75 - r * .4f, r * .24f, r * .24f), wt); } else g.p(pStar(52, 75, 9, 16, 8), 0xF898D0); }
    }
}
static void faceAt(G& g, float x, float y, float s, const FaceK& f, float t) {   // s is how wide the face is
    g.push(); g.mv(x, y); g.sc(s / 74, s / 74); g.mv(-50, -52); const bool shut = blinkAt(t); const u32 wt = 0xFFFFFF;
    if (f.cheek == 1) MIR g.flat(pEll(33, 62, 8, 5), 0xF89088); if (f.cheek == 2) MIR { g.flat(pEll(30, 60, 1.6f, 1.6f), 0xA05028); g.flat(pEll(36, 62, 1.6f, 1.6f), 0xA05028); g.flat(pEll(32, 66, 1.6f, 1.6f), 0xA05028); }
    for (int d = -1; d < 2; d += 2) faceEye(g, f.eye, 50 + d * 17.f, 33, d, t, shut);
    switch (f.brow) { case 1: g.ln("M22 11Q32 3 42 9M58 9Q68 3 78 11", 3, FINK); break; case 2: MIR g.p("M8 11L11 5L14 9L18 3L21 8L26 4L26 12Q18 9 9 15Z", 0x402418); break; case 3: g.ln("M24 6L43 14M76 6L57 14", 4, FINK); break; case 4: g.ln("M22 12H42M58 7Q68 -2 78 7", 3.4f, FINK); break; }
    if (f.mouth == FM_SHOUT || f.mouth == FM_TENTACLES || f.nose != FN_LONG) faceMouth(g, f.mouth, t); else { g.push(); g.mv(0, 5); faceMouth(g, f.mouth, t); g.pop(); }
    switch (f.nose) { case FN_BUTTON: g.p(pEll(50, 52, 6.5f, 4.6f), FINK); g.flat(pEll(48, 50.5f, 2, 1.2f), wt); break; case FN_CURVE: g.ln("M46 47Q56 47 55 54Q51 60 46 56", 2.8f, FINK); break; case FN_LONG: g.ln("M47 30L44 56Q40 64 47 65Q50 68 53 65Q60 64 56 56", 2.8f, FINK); break; case FN_PIG: g.p(pEll(50, 53, 11, 7.5f), 0xF89CB0); g.flat(pEll(46, 53, 2, 3.4f), 0x802840); g.flat(pEll(54, 53, 2, 3.4f), 0x802840); break; case FN_TRIANGLE: g.p("M43 48H57L50 57Z", 0xF06080); break; case FN_CLOWN: g.p(pEll(50, 52, 8, 8), 0xF03038); g.flat(pEll(47, 49, 2.4f, 2), wt); break; }
    g.pop();
}
// gloves, shoes and noodles in between; a body goes in front of it
static void noodle(G& g, float t, float bw = 27, float top = 42, float bot = 70) {
    for (int s = -1; s < 2; s += 2) { const float w = s > 0 ? W(t * 2) : 0, hx = 50 + s * 43.f, hy = s > 0 ? 24 + 5 * w : 62.f; const Path a = bow(12, [&](float q) { const float u = 1 - q; return V2{ u * u * (50 + s * (bw - 6)) + 2 * u * q * (50 + s * (s > 0 ? 44.f : 50.f)) + q * q * hx, u * u * top + 2 * u * q * (s > 0 ? 50.f : 46.f) + q * q * hy }; }); g.ln(a, 4, FINK); { At b(g, hx, hy, s > 0 ? .06f * w : .5f, (float)s); g.p(pRect(hx - 7, hy - 7, 13, 12, 5), 0xFFFFFF); for (int i = 0; i < 3; i++) g.p(pRect(hx - 7.5f + i * 4.6f, hy - 14 + (i == 1 ? -1.5f : 0), 4.2f, 10, 2), 0xFFFFFF); g.flat(pRect(hx - 5, hy - 6, 10, 5), 0xFFFFFF); g.p(pEll(hx - 7, hy - 2, 2.6f, 4.4f), 0xFFFFFF); }
        const float k = W(t * 2 + (s > 0 ? .5f : 0)), fx = 50 + s * 16.f, fy = 92 - 3 * std::max(0.f, k); g.ln(bow(8, [&](float q) { return V2{ mixf(50 + s * 10.f, fx, q) + s * 3 * sinf(q * 3.14159f), mixf(bot, fy, q) }; }), 4, FINK); g.p(pEll(fx + s * 5, fy + 2, 11, 5.6f), 0xE83838); g.flat(pEll(fx + s * 1, fy, 3.4f, 1.6f), 0xFFC0B0); }
}

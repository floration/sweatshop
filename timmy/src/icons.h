#pragma once
// Included by ui.h: the little pictures for relics, vows, lost causes and hero powers. Cut card like everything else. About 44 across.
static void purse(bool full) { rosette(0, 9, 14, K(0xB07844), K(0x5C3420), 11); tri(0, -3, 9, 7, K(0xB07844), K(0x6C4028), M_PLEAT, 1.3f, PI); hem(0, -9, 8, 2.4f, 9, 2.4f, K(0xC89058), K(0x8C5C34), 0.9f); ell(0, -9, 7.4f, 2.8f, INK, INK); box(0, -2.4f, 5.4f, 1.6f, 0.6f, K(0xE04030), K(0x901C1C), 0, 0.9f); if (full) { gold(-3, -12, 4.4f); gold(5, -10, 3.8f); gold(17, 17, 3.8f); } else hole(1, 11, 3, 4, 0.3f, rgb(0x5C2820), rgb(0x34141C)); }
static void coffin(float x, float y, float s, float rot, bool open) { Push p(at(x, y, rot, s)); const Col a = K(0xC08850), b = K(0x74482C); for (int k = 0; k < 2; k++) { const float g = k * 2.4f; trap(0, -10 + g * 0.3f, 9.6f - g, 6 - g * 0.5f, 0.62f, k ? light(a, 0.10f) : a, b, k ? M_FOLD : 0, k ? 0.8f : 1.5f); trap(0, 7.6f - g * 0.3f, 9.6f - g, 12 - g * 0.8f, 0.66f, k ? light(a, 0.10f) : a, b, k ? M_FOLD : 0, k ? 0.8f : 1.5f, PI); } if (open) ell(0, 1, 6, 13, INK, INK); else { holeBox(0, 0, 1.3f, 7); holeBox(0, -2, 4, 1.3f); } }
static void relicArt(int r, float time) {
    const Col goldc = K(0xFFCC40), brass = K(0xD89838);
    switch (r) {
    case R_PURSE: purse(true); break;
    case R_COFFINS: for (int i = 0; i < 3; i++) coffin(i == 1 ? 3.f : i == 2 ? -2.f : 0, 13.f - i * 13, 0.66f, PI / 2 + (i - 1) * 0.06f, false); break;
    case R_STONE: box(-1, 11, 19, 6, 1, K(0xA8A0BC), K(0x5C5470), M_PLEAT, 1.5f); box(-1, 5.4f, 19, 1.6f, 0.4f, K(0xD8D0E8), K(0xA8A0BC), 0, 1); { Push p(at(2, -5, 0.35f)); tri(5, 0, 5.4f, 14, K(0xF4F8FF), K(0x90A4C4), M_FOLD, 1.4f, PI / 2); box(-11, 0, 2, 6, 0.4f, goldc, brass, M_FOLD, 1.2f); box(-17, 0, 5, 2.6f, 0.8f, K(0xC83830), K(0x701C1C), M_PLEAT, 1.2f); } for (int i = 0; i < 3; i++) holeStar(9.f + i * 4, 2.f - i * 5, 2, 4, 2.4f, (float)i); break;
    case R_EYE: for (int i = -3; i <= 3; i++) blade(i * 6.f, -12.f + fabsf((float)i) * 2, 2.4f, 7, i * 0.28f, K(0x4C4468), 1); for (int i = -1; i <= 1; i += 2) tri(i * 17.f, 0, 7, 6, K(0x4C4468), K(0x241E38), M_FOLD, 1.4f, i * PI / 2); ell(0, 0, 17, 12, K(0x4C4468), K(0x241E38), 0, 1.5f); hole(0, 0, 13, 9.4f, 0, rgb(0xFFF0A0), rgb(0xF08020)); blade(0, 0, 3, 8.4f, 0, INK, 0); tri(0, 4, 3, 5, INK, INK, 0, 0, PI); break;
    case R_PLATE: hem(0, 8, 20, 7, 15, 3, goldc, brass, 1); ell(0, 8, 20, 7.4f, goldc, K(0x8C5C1C), M_PLEAT, 1.2f); ell(0, 7, 13, 4.4f, K(0x5C3414), K(0x34200C)); for (int i = 0; i < 4; i++) gold(-8.f + i * 5.4f, 4.f - (i & 1) * 4, 4.2f); gold(0, -14, 4); for (int i = -1; i <= 1; i++) line(i * 4.f, -7, i * 4.f, -4, 1, rgb(0xFFE8A0)); break;
    case R_SCALES: box(0, 0, 1.8f, 15, 0.4f, goldc, brass, M_FOLD, 1.2f); box(0, 17, 10, 3, 0.8f, goldc, brass, M_PLEAT, 1.3f); line(-16, -8, 16, -16, 2.8f, goldc, 0, 1.2f); pin(0, -12, 2); for (int i = -1; i <= 1; i += 2) { const float y = i < 0 ? 7.f : -2.f, t0 = i < 0 ? -8.f : -16.f; for (int k = -1; k <= 1; k += 2) line(i * 16.f, t0, i * 16.f + k * 6, y, 0.9f, rgb(0xFFF0D0)); if (i < 0) gold(-16, y - 2, 4); pie(i * 16.f, y, 8.4f, PI / 2, PI, goldc, K(0xA8640C), M_PLEAT, 1.2f); } break;
    case R_STORIES: { Push p(at(0, 4, 0, 1.05f)); heroPic(H_MARROW, 5, time); } break;
    default: for (int i = 0; i < 3; i++) { static const int c[] = {0xC83C34, 0x409458, 0x7858B0}; const float y = 14.f - i * 9, x = i == 1 ? 2.f : i == 2 ? -3.f : 0; box(x + 1.5f, y, 17, 3.2f, 0, rgb(0xFFF0D0), rgb(0xD0B890), M_PLEAT, 1); box(x, y - 3.4f, 18, 1.2f, 0.4f, K(c[i]), dark(K(c[i]), 0.3f), 0, 1); box(x, y + 3.4f, 18, 1.2f, 0.4f, K(c[i]), dark(K(c[i]), 0.3f), 0, 1); box(x - 17, y, 2.2f, 4.6f, 1.2f, K(c[i]), dark(K(c[i]), 0.4f), M_FOLD, 1); } candle(-5, -10, 8, 3, time); break;
    }
}
static void cross(float r) { Push p(at(0, 0, -PI / 4)); box(0, 0, r * 1.3f, 2.9f, 0.4f, K(0xF03828), K(0xA01818), 0, 1.5f); }  // one strip of red card pasted across
static void brokenBell() { hem(0, 11, 14, 1.6f, 9, 2.6f, K(0xFFCC58), K(0xC88430), 1); trap(0, 0, 14, 12, 0.42f, K(0xF0B040), K(0x9C5C20), M_PLEAT, 1.6f); ell(0, -12, 6, 4, K(0xF0B040), K(0xB87428), 0, 1.3f); ell(0, 15, 4, 3.6f, K(0xB87428), K(0x74441C), 0, 1.2f); static const float q[5][2] = {{3, -14}, {-3, -6}, {5, 1}, {-1, 7}, {2, 13}}; for (int i = 0; i < 4; i++) line(q[i][0], q[i][1], q[i + 1][0], q[i + 1][1], 2.8f - i * 0.3f, INK); }
static void vowArt(int v, float time) {
    static const int none[3] = {0, 0, 0}; const Col bone = rgb(0xFFEED0), red = K(0xE83020);
    switch (v) {
    case V_INFLATE: for (int i = 0; i < 3; i++) for (int k = 0; k <= i; k++) gold(-13.f + i * 13, 14.f - k * 7, 6); line(-15, 2, 7, -14, 3.4f, red, 0, 1.2f); blade(12, -17, 5.4f, 6, 0.95f, red, 1.2f); break;
    case V_TAX: coin(4, 11, 15); boneHand(6, -5, 1.6f, PI + 0.4f); line(12, -18, 9, -11, 6, K(0x54203C), 0, 1.3f); break;
    case V_NOSELL: gold(0, 0, 14); ring(0, 0, 10, 1.4f, K(0xB87C10)); cross(16); break;
    case V_POOR: purse(false); gold(16, 17, 3.6f); break;
    case V_RICH: coffin(0, 1, 1.12f, 0, true); coin(0, 5, 8); break;
    case V_FLESH: { Push p(at(2, 3, 0, 0.95f)); drawFull(T_RANG, none, -PI / 2, 0, time, 1, 0, true, false, false); } break;
    case V_IRON: { Push p(at(0, 1, 0, 1.1f)); drawFull(T_CANNON, none, -PI / 2, 0, time, 1, 0, true, false, false); } break;
    case V_LOTS: for (int i = 0; i < 5; i++) { static const float h[] = {15, 19, 7, 17, 13}; Push p(at(i * 4.f - 8, 12, (i - 2) * 0.2f)); box(0, -h[i] * 0.8f, 2, h[i] * 0.8f, 0.4f, i == 2 ? red : K(0xFFE0A0), i == 2 ? dark(red, 0.4f) : K(0xC89C58), M_FOLD, 1.1f); hole(0, -h[i] * 1.4f, 0.8f, 0.8f); } { Push p(at(0, 13)); trap(0, 1, 13, 7, 0.7f, K(0xB07844), K(0x5C3420), M_PLEAT, 1.4f, PI); } break;
    case V_ONE: { Push p(at(-7, 4, 0, 0.95f)); drawFull(T_DART, none, -PI / 2, 0, time, 1, 0, true, false, false); } text(13, -16, "1", 24, K(0xFFE8A0), 0, 1.5f, 2); break;
    case V_STUNT: for (int i = 0; i < 4; i++) { const float x = -15.f + i * 10, y = 9.f - i * 5; if (i < 3) { rosette(x, y, 5, K(0xF04838), K(0x9C1C1C), 9); hole(x, y, 1.6f, 1.6f); } else ell(x, y, 5, 5, rgb(0x5C4450), rgb(0x34222C), 0, 1.3f); } { Push p(at(15, -6)); cross(8); } break;
    case V_ALONE: { Push p(at(0, 4, 0, 1.05f, 0.45f)); heroPic(H_MARROW, 1, time); } cross(16); break;
    case V_SMALL: { Push p(at(0, 1, 0, 0.42f)); drawCamp(0, 0, 1, time, 0); } break;
    case V_SHORT: glow(-2, 0, 24, rgb(0xFFE0A0, 0.5f)); hole(-2, 0, 15, 15, 0, rgb(0xFFF8D8), rgb(0xFFD070)); ell(5, -4, 13, 13, rgb(0x34203C), rgb(0x241430), 0, 1); for (int i = 0; i < 3; i++) holeStar(10.f + i * 4 - (i & 1) * 12, -10.f + i * 9, 2.8f, 4, 2.4f); break;
    case V_GLASS: candle(0, 17, 17, 6, time); break;
    case V_TOLL: glow(0, 0, 24, rgb(0xE02010, 0.6f)); ring(0, 0, 19, 3, red, 4, 0, 1); skull(0, -1, 13); break;
    case V_FAST: for (int i = 0; i < 3; i++) tri(-15.f - (i & 1) * 2, -9.f + i * 9, 1.7f, 7, bone, dark(bone, 0.2f), 0, 0.9f, -PI / 2); { Push p(at(5, -2, 0.35f, 1.15f)); drawBalloon(B_RED, 0, BD[B_RED].r, 1, time); } break;
    case V_HIDE: { Push p(at(2, 0, 0, 0.27f)); drawBalloon(B_WHALE, MOD_ARMOR, BD[B_WHALE].r, 1, time); } break;
    case V_PLAGUE: { Push p(at(-7, 12, 0, 0.72f)); drawBalloon(B_GREEN, MOD_REGROW, BD[B_GREEN].r, 1, time); } { Push p(at(6, -8, 0, 0.72f)); drawBalloon(B_PINK, MOD_CURSE, BD[B_PINK].r, 2, time); } break;
    case V_RUSH: brokenBell(); break;
    default: { Push p(at(0, -7, 0, 0.95f)); drawBalloon(B_BLUE, 0, BD[B_BLUE].r, 1, time); } for (int i = 0; i < 2; i++) ring(0, 6.f + i * 4, 2.4f, 1.4f, bone, 4, 0, 0.7f); trap(0, 17, 10, 5.4f, 0.7f, K(0xB0A8C8), K(0x544C70), M_PLEAT, 1.4f); break;
    }
}
// The Lost Causes give nothing, so theirs is a picture of the trouble.
static void causeArt(int m) {
    auto bal =[](int t, float x, float y, float r, float tilt = 0) { Push p(at(x, y, tilt, r / BD[t].r)); drawBalloon(t, 0, BD[t].r, x * 0.1f, g_t); };
    switch (m) {
    case LC_NAILS: for (int i = 0; i < 3; i++) { Push p(at(-17.f + i * 17, i == 1 ? -3.f : 3.f, (i - 1) * 0.2f)); tri(0, 5, 4.4f, 24, K(0xE0D8F0), K(0x7C7094), M_FOLD, 1.4f, PI); hem(0, -20, 6, 2, 9, 2.4f, K(0xC4BCD8), K(0x9890B0), 0.9f); ell(0, -20, 7.4f, 3.4f, K(0xE0D8F0), K(0x9890B0), M_PLEAT, 1.2f); } break;
    case LC_CANDLE: { Push p(at(0, 6, 0, 1.55f)); vowArt(V_GLASS, g_t); } break;
    case LC_BLUNT: { Push p(at(0, 0, 0.7f)); box(0, -10, 6.5f, 17, 0.6f, K(0xE0E4F4), K(0x8890AC), M_FOLD, 1.5f); for (int i = 0; i < 3; i++) tri(6.5f - (i & 1) * 13, -20.f + i * 9, 3.4f, 4, INK, INK, 0, 0, i & 1 ? PI / 2 : -PI / 2); tri(3, -27, 7, 5, INK, INK, 0, 0, 0.5f); box(0, 9, 13, 3, 0.8f, K(0xFFCC48), K(0xB87820), M_PLEAT, 1.4f); box(0, 20, 4, 9, 0.8f, K(0xD04034), K(0x741C1C), M_FOLD, 1.4f); for (int i = 0; i < 2; i++) hole(0, 16.f + i * 7, 1.2f, 1.2f); rosette(0, 31, 4.6f, K(0xFFCC48), K(0xB87820), 8); } break;
    case LC_STAMPEDE: for (int i = 0; i < 6; i++) tri(-27.f + (i * 7) % 11, -25.f + i * 10, 1.8f, 8, rgb(0xFFEED0), rgb(0xD0B890), 0, 1, -PI / 2); bal(B_GREEN, -8, 15, 11, 0.35f); bal(B_YELLOW, -2, -15, 12, 0.35f); bal(B_RED, 17, 1, 14, 0.35f); break;
    case LC_TWICE: bal(B_FOGHORN, 10, -11, 21); bal(B_FOGHORN, -9, 11, 23); break;
    case LC_FAST: { Push p(at(-13, 11, 0, 1.1f)); vowArt(V_POOR, g_t); } { Push p(at(14, -13, 0, 1.0f)); vowArt(V_RUSH, g_t); } break;
    case LC_COURT: for (int i = 1; i < 7; i++) { const float a = i * TAU / 6 - PI / 2; bal(B_FOGHORN + i, cosf(a) * 25, sinf(a) * 25, 12); } bal(B_FOGHORN, 0, 0, 13); break;
    default: glow(0, 0, 46, rgb(0xFF4018, 0.6f)); skull(0, -2, 29); eyes(0, -1, 10.2f, 6); break;
    }
}
static void abilityIcon(int hk, int key) {  // bright, about 30 wide
    const Col w = rgb(0xFFF8E8), v = rgb(0xFFDCA8);
    switch (hk * 2 + key - 1) {
    case 0: trap(-3, 0, 10, 11, 0.35f, w, v, M_PLEAT, 1.6f, PI / 2); for (int i = 0; i < 2; i++) ring(8, 0, 10.f + i * 7, 3, w, 0.7f, 0, 1.2f); break;
    case 1: line(-8, 16, -8, -16, 3.4f, w, 0, 1.4f); box(5, -8, 12, 8, 0.6f, w, v, M_PLEAT, 1.6f); star(5, -8, 6, 5, 2.6f, K(C_ORANGE), K(C_ORANGE), 0, 0.8f); break;
    case 2: for (int i = 0; i < 3; i++) flame(-9.f + i * 9, -8.f + (i & 1) * 12, 8, g_t + i, 0.3f); break;
    case 3: for (int i = 0; i < 3; i++) flame(-10.f + i * 10, 0, 10, g_t + i); box(0, 13, 16, 2, 0.6f, w, v, 0, 1.2f); break;
    case 4: candle(0, 15, 18, 4.5f, g_t); break;
    case 5: for (int i = -1; i <= 1; i++) candle(i * 10.f, 15, i ? 12.f : 18.f, 3.6f, g_t + i); break;
    case 6: skull(0, -3, 11); gold(8, 9, 6); break;
    case 7: for (int i = 0; i < 4; i++) { ell(0, 10.f - i * 7, 11, 5, K(0xFFE468), K(0xD89020), M_PLEAT, 1.3f); if (i == 3) hole(0, -11, 4, 1.8f); } break;
    case 8: { Push p(at(0, 7, PI, 1)); Push q(at(0, 12)); axe(19, true, false); } break;
    case 9: skull(0, -1, 14); ring(0, 0, 18, 3, K(0xF04030), 4, 0, 1); break;
    case 10: clockFace(16, 0, true); break;
    default: clockFace(12, 0, true); ring(0, 0, 17, 3, w, 2.4f, 0.6f, 1.2f); blade(-15, -11, 5, 6, -0.8f, w, 1.2f); break;
    }
}

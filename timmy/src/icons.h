#pragma once
// Included by ui.h: the little pictures for perks, house rules, overtime and hero powers. One object each, plastic like everything else. About 44 across.
static void cross(float r) { Push p(at(0, 0, -PI / 4)); box(0, 0, r * 1.3f, 3.2f, 1.5f, K(0xF03828), K(0xA01818), 0, 1.6f); }
static void bulbPic(float x, float y, float s, bool on) { if (on) glow(x, y, s * 2.2f, rgb(0xFFF0A0, 0.8f)); for (int i = 0; i < 3; i++) box(x, y + s * (0.92f + i * 0.24f), s * (0.42f - i * 0.06f), s * 0.13f, 1, K(0xC8D0DC), K(0x606C84), 0, 1.2f); put(S_BALLOON, M_RUBBER, x, y, s * 0.80f, s * 0.95f, on ? rgb(0xFFF4B0) : K(0x98A0B0), on ? rgb(0xF0C040) : K(0x586074), 1.5f); static const float q[4][2] = {{-0.26f, 0.60f}, {-0.30f, -0.10f}, {0.30f, -0.10f}, {0.26f, 0.60f}}; for (int i = 0; i < 3; i++) line(x + q[i][0] * s, y + q[i][1] * s, x + q[i + 1][0] * s, y + q[i + 1][1] * s, s * 0.11f, on ? rgb(0xF07010) : K(0x303648)); }
static void bellPic(bool broken) { const Col a = K(0xFFD040), b = K(0xB07818); pie(0, 9, 17, PI / 2, -PI / 2, light(a, 0.1f), b, M_RUBBER, 1.6f); box(0, 11, 19, 3.4f, 1.5f, K(0x404858), K(0x202430), 0, 1.5f); ell(0, -10, 4, 3, K(0x404858), K(0x202430), 0, 1.3f); if (broken) { static const float q[4][2] = {{3, -7}, {-3, -1}, {4, 3}, {0, 9}}; for (int i = 0; i < 3; i++) line(q[i][0], q[i][1], q[i + 1][0], q[i + 1][1], 2.8f, rgb(0x201008)); } }
static void coupon(float x, float y, float s, float rot, int c) { Push p(at(x, y, rot, s)); box(0, 0, 15, 9, 1.5f, K(c), dark(K(c), 0.2f), 0, 1.5f); for (int i = -1; i <= 1; i++) line(-9, i * 5.f, -9, i * 5.f + 1.6f, 1.6f, rgb(0xA01818)); textInk(3, -8, "%", 16, rgb(0xA01818), 0, 1.9f); }
static void relicArt(int r, float time) {
    const Col gild = K(0xFFCC40), brass = K(0xB87820), s0 = K(0xC8D0DC), s1 = K(0x606C84), dk = K(0x404858), dk1 = K(0x202430), white = rgb(0xFFFFFF), pale = rgb(0xC8D0E0);
    switch (r) {
    case R_PURSE: box(0, -7, 19, 8, 2, K(0x58B868), K(0x287038), 0, 1.6f); for (int i = 0; i < 2; i++) box(-4.f + i * 7, -5.f - i * 3, 9, 5, 0.6f, K(0xB8E8A8), K(0x78B070), 0, 1.1f, i * 0.2f - 0.1f); gold(9, -1, 5); gold(-10, 0, 5); box(0, 9, 20, 9, 2, K(0x48A858), K(0x206030), 0, 1.6f); box(0, 6, 4.4f, 4, 1, gild, brass, 0, 1.2f); break;  // a tin with the lid up
    case R_COFFINS: for (int i = 0; i < 2; i++) { Push p(at(i ? 9.f : -9.f, i ? 5.f : -3.f, 0, 0.92f)); drawProp(P_CHAIR, 0, 0, 50, time); } break;
    case R_STONE: { box(5, 5, 14, 12, 2, K(0xF04838), K(0x9C1820), 0, 1.6f); ell(5, 5, 7, 7, dk, dk1, 0, 1.3f); line(12, 3, 20, -7, 3, s0, 0, 1.2f); ell(20, -8, 3.4f, 3.4f, dk, dk1, 0, 1.2f); Push p(at(-9, 5)); box(-5, 0, 8, 4, 0.6f, K(0xFFD030), K(0xC08810), 0, 1.4f); tri(6, 0, 4, 4, K(0xF0D0A0), K(0xC09060), 0, 1.2f, PI / 2); box(-13, 0, 2, 4, 0.8f, K(0xF080A0), K(0xB04868), 0, 1.1f); } for (int i = 0; i < 3; i++) ring(-2.f + i * 7, 19, 3, 1.6f, K(0xE0B070), 1.6f, 0, 0.8f); break;
    case R_EYE: line(-7, -2, 7, -2, 3, dk, 0, 1.4f); for (int i = -1; i <= 1; i += 2) { line(i * 19.f, -3, i * 22.f, -11, 2.6f, dk, 0, 1.3f); ell(i * 11.f, 1, 11, 10.4f, dk, dk1, 0, 1.5f); ell(i * 11.f, 1, 7.6f, 7, rgb(0xE8FFFF), rgb(0x70C8E8), M_CUT); } break;
    case R_PLATE: for (int i = 0; i < 9; i++) gold(-8.f + (i % 3) * 8 + (i / 3 & 1) * 3 - 1, 14.f - (i / 3) * 6, 4.6f); gold(2, -20, 4.6f); box(0, 3, 15, 16, 4, rgb(0xD8F0FF, 0.35f), rgb(0x90C0E0, 0.45f), 0, 1.8f); box(0, -13, 13, 2.8f, 1.4f, s0, s1, 0, 1.4f); box(0, 5, 10, 6, 0.8f, white, pale, 0, 1.2f); textInk(0, 1.4f, "TIPS", 5.4f, rgb(0xA01818), 0, 1.8f); break;
    case R_SCALES: { box(0, 17, 14, 3.4f, 1.5f, dk, dk1, 0, 1.5f); line(0, 16, 0, -13, 4, s0, 0, 1.4f); line(-17, -4, 17, -17, 3.4f, gild, 0, 1.4f); ell(0, -11, 3.4f, 3.4f, gild, brass, 0, 1.2f); for (int i = -1; i <= 1; i += 2) { const float y0 = i < 0 ? -4.f : -17.f, y = y0 + 15; for (int k = -1; k <= 1; k += 2) line(i * 16.f, y0, i * 16.f + k * 7, y, 1.4f, white); if (i < 0) gold(-16, y - 4, 5); box(i * 16.f, y + 1, 9, 2.6f, 2, s0, s1, 0, 1.4f); } } break;
    case R_STORIES: box(0, 0, 21, 17, 1.5f, K(0xD09858), K(0x8C5C2C), 0, 1.6f); box(0, 0, 17.4f, 13.4f, 0.5f, K(0x90D0F0), K(0x5090C0), 0, 1); for (int i = 0; i < 3; i++) { static const int sh[3] = {0x20A0A0, 0xE84838, 0x3C68C8}, sk[3] = {0xB87850, 0xF0C090, 0x8C5838}; Push p(at(-10.6f + i * 10.6f, i == 1 ? 1.f : 4.f, 0, 0.47f)); worker(K(sh[i]), K(sk[i])); } break;
    default: for (int i = 0; i < 3; i++) { static const int c[] = {0xF04838, 0x48B058, 0x8858C8}; const float y = 15.f - i * 11, x = i == 1 ? 2.f : i == 2 ? -3.f : 0; box(x + 1.5f, y, 17, 3.2f, 0, white, pale, 0, 1); for (int k = -1; k <= 1; k += 2) box(x, y + k * 3.8f, 18.4f, 1.5f, 0.6f, K(c[i]), dark(K(c[i]), 0.3f), 0, 1.1f); box(x - 17, y, 2.6f, 5.2f, 1.6f, K(c[i]), dark(K(c[i]), 0.3f), 0, 1.1f); } put(S_HEART, M_RUBBER, -3, -17, 7, 6.4f, K(0xFF7090), K(0xC02850), 1.3f); break;
    }
}
static void vowArt(int v, float time) {
    static const int none[3] = {0, 0, 0}; const Col white = rgb(0xFFFFFF), pale = rgb(0xC8D0E0), red = K(0xF04030), red1 = K(0x9C1820);
    switch (v) {
    case V_INFLATE: for (int i = 0; i < 3; i++) for (int k = 0; k <= i; k++) gold(-13.f + i * 13, 14.f - k * 7, 6); line(-15, 2, 7, -14, 4, red, 0, 1.4f); tri(12, -17, 6, 6.4f, red, red1, 0, 1.4f, 0.95f); break;
    case V_TAX: line(-6, 0, -6, 21, 4, K(0xB0B8C8), 0, 1.4f); box(-6, -7, 13, 13, 3, K(0x3C78D8), K(0x1C4090), 0, 1.6f); textInk(-6, -18, "P", 23, white, 0, 2.2f); coin(11, 11, 10); break;
    case V_NOSELL: gold(0, 0, 14); ring(0, 0, 10, 1.4f, K(0xB87C10)); cross(16); break;
    case V_POOR: coin(-3, 2, 14); tri(9, -9, 14, 12, K(0x201C30), K(0x201C30), 0, 0, 0.9f); line(15, -14, 15, 8, 4.4f, red, 0, 1.4f); tri(15, 14, 7, 6, red, red1, 0, 1.4f, PI); break;
    case V_RICH: { Push p(at(0, 4, 0, 1.0f)); drawFull(T_FRUIT, none, -PI / 2, 0, time, 1, 0, true, false, false); } break;
    case V_FLESH: { Push p(at(0, 3, 0, 0.95f)); drawFull(T_RANG, none, -PI / 2, 0, time, 1, 0, true, false, false); } break;
    case V_IRON: { Push p(at(0, 4, 0, 1.05f)); drawFull(T_CANNON, none, -PI / 2, 0, time, 1, 0, true, false, false); } break;
    case V_LOTS: for (int i = 0; i < 5; i++) { static const float h[] = {15, 19, 7, 17, 13}; Push p(at(i * 5.f - 10, 10, (i - 2) * 0.14f)); const Col c = i == 2 ? red : white; box(0, -h[i] * 0.8f, 2.2f, h[i] * 0.8f, 1, c, dark(c, 0.2f), 0, 1.2f); for (int k = 0; k < 3; k++) if (i != 2) line(-1.6f, -h[i] * (0.4f + k * 0.45f), 1.6f, -h[i] * (0.5f + k * 0.45f), 1.8f, K(0x3C78D8)); } trap(0, 13, 13, 10, 0.72f, K(0xF04838), K(0x9C1820), 0, 1.6f, PI); box(0, 3.6f, 14.4f, 2, 1, white, pale, 0, 1.3f); break;  // straws in a paper cup
    case V_ONE: { Push p(at(-7, 5, 0, 0.95f)); drawFull(T_DART, none, -PI / 2, 0, time, 1, 0, true, false, false); } text(14, -18, "1", 26, rgb(0xFFE050), 0, 1.7f, 2.4f); break;
    case V_STUNT: for (int i = 0; i < 4; i++) box(-14.f + i * 9, 14.f - i * 5, 5, 5.f + i * 5, 1, i < 2 ? K(0x58B868) : K(0x98A0B0), i < 2 ? K(0x287038) : K(0x586074), 0, 1.4f); { Push p(at(8, -6)); cross(11); } break;
    case V_ALONE: { Push p(at(0, 4, 0, 1.05f, 0.5f)); heroPic(H_MARROW, 1, time); } cross(16); break;
    case V_SMALL: { Push p(at(0, 1, 0, 0.42f)); drawCamp(0, 0, 1, time, 0); } break;
    case V_SHORT: box(0, 0, 18, 18, 2, white, pale, 0, 1.6f); for (int i = -1; i <= 1; i += 2) for (int k = -1; k <= 1; k += 2) box(i * 8.f, k * 8.f, 6.6f, 6.6f, 0.5f, rgb(0x90B8C8), rgb(0x587888)); for (int i = 0; i < 5; i++) { static const float q[5][3] = {{-9, -6, 6}, {5, -10, 5}, {9, 5, 7}, {-5, 9, 6}, {0, 0, 4}}; ell(q[i][0], q[i][1], q[i][2], q[i][2] * 0.7f, rgb(0x5C4C30, 0.7f), rgb(0x3C3020, 0.7f), 0, 0, i * 0.8f); } break;
    case V_GLASS: mugPic(-3, 1, 17, 0.14f); break;  // one sip left
    case V_TOLL: { Push p(at(0, 0, -0.12f)); box(0, 0, 14, 18, 1, K(0xFF90B8), K(0xD05888), 0, 1.6f); textInk(0, -12, "BYE", 9, rgb(0x701838), 0, 2); for (int i = 0; i < 3; i++) line(-8, 5.f + i * 4, i == 2 ? 2.f : 8.f, 5.f + i * 4, 1.8f, rgb(0xA03060)); } break;  // the pink slip
    case V_FAST: for (int i = 0; i < 3; i++) line(-22.f + (i & 1) * 4, -9.f + i * 9, -11, -9.f + i * 9, 3, white, 0, 1.1f); { Push p(at(6, -2, 0.35f, 1.15f)); drawBalloon(B_YELLOW, 0, BD[B_YELLOW].r, 1, time); } break;
    case V_HIDE: { Push p(at(0, 0, 0, 0.29f)); drawBalloon(B_WHALE, MOD_ARMOR, BD[B_WHALE].r, 1, time); } break;
    case V_PLAGUE: { Push p(at(-8, 10, 0, 0.72f)); drawBalloon(B_GREEN, MOD_REGROW, BD[B_GREEN].r, 1, time); } { Push p(at(7, -7, 0, 0.72f)); drawBalloon(B_PINK, MOD_CURSE, BD[B_PINK].r, 2, time); } break;
    case V_RUSH: bellPic(true); break;
    default: { Push p(at(0, -8, 0, 0.9f)); drawBalloon(B_BLUE, 0, BD[B_BLUE].r, 1, time); } line(0, 9, 0, 14, 1.6f, white); box(0, 17, 10, 5, 1.5f, K(0x788498), K(0x343C50), 0, 1.5f); textInk(0, 12.4f, "10", 9, white, 0, 1.8f); break;
    }
}
// Overtime gives nothing, so theirs is a picture of the trouble.
static void causeArt(int m) {
    auto bal = [](int t, float x, float y, float r, float tilt = 0) { Push p(at(x, y, tilt, r / BD[t].r)); drawBalloon(t, 0, BD[t].r, x * 0.1f, g_t); };
    switch (m) {
    case LC_NAILS: for (int i = -1; i <= 1; i += 2) { Push p(at(i * 21.f, 3, 0, 0.95f)); drawProp(P_CHAIR, 0, 0, 50, g_t); } { Push p(at(0, 0, 0, 1.0f)); worker(K(0x3C68C8), K(0xF0C090)); } break;  // everybody who came in today
    case LC_CANDLE: bulbPic(0, -6, 23, true); break;
    case LC_BLUNT: { Push p(at(0, 0, -0.1f)); box(1.5f, 1.5f, 19, 24, 1, rgb(0xFFFFFF), rgb(0xC8D0E0), 0, 1.4f); box(-1, 0, 19, 24, 2, K(0x3C78D8), K(0x1C4090), 0, 1.6f); textInk(-1, -15, "HOW", 11, rgb(0xFFFFFF), 0, 2.2f); textInk(-1, 1, "TO", 11, rgb(0xFFFFFF), 0, 2.2f); } cross(25); break;
    case LC_STAMPEDE: for (int i = 0; i < 6; i++) line(-35.f + (i * 7) % 11, -25.f + i * 10, -22.f + (i * 7) % 11, -25.f + i * 10, 3, rgb(0xFFFFFF), 0, 1.1f); bal(B_GREEN, -8, 15, 11, 0.35f); bal(B_YELLOW, -2, -15, 12, 0.35f); bal(B_RED, 17, 1, 14, 0.35f); break;
    case LC_TWICE: bal(B_FOGHORN, 9, -13, 20); bal(B_FOGHORN, -8, 13, 20); break;
    case LC_FAST: alarmClock(12, -7, 15, 0, K(0xF04838)); box(-10, 20, 21, 4, 3.5f, K(0xE0A050), K(0xA06828), 0, 1.6f); box(-10, 14.5f, 20, 2.4f, 1, K(0x58B050), K(0x307028), 0, 1.3f); box(-10, 9, 21, 4.6f, 4, K(0xF0B860), K(0xB87830), 0, 1.6f); break;  // a sandwich, and no time for it
    case LC_COURT: for (int i = 1; i < 7; i++) { const float a = i * TAU / 6 - PI / 2; bal(B_FOGHORN + i, cosf(a) * 25, sinf(a) * 25, 12); } bal(B_FOGHORN, 0, 0, 13); break;
    default: glow(0, 0, 46, rgb(0xFF4018, 0.7f)); for (int i = 0; i < 3; i++) flame(-17.f + i * 17, -23.f + (i & 1) * -4, 11, g_t + i); box(0, 5, 25, 24, 2, rgb(0xFFFFFF), rgb(0xD0D8E4), 0, 1.8f); box(0, -13, 25, 7, 2, K(0xF04030), K(0x9C1820), 0, 1.8f); for (int i = -1; i <= 1; i += 2) line(i * 13.f, -23, i * 13.f, -14, 3, K(0xC8D0DC), 0, 1.2f); textInk(0, 3, "MON", 15, rgb(0xB01820), 0, 2.4f); break;  // it's always this page
    }
}
static void abilityIcon(int hk, int key) {  // bright, about 30 wide
    const Col w = rgb(0xFFFFFF), v = rgb(0xD0D8E8), red = K(0xF04838), red1 = K(0x9C1820), yl = K(0xFFD838), yl1 = K(0xD09010), dk = K(0x303648);
    switch (hk * 2 + key - 1) {
    case 0: ell(-3, 4, 10, 10, yl, yl1, 0, 1.6f); box(8, -3, 10, 4, 1, yl, yl1, 0, 1.6f); ell(-3, 4, 4, 4, dk, dk); for (int i = -1; i <= 1; i++) line(-6.f + i * 7, -11, -8.f + i * 10, -17, 2.4f, w, 0, 1); break;
    case 1: trap(2, 0, 12, 10, 0.35f, w, v, 0, 1.6f, -PI / 2); box(-11, 0, 4, 5, 1, red, red1, 0, 1.4f); for (int i = -1; i <= 1; i++) line(16, i * 7.f, 21, i * 10.f, 2.4f, w, 0, 1); break;
    case 2: box(0, 12, 14, 3, 2, dk, dk, 0, 1.4f); line(12, 12, 22, 8, 3.4f, dk, 0, 1.3f); for (int i = 0; i < 3; i++) flame(-8.f + i * 8, -2.f - (i & 1) * 5, 8, g_t + i); break;
    case 3: for (int i = 0; i < 3; i++) flame(-10.f + i * 10, 0, 10, g_t + i); box(0, 13, 17, 2.6f, 1, w, v, 0, 1.3f); break;
    case 4: tri(0, -1, 17, 15, yl, yl1, 0, 1.7f); box(0, 1, 2, 5.4f, 0.8f, dk, dk); box(0, 10, 2, 1.8f, 0.6f, dk, dk); break;
    case 5: bulbPic(0, -4, 15, true); break;
    case 6: coupon(-3, -6, 0.95f, -0.2f, 0xFFE050); coupon(4, 7, 0.95f, 0.12f, 0xFFFFFF); break;
    case 7: { Push p(at(0, 0, -0.15f)); box(0, 0, 17, 11, 2.5f, K(0x3C78D8), K(0x1C4090), 0, 1.6f); box(0, -5, 17, 2.6f, 0, dk, dk); box(-9, 4, 4.4f, 3, 0.8f, yl, yl1, 0, 1); } break;
    case 8: anvil(21); break;
    case 9: box(0, 0, 17, 14, 1.5f, w, v, 0, 1.7f); for (int i = -1; i <= 1; i += 2) line(-10, i * 7.f, 10, i * -7.f, 4.6f, red, 0, 1.2f); break;
    case 10: alarmClock(-3, 3, 12, 0.6f, red); zed(13, -11, 4.6f, w, dk); break;
    default: ring(0, 0, 12, 5, w, 2.3f, 0.6f, 1.5f); { const float a = 0.6f - 2.3f - PI / 2; tri(cosf(a) * 12 - 1, sinf(a) * 12 - 1, 8, 7, w, v, 0, 1.4f, a + PI + 0.2f); } break;
    }
}

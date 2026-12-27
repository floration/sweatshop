#pragma once
// The paper toolbox, included by troop.h and used by shots.h, maps.h, stage.h, dress.h, icons.h and ui.h. The holes, hems and
// pleats in here are for scenery and menus. Towers and beasts stay plain, or nobody can tell what they are.
// ---------------------------------------------------------------- the paper toolbox
static void hole(float x, float y, float w, float h, float rot = 0, Col a = LAMP, Col b = LAMP2) { ell(x, y, w, h, a, b, M_CUT, 0, rot); }
static void holeBox(float x, float y, float w, float h, float rot = 0, Col a = LAMP, Col b = LAMP2) { box(x, y, w, h, tmin(w, h) * 0.25f, a, b, M_CUT, 0, rot); }
static void holeStar(float x, float y, float r, float n = 5, float sharp = 2.6f, float rot = 0, Col a = LAMP, Col b = LAMP2) { star(x, y, r, n, sharp, a, b, M_CUT, 0, rot); }
static void holeTri(float x, float y, float w, float h, float rot = 0, Col a = LAMP, Col b = LAMP2) { tri(x, y, w, h, a, b, M_CUT, 0, rot); }
static void moonCut(float x, float y, float r, float rot, Col c = LAMP) { ring(x, y, r * 0.78f, r * 0.42f, c, 1.15f, rot, 0, M_CUT); }
static void blade(float x, float y, float w, float h, float rot, Col c, float ow = 1.2f) { tri(x, y, w, h, c, dark(c, 0.12f), M_FOLD, ow, rot); }  // a point of folded paper
static void leafCut(float x, float y, float w, float h, float rot, Col c, float ow = 1.1f) { ell(x, y, w, h, light(c, 0.08f), dark(c, 0.20f), M_FOLD, ow, rot); }
static void hem(float x, float y, float rx, float ry, int n, float r, Col a, Col b, float ow = 1.1f, float turn = 0) { for (int i = 0; i < n; i++) { const float an = turn + i * TAU / n; ell(x + cosf(an) * rx, y + sinf(an) * ry, r, r, i & 1 ? a : b, dark(b, 0.25f), 0, ow); } }  // a scalloped edge
static void rosette(float x, float y, float r, Col a, Col b, int n = 12, float turn = 0) { hem(x, y, r * 0.92f, r * 0.92f, n, r * 0.26f, light(a, 0.10f), a, 1, turn); ell(x, y, r * 0.96f, r * 0.96f, a, b, M_PLEAT, 1); }
static void strip(float ax, float ay, float bx, float by, float w, Col c) { line(ax, ay, bx, by, w, c, M_FUR, 1.3f); }
static void paperChain(float x0, float y0, float x1, float y1, int n, Col a, Col b, float r = 2.4f) { for (int i = 0; i < n; i++) { const float t = n > 1 ? i / (n - 1.f) : 0; ring(lerpf(x0, x1, t), lerpf(y0, y1, t), r, r * 0.62f, i & 1 ? b : a, 4, 0, 0.9f); } }  // loops of colored strips, glued through each other
static void lantern(float x, float y, float r, Col c, float time, bool tassel = true) {  // a round paper lantern with ribs
    glow(x, y, r * 2.7f, fade(c, 0.75f)); if (tassel) { line(x, y + r, x, y + r * 1.75f, 0.9f, K(0xC83028)); } ell(x, y, r, r * 0.92f, light(c, 0.55f), c, M_RUBBER, 1.2f); for (int i = -1; i <= 1; i++) line(x - r * (i ? 0.72f : 0.96f), y + i * r * 0.46f, x + r * (i ? 0.72f : 0.96f), y + i * r * 0.46f, r * 0.09f, dark(c, 0.45f)); for (int i = -1; i <= 1; i += 2) box(x, y + i * r * 0.92f, r * 0.46f, r * 0.14f, 0.5f, K(0x5C2418), K(0x381410), 0, 0.8f); (void)time;
}
static void tube(float x, float y, float w, float h, Col c, float ow = OW) { box(x, y, w, h, w * 0.25f, c, dark(c, 0.15f), M_FOLD, ow); for (int i = -1; i <= 1; i += 2) line(x - w, y + i * h * 0.62f, x + w, y + i * h * 0.62f, tmax(0.9f, w * 0.14f), light(c, 0.30f)); }  // a rolled sheet, with a band round each end

// ---------------------------------------------------------------- things people hold and throw
static void dart(float x, float y, float len, Col shaft, Col tip, float w = 2.4f) {  // a sheet folded to a point, with two wings left at the back
    line(x, y + 4, x, y - len, w * 0.8f, shaft, 0, 1.1f); for (int i = -1; i <= 1; i += 2) tri(x + i * w * 0.95f, y + 2.5f, w * 0.9f, w * 1.6f, i > 0 ? dark(tip, 0.35f) : tip, tip, 0, 0.9f, i * 0.35f); blade(x, y - len - w * 1.2f, w * 1.35f, w * 2.5f, 0, tip);
}
// A curved piece that runs to a point: at both ends (end 0, a sickle) or at one (end 1 or -1, a horn). It lies on a circle, half is how far it reaches to either side of rot.
static void curl(float x, float y, float r, float w, Col c, float half, float rot, int end = 0, float ow = 1.2f) {
    Push p(at(x, y, rot)); const int n = 9; for (int pass = ow > 0 ? 0 : 1; pass < 3; pass++) for (int i = 0; i < n; i++) {
        const float u0 = -1 + 2.f * i / n, u1 = -1 + 2.f * (i + 1) / n, u = (u0 + u1) / 2, k = end ? 1 - (u * end + 1) * 0.46f : tmax(0.10f, 1 - u * u), R0 = pass == 2 ? r + w * k * 0.17f : r;
        line(sinf(u0 * half) * R0, -cosf(u0 * half) * R0, sinf(u1 * half) * R0, -cosf(u1 * half) * R0, pass == 0 ? w * k + ow : pass == 1 ? w * k : w * k * 0.52f, pass == 0 ? dark(c, 0.80f) : pass == 1 ? dark(c, 0.34f) : light(c, 0.08f)); }
}
static void rang(float x, float y, float s, Col c, float rot, bool edge = false) {  // a boomerang: two straight arms and white tips. Bent into a curve it was a banana
    Push p(at(x, y, rot)); const float w = s * 0.40f, ex = s * 0.80f, ey = s * 0.46f, ty = -s * 0.46f; const Col tip = rgb(edge ? 0xFFE060 : 0xFFFFFF);
    for (int pass = 0; pass < 2; pass++) for (int i = -1; i <= 1; i += 2) line(0, ty, i * ex, ey, pass ? w : w + 2.6f, pass ? c : INK); for (int i = -1; i <= 1; i += 2) line(i * ex * 0.70f, lerpf(ty, ey, 0.70f), i * ex, ey, w, tip);
}
static void nut(float x, float y, float r, int c0 = 0x9A6638, int c1 = 0x6A4020) { ell(x, y, r, r, K(c0), K(c1), 0, 1.3f); }  // a ball, whatever the color
static void ball(float x, float y, float r) { ell(x, y, r, r, K(0xF04038), K(0xA81820), M_RUBBER, 1.5f); ring(x, y, r * 0.62f, r * 0.13f, K(0xFF9888)); }  // a dodgeball
static void alarmClock(float x, float y, float r, float t, Col c) {
    for (int i = -1; i <= 1; i += 2) { line(x + i * r * 0.55f, y + r * 0.6f, x + i * r * 0.82f, y + r * 1.12f, r * 0.20f, dark(c, 0.4f), 0, 1.3f); ell(x + i * r * 0.62f, y - r * 0.86f, r * 0.42f, r * 0.34f, K(0xE4ECF8), K(0x8894AC), M_METAL, 1.4f, i * 0.6f); } line(x, y - r * 0.8f, x, y - r * 1.25f, r * 0.14f, dark(c, 0.4f), 0, 1.1f);
    ell(x, y, r, r, light(c, 0.08f), dark(c, 0.25f), 0, 1.5f); ell(x, y, r * 0.76f, r * 0.76f, rgb(0xFFFFFF), rgb(0xE8ECF4), M_CUT); for (int i = 0; i < 4; i++) { const float a = i * PI / 2; line(x + cosf(a) * r * 0.54f, y + sinf(a) * r * 0.54f, x + cosf(a) * r * 0.66f, y + sinf(a) * r * 0.66f, r * 0.12f, INK); }
    const float m = -PI / 2 + t * TAU / 12, h = -PI / 2 + 1.1f + t * TAU / 144; line(x, y, x + cosf(h) * r * 0.34f, y + sinf(h) * r * 0.34f, r * 0.15f, INK); line(x, y, x + cosf(m) * r * 0.56f, y + sinf(m) * r * 0.56f, r * 0.10f, K(0xD02020));
}
static void pricker(float x, float y, float s, Col c, float rot) {  // a cactus in a pot, s is half its height
    Push p(at(x, y, rot)); if (s > 5) for (int i = -1; i <= 1; i += 2) { line(i * s * 0.2f, -s * (i > 0 ? 0.05f : 0.25f), i * s * 0.62f, -s * (i > 0 ? 0.05f : 0.25f), s * 0.24f, c, 0, 1.1f); line(i * s * 0.62f, -s * (i > 0 ? 0.05f : 0.25f), i * s * 0.62f, -s * (i > 0 ? 0.40f : 0.62f), s * 0.24f, c, 0, 1.1f); }
    box(0, -s * 0.25f, s * 0.34f, s * 0.74f, s * 0.33f, light(c, 0.1f), dark(c, 0.25f), 0, 1.2f); for (int i = 0; i < 4; i++) { const float q = (i & 1 ? 1 : -1) * s * 0.15f, h = -s * 0.75f + i * s * 0.28f; line(q - s * 0.09f, h, q + s * 0.09f, h, tmax(0.8f, s * 0.08f), rgb(0xFFFFFF)); } trap(0, s * 0.68f, s * 0.46f, s * 0.32f, 0.72f, K(0xE07038), K(0x984020), 0, 1.2f, PI); box(0, s * 0.42f, s * 0.54f, s * 0.12f, 0.5f, K(0xF08848), K(0xB05028), 0, 1);
}
static void envelope(float s, int b, float al) {  // a complaint. From tier 3 on it is written in capitals
    const Col c = b >= 3 ? rgb(0xFF6858, al) : rgb(0xFFFFFF, al), l = b >= 3 ? rgb(0x801018, al) : rgb(0x7088B0, al), d = fade(dark(c, 0.14f), al); box(0, 0, s, s * 0.68f, 0.6f, c, d, 0, 1.4f); line(-s * 0.92f, -s * 0.60f, 0, s * 0.12f, s * 0.13f, l); line(s * 0.92f, -s * 0.60f, 0, s * 0.12f, s * 0.13f, l); if (b < 3) ell(0, s * 0.10f, s * 0.22f, s * 0.22f, rgb(0xE83030, al), rgb(0xA01818, al));
}
static void claw(Col c, float barb, float open) {  // three prongs on a hub, hanging down from the origin
    box(0, 0, 3.4f, 2.8f, 1, light(c, 0.1f), dark(c, 0.3f), 0, 1.2f); const float w = 4.4f + open * 3.6f; for (int i = -1; i <= 1; i++) { const float kx = i * w, ky = 7; line(i * 2.f, 2, kx, ky, 2.4f, c, 0, 1.2f); line(kx, ky, i * w * 0.45f, 12.5f, 2.4f, c, 0, 1.2f); if (barb > 0.5f) tri(i * w * 0.40f, 13.6f, 1.9f, 2.8f, rgb(0xFF5040), rgb(0xB01818), 0, 1, PI + i * 0.6f); }
}
static void boom(float x0, float x1, float h, Col a, Col b) {  // a striped arm along x
    box((x0 + x1) * 0.5f, 0, (x1 - x0) * 0.5f, h, h * 0.5f, a, dark(a, 0.18f), 0, 1.5f); const int n = tmax(2, (int)((x1 - x0) / 11)); const float st = (x1 - x0) / n; for (int i = 0; i < n; i++) box(x0 + (i + 0.72f) * st, 0, st * 0.22f, h, 0.4f, b, dark(b, 0.2f));
}
static void stapler(float x, float y, float s, float rot) {  // as wide as 26 s, mouth to the right
    Push p(at(x, y, rot, s)); box(0, 6, 13, 2, 1, K(0xC0C8D8), K(0x606880), M_METAL, 1.6f); { Push q(at(-10, 1, -0.16f)); box(11, -2, 13, 3.6f, 2.4f, K(0xF04838), K(0xA01820), 0, 1.6f); box(12, 2.4f, 11, 1.2f, 0.4f, K(0xE4ECF8), K(0x8894AC), M_METAL, 1); } ell(-10, 1.5f, 3, 3, K(0x404858), K(0x202430), 0, 1.4f);
}
static void chatter(float open, int b, float time, bool key) {  // false teeth, 15 wide, seen from the front
    const Col g = b >= 4 ? rgb(0xFF5010) : K(0xF06080), t0 = rgb(0xFFFFFF), t1 = rgb(0xD8DCE8), fil = K(0xFFC838); const float w = b >= 3 ? 9.f : 7.6f, h = b >= 3 ? 3.8f : 3.2f, gap = 1.2f + open * 4.4f; if (b >= 4) glow(0, 0, 20, rgb(0xFF7020, 0.7f));
    if (key) { line(w, 2, w + 4, 2, 1.6f, K(0x98A4BC), 0, 1); Push k(at(w + 5.4f, 2, 0, fabsf(cosf(time * 3)) * 0.4f + 0.6f)); for (int i = -1; i <= 1; i += 2) ring(0, i * 2.7f, 2.2f, 1.7f, K(0xFFC838), 4, 0, 1); }
    for (int i = -1; i <= 1; i += 2) ell(i * w * 0.5f, gap + h * 2 + 2.4f + (key ? tmax(0.f, sinf(time * 9 + i * PI / 2)) * -1.4f : 0.f), 3.2f, 1.9f, K(0x3C78D8), K(0x204890), 0, 1.2f);
    for (int j = -1; j <= 1; j += 2) { const float y = j * gap; box(0, y + j * h, w, h, h * 0.8f, light(g, 0.1f), dark(g, 0.25f), 0, 1.4f); for (int i = 0; i < 4; i++) { const float x = (i - 1.5f) * w * 0.44f; const bool f = b >= 2 && i == (j < 0 ? 1 : 3); if (b >= 1) tri(x, y - j * 0.2f, w * 0.21f, h * (b >= 3 ? 0.95f : 0.8f), f ? fil : t0, f ? dark(fil, 0.2f) : t1, 0, 0.8f, j < 0 ? PI : 0); else box(x, y, w * 0.19f, h * 0.6f, 0.8f, t0, t1, 0, 0.8f); } }
}
static void gear(float x, float y, float r, float rot, Col c) { for (int i = 0; i < 8; i++) { float a = rot + i * TAU / 8; box(x + cosf(a) * r, y + sinf(a) * r, r * 0.24f, r * 0.2f, 0.5f, c, dark(c, 0.15f), 0, 1, a); } ell(x, y, r * 0.88f, r * 0.88f, c, dark(c, 0.25f), 0, 1.2f); for (int i = 0; i < 4; i++) { const float a = rot + (i + 0.5f) * TAU / 4; hole(x + cosf(a) * r * 0.52f, y + sinf(a) * r * 0.52f, r * 0.17f, r * 0.17f); } pin(x, y, r * 0.20f); }  // a cardboard cog
// Wind-up teeth on the run, seen from the front. kind 1 is red hot, kind 2 is charged.
static void hound(float time, int kind, int teeth = 0) {
    if (kind) glow(0, 0, 22, kind == 2 ? K(0x90C0FF, 0.6f) : K(0xFF6020, 0.7f)); chatter(0.5f + 0.5f * sinf(time * 22), kind == 1 ? tmax(teeth, 4) : tmin(teeth, 3), time * 2, false);
    if (kind == 2) for (int i = -1; i <= 1; i += 2) { const float x = i * 11.f, w = sinf(time * 31 + i) * 2; line(x, -6, x + w, -1, 1.6f, rgb(0xFFF080)); line(x + w, -1, x - w, 4, 1.6f, rgb(0xFFF080)); }
}
static void hookAt(int col, bool barb) { Push p(at(0, 6, PI)); claw(K(col), barb ? 1.f : 0.f, 0.8f); }
static void axe(float s, bool red, bool lit) {  // the big hammer. Held at the origin, head up the page. The Hammer Lady swings this one and throws this one
    if (lit) glow(0, -s * 0.9f, s, rgb(0xFFA020, 0.7f)); line(0, s * 0.15f, 0, -s * 0.8f, s * 0.17f, K(0xE0A050), 0, OW); box(0, -s * 0.95f, s * 0.40f, s * 0.30f, s * 0.05f, K(lit ? 0xFFD850 : 0xD8E0EC), K(lit ? 0xD88818 : 0x7C889C), 0, OW);
    for (int i = -1; i <= 1; i += 2) box(i * s * 0.50f, -s * 0.95f, s * 0.14f, s * 0.37f, s * 0.07f, red ? K(0xF04838) : K(0x8894AC), red ? K(0x9C1820) : K(0x505C74), 0, OW);
}
static void clockFace(float r, float time, bool stopped) {
    rosette(0, 0, r, K(0xE0A838), K(0x8C5C18), 12); ell(0, 0, r * 0.80f, r * 0.80f, rgb(0xFFF0C8), rgb(0xF0C880), 0, 1); for (int i = 0; i < 12; i++) { float a = i * TAU / 12; line(cosf(a) * r * 0.58f, sinf(a) * r * 0.58f, cosf(a) * r * 0.72f, sinf(a) * r * 0.72f, i % 3 ? r * 0.05f : r * 0.12f, INK); }
    float t = stopped ? 0.6f : time; float h = -PI / 2 + floorf(t) * TAU / 60 * 5, m = -PI / 2 - floorf(t * 1.0f) * TAU / 12; blade(cosf(h * 0.37f) * r * 0.20f, sinf(h * 0.37f) * r * 0.20f, r * 0.09f, r * 0.22f, h * 0.37f + PI / 2, INK, 0); blade(cosf(m) * r * 0.32f, sinf(m) * r * 0.32f, r * 0.08f, r * 0.34f, m + PI / 2, K(0xB01C18), 0); pin(0, 0, r * 0.10f);
}
static void candle(float x, float y, float h, float w, float time) {  // a rolled sheet with a torn top and a flame that never stands still
    box(x, y - h / 2, w, h / 2, w * 0.3f, K(0xF8E4C0), K(0xC89C68), M_FOLD, 1.3f); for (int i = -1; i <= 1; i++) ell(x + i * w * 0.62f, y - h * (i ? 0.92f : 0.80f), w * 0.36f, w * (i ? 0.40f : 0.62f), K(0xFFF4DC), K(0xF0D8A8)); line(x, y - h, x, y - h - 2.5f, 1.1f, INK); flame(x, y - h - 5, 5.2f, time + x);
}
static void boneHand(float x, float y, float s, float rot) {  // a white work glove: four fingers, and a thumb that stands off to the side
    Push o(at(x, y, rot, s)); const Col a = rgb(0xFFFFFF), b = rgb(0xC8D0E0); for (int pass = 0; pass < 2; pass++) { const float e = pass ? 0 : 1.1f; const Col c = pass ? a : INK; for (int i = 0; i < 4; i++) line((i - 1.5f) * 1.7f, 0, (i - 1.5f) * 2.3f, i == 1 || i == 2 ? -6.4f : i ? -4.6f : -5.4f, 1.8f + e, c); line(2.2f, 2, 5.4f, -0.8f, 1.9f + e, c); }
    box(0, 0.8f, 3.5f, 3.1f, 1.6f, a, b); box(0, 4.6f, 3.4f, 1.3f, 0.6f, K(0xF04838), K(0xA01820), 0, 0.7f);
}
static void tentacle(float x, float y, float an, float len, float time, Col c) {  // a cable with a plug on it
    float px = x, py = y, w = an; for (int i = 1; i < 9; i++) { const float t = i / 8.f; w = an + sinf(time * 2 + t * 4) * 0.55f * t; const float nx = x + cosf(w) * len * t, ny = y + sinf(w) * len * t; line(px, py, nx, ny, 3, c, 0, 1.1f); px = nx; py = ny; } Push p(at(px, py, w)); for (int i = -1; i <= 1; i += 2) line(3, i * 1.8f, 8, i * 1.8f, 1.4f, K(0xE4ECF8), M_METAL, 0.8f); box(1, 0, 3.6f, 3.6f, 1, rgb(0xFFFFFF), rgb(0xB0B8C8), 0, 1.1f);
}

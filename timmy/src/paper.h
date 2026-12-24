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
static void rang(float x, float y, float s, Col c, float rot, bool edge = false) {  // a sickle moon cut from one sheet, dark along the back and bright along the edge
    Push p(at(x, y, rot)); const float r = s * 0.80f; curl(0, s * 0.34f, r, s * 0.42f, c, 1.62f, 0, 0, 0.9f); curl(0, s * 0.30f, r * 1.13f, s * (edge ? 0.17f : 0.10f), rgb(edge ? 0xFFF6D8 : 0xD8D4CC), 1.35f, 0, 0, 0);  // always a ground edge: without one it was a banana
}
static void nut(float x, float y, float r, int c0 = 0x9A6638, int c1 = 0x6A4020) { ell(x, y, r, r, K(c0), K(c1), M_PLEAT, 1.3f); hole(x, y, r * 0.34f, r * 0.34f, 0, rgb(0xFFB040), rgb(0xE05018)); }  // a pleated paper bomb with an ember in it
static void gear(float x, float y, float r, float rot, Col c) { for (int i = 0; i < 8; i++) { float a = rot + i * TAU / 8; box(x + cosf(a) * r, y + sinf(a) * r, r * 0.24f, r * 0.2f, 0.5f, c, dark(c, 0.15f), 0, 1, a); } ell(x, y, r * 0.88f, r * 0.88f, c, dark(c, 0.25f), 0, 1.2f); for (int i = 0; i < 4; i++) { const float a = rot + (i + 0.5f) * TAU / 4; hole(x + cosf(a) * r * 0.52f, y + sinf(a) * r * 0.52f, r * 0.17f, r * 0.17f); } pin(x, y, r * 0.20f); }  // a cardboard cog
// A hound from above, running up the page: four strips pinned to a folded back. kind 1 burns, kind 2 is the black dog.
static void hound(float time, int kind, int teeth = 0) {
    const Col f0 = kind == 2 ? K(0x34324C) : kind ? K(0x9C3018) : K(0x8C6844), f1 = kind == 2 ? K(0x14121E) : kind ? K(0x4C140C) : K(0x4C3420), li = kind == 2 ? rgb(0xC8E0FF) : kind ? rgb(0xFFC040) : LAMP; const float st = sinf(time * 22) * 3.2f; if (kind) glow(0, 0, 22, kind == 2 ? K(0x90B0FF, 0.5f) : K(0xFF6020, 0.7f));
    for (int i = -1; i <= 1; i += 2) { line(i * 3.4f, -4, i * 5.8f, -8.5f + i * st, 2.5f, f1, 0, 1); line(i * 3.4f, 7, i * 5.6f, 11.5f - i * st, 2.5f, f1, 0, 1); } blade(sinf(time * 9) * 2, 14.5f, 1.7f, 5.2f, PI + sinf(time * 9) * 0.35f, f0, 1);
    ell(0, 2.5f, 4.8f, 9.8f, f0, f1, M_FOLD, 1.4f);    for (int i = -1; i <= 1; i += 2) blade(i * 3.7f, -8.5f, 1.9f, 3.8f, i * 2.5f, f1, 1); tri(0, -13, 4.4f, 6.4f, f0, f1, M_FOLD, 1.3f); ell(0, -18.6f, 1.2f, 1, INK, INK);
    for (int i = -1; i <= 1; i += 2) { hole(i * 1.75f, -11.6f, 0.85f, 1.25f, i * 0.45f, li, li); for (int k = 0; k < (teeth ? 2 : 0); k++) tri(i * (2.5f - k * 0.7f), -14.2f - k * 2.2f, 0.85f, teeth >= 3 ? 2.3f : 1.6f, rgb(0xFFF6E0), rgb(0xE0C8A0), 0, 0.6f, i * 1.7f); } pin(0, -5.2f, 1.2f);
    if (kind == 1) for (int i = 0; i < 3; i++) flame(0, 1.f + i * 4, 4.5f, time + i, PI);
}
static void hookAt(int col, bool barb) { Col c = K(col), d = dark(c, 0.4f); line(0, 7, 0, -4, 2.8f, c, 0, 1.2f); ring(3.6f, -4, 3.7f, 3.0f, c, 1.6f, -PI / 2, 1.2f); blade(7.3f, -1.2f, 2.0f, 3.4f, PI + 0.1f, light(c, 0.15f), 1); ring(0, 8.4f, 1.9f, 1.4f, d, 4, 0, 1); pin(0, -3.4f, 0.9f); if (barb) { blade(5.2f, -1, 1.1f, 2.6f, -0.9f, c, 0.8f); blade(-2, -2, 1.1f, 2.6f, -1.2f, c, 0.8f); } }
static void axe(float s, bool blood, bool lit) {  // held at the origin, blade up the page: a stick and two wide blades. The Headsman holds this one and throws this one
    if (lit) glow(0, -s * 0.8f, s * 0.9f, rgb(0xC02018, 0.7f)); line(0, s * 0.15f, 0, -s * 1.13f, s * 0.15f, K(0xB07840), 0, OW);
    for (int i = -1; i <= 1; i += 2) { trap(i * s * 0.30f, -s * 0.83f, s * 0.41f, s * 0.30f, 0.42f, K(0x9CA8BC), K(0x788498), 0, OW, -i * PI / 2); line(i * s * 0.57f, -s * 1.20f, i * s * 0.57f, -s * 0.46f, s * 0.10f, blood ? rgb(0xE03828) : rgb(0xF0F4FF)); }
}
static void clockFace(float r, float time, bool stopped) {
    rosette(0, 0, r, K(0xE0A838), K(0x8C5C18), 12); ell(0, 0, r * 0.80f, r * 0.80f, rgb(0xFFF0C8), rgb(0xF0C880), 0, 1); for (int i = 0; i < 12; i++) { float a = i * TAU / 12; line(cosf(a) * r * 0.58f, sinf(a) * r * 0.58f, cosf(a) * r * 0.72f, sinf(a) * r * 0.72f, i % 3 ? r * 0.05f : r * 0.12f, INK); }
    float t = stopped ? 0.6f : time; float h = -PI / 2 + floorf(t) * TAU / 60 * 5, m = -PI / 2 - floorf(t * 1.0f) * TAU / 12; blade(cosf(h * 0.37f) * r * 0.20f, sinf(h * 0.37f) * r * 0.20f, r * 0.09f, r * 0.22f, h * 0.37f + PI / 2, INK, 0); blade(cosf(m) * r * 0.32f, sinf(m) * r * 0.32f, r * 0.08f, r * 0.34f, m + PI / 2, K(0xB01C18), 0); pin(0, 0, r * 0.10f);
}
static void candle(float x, float y, float h, float w, float time) {  // a rolled sheet with a torn top and a flame that never stands still
    box(x, y - h / 2, w, h / 2, w * 0.3f, K(0xF8E4C0), K(0xC89C68), M_FOLD, 1.3f); for (int i = -1; i <= 1; i++) ell(x + i * w * 0.62f, y - h * (i ? 0.92f : 0.80f), w * 0.36f, w * (i ? 0.40f : 0.62f), K(0xFFF4DC), K(0xF0D8A8)); line(x, y - h, x, y - h - 2.5f, 1.1f, INK); flame(x, y - h - 5, 5.2f, time + x);
}
static void boneHand(float x, float y, float s, float rot) { Push o(at(x, y, rot, s)); const Col b0 = rgb(0xC4B490), b1 = rgb(0x8C7858); line(0, 5, 0, 1, 1.5f, b1, 0, 0.7f); for (int i = -2; i <= 2; i++) { const float kx = i * 1.35f, ky = -3.6f + abs(i) * 0.6f + (i == 2) * 1.2f; line(i * 0.7f, 0, kx, ky, 0.95f, b0, 0, 0.5f); tri(kx + i * 0.22f, ky - 2.0f, 0.62f, 2.3f, b0, b1, 0, 0.5f, i * 0.12f); } trap(0, 0.2f, 1.9f, 1.8f, 0.75f, b0, b1, M_FOLD, 0.7f, PI); }  // a hand of cut strips, with the lamp in its palm
static void tentacle(float x, float y, float an, float len, float time, Col c) { for (int i = 0; i < 9; i++) { float t = i / 8.f, w = an + sinf(time * 2 + t * 4) * 0.55f * t; const float r = 4.8f - t * 3.4f, px = x + cosf(w) * len * t, py = y + sinf(w) * len * t; ell(px, py, r, r, i & 1 ? light(c, 0.18f) : c, dark(c, 0.3f), 0, 1.1f); if (i > 0 && i < 7) hole(px, py, r * 0.30f, r * 0.30f); } }

#pragma once
// Included by art.h, after the paint and the small things. Everything here is drawn face up: the mouth is below the eyes (+y).
// The game is a paper lightbox, so a face is not painted on: it is cut out, and what you see through the holes is the lamp behind.
// Keep it quiet. An eye is a narrow slit, a mouth is one thin cut, and most things get by with less. No eyeballs, no grins, no
// tongues: as soon as something pulls a face it turns into a cartoon.
static const Col CWHITE = rgb(0xEBD9AE), CRED = rgb(0xA83228), LAMP = rgb(0xF6C06A), LAMP2 = rgb(0xD98238);
static void curl(float x, float y, float r, float w, Col c, float half, float rot, int end, float ow);  // in paper.h
static float g_lookX = 0, g_lookY = 0.4f, g_blink = 0, g_faceT = 1;  // where they look (-1 to 1), when this one blinks, and the troop's own clock
static float g_hpf = 1; static int g_seg = 4;  // how much of this balloon is left, and what state it is in
static Col g_cut = rgb(0x24141C);  // the cut edge of the sheet the next hole goes through

// A small hole with the lamp behind it: the thickness of the sheet shows along the top left.
static void slit(float x, float y, float w, float h, float rot = 0, Col lamp = LAMP) { const float e = tmin(w, h) * 0.45f; ell(x, y, w + e, h + e, g_cut, g_cut, 0, 0, rot); ell(x + e * 0.35f, y + e * 0.45f, w, h, lamp, dark(lamp, 0.18f), 0, 0, rot); }
static void pin(float x, float y, float r) { ell(x, y, r, r, rgb(0xD8B470), rgb(0x7C5424), M_METAL, r * 0.4f); }  // a brass paper fastener

// The Shareware eye: a white ball with a black one stuck on it, under half a ball of skin for a lid. It looks where it was told to and thinks nothing.
static void bead(float x, float y, float r, float rot, Col skin, Col white) {
    ell(x, y, r, r, white, white, M_PLASTIC, r * 0.10f); ell(x + g_lookX * r * 0.25f, y + r * 0.30f, r * 0.46f, r * 0.50f, rgb(0x08080C), rgb(0x08080C), M_PLASTIC); ell(x, y - r * 0.62f, r * 1.12f, r * 0.62f, dark(skin, 0.10f), dark(skin, 0.10f), M_PLASTIC, 0, rot);
}
// r: size, pup: pupil, tilt: above 0 stern, below 0 weary, shut: 0 wide open, 1 nearly closed. The hole sits in a shaded hollow, so it reads from far away.
static void cEye(float x, float y, float r, float pup, float tilt, float shut, Col skin, float time, Col lamp = LAMP, Col iris = 0) {
    // An ember deep in a dark socket. No white and no pupil: with those, every beast looked like a surprised fish.
    if (shareware()) { bead(x, y, r * 0.86f, x > 0 ? -tilt * 0.75f : tilt * 0.75f, skin, iris ? light(iris, 0.6f) : lamp == LAMP ? rgb(0xFFFFFF) : lamp); return; }
    const float rot = x > 0 ? -tilt * 0.75f : x < 0 ? tilt * 0.75f : 0; const Col li = iris ? light(iris, 0.25f) : lamp; const float h = r * (0.27f - 0.13f * shut); ell(x, y, r * 1.02f, h * 2.5f, dark(skin, 0.80f), dark(skin, 0.86f), 0, 0, rot);
    if (fmodf(time + g_blink * 3.7f, 5.3f) < 0.12f) return; glow(x, y, r * 1.3f, fade(li, 0.35f)); ell(x, y + h * 0.3f, r * 0.70f, h, li, dark(li, 0.25f), 0, 0, rot); (void)pup;
}
// The jaws of a beast, bent around its snout: a dark cut with thin teeth of card left standing in it.
static void cMouth(float x, float y, float w, float h, float curve, int teeth) {
    auto cy = [&](float t) { return y - curve * t * t; }; auto th = [&](float t) { return h * 1.6f * (1 - 0.75f * t * t); }; const int N = 8, n = tclamp(teeth * 2 / 3, 4, 8); const Col in0 = mixc(g_cut, rgb(0x5C1C14), 0.45f);
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < N; i++) { const float a = -1 + 2.f * i / N, b = a + 2.f / N, k = pass ? 0.95f : 1.03f; line(x + a * w * k, cy(a), x + b * w * k, cy(b), th((a + b) / 2) * (pass ? 0.82f : 1.08f), pass ? in0 : g_cut); }
    if (teeth) for (int k = 0; k < n; k++) { const float t = -0.84f + 1.68f * k / (n - 1), H = th(t), tw = 0.62f * w / n; tri(x + t * w, cy(t) - H * 0.04f, tw, H * 0.42f, rgb(0xF0E4C8), rgb(0xC4B08C), 0, 0, PI); }
}

// What sticks out behind each balloon's body, in units of its radius. Every color has its own outline, so a crowd can be read
// by shape as well. Nothing here goes far past the body: the target is still the balloon.
static void crest(int type, Col c, float time, float wob) {
    const Col a = light(c, 0.08f), b = dark(c, 0.42f); const float o = 0.05f, s = sinf(time * 3 + wob);
    auto ears = [&](float x, float y, float w, float h, float an) { for (int i = -1; i <= 1; i += 2) tri(i * x, y, w, h, a, b, M_FOLD, o, i * an); };
    auto rays = [&](int n, float w, float l, Col p, Col q, float from = 0, float to = TAU) { for (int i = 0; i < n; i++) { const float an = from + (to - from) * i / n; tri(cosf(an) * 0.96f, sinf(an) * 1.08f, w, l, i & 1 ? p : q, b, 0, o, an + PI / 2); } };
    switch (type) {
    case B_RED: break;  // the plainest thing in the game
    case B_BLUE: for (int i = -1; i <= 1; i++) line(i * 0.42f, 0.7f, i * 0.42f + 0.10f * s, 1.32f, 0.20f, a, 0, o); break;  // wet strips
    case B_GREEN: for (int i = -1; i <= 1; i += 2) ell(i * 0.24f, -1.12f, 0.17f, 0.36f, a, b, M_FOLD, o, i * (0.55f + 0.03f * s)); break;  // two leaves
    case B_YELLOW: rays(4, 0.20f, 0.30f, a, a, 0.42f, PI + 0.35f); break;  // torn along the bottom
    case B_PINK: for (int i = 0; i < 8; i++) { const float an = (i + 0.5f) * TAU / 8; ell(cosf(an) * 0.80f, sinf(an) * 0.94f, 0.34f, 0.34f, a, b, 0, o); } break;  // a flower's outline
    case B_BLACK: ears(0.52f, -1.02f, 0.18f, 0.36f, 0.30f); break;
    case B_WHITE: rays(9, 0.15f, 0.30f, rgb(0xE8DCC0), rgb(0xE8DCC0)); break;  // splinters of bone
    case B_METAL: break;  // the iron says enough
    case B_STRIPED: for (int i = -1; i <= 1; i++) tri(i * 0.34f, 1.02f - abs(i) * 0.10f, 0.16f, 0.24f, a, b, 0, o, PI - i * 0.25f); break;
    case B_CLAY: for (int i = -1; i <= 1; i += 2) { ring(i * 0.90f, -0.22f, 0.34f, 0.25f, b); ring(i * 0.90f, -0.22f, 0.34f, 0.15f, a); } break;  // the handles of a jar
    case B_HEX: tri(0, -1.12f, 0.20f, 0.34f, a, b, M_FOLD, o); break;
    case B_FLEA: for (int i = -1; i <= 1; i += 2) { const bool up = g_seg == 0; const float kx = i * (up ? 0.95f : 1.42f), ky = up ? 0.95f : -0.50f, fx = i * (up ? 0.80f : 1.20f), fy = up ? 1.85f : 1.12f; for (int k = 0; k < 2; k++) { const float w = k ? 0 : 0.09f; const Col l = k ? a : g_cut; line(i * 0.55f, 0.45f, kx, ky, 0.27f + w, l); line(kx, ky, fx, fy, 0.16f + w, l); line(fx, fy, fx + i * 0.26f, fy + 0.04f, 0.13f + w, l); } } break;  // folded to jump, stretched out in the air
    case B_WISP: tri(0.05f * s, -1.16f, 0.52f, 0.62f, a, c, M_FOLD, o, 0.10f * s); break;  // it burns upward
    case B_BROOD: for (int i = -1; i <= 1; i++) line(i * 0.30f, -0.80f, i * 0.72f, -1.52f, 0.10f, rgb(0xC8B4B0), 0, o); break;  // threads it hangs from
    case B_ROCKET: {  // a fuse. Once somebody has hit it, it burns
        const bool lit = g_seg == 0; for (int k = 0; k < 2; k++) { const float w = k ? 0.13f : 0.22f; const Col l = k ? rgb(0xD8C090) : g_cut; line(0, -0.95f, 0.06f, -1.30f, w, l); line(0.06f, -1.30f, 0.38f, -1.52f, w, l); } if (lit) glow(0, 0, 2.1f, rgb(0xF07020, 0.6f)); else ell(0.42f, -1.55f, 0.13f, 0.13f, rgb(0xF08030), rgb(0xB03010), 0, o); break; }
    case B_SMOKE: for (int i = 0; i < 4; i++) { static const float q[4][3] = {{-0.62f, -0.78f, 0.36f}, {0.60f, -0.80f, 0.34f}, {-0.18f, -1.16f, 0.42f}, {0.30f, -1.42f, 0.28f}}; const float w = 1 + 0.08f * sinf(time * 2.3f + i * 1.9f + wob); ell(q[i][0] + 0.05f * sinf(time * 1.3f + i), q[i][1], q[i][2] * w, q[i][2] * w, rgb(0xB4AABC), rgb(0x7C7288), 0, o); } break;  // smoke goes up
    case B_TEAL: for (int i = -1; i <= 1; i += 2) for (int k = 0; k < 3; k++) tri(i * (1.00f - k * 0.10f), -0.20f + k * 0.32f, 0.13f, 0.20f, k & 1 ? c : a, b, 0, o, i * (1.35f + k * 0.25f)); break;
    case B_VIOLET: tri(-0.50f, -1.00f, 0.17f, 0.32f, a, b, M_FOLD, o, -0.35f); tri(0.84f, -0.72f, 0.17f, 0.34f, a, b, M_FOLD, o, 1.9f + 0.1f * s); break;  // one point is bent over
    case B_ORANGE: for (int i = -1; i <= 1; i++) tri(i * 0.40f, -1.10f + i * i * 0.10f, 0.24f, (i ? 0.34f : 0.46f) + 0.04f * sinf(time * 9 + i * 2 + wob), rgb(0xE8A848), rgb(0xB85428), 0, o, i * 0.30f); break;  // flames
    case B_LIME: for (int i = -1; i <= 1; i += 2) for (int k = 2; k >= 0; k--) tri(i * (0.86f + k * 0.06f), -0.50f + k * 0.30f, 0.20f, 0.36f, k & 1 ? a : c, b, M_FOLD, o, i * (0.75f + k * 0.38f)); break;  // a cobra's hood
    case B_INDIGO: ell(0.16f, -0.16f, 1.14f, 1.18f, rgb(0xD8C894), rgb(0x9C8450), 0, o); break;  // a moon coming up behind it
    case B_CRIMSON: for (int i = -1; i <= 1; i += 2) for (int k = 0; k < 3; k++) tri(i * (1.10f - k * 0.10f), -0.44f + k * 0.34f, 0.16f, 0.42f - k * 0.08f, k & 1 ? c : a, b, 0, o, i * (1.05f + k * 0.35f + 0.08f * s)); break;  // bat wings
    case B_CYAN: for (int i = -2; i <= 2; i++) tri(i * 0.28f + 0.05f * s, 1.02f + (i & 1) * 0.08f, 0.15f, 0.40f, i & 1 ? a : c, b, 0, o, PI - i * 0.14f); break;  // the hem of a sheet
    case B_LEATHER: for (int i = -1; i <= 1; i += 2) box(i * 0.84f, -0.50f, 0.18f, 0.22f, 0.03f, a, b, M_FUR, o, i * 0.5f); break;
    case B_GLASS: rays(8, 0.18f, 0.26f, rgb(0xC8A058), rgb(0xC8A058)); break;  // a rose window's rays
    case B_WAX: ell(0, 1.06f, 0.78f, 0.20f, rgb(0xB08C4C), rgb(0x5C4020), M_METAL, o); break;  // the candle's dish
    case B_COFFIN: box(0, -1.22f, 0.06f, 0.30f, 0.01f, rgb(0xB89868), rgb(0x745430), 0, o); box(0, -1.28f, 0.19f, 0.055f, 0.01f, rgb(0xB89868), rgb(0x745430), 0, o); break;
    default: break;
    }
}

// What is cut into every small balloon, in units of its radius. skin() puts mold on what is part of the skin.
// Small balloons have no eyes and no faces, only a marking. Never put two matching holes side by side: that is a pair of eyes again.
template <class F> static void balloonFace(int type, Col c, Col lo, float time, float wob, F skin) {
    auto sewn = [&](float x, float y, float w, float rot) { Push p(at(x, y, rot)); line(-w, 0, w, 0, 0.09f, g_cut); for (int k = -1; k <= 1; k++) line(k * w * 0.6f, -0.15f, k * w * 0.6f + 0.03f, 0.15f, 0.075f, rgb(0xE8D8A8)); };
    switch (type) {
    case B_RED: break;  // the least of them: a plain balloon
    case B_BLUE:  // drowned: water runs down it
        for (int i = -1; i <= 1; i++) { const float x = i * 0.34f, y = i == 0 ? 0.26f : i < 0 ? 0.02f : -0.12f; slit(x, y, 0.055f, 0.32f, 0, rgb(0xC8ECF4)); } break;
    case B_GREEN: sewn(0, 0, 0.46f, 0.55f); break;  // one seam, sewn shut
    case B_YELLOW: for (int k = 0; k < 3; k++) slit(0, -0.14f + k * 0.30f, 0.46f - k * 0.10f, 0.050f); break;  // starving: you can count the ribs
    case B_PINK: for (int i = -1; i <= 1; i++) { line(i * 0.10f, -0.98f, i * 0.44f, -0.10f, 0.07f, dark(c, 0.38f)); line(i * 0.44f, -0.10f, i * 0.10f, 0.94f, 0.07f, dark(c, 0.38f)); } break;  // no skin on it, only muscle
    case B_BLACK: for (int i = -1; i <= 1; i++) slit(i * 0.28f, 0.04f + i * 0.08f, 0.055f, i ? 0.34f : 0.44f, 0.45f, rgb(0xF4CC60)); break;  // something clawed at it
    case B_WHITE:  // bone, cracked from the top
        { static const float q[6][4] = {{0.16f, -1.0f, 0.04f, -0.66f}, {0.04f, -0.66f, 0.24f, -0.34f}, {0.24f, -0.34f, 0.06f, 0.02f}, {0.06f, 0.02f, 0.16f, 0.30f}, {0.24f, -0.34f, 0.50f, -0.20f}, {0.06f, 0.02f, -0.24f, 0.18f}}; for (int i = 0; i < 6; i++) line(q[i][0], q[i][1], q[i][2], q[i][3], 0.045f - i * 0.004f, g_cut); } break;
    case B_METAL:  // two iron bands, riveted where they cross
        box(0, 0, 0.10f, 0.92f, 0.03f, K(0x8C98A8), K(0x505C6C), M_METAL, 0.05f); box(0, -0.06f, 0.80f, 0.10f, 0.03f, K(0x8C98A8), K(0x505C6C), M_METAL, 0.05f); ell(0, -0.06f, 0.15f, 0.15f, K(0xC0C8D4), K(0x5C6878), M_METAL, 0.05f); break;
    case B_STRIPED: for (int k = 0; k < 4; k++) line(-0.27f + k * 0.18f, -0.26f, -0.29f + k * 0.18f, 0.26f, 0.055f, K(0x883C40)); line(-0.42f, 0.18f, 0.42f, -0.16f, 0.055f, K(0x883C40)); break;  // it has been counting the days
    case B_CLAY:  // a jar somebody was buried in: a thick rim and two turned grooves
        ell(0, -0.92f, 0.62f, 0.22f, light(c, 0.14f), dark(c, 0.22f), 0, 0.05f); ell(0, -0.95f, 0.45f, 0.12f, INK, INK); line(-0.80f, -0.34f, 0.80f, -0.34f, 0.075f, dark(c, 0.42f)); line(-0.82f, 0.30f, 0.82f, 0.30f, 0.075f, dark(c, 0.42f)); break;
    case B_HEX: for (int k = 0; k < 2; k++) for (int i = 0; i < 3; i++) { const float an = -PI / 2 + i * TAU / 3, bn = an + TAU / 3; line(cosf(an) * 0.60f, sinf(an) * 0.60f, cosf(bn) * 0.60f, sinf(bn) * 0.60f, k ? 0.09f : 0.19f, k ? rgb(0xF4CC70) : g_cut); } break;  // one rune
    case B_BRICK: {  // twelve of them, and each hit takes one away
        static const float q[12][3] = {{-0.31f, -0.80f, 0.28f}, {0.31f, -0.80f, 0.28f}, {-0.58f, -0.40f, 0.26f}, {0, -0.40f, 0.26f}, {0.58f, -0.40f, 0.26f}, {-0.44f, 0, 0.41f}, {0.44f, 0, 0.41f}, {-0.58f, 0.40f, 0.26f}, {0, 0.40f, 0.26f}, {0.58f, 0.40f, 0.26f}, {-0.31f, 0.80f, 0.28f}, {0.31f, 0.80f, 0.28f}}; static const int goes[12] = {4, 9, 1, 7, 11, 3, 6, 0, 10, 2, 8, 5};
        const int left = (int)ceilf(g_hpf * 12 - 0.01f); for (int i = 0; i < 12; i++) if (goes[i] < left) box(q[i][0], q[i][1], q[i][2], 0.165f, 0.02f, light(c, i % 3 == 0 ? 0.16f : 0.02f), dark(c, i % 3 == 1 ? 0.30f : 0.14f), M_CLAY, 0.035f); break; }
    case B_PIPER:  // pan pipes, as big as itself
        for (int i = 0; i < 5; i++) { const float x = -0.60f + i * 0.30f, h = 0.74f - i * 0.11f; box(x, -0.62f + h, 0.135f, h, 0.05f, K(0xE4D4A8), K(0xA08858), M_BONE, 0.05f); ell(x, -0.58f, 0.085f, 0.055f, g_cut, g_cut); } line(-0.80f, -0.20f, 0.80f, -0.20f, 0.13f, K(0x7C3024)); break;
    case B_FLEA: for (int k = 0; k < 3; k++) { const float y = -0.34f + k * 0.36f, w = 0.72f - k * 0.10f; line(-w, y, 0, y + 0.13f, 0.08f, dark(c, 0.42f)); line(0, y + 0.13f, w, y, 0.08f, dark(c, 0.42f)); } break;  // plates
    case B_WISP: { const float w = 0.05f * sinf(time * 5 + wob); for (int k = 0; k < 2; k++) { const float e = k ? 0 : 0.08f; const Col q = k ? rgb(0xE4E0A8) : rgb(0x34406C); ell(0, 0.30f, 0.38f + e, 0.40f + e, q, q); tri(w, -0.26f, 0.32f + e, 0.52f + e * 1.6f, q, q); } } break;  // a light with nobody carrying it
    case B_BROOD:  // what is waiting in there shows through
        for (int i = 0; i < 6; i++) { static const float q[6][2] = {{-0.38f, -0.24f}, {0.22f, -0.46f}, {0.48f, 0.10f}, {-0.04f, 0.10f}, {-0.46f, 0.38f}, {0.18f, 0.62f}}; const float w = 0.26f + 0.02f * sinf(time * 4 + i * 1.7f); ell(q[i][0], q[i][1], w * 1.12f, w * 1.16f, dark(c, 0.55f), dark(c, 0.62f)); put(S_BALLOON, M_RUBBER, q[i][0], q[i][1], w * 0.76f, w * 0.90f, K(BCOL[B_BLUE]), dark(K(BCOL[B_BLUE]), 0.4f), 0); } break;  // small balloons, each in its own pocket: round ones looked like berries
    case B_SLICK:  // black slime runs down it, and nothing sticks to that
        for (int k = 0; k < 2; k++) { static const float q[4][3] = {{-0.58f, 0.10f, 0.26f}, {-0.22f, 0.62f, 0.28f}, {0.20f, 0.16f, 0.24f}, {0.56f, 0.40f, 0.26f}}; const float e = k ? 0 : 0.06f; const Col w = k ? K(0x2C2434) : light(c, 0.30f); for (auto& i : q) { const float y = i[1] + 0.06f * sinf(time * 1.6f + wob + i[0] * 5); line(i[0], -0.62f, i[0], y, i[2] + e, w); ell(i[0], y, i[2] * 0.62f + e, i[2] * 0.72f + e, w, w); } ell(0, -0.66f, 0.70f + e, 0.34f + e, w, w); } line(-0.44f, -0.76f, -0.12f, -0.86f, 0.07f, rgb(0x8C7CA0)); break;
    case B_ROCKET:  // a powder keg: two iron hoops
        for (int i = -1; i <= 1; i += 2) line(-0.78f + (i > 0) * 0.14f, i * 0.44f - 0.04f, 0.78f - (i > 0) * 0.14f, i * 0.44f - 0.04f, 0.15f, K(0x4C3430), 0, 0.03f); break;
    case B_ZAPPER:  // the current shows through the split
        for (int i = -2; i <= 2; i++) tri(i * 0.30f, -1.14f + abs(i) * 0.13f, 0.07f, 0.30f, K(0xE8D070), K(0xB08828), 0, 0.04f, i * 0.38f); { static const float q[4][2] = {{0.24f, -0.62f}, {-0.20f, 0.02f}, {0.18f, 0.02f}, {-0.16f, 0.66f}}; for (int k = 0; k < 2; k++) for (int i = 0; i < 3; i++) line(q[i][0], q[i][1], q[i + 1][0], q[i + 1][1], k ? 0.085f : 0.18f, k ? rgb(0xF4ECB0) : g_cut); }
        if (sinf(time * 13 + wob * 5) > 0.3f) for (int i = -1; i <= 1; i += 2) { line(i * 0.95f, -0.3f, i * 1.25f, -0.1f, 0.05f, rgb(0xF4ECB0)); line(i * 1.25f, -0.1f, i * 1.02f, 0.14f, 0.05f, rgb(0xF4ECB0)); } break;
    case B_SMOKE:  // a brass band with three vents, and something inside is still burning
        box(0, 0.10f, 0.86f, 0.30f, 0.05f, K(0xB08C48), K(0x6C5024), 0, 0.05f); for (int i = -1; i <= 1; i++) slit(i * 0.44f, 0.10f, 0.075f, 0.20f, 0, rgb(0xF09850)); break;
    case B_BUBBLER:  // foam, coming through the skin
        for (int i = 0; i < 6; i++) { static const float q[6][3] = {{-0.72f, 0.34f, 0.28f}, {0.76f, -0.50f, 0.26f}, {0.52f, 0.72f, 0.2f}, {-0.52f, -0.80f, 0.18f}, {0.10f, 0.02f, 0.30f}, {-0.24f, -0.34f, 0.13f}}; ell(q[i][0], q[i][1], q[i][2], q[i][2], K(0xE8F4F4, 0.45f), K(0x98C8D0, 0.40f)); ring(q[i][0], q[i][1], q[i][2], 0.035f, K(0xE8F4F4, 0.8f)); } break;
    case B_MEDIC:  // a doctor's satchel: two straps and a lit cross
        for (int i = -1; i <= 1; i += 2) line(-0.80f, i * 0.58f - 0.06f, 0.80f, i * 0.58f - 0.06f, 0.10f, K(0x3C2C20), 0, 0.04f);
        for (int k = 0; k < 2; k++) { const Col q = k ? rgb(0xC8E4B0) : g_cut; const float e = k ? 0 : 0.06f; box(0, -0.06f, 0.36f + e, 0.12f + e, 0.02f, q, q); box(0, -0.06f, 0.12f + e, 0.36f + e, 0.02f, q, q); } break;
    case B_STONE:  // it carries its own
        for (int i = 0; i < 3; i++) ell((i - 1) * 0.46f, i == 1 ? -1.0f : -0.80f, 0.36f, 0.17f, K(0x64844C), K(0x3C5830), M_FUR, 0.05f); slit(0, -0.06f, 0.055f, 0.42f, 0, rgb(0xA8D0B8)); slit(0, -0.20f, 0.26f, 0.050f, 0, rgb(0xA8D0B8)); break;
    case B_DECOY:  // a goat with a target where its face should be. Try not to look
        for (int i = -1; i <= 1; i += 2) { ell(i * 0.96f, -0.18f, 0.30f, 0.11f, c, lo, M_FUR, 0.05f, i * 0.35f); curl(i * 0.78f, -0.96f, 0.44f, 0.32f, K(0xC8B890), 1.35f, i * 1.9f, -i, 0.06f); }  // horns in one piece: they were strings of beads
        ell(0, -0.02f, 0.58f, 0.58f, rgb(0xDCCCA8), rgb(0xB8A480), 0, 0.05f); ring(0, -0.02f, 0.44f, 0.13f, K(0xA83834)); ell(0, -0.02f, 0.15f, 0.15f, K(0xA83834), K(0x7C2424)); break;
    case B_TEAL:  // two in one skin
        for (int i = 0; i < 2; i++) { Push e(at(i ? 0.14f : -0.12f, i ? 0.26f : -0.30f, i ? 0.35f : -0.5f)); skin(put(S_BALLOON, M_RUBBER, 0, 0, i ? 0.44f : 0.40f, i ? 0.50f : 0.46f, K(i ? 0x4C84A8 : 0x3C7090), K(0x1C4460), 0.05f)); } break;  // one lying over the other, not side by side
    case B_VIOLET:  // bruises, one running into the next. Never one spot inside a ring: that is an eye
        { static const float q[5][5] = {{-0.34f, -0.16f, 0.30f, 0.20f, 0.5f}, {0.20f, 0.26f, 0.44f, 0.22f, -0.6f}, {0.46f, -0.18f, 0.20f, 0.15f, 0.3f}, {-0.16f, 0.58f, 0.24f, 0.14f, 0.4f}, {-0.02f, 0.06f, 0.20f, 0.12f, -0.9f}}; for (int i = 0; i < 5; i++) { const float* e = q[i]; const Col b = rgb(i & 1 ? 0x2C1038 : 0x4C1C4C, 0.60f); ell(e[0], e[1], e[2], e[3], b, b, 0, 0, e[4]); } } break;
    case B_LEATHER:  // somebody sewed this
        line(0.02f, -1.02f, -0.02f, 0, 0.055f, K(0x24160C)); line(-0.02f, 0, 0.03f, 0.98f, 0.055f, K(0x24160C)); for (int k = 0; k < 9; k++) line(-0.12f, -0.86f + k * 0.21f, 0.12f, -0.82f + k * 0.21f, 0.045f, K(0xC4B088)); break;
    case B_GLASS: for (int i = 0; i < NGLASS; i++) { const float an = -PI / 2 + i * TAU / NGLASS; Col g = K(BCOL[GLASS[i]]); ell(cosf(an) * 0.56f, sinf(an) * 0.58f, 0.32f, 0.27f, light(g, 0.18f), dark(g, 0.18f), 0, 0.07f, an); } ell(0, 0, 0.24f, 0.24f, g_cut, g_cut); ell(0.01f, 0.02f, 0.19f, 0.19f, rgb(0xF8E0A0), LAMP2); break;  // one petal for each one inside, and the lamp in the middle
    case B_WAX:  // half of it has already run down
        for (int k = 0; k < 2; k++) { static const float q[4][3] = {{-0.60f, 0.42f, 0.28f}, {-0.32f, 0.02f, 0.32f}, {0.14f, -0.22f, 0.28f}, {0.62f, 0.06f, 0.24f}}; const float o = k ? 0 : 0.07f; const Col w = k ? K(0xD4BC8C) : K(0x6C5838); for (auto& e : q) line(e[0], -0.6f, e[0], e[1] + 0.03f * sinf(time + e[0] * 9), e[2] + o, w, k ? M_CLAY : 0); ell(0, -0.66f, 0.68f + o * 0.5f, 0.36f + o * 0.5f, w, k ? K(0xBC9C68) : w, k ? M_CLAY : 0); } break;
    case B_COFFIN:  // the lid isn't quite shut
        trap(0, -0.5f, 0.52f, 0.30f, 0.6f, K(0x8C683C), K(0x6C4A2A), M_WOOD, 0.06f); trap(0, 0.30f, 0.52f, 0.56f, 0.6f, K(0x6C4A2A), K(0x8C683C), M_WOOD, 0.06f, PI); box(0, -0.24f, 0.48f, 0.075f, 0.02f, INK, INK); for (int k = 0; k < 4; k++) line(0.10f + k * 0.10f, -0.07f, 0.10f + k * 0.10f, -0.20f, 0.050f, K(0xC8B894));  // four fingers
        box(0, 0.40f, 0.050f, 0.30f, 0.01f, K(0xC8B894), K(0x94805C), M_BONE, 0.04f); box(0, 0.30f, 0.17f, 0.050f, 0.01f, K(0xC8B894), K(0x94805C), M_BONE, 0.04f); for (int i = -1; i <= 1; i += 2) for (int k = -1; k <= 1; k += 2) ell(i * 0.70f, k * 0.4f - 0.05f, 0.055f, 0.055f, K(0xB0B4BC), K(0x4C5464), M_METAL, 0.04f); break;
    case B_ORANGE: case B_LIME: case B_INDIGO: case B_CRIMSON: case B_CYAN: {  // the skin has split, and the next one is lying in there
        const Col u = K(BCOL[LADDER[rung(type) - 1]]); static const float jag[7][3] = {{0.62f, 0.10f, 0}, {0.44f, 0.24f, 0.07f}, {0.36f, 0.40f, 0.11f}, {0.18f, 0.50f, 0.13f}, {0.08f, 0.66f, 0.10f}, {-0.10f, 0.74f, 0.06f}, {-0.20f, 0.88f, 0}};
        for (int k = 0; k < 2; k++) for (int i = 0; i < 6; i++) { const float w = jag[i][2] + jag[i + 1][2]; line(jag[i][0], jag[i][1], jag[i + 1][0], jag[i + 1][1], k ? w * 0.72f + 0.01f : w + 0.07f, k ? mixc(light(u, 0.06f), dark(u, 0.30f), i / 5.f) : g_cut); }  // a ragged tear low on one side
        if (type == B_INDIGO) for (int i = 0; i < 6; i++) { static const float z[6][3] = {{-0.5f, -0.72f, 0.07f}, {0.1f, -0.84f, 0.06f}, {0.58f, -0.52f, 0.08f}, {-0.70f, 0.02f, 0.06f}, {-0.12f, -0.30f, 0.10f}, {-0.34f, 0.40f, 0.06f}}; star(z[i][0], z[i][1], z[i][2], 4, 2.6f, rgb(0xE0D8B8), rgb(0xE0D8B8)); }
        break; }  // the tear is the marking
    }
}

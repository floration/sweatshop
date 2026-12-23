#pragma once
// Included by art.h, after the paint and the small things. Everything here is drawn face up: the mouth is below the eyes (+y).
// The game is a paper lightbox, so a face is not painted on: it is cut out, and what you see through the holes is the lamp behind.
// Keep it quiet. An eye is a narrow slit, a mouth is one thin cut, and most things get by with less. No eyeballs, no grins, no
// tongues: as soon as something pulls a face it turns into a cartoon.
static const Col CWHITE = rgb(0xEBD9AE), CRED = rgb(0xA83228), LAMP = rgb(0xF6C06A), LAMP2 = rgb(0xD98238);
static float g_lookX = 0, g_lookY = 0.4f, g_blink = 0, g_faceT = 1;  // where they look (-1 to 1), when this one blinks, and the troop's own clock
static Col g_cut = rgb(0x24141C);  // the cut edge of the sheet the next hole goes through

// A small hole with the lamp behind it: the thickness of the sheet shows along the top left.
static void slit(float x, float y, float w, float h, float rot = 0, Col lamp = LAMP) { const float e = tmin(w, h) * 0.45f; ell(x, y, w + e, h + e, g_cut, g_cut, 0, 0, rot); ell(x + e * 0.35f, y + e * 0.45f, w, h, lamp, dark(lamp, 0.18f), 0, 0, rot); }
static void pin(float x, float y, float r) { ell(x, y, r, r, rgb(0xD8B470), rgb(0x7C5424), M_METAL, r * 0.4f); }  // a brass paper fastener

// r: size, pup: pupil, tilt: above 0 stern, below 0 weary, shut: 0 wide open, 1 nearly closed. The hole sits in a shaded hollow, so it reads from far away.
static void cEye(float x, float y, float r, float pup, float tilt, float shut, Col skin, float time, Col lamp = LAMP, Col iris = 0) {
    const float rot = x > 0 ? -tilt * 0.75f : x < 0 ? tilt * 0.75f : 0; const Col li = iris ? light(iris, 0.25f) : lamp; ell(x, y - r * 0.05f, r * 1.02f, r * (0.74f - 0.34f * shut), dark(skin, 0.30f), dark(skin, 0.42f), 0, 0, rot);
    if (fmodf(time + g_blink * 3.7f, 5.3f) < 0.12f) { line(x - r * 0.7f, y, x + r * 0.7f, y, r * 0.10f, dark(li, 0.5f)); return; }
    const float h = r * (0.56f - 0.30f * shut); ell(x, y, r * 0.86f, h * 1.25f, dark(skin, 0.86f), dark(skin, 0.86f), 0, 0, rot); ell(x + r * 0.02f, y + h * 0.14f, r * 0.76f, h, li, dark(li, 0.25f), 0, 0, rot);
    if (pup > 0) ell(x + g_lookX * r * 0.26f, y + h * 0.1f, tmin(pup, r * 0.16f), h * 0.92f, INK, INK);
}
// The jaws of a beast, bent around its snout: a dark cut with thin teeth of card left standing in it.
static void cMouth(float x, float y, float w, float h, float curve, int teeth) {
    auto cy = [&](float t) { return y - curve * t * t; }; auto th = [&](float t) { return h * 1.6f * (1 - 0.75f * t * t); }; const int N = 8, n = teeth + teeth / 2; const Col in0 = mixc(g_cut, rgb(0x5C1C14), 0.45f);
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < N; i++) { const float a = -1 + 2.f * i / N, b = a + 2.f / N, k = pass ? 0.95f : 1.03f; line(x + a * w * k, cy(a), x + b * w * k, cy(b), th((a + b) / 2) * (pass ? 0.82f : 1.08f), pass ? in0 : g_cut); }
    for (int k = 0; k < n; k++) { const float t = -0.84f + 1.68f * k / (n - 1), H = th(t), tw = 0.42f * w / n; tri(x + t * w, cy(t) - H * 0.12f, tw, H * (k & 1 ? 0.26f : 0.34f), rgb(0xD8C8A4), rgb(0x9C8864), 0, 0, PI); if (k + 1 < n && !(k & 1)) { const float u = t + 0.84f / (n - 1); tri(x + u * w, cy(u) + H * 0.22f, tw * 0.8f, H * 0.18f, rgb(0xC4B08C), rgb(0x8C7858)); } }
}

// A troop's head from above, looking up the page: an ape's skull in layered card. Heavy brow, narrow eyes under it, a long muzzle, and a mouth that stays shut.
static void head(float r, int f0, int f1, int s0, int s1, float er, int iris = 0xD09030) {
    const float lx = g_lookX, ly = g_lookY; g_lookX = 0; g_lookY = 0.55f; Push u(at(0, 0, PI, r * 0.94f)); const float o = OW / r, e = tmin(er / r, 0.36f); (void)iris; const Col fur = K(f0), fur1 = K(f1), mask = mixc(K(s0), fur1, 0.24f), mask1 = mixc(K(s1), fur1, 0.42f), keep = g_cut; g_cut = dark(mask1, 0.75f);
    for (int i = -1; i <= 1; i += 2) { ell(i * 0.92f, 0.02f, e * 0.80f, e * 0.98f, fur, fur1, M_FUR, o * 0.8f); ell(i * 0.95f, 0.05f, e * 0.42f, e * 0.60f, dark(mask1, 0.25f), dark(mask1, 0.5f)); }
    for (int k = 1; k >= 0; k--) for (int i = -6; i <= 6; i++) { const float an = -PI / 2 + (i + k * 0.5f) * 0.29f; tri(cosf(an) * (0.88f + k * 0.07f), -0.06f + sinf(an) * (0.88f + k * 0.07f), 0.13f, 0.22f, k ? fur1 : mixc(fur, fur1, i & 1 ? 0.45f : 0.15f), fur1, M_FUR, o * 0.4f, an + PI / 2); }  // short fur, two rows
    ell(0, -0.04f, 0.90f, 0.94f, fur, fur1, M_FUR, o); ell(0, -0.42f, 0.50f, 0.40f, light(fur, 0.07f), fur, M_FUR, o * 0.4f);
    ell(0, 0.28f, 0.68f, 0.52f, mask, mask1, 0, o * 0.5f); for (int i = -1; i <= 1; i += 2) cEye(i * 0.33f, 0.21f, 0.27f, 0.05f, 0.42f, 0.35f, mask1, g_faceT);
    ell(0, -0.04f, 0.70f, 0.18f, fur, fur1, M_FUR, o * 0.5f); tri(0, 0.30f, 0.13f, 0.26f, light(mask, 0.05f), mask1, M_FOLD, 0);  // the brow, and the ridge of the nose
    ell(0, 0.68f, 0.44f, 0.33f, light(mask, 0.10f), mask1, 0, o * 0.5f); for (int i = -1; i <= 1; i += 2) ell(i * 0.085f, 0.55f, 0.05f, 0.032f, g_cut, g_cut, 0, 0, i * 0.5f);
    for (int i = -1; i <= 1; i += 2) { line(0, 0.775f, i * 0.16f, 0.785f, 0.035f, g_cut); line(i * 0.16f, 0.785f, i * 0.30f, 0.84f, 0.028f, g_cut); } g_lookX = lx; g_lookY = ly; g_cut = keep;
}
// Two eyes looking up the page, for heads drawn without head().
static void glare(float x, float y, float gap, float r, Col skin) { const float lx = g_lookX, ly = g_lookY; g_lookX = 0; g_lookY = 0.55f; Push u(at(x, y, PI)); for (int i = -1; i <= 1; i += 2) cEye(i * gap, 0, r, r * 0.2f, 0.5f, 0.4f, skin, g_faceT); g_lookX = lx; g_lookY = ly; }

// What sticks out behind each balloon's body, in units of its radius. Every color has its own outline, so a crowd can be read
// by shape as well. Nothing here goes far past the body: the target is still the balloon.
static void crest(int type, Col c, float time, float wob) {
    const Col a = light(c, 0.08f), b = dark(c, 0.42f); const float o = 0.05f, s = sinf(time * 3 + wob);
    auto ears = [&](float x, float y, float w, float h, float an) { for (int i = -1; i <= 1; i += 2) tri(i * x, y, w, h, a, b, M_FOLD, o, i * an); };
    auto rays = [&](int n, float w, float l, Col p, Col q, float from = 0, float to = TAU) { for (int i = 0; i < n; i++) { const float an = from + (to - from) * i / n; tri(cosf(an) * 0.96f, sinf(an) * 1.08f, w, l, i & 1 ? p : q, b, 0, o, an + PI / 2); } };
    switch (type) {
    case B_RED: for (int i = -2; i <= 2; i++) tri(i * 0.20f, -1.10f + abs(i) * 0.07f, 0.13f, i & 1 ? 0.18f : 0.28f, a, b, 0, o, i * 0.26f); break;  // points along the top
    case B_BLUE: for (int i = -2; i <= 2; i++) { const float x = i * 0.34f; line(x, 0.7f, x + 0.10f * s, 1.12f, 0.15f, i & 1 ? a : b, 0, o); line(x + 0.10f * s, 1.12f, x - 0.08f * s, 1.42f, 0.09f, i & 1 ? a : b, 0, o); } break;  // wet strips
    case B_GREEN: for (int i = -2; i <= 2; i++) if (i) ell(i * 0.24f, -1.10f + abs(i) * 0.06f, 0.12f, 0.32f, i & 1 ? a : dark(c, 0.15f), b, M_FOLD, o, i * (0.42f + 0.03f * s)); break;  // leaves
    case B_YELLOW: rays(7, 0.12f, 0.24f, a, c, 0.35f, PI - 0.05f); break;  // torn along the bottom
    case B_PINK: for (int i = 0; i < 15; i++) { const float an = i * TAU / 15; ell(cosf(an) * 0.92f, sinf(an) * 1.06f, 0.18f, 0.18f, i & 1 ? a : dark(c, 0.15f), b, 0, o); } break;  // a ruff
    case B_BLACK: ears(0.52f, -1.02f, 0.18f, 0.36f, 0.30f); break;
    case B_WHITE: rays(18, 0.07f, 0.26f, rgb(0xD8C8A4), rgb(0xA8946C)); break;  // splinters of bone
    case B_METAL: for (int i = -3; i <= 3; i++) line(0, -0.8f, sinf(i * 0.22f + 0.04f * s) * 0.76f, -0.72f - cosf(i * 0.22f) * 0.66f, 0.13f, i & 1 ? rgb(0x7C2C30) : rgb(0x54181E), 0, o); break;  // a plume
    case B_STRIPED: for (int i = -1; i <= 1; i++) tri(i * 0.34f, 1.02f - abs(i) * 0.10f, 0.16f, 0.24f, a, b, 0, o, PI - i * 0.25f); break;
    case B_CLAY: for (int i = -1; i <= 1; i += 2) for (int k = 0; k < 3; k++) box(i * (0.92f - k * 0.10f), -0.35f + k * 0.42f, 0.16f, 0.14f, 0.02f, k & 1 ? c : a, b, 0, o); for (int i = -1; i <= 1; i++) box(i * 0.34f, -1.04f, 0.12f, 0.15f, 0.02f, a, b, 0, o); break;  // battlements
    case B_TEAL: for (int i = -1; i <= 1; i += 2) for (int k = 0; k < 3; k++) tri(i * (1.00f - k * 0.10f), -0.20f + k * 0.32f, 0.13f, 0.20f, k & 1 ? c : a, b, 0, o, i * (1.35f + k * 0.25f)); break;
    case B_VIOLET: tri(-0.50f, -1.00f, 0.17f, 0.32f, a, b, M_FOLD, o, -0.35f); tri(0.84f, -0.72f, 0.17f, 0.34f, a, b, M_FOLD, o, 1.9f + 0.1f * s); break;  // one point is bent over
    case B_ORANGE: for (int i = -3; i <= 3; i++) tri(i * 0.25f, -1.10f + i * i * 0.05f, 0.13f, 0.32f + 0.04f * sinf(time * 9 + i * 2 + wob), i & 1 ? rgb(0xD89848) : rgb(0xB85428), rgb(0x6C2418), 0, o, i * 0.22f); break;  // flames
    case B_LIME: for (int i = -1; i <= 1; i += 2) for (int k = 2; k >= 0; k--) tri(i * (0.86f + k * 0.06f), -0.50f + k * 0.30f, 0.20f, 0.36f, k & 1 ? a : c, b, M_FOLD, o, i * (0.75f + k * 0.38f)); break;  // a cobra's hood
    case B_INDIGO: ell(0.16f, -0.16f, 1.14f, 1.18f, rgb(0xD8C894), rgb(0x9C8450), 0, o); break;  // a moon coming up behind it
    case B_CRIMSON: for (int i = -1; i <= 1; i += 2) for (int k = 0; k < 3; k++) tri(i * (1.10f - k * 0.10f), -0.44f + k * 0.34f, 0.16f, 0.42f - k * 0.08f, k & 1 ? c : a, b, 0, o, i * (1.05f + k * 0.35f + 0.08f * s)); break;  // bat wings
    case B_CYAN: for (int i = -2; i <= 2; i++) tri(i * 0.28f + 0.05f * s, 1.02f + (i & 1) * 0.08f, 0.15f, 0.40f, i & 1 ? a : c, b, 0, o, PI - i * 0.14f); break;  // the hem of a sheet
    case B_LEATHER: for (int i = -1; i <= 1; i += 2) box(i * 0.84f, -0.50f, 0.18f, 0.22f, 0.03f, a, b, M_FUR, o, i * 0.5f); break;
    case B_GLASS: rays(16, 0.09f, 0.22f, rgb(0xC8A058), rgb(0x94642C)); break;  // a rose window's rays
    case B_WAX: ell(0, 1.06f, 0.78f, 0.20f, rgb(0xB08C4C), rgb(0x5C4020), M_METAL, o); break;  // the candle's dish
    case B_COFFIN: box(0, -1.22f, 0.06f, 0.30f, 0.01f, rgb(0xB89868), rgb(0x745430), 0, o); box(0, -1.28f, 0.19f, 0.055f, 0.01f, rgb(0xB89868), rgb(0x745430), 0, o); break;
    default: break;
    }
}
// Small holes along the top of the sheet, where there is room.
static void perforate(int type) {
    static const int skip[] = {B_BLUE, B_PINK, B_COFFIN, B_WAX, B_STONE, B_ZAPPER, B_MEDIC, B_VIOLET, B_INDIGO, B_ORANGE, B_LEATHER, B_DECOY, B_SLICK, B_BUBBLER, B_ROCKET, B_WHITE, B_METAL, B_CLAY, B_GLASS}; for (int t : skip) if (t == type) return;
    for (int i = -2; i <= 2; i++) { const float an = -PI / 2 + i * 0.36f; slit(cosf(an) * 0.80f, sinf(an) * 0.90f, 0.025f, 0.075f, an + PI / 2); }
}

// What is cut into every small balloon, in units of its radius. skin() puts mold on what is part of the skin.
template <class F> static void balloonFace(int type, Col c, Col lo, float time, float wob, F skin) {
    auto both = [&](float x, float y, float r, float tilt, float shut, Col lamp = LAMP) { for (int i = -1; i <= 1; i += 2) cEye(i * x, y, r, 0, tilt, 0.80f + shut * 0.35f, dark(c, 0.05f), time, lamp); };  // no pupils: they are holes, not eyes
    auto socket = [&](float x, float y, float w, float h, Col em, float rot = 0) { ell(x, y, w, h, dark(g_cut, 0.35f), dark(g_cut, 0.55f), 0, 0.04f, rot); ell(x + g_lookX * w * 0.22f, y + h * 0.10f + g_lookY * h * 0.15f, w * 0.24f, w * 0.24f, light(em, 0.35f), em); };  // hollow, with something still burning far inside
    auto sewn = [&](float x, float y, float w, float rot) { Push p(at(x, y, rot)); line(-w, 0, w, 0, 0.055f, g_cut); for (int k = -1; k <= 1; k++) line(k * w * 0.6f, -0.08f, k * w * 0.6f + 0.02f, 0.08f, 0.035f, rgb(0xC8B48C)); };
    switch (type) {
    case B_RED: both(0.32f, -0.08f, 0.27f, 0.50f, 0.45f); break;  // the least of them
    case B_BLUE:  // drowned: the water has worn two channels down from the eyes
        for (int i = -1; i <= 1; i += 2) { slit(i * 0.36f, 0.34f, 0.030f, 0.26f, 0, rgb(0xA8D0D8)); const float f = fmodf(time * 0.5f + i * 0.25f + wob, 1.f); ell(i * 0.36f, 0.12f + f * 0.46f, 0.045f, 0.075f, rgb(0xE4F4F4), rgb(0xA8D0D8)); } both(0.36f, -0.10f, 0.28f, -0.45f, 0.55f, rgb(0xC8E4E0)); break;
    case B_GREEN: cEye(0.32f, -0.12f, 0.29f, 0, 0.45f, 0.95f, dark(c, 0.05f), time); sewn(-0.34f, -0.10f, 0.22f, 0.25f); break;  // one eye was enough
    case B_YELLOW: both(0.32f, -0.20f, 0.25f, -0.10f, 0.0f); for (int k = 0; k < 4; k++) slit(0, 0.22f + k * 0.15f, 0.34f - k * 0.065f, 0.024f); break;  // starving: you can count the ribs
    case B_PINK: for (int i = -3; i <= 3; i++) if (i) { line(i * 0.09f, -0.98f, i * 0.25f, -0.42f, 0.040f, dark(c, 0.38f)); line(i * 0.25f, 0.20f, i * 0.10f, 0.94f, 0.040f, dark(c, 0.38f)); } both(0.33f, -0.12f, 0.25f, 0.10f, 0.05f); break;  // no skin on it: muscle, and eyes that can't close
    case B_BLACK: both(0.34f, -0.12f, 0.30f, 0.60f, 0.45f, rgb(0xF4CC60)); break;  // you only see what it wants you to see
    case B_WHITE:  // a skull that floats
        for (int i = -1; i <= 1; i += 2) socket(i * 0.33f, -0.10f, 0.23f, 0.25f, rgb(0xB84828), i * 0.25f); tri(0, 0.22f, 0.07f, 0.12f, g_cut, g_cut); line(-0.34f, 0.50f, 0.34f, 0.50f, 0.035f, g_cut); for (int i = -3; i <= 3; i++) line(i * 0.10f, 0.42f, i * 0.10f, 0.59f, 0.028f, g_cut); line(0.16f, -1.0f, 0.08f, -0.76f, 0.035f, g_cut); line(0.08f, -0.76f, 0.20f, -0.54f, 0.030f, g_cut); break;
    case B_METAL:  // a helmet with somebody in it
        box(0, -0.14f, 0.72f, 0.13f, 0.03f, K(0x707C8C), K(0x444E5C), M_METAL, 0.05f); box(0, -0.14f, 0.60f, 0.050f, 0.02f, INK, INK); for (int i = -1; i <= 1; i += 2) ell(i * 0.27f + g_lookX * 0.08f, -0.14f, 0.085f, 0.030f, rgb(0xE8A050), rgb(0xB85828)); box(0, 0.20f, 0.055f, 0.46f, 0.02f, K(0x98A4B4), K(0x5C6878), M_FOLD, 0.04f); for (int i = -2; i <= 2; i++) if (i) slit(i * 0.16f, 0.40f, 0.022f, 0.13f); break;
    case B_STRIPED: both(0.31f, -0.12f, 0.26f, 0.55f, 0.65f); line(0.50f, -0.56f, 0.60f, 0.26f, 0.035f, K(0x883C40)); for (int k = 0; k < 3; k++) line(0.46f + k * 0.03f, 0.10f - k * 0.20f, 0.65f, 0.07f - k * 0.20f, 0.028f, K(0x883C40)); break;  // years inside, and nothing learned
    case B_CLAY:  // a golem's face, pushed in with two thumbs
        for (int i = -1; i <= 1; i += 2) { box(i * 0.33f, -0.10f, 0.20f, 0.10f, 0.03f, INK, INK); ell(i * 0.33f + g_lookX * 0.07f, -0.09f, 0.07f, 0.045f, rgb(0xF0B050), rgb(0xC06828)); } box(0, -0.32f, 0.64f, 0.10f, 0.04f, light(c, 0.05f), lo, M_CLAY, 0.05f); for (int k = 0; k < 2; k++) line(-0.60f + k * 0.35f, 0.30f + k * 0.28f, 0.25f + k * 0.35f, 0.30f + k * 0.28f, 0.030f, dark(c, 0.45f)); break;
    case B_SLICK:  // it can't keep its own face up
        for (int i = 0; i < 3; i++) { const float d = 0.16f * sinf(time * 1.6f + wob + i * 2); ell((i - 1) * 0.46f, 0.82f + (i == 1) * 0.2f + d, 0.12f, 0.25f, c, lo, M_RUBBER, 0.05f); } ring(0, -0.08f, 0.80f, 0.06f, K(0x58A8A0, 0.6f), 0.6f, -2.2f); ring(0, -0.08f, 0.68f, 0.05f, K(0xA86898, 0.55f), 0.5f, -2.2f);
        cEye(-0.30f, -0.18f, 0.25f, 0.03f, -0.3f, 0.5f, dark(c, 0.15f), time); cEye(0.34f, 0.06f + 0.03f * sinf(time * 1.3f), 0.21f, 0.03f, -0.6f, 0.6f, dark(c, 0.15f), time); break;
    case B_ROCKET:  // a porthole, and a lamp inside
        ell(0, -0.22f, 0.42f, 0.42f, K(0x9CA4B0), K(0x505A6C), M_METAL, 0.05f); for (int i = 0; i < 8; i++) ell(cosf(i * TAU / 8 + 0.3f) * 0.355f, -0.22f + sinf(i * TAU / 8 + 0.3f) * 0.355f, 0.028f, 0.028f, INK, INK); ell(0, -0.22f, 0.27f, 0.27f, g_cut, g_cut); ell(0.02f, -0.20f, 0.23f, 0.23f, rgb(0xF0A050), rgb(0x9C2C18)); line(-0.24f, -0.20f, 0.24f, -0.20f, 0.035f, g_cut); line(0, -0.46f, 0, 0.04f, 0.035f, g_cut); for (int k = -1; k <= 1; k++) slit(k * 0.20f, 0.54f, 0.030f, 0.13f); break;
    case B_ZAPPER:  // the current shows through the split
        for (int i = -2; i <= 2; i++) tri(i * 0.30f, -1.14f + abs(i) * 0.13f, 0.07f, 0.30f, K(0xE8D070), K(0xB08828), 0, 0.04f, i * 0.38f); both(0.34f, -0.18f, 0.24f, 0.30f, 0.2f, rgb(0xF4ECB0)); for (int k = 0; k < 2; k++) for (int i = 0; i < 6; i++) line(-0.48f + i * 0.16f, 0.40f + (i & 1 ? 0.09f : -0.09f), -0.32f + i * 0.16f, 0.40f + (i & 1 ? -0.09f : 0.09f), k ? 0.045f : 0.12f, k ? rgb(0xF4ECB0) : g_cut);
        if (sinf(time * 13 + wob * 5) > 0.3f) for (int i = -1; i <= 1; i += 2) { line(i * 0.95f, -0.3f, i * 1.25f, -0.1f, 0.05f, rgb(0xF4ECB0)); line(i * 1.25f, -0.1f, i * 1.02f, 0.14f, 0.05f, rgb(0xF4ECB0)); } break;
    case B_SMOKE:  // hollow, and something inside is still burning
        for (int i = 0; i < 5; i++) { static const float q[5][3] = {{-0.74f, 0.24f, 0.3f}, {0.76f, 0.18f, 0.32f}, {-0.5f, 0.74f, 0.36f}, {0.5f, 0.70f, 0.38f}, {0, 0.92f, 0.36f}}; const float w = 1 + 0.08f * sinf(time * 2.3f + i * 1.9f + wob); ell(q[i][0], q[i][1], q[i][2] * w, q[i][2] * w, K(0xA49CB0), K(0x6C6480), M_CLAY, 0.05f); }
        for (int i = -1; i <= 1; i += 2) socket(i * 0.32f, -0.22f, 0.19f, 0.24f, rgb(0xA878C8), i * 0.2f); for (int i = 0; i < 2; i++) { const float f = fmodf(time * 0.5f + i * 0.5f, 1.f); ell(sinf(f * 5) * 0.12f, 0.24f - f * 1.1f, 0.10f + f * 0.14f, 0.10f + f * 0.14f, K(0xB0A8BC, 0.7f * (1 - f)), K(0x8C84A0, 0.7f * (1 - f))); } break;
    case B_BUBBLER:  // asleep in there, or pretending
        both(0.31f, -0.12f, 0.25f, -0.20f, 1.0f, rgb(0xC8E8E4)); for (int i = 0; i < 4; i++) { static const float q[4][3] = {{-0.72f, 0.34f, 0.28f}, {0.76f, -0.50f, 0.26f}, {0.52f, 0.72f, 0.2f}, {-0.52f, -0.80f, 0.18f}}; ell(q[i][0], q[i][1], q[i][2], q[i][2], K(0xE8F4F4, 0.45f), K(0x98C8D0, 0.40f)); ring(q[i][0], q[i][1], q[i][2], 0.035f, K(0xE8F4F4, 0.8f)); } break;
    case B_MEDIC:  // the beak keeps the smell out
        line(-0.88f, -0.24f, 0.88f, -0.24f, 0.10f, K(0x3C2C20), 0, 0.04f); tri(0, 0.44f, 0.30f, 0.74f, K(0xC4B490), K(0x84704C), M_FOLD, 0.06f, PI); for (int k = 0; k < 3; k++) line(-0.15f + k * 0.03f, 0.16f + k * 0.22f, 0.15f - k * 0.03f, 0.16f + k * 0.22f, 0.028f, K(0x5C4830));
        for (int i = -1; i <= 1; i += 2) { ell(i * 0.35f, -0.24f, 0.25f, 0.25f, K(0xA88048), K(0x5C401C), M_METAL, 0.05f); ell(i * 0.35f, -0.24f, 0.18f, 0.18f, INK, INK); ell(i * 0.35f + g_lookX * 0.05f, -0.21f, 0.12f, 0.060f, rgb(0x9CC898), rgb(0x3C7850)); } slit(0, -0.76f, 0.17f, 0.035f); slit(0, -0.76f, 0.035f, 0.17f); break;
    case B_STONE:  // it carries its own
        for (int i = 0; i < 3; i++) ell((i - 1) * 0.46f, i == 1 ? -1.0f : -0.80f, 0.36f, 0.17f, K(0x64844C), K(0x3C5830), M_FUR, 0.05f); slit(0, -0.42f, 0.045f, 0.24f); slit(0, -0.50f, 0.15f, 0.040f); both(0.32f, 0.16f, 0.23f, 0.45f, 0.6f, rgb(0xA8D0B8)); break;
    case B_DECOY:  // a goat with a target where its face should be. Try not to look
        for (int i = -1; i <= 1; i += 2) { ell(i * 0.96f, -0.18f, 0.30f, 0.11f, c, lo, M_FUR, 0.05f, i * 0.35f); for (int k = 0; k < 6; k++) { const float a = -1.9f + k * 0.62f, R = 0.40f - k * 0.035f; ell(i * (0.74f + cosf(a) * R), -0.86f + sinf(a) * R, 0.15f - k * 0.018f, 0.15f - k * 0.018f, K(k & 1 ? 0xB4A484 : 0x8C7C5C), K(0x5C5038), M_BONE, 0.04f); } }
        ell(0, -0.02f, 0.58f, 0.58f, rgb(0xDCCCA8), rgb(0xB8A480), 0, 0.05f); ring(0, -0.02f, 0.44f, 0.13f, K(0xA83834)); ell(0, -0.02f, 0.15f, 0.15f, K(0xA83834), K(0x7C2424)); slit(g_lookX * 0.06f, -0.02f, 0.085f, 0.026f); break;
    case B_TEAL:  // two in one skin
        for (int i = -1; i <= 1; i += 2) { const float x = i * 0.42f, y = 0.02f + i * 0.12f; skin(ell(x, y, 0.44f, 0.64f, K(0x4C84A8), K(0x1C4460), M_RUBBER, 0.05f, i * 0.10f)); for (int k = -1; k <= 1; k += 2) { Push e(at(x, y - 0.14f)); cEye(k * 0.17f, 0, 0.15f, 0, i > 0 ? 0.5f : -0.4f, 0.9f, K(0x34607C), time + i); } } break;
    case B_VIOLET:  // you should see the other one
        ell(-0.34f, -0.14f, 0.34f, 0.27f, K(0x5C2C54), K(0x341438), M_RUBBER); sewn(-0.34f, -0.12f, 0.22f, -0.12f); cEye(0.32f, -0.12f, 0.27f, 0, 0.50f, 0.95f, dark(c, 0.05f), time); ell(0.34f, 0.40f, 0.22f, 0.13f, K(0x3C1444, 0.6f), K(0x3C1444, 0.6f), 0, 0, -0.6f); break;
    case B_LEATHER:  // somebody sewed this
        line(0.02f, -1.02f, -0.02f, -0.42f, 0.055f, K(0x24160C)); line(-0.02f, 0.62f, 0.03f, 0.98f, 0.055f, K(0x24160C)); for (int k = 0; k < 4; k++) line(-0.11f, -0.94f + k * 0.15f, 0.11f, -0.91f + k * 0.15f, 0.040f, K(0xC4B088)); for (int i = -1; i <= 1; i += 2) sewn(i * 0.35f, -0.10f, 0.22f, i * -0.18f);
        line(-0.44f, 0.38f, 0.44f, 0.38f, 0.060f, g_cut); for (int k = 0; k < 6; k++) line(-0.38f + k * 0.152f, 0.28f, -0.36f + k * 0.152f, 0.48f, 0.040f, K(0xC4B088)); break;
    case B_GLASS: for (int i = 0; i < NGLASS; i++) { const float an = -PI / 2 + i * TAU / NGLASS; Col g = K(BCOL[GLASS[i]]); ell(cosf(an) * 0.56f, sinf(an) * 0.58f, 0.32f, 0.27f, light(g, 0.18f), dark(g, 0.18f), 0, 0.07f, an); } ell(0, 0, 0.24f, 0.24f, g_cut, g_cut); ell(0.01f, 0.02f, 0.19f, 0.19f, rgb(0xF8E0A0), LAMP2); break;  // one petal for each one inside, and the lamp in the middle
    case B_WAX:  // half of the face is already gone
        both(0.33f, 0.08f, 0.25f, -0.50f, 0.40f); for (int k = 0; k < 2; k++) { static const float q[4][3] = {{-0.60f, 0.42f, 0.28f}, {-0.32f, 0.02f, 0.32f}, {0.14f, -0.22f, 0.28f}, {0.62f, 0.06f, 0.24f}}; const float o = k ? 0 : 0.07f; const Col w = k ? K(0xD4BC8C) : K(0x6C5838); for (auto& e : q) line(e[0], -0.6f, e[0], e[1] + 0.03f * sinf(time + e[0] * 9), e[2] + o, w, k ? M_CLAY : 0); ell(0, -0.66f, 0.68f + o * 0.5f, 0.36f + o * 0.5f, w, k ? K(0xBC9C68) : w, k ? M_CLAY : 0); } break;
    case B_COFFIN:  // the lid isn't quite shut
        trap(0, -0.5f, 0.52f, 0.30f, 0.6f, K(0x8C683C), K(0x6C4A2A), M_WOOD, 0.06f); trap(0, 0.30f, 0.52f, 0.56f, 0.6f, K(0x6C4A2A), K(0x8C683C), M_WOOD, 0.06f, PI); box(0, -0.24f, 0.48f, 0.075f, 0.02f, INK, INK); for (int i = -1; i <= 1; i += 2) { ell(i * 0.19f + g_lookX * 0.04f, -0.235f, 0.10f, 0.032f, rgb(0xF4CC70), rgb(0xC88030)); for (int k = 0; k < 3; k++) line(i * (0.18f + k * 0.10f), -0.09f, i * (0.18f + k * 0.10f), -0.19f, 0.045f, K(0xC8B894)); }
        box(0, 0.40f, 0.050f, 0.30f, 0.01f, K(0xC8B894), K(0x94805C), M_BONE, 0.04f); box(0, 0.30f, 0.17f, 0.050f, 0.01f, K(0xC8B894), K(0x94805C), M_BONE, 0.04f); for (int i = -1; i <= 1; i += 2) for (int k = -1; k <= 1; k += 2) ell(i * 0.70f, k * 0.4f - 0.05f, 0.055f, 0.055f, K(0xB0B4BC), K(0x4C5464), M_METAL, 0.04f); break;
    case B_ORANGE: case B_LIME: case B_INDIGO: case B_CRIMSON: case B_CYAN: {  // the skin has split, and the next one is lying in there
        const Col u = K(BCOL[LADDER[rung(type) - 1]]); static const float jag[7][3] = {{0.62f, 0.10f, 0}, {0.44f, 0.24f, 0.07f}, {0.36f, 0.40f, 0.11f}, {0.18f, 0.50f, 0.13f}, {0.08f, 0.66f, 0.10f}, {-0.10f, 0.74f, 0.06f}, {-0.20f, 0.88f, 0}};
        for (int k = 0; k < 2; k++) for (int i = 0; i < 6; i++) { const float w = jag[i][2] + jag[i + 1][2]; line(jag[i][0], jag[i][1], jag[i + 1][0], jag[i + 1][1], k ? w * 0.72f + 0.01f : w + 0.07f, k ? mixc(light(u, 0.06f), dark(u, 0.30f), i / 5.f) : g_cut); }  // a ragged tear low on one side
        if (type == B_ORANGE) both(0.33f, -0.22f, 0.26f, 0.50f, 0.4f, rgb(0xF8C060)); else if (type == B_LIME) both(0.35f, -0.24f, 0.28f, 0.40f, 0.1f, rgb(0xE8D870));
        else if (type == B_INDIGO) { both(0.33f, -0.20f, 0.26f, -0.20f, 0.9f, rgb(0xC8CCE8)); for (int i = 0; i < 4; i++) { static const float z[4][2] = {{-0.5f, -0.72f}, {0.1f, -0.84f}, {0.58f, -0.62f}, {-0.76f, 0.1f}}; star(z[i][0], z[i][1], 0.07f, 4, 2.6f, rgb(0xE0D8B8), rgb(0xE0D8B8)); } }
        else if (type == B_CRIMSON) both(0.33f, -0.22f, 0.29f, 0.70f, 0.4f, rgb(0xF0A060)); else for (int i = -1; i <= 1; i += 2) socket(i * 0.33f, -0.24f, 0.19f, 0.25f, rgb(0xC0E4E4), i * 0.15f);
        break; }
    }
}

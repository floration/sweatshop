#pragma once
// Included by art.h, after the paint and the small things. Everything here is drawn face up: the mouth is below the eyes (+y).
// The game is a paper lightbox, so a face is not painted on: it is cut out, and what you see through the holes is the lamp behind.
// An eye is a hole with a paper pupil hanging in it, a lid is a fold, and teeth are the bits the knife left standing.
static const Col CWHITE = rgb(0xFFF0B0), CRED = rgb(0xE02828), LAMP = rgb(0xFFCC66), LAMP2 = rgb(0xFF9838);
static float g_lookX = 0, g_lookY = 0.4f, g_blink = 0, g_faceT = 1;  // where the pupils go (-1 to 1), when this one blinks, and the troop's own clock
static Col g_cut = rgb(0x30141C);  // the cut edge of the sheet the next mouth goes through

// A small hole with the lamp behind it: the thickness of the sheet shows along the top left.
static void slit(float x, float y, float w, float h, float rot = 0, Col lamp = LAMP) { const float e = tmin(w, h) * 0.45f; ell(x, y, w + e, h + e, g_cut, g_cut, 0, 0, rot); ell(x + e * 0.35f, y + e * 0.45f, w, h, lamp, dark(lamp, 0.12f), 0, 0, rot); }
static void pin(float x, float y, float r) { ell(x, y, r, r, rgb(0xFFE090), rgb(0xA86820), M_METAL, r * 0.4f); }  // a brass paper fastener

// r: size, pup: pupil, tilt: above 0 angry, below 0 sad, shut: 0 wide open, 1 half closed
static void cEye(float x, float y, float r, float pup, float tilt, float shut, Col skin, float time, Col white = CWHITE, Col iris = 0) {
    const float o = r * 0.22f; if (fmodf(time + g_blink * 3.7f, 4.7f) < 0.12f) { ell(x, y, r * 1.1f, r * 1.1f, skin, dark(skin, 0.2f), M_FUR, o); line(x - r * 0.8f, y + r * 0.2f, x + r * 0.8f, y + r * 0.2f, r * 0.20f, LAMP); return; }
    ell(x, y, r * 1.20f, r * 1.20f, dark(skin, 0.70f), dark(skin, 0.55f)); ell(x + r * 0.06f, y + r * 0.10f, r * 0.98f, r * 0.98f, white, dark(white, 0.10f));
    const float px = x + g_lookX * (r - pup) * 0.62f, py = y + g_lookY * (r - pup) * 0.62f + shut * r * 0.16f; if (iris) ell(px, py, pup * 1.85f, pup * 1.85f, iris, dark(iris, 0.3f), 0, o * 0.5f); ell(px, py, pup * 1.1f, pup * 1.1f, INK, INK, 0, o * 0.5f);
    if (shut > 0) { const float a = (x > 0 ? -tilt : x < 0 ? tilt : 0), up = r * (0.72f - 0.72f * shut); pie(x + sinf(a) * up, y - cosf(a) * up, r * 1.22f, PI / 2, -PI / 2 + a, light(skin, 0.10f), skin, 0, o); }
}
// A mouth bent like a smile (curve above 0) or a frown. kind 0: jagged from both sides, 1: a grille of bars, 2: an open hole
static void cMouth(float x, float y, float w, float h, float curve, int teeth, int kind = 0, Col lamp = LAMP) {
    auto cy = [&](float t) { return y - curve * t * t; }; auto th = [&](float t) { return h * 2 * (1 - 0.6f * t * t); }; const int N = 8; const Col cut = g_cut;
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < N; i++) { const float a = -1 + 2.f * i / N, b = a + 2.f / N, k = pass ? 0.93f : 1.06f; line(x + a * w * k, cy(a), x + b * w * k, cy(b), th((a + b) / 2) * (pass ? 0.80f : 1.16f), pass ? lamp : cut); }
    if (kind == 1) for (int k = 0; k < teeth; k++) { const float t = -0.72f + 1.44f * k / tmax(1, teeth - 1); line(x + t * w, cy(t) - th(t) * 0.42f, x + t * w, cy(t) + th(t) * 0.42f, h * 0.22f, cut); }
    if (kind == 0) for (int k = 0; k < teeth; k++) { const float t = teeth > 1 ? -0.78f + 1.56f * k / (teeth - 1) : 0, tw = 0.74f * w / teeth, H = th(t); tri(x + t * w, cy(t) - H * 0.16f, tw, H * 0.34f, cut, cut, 0, 0, PI); if (k + 1 < teeth) { const float u = t + 0.78f / (teeth - 1); tri(x + u * w, cy(u) + H * 0.25f, tw * 0.75f, H * 0.23f, cut, cut); } }
}

// A troop's head from above, looking up the page: a jointed paper puppet. Ears on brass pins, a cut fringe, and a mask with the face in it.
static void head(float r, int f0, int f1, int s0, int s1, float er, int iris = 0xD09030) {
    const float lx = g_lookX, ly = g_lookY; g_lookX = 0; g_lookY = 0.55f; Push u(at(0, 0, PI, r)); const float o = OW / r, e = er / r * 1.16f; (void)iris; const Col fur = K(f0), fur1 = K(f1), mask = light(K(s0), 0.08f), mask1 = K(s1), keep = g_cut; g_cut = dark(mask1, 0.72f);
    for (int k = -4; k <= 4; k++) { const float an = -PI / 2 + k * 0.36f; tri(cosf(an) * 1.02f, sinf(an) * 0.98f, 0.17f, 0.24f + (k & 1 ? 0.f : 0.08f), k & 1 ? fur1 : light(fur, 0.12f), fur1, M_FUR, o * 0.7f, an + PI / 2); }  // the fringe
    for (int i = -1; i <= 1; i += 2) { ell(i * 1.02f, -0.10f, e, e, fur, fur1, M_FUR, o); slit(i * 1.08f, -0.06f, e * 0.36f, e * 0.46f); }
    ell(0, 0, 1.0f, 0.96f, fur, fur1, M_FUR, o); ell(0, -0.34f, 0.66f, 0.46f, light(fur, 0.14f), fur, M_FUR, o * 0.6f); for (int i = -1; i <= 1; i += 2) pin(i * 0.82f, -0.20f, 0.085f);
    for (int i = -1; i <= 1; i += 2) ell(i * 0.36f, 0.24f, 0.52f, 0.50f, mask, mask1, 0, o * 0.7f); ell(0, 0.70f, 0.70f, 0.44f, mask, mask1, 0, o * 0.7f); ell(0, 0.42f, 0.50f, 0.40f, mask, mask);
    for (int i = -1; i <= 1; i += 2) { cEye(i * 0.37f, 0.22f, 0.32f, 0.10f, 0.48f, 0.60f, mask1, g_faceT); ell(i * 0.10f, 0.56f, 0.055f, 0.045f, g_cut, g_cut); }
    cMouth(0, 0.84f, 0.46f, 0.125f, 0.10f, 5); g_lookX = lx; g_lookY = ly; g_cut = keep;
}
// Two eyes looking up the page, for machines that shouldn't have any.
static void glare(float x, float y, float gap, float r, Col skin) { const float lx = g_lookX, ly = g_lookY; g_lookX = 0; g_lookY = 0.55f; Push u(at(x, y, PI)); for (int i = -1; i <= 1; i += 2) cEye(i * gap, 0, r, r * 0.34f, 0.5f, 0.6f, skin, g_faceT); g_lookX = lx; g_lookY = ly; }

// What sticks out behind each balloon's body, in units of its radius. Every color has its own outline, so a crowd can be read
// by shape as well. Nothing here goes far past the body: the target is still the balloon.
static void crest(int type, Col c, float time, float wob) {
    const Col a = light(c, 0.12f), b = dark(c, 0.42f); const float o = 0.07f, s = sinf(time * 3 + wob);
    auto ears = [&](float x, float y, float w, float h, float an) { for (int i = -1; i <= 1; i += 2) { tri(i * x, y, w, h, a, b, 0, o, i * an); tri(i * x, y + h * 0.18f, w * 0.45f, h * 0.55f, LAMP, LAMP2, 0, 0, i * an); } };
    auto rays = [&](int n, float w, float l, Col p, Col q, float from = 0, float to = TAU) { for (int i = 0; i < n; i++) { const float an = from + (to - from) * i / n; tri(cosf(an) * 0.96f, sinf(an) * 1.08f, w, l, i & 1 ? p : q, b, 0, o, an + PI / 2); } };
    switch (type) {
    case B_RED: for (int i = -2; i <= 2; i++) tri(i * 0.20f, -1.10f + abs(i) * 0.07f, 0.15f, i & 1 ? 0.18f : 0.28f, a, b, 0, o, i * 0.26f); break;  // a cock's comb
    case B_BLUE: for (int i = -2; i <= 2; i++) { const float x = i * 0.34f; line(x, 0.7f, x + 0.10f * s, 1.12f, 0.17f, i & 1 ? a : b, 0, o); line(x + 0.10f * s, 1.12f, x - 0.08f * s, 1.42f, 0.12f, i & 1 ? a : b, 0, o); } break;  // wet strips
    case B_GREEN: for (int i = -1; i <= 1; i += 2) { ell(i * 0.98f, -0.36f, 0.42f, 0.20f, a, b, M_LEAF, o, i * (0.45f + 0.06f * s)); line(i * 0.70f, -0.48f, i * 1.28f, -0.22f, 0.05f, b); } break;  // leaves for ears
    case B_YELLOW: rays(7, 0.14f, 0.26f, a, c, 0.35f, PI - 0.05f); break;  // torn along the bottom
    case B_PINK: for (int i = 0; i < 13; i++) { const float an = i * TAU / 13; ell(cosf(an) * 0.95f, sinf(an) * 1.08f, 0.22f, 0.22f, i & 1 ? a : dark(c, 0.15f), b, 0, o); } break;  // a ruff
    case B_BLACK: ears(0.52f, -1.02f, 0.27f, 0.34f, 0.30f); break;
    case B_WHITE: for (int i = -1; i <= 1; i += 2) { line(i * -0.9f, 0.95f, i * 0.9f, -0.75f, 0.17f, rgb(0xF4E4C0), M_BONE, o); for (int k = -1; k <= 1; k += 2) for (int j = -1; j <= 1; j += 2) ell(i * k * 1.0f + j * 0.09f, k * -0.88f + 0.06f + j * i * 0.10f, 0.15f, 0.15f, rgb(0xFFF0D0), rgb(0xC8B088), M_BONE, o); } break;  // crossed bones
    case B_METAL: for (int i = -3; i <= 3; i++) line(0, -0.8f, sinf(i * 0.24f + 0.05f * s) * 0.80f, -0.72f - cosf(i * 0.24f) * 0.76f, 0.19f, i & 1 ? rgb(0xC82838) : rgb(0x8C1428), 0, o); break;  // a plume
    case B_STRIPED: ell(0, -0.86f, 0.66f, 0.42f, rgb(0xF0E8D8), rgb(0xB0A8A0), 0, o); for (int i = -1; i <= 1; i++) line(i * 0.30f, -1.20f + abs(i) * 0.08f, i * 0.38f, -0.8f, 0.13f, rgb(0x201820)); break;  // the cap
    case B_CLAY: for (int i = -1; i <= 1; i += 2) for (int k = 0; k < 3; k++) box(i * (0.96f - k * 0.10f), -0.35f + k * 0.42f, 0.17f, 0.15f, 0.03f, k & 1 ? c : a, b, 0, o); for (int i = -1; i <= 1; i++) box(i * 0.34f, -1.06f, 0.13f, 0.16f, 0.03f, a, b, 0, o); break;  // battlements
    case B_TEAL: ears(0.50f, -1.0f, 0.19f, 0.30f, 0.15f); for (int i = -1; i <= 1; i += 2) ell(i * 0.94f, 0.10f, 0.24f, 0.34f, a, b, 0, o); break;
    case B_VIOLET: tri(-0.56f, -0.98f, 0.24f, 0.34f, a, b, 0, o, -0.35f); tri(0.86f, -0.72f, 0.24f, 0.36f, a, b, 0, o, 1.9f + 0.1f * s); break;  // one ear is folded over
    case B_ORANGE: for (int i = -3; i <= 3; i++) tri(i * 0.25f, -1.12f + i * i * 0.05f, 0.17f, 0.32f + 0.04f * sinf(time * 9 + i * 2 + wob), i & 1 ? rgb(0xFFC040) : rgb(0xF06020), rgb(0xC02818), 0, o, i * 0.22f); break;  // flames
    case B_LIME: for (int i = -1; i <= 1; i += 2) { ell(i * 0.78f, -0.22f, 0.50f, 0.72f, a, b, 0, o, i * -0.28f); slit(i * 1.06f, -0.18f, 0.06f, 0.24f, i * -0.28f); } break;  // a cobra's hood
    case B_INDIGO: ell(0.16f, -0.16f, 1.16f, 1.20f, rgb(0xFFE8A0), rgb(0xF0B050), 0, o); break;  // a moon coming up behind it
    case B_CRIMSON: for (int i = -1; i <= 1; i += 2) for (int k = 0; k < 3; k++) tri(i * (1.12f - k * 0.10f), -0.44f + k * 0.34f, 0.20f, 0.42f - k * 0.08f, k & 1 ? c : a, b, 0, o, i * (1.05f + k * 0.35f + 0.08f * s)); break;  // bat wings
    case B_CYAN: for (int i = -1; i <= 1; i++) tri(i * 0.44f + 0.05f * s, 1.02f + (i == 0) * 0.10f, 0.24f, 0.40f, a, b, 0, o, PI - i * 0.22f); break;  // the hem of a sheet
    case B_LEATHER: for (int i = -1; i <= 1; i += 2) { box(i * 0.86f, -0.50f, 0.20f, 0.24f, 0.05f, a, b, M_FUR, o, i * 0.5f); for (int k = -1; k <= 1; k += 2) line(i * (0.72f + k * 0.05f), -0.62f + k * 0.12f, i * (0.92f + k * 0.05f), -0.70f + k * 0.12f, 0.05f, rgb(0xFFE0A0)); } break;
    case B_GLASS: rays(16, 0.12f, 0.24f, rgb(0xFFD070), rgb(0xE08838)); break;  // a rose window's rays
    case B_WAX: ell(0, 1.06f, 0.78f, 0.20f, rgb(0xE8B050), rgb(0x8C5820), M_METAL, o); break;  // the candle's dish
    case B_COFFIN: box(0, -1.22f, 0.08f, 0.32f, 0.02f, rgb(0xE8C890), rgb(0xA87840), 0, o); box(0, -1.28f, 0.22f, 0.075f, 0.02f, rgb(0xE8C890), rgb(0xA87840), 0, o); break;
    default: break;
    }
}
// Small holes along the top of the sheet, where the face leaves room.
static void perforate(int type) {
    static const int skip[] = {B_BLUE, B_PINK, B_COFFIN, B_WAX, B_STONE, B_ZAPPER, B_MEDIC, B_VIOLET, B_INDIGO, B_ORANGE, B_LEATHER, B_DECOY, B_SLICK, B_BUBBLER, B_ROCKET}; for (int t : skip) if (t == type) return;
    for (int i = -2; i <= 2; i++) { const float an = -PI / 2 + i * 0.36f; slit(cosf(an) * 0.80f, sinf(an) * 0.90f, 0.035f, 0.085f, an + PI / 2); }
}

// The face of every small balloon, in units of its radius. skin() puts mold on what is part of the skin.
template <class F> static void balloonFace(int type, Col c, Col lo, float time, float wob, F skin) {
    const Col lidc = dark(c, 0.20f), blood = K(0xA81820); auto both = [&](float x, float y, float r, float pup, float tilt, float shut, Col white = CWHITE, Col iris = 0) { for (int i = -1; i <= 1; i += 2) cEye(i * x, y, r, pup, tilt, shut, lidc, time, white, iris); };
    auto hole = [&](float x, float y, float w, float h, int ember) { ell(x, y, w, h, ember ? g_cut : INK, ember ? g_cut : INK, 0, 0.05f); if (ember) { ell(x + 0.015f, y + 0.025f, w * 0.80f, h * 0.80f, light(rgb(ember), 0.45f), rgb(ember)); ell(x + g_lookX * w * 0.35f, y + g_lookY * h * 0.35f, w * 0.26f, w * 0.26f, INK, INK); } };
    switch (type) {
    case B_RED: both(0.28f, -0.22f, 0.29f, 0.09f, 0.45f, 0.55f); cMouth(0, 0.40f, 0.52f, 0.17f, 0.20f, 5); break;  // the least of them, and proud of it
    case B_BLUE: {  // drowned: weed on its head, water still running out
        for (int i = -1; i <= 1; i++) { line(i * 0.24f, -1.0f, i * 0.52f, -0.62f, 0.13f, K(0x2C7C4C), 0, 0.04f); line(i * 0.52f, -0.62f, i * 0.62f, -0.34f + 0.05f * sinf(time * 2 + i), 0.10f, K(0x2C7C4C), 0, 0.04f); } both(0.33f, -0.12f, 0.27f, 0.09f, -0.40f, 0.75f, rgb(0xE8F8F0), rgb(0x88B8C0));
        for (int i = -1; i <= 1; i += 2) { const float f = fmodf(time * 0.7f + i * 0.25f + wob, 1.f); ell(i * 0.38f, 0.22f + f * 0.42f, 0.08f, 0.14f, K(0xC8F0FF), K(0x78C8F0), 0, 0.04f); } ell(0, 0.46f, 0.17f, 0.21f, INK, INK); ell(0, 0.56f, 0.10f, 0.08f, K(0xC05068), K(0xC05068)); } break;
    case B_GREEN: {  // one eye, one tenant, and no lips
        hole(-0.36f, -0.20f, 0.27f, 0.25f, 0); for (int i = 0; i < 4; i++) ell(-0.34f - i * 0.09f, -0.14f + i * 0.10f + 0.03f * sinf(time * 3 + i), 0.10f, 0.09f, K(0xF0B0A0), K(0xC87870), 0, 0.045f); cEye(0.31f, -0.24f, 0.33f, 0.08f, 0.2f, 0.35f, lidc, time);
        ell(0.02f, 0.42f, 0.55f, 0.25f, K(0xB03848), K(0x701828), 0, 0.05f); cMouth(0.02f, 0.42f, 0.44f, 0.14f, 0.05f, 6, 1, rgb(0xE8E0A0)); ell(0.52f, 0.14f, 0.09f, 0.07f, INK, INK); ell(-0.1f, -0.72f, 0.12f, 0.07f, dark(c, 0.45f), dark(c, 0.45f)); } break;
    case B_YELLOW: {  // starving, and it has seen the camp
        cEye(-0.34f, -0.28f, 0.38f, 0.07f, 0, 0, lidc, time); cEye(0.38f, -0.14f, 0.26f, 0.05f, 0, 0, lidc, time); cMouth(0, 0.40f, 0.56f, 0.25f, 0.20f, 6); const float s = 0.08f * sinf(time * 5 + wob); line(0.10f, 0.44f, 0.16f + s, 0.86f, 0.24f, K(0xE84868), 0, 0.05f); line(0.12f, 0.50f, 0.16f + s, 0.82f, 0.05f, K(0xA02040)); line(-0.34f, 0.44f, -0.36f, 0.78f, 0.07f, K(0xF0FFC0)); } break;
    case B_PINK: {  // no skin on it: muscle, and eyes that can't close
        for (int i = -3; i <= 3; i++) if (i) { line(i * 0.10f, -0.98f, i * 0.26f, -0.52f, 0.055f, K(0xA82058)); line(i * 0.24f, 0.30f, i * 0.12f, 0.92f, 0.055f, K(0xA82058)); } both(0.32f, -0.20f, 0.32f, 0.075f, 0, 0); cMouth(0, 0.40f, 0.54f, 0.15f, 0.06f, 7, 1); } break;
    case B_BLACK:  // you only see what it wants you to see
        for (int i = -1; i <= 1; i += 2) { ell(i * 0.36f, -0.20f, 0.30f, 0.15f, rgb(0xFFF080), rgb(0xFFC020), 0, 0, i * -0.40f); ell(i * 0.36f + g_lookX * 0.09f, -0.20f + g_lookY * 0.04f, 0.045f, 0.13f, INK, INK); } cMouth(0, 0.44f, 0.62f, 0.17f, 0.34f, 7); break;
    case B_WHITE:  // a skull that floats
        for (int i = -1; i <= 1; i += 2) hole(i * 0.35f, -0.14f, 0.27f, 0.30f, 0xFF3020); tri(0, 0.22f, 0.09f, 0.12f, INK, INK); line(-0.42f, 0.46f, 0.42f, 0.46f, 0.06f, INK); for (int i = -2; i <= 2; i++) line(i * 0.17f, 0.36f, i * 0.17f, 0.58f, 0.055f, INK); line(0.16f, -1.0f, 0.06f, -0.74f, 0.05f, INK); line(0.06f, -0.74f, 0.20f, -0.54f, 0.05f, INK); break;
    case B_METAL:  // a helmet with somebody in it
        box(0, -0.18f, 0.80f, 0.21f, 0.06f, K(0x8C98AC), K(0x586478), M_METAL, 0.07f); box(0, -0.18f, 0.66f, 0.12f, 0.03f, INK, INK); for (int i = -1; i <= 1; i += 2) ell(i * 0.30f + g_lookX * 0.10f, -0.18f, 0.10f, 0.075f, rgb(0xFF5030), rgb(0xFF2010)); box(0, 0.10f, 0.08f, 0.50f, 0.03f, K(0xB0BCD0), K(0x707C94), M_METAL, 0.06f); for (int i = -2; i <= 2; i++) if (i) line(i * 0.17f, 0.28f, i * 0.15f, 0.62f, 0.08f, rgb(0xFF7848)); break;
    case B_STRIPED:  // years inside, and nothing learned
        both(0.31f, -0.16f, 0.28f, 0.085f, 0.50f, 0.70f); for (int i = -1; i <= 1; i += 2) line(i * 0.06f, -0.28f, i * 0.58f, -0.50f, 0.15f, INK); line(0.46f, -0.66f, 0.62f, 0.22f, 0.055f, K(0xC04050)); for (int k = 0; k < 3; k++) line(0.42f + k * 0.03f, 0.02f - k * 0.18f - 0.1f, 0.68f + k * 0.0f, -0.04f - k * 0.18f - 0.1f, 0.045f, K(0xC04050)); cMouth(0, 0.44f, 0.38f, 0.13f, -0.10f, 5, 1, rgb(0xF0E0A0)); break;
    case B_CLAY:  // a golem's face, pushed in with two thumbs
        for (int i = -1; i <= 1; i += 2) { box(i * 0.34f, -0.14f, 0.23f, 0.18f, 0.08f, INK, INK); ell(i * 0.34f + g_lookX * 0.08f, -0.12f, 0.10f, 0.10f, rgb(0xFFD040), rgb(0xFF8018)); } box(0, -0.42f, 0.70f, 0.13f, 0.08f, light(c, 0.08f), lo, M_CLAY, 0.07f); box(0, 0.10f, 0.11f, 0.15f, 0.06f, c, lo, M_CLAY, 0.05f); box(0, 0.46f, 0.44f, 0.16f, 0.05f, rgb(0xFFD060), rgb(0xE88030), 0, 0.05f); for (int i = -1; i <= 1; i++) { box(i * 0.25f, 0.38f, 0.09f, 0.07f, 0.02f, light(c, 0.25f), c); box(i * 0.25f + 0.10f, 0.55f, 0.08f, 0.06f, 0.02f, light(c, 0.2f), c); } break;
    case B_SLICK:  // it can't keep its own face up
        for (int i = 0; i < 3; i++) { const float d = 0.16f * sinf(time * 1.6f + wob + i * 2); ell((i - 1) * 0.46f, 0.82f + (i == 1) * 0.2f + d, 0.14f, 0.25f, c, lo, M_RUBBER, 0.07f); } ring(0, -0.08f, 0.80f, 0.09f, K(0x60F0E0, 0.85f), 0.6f, -2.2f); ring(0, -0.08f, 0.66f, 0.07f, K(0xFF80E0, 0.8f), 0.5f, -2.2f);
        cEye(-0.30f, -0.26f, 0.29f, 0.09f, 0, 0.55f, lidc, time); cEye(0.36f, 0.04f + 0.03f * sinf(time * 1.3f), 0.23f, 0.07f, 0, 0.55f, lidc, time); line(0.36f, 0.28f, 0.37f, 0.52f, 0.09f, CWHITE, 0, 0.05f); cMouth(-0.08f, 0.44f, 0.36f, 0.16f, -0.18f, 4); break;
    case B_ROCKET:  // one eye behind a porthole, and a grin painted on by someone who meant it
        ell(0, -0.30f, 0.46f, 0.46f, K(0xC0C8D8), K(0x68748C), M_METAL, 0.07f); for (int i = 0; i < 6; i++) ell(cosf(i * TAU / 6 + 0.3f) * 0.39f, -0.30f + sinf(i * TAU / 6 + 0.3f) * 0.39f, 0.04f, 0.04f, INK, INK); cEye(0, -0.30f, 0.32f, 0.10f, 0, 0, lidc, time, CWHITE, rgb(0xF03018)); cMouth(0, 0.46f, 0.66f, 0.19f, 0.26f, 7); break;
    case B_ZAPPER:  // it stuck itself in a socket and liked it
        for (int i = -2; i <= 2; i++) tri(i * 0.30f, -1.16f + abs(i) * 0.13f, 0.12f, 0.32f, K(0xFFF070), K(0xFFC818), 0, 0.06f, i * 0.38f); cEye(-0.32f, -0.22f, 0.36f, 0.055f, 0, 0, lidc, time); cEye(0.36f, -0.22f, 0.29f, 0.05f, 0, 0, lidc, time); for (int k = 0; k < 2; k++) for (int i = 0; i < 6; i++) line(-0.54f + i * 0.18f, 0.44f + (i & 1 ? 0.12f : -0.12f), -0.36f + i * 0.18f, 0.44f + (i & 1 ? -0.12f : 0.12f), k ? 0.09f : 0.21f, k ? K(0xFFF070) : INK);
        if (sinf(time * 13 + wob * 5) > 0.3f) for (int i = -1; i <= 1; i += 2) { line(i * 0.95f, -0.3f, i * 1.25f, -0.1f, 0.10f, K(0xFFF070), 0, 0.04f); line(i * 1.25f, -0.1f, i * 1.02f, 0.14f, 0.10f, K(0xFFF070), 0, 0.04f); } break;
    case B_SMOKE:  // hollow, and something inside is still burning
        for (int i = 0; i < 5; i++) { static const float q[5][3] = {{-0.74f, 0.24f, 0.3f}, {0.76f, 0.18f, 0.32f}, {-0.5f, 0.74f, 0.36f}, {0.5f, 0.70f, 0.38f}, {0, 0.92f, 0.36f}}; const float w = 1 + 0.08f * sinf(time * 2.3f + i * 1.9f + wob); ell(q[i][0], q[i][1], q[i][2] * w, q[i][2] * w, K(0xC4BCD0), K(0x8880A0), M_CLAY, 0.08f); }
        for (int i = -1; i <= 1; i += 2) { hole(i * 0.33f, -0.30f, 0.22f, 0.29f, 0xC880FF); line(i * 0.10f, -0.62f, i * 0.52f, -0.68f, 0.09f, INK); } ell(0, 0.26f, 0.22f, 0.25f, INK, INK); for (int i = 0; i < 2; i++) { const float f = fmodf(time * 0.5f + i * 0.5f, 1.f); ell(sinf(f * 5) * 0.12f, 0.24f - f * 1.1f, 0.10f + f * 0.14f, 0.10f + f * 0.14f, K(0xD0C8DC, 0.85f * (1 - f)), K(0xA8A0C0, 0.85f * (1 - f))); } break;
    case B_BUBBLER:  // smug, and with reason
        both(0.31f, -0.18f, 0.27f, 0.09f, 0.10f, 0.95f); line(-0.10f, 0.40f, 0.42f, 0.26f, 0.09f, INK); line(-0.10f, 0.40f, -0.24f, 0.36f, 0.09f, INK); for (int i = 0; i < 4; i++) { static const float q[4][3] = {{-0.72f, 0.34f, 0.28f}, {0.76f, -0.50f, 0.26f}, {0.52f, 0.72f, 0.2f}, {-0.52f, -0.80f, 0.18f}}; ell(q[i][0], q[i][1], q[i][2], q[i][2], K(0xFFFFFF, 0.75f), K(0xB8F4FF, 0.55f), 0, 0.06f); ell(q[i][0] - q[i][2] * 0.35f, q[i][1] - q[i][2] * 0.35f, 0.07f, 0.07f, CWHITE, CWHITE); } break;
    case B_MEDIC:  // the beak keeps the smell out
        line(-0.88f, -0.24f, 0.88f, -0.24f, 0.13f, K(0x4C3424), 0, 0.05f); tri(0, 0.44f, 0.36f, 0.74f, K(0xE8D8B0), K(0xA88C60), M_CLAY, 0.08f, PI); line(-0.02f, 0.10f, 0, 0.94f, 0.05f, K(0x6C5030)); for (int k = 0; k < 3; k++) line(-0.17f + k * 0.03f, 0.16f + k * 0.22f, 0.17f - k * 0.03f, 0.16f + k * 0.22f, 0.045f, K(0x6C5030));
        for (int i = -1; i <= 1; i += 2) { ell(i * 0.36f, -0.24f, 0.31f, 0.31f, K(0xD8A040), K(0x845818), M_METAL, 0.07f); ell(i * 0.36f, -0.24f, 0.21f, 0.21f, INK, INK); ell(i * 0.36f + g_lookX * 0.07f, -0.22f, 0.10f, 0.10f, rgb(0x60FF90), rgb(0x20C050)); } box(0, -0.78f, 0.24f, 0.085f, 0.02f, K(0x189050), K(0x189050), 0, 0.05f); box(0, -0.78f, 0.085f, 0.24f, 0.02f, K(0x189050), K(0x189050), 0, 0); break;
    case B_STONE:  // it carries its own
        for (int i = 0; i < 3; i++) ell((i - 1) * 0.46f, i == 1 ? -1.0f : -0.80f, 0.36f, 0.20f, K(0x7CB848), K(0x4C8030), M_FUR, 0.07f); text(0, -0.70f, "RIP", 0.52f, INK, 0, 0); for (int i = -1; i <= 1; i += 2) { hole(i * 0.33f, 0.12f, 0.21f, 0.19f, 0x90F0C0); line(i * 0.12f, 0.00f, i * 0.58f, -0.14f, 0.10f, INK); } cMouth(0, 0.58f, 0.36f, 0.10f, -0.10f, 4, 1, rgb(0xB8B8B0)); break;
    case B_DECOY:  // a goat with a target for an eye. Try not to look
        for (int i = -1; i <= 1; i += 2) { ell(i * 0.98f, -0.18f, 0.32f, 0.14f, c, lo, M_FUR, 0.07f, i * 0.35f); for (int k = 0; k < 6; k++) { const float a = -1.9f + k * 0.62f, R = 0.40f - k * 0.035f; ell(i * (0.74f + cosf(a) * R), -0.86f + sinf(a) * R, 0.17f - k * 0.018f, 0.17f - k * 0.018f, K(k & 1 ? 0xD8C8A0 : 0xB0A078), K(0x786848), M_BONE, 0.06f); } }
        ell(0, -0.12f, 0.64f, 0.64f, CWHITE, K(0xE0E0E8), 0, 0.07f); ell(0, -0.12f, 0.46f, 0.46f, K(0xF03038), K(0xC02028)); ell(0, -0.12f, 0.27f, 0.27f, CWHITE, CWHITE); box(g_lookX * 0.10f, -0.12f + g_lookY * 0.05f, 0.17f, 0.08f, 0.05f, INK, INK); cMouth(0, 0.70f, 0.30f, 0.08f, 0.08f, 5, 1, rgb(0xE8D890)); break;
    case B_TEAL:  // two in one skin, and they don't get along
        for (int i = -1; i <= 1; i += 2) { const float x = i * 0.44f, y = 0.02f + i * 0.12f; skin(ell(x, y, 0.47f, 0.66f, K(0x58A8F4), K(0x1C549C), M_RUBBER, 0.07f, i * 0.10f)); for (int k = -1; k <= 1; k += 2) { Push e(at(x, y - 0.20f)); cEye(k * 0.17f, 0, 0.17f, 0.055f, i > 0 ? 0.5f : -0.4f, 0.6f, K(0x2C64B0), time + i); } cMouth(x, y + 0.24f, 0.25f, 0.10f, i > 0 ? 0.10f : -0.10f, 3); } break;
    case B_VIOLET:  // you should see the other one
        ell(-0.36f, -0.20f, 0.38f, 0.32f, K(0x2C1034), K(0x501C54)); ell(-0.35f, -0.22f, 0.30f, 0.24f, K(0xA84878), K(0x702C58), M_RUBBER, 0.05f); line(-0.60f, -0.14f, -0.12f, -0.20f, 0.08f, INK); cEye(0.32f, -0.22f, 0.30f, 0.09f, 0.45f, 0.55f, lidc, time); ell(0.50f, 0.36f, 0.22f, 0.13f, K(0x3C1444, 0.85f), K(0x3C1444, 0.85f), 0, 0, -0.6f); cMouth(-0.02f, 0.46f, 0.40f, 0.14f, -0.14f, 4); line(-0.26f, 0.52f, -0.28f, 0.80f, 0.08f, blood); { Push b(at(0.22f, -0.82f, 0.35f)); box(0, 0, 0.28f, 0.10f, 0.05f, K(0xF0D0A8), K(0xD0A880), 0, 0.05f); } break;
    case B_LEATHER:  // somebody sewed this
        line(0.04f, -1.02f, -0.04f, -0.52f, 0.09f, K(0x2C1A0C)); line(-0.04f, 0.70f, 0.05f, 0.96f, 0.09f, K(0x2C1A0C)); for (int k = 0; k < 3; k++) line(-0.16f, -0.94f + k * 0.17f, 0.16f, -0.90f + k * 0.17f, 0.07f, K(0xF0DCB0)); ell(-0.36f, -0.16f, 0.27f, 0.27f, K(0x5C2C18), K(0x34180C), M_PLASTIC, 0.07f); for (int k = 0; k < 4; k++) ell(-0.36f + (k & 1 ? 0.08f : -0.08f), -0.16f + (k & 2 ? 0.08f : -0.08f), 0.04f, 0.04f, CWHITE, CWHITE);
        for (int k = -1; k <= 1; k += 2) line(0.16f, -0.16f - k * 0.18f, 0.54f, -0.16f + k * 0.18f, 0.12f, INK); line(-0.52f, 0.36f, 0.52f, 0.40f, 0.13f, INK); for (int k = 0; k < 6; k++) line(-0.44f + k * 0.175f, 0.24f, -0.42f + k * 0.175f, 0.52f, 0.075f, K(0xF0DCB0), 0, 0.03f); break;
    case B_GLASS: for (int i = 0; i < NGLASS; i++) { const float an = -PI / 2 + i * TAU / NGLASS; Col g = K(BCOL[GLASS[i]]); ell(cosf(an) * 0.56f, sinf(an) * 0.58f, 0.34f, 0.31f, light(g, 0.25f), dark(g, 0.12f), M_RUBBER, 0.08f, an); } cEye(0, 0, 0.30f, 0.10f, 0, 0, K(0x4C4858), time, rgb(0xFFF0B0)); break;  // one petal for each one inside, and an eye in the middle
    case B_WAX:  // half of the face is already gone
        both(0.33f, 0.02f, 0.27f, 0.085f, -0.45f, 0.45f); cMouth(0.04f, 0.58f, 0.30f, 0.17f, -0.16f, 3); for (int k = 0; k < 2; k++) { static const float q[4][3] = {{-0.60f, 0.42f, 0.30f}, {-0.32f, 0.12f, 0.34f}, {0.14f, -0.22f, 0.28f}, {0.62f, 0.16f, 0.26f}}; const float o = k ? 0 : 0.11f; const Col w = k ? K(0xF4DCA0) : INK; for (auto& e : q) line(e[0], -0.6f, e[0], e[1] + 0.03f * sinf(time + e[0] * 9), e[2] + o, w, k ? M_CLAY : 0); ell(0, -0.66f, 0.68f + o * 0.5f, 0.36f + o * 0.5f, w, k ? K(0xE0C080) : w, k ? M_CLAY : 0); } break;
    case B_COFFIN: {  // the lid isn't quite shut
        trap(0, -0.5f, 0.52f, 0.30f, 0.6f, K(0xB08048), K(0x8C6034), M_WOOD, 0.08f); trap(0, 0.30f, 0.52f, 0.56f, 0.6f, K(0x8C6034), K(0xB08048), M_WOOD, 0.08f, PI); box(0, -0.24f, 0.50f, 0.17f, 0.05f, INK, INK); for (int i = -1; i <= 1; i += 2) { ell(i * 0.20f + g_lookX * 0.04f, -0.24f, 0.13f, 0.10f, rgb(0xFFF080), rgb(0xFFB020)); ell(i * 0.20f + g_lookX * 0.09f, -0.24f, 0.04f, 0.07f, INK, INK); for (int k = 0; k < 3; k++) line(i * (0.18f + k * 0.12f), -0.02f, i * (0.18f + k * 0.12f), -0.13f, 0.08f, K(0xF0E4C4), 0, 0.035f); }
        box(0, 0.40f, 0.075f, 0.30f, 0.02f, K(0xF0E4C4), K(0xB8A078), M_BONE, 0.05f); box(0, 0.30f, 0.21f, 0.075f, 0.02f, K(0xF0E4C4), K(0xB8A078), M_BONE, 0.05f); for (int i = -1; i <= 1; i += 2) for (int k = -1; k <= 1; k += 2) ell(i * 0.70f, k * 0.4f - 0.05f, 0.08f, 0.08f, K(0xE8ECF4), K(0x586478), M_METAL, 0.05f); } break;
    case B_ORANGE: case B_LIME: case B_INDIGO: case B_CRIMSON: case B_CYAN: {  // the split in the skin has become a mouth, and the next one looks out of it
        const Col u = K(BCOL[LADDER[rung(type) - 1]]); static const float q[8][3] = {{0.1f, 0.40f, 0.12f}, {0.9f, 0.50f, 0.13f}, {1.57f, 0.74f, 0.13f}, {2.3f, 0.52f, 0.13f}, {3.2f, 0.42f, 0.12f}, {3.9f, 0.50f, 0.13f}, {4.71f, 0.74f, 0.13f}, {5.4f, 0.52f, 0.13f}};
        for (auto& e : q) { const float l = e[1] * 0.5f; tri(sinf(e[0]) * l, 0.36f - cosf(e[0]) * l, e[2], l, INK, INK, 0, 0, e[0]); } ell(0, 0.36f, 0.56f, 0.33f, INK, INK); ell(0, 0.40f, 0.45f, 0.24f, light(u, 0.15f), dark(u, 0.1f), M_RUBBER); for (int i = -1; i <= 1; i += 2) { ell(i * 0.16f, 0.38f, 0.10f, 0.10f, CWHITE, CWHITE, 0, 0.03f); ell(i * 0.16f + g_lookX * 0.03f, 0.39f, 0.04f, 0.04f, INK, INK); }
        const float fg = type == B_CRIMSON ? 0.19f : 0.11f; for (int k = -2; k <= 2; k++) { const float h = abs(k) == 1 ? fg : 0.09f; tri(k * 0.19f, 0.05f + k * k * 0.035f + h, 0.085f, h, CWHITE, CWHITE, 0, 0.03f, PI); }
        if (type == B_ORANGE) { for (int i = -1; i <= 1; i += 2) for (int k = 0; k < 2; k++) tri(i * (0.28f + k * 0.26f), -0.70f + k * 0.10f, 0.12f, 0.24f, K(0xFFE060), K(0xFF8020), 0, 0.05f, i * 0.3f); both(0.32f, -0.30f, 0.27f, 0.085f, 0.45f, 0.5f); }
        else if (type == B_LIME) { for (int i = -1; i <= 1; i += 2) { ell(i * 0.35f, -0.32f, 0.29f, 0.23f, rgb(0xFFF060), rgb(0xF0B020), 0, 0.08f, i * -0.35f); ell(i * 0.35f + g_lookX * 0.08f, -0.32f, 0.05f, 0.20f, INK, INK); } const float s = sinf(time * 9 + wob) * 0.05f; line(0, 0.60f, s, 0.92f, 0.08f, CRED, 0, 0.03f); for (int i = -1; i <= 1; i += 2) line(s, 0.92f, s + i * 0.12f, 1.06f, 0.06f, CRED, 0, 0.03f); }
        else if (type == B_INDIGO) { both(0.33f, -0.28f, 0.29f, 0.09f, -0.15f, 1.0f, rgb(0xE8E8FF)); for (int i = 0; i < 4; i++) { static const float z[4][2] = {{-0.5f, -0.72f}, {0.1f, -0.84f}, {0.58f, -0.62f}, {-0.76f, 0.1f}}; star(z[i][0], z[i][1], 0.09f, 4, 2.6f, rgb(0xE8E8FF), rgb(0xE8E8FF)); } }
        else if (type == B_CRIMSON) { both(0.32f, -0.30f, 0.29f, 0.07f, 0.60f, 0.70f, rgb(0xFFE8A0), rgb(0xE01818)); for (int i = -1; i <= 1; i += 2) line(i * 0.04f, -0.30f, i * 0.60f, -0.62f, 0.12f, INK); }
        else for (int i = -1; i <= 1; i += 2) { hole(i * 0.34f, -0.32f, 0.23f, 0.27f, 0xE0FFFF); line(i * 0.38f, -0.14f, i * 0.42f, 0.14f + 0.05f * sinf(time * 2 + i), 0.09f, INK); }
        break; }
    }
}

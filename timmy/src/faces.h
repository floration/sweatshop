#pragma once
// Included by art.h, after the paint and the small things. Eyes for the staff, and what is printed on or stuck to every small balloon.
// Small balloons are products: each is a plain balloon plus the one thing its name says. They have no eyes and no faces.
static const Col CWHITE = rgb(0xEBD9AE), CRED = rgb(0xA83228), LAMP = rgb(0xF6C06A), LAMP2 = rgb(0xD98238);
static void curl(float x, float y, float r, float w, Col c, float half, float rot, int end, float ow);  // in paper.h
static void flame(float x, float y, float s, float time, float rot);  // in art.h
static float g_lookX = 0, g_lookY = 0.4f, g_blink = 0, g_faceT = 1;  // where they look (-1 to 1), when this one blinks, and the troop's own clock
static float g_hpf = 1; static int g_seg = 4;  // how much of this balloon is left, and what state it is in
static Col g_cut = rgb(0x24141C);  // the dark line around whatever is stuck on next

static void pin(float x, float y, float r) { ell(x, y, r, r, rgb(0xD8B470), rgb(0x7C5424), M_METAL, r * 0.4f); }  // a screw

// The eye: a white ball with a black one stuck on it, under half a ball of skin for a lid. It looks where it was told to and thinks nothing.
static void bead(float x, float y, float r, float rot, Col skin, Col white) {
    ell(x, y, r, r, white, white, M_PLASTIC, r * 0.10f); ell(x + g_lookX * r * 0.25f, y + r * 0.30f, r * 0.46f, r * 0.50f, rgb(0x08080C), rgb(0x08080C), M_PLASTIC); ell(x, y - r * 0.62f, r * 1.12f, r * 0.62f, dark(skin, 0.10f), dark(skin, 0.10f), M_PLASTIC, 0, rot);
}

// What sticks out behind each balloon's body, in units of its radius. Every one has its own outline, so a crowd can be read
// by shape as well. Nothing here goes far past the body: the target is still the balloon.
static void crest(int type, Col c, float time, float wob) {
    const Col a = light(c, 0.08f), b = dark(c, 0.42f), white = rgb(0xFFFFFF), gray = K(0xB0B8C8), dk = K(0x343848); const float o = 0.06f, s = sinf(time * 3 + wob);
    switch (type) {
    case B_RED: break;  // the regular one
    case B_BLUE: put(S_BALLOON, M_RUBBER, 0.34f, -0.24f, 0.86f, 1.00f, a, b, o, 0.12f); break;  // the backup, right behind it
    case B_GREEN: line(0, -0.95f, 0.06f, -1.34f, 0.12f, K(0x70482C), 0, o); ell(0.34f, -1.24f, 0.32f, 0.16f, K(0x70D048), K(0x2C8028), 0, o, -0.45f + 0.04f * s); break;  // a stalk and a leaf
    case B_YELLOW: box(0, -1.28f, 0.46f, 0.26f, 0.06f, white, gray, 0, o); box(0, -1.30f, 0.30f, 0.09f, 0.02f, dk, dk); break;  // the sign on the roof
    case B_PINK: for (int k = -1; k <= 1; k++) { const float l = 0.42f + (k == 0) * 0.16f + 0.06f * s * (k ? 1 : -1); line(-1.12f, k * 0.40f - 0.1f, -1.12f - l, k * 0.40f - 0.1f, 0.15f, white, 0, o); } break;  // speed lines
    case B_BLACK: for (int i = 0; i < 12; i++) { const float an = i * TAU / 12; box(cosf(an) * 0.94f, sinf(an) * 1.08f, 0.15f, 0.17f, 0.03f, light(c, 0.12f), b, 0, o, an); } break;  // tread
    case B_WHITE: for (int i = -1; i <= 1; i += 2) box(i * 0.98f, -0.10f, 0.26f, 0.17f, 0.10f, K(0xF04838), K(0x9C1820), 0, o); break;  // the handles of an oven dish
    case B_CLAY: line(0, -0.8f, 0.05f * s, -1.42f, 0.11f, K(0x48A038), 0, o); for (int i = 0; i < 5; i++) { const float an = i * TAU / 5 - PI / 2; ell(0.05f * s + cosf(an) * 0.22f, -1.54f + sinf(an) * 0.22f, 0.17f, 0.17f, white, K(0xD8D8E8), 0, o * 0.8f); } ell(0.05f * s, -1.54f, 0.15f, 0.15f, K(0xFFD030), K(0xE09018)); break;
    case B_FLEA: {  // a spring, squeezed on the ground and stretched in the air
        const float L = g_seg == 0 ? 1.15f : 0.52f; const int n = 5; for (int k = 0; k < 2; k++) for (int i = 0; i < n; i++) line((i & 1 ? 0.46f : -0.46f), 0.92f + L * i / n, (i & 1 ? -0.46f : 0.46f), 0.92f + L * (i + 1) / n, k ? 0.12f : 0.24f, k ? K(0xD8E0F0) : g_cut); box(0, 0.98f + L, 0.56f, 0.09f, 0.04f, gray, dk, 0, o); } break;
    case B_WISP: glow(0, 0, 2.0f, rgb(0xFFF0A0, sinf(time * 9 + wob * 3) > -0.4f ? 0.8f : 0.15f)); for (int i = 0; i < 3; i++) box(0, 1.02f + i * 0.17f, 0.36f - i * 0.05f, 0.10f, 0.05f, K(0xD0D8E4), K(0x707C94), M_METAL, o); break;  // the thread it screws in with
    case B_BROOD: trap(0, 1.04f, 0.72f, 0.30f, 0.68f, K(0xE84040), K(0x981820), 0, o); box(0, -1.10f, 0.42f, 0.13f, 0.06f, K(0xE84040), K(0x981820), 0, o); break;  // foot and lid
    case B_ROCKET: {  // a fuse. Once somebody has hit it, it burns
        const bool lit = g_seg == 0; for (int k = 0; k < 2; k++) { const float w = k ? 0.13f : 0.24f; const Col l = k ? rgb(0xF0E4C0) : g_cut; line(0, -0.95f, 0.06f, -1.30f, w, l); line(0.06f, -1.30f, 0.38f, -1.52f, w, l); } if (lit) glow(0, 0, 2.1f, rgb(0xF07020, 0.6f)); else ell(0.42f, -1.55f, 0.13f, 0.13f, rgb(0xF08030), rgb(0xB03010), 0, o); break; }
    case B_ZAPPER: for (int i = -1; i <= 1; i += 2) box(i * 0.26f, -1.28f, 0.09f, 0.28f, 0.02f, K(0xE4ECF8), K(0x8894AC), M_METAL, o); box(0, -1.02f, 0.50f, 0.16f, 0.05f, dk, K(0x181C28), 0, o); break;  // the pins of a plug
    case B_SMOKE: for (int i = 0; i < 4; i++) { static const float q[4][3] = {{-0.62f, -0.78f, 0.36f}, {0.60f, -0.80f, 0.34f}, {-0.18f, -1.16f, 0.42f}, {0.30f, -1.42f, 0.28f}}; const float w = 1 + 0.08f * sinf(time * 2.3f + i * 1.9f + wob); ell(q[i][0] + 0.05f * sinf(time * 1.3f + i), q[i][1], q[i][2] * w, q[i][2] * w, rgb(0xE8E4F0), rgb(0xA8A0B8), 0, o); } break;
    case B_MEDIC: ring(0, -1.00f, 0.34f, 0.17f, K(0xF04838), PI / 2, 0, o); break;  // a handle
    case B_STONE: box(0, -1.08f, 0.17f, 0.18f, 0.03f, a, b, 0, o); ell(0, -1.34f, 0.34f, 0.21f, a, b, 0, o); break;  // the knob of a weight
    case B_DECOY: star(0, 0, 1.52f, 12, 3.4f, K(0xFFE040), K(0xF0A018), 0, o, time * 0.5f); break;  // what they print around the word FREE
    case B_PIPER: for (int i = -1; i <= 1; i += 2) line(i * 0.62f, -0.60f, i * 0.62f, -1.18f, 0.15f, dk, 0, o); line(-0.62f, -1.18f, 0.62f, -1.18f, 0.18f, dk, 0, o); break;  // the handle you carry it by
    case B_TEAL: put(S_BALLOON, M_RUBBER, 0.52f, 0.06f, 0.72f, 0.88f, light(c, 0.25f), c, o, 0.20f); break;  // the other one of the pair
    case B_ORANGE: tri(0, -1.18f, 0.40f, 0.44f, a, b, 0, o); line(-0.17f, -1.15f, 0.17f, -1.15f, 0.13f, white); break;  // a traffic cone for a hat
    case B_LIME: pie(0.58f, -0.78f, 0.56f, PI / 2, -PI / 2 + 0.7f,white, K(0xD0F080), 0, o); break;  // a slice, stuck on the rim
    case B_INDIGO: ell(0.24f, -0.20f, 1.12f, 1.16f, rgb(0xFFF4B0), rgb(0xE8C860), 0, o); break;  // the moon, coming up behind it
    case B_CRIMSON: for (int i = -1; i <= 1; i++) box(i * 0.50f, -0.92f - (i == 0) * 0.20f, 0.36f, 0.42f, 0.02f, white, K(0xD0D4E0), 0, o, i * 0.42f); break;  // three letters nobody opened
    case B_CYAN: for (int i = -1; i <= 1; i++) { const float y = 1.22f + (i == 0) * 0.20f + 0.05f * sinf(time * 2 + i * 2 + wob); line(i * 0.42f, 0.6f, i * 0.42f, y, 0.24f, a, 0, o); ell(i * 0.42f, y, 0.17f, 0.20f, a, c); } break;  // it leaks
    case B_LEATHER: for (int i = -1; i <= 1; i += 2) box(i * 0.98f, 0.20f, 0.26f, 0.58f, 0.22f, a, b, 0, o); break;  // armrests
    case B_GLASS: for (int i = -1; i <= 1; i += 2) tri(i * 0.36f, -1.18f, 0.24f, 0.36f, K(0xF04858), K(0xA01830), 0, o, -i * PI / 2); ell(0, -1.18f, 0.14f, 0.14f, K(0xFF7080), K(0xC02840), 0, o); break;  // a bow
    case B_WAX: ell(0, 1.02f, 0.86f, 0.24f, gray, dk, M_METAL, o); line(0, -0.9f, 0.04f, -1.22f, 0.09f, dk); flame(0.04f, -1.40f, 0.30f, time + wob, 0); break;
    case B_COFFIN: box(0, 0, 0.96f, 1.02f, 0.05f, a, b, M_WOOD, o); break;  // square, unlike everything else
    default: break;
    }
}

// What is on the front of every small balloon, in units of its radius. skin() puts blotches on what is part of the skin.
// Never put two matching round marks side by side: that is a pair of eyes.
template <class F> static void balloonFace(int type, Col c, Col lo, float time, float wob, F skin) {
    const Col white = rgb(0xFFFFFF), pale = rgb(0xD8DCE8), dk = K(0x343848), red = K(0xF04838), red1 = K(0x9C1820); (void)lo;
    auto tape = [&](float x, float y, float w, float rot) { Push p(at(x, y, rot)); box(0, 0, w, 0.17f, 0.15f, K(0xF0C898), K(0xD09868), 0, 0.05f); box(0, 0, w * 0.30f, 0.15f, 0.02f, K(0xFFE8D0), K(0xF0D0A8)); };
    switch (type) {
    case B_RED: case B_BLUE: break;
    case B_GREEN: ell(-0.22f, 0.16f, 0.32f, 0.22f, white, pale, 0, 0.05f, -0.3f); line(-0.36f, 0.20f, -0.08f, 0.12f, 0.07f, red); break;  // the sticker every fruit has
    case B_YELLOW: for (int j = 0; j < 2; j++) for (int i = 0; i < 6; i++) if ((i + j) & 1) box(-0.72f + i * 0.288f, 0.00f + j * 0.26f, 0.144f, 0.13f, 0, dk, dk); break;  // checkers
    case B_PINK: for (int k = 0; k < 2; k++) { const float y = -0.30f + k * 0.48f; line(-0.40f, y + 0.30f, 0, y - 0.06f, 0.15f, white); line(0, y - 0.06f, 0.40f, y + 0.30f, 0.15f, white); } break;  // up, up
    case B_BLACK: ell(0, 0, 0.56f, 0.60f, K(0xD8E0EC), K(0x788498), M_METAL, 0.06f); for (int i = 0; i < 5; i++) { const float an = i * TAU / 5 - PI / 2; line(cosf(an) * 0.18f, sinf(an) * 0.18f, cosf(an) * 0.44f, sinf(an) * 0.46f, 0.12f, dk); } break;  // a hubcap
    case B_WHITE: for (int i = -1; i <= 1; i++) for (int k = 0; k < 4; k++) { const float y0 = -0.44f + k * 0.22f, x = i * 0.36f; auto wv = [&](int j) { return x + ((j & 1) ? 0.08f : -0.08f); }; line(wv(k), y0, wv(k + 1), y0 + 0.22f, 0.12f, red); } break;  // hot
    case B_METAL:  // two bands with a row of rivets each
        for (int k = 0; k < 2; k++) { const float y = k ? 0.38f : -0.40f, w = k ? 0.72f : 0.78f; box(0, y, w, 0.14f, 0.03f, K(0x98A4B8), K(0x5C6880), 0, 0.05f); for (int i = 0; i < 5; i++) ell((i - 2) * w * 0.42f, y, 0.055f, 0.055f, white, pale); } break;
    case B_STRIPED: { static const float w[8][2] = {{-0.52f, 0.09f}, {-0.34f, 0.04f}, {-0.20f, 0.07f}, {-0.05f, 0.03f}, {0.10f, 0.09f}, {0.27f, 0.03f}, {0.40f, 0.06f}, {0.54f, 0.03f}}; for (auto& q : w) box(q[0], -0.10f, q[1], 0.52f, 0, dk, dk); for (int i = 0; i < 6; i++) box(-0.46f + i * 0.185f, 0.58f, 0.055f, 0.075f, 0, dk, dk); } break;
    case B_CLAY: box(0, -0.72f, 0.92f, 0.24f, 0.08f, light(c, 0.12f), dark(c, 0.22f), 0, 0.06f); ell(0, -0.92f, 0.62f, 0.11f, K(0x50301C), K(0x301810)); break;  // the rim of the pot
    case B_HEX: for (int i = -1; i <= 1; i += 2) trap(i * 0.20f, 0.46f, 0.15f, 0.34f, 0.8f, red, red1, 0, 0.05f, -i * 0.25f); star(0, -0.10f, 0.52f, 14, 4.6f, K(0xFFE060), K(0xE09820), 0, 0.06f); line(-0.20f, -0.10f, -0.05f, 0.08f, 0.12f, dk); line(-0.05f, 0.08f, 0.24f, -0.28f, 0.12f, dk); break;  // approved
    case B_BRICK: {  // twelve of them, and each hit takes one away
        static const float q[12][3] = {{-0.31f, -0.80f, 0.28f}, {0.31f, -0.80f, 0.28f}, {-0.58f, -0.40f, 0.26f}, {0, -0.40f, 0.26f}, {0.58f, -0.40f, 0.26f}, {-0.44f, 0, 0.41f}, {0.44f, 0, 0.41f}, {-0.58f, 0.40f, 0.26f}, {0, 0.40f, 0.26f}, {0.58f, 0.40f, 0.26f}, {-0.31f, 0.80f, 0.28f}, {0.31f, 0.80f, 0.28f}}; static const int goes[12] = {4, 9, 1, 7, 11, 3, 6, 0, 10, 2, 8, 5};
        const int left = (int)ceilf(g_hpf * 12 - 0.01f); for (int i = 0; i < 12; i++) if (goes[i] < left) box(q[i][0], q[i][1], q[i][2], 0.165f, 0.02f, light(c, i % 3 == 0 ? 0.16f : 0.02f), dark(c, i % 3 == 1 ? 0.30f : 0.14f), M_CLAY, 0.035f); break; }
    case B_PIPER:  // one speaker, and the bars go up and down
        box(0, 0.04f, 1.14f, 0.70f, 0.10f, dk, K(0x181C28), 0, 0.07f); { const float pu = 1 + 0.10f * fabsf(sinf(time * 7 + wob)); ell(-0.48f, 0.04f, 0.50f, 0.50f, K(0xF08828), K(0xB85010), 0, 0.05f); ell(-0.48f, 0.04f, 0.26f * pu, 0.26f * pu, K(0x5C2808), K(0x341404)); }
        for (int i = 0; i < 4; i++) { const float h = 0.10f + 0.38f * fabsf(sinf(time * (5 + i * 1.7f) + wob + i * 2)); box(0.22f + i * 0.22f, 0.52f - h, 0.075f, h, 0, i == 3 ? rgb(0xFF6040) : rgb(0x70F080), i == 3 ? red : rgb(0x30B050)); } break;
    case B_FLEA: box(0, 0.08f, 0.86f, 0.12f, 0.03f, white, pale); break;
    case B_WISP: { const bool on = sinf(time * 9 + wob * 3) > -0.4f; const Col f = on ? rgb(0xF07010) : dk; static const float q[5][2] = {{-0.30f, 0.80f}, {-0.36f, -0.10f}, {0, 0.24f}, {0.36f, -0.10f}, {0.30f, 0.80f}}; for (int i = 0; i < 4; i++) line(q[i][0], q[i][1], q[i + 1][0], q[i + 1][1], 0.09f, f); } break;  // a wire that is nearly through
    case B_BROOD:  // gumballs, and a slot
        ell(0, -0.14f, 0.78f, 0.74f, K(0xE8F8FF), K(0x98C8E8), 0, 0.06f); for (int i = 0; i < 8; i++) { static const float q[8][2] = {{-0.40f, 0.20f}, {0, 0.30f}, {0.40f, 0.20f}, {-0.20f, -0.06f}, {0.20f, -0.04f}, {-0.46f, -0.16f}, {0.48f, -0.18f}, {0.02f, -0.36f}}; static const int g[8] = {0xF04040, 0xFFD030, 0x40A0F0, 0x50C850, 0xF080C0, 0xF08828, 0xFFFFFF, 0x3C78D8}; ell(q[i][0], q[i][1], 0.19f, 0.19f, K(g[i]), dark(K(g[i]), 0.3f), 0, 0.03f); } box(0, 0.78f, 0.22f, 0.13f, 0.03f, dk, dk); break;
    case B_SLICK:  // butter, on its way down
        for (int k = 0; k < 2; k++) { static const float q[4][3] = {{-0.58f, 0.00f, 0.26f}, {-0.20f, 0.52f, 0.28f}, {0.20f, 0.10f, 0.24f}, {0.56f, 0.34f, 0.26f}}; const float e = k ? 0 : 0.07f; const Col w = k ? K(0xFFE468) : g_cut; for (auto& i : q) { const float y = i[1] + 0.06f * sinf(time * 1.6f + wob + i[0] * 5); line(i[0], -0.62f, i[0], y, i[2] + e, w); ell(i[0], y, i[2] * 0.62f + e, i[2] * 0.72f + e, w, w); } ell(0, -0.66f, 0.70f + e, 0.34f + e, w, w); } break;
    case B_ROCKET: box(0, 0.08f, 0.88f, 0.32f, 0.04f, white, pale, 0, 0.05f); star(0, 0.08f, 0.25f, 8, 3, red, red1); break;  // a warning label
    case B_ZAPPER: { static const float q[4][2] = {{0.24f, -0.62f}, {-0.22f, 0.04f}, {0.20f, 0.00f}, {-0.18f, 0.66f}}; for (int k = 0; k < 2; k++) for (int i = 0; i < 3; i++) line(q[i][0], q[i][1], q[i + 1][0], q[i + 1][1], k ? 0.16f : 0.30f, k ? rgb(0xFFE850) : g_cut); }
        if (sinf(time * 13 + wob * 5) > 0.3f) for (int i = -1; i <= 1; i += 2) { line(i * 0.95f, -0.3f, i * 1.25f, -0.1f, 0.08f, rgb(0xFFF4A0)); line(i * 1.25f, -0.1f, i * 1.02f, 0.14f, 0.08f, rgb(0xFFF4A0)); } break;
    case B_SMOKE: box(0, 0.10f, 0.62f, 0.44f, 0.06f, K(0xC8D0DC), K(0x707C94), 0, 0.05f); for (int k = -1; k <= 1; k++) box(0, 0.10f + k * 0.26f, 0.48f, 0.07f, 0.05f, dk, dk); break;  // a vent
    case B_BUBBLER: for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) { const float x = i * 0.36f + (j & 1) * 0.18f, y = j * 0.34f; if (x * x + y * y * 0.8f < 0.52f) ell(x, y, 0.145f, 0.145f, rgb(0xF4FEFF), rgb(0x98D8F0), 0, 0.03f); } break;
    case B_MEDIC: box(0, 0.02f, 0.62f, 0.54f, 0.08f, white, pale, 0, 0.05f); box(0, 0.02f, 0.40f, 0.14f, 0, red, red); box(0, 0.02f, 0.14f, 0.40f, 0, red, red); break;
    case B_STONE: line(-0.86f, 0.42f, 0.86f, 0.42f, 0.12f, dark(c, 0.45f)); textInk(0, -0.52f, "10", 0.86f, white, 0, 2); break;  // ten of whatever that is
    case B_DECOY: ell(0, -0.02f, 0.64f, 0.66f, white, pale, 0, 0.05f); ring(0, -0.02f, 0.46f, 0.15f, red); ell(0, -0.02f, 0.17f, 0.17f, red, red1); break;
    case B_TEAL: box(0.06f, 0.04f, 0.98f, 0.13f, 0.03f, white, pale, 0, 0.05f, 0.10f); break;  // the band that keeps them together
    case B_VIOLET: tape(0, 0.02f, 0.62f, 0.65f); tape(0, 0.02f, 0.62f, -0.65f); break;
    case B_LEATHER:  // quilted
        for (int k = 0; k < 2; k++) for (int i = -1; i <= 1; i += 2) line(i * -0.62f, -0.48f + k * 0.56f, i * 0.62f, 0.14f + k * 0.56f, 0.07f, dark(c, 0.45f)); { static const float q[5][2] = {{0, -0.17f}, {0, 0.39f}, {-0.62f, 0.11f}, {0.62f, 0.11f}, {0, -0.70f}}; for (auto& e : q) ell(e[0], e[1], 0.10f, 0.10f, K(0xF0C880), K(0xA87030), 0, 0.03f); } break;
    case B_GLASS: for (int i = 0; i < NGLASS; i++) { const float an = -PI / 2 + i * TAU / NGLASS; const Col g = K(BCOL[GLASS[i]]); put(S_BALLOON, M_RUBBER, cosf(an) * 0.50f, 0.02f + sinf(an) * 0.52f, 0.29f, 0.33f, light(g, 0.1f), dark(g, 0.2f), 0.05f); } break;  // one of each
    case B_WAX:  // some of it has already run down, and the label says what it's meant to smell of
        for (int k = 0; k < 2; k++) { const float o = k ? 0 : 0.07f; const Col w = k ? white : dark(c, 0.35f); line(-0.56f, -0.6f, -0.56f, 0.30f + 0.04f * sinf(time), 0.26f + o, w); ell(0, -0.72f, 0.68f + o * 0.5f, 0.30f + o * 0.5f, w, w); } box(0.10f, 0.12f, 0.52f, 0.42f, 0.03f, K(0xF088B8), K(0xC05088), 0, 0.05f); put(S_HEART, M_FLAT, 0.10f, 0.14f, 0.27f, 0.24f, white, white); break;
    case B_COFFIN:  // a frame, two boards across, and which way is up
        for (int i = -1; i <= 1; i += 2) { box(0, i * 0.88f, 0.94f, 0.13f, 0.02f, light(c, 0.15f), dark(c, 0.15f), 0, 0.05f); box(i * 0.82f, 0, 0.12f, 0.78f, 0.02f, light(c, 0.15f), dark(c, 0.15f), 0, 0.05f); } for (int i = -1; i <= 1; i += 2) { line(i * 0.26f, 0.46f, i * 0.26f, -0.14f, 0.12f, dk); tri(i * 0.26f, -0.30f, 0.20f, 0.20f, dk, dk); } break;
    case B_ORANGE: case B_LIME: case B_INDIGO: case B_CRIMSON: case B_CYAN: {  // the top layer is peeling, and the next one is under it
        const Col u = K(BCOL[LADDER[rung(type) - 1]]);
        { Push t(at(0.34f, 0.48f, -0.66f)); ell(0, 0, 0.46f, 0.30f, u, dark(u, 0.2f), 0, 0.05f); ell(0, -0.25f, 0.42f, 0.13f, white, pale, 0, 0.05f); }  // the flap, rolled up above it
        if (type == B_ORANGE) line(-0.80f, -0.30f, 0.80f, -0.30f, 0.20f, white); if (type == B_CRIMSON) { Push t(at(-0.08f, -0.26f, -0.16f)); for (int i = -1; i <= 1; i += 2) line(-0.52f, i * 0.17f, 0.52f, i * 0.17f, 0.07f, white); line(-0.40f, 0, 0.34f, 0, 0.11f, white); }
        if (type == B_INDIGO) for (int i = 0; i < 4; i++) { static const float z[4][3] = {{-0.5f, -0.62f, 0.11f}, {0.30f, -0.56f, 0.13f}, {-0.64f, 0.06f, 0.09f}, {-0.10f, -0.14f, 0.12f}}; star(z[i][0], z[i][1], z[i][2], 4, 2.6f, white, white); }
        break; }
    }
    (void)skin;
}

#pragma once
// ---------------------------------------------------------------- balloons
static float hullY(float x, float L, float H) { return H * sqrtf(tmax(0.f, 1 - x * x / (L * L))); }
static void hoop(float x, float w, float L, float H, Col c) { float h = hullY(fabsf(x) + w, L, H) - 0.8f; if (h > 1) box(x, 0, w, h, 2, c, c); }
// The five later modifiers. Each changes the outline or glows, and each has its own spot, so any of them can go together:
// horns on the sides of the head, fire on top, boils at the edges, chain across the middle, gold along the bottom.
static void modsBehind(int mods, float r, float wob, float time) {
    if (mods & MOD_CURSE) { glow(0, -r * 0.2f, r * 2.3f, rgb(0x8038C8, 0.75f)); for (int i = -1; i <= 1; i += 2) { line(i * r * 0.5f, -r * 0.62f, i * r * 1.06f, -r * 0.98f, r * 0.36f, K(0xD8C8A8), M_BONE, 1.4f); line(i * r * 1.06f, -r * 0.98f, i * r * 1.02f, -r * 1.42f, r * 0.24f, K(0xE8DCC0), M_BONE, 1.3f); tri(i * r * 0.97f, -r * 1.64f, r * 0.1f, r * 0.2f, K(0xF4ECD8), K(0xD8C8A8), M_BONE, 1.1f, -i * 0.25f); } }
    if (mods & MOD_WRATH) { glow(0, 0, r * 2.0f, rgb(0xE04818, 0.7f)); for (int i = -1; i <= 1; i++) flame(i * r * 0.36f, -r * (i ? 1.1f : 1.34f), r * (i ? 0.44f : 0.62f), time + wob + i, i * 0.35f); }
    if (mods & MOD_GILD) { glow(0, r * 0.3f, r * 1.9f, rgb(0xE8B030, 0.6f)); for (int i = 0; i < 3; i++) { float t = fmodf(time * 0.9f + i * 0.333f + wob, 1.f); ell(sinf(i * 2.4f + wob) * r * 0.5f, r * (0.9f + t * 1.0f), r * 0.15f * fabsf(cosf(time * 7 + i)) + 0.6f, r * 0.15f, K(0xFFE060, 1 - t), K(0xE8A020, 1 - t), M_PLASTIC, 0.8f); } }
    if (mods & MOD_BLOAT) glow(0, 0, r * 1.9f, rgb(0x90A830, 0.5f));
}
static void modsFront(int mods, float r, float wob, float time) {
    if (mods & MOD_WRATH) { static const float c[4][4] = {{-0.1f, -0.92f, 0.12f, -0.45f}, {0.12f, -0.45f, -0.2f, -0.05f}, {-0.2f, -0.05f, -0.62f, 0.2f}, {-0.2f, -0.05f, 0.42f, 0.38f}}; float a = 0.8f + 0.2f * sinf(time * 6 + wob); for (int k = 0; k < 2; k++) for (auto& q : c) line(q[0] * r, q[1] * r, q[2] * r, q[3] * r, r * (k ? 0.09f : 0.22f), k ? K(0xFFD060, a) : rgb(0x3A0C04)); }  // split skin with fire under it
    if (mods & MOD_BLOAT) { static const float q[6][3] = {{-0.86f, -0.32f, 0.25f}, {0.9f, 0.1f, 0.29f}, {-0.74f, 0.52f, 0.2f}, {0.46f, -0.72f, 0.21f}, {0.42f, 0.66f, 0.24f}, {-0.28f, -0.5f, 0.15f}}; for (int i = 0; i < 6; i++) { float w = r * q[i][2] * (1 + 0.1f * sinf(time * 4 + i * 1.7f + wob)); ell(q[i][0] * r, q[i][1] * r, w, w, K(0xC8D860), K(0x687820), M_RUBBER, 1.3f); ell(q[i][0] * r, q[i][1] * r, w * 0.36f, w * 0.36f, K(0xF4F0B0), K(0xD0C860)); } }
    if (mods & MOD_CHAIN) { Push p(at(0, 0, -0.42f)); for (int i = -2; i <= 2; i++) { float x = i * r * 0.41f; if (i & 1) box(x, 0, r * 0.23f, r * 0.08f, r * 0.08f, K(0xB0B8C4), K(0x68707C), M_METAL, 1.4f); else { ell(x, 0, r * 0.27f, r * 0.2f, K(0xC8D0DC), K(0x68707C), M_METAL, 1.4f); ell(x, 0, r * 0.13f, r * 0.08f, INK, INK); } } }
    if (mods & MOD_GILD) for (int i = 0; i < 5; i++) { float an = PI * (0.14f + 0.18f * i); gold(cosf(an) * r * 0.78f, sinf(an) * r * 0.76f, r * 0.2f); }
}
static void chainTo(float x, float y) {  // from here to the balloon in front, sagging a little
    float d = sqrtf(len2(x, y)), an = atan2f(y, x); int n = tmax(2, (int)(d / 8)); for (int i = 1; i < n; i++) { float t = (float)i / n; Push p(at(x * t, y * t + sinf(t * PI) * 5, an)); if (i & 1) box(0, 0, 6, 2, 1.8f, rgb(0xE8ECF4), rgb(0x98A0AC), M_METAL, 2); else { ell(0, 0, 6.2f, 4.6f, rgb(0xF0F4FA), rgb(0x98A0AC), M_METAL, 2); ell(0, 0, 2.8f, 1.7f, INK, INK); } }
}
static void drawBalloon(int type, int mods, float r, float wob, float time, float hpf = 1, int seg = 4, float dir = 0) {
    Vivid vv(isBlimp(type) ? 0.55f : 0.85f); bool camo = (mods & MOD_CAMO) != 0, big = isBlimp(type); float sw = big ? 0 : sinf(time * 2.4f + wob) * 0.09f; Col c = K(BCOL[type]), lo = dark(c, 0.24f);
    auto skin = [&](Prim& p) -> Prim& { p.seed = 0.13f + fmodf(fabsf(wob), 1.f) * 0.7f; p.ex = camo ? 1.f : 0.f; return p; }; g_blink = fmodf(fabsf(wob) * 0.77f, 1.3f);
    if (!big) {
        g_lookX = cosf(dir); g_lookY = tmax(-0.5f, sinf(dir)) * 0.9f + 0.15f;  // they watch where they're going
        Push base(at(0, 0, sw)); bool bloat = (mods & MOD_BLOAT) != 0; Push fat(at(0, 0, 0, bloat ? 1.14f + 0.03f * sinf(time * 3 + wob) : 1)); modsBehind(mods, r, wob, time); bool heart = (mods & MOD_REGROW) != 0; int m = type == B_METAL ? M_METAL : type == B_STRIPED ? M_STRIPE : type == B_CLAY ? M_CLAY : type == B_STONE ? (camo ? M_CLAY : M_ROCK) : type == B_LEATHER || type == B_WAX ? M_CLAY : type == B_COFFIN ? M_WOOD : type == B_GLASS ? M_METAL : M_RUBBER; Col a = c, b = lo;
        if (type == B_ROCKET) for (int i = -1; i <= 1; i += 2) tri(i * r * 0.78f, r * 0.72f, r * 0.36f, r * 0.55f, K(0xF4F4F8), K(0xB4BCCC), M_PLASTIC, 1.4f, i * 0.35f);  // fins
        if (type == B_GLASS) { a = K(0x4C4858); b = K(0x201C28); } if (type == B_WAX) { b = K(0xA08048); line(0, -r * 1.0f, r * 0.08f, -r * 1.4f, r * 0.14f, K(0x3C3028), M_CLAY, 1); } if (type == B_COFFIN) { a = K(0x7C5430); b = K(0x3C2616); }
        g_hpf = hpf; g_seg = seg; if (type == B_BRICK) { a = K(0x4C342C); b = K(0x2C1C1A); m = M_CLAY; } if (type == B_BROOD) b = K(0x5C4454);
        if (type == B_METAL) { a = K(0xC0C8D8); b = K(0x707C94); } if (type == B_STRIPED) { a = K(0xF8F8FC); b = K(0x34323C); } if (type == B_WHITE) b = K(0xC4CCDC); if (type == B_BLACK) { a = K(0x4A4856); b = K(0x1E1C26); }
        Col kc = type == B_STRIPED ? K(0x34323C) : b; tri(0, r * (heart ? 1.06f : 1.14f), r * 0.24f, r * 0.17f, kc, dark(kc, 0.3f), M_CLAY, 1.3f); box(0, r * (heart ? 0.98f : 1.04f), r * 0.15f, r * 0.07f, r * 0.06f, K(0xC8A878), K(0x7C5830), M_CLAY, 0.8f);
        { Push u(at(0, 0, 0, r)); crest(type, type == B_METAL ? a : c, time, wob); for (int i = -1; i <= 1; i++) line(i * 0.06f, 1.12f, i * 0.16f + 0.05f * sinf(time * 3.4f + wob + i), 1.44f, 0.09f, i ? dark(kc, 0.15f) : light(kc, 0.18f), 0, 0.05f); }  // its own outline, and a paper tassel
        g_cut = type == B_BLACK ? rgb(0x100C16) : dark(type == B_METAL ? b : type == B_STRIPED ? K(0x60586C) : c, 0.66f);
        skin(heart ? put(S_HEART, m, 0, 0, r * 1.28f, r * 1.06f, a, b, OW) : put(S_BALLOON, m, 0, 0, r * (bloat ? 1.08f : 0.92f), r * 1.10f, a, b, OW));
        if (type == B_METAL) for (int i = -1; i <= 1; i += 2) for (int k = -1; k <= 1; k += 2) ell(i * r * 0.5f, (k * 0.62f - 0.02f) * r, r * 0.08f, r * 0.08f, K(0xF4F8FF), K(0x586478), 0, 0.7f);
        { Push u(at(0, heart ? -r * 0.10f : 0, 0, r * (heart ? 0.92f : 0.94f))); balloonFace(type, type == B_STRIPED ? K(0xB8B8C0) : c, lo, time, wob, skin); }
        if (camo && (type == B_GLASS || type == B_COFFIN)) { static const float q[5][5] = {{-0.56f, -0.52f, 0.32f, 0.20f, 0.6f}, {0.62f, -0.40f, 0.28f, 0.22f, -0.7f}, {-0.60f, 0.36f, 0.26f, 0.2f, -0.6f}, {0.2f, -0.84f, 0.3f, 0.13f, 0.2f}, {0.44f, 0.60f, 0.26f, 0.16f, -0.6f}}; for (int i = 0; i < 5; i++) { auto& e = q[i]; Col g = K(i % 3 == 0 ? 0x34481C : i % 3 == 1 ? 0x7C6830 : 0x1C2814); ell(e[0] * r, e[1] * r, e[2] * r, e[3] * r, g, dark(g, 0.25f), M_FUR, 0, e[4]); } }  // mold won't take on iron and oak by itself, so it grows around the face
        if (type == B_CLAY || type == B_STONE || type == B_COFFIN) for (int k = 0; k < 3; k++) if (hpf < 0.76f - k * 0.25f) { float x = (k - 1) * r * 0.62f, y = (k == 1 ? -0.95f : -0.35f) * r; for (int i = 0; i < 3; i++) { float nx = x + (i & 1 ? -0.17f : 0.2f) * r, ny = y + r * 0.27f; line(x, y, nx, ny, type == B_COFFIN ? 3.f : 1.9f, K(type == B_COFFIN ? 0x080404 : 0x4C2810)); x = nx; y = ny; } }
        if (mods & MOD_ARMOR && (type == B_METAL || type == B_CLAY || type == B_COFFIN)) for (int i = 0; i < 2; i++) { Push p(at(0, 0, i ? 0.7f : -0.7f)); box(0, 0, r * 0.92f, r * 0.17f, 1, K(0x7C8698), K(0x4C5464), M_METAL, 1.2f); for (int k = -1; k <= 1; k += 2) ell(k * r * 0.62f, 0, r * 0.07f, r * 0.07f, K(0xF4F8FF), K(0xF4F8FF)); }
        modsFront(mods, r, wob, time);
        if (type == B_HEX && seg > 0) {  // the shield: six straight sides, so nobody takes it for a Warden's round ward
            const float R = r * 1.62f, al = 0.40f + 0.15f * tmin(seg, 4), spin = time * 0.5f + wob; const Col g = rgb(0xF4CC70, al); ell(0, 0, R * 0.88f, R * 0.88f, rgb(0xF4CC70, 0.08f * al), rgb(0xF4CC70, 0.20f * al));
            for (int i = 0; i < 6; i++) { const float p = spin + i * TAU / 6, q = p + TAU / 6; line(cosf(p) * R, sinf(p) * R, cosf(q) * R, sinf(q) * R, r * 0.27f, rgb(0x4C2C10, al)); }
            for (int i = 0; i < 6; i++) { const float p = spin + i * TAU / 6, q = p + TAU / 6; line(cosf(p) * R, sinf(p) * R, cosf(q) * R, sinf(q) * R, r * 0.15f, g); ell(cosf(p) * R, sinf(p) * R, r * 0.16f, r * 0.16f, rgb(0xFFF0C0, al), g); }
        }
        return;
    }
    g_lookX = 0.25f * sinf(time * 0.8f + wob); g_lookY = 0.7f;
    if (type == B_KING) {  // the king stays upright so his crown does too
        Push q(at(0, sinf(time * 1.6f) * 2, sinf(time * 1.3f) * 0.04f, r / 70)); int sk = (4 - seg) & 3; Col a = K(sk == 0 ? 0xF03834 : sk == 1 ? 0xD0D8E8 : sk == 2 ? 0x54525F : 0xFFFFFF), b = K(sk == 0 ? 0x9C1420 : sk == 1 ? 0x707C94 : sk == 2 ? 0x1C1A24 : 0xB8C4DA);
        tri(0, 70, 15, 10, b, dark(b, 0.3f), 0, 2); trap(0, 54, 58, 19, 0.62f, K(0x7C2C9C), K(0x501C6C), 0, 2.2f);
        g_cut = sk == 2 ? rgb(0x100C16) : dark(b, 0.66f); put(S_BALLOON, sk == 1 ? M_METAL : M_RUBBER, 0, 0, 62, 66, a, b, 2.8f); if (sk == 1) for (int i = 0; i < 10; i++) ell(cosf(i * TAU / 10) * 52, -4 + sinf(i * TAU / 10) * 53, 2.8f, 2.8f, K(0xF4F8FF), K(0x586478), 0, 1);
        trap(0, -60, 38, 12, 1.2f, K(0xFFE060), K(0xD89018), M_METAL, 2.6f); for (int i = -1; i <= 1; i++) { const float h = i ? 16.f : 22.f; tri(i * 29.f, -70 - h, 15, h, K(0xFFE880), K(0xF0B020), M_PLASTIC, 2.2f, i * 0.14f); } skull(0, -62, 11);
        for (int i = -1; i <= 1; i += 2) { cEye(i * 22.f, -10, 18, 0, 0.60f, 1.0f, dark(b, 0.40f), time, rgb(0xF0A858)); } for (int i = -1; i <= 1; i++) slit(i * 12.f, 32.f - abs(i) * 2.f, 2.6f, 9.f - abs(i) * 1.6f); return;
    }
    Push base(at(0, 0, dir + sinf(time * 1.7f + wob) * 0.03f, 1, type == B_PHANTOM && camo ? 0.38f : 1)); const float DN = -PI / 2; auto fin = [&](float x, float y, float w, float h, Col f, float an) { tri(x, y, w, h, light(f, 0.12f), f, M_PLASTIC, 2, an); };
    auto pod = [&](float x, float y, float s, Col f) { box(x, y, 8 * s, 3.6f * s, 3 * s, f, dark(f, 0.35f), M_PLASTIC, 1.6f); ell(x - 9 * s, y, 1.8f * s, 6 * s, K(0xFFFFFF, 0.5f), K(0xFFFFFF, 0.5f)); };
    auto eyes2 = [&](float x, float y, float R, float tilt, float shut, Col white = CWHITE, Col iris = 0) { for (int i = -1; i <= 1; i += 2) cEye(i * x, y, R, R * 0.10f, tilt, tmax(shut, 0.4f), dark(c, 0.28f), time, white, iris); };
    // A beast is one big sheet with a second, lighter one lying along its back. What tells them apart is the outline and one large thing each: a harpoon, a skull, a lamp, a pair of claws.
    g_cut = dark(c, 0.70f); auto hull = [&](float cx, float L, float H, Col p, Col q) { skin(ell(cx, 0, L, H, p, q, M_RUBBER, 2.4f)); skin(ell(cx - L * 0.10f, 0, L * 0.72f, H * 0.56f, light(p, 0.14f), p, M_RUBBER, 0)); };
    // Beasts are seen from above, nose to the right. A Push(at(0, 0, DN)) turns the page so faces can be drawn mouth down: x is then across, y is forward.
    switch (type) {
    case B_MINNOW: {  // half fish, and the back half has already been eaten
        const Col f = K(0x188078), bn = K(0xE8E0C0), b1 = K(0x908468); for (int i = -1; i <= 1; i += 2) { fin(-55, i * 9.f, 6, 13, f, -PI / 2 + i * 0.6f); fin(2, i * 25.f, 8, 11, f, i > 0 ? PI + 0.7f : -0.7f); } (void)b1; line(-52, 0, -10, 0, 5, bn, M_BONE, 1.6f); for (int i = 0; i < 2; i++) { const float h = 10.f + i * 4; for (int s = -1; s <= 1; s += 2) line(-46.f + i * 12, s * h, -40.f + i * 12, 0, 4.4f, bn, M_BONE, 1.4f); }
        hull(10, 33, 25, c, K(0x147068)); Push d(at(0, 0, DN)); eyes2(13, 20, 9.4f, 0.45f, 0.5f); cMouth(0, 35, 17, 6.4f, 13, 7); } break;
    case B_WHALE: {  // everything that ever tried to kill it is still sticking out
        const Col f = K(0x283C80); box(-60, 0, 14, 8, 6, light(f, 0.1f), f, M_PLASTIC, 2); for (int i = -1; i <= 1; i += 2) { ell(-73, i * 17.f, 9, 21, light(f, 0.12f), f, M_PLASTIC, 2.2f, i * 0.45f); fin(4, i * 43.f, 12, 15, f, i > 0 ? PI - 0.5f : 0.5f - 1.0f); }
        hull(0, 65, 39, c, K(0x20306C)); for (int k = 0; k < 2; k++) { static const float hp[2][3] = {{-30, -14, -2.2f}, {-14, 18, 2.1f}}; const float a = hp[k][2], x = hp[k][0], y = hp[k][1]; ell(x, y, 7, 5.4f, K(0x901820), K(0x500C14), 0, 1); line(x, y, x + cosf(a) * 40, y + sinf(a) * 40, 5, K(0xC89050), M_WOOD, 1.6f); }
        ell(8, 0, 5, 3.4f, INK, INK, 0, 1.4f); for (int i = 0; i < 3; i++) { float t = fmodf(time * 0.8f + i * 0.33f, 1.f); ell(8 - t * 20, sinf(t * 5 + i * 2) * 5, 3 + t * 5, 3 + t * 5, K(0xD02830, 0.85f * (1 - t)), K(0x901020, 0.85f * (1 - t))); }  // it doesn't blow water any more
        Push d(at(0, 0, DN)); eyes2(21, 28, 11.5f, -0.30f, 0.60f, rgb(0xFFF0C0)); cMouth(0, 52, 26, 9, 21, 11); } break;
    case B_JELLY: {  // every one of its hairs has an opinion
        for (int i = 0; i < 4; i++) { float y = -24.f + i * 16.f, x = -10, l = i & 1 ? 10.f : 12.f, a = PI; for (int k = 0; k < 4; k++) { float nx = x - l, ny = y + sinf(time * 4 - k * 1.1f + i * 1.3f) * 6; a = atan2f(ny - y, nx - x); line(x, y, nx, ny, 8.4f - k * 0.6f, K(0x50A048), M_RUBBER, 1.6f); x = nx; y = ny; }
            Push h(at(x, y, a)); ell(3, 0, 9, 7, K(0x70B858), K(0x286830), M_RUBBER, 1.7f); for (int k = -1; k <= 1; k += 2) ell(5, k * 3.2f, 2.6f, 1.2f, LAMP, LAMP, 0, 0, k * -0.4f); }
        float pu = 1 + 0.04f * sinf(time * 4); hull(6, 36, 38 * pu, c, K(0xC84C44)); for (int i = 0; i < 3; i++) { Push q(at(-10.f + (i == 1) * 3, (i - 1) * 16.f, -dir)); put(S_BALLOON, M_RUBBER, 0, 0, 5, 6, K(0xFF90C8), K(0xD84890), 1.3f); }
        Push d(at(0, 0, DN)); eyes2(13.5f, 17, 9.4f, 0.40f, 0.65f, rgb(0xFFF8C0), rgb(0x50C050)); cMouth(0, 32, 14, 4.6f, 5, 6); } break;
    case B_TURTLE: {  // it wears its graveyard
        const Col s0 = K(0xD8C878), s1 = K(0x9C8840); if (seg) { float w = sinf(time * 2.2f + wob) * 0.25f; for (int i = -1; i <= 1; i += 2) { ell(24, i * 44.f, 10, 20, s0, s1, M_RUBBER, 2.2f, i * (0.5f + w)); ell(-32, i * 38.f, 8, 14, s0, s1, M_RUBBER, 2.2f, i * (-0.6f - w)); for (int k = -1; k <= 1; k++) { tri(20 + i * 0.f + k * 5.f, i * 63.f, 2.4f, 5, CWHITE, CWHITE, 0, 1.2f, i > 0 ? PI : 0); } } tri(-56, 0, 5, 10, s0, s1, M_RUBBER, 2, -PI / 2);
            ell(58, 0, 19, 17, K(0xE4D488), K(0xA89448), M_RUBBER, 2.2f); { Push d(at(0, 0, DN)); eyes2(8.5f, 60, 6.6f, 0.42f, 0.65f); tri(0, 78, 6, 7, K(0xC8A850), K(0x786020), M_BONE, 1.6f, PI); cMouth(0, 71, 11, 2.8f, 6, 5); } }
        ell(0, 0, 52, 44, K(0xE0D090), K(0xA08C48), M_PLASTIC, 2.6f); skin(ell(0, 0, 45, 37, seg ? c : K(0x4C7C40), K(0x34682C), M_RUBBER, 2)); for (int i = 0; i < 6; i++) { const float an = i * TAU / 6; line(cosf(an) * 22, sinf(an) * 18, cosf(an) * 43, sinf(an) * 35, 3, g_cut); } star(0, 0, 26, 6, 2, g_cut, g_cut); star(0, 0, 22, 6, 2, seg ? rgb(0xFFE08C) : K(0x8C9C60), seg ? rgb(0xF0A040) : K(0x586840)); { Push g(at(0, 0, -dir)); skull(0, 0, 14); }  // seven plates, a lamp under the middle one and a skull on it
        if (!seg) { ring(0, 0, 49, 3, K(0xFFFFFF, 0.55f + 0.3f * sinf(time * 9))); ell(47, 0, 6, 11, INK, INK, 0, 1.4f); for (int i = -1; i <= 1; i += 2) ell(48, i * 4.6f, 2.6f, 2.6f, rgb(0xFFF080), rgb(0xFFC030)); } } break;
    case B_STINGRAY: {  // a grin with wings
        bool keep = camo; camo = true; float s = r / 30, w = sinf(time * 6 + wob) * 0.05f; line(-22 * s, 0, -52 * s, sinf(time * 7 + wob) * 6 * s, 3.8f * s, K(0x343A2C), 0, 1.6f); { Push t(at(-54 * s, sinf(time * 7 + wob) * 6 * s)); tri(0, 0, 4 * s, 8 * s, CWHITE, K(0xB0A890), M_BONE, 1.5f, -PI / 2); }
        for (int i = -1; i <= 1; i += 2) { tri(-4 * s, i * 21 * s, 19 * s, 17 * s, K(0x586040), K(0x3C4430), M_PLASTIC, 2.2f, i > 0 ? PI + w : -w); glow(-26 * s, i * 9 * s, 11 * s, K(0xFF7020, 0.9f)); ell(-23 * s, i * 9 * s, 5 * s, 4 * s, K(0x5C6068), K(0x3A3E48), M_METAL, 1.4f); } skin(ell(2 * s, 0, 31 * s, 18 * s, K(0x6C7450), K(0x3E4630), M_RUBBER, 2.4f)); camo = keep;
        Push d(at(0, 0, DN, s)); for (int i = -1; i <= 1; i += 2) cEye(i * 9.5f, 14, 6.4f, 1.8f, 0.55f, 0.65f, K(0x3C4430), time, rgb(0xFFE880)); cMouth(0, 27, 14, 4.4f, 10, 7); } break;
    case B_LEVIATHAN: {  // the great one: six eyes, and it only needs the mouth
        const Col f = K(0x701C2C), h0 = K(0xF0E4C0), h1 = K(0x8C7C58); for (int i = -1; i <= 1; i += 2) { fin(-74, i * 26.f, 15, 27, f, -PI / 2 + i * 0.7f); for (int k = 0; k < 2; k++) fin(-34.f + k * 40, i * 52.f, 16, 18, f, i > 0 ? PI + 0.35f : -0.35f); }
        hull(0, 84, 50, K(0xC84050), K(0x5C1424)); for (int i = 0; i < 4; i++) { const float z = 17.f - abs(i - 2) * 2.f; tri(-62.f + i * 23, 0, z * 0.62f, z, h0, h1, M_BONE, 2, -PI / 2); }
        Push d(at(0, 0, DN)); eyes2(21, 46, 14, 0.50f, 0.50f, rgb(0xFFE860), rgb(0xE02010)); eyes2(36, 25, 8.4f, 0.45f, 0.45f, rgb(0xFFE860)); cMouth(0, 72, 34, 12, 30, 12); } break;
    case B_EEL: {  // a long back of ribs, winding, with a mouth full of needles
        auto wy = [&](float x) { return sinf(time * 4.5f + x * 0.055f + wob) * 9 * tclamp((52 - x) / 60, 0.f, 1.f); };
        for (int i = 13; i >= 0; i--) { float x = 40.f - i * 9, w = i < 3 ? 17.f + i * 0.8f : 19.f - (i - 3) * 1.45f; Prim& q = ell(x, wy(x), 10, w, i % 4 < 2 ? c : light(c, 0.22f), K(0x3C4C38), M_RUBBER, i % 2 ? 1.8f : 0); if (i == 4) skin(q); }
        ell(48, 0, 24, 20, light(c, 0.1f), K(0x4C5C40), M_RUBBER, 2.4f); ell(63, 0, 12, 15, K(0xA83848), K(0x601C28), M_RUBBER, 1.8f); ell(64, 0, 9, 11.5f, INK, INK); for (int i = 0; i < 12; i++) { const float an = i * TAU / 12; tri(64 + cosf(an) * 7.6f, sinf(an) * 9.6f, 1.7f, i & 1 ? 3.6f : 5.4f, CWHITE, K(0xC8C0A0), 0, 0.6f, an - PI / 2); }
        Push d(at(0, 0, DN)); eyes2(12, 43, 7.4f, 0.35f, 0.35f, rgb(0xFFF080)); } break;
    case B_LANTERN: {  // an angler: nearly all jaw, and a light that is not for you
        Col f = K(0x1C3C44); glow(76, 0, 80, rgb(0x70E8D8, 0.55f)); for (int i = -1; i <= 1; i += 2) { fin(-54, i * 14.f, 11, 18, f, -PI / 2 + i * 0.6f); fin(-6, i * 47.f, 11, 14, f, i > 0 ? PI - 0.4f : 0.4f); }
        hull(-4, 50, 44, c, K(0x142C34));
        ell(29, 0, 25, 41, light(c, 0.08f), K(0x1C3C44), M_RUBBER, 2.4f); ell(36, 0, 15, 32, INK, INK); for (int i = 0; i < 5; i++) { float y = -23.f + i * 11.5f, x = sqrtf(tmax(0.f, 1 - y * y / 1000)) * 16; tri(33 + x, y, 5, 12, CWHITE, K(0xD8D0B0), M_BONE, 1.4f, -PI / 2); }
        { Push d(at(0, 0, DN)); for (int i = -1; i <= 1; i += 2) { cEye(i * 25.f, 2, 13, 2.2f, 0.5f, 0.6f, f, time, rgb(0xE0FFF0), rgb(0x90D8C8)); } }
        float ly = sinf(time * 1.9f + wob) * 7; line(-2, 0, 44, ly * 0.6f - 4, 4, K(0x587C7C), M_BONE, 1.6f); line(44, ly * 0.6f - 4, 72, ly, 3.2f, K(0x587C7C), M_BONE, 1.6f); ell(76, ly, 10, 10, rgb(0xF0FFF0), rgb(0x60D8C8), M_RUBBER, 1.8f); { Push d(at(76, ly, DN)); skull(0, 0, 6); } glow(76, ly, 30, rgb(0xA0FFF0, 0.6f));
    } break;
    case B_DIGGER: {  // a mole in a shroud, dragging a coffin, claws like shovels
        for (int i = -1; i <= 1; i += 2) line(-44, i * 9.f, -66, i * 6.f, 2.4f, K(0xA0A4AC), M_METAL, 1.2f);
        { Push q(at(-84, sinf(time * 1.6f) * 3)); trap(-4, 0, 16, 20, 0.62f, K(0x7C5030), K(0x442814), M_WOOD, 2, -PI / 2); trap(14, 0, 16, 9, 0.66f, K(0x7C5030), K(0x442814), M_WOOD, 2, PI / 2); box(-2, 0, 13, 1.8f, 1, K(0xD8B860), K(0x98782C), M_METAL, 1); box(3, 0, 1.8f, 7, 1, K(0xD8B860), K(0x98782C), M_METAL, 1); }
        float dg = sinf(time * 5) * 0.22f; for (int i = -1; i <= 1; i += 2) { Push q(at(30, i * 45.f, i * 0.2f + dg)); ell(0, 0, 20, 15, K(0x8C7058), K(0x4C3828), M_FUR, 2.2f); for (int k = -1; k <= 1; k++) tri(28, k * 11.f, 6, 17, K(0xF0E8D0), K(0xB0A484), M_BONE, 1.8f, PI / 2 + k * 0.2f); }
        g_cut = rgb(0x241410); hull(-4, 54, 44, K(0x9C7858), K(0x4C3424));
        ell(36, 0, 27, 26, K(0x8C7058), K(0x4C3828), 0, 2.2f); Push d(at(0, 0, DN)); eyes2(12, 38, 9, 0.60f, 0.85f, rgb(0xFFF0B0)); ell(0, 58, 9, 8, K(0x6C4C44), K(0x3C2824), 0, 1.6f);
    } break;
    case B_BREATH: {  // no eyes, no fins: a pale lung around one black hole, and everything it ever breathed on, looking out
        for (int i = 0; i < 9; i++) { float t = fmodf(time * 0.45f + i / 9.f, 1.f), an = i * 2.4f; put(S_ELL, M_SMOKE, -30 - t * 80, sinf(an) * 40 * (1 - t * 0.3f), 30 + t * 18, 24 + t * 14, rgb(0xB0A8D0, 0.65f * (1 - t)), 0).seed = i * 0.37f; }
        glow(20, 0, 130, rgb(0x9080D0, 0.45f)); float br = 1 + 0.045f * sinf(time * 1.7f); Push q(at(0, 0, 0, br));
        for (int i = -1; i <= 1; i += 2) ell(-14, i * 30.f, 54, 36, K(0xB8B0C8), K(0x4C4464), M_CLAY, 2.6f); hull(4, 64, 54, K(0xD0C6E0), K(0x685C80)); g_cut = rgb(0x30203C);
        float o = 1 + 0.12f * sinf(time * 1.7f + 1); ell(26, 0, 32 * o, 36 * o, K(0x8C5070), K(0x4C2038), M_RUBBER, 2); ell(26, 0, 26 * o, 30 * o, INK, INK, 0, 1); for (int i = 0; i < 8; i++) { float an = i * TAU / 8 + 0.2f; tri(26 + cosf(an) * 20 * o, sinf(an) * 24 * o, 6, 10, K(0xF8F0E0), K(0xC8BCA4), M_BONE, 1.4f, an - PI / 2); }
    } break;
    case B_KNOT: {  // every string that ever held a balloon, pulled into one lump. A loop comes undone with each quarter it loses.
        auto rope = [&](int k, float t, float& x, float& y) { float a = k * PI / 6 + sinf(time * 0.5f + k) * 0.05f, ex = cosf(t) * (70 + (k & 1) * 5), ey = sinf(t) * (25.f + k % 3 * 7); x = ex * cosf(a) - ey * sinf(a); y = (ex * sinf(a) + ey * cosf(a)) * 0.9f; };
        glow(0, 0, 135, rgb(0x902818, 0.45f)); int loops = 2 + seg;
        // the skins of those it lost trail behind
        for (int i = 0; i < 10; i++) {
            float an = PI + (i - 4.5f) * 0.26f, x = cosf(an) * 58, y = sinf(an) * 52, turn = an; Col bc = dark(K(BCOL[i * 5 % 8]), 0.25f);
            for (int j = 0; j < 4; j++) { turn += (PI - turn) * 0.3f + sinf(time * 1.8f + i * 1.7f - j) * 0.16f; float st = 7.f + i % 3 * 2.5f, nx = x + cosf(turn) * st, ny = y + sinf(turn) * st; line(x, y, nx, ny, 1.8f, K(0x98805C), M_FUR, 0.8f); x = nx; y = ny; }
            Push s(at(x + cosf(turn) * 12, y + sinf(turn) * 12, turn - PI / 2)); put(S_BALLOON, M_CLAY, 0, 0, 6.f + i % 2, 13, bc, dark(bc, 0.5f), 1.4f); for (int j = -1; j <= 1; j += 2) line(j * 2.f, -8, j * 3.f, 5, 1.1f, dark(bc, 0.6f));  // empty, creased, hanging
        }
        ell(0, 0, 60, 54, K(0x4C3424), K(0x1C120C), M_FUR, 2.6f);
        // twisted cord: short slanted strands laid across the line of the rope, in three batches so the loops go over and under each other
        for (int j = 0; j < 54; j++) for (int k = 0; k < loops; k++) { float x0, y0, x1, y1, t = (j + k * 9) * TAU / 54; rope(k, t, x0, y0); rope(k, t + 0.05f, x1, y1); float an = atan2f(y1 - y0, x1 - x0) + 0.75f, w = 6.5f - k % 2; Col c0 = K(k % 3 == 0 ? 0xC09860 : k % 3 == 1 ? 0x94703C : 0x8C4030); line(x0 - cosf(an) * w, y0 - sinf(an) * w, x0 + cosf(an) * w, y0 + sinf(an) * w, 5.5f, c0, M_FUR, 1.1f); }
        // loose ends
        for (int i = 0; i < 6 - loops; i++) { float an = 0.7f + i * 1.9f, x = cosf(an) * 56, y = sinf(an) * 50; for (int j = 0; j < 14; j++) { float tw = an + sinf(time * 3 - j * 0.4f + i) * 0.7f, w = 5.5f - j * 0.25f; x += cosf(tw) * 4.2f; y += sinf(tw) * 4.2f; line(x - cosf(tw + 0.75f) * w, y - sinf(tw + 0.75f) * w, x + cosf(tw + 0.75f) * w, y + sinf(tw + 0.75f) * w, 4.6f, K(0xC09860), M_FUR, 1.1f); } }
        ell(6, 0, 21, 19, INK, INK, 0, 1.5f); { Push s(at(6, 0, -PI / 2)); cEye(0, 0, 16, 3.4f, 0, 0, K(0x6C3428), time, CWHITE, CRED); for (int i = 0; i < 9; i++) { const float an = i * TAU / 9 + 0.3f, r1 = i & 1 ? 9.f : 11.f; line(cosf(an) * 15, sinf(an) * 15, cosf(an + 0.16f) * r1, sinf(an + 0.16f) * r1, 1.1f, rgb(0xC83018)); } }  // and one thing in the middle of it, looking out
    } break;
    case B_FOGHORN: { Col f = K(0x8C5420); for (int i = -1; i <= 1; i += 2) { fin(-44, i * 19.f, 10, 16, f, -PI / 2 + i * 0.7f); } float blow = 1 + tmax(0.f, sinf(time * 5)) * 0.08f; static const float hp[4][3] = {{26, 26, 0.9f}, {26, -26, -0.9f}, {-14, 34, 1.5f}, {-14, -34, -1.5f}};
        for (int i = 0; i < 4; i++) { if (i >= seg) continue; Push h(at(hp[i][0], hp[i][1], hp[i][2], blow)); box(0, 0, 11, 4.4f, 2, K(0xF0B840), K(0xA87018), M_METAL, 1.8f); trap(15, 0, 13, 7, 0.4f, K(0xA87018), K(0xFFE080), M_METAL, 2, -PI / 2 + PI); ell(22, 0, 4, 11, INK, INK); }
        hull(0, 50, 31, K(0xE8B050), K(0x9C5C20)); Push d(at(0, 0, DN)); eyes2(13, 22, 11.5f, 0.50f, 0.55f, CWHITE, rgb(0xE08020)); cMouth(0, 42, 13, 4, 7, 6); } break;
    case B_PHANTOM: {  // a sheet, a skull, and nothing in between
        for (int i = 0; i < 3; i++) { float y = -20.f + i * 20, l = 26 + 8 * sinf(time * 3 + i * 1.7f); trap(-44 - l * 0.6f, y, 12, l, 0.25f, K(0x7060B8, 0.75f), K(0xB0A0F0, 0.9f), 0, 1.6f, -PI / 2); }
        hull(0, 62, 34, K(0xC0B0F8), K(0x6454AC)); glow(34, 0, 40, K(0x90FFE8, 0.35f)); ell(34, 0, 25, 25, K(0xF4F0FF), K(0xA898D8), M_BONE, 1.8f); Push d(at(0, 0, DN));
        for (int i = -1; i <= 1; i += 2) { ell(i * 11.f, 32, 9, 10.5f, INK, INK, 0, 0, i * 0.35f); const float fl = 1 + 0.15f * sinf(time * 11 + i); ell(i * 11.f, 33, 4 * fl, 4.6f * fl, rgb(0xD0FFF8), rgb(0x40E0D0)); glow(i * 11.f, 33, 13, K(0x80FFE8, 0.6f)); line(i * 5.f, 19, i * 20.f, 24, 2.2f, K(0x6454AC)); } tri(0, 43, 3, 4, INK, INK); ell(0, 54, 8.5f, 7.5f + 2 * sinf(time * 2), INK, INK, 0, 1.6f); for (int i = -1; i <= 1; i++) tri(i * 4.6f, 50, 1.9f, 3, CWHITE, CWHITE, 0, 0, PI); } break;
    case B_GLUTTON: { float o = 0.60f + 0.2f * sinf(time * 3); Col f = K(0x642C58); for (int i = -1; i <= 1; i += 2) { fin(-50, i * 22.f, 12, 17, f, -PI / 2 + i * 0.8f); ell(0, i * 54.f, 14, 9, K(0xC060A8), f, M_PLASTIC, 2, i * 0.4f); } hull(0, 60, 57, K(0xCC68B0), K(0x742C68));
        pie(4, 0, 56, o + 0.09f, 0, g_cut, g_cut); pie(9, 0, 50, o, 0, rgb(0xFFD070), rgb(0xF07030)); /* its belly is a furnace */ ell(33, 0, 15, 11, K(0xF06070), K(0xA82840), M_RUBBER, 1.6f); line(24, 0, 46, sinf(time * 2) * 2, 1.8f, K(0x901C30)); { Push q(at(38, -6, 1.2f, 0.8f)); put(S_BALLOON, M_RUBBER, 0, 0, 6, 7.4f, K(0xF03834), K(0x9C1420), 1.4f); }
        for (int i = -1; i <= 1; i += 2) { for (int k = 0; k < 2; k++) { float d = 27.f + k * 17; tri(8 + cosf(o) * d + 1, i * (sinf(o) * d - 7), 7.6f, 11, CWHITE, K(0xE8E0D0), 0, 1.4f, i > 0 ? o * 0.4f : PI - o * 0.4f); } } Push d(at(0, 0, DN)); for (int i = -1; i <= 1; i += 2) cEye(i * 37.f, 4, 11, 2.4f, 0.1f, 0.12f, f, time, rgb(0xFFF0C0)); } break;
    }
    if (!isBoss(type)) for (int k = 0; k < 3; k++) if (hpf < 0.75f - k * 0.25f) { float x = (k == 0 ? -0.30f : k == 1 ? 0.18f : -0.02f) * r, y = (k == 0 ? -0.22f : k == 1 ? 0.24f : 0.02f) * r; star(x, y, r * 0.17f, 7, 3, K(0x1C1410, 0.75f), K(0x1C1410, 0.75f), 0, 0, k * 1.3f); star(x, y, r * 0.09f, 6, 3, K(0xFF8030), K(0xFF8030), 0, 0, k); }  // burn holes as it is worn down
    if ((mods & MOD_ARMOR)) { float w = type == B_TURTLE ? 50.f : type == B_JELLY ? 33.f : type == B_WHALE ? 65.f : type == B_MINNOW ? 43.f : type == B_LEVIATHAN ? 84.f : type == B_LANTERN ? 50.f : 32.f, h = type == B_LANTERN ? 44.f : type == B_TURTLE ? 42.f : type == B_JELLY ? 34.f : type == B_WHALE ? 39.f : type == B_MINNOW ? 24.f : type == B_LEVIATHAN ? 50.f : 16.f; for (int i = -1; i <= 1; i += 2) { float x = i * w * 0.42f - 4, y = hullY(fabsf(x) + 5, w, h); box(x, 0, 6, y, 2, K(0x8C98AC), K(0x586478), M_METAL, 1.6f); for (int k = -2; k <= 2; k++) ell(x, k * y * 0.38f, 1.6f, 1.6f, K(0xF4F8FF), K(0xF4F8FF)); } }
}

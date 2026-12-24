#pragma once
// The art of theme 1: the skull spider, its enemies, weapons, crates and sky. Everything here is painted in shades TK(0)
// (darkest) to TK(7) and takes on the colors of the layer it is in. Only the spider has colors of its own, SPIDER_PAL.

// ---- the player ----
// a cracked old skull: sockets slanting down to the nose with a red point far inside, sunken cheek, long uneven teeth, blood in the corner of the mouth
static const int SKW = 16, SKH = 18, SKJAW = 14;   // the rows from SKJAW on are the lower jaw
static const char* const SKULL_ART[SKH] = {
    "...kkkkk.kkk....",
    ".kkBWWWWkWWWkk..",
    "kDBWWBkkdkWWWBk.",
    "kDBWWWkddkBWWWBk",
    "kdDBWWBkkWWkWDWk",
    "kdDkkBWWkWWWBkkk",
    "kdkkkkkBkWWkkkkk",
    "kdDkkbbkkBWkkbkk",
    ".kDkkbekkkWkbekk",
    ".kdBkkkkkBWkkkkk",
    "..kDBrkkBkkBkkBk",
    "...kdrBWBkkkBWDk",
    "...kkkWkWkWkWkWk",
    "...krkWkBkWkBkDk",
    "...krdkkdkkkdkk.",
    "....kDkBkWkBkWk.",
    "....kdDrBDBDDkk.",
    ".....kkkkkkkk...",
};
static u32 skullColor(char ch) {
    switch (ch) {
    case 'W': return PURE; case 'B': return SPIDER_PAL[1]; case 'D': return SPIDER_PAL[2]; case 'd': return SPIDER_PAL[7];
    case 'b': return SPIDER_PAL[8]; case 'r': return SPIDER_PAL[9]; case 'e': return SPIDER_PAL[11];
    }
    return SPIDER_PAL[3];
}
static const float LEG_X[4] = { 5, 10, 14, 18 };
// foot: where the eight feet are, relative to the body; the first four are on the left
static void drawSpider(float x, float y, int face, float ang, const float* foot, float dig, float aim, bool blink, bool flash) {
    const u32* S = SPIDER_PAL; const u32 K0 = S[3], BONE = flash ? S[11] : S[0], WORN = flash ? S[10] : S[1], DIM = flash ? S[9] : S[2]; float by = y - 2, ft[16]; memcpy(ft, foot, sizeof ft);
    if (dig >= 0) { int side = cosf(aim) >= 0 ? 4 : 0; for (int i = 0; i < 2; i++) { float a = aim + sinf(dig * TAU + i * PI) * 0.75f, d = 13 + cosf(dig * TAU + i * PI) * 3; int k = side + 3 - i; ft[k * 2] = cosf(a) * d; ft[k * 2 + 1] = sinf(a) * d; } }
    // two bones and a steel joint per leg; the knee is where two circles meet, on the upper side
    float kx[8], ky[8], hx[8], hy[8];
    for (int i = 0; i < 8; i++) {
        int side = i < 4 ? -1 : 1, k = i & 3; hx[i] = x + side * (2.f + k * 0.9f); hy[i] = by + 4.5f - k * 0.6f; float fx = x + ft[i * 2], fy = y + ft[i * 2 + 1], dx = fx - hx[i], dy = fy - hy[i], d = tmax(1.f, sqrtf(dx * dx + dy * dy)), l1 = 7.5f + k * 1.2f, l2 = 9.f + k * 1.5f;
        float r = tclamp(d, fabsf(l1 - l2) + 0.5f, l1 + l2 - 0.2f), a = (l1 * l1 - l2 * l2 + r * r) / (2 * r), h = sqrtf(tmax(0.f, l1 * l1 - a * a)), ux = dx / d, uy = dy / d, px = -uy, py = ux; if (py > 0 || (fabsf(py) < 0.2f && px * side < 0)) { px = -px; py = -py; }
        kx[i] = hx[i] + ux * a + px * h; ky[i] = hy[i] + uy * a + py * h; ft[i * 2] = fx; ft[i * 2 + 1] = fy;
    }
    for (int p = 0; p < 2; p++) for (int q = 0; q < 8; q++) {
        static const int ORDER[8] = { 1, 5, 3, 7, 0, 4, 2, 6 }; int i = ORDER[q]; u32 c = i & 1 ? DIM : BONE; float fx = ft[i * 2], fy = ft[i * 2 + 1];
        if (!p) { lineThick(hx[i], hy[i], kx[i], ky[i], 3.4f, K0); lineThick(kx[i], ky[i], fx, fy, 3.f, K0); circleFill(kx[i], ky[i], 2.f, K0); continue; }
        lineThick(hx[i], hy[i], kx[i], ky[i], 1.6f, c); lineThick(kx[i], ky[i], fx, fy, 1.2f, c);
        if (!(i & 1)) { pset(fl0(kx[i] * .4f + fx * .6f), fl0(ky[i] * .4f + fy * .6f), WORN); pset(fl0((hx[i] + kx[i]) * .5f), fl0((hy[i] + ky[i]) * .5f), DIM); }   // worn and chipped
        rectFill(fl0(kx[i]), fl0(ky[i]), 2, 2, S[8]); pset(fl0(kx[i]), fl0(ky[i]), S[10]); pset(fl0(fx), fl0(fy), S[9]); pset(fl0(fx * .85f + kx[i] * .15f), fl0(fy * .85f + ky[i] * .15f), S[8]);
    }
    // the chassis under the skull, then the skull
    circleFill(x, by + 4, 5.f, K0); circleFill(x, by + 4, 4.f, S[6]); circleFill(x, by + 4, 2.2f, S[8]);
    float ca = cosf(ang * 0.6f), sa = sinf(ang * 0.6f); int ix = fl0(x), iy = fl0(by), gape = dig >= 0 && sinf(dig * TAU) > 0 ? 2 : 0;   // the jaw snaps while it digs
    for (int j = -15; j <= 15; j++) for (int i = -15; i <= 15; i++) {
        float u = (float)(i * face), v = (float)j; int sx = fl0(u * ca + v * sa + 8.f), sy = fl0(-u * sa + v * ca + 11.5f); if (sy > SKJAW) sy = tmax(SKJAW, sy - gape); if (sx < 0 || sx >= SKW || sy < 0 || sy >= SKH) continue; char ch = SKULL_ART[sy][sx]; if (ch == '.') continue;
        if (ch == 'e' && blink) ch = 'b';
        pset(ix + i, iy + j, flash && ch != 'k' ? (ch == 'W' ? S[11] : S[9]) : skullColor(ch));
    }
}
static void spiderPose(float* f, float t) { for (int i = 0; i < 8; i++) { f[i * 2] = (i < 4 ? -1 : 1) * (LEG_X[i & 3] + sinf(t + i * 2.4f) * 1.5f); f[i * 2 + 1] = 7 - tmax(0.f, sinf(t + i * 2.4f + 1.6f)) * 3 * (t != 0); } }

// ---- gear scarab, eye moth, bone scorpion, iron centipede: not in the caves any more, the humans took their place ----
static void drawCritterB(int kind, float x, float y, int face, float ang, float t, bool idle, bool flash) {
    float ca = cosf(ang), sa = sinf(ang); auto F = [&](int c) { return flash ? TK(7) : TK(c); };
    auto P = [&](float a, float b, float& ox, float& oy) { a *= face; ox = x + a * ca - b * sa; oy = y + a * sa + b * ca; };
    auto L = [&](float a0, float b0, float a1, float b1, float th, int c) { float px, py, qx, qy; P(a0, b0, px, py); P(a1, b1, qx, qy); lineThick(px, py, qx, qy, th, F(c)); };
    auto O = [&](float a, float b, float r, int c) { float px, py; P(a, b, px, py); circleFill(px, py, r, F(c)); };
    switch (kind) {
    case E_BEETLE: {
        for (int i = 0; i < 3; i++) { float s = idle ? 0 : sinf(t + i * 2.1f) * 2; L(-5.f + i * 4, 2, -6.f + i * 4.5f + s, 5.5f, 3, 0); L(-5.f + i * 4, 2, -6.f + i * 4.5f + s, 5.5f, 1.5f, 5); }
        O(5.6f, 1.6f, 3.2f, 0); O(5.6f, 1.6f, 2.2f, 4); if (idle) L(5, 1.4f, 7.2f, 1.4f, 1, 0); else O(6.2f, 1.2f, 1.2f, 7);
        for (int i = 0; i < 9; i++) { float a = i * TAU / 9 + t * 0.35f; O(-1 + cosf(a) * 6, -0.5f + sinf(a) * 6, 1.9f, 0); }   // the shell is a cogwheel that turns as it walks
        for (int i = 0; i < 9; i++) { float a = i * TAU / 9 + t * 0.35f; O(-1 + cosf(a) * 5.8f, -0.5f + sinf(a) * 5.8f, 1.1f, 5); }
        O(-1, -0.5f, 5.4f, 5); O(-2, -1.6f, 3.4f, 6); O(-1, -0.5f, 2.2f, 0); O(-1, -0.5f, 1.2f, 7); break; }
    case E_BAT: {
        if (idle) { for (int s = -1; s <= 1; s += 2) { triFill(x, y - 6, x + s * 6.f, y - 2, x + s * 1.f, y + 7, F(0)); triFill(x, y - 5, x + s * 4.8f, y - 2, x + s * 0.6f, y + 5.5f, F(s < 0 ? 4 : 5)); pset(fl0(x + s * 2.5f), fl0(y - 2), F(7)); } break; }
        for (int s = -1; s <= 1; s += 2) {
            float f = sinf(t * 1.4f) * 6, wx = x + s * 11.f, wy = y - 5 - f * 0.7f, lx = x + s * 8.f, ly = y + 6 - f * 0.4f;
            triFill(x, y - 3, wx + s * 2, wy - 2, x + s * 9.f, y + 2, F(0)); triFill(x, y, x + s * 10.f, y, lx + s, ly + 2, F(0));
            triFill(x + s * 1.f, y - 2, wx, wy, x + s * 8.f, y + 0.5f, F(5)); triFill(x + s * 2.f, y + 1, x + s * 8.5f, y + 1, lx, ly, F(4)); circleFill(x + s * 7.f, y - 2.2f - f * 0.35f, 1.4f, F(7)); pset(fl0(x + s * 7.f), fl0(y - 2.2f - f * 0.35f), F(1));
        }
        circleFill(x, y, 4.6f, F(0)); circleFill(x, y, 3.7f, F(7)); circleFill(x + face * 1.2f, y + 0.4f, 2.f, F(3)); circleFill(x + face * 1.4f, y + 0.4f, 1.f, F(0)); pset(fl0(x) - 3, fl0(y) + 1, F(5)); pset(fl0(x) - 2, fl0(y) - 2, F(5)); break; }
    case E_SPIDER: {
        for (int i = 0; i < 4; i++) { float s = idle ? 0 : sinf(t + i * 1.7f) * 1.6f, a = -3.f + i * 2.2f; L(a, 1, a - 1 + s, 5.5f, 2.6f, 0); L(a, 1, a - 1 + s, 5.5f, 1.2f, i & 1 ? 5 : 6); }
        float tx[6], ty[6], px = -5, py = 0; for (int i = 0; i < 6; i++) { float a = PI + i * 0.55f; float qx = px + cosf(a) * 3.2f * (idle ? 0.8f : 1), qy = py + sinf(a) * 3.2f; tx[i] = qx; ty[i] = qy; px = qx; py = qy; }
        for (int i = 0; i < 6; i++) O(tx[i], ty[i], 2.7f - i * 0.12f, 0); for (int i = 0; i < 6; i++) O(tx[i], ty[i], 1.7f - i * 0.12f, i & 1 ? 5 : 6);   // the tail, bone by bone, arched over the back
        L(tx[5], ty[5], tx[5] + 3, ty[5] + 2.4f, 2.8f, 0); L(tx[5], ty[5], tx[5] + 2.6f, ty[5] + 2.f, 1.3f, 7);
        L(4, 1, 8, idle ? 3.f : -1.f, 3, 0); L(4, 1, 8, idle ? 3.f : -1.f, 1.4f, 5); float cy = idle ? 3.f : -1.5f; O(9, cy, 2.7f, 0); O(9, cy, 1.7f, 6); L(9.5f, cy, 12, cy - 1.8f, 1.2f, 6); L(9.5f, cy, 12, cy + 1.2f, 1.2f, 5);
        O(-3, 0.5f, 3.8f, 0); O(1, 0, 4.4f, 0); O(-3, 0.5f, 2.8f, 5); O(1, 0, 3.4f, 6); O(0.5f, -1.2f, 1.6f, 7); if (!idle) { O(3.4f, -0.6f, 0.9f, 0); O(3.2f, 1.2f, 0.7f, 0); } break; }
    case E_WEASEL: {
        const int N = 8; float sx[N], sy[N]; for (int i = 0; i < N; i++) { sx[i] = -13.f + i * 3.2f; sy[i] = idle ? 1.5f : sinf(t * 0.8f - i * 0.9f) * 1.4f; }
        for (int i = 0; i < N; i++) { float s = idle ? 0 : sinf(t * 1.3f + i * 1.3f) * 2; L(sx[i], sy[i] + 1, sx[i] + s, 6, 2.6f, 0); L(sx[i], sy[i] + 1, sx[i] + s, 6, 1.1f, i & 1 ? 4 : 6); }
        for (int i = 0; i < N; i++) O(sx[i], sy[i], i ? 4.2f : 3.2f, 0); for (int i = 0; i < N; i++) { float r = i ? 3.2f : 2.2f; O(sx[i], sy[i], r, i & 1 ? 4 : 5); O(sx[i] - 0.3f, sy[i] - 1.4f, r * 0.45f, 6); }
        float my = idle ? 0.6f : 1.4f + sinf(t * 2) * 0.8f; L(13, 2.5f, 17.5f, 2.f + my, 2.6f, 0); L(13, -1, 17.5f, 0.6f - my, 2.6f, 0); L(13, 2.5f, 17, 2.f + my, 1.2f, 7); L(13, -1, 17, 0.6f - my, 1.2f, 7);
        O(12, 0.4f, 4.8f, 0); O(12, 0.4f, 3.8f, 5); O(11.4f, -1, 2, 6); if (idle) L(11.5f, 0, 14.5f, 0, 1.2f, 0); else { O(13.6f, -0.4f, 1.5f, 0); O(13.8f, -0.4f, 0.8f, 7); } break; }
    }
}
// a lost soul in the ground: a small flame with a face
static void drawSoul(float x, float y, float t, float size) {
    glow(x, y, (10 + sinf(t * 2.2f)) * size, TK(6), 0.7f);
    for (int p = 0; p < 2; p++) for (int i = 6; i >= 0; i--) { float r = (4.2f - i * 0.6f) * size + (p ? 0 : 1); circleFill(x + sinf(t * 4 + i * 0.8f) * i * 0.35f * size, y - i * 1.7f * size, r, p ? (i > 4 ? TK(5) : i > 2 ? TK(6) : TK(7)) : TK(0)); }
    int ix = fl0(x), iy = fl0(y); rectFill(ix - 2, iy - 1, 1, 2, TK(0)); rectFill(ix + 1, iy - 1, 1, 2, TK(0)); pset(ix - 1, iy + 2, TK(0)); pset(ix, iy + 2, TK(0));
}
static void drawCoffin(float x, float y, bool open, float t) {
    int ix = fl0(x), iy = fl0(y); if (!open) glow(ix + .5f, iy - 1.f, 15 + sinf(t * 4) * 2, TK(7), 0.45f);
    for (int j = -5; j <= 5; j++) { int in = j == -5 || j == 5 ? 1 : 0; rectFill(ix - 9 + in + (j < -2 || j > 2), iy + j, 18 - 2 * in - (j < -2 || j > 2), 1, TK(0)); }
    for (int j = -4; j <= 4; j++) { int o = j < -2 || j > 2; rectFill(ix - 8 + o, iy + j, 16 - 2 * o, 1, open ? (j > 1 ? TK(3) : TK(0)) : j == -4 ? TK(6) : j > 2 ? TK(3) : (j & 1) ? TK(4) : TK(5)); }
    if (open) { rectFill(ix - 8, iy + 3, 15, 1, TK(5)); return; }
    rectFill(ix - 5, iy - 1, 9, 2, TK(7)); rectFill(ix - 3, iy - 3, 2, 6, TK(7));   // a cross on the lid
}

// ---- weapons ----
static const char* const WNAME_B[9] = { "Nail Gun", "Skull Rocket", "Bone Grenade", "Spine Drill", "Tooth Bomb", "Coffin Charge", "Grave Screw", "Web Line", "Bone Packer" };
static void drawItemB(int w, float x, float y, float a, float t) {
    float c = cosf(a), s = sinf(a);
    auto L = [&](float a0, float b0, float a1, float b1, float th, int col) { lineThick(x + a0 * c - b0 * s, y + a0 * s + b0 * c, x + a1 * c - b1 * s, y + a1 * s + b1 * c, th, TK(col)); };
    auto O = [&](float a0, float b0, float r, int col) { circleFill(x + a0 * c - b0 * s, y + a0 * s + b0 * c, r, TK(col)); };
    switch (w) {
    case W_PEPPER: L(-7, 0, 5, 0, 6, 0); L(-6, 0, 4, 0, 4, 5); L(-5, -1, 3, -1, 1, 7); L(4, 0, 9, 0, 2.6f, 0); L(4, 0, 9, 0, 1.2f, 7); L(-4, 1, -6, 6, 4, 0); L(-4, 1, -6, 5.5f, 2, 3); break;
    case W_TURNIP: L(-3, -2, -8, -4, 2.2f, 4); L(-3, 2, -8, 4, 2.2f, 4); L(-3, 0, -9, 0, 1.6f, 6); O(1, 0, 5.4f, 0); O(1, 0, 4.4f, 7); O(3.2f, -1.6f, 1.3f, 0); O(3.2f, 1.6f, 1.3f, 0); L(5, -1.5f, 5, 1.5f, 1, 0); break;
    case W_ACORN: L(-4, 0, 4, 0, 5, 0); O(-4, -2, 3, 0); O(-4, 2, 3, 0); O(4, -2, 3, 0); O(4, 2, 3, 0); L(-4, 0, 4, 0, 3, 6); O(-4, -2, 2, 7); O(-4, 2, 2, 6); O(4, -2, 2, 7); O(4, 2, 2, 6); L(0, -3, 0, 3, 2, 3); break;
    case W_DRILL: for (int i = 0; i < 4; i++) { O(-6.f + i * 2.8f, 0, 3.4f, 0); } for (int i = 0; i < 4; i++) { L(-6.f + i * 2.8f, -3, -6.f + i * 2.8f, 3, 1.6f, i & 1 ? 5 : 7); } L(-7, 0, 3, 0, 1.6f, 5); for (int i = 0; i < 6; i++) { float h = 3.4f - i * 0.5f; L(4.f + i, -h, 4.f + i, h, 1.3f, ((int)(i + t * 0.6f) % 3) == 0 ? 3 : 6); } break;
    case W_SEED: O(0, 0, 5.8f, 0); O(0, 0, 4.8f, 3); for (int i = 0; i < 6; i++) { float b = i * 1.047f, u = cosf(b), v = sinf(b); L(u * 2, v * 2, u * 5, v * 5, 2, 7); } O(0, 0, 1.6f, 5); break;
    case W_TNT: L(-7, 0, 6, 0, 8, 0); L(-6, 0, 5, 0, 6, 4); L(-5, -2, 4, -2, 1.2f, 6); L(-4, 0.5f, 3, 0.5f, 1.4f, 7); L(-1.5f, -1.5f, -1.5f, 2.5f, 1.4f, 7); L(6, 0, 9, -3, 1.3f, 7); break;
    case W_AUGER: L(-7, -4, -7, 4, 3, 0); L(-7, -3, -7, 3, 1.6f, 6); L(-6, 0, 8, 0, 3.4f, 0); L(-6, 0, 8, 0, 1.6f, 4); for (int i = 0; i < 4; i++) L(-3.f + i * 3, -3.2f, -1.f + i * 3, 3.2f, 1.4f, 7); break;
    case W_ROPE: for (int i = 0; i < 3; i++) { float b = i * PI / 3; L(-cosf(b) * 6, -sinf(b) * 6, cosf(b) * 6, sinf(b) * 6, 1, 5); } for (int r = 2; r <= 6; r += 2) for (int i = 0; i < 6; i++) { float b = i * PI / 3, d = b + PI / 3; L(cosf(b) * r, sinf(b) * r, cosf(d) * r, sinf(d) * r, 1, 7); } break;
    case W_PACK: for (int p = 0; p < 2; p++) { L(-6, 3, 6, 3, p ? 3.f : 5.f, p ? 5 : 0); L(-4, -1, 5, -1, p ? 3.f : 5.f, p ? 6 : 0); } O(-6, 2, 1.8f, 7); O(-6, 4, 1.6f, 7); O(6, 2, 1.8f, 6); O(6, 4, 1.6f, 5); O(5, -2, 1.8f, 7); O(5, 0, 1.6f, 6); O(-4, -2, 1.8f, 7); O(-4, 0, 1.6f, 6); break;
    }
}

// ---- sky: a night with a big moon over rows of graves ----
static void drawSkyB(int camx, int camy, float time) {
    static const u32 B[5] = { TK(0), TK(1), TK(2), TK(3), TK(4) }; int up = (int)(camy * 0.35f) + 1100;
    for (int y = 0; y < H; y++) { int yy = y + up; float t = tclamp((yy - 1070) / 88.f, 0.f, 3.999f); int k = (int)t, f = (int)((t - k - 0.25f) / 0.75f * 65); for (int x = 0; x < W; x++) FB[y * W + x] = B[k + (bayer8(x, yy) < f)]; }
    int sx = (int)(camx * 0.03f), sy = (int)(camy * 0.12f);
    for (int j = 0; j < 14; j++) for (int i = 0; i < 24; i++) { uint32_t h = hash2(i + 70, j + 9); int x = i * 30 + (h & 31) - sx, y = j * 16 + (h >> 8 & 15) - sy - 20; if ((h >> 16 & 3) == 0) continue; bool big = (h >> 20 & 7) == 0; int tw = (int)(time * 2 + (h >> 12 & 63)) % 9; pset(x, y, tw ? big ? TK(7) : TK(4) : TK(3)); if (big && tw) { pset(x - 1, y, TK(4)); pset(x + 1, y, TK(4)); pset(x, y - 1, TK(4)); pset(x, y + 1, TK(4)); } }
    float mx = 455.5f - sx, my = 92.5f - sy, R = 40; glow(mx, my, 92, TK(4), 0.75f);
    static const float CR_[7][3] = { { -14, -12, 9 }, { 12, -18, 6 }, { 16, 8, 10 }, { -10, 14, 7 }, { -26, 4, 5 }, { 2, 0, 4 }, { 4, 26, 5 } }; static const u32 MOON[5] = { TK(3), TK(4), TK(5), TK(6), TK(7) };
    for (int j = -(int)R; j <= R; j++) for (int i = -(int)R; i <= R; i++) {
        float d2 = (float)(i * i + j * j); if (d2 > R * R) continue; float nz = sqrtf(1 - d2 / (R * R)), v = 0.42f + 0.62f * (-i / R * 0.45f - j / R * 0.45f + nz * 0.7f);
        for (auto& c : CR_) { float dx = i - c[0], dy = j - c[1], q = sqrtf(dx * dx + dy * dy) / c[2]; if (q < 1) v -= 0.20f - 0.16f * (dx + dy) / c[2] * q; else if (q < 1.2f) v += 0.10f * (dx + dy < 0 ? -1.f : 1.f); }
        pset((int)mx + i, (int)my + j, ramp(MOON, 5, v, i + 64, j + 64));
    }
    for (int i = 0; i < CLOUDS; i++) {   // thin clouds, three shades darker than by day
        uint32_t h = hash2(i, 31); const Cloud& c = g_clouds[i]; float near_ = 0.4f + 0.6f * i / (CLOUDS - 1); int cx = fl0(fmodf(i * 397 % 1060 + h % 60 + time * 4 * near_ - camx * 0.12f * near_ + 10600, 1060.f)) - 250, cy = fl0((h >> 10) % 70 + 40 + (1 - near_) * 70 - camy * 0.2f - c.h * 0.2f);
        for (int y = tmax(0, -cy); y < c.h && cy + y < H; y++) for (int x = tmax(0, -cx); x < c.w && cx + x < W; x++) if (u32 p = c.px[y * c.w + x]) { int q = shadeOf(p) - 3; if (q > 0 || (x + y & 1)) FB[(cy + y) * W + cx + x] = TK(tmax(q, 1)); }
    }
    static const float PX[3] = { 0.12f, 0.24f, 0.42f }; static const int HP[3] = { P_SCAN, P_DIAG, P_CROSS };
    for (int l = 0; l < 3; l++) {
        int off = (int)(camx * PX[l]), base = 3 - l; auto top = [&](int wx) { float q = wx + l * 777.f; return (int)(196 + l * 44 - sinf(q * 0.011f) * 17 - sinf(q * 0.027f + l) * 9 - sinf(q * 0.0043f + 2) * 22) - (int)(camy * (0.3f + l * 0.15f)); };
        for (int x = 0; x < W; x++) { int wx = x + off, t0 = top(wx); for (int y = tmax(0, t0); y < H; y++) { int d = y - t0; FB[y * W + x] = d < 1 ? TK(base + 1) : pattern(HP[l], wx, d + 64, 0) == 1 ? TK(base - 1) : TK(base); } }
        int step = 26 + l * 16, hh = 5 + l * 4; for (int g = off / step - 1; g <= (off + W) / step + 1; g++) {   // graves along the ridge
            uint32_t h = hash2(g, l + 40); if ((h & 3) == 0) continue; int wx = g * step + (h >> 4) % step, x = wx - off, y = top(wx) + 2, w = 1 + l, k = hh + (h >> 12) % 4;
            if (h >> 8 & 1) { rectFill(x - w / 2, y - k - 2, w, k + 3, TK(base)); rectFill(x - w / 2 - 2 - l, y - k + 1, w + 4 + 2 * l, w, TK(base)); rectFill(x - w / 2, y - k - 2, 1, k, TK(base + 1)); }
            else { rectFill(x - 2 - l, y - k + 2, 5 + 2 * l, k, TK(base)); rectFill(x - 1 - l, y - k + 1, 3 + 2 * l, 1, TK(base + 1)); }
        }
    }
}

// ================================================================ custom artwork ================================================================
// goochie: "make a separate file for all the custom artwork as that's not gonna be in the final app".
// Every piece painted for the channel lives here, apart from the app and its self test. It is only compiled into the
// developer build ggpaint_art.exe (build.bat makes and runs it once when obj\makeart exists; it writes to art/ and
// test_results/). Nothing in here is in ggpaint.exe / ggpaint_prebuilt.exe.
// It uses the self test's helpers (check, frames, shotPng, wx/wy, drag ...), so main.cpp includes it after them.

// usbTypeF's cartoon: a bottle rocket hits Potato Man (an original spud), boom, his eyes burn through, he grows into a
// tree. Drawn frame by frame here and written as a GIF with a fixed 6x7x6 colour cube.
static void potatoGif() {
    const int W = 320, H = 240, NF = 104, GROUND = 205;
    std::vector<u32> img((size_t)W * H);
    auto lerpc = [](u32 a, u32 b, float t) { t = tclamp(t, 0.f, 1.f); return RGBA((int)(CR(a) + (CR(b) - (int)CR(a)) * t), (int)(CG(a) + (CG(b) - (int)CG(a)) * t), (int)(CB(a) + (CB(b) - (int)CB(a)) * t), 255); };
    auto put = [&](int x, int y, u32 c) { if (x >= 0 && y >= 0 && x < W && y < H) img[(size_t)y * W + x] = c; };
    auto ell = [&](float cx, float cy, float rx, float ry, u32 c) {
        if (rx <= 0 || ry <= 0) return;
        for (int y = (int)(cy - ry) - 1; y <= (int)(cy + ry) + 1; y++) for (int x = (int)(cx - rx) - 1; x <= (int)(cx + rx) + 1; x++) {
            float dx = (x + .5f - cx) / rx, dy = (y + .5f - cy) / ry; if (dx * dx + dy * dy <= 1) put(x, y, c);
        }
    };
    auto disc = [&](float cx, float cy, float r, u32 c) { ell(cx, cy, r, r, c); };
    auto line = [&](float x0, float y0, float x1, float y1, float w, u32 c) {
        int n = (int)(tmax(fabsf(x1 - x0), fabsf(y1 - y0)) * 2) + 1;
        for (int i = 0; i <= n; i++) { float t = (float)i / n; disc(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, w * 0.5f, c); }
    };
    auto rnd = [](u32 k) { k ^= k >> 16; k *= 0x7feb352d; k ^= k >> 15; k *= 0x846ca68b; k ^= k >> 16; return (k & 0xFFFFFF) / 16777216.f; };
    auto sky = [&](int x, int y, int f) -> u32 {
        if (y >= GROUND) {
            u32 g = ((x / 6 + y / 3) & 1) ? HEX(0x5BA83A) : HEX(0x53A034);
            float sx = (x - 180) / 70.f, sy = (y - GROUND - 6) / 10.f;   // scorch mark after the blast
            if (f >= 22 && sx * sx + sy * sy < 1) g = lerpc(g, HEX(0x2A2A1C), 0.75f);
            return g;
        }
        return lerpc(HEX(0x6EB8EE), HEX(0xD4EEFB), (float)y / GROUND);
    };
    const float PX = 200, PY = 150;   // Potato Man's middle
    std::vector<u8> gif;
    auto w16 = [&](int v) { gif.push_back((u8)(v & 255)); gif.push_back((u8)(v >> 8)); };
    const char* sig = "GIF89a"; gif.insert(gif.end(), sig, sig + 6);
    w16(W); w16(H); gif.push_back(0xF7); gif.push_back(0); gif.push_back(0);
    for (int i = 0; i < 256; i++) { int r = i / 42, g = (i / 6) % 7, b = i % 6; if (i >= 252) r = g = b = 0; gif.push_back((u8)(r * 51)); gif.push_back((u8)(g * 255 / 6)); gif.push_back((u8)(b * 51)); }
    const u8 ne[19] = { 0x21, 0xFF, 11, 'N', 'E', 'T', 'S', 'C', 'A', 'P', 'E', '2', '.', '0', 3, 1, 0, 0, 0 }; gif.insert(gif.end(), ne, ne + 19);
    std::vector<u32> sheet((size_t)W * 5 * H * 2, 0); const int keyF[10] = { 6, 18, 21, 25, 31, 38, 45, 58, 76, 103 };
    for (int f = 0; f < NF; f++) {
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) img[(size_t)y * W + x] = sky(x, y, f);
        // the tree (behind the spud): grows out of the top of his head from frame 48
        float g = tclamp((f - 48) / 40.f, 0.f, 1.f), sway = f >= 88 ? 2.5f * sinf((f - 88) * 0.5f) : 0;
        if (g > 0) {
            float top = PY - 40 - 75 * g;
            line(PX, PY - 30, PX + sway * 0.3f, top, 4 + 10 * g, HEX(0x5A3A1E));
            if (g > 0.3f) {
                float b = (g - 0.3f) / 0.7f;
                line(PX, PY - 65, PX - 40 * b + sway, PY - 65 * b - 45, 2 + 4 * b, HEX(0x5A3A1E));
                line(PX, PY - 75, PX + 44 * b + sway, PY - 72 * b - 50, 2 + 4 * b, HEX(0x5A3A1E));
            }
            if (g > 0.45f) {
                float c = (g - 0.45f) / 0.55f;
                const float L[7][3] = { { 0, -150, 38 }, { -42, -130, 30 }, { 44, -140, 30 }, { -22, -175, 28 }, { 24, -178, 28 }, { -60, -105, 20 }, { 62, -115, 20 } };
                for (int k = 0; k < 7; k++) disc(PX + L[k][0] * c + sway, PY + L[k][1] * (0.3f + 0.42f * c), L[k][2] * c + 1, HEX(0x2E7D2A));
                for (int k = 0; k < 7; k++) disc(PX + L[k][0] * c - 4 + sway, PY + L[k][1] * (0.3f + 0.42f * c) - 5, L[k][2] * c * 0.7f, HEX(0x45A33A));
                if (g >= 1) for (int k = 0; k < 6; k++) { float ax = PX + (rnd(k * 7 + 1) - 0.5f) * 110 + sway, ay = PY - 85 - rnd(k * 7 + 2) * 45; disc(ax, ay, 4, HEX(0xD8302A)); put((int)ax - 1, (int)ay - 2, HEX(0xFFFFFF)); }
            } else if (g < 0.3f) { disc(PX - 6, PY - 46 - 110 * g, 4, HEX(0x45A33A)); disc(PX + 6, PY - 48 - 110 * g, 4, HEX(0x45A33A)); }
            // roots digging into the ground
            for (int k = 0; k < 4; k++) line(PX - 18 + k * 12, PY + 40, PX - 40 + k * 26, PY + 40 + 22 * g, 2 + 2 * g, HEX(0x5A3A1E));
        }
        // Potato Man: legs, arms, lumpy body, spots, face
        float burnt = tclamp((f - 21) / 4.f, 0.f, 1.f), heal = tclamp((f - 70) / 30.f, 0.f, 0.6f);
        u32 skin = lerpc(lerpc(HEX(0xC99A5A), HEX(0x4A2E18), burnt), HEX(0xA07840), heal), dark = lerpc(HEX(0x6B4420), HEX(0x1E120A), burnt);
        bool hop = f < 20 && (f / 3) % 2;   // he hops about, not noticing the rocket
        float py = PY - (hop ? 3 : 0), wave = f < 20 ? sinf(f * 0.9f) * 8 : f < 48 ? -14 : 10;
        line(PX - 12, py + 36, PX - 16, GROUND + 2, 4, HEX(0x222222)); line(PX + 12, py + 36, PX + 16, GROUND + 2, 4, HEX(0x222222));
        ell(PX - 19, GROUND + 3, 7, 3, HEX(0x222222)); ell(PX + 19, GROUND + 3, 7, 3, HEX(0x222222));
        line(PX - 30, py, PX - 50, py - 10 + wave, 3, HEX(0x222222)); line(PX + 30, py, PX + 50, py - 10 - wave, 3, HEX(0x222222));
        disc(PX - 51, py - 11 + wave, 4, HEX(0xF2F2F2)); disc(PX + 51, py - 11 - wave, 4, HEX(0xF2F2F2));
        ell(PX, py, 36, 46, dark); ell(PX - 1, py - 1, 34, 44, skin);
        ell(PX + 8, py - 28, 7, 5, lerpc(skin, dark, 0.35f));
        const float SP[5][2] = { { -18, 10 }, { 14, 18 }, { -6, 30 }, { 22, -6 }, { -24, -14 } };
        for (auto& s : SP) disc(PX + s[0], py + s[1], 2, lerpc(skin, dark, 0.6f));
        float ex[2] = { PX - 11, PX + 11 }, ey = py - 12;
        for (int e = 0; e < 2; e++) {
            if (f < 30) {   // eyes: looking at the rocket, then wide
                float r = f < 14 ? 6 : 8; disc(ex[e], ey, r + 1, HEX(0x111111)); disc(ex[e], ey, r, HEX(0xFFFFFF));
                disc(ex[e] - (f < 20 ? 2.5f : 0), ey, f < 14 ? 3 : 2, HEX(0x111111));
            } else if (f < 40) {   // glowing, burning through
                float k = (f - 30) / 10.f;
                disc(ex[e], ey, 8, lerpc(HEX(0xFFE060), HEX(0xFF5010), k));
                disc(ex[e], ey, 7 * k, HEX(0x110800));
            } else {   // holes: the sky shows through, a little ember rim
                disc(ex[e], ey, 8, f < 60 ? HEX(0xFF6A10) : dark);
                for (int y = (int)ey - 7; y <= (int)ey + 7; y++) for (int x = (int)ex[e] - 7; x <= (int)ex[e] + 7; x++)
                    if ((x + .5f - ex[e]) * (x + .5f - ex[e]) + (y + .5f - ey) * (y + .5f - ey) <= 49) put(x, y, sky(x, y, f));
            }
        }
        // mouth: a grin, a scared O, a wobbly line, then a happy grin once he's a tree
        if (f < 20 || f >= 72) for (int k = -9; k <= 9; k++) put((int)PX + k, (int)(py + 10 + 0.06f * k * k * -1 + 5), HEX(0x2A1608));
        else if (f < 30) { disc(PX, py + 14, 5, HEX(0x2A1608)); disc(PX, py + 14, 3, HEX(0x8A2020)); }
        else for (int k = -7; k <= 7; k++) put((int)PX + k, (int)(py + 14 + ((k & 2) ? 1 : 0)), HEX(0x110800));
        // smoke curling out of the eye holes
        if (f >= 34 && f < 70) for (int e = 0; e < 2; e++) for (int k = 0; k < 4; k++) {
            float a = fmodf((f - 34) * 2.5f + k * 9, 36), sx = ex[e] + sinf(a * 0.3f + e + k) * 3 * (a / 12), sy = ey - a;
            disc(sx, sy, 2 + a * 0.12f, lerpc(HEX(0x606060), HEX(0xC8C8C8), a / 36));
        }
        // the bottle rocket: flies in from the left with a spark trail
        if (f < 21) {
            float t = f / 20.f, rx = -20 + (PX - 28 + 20) * t, ry = 110 + 20 * t + sinf(t * 9) * 6;
            for (int k = 1; k < 30; k++) { float tt = t - k * 0.012f; if (tt < 0) break; put((int)(-20 + (PX - 8) * tt) + (int)((rnd(f * 99 + k) - 0.5f) * 4), (int)(110 + 20 * tt + sinf(tt * 9) * 6 + (rnd(f * 77 + k) - 0.5f) * 4), k < 8 ? HEX(0xFFE060) : HEX(0xB0B0B0)); }
            line(rx - 26, ry - 1, rx - 10, ry, 1.5f, HEX(0x8A6A3A));   // the stick
            line(rx - 12, ry, rx + 2, ry, 6, HEX(0xD82828)); line(rx - 12, ry - 1, rx + 2, ry - 1, 1, HEX(0xFF8080));
            disc(rx + 4, ry, 3, HEX(0xF0F0F0)); disc(rx - 14, ry, 2, HEX(0xFFD040));
        }
        // the explosion: a flash, a fireball, 1 px debris, then smoke
        if (f >= 21 && f < 34) {
            float k = (f - 21) / 13.f, R = 10 + 70 * sqrtf(k), cx = PX - 10, cy = 138;
            if (f < 23) for (auto& c : img) c = lerpc(c, HEX(0xFFFFFF), f == 21 ? 0.9f : 0.5f);
            for (int i = 0; i < 40; i++) { float a = rnd(i * 3 + 1) * 6.2832f, d = R * (0.4f + 0.6f * rnd(i * 3 + 2)); disc(cx + cosf(a) * d * 0.8f, cy + sinf(a) * d * 0.6f, R * 0.28f * (1 - k * 0.5f), lerpc(HEX(0xFF3A10), HEX(0x505050), k * 1.3f)); }
            disc(cx, cy, R * 0.6f * (1 - k), HEX(0xFF9A20)); disc(cx, cy, R * 0.35f * (1 - k), HEX(0xFFF2A0));
            for (int i = 0; i < 80; i++) { float a = rnd(i * 5 + 7) * 6.2832f, sp = 40 + rnd(i * 5 + 8) * 160, tt = (f - 21) / 12.f; put((int)(cx + cosf(a) * sp * tt), (int)(cy + sinf(a) * sp * tt + 90 * tt * tt), rnd(i) < 0.5f ? HEX(0xFFE060) : HEX(0x303030)); }
        }
        if (f >= 30 && f < 56) for (int i = 0; i < 10; i++) {
            float a = (f - 30) / 26.f; disc(PX - 10 + (rnd(i * 11) - 0.5f) * 90, 130 - a * 70 - rnd(i * 13) * 30, 8 + 10 * rnd(i * 17) + 6 * a, lerpc(HEX(0x5A5A5A), sky(0, 60, f), a));
        }
        // write the frame: delay 8/100 s (the last one holds 2 s)
        std::vector<u8> px((size_t)W * H);
        for (size_t i = 0; i < px.size(); i++) { u32 c = img[i]; int o = 0;   /* flat cartoon colours: no dither, so it compresses small */
            int r = tclamp((CR(c) + 25 + o / 2) / 51, 0, 5), gg = tclamp((CG(c) * 6 + 127 + o * 3) / 255, 0, 6), b = tclamp((CB(c) + 25 + o / 2) / 51, 0, 5); px[i] = (u8)(r * 42 + gg * 6 + b); }
        int delay = f == NF - 1 ? 200 : 8;
        const u8 gce[8] = { 0x21, 0xF9, 4, 0x04, (u8)(delay & 255), (u8)(delay >> 8), 0, 0 }; gif.insert(gif.end(), gce, gce + 8);
        gif.push_back(0x2C); w16(0); w16(0); w16(W); w16(H); gif.push_back(0);
        GifLzw(gif).encode(px);
        for (int k = 0; k < 10; k++) if (keyF[k] == f) for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) sheet[(size_t)((k / 5) * H + y) * W * 5 + (k % 5) * W + x] = img[(size_t)y * W + x];
    }
    gif.push_back(0x3B);
    writeFileSafe("test_results/potato_man.gif", gif);
    std::vector<u8> png; pngEncode(sheet.data(), W * 5, H * 2, png); writeFileSafe("test_results/potato_man_frames.png", png);
    int GW = 0, GH = 0; std::vector<std::vector<u32>> fr; std::vector<int> dl;
    check(gifDecodeTest(gif, GW, GH, fr, dl) && (int)fr.size() == NF, "Potato Man GIF reads back");
}

// goochie: "repaint this with ggpaint and make it super psychedelic, paint over it to be accurate"
// The photo is opened in ggpaint, a layer is added on top and every pixel is repainted with ggpaint's own paint
// (colour + shader, packed exactly like the brush packs it), following the photo: its edges become black ink
// outlines, its shading is posterized into bands, and each band gets neon colours (the photo's hue swung round the
// colour wheel) and a shader that keeps the band's brightness while it moves, so the figures stay readable while
// everything ripples, shimmers and spins. The curtain behind them and the floor get wilder shaders of their own.
// Saved as art/ (a .ggp with both layers, a still PNG and a looping GIF).
// recipe 0: the group shot. recipe 1: goochie's "go nuts with the shaders on this too" (The Starry Night): every
// part of the painting gets its own shaders, picked from what the part is (see below).
static void paintoverOne(const char* SRC, const char* outName, int recipe, int maxW) {
    { std::vector<u8> f; if (!readFile(SRC, f)) return; }
    std::vector<std::string> keepRecent = g_recent;
    openPath(SRC); frames(1);
    if (g_doc.w > maxW) { appCanvasSize(maxW, (int)lroundf((float)g_doc.h * maxW / g_doc.w), true); frames(1); }   /* scaled down in ggpaint first */
    const int W = g_doc.w, H = g_doc.h; const size_t N = (size_t)W * H;
    std::vector<u32> photo = g_doc.layers[0]->col;
    // brightness (lightly blurred), hue, saturation
    std::vector<float> lum(N), hue(N), sat(N), bl(N);
    for (size_t i = 0; i < N; i++) {
        float r = CR(photo[i]) / 255.f, g = CG(photo[i]) / 255.f, b = CB(photo[i]) / 255.f;
        float mx = tmax(r, tmax(g, b)), mn = tmin(r, tmin(g, b)), d = mx - mn, h = 0;
        if (d > 1e-4f) { if (mx == r) h = fmodf((g - b) / d + 6.f, 6.f); else if (mx == g) h = (b - r) / d + 2.f; else h = (r - g) / d + 4.f; }
        hue[i] = h / 6.f; sat[i] = mx > 0 ? d / mx : 0; lum[i] = 0.3f * r + 0.59f * g + 0.11f * b;
    }
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        float s = 0; int n = 0;
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) { int xx = x + dx, yy = y + dy; if (xx < 0 || yy < 0 || xx >= W || yy >= H) continue; s += lum[(size_t)yy * W + xx]; n++; }
        bl[(size_t)y * W + x] = s / n;
    }
    // smoother brightness (5 x 5) for the shading bands, so they come out as shapes, not speckle
    std::vector<float> bl2(N);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        float s = 0; int n = 0;
        for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) { int xx = x + dx, yy = y + dy; if (xx < 0 || yy < 0 || xx >= W || yy >= H) continue; s += lum[(size_t)yy * W + xx]; n++; }
        bl2[(size_t)y * W + x] = s / n;
    }
    // the ink: strong edges in the photo (Sobel)
    std::vector<float> G(N, 0.f);
    for (int y = 1; y < H - 1; y++) for (int x = 1; x < W - 1; x++) {
        auto at = [&](int dx, int dy) { return bl[(size_t)(y + dy) * W + x + dx]; };
        float gx = at(1, -1) + 2 * at(1, 0) + at(1, 1) - at(-1, -1) - 2 * at(-1, 0) - at(-1, 1);
        float gy = at(-1, 1) + 2 * at(0, 1) + at(1, 1) - at(-1, -1) - 2 * at(0, -1) - at(1, -1);
        G[(size_t)y * W + x] = sqrtf(gx * gx + gy * gy);
    }
    // the curtain (flooded in from the top edge) and the floor (from the bottom edge), stopping at edges
    std::vector<u8> zone(N, 0);   // 0 figures, 1 curtain, 2 floor
    auto flood = [&](u8 z, std::vector<int> seeds, auto ok) {
        std::vector<int> st = seeds;
        while (!st.empty()) {
            int i = st.back(); st.pop_back(); if (zone[i] || !ok(i)) continue; zone[i] = z; int x = i % W, y = i / W;
            if (x > 0) st.push_back(i - 1); if (x < W - 1) st.push_back(i + 1); if (y > 0) st.push_back(i - W); if (y < H - 1) st.push_back(i + W);
        }
    };
    if (recipe == 0) {
    { std::vector<int> s; for (int x = 0; x < W; x++) s.push_back(x); for (int y = 0; y < H * 6 / 10; y++) { s.push_back(y * W); s.push_back(y * W + W - 1); }
      flood(1, s, [&](int i) { int y = i / W; return y < H * 7 / 10 && G[i] < 0.28f && lum[i] < 0.42f && sat[i] < 0.6f; }); }
    { std::vector<int> s; for (int x = 0; x < W; x++) s.push_back((H - 1) * W + x); for (int y = H * 7 / 10; y < H; y++) { s.push_back(y * W); s.push_back(y * W + W - 1); }
      flood(2, s, [&](int i) { int y = i / W; return y > H * 6 / 10 && G[i] < 0.42f && bl[i] > 0.3f && sat[i] < 0.62f; }); }   /* the light tiles only; the dark rings stay ink-and-bands */
    }
    // the new layer, painted as one action (so it's one undo step, like any tool)
    layerButton(0); frames(1);
    actBegin("Psychedelic Paint-over"); Layer& L = *g_act.L;
    auto hsv = [](float h, float s, float v) {
        h = fmodf(h, 1.f); if (h < 0) h += 1; float c = v * s, hp = h * 6, xx = c * (1 - fabsf(fmodf(hp, 2.f) - 1)), m = v - c, r = 0, g = 0, b = 0;
        if (hp < 1) { r = c; g = xx; } else if (hp < 2) { r = xx; g = c; } else if (hp < 3) { g = c; b = xx; } else if (hp < 4) { g = xx; b = c; } else if (hp < 5) { r = xx; b = c; } else { r = c; b = xx; }
        return RGBA((int)lroundf((r + m) * 255), (int)lroundf((g + m) * 255), (int)lroundf((b + m) * 255), 255);
    };
    static const int FIG_FX[6] = { 15 /* Galaxy in the deepest shadows */, 10 /* Hue Spin */, 30 /* Ripples */, 93 /* Interference */, 24 /* Shimmer */, 19 /* Neon */ };
    int counts[4] = {};
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        size_t i = (size_t)y * W + x; float l = bl[i];
        Paint p; p.seed = (u8)((x * 7 + y * 13) & 255); u8 s = (u8)((int)(l * 600) & 255);
        if (recipe == 1) {   // The Starry Night, every part its own shaders
            float u = (float)x / W, v = (float)y / H, hh = hue[i], sa = sat[i], lm = lum[i], l2 = bl2[i];
            bool border = u < 0.028f || u > 0.972f || v < 0.034f || v > 0.966f;
            if (border) {   // the frame: a starfield on the black, gold on the bare canvas edge
                if (lm < 0.2f) { p.color = hsv(0.72f, 0.7f, 0.1f); p.fxId = 35; } else { p.color = hsv(0.12f, 0.8f, 0.9f); p.fxId = 44; }
                counts[3]++;
            } else if (hh > 0.05f && hh < 0.14f && sa > 0.45f && lm > 0.35f) {   // the moon (and the warm star hearts): churning lava
                p.color = hsv(0.06f, 1.f, 0.95f); p.fxId = 14; counts[1]++;
            } else if (lm > 0.8f) {   // the brightest dabs: sparkling
                p.color = hsv(hh + 0.5f, 0.35f, 1.f); p.fxId = 5; counts[1]++;
            } else if (hh > 0.12f && hh < 0.4f && lm > 0.42f && sa > 0.2f) {   // the yellow-green halos round the stars: spinning through every colour
                p.color = hsv(hh, 1.f, 0.6f + 0.4f * lm); p.fxId = 10; counts[1]++;
            } else if (u < 0.48f && v > 0.07f && lm < 0.32f && ((hh > 0.08f && hh < 0.5f) || sa < 0.35f)) {   // the cypress: on fire
                p.color = hsv(0.03f + lm * 0.15f, 1.f, 0.45f + lm); p.fxId = 6; counts[0]++;
            } else if (v > 0.76f && u > 0.45f && ((hh < 0.2f && sa > 0.4f && lm > 0.3f) || (lm > 0.42f && sa < 0.45f))) {   // the village's lit windows blink, its pale walls and roofs are stained glass
                if (hh < 0.2f && sa > 0.4f) { p.color = hsv(0.13f, 1.f, 1.f); p.fxId = 89; }
                else { p.color = hsv(hh + 0.35f + 0.3f * u, 1.f, 0.55f + 0.45f * lm); p.fxId = 79; }
                counts[2]++;
            } else {   // the sky, hills and village: the swirls in bands, each band swung round the wheel, a slow rainbow drift across, each moving its own way
                int band = tclamp((int)(l2 * 7.f), 0, 4);
                static const int SKY_FX[5] = { 87 /* Wormhole */, 3 /* Waves */, 30 /* Ripples */, 10 /* Hue Spin */, 24 /* Shimmer */ };
                float sh = band * 0.14f + 0.22f * sinf(u * 5.f + v * 3.f);
                p.color = hsv(hh + sh, tclamp(sa * 1.4f, 0.55f, 1.f), tclamp(0.2f + lm * 1.15f, 0.f, 1.f)); p.fxId = SKY_FX[band];
                if (v > 0.55f && lm < 0.26f && hh > 0.55f && hh < 0.75f) { p.color = hsv(0.85f + 0.2f * u, 1.f, 0.3f + lm); p.fxId = 84; }   /* the dark blue hills and houses wobble like jelly */
                counts[0]++;
            }
            u32 c, f; paintAt(p, x, y, s, c, f); L.col[i] = c; L.fx[i] = f;
            continue;
        }
        if (G[i] > 0.55f && zone[i] != 1) { p.color = HEX(0x0A0014); p.fxId = 0; counts[3]++; }   // ink
        else if (zone[i] == 1) {   // the curtain: its folds in purple to cyan, rolling in waves; the deep gaps are hypnotic spirals
            float t = tclamp((l - 0.03f) / 0.32f, 0.f, 1.f);
            if (t < 0.12f) { p.color = hsv(0.78f, 1.f, 0.3f); p.fxId = 87; }   /* Wormhole in the deep folds */
            else { p.color = hsv(0.80f - 0.35f * t + 0.08f * sinf(x * 0.05f), 1.f, 0.35f + 0.65f * t); p.fxId = 3; }
            counts[1]++;
        } else if (zone[i] == 2) {   // the floor's light tiles: a rainbow whirlpool
            p.color = hsv(0.1f, 0.6f, 1.f); p.fxId = 105;
            counts[2]++;
        } else {   // the figures: posterized bands, hue swung round, a moving shader per band that keeps its brightness
            int band = tclamp((int)(powf(bl2[i], 0.8f) * 6.f), 0, 5);
            /* a rainbow across the line-up (each figure its own palette), the photo's hue and the band on top */
            float hh = (float)x / W * 1.1f + hue[i] * 1.5f + band * 0.17f + (sat[i] < 0.15f ? 0.25f : 0.f);
            float v = 0.25f + 0.75f * (band + 0.5f) / 6.f;
            p.color = band == 0 ? hsv(hh, 1.f, 0.22f) : hsv(hh, band == 5 ? 0.55f : 1.f, v);
            p.fxId = FIG_FX[band];
            counts[0]++;
        }
        u32 c, f; paintAt(p, x, y, s, c, f); L.col[i] = c; L.fx[i] = f;
    }
    g_act.dirty = mkRect(0, 0, W, H); layerTouch(L, g_act.dirty); actEnd();
    g_doc.modified = true; zoomFit(); frames(2);
    LOG("paint-over: %dx%d, %d figure px, %d curtain px, %d floor px, %d ink px", W, H, counts[0], counts[1], counts[2], counts[3]);
    std::string err; int keepFps = g_gifFps; g_gifFps = 12;
    std::string base = std::string("art/") + outName;
    bool ok = saveImageFile(base + ".ggp", g_doc, 0.f, err) && saveImageFile(base + ".png", g_doc, 0.37f, err);
    // the GIF smaller so it's small enough to post: the picture scaled down in ggpaint itself
    int gw = recipe == 0 ? W / 2 : W * 2 / 3;
    appCanvasSize(gw, (int)lroundf((float)H * gw / W), true); frames(1);
    ok = ok && saveImageFile(base + ".gif", g_doc, 0.f, err);
    g_gifFps = keepFps;
    for (int k = 0; k < 3; k++) { frames(1); }
    shotPng(recipe == 0 ? "55_paintover_app.png" : "56_starry_app.png");
    std::vector<u8> gifB, pngB; readFile(base + ".gif", gifB); readFile(base + ".png", pngB);
    LOG("paint-over %s: saved %d (%s), png %d KB, gif %d KB", outName, (int)ok, err.c_str(), (int)(pngB.size() / 1024), (int)(gifB.size() / 1024));
    check(ok && counts[0] > 1000 && counts[1] > 1000 && counts[2] > 1000 && gifB.size() < 8u * 1024 * 1024,
          recipe == 0 ? "paint-over: the group shot repainted, psychedelic, saved as .ggp, PNG and GIF" : "paint-over: The Starry Night gone nuts with shaders, saved as .ggp, PNG and GIF");
    g_recent = keepRecent; saveConfig();
}

// usbTypeF: "come up with an original piece". "The Watchers' Orchard": a night orchard on a hill whose trees have
// eyes. Painted only with ggpaint's own tools, driven through the real mouse handlers like a person would use them
// (gradient, brush, spray can, ellipse, polygon, tree, grass, googly eyes, lightning, god rays, barbed wire, bouncy
// balls, termites), on three layers.
static void originalPiece() {
    std::vector<std::string> keepRecent = g_recent;
    g_parts.clear(); docNew(800, 450, HEX(0x000000)); afterDocChange(); zoomFit(); frames(2);
    g_pattern = 0; g_fxScale = 1; g_smooth = true;
    auto click = [](float x, float y, int b = 0) { appMouseMove(wx(x), wy(y)); appMouseButton(b, true, wx(x), wy(y), false); appMouseButton(b, false, wx(x), wy(y), false); frames(1); };
    auto poly = [&](std::vector<float> P) {   // the polygon tool: click every corner, then the first one again
        for (size_t i = 0; i + 1 < P.size(); i += 2) click(P[i], P[i + 1]);
        click(P[0], P[1]);
    };
    // ---- layer 1: the sky ----
    setTool(T_GRADIENT); g_gradRadial = false; g_fx = 0; g_fg = HEX(0x120838); g_bg = HEX(0xC0307A);
    drag({ 400, 0, 400, 300 });
    setTool(T_BRUSH); g_brushSize = 44; g_fx = 18; g_fg = HEX(0x30FFB0);   // an aurora ribbon
    drag({ 2, 95, 150, 62, 300, 112, 450, 70, 600, 125, 798, 82 });   /* (a stroke has to start on the canvas) */
    g_brushSize = 20; g_fx = 18; g_fg = HEX(0xB060FF); drag({ 2, 140, 200, 118, 420, 150, 640, 120, 798, 150 });
    setTool(T_BRUSH); g_fx = 5; g_fg = HEX(0xFFFFFF);   // sparkling stars: little dabs of the brush
    for (int k = 0; k < 46; k++) { g_brushSize = 2 + (k * 7 % 4); click(fmodf(k * 173.3f, 800.f), fmodf(k * 61.7f, 200.f) + 4); }
    setTool(T_ELLIPSE); g_fillStyle = 2; g_fx = 81; g_fg = HEX(0xF0E0FF);   // the opal moon
    drag({ 592, 30, 690, 128 });
    // ---- layer 2: the land ----
    layerButton(0); frames(1);
    setTool(T_POLYGON); g_fillStyle = 2; g_fx = 84; g_fg = HEX(0x5A2A8A);   // far mountains, wobbling jelly
    poly({ 0, 300, 90, 228, 170, 268, 262, 196, 362, 258, 452, 214, 560, 264, 660, 188, 800, 248, 800, 330, 0, 330 });
    setTool(T_ELLIPSE); g_fx = 9; g_fg = HEX(0x2050C0);   // the lake
    drag({ 380, 296, 820, 392 });
    setTool(T_POLYGON); g_fx = 83; g_fg = HEX(0x1E7A3C);   // the orchard hill, slimy green
    poly({ 0, 300, 120, 282, 262, 302, 362, 334, 426, 382, 504, 450, 0, 450 });
    g_fx = 27; g_fg = HEX(0x305020);   // the far shore
    poly({ 512, 450, 566, 392, 800, 386, 800, 450 });
    setTool(T_TERMITES); g_termiteCount = 3; g_termiteSize = 6; g_fg = 0; g_bg = 0; g_fx = 0;   // termites have been at the hill: caves you can see the sky through (transparent: they eat)
    click(150, 400); { int n = 0; while (termMine() && n < 60 * 30) { termitesFrame(1.0 / 60); n++; } }
    // ---- layer 3: everything that lives here ----
    layerButton(0); frames(1);
    setTool(T_TREE); g_treeSize = 230; g_treeShape = 1; g_fx = 42; g_fg = HEX(0x6A3A1A);   // three trees
    const float TX[3] = { 104, 226, 330 }, TY[3] = { 296, 308, 336 };
    for (int k = 0; k < 3; k++) { g_treeShape = k == 1 ? 3 : 1; click(TX[k], TY[k]); treeFinishNow(); frames(1); }
    setTool(T_GRASS); g_grassSize = 24; g_grassDensity = 2; g_fx = 0; g_fg = HEX(0x50FF70);   // swaying grass along the hilltop
    drag({ 0, 302, 120, 284, 262, 304, 362, 336, 426, 384, 470, 420 });
    setTool(T_EYES); g_eyeSize = 14; g_eyeMode = 0;   // the trees are watching
    for (int k = 0; k < 3; k++) { click(TX[k] - 8, TY[k] - 46); g_eyeMode = 1; click(TX[k] + 8, TY[k] - 46); g_eyeMode = 0; }
    setTool(T_LIGHTNING); g_boltSize = 5; g_boltBranch = 3; g_fg = HEX(0xF0F8FF);   // a storm over the far mountains
    click(205, 212);
    setTool(T_RAYS); g_raySize = 90; g_rayStrength = 45; g_rayAngle = -20; g_fg = HEX(0xFFF0C0);   // moonlight falling on the lake
    click(640, 330); g_rayAngle = -12; g_raySize = 60; click(720, 360);
    setTool(T_WIRE); g_wireSize = 3; g_wireBeat = 34;   // a barbed wire fence along the shore
    drag({ 530, 430, 620, 418, 700, 424, 800, 412 });
    setTool(T_BALL); g_ballSize = 22; g_ballHeight = 70; g_ballSquish = 2; g_fx = 1;   // something bouncing in the grass
    click(50, 420); g_fx = 105; g_ballSize = 16; click(250, 430);
    setTool(T_BRUSH); g_fx = 89; g_fg = HEX(0xE0FF60);   // fireflies round the trees, blinking
    for (int k = 0; k < 30; k++) { g_brushSize = 3 + (k & 1); int t = k % 3; click(TX[t] - 60 + fmodf(k * 41.f, 120.f), TY[t] - 40 - fmodf(k * 67.f, 150.f)); }
    setTool(T_PENCIL); g_fx = 0;
    zoomFit(); frames(3);
    shotPng("57_original_app.png");
    std::string err; int keepFps = g_gifFps; g_gifFps = 12;
    bool ok = saveImageFile("art/watchers_orchard.ggp", g_doc, 0.f, err) && saveImageFile("art/watchers_orchard.png", g_doc, 0.37f, err);
    appCanvasSize(600, 338, true); frames(1);
    ok = ok && saveImageFile("art/watchers_orchard.gif", g_doc, 0.f, err);
    g_gifFps = keepFps;
    std::vector<u8> gifB; readFile("art/watchers_orchard.gif", gifB);
    LOG("original piece: %d layers, saved %d (%s), gif %d KB", (int)g_doc.layers.size(), (int)ok, err.c_str(), (int)(gifB.size() / 1024));
    check(ok && g_doc.layers.size() == 3 && gifB.size() < 8u * 1024 * 1024, "original piece: The Watchers' Orchard, painted with the tools, saved as .ggp, PNG and GIF");
    g_recent = keepRecent; saveConfig();
}

// goochie: "make another one but highly sophisticated expressionism, something like max beckmann". An original
// triptych in that manner, "The Night Crossing": heavy black contours over flat, saturated, angular planes, cramped
// space, masks and allegory. Left: a masked man bound to a post, a candle at his feet. Centre: a crowned king holding
// a fish in a red boat, a woman at the mast, a black sun. Right: a masked musician with a horn on a curtained stage,
// a ladder. The few things that move are restrained: the candle flames, the black sun's ring, strokes in the sea.
static void beckmannPiece() {
    std::vector<std::string> keepRecent = g_recent;
    g_parts.clear(); docNew(900, 480, HEX(0x141010)); afterDocChange(); zoomFit(); frames(2);
    g_pattern = 0; g_fxScale = 1; g_smooth = true; g_fx = 0;
    auto click = [](float x, float y) { appMouseMove(wx(x), wy(y)); appMouseButton(0, true, wx(x), wy(y), false); appMouseButton(0, false, wx(x), wy(y), false); frames(1); };
    auto fillPoly = [&](u32 c, std::vector<float> P, int fx = 0) {
        setTool(T_POLYGON); g_fillStyle = 2; g_fg = c; g_fx = fx;
        for (size_t i = 0; i + 1 < P.size(); i += 2) click(P[i], P[i + 1]);
        click(P[0], P[1]); g_fx = 0;
    };
    auto ink = [&](int w, std::vector<float> P, bool closed = false, u32 c = HEX(0x0C0A0A), int fx = 0) {   // contour lines with the Line tool
        setTool(T_LINE); g_lineWidth = w; g_fg = c; g_fx = fx;
        for (size_t i = 2; i + 1 < P.size(); i += 2) drag({ P[i - 2], P[i - 1], P[i], P[i + 1] });
        if (closed) drag({ P[P.size() - 2], P[P.size() - 1], P[0], P[1] });
        g_fx = 0;
    };
    auto shape = [&](u32 c, int w, std::vector<float> P) { fillPoly(c, P); ink(w, P, true); };
    auto rect = [&](u32 c, float x0, float y0, float x1, float y1, int w = 0) {
        setTool(T_RECT); g_fillStyle = 2; g_fg = c; drag({ x0, y0, x1, y1 });
        if (w) { g_fillStyle = 0; g_lineWidth = w; g_fg = HEX(0x0C0A0A); drag({ x0, y0, x1, y1 }); }
    };
    auto oval = [&](u32 c, float x0, float y0, float x1, float y1, int w = 0, int fxOutline = 0, u32 outline = HEX(0x0C0A0A)) {
        setTool(T_ELLIPSE); g_fillStyle = 2; g_fg = c; drag({ x0, y0, x1, y1 });
        if (w) { g_fillStyle = 0; g_lineWidth = w; g_fg = outline; g_fx = fxOutline; drag({ x0, y0, x1, y1 }); g_fx = 0; }
    };
    auto hatch = [&](int size, u32 c, std::vector<float> P) { setTool(T_BRUSH); g_brushSize = size; g_fg = c; g_fx = 0; drag(P); };
    auto flame = [&](float x, float y) { setTool(T_FIRE); g_fireMode = 1; g_flameSize = 22; click(x, y); };
    const u32 K = HEX(0x0C0A0A);
    auto scumble = [&](float x0, float y0, float x1, float y1, std::vector<u32> cols, int n, int size, float slant) {   // broken colour: short loaded brush strokes laid over a flat ground
        setTool(T_BRUSH); g_fx = 0;
        x0 += size; y0 += size; x1 -= size; y1 -= size;   /* keep the brush off the black frame */
        for (int k = 0; k < n; k++) {
            float x = x0 + fmodf(k * 97.31f, x1 - x0), y = y0 + fmodf(k * 53.77f + k * k * 0.37f, y1 - y0), len = 14.f + fmodf(k * 13.f, 22.f);
            g_brushSize = size - (k % 3); g_fg = cols[k % cols.size()];
            drag({ x, y, tclamp(x + len, x0, x1), tclamp(y + len * slant, y0, y1) });
        }
    };
    // ================= left panel: the bound man =================
    rect(HEX(0xC8902C), 14, 14, 282, 466);
    scumble(16, 16, 280, 300, { HEX(0xD8A040), HEX(0xB07A22), HEX(0xE0B050), HEX(0xA86818) }, 70, 6, 0.6f);
    fillPoly(HEX(0x9A6420), { 14, 14, 120, 14, 14, 210 });   // a raking shadow across the wall
    rect(HEX(0x18203C), 34, 36, 122, 150, 5);   // the night window
    oval(HEX(0xF2D040), 90, 46, 114, 70); oval(HEX(0x18203C), 97, 43, 118, 64);   // a crescent moon
    ink(4, { 78, 36, 78, 150 }); ink(4, { 34, 92, 122, 92 });
    shape(HEX(0x6E2A1C), 5, { 14, 330, 282, 290, 282, 466, 14, 466 });   // the floor, tipping towards us
    ink(2, { 60, 466, 118, 322 }); ink(2, { 140, 466, 168, 314 }); ink(2, { 230, 466, 236, 300 });
    rect(HEX(0x4A2A14), 202, 20, 216, 444, 3);   // the post
    shape(HEX(0x2C4486), 4, { 156, 300, 214, 300, 212, 444, 190, 444, 184, 344, 176, 444, 152, 444 });   // trousers
    shape(HEX(0x5C7A58), 5, { 148, 190, 226, 190, 216, 306, 154, 306 });   // the torso
    hatch(3, K, { 160, 205, 166, 296 }); hatch(3, K, { 170, 210, 175, 298 });   // shadow hatching down his side
    rect(HEX(0xE28A58), 178, 176, 196, 192, 3);   // neck
    oval(HEX(0xE28A58), 160, 116, 214, 190, 4);   // head
    shape(K, 2, { 158, 136, 216, 134, 216, 156, 158, 158 });   // the black mask band
    oval(HEX(0xF0E8D0), 170, 140, 182, 151); oval(HEX(0xF0E8D0), 192, 139, 204, 150);   // eye holes
    ink(3, { 176, 172, 198, 170 }, false, HEX(0xB01818));   // a tight red mouth
    ink(6, { 140, 222, 232, 214 }, false, HEX(0xF0C030)); ink(6, { 142, 272, 230, 264 }, false, HEX(0xF0C030));   // the ropes
    rect(HEX(0xF0EAD8), 58, 384, 72, 432, 2); oval(HEX(0x3A3A3A), 46, 426, 84, 440, 3);   // a candle on the floor
    flame(65, 384);
    // ================= centre panel: the crossing =================
    rect(HEX(0x2340A8), 302, 14, 598, 250);   // cobalt sky
    scumble(304, 16, 596, 246, { HEX(0x1A3290), HEX(0x3456C0), HEX(0x2A2A88), HEX(0x4060B8) }, 80, 7, -0.25f);
    oval(HEX(0x101010), 476, 38, 546, 108, 7, 7, HEX(0xF07A20));   // the black sun, its ring pulsing
    hatch(3, K, { 330, 60, 342, 52, 352, 62 }); hatch(3, K, { 360, 84, 370, 77, 378, 86 });   // two black birds
    rect(HEX(0x1C6A58), 302, 250, 598, 466);   // the sea
    scumble(304, 254, 596, 464, { HEX(0x145446), HEX(0x2A806A), HEX(0x0E3E36) }, 70, 7, 0.1f);
    for (int k = 0; k < 6; k++) { setTool(T_BRUSH); g_brushSize = 5; g_fg = HEX(0x48B898); g_fx = 3; float y = 268 + k * 32.f + (k > 2 ? 60 : 0); drag({ 312, y, 380, y - 6, 450, y + 2, 520, y - 5, 588, y }); g_fx = 0; }
    ink(5, { 302, 250, 598, 250 });
    ink(7, { 452, 140, 452, 346 }, false, HEX(0x3A2410));   // the mast
    shape(HEX(0xE8D8B0), 4, { 458, 150, 548, 246, 458, 300 });   // a slack sail
    shape(HEX(0x8A2418), 5, { 318, 348, 584, 338, 556, 408, 344, 414 });   // the red boat
    ink(5, { 332, 362, 572, 352 }, false, HEX(0xF2C21E));
    shape(HEX(0x5E2E86), 5, { 380, 250, 432, 250, 446, 346, 366, 346 });   // the king's robe
    hatch(3, K, { 392, 262, 384, 340 }); hatch(3, K, { 404, 262, 400, 340 });
    oval(HEX(0xD8A048), 386, 198, 426, 252, 4);   // his head
    shape(HEX(0xF2C21E), 3, { 384, 206, 390, 180, 398, 196, 406, 174, 414, 196, 422, 180, 428, 206 });   // the crown
    ink(3, { 396, 222, 404, 220 }); ink(3, { 412, 220, 419, 222 }); shape(K, 2, { 396, 238, 416, 238, 412, 254, 400, 254 });   // eyes, a black beard
    ink(9, { 432, 272, 446, 300, 428, 304 }, false, HEX(0x5E2E86)); ink(2, { 432, 272, 446, 300, 428, 304 });   // his arm round to the fish
    shape(HEX(0x8FB0C8), 3, { 362, 302, 420, 288, 444, 300, 420, 314 }); shape(HEX(0x8FB0C8), 3, { 362, 302, 344, 288, 346, 316 });   // the fish he holds
    oval(K, 426, 296, 432, 302);
    shape(HEX(0xE2602A), 5, { 478, 250, 522, 250, 538, 346, 462, 346 });   // the woman's orange dress
    hatch(3, K, { 524, 262, 532, 340 });
    oval(HEX(0xF0C8A0), 482, 204, 518, 252, 4);
    shape(K, 2, { 480, 214, 500, 196, 522, 214, 518, 228, 484, 228 });   // her black hair
    ink(7, { 486, 268, 458, 214 }, false, HEX(0xF0C8A0)); ink(2, { 486, 268, 458, 214 });   // her arm up to the mast
    // ================= right panel: the stage =================
    rect(HEX(0x4C3A5E), 618, 14, 886, 466);
    scumble(620, 16, 884, 360, { HEX(0x5C4672), HEX(0x3A2C4C), HEX(0x6A4A6A), HEX(0x2E3A5A) }, 80, 7, 1.4f);
    shape(HEX(0x9A6A2A), 5, { 618, 380, 886, 350, 886, 466, 618, 466 });   // the boards
    ink(2, { 680, 466, 700, 372 }); ink(2, { 760, 466, 770, 364 }); ink(2, { 840, 466, 842, 356 });
    ink(5, { 822, 50, 784, 384 }); ink(5, { 864, 50, 834, 376 });   // the ladder
    for (int k = 0; k < 8; k++) { float t = k / 8.f + 0.06f; ink(4, { 822 - 38 * t, 50 + 334 * t, 864 - 30 * t, 50 + 326 * t }); }
    shape(HEX(0xB0202C), 5, { 618, 14, 702, 14, 682, 200, 708, 466, 618, 466 });   // the red curtain
    ink(3, { 640, 18, 634, 462 }, false, HEX(0x6A0E16)); ink(3, { 664, 18, 670, 462 }, false, HEX(0x6A0E16));
    shape(HEX(0xB0202C), 5, { 618, 14, 886, 14, 886, 44, 752, 70, 618, 40 });
    shape(HEX(0x1E2C5A), 4, { 724, 368, 756, 368, 752, 442, 730, 442 }); shape(HEX(0x1E2C5A), 4, { 762, 368, 794, 368, 800, 442, 776, 442 });   // legs
    shape(HEX(0x2E6A3A), 5, { 720, 222, 790, 222, 800, 370, 712, 370 });   // the green jacket
    hatch(3, K, { 726, 236, 720, 360 }); hatch(3, K, { 738, 236, 734, 360 });
    oval(HEX(0xE09060), 732, 150, 778, 222, 4);   // head
    shape(HEX(0xF4F0E4), 3, { 734, 172, 756, 160, 756, 220, 738, 206 });   // the white half-mask
    oval(K, 744, 178, 750, 184); oval(K, 760, 178, 766, 184); ink(3, { 750, 204, 764, 202 }, false, HEX(0xB01818));
    rect(K, 736, 118, 774, 154); ink(6, { 726, 154, 786, 154 });   // top hat
    ink(11, { 784, 240, 800, 214, 790, 204 }, false, HEX(0x2E6A3A)); ink(2, { 784, 240, 800, 214 });   // his arm raising the horn
    oval(HEX(0xE09060), 784, 196, 802, 214, 3);   // the hand
    shape(HEX(0xF2B820), 3, { 766, 200, 830, 176, 846, 208, 768, 206 }); oval(HEX(0xF2B820), 832, 166, 858, 218, 4);   // the horn
    rect(HEX(0xF0EAD8), 846, 400, 858, 440, 2); flame(852, 400);   // another candle
    setTool(T_PENCIL); g_fx = 0;
    frames(3); shotPng("58_beckmann_app.png");
    std::string err; int keepFps = g_gifFps; g_gifFps = 12;
    bool ok = saveImageFile("art/night_crossing.ggp", g_doc, 0.f, err) && saveImageFile("art/night_crossing.png", g_doc, 0.37f, err);
    appCanvasSize(600, 320, true); frames(1);
    ok = ok && saveImageFile("art/night_crossing.gif", g_doc, 0.f, err);
    g_gifFps = keepFps;
    std::vector<u8> gifB; readFile("art/night_crossing.gif", gifB);
    LOG("beckmann piece: saved %d (%s), gif %d KB, %d undo steps", (int)ok, err.c_str(), (int)(gifB.size() / 1024), (int)g_undo.size());
    check(ok && gifB.size() < 8u * 1024 * 1024, "beckmann piece: The Night Crossing, an expressionist triptych painted with the tools");
    g_recent = keepRecent; saveConfig();
}

// goochie's dither styles: a sample sheet of every dither pattern on a few palettes (art/dither_styles.png) from the
// middle of The Night Crossing, and The Watchers' Orchard as an animated GIF in halftone dots on the Neon night palette
static void ditherArt() {
    std::string err; Doc src;
    if (!loadImageFile("art/night_crossing.png", src, err)) { check(false, "dither art: could not load night_crossing.png"); return; }
    g_doc = src; g_doc.path = ""; afterDocChange(); frames(1);
    DitherSet keep = g_dith;
    std::vector<u32> flat; flatten(g_doc, flat, 0.37f);
    int W = g_doc.w, H = g_doc.h, cw = 300, ch = 160;   // sheet cells: the middle of the triptych
    struct Cell { int mode, pal, pix; };
    std::vector<Cell> cells;
    auto palIdx = [](const char* n) { for (int i = 0; i < (int)ditherPals().size(); i++) if (!strcmp(ditherPals()[i].name, n)) return i; return 0; };
    const char* PALS[6] = { "Black and white", "Handheld green", "Adaptive 8", "CGA cyan + magenta", "Risograph", "Sepia 8" };
    for (int m = 1; m < DITHER_N; m++) cells.push_back({ m, palIdx(PALS[m % 6]), m % 4 == 0 ? 2 : 1 });
    int cols_ = 4, rows_ = ((int)cells.size() + cols_ - 1) / cols_;
    std::vector<u32> sheet((size_t)cw * cols_ * (ch + 14) * rows_, RGBA(32, 28, 28));
    bool allDiff = true; std::vector<u32> prevCell;
    for (size_t i = 0; i < cells.size(); i++) {
        DitherSet s; s.mode = cells[i].mode; s.pal = cells[i].pal; s.pix = cells[i].pix; s.c1 = g_fg; s.c2 = g_bg;
        std::vector<u32> crop((size_t)cw * ch);
        for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) crop[(size_t)y * cw + x] = flat[(size_t)(y + H / 2 - 70) * W + x + W / 2 - cw / 2];
        ditherFlat(crop, cw, ch, s);
        if (crop == prevCell) allDiff = false; prevCell = crop;
        int ox = (int)(i % cols_) * cw, oy = (int)(i / cols_) * (ch + 14);
        for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) sheet[(size_t)(oy + 14 + y) * cw * cols_ + ox + x] = crop[(size_t)y * cw + x];
        // the label, drawn with the UI font straight into the sheet
        std::string lab = fmt("%s / %s%s", DITHER_NAMES[s.mode], ditherPals()[s.pal].name, s.pix > 1 ? fmt(" / %dpx", s.pix).c_str() : "");
        int tx = ox + 4;
        for (char c : lab) {
            const Glyph& G = g_glyphs[(u8)c];
            for (int gy = 0; gy < FONT_H; gy++) for (int gx = 0; gx < G.w; gx++) if ((size_t)gy * G.w + gx < G.px.size() && G.px[(size_t)gy * G.w + gx]) {
                int sx = tx + gx, sy = oy - FONT_CAPTOP + 3 + gy; if (sx >= 0 && sx < cw * cols_ && sy >= oy && sy < oy + 14) sheet[(size_t)sy * cw * cols_ + sx] = RGBA(240, 232, 216);
            }
            tx += G.adv;
        }
    }
    std::vector<u8> png; pngEncode(sheet.data(), cw * cols_, (ch + 14) * rows_, png);
    bool okS = writeFileSafe("art/dither_styles.png", png);
    check(okS && allDiff, fmt("dither art: %d styles side by side in art/dither_styles.png, all different", (int)cells.size()).c_str());
    g_dith = DitherSet(); g_dith.mode = 12; g_dith.pal = palIdx("Neon night"); g_dith.pix = 2;
    Doc wo; if (loadImageFile("art/watchers_orchard.ggp", wo, err)) {
        g_doc = wo; g_doc.path = ""; afterDocChange(); appCanvasSize(400, 225, true); frames(1);
        int keepFps = g_gifFps; g_gifFps = 12; bool okG = saveImageFile("art/watchers_orchard_halftone.gif", g_doc, 0.f, err); g_gifFps = keepFps;
        std::vector<u8> gb; readFile("art/watchers_orchard_halftone.gif", gb);
        check(okG && gb.size() > 1000 && gb.size() < 8u * 1024 * 1024, fmt("dither art: an animated GIF in halftone dots on the Neon night palette (%d KB)", (int)(gb.size() / 1024)).c_str());
    }
    g_dith = keep;
}

// every piece, in order (the dither art reads the two paintings, so it goes last)
static void artworkAll() {
    potatoGif();
    paintoverOne("uploads/tier4_groupshot.png", "tier4_psychedelic", 0, 720);
    paintoverOne("uploads/330px-VanGogh-starry_night_ballance1.png", "starry_night_nuts", 1, 720);
    originalPiece();
    beckmannPiece();
    ditherArt();
}

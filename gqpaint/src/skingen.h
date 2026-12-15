#pragma once
// Self-test helper: cuts the bitmaps out of goochie's concept (uploads/image.png) into src/skin.inc,
// so the UI uses the concept's pixels exactly. Also writes test_results/concept_runs.txt (colour runs per row).
static std::string g_skinOut;
static void skArr(const char* name, const std::vector<u32>& v) {
    g_skinOut += fmt("static const u32 %s[%d] = {", name, (int)v.size());
    for (size_t i = 0; i < v.size(); i++) { if (i % 16 == 0) g_skinOut += "\n    "; g_skinOut += fmt("0x%08X,", v[i]); }
    g_skinOut += "\n};\n";
}
static void skinGen() {
    std::vector<u8> f; std::vector<u32> px; int W, H; std::string err;
    // uploads/image.png gets replaced by later uploads, so the skin is only regenerated from uploads/concept.png
    // (the original 1280 x 720 concept); without it the committed src/skin.inc is used as is
    if (!readFile("uploads/concept.png", f) || !pngDecode(f, px, W, H, err) || W != 1280 || H != 720) { LOG("skingen: no concept"); return; }
    auto P = [&](int x, int y) { return px[(size_t)y * W + x] | 0xFF000000u; };
    auto rgb = [&](int x, int y) { return P(x, y) & 0xFFFFFF; };
    auto cut = [&](int x0, int y0, int w, int h, std::vector<u32> keys) {
        std::vector<u32> v((size_t)w * h);
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            u32 c = P(x0 + x, y0 + y); bool k = false; for (u32 kk : keys) if ((c & 0xFFFFFF) == (kk & 0xFFFFFF)) k = true;
            v[(size_t)y * w + x] = k ? 0 : c;
        }
        return v;
    };
    g_skinOut = "#pragma once\n// generated from uploads/image.png by skingen.h (gqpaint --selftest). Do not edit.\n#define SKIN_OK 1\n#define SKIN_TITLEIMG 1\n";
    // title bar colours along the top row
    std::vector<u32> t; for (int x = 4; x <= 1275; x++) t.push_back(P(x, 4)); skArr("SK_TITLE", t);
    // the whole 18-row bar, dither and all; the icon / caption text (x < 200) and the caption buttons are replaced by the plain bar colour
    std::vector<u32> ti; for (int y = 4; y < 22; y++) for (int x = 4; x <= 1275; x++) ti.push_back(x < 200 ? P(x, 4) : x >= 1220 ? P(1275, 4) : P(x, y)); skArr("SK_TITLEIMG", ti);
    u32 tl = HEX(0), tr = HEX(0); tl = P(4, 4); tr = P(1275, 4);
    skArr("SK_APPICON", cut(4, 4, 18, 18, { tl }));
    for (int i = 0; i < 3; i++) {
        int bx = i == 0 ? 1224 : i == 1 ? 1240 : 1258;
        std::vector<u32> g(12 * 10); for (int y = 0; y < 10; y++) for (int x = 0; x < 12; x++) g[y * 12 + x] = rgb(bx + 2 + x, 8 + y) == 0 ? 1 : 0;
        skArr(i == 0 ? "SK_CAP_MIN" : i == 1 ? "SK_CAP_RESTORE" : "SK_CAP_CLOSE", g);
    }
    // the 36 tool cells (inside the bevel)
    g_skinOut += "static const u32* SK_TOOL[36];\n";
    std::string tl36 = "static void skInitTools() {\n";
    for (int i = 0; i < 36; i++) {
        int c = i % 4, r = i / 4; auto v = cut(9 + 25 * c, 51 + 25 * r, 22, 22, { HEX(0xBBBBBB) });
        bool any = false; for (u32 q : v) if (q) any = true;
        if (any) { skArr(fmt("SK_TOOL_%d", i).c_str(), v); tl36 += fmt("    SK_TOOL[%d] = SK_TOOL_%d;\n", i, i); }
    }
    g_skinOut += tl36 + "}\n";
    // option images (top = normal, bottom = highlighted in the concept), both boxes
    for (int b = 0; b < 2; b++) for (int k = 0; k < 2; k++)
        skArr(fmt("SK_OPT_%d_%d", b, k).c_str(), cut((b ? 62 : 9), k ? 316 : 284, 45, 29, { HEX(0xBBBBBB), HEX(0x3F3F3F) }));
    skArr("SK_FGBG", cut(4, 582, 31, 32, {}));
    skArr("SK_FGBG2", cut(4, 614, 31, 32, {}));
    skArr("SK_STICON1", cut(405, 696, 18, 19, { HEX(0xBBBBBB) }));
    skArr("SK_STICON2", cut(522, 696, 18, 19, { HEX(0xBBBBBB) }));
    std::vector<u32> pal; for (int r = 0; r < 2; r++) for (int k = 0; k < 64; k++) pal.push_back(P(35 + 16 * k + 6, 589 + 16 * r)); skArr("SK_PAL", pal);
    // patterns: 8x8 bits from each pattern cell (4E4E4E = ink)
    g_skinOut += "static const u8 SK_PAT[14][8] = {\n";
    for (int k = 0; k < 14; k++) {
        int x0 = 35 + 32 * k + 2, y0 = 616; bool tiles = true;
        for (int y = 0; y < 28; y++) for (int x = 0; x < 28; x++) if (((rgb(x0 + x, y0 + y) != 0xFFFFFF) != (rgb(x0 + (x & 7), y0 + (y & 7)) != 0xFFFFFF))) tiles = false;
        g_skinOut += "    {";
        for (int y = 0; y < 8; y++) { int b = 0; for (int x = 0; x < 8; x++) if (rgb(x0 + x, y0 + y) != 0xFFFFFF) b |= 0x80 >> x; g_skinOut += fmt("0x%02X,", b); }
        g_skinOut += fmt(" },   // %d%s\n", k, tiles ? "" : " (does not tile at 8)");
    }
    g_skinOut += "};\n";
    { std::vector<u32> pi; for (int k = 0; k < 14; k++) { auto v = cut(35 + 32 * k + 2, 616, 28, 28, {}); pi.insert(pi.end(), v.begin(), v.end()); } skArr("SK_PATIMG", pi); }
    std::vector<u8> o(g_skinOut.begin(), g_skinOut.end()); writeFileSafe("src/skin.inc", o);
    // colour runs per row for some regions, to read exact geometry
    std::string runs;
    auto runRows = [&](const char* name, int x0, int y0, int w, int h) {
        runs += fmt("== %s\n", name);
        for (int y = y0; y < y0 + h; y++) {
            runs += fmt("%d:", y); int x = x0;
            while (x < x0 + w) { u32 c = rgb(x, y); int e = x; while (e + 1 < x0 + w && rgb(e + 1, y) == c) e++; runs += e > x ? fmt(" %d-%d=%06X", x, e, c) : fmt(" %d=%06X", x, c); x = e + 1; }
            runs += "\n";
        }
    };
    {   // title colour transitions
        runs += "title y4 transitions:"; u32 last = 0xFFFFFFFF; for (int x = 0; x < 1280; x++) { u32 c = rgb(x, 4); if (c != last) { runs += fmt(" %d=%06X", x, c); last = c; } } runs += "\n";
        runs += "title y12 transitions:"; last = 0xFFFFFFFF; for (int x = 0; x < 1280; x++) { u32 c = rgb(x, 12); if (c != last) { runs += fmt(" %d=%06X", x, c); last = c; } } runs += "\n";
    }
    {   // menu text starts (dark or grey pixels in rows 25..38), grouped by gaps of 5+
        runs += "menu ink runs:"; int start = -1, lastInk = -100;
        for (int x = 4; x < 640; x++) {
            bool ink = false; for (int y = 25; y <= 38; y++) { u32 c = rgb(x, y); if (c == 0 || c == 0x808080) ink = true; }
            if (ink) { if (x - lastInk > 5) { if (start >= 0) runs += fmt(" %d-%d", start, lastInk); start = x; } lastInk = x; }
        }
        runs += fmt(" %d-%d\n", start, lastInk);
    }
    runRows("pattern cells 3-4", 131, 614, 64, 12);
    runRows("fgbg", 4, 582, 31, 64);
    runRows("status 1-3 icons", 404, 695, 140, 21);
    runRows("options box", 8, 282, 101, 66);
    std::vector<u8> ro(runs.begin(), runs.end()); writeFileSafe("test_results/concept_runs.txt", ro);
    LOG("skingen: wrote src/skin.inc (%d bytes)", (int)o.size());
}

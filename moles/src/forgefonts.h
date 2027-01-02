#pragma once
// The forged title logo again, as concepts in ten fonts ("fonts" in obj\autotest; pictures only, nothing of this is in the game).
// A letter is no longer built from slabs: it is written in a real font, and its shape is forged as one piece of iron with ground edges
// and a hammered face. The letters overlap, lean and differ in size, so the word is one mass, and what grows out of it continues its
// stems: legs, thorns, scythes, drips of blood below, blades and horns above, no two alike. No rust. Two bands of sheen lie across it,
// the light that runs around the weapon slot in use.
//   The fonts are read from this PC: Windows' own, files of this repository, and any font file listed in obj\fonts.txt (one path per
//   line; the gothic ones are open-licensed fonts from Google Fonts). A font that is not there is left out and the next one is taken.
struct FGlyph { int w = 0, h = 0, ox = 0, oy = 0, adv = 0; std::vector<u8> m; int at(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h && m[y * w + x]; } };   // ox, oy: its box from the pen on the baseline
struct FPut { int g; float x, y, a, s; int row; };
static std::wstring ffLoad(const char* path) {   // a font file, for this program only. Its family name comes back, or nothing
    std::wstring name; FILE* fp = fopen(path, "rb"); if (!fp) return name; fseek(fp, 0, SEEK_END); const long n = ftell(fp); fseek(fp, 0, SEEK_SET); if (n < 100 || n > (32 << 20)) { fclose(fp); return name; }
    auto* v = new std::vector<u8>((size_t)n); const size_t got = fread(v->data(), 1, (size_t)n, fp); fclose(fp); if (got != (size_t)n) { delete v; return name; }
    const u8* d = v->data(); const size_t N = v->size(); auto be16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto be32 = [&](size_t o) { return o + 4 <= N ? (u32)d[o] << 24 | (u32)d[o + 1] << 16 | (u32)d[o + 2] << 8 | d[o + 3] : 0u; };
    const u32 nt = be16(4); int best = 0; for (u32 i = 0; i < nt; i++) { const size_t r = 12 + 16 * (size_t)i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue; const size_t t = be32(r + 8); const u32 cnt = be16(t + 2), so = be16(t + 4);
        for (u32 k = 0; k < cnt; k++) { const size_t e = t + 6 + 12 * (size_t)k; const u32 plat = be16(e), nid = be16(e + 6), ln = be16(e + 8), of = be16(e + 10); const size_t s = t + so + of; if (nid != 1 || s + ln > N || ln > 200) continue;
            if ((plat == 3 || plat == 0) && best < 2) { name.clear(); for (u32 q = 0; q + 1 < ln; q += 2) name += (wchar_t)be16(s + q); best = 2; } else if (plat == 1 && best < 1) { name.clear(); for (u32 q = 0; q < ln; q++) name += (wchar_t)d[s + q]; best = 1; } } }
    DWORD nf = 0; if (!AddFontMemResourceEx((void*)d, (DWORD)N, 0, &nf)) { delete v; return std::wstring(); } return name;   // the memory stays: it is a test
}
// every letter of a word as a bitmap, px high. False if Windows has no such font and would have taken another
static bool ffGlyphs(const wchar_t* face, int weight, int px, const char* word, std::vector<FGlyph>& out) {
    out.clear(); const int D = px * 3 + 64; HFONT f = CreateFontW(-px, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
    HDC dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = D; bi.bmiHeader.biHeight = -D; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0;
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); if (!f || !bm || !bits) { if (bm) DeleteObject(bm); if (f) DeleteObject(f); DeleteDC(dc); return false; }
    HGDIOBJ ob = SelectObject(dc, bm), of_ = SelectObject(dc, f); SetTextColor(dc, RGB(255, 255, 255)); SetBkColor(dc, 0); SetBkMode(dc, OPAQUE); SetTextAlign(dc, TA_BASELINE | TA_LEFT);
    wchar_t got[64] = {}; GetTextFaceW(dc, 64, got); const bool ok = !_wcsicmp(got, face); const int PX = D / 3, PY = D * 2 / 3;
    if (ok) for (const char* c = word; *c; c++) {
        memset(bits, 0, (size_t)D * D * 4); wchar_t wc = (wchar_t)*c; TextOutW(dc, PX, PY, &wc, 1); GdiFlush(); SIZE sz = {}; GetTextExtentPoint32W(dc, &wc, 1, &sz); const u32* b = (const u32*)bits; int x0 = D, y0 = D, x1 = -1, y1 = -1;
        for (int y = 0; y < D; y++) for (int x = 0; x < D; x++) if (b[y * D + x] & 0xFFFFFF) { x0 = tmin(x0, x); x1 = tmax(x1, x); y0 = tmin(y0, y); y1 = tmax(y1, y); }
        FGlyph g; g.adv = sz.cx; if (x1 >= x0) { g.w = x1 - x0 + 1; g.h = y1 - y0 + 1; g.ox = x0 - PX; g.oy = y0 - PY; g.m.resize((size_t)g.w * g.h); for (int y = 0; y < g.h; y++) for (int x = 0; x < g.w; x++) g.m[y * g.w + x] = (b[(y0 + y) * D + x0 + x] & 0xFFFFFF) != 0; } out.push_back(g); }
    SelectObject(dc, of_); SelectObject(dc, ob); DeleteObject(bm); DeleteObject(f); DeleteDC(dc); return ok;
}
// Where every letter goes. kind: 0 a line that wavers, 1 an arch, 2 two rows pushed into each other, 3 rising, with a huge first letter, 4 the ends larger than the middle
// k: pixels of the picture for one of a letter. The word never stands straight: every letter leans, sits higher or lower and is a little larger or smaller
// the row, counted from the baseline, where the font itself is cut through: the emptiest one in the middle of the capitals
static float g_ffRow = 1e9f;   // set once the font's own cut has been closed (ffCloseCut): the row stays the one it was
static float ffCutRow(const std::vector<FGlyph>& G) {
    if (g_ffRow < 1e8f) return g_ffRow; int top = 0; for (auto& g : G) top = tmin(top, g.oy); if (top >= -4) return top * .5f; std::vector<int> n(-top + 1, 0); for (auto& g : G) for (int y = 0; y < g.h; y++) { const int r = -(g.oy + y); if (r < 0 || r > -top) continue; for (int x = 0; x < g.w; x++) n[r] += g.m[y * g.w + x]; }
    int best = -top / 2, low = 1 << 30; for (int r = (int)(-top * .25f); r <= (int)(-top * .75f); r++) { const int c = n[tmax(0, r - 1)] + n[r] * 2 + n[tmin(-top, r + 1)]; if (c < low) { low = c; best = r; } } return (float)-best;
}
// The font's own cut is closed, so that the one cut through the whole word is the only line. Otherwise a letter that leans or is larger shows two
static void ffCloseCut(std::vector<FGlyph>& G) {
    g_ffRow = 1e9f; const float rc = ffCutRow(G); int top = 0; for (auto& g : G) top = tmin(top, g.oy); const int span = tmax(2, (int)(-top * .12f));
    for (auto& g : G) { const int yr = (int)rc - g.oy; for (int x = 0; x < g.w; x++) { int a = -1, b = -1; for (int y = tmin(g.h - 1, yr); y >= tmax(0, yr - span); y--) if (g.m[y * g.w + x]) { a = y; break; } for (int y = tmax(0, yr); y <= tmin(g.h - 1, yr + span); y++) if (g.m[y * g.w + x]) { b = y; break; } if (a >= 0 && b >= 0) for (int y = a; y <= b; y++) g.m[y * g.w + x] = 1; } }
    g_ffRow = rc;
}
static void ffLayout(const std::vector<FGlyph>& G, float k, int kind, u32 seed, float track, std::vector<FPut>& out) {
    out.clear(); const int n = (int)G.size(); auto R = [&](int i, int q) { return (hash2(i * 53 + (int)seed, q * 29 + 3) & 1023) / 1023.f; }; int top = 0, bot = 0; for (auto& g : G) { top = tmin(top, g.oy); bot = tmax(bot, g.oy + g.h); } const float Hh = (bot - top) * k;
    auto line = [&](int a, int b, float cx, float y0, int row, float width) {
        std::vector<float> s(n, 1.f); float total = 0; for (int i = a; i < b; i++) { const float u = b - a > 1 ? (i - a) / (b - a - 1.f) * 2 - 1 : 0; s[i] = (kind >= 5 ? (i == a || i == b - 1 ? 1.26f : i == a + 1 || i == b - 2 ? 1.08f : 1.f) : kind == 3 ? (i == 0 ? 1.55f : 1) : kind == 4 ? 1 + .42f * u * u : 1) * (.93f + .16f * R(i, 1)); total += G[i].adv * k * s[i] * track; }
        const float fit = tmin(1.f, width / tmax(1.f, total)); float x = cx - total * fit * .5f;
        for (int i = a; i < b; i++) { const float u = b - a > 1 ? (i - a) / (b - a - 1.f) * 2 - 1 : 0, sc = s[i] * fit; float y = y0 + (R(i, 2) - .5f) * 6, an = (R(i, 3) - .5f) * .13f;
            if (kind == 0) y += sinf(i * 1.1f + seed) * 3.5f; else if (kind == 1) { y += 7 - 16 * (1 - u * u); an += u * .17f; } else if (kind == 3) { y += 7 - u * 8 + (i == 0 ? 6 : 0); an -= .05f; } else if (kind == 4) y += (s[i] - 1) * Hh * .42f;
            else if (kind >= 5) { y = y0 + (R(i, 2) - .5f) * 2 + ffCutRow(G) * k * (1 - sc) - 8; if (kind == 5) an += u * .10f; else if (kind == 6) { y += 7 - 15 * (1 - u * u); an += u * .15f; } else if (kind == 8) { y -= u * 9; an -= .05f; } }   // balanced: both ends large, and every letter has its middle on the line of the cut
            out.push_back({ i, x, y, an, sc, row }); x += G[i].adv * k * sc * track; } };
    if (kind == 2) { const int cut = n > 6 ? 5 : n / 2; line(0, cut, 215, 66, 0, 360); line(cut, n, 315, 66 + Hh * .92f, 1, 440); } else line(0, n, 280, 110, 0, 462);
}
// The centipede designs (goochie: "6 looks most like a centipede"): no two letters alike, even the same letter twice, because each is
// bent and sheared its own way; a tunnel is cut through the whole word the way a centipede eats one through the ground, and it bleeds
// from the upper lip of that cut; the only stones sit in the counters of the R's. var: 0 straight, 1 on an arch, 2 the tunnel ends round inside the last letter, 3 rising
struct FFOpt { bool on = false; int var = 0; const char* word = 0; bool cutBlood = false; int spikes = 0; }; static FFOpt g_ff;   // spikes: 0 to 3, how many grow on top
static void ffForge(BigForge& f, const std::vector<FGlyph>& G, const std::vector<FPut>& P, float k, u32 seed) {
    const int FW = BigForge::FW, FH = BigForge::FH; f.begin(FW, FH); f.clean = true; std::vector<float> lev((size_t)FW * FH, -1.f), d((size_t)FW * FH, 0.f); std::vector<u8> M((size_t)FW * FH), M0((size_t)FW * FH);
    auto R = [&](int i, int q) { return (hash2(i * 131 + (int)seed, q * 17 + 5) & 1023) / 1023.f; };
    const bool X = g_ff.on; float cutBase = 0; { int c = 0; for (auto& p : P) { const FGlyph& g = G[p.g]; if (!g.w) continue; cutBase += p.y + ffCutRow(G) * k * p.s; c++; } if (c) cutBase /= c; }
    const float cutEnd = X && g_ff.var == 2 && !P.empty() ? P.back().x + G[P.back().g].adv * k * P.back().s * .5f : 1e9f;
    auto cutY = [&](float x) { const float u = tclamp((x - 280) / 215.f, -1.f, 1.f); return cutBase + (g_ff.var == 1 ? 7 - 15 * (1 - u * u) : g_ff.var == 3 ? -u * 9 + 2.5f * sinf(x / 48.f + 1) : 1.3f * sinf(x / 37.f + seed)); };
    auto cutW = [&](float x) { return 1.7f + .7f * vnoise(x / 23.f, 2, 60 + seed); };
    auto inCut = [&](float x, float y) { if (!X) return false; if (x > cutEnd) { const float dx = x - cutEnd, dy = y - cutY(cutEnd), w = cutW(cutEnd); return dx * dx + dy * dy < w * w; } return fabsf(y - cutY(x)) < cutW(x); };
    struct Box { int x0 = 0, y0 = 0, x1 = -1, y1 = -1, fx = 0, fy = 0; float zl = 0, fat = 0; }; std::vector<Box> box; struct Riv { float x, y, z; }; std::vector<Riv> riv; const float B = 2.2f;
    for (size_t i = 0; i < P.size(); i++) {
        const FPut& p = P[i]; const FGlyph& g = G[p.g]; Box bx; bx.zl = 12 + (float)((i * 7) % 3) * 2.2f + p.row * 1.1f; const float sc = k * p.s, ca = cosf(p.a) / sc, sa = sinf(p.a) / sc; std::fill(M.begin(), M.end(), (u8)0); std::fill(M0.begin(), M0.end(), (u8)0);
        const float GH = tmax(8.f, (float)g.h), shear = X ? (R((int)i, 60) - .5f) * .16f : 0, bend = X ? GH * .06f : 0;
        const int rad = (int)((abs(g.ox) + g.w + abs(g.oy) + g.h) * sc) + 3; int x0 = FW, y0 = FH, x1 = -1, y1 = -1, ov = 0; float ovx = 0, ovy = 0, ovz = 0;
        for (int y = tmax(2, (int)p.y - rad); y <= tmin(FH - 3, (int)p.y + rad); y++) for (int x = tmax(2, (int)p.x - rad); x <= tmin(FW - 3, (int)p.x + rad); x++) {
            int n = 0; for (int q = 0; q < 4; q++) { const float dx = x + .25f + (q & 1) * .5f - p.x, dy = y + .25f + (q >> 1) * .5f - p.y; float gu = dx * ca + dy * sa, gv = -dx * sa + dy * ca; if (X) { const float wu = (vnoise(gu / (GH * .4f) + 50, gv / (GH * .4f) + 50, 300 + (int)i * 7) - .5f) * bend, wv = (vnoise(gu / (GH * .4f) + 50, gv / (GH * .4f) + 50, 301 + (int)i * 7) - .5f) * bend; gu += shear * gv + wu; gv += wv; }
                n += g.at((int)floorf(gu) - g.ox, (int)floorf(gv) - g.oy); }
            if (n < 2) continue; const int o = y * FW + x; M0[o] = 1; x0 = tmin(x0, x); x1 = tmax(x1, x); y0 = tmin(y0, y); y1 = tmax(y1, y); if (inCut(x + .5f, y + .5f)) continue; M[o] = 1; x0 = tmin(x0, x); x1 = tmax(x1, x); y0 = tmin(y0, y); y1 = tmax(y1, y); if (lev[o] >= 0) { ovx += x; ovy += y; ovz = tmax(ovz, lev[o]); ov++; } }
        if (x1 < 0) { box.push_back(bx); continue; }
        for (int y = y0 - 1; y <= y1 + 1; y++) for (int x = x0 - 1; x <= x1 + 1; x++) d[y * FW + x] = M[y * FW + x] ? 1e6f : 0;   // how far inside
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { float& v = d[y * FW + x]; if (v == 0) continue; v = tmin(v, tmin(tmin(d[y * FW + x - 1] + 1, d[(y - 1) * FW + x] + 1), tmin(d[(y - 1) * FW + x - 1] + 1.414f, d[(y - 1) * FW + x + 1] + 1.414f))); }
        for (int y = y1; y >= y0; y--) for (int x = x1; x >= x0; x--) { float& v = d[y * FW + x]; if (v == 0) continue; v = tmin(v, tmin(tmin(d[y * FW + x + 1] + 1, d[(y + 1) * FW + x] + 1), tmin(d[(y + 1) * FW + x + 1] + 1.414f, d[(y + 1) * FW + x - 1] + 1.414f))); }
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { const int o = y * FW + x; if (!M[o]) continue; const float dd = d[o] - .5f, gx = d[o + 1] - d[o - 1], gy = d[o + FW] - d[o - FW], gl = sqrtf(gx * gx + gy * gy);
            if (dd < B && gl > .01f) f.put(x, y, bx.zl + dd * .8f, -gx / gl * .8f, -gy / gl * .8f, .6f, MT_IRON);   // a ground edge, then a face that a hammer has been over
            else f.put(x, y, bx.zl + B * .8f + tmin(dd - B, 3.f) * .12f, (vnoise(x / 6.f, y / 6.f, 7 + seed) - .5f) * .24f - gx * .07f, (vnoise(x / 6.f + 9, y / 6.f, 8 + seed) - .5f) * .24f - gy * .07f, 1, MT_IRON);
            lev[o] = tmax(lev[o], bx.zl); if (d[o] > bx.fat) { bx.fat = d[o]; bx.fx = x; bx.fy = y; } }
        if (X && g_ff.word && (g_ff.word[p.g] | 32) == 'r') {   // the stone in its counter: what is empty inside the letter and cannot be reached from outside
            const int bw = x1 - x0 + 3; std::vector<u8> seen((size_t)bw * (y1 - y0 + 3), 0); std::vector<int> st; auto sid = [&](int x, int y) { return (y - y0 + 1) * bw + x - x0 + 1; };
            auto push = [&](int x, int y) { if (x < x0 - 1 || x > x1 + 1 || y < y0 - 1 || y > y1 + 1 || M0[y * FW + x] || seen[sid(x, y)]) return; seen[sid(x, y)] = 1; st.push_back(y * FW + x); };
            auto flood = [&](int sx, int sy, float& area, float& mx, float& my, int& ax, int& bx2, int& ay, int& by2) { push(sx, sy); while (!st.empty()) { const int o = st.back(), x = o % FW, y = o / FW; st.pop_back(); area++; mx += x; my += y; ax = tmin(ax, x); bx2 = tmax(bx2, x); ay = tmin(ay, y); by2 = tmax(by2, y); push(x + 1, y); push(x - 1, y); push(x, y + 1); push(x, y - 1); } };
            float ba = 0, bmx = 0, bmy = 0; int bax = 0, bbx = 0, bay = 0, bby = 0; { float a = 0, mx = 0, my = 0; int ax = FW, bx2 = 0, ay = FH, by2 = 0; flood(x0 - 1, y0 - 1, a, mx, my, ax, bx2, ay, by2); }
            for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { if (M0[y * FW + x] || seen[sid(x, y)]) continue; float a = 0, mx = 0, my = 0; int ax = FW, bx2 = 0, ay = FH, by2 = 0; flood(x, y, a, mx, my, ax, bx2, ay, by2); if (a > ba) { ba = a; bmx = mx / a; bmy = my / a; bax = ax; bbx = bx2; bay = ay; bby = by2; } }
            if (ba >= 8 && !inCut(bmx + .5f, bmy + .5f)) { const float rx = (bbx - bax + 1) * .5f + .5f, ry = (bby - bay + 1) * .5f + .5f; f.dome(bmx + .5f, bmy + .5f, rx + 1, ry + 1, bx.zl + .3f, .2f, MT_VOID); f.dome(bmx + .5f, bmy + .5f, rx, ry, bx.zl + .7f, 1.5f, MT_LIFE); LOG("letter %d: a stone in its counter, %.0f pixels", (int)i + 1, ba); } }
        bx.x0 = x0; bx.y0 = y0; bx.x1 = x1; bx.y1 = y1; box.push_back(bx); if (ov > 5) riv.push_back({ ovx / ov, ovy / ov, tmax(ovz, bx.zl) });
    }
    if (box.empty() || box[0].x1 < 0) return;
    // where two letters lie on each other they are riveted
    for (auto& r : riv) f.dome(r.x + .5f, r.y + .5f, 2, 2, r.z + B * .8f + .8f, 1.9f, MT_IRON);
    // the first letter has the eye, some others a smaller window or a rivet in their widest place
    if (!X) for (size_t i = 0; i < box.size(); i++) { const Box& b = box[i]; if (b.x1 < 0) continue; const float z = b.zl + B * .8f + .6f, x = b.fx + .5f, y = b.fy + .5f;
        if (!i && b.fat >= 2.6f) { const float r = tmin(b.fat - .6f, 5.2f); f.dome(x, y, r, r, z, .2f, MT_VOID); f.dome(x, y, r - 1.1f, r - 1.1f, z + .3f, 1.5f, MT_LIFE); }
        else if (i && b.fat >= 3.4f && R((int)i, 40) < .17f) { const float r = tmin(b.fat - 1.2f, 3.2f); f.dome(x, y, r, r * 1.25f, z, .2f, MT_VOID); f.dome(x, y, r - .9f, r * 1.25f - .9f, z + .3f, 1.2f, MT_LIFE); }
        else if (i && b.fat >= 2.6f && R((int)i, 41) < .5f) f.dome(x, y, 1.7f, 1.7f, z, 1.6f, MT_IRON); }
    // what grows out of it. Every root is as wide as the stem it comes from and lies just under it, so the stem goes on as a leg
    std::vector<int> bot(FW, -1), top(FW, FH); int xa = FW, xb = 0; for (int y = 0; y < FH; y++) for (int x = 0; x < FW; x++) if (lev[y * FW + x] >= 0) { bot[x] = tmax(bot[x], y); top[x] = tmin(top[x], y); xa = tmin(xa, x); xb = tmax(xb, x); }
    if (X && g_ff.cutBlood) for (int x = xa + 3; x < tmin(xb, (int)tmin(cutEnd, 9999.f)); x += 55 + (int)(R(x, 70) * 70)) {   // it bleeds from the upper lip of the cut, across the gap and down the lower half
        const int yt = (int)(cutY((float)x) - cutW((float)x)) - 1; if (yt < 1 || yt >= FH || lev[yt * FW + x] < 0) continue; const float l = 4 + R(x, 71) * 13, z = lev[yt * FW + x] + B * .8f + .7f;
        f.cone(x + .5f, (float)yt, 1.1f, x + .5f, yt + l, .7f, z, MT_LIFE); f.dome(x + .5f, yt + l + 1, 1.5f, 2.1f, z + .1f, 1.3f, MT_LIFE); }
    const float mid = (xa + xb) * .5f; auto stem = [&](int& x, int y, float& hw) { int l = 0, r = 0; while (l < 6 && x - l - 1 > 0 && lev[y * FW + x - l - 1] >= 0) l++; while (r < 6 && x + r + 1 < FW && lev[y * FW + x + r + 1] >= 0) r++; x += (r - l) / 2; hw = tclamp((l + r + 1) * .5f, 1.3f, 4.2f); };
    int last = -99; for (int x0 = 5; x0 < FW - 5; x0++) {   // below: legs with a knee, thorns, scythes, blood that drips, stumps
        if (bot[x0] < 0) continue; bool low = true; for (int j = -4; j <= 4; j++) low &= bot[x0 + j] <= bot[x0]; if (!low || x0 - last < 6 + (int)(R(x0, 1) * 6)) continue; last = x0;
        int x = x0; const int y = bot[x0]; float hw; stem(x, tmax(0, y - 1), hw); const float z = lev[tmax(0, y - 1) * FW + x] < 0 ? lev[y * FW + x0] - .6f : lev[tmax(0, y - 1) * FW + x] - .6f, t = R(x0, 2), s = (.5f + R(x0, 3) * .9f) * (.75f + .5f * R(x0 / 40, 4)), side = (x < mid ? -1.f : 1.f) * (R(x0, 5) < .2f ? -1 : 1);
        if (t < .16f || (X && lev[tmax(0, y - 1) * FW + x] < 0 && lev[y * FW + x] < 0)) continue;   // nothing grows out of thin air
        auto bleed = [&](float tx, float ty) { if (!X || R(x0, 30) > .3f) return; const float l = 4 + R(x0, 31) * 10; f.cone(tx, ty - 1, 1.f, tx, ty + l, .7f, z + 1, MT_LIFE); f.dome(tx, ty + l + 1, 1.4f, 2.f, z + 1.1f, 1.3f, MT_LIFE); };   // blood only hangs from the point of a spike
        if (X) { if (t < .42f) bleed(x + side * (2 + R(x0, 6) * 5) * s + side * (6 + R(x0, 8) * 9) * s, y + (7 + R(x0, 7) * 6) * s + (8 + R(x0, 9) * 10) * s); else if (t < .62f) bleed(x + (R(x0, 6) - .5f) * 9, y + (5 + R(x0, 7) * 14) * s); else if (t < .90f) bleed(x + side * (13 + R(x0, 7) * 13) * s, y + (5 + R(x0, 8) * 11) * s); }
        if (t < .42f) { const float kx = x + side * (2 + R(x0, 6) * 5) * s, ky = y + (7 + R(x0, 7) * 6) * s, fx = kx + side * (6 + R(x0, 8) * 9) * s, fy = ky + (8 + R(x0, 9) * 10) * s; f.cone((float)x, y - 1.f, hw, kx, ky, hw * .7f, z, MT_IRON); f.dome(kx, ky, hw * .85f + .7f, hw * .85f + .7f, z + .2f, hw * .8f, MT_IRON); f.hook(kx, ky, fx + side, ky + 3 * s, fx, fy, hw * .75f, .2f, z - .3f, MT_IRON, true, 6); }
        else if (t < .62f) f.cone((float)x, y - 1.f, hw, x + (R(x0, 6) - .5f) * 9, y + (5 + R(x0, 7) * 14) * s, .2f, z, MT_IRON, true);
        else if (t < (X ? .90f : .80f)) f.hook((float)x, y - 1.f, x + side * 2, y + (10 + R(x0, 6) * 7) * s, x + side * (13 + R(x0, 7) * 13) * s, y + (5 + R(x0, 8) * 11) * s, hw, .2f, z, MT_IRON, true, 8);
        else if (t < .90f) { const float l = 5 + R(x0, 6) * 14; f.cone((float)x, y - 1.f, 1.1f, (float)x, y + l, .7f, z + 1, MT_LIFE); f.dome((float)x, y + l + 1, 1.5f, 2.2f, z + 1.1f, 1.4f, MT_LIFE); }
        else f.hook((float)x, y - 1.f, x + side, y + 5.f, x + side * 5, y + 3.f, hw * .8f, .5f, z, MT_IRON, false, 4);
    }
    last = -99; for (int x0 = 5; x0 < FW - 5; x0++) {   // above: blades, horns, pairs of needles
        if (top[x0] >= FH) continue; bool high = true; for (int j = -4; j <= 4; j++) high &= top[x0 + j] >= top[x0]; if (!high || x0 - last < 7 + (int)(R(x0, 11) * 8)) continue; last = x0;
        int x = x0; const int y = top[x0]; float hw; stem(x, tmin(FH - 1, y + 1), hw); const float z = lev[y * FW + x0] - .6f, t = R(x0, 12), s = .5f + R(x0, 13) * 1.0f, side = (x < mid ? -1.f : 1.f) * (R(x0, 15) < .3f ? -1 : 1), len = (5 + R(x0, 16) * 17) * s;
        if (t < (X ? .42f - .12f * g_ff.spikes : .40f) || (X && lev[tmin(FH - 1, y + 1) * FW + x] < 0 && lev[y * FW + x] < 0)) continue;
        if (t < .68f) f.cone((float)x, y + 1.f, hw * .9f, x + (R(x0, 17) - .5f) * 8, y - len, .2f, z, MT_IRON, true);
        else if (t < .88f) f.hook((float)x, y + 1.f, x + side, y - len * .75f, x + side * (5 + R(x0, 17) * 9), y - len, hw * .9f, .2f, z, MT_IRON, true, 7);
        else for (int e = -1; e <= 1; e += 2) f.cone(x + e * hw * .5f, y + 1.f, 1.1f, x + e * (2 + R(x0, 18 + e) * 3), y - len * (.6f + .4f * R(x0, 20 + e)), .2f, z, MT_IRON);
    }
    // jaws and feelers on the first letter, the hooks of a tail on the last
    { const Box& b = box[0]; const float x = b.x0 + 2.f, y = (b.y0 + b.y1) * .5f, z = b.zl - .6f, q = tmin(1.4f, (b.y1 - b.y0) / 46.f);
      f.hook(x, y - 6 * q, x - 19 * q, y - 15 * q, x - 12 * q, y - 1 * q, 3.2f * q, .3f, z, MT_IRON, true); f.hook(x, y + 7 * q, x - 15 * q, y + 18 * q, x - 8 * q, y + 4 * q, 2.6f * q, .3f, z, MT_IRON, true);
      f.hook(x + 1, y - 11 * q, x - 8 * q, y - 36 * q, x - 24 * q, y - 31 * q, 1.4f, .3f, z - .4f, MT_IRON); f.hook(x + 2, y - 14 * q, x - 2 * q, y - 33 * q, x - 13 * q, y - 41 * q, 1.2f, .3f, z - .4f, MT_IRON, false, 7); }
    { const Box& b = box.back(); if (b.x1 >= 0) { const float x = b.x1 - 2.f, y = (b.y0 + b.y1) * .5f, z = b.zl - .6f, q = tmin(1.4f, (b.y1 - b.y0) / 46.f);
      f.hook(x, y - 4 * q, x + 15 * q, y - 6 * q, x + 26 * q, y - 21 * q, 2.8f * q, .3f, z, MT_IRON, true); f.hook(x, y + 5 * q, x + 20 * q, y + 5 * q, x + 34 * q, y + 17 * q, 2.4f * q, .3f, z, MT_IRON, true); f.cone(x, y, 3 * q, x + 21 * q, y + 1, .2f, z - .3f, MT_IRON, true); } }
    // cleaned up: a crumb of iron that hangs on nothing is taken away, so is a spike whose root the cut has eaten
    if (X) { std::vector<int> lab((size_t)FW * FH, 0), st, mem; int gone = 0; for (int y0 = 0; y0 < FH; y0++) for (int x0 = 0; x0 < FW; x0++) { if (!f.p[y0][x0].m || lab[y0 * FW + x0]) continue; mem.clear(); st.assign(1, y0 * FW + x0); lab[y0 * FW + x0] = 1;
        while (!st.empty()) { const int o = st.back(), x = o % FW, y = o / FW; st.pop_back(); mem.push_back(o); for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { const int xx = x + i, yy = y + j; if (xx < 0 || yy < 0 || xx >= FW || yy >= FH || !f.p[yy][xx].m || lab[yy * FW + xx]) continue; lab[yy * FW + xx] = 1; st.push_back(yy * FW + xx); } }
        if (mem.size() < 60) { gone++; for (int o : mem) f.p[o / FW][o % FW] = { -99, 0, 0, 1, MT_NONE }; } } LOG("cleaned up: %d loose crumbs taken away", gone); }
}
// the light that runs around the slot of the weapon in use, here as two bands that lie still
static void ffSheen(Stamp& s, float at) {
    for (int y = 0; y < s.h; y++) for (int x = 0; x < s.w; x++) { u32& c = s.px[y * s.w + x]; if (c == CLEAR) continue; float u = (x + y * .8f) / 310.f - at; u = fabsf(u - floorf(u + .5f)); const int up = (int)(3.4f * sat(1 - u / .05f) + bayer8(x, y) / 64.f * .8f); if (up) for (int i = 2; i < 8; i++) if (c == METAL[0][i]) { c = METAL[0][tmin(7, i + up)]; break; } }
}
// The design that was picked (D) goes into the game as a picture, src\logodata.h: the font itself isn't shipped. Without the light
// that lies on it, which the title screen lets run across it. Cut to what is in it; a byte for every pixel, 255 and a count for empty ones
static void ffBake(const Stamp& s) {
    int x0 = s.w, x1 = -1, y0 = s.h, y1 = -1; for (int y = 0; y < s.h; y++) for (int x = 0; x < s.w; x++) if (s.px[y * s.w + x] != CLEAR) { x0 = tmin(x0, x); x1 = tmax(x1, x); y0 = tmin(y0, y); y1 = tmax(y1, y); } if (x1 < 0) return;
    std::vector<u32> pal; std::vector<u8> out; int run = 0; auto flush = [&] { while (run > 0) { const int n = tmin(run, 255); out.push_back(255); out.push_back((u8)n); run -= n; } };
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { const u32 c = s.px[y * s.w + x]; if (c == CLEAR) { run++; continue; } flush(); size_t k = 0; while (k < pal.size() && pal[k] != c) k++; if (k == pal.size()) pal.push_back(c); out.push_back((u8)tmin(k, (size_t)254)); } flush();
    expect(pal.size() < 255, "the logo has few enough colors to be kept"); FILE* fp = fopen("src/logodata.h", "wb"); if (!fp) { LOG("src\\logodata.h could not be written"); return; }
    fprintf(fp, "// The title logo as a picture: design D of the forged GRAVECRAWLER. Written by the self-test (\"fonts\" in obj\\autotest), not by hand.\nstatic const int LOGO_W = %d, LOGO_H = %d;\nstatic const u32 LOGO_PAL[] = {", x1 - x0 + 1, y1 - y0 + 1);
    for (u32 c : pal) fprintf(fp, " 0x%08xu,", c); fprintf(fp, " };\nstatic const u8 LOGO_PX[] = {"); for (size_t i = 0; i < out.size(); i++) fprintf(fp, i % 64 ? "%d," : "\n%d,", out[i]); fprintf(fp, "\n};\n"); fclose(fp);
    LOG("the logo for the title: %d x %d pixels, %d colors, %d bytes", x1 - x0 + 1, y1 - y0 + 1, (int)pal.size(), (int)out.size());
}
struct FConcept { const char* label; const char* file; const wchar_t* face; int weight; const char* word; int layout; float track; };
static void fontTests() {
    LOG("---- the forged logo in ten fonts ----");
    if (FILE* fp = fopen("obj/fonts.txt", "rb")) { char line[700]; int n = 0; while (fgets(line, sizeof line, fp)) { line[strcspn(line, "\r\n")] = 0; if (!line[0]) continue; const std::wstring nm = ffLoad(line); LOG("font file %d of obj\\fonts.txt: %ls", ++n, nm.empty() ? L"could not be read" : nm.c_str()); } fclose(fp); }
    static const FConcept FC[] = {   // first the two fonts goochie sent, each four ways; the earlier ten only fill up if one of them can't be read
        { "A", "uploads/Diacrisis.otf", 0, 400, "GRAVECRAWLER", 5, .92f }, { "B, more spikes", "uploads/Diacrisis.otf", 0, 400, "GRAVECRAWLER", 5, .92f }, { "C, more still", "uploads/Diacrisis.otf", 0, 400, "GRAVECRAWLER", 5, .92f }, { "D, the most", "uploads/Diacrisis.otf", 0, 400, "GRAVECRAWLER", 5, .92f },
        { "Cut on an arch", "uploads/Diacrisis.otf", 0, 400, "GRAVECRAWLER", 6, .92f },
        { "A tunnel that ends in the last R", "uploads/Diacrisis.otf", 0, 400, "GRAVECRAWLER", 7, .92f }, { "Rising", "uploads/Diacrisis.otf", 0, 400, "GRAVECRAWLER", 8, .92f },
        { "Thin Worms, line", "uploads/MB-Thin_Worms.ttf", 0, 400, "Gravecrawler", 0, .92f }, { "Diacrisis, line", "uploads/Diacrisis.otf", 0, 400, "Gravecrawler", 0, .92f },
        { "Thin Worms, big ends", "uploads/MB-Thin_Worms.ttf", 0, 400, "GRAVECRAWLER", 4, .92f }, { "Diacrisis, big ends", "uploads/Diacrisis.otf", 0, 400, "GRAVECRAWLER", 4, .92f },
        { "Thin Worms, arch", "uploads/MB-Thin_Worms.ttf", 0, 400, "GRAVECRAWLER", 1, .90f }, { "Diacrisis, rising", "uploads/Diacrisis.otf", 0, 400, "Gravecrawler", 3, .90f },
        { "Thin Worms, rising", "uploads/MB-Thin_Worms.ttf", 0, 400, "Gravecrawler", 3, .90f }, { "Diacrisis, arch", "uploads/Diacrisis.otf", 0, 400, "GRAVECRAWLER", 1, .90f },
        { "Unifraktur Maguntia", 0, L"UnifrakturMaguntia", 400, "Gravecrawler", 0, .90f }, { "Pirata One", 0, L"Pirata One", 400, "Gravecrawler", 4, .90f }, { "Metal Mania", 0, L"Metal Mania", 400, "GRAVECRAWLER", 1, .92f },
        { "New Rocker", 0, L"New Rocker", 400, "Gravecrawler", 2, .90f }, { "Unifraktur Cook", 0, L"UnifrakturCook", 700, "Gravecrawler", 3, .90f }, { "Jacquard 24", 0, L"Jacquard 24", 400, "Gravecrawler", 0, .92f },
        { "Unbalanced", "uploads/Unbalanced.ttf", 0, 400, "GRAVECRAWLER", 4, .93f }, { "Alkhemikal", "../ggdice/assets/alkhemikal.ttf", 0, 400, "Gravecrawler", 2, .92f }, { "Impact", 0, L"Impact", 400, "GRAVECRAWLER", 1, .90f },
        { "Palatino", 0, L"Palatino Linotype", 700, "GRAVECRAWLER", 3, .88f }, { "Double Homicide", "assets/doublehomicide.ttf", 0, 400, "GRAVECRAWLER", 0, .93f }, { "Megalomania", "../duel/assets/megalomania.ttf", 0, 400, "GRAVECRAWLER", 4, .93f }, { "Georgia", 0, L"Georgia", 700, "GRAVECRAWLER", 0, .90f } };
    static BigForge* f = new BigForge; int made = 0; const int SS = 2;
    for (const FConcept& c : FC) {
        if (made >= 4) break; g_ffRow = 1e9f; g_ff.spikes = made; g_ff.on = c.layout >= 5; g_ff.var = c.layout - 5; g_ff.word = c.word; std::wstring face = c.face ? c.face : L""; if (c.file) face = ffLoad(c.file); std::vector<FGlyph> G; if (face.empty() || !ffGlyphs(face.c_str(), c.weight, 120, c.word, G)) { LOG("%s: not on this PC, left out", c.label); continue; }
        float adv = 0; int top = 0, bot = 0; for (auto& g : G) { adv += g.adv; top = tmin(top, g.oy); bot = tmax(bot, g.oy + g.h); } const bool two = c.layout == 2; int rowAdv = 0, a2 = 0; for (size_t i = 0; i < G.size(); i++) (i < 5 ? rowAdv : a2) += G[i].adv; if (two) adv = (float)tmax(rowAdv, a2); else adv *= c.layout == 3 ? 1.06f : c.layout == 4 ? 1.14f : c.layout >= 5 ? 1.1f : 1;
        const float k1 = tmin((two ? 430.f : 455.f) / (adv * c.track), (two ? 60.f : c.layout == 4 ? 66.f : c.layout == 3 ? 62.f : c.layout >= 5 ? 72.f : 84.f) / tmax(1, bot - top)); const int px = tclamp((int)(120 * k1 * SS), 24, 420);
        if (!ffGlyphs(face.c_str(), c.weight, px, c.word, G)) continue; if (g_ff.on) ffCloseCut(G); std::vector<FPut> P; const u32 seed = 100 + made * 37; ffLayout(G, 1.f / SS, c.layout, seed, c.track, P); ffForge(*f, G, P, 1.f / SS, seed);
        static Stamp s; f->shade(s, 0, 41 + made, -.55f); if (made == 3) ffBake(s); ffSheen(s, .18f + made * .07f);
        if (made % 2 == 0) for (u32& q : FB) q = METAL[0][1]; const int y = made % 2 * 180; s.draw(40, y + 8); text(6, y + 4, fmt("%d  %s", made + 1, c.label).c_str(), METAL[0][6]); LOG("%d %s: %d pixels high", made + 1, c.label, px / SS);
        if (made % 2 == 1) writePNG(fmt("test_results/fonts_%d.png", made / 2 + 1).c_str(), 0, 0, W, H, 2); made++;
    }
    if (made % 2 == 1) writePNG(fmt("test_results/fonts_%d.png", made / 2 + 1).c_str(), 0, 0, W, H, 2); expect(made >= 1, "at least one font could be forged");
}

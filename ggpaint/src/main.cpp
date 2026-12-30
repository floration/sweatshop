// GGPaint: a paint program in the spirit of the classic one, with layers and shader paints
// (animated paint that lives in the picture). C++17, Vulkan loaded at runtime, custom-drawn UI,
// no libraries. Windows (Win32) and Linux (X11) platform layers.
#include "base.h"
#include <unordered_set>
#include "platform.h"
#include "app.h"
#include "vk.h"
#include "ai.h"
#include "iconkit.h"
#include "skingen.h"

static void frame(bool shot = false) {
    appUpdate();
    const bool aiShot = g_aiWantShot; if (aiShot) g_shotPixels.clear();
    vkFrame(g_ui.data(), UW, UH, g_ubo, g_doc, shot || aiShot);
    if (aiShot && !g_shotPixels.empty()) { g_aiWantShot = false; g_aiShotDone = true; }   // the AI connector asked for a look at the window
}
static void fatal(const std::string& m) {
#ifdef _WIN32
    MessageBoxA(0, m.c_str(), "GGPaint", MB_OK | MB_ICONERROR);
#else
    fprintf(stderr, "GGPaint: %s\n", m.c_str());
#endif
}

// ---------------------------------------------------------------- self test (--selftest) ----------------------------------------------------------------
// Drives the real input handlers with fake mouse/keyboard events, saves screenshots into test_results/
// and checks the file formats round-trip. Run by build.bat when obj\autotest exists.
static int g_fails = 0;
static void check(bool ok, const char* what) { LOG("%s %s", ok ? "ok  " : "FAIL", what); if (!ok) g_fails++; }
static void shotPng(const char* name) {
    frame(true);
    if (g_shotPixels.empty()) { LOG("no screenshot (swapchain can't be read)"); return; }
    std::vector<u8> png; pngEncode(g_shotPixels.data(), g_shotW, g_shotH, png);
    writeFileSafe(std::string("test_results/") + name, png);
    LOG("shot %s (%dx%d)", name, g_shotW, g_shotH);
}
// the shader well showing shader id: flips the shader row to its page (the bar's order is grouped, not by id)
static IRect fxWell(int id) { int pos = fxPosOf(id); if (pos == 0) return fxCell(0); g_rowPage[ROW_FX] = (pos - 1) / PAGE_ITEMS; doLayout(); return fxCell((pos - 1) % PAGE_ITEMS + 1); }
// enlarged crop of the last screenshot (to actually read the pixels)
static void shotCrop(const char* name, int x, int y, int w, int h, int s) {
    if (g_shotPixels.empty()) return;
    std::vector<u32> o((size_t)w * s * h * s);
    for (int yy = 0; yy < h * s; yy++) for (int xx = 0; xx < w * s; xx++) {
        int sx = tclamp(x + xx / s, 0, g_shotW - 1), sy = tclamp(y + yy / s, 0, g_shotH - 1);
        o[(size_t)yy * w * s + xx] = g_shotPixels[(size_t)sy * g_shotW + sx];
    }
    std::vector<u8> png; pngEncode(o.data(), w * s, h * s, png); writeFileSafe(std::string("test_results/") + name, png);
}
// text pixel map of a region of an image (one letter per distinct colour, legend first)
static void dumpRegion(std::string& out, const std::vector<u32>& px, int W, int H, const char* name, int x, int y, int w, int h) {
    std::vector<u32> cols; std::string body;
    const char* L = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%^&*()-=+[]{};:,<>/?~";
    body += "     "; for (int xx = 0; xx < w; xx++) body += (char)('0' + (x + xx) % 10); body += "\n";
    for (int yy = y; yy < y + h; yy++) {
        body += fmt("%4d ", yy);
        for (int xx = x; xx < x + w; xx++) {
            u32 c = (xx < 0 || yy < 0 || xx >= W || yy >= H) ? 0 : (px[(size_t)yy * W + xx] & 0xFFFFFF);
            size_t k = std::find(cols.begin(), cols.end(), c) - cols.begin(); if (k == cols.size()) cols.push_back(c);
            body += k < strlen(L) ? L[k] : '?';
        }
        body += "\n";
    }
    out += fmt("== %s  x %d..%d  y %d..%d\n", name, x, x + w - 1, y, y + h - 1);
    for (size_t k = 0; k < cols.size(); k++) out += fmt("  %c = %02X%02X%02X\n", k < strlen(L) ? L[k] : '?', CR(cols[k]), CG(cols[k]), CB(cols[k]));
    out += body + "\n";
}
static void conceptDump() {
    std::vector<u8> f; std::vector<u32> px; int W, H; std::string err, out;
    if (!readFile("uploads/image.png", f) || !pngDecode(f, px, W, H, err)) { LOG("no concept image"); return; }
    out += fmt("concept %dx%d\n", W, H);
    struct R { const char* n; int x, y, w, h; };
    out += "title row y10:"; for (int x = 0; x < W; x += 40) out += fmt(" %d=%06X", x, px[10 * W + x] & 0xFFFFFF); out += "\n";
    out += "title row y4:"; for (int x = 0; x < W; x += 80) out += fmt(" %d=%06X", x, px[4 * W + x] & 0xFFFFFF); out += "\n";
    R rs[] = {
        { "menu text", 0, 22, 300, 20 }, { "menu text2", 300, 22, 300, 20 },
        { "fgbg", 0, 580, 40, 70 }, { "status right", 515, 688, 150, 32 }, { "far right", 1050, 575, 230, 145 },
        { "vthumb end", 1250, 425, 30, 25 }, { "vtrack", 1250, 520, 30, 20 }, { "hthumb end", 1150, 550, 30, 22 }, { "htrack", 1225, 550, 20, 22 },
        { "tool sel area", 0, 95, 115, 30 }, { "patterns", 30, 612, 200, 36 },
    };
    for (auto& r : rs) dumpRegion(out, px, W, H, r.n, r.x, r.y, r.w, r.h);
    std::vector<u8> t(out.begin(), out.end()); writeFileSafe("test_results/concept.txt", t);
}
// pixel diff of the last screenshot against the concept, skipping what is meant to differ (text in our font,
// the canvas / layers area, options content, shader swatches). Writes concept_diff.png: mismatches red, matches dimmed.
static void conceptDiff() {
    std::vector<u8> f; std::vector<u32> px; int W, H; std::string err;
    if (!readFile("uploads/concept.png", f) || !pngDecode(f, px, W, H, err) || g_shotW != W || g_shotH != H) { LOG("concept diff skipped"); return; }
    struct R { int x0, y0, x1, y1; };
    const R skip[] = { { 22, 4, 400, 22 }, { 4, 22, 1276, 42 }, { 116, 44, 1276, 553 }, { 132, 553, 1276, 572 }, { 1080, 42, 1276, 44 }, { 9, 283, 55, 348 }, { 62, 283, 108, 348 },
                       { 483, 614, 1060, 647 }, { 9, 696, 401, 715 }, { 424, 696, 518, 715 }, { 541, 696, 637, 715 },
                       { 1224, 6, 1256, 20 }, { 59, 101, 82, 124 }, { 8, 125, 33, 150 } };   // state / extras: maximize vs restore glyph, the airbrush, the selected tool
    std::vector<u32> o((size_t)W * H); int bad = 0; std::string where;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        u32 a = px[(size_t)y * W + x] & 0xFFFFFF, b = g_shotPixels[(size_t)y * W + x] & 0xFFFFFF; bool sk = false;
        for (auto& r : skip) if (x >= r.x0 && x < r.x1 && y >= r.y0 && y < r.y1) sk = true;
        u32 c = px[(size_t)y * W + x];
        if (sk) o[(size_t)y * W + x] = RGBA(CR(c) / 4, CG(c) / 4, CB(c) / 4);
        else if (a != b) { o[(size_t)y * W + x] = RGBA(255, 0, 0); if (bad++ < 60) where += fmt(" (%d,%d c%06X g%06X)", x, y, a, b); }
        else o[(size_t)y * W + x] = RGBA(CR(c) / 2 + 64, CG(c) / 2 + 64, CB(c) / 2 + 64);
    }
    std::vector<u8> png; pngEncode(o.data(), W, H, png); writeFileSafe("test_results/concept_diff.png", png);
    {   // toolbox side by side at 3x: concept | ours
        const int X = 0, Y = 45, CW = 115, CH = 310, S = 3, GAP = 12; int OW = (CW * 2) * S + GAP, OH = CH * S;
        std::vector<u32> sb((size_t)OW * OH, RGBA(255, 255, 255));
        for (int y = 0; y < OH; y++) for (int x = 0; x < CW * S; x++) {
            size_t k = (size_t)(Y + y / S) * W + X + x / S;
            sb[(size_t)y * OW + x] = withA(px[k], 255); sb[(size_t)y * OW + CW * S + GAP + x] = withA(g_shotPixels[k], 255);
        }
        std::vector<u8> p2; pngEncode(sb.data(), OW, OH, p2); writeFileSafe("test_results/toolbox_concept_vs_ours.png", p2);
    }
    LOG("concept diff: %d mismatched pixels%s", bad, where.c_str());
    std::string out;
    dumpRegion(out, px, W, H, "concept fgbg", 0, 580, 40, 70); dumpRegion(out, g_shotPixels, W, H, "ours fgbg", 0, 580, 40, 70);
    dumpRegion(out, px, W, H, "concept st3", 518, 692, 30, 26); dumpRegion(out, g_shotPixels, W, H, "ours st3", 518, 692, 30, 26);
    std::vector<u8> t(out.begin(), out.end()); writeFileSafe("test_results/concept_cmp.txt", t);
}
// minimal GIF reader for the test: returns the composited frames (keep-previous or wipe-to-clear disposal)
static bool gifDecodeTest(const std::vector<u8>& f, int& W, int& H, std::vector<std::vector<u32>>& frames, std::vector<int>& delays) {
    if (f.size() < 13 || memcmp(f.data(), "GIF89a", 6)) return false;
    W = f[6] | f[7] << 8; H = f[8] | f[9] << 8; size_t p = 13; u32 gpal[256] = {};
    if (f[10] & 0x80) { int n = 2 << (f[10] & 7); for (int i = 0; i < n; i++) gpal[i] = RGBA(f[p + i * 3], f[p + i * 3 + 1], f[p + i * 3 + 2]); p += n * 3; }
    std::vector<u32> canvas((size_t)W * H, 0); int trans = -1, delay = 0, disp = 1;
    while (p < f.size()) {
        u8 b = f[p++];
        if (b == 0x3B) return true;
        if (b == 0x21) {
            u8 lab = f[p++];
            if (lab == 0xF9) { trans = (f[p + 1] & 1) ? f[p + 4] : -1; delay = f[p + 2] | f[p + 3] << 8; disp = (f[p + 1] >> 2) & 7; }
            while (p < f.size() && f[p]) p += f[p] + 1; p++; continue;
        }
        if (b != 0x2C) return false;
        int x0 = f[p] | f[p + 1] << 8, y0 = f[p + 2] | f[p + 3] << 8, w = f[p + 4] | f[p + 5] << 8, h = f[p + 6] | f[p + 7] << 8; p += 9;
        int mcs = f[p++]; std::vector<u8> data; while (p < f.size() && f[p]) { data.insert(data.end(), f.begin() + p + 1, f.begin() + p + 1 + f[p]); p += f[p] + 1; } p++;
        // LZW
        std::vector<std::vector<u8>> dict; int clear = 1 << mcs, eoi = clear + 1, size = mcs + 1; std::vector<u8> out, prev; bool havePrev = false;
        auto reset = [&]() { dict.clear(); for (int i = 0; i < clear + 2; i++) dict.push_back(std::vector<u8>(1, (u8)i)); size = mcs + 1; havePrev = false; };
        reset(); size_t bitpos = 0;
        while (bitpos + size <= data.size() * 8) {
            int code = 0; for (int i = 0; i < size; i++) { size_t q = bitpos + i; code |= ((data[q >> 3] >> (q & 7)) & 1) << i; } bitpos += size;
            if (code == clear) { reset(); continue; }
            if (code == eoi) break;
            std::vector<u8> e;
            if (code < (int)dict.size()) e = dict[code]; else if (havePrev && code == (int)dict.size()) { e = prev; e.push_back(prev[0]); } else return false;
            out.insert(out.end(), e.begin(), e.end());
            if (havePrev && dict.size() < 4096) { std::vector<u8> n = prev; n.push_back(e[0]); dict.push_back(n); }
            if ((int)dict.size() == (1 << size) && size < 12) size++;
            prev = e; havePrev = true;
        }
        if ((int)out.size() < w * h) return false;
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { int k = out[(size_t)y * w + x]; if (k != trans) canvas[(size_t)(y0 + y) * W + x0 + x] = gpal[k]; }
        frames.push_back(canvas); delays.push_back(delay);
        if (disp == 2) for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) canvas[(size_t)(y0 + y) * W + x0 + x] = 0;   // wiped before the next frame
    }
    return false;
}
// export the current picture as a GIF at 12, 24 and 60 (plays at 50) fps, read each back, and check the step from the
// last frame back to the first is no bigger than an ordinary step between frames: a seamless loop
static void seamTest(const char* name) {
    int keep = g_gifFps;
    for (int fps : { 12, 24, 60 }) {
        g_gifFps = fps; std::string p = fmt("test_results/%s_%dfps.gif", name, fps), err;
        bool saved = saveImageFile(p, g_doc, 0.f, err);
        std::vector<u8> f; readFile(p, f); int W = 0, H = 0; std::vector<std::vector<u32>> fr; std::vector<int> dl;
        bool ok = saved && gifDecodeTest(f, W, H, fr, dl) && (int)fr.size() == gifFrames(fps);
        int n = (int)fr.size(), seam = 0, maxStep = 0; double avgStep = 0;
        for (int i = 0; ok && i < n; i++) {
            const auto& A = fr[i]; const auto& B = fr[(i + 1) % n]; int d = 0;
            for (size_t k = 0; k < A.size(); k++) if (A[k] != B[k]) d++;
            if (i == n - 1) seam = d; else { maxStep = tmax(maxStep, d); avgStep += d; }
        }
        if (n > 1) avgStep /= n - 1;
        // the frame after the last (t = 4 s) rendered exactly like the first: then the last->first step is an ordinary
        // step even when it's the biggest (a lightning strike can land right on the loop point)
        std::vector<u32> r0, rN; flatten(g_doc, r0, 0.f); flatten(g_doc, rN, (float)gifFrames(fps) / fps); int exactBad = 0;
        for (size_t k = 0; k < r0.size(); k++) if (colorDist(r0[k], rN[k]) > 2) exactBad++;
        LOG("seam %s %d fps: %d frames, last->first changes %d px, frame steps avg %.0f max %d, frame after the last vs the first %d px off", name, fps, n, seam, avgStep, maxStep, exactBad);
        check(ok && seam > 0 && exactBad == 0 && (seam <= maxStep || seam <= maxStep * 3 / 2), fmt("%s loops seamlessly at %d fps", name, fps).c_str());
    }
    g_gifFps = keep;
}
static void loopTests() {
    // every shader paint must look the same one loop later (and two)
    int worst = 0, worstId = 0;
    for (int id = 1; id <= FX_COUNT; id++) for (int k = 0; k < 400; k++) {
        int x = (k * 37) % 640, y = (k * 53) % 480; u32 fx = id | (k & 255) << 8 | ((k * 7) & 255) << 16; u32 col = HEX(0x3070C0);
        for (float t0 : { 0.f, 1.25f, 2.f / 3.f }) {
            u32 a = fxEval(col, fx, x, y, t0), b = fxEval(col, fx, x, y, t0 + (float)FX_LOOP), c = fxEval(col, fx, x, y, t0 + 3 * (float)FX_LOOP);
            int d = tmax(tmax(abs((int)CR(a) - (int)CR(b)), abs((int)CG(a) - (int)CG(b))), abs((int)CB(a) - (int)CB(b)));
            d = tmax(d, tmax(tmax(abs((int)CR(a) - (int)CR(c)), abs((int)CG(a) - (int)CG(c))), abs((int)CB(a) - (int)CB(c))));
            if (d > worst) { worst = d; worstId = id; }
        }
    }
    LOG("loop: worst colour difference one loop later %d (paint %d)", worst, worstId);
    check(worst <= 2, "every shader repeats exactly every FX_LOOP seconds");
    // GIF: save the painted picture, read it back
    std::string err; check(saveImageFile("test_results/loop.gif", g_doc, 0, err), "save .gif");
    std::vector<u8> f; readFile("test_results/loop.gif", f);
    int W = 0, H = 0; std::vector<std::vector<u32>> fr; std::vector<int> dl;
    bool ok = gifDecodeTest(f, W, H, fr, dl);
    int tot = 0; for (int d : dl) tot += d;
    LOG("gif: %d bytes, %dx%d, %d frames, %d cs total", (int)f.size(), W, H, (int)fr.size(), tot);
    check(ok && W == g_doc.w && H == g_doc.h && (int)fr.size() == 48 && tot == (int)(FX_LOOP * 100), "gif reads back: 48 frames, exactly 4 s");
    // 24 and 60 fps
    for (int fps : { 24, 60 }) {
        g_gifFps = fps; std::string p = fmt("test_results/loop%d.gif", fps);
        check(saveImageFile(p, g_doc, 0, err), "save .gif at other fps");
        std::vector<u8> f2; readFile(p, f2); int W2 = 0, H2 = 0; std::vector<std::vector<u32>> fr2; std::vector<int> dl2;
        bool ok2 = gifDecodeTest(f2, W2, H2, fr2, dl2); int t2 = 0; for (int d : dl2) t2 += d;
        int want = fps == 60 ? 480 : (int)(FX_LOOP * 100);
        LOG("gif %d fps: %d bytes, %d frames, %d cs", fps, (int)f2.size(), (int)fr2.size(), t2);
        check(ok2 && (int)fr2.size() == fps * 4 && t2 == want, fmt("gif at %d fps: %d frames, %d cs", fps, fps * 4, want).c_str());
    }
    g_gifFps = 12;
    if (ok && !fr.empty()) {
        double err0 = 0, errMid = 0; std::vector<u32> a, b; flatten(g_doc, a, 0); flatten(g_doc, b, 17.f / 12);
        for (size_t i = 0; i < a.size(); i++) {
            u32 p = a[i], q = fr[0][i]; if (CA(p) < 128) continue;
            err0 += abs((int)CR(p) - (int)CR(q)) + abs((int)CG(p) - (int)CG(q)) + abs((int)CB(p) - (int)CB(q));
            p = b[i]; q = fr[17][i]; errMid += abs((int)CR(p) - (int)CR(q)) + abs((int)CG(p) - (int)CG(q)) + abs((int)CB(p) - (int)CB(q));
        }
        err0 /= a.size() * 3.0; errMid /= a.size() * 3.0;
        LOG("gif: mean error frame 0 %.2f, frame 17 %.2f", err0, errMid);
        check(err0 < 8 && errMid < 8, "gif frames match the picture");
        // a strip of the GIF frames for looking at
        int sw = 160, sh = 120, cols = 12, rows = (int)fr.size() / cols; std::vector<u32> sheet((size_t)sw * cols * sh * rows);
        for (int i = 0; i < (int)fr.size(); i++) for (int y = 0; y < sh; y++) for (int x = 0; x < sw; x++)
            sheet[(size_t)((i / cols) * sh + y) * sw * cols + (i % cols) * sw + x] = withA(fr[i][(size_t)(y * H / sh) * W + x * W / sw], 255);
        std::vector<u8> png; pngEncode(sheet.data(), sw * cols, sh * rows, png); writeFileSafe("test_results/loop_frames.png", png);
    }
}
// compare a reference crop (uploads/image.png when it is not the full concept) against the last screenshot:
// find the best offset (and integer scale) and write ref | ours | diff at 3x
static void refCropCompare(const char* path, const char* outName) {
    std::vector<u8> f; std::vector<u32> px; int W, H; std::string err;
    if (!readFile(path, f) || !pngDecode(f, px, W, H, err)) return;
    if (W == 1280 && H == 720) return;
    LOG("ref %s: %dx%d", path, W, H);
    int bestS = 1, bestX = 0, bestY = 0; long long best = -1;
    for (int s = 1; s <= 4; s++) {
        int w = W / s, h = H / s; if (w < 8 || h < 8) continue;
        for (int oy = 0; oy + h <= g_shotH && oy < 200; oy++) for (int ox = 0; ox + w <= g_shotW && ox < 200; ox++) {
            long long m = 0;
            for (int y = 0; y < h; y += 2) for (int x = 0; x < w; x += 2) if ((px[(size_t)(y * s) * W + x * s] & 0xFFFFFF) == (g_shotPixels[(size_t)(oy + y) * g_shotW + ox + x] & 0xFFFFFF)) m++;
            if (m > best) { best = m; bestS = s; bestX = ox; bestY = oy; }
        }
    }
    int w = W / bestS, h = H / bestS, bad = 0; std::string where;
    const int S = 3, GAP = 8; int OW = w * S * 3 + GAP * 2, OH = h * S; std::vector<u32> o((size_t)OW * OH, RGBA(255, 255, 255));
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        u32 a = px[(size_t)(y * bestS) * W + x * bestS] & 0xFFFFFF, b = g_shotPixels[(size_t)(bestY + y) * g_shotW + bestX + x] & 0xFFFFFF;
        if (a != b) { bad++; if (bad < 80) where += fmt(" (%d,%d r%06X o%06X)", bestX + x, bestY + y, a, b); }
        for (int yy = 0; yy < S; yy++) for (int xx = 0; xx < S; xx++) {
            size_t r = (size_t)(y * S + yy) * OW;
            o[r + x * S + xx] = withA(a | 0xFF000000u, 255); o[r + w * S + GAP + x * S + xx] = withA(b | 0xFF000000u, 255);
            o[r + 2 * (w * S + GAP) + x * S + xx] = a == b ? RGBA(230, 230, 230) : RGBA(255, 0, 0);
        }
    }
    LOG("ref match: scale %d at (%d,%d), %d of %d pixels differ%s", bestS, bestX, bestY, bad, w * h, where.c_str());
    std::vector<u8> png; pngEncode(o.data(), OW, OH, png); writeFileSafe(std::string("test_results/") + outName, png);
}
static void frames(int n) { for (int i = 0; i < n; i++) { platPump(); frame(); } }
static int wx(float cx) { return (int)(originX() + cx * g_zoom); }
static int wy(float cy) { return (int)(originY() + cy * g_zoom); }
static void uiClick(const IRect& r, int b = 0) { int x = (r.x0 + r.w() / 2) * g_scale, y = (r.y0 + r.h() / 2) * g_scale; appMouseMove(x, y); appMouseButton(b, true, x, y, false); appMouseButton(b, false, x, y, false); frames(1); }
static void drag(std::vector<float> pts, int b = 0) {
    appMouseMove(wx(pts[0]), wy(pts[1])); appMouseButton(b, true, wx(pts[0]), wy(pts[1]), false);
    for (size_t i = 2; i + 1 < pts.size(); i += 2) {
        float x0 = pts[i - 2], y0 = pts[i - 1], x1 = pts[i], y1 = pts[i + 1];
        for (int k = 1; k <= 8; k++) appMouseMove(wx(x0 + (x1 - x0) * k / 8), wy(y0 + (y1 - y0) * k / 8));
    }
    appMouseButton(b, false, wx(pts[pts.size() - 2]), wy(pts[pts.size() - 1]), false);
    frames(1);
}
static void typeText(const char* s) { for (; *s; s++) { if (*s == '\n') appKey(K_ENTER, true, 0); else appChar((u8)*s); } }
#ifdef GG_ARTWORK
#include "artwork.h"   // the custom artwork: only in the developer build ggpaint_art.exe, never in the app
#endif
// goochie: "add so i can save with a lot of different dither settings for style". Drives the Save As dialog's dither
// rows with the mouse, saves through it, checks Ctrl+S never dithers, and makes a sample sheet of styles in art/.
static void ditherTest() {
    std::string err;
    {   // a colourful test picture of its own (no artwork needed): hue across, brightness down, a few hard shapes
        docNew(600, 320, HEX(0xFFFFFF)); Layer& L = *g_doc.layers[0];
        for (int y = 0; y < 320; y++) for (int x = 0; x < 600; x++) {
            float h = x / 600.f * 6.f, v = 1.f - y / 400.f, f = h - floorf(h); int k = (int)h % 6;
            float r = k == 0 || k == 5 ? 1 : k == 1 ? 1 - f : k == 4 ? f : 0, g = k == 1 || k == 2 ? 1 : k == 0 ? f : k == 3 ? 1 - f : 0, b = k == 3 || k == 4 ? 1 : k == 2 ? f : k == 5 ? 1 - f : 0;
            if (((x / 40) + (y / 40)) % 5 == 0) { r = g = b = 0.1f; }
            L.col[(size_t)y * 600 + x] = RGBA((int)(r * v * 255), (int)(g * v * 255), (int)(b * v * 255));
        }
        g_doc.path = ""; afterDocChange(); frames(1);
    }
    DitherSet keep = g_dith; g_dith = DitherSet();
    // the dialog: click > on the pattern row twice (Floyd-Steinberg), then the colours row 6 times (Black and white)
    bool calledBack = false; std::string savedAs;
    saveAs(nullptr); FileDialog* fd = dynamic_cast<FileDialog*>(topDialog());
    check(fd != nullptr, "dither: Save As opens");
    if (!fd) return;
    std::string keepLast = g_lastDir;
    fd->go("test_results"); fd->name.set("dither_dialog.png"); fd->type = 0;
    uiClick(fd->dNext(0)); uiClick(fd->dNext(0));
    for (int i = 0; i < 6; i++) uiClick(fd->dNext(1));
    uiClick(fd->dNext(2));   // 2 px blocks
    frames(2); shotPng("59_dither_dialog.png");
    check(g_dith.mode == 2 && g_dith.pal == 6 && g_dith.pix == 2, fmt("dither: the dialog's arrows pick the settings (%s)", ditherLabel(g_dith).c_str()).c_str());
    uiClick(fd->dPrev(0)); check(g_dith.mode == 1, "dither: < steps back");
    uiClick(fd->dNext(0));
    remove("test_results/dither_dialog.png");
    uiClick(fd->okBtn()); frames(2); (void)calledBack; (void)savedAs;
    while (topDialog()) { appKey(K_ESC, true, 0); frames(1); }
    g_lastDir = keepLast;
    Doc back; bool ok = loadImageFile("test_results/dither_dialog.png", back, err);
    std::unordered_set<u32> cols; if (ok) for (u32 c : back.layers[0]->col) cols.insert(c);
    check(ok && cols.size() <= 2 && back.w == g_doc.w, fmt("dither: saved through the dialog in black and white (%d colours)", (int)cols.size()).c_str());
    check(g_doc.path.empty(), "dither: a dithered save is an export, the document keeps its own name");
    // a plain save never dithers
    g_doc.path = "test_results/dither_plain.png"; g_doc.modified = true; saveTo(g_doc.path);
    Doc plain; loadImageFile("test_results/dither_plain.png", plain, err);
    std::unordered_set<u32> pc; for (u32 c : plain.layers[0]->col) pc.insert(c);
    check(pc.size() > 50, fmt("dither: Ctrl+S saves the picture as it is (%d colours)", (int)pc.size()).c_str());
    // goochie: "it doesnt apply the dither options when saving". Save GIF.. with a dither picked in its dialog
    {
        DitherSet k2 = g_dith; g_dith = DitherSet(); g_dith.mode = 2; g_dith.pal = 6;   /* Floyd-Steinberg, black and white */
        std::string keepLast2 = g_lastDir;
        saveGif(); FileDialog* gd = dynamic_cast<FileDialog*>(topDialog());
        bool gifOk = false; int gcols = 0;
        if (gd) {
            gd->go("test_results"); gd->name.set("dither_savegif.gif"); remove("test_results/dither_savegif.gif");
            uiClick(gd->okBtn()); frames(1); while (topDialog()) { appKey(K_ESC, true, 0); frames(1); }
            std::vector<u8> gb; int GW = 0, GH = 0; std::vector<std::vector<u32>> fr; std::vector<int> dl;
            if (readFile("test_results/dither_savegif.gif", gb) && gifDecodeTest(gb, GW, GH, fr, dl) && !fr.empty()) {
                std::unordered_set<u32> cs; for (u32 c : fr[0]) cs.insert(c); gcols = (int)cs.size(); gifOk = gcols <= 3;
            }
        }
        g_lastDir = keepLast2;
        check(gifOk, fmt("dither: Save GIF.. applies the dither picked in its dialog (%d colours)", gcols).c_str());
        // the file name's extension decides: a name ending .ggp turns the dither rows off, .png turns them back on
        saveAs(nullptr); FileDialog* sd = dynamic_cast<FileDialog*>(topDialog()); bool follows = false;
        if (sd) {
            sd->type = 0; sd->name.set("pic.ggp"); frames(1); bool offG = !sd->ditherable();
            sd->name.set("pic.png"); frames(1); bool onP = sd->ditherable();
            follows = offG && onP;
            while (topDialog()) { appKey(K_ESC, true, 0); frames(1); }
        }
        check(follows, "dither: the save type follows the file name, so what the dialog shows is what gets saved");
        g_dith = k2;
    }
    // every pattern differs from the one before it on the same picture (the sample sheet itself is in artwork.h)
    {
        std::vector<u32> flat; flatten(g_doc, flat, 0.37f); int cw = 200, ch = 120; bool allDiff = true; std::vector<u32> prev;
        for (int m = 1; m < DITHER_N; m++) {
            std::vector<u32> crop((size_t)cw * ch);
            for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) crop[(size_t)y * cw + x] = flat[(size_t)(y + g_doc.h / 2 - 60) * g_doc.w + x + g_doc.w / 2 - cw / 2];
            DitherSet s; s.mode = m; s.pal = m % (int)ditherPals().size(); s.c1 = g_fg; s.c2 = g_bg; ditherFlat(crop, cw, ch, s);
            if (crop == prev) allDiff = false; prev = crop;
        }
        check(allDiff, "dither: every style gives a different picture");
    }
    g_dith = keep;
}
// a Dev grab saved as .ggp (or one goochie dropped in uploads/): every layer as a PNG (8x, on a checkerboard) plus
// a text list of what each layer is and where it sits in the window, so the assets can be updated from it
static bool devReport(const std::string& path, const std::string& outBase) {
    Doc d; std::string err; if (!loadImageFile(path, d, err)) return false;
    if (d.layers.empty() || d.layers[0]->name.rfind("reference:", 0) != 0) return false;
    std::string list = "Dev grab " + path + fmt(" (%dx%d)\n", d.w, d.h);
    const int S = 8;
    for (size_t i = 0; i < d.layers.size(); i++) {
        const Layer& L = *d.layers[i];
        std::vector<u32> big((size_t)d.w * S * d.h * S);
        int changedVsRef = 0;
        for (int y = 0; y < d.h * S; y++) for (int x = 0; x < d.w * S; x++) {
            u32 c = L.col[(size_t)(y / S) * d.w + x / S], chk = ((x / S + y / S) & 1) ? HEX(0xFFFFFF) : HEX(0xD0D0D0); int a = CA(c);
            big[(size_t)y * d.w * S + x] = RGBA((CR(c) * a + CR(chk) * (255 - a)) / 255, (CG(c) * a + CG(chk) * (255 - a)) / 255, (CB(c) * a + CB(chk) * (255 - a)) / 255, 255);
        }
        for (size_t k = 0; k < L.col.size(); k++) if (CA(L.col[k]) && i > 0 && (L.col[k] != d.layers[0]->col[k])) changedVsRef++;
        std::vector<u8> png; pngEncode(big.data(), d.w * S, d.h * S, png); writeFileSafe(fmt("%s_%02d.png", outBase.c_str(), (int)i), png);
        list += fmt("%02d %s%s  [%d px differ from the reference]\n", (int)i, L.visible ? "" : "(hidden) ", L.name.c_str(), changedVsRef);
    }
    std::vector<u8> txt(list.begin(), list.end()); writeFileSafe(outBase + ".txt", txt);
    return true;
}
// goochie: "a dev editor mode in the window tabs where i can click on any icon in the ui and it will grab all visual
// elements in a small radius ... edit them directly on the canvas and then save to something i can drop in here"
static void devTest() {
    docNew(400, 300, HEX(0xFFFFFF)); afterDocChange(); setTool(T_PENCIL); frames(2);
    int di = -1; for (int i = 0; i < NMENU; i++) if (g_menu[i].id == M_DEV) di = i;
    check(di >= 0 && g_menu[di].r.x0 > g_menu[di - 2].r.x1, "dev: Dev is in the menu bar, after Help");
    uiClick(g_menu[di].r);
    check(g_devMode, "dev: clicking Dev turns the grab mode on");
    IRect bc = slotCell(toolSlot(T_BRUSH)); int cx = (bc.x0 + bc.x1) / 2, cy = (bc.y0 + bc.y1) / 2;
    appMouseMove(cx * (int)g_scale, cy * (int)g_scale); frames(2); shotPng("60_dev_hover.png");
    g_devR = 14;
    appMouseButton(0, true, (int)(cx * g_scale), (int)(cy * g_scale), false); appMouseButton(0, false, (int)(cx * g_scale), (int)(cy * g_scale), false); frames(2);
    bool haveRef = !g_doc.layers.empty() && g_doc.layers[0]->name.rfind("reference:", 0) == 0 && !g_doc.layers[0]->visible;
    bool brush = false, bevel = false, face = false;
    for (auto& L : g_doc.layers) { if (L->name.find("tool button Brush") != std::string::npos && L->name.find("skin SK_TOOL") != std::string::npos) brush = true;
        if (L->name.find("bevelTool") != std::string::npos) bevel = true; if (L->name.find("window face") != std::string::npos) face = true; }
    LOG("dev grab: %dx%d, %d layers, zoom %.0f", g_doc.w, g_doc.h, (int)g_doc.layers.size(), g_zoom);
    for (auto& L : g_doc.layers) LOG("  layer: %s", L->name.c_str());
    check(!g_devMode && haveRef && brush && bevel && face && g_doc.layers.size() >= 6 && g_doc.layers.size() <= 64, "dev: grabbing the Brush button gives its icon, its bevel, the face behind and its neighbours as layers, plus a hidden reference");
    // the layers stacked up give back exactly what was on screen
    int diff = 0, n = 0;
    for (size_t k = 0; k < (size_t)g_doc.w * g_doc.h; k++) {
        u32 ref = g_doc.layers[0]->col[k]; if (CA(ref) != 255) continue;
        float r = 0, g = 0, b = 0;
        for (size_t i = 1; i < g_doc.layers.size(); i++) { u32 c = g_doc.layers[i]->col[k]; float a = CA(c) / 255.f; r = CR(c) * a + r * (1 - a); g = CG(c) * a + g * (1 - a); b = CB(c) * a + b * (1 - a); }
        n++; if (abs((int)lroundf(r) - (int)CR(ref)) > 1 || abs((int)lroundf(g) - (int)CG(ref)) > 1 || abs((int)lroundf(b) - (int)CB(ref)) > 1) diff++;
    }
    check(n > 100 && diff == 0, fmt("dev: the layers stack up to exactly what the window showed (%d of %d pixels differ)", diff, n).c_str());
    check(g_zoom >= 4, "dev: the grab opens zoomed in to edit");
    frames(2); shotPng("61_dev_grabbed.png");
    // edit it: paint on the icon's layer, Save As (the dialog offers the ui_edit name), reload, report
    for (size_t i = 0; i < g_doc.layers.size(); i++) if (g_doc.layers[i]->name.find("skin SK_TOOL") != std::string::npos && g_doc.layers[i]->name.find("Brush") != std::string::npos) g_doc.active = (int)i;
    g_fg = HEX(0xFF0000); g_fx = 0; g_pattern = 0; setTool(T_PENCIL);
    drag({ 2, 2, (float)g_doc.w - 3, (float)g_doc.h - 3 }); frames(1);
    saveAs(nullptr); FileDialog* fd = dynamic_cast<FileDialog*>(topDialog());
    check(fd && fd->name.text.rfind("ui_edit_", 0) == 0 && fileExt(fd->name.text) == "ggp", fmt("dev: Save As offers %s", fd ? fd->name.text.c_str() : "?").c_str());
    std::string keepLast = g_lastDir;
    if (fd) { fd->go("test_results"); fd->name.set("dev_grab.ggp"); uiClick(fd->okBtn()); frames(1); while (topDialog()) { appKey(K_ESC, true, 0); frames(1); } }
    g_lastDir = keepLast;
    bool rep = devReport("test_results/dev_grab.ggp", "test_results/dev_grab");
    std::vector<u8> txt; readFile("test_results/dev_grab.txt", txt); std::string t(txt.begin(), txt.end());
    check(rep && t.find("tool button Brush") != std::string::npos && t.find("px differ from the reference") != std::string::npos, "dev: the saved grab reloads with its layer names and the report lists what changed");
    // Esc and right-click leave the mode without grabbing
    runMenu(M_DEV); appKey(K_ESC, true, 0); check(!g_devMode, "dev: Esc stops grabbing");
    // any grabs goochie dropped in uploads/ get reported for updating the assets
    std::vector<DirEntry> up; platListDir("uploads", up); int nrep = 0;
    for (auto& e : up) if (!e.dir && fileExt(e.name) == "ggp") { std::string b = e.name.substr(0, e.name.size() - 4); if (devReport("uploads/" + e.name, "test_results/uiedit_" + b)) { LOG("dev: reported uploads/%s", e.name.c_str()); nrep++; } }
    LOG("dev: %d grabs in uploads/", nrep);
    docNew(400, 300, HEX(0xFFFFFF)); afterDocChange(); g_devSaveName.clear();
}
// the later tests (the custom artwork that used to run here is in artwork.h, outside the app)
static void achievementTests() {
    // goochie: achievements in the menu bar, light yellow "Achievement unlocked!" popups, 1-bit icons
    AchStats keep = g_achS; g_achS = AchStats(); g_achQueue.clear(); g_achShowStart = 0; g_achPopups = true;
    auto& L = achList();
    bool oneBit = true; std::set<std::string> ids; bool uniq = true;
    for (auto& a : L) { if (!ids.insert(a.id).second) uniq = false; for (auto& r : a.icon) { if (r.size() != 16) oneBit = false; for (char c : r) if (c != '#' && c != '.') oneBit = false; } }
    check(oneBit, fmt("achievements: all %d icons are 16x16 and 1 bit", (int)L.size()).c_str());
    check(uniq && L.size() >= 25, "achievements: at least 25, every id different");
    int am = -1; for (int i = 0; i < NMENU; i++) if (g_menu[i].id == M_ACH) am = i;
    check(am >= 0 && g_menu[am].r.x1 < LY.capMin.x0, "achievements: Achievements sits in the menu bar");
    // a bomb press unlocks Kaboom (and First Mark) and shows the popup over the canvas
    int kt = g_tool; g_tool = T_BOMB; toolDown(0, g_doc.w / 2.f, g_doc.h / 2.f, false); toolUp(0, g_doc.w / 2.f, g_doc.h / 2.f); g_tool = kt;
    frames(2);
    check(g_achS.got.count("bomb1") && g_achS.got.count("first"), "achievements: setting off the bomb unlocks Kaboom");
    IRect pr = achPopupRect(); bool yellow = !g_achQueue.empty() && g_ui[(size_t)(pr.y0 + 3) * UW + pr.x1 - 4] == HEX(0xFFFFE1);
    shotPng("60_achievement_popup.png");
    check(yellow, "achievements: the unlock popup has the help popups' light yellow");
    // 16 colours unlocks the first colour tier, 15 doesn't
    for (int i = 0; i < 15; i++) g_achS.cols.insert((u32)i * 999); achCheck();
    bool not15 = !g_achS.got.count("cols16"); g_achS.cols.insert(0xABCDEF); achCheck();
    check(not15 && g_achS.got.count("cols16") && !g_achS.got.count("cols32"), "achievements: 16 colours unlocks Crayon Box, not before");
    // every tool button pressed unlocks Jack of All Trades
    for (auto& b : toolButtons()) g_achS.tools.insert(b.tool * 4 + (b.mode < 0 ? 0 : b.mode)); achCheck();
    check(g_achS.got.count("alltools") > 0, fmt("achievements: every tool (%d buttons) unlocks Jack of All Trades", (int)toolButtons().size()).c_str());
    // popups queue up one at a time and go away
    int queued = (int)g_achQueue.size();
    g_achShowStart = g_now - ACH_SHOW - 1; frames(1);
    check(queued >= 3 && (int)g_achQueue.size() == queued - 1, fmt("achievements: popups wait their turn (%d queued)", queued).c_str());
    // saved and read back
    std::string kc = g_cfgPath; g_cfgPath = "test_results/ach.ini"; saveConfig();
    AchStats before = g_achS; g_achS = AchStats(); loadConfig();
    check(g_achS.got == before.got && g_achS.cols == before.cols && g_achS.tools == before.tools && g_achS.n == before.n, "achievements: kept in the settings file");
    g_cfgPath = kc;
    // goochie: Options can pause tracking: unticked, a bomb press counts nothing and unlocks nothing
    {
        runMenu(M_OPTIONS); frames(1); OptionsDialog* od = dynamic_cast<OptionsDialog*>(topDialog());
        bool off = false, still = false, back = false;
        if (od) {
            uiClick(od->cAch()); off = !g_achTrack;
            shotPng("62_options_achievements.png");
            int b0 = achN("bombs"); size_t g0 = g_achS.got.size();
            int kt2 = g_tool; g_tool = T_BOMB; toolDown(0, 5, 5, false); toolUp(0, 5, 5); g_tool = kt2; frames(1);
            still = achN("bombs") == b0 && g_achS.got.size() == g0;
            uiClick(od->cAch()); back = g_achTrack;
        }
        while (topDialog()) { appKey(K_ESC, true, 0); frames(1); }
        check(off && still && back, "achievements: unticking Track achievements in Options pauses counting, ticking resumes");
    }
    // the list
    g_achQueue.clear(); g_achShowStart = 0;
    runMenu(M_ACH); frames(2); AchDialog* ad = dynamic_cast<AchDialog*>(topDialog());
    shotPng("61_achievements.png");
    check(ad != nullptr, "achievements: the menu opens the list");
    while (topDialog()) { appKey(K_ESC, true, 0); frames(1); }
    g_achS = keep; g_achPopups = false;
}
// goochie: "rotate a selection by grabbing outside of it and moving up and down"
static void selRotateTest() {
    docNew(200, 200, HEX(0xFFFFFF)); afterDocChange(); frames(1);
    Layer& L = *g_doc.layers[g_doc.active]; const u32 RED = HEX(0xFF0000);
    for (int y = 90; y < 110; y++) for (int x = 40; x < 160; x++) L.col[(size_t)y * 200 + x] = RED;
    layerTouch(L, mkRect(0, 0, 200, 200)); frames(1);
    g_tool = T_RECTSEL; selSetBox(40, 90, 120, 20); std::fill(g_sel.m.begin(), g_sel.m.end(), (u8)255); selBuildEdges(); frames(1);
    float per = g_scale / g_zoom;   // canvas px per screen px
    float gy = 110 + 8 * per;       // just under the box: the rotate band
    bool zone = selRotateZone(100, gy) && !selRotateZone(100, 110 + 60 * per) && !selRotateZone(100, 100);
    drag({ 100, gy, 100, gy + 60 * per, 100, gy + 120 * per, 100, gy + 180 * per });   // 180 px down = 90 degrees clockwise
    frames(1);
    bool tall = abs(g_sel.w - 20) <= 2 && abs(g_sel.h - 120) <= 2;
    selCommit(); frames(1);
    auto at = [&](int x, int y) { return g_doc.layers[g_doc.active]->col[(size_t)y * 200 + x]; };
    bool turned = at(100, 45) == RED && at(100, 155) == RED && at(45, 100) != RED && at(155, 100) != RED;
    shotPng("63_rotate_selection.png");
    check(zone, "rotate selection: the band just outside the selection rotates, inside and far away don't");
    check(tall && turned, fmt("rotate selection: dragging 180 px down turns a 120x20 bar upright (%dx%d)", g_sel.w, g_sel.h).c_str());
    cmdUndo(); frames(1);
    check(at(45, 100) == RED && at(100, 45) != RED, "rotate selection: one undo puts it back");
    // turning it back and forth many times doesn't smear it (always from the first lift)
    selSetBox(40, 90, 120, 20); std::fill(g_sel.m.begin(), g_sel.m.end(), (u8)255); selBuildEdges();
    for (int i = 0; i < 6; i++) { float g = (float)(g_sel.y + g_sel.h) + 8 * per; drag({ 100, g, 100, g + 70 * per }); }   /* 6 x 35 degrees, grabbed under the box as it is now */
    float back = (float)(g_sel.y + g_sel.h) + 8 * per;   // and the whole way back in one go
    drag({ 100, back, 100, back - 420 * per });
    int redN = 0; for (u32 c : g_doc.layers[g_doc.active]->col) if (c == RED) redN++;
    float endDeg = g_selRot.ang * 180.f / 3.14159265f;
    selCommit();
    /* the drags go through whole screen pixels, so it can end a fraction of a degree off zero */
    check(fabsf(endDeg) < 1.f && abs(redN - 120 * 20) <= 40 && at(45, 100) == RED && at(100, 45) != RED, fmt("rotate selection: 210 degrees and back is the same bar (%d of 2400 red px, ends at %.2f deg)", redN, endDeg).c_str());
    // goochie: "rotate by 1deg steps": a 7 px drag gives a whole number of degrees (3 or 4), never 3.5
    selSetBox(40, 90, 120, 20); std::fill(g_sel.m.begin(), g_sel.m.end(), (u8)255); selBuildEdges();
    { float g = (float)(g_sel.y + g_sel.h) + 8 * per; drag({ 100, g, 100, g + 7 * per }); }
    float d7 = g_selRot.ang * 180.f / 3.14159265f;
    check(fabsf(d7 - roundf(d7)) < 1e-3f && fabsf(d7) >= 3 && fabsf(d7) <= 4, fmt("rotate selection: turns in whole 1 degree steps (%.3f deg)", d7).c_str());
    selCommit();
    g_tool = T_PENCIL; deselect();
}
// goochie: floating balloons that bob (each its own phase), stay, go into GIFs, and pop on laser / fire / bomb / car
static void balloonTests() {
    docNew(320, 240, HEX(0xF4F0E0)); afterDocChange(); frames(1);
    setTool(T_BALLOON); g_balloonSize = 40;
    const u32 cols[4] = { HEX(0xE02030), HEX(0x2060E0), HEX(0x20B040), HEX(0xF0C020) };
    const float px[4] = { 50, 120, 190, 260 };
    for (int i = 0; i < 4; i++) { g_fg = cols[i]; toolDown(0, px[i], 70, false); toolUp(0, px[i], 70); }
    frames(2); shotPng("64_balloons.png");
    bool four = g_doc.balloons.size() == 4 && g_undo.size() == 4 && g_undo.back().what == "Balloon";
    std::set<int> ph; for (auto& b : g_doc.balloons) ph.insert((int)(b.phase * 100000));
    check(four && ph.size() == 4, "balloons: each click ties one on (its own undo step), each at its own bob phase");
    // they bob, out of step, and a whole loop later they're back where they were (so GIFs loop)
    std::vector<u32> a, b, c; flatten(g_doc, a, 0.f); flatten(g_doc, b, FX_LOOP / 4.f); flatten(g_doc, c, (float)FX_LOOP);
    float y0[4], y1[4]; for (int i = 0; i < 4; i++) { float x; balloonCenter(g_doc.balloons[i], 0.f, x, y0[i]); balloonCenter(g_doc.balloons[i], FX_LOOP / 4.f, x, y1[i]); }
    int reds = 0; for (u32 p : a) if (CR(p) > 80 && CG(p) < CR(p) / 3 && CB(p) < CR(p) / 2) reds++;
    bool moved = a != b, loops = a == c, offset = fabsf((y1[0] - y0[0]) - (y1[1] - y0[1])) > 0.5f || fabsf((y1[0] - y0[0]) - (y1[2] - y0[2])) > 0.5f;
    check(reds > 300 && moved && loops && offset && docAnimated(g_doc), fmt("balloons: in the saved picture (%d red px), bobbing out of step, back in place after one loop", reds).c_str());
    // .ggp keeps them; the GIF animates them
    std::vector<u8> gg; ggpEncode(g_doc, gg); Doc back; std::string err; bool rt = ggpDecode(gg, back, err) && back.balloons.size() == 4 && !memcmp(back.balloons.data(), g_doc.balloons.data(), 4 * sizeof(Balloon));
    std::string e2; remove("test_results/balloons.gif"); bool gs = saveImageFile("test_results/balloons.gif", g_doc, 0.f, e2);
    std::vector<u8> gb; int GW = 0, GH = 0; std::vector<std::vector<u32>> fr; std::vector<int> dl;
    bool gifOk = gs && readFile("test_results/balloons.gif", gb) && gifDecodeTest(gb, GW, GH, fr, dl) && fr.size() > 10 && fr[0] != fr[fr.size() / 4];
    check(rt, "balloons: saved in the .ggp and read back");
    check(gifOk, fmt("balloons: the GIF has them bobbing (%d frames)", (int)fr.size()).c_str());
    // popping: the bomb, the laser, the torch, the drift car each pop the one they touch
    auto centre = [&](int i, float& x, float& y) { balloonCenter(g_doc.balloons[i], (float)g_fxTime, x, y); };
    size_t undos = g_undo.size(); float bx, by;
    centre(0, bx, by); g_bombSize = 40; bombAt(bx, by); for (int i = 0; i < 4 && !g_bombs.empty(); i++) bombsUpdate(1.0);
    bool bombed = g_doc.balloons.size() == 3;
    centre(0, bx, by); setTool(T_LASER); toolDown(0, bx, by + 100, false); laserMove(bx, by + 60, false); toolUp(0, bx, by + 60);   /* straight up: only this one, popped on release */
    bool lasered = g_doc.balloons.size() == 2;
    centre(0, bx, by); setTool(T_FIRE); g_fireMode = 0; TS.btn = 0; fireDown(0, bx, by); balloonsHazards(); TS.btn = -1; actEnd();
    bool burnt = g_doc.balloons.size() == 1;
    centre(0, bx, by); setTool(T_DRIFT); g_car = DriftCar(); g_car.placed = true; g_car.held = true; g_car.x = bx; g_car.y = by; balloonsHazards(); g_car = DriftCar();
    bool run = g_doc.balloons.empty();
    frames(1); shotPng("64_balloons_popped.png");
    check(bombed && lasered && burnt && run, fmt("balloons: popped by the bomb %d, laser %d, fire %d, drift car %d", bombed, lasered, burnt, run).c_str());
    int pops = 0; for (size_t i = undos; i < g_undo.size(); i++) if (g_undo[i].what.rfind("Pop", 0) == 0) pops++;
    while (g_undo.size() > undos) cmdUndo();
    check(pops == 4 && g_doc.balloons.size() == 4, fmt("balloons: each pop is an undo step (%d), undo brings them back", pops).c_str());
    // the picture's flips / turns / scaling carry them along
    Balloon b0 = g_doc.balloons[0]; docFlip(true); bool flip = fabsf(g_doc.balloons[0].x - (320 - b0.x)) < .01f; docFlip(true);
    docRotate(true); bool turn = fabsf(g_doc.balloons[0].x - (240 - b0.y)) < .01f && fabsf(g_doc.balloons[0].y - b0.x) < .01f; docRotate(false);
    docScale(640, 480); bool big = fabsf(g_doc.balloons[0].x - b0.x * 2) < .01f && fabsf(g_doc.balloons[0].r - b0.r * 2) < .01f; cmdUndo();
    check(flip && turn && big && fabsf(g_doc.balloons[0].x - b0.x) < .01f && fabsf(g_doc.balloons[0].y - b0.y) < .01f, "balloons: flip, rotate and scale carry them along");
    // flames dragged clean across one between two frames still pop it
    centre(1, bx, by); setTool(T_FIRE); g_fireMode = 1; balloonsHazards();
    fireDown(0, bx, by + 90); TS.btn = 0; balloonsHazards(); size_t n0 = g_doc.balloons.size();
    fireMove(bx, by - 65); balloonsHazards(); TS.btn = -1; actEnd();
    check(n0 == 4 && g_doc.balloons.size() == 3, "balloons: a fast drag doesn't jump over one");
    g_fireMode = 0;
    // goochie: "make the balloons respect the shader and patterns"
    {
        docNew(480, 240, HEX(0x9FD4F0)); afterDocChange(); g_undo.clear(); setTool(T_BALLOON); g_balloonSize = 60; g_pattern = 0; g_fx = 0; g_fxScale = 1;
        struct Row { int pat, fx, scale; u32 fg, bg; };
        const Row rows[10] = { { 0, 1, 1, HEX(0xFF2090), HEX(0xFFFFFF) }, { 31, 0, 2, HEX(0xE02030), HEX(0xFFFFFF) }, { 27, 0, 2, HEX(0x2060E0), HEX(0xFFE040) }, { 0, 69, 1, HEX(0x20B040), HEX(0xFFFFFF) }, { 20, 0, 2, HEX(0x202020), 0 },
                               { 0, 44, 1, HEX(0xFFC020), HEX(0xFFFFFF) }, { 28, 98, 1, HEX(0xFF30A0), HEX(0xFFFFFF) }, { 49, 5, 2, HEX(0xFFC020), HEX(0x602090) }, { 0, 38, 1, HEX(0xFFFFFF), HEX(0xFFFFFF) }, { 0, 0, 1, HEX(0xE02030), HEX(0xFFFFFF) } };
        for (int k = 0; k < 10; k++) {
            g_pattern = rows[k].pat; g_fx = rows[k].fx; g_fxScale = rows[k].scale; g_fg = rows[k].fg; g_bg = rows[k].bg;
            float x = 48.f + (k % 5) * 96, y = 50.f + (k / 5) * 105; toolDown(0, x, y, false); toolUp(0, x, y);
        }
        g_pattern = 0; g_fx = 0; g_fxScale = 1; g_bg = HEX(0xFFFFFF);
        std::string got; bool painted = g_doc.balloons.size() == 10;
        for (int k = 0; k < 10 && painted; k++) {   // how many different rubber colours each one has, over the loop
            std::set<u32> cs; const Balloon& b = g_doc.balloons[k];
            for (int f = 0; f < 4; f++) for (int y = -20; y < 20; y++) for (int x = -20; x < 20; x++) cs.insert(balloonPaint(b, x, y, f * 0.7f));
            got += fmt(" %d", (int)cs.size()); if (k == 9 ? cs.size() != 1 : cs.size() < 2) painted = false;
        }
        check(painted, fmt("balloons: they take the pattern and shader, a plain one stays plain (colors each:%s)", got.c_str()).c_str());
        std::vector<u32> p0, p1; flatten(g_doc, p0, 0.3f); flatten(g_doc, p1, 0.3f + (float)FX_LOOP);
        float gx, gy; balloonCenter(g_doc.balloons[4], 0.3f, gx, gy); int see = 0; for (int y = -20; y < 20; y++) for (int x = -20; x < 20; x++) if (p0[(size_t)((int)gy + y) * 480 + (int)gx + x] == HEX(0x9FD4F0)) see++;
        check(see > 300, fmt("balloons: see-through pattern gaps show the picture behind (%d px)", see).c_str());
        check(p0 == p1, "balloons: patterned and shaded ones loop too");
        std::vector<u8> g2; ggpEncode(g_doc, g2); Doc b2; std::string e3; bool ok = ggpDecode(g2, b2, e3); std::vector<u32> p2; if (ok) flatten(b2, p2, 0.3f); check(ok && p2 == p0, "balloons: their paint is kept in the .ggp");
        appMouseMove(g_shotW - 4, g_shotH - 4); frames(1); shotPng("67_balloon_paints_app.png");
        shotCrop("67_balloon_paints.png", cxToUI(0) * g_scale, cyToUI(0) * g_scale, (cxToUI(480) - cxToUI(0)) * g_scale, (cyToUI(240) - cyToUI(0)) * g_scale, 2);
        remove("test_results/balloon_paints.gif"); saveImageFile("test_results/balloon_paints.gif", g_doc, 0.f, e3);
        g_balloonSize = 40;
    }
    // goochie: "make it so the paintballs splatter on the balloons properly"
    {
        const u32 BG = HEX(0x9FD4F0), PINK = HEX(0xF0208C); docNew(480, 300, BG); afterDocChange(); g_undo.clear(); setTool(T_BALLOON); g_balloonSize = 100; g_bg = HEX(0xFFFFFF);
        const u32 cols[3] = { HEX(0xF0C020), HEX(0x2060E0), HEX(0xF4F4F4) }; const float bxs[3] = { 80, 240, 400 };
        for (int k = 0; k < 3; k++) { g_fg = cols[k]; if (k == 1) { g_pattern = 27; g_fxScale = 2; } toolDown(0, bxs[k], 90, false); toolUp(0, bxs[k], 90); g_pattern = 0; g_fxScale = 1; }
        setTool(T_PAINTBALL); g_pbMode = 0; g_pbSize = 44; g_fx = 0; g_fg = PINK;
        auto shoot = [&](float x, float y) { toolDown(0, x, y, false); toolUp(0, x, y); for (int n = 0; n < 900 && pbMine(); n++) pbFrame(1.0 / 60); };
        std::vector<u32> clean = activeLayer().col, f0, f1, f2; flatten(g_doc, f0, 0.f);
        float cx, cy; balloonCenter(g_doc.balloons[0], (float)g_fxTime, cx, cy); size_t u0 = g_undo.size();
        shoot(cx, cy);
        int inside = 0, stuck = 0; const Balloon& b = g_doc.balloons[0];
        for (int y = 0; y < 300; y++) for (int x = 0; x < 480; x++) if (activeLayer().col[(size_t)y * 480 + x] != clean[(size_t)y * 480 + x]) { float u = (x + .5f - cx) / b.r, v = (y + .5f - cy) / (b.r * 1.18f); if (u * u + v * v < 0.98f) inside++; }
        if (b.skin) for (u32 c : b.skin->col) if (c == PINK) stuck++;
        check(stuck > 1000 && !inside, fmt("balloons: a paintball sticks to the balloon it hits (%d px), nothing lands on the picture behind it (%d)", stuck, inside).c_str());
        // the paint goes where the balloon goes: the middle is pink at every moment of the bob
        bool rides = true; for (int k = 0; k < 8; k++) { float t = k * (float)FX_LOOP / 8, x, y; balloonCenter(b, t, x, y); u32 c = balloonPx(b, t, floorf(x) + .5f, floorf(y) + .5f); if (CR(c) < 180 || CG(c) > 90) rides = false; }
        check(rides, "balloons: the splat bobs along with it");
        flatten(g_doc, f1, 0.f); bool one = g_undo.size() == u0 + 1 && g_undo.back().what == "Paintball"; cmdUndo(); flatten(g_doc, f2, 0.f); bool back = f2 == f0; cmdRedo(); flatten(g_doc, f2, 0.f);
        check(one && back && f2 == f1, "balloons: a hit is one undo step, undo wipes it off and redo puts it back");
        // more shots: another colour and a shader on top, one on the patterned balloon, one half on the rim, one that misses
        g_fg = HEX(0x20C040); shoot(cx + 22, cy - 24); balloonCenter(g_doc.balloons[1], (float)g_fxTime, cx, cy); g_fg = HEX(0xFF5010); shoot(cx - 8, cy - 6);
        balloonCenter(g_doc.balloons[2], (float)g_fxTime, cx, cy); g_fx = 1; g_fg = HEX(0xFF2090); shoot(cx, cy - 10); g_fx = 0; g_fg = HEX(0x7020C0); shoot(cx - 48, cy + 10);
        int behind = 0; for (size_t i = 0; i < clean.size(); i++) if (activeLayer().col[i] == HEX(0x7020C0)) behind++;
        int rim = 0; if (g_doc.balloons[2].skin) for (u32 c : g_doc.balloons[2].skin->col) if (c == HEX(0x7020C0)) rim++;
        check(behind > 200 && rim > 200, fmt("balloons: a shot at the rim lands on both the balloon (%d px) and the picture (%d px)", rim, behind).c_str());
        g_fg = HEX(0x20A0A0); shoot(160, 240);
        bool loopsAll = true; for (int k = 0; k < 24; k++) { flatten(g_doc, f0, k * 0.17f); flatten(g_doc, f1, k * 0.17f + (float)FX_LOOP);
            const float t = k * 0.17f; int onB = 0, behindB = 0, worst = 0;
            for (auto& q : g_doc.balloons) { IRect r = balloonBox(q); for (int y = r.y0; y < r.y1; y++) for (int x = r.x0; x < r.x1; x++) if (balloonPx(q, t, x + .5f, y + .5f) != balloonPx(q, t + (float)FX_LOOP, x + .5f, y + .5f)) onB++; }
            for (size_t i = 0; i < f0.size(); i++) if (f0[i] != f1[i]) { behindB++; worst = tmax(worst, colorDist(f0[i], f1[i])); }
            if (onB || behindB) LOG("balloon loop: t %.2f: %d balloon px differ, %d px of the whole picture, by at most %d of 255", t, onB, behindB, worst);
            if (onB || worst > 1) loopsAll = false; }   // (shader paint on the picture itself may round one step differently, as the "loop:" test above allows)
        check(loopsAll, "balloons: every moment of the bob is exactly the same one loop later");
        flatten(g_doc, f0, 0.7f); f1 = f0; { std::vector<u32> l; flatten(g_doc, l, 0.7f + (float)FX_LOOP); for (size_t i = 0; i < l.size(); i++) if (colorDist(l[i], f0[i]) > 1) f1[i] = l[i]; }
        std::vector<u8> g5; ggpEncode(g_doc, g5); Doc b5; std::string e5; bool ok = ggpDecode(g5, b5, e5); if (ok) flatten(b5, f2, 0.7f);
        check(f0 == f1 && ok && f2 == f0, "balloons: splattered ones loop and are kept in the .ggp");
        docFlip(true); docFlip(true); flatten(g_doc, f2, 0.7f); check(f2 == f0, "balloons: flipping twice leaves the splats as they were"); cmdUndo(); cmdUndo();
        docScale(960, 600); { const Balloon& s = g_doc.balloons[0]; size_t i; check(skinSpot(s, 0, 0, i), "balloons: the splats grow with the picture"); } cmdUndo();
        appMouseMove(g_shotW - 4, g_shotH - 4); frames(1); shotPng("68_balloon_splats_app.png");
        // goochie: "spawning a lot of balloons, esp with shaders kill perf kinda hard". The GPU draws them now: same look as the saved picture...
        auto agree = [&](const char* shot) {
            appMouseMove(g_shotW - 4, g_shotH - 4); frames(1); g_parts.clear(); shotPng(shot); float t = g_ubo.view[3]; std::vector<u32> cpu; flatten(g_doc, cpu, t);
            int n = 0, off = 0, worst = 0;
            BalloonTiles T; balloonTiles(g_doc, t, T);
            for (int sy = 0; sy < g_shotH; sy++) for (int sx = 0; sx < g_shotW; sx++) {   // which picture pixel each screen pixel shows, at any zoom
                if (!LY.view.has(sx / g_scale, sy / g_scale)) continue;
                int x = (int)floorf((sx + .5f - originX()) / g_zoom), y = (int)floorf((sy + .5f - originY()) / g_zoom); if (x < 0 || y < 0 || x >= g_doc.w || y >= g_doc.h) continue;
                if (CA(g_ui[(size_t)(sy / g_scale) * UW + (size_t)(sx / g_scale)])) continue;   // something of the UI is over it
                bool on = false; size_t c = (size_t)(y / T.ts) * T.tx + x / T.ts; for (u32 j = T.list[c]; j < T.list[c + 1] && !on; j++) on = balloonPx(g_doc.balloons[T.list[j]], t, x + .5f, y + .5f) != 0;
                if (!on) continue;
                int e = colorDist(withA(g_shotPixels[(size_t)sy * g_shotW + sx], 255), cpu[(size_t)y * g_doc.w + x]); n++; if (e > 6) off++; worst = tmax(worst, e);
            }
            check(n > 5000 && off * 200 < n, fmt("balloons: the screen and the saved picture agree (%s: %d px, %d off by more than 6, worst %d)", shot, n, off, worst).c_str());
        };
        agree("68_balloon_gpu.png");
        {   // ... and a full house of big shaded, patterned and splattered ones costs next to nothing
            Doc keepDoc = g_doc; auto keepUndo = g_undo;
            std::vector<SkinP> sk; for (auto& q : g_doc.balloons) if (q.skin) sk.push_back(q.skin);
            docNew(1000, 640, BG); afterDocChange(); frames(3); double e0 = platTime(); for (int i = 0; i < 60; i++) appUpdate(); double empty = (platTime() - e0) / 60;
            e0 = platTime(); frames(60); double emptyF = (platTime() - e0) / 60;
            for (int i = 0; i < MAX_BALLOONS; i++) {
                Balloon q = {}; q.x = rndf() * 1000; q.y = rndf() * 600; q.r = 50; q.phase = rndf() * 6.28f; q.col = hsv2rgbU(rndf(), 0.8f, 1.f); q.col2 = i % 9 ? HEX(0xFFFFFF) : 0; q.seed = (u32)i * 77;
                q.paint = (u32)(1 + i % FX_COUNT) | (u32)(i % 3 ? 0 : i % 96) << 8 | (u32)(i % 2) << 16; if (i % 5 == 0) { q.skin = sk[i / 5 % sk.size()]; q.r = q.skin->r; }
                g_doc.balloons.push_back(q);
            }
            frames(3); e0 = platTime(); for (int i = 0; i < 60; i++) { appUpdate(); BalloonTiles T; balloonTiles(g_doc, (float)g_fxTime, T); } double full = (platTime() - e0) / 60;
            e0 = platTime(); frames(60); double fullF = (platTime() - e0) / 60;
            // the old way: every pixel of every balloon on the CPU, back to front
            e0 = platTime(); u32 sum = 0; for (int f = 0; f < 3; f++) for (auto& q : g_doc.balloons) { IRect r = balloonBox(q).clipped(g_doc.w, g_doc.h); for (int y = r.y0; y < r.y1; y++) for (int x = r.x0; x < r.x1; x++) sum += balloonPx(q, f * 0.1f, x + .5f, y + .5f); }
            double old = (platTime() - e0) / 3; std::vector<u32> ex; e0 = platTime(); flatten(g_doc, ex, 0.f); double exT = platTime() - e0;
            LOG("balloons: %d of them: CPU per frame %.2f ms (%.2f with none), the old way added %.0f ms [%u]; whole frame %.1f ms (%.1f with none, vsync included); one export frame %.0f ms",
                MAX_BALLOONS, full * 1000, empty * 1000, old * 1000, sum & 1, fullF * 1000, emptyF * 1000, exT * 1000);
            check((full - empty) * 20 < old, "balloons: a full house costs the CPU less than a 20th of what it did");
            agree("69_balloon_full_house.png");
            // the tiles miss nothing: the same picture as drawing every balloon in full, back to front
            std::vector<u32> a1, b1; flatten(g_doc, a1, 1.3f); { Doc bare = g_doc; bare.balloons.clear(); flatten(bare, b1, 1.3f); }
            for (auto& q : g_doc.balloons) { IRect r = balloonBox(q).clipped(g_doc.w, g_doc.h); for (int y = r.y0; y < r.y1; y++) for (int x = r.x0; x < r.x1; x++) { u32 c = balloonPx(q, 1.3f, x + .5f, y + .5f); if (c) b1[(size_t)y * g_doc.w + x] = c; } }
            check(a1 == b1, "balloons: the tiles don't lose a pixel");
            g_doc = keepDoc; g_undo = keepUndo; for (auto& l : g_doc.layers) { l->gpuSlot = -1; l->gpuDirty = mkRect(0, 0, g_doc.w, g_doc.h); } afterDocChange(); frames(2);
        }
        saveImageFile("test_results/68_balloon_splats.png", g_doc, 0.f, e5); remove("test_results/balloon_splats.gif"); saveImageFile("test_results/balloon_splats.gif", g_doc, 0.f, e5);
        // goochie: "lightning draws behind balloons if you lay it down, make sure that every new tool use is drawn in front of what's already on the canvas"
        {
            const u32 RED = HEX(0xE02030), BLUE = HEX(0x2040D0); g_fx = 0; g_pattern = 0; g_fxScale = 1;
            auto balloonAt = [&](float x, float y, u32 c, int size) { int t = g_tool; setTool(T_BALLOON); g_balloonSize = size; u32 k = g_fg; g_fg = c; toolDown(0, x, y, false); toolUp(0, x, y); g_fg = k; setTool(t); };
            auto drag = [&](float x0, float y0, float x1, float y1) { toolDown(0, x0, y0, false); for (int k = 1; k <= 12; k++) toolMove(x0 + (x1 - x0) * k / 12, y0 + (y1 - y0) * k / 12); toolUp(0, x1, y1); finishPending(); };
            // how many pixels of the balloon in the middle something else shows on
            auto over = [&](const std::vector<u32>& f, float t) { int n = 0; const Balloon& q = g_doc.balloons.back(); IRect r = balloonBox(q).clipped(g_doc.w, g_doc.h); for (int y = r.y0; y < r.y1; y++) for (int x = r.x0; x < r.x1; x++) { u32 c = balloonPx(q, t, x + .5f, y + .5f); if (c && f[(size_t)y * g_doc.w + x] != c) n++; } return n; };
            struct Try { const char* name; int tool; int least; };
            const Try tries[] = { { "pencil", T_PENCIL, 40 }, { "brush", T_BRUSH, 500 }, { "calligraphy", T_CALLIG, 100 }, { "marker", T_MARKER, 300 }, { "line", T_LINE, 200 }, { "rectangle", T_RECT, 300 }, { "gradient", T_GRADIENT, 3000 },
                                  { "lightning", T_LIGHTNING, 300 }, { "neon", T_NEON, 500 }, { "red arrow", T_ARROW, 100 }, { "wire", T_WIRE, 60 }, { "god rays", T_RAYS, 500 }, { "eyes", T_EYES, 100 }, { "grass", T_GRASS, 60 }, { "fill", T_FILL, 3000 } };
            const int brush0 = g_brushSize, line0 = g_lineWidth; g_brushSize = 24; g_lineWidth = 8; std::string bad, got; std::vector<u32> f0, f1, f2, f3;
            for (auto& k : tries) {
                docNew(300, 220, HEX(0xF4F0E0)); afterDocChange(); g_undo.clear(); g_redo.clear(); g_fg = BLUE; g_bg = HEX(0xFFFFFF);
                balloonAt(150, 100, RED, 120); flatten(g_doc, f0, 0.4f); setTool(k.tool);
                if (k.tool == T_RECT) drag(120, 70, 180, 130); else if (k.tool == T_FILL || k.tool == T_RAYS) { toolDown(0, 150, 100, false); toolUp(0, 150, 100); } else drag(60, 104, 240, 96);
                frames(1); int n = 0; for (int q = 0; q < 16; q++) { flatten(g_doc, f1, q / 8.f + 0.03f); n = tmax(n, over(f1, q / 8.f + 0.03f)); }   // lightning only shows when it flashes
                size_t steps = g_undo.size(); flatten(g_doc, f1, 0.4f); int was = over(f0, 0.4f); got += fmt(" %s %d", k.name, n);
                if (was || n < k.least) bad += fmt(" %s(%d px)", k.name, n);
                while (g_undo.size() > 1) cmdUndo(); flatten(g_doc, f2, 0.4f); if (f2 != f0) bad += fmt(" %s(undo)", k.name);
                while (!g_redo.empty()) cmdRedo(); flatten(g_doc, f2, 0.4f); if (f2 != f1 || g_undo.size() != steps) bad += fmt(" %s(redo)", k.name);
                std::vector<u8> gg; ggpEncode(g_doc, gg); Doc bk; std::string er; if (ggpDecode(gg, bk, er)) { for (auto& l : bk.layers) l->grass = k.tool == T_GRASS;   /* (the upload to the graphics card finds this out) */ flatten(bk, f3, 0.4f); } else f3.clear(); if (f3 != f1) bad += fmt(" %s(ggp)", k.name);
                docFlip(true); docFlip(true); frames(1); flatten(g_doc, f3, 0.4f); if (f3 != f1) bad += fmt(" %s(flip)", k.name); cmdUndo(); cmdUndo();
                if (k.tool == T_LIGHTNING) g_fxTime = 1.0 - (g_btSeed & 7) * 0.125 + 0.1;
                agree(k.tool == T_LIGHTNING ? "70_front_lightning.png" : "70_front_other.png");
                balloonAt(150, 100, HEX(0x20B040), 120); flatten(g_doc, f3, 0.4f); if (over(f3, 0.4f)) bad += fmt(" %s(a newer balloon isn't in front)", k.name);
            }
            check(bad.empty(), fmt("front: what you paint goes in front of the balloons, a balloon placed later in front of that:%s%s%s", got.c_str(), bad.empty() ? "" : "; WRONG:", bad.c_str()).c_str());
            // paint of the picture's own colour counts too, the eraser leaves the balloon, a dragged selection goes over it
            docNew(300, 220, HEX(0xFFFFFF)); afterDocChange(); g_undo.clear(); g_redo.clear(); balloonAt(150, 100, RED, 120); flatten(g_doc, f0, 0.4f);
            setTool(T_BRUSH); g_fg = HEX(0xFFFFFF); drag(60, 100, 240, 100); flatten(g_doc, f1, 0.4f); const int white = over(f1, 0.4f); const bool step = g_undo.size() == 2; cmdUndo(); flatten(g_doc, f2, 0.4f);
            check(white > 1500 && step && f2 == f0, fmt("front: white on white still covers the balloon (%d px), undo brings it back", white).c_str());
            setTool(T_ERASER); drag(60, 100, 240, 100); flatten(g_doc, f1, 0.4f); check(!over(f1, 0.4f), "front: the eraser leaves the balloon alone"); cmdUndo();
            selPasteFloat(std::vector<u32>(40 * 40, BLUE), std::vector<u32>(40 * 40, 0), 40, 40, 5, 5); selMoveTo(130, 80); flatten(g_doc, f1, 0.4f); const int held = over(f1, 0.4f); selMoveTo(5, 5); flatten(g_doc, f1, 0.4f); const int away = over(f1, 0.4f); selMoveTo(130, 80); selCommit(); flatten(g_doc, f1, 0.4f); const int put = over(f1, 0.4f); deselect(); cmdUndo(); flatten(g_doc, f2, 0.4f);
            check(held == 1600 && !away && put == 1600 && f2 == f0, fmt("front: a pasted piece goes over the balloon while it's held (%d px) and once it's put down (%d px)", held, put).c_str());
            // a picture to look at
            docNew(480, 300, HEX(0x283048)); afterDocChange(); g_undo.clear(); g_redo.clear(); const u32 bc[4] = { RED, HEX(0xF0C020), HEX(0x20B040), HEX(0x30A0F0) };
            for (int k = 0; k < 4; k++) balloonAt(70.f + k * 112, 90, bc[k], 90);
            g_fg = HEX(0x80C0FF); setTool(T_LIGHTNING); drag(10, 60, 470, 110); g_fg = HEX(0xFF40A0); setTool(T_NEON); drag(20, 130, 230, 60); g_fg = HEX(0xFFFFFF); setTool(T_BRUSH); drag(270, 60, 450, 125);
            balloonAt(390, 160, HEX(0xF07020), 80); setTool(T_PENCIL); g_fxTime = 1.0 - (g_btSeed & 7) * 0.125 + 0.1; agree("71_front_app.png");
            shotCrop("71_front.png", cxToUI(0) * g_scale, cyToUI(0) * g_scale, (cxToUI(480) - cxToUI(0)) * g_scale, (cyToUI(300) - cyToUI(0)) * g_scale, 2);
            g_brushSize = brush0; g_lineWidth = line0;
        }
        g_balloonSize = 40; g_pbMode = 1; g_pbSize = 40;
    }
    setTool(T_PENCIL); g_fg = HEX(0x000000);
}
// goochie: "a neon sign drawing tool, should have subtle animation"
static void neonTests() {
    const int W = 480, H = 320;
    docNew(W, H, HEX(0x1A1420)); afterDocChange(); frames(1);
    Layer& L = *g_doc.layers[g_doc.active];
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {   // a brick wall at night
        int row = y / 14, bx = (x + (row & 1) * 16) % 32; bool mortar = y % 14 < 2 || bx < 2; int k = (int)(fxs::hash21(fxs::vec2((float)((x + (row & 1) * 16) / 32), (float)row)) * 14);
        L.col[(size_t)y * W + x] = mortar ? HEX(0x1C1820) : RGBA(52 + k, 34 + k / 2, 40 + k / 2, 255);
    }
    layerTouch(L, mkRect(0, 0, W, H)); frames(1);
    std::vector<u32> c0 = L.col, f0 = L.fx;
    g_pattern = 0; g_fx = 0; setTool(T_NEON); g_neonSize = 7; g_neonBad = 0; g_neonSpeed = 1; g_fxScale = 1; g_undo.clear();
    auto curve = [&](std::function<void(float, float&, float&)> fn, int n) { std::vector<float> p; for (int i = 0; i <= n; i++) { float x, y; fn(i / (float)n, x, y); p.push_back(x); p.push_back(y); } drag(p); };
    g_fg = HEX(0xFF2090); curve([](float u, float& x, float& y) { float a = u * 6.2831853f, s = sinf(a); x = 240 + 7.6f * 16 * s * s * s; y = 150 - 7.6f * (13 * cosf(a) - 5 * cosf(2 * a) - 2 * cosf(3 * a) - cosf(4 * a)); }, 120);   /* a heart, one closed loop */
    bool heart = g_undo.size() == 1 && g_undo.back().what == "Neon Sign";    g_fg = HEX(0x20D0FF); curve([](float u, float& x, float& y) { x = 175 + u * 130; y = 140 + 16 * sinf(u * 18.85f); }, 80);          /* a wave across it */
    int caps = 0; for (size_t i = 0; i < L.col.size(); i++) if (!L.fx[i] && L.col[i] != c0[i]) caps++;
    g_fg = HEX(0xFFC020); g_neonSize = 5; curve([](float u, float& x, float& y) { x = 60 + u * 360; y = 296 - 10 * sinf(u * 3.14159f); }, 40);
    g_neonBad = 1; g_fg = HEX(0x40FF60); curve([](float u, float& x, float& y) { x = 30 + u * 60; y = 40 + 50 * u; }, 20); g_neonBad = 0;
    frames(1);
    int tube = 0, glow = 0; for (u32 f : L.fx) if (isNeon(f)) (neonQ(f) <= 15 ? tube : glow)++;
    check(heart && g_undo.size() == 4, "neon: each tube is one undo step");
    check(tube > 5000 && glow > tube, fmt("neon: glass (%d px) with light round it (%d px)", tube, glow).c_str());
    check(caps == 0, fmt("neon: no end caps (%d px that aren't light)", caps).c_str());
    // the screen (GPU) shows what gets saved (CPU)
    auto agree = [&](const Layer& L, const char* shot) {
        appMouseMove(g_shotW - 4, g_shotH - 4); frames(1);   /* the brush circle off the picture */
        g_fxTime = 1.03; shotPng(shot); float t = g_ubo.view[3]; int worst = 0, n = 0;
        for (int y = 4; y < H - 4; y += 3) for (int x = 4; x < W - 4; x += 3) {
            int sx = wx(x + .5f), sy = wy(y + .5f); if (sx < 0 || sy < 0 || sx >= g_shotW || sy >= g_shotH || !isNeon(L.fx[(size_t)y * W + x])) continue;
            if (!LY.view.has(sx / g_scale, sy / g_scale)) continue;
            u32 a = g_shotPixels[(size_t)sy * g_shotW + sx], b = layerPxAt(g_doc, L, x, y, t); n++;
            worst = tmax(worst, tmax(abs(CR(a) - CR(b)), tmax(abs(CG(a) - CG(b)), abs(CB(a) - CB(b)))));
        }
        check(n > 1000 && worst <= 6, fmt("neon: the screen and the saved picture agree (%s: %d px, worst difference %d)", shot, n, worst).c_str());
    };
    agree(L, "65_neon_app.png");
    {
        shotCrop("65_neon.png", cxToUI(0) * g_scale, cyToUI(0) * g_scale, (cxToUI((float)W) - cxToUI(0)) * g_scale, (cyToUI((float)H) - cyToUI(0)) * g_scale, 2);
        shotCrop("65_neon_ui.png", 0, 45, 115, 420, 3);
    }
    // subtle: it always moves a little, a steady tube never goes out, a faulty one does; the loop closes
    {
        auto lum = [&](int x, int y, float t) { u32 c = layerPxAt(g_doc, L, x, y, t); return CR(c) + CG(c) + CB(c); };
        int hx = -1, hy = 0, bx = -1, by = 0;
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { u32 f = L.fx[(size_t)y * W + x]; if (!isNeon(f) || neonQ(f) != 12) continue; if (g_neonRecs[neonIdx(f)].v[1][1] > 0) { bx = x; by = y; } else { hx = x; hy = y; } }
        int lo = 9999, hi = 0, big = 0, blo = 9999, bhi = 0, last = lum(hx, hy, 0); bool loops = true;
        for (int k = 0; k < 240; k++) {
            float t = (k + .5f) / 60.f; int v = lum(hx, hy, t), b = lum(bx, by, t); lo = tmin(lo, v); hi = tmax(hi, v); blo = tmin(blo, b); bhi = tmax(bhi, b);
            if (abs(v - last) > hi / 10) big++; last = v; if (lum(hx, hy, t + (float)FX_LOOP) != v || lum(bx, by, t + (float)FX_LOOP) != b) loops = false;
        }
        check(hx >= 0 && bx >= 0 && hi > lo && lo > hi / 2 && big <= 6, fmt("neon: a steady tube hums subtly (brightness %d..%d, %d jumps a loop)", lo, hi, big).c_str());
        check(blo < bhi * 2 / 3, fmt(   /* measured at the tube's side, where the unlit glass still has some colour */"neon: a faulty one cuts out (%d..%d)", blo, bhi).c_str());
        check(loops, "neon: the same again one loop later");
        // flicker speeds: 0 doesn't move at all, each step up flickers more often, all of them loop; a faulty tube goes out at every speed but 0
        std::string got; int prev = -1; bool more = true, loop2 = true, outs = true;
        for (int sp = 0; sp <= 10; sp++) {
            int dips = (int)fxs::neonRate((float)sp); float lo = 1, hi = 0;
            for (int k = 0; k < 240; k++) {
                float t = (k + .5f) / 60.f, v = fxs::neonLight2(1.f, 0.f, (float)sp, 50.f, 50.f, t); lo = tmin(lo, v); hi = tmax(hi, v);
                if (v != fxs::neonLight2(1.f, 0.f, (float)sp, 50.f, 50.f, t + (float)FX_LOOP)) loop2 = false;
            }
            got += fmt(" %d", dips); if (dips <= prev || (sp == 0) != (lo == hi) || (sp > 0 && lo > 0.8f)) more = false; prev = dips;
            for (int ph = 0; ph < 4; ph++) { int out = 0; for (int k = 0; k < 240; k++) if (fxs::neonLight2((float)ph, 1.f, (float)sp, 50.f, 50.f, (k + .5f) / 60.f) < 0.2f) out++; if ((out > 0) != (sp > 0)) outs = false; }
        }
        check(more && loop2, fmt("neon: 11 flicker speeds, 0 steady, each one faster than the last (stutters a loop:%s)", got.c_str()).c_str());
        check(outs, "neon: a faulty tube goes out at every speed but 0");
    }
    std::string er; remove("test_results/neon.gif"); std::vector<u8> gb; int GW = 0, GH = 0; std::vector<std::vector<u32>> fr; std::vector<int> dl;
    bool gif = saveImageFile("test_results/neon.gif", g_doc, 0.f, er) && readFile("test_results/neon.gif", gb) && gifDecodeTest(gb, GW, GH, fr, dl) && fr.size() > 10 && fr[0] != fr[fr.size() / 3];
    check(gif, fmt("neon: glows in a GIF (%d frames, %d KB)", (int)fr.size(), (int)gb.size() / 1024).c_str());
    std::vector<u8> gg; ggpEncode(g_doc, gg); Doc back; check(ggpDecode(gg, back, er) && back.layers[0]->fx == L.fx && back.layers[0]->col == L.col, "neon: saved in the .ggp and read back");
    // drawn bit by bit or all in one pass, it's the same tube
    {
        for (int i = 0; i < 4; i++) cmdUndo();
        check(g_doc.layers[g_doc.active]->col == c0 && g_doc.layers[g_doc.active]->fx == f0, "neon: undo takes it all away");
        Layer& M = *g_doc.layers[g_doc.active]; g_neonSize = 9; g_fg = HEX(0x000000);
        toolDown(0, 60, 200, false); for (int i = 1; i <= 60; i++) neonMove(60 + i * 6.f, 200 + 60 * sinf(i * 0.2f), false);
        float ex = 60 + 360.f, ey = 200 + 60 * sinf(12.f); neonRender(ex, ey); std::vector<u32> a = M.col, af = M.fx;
        neonReset(); bool clean = M.col == c0 && M.fx == f0; neonRender(ex, ey);
        check(clean && a == M.col && af == M.fx, "neon: a long stroke drawn in steps is the same as in one go");
        check((g_nnCol & 0xFFFFFF) != 0, "neon: black glows red-orange instead of being dark");
        actCancel(); TS.btn = -1; frames(1);
        // Esc in the middle leaves nothing behind for the next tube
        toolDown(0, 100, 100, false); toolUp(0, 100, 100); int dot = 0; for (u32 f : M.fx) if (isNeon(f)) dot++;
        float R = neonR() + neonGlowW(); check(dot > 60 && dot < 3.2f * R * R, fmt("neon: a click is one round lamp (%d px)", dot).c_str());
    }
    // on white and on an empty layer
    docNew(W, H, HEX(0xFFFFFF)); afterDocChange(); g_neonSize = 8; g_fg = HEX(0xFF2090); drag({ 60, 80, 200, 60, 300, 120, 420, 80 }); g_fg = HEX(0x2050FF); drag({ 60, 180, 420, 180 });
    { Layer& M = *g_doc.layers[g_doc.active]; for (int y = 220; y < H; y++) for (int x = 0; x < W; x++) M.col[(size_t)y * W + x] = 0; layerTouch(M, mkRect(0, 0, W, H)); }
    g_fg = HEX(0x30E060); drag({ 60, 270, 240, 250, 420, 270 }); frames(1); shotPng("65_neon_white_app.png");
    shotCrop("65_neon_white.png", cxToUI(0) * g_scale, cyToUI(0) * g_scale, (cxToUI((float)W) - cxToUI(0)) * g_scale, (cyToUI((float)H) - cyToUI(0)) * g_scale, 2);
    // goochie: "make fill and glow respect pattern and shader"
    docNew(W, H, HEX(0x14101C)); afterDocChange(); g_undo.clear(); g_neonSize = 11; g_neonSpeed = 3;
    struct Row { int pat, fx, scale; u32 fg, bg; };
    const Row rows[6] = { { 0, 1, 1, HEX(0xFF2090), HEX(0xFFFFFF) }, { 26, 0, 2, HEX(0xFF2090), HEX(0x20D0FF) }, { 22, 0, 2, HEX(0xFFC020), HEX(0x000000) },
                          { 0, 67, 1, HEX(0x40FF60), HEX(0xFF30E0) }, { 28, 98, 1, HEX(0x20D0FF), HEX(0xFFE040) }, { 27, 38, 2, HEX(0xFFFFFF), 0 } };
    auto tubeAt = [&](int k) { return 30.f + k * 52; };
    for (int k = 0; k < 6; k++) { g_pattern = rows[k].pat; g_fx = rows[k].fx; g_fxScale = rows[k].scale; g_fg = rows[k].fg; g_bg = rows[k].bg; float y0 = tubeAt(k); curve([y0](float u, float& x, float& y) { x = 40 + u * 400; y = y0 + 7 * sinf(u * 12.566f); }, 60); }
    g_pattern = 0; g_fx = 0; g_fxScale = 1; g_bg = HEX(0xFFFFFF);
    Layer& S = *g_doc.layers[g_doc.active]; frames(1); agree(S, "66_neon_paints_app.png");
    shotCrop("66_neon_paints.png", cxToUI(0) * g_scale, cyToUI(0) * g_scale, (cxToUI((float)W) - cxToUI(0)) * g_scale, (cyToUI((float)H) - cyToUI(0)) * g_scale, 2);
    std::string cols; bool fill = true, light = true, holes = false;
    for (int k = 0; k < 6; k++) {   // how many clearly different hues the glass and the glow have
        std::set<int> hue[2];
        for (int y = tmax(0, (int)tubeAt(k) - 26); y < tmin(H, (int)tubeAt(k) + 26); y++) for (int x = 20; x < 460; x++) {
            u32 f = S.fx[(size_t)y * W + x]; if (!isNeon(f)) { if (k == 5 && x > 60 && x < 420 && abs(y - (int)tubeAt(k)) < 8) holes = true; continue; }
            int q = neonQ(f); if (q > 30) continue; u32 c = neonShade(g_neonRecs[neonIdx(f)], f, x, y, 0.5f); hue[q > 15].insert((CR(c) >> 6) << 4 | (CG(c) >> 6) << 2 | CB(c) >> 6);
        }
        cols += fmt(" %d/%d", (int)hue[0].size(), (int)hue[1].size()); if (hue[0].size() < 2) fill = false; if (hue[1].size() < 2) light = false;
    }
    check(fill && light, fmt("neon: the glass and the glow take the pattern's and shader's colors (colors in glass/glow per tube:%s)", cols.c_str()).c_str());
    check(holes, "neon: see-through pattern gaps stay see-through");
    std::vector<u32> t0, t1; flatten(g_doc, t0, 0.f); flatten(g_doc, t1, (float)FX_LOOP); check(t0 == t1, "neon: patterned and shaded tubes loop too");
    remove("test_results/neon_paints.gif"); saveImageFile("test_results/neon_paints.gif", g_doc, 0.f, er);
    // a .ggp opened in another session (another table) finds its paints again; pictures with balloons open too
    {
        std::vector<NeonRec> keep = g_neonRecs; Balloon bl = {}; bl.x = 40; bl.y = 40; bl.r = 10; g_doc.balloons.push_back(bl);
        std::string e; bool sv = saveImageFile("test_results/neon.ggp", g_doc, 0.f, e); g_doc.balloons.clear();
        g_neonRecs.clear(); NeonRec other = {}; other.v[0][0] = 255; neonRecAdd(other); Doc d2; bool ld = loadImageFile("test_results/neon.ggp", d2, e); bool same = ld && d2.balloons.size() == 1;
        d2.balloons.clear(); std::vector<u32> t2; if (ld) flatten(d2, t2, 0.f);
        check(sv && same && t2 == t0, "neon: a .ggp with neon and balloons opens in a new session looking the same");
        g_neonRecs = keep;
    }
    // the first version's neon pixels still draw
    { u32 f = FX_NEON | 5u << 8 | 31u << 14; u32 c = neonPx(HEX(0xFF0000), f, 5, 5, 0.3f); check(CR(c) > 200, "neon: pictures made with the first version still glow"); }
    g_neonSize = 6; setTool(T_PENCIL); g_fg = HEX(0x000000);
}
static void lateTests() {
    neonTests();
    balloonTests();
    selRotateTest();
    achievementTests();
    // goochie: AA off by default in every setting; settings saved with AA on before that start with it off once
    {
        bool ks = g_smooth, kt = g_textAA; std::string kc = g_cfgPath;
        const char* old = "smooth=1\ntextaa=1\nbrush=4\n"; std::vector<u8> ob(old, old + strlen(old));
        writeFileSafe("test_results/aa_old.ini", ob);
        g_cfgPath = "test_results/aa_old.ini"; g_smooth = true; g_textAA = true; loadConfig();
        bool oldOff = !g_smooth && !g_textAA;
        g_smooth = true; g_textAA = true; saveConfig(); g_smooth = false; g_textAA = false; loadConfig();
        bool kept = g_smooth && g_textAA;
        g_cfgPath = kc; g_smooth = ks; g_textAA = kt;
        check(oldOff && kept, "AA: off by default (old settings with AA on start off once; turning it back on is remembered)");
    }
    ditherTest();
    devTest();
    // goochie: merging a hidden layer down onto an empty hidden layer lost the top layer's paint
    {
        docNew(200, 150, HEX(0xFFFFFF)); afterDocChange(); frames(1);
        uiClick(LY.layBtn[0]); uiClick(LY.layBtn[0]);   // two new (empty) layers on top of the background
        int top = g_doc.active;
        for (int y = 40; y < 90; y++) for (int x = 50; x < 120; x++) g_doc.layers[top]->col[(size_t)y * 200 + x] = HEX(0xD02080);
        layerTouch(*g_doc.layers[top], mkRect(0, 0, 200, 150));
        g_doc.layers[top]->visible = false; g_doc.layers[top - 1]->visible = false;
        size_t n0 = g_doc.layers.size(); frames(1);
        uiClick(LY.layBtn[5]); frames(1);
        Layer& M = *g_doc.layers[g_doc.active]; int kept = 0;
        for (u32 c : M.col) if (c == HEX(0xD02080)) kept++;
        check(g_doc.layers.size() == n0 - 1 && kept == 50 * 70 && !M.visible, fmt("layers: merging a hidden layer onto an empty hidden one keeps its paint (%d of %d px), still hidden", kept, 50 * 70).c_str());
        cmdUndo();
        check(g_doc.layers.size() == n0 && !g_doc.layers[top]->visible, "layers: undo brings both hidden layers back");
    }
    // goochie: the shader wells' colours were "wrong sometimes": a dark, grey or white foreground got swapped for a made-up one
    {
        u32 fg0 = g_fg; bool same = true;
        const u32 tries[5] = { HEX(0x000000), HEX(0xFFFFFF), HEX(0x808080), HEX(0x201040), HEX(0xE02020) };
        for (u32 c : tries) { g_fg = c; for (int id = 1; id <= FX_COUNT; id++) if (fxPreviewBase(id) != c) same = false; }
        g_fg = fg0;
        check(same, "palette: the shader wells always show your own foreground colour");
    }
}

#include "perftest.h"
#include "aitest.h"
static void runSelftest() {
    { std::vector<u8> pf; if (readFile("obj/paronly", pf)) { frames(3); for (int i = 0; i < 25; i++) parTests(); LOG("selftest done, %d failures (obj\\paronly: only the many-core loops, 25 times)", g_fails); return; } }
    { std::vector<u8> pf; if (readFile("obj/aionly", pf)) { frames(3); aiTests(); LOG("selftest done, %d failures (obj\\aionly: only the AI connector)", g_fails); return; } }
    { std::vector<u8> pf; if (readFile("obj/perf", pf) && !pf.empty() && pf[0] == 't') { frames(3); perfTests(); LOG("selftest done, %d failures (obj\\perf: only the timings)", g_fails); return; } }
    skinGen();
    frames(3);
    LOG("window %dx%d ui %dx%d scale %d canvas %dx%d zoom %.2f", g_winW, g_winH, UW, UH, g_scale, g_doc.w, g_doc.h, g_zoom);
    shotPng("00_empty.png");
    shotCrop("toolbox_ours.png", 0, 45, 115, 310, 3);
    refCropCompare("uploads/image.png", "ref_compare.png");
    conceptDiff();
    // a rainbow shader stroke
    setTool(T_BRUSH); g_fx = 1; g_brushSize = 26;
    drag({ 40, 80, 200, 40, 360, 120, 520, 60, 700, 110 });
    // waves ellipse (outline + fill) on a new layer
    uiClick(LY.layBtn[0]);
    check(g_doc.layers.size() == 2, "new layer");
    g_fg = HEX(0x2060FF); g_bg = HEX(0xFFC000); g_fx = 3; setTool(T_ELLIPSE); g_fillStyle = 1; g_lineWidth = 6;
    drag({ 60, 180, 330, 400 });
    // plain pencil and brush
    g_fx = 0; g_fg = HEX(0x000000); setTool(T_PENCIL); drag({ 380, 200, 420, 260, 470, 210, 520, 280 });
    setTool(T_BRUSH); g_brushSize = 9; g_fg = HEX(0xC00000); drag({ 380, 320, 460, 300, 540, 340 });
    // fire text
    g_fx = 6; g_fg = HEX(0xFF6000); setTool(T_TEXT); g_textSize = 48; g_textFont.clear(); g_textAA = false;
    appMouseMove(wx(360), wy(420)); appMouseButton(0, true, wx(360), wy(420), false); appMouseButton(0, false, wx(360), wy(420), false);
    typeText("GGPaint!"); frames(1); appKey(K_ESC, true, 0); frames(1);
    // a plasma rounded rect, a galaxy bubble, a pattern rect
    g_fx = 4; setTool(T_RRECT); g_fillStyle = 2; drag({ 580, 170, 770, 300 });
    g_fx = 15; g_fg = HEX(0x80A0FF); setTool(T_BUBBLE); g_fillStyle = 1; g_lineWidth = 3; g_bg = HEX(0xFFFFFF); drag({ 590, 330, 780, 470 });
    g_fx = 0; g_pattern = 9; g_fg = HEX(0x804000); g_bg = HEX(0xFFE0C0); setTool(T_RECT); g_fillStyle = 2; drag({ 40, 440, 300, 580 });
    g_pattern = 0;
    // patterns and shaders are separate rows: picking one keeps the other; the first shader well is "no shader"
    {
        int keepTool = g_tool;
        uiClick(patCell(3)); uiClick(fxWell(2));
        check(g_pattern == 3 && g_fx == 2, "pattern and shader picked together");
        uiClick(patCell(5)); check(g_pattern == 5 && g_fx == 2, "picking a pattern keeps the shader");
        frames(1); shotPng("12_palette_full.png"); shotCrop("12_palette_rows.png", 0, UH - 140, 1080, 112, 1);
        uiClick(fxWell(0)); check(g_fx == 0 && g_pattern == 5, "no-shader well turns the shader off, pattern stays");
        uiClick(patCell(0)); check(g_pattern == 0, "solid pattern");
        {   // no tool ever changes when a colour, dither or shader is picked
            int moved = 0; std::string which;
            for (int t = 0; t < T_COUNT; t++) {
                if (!TOOL_ICONS[t]) continue;
                setTool(t);
                uiClick(palCell(5)); uiClick(palCell(9), 1); uiClick(patCell(3)); uiClick(fxWell(4)); uiClick(fxWell(0)); uiClick(patCell(0));
                if (g_tool != t) { moved++; which += std::string(" ") + TOOL_NAMES[t]; }
            }
            LOG("tools that changed when picking colours / dithers / shaders: %d%s", moved, which.c_str());
            check(moved == 0, "picking a colour, dither or shader never changes the tool");
            g_fg = HEX(0x000000); g_bg = HEX(0xFFFFFF); g_fx = 0; g_pattern = 0;
        }
        setTool(keepTool);
    }
    // pattern / shader scale: the left options box picks it for the brush, the right one keeps the size
    {
        int keepTool = g_tool, keepSize = g_brushSize; setTool(T_BRUSH);
        uiClick(mkRect(LY.optA.x0 + 1, LY.optA.y0 + 1 + 2 * 16, 45, 16)); check(g_fxScale == 3, "left options box picks the pattern scale");
        check(g_brushSize == keepSize, "picking a scale leaves the brush size alone");
        uiClick(mkRect(LY.optB.x0 + 24, LY.optB.y0 + 22, 20, 18)); check(g_brushSize > keepSize, "right options box still sets the brush size");
        g_pattern = 17; frames(1); shotPng("14_scale_full.png"); shotCrop("14_scale_options.png", LY.optA.x0, LY.optA.y0, 100, 66, 3);
        Paint a, b; a.pattern = b.pattern = 17; a.fxId = b.fxId = 5; b.scale = 3; int bad = 0;
        for (int y = 0; y < 24; y++) for (int x = 0; x < 24; x++) {
            u32 ca, fa, cb, fb; paintAt(a, x, y, 0, ca, fa); paintAt(b, x * 3 + 2, y * 3 + 1, 0, cb, fb);
            if (ca != cb || (fa & 0xFFFFFF) != (fb & 0xFFFFFF) || (fa && fb >> 24 != 2)) bad++;
            if (fa && fxEval(HEX(0x3070C0), fa, x, y, 1.3f) != fxEval(HEX(0x3070C0), fb, x * 3 + 2, y * 3 + 1, 1.3f)) bad++;
        }
        LOG("scale: %d mismatches between 1x and 3x", bad);
        check(bad == 0, "3x pattern and shader are the 1x ones blown up");
        g_pattern = 0; g_fxScale = 1; g_brushSize = keepSize; setTool(keepTool);
    }
    // March, Checker and Candy use both the foreground and the background colour
    {
        static const int ids[3] = { 11, 16, 29 }; bool all = true;
        for (int k = 0; k < 3; k++) {
            Paint p; p.color = HEX(0xFF0000); p.color2 = HEX(0x0000FF); p.fxId = ids[k]; p.seed = 123; int red = 0, blue = 0;
            for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
                u32 c, f; paintAt(p, x, y, (u8)x, c, f); u32 o = fxEval(c, f, x, y, 0.5f);
                if (CR(o) > 200 && CB(o) < 60) red++; else if (CB(o) > 200 && CR(o) < 60) blue++;
            }
            LOG("two-colour %s: %d red, %d blue of 4096", FX_NAMES[ids[k]], red, blue);
            all = all && red > 800 && blue > 800;
        }
        check(all, "two-colour shaders paint the foreground and the background colour");
    }
    // shader fill of an enclosed area: draw a box, fill it with Matrix
    g_fg = HEX(0x000000); setTool(T_RECT); g_fillStyle = 0; g_lineWidth = 2; drag({ 330, 470, 560, 580 });
    g_fx = 13; g_fg = HEX(0x20FF60); setTool(T_FILL); drag({ 400, 520 });
    g_fx = 0;
    check(!g_undo.empty(), "undo steps recorded");
    frames(2);
    shotPng("01_painted_t0.png");
    for (int i = 0; i < 20; i++) frames(1);
    shotPng("02_painted_t1.png");
    loopTests();
    // selection move
    setTool(T_RECTSEL); drag({ 40, 440, 300, 580 }); check(g_sel.on, "rect selection");
    drag({ 100, 500, 140, 470 }); check(g_sel.floating, "selection floats while moved");
    shotPng("03_selection.png");
    LOG("selection at %d,%d %dx%d, %d edges", g_sel.x, g_sel.y, g_sel.w, g_sel.h, (int)g_sel.edges.size() / 3);
    shotCrop("c_sel.png", cxToUI((float)g_sel.x) - 20, cyToUI((float)g_sel.y) - 20, 120, 60, 4);
    shotCrop("c_menu.png", 0, 0, 420, 46, 3);
    shotCrop("c_tools.png", 0, 44, 116, 380, 2);
    shotCrop("c_status.png", 0, UH - 112, 560, 112, 2);
    deselect(); check(!g_sel.on, "deselect");
    // undo / redo
    size_t nu = g_undo.size(); cmdUndo(); check(g_undo.size() == nu - 1 && g_redo.size() == 1, "undo"); cmdRedo(); check(g_undo.size() == nu, "redo");
    // file round trips
    std::string err;
    check(saveImageFile("test_results/rt.ggp", g_doc, 0, err), "save .ggp");
    Doc d2; check(loadImageFile("test_results/rt.ggp", d2, err), "load .ggp");
    bool same = d2.w == g_doc.w && d2.h == g_doc.h && d2.layers.size() == g_doc.layers.size();
    for (size_t i = 0; same && i < d2.layers.size(); i++) same = d2.layers[i]->col == g_doc.layers[i]->col && d2.layers[i]->fx == g_doc.layers[i]->fx;
    check(same, ".ggp round trip keeps every layer and shader word");
    check(saveImageFile("test_results/rt.png", g_doc, 0, err), "save .png");
    Doc d3; check(loadImageFile("test_results/rt.png", d3, err), "load .png");
    std::vector<u32> flat; flatten(g_doc, flat, 0);
    check(d3.w == g_doc.w && d3.layers.size() == 1 && d3.layers[0]->col == flat, ".png round trip matches the flattened picture");
    check(saveImageFile("test_results/rt.bmp", g_doc, 0, err), "save .bmp");
    Doc d4; check(loadImageFile("test_results/rt.bmp", d4, err) && d4.w == g_doc.w, "load .bmp");
    { std::vector<u8> f; readFile("test_results/rt.png", f); LOG("png size %d bytes for %dx%d", (int)f.size(), g_doc.w, g_doc.h); }
    // layer ops
    uiClick(LY.layBtn[1]); check(g_doc.layers.size() == 3, "duplicate layer");
    uiClick(LY.layBtn[5]); check(g_doc.layers.size() == 2, "merge down");
    cmdTransform(0); cmdTransform(0); check(g_doc.layers[0]->col == d2.layers[0]->col, "flip twice is identity");
    cmdTransform(3); check(g_doc.w == 600 && g_doc.h == 800, "rotate swaps size"); cmdTransform(2); check(g_doc.w == 800, "rotate back");
    frames(2);
    // dialogs
    runMenu(M_HELP); frames(2); shotPng("04_help.png"); appKey(K_ESC, true, 0);
    pushDialog(new ColorDialog(HEX(0x2080FF), "Edit Colors", nullptr)); frames(2); shotPng("05_color.png"); appKey(K_ESC, true, 0);
    pushDialog(new FileDialog(true, "test_results", "picture.ggp", nullptr)); frames(2); shotPng("06_save.png"); appKey(K_ESC, true, 0);
    pushDialog(new OptionsDialog()); frames(2); shotPng("07_options.png"); appKey(K_ESC, true, 0);
    // the toolbox: 5 tools to a row, no gaps, nothing overlapping, the options boxes below it and the canvas right of it
    {
        int n = (int)toolButtons().size(), bad = 0; bool packed = true;
        for (int s = 0; s < n; s++) { IRect c = slotCell(s); if (c.x0 < LY.tools.x0 || c.x1 > LY.tools.x1 || c.y1 > LY.optA.y0 || c.x1 > LY.frame.x0) bad++; }
        for (int t = 0; t < T_COUNT; t++) if (TOOL_ICONS[t] && (toolSlot(t) >= n || toolButtons()[toolSlot(t)].tool != t)) packed = false;
        // Fire's three kinds are three buttons: clicking each picks the tool and the kind
        int fireOk = 0;
        for (int m = 0; m < 3; m++) { IRect c = slotCell(toolSlot(T_FIRE) + m); uiClick(c); if (g_tool == T_FIRE && g_fireMode == m) fireOk++; }
        setTool(T_PENCIL); frames(1);
        shotCrop("45_toolbox.png", 0, 44, LY.frame.x0 + 4, LY.optA.y1 - 40, 3);
        LOG("toolbox: %d buttons in %d rows of %d, %d out of place, packed %d, fire buttons %d / 3, options %d..%d / %d..%d, canvas from x %d", n, toolRows(), TOOL_COLS, bad, packed, fireOk, LY.optA.x0, LY.optA.x1, LY.optB.x0, LY.optB.x1, LY.frame.x0);
        check(TOOL_COLS == 5 && bad == 0 && packed && LY.optB.x1 == LY.tools.x1, "toolbox: 5 tools to a row, no empty slots, options boxes as wide as the toolbox");
        check(fireOk == 3, "toolbox: blowtorch, flames and lava are three buttons of their own (from gqpaint)");
    }
    // Ctrl + / Ctrl - size the whole interface (from gqpaint); Ctrl+wheel still zooms the picture
    {
        float keep = g_uiScale, z0 = g_zoom; g_uiScale = 1.f; frames(2);
        float s0 = g_scale; int uw0 = UW;
        appKey(K_PLUS, true, MOD_CTRL); frames(2); float s1 = g_scale; int uw1 = UW;
        appKey(K_PLUS, true, MOD_CTRL); frames(2); float s2 = g_scale;
        shotPng("47_ui_scale_big.png"); bool fitsBig = LY.optA.y1 <= UH - 148 && LY.optB.y1 <= UH - 148;
        for (int k = 0; k < 12; k++) appKey(K_PLUS, true, MOD_CTRL);
        frames(2); float sMax = g_scale;
        // clicks still land on the right thing at a fractional size: the brush button
        g_scale = 1.25f; g_uiScale = 1.25f; frames(2); uiClick(toolCell(T_BRUSH)); bool clickOk = g_tool == T_BRUSH; setTool(T_PENCIL);
        for (int k = 0; k < 12; k++) appKey(K_MINUS, true, MOD_CTRL);
        frames(2); float sMin = g_scale; bool zoomKept = fabsf(g_zoom - z0) < 1e-4f;
        LOG("ui scale: %.2f -> Ctrl+ %.2f (UI %d -> %d px wide) -> %.2f, max in a %dx%d window %.2f, Ctrl- all the way %.2f, picture zoom kept %d, click at 125%% %d",
            s0, s1, uw0, uw1, s2, g_winW, g_winH, sMax, sMin, zoomKept, clickOk);
        check(s0 == 1.f && s1 == 1.25f && s2 == 1.5f && uw1 < uw0 && sMax >= s2 && UW >= 640 && sMin == 1.f && zoomKept && clickOk && fitsBig,
              "Ctrl + / - size the interface in steps (125%, 150% ...) as far as the window allows, without zooming the picture; clicks still hit");
        g_uiScale = keep; frames(2);
    }
    // the preview box under the options shows colours + pattern + shader together (goochie)
    {
        u32 kf = g_fg, kb = g_bg; int kp = g_pattern, kx = g_fx;
        g_fg = HEX(0xFF0000); g_bg = HEX(0x0000FF); g_pattern = 3; g_fx = 0; frames(2);
        IRect p = LY.preview; int nf = 0, nb = 0, n = 0;
        for (int y = p.y0 + 2; y < p.y1 - 2; y++) for (int x = p.x0 + 2; x < p.x1 - 2; x++) {
            u32 c = g_ui[(size_t)y * UW + x] & 0xFFFFFF; n++;
            if (c == (HEX(0xFF0000) & 0xFFFFFF)) nf++; else if (c == (HEX(0x0000FF) & 0xFFFFFF)) nb++;
        }
        // goochie: it sits in the paint bar, left of every picker (the fg/bg boxes, page arrows and wells), not in the tools panel
        bool inPanel = !p.empty() && p.y0 >= LY.palArea.y0 && p.y1 <= LY.status.y0 && p.x1 <= LY.fgbg.x0 && p.x1 <= pageArrow(ROW_PAL, 0).x0
                       && p.x1 <= palCell(PAL_CLEAR).x0 && p.x1 <= patCell(0).x0 && p.x1 <= fxCell(0).x0;
        // the pattern wells stay black and white whatever the colours (goochie); only the preview uses them
        int bw = 0, other = 0;
        for (int i = 1; i < 8; i++) { IRect c = patCell(i); for (int y = c.y0 + 5; y < c.y1 - 5; y++) for (int x = c.x0 + 5; x < c.x1 - 5; x++) {   /* inside the picked well's yellow frame */
            u32 k = g_ui[(size_t)y * UW + x] & 0xFFFFFF; if (k == 0 || k == 0xFFFFFF) bw++; else other++; } }
        LOG("pattern wells with red / blue picked: %d black or white px, %d other", bw, other);
        check(bw > 0 && other == 0, "pattern wells always show black and white");
        g_fx = 1; frames(3); shotPng("49_preview.png");
        shotCrop("49_preview_zoom.png", 0, LY.palArea.y0, 520, LY.status.y0 - LY.palArea.y0, 2);
        LOG("preview: %dx%d at (%d,%d), pattern 3 in red on blue: %d fg + %d bg of %d", p.w(), p.h(), p.x0, p.y0, nf, nb, n);
        check(inPanel && p.w() >= 90 && p.h() >= 90 && nf > n / 20 && nb > n / 2 && nf + nb == n, "preview box shows the colours, pattern and shader together");
        uiClick(p); bool plain = g_fx == 0 && g_pattern == 0;
        check(plain, "clicking the preview goes back to plain colour, like the small box");
        g_fg = kf; g_bg = kb; g_pattern = kp; g_fx = kx; frames(1);
    }
    // the first 8 shaders scroll the picked pattern in the 8 directions; their wells are arrows (goochie)
    {
        DocShape keepDoc = captureShape(); float keepZ = g_zoom;
        int kfx = g_fx, kpat = g_pattern, kpage = g_rowPage[ROW_FX]; u32 kf = g_fg, kb = g_bg;
        // goochie: the arrows open page two (right after its "no shader" well); page one starts with the two-colour patterns
        g_rowPage[ROW_FX] = 0; bool order = fxAt(0) == 0 && fxAt(1) == 11;   /* March first */
        for (int k = 1; k < PAGE_N; k++) if (fxs::fxScrollId(fxAt(k))) order = false;
        g_rowPage[ROW_FX] = 1; if (fxAt(0) != 0) order = false;
        for (int k = 0; k < 8; k++) if (fxAt(1 + k) != FX_SCROLL0 + k) order = false;
        // grouped: two-colour patterns, special, rainbows (the arrows set into page two); every shader exactly once
        {
            auto& o = fxOrder(); std::vector<int> seen(FX_COUNT + 1, 0); bool grouped = (int)o.size() == FX_COUNT + 1; int last = 0, nRain = 0;
            for (int id : o) { if (id < 0 || id > FX_COUNT || seen[id]++) grouped = false; int g = fxGroupOf(id); if (g == 1) continue; if (g < last) grouped = false; last = g; if (g == 4) nRain++; }
            LOG("shader groups: %d wells, %d rainbows (6 new), grouped %d", (int)o.size(), nRain, grouped);
            check(grouped && nRain >= 15 && fxGroupOf(104) == 4 && fxGroupOf(67) == 2, "shader bar: two-colour patterns, then special shaders, then only rainbows; the arrows open page two");
            for (int pg = 0; pg < 4; pg++) { g_rowPage[ROW_FX] = pg; frames(1); char nm[64]; snprintf(nm, sizeof nm, "51_shader_page%d.png", pg + 1); shotPng("51_shader_app.png"); shotCrop(nm, 0, UH - 74, 1080, 36, 1); }
            g_rowPage[ROW_FX] = 0;
        }
        docNew(480, 320, HEX(0xFFFFFF)); afterDocChange(); g_zoom = 1.f; clampPan(); frames(1);
        Layer& L = activeLayer();
        int tp = 1;   // a pattern that looks different after a 1 px step in any of the 8 directions
        for (int p = 1; p < NPATTERNS; p++) {
            bool ok = true;
            for (int k = 0; k < 8 && ok; k++) {
                fxs::vec2 d = fxs::fxScrollShift(FX_SCROLL0 + k, 0.15f); bool diff = false;
                for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) if (patBit(p, x, y) != patBit(p, x - (int)d.x + 8, y - (int)d.y + 8)) diff = true;
                ok = diff;
            }
            if (ok) { tp = p; break; }
        }
        for (int k = 0; k < 8; k++) {
            Paint P; P.color = HEX(0xD02020); P.color2 = HEX(0x2040E0); P.pattern = tp; P.fxId = FX_SCROLL0 + k;
            for (int y = k * 40; y < k * 40 + 36; y++) for (int x = 0; x < 480; x++) { u32 c, f; paintAt(P, x, y, 0, c, f); L.col[(size_t)y * 480 + x] = c; L.fx[(size_t)y * 480 + x] = f; }
        }
        L.gpuDirty = mkRect(0, 0, 480, 320); L.version++;
        auto wx = [](int x) { return (int)(originX() + (x + 0.5f) * g_zoom); };
        auto wy = [](int y) { return (int)(originY() + (y + 0.5f) * g_zoom); };
        g_fxTime = 0; frames(1); shotPng("50_scroll_app.png"); std::vector<u32> s0 = g_shotPixels; float st0 = g_ubo.view[3];
        g_fxTime = 0.15; frames(1); shotPng("50_scroll_app2.png"); std::vector<u32> s1 = g_shotPixels; float st1 = g_ubo.view[3];
        shotCrop("50_scroll_canvas.png", wx(0), wy(0), 160, 320, 2);
        int dirOk = 0, moving = 0, cpuOk = 0, cpuN = 0;
        for (int k = 0; k < 8; k++) {
            fxs::vec2 d = fxs::fxScrollShift(FX_SCROLL0 + k, 0.15f); int dx = (int)d.x, dy = (int)d.y;
            int same = 0, n = 0, changed = 0;
            for (int y = k * 40 + 8; y < k * 40 + 28; y += 3) for (int x = 100; x < 300; x += 7) {
                size_t i0 = (size_t)y * 480 + x, i1 = (size_t)(y + dy) * 480 + x + dx;
                u32 a = fxEval(L.col[i0], L.fx[i0], x, y, 0.f), b = fxEval(L.col[i1], L.fx[i1], x + dx, y + dy, 0.15f), c = fxEval(L.col[i0], L.fx[i0], x, y, 0.15f);
                n++; if (a == b) same++; if (a != c) changed++;
                // the screen agrees with the CPU version (exports) at both times
                for (int ti = 0; ti < 2; ti++) {
                    u32 g = (ti ? s1 : s0)[(size_t)wy(y) * g_shotW + wx(x)], e = fxEval(L.col[i0], L.fx[i0], x, y, ti ? st1 : st0); cpuN++;
                    if (abs(CR(e) - CR(g)) <= 3 && abs(CG(e) - CG(g)) <= 3 && abs(CB(e) - CB(g)) <= 3) cpuOk++;
                    else if (cpuN - cpuOk < 4) LOG("  k%d (%d,%d) t%d: screen %08X cpu %08X", k, x, y, ti, g, e);
                }
            }
            if (same == n && (abs(dx) + abs(dy)) == (k & 1 ? 2 : 1)) dirOk++;
            if (changed > n / 10) moving++;
        }
        // the shader row's page two: the arrows first
        g_rowPage[ROW_FX] = 1; g_fx = FX_SCROLL0 + 2; g_pattern = 4; g_fg = HEX(0xD02020); g_bg = HEX(0x2040E0); frames(1); shotPng("50_scroll_bar_app.png");
        shotCrop("50_scroll_bar.png", 0, UH - 110, 420, 76, 2);
        LOG("scroll paints: test pattern %d, well order %d, %d/8 directions slide 1 px exactly, %d/8 moving, CPU matches %d/%d", tp, order, dirOk, moving, cpuOk, cpuN);
        check(order && dirOk == 8 && moving == 8 && cpuOk == cpuN, "the first 8 wells on the shader row's page two scroll the pattern up, up-right, right ... up-left");
        g_fx = kfx; g_pattern = kpat; g_rowPage[ROW_FX] = kpage; g_fg = kf; g_bg = kb;
        applyShape(keepDoc); afterDocChange(); g_zoom = keepZ; clampPan(); frames(1);
    }
    // the UI font is W95font: pixel exact (no AA), 1 px between letters, the same size as before, bold only in title bars
    {
        int bad = 0, n = 0, boldDiff = 0;
        for (int c = 33; c < 127; c++) {
            const Glyph& G = g_glyphs[c]; if (!G.adv) { bad++; LOG("ui font: no glyph for '%c'", c); continue; } n++;
            bool ink = false; for (u8 v : G.px) { if (v > 1) bad++; if (v) ink = true; }
            int left = G.w, right = 0; for (int r = 0; r < FONT_H; r++) for (int i = 0; i < G.w; i++) if (G.px[(size_t)r * G.w + i]) { left = tmin(left, i); right = tmax(right, i + 1); }
            if (!ink || left != 0 || right != G.w || G.adv != G.w + 1) bad++;
            const Glyph& B = g_glyphsBold[c]; if (B.px != G.px) boldDiff++; if (!B.adv) bad++;   /* title bars need every character too */
        }
        frames(1); shotPng("53_font_app.png"); shotCrop("53_font_menu.png", 0, 0, 420, 44, 3);
        LOG("ui font: %d glyphs, %d bad, cap height %d, %d differ in bold", n, bad, CAP_H, boldDiff);
        check(n == 94 && bad == 0 && CAP_H == 9 && boldDiff > 40, "UI font: W95font, pixel exact, 1 px letter spacing, capitals 9 px like before, a bold set for title bars");
    }
    // the layer buttons and the layer rows touch, like the toolbox (goochie)
    {
        DocShape keepDoc = captureShape();
        docAddLayer(); docAddLayer(); g_doc.layers[1]->visible = false; frames(2);
        shotPng("52_layers_app.png"); shotCrop("52_layers.png", LY.layers.x0 - 2, LY.layers.y0, LY.layers.w() + 4, LY.layers.h(), 4);
        bool touch = true;
        for (int i = 0; i < 6; i++) { IRect a = LY.layBtn[i]; if (a.w() != 21 || a.h() != 21) touch = false; }
        if (LY.layBtn[1].x0 != LY.layBtn[0].x1 || LY.layBtn[2].y0 != LY.layBtn[0].y1) touch = false;
        if (layerRow(1).y0 != layerRow(0).y1 || layerEye(layerRow(0)).x1 != layerRow(0).x0 + 21) touch = false;
        // the eye still toggles
        IRect e = layerEye(layerRow(0)); int top = rowToLayer(0); bool v0 = g_doc.layers[top]->visible; uiClick(e); bool toggled = g_doc.layers[top]->visible != v0;
        check(touch && toggled, "layer buttons and layer rows are 21 x 21 tiles with no gaps; the eye still toggles");
        applyShape(keepDoc); afterDocChange(); frames(1);
    }
    // drag the dots at the canvas edges to resize it (goochie)
    {
        DocShape keepDoc = captureShape(); float keepZ = g_zoom, keepPX = g_panX, keepPY = g_panY;
        docNew(200, 100, HEX(0xFFFFFF)); afterDocChange(); g_zoom = 1.f; clampPan(); frames(2);
        activeLayer().col[0] = HEX(0xFF0000); activeLayer().gpuDirty = mkRect(0, 0, 1, 1);
        u32 bgKeep = g_bg; g_bg = HEX(0x00FF00);
        auto dragHandle = [&](int i, int dx, int dy) {
            IRect h = canvasHandle(i); float x = (h.x0 + 1.5f) * g_scale, y = (h.y0 + 1.5f) * g_scale;
            appMouseMove((int)x, (int)y); appMouseButton(0, true, (int)x, (int)y, false);
            appMouseMove((int)x + dx / 2, (int)y + dy / 2); frames(1); appMouseMove((int)x + dx, (int)y + dy); frames(1);
            appMouseButton(0, false, (int)x + dx, (int)y + dy, false); frames(2);
        };
        dragHandle(7, 50, 30); int w1 = g_doc.w, h1 = g_doc.h;
        u32 grown = activeLayer().col[(size_t)120 * g_doc.w + 240];
        dragHandle(3, -20, 0); int w2 = g_doc.w; u32 moved = activeLayer().col[20], left = activeLayer().col[0];
        shotPng("48_canvas_handles.png");
        dragHandle(1, 0, 40); int h3 = g_doc.h; u32 cropped = activeLayer().col[0];
        cmdUndo(); int hU = g_doc.h; cmdUndo(); int wU = g_doc.w; u32 back = activeLayer().col[0];
        // a press on the picture right next to a handle still paints
        setTool(T_PENCIL); int before = g_doc.h;
        LOG("canvas handles: 200x100 -> corner %dx%d (new area %06X) -> left %d wide (old corner now at x 20: %06X, x 0: %06X) -> top %d tall (top-left %06X), undo %d tall, %d wide (corner %06X)",
            w1, h1, grown & 0xFFFFFF, w2, moved & 0xFFFFFF, left & 0xFFFFFF, h3, cropped & 0xFFFFFF, hU, wU, back & 0xFFFFFF);
        u32 RED = HEX(0xFF0000) & 0xFFFFFF, GRN = HEX(0x00FF00) & 0xFFFFFF;
        check(w1 == 250 && h1 == 130 && (grown & 0xFFFFFF) == GRN && w2 == 270 && (moved & 0xFFFFFF) == RED && (left & 0xFFFFFF) == GRN
              && h3 == 90 && hU == 130 && wU == 250 && (back & 0xFFFFFF) == RED && before == 130,
              "canvas handles: drag a corner or edge dot to resize; left / top grow or crop that side, undo puts it back");
        g_bg = bgKeep; applyShape(keepDoc); afterDocChange(); g_zoom = keepZ; g_panX = keepPX; g_panY = keepPY; clampPan(); frames(2);
    }
    // Text tool fonts: the installed fonts list, sizes in pixels, smooth / crisp, the font picker, and text painted with it
    {
        const auto& FL = installedFonts();
        std::string keepFont = g_textFont; int keepSize = g_textSize; bool keepAA = g_textAA;
        g_textFont.clear(); g_textAA = true;
        g_textSize = 24; int h24 = textGlyph('H', true).h; g_textSize = 96; int h96 = textGlyph('H', true).h;
        // 31 px is off Determination's 12 px pixel grid, so edges fall between pixels
        g_textSize = 31; const TGlyph& Ga = textGlyph('O', true); int mid = 0; for (u8 a : Ga.cov) if (a > 20 && a < 235) mid++;
        g_textAA = false; const TGlyph& Gc = textGlyph('O', false); int midC = 0; for (u8 a : Gc.cov) if (a && a != 255) midC++;
        LOG("text fonts: %d installed, H height %d px at 24 vs %d px at 96, smooth O has %d in-between pixels, crisp %d", (int)FL.size() - 1, h24, h96, mid, midC);
        check(h24 > 8 && abs(h96 - 4 * h24) <= 4 && mid > 10 && midC == 0, "text: the size is real pixels (4x the size = 4x as tall); smooth has soft edges, crisp none");
        // pick a font in the picker: type to filter, pick a size, OK
        FontDialog* fd = new FontDialog(); pushDialog(fd); frames(1);
        typeText("arial"); frames(1);
        std::string picked = fd->selPath, pickedName = fontDisplayName(picked);
        uiClick(fd->fSize()); typeText("64"); frames(1);
        shotPng("42_font_dialog.png");
        appKey(K_ENTER, true, 0); frames(1);
        bool hasArial = !picked.empty();
        LOG("font picker: filter 'arial' picked %s (%s), size now %d", pickedName.c_str(), picked.c_str(), g_textSize);
        check(g_textSize == 64 && g_textFont == picked && (hasArial || FL.size() <= 1), "font picker: typing filters the list, the size box sets the size, OK uses them");
        // paint text in it and compare with the built-in font at the same size
        bool shot = false;
        auto paintCount = [&](const char* s) {
            Layer& PL = *g_doc.layers[g_doc.active]; std::vector<u32> before = PL.col;
            setTool(T_TEXT); g_fx = 0; g_pattern = 0; g_fg = HEX(0x101010);
            appMouseMove(wx(40), wy(60)); appMouseButton(0, true, wx(40), wy(60), false); appMouseButton(0, false, wx(40), wy(60), false);
            typeText(s); frames(1); if (!shot) { shotPng("42_font_text.png"); shot = true; }
            appKey(K_ESC, true, 0); frames(1);
            int n = 0; for (size_t i = 0; i < before.size(); i++) if (PL.col[i] != before[i]) n++;
            cmdUndo(); frames(1); return n;
        };
        int nArial = paintCount("Hello"); std::string f2 = g_textFont; g_textFont.clear(); int nDet = paintCount("Hello"); g_textFont = f2;
        LOG("text painted: %s %d px changed, Determination %d px", pickedName.c_str(), nArial, nDet);
        check(nArial > 200 && nDet > 200 && (!hasArial || nArial != nDet), "text: paints in the picked font and size");
        // the Fonts toolbar over the canvas: font dropdown (names in their own fonts), size dropdown, smooth, drag by the grip
        {
            setTool(T_TEXT); g_textFont.clear(); g_textSize = 24; frames(1);
            auto clickUI = [&](int ux, int uy) { int x = (int)(ux * g_scale), y = (int)(uy * g_scale); appMouseMove(x, y); appMouseButton(0, true, x, y, false); appMouseButton(0, false, x, y, false); frames(1); };
            int fi = -1; for (int i = 0; i < (int)FL.size(); i++) if (lowerStr(FL[i].name) == "arial") fi = i;
            IRect fb = fbFont(); clickUI(fb.x0 + 40, fb.y0 + 10); bool opened = g_fbOpen == 1;
            for (int n = 0; n < 40; n++) frames(1);   // the names get drawn a few fonts per frame
            if (fi >= 0) { g_fbScroll = tmax(0, fi - 3); frames(3); }
            shotPng("43_fontbar_list.png");
            int names = 0; for (int k = g_fbScroll; k < g_fbScroll + fbFontRows() && k < (int)FL.size(); k++) { auto it = g_fontNameImgs.find(FL[k].path); if (it != g_fontNameImgs.end() && it->second.w > 0) names++; }
            if (fi >= 0) { IRect l = fbFontList(); clickUI(l.x0 + 30, l.y0 + 2 + (fi - g_fbScroll) * FB_ROW + 10); }
            bool pickedFont = fi < 0 || (g_textFont == FL[fi].path && g_fbOpen == 0);
            IRect sb = fbSize(); clickUI(sb.x0 + 10, sb.y0 + 10); bool sOpen = g_fbOpen == 2;
            int k48 = 0; for (int i = 0; i < FB_NSIZES; i++) if (FB_SIZES[i] == 48) k48 = i;
            { IRect l = fbSizeList(); clickUI(l.x0 + 10, l.y0 + 2 + (k48 - g_fbSScroll) * FB_SROW + 8); }
            bool pickedSize = g_textSize == 48 && g_fbOpen == 0;
            bool aa0 = g_textAA; clickUI(fbSmooth().x0 + 10, fbSmooth().y0 + 10); bool toggled = g_textAA != aa0; g_textAA = true;
            // click the list open, then click the canvas: the list closes and no text starts
            clickUI(fb.x0 + 40, fb.y0 + 10); IRect cv = LY.view; clickUI(cv.x0 + 400, cv.y0 + 300); bool closedOnly = g_fbOpen == 0 && !TS.textOn;
            // drag it by the grip
            IRect g0 = fbGrip(); int gx = (int)((g0.x0 + 4) * g_scale), gy = (int)((g0.y0 + 10) * g_scale);
            appMouseMove(gx, gy); appMouseButton(0, true, gx, gy, false); frames(1);
            appMouseMove(gx + (int)(200 * g_scale), gy + (int)(150 * g_scale)); frames(1); appMouseButton(0, false, gx + (int)(200 * g_scale), gy + (int)(150 * g_scale), false); frames(1);
            bool dragged = fontBar().x0 == g0.x0 - 2 + 200 && fontBar().y0 == g0.y0 - 2 + 150;
            // type with it
            clickUI(cv.x0 + 60, cv.y0 + 70); typeText("Fonts!"); frames(1); shotPng("43_fontbar_text.png"); appKey(K_ESC, true, 0); frames(1); cmdUndo(); frames(1);
            g_fbX = g_fbY = 0; frames(1);
            // vertical: the toolbar button, then letters stack down and Enter starts a column to the right
            clickUI(fbVert().x0 + 10, fbVert().y0 + 10); bool vOn = g_textVert;
            Layer& VL = *g_doc.layers[g_doc.active]; std::vector<u32> vb = VL.col;
            clickUI(cv.x0 + 100, cv.y0 + 60); typeText("ABCD\nEF"); frames(1); shotPng("44_vertical_text.png"); appKey(K_ESC, true, 0); frames(1);
            int vx0 = 1 << 30, vy0 = 1 << 30, vx1 = -1, vy1 = -1;
            for (int y = 0; y < g_doc.h; y++) for (int x = 0; x < g_doc.w; x++) if (VL.col[(size_t)y * g_doc.w + x] != vb[(size_t)y * g_doc.w + x]) { vx0 = tmin(vx0, x); vy0 = tmin(vy0, y); vx1 = tmax(vx1, x); vy1 = tmax(vy1, y); }
            cmdUndo(); frames(1);
            int vw = vx1 - vx0 + 1, vh = vy1 - vy0 + 1;
            // the picker's Vertical box
            g_textVert = false; FontDialog* fd2 = new FontDialog(); pushDialog(fd2); frames(1);
            uiClick(fd2->cVert()); frames(2); shotPng("44_vertical_dialog.png"); bool dlgV = fd2->vert; appKey(K_ENTER, true, 0); frames(1);
            bool dlgApplied = g_textVert; g_textVert = false;
            LOG("vertical: toolbar button %d, 'ABCD / EF' painted %d x %d px (size %d), picker box %d, applied %d", vOn, vw, vh, g_textSize, dlgV, dlgApplied);
            check(vOn && vh > 3 * g_textSize && vw > g_textSize && vw < vh && dlgV && dlgApplied, "vertical text: toolbar and picker both turn it on; letters stack down, Enter makes a second column");
            LOG("fonts toolbar: opened %d, %d of %d visible names drawn in their font, font picked %d, size list %d, size %d, smooth toggles %d, closes on outside click %d, dragged %d",
                opened, names, fbFontRows(), pickedFont, sOpen, pickedSize, toggled, closedOnly, dragged);
            check(opened && names >= fbFontRows() / 2 && pickedFont && sOpen && pickedSize && toggled && closedOnly && dragged,
                  "fonts toolbar: font list with names in their own fonts, size list, smooth, closes on an outside click, drags by its grip");
        }
        g_textFont = keepFont; g_textSize = keepSize; g_textAA = keepAA;
    }
    // text boxes: selecting text (first click, drag, double-click, Shift+arrows, Ctrl+A), typing over it, number-only boxes
    {
        OptionsDialog* od = new OptionsDialog(); pushDialog(od); frames(1);
        auto px = [&](int ux) { return (int)(ux * g_scale); };
        IRect rw = od->fW(), rh = od->fH(); int my = px(rw.y0 + rw.h() / 2);
        std::string w0 = od->fw.text;
        uiClick(rw); frames(1);
        bool firstAll = od->fw.focus && od->fw.selected() == w0;
        typeText("1a2b-3"); frames(1);
        bool typedOver = od->fw.text == "123";
        // drag across the first two digits
        int xa = px(rw.x0 + 3), xb = px(rw.x0 + 3 + textWidth("12"));
        appMouseMove(xa, my); appMouseButton(0, true, xa, my, false); frames(1);
        appMouseMove(xb, my); frames(1); appMouseButton(0, false, xb, my, false); frames(1);
        bool dragSel = od->fw.selected() == "12";
        typeText("9"); bool replaced = od->fw.text == "93";
        // double-click selects all; Shift+Left from the end selects one character
        int xm = px(rw.x0 + 8); appMouseMove(xm, my); appMouseButton(0, true, xm, my, false); appMouseButton(0, false, xm, my, false); appMouseButton(0, true, xm, my, true); appMouseButton(0, false, xm, my, false); frames(1);
        bool dblAll = od->fw.selected() == "93";
        appKey(K_END, true, 0); appKey(K_LEFT, true, MOD_SHIFT); bool shiftSel = od->fw.selected() == "3";
        appKey(K_BACK, true, 0); bool backSel = od->fw.text == "9";
        // the other box: Ctrl+A, and a paste that only keeps the digits
        uiClick(rh); frames(1); bool otherFocus = od->fh.focus && !od->fw.focus;
        appKey('A', true, MOD_CTRL); bool ctrlA = od->fh.selected() == od->fh.text && !od->fh.text.empty();
        od->fh.insert("x7 y8!"); bool pasteNum = od->fh.text == "78";
        frames(1); shotPng("41_textbox_app.png"); shotCrop("41_textbox.png", rw.x0 - 60, rw.y0 - 8, 200, 60, 3);
        appKey(K_ESC, true, 0); frames(1);
        // the colour editor's hex box only takes hex digits
        ColorDialog* cd = new ColorDialog(HEX(0x2080FF), "Edit Colors", nullptr); pushDialog(cd); frames(1);
        uiClick(cd->field(4)); frames(1); bool hexAll = cd->fhex.selected() == "2080FF";
        typeText("zz12GgAf9q"); bool hexOnly = cd->fhex.text == "12Af9";
        uiClick(cd->field(0)); frames(1); typeText("2x5"); bool redNum = cd->fr.text == "25";
        appKey(K_ESC, true, 0); frames(1);
        LOG("text boxes: first click all %d, typed over %d, drag %d, replace %d, dbl %d, shift %d, back %d, other %d, ctrl+A %d, paste %d, hex all %d, hex only %d (%s), red %d",
            firstAll, typedOver, dragSel, replaced, dblAll, shiftSel, backSel, otherFocus, ctrlA, pasteNum, hexAll, hexOnly, cd ? "" : "", redNum);
        check(firstAll && typedOver && dragSel && replaced && dblAll && shiftSel && backSel && otherFocus && ctrlA && pasteNum,
              "text boxes: select by first click, drag, double-click, Shift+arrows and Ctrl+A; typing replaces the selection; size boxes take only numbers");
        check(hexAll && hexOnly && redNum, "colour editor: hex box takes only hex digits, number boxes only numbers");
    }
    {   // the Save GIF.. menu item opens the save dialog with a .gif name and the GIF type
        int mi = -1; for (int i = 0; i < NMENU; i++) if (g_menu[i].id == M_SAVEGIF) mi = i;
        check(mi >= 0, "Save GIF.. is in the menu");
        if (mi >= 0) uiClick(g_menu[mi].r);
        FileDialog* fd = dynamic_cast<FileDialog*>(topDialog());
        check(fd && fd->type == 3 && fileExt(fd->name.text) == "gif", "Save GIF.. opens a GIF save dialog");
        frames(1); shotPng("07b_save_gif.png"); appKey(K_ESC, true, 0); frames(1);
    }
    // zoomed in with the grid
    zoomAt(8, wx(400), wy(300)); frames(2); shotPng("08_zoom.png");
    // spray can: a short hold and a long hold, then a quick sweep; the long hold should drip much further
    {
        zoomAt(1, wx(400), wy(300)); zoomFit(); frames(1);
        uiClick(LY.layBtn[0]); g_fx = 0; g_fg = HEX(0x20A020); setTool(T_AIRBRUSH); g_airSize = 12;
        Layer& L = activeLayer();
        auto hold = [&](float x, float y, int ticks) {
            appMouseMove(wx(x), wy(y)); appMouseButton(0, true, wx(x), wy(y), false);
            for (int i = 0; i < ticks; i++) sprayFrame(1.0 / 60);
            appMouseButton(0, false, wx(x), wy(y), false); frames(1);
        };
        auto reach = [&](int x0, int x1, int ytop) { int deep = 0; for (int y = ytop; y < g_doc.h; y++) for (int x = x0; x < x1; x++) if (CA(L.col[(size_t)y * g_doc.w + x])) deep = y; return deep; };
        hold(150, 120, 30); finishPending();
        // half a second fills the middle of the spray, and faint mist lands past its edge
        auto ring = [&](float cx, float cy, float r0, float r1, int& any, int& solid, int& tot) {
            any = solid = tot = 0;
            for (int y = (int)(cy - r1); y <= (int)(cy + r1); y++) for (int x = (int)(cx - r1); x <= (int)(cx + r1); x++) {
                float d = sqrtf((x + .5f - cx) * (x + .5f - cx) + (y + .5f - cy) * (y + .5f - cy)); if (d < r0 || d >= r1 || y > cy) continue;   // upper half: no drips there
                tot++; int a = CA(L.col[(size_t)y * g_doc.w + x]); if (a) any++; if (a >= 250) solid++;
            }
        };
        int any, solid, tot; ring(150, 120, 0, 12 * 0.6f, any, solid, tot);
        LOG("spray: half a second covers %d of %d middle pixels solidly", solid, tot);
        check(solid > tot * 0.9, "spray can: lays down a solid patch in half a second");
        ring(150, 120, 14, 30, any, solid, tot);
        LOG("spray: overspray %d%%: %d of %d pixels past the edge got mist (%d solid)", g_overspray, any, tot, solid);
        check(any > tot / 6 && solid < any / 2, "spray can: faint overspray past the edge");
        int keepOs = g_overspray;
        g_overspray = 0; hold(560, 330, 30); finishPending(); int a0, s0, t0; ring(560, 330, 15, 40, a0, s0, t0);
        g_overspray = 100; hold(680, 330, 30); finishPending(); int a1, s1, t1; ring(680, 330, 15, 40, a1, s1, t1);
        LOG("spray: overspray 0 -> %d mist pixels, overspray 100 -> %d", a0, a1);
        check(a0 < t0 / 20 && a1 > t1 / 3, "spray can: overspray setting changes the mist");
        g_overspray = keepOs;
        // scrubbing back and forth piles paint up along the band; it drips from the band's bottom edge, not just at the can
        {
            // holding still: how long until the paint is heavy enough to run
            appMouseMove(wx(60), wy(60)); appMouseButton(0, true, wx(60), wy(60), false);
            int ticks = 0; while (g_wetMax < WET_POOL && ticks < 600) { sprayFrame(1.0 / 60); ticks++; }
            appMouseButton(0, false, wx(60), wy(60), false); frames(1); finishPending();
            LOG("spray: paint piles up enough to run after %.2f s of holding still", ticks / 60.0);
            check(ticks <= 15, "spray can: paint piles up fast");
            g_poolDrips = 0; g_poolMinY = 1 << 30;
            appMouseMove(wx(170), wy(230)); appMouseButton(0, true, wx(170), wy(230), false);
            for (int pass = 0; pass < 6; pass++) for (int i = 0; i <= 30; i++) {
                float x = pass % 2 ? 290.f - i * 4 : 170.f + i * 4; appMouseMove(wx(x), wy(230)); sprayFrame(1.0 / 60);
            }
            appMouseButton(0, false, wx(170), wy(230), false); frames(1);
            int steps = 0; while (g_dripping && steps < 1200) { dripsSettle(1.0 / 60); steps++; }
            LOG("spray: scrubbing made %d drips from pooled paint, highest start y %d (band centre 230)", g_poolDrips, g_poolMinY);
            check(g_poolDrips >= 3 && g_poolMinY >= 230 + 3, "spray can: heavy paint drips from the bottom of the wet patch");
        }
        // caps: a sweep with each one; skinny must be thinner than stock, fat wider, flat cap tilted
        {
            int half[SPRAY_CAP_COUNT] = {};
            for (int c = 0; c < SPRAY_CAP_COUNT; c++) {
                g_sprayCap = c; float ly = 400.f + c * 55.f;
                appMouseMove(wx(500), wy(ly)); appMouseButton(0, true, wx(500), wy(ly), false);
                for (int i = 0; i <= 32; i++) { appMouseMove(wx(500 + i * 8), wy(ly)); sprayFrame(1.0 / 60); }
                appMouseButton(0, false, wx(756), wy(ly), false); frames(1); finishPending();
                int cnt = 0; for (int x = 600; x < 660; x++) for (int y = (int)ly - 40; y <= (int)ly; y++) if (CA(L.col[(size_t)y * g_doc.w + x]) >= 128) cnt++;
                half[c] = cnt / 60;
            }
            LOG("spray caps: solid half-thickness stock %d, skinny %d, fat %d, flat %d", half[0], half[1], half[2], half[3]);
            check(half[1] < half[0] && half[2] > half[0] && half[3] > 0, "spray can caps change the spray");
            g_sprayCap = 0;
        }
        hold(350, 120, 240);
        // after letting go the drips keep running and settle by themselves
        int atRelease = reach(320, 380, 120);
        check(g_dripping && g_act.on, "spray can: drips keep flowing after release");
        int steps = 0; while (g_dripping && steps < 1200) { dripsSettle(1.0 / 60); steps++; }
        int settled = reach(320, 380, 120);
        LOG("spray: drips at release y %d, settled y %d after %.2f s", atRelease, settled, steps / 60.0);
        check(!g_dripping && !g_act.on && settled > atRelease + 3 && steps > 10, "spray can: drips run on after release and settle");
        check(!g_undo.empty() && g_undo.back().what == "Spray Can", "spray can: the settled stroke is one undo step");
        g_fg = HEX(0xD02060); appMouseMove(wx(480), wy(100)); appMouseButton(0, true, wx(480), wy(100), false);
        for (int i = 0; i <= 60; i++) { appMouseMove(wx(480 + i * 4), wy(100 + (i % 20) * 3)); sprayFrame(1.0 / 60); }
        appMouseButton(0, false, wx(720), wy(160), false); frames(1); finishPending();
        int shortReach = reach(130, 170, 120), longReach = reach(320, 380, 120);
        LOG("spray: short hold drips to y %d, long hold to y %d", shortReach, longReach);
        check(longReach > 120 + 60 && longReach > shortReach + 30, "spray can: holding still makes longer drips");
        shotPng("11_spray.png"); shotCrop("11_spray_zoom.png", cxToUI(100) - 0, cyToUI(90), 300, 230, 2);
        shotCrop("11_spray_mist.png", cxToUI(510), cyToUI(280), 230, 120, 3);
        shotCrop("11_spray_pool.png", cxToUI(140), cyToUI(200), 180, 180, 3);
        shotCrop("11_spray_caps.png", cxToUI(450), cyToUI(360), 340, 240, 2);
        shotCrop("11_spray_options.png", LY.optA.x0 - 4, LY.optA.y0 - 4, 108, 76, 4);
        // dragging the overspray bar
        { IRect ob = oversprayBar(); appMouseMove(ob.x0 * g_scale + 2, ob.y0 * g_scale + 5); appMouseButton(0, true, ob.x0 * g_scale + 2, ob.y0 * g_scale + 5, false);
          appMouseMove((ob.x1 - 2) * g_scale, ob.y0 * g_scale + 5); appMouseButton(0, false, (ob.x1 - 2) * g_scale, ob.y0 * g_scale + 5, false);
          check(g_overspray == 100, "overspray bar drags to 100"); g_overspray = 40; }
        L.visible = false;
    }
    // bomb: drops a lit bomb, the fuse burns, then it blasts the paint on that layer (the layer stays)
    {
        g_doc.active = 1; Layer& L = activeLayer(); int nLayers = (int)g_doc.layers.size();
        std::vector<u32> before = L.col; size_t undos = g_undo.size();
        setTool(T_BOMB); g_bombSize = 160;
        appMouseMove(wx(640), wy(300)); appMouseButton(0, true, wx(640), wy(300), false); appMouseButton(0, false, wx(640), wy(300), false);
        check(g_bombs.size() == 1 && L.col == before, "bomb: placed, nothing happens yet");
        for (int i = 0; i < 60; i++) bombsUpdate(1.0 / 60);
        frames(1); shotPng("13_bomb_fuse.png"); shotCrop("13_bomb_fuse_zoom.png", cxToUI(600), cyToUI(260), 90, 70, 4);
        for (int i = 0; i < 60 && !g_bombs.empty(); i++) bombsUpdate(1.0 / 60);
        frames(1); shotPng("13_bomb_bang.png");
        int changed = 0, outside = 0, newCols = 0;
        std::unordered_set<u32> had(before.begin(), before.end());
        for (int y = 0; y < g_doc.h; y++) for (int x = 0; x < g_doc.w; x++) {
            size_t i = (size_t)y * g_doc.w + x; if (L.col[i] == before[i]) continue;
            if (!had.count(L.col[i])) newCols++;
            float d = sqrtf((x - 640.f) * (x - 640.f) + (y - 300.f) * (y - 300.f)); if (d < 80 * 1.9f) changed++; else outside++;
        }
        LOG("bomb: %d pixels blasted, %d changed outside the blast, %d in colours that weren't there before", changed, outside, newCols);
        check(g_bombs.empty() && changed > 2000 && outside == 0 && newCols == 0 && (int)g_doc.layers.size() == nLayers, "bomb: explodes into the paint (only moving it, never darkening) and keeps the layer");
        check(g_undo.size() == undos + 1 && g_undo.back().what == "Bomb", "bomb: one undo step");
        for (int i = 0; i < 30; i++) bombsUpdate(1.0 / 60);
        frames(1); shotPng("13_bomb_after.png"); shotCrop("13_bomb_after_zoom.png", cxToUI(500), cyToUI(160), 280, 280, 2);
        // a bigger blast is a bigger pile of the same bomb
        {
            bool okN = true, okIn = true, okMid = true, okShow = true, okBack = true; float ratio = 0, uneven = 0; int piles = 0; int prev = 0, most = 0;
            for (int s = 10; s <= 600; s++) {
                Bomb b; b.x = b.y = b.t = 0; b.R = s / 2.f; b.seed = 1234u + s; std::vector<PileSpot> p = bombPile(b);
                okN = okN && (int)p.size() == bombCount(s) && bombCount(s) >= prev; prev = bombCount(s); most = tmax(most, prev);
                float mx = 0, my = 0, x0 = 0, x1 = 0, y0 = 0, y1 = 0, near2 = 1e9f;
                for (size_t i = 0; i < p.size(); i++) {
                    const PileSpot& q = p[i]; mx += q.x / p.size(); my += q.y / p.size(); x0 = tmin(x0, q.x); x1 = tmax(x1, q.x); y0 = tmin(y0, q.y); y1 = tmax(y1, q.y);
                    if (p.size() > 1 && sqrtf(q.x * q.x + q.y * q.y) + bombSprite().bw / 2 > b.R) okIn = false;
                    for (size_t j = 0; j < i; j++) near2 = tmin(near2, hypotf(q.x - p[j].x, q.y - p[j].y));
                }
                if (fabsf(mx) > 1.f || fabsf(my) > 1.f) okMid = false;
                if (p.size() >= 6) { ratio += (x1 - x0) / tmax(1.f, y1 - y0); piles++; }
                if (near2 < bombSprite().bw * 0.45f) okShow = false;                 // none hidden behind another
                for (size_t i = 1; i < p.size(); i++) if (p[i].y < p[i - 1].y) okBack = false;
                // how far each bomb's nearest neighbour is: evenly spread they'd all be the same
                if (p.size() >= 6) { float lo = 1e9f, hi = 0; for (auto& q : p) { float d = 1e9f; for (auto& o : p) if (&o != &q) d = tmin(d, hypotf(o.x - q.x, o.y - q.y)); lo = tmin(lo, d); hi = tmax(hi, d); } uneven += (hi - lo) / bombSprite().bw; }
            }
            ratio /= piles; uneven /= piles; LOG("bomb piles: width / height %.2f on average, neighbour distance varies by %.2f of a bomb", ratio, uneven);
            check(okShow && ratio > 0.9f && ratio < 1.1f, "bomb: the piles are round on the whole, with every bomb showing");
            check(uneven > 0.2f, "bomb: the piles aren't spread evenly");
            check(okBack, "bomb: they drop in and are drawn back to front");
            check(okN && bombCount(10) == 1 && bombCount(40) == 1 && bombCount(120) == 3 && bombCount(200) == 6 && bombCount(400) == 10 && most == 21, "bomb: the pile only grows with the blast, 1 to 21 bombs");
            check(okIn && okMid, "bomb: every pile sits in the middle, inside its blast");
            static const int sizes[6] = { 40, 80, 120, 200, 400, 600 }; static const float at[6] = { 50, 120, 200, 300, 430, 580 };
            for (int k = 0; k < 6; k++) { g_bombSize = sizes[k]; bombAt(at[k], 400.f); }
            g_bombSize = 600; bombAt(690.f, 420.f); g_bombSize = 400; bombAt(715.f, 375.f);   // two piles that overlap
            appMouseMove(g_shotW - 4, g_shotH - 4);
            for (int i = 0; i < 22; i++) bombsUpdate(1.0 / 60);
            frames(1); shotPng("13_bomb_piles.png"); shotCrop("13_bomb_piles_drop.png", cxToUI(20), cyToUI(330), 640, 140, 2);
            for (int i = 0; i < 38; i++) bombsUpdate(1.0 / 60);
            frames(1); shotPng("13_bomb_piles.png"); shotCrop("13_bomb_piles_zoom.png", cxToUI(20), cyToUI(330), 640, 140, 2);
            for (int i = 0; i < 40; i++) bombsUpdate(1.0 / 60);
            frames(1); shotPng("13_bomb_piles_burnt.png"); shotCrop("13_bomb_piles_late.png", cxToUI(20), cyToUI(330), 640, 140, 2);
            g_bombs.clear(); g_parts.clear();
        }
        g_bombSize = 120;
    }
    // gradient: dragging only shows the line; letting go fills along it
    {
        zoomAt(1, wx(400), wy(300)); zoomFit(); frames(1);
        uiClick(LY.layBtn[0]); g_fx = 0; g_gradRadial = false; g_fg = HEX(0xFF0000); g_bg = HEX(0x0000FF); setTool(T_GRADIENT);
        Layer& L = activeLayer();
        appMouseMove(wx(200), wy(150)); appMouseButton(0, true, wx(200), wy(150), false);
        for (int k = 1; k <= 8; k++) appMouseMove(wx(200 + 50 * k), wy(150 + 25 * k));
        frames(1); shotPng("09_gradient_drag.png");
        bool untouched = true; for (u32 c : L.col) if (CA(c)) { untouched = false; break; }
        check(untouched && TS.gradLine, "gradient: only a guide line while dragging");
        appMouseButton(0, false, wx(600), wy(350), false); frames(1); shotPng("10_gradient_done.png");
        u32 a = L.col[(size_t)100 * g_doc.w + 100], m = L.col[(size_t)250 * g_doc.w + 400], b = L.col[(size_t)500 * g_doc.w + 700];
        LOG("gradient: before start %08X, middle %08X, past end %08X", a, m, b);
        check(CR(a) > 240 && CB(a) < 15 && CB(b) > 240 && CR(b) < 15 && CR(m) > 90 && CB(m) > 90, "gradient runs along the drawn line");
    }
    // the preview picture: a psychedelic Mona Lisa, painted with the real tools on a fresh 360 x 480 canvas
    {
        docNew(360, 480, HEX(0xFFFFFF)); afterDocChange(); frames(2);
        g_pattern = 0;
        auto shape = [](int tool, int fx, u32 col, std::vector<float> box, int sc = 1) {
            g_fx = fx; g_fxScale = sc; g_fg = g_bg = col; setTool(tool); g_fillStyle = 2; drag(box);
        };
        auto stroke = [](int fx, u32 col, int size, std::vector<float> pts, int sc = 1) {
            g_fx = fx; g_fxScale = sc; g_fg = col; setTool(T_BRUSH); g_brushSize = size; drag(pts);
        };
        const u32 SKIN = HEX(0xF0B070), HAIR = HEX(0x3A2410);
        // a plasma sky, aurora hills on both sides and a rainbow road winding off to the left
        g_fx = 4; g_fxScale = 2; g_fg = HEX(0xFF0000); setTool(T_FILL); drag({ 10, 10 });
        shape(T_ELLIPSE, 27, HEX(0x40C040), { 150, 420, -90, 210 }, 2);   /* dragged from the inside corner: a press off the canvas would not start a shape */
        shape(T_ELLIPSE, 27, HEX(0x2090A0), { 210, 190, 450, 400 }, 2);
        stroke(1, HEX(0xFF0000), 10, { 10, 370, 40, 352, 66, 336, 72, 320, 58, 306, 44, 292, 50, 278, 70, 268, 90, 262 });
        stroke(1, HEX(0xFF0000), 7, { 350, 330, 322, 318, 304, 302, 312, 288, 330, 276, 322, 262, 300, 254 });
        // a hypno halo, the hair behind, a galaxy dress
        shape(T_ELLIPSE, 26, HEX(0xFF00FF), { 70, 40, 290, 300 }, 2);
        shape(T_ELLIPSE, 31, HAIR, { 105, 70, 255, 330 });
        shape(T_ELLIPSE, 15, HEX(0x8020FF), { 20, 300, 340, 620 });
        shape(T_ELLIPSE, 29, HEX(0xFF4000), { 120, 300, 240, 340 });      // candy-striped neckline trim
        // skin: chest, neck, face (shimmering)
        shape(T_ELLIPSE, 24, SKIN, { 122, 280, 238, 338 });
        shape(T_RECT, 24, SKIN, { 157, 200, 203, 300 });
        shape(T_ELLIPSE, 24, SKIN, { 124, 92, 236, 236 });
        // hair over the top and down both sides of the face
        shape(T_ELLIPSE, 31, HAIR, { 120, 68, 240, 106 });
        shape(T_ELLIPSE, 31, HAIR, { 98, 112, 132, 330 });
        shape(T_ELLIPSE, 31, HAIR, { 228, 112, 262, 330 });
        // eyes, nose and the smile
        shape(T_ELLIPSE, 0, HEX(0xFFF4E0), { 147, 150, 171, 161 });
        shape(T_ELLIPSE, 0, HEX(0xFFF4E0), { 189, 150, 213, 161 });
        shape(T_ELLIPSE, 20, HEX(0x40A0FF), { 154, 150, 165, 161 });
        shape(T_ELLIPSE, 20, HEX(0x40A0FF), { 196, 150, 207, 161 });
        stroke(0, HEX(0x6A3A18), 2, { 166, 145, 152, 143 }); stroke(0, HEX(0x6A3A18), 2, { 194, 143, 208, 145 });
        stroke(0, HEX(0xB07040), 3, { 181, 162, 177, 186, 186, 191 });
        stroke(28, HEX(0x901020), 4, { 162, 206, 172, 210, 182, 211, 192, 209, 199, 204 });
        // folded hands
        shape(T_ELLIPSE, 24, SKIN, { 118, 420, 202, 462 });
        shape(T_ELLIPSE, 24, SKIN, { 168, 414, 252, 456 });
        for (int k = 0; k < 4; k++) stroke(0, HEX(0xB07040), 2, { 205.f + k * 11, 420.f + k * 2, 214.f + k * 11, 446.f });   // fingers
        // a neon frame round it all
        g_fx = 19; g_fxScale = 1; g_fg = HEX(0xFFD000); setTool(T_RECT); g_fillStyle = 0; g_lineWidth = 8; drag({ 4, 4, 356, 476 });
        g_fx = 0; g_fxScale = 1; g_lineWidth = 3; g_brushSize = 9;
        zoomFit(); frames(2); shotPng("15_mona_lisa.png");
        std::string err; bool okP = saveImageFile("test_results/15_mona_lisa_canvas.png", g_doc, 1.0f, err);
        int keepFps = g_gifFps; g_gifFps = 12;
        bool okG = saveImageFile("test_results/15_mona_lisa.gif", g_doc, 0.f, err); g_gifFps = keepFps;
        std::vector<u8> gf; readFile("test_results/15_mona_lisa.gif", gf);
        LOG("mona lisa: png %d, gif %d (%d bytes)", (int)okP, (int)okG, (int)gf.size());
        check(okP && okG && gf.size() > 1000, "mona lisa painted and saved");
    }
    // another preview picture: a president shooting hoops, painted with the real tools on a 480 x 360 canvas
    {
        docNew(480, 360, HEX(0xFFFFFF)); afterDocChange(); frames(2);
        g_pattern = 0; g_fx = 0; g_fxScale = 1;
        auto fillShape = [](int tool, u32 col, std::vector<float> box) { g_fx = 0; g_fg = g_bg = col; setTool(tool); g_fillStyle = 2; drag(box); };
        auto outline = [](int tool, u32 col, int lw, std::vector<float> box) { g_fx = 0; g_fg = col; setTool(tool); g_fillStyle = 0; g_lineWidth = lw; drag(box); };
        auto stroke = [](u32 col, int size, std::vector<float> pts) { g_fx = 0; g_fg = col; setTool(T_BRUSH); g_brushSize = size; drag(pts); };
        const u32 SKIN = HEX(0x7A4E34), SKIN_D = HEX(0x5A3624), SHIRT = HEX(0xF4F4F0), SHIRT_D = HEX(0xC8CCD4), SLACKS = HEX(0x24242E);
        // sky, a far wall of trees, the court
        g_fg = HEX(0x5C9EE8); g_bg = HEX(0xDDEEFF); g_gradRadial = false; setTool(T_GRADIENT); drag({ 240, 2, 240, 230 });
        fillShape(T_ELLIPSE, HEX(0x3C7A3C), { 100, 200, -60, 140 }); fillShape(T_ELLIPSE, HEX(0x356E35), { 60, 140, 260, 250 });
        fillShape(T_ELLIPSE, HEX(0x3C7A3C), { 240, 150, 520, 250 });
        fillShape(T_RECT, HEX(0x9A9EA4), { 1, 225, 479, 359 });                       // asphalt
        fillShape(T_RECT, HEX(0xB05040), { 1, 238, 479, 359 });                       // painted court
        stroke(HEX(0xFFFFFF), 3, { 2, 300, 120, 270, 260, 258, 400, 262, 478, 270 }); // the arc of the key
        stroke(HEX(0xFFFFFF), 3, { 330, 300, 340, 250 });
        // the hoop: pole, backboard, rim and net
        fillShape(T_RECT, HEX(0x50545A), { 438, 90, 450, 300 });
        fillShape(T_RECT, HEX(0xFAFAFA), { 372, 52, 452, 112 }); outline(T_RECT, HEX(0x50545A), 3, { 372, 52, 452, 112 });
        outline(T_RECT, HEX(0xD03020), 3, { 398, 74, 428, 100 });
        stroke(HEX(0xFFFFFF), 2, { 386, 118, 392, 146 }); stroke(HEX(0xFFFFFF), 2, { 398, 118, 400, 148 }); stroke(HEX(0xFFFFFF), 2, { 410, 118, 408, 148 });
        stroke(HEX(0xFFFFFF), 2, { 420, 118, 414, 146 }); stroke(HEX(0xFFFFFF), 2, { 388, 132, 418, 132 }); stroke(HEX(0xFFFFFF), 2, { 391, 144, 414, 144 });
        outline(T_ELLIPSE, HEX(0xF06010), 4, { 382, 110, 424, 122 });
        // his shadow on the court (he's in the air)
        fillShape(T_ELLIPSE, HEX(0x7A3A30), { 140, 318, 230, 334 });
        // legs (dark slacks, knees bent from the jump) and shoes
        stroke(SLACKS, 18, { 172, 204, 166, 240, 176, 276 }); stroke(SLACKS, 18, { 198, 204, 210, 238, 200, 270 });
        fillShape(T_ELLIPSE, HEX(0x101014), { 160, 272, 192, 288 }); fillShape(T_ELLIPSE, HEX(0x101014), { 186, 266, 218, 282 });
        // white shirt with the sleeves rolled up, tie, belt
        fillShape(T_RRECT, SHIRT, { 156, 122, 214, 206 });
        stroke(SHIRT_D, 2, { 160, 200, 170, 160 }); stroke(SHIRT_D, 2, { 210, 196, 204, 150 });   // creases
        fillShape(T_RECT, HEX(0x18181C), { 156, 198, 214, 206 });
        stroke(HEX(0x1E3A8A), 7, { 185, 130, 185, 178 }); fillShape(T_ELLIPSE, HEX(0x1E3A8A), { 181, 174, 190, 186 });
        // arms up for the shot: sleeves, rolled cuffs, forearms, hands
        stroke(SHIRT, 15, { 162, 132, 150, 108, 146, 92 }); stroke(SHIRT, 15, { 208, 132, 218, 108, 218, 90 });
        stroke(SHIRT_D, 15, { 146, 94, 146, 88 }); stroke(SHIRT_D, 15, { 218, 92, 218, 86 });
        stroke(SKIN, 10, { 146, 86, 152, 62, 160, 46 }); stroke(SKIN, 10, { 218, 84, 214, 62, 206, 46 });
        fillShape(T_ELLIPSE, SKIN, { 154, 34, 170, 52 }); fillShape(T_ELLIPSE, SKIN, { 198, 34, 214, 52 });
        // neck and head: short greying hair, the ears, a big grin
        fillShape(T_RECT, SKIN_D, { 176, 112, 194, 128 });
        fillShape(T_ELLIPSE, HEX(0x45403C), { 164, 62, 206, 92 });
        fillShape(T_ELLIPSE, SKIN, { 158, 82, 169, 102 }); fillShape(T_ELLIPSE, SKIN, { 201, 82, 212, 102 });
        fillShape(T_ELLIPSE, SKIN, { 165, 70, 205, 120 });
        fillShape(T_ELLIPSE, HEX(0x8A8680), { 166, 64, 204, 80 });                    // grey on top
        fillShape(T_ELLIPSE, SKIN, { 167, 74, 203, 120 });
        stroke(HEX(0x2A1A12), 2, { 174, 88, 181, 87 }); stroke(HEX(0x2A1A12), 2, { 189, 87, 196, 88 });   // brows
        fillShape(T_ELLIPSE, HEX(0x1A1010), { 176, 92, 180, 96 }); fillShape(T_ELLIPSE, HEX(0x1A1010), { 190, 92, 194, 96 });
        stroke(SKIN_D, 2, { 185, 96, 183, 104, 187, 105 });
        fillShape(T_ELLIPSE, HEX(0xFFFFFF), { 176, 107, 195, 114 }); outline(T_ELLIPSE, HEX(0x3A1E14), 1, { 176, 107, 195, 114 });
        // the ball, mid-flight on its way to the rim, with a faint arc behind it
        for (int k = 0; k < 6; k++) { float u = k / 6.f; float x = 186 + u * 120, y = 30 - u * 18 + u * u * 6;
            fillShape(T_ELLIPSE, HEX(0xF2C8A0), { x - 2, y - 2, x + 2, y + 2 }); }
        fillShape(T_ELLIPSE, HEX(0xE06A1C), { 300, 2, 334, 36 });
        stroke(HEX(0x2A140A), 2, { 317, 4, 317, 34 }); stroke(HEX(0x2A140A), 2, { 302, 19, 332, 19 });
        stroke(HEX(0x2A140A), 2, { 306, 7, 311, 19, 306, 31 }); stroke(HEX(0x2A140A), 2, { 328, 7, 323, 19, 328, 31 });
        g_fx = 0; g_lineWidth = 3; g_brushSize = 9; g_fg = HEX(0x000000); g_bg = HEX(0xFFFFFF);
        zoomFit(); frames(2); shotPng("16_hoops.png");
        std::string err; bool ok = saveImageFile("test_results/16_hoops_canvas.png", g_doc, 0.f, err);
        check(ok, "hoops picture painted and saved");
    }
    // and the sequel: a psychedelic dunk, with speech bubbles lettered by spray can
    {
        docNew(480, 400, HEX(0xFFFFFF)); afterDocChange(); frames(2);
        g_pattern = 0; g_fx = 0; g_fxScale = 1;
        auto fillShape = [](int tool, int fx, u32 col, std::vector<float> box, int sc = 1) { g_fx = fx; g_fxScale = sc; g_fg = g_bg = col; setTool(tool); g_fillStyle = 2; drag(box); };
        auto outline = [](int tool, u32 col, int lw, std::vector<float> box) { g_fx = 0; g_fxScale = 1; g_fg = col; setTool(tool); g_fillStyle = 0; g_lineWidth = lw; drag(box); };
        auto stroke = [](int fx, u32 col, int size, std::vector<float> pts) { g_fx = fx; g_fxScale = 1; g_fg = col; setTool(T_BRUSH); g_brushSize = size; drag(pts); };
        // spray-can lettering: each letter is a few strokes in a 0.6 x 1 box, sprayed along slowly so the paint builds up (and drips)
        auto sprayText = [](const char* s, float x, float y, float h, int size, int fx, u32 col) {
            g_fx = fx; g_fxScale = 1; g_fg = col; setTool(T_AIRBRUSH); g_airSize = size; g_sprayCap = 0; g_overspray = 25;
            auto line = [&](std::vector<float> p, float ox, int hold = 1) {
                auto X = [&](float u) { return ox + u * h; }; auto Y = [&](float v) { return y + v * h; };
                appMouseMove(wx(X(p[0])), wy(Y(p[1]))); appMouseButton(0, true, wx(X(p[0])), wy(Y(p[1])), false);
                for (int k = 0; k < hold; k++) sprayFrame(1.0 / 60);
                for (size_t i = 2; i + 1 < p.size(); i += 2) {
                    float x0 = X(p[i - 2]), y0 = Y(p[i - 1]), x1 = X(p[i]), y1 = Y(p[i + 1]);
                    int n = tmax(1, (int)(sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0)) / 2.5f));
                    for (int k = 1; k <= n; k++) { appMouseMove(wx(x0 + (x1 - x0) * k / n), wy(y0 + (y1 - y0) * k / n)); sprayFrame(1.0 / 60); }
                }
                appMouseButton(0, false, wx(X(p[p.size() - 2])), wy(Y(p[p.size() - 1])), false); frames(1);
            };
            for (const char* c = s; *c; c++, x += h * 0.78f) {
                switch (*c) {
                case 'I': line({ .3f, 0, .3f, 1 }, x); break;
                case 'T': line({ 0, 0, .6f, 0 }, x); line({ .3f, 0, .3f, 1 }, x); break;
                case '\'': line({ .16f, -.04f, .14f, .04f, .1f, .14f }, x - h * .12f, 3); x -= h * .3f; break;
                case 'S': line({ .6f, .12f, .45f, 0, .15f, 0, 0, .15f, .05f, .38f, .55f, .6f, .6f, .85f, .45f, 1, .15f, 1, 0, .88f }, x); break;
                case 'J': line({ .6f, 0, .6f, .8f, .45f, 1, .15f, 1, 0, .8f }, x); break;
                case 'O': { std::vector<float> p; for (int k = 0; k <= 20; k++) { float a = k * 6.2831853f / 20; p.push_back(.3f + .3f * sinf(a)); p.push_back(.5f - .5f * cosf(a)); } line(p, x); break; }
                case 'E': line({ .6f, 0, 0, 0, 0, 1, .6f, 1 }, x); line({ 0, .5f, .45f, .5f }, x); break;
                case 'V': line({ 0, 0, .3f, 1, .6f, 0 }, x); break;
                case 'R': line({ 0, 1, 0, 0, .45f, 0, .6f, .14f, .6f, .36f, .45f, .5f, 0, .5f }, x); line({ .2f, .5f, .6f, 1 }, x); break;
                case ' ': x -= h * .3f; break;
                }
            }
            finishPending(); frames(1);
        };
        const u32 BSKIN = HEX(0x9A6440), OSKIN = HEX(0x7A4E34), OSKIN_D = HEX(0x5A3624), GOLD = HEX(0xE8B030);
        // psychedelic arena: plasma sky, a hypno vortex behind the dunk, a two-colour checker floor
        g_fx = 4; g_fxScale = 3; g_fg = HEX(0xFF0000); setTool(T_FILL); drag({ 5, 5 });
        fillShape(T_ELLIPSE, 26, HEX(0xFF00C0), { 380, 240, 60, -80 }, 2);
        g_fx = 16; g_fxScale = 2; g_fg = HEX(0xFF00FF); g_bg = HEX(0x00FFFF); setTool(T_RECT); g_fillStyle = 2; drag({ 1, 340, 479, 399 });
        // the hoop on the left
        fillShape(T_RECT, 19, HEX(0x8090A0), { 30, 90, 42, 340 });
        fillShape(T_RECT, 0, HEX(0xFAFAFA), { 16, 36, 112, 98 }); outline(T_RECT, HEX(0x303030), 3, { 16, 36, 112, 98 });
        outline(T_RECT, HEX(0xD03020), 3, { 46, 58, 84, 88 });
        for (int k = 0; k < 5; k++) stroke(0, HEX(0xFFFFFF), 2, { 92.f + k * 13, 116, 98.f + k * 9, 150 });
        stroke(0, HEX(0xFFFFFF), 2, { 96, 130, 144, 130 }); stroke(0, HEX(0xFFFFFF), 2, { 99, 145, 140, 145 });
        // Obama under the rim, arms up, too late
        stroke(0, HEX(0x24242E), 18, { 140, 330, 134, 366, 128, 392 }); stroke(0, HEX(0x24242E), 18, { 168, 330, 176, 366, 182, 392 });
        fillShape(T_RRECT, 10, HEX(0xF0F0FF), { 122, 262, 186, 338 });                  // a hue-spinning dress shirt
        stroke(1, HEX(0xFF0000), 7, { 154, 268, 154, 318 });                             // rainbow tie
        stroke(10, HEX(0xF0F0FF), 14, { 128, 270, 112, 240, 106, 214 }); stroke(10, HEX(0xF0F0FF), 14, { 180, 270, 196, 242, 202, 216 });
        stroke(0, OSKIN, 10, { 106, 214, 102, 196 }); stroke(0, OSKIN, 10, { 202, 216, 208, 198 });
        fillShape(T_ELLIPSE, 0, OSKIN, { 94, 184, 110, 200 }); fillShape(T_ELLIPSE, 0, OSKIN, { 200, 186, 216, 202 });
        fillShape(T_RECT, 0, OSKIN_D, { 146, 252, 162, 266 });
        fillShape(T_ELLIPSE, 0, HEX(0x45403C), { 134, 206, 174, 234 });
        fillShape(T_ELLIPSE, 0, OSKIN, { 128, 226, 139, 244 }); fillShape(T_ELLIPSE, 0, OSKIN, { 169, 226, 180, 244 });
        fillShape(T_ELLIPSE, 0, HEX(0x8A8680), { 136, 208, 172, 222 });
        fillShape(T_ELLIPSE, 0, OSKIN, { 136, 214, 172, 260 });
        fillShape(T_ELLIPSE, 0, HEX(0xFFFFFF), { 143, 226, 152, 233 }); fillShape(T_ELLIPSE, 0, HEX(0xFFFFFF), { 157, 226, 166, 233 });
        fillShape(T_ELLIPSE, 0, HEX(0x1A1010), { 146, 225, 150, 229 }); fillShape(T_ELLIPSE, 0, HEX(0x1A1010), { 160, 225, 164, 229 });   // looking up
        stroke(0, HEX(0x2A1A12), 2, { 143, 221, 151, 219 }); stroke(0, HEX(0x2A1A12), 2, { 158, 219, 166, 221 });
        fillShape(T_ELLIPSE, 0, HEX(0x3A1010), { 149, 244, 160, 255 });                 // jaw dropped
        // Beyonce flying in from the right and throwing it down
        stroke(0, BSKIN, 14, { 284, 150, 330, 150, 372, 170 }); stroke(0, BSKIN, 14, { 280, 160, 312, 190, 340, 224 });
        fillShape(T_ELLIPSE, 5, GOLD, { 362, 160, 392, 182 }); fillShape(T_ELLIPSE, 5, GOLD, { 328, 216, 356, 240 });   // sparkly boots
        stroke(5, GOLD, 34, { 236, 104, 262, 128, 286, 152 });                          // sparkly gold bodysuit
        stroke(0, BSKIN, 10, { 248, 110, 270, 82, 292, 62 }); fillShape(T_ELLIPSE, 0, BSKIN, { 287, 52, 301, 66 });   // other arm flung back
        stroke(0, BSKIN, 10, { 226, 104, 186, 98, 146, 96 });                           // dunking arm
        fillShape(T_ELLIPSE, 0, HEX(0xE06A1C), { 108, 80, 140, 112 });                  // the ball, going through
        stroke(0, HEX(0x2A140A), 2, { 124, 81, 124, 111 }); stroke(0, HEX(0x2A140A), 2, { 109, 96, 139, 96 });
        fillShape(T_ELLIPSE, 0, BSKIN, { 136, 88, 154, 106 });
        outline(T_ELLIPSE, HEX(0xF06010), 4, { 86, 108, 152, 120 });                    // rim in front of the ball
        fillShape(T_ELLIPSE, 12, GOLD, { 188, 34, 262, 124 });                          // big glossy golden waves
        stroke(12, GOLD, 12, { 252, 60, 270, 90, 262, 120, 276, 140 });
        fillShape(T_ELLIPSE, 0, BSKIN, { 196, 58, 232, 104 });
        fillShape(T_ELLIPSE, 12, GOLD, { 194, 44, 240, 70 });
        stroke(0, HEX(0x1A0C08), 2, { 203, 76, 211, 75 }); stroke(0, HEX(0x1A0C08), 2, { 217, 75, 225, 76 });
        fillShape(T_ELLIPSE, 0, HEX(0x1A0C08), { 205, 78, 210, 82 }); fillShape(T_ELLIPSE, 0, HEX(0x1A0C08), { 218, 78, 223, 82 });
        stroke(0, HEX(0x7A4A30), 2, { 214, 82, 212, 90, 216, 91 });
        fillShape(T_ELLIPSE, 0, HEX(0xC02040), { 206, 94, 222, 100 });                  // fierce red lips
        // speech bubbles, lettered with a rainbow spray can
        g_fx = 0; g_fxScale = 1; g_fg = HEX(0x000000); g_bg = HEX(0xFFFFFF); setTool(T_BUBBLE); g_fillStyle = 1; g_lineWidth = 3; drag({ 240, 4, 474, 64 });
        g_fx = 0; g_fg = HEX(0x000000); g_bg = HEX(0xFFFFFF); setTool(T_BUBBLE); g_fillStyle = 1; g_lineWidth = 3; drag({ 192, 270, 472, 334 });
        sprayText("IT'S JOEVER", 262, 18, 24, 3, 1, HEX(0xFF0000));
        sprayText("IT'S JOEVER", 222, 286, 28, 4, 1, HEX(0xFF0000));
        g_fx = 0; g_lineWidth = 3; g_brushSize = 9; g_airSize = 24; g_overspray = 40; g_fg = HEX(0x000000); g_bg = HEX(0xFFFFFF);
        zoomFit(); frames(2); shotPng("17_joever.png"); shotCrop("17_joever_text.png", cxToUI(250), cyToUI(8), 120, 50, 4);
        std::string err; bool okP = saveImageFile("test_results/17_joever_canvas.png", g_doc, 1.0f, err);
        int keepFps = g_gifFps; g_gifFps = 12;
        bool okG = saveImageFile("test_results/17_joever.gif", g_doc, 0.f, err); g_gifFps = keepFps;
        std::vector<u8> gf; readFile("test_results/17_joever.gif", gf);
        LOG("joever: png %d, gif %d (%d bytes)", (int)okP, (int)okG, (int)gf.size());
        check(okP && okG, "joever picture painted and saved");
    }
    // pixel sort, pixel drain and the airplane, on a fresh canvas with a gradient and some shapes
    {
        docNew(480, 360, HEX(0xFFFFFF)); afterDocChange(); frames(2);
        g_pattern = 0; g_fx = 0; g_fxScale = 1;
        g_fg = HEX(0x2030A0); g_bg = HEX(0xFFD040); g_gradRadial = false; setTool(T_GRADIENT); drag({ 10, 10, 470, 350 });
        g_fg = g_bg = HEX(0xE02060); setTool(T_ELLIPSE); g_fillStyle = 2; drag({ 60, 60, 200, 200 });
        g_fg = g_bg = HEX(0x20C080); setTool(T_RECT); g_fillStyle = 2; drag({ 260, 40, 420, 150 });
        g_fx = 1; g_fg = HEX(0xFF0000); setTool(T_BRUSH); g_brushSize = 18; drag({ 40, 260, 160, 230, 280, 270, 440, 240 }); g_fx = 0;
        Layer& L = activeLayer(); const int W = g_doc.w;
        // pixel sort: rows keep exactly the same pixels, just in sorted order
        std::vector<u32> before = L.col; size_t undos = g_undo.size();
        setTool(T_PIXSORT); g_sortDir = 0; g_sortThresh = 40; drag({ 40, 40, 300, 300 });
        int changed = 0, rowsBad = 0, notSorted = 0;
        for (int y = 40; y <= 300; y++) {
            std::vector<u32> a(&before[(size_t)y * W + 40], &before[(size_t)y * W + 301]), b(&L.col[(size_t)y * W + 40], &L.col[(size_t)y * W + 301]);
            for (size_t k = 0; k < a.size(); k++) if (a[k] != b[k]) changed++;
            std::sort(a.begin(), a.end()); std::vector<u32> bs = b; std::sort(bs.begin(), bs.end()); if (a != bs) rowsBad++;
            for (size_t k = 1; k < b.size(); k++) if (lumaOf(b[k - 1]) >= g_sortThresh && lumaOf(b[k]) >= g_sortThresh && lumaOf(b[k]) < lumaOf(b[k - 1])) notSorted++;
        }
        LOG("pixel sort: %d pixels moved, %d rows lost or gained pixels, %d out-of-order neighbours", changed, rowsBad, notSorted);
        check(changed > 5000 && rowsBad == 0 && notSorted == 0, "pixel sort: sorts the runs in place");
        check(g_undo.size() == undos + 1 && g_undo.back().what == "Pixel Sort", "pixel sort: one undo step");
        frames(1); shotPng("18_pixel_sort.png");
        // pixel drain: hold the brush still for a second; paint runs down below it, nothing changes above it
        before = L.col; undos = g_undo.size();
        setTool(T_DRAIN); g_drainSize = 40;
        appMouseMove(wx(120), wy(185)); appMouseButton(0, true, wx(120), wy(185), false);
        for (int i = 0; i < 60; i++) { drainFrame(1.0 / 60); if (i % 20 == 19) frames(1); }
        appMouseMove(wx(145), wy(185)); for (int i = 0; i < 30; i++) drainFrame(1.0 / 60);
        appMouseButton(0, false, wx(145), wy(185), false); frames(1);
        int below = 0, above = 0;
        for (int y = 0; y < g_doc.h; y++) for (int x = 80; x < 190; x++) { size_t i = (size_t)y * W + x; if (L.col[i] != before[i]) { if (y < 164) above++; else below++; } }
        LOG("pixel drain: %d pixels changed under / below the brush, %d above it", below, above);
        check(below > 1500 && above == 0, "pixel drain: paint drains downward only");
        check(g_undo.size() == undos + 1 && g_undo.back().what == "Pixel Drain", "pixel drain: one undo step");
        frames(1); shotPng("18_pixel_drain.png");
        // airplane: a loop-the-loop path; the plane flies it and off the canvas, then the contrail is painted
        before = L.col; undos = g_undo.size();
        g_fg = HEX(0xFFFFFF); g_fx = 0; setTool(T_PLANE); g_planeSize = 10;
        { std::vector<float> path = { 40, 320 }; for (int k = 1; k <= 40; k++) { float t = k / 40.f, a = t * 6.2831853f; path.push_back(40 + t * 300 + sinf(a) * 60); path.push_back(250 - t * 120 - (1 - cosf(a)) * 60); } drag(path); }
        check(g_planes.size() == 1 && g_undo.size() == undos, "airplane: takes off");
        { Plane a, b; a.size = 2; b.size = 80; check(planeLength(a) == planeLength(b), "airplane: the size only changes the contrail, not the plane"); }
        for (int i = 0; i < 50; i++) planesUpdate(1.0 / 60);
        frames(1); shotPng("18_airplane_flying.png");
        int steps = 0; while (!g_planes.empty() && steps < 1200) { planesUpdate(1.0 / 60); steps++; }
        int trail = 0; for (size_t i = 0; i < L.col.size(); i++) if (L.col[i] != before[i]) trail++;
        LOG("airplane: landed after %.1f s, contrail %d pixels", steps / 60.0 + 50 / 60.0, trail);
        check(g_planes.empty() && trail > 3000 && g_undo.size() == undos + 1 && g_undo.back().what == "Bottle Rocket", "airplane: flies off and paints its contrail as one undo step");
        frames(1); shotPng("18_airplane_done.png");
        // picking a shader and a dither pattern keeps the airplane, and its contrail is painted with both
        uiClick(fxWell(1)); uiClick(patCell(4));
        check(g_tool == T_PLANE && g_fx == 1 && g_pattern == 4, "airplane: picking a shader / pattern doesn't switch to the brush");
        before = L.col; undos = g_undo.size(); g_planeSize = 14;
        drag({ 40, 60, 200, 40, 300, 90 });
        for (int i = 0; i < 40; i++) planesUpdate(1.0 / 60);
        {
            int midFx = 0; for (size_t i = 0; i < L.col.size(); i++) if (L.col[i] != before[i] && (L.fx[i] & 255) == 1) midFx++;
            LOG("airplane: %d shader pixels already painted mid-flight", midFx);
            check(g_planes.size() == 1 && g_planes[0].flying && midFx > 200, "airplane: the contrail is painted with the shader right away, while it flies");
        }
        frames(1); shotPng("18_airplane_shader_app.png"); shotCrop("18_airplane_shader_flying.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(200) - cyToUI(0), 2);
        steps = 0; while (!g_planes.empty() && steps < 1200) { planesUpdate(1.0 / 60); steps++; }
        int fxPx = 0, bgPx = 0;
        for (size_t i = 0; i < L.col.size(); i++) if (L.col[i] != before[i]) { if ((L.fx[i] & 255) == 1) fxPx++; else if (L.col[i] == g_bg) bgPx++; }
        LOG("airplane with rainbow + pattern 4: %d shader pixels, %d pattern-gap pixels", fxPx, bgPx);
        check(fxPx > 500 && bgPx > 200 && g_undo.size() == undos + 1, "airplane: the contrail is painted with the shader and the dither pattern");
        frames(1); shotPng("18_airplane_shader_app.png"); shotCrop("18_airplane_shader.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(200) - cyToUI(0), 2);
        g_fx = 0; g_pattern = 0;
        // painting while a plane flies: the pencil line survives undoing the airplane, and the contrail undoes cleanly
        {
            std::vector<u32> b0 = L.col; size_t u0 = g_undo.size();
            g_fg = HEX(0xFF00FF); setTool(T_PLANE); g_planeSize = 20; drag({ 20, 150, 460, 150 });
            for (int i = 0; i < 20; i++) planesUpdate(1.0 / 60);
            setTool(T_PENCIL); g_fg = HEX(0x00FF00); drag({ 240, 120, 240, 180 });
            int s = 0; while (!g_planes.empty() && s < 1200) { planesUpdate(1.0 / 60); s++; }
            bool lineThere = L.col[(size_t)150 * 480 + 240] == HEX(0x00FF00) || L.col[(size_t)125 * 480 + 240] == HEX(0x00FF00);
            cmdUndo();   // the airplane (it finished after the pencil line)
            int left = 0; for (size_t i = 0; i < L.col.size(); i++) if (L.col[i] == HEX(0xFF00FF)) left++;
            bool lineKept = L.col[(size_t)125 * 480 + 240] == HEX(0x00FF00);
            LOG("airplane + pencil at once: line drawn %d, magenta left after undo %d, line kept %d", (int)lineThere, left, (int)lineKept);
            check(g_undo.size() == u0 + 1 && left == 0 && lineKept, "airplane: you can paint while it flies; undoing it leaves your other painting alone");
            cmdUndo(); check(L.col == b0, "airplane: undo back to before both");
        }
        // two planes flying head on crash and burst into splatter (each its own paint, each its own undo step)
        {
            std::vector<u32> b0 = L.col; size_t u0 = g_undo.size();
            setTool(T_PLANE); g_planeSize = 10; g_fx = 0; g_pattern = 0;
            g_fg = HEX(0xFF2020); drag({ 30, 240, 120, 240 });
            g_fg = HEX(0x2040FF); drag({ 450, 236, 360, 236 });
            check(g_planes.size() == 2, "plane crash: two planes in the air");
            bool boomShot = false; int s = 0;
            while (!g_planes.empty() && s < 1200) {
                planesUpdate(1.0 / 60); s++;
                if (!boomShot && !g_planeBooms.empty()) { planesUpdate(1.0 / 60); frames(1); shotPng("18_airplane_app.png"); shotCrop("18_plane_crash_boom.png", cxToUI(140), cyToUI(160), cxToUI(340) - cxToUI(140), cyToUI(320) - cyToUI(160), 3); boomShot = true; }
            }
            int red = 0, blue = 0; for (size_t i = 0; i < L.col.size(); i++) { if (L.col[i] == HEX(0xFF2020)) red++; if (L.col[i] == HEX(0x2040FF)) blue++; }
            int midR = 0, midB = 0;   // splatter where they met, around x 240
            for (int y = 180; y < 300; y++) for (int x = 200; x < 290; x++) { u32 c = L.col[(size_t)y * 480 + x]; if (c == HEX(0xFF2020)) midR++; if (c == HEX(0x2040FF)) midB++; }
            LOG("plane crash: boom %d, red %d px (%d at the crash), blue %d px (%d at the crash), %d undo steps", (int)boomShot, red, midR, blue, midB, (int)(g_undo.size() - u0));
            check(boomShot && midR > 400 && midB > 400 && g_undo.size() == u0 + 2, "plane crash: they explode into splatter of both their paints where they meet");
            frames(1); shotPng("18_airplane_app.png"); shotCrop("18_plane_crash.png", cxToUI(0), cyToUI(140), cxToUI(480) - cxToUI(0), cyToUI(340) - cyToUI(140), 2);
            cmdUndo(); cmdUndo(); check(L.col == b0, "plane crash: undoes cleanly");
        }
        shotCrop("18_tools_icons.png", 0, 45, 115, 310, 3);
        g_fg = HEX(0x000000); g_bg = HEX(0xFFFFFF); setTool(T_PENCIL);
    }
    // grass: a meadow under a sky; it sways (and loops), the gaps show the sky, it's one undo step per stroke
    {
        docNew(480, 300, HEX(0xFFFFFF)); afterDocChange(); frames(2);
        g_pattern = 0; g_fx = 0; g_fxScale = 1;
        g_fg = HEX(0x60A8F0); g_bg = HEX(0xD8ECFF); g_gradRadial = false; setTool(T_GRADIENT); drag({ 240, 10, 240, 230 });
        g_fg = g_bg = HEX(0x6A4A2A); setTool(T_RECT); g_fillStyle = 2; drag({ 0, 250, 479, 299 });
        g_fg = g_bg = HEX(0xFFE060); setTool(T_ELLIPSE); drag({ 380, 30, 430, 80 });
        Layer& L = activeLayer(); std::vector<u32> before = L.col; size_t undos = g_undo.size();
        setTool(T_GRASS);
        g_fg = HEX(0x2E8B2E); g_grassSize = 60; g_grassDensity = 2; drag({ 0, 258, 120, 254, 240, 260, 360, 255, 480, 258 });
        g_fg = HEX(0x4CB84C); g_grassSize = 40; g_grassDensity = 3; drag({ 0, 272, 160, 270, 320, 275, 480, 271 });
        g_fg = HEX(0x80D040); g_grassSize = 24; g_grassDensity = 1; drag({ 0, 290, 240, 288, 480, 291 });
        int grown = 0; for (size_t i = 0; i < L.col.size(); i++) if ((L.fx[i] & 255) == FX_GRASS) grown++;
        LOG("grass: %d grass pixels, layer flagged %d", grown, (int)L.grass);
        check(grown > 8000 && L.grass && g_undo.size() == undos + 3 && g_undo.back().what == "Grass", "grass: three strokes grew three undo steps of grass");
        std::vector<u32> a, b, c; flatten(g_doc, a, 0.3f); flatten(g_doc, b, 1.3f); flatten(g_doc, c, 0.3f + (float)FX_LOOP);
        int moved = 0, loopBad = 0, skyGaps = 0;
        for (size_t i = 0; i < a.size(); i++) { if (a[i] != b[i]) moved++; if (a[i] != c[i]) loopBad++; }
        for (int y = 0; y < 300; y++) for (int x = 0; x < 480; x++) { size_t i = (size_t)y * 480 + x; if ((L.fx[i] & 255) == FX_GRASS && !CA(layerPxAt(g_doc, L, x, y, 1.3f))) skyGaps++; }
        LOG("grass: %d pixels sway between t 0.3 and 1.3, %d differ a loop later, %d gaps where it bent away are see-through", moved, loopBad, skyGaps);
        check(moved > 1500 && loopBad == 0 && skyGaps > 100, "grass: sways in the wind, loops, and where it bent away it's fully transparent");
        for (int k = 0; k < 3; k++) { g_fxTime = 0.3 + k * 0.7; frames(1); char nm[64]; snprintf(nm, sizeof nm, "20_grass_%d.png", k); shotPng("20_grass_app.png"); shotCrop(nm, cxToUI(0), cyToUI(150), cxToUI(480) - cxToUI(0), cyToUI(300) - cyToUI(150), 2); }
        shotPng("20_grass_app.png");
        std::string err; int keepFps = g_gifFps; g_gifFps = 12;
        bool okG = saveImageFile("test_results/20_grass.gif", g_doc, 0.f, err); g_gifFps = keepFps;
        check(okG, "grass: GIF saved");
        seamTest("20_grass");
        setTool(T_PENCIL); g_fg = HEX(0x000000); g_bg = HEX(0xFFFFFF);
    }
    // speech bubble styles: thought (cloud + puffs) and zigzag (shout), each one a little different
    {
        docNew(480, 320, HEX(0xFFFFFF)); afterDocChange(); frames(2);
        g_pattern = 0; g_fx = 0; g_fg = HEX(0x202020); g_bg = HEX(0xFFFFFF); setTool(T_BUBBLE); g_fillStyle = 1; g_lineWidth = 3; g_smooth = true;
        Layer& L = activeLayer();
        // the same box drawn twice per style, then compared (as masks, relative to the box)
        auto mask = [&](int x0, int y0) { std::vector<u8> m(140 * 120); for (int y = 0; y < 120; y++) for (int x = 0; x < 140; x++) m[(size_t)y * 140 + x] = L.col[(size_t)(y0 + y) * 480 + x0 + x] != HEX(0xFFFFFF); return m; };
        int outside = 0, inked[4] = { 0 }, diff[2] = { 0 };
        for (int s = 0; s < 2; s++) {
            g_bubbleStyle = s + 1;
            for (int k = 0; k < 2; k++) {
                int x0 = 10 + k * 160, y0 = 10 + s * 150; std::vector<u32> before = L.col;
                drag({ (float)x0, (float)y0, (float)(x0 + 139), (float)(y0 + 119) });
                for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) if (L.col[(size_t)y * 480 + x] != before[(size_t)y * 480 + x]) { inked[s * 2 + k]++; if (x < x0 || x > x0 + 139 || y < y0 || y > y0 + 119) outside++; }
            }
            std::vector<u8> a = mask(10, 10 + s * 150), b = mask(170, 10 + s * 150); for (size_t i = 0; i < a.size(); i++) if (a[i] != b[i]) diff[s]++;
        }
        // a thought bubble's trail is separate puffs: walking up from the bottom-left corner meets white between ink
        int gaps = 0; { bool wasInk = false; int runs = 0; for (int y = 129; y > 60; y--) { int x = 10 + (int)(140 * (0.08f + (129 - y) / 69.f * 0.22f)); bool ink = L.col[(size_t)y * 480 + x] == HEX(0x202020); if (ink && !wasInk) runs++; wasInk = ink; } gaps = runs; }
        g_bubbleStyle = 1; drag({ 330, 10, 469, 129 }); g_bubbleStyle = 2; drag({ 330, 160, 469, 299 }); g_bubbleStyle = 0;
        shotPng("46_bubbles_app.png"); shotCrop("46_bubbles.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(320) - cyToUI(0), 2);
        shotCrop("46_bubbles_zoom.png", cxToUI(330), cyToUI(10), 140, 90, 5);
        LOG("bubbles: thought %d / %d px, zigzag %d / %d px, %d outside the box; same box differs by %d (thought) and %d (zigzag) px; %d ink runs up the trail",
            inked[0], inked[1], inked[2], inked[3], outside, diff[0], diff[1], gaps);
        check(inked[0] > 1200 && inked[2] > 1200 && outside == 0 && diff[0] > 100 && diff[1] > 100 && gaps >= 2,
              "speech bubble: thought and zigzag styles stay in the box, the thought trail is separate puffs, and every bubble comes out a bit different");
        setTool(T_PENCIL);
    }
    // grass with shaders and dither, picked through the UI like any brush
    {
        docNew(480, 200, HEX(0x203040)); afterDocChange(); frames(2);
        Layer& L = activeLayer(); size_t undos = g_undo.size();
        setTool(T_GRASS); g_fg = HEX(0x40C040); g_bg = HEX(0xF0F0A0); g_grassSize = 70; g_grassDensity = 3;
        uiClick(fxWell(1)); uiClick(patCell(0));
        check(g_tool == T_GRASS && g_fx == 1, "grass: picking a shader keeps the grass tool");
        drag({ 0, 120, 160, 118, 240, 122 });
        g_fx = 3; drag({ 240, 122, 360, 119, 479, 121 });
        uiClick(fxWell(0)); uiClick(patCell(4));
        check(g_tool == T_GRASS && g_pattern == 4, "grass: picking a dither keeps the grass tool");
        drag({ 0, 190, 240, 188, 479, 191 });
        int shaded = 0, ids[32] = {}, gaps = 0;
        for (size_t i = 0; i < L.fx.size(); i++) {
            u32 f = L.fx[i]; if (!isGrassFx(f)) continue;
            int sid = grassShader(f); if (sid) { shaded++; ids[sid]++; }
            else if (CG(L.col[i]) > 0 && CR(L.col[i]) * 10 > CG(L.col[i]) * 7) gaps++;   // yellowish: the dither's other colour
        }
        std::vector<u32> a, b; flatten(g_doc, a, 0.2f); flatten(g_doc, b, 1.1f);
        int anim = 0; for (size_t i = 0; i < (size_t)480 * 125; i++) if (a[i] != b[i]) anim++;
        LOG("grass with shaders: %d shaded blade pixels (rainbow %d, id3 %d), %d dither-gap pixels, %d top-half pixels change over time", shaded, ids[1], ids[3], gaps, anim);
        check(ids[1] > 1000 && ids[3] > 1000 && gaps > 300 && anim > 2000 && g_undo.size() == undos + 3, "grass: blades take the shader and the dither pattern, and still sway");
        g_fxTime = 0.6; frames(1); shotPng("20_grass_fx_app.png"); shotCrop("20_grass_fx.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(200) - cyToUI(0), 2);
        std::string err; int keepFps = g_gifFps; g_gifFps = 24;
        check(saveImageFile("test_results/20_grass_fx.gif", g_doc, 0.f, err), "grass: shaded grass GIF saved"); g_gifFps = keepFps;
        g_fx = 0; g_pattern = 0; setTool(T_PENCIL); g_fg = HEX(0x000000); g_bg = HEX(0xFFFFFF);
    }
    // bouncy balls: plain, shader, pattern, two-colour shader, overlapping, all sizes / squashes; they loop, undo, save
    {
        docNew(480, 320, HEX(0xFFFFFF)); afterDocChange(); frames(2);
        g_pattern = 0; g_fx = 0; g_fxScale = 1;
        g_fg = HEX(0xFFF0D0); g_bg = HEX(0xC0E0FF); g_gradRadial = false; setTool(T_GRADIENT); drag({ 240, 300, 240, 10 });
        g_fg = HEX(0x404040); setTool(T_LINE); g_lineWidth = 3; drag({ 0, 300, 479, 300 });
        Layer& L = activeLayer(); size_t undos = g_undo.size();
        setTool(T_BALL);
        struct B { float x; int size, height, squish, fx, pat, scale; u32 a, b; };
        B bs[] = { { 50, 30, 140, 2, 0, 0, 1, HEX(0xE02020), HEX(0xFFFFFF) }, { 120, 40, 220, 3, 1, 0, 1, HEX(0xFF0000), HEX(0xFFFFFF) },
                   { 200, 36, 60, 1, 0, 19, 2, HEX(0x2040C0), HEX(0xFFE040) }, { 270, 44, 180, 2, 29, 0, 1, HEX(0xFF40A0), HEX(0x40FFE0) },
                   { 300, 20, 120, 0, 15, 0, 1, HEX(0x4020A0), HEX(0xFFFFFF) }, { 380, 50, 100, 3, 0, 4, 1, HEX(0x20A040), HEX(0x104020) },
                   { 440, 16, 280, 2, 6, 0, 1, HEX(0xFF8000), HEX(0xFFFFFF) } };
        for (auto& b : bs) {
            g_ballSize = b.size; g_ballHeight = b.height; g_ballSquish = b.squish; g_fx = b.fx; g_pattern = b.pat; g_fxScale = b.scale; g_fg = b.a; g_bg = b.b;
            drag({ b.x, 300.f - b.size / 2.f - 1.5f });
        }
        g_fx = 0; g_pattern = 0; g_fxScale = 1;
        check((int)g_doc.balls.size() == 7 && g_undo.size() == undos + 7 && g_undo.back().what == "Bouncy Ball", "ball: 7 balls, 7 undo steps");
        check(g_doc.balls[4].v[4][0] == 3.f, "ball: the overlapping ball knows the one under it");
        std::vector<u32> a, b, c; flatten(g_doc, a, 0.2f); flatten(g_doc, b, 0.9f); flatten(g_doc, c, 0.2f + (float)FX_LOOP);
        int moved = 0, loopBad = 0; for (size_t i = 0; i < a.size(); i++) { if (a[i] != b[i]) moved++; if (a[i] != c[i]) loopBad++; }
        // the plain red ball: always round-ish and red pixels add up to roughly its area, wherever it is in the bounce
        int minRed = 1 << 30, maxRed = 0, maxW = 0, minW = 1 << 30;
        for (int k = 0; k < 200; k++) {   // every 1/50 s: the squash only lasts a few frames
            std::vector<u32> f; flatten(g_doc, f, k * 0.02f); int red = 0, wmax = 0;
            for (int y = 0; y < 320; y++) { int w = 0; for (int x = 20; x < 82; x++) if (f[(size_t)y * 480 + x] == HEX(0xE02020)) { red++; w++; } wmax = tmax(wmax, w); }
            minRed = tmin(minRed, red); maxRed = tmax(maxRed, red); maxW = tmax(maxW, wmax); minW = tmin(minW, wmax);
        }
        LOG("ball: %d pixels move between t 0.2 and 0.9, %d differ a loop later; red ball %d..%d px, %d..%d wide", moved, loopBad, minRed, maxRed, minW, maxW);
        check(moved > 2000 && loopBad == 0 && minRed > 400 && maxW >= 40 && minW <= 31, "ball: bounces, loops, squashes wider when it lands");
        for (int k = 0; k < 4; k++) { g_fxTime = k * 0.13; frames(1); char nm[64]; snprintf(nm, sizeof nm, "21_balls_%d.png", k); shotPng("21_balls_app.png"); shotCrop(nm, cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(320) - cyToUI(0), 2); }
        std::string err; bool okS = saveImageFile("test_results/21_balls.ggp", g_doc, 0, err);
        Doc d2; bool okL = loadImageFile("test_results/21_balls.ggp", d2, err);
        std::vector<u32> e; if (okL) flatten(d2, e, 0.9f);
        check(okS && okL && d2.balls.size() == 7 && e == b, "ball: saved and loaded in a .ggp, bouncing the same");
        int keepFps = g_gifFps; g_gifFps = 12;
        bool okG = saveImageFile("test_results/21_balls.gif", g_doc, 0.f, err); g_gifFps = keepFps;
        check(okG, "ball: GIF saved");
        seamTest("21_balls");
        std::vector<u32> before = L.col, beforeF = L.fx; doUndo(); frames(1);
        int restored = 0; for (int y = 0; y < 320; y++) for (int x = 400; x < 480; x++) if ((L.fx[(size_t)y * 480 + x] & 255) != FX_BALL) restored++;
        check(restored > 6000, "ball: undo takes the last ball away");
        doRedo(); frames(1);
        setTool(T_PENCIL); g_fg = HEX(0x000000); g_bg = HEX(0xFFFFFF);
    }
    // drift car: grab the passenger front tire, swing it round in a loop, fling it, let it slide to a stop
    {
        docNew(480, 320, HEX(0xB8B4AC)); afterDocChange(); frames(2);
        Layer& L = activeLayer(); std::vector<u32> before = L.col; size_t undos = g_undo.size();
        g_pattern = 0; g_fx = 0; g_fg = HEX(0x202020); setTool(T_DRIFT); g_driftSize = 60; g_driftGrip = 1; g_car = DriftCar();
        float gx = 120, gy = 250; appMouseMove(wx(gx), wy(gy)); appMouseButton(0, true, wx(gx), wy(gy), false);
        check(g_car.placed && g_car.held, "drift car: clicking puts the car down and grabs its front passenger tire");
        {   // the tire under the cursor is the passenger front one
            float qx, qy; driftWheelPos(g_car, 1, qx, qy);
            check(fabsf(qx - gx) < 0.5f && fabsf(qy - gy) < 0.5f, "drift car: you're holding the front passenger tire");
        }
        // a fast run to the right, then a tight loop round, then a fling up and left
        std::vector<float> path;
        for (int i = 0; i < 30; i++) { path.push_back(120 + i * 7.f); path.push_back(250 - i * 2.f); }
        for (int i = 0; i < 60; i++) { float a = i / 60.f * 6.2831853f; path.push_back(330 + sinf(a) * 80.f); path.push_back(130 + 60 - cosf(a) * 80.f + 0.f); }
        for (int i = 0; i < 12; i++) { path.push_back(330 - i * 14.f); path.push_back(110 - i * 6.f); }
        int shot = 0;
        for (size_t k = 0; k + 1 < path.size(); k += 2) {
            appMouseMove(wx(path[k]), wy(path[k + 1])); driftFrame(1.0 / 60);
            if (k / 2 == 70 && !shot) { frames(1); shotPng("25_drift_app.png"); shotCrop("25_drift_held.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(320) - cyToUI(0), 2); shot = 1; }
        }
        appMouseButton(0, false, wx(path[path.size() - 2]), wy(path.back()), false);
        float maxSpeed = 0; int coast = 0;
        while (driftMine() && coast < 600) { driftFrame(1.0 / 60); maxSpeed = tmax(maxSpeed, hypotf(g_car.vx, g_car.vy)); coast++; }
        int marks = 0; for (size_t i = 0; i < L.col.size(); i++) if (L.col[i] != before[i]) marks++;
        bool inside = g_car.x >= 0 && g_car.y >= 0 && g_car.x <= 480 && g_car.y <= 320;
        LOG("drift car: %d px of tire marks, coasted %.1f s after letting go (top speed then %.0f px/s), ended at %.0f,%.0f facing %.0f deg",
            marks, coast / 60.0, maxSpeed, g_car.x, g_car.y, fmodf(g_car.a * 57.29578f, 360.f));
        check(marks > 1500 && coast > 10 && coast < 600 && inside && g_undo.size() == undos + 1 && g_undo.back().what == "Drift Car",
              "drift car: flinging it leaves tire marks, it coasts to a stop on the canvas, one undo step");
        frames(1); shotPng("25_drift_app.png"); shotCrop("25_drift.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(320) - cyToUI(0), 2);
        shotCrop("25_drift_options.png", 0, LY.optA.y0 - 12, 115, 75, 4);
        // sticky tires leave fewer marks than ice for the same fling
        auto fling = [&](int grip) {
            docNew(480, 320, HEX(0xB8B4AC)); afterDocChange(); frames(1); Layer& L2 = activeLayer(); std::vector<u32> b2 = L2.col;
            g_driftGrip = grip; g_car = DriftCar(); appMouseMove(wx(100), wy(200)); appMouseButton(0, true, wx(100), wy(200), false);
            for (int i = 0; i < 40; i++) { float a = i / 40.f * 3.14159f; appMouseMove(wx(240 - cosf(a) * 140), wy(200 - sinf(a) * 120)); driftFrame(1.0 / 60); }
            appMouseButton(0, false, wx(380), wy(200), false);
            int c = 0; while (driftMine() && c < 900) { driftFrame(1.0 / 60); c++; }
            int mk = 0; for (size_t i = 0; i < L2.col.size(); i++) if (L2.col[i] != b2[i]) mk++;
            return mk;
        };
        int ice = fling(0), sticky = fling(2);
        LOG("drift car: same fling on ice %d px of marks, sticky tires %d", ice, sticky);
        check(ice > sticky, "drift car: ice tires slide (and mark) more than sticky ones");
        g_driftGrip = 1; setTool(T_PENCIL); g_fg = HEX(0x000000);
    }
    // paintball gun: single shots in three colours (one with a shader), a burst of full auto, a shotgun blast
    {
        docNew(480, 320, HEX(0xE8E4DA)); afterDocChange(); frames(2);
        Layer& L = activeLayer(); std::vector<u32> before = L.col; size_t undos = g_undo.size();
        g_pattern = 0; g_fx = 0; setTool(T_PAINTBALL);
        auto settle = [&]() { int n = 0; while (pbMine() && n < 600) { pbFrame(1.0 / 60); n++; } return n; };
        auto click = [&](float x, float y) { appMouseMove(wx(x), wy(y)); appMouseButton(0, true, wx(x), wy(y), false); pbFrame(1.0 / 60); appMouseButton(0, false, wx(x), wy(y), false); };
        g_pbMode = 0; g_pbSize = 50;
        g_fg = HEX(0xE02060); click(90, 90);
        for (int i = 0; i < 4; i++) pbFrame(1.0 / 60);
        frames(1); shotPng("26_paintball_app.png"); shotCrop("26_paintball_inflight.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(320) - cyToUI(0), 2);
        int t1 = settle();
        g_fg = HEX(0x20A0E0); click(200, 70); settle();
        g_fg = HEX(0xFFC020); g_fx = 1; click(150, 200); settle(); g_fx = 0;
        size_t singles = g_undo.size() - undos;
        int pink = 0; for (size_t i = 0; i < L.col.size(); i++) if (L.col[i] == HEX(0xE02060)) pink++;
        // full auto: hold for a second while sweeping across
        g_pbMode = 1; g_pbSize = 24; g_fg = HEX(0x30B040);
        appMouseMove(wx(280), wy(60)); appMouseButton(0, true, wx(280), wy(60), false);
        for (int i = 0; i < 60; i++) { appMouseMove(wx(280 + i * 2.5f), wy(60 + i * 1.5f)); pbFrame(1.0 / 60); }
        appMouseButton(0, false, wx(430), wy(150), false); settle();
        // shotgun
        g_pbMode = 2; g_pbSize = 60; g_fg = HEX(0x8030C0); click(360, 240); settle();
        int painted = 0; for (size_t i = 0; i < L.col.size(); i++) if (L.col[i] != before[i]) painted++;
        int shaded = 0; for (size_t i = 0; i < L.fx.size(); i++) if ((L.fx[i] & 255) == 1) shaded++;
        LOG("paintball: first shot settled in %.2f s (%d pink px), %d px painted in all, %d with the shader, %d undo steps",
            t1 / 60.0, pink, painted, shaded, (int)(g_undo.size() - undos));
        check(pink > 1500 && shaded > 1000 && painted > 12000 && singles == 3 && g_undo.size() == undos + 5 && g_undo.back().what == "Paintball",
              "paintball: shots splat and drip in the colour / shader, one undo step per trigger pull");
        frames(1); shotPng("26_paintball_app.png"); shotCrop("26_paintball.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(320) - cyToUI(0), 2);
        shotCrop("26_paintball_options.png", 0, LY.optA.y0 - 12, 115, 75, 4);
        // goochie: "the paintball splatter has an angle bias, it should splatter everywhere". 40 shots at one spot: the
        // spikes and droplets outside the splat land as much left as right, and as much up-left as up-right
        // (the balls fly in from the bottom right, which used to throw it all up-left)
        {
            g_pbMode = 0; g_pbSize = 50; g_fx = 0; g_fg = HEX(0xE02060);
            const float AX = 240, AY = 160; double left = 0, right = 0, ul = 0, ur = 0;
            for (int n = 0; n < 240; n++) {   // plenty of shots: with 40, chance alone could tip it by 20 %
                std::fill(L.col.begin(), L.col.end(), HEX(0xE8E4DA)); layerTouch(L, mkRect(0, 0, 480, 320));
                click(AX, AY); settle();
                for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) {
                    if (L.col[(size_t)y * 480 + x] == HEX(0xE8E4DA)) continue;
                    float dx = x + .5f - AX, dy = y + .5f - AY; if (dx * dx + dy * dy < 30.f * 30.f) continue;   // only what flew out of the splat
                    if (dx < 0) left++; else right++;
                    if (dy < 0) { if (dx < 0) ul++; else ur++; }
                }
            }
            double lr = fabs(left - right) / tmax(1.0, left + right), uq = fabs(ul - ur) / tmax(1.0, ul + ur);
            LOG("paintball spread: left %.0f right %.0f, up-left %.0f up-right %.0f", left, right, ul, ur);
            check(lr < 0.12 && uq < 0.15, fmt("paintball: splatters evenly all round (left/right off by %.0f%%, up-left/up-right by %.0f%%)", lr * 100, uq * 100).c_str());
            frames(1); shotPng("26_paintball_even.png");
        }
        g_pbMode = 1; g_pbSize = 40; setTool(T_PENCIL); g_fg = HEX(0x000000);
    }
    // a bouncy ball survives the tools that shuffle pixels (pixel sort, drain, twirl, bomb): its markers stay put
    {
        docNew(480, 320, HEX(0xFFFFFF)); afterDocChange(); frames(2);
        Layer& L = activeLayer();
        for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) { int v = (x * 7 + y * 13) % 256; L.col[(size_t)y * 480 + x] = RGBA(v, 255 - v / 2, (x * 3) & 255); }
        layerTouch(L, mkRect(0, 0, 480, 320)); frames(1);
        g_pattern = 0; g_fx = 0; setTool(T_BALL); g_ballSize = 40; g_ballHeight = 160; g_fg = HEX(0xE02020); g_bg = HEX(0xFFFFFF);
        drag({ 240.f, 280.f });
        std::vector<u32> marks = L.fx; int nBall = 0; for (u32 f : marks) if ((f & 255) == FX_BALL) nBall++;
        g_sortThresh = 0; g_sortDir = 1; pixelSort(mkRect(150, 40, 180, 280));
        setTool(T_DRAIN); g_drainSize = 64; appMouseMove(wx(240), wy(120)); appMouseButton(0, true, wx(240), wy(120), false);
        for (int i = 0; i < 40; i++) drainFrame(1.0 / 60); appMouseButton(0, false, wx(240), wy(120), false);
        setTool(T_TWIRL); g_twirlSize = 120; appMouseMove(wx(240), wy(200)); appMouseButton(0, true, wx(240), wy(200), false);
        for (int i = 0; i < 40; i++) twirlFrame(1.0 / 60); appMouseButton(0, false, wx(240), wy(200), false);
        setTool(T_BOMB); g_bombSize = 80; bombAt(240.f, 230.f); for (int i = 0; i < 300 && !g_bombs.empty(); i++) bombsUpdate(1.0 / 60);
        int moved = 0, extra = 0;
        for (size_t i = 0; i < L.fx.size(); i++) { bool a = (marks[i] & 255) == FX_BALL, b = (L.fx[i] & 255) == FX_BALL; if (a && L.fx[i] != marks[i]) moved++; if (!a && b) extra++; }
        frames(1); shotPng("21_ball_vs_sort_app.png"); shotCrop("21_ball_vs_sort.png", cxToUI(120), cyToUI(0), cxToUI(360) - cxToUI(120), cyToUI(320) - cyToUI(0), 2);
        LOG("ball vs sort/drain/twirl/bomb: %d ball pixels, %d lost their marker, %d stray markers", nBall, moved, extra);
        check(nBall > 2000 && moved == 0 && extra == 0, "bouncy ball: pixel sort, drain, twirl and bomb don't punch holes in it");
        g_sortDir = 0; setTool(T_PENCIL); g_fg = HEX(0x000000);
    }
    // the transparent palette well: brush, pencil and fill paint see-through
    {
        docNew(480, 320, HEX(0x40A0E0)); afterDocChange(); frames(2);
        Layer& L = activeLayer(); g_pattern = 0; g_fx = 0;
        uiClick(palCell(PAL_CLEAR)); bool picked = CA(g_fg) == 0;
        setTool(T_BRUSH); drag({ 40, 60, 200, 80, 300, 60 });
        int clearBrush = 0; for (u32 c : L.col) if (!CA(c)) clearBrush++;
        setTool(T_RECT); g_fg = HEX(0x000000); drag({ 100, 150, 300, 280 });   // a black box outline
        uiClick(palCell(PAL_CLEAR)); setTool(T_FILL); drag({ 200, 215 });
        int clearFill = 0; for (int y = 160; y < 270; y++) for (int x = 110; x < 290; x++) if (!CA(L.col[(size_t)y * 480 + x])) clearFill++;
        frames(1); shotPng("29_transparent_app.png"); shotCrop("29_transparent_row.png", 0, UH - 142, 300, 108, 3);
        check(palCell(PAL_CLEAR).w() == 32 && palCell(PAL_CLEAR).x0 == patCell(0).x0 && palCell(PAL_CLEAR).x1 <= palCell(0).x0,
              "transparent is a big tile at the start of the colour rows, above the 'none' wells"); shotCrop("29_transparent_well.png", palCell(PAL_CLEAR).x0 - 40, palCell(PAL_CLEAR).y0 - 20, 60, 40, 6);
        LOG("transparent well: picked %d, brush cleared %d px, fill cleared %d px", (int)picked, clearBrush, clearFill);
        check(picked && clearBrush > 1500 && clearFill > 15000, "the transparent palette well paints see-through (brush and fill)");
        setTool(T_PENCIL); g_fg = HEX(0x000000);
    }
    // messing around: tools on top of each other in different orders. Whatever went on last must be what you see, at
    // every moment of the animation, and nothing older may get cut off where it isn't covered.
    {
        const float TS_[6] = { 0.15f, 0.7f, 1.3f, 1.9f, 2.6f, 3.4f };
        auto fresh = [&]() { g_parts.clear(); docNew(480, 320, HEX(0xFFFFFF)); afterDocChange(); frames(1); g_fx = 0; g_pattern = 0; g_fxScale = 1; };
        auto near_ = [](u32 a, u32 b) { return colorDist(a, b) <= 10; };
        auto grass = [&](u32 c) { setTool(T_GRASS); g_fg = c; g_grassSize = 60; g_grassDensity = 3; drag({ 0, 300, 160, 298, 320, 301, 479, 299 }); };
        auto brush = [&](u32 c, std::vector<float> p) { setTool(T_BRUSH); g_brushSize = 20; g_fg = c; drag(p); };
        auto ball = [&](u32 c, float x, int size, int height) { setTool(T_BALL); g_fg = c; g_bg = HEX(0xFFFFFF); g_ballSize = size; g_ballHeight = height; g_ballSquish = 2; drag({ x, 300.f - size / 2.f - 1.5f }); };
        auto shot = [&](const char* nm) { g_fxTime = 1.1; frames(1); shotPng("31_mess_app.png"); shotCrop(nm, cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(320) - cyToUI(0), 1); };
        // 1. brush over grass: no blade may sway over the newer stroke
        fresh(); grass(HEX(0x2E9B2E)); brush(HEX(0xE02020), { 240, 140, 240, 315 });
        int bad1 = 0; for (float t : TS_) for (int y = 240; y < 300; y++) for (int x = 236; x <= 244; x++) if (!near_(compositeAt(g_doc, x, y, t, true), HEX(0xE02020))) bad1++;
        shot("31_mess_1_grass_then_brush.png");
        // 2. brush across a ball's bounce: the stroke hides the ball where they cross
        fresh(); ball(HEX(0x2040E0), 240, 60, 160); brush(HEX(0xE0A000), { 120, 200, 360, 200 });
        int bad2 = 0; for (float t : TS_) for (int x = 150; x < 330; x++) for (int y = 197; y <= 203; y++) if (!near_(compositeAt(g_doc, x, y, t, true), HEX(0xE0A000))) bad2++;
        shot("31_mess_2_ball_then_brush.png");
        // 3. a ball dropped on shader paint: the paint round the ball keeps moving (it must not freeze in a box)
        fresh(); g_fx = 1; setTool(T_FILL); g_fg = HEX(0xFF0000); drag({ 20, 20 }); g_fx = 0;
        IRect bb = ballBox(240, 300 - 31.5f, 30, 160).clipped(480, 320);
        std::vector<u32> pre3a, pre3b; flatten(g_doc, pre3a, 0.3f); flatten(g_doc, pre3b, 1.4f);
        ball(HEX(0xFFFFFF), 240, 60, 160);
        int frozen3 = 0, wrong3 = 0;
        for (int y = bb.y0; y < bb.y0 + 40; y++) for (int x = bb.x0; x < bb.x0 + 20; x++) {
            u32 a = compositeAt(g_doc, x, y, 0.3f, true), b = compositeAt(g_doc, x, y, 1.4f, true);
            if (a == b) frozen3++;
            if (colorDist(a, pre3a[(size_t)y * 480 + x]) > 3 || colorDist(b, pre3b[(size_t)y * 480 + x]) > 3) wrong3++;
        }
        shot("31_mess_3_ball_on_shader.png");
        // 4. a ball dropped in grass: the grass in its box keeps swaying (no box-shaped hole in the field)
        fresh(); grass(HEX(0x2E9B2E));
        auto greenIn = [&](float t) { int n = 0; for (int y = 240; y < 268; y++) for (int x = bb.x0; x < bb.x1; x++) if (fabsf(x + .5f - 240) > 40) { u32 c = compositeAt(g_doc, x, y, t, true); if (CA(c) && CG(c) > CR(c) + 40) n++; } return n; };
        int g4a = greenIn(0.5f); ball(HEX(0xE02020), 240, 60, 160); int g4b = greenIn(0.5f);
        std::vector<u32> s1, s2; flatten(g_doc, s1, 0.4f); flatten(g_doc, s2, 1.2f);
        int sway4 = 0; for (int y = 240; y < 268; y++) for (int x = bb.x0; x < bb.x1; x++) if (fabsf(x + .5f - 240) > 40 && s1[(size_t)y * 480 + x] != s2[(size_t)y * 480 + x]) sway4++;
        shot("31_mess_4_ball_in_grass.png");
        // 5. five balls dropped side by side: every one stays whole where no newer ball is over it
        fresh(); u32 bc5[5] = { HEX(0xE02020), HEX(0x20A020), HEX(0x2040E0), HEX(0xE0A000), HEX(0xA020C0) };
        for (int k = 0; k < 5; k++) ball(bc5[k], 160 + k * 40.f, 40, 140);
        int bad5 = 0;
        for (float t : TS_) for (int y = 100; y < 300; y += 2) for (int x = 80; x < 400; x += 2) {
            int top = -1; u32 o;
            for (int k = 4; k >= 0; k--) if (ballEvalAt(g_doc, k, x, y, t, o)) { top = k; break; }
            if (top >= 0 && !near_(compositeAt(g_doc, x, y, t, true), bc5[top])) bad5++;
        }
        shot("31_mess_5_five_balls.png");
        // 6. flames, a laser beam, a tree and a shader stroke, each then brushed over
        fresh(); setTool(T_FIRE); g_fireMode = 1; g_flameSize = 90;
        appMouseMove(wx(60), wy(300)); appMouseButton(0, true, wx(60), wy(300), false); for (int i = 0; i <= 40; i++) appMouseMove(wx(60 + i * 9.f), wy(300)); appMouseButton(0, false, wx(420), wy(300), false);
        setTool(T_LASER); g_laserSize = 8; g_fg = HEX(0x00C0FF); drag({ 20, 160, 460, 170 });
        g_fx = 4; brush(HEX(0x3060FF), { 20, 60, 460, 60 }); g_fx = 0;
        brush(HEX(0x101010), { 100, 20, 100, 315 }); brush(HEX(0xF0F0F0), { 380, 20, 380, 315 });
        int bad6 = 0; for (float t : TS_) for (int y = 30; y < 310; y++) for (int dx = -3; dx <= 3; dx++) { if (!near_(compositeAt(g_doc, 100 + dx, y, t, true), HEX(0x101010))) bad6++; if (!near_(compositeAt(g_doc, 380 + dx, y, t, true), HEX(0xF0F0F0))) bad6++; }
        shot("31_mess_6_fire_laser_shader_brushed.png");
        // 7. the other way round: a brush stroke, then grass, a ball, flames and a laser over it: the newer things show
        fresh(); brush(HEX(0xE02020), { 20, 280, 460, 280 }); brush(HEX(0xE02020), { 240, 20, 240, 315 });
        grass(HEX(0x2E9B2E)); ball(HEX(0x2040E0), 120, 50, 120);
        setTool(T_LASER); g_laserSize = 6; g_fg = HEX(0x00FF40); drag({ 20, 120, 460, 110 });
        int seen7 = 0; for (int y = 250; y < 296; y++) { u32 c = compositeAt(g_doc, 240, y, 0.6f, true); if (CG(c) > CR(c) + 40) seen7++; }
        int laser7 = 0; for (int x = 150; x <= 200; x++) for (int y = 105; y < 125; y++)   /* (the beam bounces off the red stroke at x 230) */ { u32 c = compositeAt(g_doc, x, y, 0.6f, true); if (CG(c) > 150 && CR(c) < 200) laser7++; }
        shot("31_mess_7_things_over_brush.png");
        // 8. grass on the bottom layer, a stroke on a new layer above it
        fresh(); grass(HEX(0x2E9B2E)); uiClick(LY.layBtn[0]); brush(HEX(0x8020C0), { 240, 140, 240, 315 });
        int bad8 = 0; for (float t : TS_) for (int y = 240; y < 300; y++) for (int x = 236; x <= 244; x++) if (!near_(compositeAt(g_doc, x, y, t, true), HEX(0x8020C0))) bad8++;
        LOG("mess: brush over grass %d bad px, brush over ball %d, ball on shader: %d of 800 frozen (%d wrong), grass in ball box %d -> %d green px (%d sway), five balls %d bad, brushed over fire/laser/shader %d bad, grass over brush %d px, laser over brush %d px, layer over grass %d bad",
            bad1, bad2, frozen3, wrong3, g4a, g4b, sway4, bad5, bad6, seen7, laser7, bad8);
        check(bad1 == 0, "mess: a brush stroke over grass stays on top (no blade sways over it)");
        check(bad2 == 0, "mess: a brush stroke over a bouncing ball hides the ball there");
        check(frozen3 < 40 && wrong3 == 0, "mess: shader paint round a dropped ball keeps animating, exactly as before (no box)");
        check(g4b * 10 >= g4a * 8 && sway4 > 50, "mess: grass round a dropped ball keeps its blades and keeps swaying");
        check(bad5 == 0, "mess: five overlapping balls: each shows wherever no newer ball is over it");
        check(bad6 == 0, "mess: brushing over flames, a laser and shader paint covers them");
        check(seen7 > 10 && laser7 > 20, "mess: grass and a laser drawn over a stroke show on top of it");
        check(bad8 == 0, "mess: a layer above grass covers it");
        setTool(T_PENCIL); g_fg = HEX(0x000000); g_bg = HEX(0xFFFFFF);
    }
    // paint bar pages: the arrows flip the shader and pattern rows (wrapping), the wells pick from the shown page
    {
        docNew(480, 320, HEX(0xFFFFFF)); afterDocChange(); frames(2);
        g_fg = HEX(0xE03070); g_bg = HEX(0xFFFFFF); g_fx = 0; g_pattern = 0;
        bool palOff = rowPages(ROW_PAL) == 1; g_rowPage[ROW_FX] = 0; g_rowPage[ROW_PAT] = 0;
        uiClick(pageArrow(ROW_FX, 1)); uiClick(fxCell(5)); int fx1 = g_fx;
        uiClick(pageArrow(ROW_FX, 1)); uiClick(fxCell(31)); int fx2 = g_fx;
        uiClick(pageArrow(ROW_FX, 1)); uiClick(pageArrow(ROW_FX, 1)); bool wrapped = g_rowPage[ROW_FX] == 0;   /* 4 pages since the scrolling patterns */
        uiClick(pageArrow(ROW_FX, 0)); bool back = g_rowPage[ROW_FX] == 3;
        uiClick(pageArrow(ROW_PAT, 1)); uiClick(pageArrow(ROW_PAT, 1)); uiClick(patCell(3)); int pat = g_pattern;
        g_fx = 0; uiClick(pageArrow(ROW_PAT, 0)); uiClick(patCell(20)); int pat2 = g_pattern;
        g_rowPage[ROW_FX] = 1; frames(1); shotPng("30_pages_app.png");
        shotCrop("30_pages_bar.png", 0, UH - 142, 560, 104, 2);
        g_rowPage[ROW_FX] = 2; g_rowPage[ROW_PAT] = 2; frames(1); shotPng("30_pages_app3.png"); shotCrop("30_pages_bar3.png", 0, UH - 142, 560, 104, 2);
        g_rowPage[ROW_FX] = 0; g_rowPage[ROW_PAT] = 0;
        // goochie: "no pattern" and "no shader" are the first well on every page (and transparent stays first in colours)
        int noneEverywhere = 0;
        for (int pg = 0; pg < NFX_PAGES; pg++) { g_rowPage[ROW_FX] = pg; if (fxAt(0) == 0) noneEverywhere++; }
        for (int pg = 0; pg < NPAT_PAGES; pg++) { g_rowPage[ROW_PAT] = pg; if (patAt(0) == 0) noneEverywhere++; }
        int seen = 0; std::vector<int> cnt(FX_COUNT + 1, 0);   /* every shader still on exactly one page */
        for (int pg = 0; pg < NFX_PAGES; pg++) { g_rowPage[ROW_FX] = pg; for (int i = 1; i < PAGE_N; i++) { int id = fxAt(i); if (id >= 1 && id <= FX_COUNT) { cnt[id]++; seen++; } } }
        int patSeen = 0; for (int pg = 0; pg < NPAT_PAGES; pg++) { g_rowPage[ROW_PAT] = pg; for (int i = 1; i < PAGE_N; i++) if (patAt(i) < NPATTERNS) patSeen++; }
        bool once = seen == FX_COUNT; for (int id = 1; id <= FX_COUNT; id++) if (cnt[id] != 1) once = false;
        g_rowPage[ROW_FX] = 3; g_rowPage[ROW_PAT] = 2; frames(1); shotCrop("30_pages_none_first.png", 0, UH - 142, 560, 104, 2);
        g_rowPage[ROW_FX] = 0; g_rowPage[ROW_PAT] = 0;
        LOG("pages: fx %d then %d, wrapped %d back %d, patterns %d and %d, palette arrows off %d, none first on %d of %d pages, %d shaders / %d patterns listed",
            fx1, fx2, (int)wrapped, (int)back, pat, pat2, (int)palOff, noneEverywhere, NFX_PAGES + NPAT_PAGES, seen, patSeen);
        check(fx1 == fxOrder()[31 + 5] && fx2 == fxOrder()[62 + 31] && wrapped && back && pat == 65 && pat2 == 51 && palOff, "the page arrows flip the shader and pattern rows");
        check(noneEverywhere == NFX_PAGES + NPAT_PAGES && once && patSeen == NPATTERNS - 1 && palCell(PAL_CLEAR).x0 == PAL_X,
              "no pattern and no shader start every page (transparent starts the colours), and every pattern and shader is still there once");
        // and the layer buttons: merge down sits where move-up was
        check(LY.layBtn[5].x0 > LY.layBtn[4].x0 && LY.layBtn[5].y0 < LY.layBtn[3].y0 && LY.layBtn[3].y0 == LY.layBtn[4].y0, "merge down and move layer up swapped places");
        // a gallery of the new shaders (pages 2 and 3), 64 x 64 each, as painted with a stroke over the canvas
        const int T = 64; std::vector<u32> o((size_t)T * 8 * T * 8);
        for (int k = 0; k < 64; k++) {
            int id = 32 + k, ox = (k % 8) * T, oy = (k / 8) * T;
            for (int y = 0; y < T; y++) for (int x = 0; x < T; x++) {
                u32 f = fxPack2(id, (u32)id | (u32)((x * 3 + y) & 255) << 8 | 77u << 16, g_bg);
                o[(size_t)(oy + y) * T * 8 + ox + x] = (x == 0 || y == 0) ? RGBA(0, 0, 0) : fxEval(withA(g_fg, 255), f, ox + x, oy + y, 1.3f);
            }
        }
        std::vector<u8> png; pngEncode(o.data(), T * 8, T * 8, png); writeFileSafe("test_results/30_shaders_p2p3.png", png);
        g_fx = 0; g_pattern = 0;
    }
    // the mouse wheel over the canvas sets the tool's size, within the limits of its - / + buttons
    {
        docNew(480, 320, HEX(0xFFFFFF)); afterDocChange(); frames(2);
        setTool(T_BRUSH); int* sz = toolSizePtr(T_BRUSH); int s0 = *sz; float px = g_panX, py = g_panY;
        int mx = wx(240), my = wy(160);
        for (int i = 0; i < 3; i++) appWheel(1.f, 0.f, mx, my);
        int up = *sz; for (int i = 0; i < 6; i++) appWheel(-1.f, 0.f, mx, my); int down = *sz;
        for (int i = 0; i < 200; i++) appWheel(1.f, 0.f, mx, my); int top = *sz, brushHi = g_sizeHi;
        setTool(T_LASER); for (int i = 0; i < 200; i++) appWheel(1.f, 0.f, mx, my); int ltop = g_laserSize;
        LOG("wheel: brush %d -> %d -> %d, maxed at %d; laser maxed at %d; pan moved %d", s0, up, down, top, ltop, (int)(g_panX != px || g_panY != py));
        check(up > s0 && down < up && top == brushHi && ltop == 40 && g_panX == px && g_panY == py, "mouse wheel changes the tool size (within its limits) instead of scrolling");
        *sz = s0; g_laserSize = 6; setTool(T_PENCIL);
    }
    // laser pointer: a beam bouncing round the canvas, then one bouncing between two black walls
    {
        docNew(480, 320, HEX(0x202838)); afterDocChange(); frames(2);
        Layer& L = activeLayer();
        for (int y = 0; y < 320; y++) for (int x = 300; x < 306; x++) L.col[(size_t)y * 480 + x] = HEX(0x000000);   // a wall, top to bottom
        for (int y = 120; y < 126; y++) for (int x = 330; x < 450; x++) L.col[(size_t)y * 480 + x] = HEX(0xF0F0F0);   // light paint: not a wall
        layerTouch(L, mkRect(0, 0, 480, 320)); frames(1);
        std::vector<u32> before = L.col; size_t undos = g_undo.size();
        g_pattern = 0; g_fx = 0; setTool(T_LASER); g_laserSize = 6; g_laserWalls = 1; g_fg = HEX(0xFF2030);
        auto aim = [&](float x0, float y0, float x1, float y1) {
            appMouseMove(wx(x0), wy(y0)); appMouseButton(0, true, wx(x0), wy(y0), false);
            for (int i = 1; i <= 6; i++) appMouseMove(wx(x0 + (x1 - x0) * i / 6), wy(y0 + (y1 - y0) * i / 6));
        };
        aim(60, 260, 100, 200);
        int bounces = (int)g_lzPts.size() / 2 - 2; frames(1); shotPng("28_laser_aiming_app.png");
        appMouseButton(0, false, wx(100), wy(200), false);
        int beam = 0, right = 0, anim = 0;
        for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) {
            size_t i = (size_t)y * 480 + x; u32 f = L.fx[i]; if ((f & 255) != FX_LASER) continue; beam++; if (x > 306) right++;
            if (layerPxAt(g_doc, L, x, y, 0.f) != layerPxAt(g_doc, L, x, y, 0.7f)) anim++;
        }
        LOG("laser: %d bounces, %d beam px (%d past the wall), %d px animate", bounces, beam, right, anim);
        check(bounces >= 6 && beam > 3000 && right == 0 && anim > beam / 3 && g_undo.size() == undos + 1 && g_undo.back().what == "Laser",
              "laser: bounces off the edges and the wall (never through it), shimmers, one undo step");
        // edges only: the same shot goes straight through the wall
        g_laserWalls = 0; g_fg = HEX(0x30FF60); aim(60, 60, 110, 90); appMouseButton(0, false, wx(110), wy(90), false);
        int right2 = 0; for (int y = 0; y < 320; y++) for (int x = 310; x < 480; x++) { u32 f = L.fx[(size_t)y * 480 + x]; if ((f & 255) == FX_LASER && CG(L.col[(size_t)y * 480 + x]) > 200) right2++; }
        check(right2 > 300, "laser: 'edges only' goes straight through the paint");
        frames(1); shotPng("28_laser_app.png"); shotCrop("28_laser.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(320) - cyToUI(0), 2);
        shotCrop("28_laser_options.png", 0, LY.optA.y0 - 12, 115, 75, 4); shotCrop("28_laser_toolbox.png", 0, 45, 115, 340, 3);
        cmdUndo(); cmdUndo();
        int left = 0; for (size_t i = 0; i < L.col.size(); i++) if (L.col[i] != before[i] || L.fx[i]) left++;
        check(left == 0, "laser: undo removes the beams");
        g_laserWalls = 1; setTool(T_PENCIL); g_fg = HEX(0x000000);
    }
    // god rays: a dark scene, three rays at different tilts (the wheel), plus one over shader paint
    {
        g_parts.clear(); docNew(480, 320, HEX(0x182030)); afterDocChange(); frames(2);
        Layer& L = activeLayer();
        for (int y = 250; y < 320; y++) for (int x = 0; x < 480; x++) L.col[(size_t)y * 480 + x] = HEX(0x304020);   /* ground */
        for (int y = 200; y < 240; y++) for (int x = 330; x < 420; x++) { size_t i = (size_t)y * 480 + x; L.col[i] = HEX(0xC03060); L.fx[i] = 5u | (u32)(x & 255) << 8 | 40u << 16; }
        layerTouch(L, mkRect(0, 0, 480, 320)); frames(1);
        std::vector<u32> before = L.col, beforeF = L.fx; size_t undos = g_undo.size();
        g_pattern = 0; g_fx = 0; setTool(T_RAYS); g_raySize = 70; g_rayStrength = 80; g_rayAngle = 0; g_fg = HEX(0xFFF0B0);
        for (int i = 0; i < 4; i++) appWheel(1.f, 0.f, wx(240), wy(160));
        int tilt = g_rayAngle;
        appMouseMove(wx(120), wy(150)); frames(1); shotPng("32_rays_aim_app.png");
        appMouseButton(0, true, wx(120), wy(150), false); appMouseButton(0, false, wx(120), wy(150), false);
        g_fg = HEX(0xFFFFFF); g_rayAngle = -10; appMouseMove(wx(260), wy(150)); appMouseButton(0, true, wx(260), wy(150), false); appMouseButton(0, false, wx(260), wy(150), false);
        g_fg = HEX(0xB0E0FF); g_rayAngle = 25; appMouseMove(wx(330), wy(200)); appMouseButton(0, true, wx(330), wy(200), false); appMouseButton(0, false, wx(330), wy(200), false);
        int lit = 0, anim = 0, topLit = 0, brighter = 0, shaderKept = 0, shaderLit = 0;
        for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) {
            size_t i = (size_t)y * 480 + x; u32 f = L.fx[i];
            if ((f & 255) == FX_RAYS) {
                lit++; if (y < 4) topLit++;
                u32 a = layerPxAt(g_doc, L, x, y, 0.2f), b = layerPxAt(g_doc, L, x, y, 1.1f);
                if (a != b) anim++;
                if (CR(a) + CG(a) + CB(a) > CR(before[i]) + CG(before[i]) + CB(before[i]) + 6) brighter++;
            }
            if (beforeF[i]) { if ((f & 255) == 5) shaderKept++; if (L.col[i] != before[i]) shaderLit++; }
        }
        LOG("rays: tilt %d, %d lit px (%d on the top rows), %d brighter, %d animate, shader %d kept / %d lit", tilt, lit, topLit, brighter, anim, shaderKept, shaderLit);
        check(tilt == 20, "rays: the mouse wheel tilts the ray");
        check(lit > 5000 && topLit > 20 && brighter > lit * 2 / 3 && anim > lit / 4 && g_undo.size() == undos + 3,
              "rays: each click shines a glowing, moving ray down from the top edge (one undo step each)");
        check(shaderKept == 3600 && shaderLit > 200, "rays: shader paint under a ray keeps animating, lit up");
        // where rays cross, the light stays one smooth patch: the seed doesn't flip back and forth between pixels
        {
            int flips = 0, inner = 0;
            for (int y = 0; y < 320; y++) for (int x = 1; x < 479; x++) {
                size_t i = (size_t)y * 480 + x; u32 a = L.fx[i - 1], b = L.fx[i], c = L.fx[i + 1];
                if ((a & 255) != FX_RAYS || (b & 255) != FX_RAYS || (c & 255) != FX_RAYS) continue;
                if (raysK(b) < 12) continue;
                inner++; if (raysSeed(a) != raysSeed(b) && raysSeed(b) != raysSeed(c)) flips++;   /* a lone pixel of another seed */
            }
            LOG("rays crossing: %d lone-seed pixels of %d inside the light", flips, inner);
            check(flips == 0, "rays: where two rays cross the light mixes smoothly (no speckle of the two rays' patterns)");
        }
        frames(1); shotPng("32_rays_app.png"); shotCrop("32_rays.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(320) - cyToUI(0), 2);
        shotCrop("32_rays_options.png", 0, LY.optA.y0 - 12, 115, 75, 4); shotCrop("32_rays_toolbox.png", 0, 45, 115, 340, 3);
        cmdUndo(); cmdUndo(); cmdUndo();
        int left = 0; for (size_t i = 0; i < L.col.size(); i++) if (L.col[i] != before[i] || L.fx[i] != beforeF[i]) left++;
        check(left == 0, "rays: undo removes them");
        g_rayAngle = 15; setTool(T_PENCIL); g_fg = HEX(0x000000);
    }
    // everything that moves, on one picture: it must look exactly the same one loop (4 s) later at every GIF frame
    // time (12, 24 and 60 fps), and the saved GIFs must loop seamlessly
    {
        g_parts.clear(); docNew(480, 320, HEX(0x203040)); afterDocChange(); frames(2);
        Layer& L = activeLayer();
        for (int id = 1; id <= FX_COUNT; id++) {   // every shader paint, a small block each, with its stroke distance and seed
            int bx = ((id - 1) % 24) * 20, by = ((id - 1) / 24) * 14;
            for (int y = by; y < by + 13; y++) for (int x = bx; x < bx + 19; x++) {
                size_t i = (size_t)y * 480 + x; L.col[i] = HEX(0x3070C0);
                L.fx[i] = (u32)id | (u32)((x * 3 + y) & 255) << 8 | (u32)((id * 37) & 255) << 16 | (u32)(id % 3) << 24;
            }
        }
        for (int y = 60; y < 80; y++) for (int x = 400; x < 470; x++) L.fx[(size_t)y * 480 + x] = FX_MOLTEN, L.col[(size_t)y * 480 + x] = HEX(0xFF6410);   // lava
        layerTouch(L, mkRect(0, 0, 480, 320)); frames(1);
        auto click = [&](float x, float y) { appMouseMove(wx(x), wy(y)); appMouseButton(0, true, wx(x), wy(y), false); appMouseButton(0, false, wx(x), wy(y), false); };
        auto drag = [&](float x0, float y0, float x1, float y1) {
            appMouseMove(wx(x0), wy(y0)); appMouseButton(0, true, wx(x0), wy(y0), false);
            for (int i = 1; i <= 10; i++) appMouseMove(wx(x0 + (x1 - x0) * i / 10), wy(y0 + (y1 - y0) * i / 10));
            appMouseButton(0, false, wx(x1), wy(y1), false); finishPending();
        };
        g_fg = HEX(0x30A030); setTool(T_GRASS); g_fx = 0; drag(10, 318, 150, 318);
        g_fx = 4; drag(160, 318, 230, 318); g_fx = 70; drag(240, 318, 300, 318); g_fx = 0;   /* grass with shaders (both encodings) */
        g_fg = HEX(0xE02020); setTool(T_BALL); click(40, 280); g_fx = 15; click(80, 270); g_fx = 0;
        setTool(T_FIRE); g_fireMode = 1; drag(320, 300, 470, 300); finishPending();
        g_fg = HEX(0x40FF60); setTool(T_LASER); drag(20, 200, 60, 170);
        g_fg = HEX(0xFFF0B0); setTool(T_RAYS); click(200, 150);
        setTool(T_EYES); g_eyeMode = 0; click(120, 120); g_eyeMode = 1; click(160, 120); g_eyeMode = 0;
        setTool(T_WIRE); drag(250, 230, 470, 230);
        g_fg = HEX(0xA0C0FF); setTool(T_LIGHTNING); click(380, 180); drag(250, 120, 330, 190);
        setTool(T_PENCIL); g_fg = HEX(0x000000);
        // which kinds are on the picture
        int kinds[256] = {}; for (u32 f : L.fx) kinds[f & 255]++;
        int nk = 0; for (int k = 1; k < 256; k++) if (kinds[k] && k != FX_OVER) nk++;
        // compare every pixel one loop later, at each GIF speed's frame times
        auto loopCheck = [&](float t, int* badBy) {
            int bad = 0;
            for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) {
                u32 a = compositeAt(g_doc, x, y, t, true), b = compositeAt(g_doc, x, y, t + (float)FX_LOOP, true);
                if (colorDist(a, b) > 2) {
                    bad++; u32 ff = L.fx[(size_t)y * 480 + x]; badBy[ff & 255]++;
                    if (bad <= 4) LOG("  differs at %d,%d t=%.4f fx %08X: %08X vs %08X", x, y, t, ff, a, b);
                }
            }
            return bad;
        };
        int badBy[256] = {}, worst = 0;
        for (int fps : { 12, 24, 60 }) {
            int nf = gifFrames(fps), tot = 0;
            for (int i : { 0, 1, nf / 3, nf / 2 + 1, nf - 1 }) tot += loopCheck((float)i / fps, badBy);
            // the seam itself: the frame after the last (t = 4 s) is the first
            std::vector<u32> f0, fN; flatten(g_doc, f0, 0.f); flatten(g_doc, fN, (float)nf / fps);
            for (size_t k = 0; k < f0.size(); k++) if (colorDist(f0[k], fN[k]) > 2) { tot++; badBy[L.fx[k] & 255]++; }
            LOG("loop everything %d fps: %d px differ one loop later", fps, tot); worst = tmax(worst, tot);
        }
        std::string which; for (int k = 0; k < 256; k++) if (badBy[k]) which += fmt(" fx%d:%d", k, badBy[k]);
        LOG("loop everything: %d kinds of moving thing on the picture;%s", nk, which.empty() ? " nothing differs" : which.c_str());
        check(nk >= FX_COUNT + 8 && worst == 0, "everything that moves looks the same one loop later, at 12, 24 and 60 fps frame times");
        frames(1); shotPng("38_everything_app.png");
        seamTest("38_everything");
    }
    // undo: write "GGPAINT" stroke by stroke with the brush and then the spray can (the next stroke starting while the
    // last one's drips are still running), then undo random counts: every stroke is its own step, and each undo takes
    // away exactly the newest stroke still there, never more
    for (int tool : { (int)T_BRUSH, (int)T_AIRBRUSH }) {
        g_parts.clear(); docNew(640, 300, HEX(0xFFFFFF)); afterDocChange(); frames(2);
        setTool(tool); g_fg = HEX(0x101010); g_fx = 0; g_pattern = 0; g_brushSize = 8; g_airSize = 10;
        typedef std::vector<float> Stroke;
        std::vector<std::vector<Stroke>> font = {
            { { 1, .15f, .5f, 0, 0, .5f, .5f, 1, 1, .6f, .55f, .6f } },                              /* G */
            { { 1, .15f, .5f, 0, 0, .5f, .5f, 1, 1, .6f, .55f, .6f } },                              /* G */
            { { 0, 1, 0, 0 }, { 0, 0, .8f, .1f, .8f, .45f, 0, .5f } },                                /* P */
            { { 0, 1, .5f, 0, 1, 1 }, { .25f, .6f, .75f, .6f } },                                      /* A */
            { { .5f, 0, .5f, 1 } },                                                                    /* I */
            { { 0, 1, 0, 0, 1, 1, 1, 0 } },                                                            /* N */
            { { 0, 0, 1, 0 }, { .5f, 0, .5f, 1 } } };                                                  /* T */
        struct Mark { int x, y; }; std::vector<Mark> marks;   // a spot only that stroke paints: the middle of its first piece
        size_t u0 = g_undo.size(); u32 rs = 12345u + (u32)tool;
        auto rnd = [&](int n) { rs = rs * 1664525u + 1013904223u; return (int)((rs >> 8) % (u32)n); };
        for (size_t c = 0; c < font.size(); c++) for (auto& s : font[c]) {
            float ox = 30.f + c * 85.f, oy = 60.f, W = 55.f, H = 110.f;
            auto P = [&](size_t k, float& x, float& y) { x = ox + s[k] * W; y = oy + s[k + 1] * H; };
            float x, y; P(0, x, y);
            appMouseMove(wx(x), wy(y)); appMouseButton(0, true, wx(x), wy(y), false);
            for (size_t k = 2; k + 1 < s.size(); k += 2) {
                float ax, ay, bx, by; P(k - 2, ax, ay); P(k, bx, by);
                for (int i = 1; i <= 12; i++) { appMouseMove(wx(ax + (bx - ax) * i / 12), wy(ay + (by - ay) * i / 12)); if (tool == T_AIRBRUSH) sprayFrame(1.0 / 60); }
            }
            P(s.size() - 2, x, y); appMouseButton(0, false, wx(x), wy(y), false);
            for (int i = rnd(12); i > 0; i--) dripsSettle(1.0 / 60);   // the next stroke starts soon, drips still running
            float mx0, my0, mx1, my1; P(0, mx0, my0); P(2, mx1, my1); marks.push_back({ (int)((mx0 + mx1) / 2), (int)((my0 + my1) / 2) });
        }
        finishPending();
        int strokes = (int)marks.size(), steps = (int)(g_undo.size() - u0);
        Layer& L = activeLayer();
        auto painted = [&](const Mark& m) { int n = 0; for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) if (colorDist(L.col[(size_t)(m.y + dy) * 640 + m.x + dx], HEX(0xFFFFFF)) > 60) n++; return n >= 3; };
        int okMarks = 0; for (auto& m : marks) if (painted(m)) okMarks++;
        LOG("undo %s: %d strokes made %d undo steps, %d of them show at their mark", tool == T_BRUSH ? "brush" : "spray", strokes, steps, okMarks);
        frames(1); shotPng(tool == T_BRUSH ? "40_undo_brush_app.png" : "40_undo_spray_app.png");
        bool exact = steps == strokes && okMarks == strokes; int left = strokes, wrong = 0;
        while (left > 0) {
            int k = tmin(left, 1 + rnd(3));
            for (int i = 0; i < k; i++) cmdUndo();
            left -= k;
            for (int i = 0; i < strokes; i++) if (painted(marks[i]) != (i < left)) { wrong++; if (wrong <= 3) LOG("  after undoing to %d strokes, stroke %d is %s", left, i, painted(marks[i]) ? "still there" : "gone"); }
        }
        int leftover = 0; for (size_t i = 0; i < L.col.size(); i++) if (L.col[i] != HEX(0xFFFFFF)) leftover++;
        check(exact && wrong == 0 && leftover == 0, fmt("undo: %s strokes written quickly are one undo step each; undoing random counts takes away exactly that many", tool == T_BRUSH ? "brush" : "spray can").c_str());
    }
    setTool(T_PENCIL);
    // pencil pixel perfect: the same wobbly freehand curves, normal and pixel perfect; pixel perfect has no pixel with
    // more than two neighbours (no doubled L corners) and still no gaps
    {
        g_parts.clear(); docNew(160, 120, HEX(0xFFFFFF)); afterDocChange(); g_zoom = 4; frames(2);
        setTool(T_PENCIL); g_fg = HEX(0x000000);
        auto curve = [&](float oy) {
            std::vector<float> P;
            for (int i = 0; i <= 240; i++) { float t = i / 240.f; P.push_back(8 + t * 64); P.push_back(oy + 20 * sinf(t * 5.f) + 3 * sinf(t * 23.f)); }
            appMouseMove(wx(P[0]), wy(P[1])); appMouseButton(0, true, wx(P[0]), wy(P[1]), false);
            for (size_t k = 2; k < P.size(); k += 2) appMouseMove(wx(P[k]), wy(P[k + 1]));
            appMouseButton(0, false, wx(P[P.size() - 2]), wy(P[P.size() - 1]), false); finishPending();
        };
        g_pencilPP = false; curve(30);
        g_pencilPP = true; curve(90);
        // the same curves drawn side by side: count pixels, pixels with > 2 inked neighbours, and breaks in the line
        Layer& PL = activeLayer();
        auto dark = [&](int x, int y) { return x >= 0 && x < 160 && y >= 0 && y < 120 && colorDist(PL.col[(size_t)y * 160 + x], HEX(0)) <= 40; };
        auto measure = [&](int y0, int y1, int& ink, int& crowded, int& lonely) {
            ink = crowded = lonely = 0;
            for (int y = y0; y < y1; y++) for (int x = 0; x < 160; x++) {
                if (!dark(x, y)) continue; ink++; int nb = 0;
                for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if ((i || j) && dark(x + i, y + j)) nb++;
                if (nb > 2) crowded++; if (nb < 1) lonely++;
            }
        };
        int i0, c0, l0, i1, c1, l1; measure(0, 60, i0, c0, l0); measure(60, 120, i1, c1, l1);
        LOG("pencil: normal %d px, %d crowded; pixel perfect %d px, %d crowded, %d loose", i0, c0, i1, c1, l1);
        check(c0 > 20 && c1 == 0 && l1 == 0 && i1 < i0 && i1 > i0 * 2 / 3, "pencil: pixel perfect leaves a clean 1 px line (no doubled corners, no gaps)");
        frames(1); shotPng("39_pixel_perfect_app.png");
        shotCrop("39_pixel_perfect.png", cxToUI(0), cyToUI(0), cxToUI(80) - cxToUI(0), cyToUI(120) - cyToUI(0), 2);
        shotCrop("39_pixel_perfect_options.png", 0, LY.optA.y0 - 12, 115, 75, 4);
        g_pencilPP = false; g_zoom = 1; frames(1);
    }
    // brush hatching: solid, hatched and cross-hatched strokes side by side
    {
        g_parts.clear(); docNew(480, 320, HEX(0xFFFFFF)); afterDocChange(); frames(2);
        Layer& L = activeLayer(); size_t undos = g_undo.size();
        setTool(T_BRUSH); g_brushSize = 40; g_fg = HEX(0x101010); g_fx = 0; g_pattern = 0; g_fxScale = 1; g_smooth = true;
        auto stroke = [&](float y) {
            appMouseMove(wx(40), wy(y)); appMouseButton(0, true, wx(40), wy(y), false);
            for (int i = 1; i <= 20; i++) appMouseMove(wx(40 + i * 20), wy(y + 10 * sinf(i * 0.6f)));
            appMouseButton(0, false, wx(440), wy(y), false);
        };
        auto band = [&](int y0, int y1, int& ink, int& flips) {
            ink = 0; flips = 0;
            for (int y = y0; y < y1; y++) { bool prev = false; for (int x = 100; x < 380; x++) { bool on = CR(L.col[(size_t)y * 480 + x]) < 128; if (on) ink++; if (x > 100 && on != prev) flips++; prev = on; } }
        };
        g_brushHatch = 0; stroke(50);
        g_brushHatch = 1; stroke(150);
        g_brushHatch = 2; stroke(250);
        int i0, f0, i1, f1, i2, f2; band(45, 55, i0, f0); band(145, 155, i1, f1); band(245, 255, i2, f2);
        LOG("brush hatch: solid %d ink / %d edges, hatched %d / %d, cross-hatched %d / %d", i0, f0, i1, f1, i2, f2);
        check(i0 > 2700 && f0 < 30 && i1 < i0 * 2 / 3 && i1 > i0 / 8 && f1 > 400 && i2 > i1 && f2 > 400 && g_undo.size() == undos + 3,
              "brush: the hatch option paints in ink lines, cross-hatch in two directions");
        // other tools don't pick it up
        setTool(T_ERASER); g_eraserSize = 30; appMouseMove(wx(400), wy(150)); appMouseButton(0, true, wx(400), wy(150), false); appMouseButton(0, false, wx(400), wy(150), false);
        g_brushHatch = 0; setTool(T_BRUSH); frames(1); shotPng("37_hatch_app.png");
        shotCrop("37_hatch.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(320) - cyToUI(0), 2);
        g_brushHatch = 2; frames(1); shotPng("37_hatch_app2.png"); shotCrop("37_hatch_options.png", 0, LY.optA.y0 - 12, 115, 75, 4);
        g_brushHatch = 0; g_brushSize = 4; g_fg = HEX(0x000000); setTool(T_PENCIL);
    }
    // red arrow: dragged between two points, pointing at the second; the marker still works from its new cell
    {
        g_parts.clear(); docNew(480, 320, HEX(0xFFFFFF)); afterDocChange(); frames(2);
        Layer& L = activeLayer(); std::vector<u32> before = L.col; size_t undos = g_undo.size();
        check(toolCell(T_ARROW).y0 == 50 + (toolSlot(T_ARROW) / TOOL_COLS) * 25 &&TOOL_NAMES[T_ARROW] == std::string("Red Arrow") && TOOL_ICONS[T_MARKER] == IC_MARKER, "red arrow: it's the concept's red arrow cell; the marker has its own cell");
        setTool(T_ARROW); g_arrowSize = 10;
        auto drag = [&](float x0, float y0, float x1, float y1) {
            appMouseMove(wx(x0), wy(y0)); appMouseButton(0, true, wx(x0), wy(y0), false);
            for (int i = 1; i <= 6; i++) appMouseMove(wx(x0 + (x1 - x0) * i / 6), wy(y0 + (y1 - y0) * i / 6));
            appMouseButton(0, false, wx(x1), wy(y1), false);
        };
        drag(60, 260, 300, 80);
        auto red = [&](int x, int y) { u32 c = L.col[(size_t)y * 480 + x]; return CR(c) > 180 && CG(c) < 120; };
        auto widthAt = [&](float u) {   // how wide the red is across the arrow at u along it
            float dx = 240 / 300.f, dy = -180 / 300.f; int w = 0;
            for (float v = -40; v <= 40; v += 1) { int x = (int)(60 + dx * u - dy * v), y = (int)(260 + dy * u + dx * v); if (x >= 0 && y >= 0 && x < 480 && y < 320 && red(x, y)) w++; }
            return w;
        };
        int wShaft = widthAt(80), wHead = widthAt(282), wPast = widthAt(305);
        bool tipRed = false; for (int y = 76; y <= 88; y++) for (int x = 290; x <= 300; x++) if (red(x, y)) tipRed = true;
        bool outlined = false; for (int y = 0; y < 320 && !outlined; y++) for (int x = 0; x < 480; x++) if (L.col[(size_t)y * 480 + x] == HEX(0x000000)) { outlined = true; break; }
        LOG("red arrow: shaft %d px wide, head %d, past the tip %d", wShaft, wHead, wPast);
        check(wShaft >= 6 && wShaft <= 12 && wHead > wShaft * 2 && wPast == 0 && tipRed && outlined && g_undo.size() == undos + 1 && g_undo.back().what == "Red Arrow",
              "red arrow: a black-outlined red arrow with its head at the second point");
        g_arrowSize = 24; drag(420, 40, 330, 280);
        frames(1); shotPng("36_arrow_app.png"); shotCrop("36_arrow.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(320) - cyToUI(0), 2);
        cmdUndo(); cmdUndo();
        int left = 0; for (size_t i = 0; i < L.col.size(); i++) if (L.col[i] != before[i] || L.fx[i]) left++;
        check(left == 0, "red arrow: undo removes it");
        // the magnifier: a ring on the tip showing what's inside 2x bigger; the wheel sizes the ring
        for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) L.col[(size_t)y * 480 + x] = ((x / 8 + y / 8) & 1) ? HEX(0x2050C0) : HEX(0xF0E0A0);
        layerTouch(L, mkRect(0, 0, 480, 320)); frames(1);
        std::vector<u32> checker = L.col;
        g_arrowCircle = 1; g_arrowRadius = 40; g_arrowRing = 6; g_arrowSize = 10;
        appMouseMove(wx(300), wy(160)); int r0 = g_arrowRadius; appWheel(1.f, 0.f, wx(300), wy(160)); appWheel(1.f, 0.f, wx(300), wy(160)); int r1 = g_arrowRadius;
        g_arrowRadius = 40;
        drag(60, 280, 300, 160);
        int magBad = 0, magN = 0;
        for (int oy = -30; oy <= 30; oy += 3) for (int ox = -30; ox <= 30; ox += 3) {
            if (ox * ox + oy * oy > 30 * 30) continue;
            float sx = 300 + ox / 2.f, sy = 160 + oy / 2.f;   // where that spot comes from: halfway in from the middle
            int x = 300 + ox, y = 160 + oy; u32 want = checker[(size_t)(int)floorf(sy) * 480 + (int)floorf(sx)], got = L.col[(size_t)y * 480 + x];
            bool edge = fmodf(sx, 8.f) < 1.f || fmodf(sx, 8.f) > 7.f || fmodf(sy, 8.f) < 1.f || fmodf(sy, 8.f) > 7.f;
            if (edge) continue; magN++; if (colorDist(want, got) > 40) magBad++;
        }
        bool ringRed = false; for (int x = 336; x <= 346; x++) { u32 c = L.col[(size_t)160 * 480 + x]; if (CR(c) > 180 && CG(c) < 80 && CB(c) < 80) ringRed = true; }
        bool outsideSame = L.col[(size_t)160 * 480 + 360] == checker[(size_t)160 * 480 + 360];
        int tipX = 300 - (int)((40 + 3) * 240 / 268.f), tipY = 160 + (int)((40 + 3) * 120 / 268.f); bool arrowNear = false;
        for (int y = tipY - 4; y <= tipY + 4; y++) for (int x = tipX - 4; x <= tipX + 4; x++) { u32 c = L.col[(size_t)y * 480 + x]; if (CR(c) > 180 && CG(c) < 100 && CB(c) < 100) arrowNear = true; }
        LOG("red arrow magnifier: wheel radius %d -> %d, %d of %d sampled px wrong inside the ring, ring red %d, arrow at the rim %d", r0, r1, magBad, magN, ringRed, arrowNear);
        check(r1 > r0 && magN > 40 && magBad == 0 && ringRed && outsideSame && arrowNear, "red arrow: the magnifier ring sits on the tip and shows what's inside 2x bigger; the wheel sizes it");
        g_arrowRing = 14; drag(420, 300, 150, 90);
        frames(1); shotPng("36_arrow_magnifier_app.png"); shotCrop("36_arrow_options.png", 0, LY.optA.y0 - 12, 115, 75, 4); shotCrop("36_arrow_magnifier.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(320) - cyToUI(0), 2);
        cmdUndo(); cmdUndo(); g_arrowCircle = 0; g_arrowRing = 6;
        for (size_t i = 0; i < L.col.size(); i++) L.col[i] = before[i];
        layerTouch(L, mkRect(0, 0, 480, 320)); frames(1);
        setTool(T_MARKER); g_markerSize = 20; drag(40, 160, 440, 160);
        int hl = 0; for (int x = 50; x < 430; x++) { u32 c = L.col[(size_t)160 * 480 + x]; if (c != HEX(0xFFFFFF)) hl++; }
        check(hl > 300 && g_undo.back().what != "Red Arrow", "red arrow: the marker still highlights from its new cell");
        cmdUndo(); setTool(T_PENCIL); g_arrowSize = 10; g_markerSize = 12;
    }
    // lightning: a click strikes from the top, a drag arcs between two points
    {
        g_parts.clear(); docNew(480, 320, HEX(0x141830)); afterDocChange(); frames(2);
        Layer& L = activeLayer(); std::vector<u32> before = L.col; size_t undos = g_undo.size();
        setTool(T_LIGHTNING); g_boltSize = 4; g_boltBranch = 2; g_fg = HEX(0xA0C0FF);
        appMouseMove(wx(150), wy(260)); appMouseButton(0, true, wx(150), wy(260), false); appMouseButton(0, false, wx(150), wy(260), false);
        int topHit = 0, nearClick = 0; for (int x = 0; x < 480; x++) if ((L.fx[x] & 255) == FX_BOLT) topHit++;
        for (int y = 250; y < 270; y++) for (int x = 140; x < 160; x++) if ((L.fx[(size_t)y * 480 + x] & 255) == FX_BOLT) nearClick++;
        int below = 0; for (int y = 280; y < 320; y++) for (int x = 0; x < 480; x++) if ((L.fx[(size_t)y * 480 + x] & 255) == FX_BOLT) below++;
        g_fg = HEX(0xFF60FF); g_boltBranch = 3;
        appMouseMove(wx(260), wy(80)); appMouseButton(0, true, wx(260), wy(80), false);
        for (int i = 1; i <= 6; i++) appMouseMove(wx(260 + 32 * i), wy(80 + 30 * i));
        appMouseButton(0, false, wx(452), wy(260), false);
        int atStart = 0, atEnd = 0, topRow2 = 0;
        for (int y = 72; y < 88; y++) for (int x = 252; x < 268; x++) if ((L.fx[(size_t)y * 480 + x] & 255) == FX_BOLT) atStart++;
        for (int y = 252; y < 268; y++) for (int x = 444; x < 460; x++) if ((L.fx[(size_t)y * 480 + x] & 255) == FX_BOLT) atEnd++;
        for (int x = 300; x < 480; x++) if ((L.fx[x] & 255) == FX_BOLT) topRow2++;
        // it flashes and goes dark, and strikes along a different path the next second
        int lit[3] = { 0, 0, 0 }; float ts[3] = { 0.02f, 0.9f, 1.02f }; int differ = 0;
        for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) {
            size_t i = (size_t)y * 480 + x; if ((L.fx[i] & 255) != FX_BOLT) continue;
            u32 c[3]; for (int k = 0; k < 3; k++) { c[k] = layerPxAt(g_doc, L, x, y, ts[k] - ((L.fx[i] >> 20 & 7) * 0.125f)); if (colorDist(c[k], before[i]) > 30) lit[k]++; }
            if ((colorDist(c[0], before[i]) > 30) != (colorDist(c[2], before[i]) > 30)) differ++;
        }
        LOG("lightning: click %d px on the top row, %d at the spot, %d below it; drag %d at the press, %d at the release, %d on the top row; lit %d / %d / %d, %d differ between strikes",
            topHit, nearClick, below, atStart, atEnd, topRow2, lit[0], lit[1], lit[2], differ);
        check(topHit > 0 && nearClick > 0 && below < 40, "lightning: a click strikes from the top edge down to the spot");
        check(atStart > 0 && atEnd > 0 && topRow2 == 0, "lightning: a drag arcs between the two points");
        check(lit[0] > 500 && lit[1] < lit[0] / 4 && lit[2] > 500 && differ > 200 && g_undo.size() == undos + 2, "lightning: it flashes, goes dark, and strikes again along a new path");
        frames(1); shotPng("35_lightning_app.png"); shotCrop("35_lightning.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(320) - cyToUI(0), 2);
        {   // 2 x 4 moments an eighth of a second apart: each bolt flashing in its own turn
            std::vector<u32> sheet((size_t)960 * 640 * 2), img;
            for (int k = 0; k < 8; k++) {
                flatten(g_doc, img, k * 0.125f + 0.01f); int ox = (k % 4) * 480, oy = (k / 4) * 320;
                for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) sheet[(size_t)(oy + y) * 1920 + ox + x] = img[(size_t)y * 480 + x];
            }
            std::vector<u8> png; pngEncode(sheet.data(), 1920, 640, png); writeFileSafe("test_results/35_lightning_strikes.png", png);
        }
        cmdUndo(); cmdUndo();
        int left = 0; for (size_t i = 0; i < L.col.size(); i++) if (L.col[i] != before[i] || L.fx[i]) left++;
        check(left == 0, "lightning: undo removes it");
        setTool(T_PENCIL); g_fg = HEX(0x000000); g_boltSize = 4; g_boltBranch = 2;
    }
    // heartbeat wire: a long flat one, a thick tilted one
    {
        g_parts.clear(); docNew(480, 320, HEX(0x101418)); afterDocChange(); frames(2);
        Layer& L = activeLayer(); std::vector<u32> before = L.col; size_t undos = g_undo.size();
        setTool(T_WIRE); g_wireSize = 5; g_wireBeat = 50;
        auto drag = [&](float x0, float y0, float x1, float y1) {
            appMouseMove(wx(x0), wy(y0)); appMouseButton(0, true, wx(x0), wy(y0), false);
            for (int i = 1; i <= 8; i++) appMouseMove(wx(x0 + (x1 - x0) * i / 8), wy(y0 + (y1 - y0) * i / 8));
            appMouseButton(0, false, wx(x1), wy(y1), false);
        };
        drag(20, 120, 460, 120);
        int top = 320, bot = 0, wpx = 0, anim = 0;
        for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) {
            size_t i = (size_t)y * 480 + x; if ((L.fx[i] & 255) != FX_WIRE) continue;
            wpx++; top = tmin(top, y); bot = tmax(bot, y);
            if (layerPxAt(g_doc, L, x, y, 0.1f) != layerPxAt(g_doc, L, x, y, 0.6f)) anim++;
        }
        g_wireSize = 12; g_wireBeat = 70; drag(40, 290, 440, 200);
        LOG("wire: %d px, spans y %d..%d, %d animate", wpx, top, bot, anim);
        check(wpx > 1000 && top > 120 - 20 && bot < 120 + 20 && anim > wpx / 2 && g_undo.size() == undos + 2,
              "wire: plain barbed chrome wire along the stroke (no tall twisted spikes), the beat sweeping along it, one undo step each");
        frames(1); shotPng("34_wire_app.png"); shotCrop("34_wire.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(320) - cyToUI(0), 2);
        shotCrop("34_wire_zoom.png", cxToUI(100), cyToUI(60), cxToUI(220) - cxToUI(100), cyToUI(160) - cyToUI(60), 6);
        cmdUndo(); cmdUndo();
        int left = 0; for (size_t i = 0; i < L.col.size(); i++) if (L.col[i] != before[i] || L.fx[i]) left++;
        check(left == 0, "wire: undo removes it");
        // freehand: a wobbly loop drawn by hand; the trace follows it all the way round, the beats standing off the curve
        {
            g_wireSize = 5; g_wireBeat = 40; float cx = 240, cy = 165, R = 105;
            std::vector<float> P;
            for (int i = 0; i <= 160; i++) { float a = i / 160.f * 6.f - 1.5708f, r = R + 6 * sinf(i * 0.21f); P.push_back(cx + cosf(a) * r * 1.3f); P.push_back(cy + sinf(a) * r); }
            appMouseMove(wx(P[0]), wy(P[1])); appMouseButton(0, true, wx(P[0]), wy(P[1]), false);
            for (size_t k = 2; k < P.size(); k += 2) appMouseMove(wx(P[k]), wy(P[k + 1]));
            appMouseButton(0, false, wx(P[P.size() - 2]), wy(P[P.size() - 1]), false);
            int quad[4] = {}, outB = 0, onC = 0, total = 0;
            for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) {
                if ((L.fx[(size_t)y * 480 + x] & 255) != FX_WIRE) continue; total++;
                float ex = (x + .5f - cx) / 1.3f, ey = y + .5f - cy, d = sqrtf(ex * ex + ey * ey) - R;
                quad[(ex > 0 ? 1 : 0) + (ey > 0 ? 2 : 0)]++;
                if (fabsf(d) < 14) onC++; else if (fabsf(d) > 22) outB++;
            }
            LOG("wire freehand: %d px, quadrants %d %d %d %d, %d on the curve, %d out on beats", total, quad[0], quad[1], quad[2], quad[3], onC, outB);
            check(quad[0] > 150 && quad[1] > 150 && quad[2] > 150 && quad[3] > 150 && onC > total * 9 / 10 && outB == 0 && g_undo.size() == undos + 1,
                  "wire: drawn freehand it follows the stroke round a loop, barbs turning with it, nothing sticking out, one undo step");
            frames(1); shotPng("34_wire_free_app.png"); shotCrop("34_wire_free.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(320) - cyToUI(0), 2);
            cmdUndo();
        }
        // a long stroke (goochie: "laggy when drawing longer lines"): the finished part is committed in steps, so a
        // move late in the stroke costs about what one early on did, and the result is exactly a one-pass drawing
        {
            docNew(1600, 1000, HEX(0x101418)); afterDocChange(); frames(1);
            Layer& B = activeLayer(); g_wireSize = 6; g_wireBeat = 40;
            std::vector<float> P;
            for (int i = 0; i <= 600; i++) { float t = i / 600.f; P.push_back(60 + 1480 * t); P.push_back(500 + 420 * sinf(t * 31.4f)); }
            appMouseMove(wx(P[0]), wy(P[1])); appMouseButton(0, true, wx(P[0]), wy(P[1]), false);
            double early = 0, late = 0; int np = (int)P.size() / 2;
            for (int k = 1; k < np; k++) {
                double t0 = platTime(); appMouseMove(wx(P[2 * k]), wy(P[2 * k + 1])); double dt = platTime() - t0;
                if (k >= 10 && k < 60) early += dt; if (k >= np - 50) late += dt;
            }
            std::vector<u32> stepC = B.col, stepF = B.fx;
            wireReset(); wireRender(TS.mcx, TS.mcy);   /* the same path (to where the app saw the mouse), drawn in one pass */
            int diff = 0; for (size_t i = 0; i < B.col.size(); i++) if (B.col[i] != stepC[i] || (B.fx[i] & 0xFFFFFFu) != (stepF[i] & 0xFFFFFFu)) diff++;   /* (the length byte is set on release) */
            appMouseButton(0, false, wx(P[2 * np - 2]), wy(P[2 * np - 1]), false);
            int wpx = 0, lqBad = 0; u32 lq0 = 0;
            for (size_t i = 0; i < B.fx.size(); i++) if ((B.fx[i] & 255) == FX_WIRE) { wpx++; if (!lq0) lq0 = B.fx[i] >> 24; if (B.fx[i] >> 24 != lq0) lqBad++; }
            LOG("wire long stroke: %d px, early moves %.2f ms, late moves %.2f ms, %d px differ from one pass, %d with a stale length", wpx, early * 1000 / 50, late * 1000 / 50, diff, lqBad);
            check(wpx > 20000 && diff == 0 && lqBad == 0 && late < early * 2.5 + 0.002,
                  "wire: a long stroke stays smooth (late moves cost what early ones do) and draws exactly like one pass");
            LOG("wire long stroke: doc %dx%d", g_doc.w, g_doc.h);
            frames(2); shotPng("34_wire_long.png");
            cmdUndo();
        }
        setTool(T_PENCIL); g_wireSize = 5; g_wireBeat = 50;
    }
    // termites: let loose in a painted disc, they chew see-through tunnels with gnawed rims and stay inside the paint
    {
        g_parts.clear(); docNew(480, 320, 0); afterDocChange(); frames(2);
        Layer& L = activeLayer();
        for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) { float dx = x + .5f - 240, dy = y + .5f - 160; if (dx * dx + dy * dy < 130 * 130) L.col[(size_t)y * 480 + x] = HEX(0x5080D0); }
        layerTouch(L, mkRect(0, 0, 480, 320)); frames(1);
        std::vector<u32> before = L.col; size_t undos = g_undo.size();
        setTool(T_TERMITES); g_termiteCount = 8; g_termiteSize = 5; g_fg = 0; g_bg = 0; g_pattern = 0; g_fx = 0;   /* transparent: they eat */
        bool iconOk = TOOL_ICONS[T_TERMITES] == IC_TERMITES && toolSlot(T_TERMITES) >= 0;
        appMouseMove(wx(240), wy(160)); appMouseButton(0, true, wx(240), wy(160), false);
        for (int i = 0; i < 30; i++) termitesFrame(1.0 / 60);   /* held half a second: a couple more come out */
        appMouseButton(0, false, wx(240), wy(160), false);
        int alive0 = (int)g_terms.size();
        for (int i = 0; i < 120; i++) termitesFrame(1.0 / 60);
        frames(1); shotPng("54_termites_app.png");
        shotCrop("54_termites_bugs.png", cxToUI(160), cyToUI(90), cxToUI(320) - cxToUI(160), cyToUI(230) - cyToUI(160) + (cyToUI(160) - cyToUI(90)), 4);
        int steps = 0; while (termMine() && steps < 60 * 30) { termitesFrame(1.0 / 60); steps++; }
        int eaten = 0, rim = 0, outside = 0;
        for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) {
            size_t i = (size_t)y * 480 + x; u32 b = before[i], c = L.col[i];
            if (!CA(b)) { if (c != b) outside++; continue; }
            if (!CA(c)) eaten++; else if (c != b && CR(c) + CG(c) + CB(c) < CR(b) + CG(b) + CB(b)) rim++;
        }
        frames(1); shotPng("54_termites_done_app.png"); shotCrop("54_termites.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(320) - cyToUI(0), 2);
        LOG("termites: %d loose after release, finished after %.1f s more, %d px eaten, %d px gnawed rim, %d px changed outside the paint", alive0, steps / 60.f, eaten, rim, outside);
        check(iconOk && alive0 >= 9 && !termMine() && eaten > 3000 && rim > 800 && outside == 0 && g_undo.size() == undos + 1,
              "termites: they chew see-through tunnels with gnawed edges through the paint, stay inside it, and the colony is one undo step");
        cmdUndo();
        int left = 0; for (size_t i = 0; i < L.col.size(); i++) if (L.col[i] != before[i]) left++;
        check(left == 0, "termites: undo puts the paint back");
        // goochie: with colours picked, the tracks are the foreground colour and the walls the background colour
        {
            g_fg = HEX(0xE02020); g_bg = HEX(0xFFE040);
            appMouseMove(wx(240), wy(160)); appMouseButton(0, true, wx(240), wy(160), false); appMouseButton(0, false, wx(240), wy(160), false);
            int st = 0; while (termMine() && st < 60 * 30) { termitesFrame(1.0 / 60); st++; }
            int track = 0, wall = 0, holes = 0, outside2 = 0;
            for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) {
                size_t i = (size_t)y * 480 + x; u32 b = before[i], c = L.col[i];
                if (!CA(b)) { if (c != b) outside2++; continue; }
                if (c == HEX(0xE02020)) track++; else if (c == HEX(0xFFE040)) wall++; else if (!CA(c)) holes++;
            }
            frames(1); shotPng("54_termites_colours_app.png"); shotCrop("54_termites_colours.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(320) - cyToUI(0), 2);
            LOG("termites in colour: %d px of track (foreground), %d px of wall (background), %d holes, %d outside", track, wall, holes, outside2);
            check(track > 2000 && wall > 600 && holes == 0 && outside2 == 0, "termites: tracks in the foreground colour, walls in the background colour, no holes");
            cmdUndo(); g_fg = HEX(0x000000); g_bg = HEX(0xFFFFFF);
        }
        setTool(T_PENCIL);
    }
    // god rays on white, on a see-through layer over a picture, overlapping, zoomed in: no dark fringes, visible on white
    {
        g_parts.clear(); docNew(480, 320, HEX(0xFFFFFF)); afterDocChange(); frames(2);
        for (int y = 0; y < 320; y++) for (int x = 240; x < 480; x++) activeLayer().col[(size_t)y * 480 + x] = HEX(0x4080C0);
        layerTouch(activeLayer(), mkRect(0, 0, 480, 320));
        layerButton(0); frames(1);   /* a see-through layer on top for the right-hand rays */
        Layer& T = activeLayer();
        setTool(T_RAYS); g_raySize = 60; g_rayStrength = 80; g_fg = HEX(0xFFE060);
        g_rayAngle = 10; g_doc.active = 0; afterDocChange(); appMouseMove(wx(100), wy(150)); appMouseButton(0, true, wx(100), wy(150), false); appMouseButton(0, false, wx(100), wy(150), false);
        g_rayAngle = -15; appMouseMove(wx(140), wy(150)); appMouseButton(0, true, wx(140), wy(150), false); appMouseButton(0, false, wx(140), wy(150), false);
        g_doc.active = 1; afterDocChange();
        g_rayAngle = 5; appMouseMove(wx(330), wy(150)); appMouseButton(0, true, wx(330), wy(150), false); appMouseButton(0, false, wx(330), wy(150), false);
        g_rayAngle = -20; appMouseMove(wx(380), wy(150)); appMouseButton(0, true, wx(380), wy(150), false); appMouseButton(0, false, wx(380), wy(150), false);
        // darker than what's under it anywhere = a dark fringe; on white it must still show
        int darker = 0, onWhite = 0;
        std::vector<u32> img; flatten(g_doc, img, 0.4f);
        for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) {
            u32 c = img[(size_t)y * 480 + x], base = x < 240 ? HEX(0xFFFFFF) : HEX(0x4080C0);
            if (x >= 240 && CR(c) + CG(c) + CB(c) + 6 < CR(base) + CG(base) + CB(base)) darker++;
            if (CA(c) < 255) darker++;
            if (x < 240 && colorDist(c, base) > 25) onWhite++;
        }
        LOG("rays blend: %d px darker than the picture, %d px visibly lit on white", darker, onWhite);
        (void)T;
        setTool(T_PENCIL); frames(1); shotPng("32_rays_blend_app.png");
        shotCrop("32_rays_blend.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(320) - cyToUI(0), 2);
        check(onWhite > 2000, "rays: visible on a white background");
        check(darker == 0, "rays: never darken the picture (no dark fringes), on any layer");
        g_raySize = 60; g_rayStrength = 70; g_rayAngle = 15; g_fg = HEX(0x000000);
    }
    // googly eyes: a pair clicked at the set size, a big one dragged out, a row rolling round in circles
    {
        g_parts.clear(); docNew(480, 320, HEX(0x60A0E0)); afterDocChange(); frames(2);
        Layer& L = activeLayer(); std::vector<u32> before = L.col; size_t undos = g_undo.size();
        setTool(T_EYES); g_eyeSize = 40; g_eyeMode = 0;
        auto click = [&](float x, float y) { appMouseMove(wx(x), wy(y)); appMouseButton(0, true, wx(x), wy(y), false); appMouseButton(0, false, wx(x), wy(y), false); };
        click(80, 80); click(124, 80);
        appMouseMove(wx(300), wy(110)); appMouseButton(0, true, wx(300), wy(110), false);
        for (int i = 1; i <= 5; i++) appMouseMove(wx(300 + 11 * i), wy(110));
        frames(1); shotPng("33_eyes_drag_app.png");
        appMouseButton(0, false, wx(355), wy(110), false);
        g_eyeMode = 1; g_eyeSize = 24; for (int k = 0; k < 6; k++) click(60 + k * 30.f, 250);
        // where's each eye's pupil (its dark middle) at two moments?
        auto pupil = [&](int ex, int ey, int R, float t, float& px, float& py) {
            float sx = 0, sy = 0, n = 0;
            for (int y = ey - R + 3; y <= ey + R - 3; y++) for (int x = ex - R + 3; x <= ex + R - 3; x++) {
                if ((x - ex) * (x - ex) + (y - ey) * (y - ey) > (R - 3) * (R - 3)) continue;
                u32 c = layerPxAt(g_doc, L, x, y, t); if (CR(c) + CG(c) + CB(c) < 120) { sx += x; sy += y; n++; }
            }
            px = n ? sx / n : -1; py = n ? sy / n : -1;
        };
        float ax, ay, bx2, by2, cx2, cy2, dx2, dy2;
        pupil(80, 80, 20, 0.f, ax, ay); pupil(80, 80, 20, 0.5f, bx2, by2);
        pupil(60, 250, 12, 0.f, cx2, cy2); pupil(60, 250, 12, 1.f, dx2, dy2);
        int eyePx_ = 0, white = 0; for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) { if ((L.fx[(size_t)y * 480 + x] & 255) == FX_EYE) eyePx_++; u32 c = layerPxAt(g_doc, L, x, y, 0.3f); if (CR(c) > 230 && CG(c) > 230 && CB(c) > 230) white++; }
        LOG("eyes: %d px, %d white; roll pupil (%.1f,%.1f) -> (%.1f,%.1f), circle pupil (%.1f,%.1f) -> (%.1f,%.1f); big eye radius %.0f",
            eyePx_, white, ax, ay, bx2, by2, cx2, cy2, dx2, dy2, 0.f);
        bool bigOk = (L.fx[(size_t)110 * 480 + 352] & 255) == FX_EYE && (L.fx[(size_t)110 * 480 + 360] & 255) != FX_EYE;
        check(eyePx_ > 12000 && white > 4000 && bigOk && g_undo.size() == undos + 9, "eyes: clicked eyes are the set size, a dragged one reaches the drag, one undo step each");
        check(ay > 80 && fabsf(ax - bx2) > 3, "eyes: back and forth: the pupil sits low and rolls side to side");
        check(fabsf(cy2 - dy2) > 2 || fabsf(cx2 - dx2) > 2, "eyes: round and round: the pupil goes round the rim");
        frames(1); shotPng("33_eyes_app.png"); shotCrop("33_eyes.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(320) - cyToUI(0), 2);
        shotCrop("33_eyes_options.png", 0, LY.optA.y0 - 12, 115, 75, 4); shotCrop("33_eyes_toolbox.png", 0, 45, 115, 340, 3);
        for (int k = 0; k < 9; k++) cmdUndo();
        int left = 0; for (size_t i = 0; i < L.col.size(); i++) if (L.col[i] != before[i] || L.fx[i]) left++;
        check(left == 0, "eyes: undo removes them");
        setTool(T_PENCIL); g_eyeMode = 0; g_eyeSize = 30;
    }
    // fire: a torch held in one spot, a row of flames, lava poured onto bands of light and dark colour
    {
        docNew(480, 320, HEX(0xFFFFFF)); afterDocChange(); frames(2);
        Layer& L = activeLayer();
        static const u32 bands[6] = { 0xF4E6B0, 0x2A3A70, 0x80D0F0, 0x402018, 0xF07090, 0x206030 };
        for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) L.col[(size_t)y * 480 + x] = HEX(bands[(y / 22) % 6]);
        layerTouch(L, mkRect(0, 0, 480, 320)); frames(1);
        std::vector<u32> before = L.col; size_t undos = g_undo.size();
        g_pattern = 0; g_fx = 0; setTool(T_FIRE);
        // torch: 2.5 s in one place, wobbling a little
        g_fireMode = 0; g_torchSize = 60;
        appMouseMove(wx(90), wy(90)); appMouseButton(0, true, wx(90), wy(90), false);
        for (int i = 0; i < 150; i++) { float a = i * 0.2f; appMouseMove(wx(90 + cosf(a) * 6), wy(90 + sinf(a) * 4)); torchFrame(1.0 / 60); if (i == 40) { frames(1); shotPng("27_fire_torch_app.png"); } }
        appMouseButton(0, false, wx(90), wy(90), false);
        int holes = 0, embers = 0, scorched = 0;
        for (int y = 40; y < 140; y++) for (int x = 40; x < 140; x++) { size_t i = (size_t)y * 480 + x; if (!CA(L.col[i])) holes++; else if ((L.fx[i] & 255) == 31) embers++; else if (L.col[i] != before[i]) scorched++; }
        LOG("torch: %d px burnt through, %d glowing embers, %d scorched", holes, embers, scorched);
        check(holes > 300 && embers > 50 && scorched > 300 && g_undo.size() == undos + 1 && g_undo.back().what == "Torch", "fire: the torch scorches, then burns a hole with glowing edges (one undo step)");
        // flames: a row along the bottom
        g_fireMode = 1; g_flameSize = 90;
        appMouseMove(wx(170), wy(300)); appMouseButton(0, true, wx(170), wy(300), false);
        for (int i = 0; i <= 40; i++) appMouseMove(wx(170 + i * 3.5f), wy(300 - (i % 7)));
        appMouseButton(0, false, wx(310), wy(300), false);
        int flamePx = 0, flick = 0, fireA = 0;
        for (int y = 0; y < 320; y++) for (int x = 0; x < 480; x++) {
            u32 f = L.fx[(size_t)y * 480 + x]; if ((f & 255) != FX_FLAME) continue; flamePx++;
            bool a = fxs::flameHeat((float)x, (float)y, (float)flameH(f), (float)flameFull(f), 0.f) > FLAME_EDGE;
            bool b = fxs::flameHeat((float)x, (float)y, (float)flameH(f), (float)flameFull(f), 0.5f) > FLAME_EDGE;
            bool c = fxs::flameHeat((float)x, (float)y, (float)flameH(f), (float)flameFull(f), (float)FX_LOOP) > FLAME_EDGE;
            if (a != b) flick++; if (a) fireA++; if (a != c) flick += 1000000;
        }
        LOG("flames: %d px of flame, %d alight at t=0, %d flicker over half a second", flamePx, fireA, flick);
        check(flamePx > 4000 && flick > 300 && flick < 1000000 && fireA > flamePx / 4 && fireA < flamePx && g_undo.back().what == "Flames",
              "fire: flames flicker (some pixels come and go) and loop seamlessly");
        // lava: pour for half a second at the top, let it flow
        g_fireMode = 2; g_lavaSize = 40;
        appMouseMove(wx(380), wy(30)); appMouseButton(0, true, wx(380), wy(30), false);
        for (int i = 0; i < 30; i++) lavaFrame(1.0 / 60);
        appMouseButton(0, false, wx(380), wy(30), false);
        int n = 0, lowest0 = 0; bool shot = false;
        while (fireMine("Lava") && n < 1500) {
            lavaFrame(1.0 / 60); n++;
            if (n == 90) { for (int y = 0; y < 320; y++) for (int x = 330; x < 430; x++) if (g_lavaOn[(size_t)y * 480 + x]) lowest0 = y; }
            if (n == 120 && !shot) { frames(1); shotPng("27_fire_lava_app.png"); shotCrop("27_fire_lava_flowing.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(320) - cyToUI(0), 2); shot = true; }
        }
        int lava = 0, lowest = 0, lightLava = 0, darkLava = 0;
        for (int y = 0; y < 320; y++) for (int x = 300; x < 480; x++) {
            size_t i = (size_t)y * 480 + x; if ((L.fx[i] & 255) != FX_MOLTEN && (L.fx[i] & 255) != 31) continue; lava++; lowest = tmax(lowest, y);
            int band = (y / 22) % 6; if (band == 0 || band == 2) lightLava++; if (band == 1 || band == 3) darkLava++;
        }
        LOG("lava: flowed for %.1f s, %d px, reached y=%d (y=%d after 1.5 s), %d px in light bands vs %d in dark", n / 60.0, lava, lowest, lowest0, lightLava, darkLava);
        check(n > 180 && n < 1500 && !fireMine("Lava") && lava > 2500 && lowest > lowest0 && lowest > 90 && darkLava > lightLava && g_undo.back().what == "Lava" && g_undo.size() == undos + 3,
              "fire: lava flows downhill over several seconds, pooling on dark colours that hold out longer, then crusts (one undo step)");
        frames(1); shotPng("27_fire_app.png"); shotCrop("27_fire.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(320) - cyToUI(0), 2);
        shotCrop("27_fire_options.png", 0, LY.optA.y0 - 12, 115, 75, 4);
        cmdUndo(); cmdUndo(); cmdUndo();
        int left = 0; for (size_t i = 0; i < L.col.size(); i++) if (L.col[i] != before[i] || L.fx[i]) left++;
        check(left == 0, "fire: undoing all three puts the picture back");
        g_fireMode = 1; setTool(T_PENCIL); g_fg = HEX(0x000000);
    }
    // twirl: hold clockwise in one spot, counter-clockwise (moving a little) in another
    {
        docNew(480, 300, HEX(0xFFFFFF)); afterDocChange(); frames(2);
        Layer& L = activeLayer();
        for (int y = 0; y < 300; y++) for (int x = 0; x < 480; x++) {
            u32 c = ((x / 16 + y / 16) & 1) ? HEX(0xF0C040) : HEX(0x3070D0);
            if (x % 16 < 2 || y % 16 < 2) c = HEX(0x202020);
            if ((x + 2 * y) % 48 < 6) c = HEX(0xE03050);
            L.col[(size_t)y * 480 + x] = c;
        }
        layerTouch(L, mkRect(0, 0, 480, 300)); frames(1);
        std::vector<u32> before = L.col; size_t undos = g_undo.size();
        setTool(T_TWIRL); g_twirlSize = 180; g_twirlSpeed = 1; g_smooth = false;
        g_twirlCCW = 0; appMouseMove(wx(130), wy(150)); appMouseButton(0, true, wx(130), wy(150), false);
        for (int i = 0; i < 90; i++) twirlFrame(1.0 / 60);
        appMouseButton(0, false, wx(130), wy(150), false);
        g_twirlCCW = 1; g_twirlSize = 140; appMouseMove(wx(340), wy(130)); appMouseButton(0, true, wx(340), wy(130), false);
        for (int i = 0; i < 90; i++) { appMouseMove(wx(340 + i * 0.4f), wy(130 + i * 0.3f)); twirlFrame(1.0 / 60); }
        appMouseButton(0, false, wx(376), wy(157), false); frames(1);
        int inside = 0, outside = 0, newCols = 0;
        for (int y = 0; y < 300; y++) for (int x = 0; x < 480; x++) {
            size_t i = (size_t)y * 480 + x; u32 c = L.col[i];
            if (c != HEX(0xF0C040) && c != HEX(0x3070D0) && c != HEX(0x202020) && c != HEX(0xE03050)) newCols++;
            if (c == before[i]) continue;
            float d1 = hypotf(x + .5f - 130, y + .5f - 150), d2 = hypotf(x + .5f - 358, y + .5f - 144);
            if (d1 < 91 || d2 < 72 + 30) inside++; else outside++;
        }
        LOG("twirl: %d pixels turned, %d changed outside the circles, %d new colours (smooth off)", inside, outside, newCols);
        check(inside > 8000 && outside == 0 && newCols == 0 && g_undo.size() == undos + 2 && g_undo.back().what == "Twirl", "twirl: twists inside its circle only, keeps the colours, one undo step each");
        frames(1); shotPng("24_twirl_app.png"); shotCrop("24_twirl.png", cxToUI(0), cyToUI(0), cxToUI(480) - cxToUI(0), cyToUI(300) - cyToUI(0), 2);
        shotCrop("24_twirl_options.png", 0, LY.optA.y0 - 12, 115, 75, 4);
        g_smooth = true; setTool(T_PENCIL);
    }
    // possessed marker: each spirit gets 2 seconds in its own panel while the cursor drifts slowly; it must paint on
    // its own, roam around the cursor, and be one undo step each
    {
        docNew(600, 400, HEX(0xFFFFFF)); afterDocChange(); frames(2);
        g_pattern = 0; g_fx = 0; g_fxScale = 1; setTool(T_POSSESSED); g_possReach = 1;
        u32 cols[6] = { HEX(0x2040C0), HEX(0x8020A0), HEX(0x208040), HEX(0xC02020), HEX(0xD08000), HEX(0x000000) };
        Layer& L = activeLayer(); size_t undos = g_undo.size(); int prev = 0; bool allOk = true;
        for (int m = 0; m < 6; m++) {
            g_possMode = m; g_fg = cols[m]; g_possSize = m == 5 ? 5 : 4; if (m == 1) g_fx = 1;
            float cx = 100.f + (m % 3) * 200, cy = 100.f + (m / 3) * 200;
            appMouseMove(wx(cx - 30), wy(cy)); appMouseButton(0, true, wx(cx - 30), wy(cy), false);
            for (int f = 0; f < 120; f++) { float t = f / 120.f; appMouseMove(wx(cx - 30 + 60 * t), wy(cy + sinf(t * 6.28f) * 10)); possessedFrame(1.0 / 60); }
            appMouseButton(0, false, wx(cx + 30), wy(cy), false); g_fx = 0;
            int ink = 0, stray = 0;
            for (int y = (int)cy - 100; y < (int)cy + 100; y++) for (int x = (int)cx - 100; x < (int)cx + 100; x++) if (L.col[(size_t)y * 600 + x] != HEX(0xFFFFFF)) { ink++; if (fabsf(x - cx) > 40 || fabsf(y - cy) > 20) stray++; }
            (void)prev;
            LOG("possessed %d (%s): %d pixels painted in its panel, %d of them off the cursor's own path", m, POSS_NAMES[m], ink, stray);
            if (ink < 300) allOk = false;
        }
        check(allOk && g_undo.size() == undos + 6 && g_undo.back().what == "Possessed Marker", "possessed marker: every spirit paints on its own, one undo step each");
        frames(1); shotPng("23_possessed_app.png");
        shotCrop("23_possessed.png", cxToUI(0), cyToUI(0), cxToUI(600) - cxToUI(0), cyToUI(400) - cyToUI(0), 1);
        // goochie: the Spiral grows out of the cursor, and every new one is a different width
        {
            g_possMode = 1; std::vector<float> widths; bool fromCursor = true, grows = true;
            for (int r = 0; r < 6; r++) {
                docNew(400, 400, HEX(0xFFFFFF)); afterDocChange();
                appMouseMove(wx(200), wy(200)); appMouseButton(0, true, wx(200), wy(200), false);
                float early = 0, maxD = 0, prevD = 0; int shrinks = 0;
                for (int f = 0; f < 360; f++) {
                    possessedFrame(1.0 / 60);
                    float d = hypotf(g_poss.gx - 200, g_poss.gy - 200);
                    if (f == 2) early = d;
                    if (maxD < g_poss.w * 0.98f && d + 0.5f < prevD) shrinks++;   // must only grow on the way out
                    prevD = d; maxD = tmax(maxD, d);
                }
                appMouseButton(0, false, wx(200), wy(200), false);
                if (early > 12) fromCursor = false; if (shrinks > 0) grows = false;
                widths.push_back(maxD);
            }
            float lo = *std::min_element(widths.begin(), widths.end()), hi = *std::max_element(widths.begin(), widths.end());
            LOG("spiral: widths %.0f %.0f %.0f %.0f %.0f %.0f", widths[0], widths[1], widths[2], widths[3], widths[4], widths[5]);
            check(fromCursor && grows && hi > lo * 1.3f, "possessed marker: the Spiral grows out of the cursor, a different width every stroke");
            frames(1); shotPng("23_spiral_app.png");
        }
        // goochie: the Pentagram starts at a different corner and goes round a different way each time
        {
            g_possMode = 3; std::vector<float> firstAng; std::vector<float> turn;
            for (int r = 0; r < 8; r++) {
                docNew(300, 300, HEX(0xFFFFFF)); afterDocChange();
                appMouseMove(wx(150), wy(150)); appMouseButton(0, true, wx(150), wy(150), false);
                float a0 = 0, a1 = 0; bool got0 = false;
                for (int f = 0; f < 70; f++) {
                    possessedFrame(1.0 / 60);
                    if (!got0 && g_poss.vert == 1) { a0 = atan2f(g_poss.gy - 150, g_poss.gx - 150); got0 = true; }
                    if (got0 && g_poss.vert == 2) { a1 = atan2f(g_poss.gy - 150, g_poss.gx - 150); break; }
                }
                appMouseButton(0, false, wx(150), wy(150), false);
                float d = a1 - a0; while (d > 3.14159f) d -= 6.2831853f; while (d < -3.14159f) d += 6.2831853f;
                firstAng.push_back(a0); turn.push_back(d);
            }
            int distinct = 0, cw = 0, ccw = 0;
            for (size_t i = 0; i < firstAng.size(); i++) { bool same = false; for (size_t j = 0; j < i; j++) if (fabsf(firstAng[i] - firstAng[j]) < 0.2f) same = true; if (!same) distinct++; if (turn[i] > 0) cw++; else ccw++; }
            LOG("pentagram: %d different first corners of 8, %d go round one way, %d the other", distinct, cw, ccw);
            check(distinct >= 4 && cw >= 1 && ccw >= 1, "possessed marker: the Pentagram starts at a new corner and picks its direction every stroke");
        }
        shotCrop("23_possessed_sigils.png", 0, LY.optA.y0 - 12, 115, 75, 4);
        setTool(T_PENCIL); g_fg = HEX(0x000000);
    }
    // tree: grows over a little scene in stages; one undo step; nothing outside its box changes; interrupting finishes it
    {
        const int TW = 360, TH = 400;
        docNew(TW, TH, HEX(0xFFFFFF)); afterDocChange(); frames(2);
        g_pattern = 0; g_fx = 0; g_fxScale = 1;
        g_fg = HEX(0x3A78D8); g_bg = HEX(0xFFD9A0); g_gradRadial = false; setTool(T_GRADIENT); drag({ 180, 10, 180, 300 });
        g_fg = g_bg = HEX(0x5A8A30); setTool(T_RECT); g_fillStyle = 2; drag({ 0, 310, 359, 399 });
        g_fg = g_bg = HEX(0x7A5030); drag({ 0, 350, 359, 399 });
        g_fx = 6; g_fg = g_bg = HEX(0xFF8000); setTool(T_ELLIPSE); drag({ 40, 40, 110, 110 }); g_fx = 0;
        g_fg = g_bg = HEX(0xC03030); setTool(T_RECT); drag({ 250, 230, 330, 309 });
        g_fg = HEX(0xFFFFFF); g_bg = HEX(0x2050A0); g_pattern = 4; drag({ 0, 150, 359, 180 }); g_pattern = 0;
        g_fg = HEX(0x202020); setTool(T_LINE); g_lineWidth = 2; for (int k = 0; k < 6; k++) drag({ 20.f + k * 60, 200, 50.f + k * 60, 290 });
        Layer& L = activeLayer(); std::vector<u32> before = L.col; size_t undos = g_undo.size();
        g_fg = HEX(0x5A3A1A); g_bg = HEX(0x30B040); g_treeShape = 1; g_treeSize = 300; setTool(T_TREE);
        drag({ 180, 330 });
        check(g_tree.on && g_undo.size() == undos, "tree: planted, growing, nothing in the undo list yet");
        Doc strip; strip.w = TW * 5; strip.h = TH; strip.layers.push_back(newLayer(strip.w, strip.h, "strip"));
        auto snap = [&](int k) { std::vector<u32> f; flatten(g_doc, f, 0.5f); for (int y = 0; y < TH; y++) memcpy(&strip.layers[0]->col[(size_t)y * strip.w + k * TW], &f[(size_t)y * TW], TW * 4); };
        snap(0);
        float stops[4] = { 0.7f, 1.3f, 2.0f, 9.f }; float age = 0; int k = 1;
        for (float st : stops) {
            while (age < st && g_tree.on) { treeUpdate(1.0 / 30); age += 1.f / 30; }
            frames(1); snap(k); shotPng("22_tree_app.png");
            char nm[64]; snprintf(nm, sizeof nm, "22_tree_%d.png", k); shotCrop(nm, cxToUI(0), cyToUI(0), cxToUI((float)TW) - cxToUI(0), cyToUI((float)TH) - cyToUI(0), 1);
            k++;
        }
        std::string err; saveImageFile("test_results/22_tree_stages.png", strip, 0, err);
        int changed = 0, outside = 0; IRect bx = g_tree.box;
        for (int y = 0; y < TH; y++) for (int x = 0; x < TW; x++) { size_t i = (size_t)y * TW + x; if (L.col[i] == before[i]) continue; if (bx.has(x, y)) changed++; else outside++; }
        LOG("tree: %d segments, %d leaf clumps, %d pixels changed, %d outside its box", (int)g_tree.segs.size(), (int)g_tree.leaves.size(), changed, outside);
        check(!g_tree.on && g_undo.size() == undos + 1 && g_undo.back().what == "Tree" && changed > 15000 && outside == 0 && g_tree.leaves.empty(), "tree: grows (bare branches, no leaves), one undo step, stays in its box");
        { int below = 0; for (int y = 345; y < TH; y++) for (int x = 0; x < TW; x++) { size_t i = (size_t)y * TW + x; if (L.col[i] != before[i]) below++; }
          bool noRoots = true; for (auto& s : g_tree.segs) if (s.root) noRoots = false;
          LOG("tree: %d px changed well below the seed", below); for (auto& s : g_tree.segs) if (s.y1 > 331 || s.y0 > 331) noRoots = false;   /* nothing grows down below the seed */
          check(noRoots, "tree: no roots grow down from the seed"); }
        // goochie: planting a new tree lets the growing one finish its animation; they grow together, one undo step
        { undos = g_undo.size(); std::vector<u32> pre = L.col;
          g_treeShape = 1; g_treeSize = 160; drag({ 70, 330 });
          for (int i = 0; i < 15; i++) treeUpdate(1.0 / 30);
          float firstAge = g_trees.empty() ? -1 : g_trees[0].age;
          g_treeShape = 3; drag({ 290, 330 });
          bool both = g_trees.size() == 2 && g_tree.on && g_trees[0].age >= firstAge && treeStage(g_trees[0]) < 1.f && firstAge > 0.4f && firstAge < 1.0f;
          for (int i = 0; i < 5; i++) treeUpdate(1.0 / 30);
          bool stillGrowing = g_trees.size() == 2 && treeStage(g_trees[0]) < 1.f && treeStage(g_trees[1]) < 1.f;
          frames(1); shotPng("22_tree_two_growing.png");
          int n = 0; while (!g_trees.empty() && n < 400) { treeUpdate(1.0 / 30); n++; }
          int left = 0, right = 0; for (int y = 0; y < TH; y++) for (int x = 0; x < TW; x++) { size_t i = (size_t)y * TW + x; if (L.col[i] != pre[i]) { if (x < 180) left++; else right++; } }
          LOG("tree: two at once: first at %.2f s when the second went in, %d px changed left, %d right, finished after %d more frames (both %d, still growing %d, undo +%d)", firstAge, left, right, n, (int)both, (int)stillGrowing, (int)(g_undo.size() - undos));
          check(both && stillGrowing && left > 3000 && right > 3000 && g_undo.size() == undos + 1 && g_undo.back().what == "Tree" && n > 50,
                "tree: a new tree doesn't finish the growing one: both grow on together, one undo step"); }
        // planting another then painting straight away finishes the tree first
        undos = g_undo.size(); g_treeShape = 3; g_treeSize = 160; drag({ 80, 330 });
        for (int i = 0; i < 20; i++) treeUpdate(1.0 / 30);
        g_fg = HEX(0xFFFFFF); setTool(T_BRUSH); g_brushSize = 6; drag({ 300, 20, 340, 30 });
        check(!g_tree.on && g_undo.size() == undos + 2 && g_undo[g_undo.size() - 2].what == "Tree", "tree: interrupted by the brush, it finishes as its own undo step");
        frames(1); shotPng("22_tree_app.png");
        setTool(T_PENCIL); g_fg = HEX(0x000000); g_bg = HEX(0xFFFFFF);
    }
    // bomb close-up: a grid with stripes, so the stretch and ripples show
    {
        docNew(400, 300, HEX(0xFFFFFF)); afterDocChange(); frames(2);
        Layer& L = activeLayer();
        for (int y = 0; y < 300; y++) for (int x = 0; x < 400; x++) {
            u32 c = ((x / 20 + y / 20) & 1) ? HEX(0xF0C040) : HEX(0x3070D0);
            if (x % 20 < 2 || y % 20 < 2) c = HEX(0x202020);
            if ((x + y) % 40 < 6) c = HEX(0xE03050);
            L.col[(size_t)y * 400 + x] = c;
        }
        layerTouch(L, mkRect(0, 0, 400, 300)); frames(1);
        setTool(T_BOMB); g_bombSize = 140;
        appMouseMove(wx(200), wy(150)); appMouseButton(0, true, wx(200), wy(150), false); appMouseButton(0, false, wx(200), wy(150), false);
        for (int i = 0; i < 600 && (!g_bombs.empty() || !g_parts.empty() || !g_blasts.empty()); i++) bombsUpdate(1.0 / 60), appUpdateParticles(1.0 / 60);
        { std::string err; saveImageFile("test_results/19_bomb_ripple_layer.png", g_doc, 0, err); }
        frames(1); shotPng("19_bomb_ripple.png"); shotCrop("19_bomb_ripple_zoom.png", cxToUI(0), cyToUI(0), cxToUI(400) - cxToUI(0), cyToUI(300) - cyToUI(0), 2);
        setTool(T_PENCIL);
    }
    zoomFit(); frames(1);
    // ui font check: draw every glyph big into the UI and save that crop
    LOG("font ok %d", (int)g_fontOk);
    { std::vector<u32> keepUi = g_ui; int kw = UW, kh = UH; IRect kc = g_clip;
      iconSheet("icons/icons200.png", 2);
      iconGrid("icons/icons200_grid.png", 4, 3, HEX(0xC0C0C0));
      iconGrid("icons/icons200_atlas.png", 1, 0, 0); g_ui = keepUi; UW = kw; UH = kh; g_clip = kc; }
    { std::vector<u8> f; check(readFile("icons/icons200.png", f) && f.size() > 1000, "icon sheet written"); }
    lateTests();
    parTests();
    aiTests();
    LOG("selftest done, %d failures", g_fails);
}

static int ggMain(int argc, char** argv) {
    bool selftest = false, artwork = false, ai = false, bridge = false, bridgeOnly = false; std::string open, aiFile;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--selftest")) selftest = true; else if (!strcmp(argv[i], "--artwork")) artwork = true;
        else if (!strcmp(argv[i], "--ai")) ai = true;                // open with the AI connector on (just for this run)
        else if (!strcmp(argv[i], "--mcp")) bridge = true;           // no window: MCP over stdin / stdout, passed on to the open window
        else if (!strcmp(argv[i], "--mcp-test") && i + 1 < argc) { bridge = bridgeOnly = true; aiFile = argv[++i]; }   // the self test's bridge: never opens a window
        else open = argv[i];
    }
    if (bridge) return aiBridgeMain(aiFile.empty() ? aiInfoFile() : aiFile, !bridgeOnly);
#ifndef GG_ARTWORK
    artwork = false;   // the app itself has no artwork in it
#endif
    if (artwork) { selftest = true; g_logf = fopen("test_results/artwork.log", "w"); }
    else if (selftest) g_logf = fopen("test_results/selftest.log", "w");
    if (!platInit(1280, 720, "untitled - GGPaint")) { fatal("Could not open a window."); return 1; }
    appInit();
    if (!vkInit()) { fatal(std::string("Vulkan could not start: ") + g_vkErr); return 1; }
    if (selftest) {
        g_cfgPath.clear();   // never touch the user's settings from a test run
        g_achS = AchStats(); g_achPopups = false; g_achTrack = true;   /* a test run starts with no achievements and shows no popups (only the achievement test turns them on) */
        g_platIgnoreInput = true;   // nor let the real mouse passing over the test window move things
        g_animate = true; g_fxSpeed = 1; g_smooth = true;
#ifdef GG_ARTWORK
        if (artwork) { skinGen(); frames(3); artworkAll(); LOG("artwork done, %d failures", g_fails); if (g_logf) fclose(g_logf); platQuit(); return g_fails ? 2 : 0; }
#endif
        runSelftest(); if (g_logf) fclose(g_logf); platQuit(); return g_fails ? 2 : 0;
    }
#ifdef _WIN32
    CreateMutexW(0, FALSE, L"Local\\ggpaint-window");   // how the --mcp bridge knows a window is open; goes away with the process
#endif
    if (ai && !g_aiOn) g_aiSession = true;
    if (ai || g_aiOn) { aiSwitch(true); saveConfig(); }
    if (!open.empty()) openPath(open);
    while (!g_quitNow && platPump()) frame();
    aiNetStop();
    saveConfig();
    platQuit();
    return 0;
}

#ifdef _WIN32
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    int argc = 0; LPWSTR* wv = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::vector<std::string> args; std::vector<char*> argv;
    for (int i = 0; i < argc; i++) args.push_back(narrow(wv[i]));
    for (auto& a : args) argv.push_back(&a[0]);
    LocalFree(wv);
    return ggMain(argc, argv.data());
}
#else
int main(int argc, char** argv) { return ggMain(argc, argv); }
#endif

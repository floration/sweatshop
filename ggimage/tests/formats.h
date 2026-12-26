// The image decoders: against other libraries, against files made by hand, and against damage.
#pragma once
#include "common.h"
#include <map>

static bool slurp(const fs::path& p, Buffer& b) {
#ifdef _WIN32
    return readFile(narrow(p.wstring()), b);
#else
    return readFile(p.string(), b);
#endif
}
static ImagePtr own(const Out& o) { bool known; return decodeOwn({o.data(), o.size()}, known); }

struct Difference { int worst = 0; int64_t count = 0; double mean = 0; bool sizes = true; };
static Difference compare(const Image& a, const Image& b) {
    Difference d;
    if (a.w != b.w || a.h != b.h) { d.sizes = false; d.worst = 999; return d; }
    double sum = 0;
    for (int64_t i = 0; i < a.pixels(); i++) {
        uint32_t p = a.px[i], q = b.px[i];
        if (p == q) continue;
        d.count++;
        for (int s = 0; s < 32; s += 8) { int e = std::abs((int)(p >> s & 255) - (int)(q >> s & 255)); d.worst = std::max(d.worst, e); sum += e; }
    }
    d.mean = sum / 4 / a.pixels();
    return d;
}

// ---------------------------------------------------------------- against the reference libraries, see make_samples.py

static void references() {
    struct Sum { int files = 0, same = 0, unread = 0, worst = 0; double mean = 0; std::string which; };
    std::map<std::string, Sum> kinds;
    if (!fs::exists("obj/ref/done.txt")) { SAY("      no reference images in obj/ref, that part is skipped"); return; }
    std::vector<fs::path> files;
    for (auto& e : fs::directory_iterator("obj/ref")) if (e.path().extension() == ".raw") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    for (auto& raw : files) {
        fs::path file = raw;
        file.replace_extension();
        std::string name = file.filename().string(), kind = name.substr(0, name.find('_')) + file.extension().string();
        Sum& s = kinds[kind];
        s.files++;
        Buffer r, f;
        slurp(raw, r);
        slurp(file, f);
        Bytes b = r.bytes();
        ImagePtr want = newImage(b.le32(0), b.le32(4));
        for (int64_t i = 0; i < want->pixels(); i++) { const uint8_t* p = b.p + 8 + i * 4; want->px[i] = rgba(p[0], p[1], p[2], p[3]); }
        finishAlpha(*want);
        bool known;
        ImagePtr got = decodeOwn(f.bytes(), known);
        if (!got) { s.unread++; s.which = name; continue; }
        Difference d = compare(*got, *want);
        if (!d.count && d.sizes) s.same++;
        else if (d.worst > s.worst) { s.worst = d.worst; s.which = name; s.mean = d.mean; }
    }
    for (auto& k : kinds) {
        Sum& s = k.second;
        CHECK(!s.unread && s.worst <= 1, "%-22s %d files, %d exactly the same, %d unreadable, off by %d at most (mean %.3f) %s", k.first.c_str(), s.files, s.same, s.unread, s.worst, s.mean, s.which.c_str());
    }
    // a picture held in eight ways has to look the same
    for (const char* ext : {"jpg", "tif"}) {
        Buffer f;
        int good = 0;
        ImagePtr first;
        for (int o = 1; o <= 8; o++) {
            bool known;
            if (!slurp("obj/ref/orient" + std::to_string(o) + "_40x24." + ext, f)) continue;
            ImagePtr im = decodeOwn(f.bytes(), known);
            if (!im) continue;
            if (o == 1) first = im;
            if (!first) break;
            Image expect;
            expect.w = 40; expect.h = 24;
            expect.px.reset(new uint32_t[40 * 24]);
            memcpy(expect.px.get(), first->px.get(), 40 * 24 * 4);
            orient(expect, o);
            Difference d = compare(*im, expect);
            good += d.sizes && !d.count;
        }
        CHECK(good == 8, "Exif orientation in %s: %d of 8", ext, good);
    }
}

// ---------------------------------------------------------------- made by hand

static void byHand() {
    // orient against the definition: which corner of the stored picture is at the top left
    {
        const char* want[9] = {"", "abcdef", "cbafed", "fedcba", "defabc", "adbecf", "daebfc", "fcebda", "cfbead"};
        int good = 0;
        for (int o = 1; o <= 8; o++) {
            ImagePtr im = newImage(3, 2);
            for (int i = 0; i < 6; i++) im->px[i] = 'a' + i;
            orient(*im, o);
            std::string s;
            for (int i = 0; i < 6; i++) s += (char)im->px[i];
            good += s == want[o] && im->w == (o > 4 ? 2 : 3);
        }
        CHECK(good == 8, "turning and mirroring: %d of 8", good);
    }
    // every PNG kind, interlaced and not, against a slow reading of the same samples
    int good = 0, all = 0;
    srand(7);
    for (int color : {0, 2, 3, 4, 6}) for (int depth : {1, 2, 4, 8, 16}) {
        if ((color == 3 && depth == 16) || (color != 0 && color != 3 && depth < 8)) continue;
        for (int size : {1, 2, 3, 5, 9, 33}) for (int interlaced : {0, 1}) for (int key : {0, 1}) {
            if (key && color >= 4) continue;
            int w = size, h = std::max(1, size - 2 + (int)(color == 2) * 3), n = color == 2 ? 3 : color == 4 ? 2 : color == 6 ? 4 : 1, most = (1 << depth) - 1;
            std::vector<int> v((size_t)w * h * n);
            for (int& x : v) x = rand() * 7 & most;
            Out palette, trns;
            if (color == 3) for (int i = 0; i <= most; i++) for (int c = 0; c < 3; c++) palette.push_back((uint8_t)rand());
            if (key && color == 3) for (int i = 0; i <= most / 2; i++) trns.push_back((uint8_t)rand());
            if (key && color != 3) for (int c = 0; c < n; c++) be(trns, v[c], 2);
            Out raw;
            static const int X0[] = {0, 4, 0, 2, 0, 1, 0}, Y0[] = {0, 0, 4, 0, 2, 0, 1}, DX[] = {8, 8, 4, 4, 2, 2, 1}, DY[] = {8, 8, 8, 4, 4, 2, 2};
            for (int pass = 0; pass < (interlaced ? 7 : 1); pass++) {
                int x0 = interlaced ? X0[pass] : 0, y0 = interlaced ? Y0[pass] : 0, dx = interlaced ? DX[pass] : 1, dy = interlaced ? DY[pass] : 1;
                if (x0 >= w) continue;
                std::vector<uint8_t> up;
                int bpp = std::max(1, n * depth / 8);
                for (int y = y0; y < h; y += dy) {
                    std::vector<uint8_t> line;
                    uint32_t acc = 0;
                    int have = 0;
                    for (int x = x0; x < w; x += dx) for (int c = 0; c < n; c++) {
                        acc = acc << depth | v[((size_t)y * w + x) * n + c];
                        for (have += depth; have >= 8; have -= 8) line.push_back((uint8_t)(acc >> (have - 8)));
                    }
                    if (have) line.push_back((uint8_t)(acc << (8 - have)));
                    if (up.empty()) up.assign(line.size(), 0);
                    int f = rand() % 5;
                    raw.push_back((uint8_t)f);
                    for (size_t i = 0; i < line.size(); i++) {
                        int a = (int)i >= bpp ? line[i - bpp] : 0, b = up[i], c = (int)i >= bpp ? up[i - bpp] : 0;
                        int p = a + b - c, pa = abs(p - a), pb = abs(p - b), pc = abs(p - c), paeth = pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
                        raw.push_back((uint8_t)(line[i] - (f == 0 ? 0 : f == 1 ? a : f == 2 ? b : f == 3 ? (a + b) / 2 : paeth)));
                    }
                    up = line;
                }
            }
            all++;
            ImagePtr im = own(pngFile(w, h, depth, color, interlaced != 0, raw, palette, trns));
            if (!im || im->w != w || im->h != h) continue;
            bool same = true;
            for (int i = 0; i < w * h; i++) {
                const int* s = &v[(size_t)i * n];
                int q[4] = {0, 0, 0, 255};
                auto to8 = [&](int x) { return (int)(x * 255.0 / most + 0.5); };
                if (color == 3) { for (int c = 0; c < 3; c++) q[c] = palette[s[0] * 3 + c]; if (s[0] < (int)trns.size()) q[3] = trns[s[0]]; }
                else {
                    for (int c = 0; c < 3; c++) q[c] = to8(s[n < 3 ? 0 : c]);
                    if (n == 2 || n == 4) q[3] = to8(s[n - 1]);
                    if (key) { bool hit = true; for (int c = 0; c < n; c++) hit &= s[c] == v[c]; if (hit) q[3] = 0; }
                }
                uint32_t p = premultiplied(rgba(q[0], q[1], q[2], q[3]));
                for (int k = 0; k < 32; k += 8) if (abs((int)(p >> k & 255) - (int)(im->px[i] >> k & 255)) > (depth == 16 ? 1 : 0)) same = false;
            }
            good += same;
        }
    }
    CHECK(good == all, "PNG of every depth, color, filter, interlaced or not: %d of %d", good, all);

    auto shows = [](const char* name, const Out& file, int w, int h, std::vector<uint32_t> px) {
        ImagePtr im = own(file);
        bool same = im && im->w == w && im->h == h;
        for (size_t i = 0; same && i < px.size(); i++) same = im->px[i] == px[i];
        std::string seen;
        if (im && !same) { char b[40]; snprintf(b, 40, "%dx%d", im->w, im->h); seen = b; for (int i = 0; i < std::min<int64_t>(12, im->pixels()); i++) { snprintf(b, 40, " %08x", im->px[i]); seen += b; } }
        CHECK(same, "%s %s", name, im ? seen.c_str() : "unreadable");
    };
    const uint32_t R = 0xffff0000, G = 0xff00ff00, B = 0xff0000ff, W = 0xffffffff, K = 0xff000000;
    auto bmp = [](int w, int h, int depth, int packing, const Out& colors, const Out& px) {
        Out o;
        put(o, "BM"); le(o, 0, 4); le(o, 0, 4); le(o, (uint32_t)(54 + colors.size()), 4);
        le(o, 40, 4); le(o, w, 4); le(o, h, 4); le(o, 1, 2); le(o, depth, 2); le(o, packing, 4); le(o, 0, 4); le(o, 0, 4); le(o, 0, 4); le(o, packing == 3 ? 0 : (uint32_t)colors.size() / 4, 4); le(o, 0, 4);
        o.insert(o.end(), colors.begin(), colors.end());
        o.insert(o.end(), px.begin(), px.end());
        return o;
    };
    Out rgbk = {0, 0, 0, 0, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 0};
    shows("BMP 1 bit", bmp(9, 1, 1, 0, {0, 0, 0, 0, 255, 255, 255, 0}, {0xa5, 0x80, 0, 0}), 9, 1, {W, K, W, K, K, W, K, W, W});
    shows("BMP 4 bit, upside down", bmp(3, -2, 4, 0, rgbk, {0x12, 0x30, 0, 0, 0x32, 0x10, 0, 0}), 3, 2, {R, G, B, B, G, R});
    shows("BMP run lengths 8 bit", bmp(4, 2, 8, 1, rgbk, {3, 1, 1, 2, 0, 0, 0, 3, 1, 2, 3, 0, 1, 0, 0, 1}), 4, 2, {R, G, B, K, R, R, R, G});
    shows("BMP run lengths 4 bit", bmp(5, 1, 4, 2, rgbk, {5, 0x12, 0, 1}), 5, 1, {R, G, R, G, R});
    shows("BMP 16 bit 565", bmp(3, 1, 16, 3, {0, 0xf8, 0, 0, 0xe0, 7, 0, 0, 0x1f, 0, 0, 0}, {0, 0xf8, 0xe0, 7, 0x1f, 0, 0, 0}), 3, 1, {R, G, B});
    shows("BMP 16 bit 555", bmp(2, 1, 16, 0, {}, {0, 0x7c, 0xff, 0x7f}), 2, 1, {R, W});
    shows("BMP 32 bit with alpha left at 0", bmp(2, 1, 32, 0, {}, {0, 0, 255, 0, 255, 0, 0, 0}), 2, 1, {R, B});

    Out os2;
    put(os2, "BM"); le(os2, 0, 4); le(os2, 0, 4); le(os2, 32, 4); le(os2, 12, 4); le(os2, 2, 2); le(os2, 1, 2); le(os2, 1, 2); le(os2, 1, 2);
    for (uint8_t v : {0, 0, 255, 255, 0, 0, 0x40, 0, 0, 0}) os2.push_back(v);
    shows("BMP from OS/2", os2, 2, 1, {R, B});

    Out ico;
    le(ico, 0x10000, 4); le(ico, 1, 2); for (int v : {2, 2, 0, 0}) ico.push_back((uint8_t)v); le(ico, 1, 2); le(ico, 24, 2); le(ico, 40 + 16 + 8, 4); le(ico, 22, 4);
    le(ico, 40, 4); le(ico, 2, 4); le(ico, 4, 4); le(ico, 1, 2); le(ico, 24, 2); for (int i = 0; i < 6; i++) le(ico, 0, 4);
    for (int v : {255, 0, 0, 0, 0, 255, 0, 0, 0, 0, 255, 0, 255, 0, 0, 0}) ico.push_back((uint8_t)v);
    for (int v : {0x40, 0, 0, 0, 0, 0, 0, 0}) ico.push_back((uint8_t)v);
    shows("ICO with a mask", ico, 2, 2, {R, G, B, 0});

    auto text = [](const char* s, Out more = {}) { Out o; put(o, s); o.insert(o.end(), more.begin(), more.end()); return o; };
    shows("PBM text", text("P1\n# hi\n3 1\n101\n"), 3, 1, {K, W, K});
    shows("PGM text", text("P2 2 1 15 0 15"), 2, 1, {K, W});
    shows("PPM text", text("P3\n2 1\n255\n255 0 0  0 0 255\n"), 2, 1, {R, B});
    shows("PBM", text("P4 9 1\n", {0xa5, 0x80}), 9, 1, {K, W, K, W, W, K, W, K, K});
    shows("PGM 16 bit", text("P5 2 1 65535\n", {255, 255, 0, 0}), 2, 1, {W, K});
    shows("PPM", text("P6 #x\n1 2 255\n", {255, 0, 0, 0, 255, 0}), 1, 2, {R, G});
    shows("PAM with alpha", text("P7\nWIDTH 2\nHEIGHT 1\nDEPTH 4\nMAXVAL 255\nTUPLTYPE RGB_ALPHA\nENDHDR\n", {255, 0, 0, 255, 9, 9, 9, 0}), 2, 1, {R, 0});

    Out qoi;
    put(qoi, "qoif"); be(qoi, 7, 4); be(qoi, 1, 4); qoi.push_back(4); qoi.push_back(0);
    // red by value, twice more, one step off, by luma, back to the red seen before, transparent
    for (int v : {0xfe, 255, 0, 0, 0xc1, 0x40 | 1 << 4 | 2 << 2 | 3, 0x80 | 42, 0x88, 0, 0xff, 1, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 1}) qoi.push_back((uint8_t)v);
    qoi[14 + 8] = (uint8_t)((255 * 3 + 255 * 11) & 63);
    shows("QOI", qoi, 7, 1, {R, R, R, 0xfffe0001, 0xff080a0b, R, 0});

    auto psd = [](int mode, int channels, int depth, bool packed, Out px, int layers = 0) {
        Out o;
        put(o, "8BPS"); be(o, 1, 2); be(o, 0, 4); be(o, 0, 2); be(o, channels, 2); be(o, 1, 4); be(o, 2, 4); be(o, depth, 2); be(o, mode, 2); be(o, 0, 4); be(o, 0, 4);
        if (layers) { be(o, 8, 4); be(o, 4, 4); be(o, layers & 0xffff, 2); be(o, 0, 2); } else be(o, 0, 4);
        be(o, packed, 2);
        o.insert(o.end(), px.begin(), px.end());
        return o;
    };
    shows("PSD", psd(3, 3, 8, false, {255, 0, 0, 0, 0, 255}), 2, 1, {R, B});
    shows("PSD packed", psd(3, 3, 8, true, {0, 2, 0, 2, 0, 2, 255, 255, 255, 0, 255, 0}), 2, 1, {R, R});
    shows("PSD 16 bit gray", psd(1, 1, 16, false, {255, 255, 0, 0}), 2, 1, {W, K});
    shows("PSD CMYK", psd(4, 4, 8, false, {255, 0, 0, 255, 0, 255, 255, 255}), 2, 1, {R, 0xff00ffff});
    shows("PSD with alpha", psd(3, 4, 8, false, {255, 255, 0, 255, 0, 255, 255, 0}, -1), 2, 1, {R, 0});

    // a GIF whose picture sits in a corner of its canvas, with a transparent color
    Out gif;
    put(gif, "GIF89a"); le(gif, 3, 2); le(gif, 2, 2); for (int v : {0x91, 0, 0, 0, 0, 0, 255, 0, 0, 0, 255, 0, 0, 0, 255}) gif.push_back((uint8_t)v);
    for (int v : {0x21, 0xf9, 4, 1, 0, 0, 3, 0, 0x2c, 1, 0, 0, 0, 2, 0, 1, 0, 0, 2, 2, 0x4c, 1 | 0, 0, 0x3b}) gif.push_back((uint8_t)v);
    // codes of 3 bits: clear 4, 1, 3, stop 5
    gif[gif.size() - 4] = 4 | 1 << 3 | (3 << 6 & 255);
    gif[gif.size() - 3] = 3 >> 2 | 5 << 1;
    shows("GIF", gif, 3, 2, {0, R, 0, 0, 0, 0});

    // an animated WebP made out of a still one: its first frame sits at 4,2 on a canvas of 30 x 20
    Buffer still;
    if (slurp("obj/ref/losslessalpha60_17x13.webp", still)) {
        Bytes s = still.bytes();
        size_t at = 12;
        while (at < s.n && !s.is(at, "VP8L")) at += 8 + ((s.le32(at + 4) + 1) & ~1u);
        Bytes picture = s.from(at);
        Out frame, all;
        auto put24 = [](Out& o, uint32_t v) { le(o, v, 3); };
        put24(frame, 2); put24(frame, 1); put24(frame, 16); put24(frame, 12); put24(frame, 100); frame.push_back(0);
        frame.insert(frame.end(), picture.p, picture.p + 8 + ((picture.le32(4) + 1) & ~1u));
        put(all, "WEBPVP8X"); le(all, 10, 4); le(all, 0x12, 4); put24(all, 29); put24(all, 19);
        put(all, "ANIM"); le(all, 6, 4); le(all, 0, 4); le(all, 0, 2);
        for (int i = 0; i < 2; i++) { put(all, "ANMF"); le(all, (uint32_t)frame.size(), 4); all.insert(all.end(), frame.begin(), frame.end()); }
        Out o;
        put(o, "RIFF"); le(o, (uint32_t)all.size(), 4); o.insert(o.end(), all.begin(), all.end());
        bool known;
        ImagePtr a = decodeOwn(s, known), b = own(o);
        bool same = a && b && b->w == 30 && b->h == 20;
        for (int y = 0; same && y < 20; y++) for (int x = 0; x < 30; x++) same &= b->px[y * 30 + x] == (x >= 4 && y >= 2 && x < 21 && y < 15 ? a->px[(y - 2) * 17 + x - 4] : 0);
        CHECK(same, "the first frame of an animated WebP");
    }
#ifdef _WIN32
    // print colors in a JPEG
    {
        const uint32_t inks[4] = {0x00000000, 0xff000000, 0x000000ff, 0x00ffff00};      // KYMC: paper, black, cyan, red
        std::vector<uint32_t> px(64 * 16);
        for (int y = 0; y < 16; y++) for (int x = 0; x < 64; x++) px[(size_t)y * 64 + x] = inks[x / 16];
        IStream* memory = nullptr;
        Com<IWICImagingFactory> f;
        Com<IWICBitmapEncoder> e;
        Com<IWICBitmapFrameEncode> fr;
        CreateStreamOnHGlobal(nullptr, TRUE, &memory);
        WICPixelFormatGUID pf = GUID_WICPixelFormat32bppCMYK;
        bool made = memory && SUCCEEDED(makeFactory(f)) && SUCCEEDED(f->CreateEncoder(GUID_ContainerFormatJpeg, nullptr, e.put())) && SUCCEEDED(e->Initialize(memory, WICBitmapEncoderNoCache)) &&
                    SUCCEEDED(e->CreateNewFrame(fr.put(), nullptr)) && SUCCEEDED(fr->Initialize(nullptr)) && SUCCEEDED(fr->SetSize(64, 16)) && SUCCEEDED(fr->SetPixelFormat(&pf)) &&
                    SUCCEEDED(fr->WritePixels(16, 256, 4096, (BYTE*)px.data())) && SUCCEEDED(fr->Commit()) && SUCCEEDED(e->Commit());
        STATSTG st = {};
        if (memory) memory->Stat(&st, STATFLAG_NONAME);
        Out o((size_t)st.cbSize.QuadPart);
        LARGE_INTEGER zero = {};
        ULONG got = 0;
        if (memory) { memory->Seek(zero, STREAM_SEEK_SET, nullptr); memory->Read(o.data(), (ULONG)o.size(), &got); memory->Release(); }
        ImagePtr im = own(o);
        uint32_t c[4] = {};
        if (im) for (int i = 0; i < 4; i++) c[i] = im->px[8 * 64 + 8 + i * 16];
        auto about = [](uint32_t a, uint32_t b) { for (int s = 0; s < 24; s += 8) if (abs((int)(a >> s & 255) - (int)(b >> s & 255)) > 8) return false; return true; };
        CHECK(made && im && about(c[0], W) && about(c[1], K) && about(c[2], 0xff00ffff) && about(c[3], R), "JPEG with print colors: paper %06x, black %06x, cyan %06x, red %06x", c[0] & 0xffffff, c[1] & 0xffffff, c[2] & 0xffffff, c[3] & 0xffffff);
    }
#endif
}

// ---------------------------------------------------------------- damage

static uint32_t digest(const Image& im) {       // touches every pixel
    uint32_t h = 0;
    for (int64_t i = 0; i < im.pixels(); i++) h = h * 31 + im.px[i];
    return h;
}
// The samples cut off, with wrong bytes, and with bytes missing. Has to end quickly and not crash, more it can't do
static void damage(int rounds) {
    std::vector<fs::path> files;
    if (fs::exists("obj/ref")) for (auto& e : fs::directory_iterator("obj/ref")) {
        std::string n = e.path().filename().string();
        if (e.path().extension() != ".raw" && e.path().extension() != ".txt" && (n.find("64x64") != n.npos || n.find("17x13") != n.npos || n.find("333x251") != n.npos || n.find("orient6") != n.npos)) files.push_back(e.path());
    }
    std::sort(files.begin(), files.end());
    uint32_t seed = 99, sum = 0;
    auto random = [&] { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; };
    int tried = 0, shown = 0;
    double worst = 0, begin = ms();
    std::string slowest;
    for (int round = 0; round < rounds; round++) for (auto& file : files) {
        Buffer f;
        slurp(file, f);
        if (f.n > 400000 && round) continue;
        size_t n = f.n;
        // a block of exactly that size, so that reading behind it is noticed
        int kind = random() % 4;
        if (kind == 0) n = random() % n;
        if (kind == 1 || kind == 2) for (int i = 1 + random() % 6; i > 0; i--) f.p[random() % (kind == 1 ? n : std::min<size_t>(n, 200))] = (uint8_t)random();
        if (kind == 3) { size_t a = random() % n, k = std::min<size_t>(n - a, 1 + random() % 40); memmove(f.p.get() + a, f.p.get() + a + k, n - a - k); n -= k; }
        std::unique_ptr<uint8_t[]> copy(new uint8_t[n ? n : 1]);
        memcpy(copy.get(), f.p.get(), n);
        // what it was doing, in case it doesn't come back
        if (FILE* last = fopen("test_results/last_damaged.bin", "wb")) { fwrite(copy.get(), 1, n, last); fclose(last); }
        double a = ms();
        bool known;
        ImagePtr im;
        try { im = decodeOwn({copy.get(), n}, known); } catch (const std::bad_alloc&) {}
        double took = ms() - a;
        if (took > worst) { worst = took; slowest = file.filename().string(); }
        tried++;
        if (im) { shown++; if (im->pixels() < 4000000) sum += digest(*im); }
    }
    CHECK(tried > 0 && worst < 4000, "%d damaged files in %.0f s, %d still show something, the slowest took %.0f ms (%s) [%08x]", tried, (ms() - begin) / 1000, shown, worst, slowest.c_str(), sum);
    std::error_code none;
    fs::remove("test_results/last_damaged.bin", none);

    // half a file shows its first half
    int halves = 0, all = 0;
    std::string which;
    for (const char* n : {"s420_q90_base_1021x767.jpg", "s420_q90_prog_1021x767.jpg", "rgb_uint8_1021x767.png", "lossy75_1021x767.webp", "rgb_lzw_1021x767.tif", "rgb_1021x767.bmp", "rgb_none_1021x767.tga"}) {
        Buffer f, whole;
        if (!slurp(fs::path("obj/ref") / n, f)) continue;
        bool known;
        ImagePtr a = decodeOwn(f.bytes(), known), b = decodeOwn(f.bytes().part(0, f.n * 2 / 3), known);
        all++;
        if (a && b && b->w == a->w && b->h == a->h) halves++; else which += std::string(" ") + n;
    }
    CHECK(halves == all, "%d of %d kinds cut off after two thirds still open%s%s", halves, all, which.empty() ? "" : ", not", which.c_str());
}

// ---------------------------------------------------------------- how fast

static void speed() {
    for (const char* n : {"big_4000x3000.jpg", "bigprog_4000x3000.jpg", "big_4000x3000.png", "big_4000x3000.webp", "biglossless_4000x3000.webp", "big_4000x3000.tif"}) {
        Buffer f;
        if (!slurp(fs::path("obj/ref") / n, f)) continue;
        double best[2] = {1e9, 1e9};
        for (int k = 0; k < 3; k++) {
            bool known;
            double a = ms();
            decodeOwn(f.bytes(), known);
            best[0] = std::min(best[0], ms() - a);
#ifdef _WIN32
            a = ms();
            if (systemDecode(f.bytes(), "", "")) best[1] = std::min(best[1], ms() - a);
#endif
        }
        SAY("      %-28s %5.1f MB: %4.0f ms%s%s", n, f.n / 1e6, best[0], best[1] < 1e9 ? ", Windows' decoder " : "", best[1] < 1e9 ? (std::to_string((int)best[1]) + " ms").c_str() : "");
    }
}

#ifdef _WIN32
// Windows gives the first picture of an icon and we the biggest; and of a GIF only the part that its first frame covers,
// so that part is laid into a picture of the full size here
static ImagePtr sameFrame(Bytes f, const Image& mine) {
    Com<IWICImagingFactory> factory;
    Com<IWICStream> stream;
    Com<IWICBitmapDecoder> dec;
    UINT n = 0;
    if (FAILED(makeFactory(factory)) || FAILED(factory->CreateStream(stream.put())) || FAILED(stream->InitializeFromMemory((BYTE*)f.p, (DWORD)f.n))) return nullptr;
    if (FAILED(factory->CreateDecoderFromStream(stream.p, nullptr, WICDecodeMetadataCacheOnDemand, dec.put()))) return nullptr;
    dec->GetFrameCount(&n);
    ImagePtr best;
    double least = 1e9;
    bool gif = f.is(0, "GIF");
    for (UINT i = 0; i < (gif ? 1 : n); i++) {
        Com<IWICBitmapFrameDecode> frame;
        Com<IWICBitmapSource> src;
        UINT w = 0, h = 0;
        if (FAILED(dec->GetFrame(i, frame.put())) || FAILED(WICConvertBitmapSource(GUID_WICPixelFormat32bppPBGRA, frame.p, src.put())) || FAILED(src->GetSize(&w, &h))) continue;
        int left = 0, top = 0;
        if (gif) {
            size_t at = 13 + (f.u8(10) & 0x80 ? 6u << (f.u8(10) & 7) : 0);
            while (at < f.n && f.p[at] == 0x21) { for (at += 2; f.u8(at); at += f.p[at] + 1) {} at++; }
            left = f.le16(at + 1);
            top = f.le16(at + 3);
        }
        if (gif ? left + (int)w > mine.w || top + (int)h > mine.h : (int)w != mine.w || (int)h != mine.h) continue;
        ImagePtr im = newImage(mine.w, mine.h);
        std::fill(im->px.get(), im->px.get() + im->pixels(), 0);
        if (FAILED(src->CopyPixels(nullptr, mine.w * 4, mine.w * 4 * (h - 1) + w * 4, (BYTE*)(im->row(top) + left)))) continue;
        Difference d = compare(*im, mine);
        if (d.mean < least) { least = d.mean; best = im; }
    }
    return best ? best : systemDecode(f, "", "");
}
// Real files lying around next door, compared with what Windows makes of them
static void neighbors() {
    struct Sum { int files = 0, same = 0, close = 0, differ = 0, onlyWe = 0, onlyWindows = 0; std::string which; };
    std::map<std::string, Sum> kinds;
    std::error_code none;
    double begin = ms();
    std::map<std::string, int> each;
    for (fs::recursive_directory_iterator it("..", fs::directory_options::skip_permission_denied, none), end; it != end && ms() - begin < 120000; it.increment(none)) {
        std::string e = extensionOf(narrow(it->path().wstring()));
        if (it->path().filename() == "ref" || it->path().filename() == "odd" || it->path().filename() == ".git") { it.disable_recursion_pending(); continue; }
        if (!ownExtension(e) || !it->is_regular_file(none) || it->file_size(none) > 12000000 || ++each[e] > 1500) continue;
        Buffer f;
        if (!slurp(it->path(), f) || !f.n) continue;
        bool known;
        ImagePtr a = decodeOwn(f.bytes(), known), b = a ? sameFrame(f.bytes(), *a) : systemDecode(f.bytes(), "", "");
        if (!a && !b) continue;
        Sum& s = kinds[e];
        s.files++;
        if (!b) { s.onlyWe++; continue; }
        if (!a) { s.onlyWindows++; SAY("      only Windows opens %s", it->path().string().c_str()); continue; }
        Difference d = compare(*a, *b);
        if (d.sizes && !d.count) s.same++;
        else if (d.worst <= 4 || (d.sizes && d.mean < 0.6)) s.close++;
        else {
            s.differ++;
            if (s.differ < 6) for (int64_t i = 0; i < a->pixels(); i++) if (!d.sizes || a->px[i] != b->px[i]) {
                SAY("      %s: %lld of %lld pixels, first at %d,%d %08x or %08x", it->path().string().c_str(), (long long)d.count, (long long)a->pixels(), (int)(i % a->w), (int)(i / a->w), a->px[i], i < b->pixels() ? b->px[i] : 0);
                break;
            }
            s.which = it->path().string() + " " + std::to_string(a->w) + "x" + std::to_string(a->h) + " or " + std::to_string(b->w) + "x" + std::to_string(b->h) + " by " + std::to_string(d.worst); }
    }
    for (auto& k : kinds) {
        Sum& s = k.second;
        SAY("      %-6s %4d real files: %d the same as in Windows, %d nearly, %d not, %d only open here, %d only in Windows %s", k.first.c_str(), s.files, s.same, s.close, s.differ, s.onlyWe, s.onlyWindows, s.which.c_str());
    }
}
#endif

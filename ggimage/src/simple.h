// The formats that are little more than a header and pixels: BMP, ICO, TGA, PNM, QOI, PSD.
#pragma once
#include "jpeg.h"
#include "png.h"
#include "tiff.h"

// Some programs write 32 bit pixels and leave the alpha at 0: that is not an invisible image
inline void finishDoubtfulAlpha(Image& im) {
    uint32_t any = 0;
    size_t n = (size_t)im.pixels();
    for (size_t i = 0; i < n; i++) any |= im.px[i];
    if (!(any >> 24)) for (size_t i = 0; i < n; i++) im.px[i] |= 0xff000000;
    finishAlpha(im);
}

// ---------------------------------------------------------------- BMP

// d: from the header on. pixels: where they start in d, 0 = right behind the colors.
// inIcon: twice as high as it says, with a mask for the transparent parts below the picture
inline ImagePtr decodeDib(Bytes d, size_t pixels, bool inIcon) {
    uint32_t head = d.le32(0);
    if (head < 12 || head > 1000) return nullptr;
    bool old = head == 12;
    int64_t w = old ? (int64_t)d.le16(4) : (int32_t)d.le32(4), h = old ? (int64_t)d.le16(6) : (int32_t)d.le32(8);
    int depth = old ? d.le16(10) : d.le16(14), packing = old ? 0 : d.le32(16);
    bool down = h < 0;
    if (down) h = -h;
    if (inIcon) h /= 2;
    if (packing == 4) return decodeJpeg(d.from(pixels));
    if (packing == 5) return decodePng(d.from(pixels));
    if (depth != 1 && depth != 2 && depth != 4 && depth != 8 && depth != 16 && depth != 24 && depth != 32) return nullptr;
    ImagePtr im = newImage(w, h);
    if (!im) return nullptr;

    uint32_t mask[4] = {0xff0000, 0xff00, 0xff, 0};
    if (depth == 16) { mask[0] = 0x7c00; mask[1] = 0x3e0; mask[2] = 0x1f; }
    if (depth == 32 && packing == 0 && inIcon) mask[3] = 0xff000000;
    size_t at = head;
    if (packing == 3 || packing == 6) {
        for (int i = 0; i < 4; i++) mask[i] = i < 3 || packing == 6 || head >= 56 ? d.le32(40 + i * 4) : 0;
        if (head == 40) at += packing == 6 ? 16 : 12;
    }
    uint32_t colors[256];
    std::fill(colors, colors + 256, 0xff000000);
    int entry = old ? 3 : 4;
    if (depth <= 8) {
        uint32_t n = old ? 0 : d.le32(32), most = 1u << depth;
        if (!n || n > most) n = most;
        if (pixels > at && !old) n = std::min(n, (uint32_t)((pixels - at) / entry));
        for (uint32_t i = 0; i < n; i++) colors[i] = rgba(d.u8(at + i * entry + 2), d.u8(at + i * entry + 1), d.u8(at + i * entry));
        at += (size_t)n * entry;
    } else if (!old) at += (size_t)std::min(256u, d.le32(32)) * 4;
    if (!pixels) pixels = at;
    Bytes s = d.from(pixels);
    if (!s.n) return nullptr;
    auto rowOf = [&](int64_t y) { return im->row((int)(down ? y : h - 1 - y)); };

    if (packing == 1 || packing == 2) {
        if (depth != (packing == 1 ? 8 : 4)) return nullptr;
        std::fill(im->px.get(), im->px.get() + im->pixels(), inIcon ? 0 : colors[0]);
        int64_t x = 0, y = 0;
        auto put = [&](uint32_t v) { if (x < w && y < h) rowOf(y)[x] = colors[v]; x++; };
        for (size_t i = 0; i + 1 < s.n && y < h;) {
            int n = s.p[i], v = s.p[i + 1];
            i += 2;
            if (n) { for (int k = 0; k < n; k++) put(packing == 1 ? v : k & 1 ? v & 15 : v >> 4); continue; }
            if (v == 0) { x = 0; y++; }
            else if (v == 1) break;
            else if (v == 2) { x += s.u8(i); y += s.u8(i + 1); i += 2; }
            else {
                for (int k = 0; k < v; k++) { int b = s.u8(i + (packing == 1 ? k : k / 2)); put(packing == 1 ? b : k & 1 ? b & 15 : b >> 4); }
                size_t bytes = packing == 1 ? v : (v + 1) / 2;
                i += (bytes + 1) & ~(size_t)1;
            }
        }
        im->opaque = true;
        return im;
    }

    struct Channel { int shift = 0, bits = 0; uint32_t mask = 0; } ch[4];
    for (int i = 0; i < 4; i++) {
        ch[i].mask = mask[i];
        for (uint32_t m = mask[i]; m && !(m & 1); m >>= 1) ch[i].shift++;
        for (uint32_t m = mask[i] >> ch[i].shift; m & 1; m >>= 1) if (++ch[i].bits == 32) break;
    }
    auto pick = [](uint32_t v, const Channel& c) -> uint32_t {
        v = (v & c.mask) >> c.shift;
        if (c.bits == 8 || !c.bits) return v & 255;
        return c.bits > 8 ? v >> (c.bits - 8) & 255 : v * 255 / ((1u << c.bits) - 1);
    };
    size_t stride = (size_t)((w * depth + 31) / 32 * 4);
    for (int64_t y = 0; y < h; y++) {
        uint32_t* o = rowOf(y);
        Bytes r = s.part(stride * (size_t)y, stride);
        bool whole = r.n == stride;
        if (depth == 24 && whole) for (int64_t x = 0; x < w; x++) o[x] = rgba(r.p[x * 3 + 2], r.p[x * 3 + 1], r.p[x * 3]);
        else if (depth == 24) for (int64_t x = 0; x < w; x++) o[x] = rgba(r.u8(x * 3 + 2), r.u8(x * 3 + 1), r.u8(x * 3));
        else if (depth <= 8) for (int64_t x = 0; x < w; x++) o[x] = colors[r.u8((size_t)(x * depth >> 3)) >> (8 - depth - (x * depth & 7)) & ((1 << depth) - 1)];
        else for (int64_t x = 0; x < w; x++) {
            uint32_t v = depth == 16 ? r.le16(x * 2) : r.le32(x * 4);
            o[x] = rgba(pick(v, ch[0]), pick(v, ch[1]), pick(v, ch[2]), ch[3].mask ? pick(v, ch[3]) : 255);
        }
    }
    bool alpha = depth > 8 && ch[3].mask;
    if (inIcon) {
        bool real = false;
        if (alpha) for (int64_t i = 0; i < im->pixels() && !real; i++) real = im->px[i] >> 24;
        if (!real) {
            Bytes m = s.from(stride * (size_t)h);
            size_t ms = (size_t)((w + 31) / 32 * 4);
            for (int64_t y = 0; y < h; y++) for (int64_t x = 0; x < w; x++) {
                uint32_t& p = rowOf(y)[x];
                p = m.u8(ms * (size_t)y + (size_t)(x >> 3)) >> (7 - (x & 7)) & 1 ? 0 : p | 0xff000000;
            }
        }
        finishAlpha(*im);
    } else if (alpha) finishDoubtfulAlpha(*im);
    return im;
}
inline ImagePtr decodeBmp(Bytes f) {
    uint32_t at = f.le32(10);
    return decodeDib(f.from(14), at > 14 ? at - 14 : 0, false);
}

// The biggest picture of an icon, with the most colors
inline ImagePtr decodeIco(Bytes f) {
    int n = f.le16(4), best = -1, bestSize = 0;
    ImagePtr im;
    std::vector<bool> tried(n);
    for (int round = 0; round < n && round < 64 && !im; round++) {
        best = -1;
        bestSize = 0;
        for (int i = 0; i < n; i++) {
            if (tried[i]) continue;
            size_t e = 6 + (size_t)i * 16;
            Bytes d = f.part(f.le32(e + 12), f.le32(e + 8));
            if (!d.n) continue;
            bool png = d.is(1, "PNG");
            int w = png ? (int)std::min(4096u, d.be32(16)) : f.u8(e) ? (int)f.u8(e) : 256, depth = png ? 32 : (int)d.le16(14);
            int size = w * 64 + std::min(depth, 63);
            if (size > bestSize) { bestSize = size; best = i; }
        }
        if (best < 0) break;
        tried[best] = true;
        size_t e = 6 + (size_t)best * 16;
        Bytes d = f.part(f.le32(e + 12), f.le32(e + 8));
        im = d.is(1, "PNG") ? decodePng(d) : decodeDib(d, 0, true);
    }
    return im;
}

// ---------------------------------------------------------------- TGA

inline bool looksLikeTga(Bytes f) {
    int map = f.u8(1), kind = f.u8(2), depth = f.u8(16);
    bool kinds = kind == 1 || kind == 2 || kind == 3 || kind == 9 || kind == 10 || kind == 11;
    bool depths = depth == 8 || depth == 15 || depth == 16 || depth == 24 || depth == 32;
    return f.n > 18 && map < 2 && kinds && depths && f.le16(12) && f.le16(14) && ((kind & 7) != 1 || (map && depth == 8));
}
inline ImagePtr decodeTga(Bytes f) {
    if (!looksLikeTga(f)) return nullptr;
    int kind = f.u8(2) & 7, w = f.le16(12), h = f.le16(14), depth = f.u8(16), flags = f.u8(17);
    bool packed = f.u8(2) & 8;
    size_t at = 18 + f.u8(0);
    auto color = [](Bytes b, size_t i, int bits) -> uint32_t {
        if (bits == 8) return 0xff000000 | b.u8(i) * 0x10101u;
        if (bits <= 16) { uint32_t v = b.le16(i); return rgba((v >> 10 & 31) * 255 / 31, (v >> 5 & 31) * 255 / 31, (v & 31) * 255 / 31); }
        return rgba(b.u8(i + 2), b.u8(i + 1), b.u8(i), bits == 32 ? b.u8(i + 3) : 255);
    };
    std::vector<uint32_t> colors(256, 0xff000000);
    if (f.u8(1)) {
        int first = f.le16(3), n = f.le16(5), bits = f.u8(7), size = (bits + 7) / 8;
        if (size < 2 || size > 4) return nullptr;
        if (kind == 1) for (int i = 0; i < n && first + i < 256; i++) colors[first + i] = color(f, at + (size_t)i * size, bits);
        at += (size_t)n * size;
    }
    ImagePtr im = newImage(w, h);
    if (!im || at >= f.n) return nullptr;
    int size = (depth + 7) / 8;
    int64_t n = im->pixels(), i = 0;
    auto put = [&](uint32_t c) {
        int x = (int)(i % w), y = (int)(i / w);
        im->row(flags & 0x20 ? y : h - 1 - y)[flags & 0x10 ? w - 1 - x : x] = c;
        i++;
    };
    auto next = [&] { uint32_t c = kind == 1 ? colors[f.u8(at)] : color(f, at, depth); at += size; return c; };
    while (i < n && at < f.n) {
        if (!packed) { put(next()); continue; }
        int c = f.p[at++], run = (c & 127) + 1;
        if (c & 128) { uint32_t v = next(); while (run-- && i < n) put(v); }
        else while (run-- && i < n) put(next());
    }
    while (i < n) put(0xff000000);
    finishDoubtfulAlpha(*im);
    return im;
}

// ---------------------------------------------------------------- PBM, PGM, PPM, PAM

inline ImagePtr decodePnm(Bytes f) {
    int kind = f.u8(1) - '0';
    size_t at = 2;
    auto space = [](uint32_t c) { return c == ' ' || (c >= 9 && c <= 13); };
    auto skip = [&] {
        while (at < f.n && (space(f.p[at]) || f.p[at] == '#')) {
            if (f.p[at] == '#') while (at < f.n && f.p[at] != '\n') at++; else at++;
        }
    };
    auto number = [&]() -> int64_t {
        skip();
        if (at >= f.n || f.p[at] < '0' || f.p[at] > '9') return -1;
        int64_t v = 0;
        while (at < f.n && f.p[at] >= '0' && f.p[at] <= '9') v = std::min<int64_t>(v * 10 + f.p[at++] - '0', 1 << 30);
        return v;
    };
    int64_t w = 0, h = 0, most = 1;
    int samples = kind == 3 || kind == 6 ? 3 : 1;
    if (kind == 7) {
        for (;;) {
            skip();
            size_t s = at;
            while (at < f.n && !space(f.p[at])) at++;
            std::string word((const char*)f.p + s, at - s);
            if (word == "ENDHDR" || at >= f.n) break;
            if (word == "WIDTH") w = number();
            else if (word == "HEIGHT") h = number();
            else if (word == "DEPTH") samples = (int)number();
            else if (word == "MAXVAL") most = number();
            else while (at < f.n && f.p[at] != '\n') at++;
        }
    } else {
        w = number();
        h = number();
        if (kind != 1 && kind != 4) most = number();
    }
    if (most < 1 || most > 65535 || samples < 1 || samples > 4) return nullptr;
    ImagePtr im = newImage(w, h);
    if (!im) return nullptr;
    if (kind >= 4) at++;
    if (at >= f.n) return nullptr;
    bool text = kind < 4, two = most > 255;
    auto scale = [&](int64_t v) { return most == 255 ? (uint32_t)v : (uint32_t)(std::min(v, most) * 255 + most / 2) / (uint32_t)most; };
    for (int y = 0; y < h; y++) {
        uint32_t* d = im->row(y);
        for (int x = 0; x < w; x++) {
            uint32_t v[4] = {};
            if (kind == 1) { skip(); v[0] = f.u8(at++) == '1' ? 0 : 255; }
            else if (kind == 4) v[0] = f.u8(at + (x >> 3)) >> (7 - (x & 7)) & 1 ? 0 : 255;
            else for (int s = 0; s < samples; s++) {
                if (text) v[s] = scale(std::max<int64_t>(0, number()));
                else { v[s] = scale(two ? f.be16(at) : f.u8(at)); at += two ? 2 : 1; }
            }
            d[x] = samples < 3 ? (samples == 2 ? v[1] << 24 : 0xff000000) | v[0] * 0x10101u : rgba(v[0], v[1], v[2], samples == 4 ? v[3] : 255);
        }
        if (kind == 4) at += (size_t)(w + 7) / 8;
    }
    finishAlpha(*im);
    return im;
}

// ---------------------------------------------------------------- QOI

inline ImagePtr decodeQoi(Bytes f) {
    ImagePtr im = newImage(f.be32(4), f.be32(8));
    if (!im || f.n < 15) return nullptr;
    uint32_t seen[64] = {}, c = 0xff000000;
    size_t at = 14, n = (size_t)im->pixels();
    for (size_t i = 0; i < n;) {
        if (at >= f.n) { std::fill(im->px.get() + i, im->px.get() + n, 0); break; }
        int b = f.p[at++], run = 1;
        uint32_t r = c >> 16 & 255, g = c >> 8 & 255, l = c & 255, a = c >> 24;
        if (b == 0xfe || b == 0xff) { r = f.u8(at); g = f.u8(at + 1); l = f.u8(at + 2); if (b == 0xff) a = f.u8(at + 3); at += b == 0xff ? 4 : 3; }
        else if (b < 64) { c = seen[b]; r = c >> 16 & 255; g = c >> 8 & 255; l = c & 255; a = c >> 24; }
        else if (b < 128) { r += (b >> 4 & 3) - 2; g += (b >> 2 & 3) - 2; l += (b & 3) - 2; }
        else if (b < 192) { int e = f.u8(at++), dg = (b & 63) - 32; r += dg - 8 + (e >> 4); g += dg; l += dg - 8 + (e & 15); }
        else run = (b & 63) + 1;
        c = rgba(r & 255, g & 255, l & 255, a);
        seen[((r & 255) * 3 + (g & 255) * 5 + (l & 255) * 7 + a * 11) & 63] = c;
        while (run-- && i < n) im->px[i++] = c;
    }
    finishAlpha(*im);
    return im;
}

// ---------------------------------------------------------------- PSD: the flattened picture that Photoshop stores along

inline ImagePtr decodePsd(Bytes f) {
    int channels = f.be16(12), depth = f.be16(22), mode = f.be16(24);
    int64_t h = f.be32(14), w = f.be32(18);
    if (f.be16(4) != 1 || channels < 1 || channels > 56 || (depth != 8 && depth != 16 && depth != 1)) return nullptr;
    int colors = mode == 3 ? 3 : mode == 4 ? 4 : mode == 0 || mode == 1 || mode == 2 || mode == 8 ? 1 : 0;
    if (!colors || channels < colors || (depth == 1) != (mode == 0)) return nullptr;
    size_t map = 30, at = 26;
    at += 4 + (size_t)f.be32(at);                       // colors
    at += 4 + (size_t)f.be32(at);                       // resources
    // a negative number of layers says that the first extra channel is the transparency of the picture
    bool alpha = f.be32(at) >= 6 && f.be32(at + 4) >= 2 && (int16_t)f.be16(at + 8) < 0 && channels > colors;
    at += 4 + (size_t)f.be32(at);                       // layers
    int packing = f.be16(at);
    at += 2;
    ImagePtr im = newImage(w, h);
    if (!im || at >= f.n || packing > 1) return nullptr;
    int used = colors + alpha;
    size_t rowBytes = ((size_t)w * depth + 7) / 8;
    Buffer raw;
    if (rowBytes * (size_t)h > (size_t)MAX_PIXELS * 2 || !raw.make(rowBytes * (size_t)h * used)) return nullptr;
    memset(raw.p.get(), 0, raw.n);
    size_t lengths = at;
    if (packing) at += (size_t)channels * (size_t)h * 2;
    for (int c = 0; c < used; c++) for (int64_t y = 0; y < h; y++) {
        uint8_t* o = raw.p.get() + ((size_t)c * (size_t)h + (size_t)y) * rowBytes;
        if (packing) { size_t n = f.be16(lengths + ((size_t)c * (size_t)h + (size_t)y) * 2); unpackBits(f.part(at, n), o, rowBytes); at += n; }
        else { Bytes r = f.part(at, rowBytes); memcpy(o, r.p, r.n); at += rowBytes; }
    }
    for (int64_t y = 0; y < h; y++) {
        uint32_t* d = im->row((int)y);
        auto v = [&](int c, int64_t x) -> uint32_t {
            const uint8_t* r = raw.p.get() + ((size_t)c * (size_t)h + (size_t)y) * rowBytes;
            if (depth == 1) return r[x >> 3] >> (7 - (x & 7)) & 1 ? 0 : 255;
            return depth == 8 ? r[x] : ((r[x * 2] << 8 | r[x * 2 + 1]) * 255u + 32895) >> 16;
        };
        for (int64_t x = 0; x < w; x++) {
            uint32_t p;
            if (mode == 3) p = rgba(v(0, x), v(1, x), v(2, x));
            else if (mode == 4) { uint32_t k = v(3, x); p = rgba((v(0, x) * k + 127) / 255, (v(1, x) * k + 127) / 255, (v(2, x) * k + 127) / 255); }
            else if (mode == 2) { uint32_t i = v(0, x); p = rgba(f.u8(map + i), f.u8(map + 256 + i), f.u8(map + 512 + i)); }
            else p = 0xff000000 | v(0, x) * 0x10101u;
            if (alpha) {
                // it was drawn on white, which has to come out again
                uint32_t a = v(colors, x);
                if (mode == 3 && a && a < 255) {
                    auto un = [&](uint32_t s) { return (uint32_t)clamp255((int)((int)(s + a) - 255) * 255 / (int)a); };
                    p = rgba(un(p >> 16 & 255), un(p >> 8 & 255), un(p & 255));
                }
                p = (p & 0xffffff) | a << 24;
            }
            d[x] = p;
        }
    }
    if (alpha) finishAlpha(*im);
    return im;
}

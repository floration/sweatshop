// TIFF: strips and tiles, uncompressed, LZW, deflate, PackBits and JPEG; and GIF, which is packed with LZW too.
#pragma once
#include "jpeg.h"
#include "png.h"

// ---------------------------------------------------------------- LZW

// gif: codes start at the lowest bit and grow late. tiff: highest bit first, and grow one code early
inline size_t unpackLzw(Bytes in, uint8_t* out, size_t cap, int bits, bool gif) {
    struct Entry { uint16_t prefix; uint8_t last, first; uint16_t length; };
    std::unique_ptr<Entry[]> t(new Entry[4097]);
    const int clear = 1 << bits, stop = clear + 1;
    for (int i = 0; i < clear; i++) t[i] = {0, (uint8_t)i, (uint8_t)i, 1};
    int next = clear + 2, width = bits + 1, before = -1, have = 0;
    uint32_t acc = 0;
    size_t at = 0, o = 0;
    while (o < cap) {
        while (have < width) {
            if (at >= in.n) return o;
            if (gif) acc |= (uint32_t)in.p[at++] << have; else acc = acc << 8 | in.p[at++];
            have += 8;
        }
        int code;
        if (gif) { code = acc & ((1 << width) - 1); acc >>= width; }
        else code = acc >> (have - width) & ((1 << width) - 1);
        have -= width;
        if (code == clear) { next = clear + 2; width = bits + 1; before = -1; continue; }
        if (code == stop) break;
        if (before < 0 ? code >= clear : code > next) break;
        int from = code;
        size_t len;
        if (before >= 0) {
            if (next < 4096) t[next] = {(uint16_t)before, 0, t[before].first, (uint16_t)(t[before].length + 1)};
            else if (code == next) break;
        }
        len = t[code].length;
        // written from its end to its start
        size_t e = o + len;
        if (before >= 0 && code == next) { if (e <= cap) out[e - 1] = t[before].first; from = before; len--; }
        for (size_t i = o + len; i-- > o;) { if (i < cap) out[i] = t[from].last; from = t[from].prefix; }
        if (before >= 0 && next < 4096) {
            t[next].last = t[code == next ? before : code].first;
            next++;
            if (next + (gif ? 0 : 1) >= 1 << width && width < 12) width++;
        }
        before = code;
        o = std::min(cap, e);
    }
    return o;
}

inline size_t unpackBits(Bytes in, uint8_t* out, size_t cap) {
    size_t o = 0;
    for (size_t at = 0; at < in.n && o < cap;) {
        int c = (int8_t)in.p[at++];
        if (c >= 0) {
            size_t n = std::min({(size_t)c + 1, in.n - at, cap - o});
            memcpy(out + o, in.p + at, n);
            at += (size_t)c + 1;
            o += n;
        } else if (c != -128) {
            size_t n = std::min((size_t)(1 - c), cap - o);
            memset(out + o, (int)in.u8(at++), n);
            o += n;
        }
    }
    return o;
}

// ---------------------------------------------------------------- GIF

inline ImagePtr decodeGif(Bytes f) {
    int w = f.le16(6), h = f.le16(8), flags = f.u8(10);
    size_t at = 13;
    uint32_t global[256] = {};
    auto readColors = [&](uint32_t* c, int n) { for (int i = 0; i < n; i++, at += 3) c[i] = rgba(f.u8(at), f.u8(at + 1), f.u8(at + 2)); };
    if (flags & 0x80) readColors(global, 2 << (flags & 7));
    int clear = -1;
    while (at < f.n) {
        int kind = f.u8(at++);
        if (kind == 0x21) {
            if (f.u8(at) == 0xf9 && f.u8(at + 1) >= 4) clear = f.u8(at + 2) & 1 ? (int)f.u8(at + 5) : -1;
            at++;
            while (at < f.n && f.p[at]) at += f.p[at] + 1;
            at++;
        } else if (kind == 0x2c) {
            int x0 = f.le16(at), y0 = f.le16(at + 2), fw = f.le16(at + 4), fh = f.le16(at + 6), local = f.u8(at + 8);
            at += 9;
            uint32_t colors[256] = {};
            if (local & 0x80) readColors(colors, 2 << (local & 7)); else memcpy(colors, global, sizeof colors);
            if (clear >= 0) colors[clear] = 0;
            if (!w || !h) { w = x0 + fw; h = y0 + fh; }
            // browsers enlarge a canvas that is too small for its first picture
            w = std::max(w, x0 + fw);
            h = std::max(h, y0 + fh);
            int bits = f.u8(at++);
            if (bits < 1 || bits > 11 || !fw || !fh) return nullptr;
            std::vector<uint8_t> packed;
            while (at < f.n && f.p[at]) {
                Bytes b = f.part(at + 1, f.p[at]);
                packed.insert(packed.end(), b.p, b.p + b.n);
                at += f.p[at] + 1;
            }
            ImagePtr im = newImage(w, h);
            Buffer raw;
            if (!im || !raw.make((size_t)fw * fh)) return nullptr;
            size_t got = unpackLzw({packed.data(), packed.size()}, raw.p.get(), raw.n, bits, true);
            if (!got) return nullptr;
            std::fill(im->px.get(), im->px.get() + im->pixels(), 0);
            static const int start[4] = {0, 4, 2, 1}, step[4] = {8, 8, 4, 2};
            size_t in = 0;
            for (int pass = 0; pass < (local & 0x40 ? 4 : 1); pass++)
                for (int y = local & 0x40 ? start[pass] : 0; y < fh; y += local & 0x40 ? step[pass] : 1) {
                    uint32_t* d = im->row(y0 + y) + x0;
                    for (int x = 0; x < fw && in < got; x++) d[x] = colors[raw.p[in++]];
                }
            finishAlpha(*im);
            return im;
        } else if (kind == 0x3b) break;
    }
    return nullptr;
}

// ---------------------------------------------------------------- TIFF

struct Tiff {
    Bytes f;
    bool le = true;
    size_t entries = 0;
    int count = 0;
    uint32_t u16(size_t i) const { return le ? f.le16(i) : f.be16(i); }
    uint32_t u32(size_t i) const { return le ? f.le32(i) : f.be32(i); }

    std::vector<uint32_t> list(int tag) const {
        std::vector<uint32_t> r;
        for (int i = 0; i < count; i++) {
            size_t e = entries + (size_t)i * 12;
            if ((int)u16(e) != tag) continue;
            int type = u16(e + 2), size = type == 3 ? 2 : type == 4 ? 4 : type == 1 || type == 7 ? 1 : 0;
            uint64_t n = u32(e + 4);
            if (!size || n > f.n) return r;
            size_t at = n * size <= 4 ? e + 8 : u32(e + 8);
            for (uint64_t k = 0; k < n; k++, at += size) r.push_back(size == 2 ? u16(at) : size == 4 ? u32(at) : f.u8(at));
            return r;
        }
        return r;
    }
    uint32_t one(int tag, uint32_t otherwise) const { auto v = list(tag); return v.empty() ? otherwise : v[0]; }
    Bytes data(int tag) const {
        for (int i = 0; i < count; i++) { size_t e = entries + (size_t)i * 12; if ((int)u16(e) == tag) return f.part(u32(e + 8), u32(e + 4)); }
        return {};
    }

    ImagePtr decode(Bytes file) {
        f = file;
        le = f.is(0, "II");
        size_t at = u32(4);
        count = u16(at);
        entries = at + 2;
        if (!count || at >= f.n) return nullptr;
        int64_t w = one(256, 0), h = one(257, 0);
        int depth = one(258, 1), packing = one(259, 1), kind = one(262, 1), samples = one(277, 1), predictor = one(317, 1);
        bool planar = one(284, 1) == 2, lowFirst = one(266, 1) == 2, floats = one(339, 1) == 3;
        for (uint32_t d : list(258)) if ((int)d != depth) return nullptr;
        if (samples < 1 || samples > 8 || floats || (depth != 8 && depth != 16 && !(samples == 1 && (depth == 1 || depth == 2 || depth == 4)))) return nullptr;
        if (kind > 6 || kind == 4 || (kind == 6 && packing != 7) || predictor > 2) return nullptr;
        int colors = kind == 5 ? 4 : kind == 2 || kind == 6 ? 3 : 1;
        if (samples < colors) return nullptr;
        ImagePtr im = newImage(w, h);
        if (!im) return nullptr;

        bool tiled = !list(324).empty();
        std::vector<uint32_t> where = list(tiled ? 324 : 273), sizes = list(tiled ? 325 : 279);
        int64_t tw = tiled ? one(322, 0) : w, th = tiled ? one(323, 0) : std::min<int64_t>(h, one(278, (uint32_t)h));
        if (tw < 1 || th < 1 || tw > w + 65536 || th > h + 65536 || where.empty()) return nullptr;
        int64_t across = (w + tw - 1) / tw, down = (h + th - 1) / th, perPlane = across * down;
        int planes = planar ? samples : 1, inside = planar ? 1 : samples;
        size_t rowBytes = ((size_t)tw * inside * depth + 7) / 8, pieceBytes = rowBytes * th;
        if ((int64_t)pieceBytes > MAX_PIXELS * 8) return nullptr;

        std::vector<uint32_t> map = list(320);
        size_t mapN = map.size() / 3;
        bool map16 = false;
        for (uint32_t c : map) map16 |= c > 255;
        std::vector<uint32_t> extra = list(338);
        int alphaAt = samples > colors ? colors : -1;
        bool multiplied = !extra.empty() && extra[0] == 1;
        if (!extra.empty() && extra[0] == 0) alphaAt = -1;
        std::fill(im->px.get(), im->px.get() + im->pixels(), 0xff000000);
        std::atomic<bool> any{false};
        Bytes jpegTables = data(347);

        parallelRows(0, (int)down, 1, [&](int a, int b) {
            Buffer raw;
            if (!raw.make(pieceBytes * planes)) return;
            for (int64_t ty = a; ty < b; ty++) for (int64_t tx = 0; tx < across; tx++) {
                int64_t x0 = tx * tw, y0 = ty * th;
                int rows = (int)std::min(th, h - y0), cols = (int)std::min(tw, w - x0);
                memset(raw.p.get(), kind == 0 ? 255 : 0, raw.n);
                bool drawn = false;
                for (int p = 0; p < planes; p++) {
                    size_t i = (size_t)(p * perPlane + ty * across + tx);
                    if (i >= where.size()) continue;
                    Bytes in = f.part(where[i], i < sizes.size() ? sizes[i] : f.n);
                    uint8_t* out = raw.p.get() + pieceBytes * p;
                    size_t want = tiled ? pieceBytes : rowBytes * rows, got = 0;
                    std::vector<uint8_t> turned;
                    if (lowFirst && packing != 7) {
                        turned.assign(in.p, in.p + in.n);
                        for (uint8_t& v : turned) v = (uint8_t)((v * 0x0202020202ull & 0x010884422010ull) % 1023);
                        in = {turned.data(), turned.size()};
                    }
                    if (packing == 1) { got = std::min(want, in.n); memcpy(out, in.p, got); }
                    else if (packing == 5) got = unpackLzw(in, out, want, 8, false);
                    else if (packing == 8 || packing == 32946) got = Inflate::run(in, out, want, true);
                    else if (packing == 32773) got = unpackBits(in, out, want);
                    else if (packing == 7) { drawn |= drawJpeg(in, jpegTables, kind, *im, x0, y0); break; }
                    if (!got) continue;
                    any = true;
                    if (predictor == 2) for (int y = 0; y < rows; y++) undoPredictor(out + rowBytes * y, rowBytes, inside, depth);
                }
                if (packing == 7) { if (drawn) any = true; continue; }
                for (int y = 0; y < rows; y++) {
                    const uint8_t* r = raw.p.get() + rowBytes * y;
                    uint32_t* d = im->row((int)(y0 + y)) + x0;
                    auto sample = [&](int x, int s) -> uint32_t {
                        const uint8_t* q = planar ? r + pieceBytes * s : r;
                        size_t k = planar ? (size_t)x : (size_t)x * samples + s;
                        if (depth == 8) return q[k];
                        if (depth == 16) return le ? q[k * 2] | q[k * 2 + 1] << 8 : q[k * 2] << 8 | q[k * 2 + 1];
                        return q[k * depth >> 3] >> (8 - depth - (k * depth & 7)) & ((1 << depth) - 1);
                    };
                    uint32_t most = (1u << depth) - 1;
                    auto to8 = [&](uint32_t v) { return depth == 8 ? v : depth == 16 ? (v * 255 + 32895) >> 16 : v * 255 / most; };
                    for (int x = 0; x < cols; x++) {
                        uint32_t c;
                        if (kind == 3) {
                            uint32_t v = sample(x, 0);
                            c = v < mapN ? (map16 ? rgba(map[v] >> 8, map[v + mapN] >> 8, map[v + mapN * 2] >> 8) : rgba(map[v], map[v + mapN], map[v + mapN * 2])) : 0xff000000;
                        } else if (kind == 5) {
                            uint32_t k = 255 - to8(sample(x, 3));
                            auto ink = [&](int s) { return ((255 - to8(sample(x, s))) * k + 127) / 255; };
                            c = rgba(ink(0), ink(1), ink(2));
                        } else if (kind == 2) c = rgba(to8(sample(x, 0)), to8(sample(x, 1)), to8(sample(x, 2)));
                        else { uint32_t v = to8(sample(x, 0)); if (kind == 0) v = 255 - v; c = 0xff000000 | v * 0x10101; }
                        if (alphaAt >= 0) c = (c & 0xffffff) | to8(sample(x, alphaAt)) << 24;
                        d[x] = c;
                    }
                }
            }
        });
        if (!any) return nullptr;
        if (alphaAt >= 0 && packing != 7) {
            if (!multiplied) finishAlpha(*im);
            else {
                uint32_t all = 0xff000000;
                for (int64_t i = 0; i < im->pixels(); i++) all &= im->px[i];
                im->opaque = all == 0xff000000;
            }
        }
        orient(*im, (int)one(274, 1));
        return im;
    }

    void undoPredictor(uint8_t* p, size_t n, int step, int depth) const {
        if (depth == 8) { for (size_t i = step; i < n; i++) p[i] = (uint8_t)(p[i] + p[i - step]); return; }
        if (depth != 16) return;
        for (size_t i = step; i < n / 2; i++) {
            uint8_t* a = p + i * 2, * b = a - step * 2;
            int v = le ? (a[0] | a[1] << 8) + (b[0] | b[1] << 8) : (a[0] << 8 | a[1]) + (b[0] << 8 | b[1]);
            a[le ? 0 : 1] = (uint8_t)v;
            a[le ? 1 : 0] = (uint8_t)(v >> 8);
        }
    }

    // every strip or tile is a JPEG file, usually without the tables they share
    bool drawJpeg(Bytes in, Bytes tables, int kind, Image& to, int64_t x0, int64_t y0) const {
        std::vector<uint8_t> whole;
        if (tables.n > 4 && in.n > 2) {
            whole.assign(tables.p, tables.p + tables.n - 2);
            whole.insert(whole.end(), in.p + 2, in.p + in.n);
            in = {whole.data(), whole.size()};
        }
        std::unique_ptr<Jpeg> j(new Jpeg);
        if (kind == 2) j->adobe = 0;
        if (kind == 6) j->adobe = 1;
        ImagePtr im = j->decode(in);
        if (!im) return false;
        for (int y = 0; y < im->h && y0 + y < to.h; y++) memcpy(to.row((int)(y0 + y)) + x0, im->row(y), (size_t)std::min<int64_t>(im->w, to.w - x0) * 4);
        return true;
    }
};
inline ImagePtr decodeTiff(Bytes f) { Tiff t; return t.decode(f); }

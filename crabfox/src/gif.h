#pragma once
// goochie: a tiny animated GIF writer for test videos. Frames come in as 15-bit colour (5-5-5); one palette for the whole
// clip by median cut over every frame's colours; each frame stores only the pixels that changed (the rest transparent,
// cropped to the changed box), then LZW. No dithering, so flat UI and pixel art stay crisp and it compresses well.
#include <vector>
#include <algorithm>
#include <cstdio>

struct GifClip {
    int w = 0, h = 0; std::vector<std::vector<unsigned short>> frames; std::vector<int> delays;   // delay in 1/100 s
    void add(const std::vector<unsigned short>& f, int delayCs) { frames.push_back(f); delays.push_back(delayCs); }

    static void lzw(const unsigned char* d, size_t n, std::vector<unsigned char>& out) {
        const int CLR = 256, EOI = 257; int size = 9, next = 258; static std::vector<short> dict; dict.assign(4096 * 256, -1);
        unsigned int acc = 0; int nb = 0;
        auto emit = [&](int code) { acc |= (unsigned)code << nb; nb += size; while (nb >= 8) { out.push_back((unsigned char)acc); acc >>= 8; nb -= 8; } };
        emit(CLR); if (!n) { emit(EOI); if (nb) out.push_back((unsigned char)acc); return; }
        int pre = d[0];
        for (size_t i = 1; i < n; i++) { int c = d[i]; int key = pre * 256 + c; short got = dict[key];
            if (got >= 0) { pre = got; continue; }
            emit(pre);
            if (next < 4096) { dict[key] = (short)next++; if (next - 1 == (1 << size) && size < 12) size++; }
            else { emit(CLR); std::fill(dict.begin(), dict.end(), (short)-1); size = 9; next = 258; }
            pre = c; }
        emit(pre); emit(EOI); if (nb) out.push_back((unsigned char)acc);
    }

    // returns the file size in bytes (0 on failure)
    long write(const char* path) {
        if (frames.empty()) return 0;
        // the palette: median cut over the 15-bit colours of every frame, 255 boxes (index 255 is transparent)
        static unsigned int hist[32768]; std::fill(hist, hist + 32768, 0u);
        for (auto& f : frames) for (unsigned short p : f) hist[p & 32767]++;
        std::vector<int> ent; for (int k = 0; k < 32768; k++) if (hist[k]) ent.push_back(k);
        auto ch = [](int k, int a) { return (k >> (a * 5)) & 31; };
        struct Box { int lo, hi; }; std::vector<Box> boxes = { { 0, (int)ent.size() } };
        auto spread = [&](const Box& b, int& axis) { int best = -1; axis = 0; for (int a = 0; a < 3; a++) { int mn = 31, mx = 0; for (int i = b.lo; i < b.hi; i++) { int v = ch(ent[i], a); mn = std::min(mn, v); mx = std::max(mx, v); } if (mx - mn > best) { best = mx - mn; axis = a; } } return best; };
        while (boxes.size() < 255) {
            int bi = -1; double bs = 0; int ax = 0;
            for (int i = 0; i < (int)boxes.size(); i++) { if (boxes[i].hi - boxes[i].lo < 2) continue; int a; int sp = spread(boxes[i], a); double cnt = 0; for (int j = boxes[i].lo; j < boxes[i].hi; j++) cnt += hist[ent[j]];
                double sc = sp * sqrt(cnt); if (sp > 0 && sc > bs) { bs = sc; bi = i; ax = a; } }
            if (bi < 0) break;
            Box b = boxes[bi]; std::sort(ent.begin() + b.lo, ent.begin() + b.hi, [&](int x, int y) { return ch(x, ax) < ch(y, ax); });
            double tot = 0; for (int j = b.lo; j < b.hi; j++) tot += hist[ent[j]];
            double run = 0; int cut = b.lo + 1; for (int j = b.lo; j < b.hi - 1; j++) { run += hist[ent[j]]; if (run >= tot * .5) { cut = j + 1; break; } cut = j + 1; }
            boxes[bi] = { b.lo, cut }; boxes.push_back({ cut, b.hi });
        }
        static unsigned char lut[32768]; unsigned char pal[768] = {};
        for (int i = 0; i < (int)boxes.size(); i++) { double r = 0, g = 0, bb = 0, c = 0;
            for (int j = boxes[i].lo; j < boxes[i].hi; j++) { int k = ent[j]; double wgt = hist[k]; r += ch(k, 0) * wgt; g += ch(k, 1) * wgt; bb += ch(k, 2) * wgt; c += wgt; lut[k] = (unsigned char)i; }
            if (c > 0) { pal[i * 3] = (unsigned char)(r / c * 255 / 31 + .5); pal[i * 3 + 1] = (unsigned char)(g / c * 255 / 31 + .5); pal[i * 3 + 2] = (unsigned char)(bb / c * 255 / 31 + .5); } }
        FILE* f = fopen(path, "wb"); if (!f) return 0;
        auto u16 = [&](int v) { fputc(v & 255, f); fputc((v >> 8) & 255, f); };
        fwrite("GIF89a", 1, 6, f); u16(w); u16(h); fputc(0xF7, f); fputc(0, f); fputc(0, f); fwrite(pal, 1, 768, f);
        { const unsigned char ne[] = { 0x21, 0xFF, 0x0B, 'N', 'E', 'T', 'S', 'C', 'A', 'P', 'E', '2', '.', '0', 3, 1, 0, 0, 0 }; fwrite(ne, 1, sizeof ne, f); }
        std::vector<unsigned char> prev, cur((size_t)w * h), sub, z;
        for (size_t fi = 0; fi < frames.size(); fi++) {
            const auto& fr = frames[fi]; for (size_t i = 0; i < cur.size(); i++) cur[i] = lut[fr[i] & 32767];
            int x0 = 0, y0 = 0, x1 = w - 1, y1 = h - 1; bool tr = !prev.empty();
            if (tr) { x0 = w; y0 = h; x1 = -1; y1 = -1;
                for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (cur[(size_t)y * w + x] != prev[(size_t)y * w + x]) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
                if (x1 < 0) { x0 = y0 = x1 = y1 = 0; } }
            int sw = x1 - x0 + 1, sh = y1 - y0 + 1; sub.resize((size_t)sw * sh);
            for (int y = 0; y < sh; y++) for (int x = 0; x < sw; x++) { size_t i = (size_t)(y + y0) * w + x + x0; sub[(size_t)y * sw + x] = tr && cur[i] == prev[i] ? 255 : cur[i]; }
            const unsigned char gce[] = { 0x21, 0xF9, 4, (unsigned char)(tr ? 0x05 : 0x04), (unsigned char)(delays[fi] & 255), (unsigned char)(delays[fi] >> 8), 255, 0 }; fwrite(gce, 1, sizeof gce, f);
            fputc(0x2C, f); u16(x0); u16(y0); u16(sw); u16(sh); fputc(0, f); fputc(8, f);
            z.clear(); lzw(sub.data(), sub.size(), z);
            for (size_t at = 0; at < z.size(); at += 255) { size_t n = std::min((size_t)255, z.size() - at); fputc((int)n, f); fwrite(z.data() + at, 1, n, f); }
            fputc(0, f); prev = cur;
        }
        fputc(0x3B, f); long sz = ftell(f); fclose(f); return sz;
    }
};

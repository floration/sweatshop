// What every other file uses: images in memory, reading numbers out of files, work on several threads.
#pragma once
#include <algorithm>
#include <atomic>
#include <climits>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <emmintrin.h>
#include <functional>
#include <memory>
#include <mutex>
#include <new>
#include <string>
#include <thread>
#include <vector>

// ---------------------------------------------------------------- images

struct Image {
    int w = 0, h = 0;
    bool opaque = true;
    std::unique_ptr<uint32_t[]> px;  // 0xAARRGGBB, colors already multiplied by alpha
    uint32_t* row(int y) { return px.get() + (size_t)y * w; }
    const uint32_t* row(int y) const { return px.get() + (size_t)y * w; }
    int64_t pixels() const { return (int64_t)w * h; }
};
typedef std::shared_ptr<Image> ImagePtr;

// A damaged file can claim any size, this is where that ends (2 GB in memory)
const int64_t MAX_PIXELS = 1ll << 29;
const int MAX_SIDE = 1000000;

// The pixels are not cleared. Null when the size makes no sense or there is no memory
inline ImagePtr newImage(int64_t w, int64_t h) {
    if (w < 1 || h < 1 || w > MAX_SIDE || h > MAX_SIDE || w * h > MAX_PIXELS) return nullptr;
    ImagePtr im = std::make_shared<Image>();
    im->px.reset(new (std::nothrow) uint32_t[(size_t)(w * h)]);
    if (!im->px) return nullptr;
    im->w = (int)w;
    im->h = (int)h;
    return im;
}

inline uint32_t rgba(uint32_t r, uint32_t g, uint32_t b, uint32_t a = 255) { return a << 24 | r << 16 | g << 8 | b; }
inline uint8_t clamp255(int v) { return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); }

inline uint32_t premultiplied(uint32_t p) {
    uint32_t a = p >> 24;
    if (a == 255) return p;
    if (a == 0) return 0;
    uint32_t rb = (p & 0xff00ff) * a + 0x800080, g = (p >> 8 & 0xff) * a + 0x80;
    rb = (rb + (rb >> 8 & 0xff00ff)) >> 8 & 0xff00ff;
    g = (g + (g >> 8)) >> 8;
    return a << 24 | rb | g << 8;
}

// ---------------------------------------------------------------- numbers in files

// A piece of a file. Reading behind its end gives zeros, so damaged files can't do harm
struct Bytes {
    const uint8_t* p = nullptr;
    size_t n = 0;

    uint32_t u8(size_t i) const { return i < n ? p[i] : 0; }
    uint32_t le16(size_t i) const { return u8(i) | u8(i + 1) << 8; }
    uint32_t le32(size_t i) const { return le16(i) | le16(i + 2) << 16; }
    uint32_t be16(size_t i) const { return u8(i) << 8 | u8(i + 1); }
    uint32_t be32(size_t i) const { return be16(i) << 16 | be16(i + 2); }
    bool is(size_t i, const char* s) const { size_t k = strlen(s); return i <= n && k <= n - i && !memcmp(p + i, s, k); }
    Bytes from(size_t i) const { return i < n ? Bytes{p + i, n - i} : Bytes{p + n, 0}; }
    Bytes part(size_t i, size_t len) const { Bytes b = from(i); b.n = std::min(b.n, len); return b; }
};

struct Buffer {
    std::unique_ptr<uint8_t[]> p;
    size_t n = 0;
    bool make(size_t size) { p.reset(new (std::nothrow) uint8_t[size ? size : 1]); n = p ? size : 0; return p != nullptr; }
    Bytes bytes() const { return {p.get(), n}; }
};

// The Exif tag that says how a camera was held, 1..8. t: a little TIFF file, that is what Exif is made of
inline int exifOrientation(Bytes t) {
    bool le = t.is(0, "II");
    if (!le && !t.is(0, "MM")) return 1;
    auto u16 = [&](size_t i) { return le ? t.le16(i) : t.be16(i); };
    size_t at = le ? t.le32(4) : t.be32(4);
    for (uint32_t i = 0, n = u16(at); i < n && i < 1000; i++) {
        size_t e = at + 2 + i * 12;
        if (u16(e) == 0x112) { int o = (int)u16(e + 8); return o >= 1 && o <= 8 ? o : 1; }
    }
    return 1;
}

// ---------------------------------------------------------------- threads

// Threads that wait for work. Half of the processor at most, the PC should stay usable
class Pool {
    std::mutex m, busy;
    std::condition_variable start, done;
    const std::function<void()>* job = nullptr;
    int round = 0, running = 0, workers = 0;

public:
    int size() const { return workers + 1; }
    Pool() {
        workers = std::max(0, std::min(9, (int)std::thread::hardware_concurrency() / 2 - 1));
        for (int i = 0; i < workers; i++) std::thread([this] {
            for (int seen = 0;;) {
                const std::function<void()>* f;
                {
                    std::unique_lock<std::mutex> l(m);
                    start.wait(l, [&] { return round != seen; });
                    seen = round;
                    f = job;
                }
                (*f)();
                std::lock_guard<std::mutex> l(m);
                if (--running == 0) done.notify_one();
            }
        }).detach();
    }
    // Runs f on every thread at once. When the others are taken already, only on this one
    void run(const std::function<void()>& work) {
        static thread_local bool inside = false;    // work that starts more work
        if (inside || !workers) { work(); return; }
        std::unique_lock<std::mutex> mine(busy, std::try_to_lock);
        if (!mine.owns_lock()) { work(); return; }
        std::atomic<bool> noMemory{false};
        std::function<void()> f = [&] {
            inside = true;
            try { work(); } catch (const std::bad_alloc&) { noMemory = true; }
            inside = false;
        };
        {
            std::lock_guard<std::mutex> l(m);
            job = &f;
            running = workers;
            round++;
        }
        start.notify_all();
        f();
        std::unique_lock<std::mutex> l(m);
        done.wait(l, [&] { return running == 0; });
        if (noMemory) throw std::bad_alloc();
    }
};
inline Pool& pool() { static Pool& p = *new Pool; return p; }

// fn(from, to) for all rows, in pieces of `step` that are handed out from the top down
inline void parallelRows(int y0, int y1, int step, const std::function<void(int, int)>& fn) {
    if (y1 - y0 <= step) { if (y1 > y0) fn(y0, y1); return; }
    std::atomic<int> next{y0};
    pool().run([&] {
        for (;;) {
            int a = next.fetch_add(step);
            if (a >= y1) return;
            fn(a, std::min(y1, a + step));
        }
    });
}

// ---------------------------------------------------------------- finishing touches

// Decoders write plain alpha. This multiplies it in and finds out whether there is any
inline void finishAlpha(Image& im) {
    std::atomic<bool> any{false};
    parallelRows(0, im.h, std::max(1, 200000 / im.w), [&](int a, int b) {
        uint32_t* p = im.row(a), * e = p + (size_t)(b - a) * im.w;
        uint32_t all = 0xff000000;
        for (uint32_t* q = p; q < e; q++) all &= *q;
        if (all == 0xff000000) return;
        any = true;
        for (; p < e; p++) *p = premultiplied(*p);
    });
    im.opaque = !any;
}

inline void orient(Image& im, int o) {
    if (o <= 1 || o > 8) return;
    bool swap = o >= 5;
    int w = im.w, h = im.h, W = swap ? h : w, H = swap ? w : h;
    std::unique_ptr<uint32_t[]> out(new (std::nothrow) uint32_t[(size_t)W * H]);
    if (!out) return;
    const uint32_t* in = im.px.get();
    // blocks of rows, and of columns when it turns: walking down a big image is slow
    parallelRows(0, H, 64, [&](int y0, int y1) {
        for (int x0 = 0; x0 < W; x0 += 64) {
            int x1 = std::min(W, x0 + 64);
            for (int y = y0; y < y1; y++) {
                uint32_t* d = out.get() + (size_t)y * W;
                for (int x = x0; x < x1; x++) {
                    int sx = swap ? y : x, sy = swap ? x : y;
                    if (o == 2 || o == 3 || o == 7 || o == 8) sx = w - 1 - sx;
                    if (o == 3 || o == 4 || o == 6 || o == 7) sy = h - 1 - sy;
                    d[x] = in[(size_t)sy * w + sx];
                }
            }
        }
    });
    im.px = std::move(out);
    im.w = W;
    im.h = H;
}

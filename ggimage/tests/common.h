// What all parts of the self test use.
#pragma once
#include "../src/app.h"
#include <chrono>
#include <filesystem>
namespace fs = std::filesystem;

static FILE* logFile;
static int failures;
#define SAY(...) do { fprintf(logFile, __VA_ARGS__); fputc('\n', logFile); fflush(logFile); } while (0)
#define CHECK(c, ...) do { bool ok_ = (c); if (!ok_) failures++; fputs(ok_ ? "ok    " : "WRONG ", logFile); SAY(__VA_ARGS__); } while (0)

static double ms() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

static bool writeFile(const fs::path& p, const void* d, size_t n) {
#ifdef _WIN32
    FILE* f = _wfopen(p.c_str(), L"wb");
#else
    FILE* f = fopen(p.c_str(), "wb");
#endif
    if (!f) return false;
    bool ok = fwrite(d, 1, n, f) == n;
    return fclose(f) == 0 && ok;
}

typedef std::vector<uint8_t> Out;
static void put(Out& o, const char* s) { o.insert(o.end(), s, s + strlen(s)); }
static void be(Out& o, uint32_t v, int n) { while (n--) o.push_back((uint8_t)(v >> n * 8)); }
static void le(Out& o, uint32_t v, int n) { for (int i = 0; i < n; i++) o.push_back((uint8_t)(v >> i * 8)); }

static uint32_t crc32(const uint8_t* p, size_t n) {
    static uint32_t t[256];
    if (!t[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ c >> 1 : c >> 1; t[i] = c; }
    uint32_t c = ~0u;
    while (n--) c = t[(c ^ *p++) & 255] ^ c >> 8;
    return ~c;
}
static void chunk(Out& o, const char* kind, const Out& d) {
    be(o, (uint32_t)d.size(), 4);
    size_t at = o.size();
    put(o, kind);
    o.insert(o.end(), d.begin(), d.end());
    be(o, crc32(&o[at], o.size() - at), 4);
}
// deflate without packing anything
static Out stored(const Out& d) {
    Out o = {0x78, 1};
    uint32_t a = 1, b = 0;
    for (uint8_t v : d) { a = (a + v) % 65521; b = (b + a) % 65521; }
    size_t at = 0;
    do {
        size_t n = std::min<size_t>(65535, d.size() - at);
        o.push_back(at + n == d.size());
        le(o, (uint32_t)n, 2);
        le(o, ~(uint32_t)n, 2);
        o.insert(o.end(), d.begin() + at, d.begin() + at + n);
        at += n;
    } while (at < d.size());
    be(o, b << 16 | a, 4);
    return o;
}
static Out pngFile(int w, int h, int depth, int color, bool interlaced, const Out& raw, const Out& palette = {}, const Out& trns = {}) {
    Out o = {0x89, 'P', 'N', 'G', 13, 10, 26, 10}, head;
    be(head, w, 4); be(head, h, 4);
    head.push_back((uint8_t)depth); head.push_back((uint8_t)color); head.push_back(0); head.push_back(0); head.push_back(interlaced);
    chunk(o, "IHDR", head);
    if (!palette.empty()) chunk(o, "PLTE", palette);
    if (!trns.empty()) chunk(o, "tRNS", trns);
    chunk(o, "IDAT", stored(raw));
    chunk(o, "IEND", {});
    return o;
}
// px: 0xAARRGGBB, plain alpha
static bool savePng(const fs::path& path, const uint32_t* px, int w, int h) {
    Out raw;
    raw.reserve((size_t)(w * 4 + 1) * h);
    for (int y = 0; y < h; y++) {
        raw.push_back(0);
        for (int x = 0; x < w; x++, px++) { raw.push_back((uint8_t)(*px >> 16)); raw.push_back((uint8_t)(*px >> 8)); raw.push_back((uint8_t)*px); raw.push_back((uint8_t)(*px >> 24)); }
    }
    Out o = pngFile(w, h, 8, 6, false, raw);
    return writeFile(path, o.data(), o.size());
}

template <class F> static std::vector<uint32_t> paint(int w, int h, F f) {
    std::vector<uint32_t> p((size_t)w * h);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) p[(size_t)y * w + x] = f(x, y);
    return p;
}
static uint32_t gray(double v) {
    uint32_t g = (uint32_t)std::max(0.0, std::min(255.0, v + 0.5));
    return 0xff000000 | g << 16 | g << 8 | g;
}

// The folder both window tests look at: 1 pixel art, 2 photo-like, 3 broken, 10 huge, 11 transparent, 12 sideways photo
struct Pictures {
    std::vector<uint32_t> art = paint(48, 32, [](int x, int y) {
        int dx = x - 24, dy = y - 16, r = dx * dx + dy * dy;
        if (r < 150) return (abs(dx) == 4 && dy > -6 && dy < 0) || (dy == 5 && abs(dx) < 6) ? 0xff201018u : 0xffffc030u;
        return (x ^ y) & 4 ? 0xff3050a0u : 0xff284080u;
    });
    std::vector<uint32_t> photo = paint(700, 400, [](int x, int y) {
        double d = std::hypot(x - 350.0, y - 200.0);
        uint32_t v = (uint32_t)(127 + 120 * std::sin(d * d / 400));
        return 0xff000000 | v << 16 | (uint32_t)(x * 255 / 700) << 8 | (uint32_t)(y * 255 / 400);
    });
    bool write() const {
        fs::create_directories("obj/images");
        auto huge = paint(7000, 5000, [](int x, int y) {
            double dx = x - 3500.0, dy = y - 2500.0;
            return gray(127.5 + 127 * std::cos((dx * dx + dy * dy) * 3.14159265 / 8600));
        });
        auto glass = paint(300, 300, [](int x, int y) {
            double d = std::hypot(x - 150.0, y - 150.0);
            return d < 80 ? 0xffe04040u : d < 140 ? 0x8040c0ffu : 0u;
        });
        bool ok = savePng("obj/images/1.png", art.data(), 48, 32) && savePng("obj/images/2.png", photo.data(), 700, 400) &&
                  savePng("obj/images/10.png", huge.data(), 7000, 5000) && savePng("obj/images/11.png", glass.data(), 300, 300);
        return ok && writeFile("obj/images/3.png", "not an image", 12) && writeFile("obj/images/notes.txt", "not an image", 12);
    }
};

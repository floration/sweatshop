// Files, big-endian numbers and the mp4 box writer. Everything else is built on these.
#pragma once
#ifdef _WIN32
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include "linux/win32.h"
#endif
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

typedef std::vector<uint8_t> Bytes;

constexpr uint32_t fcc(const char (&s)[5]) {
    return (uint32_t)(uint8_t)s[0] << 24 | (uint32_t)(uint8_t)s[1] << 16 | (uint32_t)(uint8_t)s[2] << 8 | (uint8_t)s[3];
}
inline uint32_t rd16(const uint8_t* p) { return p[0] << 8 | p[1]; }
inline uint32_t rd32(const uint8_t* p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
inline uint64_t rd64(const uint8_t* p) { return (uint64_t)rd32(p) << 32 | rd32(p + 4); }
inline void wr32(uint8_t* p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
inline void wr64(uint8_t* p, uint64_t v) { wr32(p, (uint32_t)(v >> 32)); wr32(p + 4, (uint32_t)v); }

template <class T> T clamp(T v, T lo, T hi) { return v < lo ? lo : v > hi ? hi : v; }

inline std::wstring nameOf(const std::wstring& path) { return path.substr(path.find_last_of(L"\\/") + 1); }

struct InFile {
    HANDLE h = INVALID_HANDLE_VALUE;
    int64_t size = 0;

    InFile() {}
    InFile(const InFile&) = delete;
    ~InFile() { close(); }

    void close() {
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        h = INVALID_HANDLE_VALUE;
    }
    bool open(const std::wstring& path) {
        close();
        h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, 0, OPEN_EXISTING, 0, 0);
        if (h == INVALID_HANDLE_VALUE) return false;
        LARGE_INTEGER s;
        GetFileSizeEx(h, &s);
        size = s.QuadPart;
        return true;
    }
    // reads at a position, so several threads can share one file
    bool read(int64_t off, void* dst, size_t n) const {
        if (off < 0 || (int64_t)n > size || off > size - (int64_t)n) return false;
        uint8_t* d = (uint8_t*)dst;
        while (n) {
            OVERLAPPED o = {};
            o.Offset = (DWORD)off;
            o.OffsetHigh = (DWORD)(off >> 32);
            DWORD want = (DWORD)std::min<size_t>(n, 16 << 20), got = 0;
            if (!ReadFile(h, d, want, &got, &o) || !got) return false;
            d += got; off += got; n -= got;
        }
        return true;
    }
};

// Grows a big-endian byte buffer. Boxes nest like they do in the file:
//   o.box("dinf", [&] { o.fullBox("dref", 0, [&] { ... }); });
struct Out {
    Bytes b;

    uint8_t* grow(size_t n) { b.resize(b.size() + n); return b.data() + b.size() - n; }
    void u8(uint32_t v) { b.push_back((uint8_t)v); }
    void u16(uint32_t v) { uint8_t* p = grow(2); p[0] = v >> 8; p[1] = v; }
    void u32(uint32_t v) { wr32(grow(4), v); }
    void u64(uint64_t v) { wr64(grow(8), v); }
    void put(const void* p, size_t n) { b.insert(b.end(), (const uint8_t*)p, (const uint8_t*)p + n); }
    void put(const Bytes& d) { b.insert(b.end(), d.begin(), d.end()); }
    void type(const char (&t)[5]) { put(t, 4); }
    void zero(size_t n) { grow(n); }

    template <class F> void box(uint32_t type, F body) {
        size_t at = b.size();
        u32(0);
        u32(type);
        body();
        wr32(&b[at], (uint32_t)(b.size() - at));
    }
    template <class F> void box(const char (&type)[5], F body) { box(fcc(type), body); }
    template <class F> void fullBox(const char (&type)[5], uint32_t versionAndFlags, F body) {
        box(fcc(type), [&] { u32(versionAndFlags); body(); });
    }
    // a number that is only known once what follows it is written
    template <class F> void counted(F body) {
        size_t at = b.size();
        u32(0);
        uint32_t n = body();
        wr32(&b[at], n);
    }
};

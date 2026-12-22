// ggtext - a plain text editor for Windows that opens huge files instantly.
// Win32 + GDI, C++17, no external libraries.
//
// How big files stay fast:
//  - Files over 32 MB are memory-mapped, never read up front.
//  - The text is a piece table over the mapped file plus an append-only "add" buffer,
//    so edits never copy the file.
//  - The view position is a byte offset, so the first screen (and Ctrl+End) needs no line count.
//  - Line counting runs on background threads (SSE2, all cores) into a per-64KB-block index;
//    once it lands, line numbers, Go To Line and the line-based scrollbar switch on.
//  - Lines longer than 16K bytes are laid out in 16K segments, so even a 1 GB single-line
//    file scrolls without laying out the whole line.
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <shellapi.h>
#include <imm.h>
#include <psapi.h>
#include <emmintrin.h>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cwchar>
#include <cstdarg>
#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <algorithm>
#include <functional>
#include <cmath>

#ifdef _MSC_VER
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#endif

// comdlg32 / shell32 drag in about ten more DLLs, so they're loaded the first time a dialog or a drop needs them.
static FARPROC lazyProc(const wchar_t* dll, const char* name) {
    HMODULE m = GetModuleHandleW(dll); if (!m) m = LoadLibraryW(dll);
    return m ? GetProcAddress(m, name) : nullptr;
}
#define LAZY(dll, fn) ((decltype(&fn))lazyProc(dll, #fn))

typedef uint64_t u64;
typedef int64_t i64;
static const u64 NPOS = ~0ull;
static const wchar_t* APPNAME = L"ggtext";

// ============================================================================
// Byte helpers
// ============================================================================
static u64 countNL(const char* p, size_t n) {
    u64 total = 0; size_t i = 0;
    const __m128i nl = _mm_set1_epi8('\n'), zero = _mm_setzero_si128();
    while (n - i >= 64) {
        size_t blocks = (n - i) / 64; if (blocks > 255) blocks = 255;
        __m128i a0 = zero, a1 = zero, a2 = zero, a3 = zero;
        for (size_t b = 0; b < blocks; b++, i += 64) {
            a0 = _mm_sub_epi8(a0, _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i*)(p + i)), nl));
            a1 = _mm_sub_epi8(a1, _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i*)(p + i + 16)), nl));
            a2 = _mm_sub_epi8(a2, _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i*)(p + i + 32)), nl));
            a3 = _mm_sub_epi8(a3, _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i*)(p + i + 48)), nl));
        }
        __m128i s = _mm_add_epi64(_mm_add_epi64(_mm_sad_epu8(a0, zero), _mm_sad_epu8(a1, zero)),
                                  _mm_add_epi64(_mm_sad_epu8(a2, zero), _mm_sad_epu8(a3, zero)));
        total += (u64)_mm_cvtsi128_si32(s) + (u64)_mm_cvtsi128_si32(_mm_srli_si128(s, 8));
    }
    for (; i < n; i++) total += p[i] == '\n';
    return total;
}

static const char* rmemchr(const char* b, char c, size_t n) {
    const __m128i v = _mm_set1_epi8(c);
    while (n >= 16) {
        int m = _mm_movemask_epi8(_mm_cmpeq_epi8(_mm_loadu_si128((const __m128i*)(b + n - 16)), v));
        if (m) { for (int k = 15; k >= 0; k--) if (m & (1 << k)) return b + n - 16 + k; }
        n -= 16;
    }
    while (n) { n--; if (b[n] == c) return b + n; }
    return nullptr;
}

static u64 nthIn(const char* b, u64 n, u64 need) {   // offset of the need-th '\n' (1-based)
    const char* p = b; const char* e = b + n;
    while (p < e) {
        const char* f = (const char*)memchr(p, '\n', e - p);
        if (!f) break;
        if (--need == 0) return f - b;
        p = f + 1;
    }
    return NPOS;
}

static wchar_t g_cp1252[256];
static void initCp1252() {
    for (int i = 0; i < 256; i++) {
        if (i < 0x80) { g_cp1252[i] = (wchar_t)i; continue; }
        char c = (char)i; wchar_t w = 0;
        if (MultiByteToWideChar(1252, MB_ERR_INVALID_CHARS, &c, 1, &w, 1) != 1) w = 0xFFFD;
        g_cp1252[i] = w;
    }
}

// Decodes one UTF-8 char. Invalid bytes come back one at a time as their cp1252 meaning.
static inline int dec(const unsigned char* s, size_t n, uint32_t& cp, bool& bad) {
    unsigned c = s[0]; bad = false;
    if (c < 0x80) { cp = c; return 1; }
    int len; uint32_t v;
    if ((c & 0xE0) == 0xC0) { len = 2; v = c & 0x1F; }
    else if ((c & 0xF0) == 0xE0) { len = 3; v = c & 0x0F; }
    else if ((c & 0xF8) == 0xF0) { len = 4; v = c & 0x07; }
    else goto badl;
    if ((size_t)len > n) goto badl;
    for (int i = 1; i < len; i++) { if ((s[i] & 0xC0) != 0x80) goto badl; v = (v << 6) | (s[i] & 0x3F); }
    if ((len == 2 && v < 0x80) || (len == 3 && v < 0x800) || (len == 4 && (v < 0x10000 || v > 0x10FFFF)) || (v >= 0xD800 && v <= 0xDFFF)) goto badl;
    cp = v; return len;
badl:
    cp = g_cp1252[c]; bad = true; return 1;
}

static int g_tab = 4;
static inline int cells(uint32_t cp, bool bad) {   // width in cells of a fixed-width font
    if (bad || cp < 0x300) return 1;
    if ((cp >= 0x300 && cp <= 0x36F) || (cp >= 0x200B && cp <= 0x200F) || (cp >= 0x20D0 && cp <= 0x20FF) || (cp >= 0xFE00 && cp <= 0xFE0F)) return 0;
    if ((cp >= 0x1100 && cp <= 0x115F) || (cp >= 0x2E80 && cp <= 0xA4CF) || (cp >= 0xAC00 && cp <= 0xD7A3) ||
        (cp >= 0xF900 && cp <= 0xFAFF) || (cp >= 0xFE30 && cp <= 0xFE4F) || (cp >= 0xFF00 && cp <= 0xFF60) ||
        (cp >= 0xFFE0 && cp <= 0xFFE6) || (cp >= 0x1F300 && cp <= 0x1F64F) || (cp >= 0x1F900 && cp <= 0x1F9FF) ||
        (cp >= 0x20000 && cp <= 0x3FFFD)) return 2;
    return 1;
}

// True when the bytes read best as UTF-8: no invalid bytes, or more real multi-byte
// characters than invalid bytes (a UTF-8 file with a few stray bytes stays UTF-8).
static bool looksUtf8(const char* d, size_t n) {
    const unsigned char* s = (const unsigned char*)d; size_t i = 0, good = 0, badc = 0;
    while (i < n) {
        if (n - i >= 16 && !_mm_movemask_epi8(_mm_loadu_si128((const __m128i*)(s + i)))) { i += 16; continue; }
        if (s[i] < 0x80) { i++; continue; }
        uint32_t cp; bool bad; int l = dec(s + i, n - i, cp, bad);
        if (bad) badc++; else good++;
        i += l;
    }
    return badc == 0 || good > badc;
}

static std::wstring u8to16(const char* s, size_t n) {
    if (!n) return std::wstring();
    int m = MultiByteToWideChar(CP_UTF8, 0, s, (int)n, nullptr, 0);
    std::wstring w(m, 0);
    MultiByteToWideChar(CP_UTF8, 0, s, (int)n, &w[0], m);
    return w;
}
static std::string u16to8(const wchar_t* s, size_t n) {
    if (!n) return std::string();
    int m = WideCharToMultiByte(CP_UTF8, 0, s, (int)n, nullptr, 0, nullptr, nullptr);
    std::string o(m, 0);
    WideCharToMultiByte(CP_UTF8, 0, s, (int)n, &o[0], m, nullptr, nullptr);
    return o;
}
// Converts a big UTF-16 buffer to UTF-8 in chunks (keeps surrogate pairs together).
static void u16bufTo8(const wchar_t* w, size_t n, std::string& out) {
    out.clear(); out.reserve(n + n / 4);
    size_t i = 0; const size_t CH = 1 << 22;
    while (i < n) {
        size_t c = std::min(CH, n - i);
        if (i + c < n && w[i + c - 1] >= 0xD800 && w[i + c - 1] <= 0xDBFF) c--;
        int m = WideCharToMultiByte(CP_UTF8, 0, w + i, (int)c, nullptr, 0, nullptr, nullptr);
        size_t o = out.size(); out.resize(o + m);
        WideCharToMultiByte(CP_UTF8, 0, w + i, (int)c, &out[o], m, nullptr, nullptr);
        i += c;
    }
}

static std::wstring fmtNum(u64 v) {
    wchar_t b[32]; swprintf(b, 32, L"%llu", (unsigned long long)v);
    std::wstring s = b, o; int c = 0;
    for (int i = (int)s.size() - 1; i >= 0; i--) { o.insert(o.begin(), s[i]); if (++c % 3 == 0 && i > 0) o.insert(o.begin(), L','); }
    return o;
}
static std::wstring fmtSize(u64 v) {
    if (v < 1024) return fmtNum(v) + L" bytes";
    double d = (double)v; const wchar_t* u[] = { L"KB", L"MB", L"GB", L"TB" }; int k = -1;
    while (d >= 1024 && k < 3) { d /= 1024; k++; }
    wchar_t b[64]; swprintf(b, 64, L"%.1f %s", d, u[k]); return b;
}
static std::wstring lastErrText() {
    DWORD e = GetLastError(); wchar_t* m = nullptr;
    FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, e, 0, (LPWSTR)&m, 0, nullptr);
    std::wstring s = m ? m : L"Unknown error"; if (m) LocalFree(m);
    while (!s.empty() && (s.back() == L'\n' || s.back() == L'\r')) s.pop_back();
    return s;
}

// ============================================================================
// Document: source (mapped or owned) + line index + piece table
// ============================================================================
enum Enc { E_UTF8, E_UTF8BOM, E_UTF16LE, E_UTF16BE, E_ANSI };
static const wchar_t* encName(Enc e) {
    switch (e) { case E_UTF8: return L"UTF-8"; case E_UTF8BOM: return L"UTF-8 with BOM"; case E_UTF16LE: return L"UTF-16 LE";
                 case E_UTF16BE: return L"UTF-16 BE"; default: return L"ANSI"; }
}

struct Source {
    HANDLE hFile = INVALID_HANDLE_VALUE, hMap = nullptr; void* view = nullptr;
    std::string owned; const char* data = ""; u64 len = 0; bool mapped = false;
    void close() {
        if (view) UnmapViewOfFile(view);
        if (hMap) CloseHandle(hMap);
        if (hFile != INVALID_HANDLE_VALUE) CloseHandle(hFile);
        view = nullptr; hMap = nullptr; hFile = INVALID_HANDLE_VALUE;
        std::string().swap(owned); data = ""; len = 0; mapped = false;
    }
};

struct Piece { u64 off, len; i64 nl; uint32_t src; };   // src 0 = file, 1 = add buffer
static const int BLK_SH = 16;
static const u64 BLK = 1ull << BLK_SH;

struct Doc {
    Source src;
    // line index over src: cum[b] = newlines before block b
    std::vector<u64> cum; bool idxReady = false; u64 nblocks = 0;
    std::thread th; std::atomic<bool> cancel{ false }, idxDone{ false }; std::atomic<u64> prog{ 0 };
    std::vector<u64> work; unsigned gen = 0; DWORD idxStart = 0, idxMs = 0;
    // piece table
    std::string add;
    std::vector<Piece> P; std::vector<u64> S{ 0 }; bool known = true;

    const char* base(const Piece& p) const { return p.src ? add.data() : src.data; }
    u64 size() const { return S.back(); }
    void rebuild() {
        S.resize(P.size() + 1); S[0] = 0; known = true;
        for (size_t i = 0; i < P.size(); i++) { S[i + 1] = S[i] + P[i].len; if (P[i].nl < 0) known = false; }
    }
    size_t find(u64 pos) const {
        if (pos >= size()) return P.size();
        return (size_t)(std::upper_bound(S.begin(), S.end(), pos) - S.begin()) - 1;
    }
    unsigned char at(u64 pos) const {
        size_t i = find(pos); if (i >= P.size()) return 0;
        return (unsigned char)base(P[i])[P[i].off + pos - S[i]];
    }
    void read(u64 pos, u64 n, std::string& out) const {
        if (pos > size()) pos = size();
        n = std::min(n, size() - pos); out.resize((size_t)n);
        u64 w = 0; size_t i = find(pos);
        while (w < n) {
            const Piece& p = P[i]; u64 o = (w == 0) ? pos - S[i] : 0;
            u64 take = std::min(p.len - o, n - w);
            memcpy(&out[(size_t)w], base(p) + p.off + o, (size_t)take);
            w += take; i++;
        }
    }
    u64 nextNL(u64 pos, u64 lim) const {
        if (lim > size()) lim = size();
        if (pos >= lim) return NPOS;
        size_t i = find(pos);
        while (pos < lim) {
            const Piece& p = P[i]; u64 o = pos - S[i];
            u64 take = std::min(p.len - o, lim - pos);
            const char* b = base(p) + p.off + o;
            const void* f = memchr(b, '\n', (size_t)take);
            if (f) return pos + (u64)((const char*)f - b);
            pos += take; i++;
        }
        return NPOS;
    }
    u64 origBefore(u64 x) const {
        u64 b = x >> BLK_SH; if (b >= nblocks) return cum[nblocks];
        u64 a = b << BLK_SH;
        return cum[b] + countNL(src.data + a, (size_t)(x - a));
    }
    u64 origNth(u64 g) const {
        size_t b = (size_t)(std::upper_bound(cum.begin(), cum.end(), g - 1) - cum.begin()) - 1;
        u64 a = (u64)b << BLK_SH, e = std::min(src.len, a + BLK);
        u64 r = nthIn(src.data + a, e - a, g - cum[b]);
        return r == NPOS ? NPOS : a + r;
    }
    i64 calcNL(const Piece& p) const {
        if (p.src) return (i64)countNL(add.data() + p.off, (size_t)p.len);
        if (!idxReady) return -1;
        return (i64)(origBefore(p.off + p.len) - origBefore(p.off));
    }
    u64 countIn(const Piece& p, u64 a, u64 b) const {
        if (p.src == 0 && idxReady) return origBefore(p.off + b) - origBefore(p.off + a);
        return countNL(base(p) + p.off + a, (size_t)(b - a));
    }
    u64 linesBefore(u64 pos) const {   // number of '\n' in [0,pos); needs known
        size_t i = find(pos); u64 c = 0;
        for (size_t j = 0; j < i && j < P.size(); j++) c += (u64)P[j].nl;
        if (i < P.size()) c += countIn(P[i], 0, pos - S[i]);
        return c;
    }
    u64 lineCount() const { u64 c = 0; for (auto& p : P) c += (u64)p.nl; return c + 1; }
    u64 nthNL(u64 k) const {           // position of the k-th '\n' (1-based); needs known
        u64 acc = 0;
        for (size_t i = 0; i < P.size(); i++) {
            const Piece& p = P[i];
            if (acc + (u64)p.nl >= k) {
                u64 need = k - acc, r;
                if (p.src == 0 && idxReady) { u64 g = origBefore(p.off) + need; u64 q = origNth(g); r = q == NPOS ? NPOS : q - p.off; }
                else r = nthIn(base(p) + p.off, p.len, need);
                return r == NPOS ? NPOS : S[i] + r;
            }
            acc += (u64)p.nl;
        }
        return NPOS;
    }
    u64 lineStart(u64 L) const { if (L == 0) return 0; u64 p = nthNL(L); return p == NPOS ? size() : p + 1; }
    u64 prevNL(u64 pos) const {        // last '\n' before pos
        u64 scanned = 0;
        while (pos > 0) {
            size_t i = find(pos - 1); const Piece& p = P[i]; u64 st = S[i];
            u64 chunk = std::min<u64>(pos - st, 1 << 20), from = pos - chunk;
            const char* b = base(p) + p.off + (from - st);
            const char* r = rmemchr(b, '\n', (size_t)chunk);
            if (r) return from + (u64)(r - b);
            scanned += chunk; pos = from;
            if (scanned >= (4u << 20) && known && pos > 0) { u64 L = linesBefore(pos); return L ? nthNL(L) : NPOS; }
        }
        return NPOS;
    }
    void insert(u64 pos, const char* t, u64 n) {
        if (!n) return;
        u64 ao = add.size(); add.append(t, (size_t)n);
        i64 tnl = (i64)countNL(t, (size_t)n);
        size_t i = find(pos);
        if (i >= P.size() || S[i] == pos) {
            if (i > 0 && P[i - 1].src == 1 && P[i - 1].off + P[i - 1].len == ao) { P[i - 1].len += n; P[i - 1].nl += tnl; }
            else P.insert(P.begin() + i, Piece{ ao, n, tnl, 1 });
        } else {
            Piece L = P[i], R = P[i]; u64 o = pos - S[i];
            L.len = o; R.off += o; R.len -= o;
            L.nl = calcNL(L);
            R.nl = (P[i].nl >= 0 && L.nl >= 0) ? P[i].nl - L.nl : calcNL(R);
            P[i] = L;
            P.insert(P.begin() + i + 1, { Piece{ ao, n, tnl, 1 }, R });
        }
        rebuild();
    }
    void appendSlice(std::vector<Piece>& out, u64 a, u64 b) const {
        if (b <= a) return;
        for (size_t i = find(a); i < P.size() && S[i] < b; i++) {
            Piece p = P[i]; u64 s = S[i], e = S[i + 1];
            if (s < a || e > b) {
                u64 lo = std::max(s, a), hi = std::min(e, b);
                p.off += lo - s; p.len = hi - lo; p.nl = calcNL(p);
            }
            out.push_back(p);
        }
    }
    void erase(u64 pos, u64 n) {
        if (!n) return;
        std::vector<Piece> np; np.reserve(P.size() + 1);
        appendSlice(np, 0, pos); appendSlice(np, pos + n, size());
        P.swap(np); rebuild();
    }
    void fixNL(std::vector<Piece>& v) const { for (auto& p : v) if (p.nl < 0) p.nl = calcNL(p); }
};

static Doc D;
static HWND g_hwnd = nullptr;
#define WM_APP_INDEX (WM_APP + 1)

static void buildCounts(const char* d, u64 len, std::vector<u64>& cnt, std::atomic<bool>& cancel, std::atomic<u64>& prog) {
    u64 nb = (len + BLK - 1) >> BLK_SH; cnt.assign((size_t)nb, 0);
    if (!nb) return;
    unsigned nt = std::thread::hardware_concurrency(); if (nt < 1) nt = 1; if (nt > 12) nt = 12;
    if (len < (16u << 20)) nt = 1;
    std::atomic<u64> next{ 0 };
    auto worker = [&]() {
        for (;;) {
            u64 b0 = next.fetch_add(16);
            if (b0 >= nb || cancel.load(std::memory_order_relaxed)) return;
            u64 b1 = std::min(nb, b0 + 16);
            for (u64 b = b0; b < b1; b++) { u64 a = b << BLK_SH, e = std::min(len, a + BLK); cnt[(size_t)b] = countNL(d + a, (size_t)(e - a)); }
            prog.fetch_add(b1 - b0);
        }
    };
    std::vector<std::thread> ts;
    for (unsigned i = 1; i < nt; i++) ts.emplace_back(worker);
    worker();
    for (auto& t : ts) t.join();
}

static void stopIndex() {
    D.cancel = true;
    if (D.th.joinable()) D.th.join();
    D.cancel = false; D.idxDone = false; D.idxReady = false;
    D.cum.clear(); D.work.clear(); D.gen++; D.nblocks = 0; D.prog = 0;
}

static void onIndexDone();
static void startIndex(bool sync) {
    D.nblocks = (D.src.len + BLK - 1) >> BLK_SH; D.prog = 0; D.idxDone = false; D.idxReady = false;
    D.idxStart = GetTickCount();
    const char* data = D.src.data; u64 len = D.src.len; unsigned gen = D.gen;
    auto job = [data, len, gen, sync]() {
        std::vector<u64> cnt;
        buildCounts(data, len, cnt, D.cancel, D.prog);
        if (D.cancel) return;
        std::vector<u64> cum(cnt.size() + 1); cum[0] = 0;
        for (size_t i = 0; i < cnt.size(); i++) cum[i + 1] = cum[i] + cnt[i];
        D.work.swap(cum);
        D.idxDone = true;
        if (!sync && g_hwnd) PostMessageW(g_hwnd, WM_APP_INDEX, gen, 0);
    };
    if (sync) { job(); onIndexDone(); }
    else D.th = std::thread(job);
}

// ============================================================================
// Settings
// ============================================================================
struct Settings {
    int wrap = 1, lineNums = 1, dark = 0, status = 1, fontPt = 11, tab = 4;
    std::wstring face = L"Consolas";
    std::wstring gen, genGroup, genFace; int cut = 0;        // a font from the other projects: its name, collection, name inside Windows, cut
    std::string fx, look; int fxPage = 1;                    // effect on the text, look of the page, dark page behind effects
    std::vector<std::wstring> recent;
    int wx = 0, wy = 0, ww = 0, wh = 0, maxed = 0;
} g_set;
static std::wstring g_ini;

static void loadSettings() {
    wchar_t buf[MAX_PATH * 2] = {};
    if (!GetEnvironmentVariableW(L"APPDATA", buf, MAX_PATH)) wcscpy(buf, L".");
    std::wstring dir = std::wstring(buf) + L"\\ggtext";
    CreateDirectoryW(dir.c_str(), nullptr);
    g_ini = dir + L"\\ggtext.ini";
    const wchar_t* f = g_ini.c_str();
    g_set.wrap = GetPrivateProfileIntW(L"view", L"wrap", 1, f);
    g_set.lineNums = GetPrivateProfileIntW(L"view", L"linenumbers", 1, f);
    g_set.dark = GetPrivateProfileIntW(L"view", L"dark", 0, f);
    g_set.status = GetPrivateProfileIntW(L"view", L"statusbar", 1, f);
    g_set.fontPt = std::max(6, std::min(72,(int)GetPrivateProfileIntW(L"view", L"fontsize", 11, f)));
    g_set.tab = GetPrivateProfileIntW(L"view", L"tabwidth", 4, f);
    if (g_set.tab != 2 && g_set.tab != 4 && g_set.tab != 8) g_set.tab = 4;
    g_tab = g_set.tab;
    GetPrivateProfileStringW(L"view", L"font", L"Consolas", buf, LF_FACESIZE, f); g_set.face = buf;
    auto str = [&](const wchar_t* k) { GetPrivateProfileStringW(L"view", k, L"", buf, 64, f); return std::wstring(buf); };
    g_set.gen = str(L"genfont"); g_set.genGroup = str(L"gengroup"); g_set.genFace = str(L"genface").substr(0, LF_FACESIZE - 1);
    g_set.cut = std::max(0, std::min(4, (int)GetPrivateProfileIntW(L"view", L"gencut", 0, f)));
    { std::wstring a = str(L"effect"), b = str(L"look"); g_set.fx.clear(); g_set.look.clear(); for (wchar_t c : a) g_set.fx += (char)c; for (wchar_t c : b) g_set.look += (char)c; }
    g_set.fxPage = GetPrivateProfileIntW(L"view", L"effectpage", 1, f);
    g_set.wx = GetPrivateProfileIntW(L"window", L"x", 0, f);
    g_set.wy = GetPrivateProfileIntW(L"window", L"y", 0, f);
    g_set.ww = GetPrivateProfileIntW(L"window", L"w", 0, f);
    g_set.wh = GetPrivateProfileIntW(L"window", L"h", 0, f);
    g_set.maxed = GetPrivateProfileIntW(L"window", L"max", 0, f);
    for (int i = 0; i < 10; i++) {
        wchar_t k[8]; swprintf(k, 8, L"%d", i);
        GetPrivateProfileStringW(L"recent", k, L"", buf, MAX_PATH * 2, f);
        if (buf[0]) g_set.recent.push_back(buf);
    }
}
static void wInt(const wchar_t* s, const wchar_t* k, int v) { wchar_t b[32]; swprintf(b, 32, L"%d", v); WritePrivateProfileStringW(s, k, b, g_ini.c_str()); }
static void saveSettings() {
    if (g_ini.empty()) return;
    wInt(L"view", L"wrap", g_set.wrap); wInt(L"view", L"linenumbers", g_set.lineNums); wInt(L"view", L"dark", g_set.dark);
    wInt(L"view", L"statusbar", g_set.status); wInt(L"view", L"fontsize", g_set.fontPt); wInt(L"view", L"tabwidth", g_set.tab);
    auto str = [](const wchar_t* k, const std::wstring& v) { WritePrivateProfileStringW(L"view", k, v.empty() ? nullptr : v.c_str(), g_ini.c_str()); };
    str(L"font", g_set.face); str(L"genfont", g_set.gen); str(L"gengroup", g_set.genGroup); str(L"genface", g_set.genFace); wInt(L"view", L"gencut", g_set.cut);
    str(L"effect", std::wstring(g_set.fx.begin(), g_set.fx.end())); str(L"look", std::wstring(g_set.look.begin(), g_set.look.end())); wInt(L"view", L"effectpage", g_set.fxPage);
    wInt(L"window", L"x", g_set.wx); wInt(L"window", L"y", g_set.wy); wInt(L"window", L"w", g_set.ww); wInt(L"window", L"h", g_set.wh); wInt(L"window", L"max", g_set.maxed);
    WritePrivateProfileStringW(L"recent", nullptr, nullptr, g_ini.c_str());
    for (size_t i = 0; i < g_set.recent.size(); i++) { wchar_t k[8]; swprintf(k, 8, L"%d", (int)i); WritePrivateProfileStringW(L"recent", k, g_set.recent[i].c_str(), g_ini.c_str()); }
}
static void addRecent(const std::wstring& p) {
    auto& r = g_set.recent;
    r.erase(std::remove_if(r.begin(), r.end(), [&](const std::wstring& x) { return lstrcmpiW(x.c_str(), p.c_str()) == 0; }), r.end());
    r.insert(r.begin(), p);
    if (r.size() > 10) r.resize(10);
    saveSettings();
}

// ============================================================================
// Editor state
// ============================================================================
static u64 g_caret = 0, g_anchor = 0, g_top = 0;
static int g_wantCol = -1, g_scrollX = 0, g_maxCol = 0;
static HFONT g_font = nullptr, g_uiFont = nullptr;
static int g_cellW = 8, g_lineH = 16, g_textY = 1, g_uiH = 16, g_dpi = 96, g_zoom = 100;
static int g_clientW = 800, g_clientH = 600;
static bool g_focus = false, g_caretOn = true;
static std::wstring g_path;
static Enc g_enc = E_UTF8;
static bool g_crlf = true, g_eolConvert = false, g_metaDirty = false;
static u64 g_state = 0, g_savedState = 0, g_stateCounter = 0;
static FILETIME g_fileTime = {}; static u64 g_fileSize = 0; static bool g_fileKnown = false;
static std::wstring g_msg; static DWORD g_msgTime = 0;
static bool g_selftest = false;

static bool modified() { return g_state != g_savedState || g_metaDirty; }
static void setMsg(const std::wstring& m) { g_msg = m; g_msgTime = GetTickCount(); if (g_hwnd) InvalidateRect(g_hwnd, nullptr, FALSE); }

static int S_(int v) { return MulDiv(v, g_dpi, 96); }
static int statusH() { return g_set.status ? g_uiH + S_(8) : 0; }
static int gutterW() {
    if (!g_set.lineNums) return 0;
    int digits = 7;
    if (D.known) { u64 n = D.lineCount(); digits = 1; while (n >= 10) { n /= 10; digits++; } }
    digits = std::max(digits, 3);
    return (digits + 2) * g_cellW;
}
static int textX0() { return gutterW() + S_(4); }
static int g_bar = 0;   // find bar: 0 hidden, 1 find, 2 find + replace
static int barRowH() { return g_uiH + S_(16); }
static int barH() { return g_bar ? barRowH() * g_bar : 0; }
static int textH() { return std::max(0, g_clientH - statusH() - barH()); }
static int rows() { return std::max(1, textH() / g_lineH); }
static int visW() { return std::max(g_cellW, g_clientW - textX0()); }
static int wrapW() { return std::max(8 * g_cellW, visW() - g_cellW); }

// ---- how wide a character is on screen, in pixels (x: where it starts, for tabs).
// Fixed-width fonts are whole cells, no lookups. Other fonts are measured a page of 256 characters at a time, and
// characters the font doesn't have are shown in Consolas.
static bool g_prop = false;                        // the font needs measuring
static HFONT g_fbFont = nullptr; static int g_fbY = 0, g_fontPx = 0, g_fontCells = 0;
static int g_baseY = 0, g_lift = 0;               // where in a row the letters stand, and how far the font floats above its own baseline
#include "fonts.h"
static inline int advOf(uint32_t cp) {
    if (cp >= 0x10000 || cp < 0x20 || cp == 0x7F) return -1;
    if (g_adv[cp >> 8].empty()) fillAdv((int)(cp >> 8));
    return g_adv[cp >> 8][cp & 255];
}
static inline int cwidth(uint32_t cp, int x, bool bad) {
    if (cp == '\t' && !bad) { int t = g_tab * g_cellW; return t - x % t; }
    if (g_prop) { int a = advOf(cp); if (a >= 0) return a; }
    return cells(cp, bad) * g_cellW;
}

// ============================================================================
// Layout: segments (<=16K bytes of one line) and visual rows
// ============================================================================
static const u64 CAP = 16384;
struct Seg { u64 ls = 0, k = 0, cs = 0, ce = 0, next = 0; bool last = true, eof = true; std::vector<u64> br; };

static u64 adjFwd(u64 x) {
    u64 n = D.size(); if (x >= n) return n;
    for (int i = 0; i < 3 && x < n && (D.at(x) & 0xC0) == 0x80; i++) x++;
    return x;
}

static void wrapBreaks(Seg& s) {
    s.br.clear(); s.br.push_back(s.cs);
    if (g_set.wrap && s.ce > s.cs) {
        static std::string buf;
        D.read(s.cs, s.ce - s.cs, buf);
        int W = wrapW();
        const unsigned char* b = (const unsigned char*)buf.data(); size_t n = buf.size(), i = 0, lineStart = 0, brk = SIZE_MAX;
        int col = 0, colBrk = 0;
        while (i < n) {
            uint32_t cp; bool bad; int l = dec(b + i, n - i, cp, bad);
            int w = cwidth(cp, col, bad);
            if (col + w > W && col > 0) {
                if (brk != SIZE_MAX && brk > lineStart && brk <= i) { s.br.push_back(s.cs + brk); col -= colBrk; lineStart = brk; }
                else { s.br.push_back(s.cs + i); col = 0; lineStart = i; }
                brk = SIZE_MAX; w = cwidth(cp, col, bad);
            }
            col += w;
            if (!bad && (cp == ' ' || cp == '\t')) { brk = i + l; colBrk = col; }
            i += l;
        }
    }
    s.br.push_back(s.ce);
}

static void buildSeg(Seg& s, u64 ls, u64 k) {
    u64 n = D.size(); s.ls = ls; s.k = k;
    s.cs = k == 0 ? ls : adjFwd(ls + k * CAP);
    u64 rawEnd = adjFwd(ls + (k + 1) * CAP);
    u64 nl = D.nextNL(s.cs, std::min(rawEnd + 1, n));
    if (nl != NPOS) {
        s.ce = nl; if (s.ce > s.cs && D.at(s.ce - 1) == '\r') s.ce--;
        s.last = true; s.eof = false; s.next = nl + 1;
    } else if (rawEnd >= n) { s.ce = n; s.last = true; s.eof = true; s.next = n; }
    else { s.ce = rawEnd; s.last = false; s.eof = false; s.next = rawEnd; }
    wrapBreaks(s);
}

static void segAt(Seg& s, u64 pos) {
    u64 n = D.size(); if (pos > n) pos = n;
    u64 p = pos ? D.prevNL(pos) : NPOS;
    u64 ls = p == NPOS ? 0 : p + 1;
    u64 k = (pos - ls) / CAP;
    while (k > 0) {
        u64 cs = adjFwd(ls + k * CAP);
        if (cs > pos || (cs < n && D.at(cs) == '\n')) k--; else break;
    }
    buildSeg(s, ls, k);
}

struct VIter {
    Seg s; size_t j = 0;
    void at(u64 pos) {
        segAt(s, pos);
        size_t m = s.br.size() - 2; j = 0;
        while (j < m && s.br[j + 1] <= pos) j++;
    }
    u64 a() const { return s.br[j]; }
    u64 b() const { return s.br[j + 1]; }
    bool first() const { return s.k == 0 && j == 0; }
    bool lastOfLine() const { return s.last && j + 2 == s.br.size(); }
    bool next() {
        if (j + 2 < s.br.size()) { j++; return true; }
        if (!s.last) { buildSeg(s, s.ls, s.k + 1); j = 0; return true; }
        if (s.eof) return false;
        buildSeg(s, s.next, 0); j = 0; return true;
    }
    bool prev() {
        if (j > 0) { j--; return true; }
        if (s.k > 0) { buildSeg(s, s.ls, s.k - 1); j = s.br.size() - 2; return true; }
        if (s.ls == 0) return false;
        segAt(s, s.ls - 1); j = s.br.size() - 2; return true;
    }
};

static int colOf(const VIter& it, u64 pos) {
    u64 a = it.a(), b = std::min(pos, it.b());
    if (b <= a) return 0;
    static std::string buf; D.read(a, b - a, buf);
    const unsigned char* s = (const unsigned char*)buf.data(); size_t n = buf.size(), i = 0; int col = 0;
    while (i < n) { uint32_t cp; bool bad; int l = dec(s + i, n - i, cp, bad); col += cwidth(cp, col, bad); i += l; }
    return col;
}
static u64 posAtCol(const VIter& it, double fx) {
    u64 a = it.a(), b = it.b();
    static std::string buf; D.read(a, b - a, buf);
    const unsigned char* s = (const unsigned char*)buf.data(); size_t n = buf.size(), i = 0; int col = 0; u64 lastStart = a;
    while (i < n) {
        uint32_t cp; bool bad; int l = dec(s + i, n - i, cp, bad); int w = cwidth(cp, col, bad);
        if (fx < col + w * 0.5) return a + i;
        lastStart = a + i; col += w; i += l;
    }
    if (!it.lastOfLine() && n > 0) return lastStart;
    return b;
}

static u64 nextPos(u64 p) {
    u64 n = D.size(); if (p >= n) return n;
    unsigned char c = D.at(p);
    if (c == '\r' && p + 1 < n && D.at(p + 1) == '\n') return p + 2;
    if (c < 0x80) return p + 1;
    unsigned char b[4]; size_t k = 0; for (; k < 4 && p + k < n; k++) b[k] = D.at(p + k);
    uint32_t cp; bool bad; return p + dec(b, k, cp, bad);
}
static u64 prevPos(u64 p) {
    if (p == 0) return 0;
    if (p >= 2 && D.at(p - 1) == '\n' && D.at(p - 2) == '\r') return p - 2;
    for (u64 k = 2; k <= 4 && k <= p; k++) {
        unsigned char b[4]; for (u64 i = 0; i < k; i++) b[i] = D.at(p - k + i);
        if (b[0] >= 0xC0) { uint32_t cp; bool bad; int l = dec(b, (size_t)k, cp, bad); if (!bad && (u64)l == k) return p - k; break; }
        if (b[0] < 0x80) break;
    }
    return p - 1;
}
static u64 lineStartOf(u64 p) { u64 q = p ? D.prevNL(p) : NPOS; return q == NPOS ? 0 : q + 1; }
static u64 lineEndOf(u64 p) {
    u64 nl = D.nextNL(p, D.size());
    if (nl == NPOS) return D.size();
    if (nl > p && D.at(nl - 1) == '\r') return nl - 1;
    return nl;
}

static int wclass(unsigned char c) {
    if (c == ' ' || c == '\t') return 0;
    if (c == '\n' || c == '\r') return 3;
    if (c >= 0x80 || c == '_' || (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) return 1;
    return 2;
}
static u64 wordRight(u64 p) {
    u64 n = D.size(); if (p >= n) return n;
    unsigned char c = D.at(p);
    if (c == '\r' || c == '\n') return nextPos(p);
    std::string b; D.read(p, 65536, b);
    size_t i = 0; int c0 = wclass((unsigned char)b[0]);
    if (c0 != 0) while (i < b.size() && wclass((unsigned char)b[i]) == c0) i++;
    while (i < b.size() && wclass((unsigned char)b[i]) == 0) i++;
    return p + i;
}
static u64 wordLeft(u64 p) {
    if (p == 0) return 0;
    u64 from = p > 65536 ? p - 65536 : 0;
    std::string b; D.read(from, p - from, b);
    size_t i = b.size();
    while (i > 0 && wclass((unsigned char)b[i - 1]) == 0) i--;
    if (i == 0) return from;
    if (wclass((unsigned char)b[i - 1]) == 3) { if (i == b.size()) return prevPos(p); return from + i; }
    int c0 = wclass((unsigned char)b[i - 1]);
    while (i > 0 && wclass((unsigned char)b[i - 1]) == c0) i--;
    return from + i;
}

// ============================================================================
// View helpers
// ============================================================================
static void clampTop() {
    int R = rows();
    VIter it; it.at(g_top); g_top = it.a();
    VIter t = it; int cnt = 1;
    while (cnt < R && t.next()) cnt++;
    if (cnt < R) { for (int i = cnt; i < R && it.prev(); i++) {} g_top = it.a(); }
}

static bool caretVisible(const VIter& c) {
    u64 ca = c.a(); if (ca < g_top) return false;
    VIter t; t.at(g_top); int R = rows();
    for (int r = 0; r < R; r++) { if (t.a() == ca) return true; if (t.a() > ca || !t.next()) break; }
    return false;
}

static void ensureVisible(bool center = false) {
    int R = rows();
    VIter c; c.at(g_caret);
    { VIter t; t.at(g_top); g_top = t.a(); }
    if (!caretVisible(c)) {
        bool above = c.a() < g_top;
        VIter u = c;
        int back = center ? R / 3 : (above ? 0 : R - 1);
        for (int r = 0; r < back; r++) if (!u.prev()) break;
        g_top = u.a();
        if (center) clampTop();
    }
    if (!g_set.wrap) {
        int col = colOf(c, g_caret), vc = visW(), m = std::min(8 * g_cellW, vc / 4);
        if (col < g_scrollX) g_scrollX = std::max(0, col - m);
        else if (col + g_cellW > g_scrollX + vc) g_scrollX = col - vc + g_cellW + m;
    } else g_scrollX = 0;
}

static void scrollBy(int n) {
    VIter t; t.at(g_top);
    for (int i = 0; i < std::abs(n); i++) if (!(n > 0 ? t.next() : t.prev())) break;
    g_top = t.a();
    clampTop();
}

static bool g_sbLines = false;
static void updateScroll() {
    if (!g_hwnd) return;
    SCROLLINFO si = { sizeof(si) }; si.fMask = SIF_ALL | SIF_DISABLENOSCROLL;
    u64 total = D.known ? D.lineCount() : 0;
    if (D.known && total < 1000000000ull) {
        g_sbLines = true;
        si.nMin = 0; si.nMax = (int)total - 1; si.nPage = rows(); si.nPos = (int)D.linesBefore(g_top);
    } else {
        g_sbLines = false;
        u64 n = D.size();
        si.nMin = 0; si.nMax = 1000000; si.nPage = 1;
        si.nPos = n ? (int)((double)g_top / (double)n * 1000000.0) : 0;
    }
    SetScrollInfo(g_hwnd, SB_VERT, &si, TRUE);
    if (!g_set.wrap) {
        SCROLLINFO h = { sizeof(h) }; h.fMask = SIF_ALL | SIF_DISABLENOSCROLL;
        int vc = visW();
        h.nMin = 0; h.nMax = std::max(g_maxCol + 8 * g_cellW, g_scrollX + vc); h.nPage = vc; h.nPos = g_scrollX;
        SetScrollInfo(g_hwnd, SB_HORZ, &h, TRUE);
    }
}

static std::wstring fileName() {
    if (g_path.empty()) return L"Untitled";
    size_t s = g_path.find_last_of(L"\\/");
    return s == std::wstring::npos ? g_path : g_path.substr(s + 1);
}
static void updateTitle() {
    if (!g_hwnd) return;
    static std::wstring last;
    std::wstring t = (modified() ? L"*" : L"") + fileName() + L" - " + APPNAME;
    if (t != last) { last = t; SetWindowTextW(g_hwnd, t.c_str()); }
}
static void updateCount();
static void refresh() { updateTitle(); updateScroll(); updateCount(); if (g_hwnd) InvalidateRect(g_hwnd, nullptr, FALSE); }

// ============================================================================
// Undo / editing
// ============================================================================
struct Snap { std::vector<Piece> P; u64 state, caret, anchor, top; };
static std::vector<Snap> g_undo, g_redo;
enum Kind { K_NONE, K_TYPE, K_DEL, K_BACK, K_OTHER };
static Kind g_lastKind = K_NONE; static u64 g_lastEnd = NPOS; static DWORD g_lastTime = 0;

static void onIndexDone() {
    if (D.th.joinable()) D.th.join();
    if (!D.idxDone) return;
    D.idxDone = false;
    D.cum.swap(D.work); D.work.clear();
    D.idxReady = true; D.idxMs = GetTickCount() - D.idxStart;
    D.fixNL(D.P);
    for (auto& s : g_undo) D.fixNL(s.P);
    for (auto& s : g_redo) D.fixNL(s.P);
    D.rebuild();
    refresh();
}

static void pushUndo() {
    g_undo.push_back(Snap{ D.P, g_state, g_caret, g_anchor, g_top });
    if (g_undo.size() > 2000) g_undo.erase(g_undo.begin());
    g_redo.clear();
}
static void beginEdit(Kind k) {
    DWORD t = GetTickCount();
    bool merge = k != K_OTHER && k == g_lastKind && g_caret == g_anchor && g_caret == g_lastEnd && t - g_lastTime < 2000 && !g_undo.empty();
    if (!merge) pushUndo(); else g_redo.clear();
    g_lastKind = k; g_lastTime = t;
}
static void endEdit() {
    g_state = ++g_stateCounter; g_lastEnd = g_caret; g_wantCol = -1; g_caretOn = true;
    ensureVisible(); refresh();
}
static void replaceRange(u64 a, u64 b, const std::string& t, Kind k) {
    beginEdit(k);
    if (b > a) D.erase(a, b - a);
    if (!t.empty()) D.insert(a, t.data(), t.size());
    u64 nt = t.size();
    if (a < g_top) { if (b <= g_top) g_top = g_top - (b - a) + nt; else g_top = a; }
    g_caret = g_anchor = a + nt;
    endEdit();
}
static void replaceSel(const std::string& t, Kind k) {
    u64 a = std::min(g_caret, g_anchor), b = std::max(g_caret, g_anchor);
    if (a == b && t.empty()) return;
    replaceRange(a, b, t, k);
}
static void restoreSnap(Snap& s) {
    D.P = std::move(s.P); D.fixNL(D.P); D.rebuild();
    g_state = s.state; g_caret = std::min(s.caret, D.size()); g_anchor = std::min(s.anchor, D.size()); g_top = std::min(s.top, D.size());
    g_lastKind = K_NONE; g_wantCol = -1;
    ensureVisible(); refresh();
}
static void doUndo() {
    if (g_undo.empty()) return;
    Snap cur{ D.P, g_state, g_caret, g_anchor, g_top };
    Snap s = std::move(g_undo.back()); g_undo.pop_back();
    g_redo.push_back(std::move(cur));
    restoreSnap(s);
}
static void doRedo() {
    if (g_redo.empty()) return;
    Snap cur{ D.P, g_state, g_caret, g_anchor, g_top };
    Snap s = std::move(g_redo.back()); g_redo.pop_back();
    g_undo.push_back(std::move(cur));
    restoreSnap(s);
}
static void clearUndo() { g_undo.clear(); g_redo.clear(); g_lastKind = K_NONE; }

static void setCaret(u64 p, bool shift, bool resetWant = true) {
    g_caret = std::min(p, D.size()); if (!shift) g_anchor = g_caret;
    if (resetWant) g_wantCol = -1;
    g_lastKind = K_NONE; g_caretOn = true;
    ensureVisible(); refresh();
}

// ============================================================================
// File I/O
// ============================================================================
static const u64 SMALL_FILE = 32ull << 20;

static void closeDoc() {
    stopIndex();
    D.src.close();
    D.P.clear(); std::string().swap(D.add); D.rebuild();
    clearUndo();
}

static void resetEditorState() {
    g_caret = g_anchor = g_top = 0; g_scrollX = 0; g_wantCol = -1; g_maxCol = 0;
    g_state = g_savedState = ++g_stateCounter; g_metaDirty = false; g_eolConvert = false;
}

static void newDoc() {
    closeDoc(); resetEditorState();
    g_path.clear(); g_enc = E_UTF8; g_crlf = true; g_fileKnown = false;
    refresh();
}

static bool statFile(const std::wstring& p, FILETIME& ft, u64& sz) {
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a)) return false;
    ft = a.ftLastWriteTime; sz = ((u64)a.nFileSizeHigh << 32) | a.nFileSizeLow; return true;
}

// Turns raw file bytes into UTF-8 in place and reports the encoding.
static void decodeOwned(std::string& buf, Enc& enc) {
    size_t n = buf.size(); const unsigned char* d = (const unsigned char*)buf.data();
    if (n >= 3 && d[0] == 0xEF && d[1] == 0xBB && d[2] == 0xBF) { buf.erase(0, 3); enc = E_UTF8BOM; return; }
    if (n >= 2 && ((d[0] == 0xFF && d[1] == 0xFE) || (d[0] == 0xFE && d[1] == 0xFF))) {
        bool be = d[0] == 0xFE; enc = be ? E_UTF16BE : E_UTF16LE;
        size_t wn = (n - 2) / 2; std::wstring w(wn, 0);
        memcpy(&w[0], buf.data() + 2, wn * 2);
        if (be) for (auto& c : w) c = (wchar_t)((c >> 8) | (c << 8));
        u16bufTo8(w.data(), w.size(), buf);
        return;
    }
    if (looksUtf8(buf.data(), n)) { enc = E_UTF8; return; }
    enc = E_ANSI;
    int m = MultiByteToWideChar(CP_ACP, 0, buf.data(), (int)n, nullptr, 0);
    std::wstring w(m, 0); MultiByteToWideChar(CP_ACP, 0, buf.data(), (int)n, &w[0], m);
    u16bufTo8(w.data(), w.size(), buf);
}

static bool loadFile(const std::wstring& path, std::wstring& err, bool keepPos = false) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) { err = lastErrText(); return false; }
    LARGE_INTEGER sz; GetFileSizeEx(h, &sz); u64 n = (u64)sz.QuadPart;
    u64 oldCaret = g_caret, oldTop = g_top; int oldX = g_scrollX;
    Source S; Enc enc = E_UTF8;
    if (n <= SMALL_FILE) {
        std::string buf; buf.resize((size_t)n); u64 got = 0;
        while (got < n) {
            DWORD r = 0;
            if (!ReadFile(h, &buf[(size_t)got], (DWORD)std::min<u64>(n - got, 1u << 30), &r, nullptr) || r == 0) break;
            got += r;
        }
        CloseHandle(h);
        buf.resize((size_t)got);
        decodeOwned(buf, enc);
        S.owned.swap(buf); S.data = S.owned.data(); S.len = S.owned.size();
    } else {
        HANDLE m = CreateFileMappingW(h, nullptr, PAGE_READONLY, 0, 0, nullptr);
        if (!m) { err = lastErrText(); CloseHandle(h); return false; }
        void* v = MapViewOfFile(m, FILE_MAP_READ, 0, 0, 0);
        if (!v) { err = lastErrText(); CloseHandle(m); CloseHandle(h); return false; }
        const unsigned char* d = (const unsigned char*)v;
        if ((d[0] == 0xFF && d[1] == 0xFE) || (d[0] == 0xFE && d[1] == 0xFF)) {
            bool be = d[0] == 0xFE; enc = be ? E_UTF16BE : E_UTF16LE;
            size_t wn = (size_t)((n - 2) / 2);
            if (be) {
                std::wstring w(wn, 0); memcpy(&w[0], d + 2, wn * 2);
                for (auto& c : w) c = (wchar_t)((c >> 8) | (c << 8));
                u16bufTo8(w.data(), wn, S.owned);
            } else u16bufTo8((const wchar_t*)(d + 2), wn, S.owned);
            UnmapViewOfFile(v); CloseHandle(m); CloseHandle(h);
            S.data = S.owned.data(); S.len = S.owned.size();
        } else {
            u64 off = 0;
            if (d[0] == 0xEF && d[1] == 0xBB && d[2] == 0xBF) { off = 3; enc = E_UTF8BOM; }
            S.view = v; S.hMap = m; S.hFile = h; S.mapped = true;
            S.data = (const char*)v + off; S.len = n - off;
        }
    }
    closeDoc();
    D.src = std::move(S);
    // std::string move may relocate small-string data; re-point
    if (!D.src.mapped) D.src.data = D.src.owned.data();
    if (D.src.len) D.P.push_back(Piece{ 0, D.src.len, -1, 0 });
    D.rebuild();
    startIndex(!D.src.mapped);
    D.rebuild();
    if (D.th.joinable() && g_hwnd) SetTimer(g_hwnd, 3, 150, nullptr);
    // line ending style from the first line break
    {
        u64 lim = std::min<u64>(D.src.len, 1 << 20);
        const void* f = memchr(D.src.data, '\n', (size_t)lim);
        g_crlf = f ? ((const char*)f > D.src.data && ((const char*)f)[-1] == '\r') : true;
    }
    g_path = path; g_enc = enc;
    resetEditorState();
    if (keepPos) {
        g_caret = g_anchor = std::min(oldCaret, D.size());
        g_top = std::min(oldTop, D.size()); g_scrollX = oldX;
        clampTop();
    }
    g_fileKnown = statFile(path, g_fileTime, g_fileSize);
    if (!g_selftest) addRecent(path);
    refresh();
    return true;
}

struct OutFile {
    HANDLE h; std::string buf; bool ok = true;
    void put(const char* p, size_t n) { buf.append(p, n); if (buf.size() >= (4u << 20)) flush(); }
    void flush() {
        size_t o = 0;
        while (o < buf.size() && ok) {
            DWORD w = 0, c = (DWORD)std::min<size_t>(buf.size() - o, 1u << 30);
            if (!WriteFile(h, buf.data() + o, c, &w, nullptr) || !w) ok = false;
            o += w;
        }
        buf.clear();
    }
};
struct Encoder {
    OutFile* out; Enc enc; std::string pend; std::wstring wt; std::string at;
    void feed(const char* p, size_t n) {
        if (enc == E_UTF8 || enc == E_UTF8BOM) { out->put(p, n); return; }
        pend.append(p, n);
        if (pend.size() >= (1u << 20)) conv(false);
    }
    void conv(bool fin) {
        size_t n = pend.size(), cut = n;
        if (!fin) {
            size_t k = n; int back = 0;
            while (k > 0 && back < 3 && ((unsigned char)pend[k - 1] & 0xC0) == 0x80) { k--; back++; }
            if (k > 0 && (unsigned char)pend[k - 1] >= 0xC0) cut = k - 1;
        }
        if (cut) {
            int m = MultiByteToWideChar(CP_UTF8, 0, pend.data(), (int)cut, nullptr, 0);
            wt.resize(m); MultiByteToWideChar(CP_UTF8, 0, pend.data(), (int)cut, &wt[0], m);
            if (enc == E_ANSI) {
                int k = WideCharToMultiByte(CP_ACP, 0, wt.data(), m, nullptr, 0, nullptr, nullptr);
                at.resize(k); WideCharToMultiByte(CP_ACP, 0, wt.data(), m, &at[0], k, nullptr, nullptr);
                out->put(at.data(), at.size());
            } else {
                if (enc == E_UTF16BE) for (auto& c : wt) c = (wchar_t)((c >> 8) | (c << 8));
                out->put((const char*)wt.data(), wt.size() * 2);
            }
        }
        pend.erase(0, cut);
    }
};
struct EolX {
    Encoder* e; bool conv; bool crlf; bool pendCR = false; std::string tmp;
    void feed(const char* p, size_t n) {
        if (!conv) { e->feed(p, n); return; }
        tmp.clear(); tmp.reserve(n + n / 16);
        const char* eol = crlf ? "\r\n" : "\n"; size_t el = crlf ? 2 : 1;
        for (size_t i = 0; i < n; i++) {
            char c = p[i];
            if (c == '\r') { if (pendCR) tmp.append(eol, el); pendCR = true; }
            else if (c == '\n') { tmp.append(eol, el); pendCR = false; }
            else { if (pendCR) { tmp.append(eol, el); pendCR = false; } tmp.push_back(c); }
        }
        e->feed(tmp.data(), tmp.size());
    }
    void fin() { if (conv && pendCR) { e->feed(crlf ? "\r\n" : "\n", crlf ? 2 : 1); pendCR = false; } }
};

static bool writeDocTo(const std::wstring& path, std::wstring& err) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) { err = lastErrText(); return false; }
    OutFile of{ h };
    if (g_enc == E_UTF8BOM) of.put("\xEF\xBB\xBF", 3);
    else if (g_enc == E_UTF16LE) of.put("\xFF\xFE", 2);
    else if (g_enc == E_UTF16BE) of.put("\xFE\xFF", 2);
    Encoder en{ &of, g_enc };
    EolX ex{ &en, g_eolConvert, g_crlf };
    for (auto& p : D.P) {
        const char* b = D.base(p) + p.off; u64 left = p.len;
        while (left && of.ok) { size_t c = (size_t)std::min<u64>(left, 4u << 20); ex.feed(b, c); b += c; left -= c; }
    }
    ex.fin(); en.conv(true); of.flush();
    if (!of.ok) err = lastErrText();
    CloseHandle(h);
    if (!of.ok) DeleteFileW(path.c_str());
    return of.ok;
}

static std::wstring fullPath(const std::wstring& p) {
    wchar_t buf[4096]; DWORD n = GetFullPathNameW(p.c_str(), 4096, buf, nullptr);
    return (n && n < 4096) ? std::wstring(buf) : p;
}

static bool saveFile(const std::wstring& pathIn, std::wstring& err) {
    std::wstring path = fullPath(pathIn);
    std::wstring tmp = path + L".ggtext~";
    if (!writeDocTo(tmp, err)) return false;
    bool sameMapped = D.src.mapped && lstrcmpiW(fullPath(g_path).c_str(), path.c_str()) == 0;
    u64 keepCaret = g_caret, keepTop = g_top;
    if (sameMapped) { stopIndex(); D.src.close(); }
    bool exists = GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
    BOOL ok = exists ? ReplaceFileW(path.c_str(), tmp.c_str(), nullptr, REPLACEFILE_IGNORE_MERGE_ERRORS, nullptr, nullptr) : FALSE;
    if (!ok) ok = MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED);
    if (!ok) {
        err = lastErrText();
        if (sameMapped) {
            // the edits pointed into the old mapping: carry on from the temp copy so nothing is lost
            std::wstring e2; std::wstring keep = g_path;
            if (loadFile(tmp, e2)) { g_path = keep; g_metaDirty = true; }
            err += L"\n\nYour text was kept in:\n" + tmp;
        } else DeleteFileW(tmp.c_str());
        return false;
    }
    bool reload = sameMapped || g_eolConvert;
    g_path = path;
    if (reload) {
        Enc e = g_enc; g_caret = keepCaret; g_top = keepTop;
        std::wstring e2;
        if (!loadFile(path, e2, true)) { err = e2; newDoc(); return false; }
        g_enc = e;
    } else {
        g_savedState = g_state; g_metaDirty = false;
        g_fileKnown = statFile(path, g_fileTime, g_fileSize);
        if (!g_selftest) addRecent(path);
    }
    setMsg(L"Saved");
    refresh();
    return true;
}

// ============================================================================
// Search
// ============================================================================
static void lowerAscii(std::string& s) { for (auto& c : s) if (c >= 'A' && c <= 'Z') c += 32; }

// Calls fn(pos) for each non-overlapping match starting in [from, to) that ends by `to`.
static void scanMatches(const std::string& pat, bool mc, u64 from, u64 to, const std::function<bool(u64)>& fn) {
    size_t m = pat.size(); if (!m || to < from || to - from < m) return;
    std::string p = pat; if (!mc) lowerAscii(p);
    std::boyer_moore_horspool_searcher<std::string::const_iterator> srch(p.cbegin(), p.cend());
    const u64 CH = 8u << 20; std::string buf; u64 pos = from, minNext = from;
    while (pos + m <= to) {
        u64 n = std::min<u64>(CH, to - pos), rd = std::min<u64>(n + m - 1, to - pos);
        D.read(pos, rd, buf); if (!mc) lowerAscii(buf);
        auto it = buf.cbegin();
        while (it != buf.cend()) {
            auto r = std::search(it, buf.cend(), srch);
            if (r == buf.cend()) break;
            u64 off = (u64)(r - buf.cbegin());
            if (off >= n) break;
            u64 mp = pos + off;
            if (mp >= minNext) {
                if (!fn(mp)) return;
                minNext = mp + m;
                if (off + m >= buf.size()) break;
                it = buf.cbegin() + (size_t)(off + m);
            } else it = r + 1;
        }
        pos += n;
    }
}
static u64 findFirst(const std::string& pat, bool mc, u64 from, u64 to) {
    u64 found = NPOS; scanMatches(pat, mc, from, to, [&](u64 p) { found = p; return false; }); return found;
}
static u64 findLast(const std::string& pat, bool mc, u64 endLimit) {
    u64 m = pat.size(); u64 hi = endLimit; const u64 CH = 8u << 20;
    while (hi >= m) {
        u64 lo = hi > CH ? hi - CH : 0, found = NPOS;
        scanMatches(pat, mc, lo, hi, [&](u64 p) { found = p; return true; });
        if (found != NPOS) return found;
        if (lo == 0) break;
        hi = lo + m - 1;
    }
    return NPOS;
}

static std::string g_lastPat; static bool g_lastMc = false;
static std::wstring g_findStatus;

static void showMatch(u64 p, u64 len) {
    g_anchor = p; g_caret = p + len; g_wantCol = -1; g_lastKind = K_NONE;
    VIter c; c.at(g_caret);
    if (!caretVisible(c)) ensureVisible(true); else ensureVisible();
    refresh();
}
// inclusive: a match starting at the selection start counts (used while typing in the find box)
static void findNext(bool down, bool inclusive = false, bool quiet = false) {
    if (g_lastPat.empty()) return;
    HCURSOR old = SetCursor(LoadCursor(nullptr, IDC_WAIT));
    u64 sa = std::min(g_caret, g_anchor), sb = std::max(g_caret, g_anchor), m = g_lastPat.size(), p;
    if (down) {
        u64 st = inclusive ? sa : sb;
        p = findFirst(g_lastPat, g_lastMc, st, D.size());
        if (p == NPOS) { p = findFirst(g_lastPat, g_lastMc, 0, std::min(D.size(), st + m - 1)); if (p != NPOS && !quiet) setMsg(L"Wrapped around to the top"); }
    } else {
        p = sa ? findLast(g_lastPat, g_lastMc, std::min(D.size(), sa + m - 1)) : NPOS;
        if (p != NPOS && p >= sa) p = NPOS;
        if (p == NPOS) { p = findLast(g_lastPat, g_lastMc, D.size()); if (p != NPOS && !quiet) setMsg(L"Wrapped around to the bottom"); }
    }
    SetCursor(old);
    if (p == NPOS) {
        g_findStatus = L"No results";
        if (!quiet) { MessageBeep(MB_ICONASTERISK); setMsg(L"Can't find \"" + u8to16(g_lastPat.data(), g_lastPat.size()) + L"\""); }
        refresh();
        return;
    }
    g_findStatus.clear();
    showMatch(p, m);
}
static bool selIsMatch() {
    u64 sa = std::min(g_caret, g_anchor), sb = std::max(g_caret, g_anchor);
    if (sb - sa != g_lastPat.size() || g_lastPat.empty()) return false;
    std::string s; D.read(sa, sb - sa, s);
    std::string p = g_lastPat;
    if (!g_lastMc) { lowerAscii(s); lowerAscii(p); }
    return s == p;
}
static std::string docNewlines(const std::wstring& w);
static void replaceOne(const std::string& rep) {
    if (selIsMatch()) replaceRange(std::min(g_caret, g_anchor), std::max(g_caret, g_anchor), rep, K_OTHER);
    findNext(true);
}
static void replaceAll(const std::string& rep) {
    if (g_lastPat.empty()) return;
    HCURSOR old = SetCursor(LoadCursor(nullptr, IDC_WAIT));
    std::vector<u64> ms;
    scanMatches(g_lastPat, g_lastMc, 0, D.size(), [&](u64 p) { ms.push_back(p); return true; });
    SetCursor(old);
    if (ms.empty()) { MessageBeep(MB_ICONASTERISK); setMsg(L"Can't find \"" + u8to16(g_lastPat.data(), g_lastPat.size()) + L"\""); return; }
    pushUndo(); g_lastKind = K_NONE;
    u64 m = g_lastPat.size(), ro = D.add.size(); D.add += rep;
    Piece rp{ ro, (u64)rep.size(), (i64)countNL(rep.data(), rep.size()), 1 };
    std::vector<Piece> np; np.reserve(ms.size() * 2 + 1); u64 prev = 0;
    auto shift = [&](u64 x) { u64 before = (u64)(std::upper_bound(ms.begin(), ms.end(), x >= m ? x - m : 0) - ms.begin()); if (x < m) before = 0; return x + before * rep.size() - before * m; };
    u64 nc = shift(g_caret), nt = shift(g_top);
    for (u64 p : ms) { D.appendSlice(np, prev, p); if (!rep.empty()) np.push_back(rp); prev = p + m; }
    D.appendSlice(np, prev, D.size());
    D.P.swap(np); D.rebuild();
    g_caret = g_anchor = std::min(nc, D.size()); g_top = std::min(nt, D.size());
    g_state = ++g_stateCounter;
    ensureVisible(); refresh();
    setMsg(L"Replaced " + fmtNum(ms.size()) + (ms.size() == 1 ? L" match" : L" matches"));
}


// ============================================================================
// Clipboard
// ============================================================================
static std::string docNewlines(const std::wstring& w) {
    std::wstring o; o.reserve(w.size());
    const wchar_t* eol = g_crlf ? L"\r\n" : L"\n";
    for (size_t i = 0; i < w.size(); i++) {
        wchar_t c = w[i];
        if (c == L'\r') { if (i + 1 < w.size() && w[i + 1] == L'\n') i++; o += eol; }
        else if (c == L'\n') o += eol;
        else if (c) o += c;
    }
    return u16to8(o.data(), o.size());
}
static void copySel() {
    u64 sa = std::min(g_caret, g_anchor), sb = std::max(g_caret, g_anchor);
    if (sa == sb) return;
    if (sb - sa > (512ull << 20)) { setMsg(L"That selection is too big for the clipboard (over 512 MB)"); return; }
    std::string t; D.read(sa, sb - sa, t);
    std::wstring w = u8to16(t.data(), t.size()), o; o.reserve(w.size() + w.size() / 32 + 1);
    for (size_t i = 0; i < w.size(); i++) { if (w[i] == L'\n' && (i == 0 || w[i - 1] != L'\r')) o += L'\r'; o += w[i]; }
    if (!OpenClipboard(g_hwnd)) return;
    EmptyClipboard();
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, (o.size() + 1) * sizeof(wchar_t));
    if (h) { void* p = GlobalLock(h); memcpy(p, o.c_str(), (o.size() + 1) * sizeof(wchar_t)); GlobalUnlock(h); SetClipboardData(CF_UNICODETEXT, h); }
    CloseClipboard();
}
static void pasteClip() {
    if (!OpenClipboard(g_hwnd)) return;
    HANDLE h = GetClipboardData(CF_UNICODETEXT);
    std::wstring w;
    if (h) { const wchar_t* p = (const wchar_t*)GlobalLock(h); if (p) { w = p; GlobalUnlock(h); } }
    CloseClipboard();
    if (w.empty()) return;
    replaceSel(docNewlines(w), K_OTHER);
}

// ============================================================================
// Small modal input box (Go To Line)
// ============================================================================
static bool g_ibDone = false, g_ibOk = false; static std::wstring g_ibText;
static LRESULT CALLBACK IbProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_COMMAND:
        if (LOWORD(w) == IDOK) { wchar_t b[256] = {}; GetDlgItemTextW(h, 100, b, 256); g_ibText = b; g_ibOk = true; g_ibDone = true; return 0; }
        if (LOWORD(w) == IDCANCEL) { g_ibDone = true; return 0; }
        break;
    case WM_CLOSE: g_ibDone = true; return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
static bool inputBox(const wchar_t* title, const std::wstring& prompt, std::wstring& val) {
    static bool reg = false;
    HINSTANCE hi = GetModuleHandleW(nullptr);
    if (!reg) {
        WNDCLASSW wc = {}; wc.lpfnWndProc = IbProc; wc.hInstance = hi; wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); wc.lpszClassName = L"ggInput"; RegisterClassW(&wc); reg = true;
    }
    int W = S_(340), H = S_(150);
    RECT pr; GetWindowRect(g_hwnd, &pr);
    RECT r = { 0, 0, W, H }; AdjustWindowRect(&r, WS_CAPTION | WS_SYSMENU | WS_POPUP, FALSE);
    int ww = r.right - r.left, wh = r.bottom - r.top;
    HWND dlg = CreateWindowExW(WS_EX_DLGMODALFRAME, L"ggInput", title, WS_CAPTION | WS_SYSMENU | WS_POPUP,
        pr.left + (pr.right - pr.left - ww) / 2, pr.top + (pr.bottom - pr.top - wh) / 3, ww, wh, g_hwnd, nullptr, hi, nullptr);
    HWND st = CreateWindowW(L"STATIC", prompt.c_str(), WS_CHILD | WS_VISIBLE, S_(14), S_(14), W - S_(28), S_(20), dlg, nullptr, hi, nullptr);
    HWND ed = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", val.c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, S_(14), S_(40), W - S_(28), S_(26), dlg, (HMENU)100, hi, nullptr);
    HWND ok = CreateWindowW(L"BUTTON", L"OK", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, W - S_(190), H - S_(46), S_(84), S_(30), dlg, (HMENU)IDOK, hi, nullptr);
    HWND ca = CreateWindowW(L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE | WS_TABSTOP, W - S_(98), H - S_(46), S_(84), S_(30), dlg, (HMENU)IDCANCEL, hi, nullptr);
    for (HWND c : { st, ed, ok, ca }) SendMessageW(c, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
    SendMessageW(ed, EM_SETSEL, 0, -1);
    EnableWindow(g_hwnd, FALSE);
    ShowWindow(dlg, SW_SHOW); SetFocus(ed);
    g_ibDone = g_ibOk = false;
    MSG msg;
    while (!g_ibDone && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(dlg, &msg)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    }
    if (!g_ibDone) PostQuitMessage(0);
    EnableWindow(g_hwnd, TRUE);
    DestroyWindow(dlg);
    SetForegroundWindow(g_hwnd);
    if (g_ibOk) val = g_ibText;
    return g_ibOk;
}

// ============================================================================
// Fonts, theme
// ============================================================================
struct Theme { COLORREF bg, fg, gutBg, gutFg, gutCur, sel, cur, caret, stBg, stFg, stLine, hit, editBg, btnBg, btnDown, btnOn, btnOnFg, border, bad; };
// effects glow, and so do three of the screen looks, which would drown black text in a white page: they get a dark page unless told otherwise
static bool isDark() { return g_set.dark || (g_set.fxPage && (!g_set.fx.empty() || g_set.look == "look:jackpot" || g_set.look == "look:ghosttrail" || g_set.look == "look:broadcast")); }
static Theme theme() {
    if (isDark()) return { RGB(30, 30, 30), RGB(212, 212, 212), RGB(30, 30, 30), RGB(110, 118, 129), RGB(200, 200, 200), RGB(38, 79, 120), RGB(42, 42, 42), RGB(230, 230, 230), RGB(37, 37, 38), RGB(190, 190, 190), RGB(60, 60, 60),
                             RGB(110, 88, 20), RGB(52, 52, 52), RGB(58, 58, 58), RGB(80, 80, 80), RGB(0, 110, 200), RGB(255, 255, 255), RGB(85, 85, 85), RGB(245, 120, 120) };
    return { RGB(255, 255, 255), RGB(30, 30, 30), RGB(247, 247, 247), RGB(160, 160, 160), RGB(60, 60, 60), RGB(173, 214, 255), RGB(242, 246, 252), RGB(0, 0, 0), RGB(240, 240, 240), RGB(60, 60, 60), RGB(218, 218, 218),
             RGB(255, 226, 120), RGB(255, 255, 255), RGB(252, 252, 252), RGB(215, 215, 215), RGB(0, 120, 215), RGB(255, 255, 255), RGB(190, 190, 190), RGB(200, 30, 30) };
}
static HBRUSH brushOf(COLORREF c) {
    static std::vector<std::pair<COLORREF, HBRUSH>> cache;
    for (auto& e : cache) if (e.first == c) return e.second;
    HBRUSH b = CreateSolidBrush(c); cache.push_back({ c, b }); return b;
}

static void barFonts();
static unsigned g_fontEpoch = 0;                    // goes up whenever the font changes
static int wantPx(int zoom) { return snapPx(std::max(4, MulDiv(g_set.fontPt * zoom / 10, g_dpi, 720)), g_fontCells); }
static HFONT makeFace(int px, const wchar_t* face) {
    return CreateFontW(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, g_fontCells ? NONANTIALIASED_QUALITY : CLEARTYPE_QUALITY, g_genRes ? 0 : FIXED_PITCH | FF_MODERN, face);
}
static void makeFonts() {
    if (g_font) DeleteObject(g_font);
    if (g_uiFont) DeleteObject(g_uiFont);
    if (g_fbFont) { DeleteObject(g_fbFont); g_fbFont = nullptr; }
    const std::wstring& face = g_genRes ? g_set.genFace : g_set.face; static std::wstring lastFace = L"Consolas"; const int oldCell = g_cellW;
    if (face != lastFace) { lastFace = face; g_fontCells = face == L"Consolas" ? 0 : pixelCells(face.c_str()); }
    g_fontPx = wantPx(g_zoom); clearAdv(); g_fontEpoch++;
    g_font = makeFace(g_fontPx, face.c_str());
    g_uiFont = CreateFontW(-MulDiv(9, g_dpi, 72), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    HDC dc = GetDC(g_hwnd);
    HGDIOBJ o = SelectObject(dc, g_font);
    TEXTMETRICW tm; GetTextMetricsW(dc, &tm);
    SIZE sz; GetTextExtentPoint32W(dc, L"MMMMMMMMMM", 10, &sz);
    int gap = std::max(1, MulDiv(2, g_dpi, 96) * g_zoom / 100), asc = tm.tmAscent, desc = tm.tmDescent, base = asc, lift = 0, fbAsc = asc;
    g_prop = g_genRes != nullptr || (tm.tmPitchAndFamily & TMPF_FIXED_PITCH) != 0;      // (that flag means the opposite of its name)
    if (g_prop) {
        g_fbFont = CreateFontW(-std::max(4, g_fontPx), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
        SelectObject(dc, g_fbFont); GetTextMetricsW(dc, &tm); GetTextExtentPoint32W(dc, L"MMMMMMMMMM", 10, &sz);
        fbAsc = tm.tmAscent; SelectObject(dc, g_font); int t = 0, b = 0;
        // some fonts claim twice the room they use, or float above their own baseline, so their letters get measured
        if (extent(dc, L"H", t, b) && abs(b) * 10 > g_fontPx) lift = b;
        if (extent(dc, L"HAbdfkl|{(J\x00C5\x00C9", t, b)) asc = t - lift;
        if (extent(dc, L"Hgjpqy|{(,Q\x00C7", t, b)) desc = lift - b;
        asc = std::max(asc, fbAsc); desc = std::max(desc, (int)tm.tmDescent);
    }
    g_cellW = std::max(1, (int)((sz.cx + 5) / 10));
    g_lineH = asc + desc + gap; g_textY = gap / 2 + asc + lift - base; g_fbY = gap / 2 + asc - fbAsc; g_baseY = gap / 2 + asc; g_lift = lift;
    if (g_cellW != oldCell) { g_scrollX = MulDiv(g_scrollX, g_cellW, oldCell); g_maxCol = MulDiv(g_maxCol, g_cellW, oldCell); } g_wantCol = -1;
    SelectObject(dc, g_uiFont); GetTextMetricsW(dc, &tm); g_uiH = tm.tmHeight;
    SelectObject(dc, o); ReleaseDC(g_hwnd, dc);
    barFonts();
}

static void applyDark() {
    if (!g_hwnd) return;
    static HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
    if (dwm) {
        typedef HRESULT(WINAPI* DSWA)(HWND, DWORD, LPCVOID, DWORD);
        DSWA f = (DSWA)GetProcAddress(dwm, "DwmSetWindowAttribute");
        BOOL v = isDark() ? TRUE : FALSE;
        if (f && f(g_hwnd, 20, &v, sizeof(v)) != S_OK) f(g_hwnd, 19, &v, sizeof(v));
    }
    static HMODULE ux = LoadLibraryW(L"uxtheme.dll");
    if (ux) {
        typedef HRESULT(WINAPI* SWT)(HWND, LPCWSTR, LPCWSTR);
        SWT f = (SWT)GetProcAddress(ux, "SetWindowTheme");
        if (f) f(g_hwnd, isDark() ?L"DarkMode_Explorer" : L"Explorer", nullptr);
    }
    SetWindowPos(g_hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    RedrawWindow(g_hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

// ============================================================================
// Painting
// ============================================================================
static HDC g_memDC = nullptr; static HBITMAP g_memBmp = nullptr; static int g_memW = 0, g_memH = 0;
static void fillRect(HDC dc, int l, int t, int r, int b, COLORREF c) {
    RECT rc = { l, t, r, b }; SetBkColor(dc, c); ExtTextOutW(dc, 0, 0, ETO_OPAQUE, &rc, nullptr, 0, nullptr);
}

static std::wstring statusLeft() {
    std::wstring s;
    if (D.known) s = L"Ln " + fmtNum(D.linesBefore(g_caret) + 1); else s = L"Ln \x2026";
    u64 ls = lineStartOf(g_caret);
    if (g_caret - ls <= (4u << 20)) {
        std::string b; D.read(ls, g_caret - ls, b); u64 c = 0;
        for (unsigned char ch : b) if ((ch & 0xC0) != 0x80) c++;
        s += L", Col " + fmtNum(c + 1);
    } else s += L", Byte " + fmtNum(g_caret - ls + 1);
    u64 sa = std::min(g_caret, g_anchor), sb = std::max(g_caret, g_anchor);
    if (sb > sa) {
        if (sb - sa <= (4u << 20)) {
            std::string b; D.read(sa, sb - sa, b); u64 c = 0;
            for (unsigned char ch : b) if ((ch & 0xC0) != 0x80) c++;
            s += L"    " + fmtNum(c) + (c == 1 ? L" character selected" : L" characters selected");
        } else s += L"    " + fmtSize(sb - sa) + L" selected";
    }
    if (!g_msg.empty() && GetTickCount() - g_msgTime < 4000) s += L"    \x2014  " + g_msg;
    return s;
}
static std::wstring statusRight() {
    std::wstring s;
    if (!D.known && D.nblocks) {
        wchar_t b[64]; swprintf(b, 64, L"Counting lines %d%%", (int)(D.prog * 100 / std::max<u64>(1, D.nblocks)));
        s += b; s += L"   |   ";
    } else if (D.known) s += fmtNum(D.lineCount()) + L" lines   |   ";
    s += fmtSize(D.size()) + L"   |   ";
    if (g_zoom != 100) { wchar_t b[16]; swprintf(b, 16, L"%d%%", g_zoom); s += b; s += L"   |   "; }
    s += g_crlf ? L"Windows (CRLF)" : L"Unix (LF)";
    s += L"   |   "; s += encName(g_enc);
    s += L"  ";
    return s;
}

// The page without its text, the text alone (white on black), or just the status bar: effects are put together from
// these. RowText is what one row of the screen says, for the effects that draw the letters themselves.
enum { P_ALL, P_PAGE, P_BASE, P_MASK, P_STATUS };
struct RowText { int y, x; std::vector<wchar_t> ws; std::vector<INT> dx; std::vector<char> fb; };
static void drawRun(HDC dc, int x, int y, const RECT* clip, const wchar_t* ws, const INT* dx, const char* fb, size_t n) {
    for (size_t i = 0; i < n;) {      // letters the font doesn't have come from the fallback font
        size_t j = i + 1; int w = dx[i]; while (j < n && (fb[j] == fb[i])) w += dx[j++];
        SelectObject(dc, fb[i] ? g_fbFont : g_font);
        ExtTextOutW(dc, x, y + (fb[i] ? g_fbY : g_textY), clip ? ETO_CLIPPED : 0, clip, ws + i, (UINT)(j - i), dx + i);
        x += w; i = j;
    }
}
static void paint(HDC hdc, int part = P_ALL, std::vector<RowText>* cap = nullptr) {
    RECT rc; GetClientRect(g_hwnd, &rc);
    int W = rc.right, H = rc.bottom; if (W <= 0 || H <= 0) return;
    int sh = statusH(), bh = barH(), th = std::max(0, H - sh - bh), gw = gutterW(), x0 = textX0(), R = (th + g_lineH - 1) / g_lineH, vc = visW();
    // Back buffer is one row tall: each row (and the status bar) is composed off-screen and
    // blitted, so there's no flicker but no full-window bitmap sitting in memory either.
    int needH = std::max(g_lineH, sh);
    if (!g_memDC) g_memDC = CreateCompatibleDC(hdc);
    if (W > g_memW || needH > g_memH || W < g_memW / 2) {
        g_memW = W; g_memH = needH;
        HBITMAP nb = CreateCompatibleBitmap(hdc, g_memW, g_memH);
        SelectObject(g_memDC, nb);
        if (g_memBmp) DeleteObject(g_memBmp);
        g_memBmp = nb;
    }
    HDC dc = g_memDC; Theme T = theme();
    const bool mask = part == P_MASK, text = part != P_BASE, rowsOn = part != P_STATUS;
    if (mask) { T.bg = T.gutBg = T.sel = T.cur = T.caret = T.hit = RGB(0, 0, 0); T.fg = RGB(255, 255, 255); }
    if (bh && (part == P_ALL || part == P_STATUS)) { fillRect(hdc, 0, th, W, th + bh, T.stBg); fillRect(hdc, 0, th, W, th + 1, T.stLine); }
    SetBkMode(dc, TRANSPARENT);
    if (rowsOn) {

    VIter it; it.at(g_top); g_top = it.a();
    VIter ci; ci.at(g_caret); u64 crow = ci.a();
    u64 sa = std::min(g_caret, g_anchor), sb = std::max(g_caret, g_anchor); bool hasSel = sa != sb;
    bool ln = g_set.lineNums && D.known;
    u64 lineNo = ln ? D.linesBefore(g_top) + 1 : 0;
    static std::string buf; static std::vector<wchar_t> ws; static std::vector<INT> dx; static std::vector<int> colAt; static std::vector<char> fb;
    int maxCol = 0;
    // every match on screen gets highlighted while the find bar is open
    std::vector<u64> hits; u64 hm = g_lastPat.size();
    if (g_bar && hm) {
        VIter v = it; for (int r = 1; r < R && v.next(); r++) {}
        u64 to = std::min(D.size(), v.b() + hm - 1);
        scanMatches(g_lastPat, g_lastMc, g_top, to, [&](u64 p) { hits.push_back(p); return hits.size() < 20000; });
    }
    int r = 0;
    for (; r < R; r++) {
        const int y = 0, ry = r * g_lineH; u64 a = it.a(), b = it.b();
        fillRect(dc, 0, 0, W, g_lineH, T.bg);
        if (gw) fillRect(dc, 0, 0, gw, g_lineH, T.gutBg);
        if (!hasSel && a == crow) fillRect(dc, gw, y, W, y + g_lineH, T.cur);
        if (ln && it.first() && !mask) {
            wchar_t num[32]; swprintf(num, 32, L"%llu", (unsigned long long)lineNo);
            int len = (int)wcslen(num);
            bool curLine = (crow >= a && ci.s.ls == it.s.ls);
            SetTextColor(dc, curLine ? T.gutCur : T.gutFg);
            SelectObject(dc, g_prop ? g_fbFont : g_font);
            ExtTextOutW(dc, gw - (len + 1) * g_cellW, y + (g_prop ? g_fbY : g_textY), 0, nullptr, num, len, nullptr);
        }
        D.read(a, b - a, buf);
        ws.clear(); dx.clear(); fb.clear();
        const unsigned char* s = (const unsigned char*)buf.data(); size_t n = buf.size(), i = 0;
        int col = 0, startCol = -1, c0 = -1, c1 = -1, caretCol = -1, lim = g_scrollX + vc;
        bool needCols = !hits.empty();
        if (needCols) colAt.assign(n + 1, 0);
        while (i < n) {
            u64 p = a + i;
            if (p == g_caret) caretCol = col;
            if (c0 < 0 && p >= sa) c0 = col;
            if (c1 < 0 && p >= sb) c1 = col;
            uint32_t cp; bool bad; int l = dec(s + i, n - i, cp, bad); int w = cwidth(cp, col, bad);
            if (col + w >= g_scrollX && col < lim) {
                if (startCol < 0) startCol = col;
                const int px = w; char f = g_prop && cp != '\t' && advOf(cp) < 0 ? 1 : 0; fb.push_back(f); if (cp >= 0x10000) fb.push_back(f);
                if (cp == '\t') { ws.push_back(L' '); dx.push_back(px); }
                else if (!bad && (cp < 0x20 || cp == 0x7F)) { ws.push_back(cp == 0x7F ? 0x2421 : (wchar_t)(0x2400 + cp)); dx.push_back(px); }
                else if (cp >= 0x10000) { uint32_t v = cp - 0x10000; ws.push_back((wchar_t)(0xD800 + (v >> 10))); ws.push_back((wchar_t)(0xDC00 + (v & 0x3FF))); dx.push_back(px); dx.push_back(0); }
                else { ws.push_back((wchar_t)cp); dx.push_back(px); }
            }
            if (needCols) for (int z = 0; z < l && i + z < n; z++) colAt[i + z] = col;
            col += w; i += l;
        }
        if (needCols) {
            colAt[n] = col;
            for (u64 hp : hits) {
                u64 he = hp + hm;
                if (hp >= b) break;
                if (he <= a) continue;
                u64 s0 = std::max(hp, a) - a, s1 = std::min(he, b) - a;
                int x1 = std::max(gw, x0 + colAt[(size_t)s0] - g_scrollX), x2 = x0 + colAt[(size_t)s1] - g_scrollX;
                if (x2 > x1) fillRect(dc, x1, y, x2, y + g_lineH, T.hit);
            }
        }
        if (a + n == g_caret) caretCol = col;
        if (c0 < 0 && sa <= b) c0 = col;
        if (c1 < 0) c1 = col;
        maxCol = std::max(maxCol, col);
        if (hasSel && sa <= b && sb >= a) {
            bool nlSel = it.lastOfLine() && !it.s.eof && sb > b;
            int e = c1 + (nlSel ? g_cellW : 0);
            if (e > c0) {
                int l = x0 + c0 - g_scrollX, rr = x0 + e - g_scrollX;
                l = std::max(l, gw); if (rr > l) fillRect(dc, l, y, rr, y + g_lineH, T.sel);
            }
        }
        if (!ws.empty() && text) {
            SetTextColor(dc, T.fg);
            RECT clip = { gw, y, W, y + g_lineH };
            drawRun(dc, x0 + startCol - g_scrollX, y, &clip, ws.data(), dx.data(), fb.data(), ws.size());
        }
        if (cap && !ws.empty()) { cap->emplace_back(); RowText& t = cap->back(); t.y = ry; t.x = x0 + startCol - g_scrollX; t.ws = ws; t.dx = dx; t.fb = fb; }
        if (a == crow && caretCol >= 0 && g_focus && g_caretOn && !mask) {
            int x = x0 + caretCol - g_scrollX;
            if (x >= gw) fillRect(dc, x, y, x + std::max(2, S_(2)), y + g_lineH, T.caret);
        }
        BitBlt(hdc, 0, ry, W, std::min(g_lineH, th - ry), dc, 0, 0, SRCCOPY);
        if (!it.next()) { r++; break; }
        if (it.first()) lineNo++;
    }
    // empty space below the last line: plain fills, nothing to flicker
    int ey = r * g_lineH;
    if (ey < th) { fillRect(hdc, 0, ey, W, th, T.bg); if (gw) fillRect(hdc, 0, ey, gw, th, T.gutBg); }
    if (maxCol != g_maxCol) { g_maxCol = maxCol; }
    }
    if (sh && (part == P_ALL || part == P_STATUS)) {
        fillRect(dc, 0, 0, W, sh, T.stBg);
        fillRect(dc, 0, 0, W, 1, T.stLine);
        SelectObject(dc, g_uiFont); SetTextColor(dc, T.stFg);
        RECT r1 = { S_(8), 1, W - S_(8), sh };
        std::wstring L = statusLeft(), Rt = statusRight();
        DrawTextW(dc, Rt.c_str(), (int)Rt.size(), &r1, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        SIZE rsz; GetTextExtentPoint32W(dc, Rt.c_str(), (int)Rt.size(), &rsz);
        RECT r2 = { S_(8), 1, std::max((int)S_(8), (int)(W - S_(24) - rsz.cx)), sh };
        DrawTextW(dc, L.c_str(), (int)L.size(), &r2, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        BitBlt(hdc, 0, th + bh, W, sh, dc, 0, 0, SRCCOPY);
    }
}

// ============================================================================
// Mouse
// ============================================================================
static u64 hitTest(int x, int y) {
    int r = y >= 0 ? y / g_lineH : -1;
    if (y >= textH()) r = rows();
    VIter it; it.at(g_top);
    if (r < 0) { for (int i = 0; i < -r; i++) if (!it.prev()) return 0; }
    else { for (int i = 0; i < r; i++) if (!it.next()) return D.size(); }
    double fx = (double)(x - textX0()) + g_scrollX;
    if (fx < 0) fx = 0;
    return posAtCol(it, fx);
}
static void selectWordAt(u64 p) {
    u64 n = D.size(); if (!n) return;
    if (p >= n) p = n - 1;
    u64 from = p > 4096 ? p - 4096 : 0; std::string b; D.read(from, std::min<u64>(8192, n - from), b);
    size_t i = (size_t)(p - from); if (i >= b.size()) return;
    int c = wclass((unsigned char)b[i]);
    if (c == 3) { setCaret(p, false); return; }
    size_t s = i, e = i + 1;
    if (c == 2) { /* single punctuation char (whole UTF-8 sequence is class 1 anyway) */ }
    else { while (s > 0 && wclass((unsigned char)b[s - 1]) == c) s--; while (e < b.size() && wclass((unsigned char)b[e]) == c) e++; }
    g_anchor = from + s; g_caret = from + e; g_wantCol = -1; g_lastKind = K_NONE; ensureVisible(); refresh();
}
static void selectLineAt(u64 p) {
    u64 a = lineStartOf(p); u64 nl = D.nextNL(p, D.size());
    g_anchor = a; g_caret = nl == NPOS ? D.size() : nl + 1; g_wantCol = -1; g_lastKind = K_NONE; ensureVisible(); refresh();
}

// ============================================================================
// Find bar (bottom of the window, like a browser's)
// ============================================================================
enum { IDB_FEDIT = 1001, IDB_REDIT, IDB_PREV, IDB_NEXT, IDB_CASE, IDB_COUNT, IDB_CLOSE, IDB_REPL, IDB_REPLALL, IDB_FLABEL, IDB_RLABEL };
static HWND g_fEdit = nullptr, g_rEdit, g_bPrev, g_bNext, g_bCase, g_count, g_bClose, g_bRepl, g_bReplAll, g_fLabel, g_rLabel;
static WNDPROC g_editOrig = nullptr;
static bool g_caseOn = false, g_countBad = false;
static std::vector<u64> g_ms; static std::string g_msPat; static bool g_msMc = false; static u64 g_msState = NPOS;

static bool onKey(WPARAM vk);
static std::wstring editText(HWND e) {
    int n = GetWindowTextLengthW(e); std::wstring s(n, 0);
    if (n) GetWindowTextW(e, &s[0], n + 1);
    return s;
}
static void readPattern() {
    std::wstring w = editText(g_fEdit);
    g_lastPat = u16to8(w.data(), w.size()); g_lastMc = g_caseOn;
}

static void updateCount() {
    if (!g_fEdit || !g_bar) return;
    std::wstring t; bool bad = false;
    if (!g_lastPat.empty()) {
        if (D.size() <= SMALL_FILE) {
            if (g_msPat != g_lastPat || g_msMc != g_lastMc || g_msState != g_state) {
                g_ms.clear();
                scanMatches(g_lastPat, g_lastMc, 0, D.size(), [&](u64 p) { g_ms.push_back(p); return true; });
                g_msPat = g_lastPat; g_msMc = g_lastMc; g_msState = g_state;
            }
            u64 sa = std::min(g_caret, g_anchor), sb = std::max(g_caret, g_anchor);
            auto it = std::lower_bound(g_ms.begin(), g_ms.end(), sa);
            if (g_ms.empty()) { t = L"No results"; bad = true; }
            else if (it != g_ms.end() && *it == sa && sb - sa == g_lastPat.size()) t = fmtNum(it - g_ms.begin() + 1) + L" of " + fmtNum(g_ms.size());
            else t = fmtNum(g_ms.size()) + (g_ms.size() == 1 ? L" match" : L" matches");
        } else { t = g_findStatus; bad = t == L"No results"; }
    }
    static std::wstring last;
    if (t != last || bad != g_countBad) { last = t; g_countBad = bad; SetWindowTextW(g_count, t.c_str()); InvalidateRect(g_count, nullptr, TRUE); }
}

static void layoutBar() {
    if (!g_fEdit) return;
    int show1 = g_bar >= 1 ? SW_SHOWNA : SW_HIDE, show2 = g_bar >= 2 ? SW_SHOWNA : SW_HIDE;
    for (HWND c : { g_fLabel, g_fEdit, g_bPrev, g_bNext, g_bCase, g_count, g_bClose }) ShowWindow(c, show1);
    for (HWND c : { g_rLabel, g_rEdit, g_bRepl, g_bReplAll }) ShowWindow(c, show2);
    if (!g_bar) return;
    int W = g_clientW, rh = barRowH(), eh = g_uiH + S_(8), bw = S_(30), gap = S_(4), lw = S_(60);
    int fixed = S_(8) + lw + gap + bw * 2 + gap + S_(34) + S_(10) + S_(110) + bw + S_(16);
    int ew = std::max((int)S_(120), std::min((int)S_(380), W - fixed));
    int x = S_(8), y = textH() + (rh - eh) / 2;
    MoveWindow(g_fLabel, x, y, lw, eh, TRUE); x += lw;
    MoveWindow(g_fEdit, x, y, ew, eh, TRUE); x += ew + gap;
    MoveWindow(g_bPrev, x, y, bw, eh, TRUE); x += bw;
    MoveWindow(g_bNext, x, y, bw, eh, TRUE); x += bw + gap;
    MoveWindow(g_bCase, x, y, S_(34), eh, TRUE); x += S_(34) + S_(10);
    MoveWindow(g_count, x, y, std::max(0, W - x - bw - S_(16)), eh, TRUE);
    MoveWindow(g_bClose, W - S_(8) - bw, y, bw, eh, TRUE);
    if (g_bar >= 2) {
        y += rh; x = S_(8);
        MoveWindow(g_rLabel, x, y, lw, eh, TRUE); x += lw;
        MoveWindow(g_rEdit, x, y, ew, eh, TRUE); x += ew + gap;
        MoveWindow(g_bRepl, x, y, S_(80), eh, TRUE); x += S_(80) + gap;
        MoveWindow(g_bReplAll, x, y, S_(96), eh, TRUE);
    }
}

static void onFindChanged() {
    readPattern();
    if (g_lastPat.empty()) { g_findStatus.clear(); refresh(); return; }
    if (D.size() > SMALL_FILE) { g_findStatus = L"Press Enter to search"; refresh(); return; }
    findNext(true, true, true);   // live: grow the match in place as you type
}
static void barFind(bool down) {
    readPattern();
    if (g_lastPat.empty()) return;
    findNext(down);
}
static std::string replText() { std::wstring w = editText(g_rEdit); return docNewlines(w); }
static void barReplace() { readPattern(); if (!g_lastPat.empty()) replaceOne(replText()); }
static void barReplaceAll() { readPattern(); if (!g_lastPat.empty()) replaceAll(replText()); }

static void createBar();
static void openBar(int mode) {
    if (!g_fEdit) { createBar(); barFonts(); }   // made on first use: saves comctl32 + 11 windows at startup
    if (!g_fEdit) return;
    g_bar = mode;
    layoutBar();
    u64 sa = std::min(g_caret, g_anchor), sb = std::max(g_caret, g_anchor);
    if (sb > sa && sb - sa < 300) {
        std::string s; D.read(sa, sb - sa, s);
        if (s.find('\n') == std::string::npos && s.find('\r') == std::string::npos) {
            std::wstring w = u8to16(s.data(), s.size());
            if (w != editText(g_fEdit)) SetWindowTextW(g_fEdit, w.c_str());
        }
    }
    readPattern();
    clampTop(); ensureVisible(); refresh();
    SetFocus(g_fEdit); SendMessageW(g_fEdit, EM_SETSEL, 0, -1);
}
static void closeBar() {
    if (!g_bar) return;
    g_bar = 0; layoutBar();
    SetFocus(g_hwnd);
    clampTop(); refresh();
}

static LRESULT CALLBACK EditSub(HWND h, UINT m, WPARAM w, LPARAM l) {
    bool ctrl = GetKeyState(VK_CONTROL) < 0, shift = GetKeyState(VK_SHIFT) < 0;
    if (m == WM_KEYDOWN) {
        switch (w) {
        case VK_RETURN:
            if (h == g_rEdit && !shift) barReplace(); else barFind(!shift);
            return 0;
        case VK_ESCAPE: closeBar(); return 0;
        case VK_F3: barFind(!shift); return 0;
        case VK_TAB: {
            HWND to = (h == g_fEdit && g_bar >= 2) ? g_rEdit : g_fEdit;
            SetFocus(to); SendMessageW(to, EM_SETSEL, 0, -1); return 0;
        }
        }
        if (ctrl) {
            if (w == 'A') { SendMessageW(h, EM_SETSEL, 0, -1); return 0; }
            if (w == 'F' || w == 'H' || w == 'S' || w == 'O' || w == 'N' || w == 'G') { onKey(w); return 0; }
        }
    }
    // swallow control chars (Enter, Esc, Tab, Ctrl+letters) so the edit box doesn't beep; keep Backspace and Ctrl+C/V/X/Z
    if (m == WM_CHAR && (w == 0x7F || (w < 0x20 && w != 8 && w != 3 && w != 22 && w != 24 && w != 26) || (w == 8 && ctrl))) return 0;
    return CallWindowProcW(g_editOrig, h, m, w, l);
}

static void createBar() {
    HINSTANCE hi = GetModuleHandleW(nullptr);
    auto mk = [&](const wchar_t* cls, const wchar_t* txt, DWORD st, int id) {
        return CreateWindowExW(0, cls, txt, WS_CHILD | st, 0, 0, 10, 10, g_hwnd, (HMENU)(INT_PTR)id, hi, nullptr);
    };
    g_fLabel = mk(L"STATIC", L"Find", SS_LEFT | SS_CENTERIMAGE, IDB_FLABEL);
    g_rLabel = mk(L"STATIC", L"Replace", SS_LEFT | SS_CENTERIMAGE, IDB_RLABEL);
    g_fEdit = mk(L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, IDB_FEDIT);
    g_rEdit = mk(L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, IDB_REDIT);
    g_bPrev = mk(L"BUTTON", L"\x2191", BS_OWNERDRAW, IDB_PREV);
    g_bNext = mk(L"BUTTON", L"\x2193", BS_OWNERDRAW, IDB_NEXT);
    g_bCase = mk(L"BUTTON", L"Aa", BS_OWNERDRAW, IDB_CASE);
    g_count = mk(L"STATIC", L"", SS_LEFT | SS_CENTERIMAGE | SS_ENDELLIPSIS, IDB_COUNT);
    g_bClose = mk(L"BUTTON", L"\x00D7", BS_OWNERDRAW, IDB_CLOSE);
    g_bRepl = mk(L"BUTTON", L"Replace", BS_OWNERDRAW, IDB_REPL);
    g_bReplAll = mk(L"BUTTON", L"Replace all", BS_OWNERDRAW, IDB_REPLALL);
    g_editOrig = (WNDPROC)SetWindowLongPtrW(g_fEdit, GWLP_WNDPROC, (LONG_PTR)EditSub);
    SetWindowLongPtrW(g_rEdit, GWLP_WNDPROC, (LONG_PTR)EditSub);
}
static void barFonts() {
    if (!g_fEdit) return;
    for (HWND c : { g_fLabel, g_rLabel, g_fEdit, g_rEdit, g_bPrev, g_bNext, g_bCase, g_count, g_bClose, g_bRepl, g_bReplAll })
        SendMessageW(c, WM_SETFONT, (WPARAM)g_uiFont, FALSE);
    for (HWND e : { g_fEdit, g_rEdit }) SendMessageW(e, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(S_(4), S_(4)));
    layoutBar();
}
static void barCommand(int id, int code) {
    switch (id) {
    case IDB_FEDIT: if (code == EN_CHANGE) onFindChanged(); return;
    case IDB_PREV: barFind(false); SetFocus(g_fEdit); return;
    case IDB_NEXT: barFind(true); SetFocus(g_fEdit); return;
    case IDB_CASE: g_caseOn = !g_caseOn; InvalidateRect(g_bCase, nullptr, FALSE); onFindChanged(); SetFocus(g_fEdit); return;
    case IDB_CLOSE: closeBar(); return;
    case IDB_REPL: barReplace(); SetFocus(g_rEdit); return;
    case IDB_REPLALL: barReplaceAll(); SetFocus(g_rEdit); return;
    }
}
static void drawBarButton(DRAWITEMSTRUCT* d) {
    Theme T = theme();
    bool on = d->CtlID == IDB_CASE && g_caseOn, pressed = (d->itemState & ODS_SELECTED) != 0;
    RECT r = d->rcItem;
    COLORREF bg = on ? T.btnOn : pressed ? T.btnDown : T.btnBg;
    if (d->CtlID == IDB_CLOSE && !pressed) bg = T.stBg;
    fillRect(d->hDC, r.left, r.top, r.right, r.bottom, bg);
    if (d->CtlID != IDB_CLOSE) FrameRect(d->hDC, &r, brushOf(on ? T.btnOn : T.border));
    wchar_t txt[64]; GetWindowTextW(d->hwndItem, txt, 64);
    SetBkMode(d->hDC, TRANSPARENT); SetTextColor(d->hDC, on ? T.btnOnFg : T.fg);
    HGDIOBJ o = SelectObject(d->hDC, g_uiFont);
    DrawTextW(d->hDC, txt, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(d->hDC, o);
}

// ============================================================================
// Commands
// ============================================================================
enum {
    ID_NEW = 100, ID_NEWWIN, ID_OPEN, ID_SAVE, ID_SAVEAS, ID_RELOAD, ID_EXIT,
    ID_UNDO = 200, ID_REDO, ID_CUT, ID_COPY, ID_PASTE, ID_DELETE, ID_SELALL, ID_FIND, ID_FINDNEXT, ID_FINDPREV, ID_REPLACE, ID_GOTO, ID_TIMEDATE,
    ID_WRAP = 300, ID_LINENUMS, ID_STATUS, ID_DARK, ID_FONT, ID_ZOOMIN, ID_ZOOMOUT, ID_ZOOMRESET, ID_TAB2, ID_TAB4, ID_TAB8,
    ID_ENC_UTF8 = 400, ID_ENC_UTF8BOM, ID_ENC_UTF16LE, ID_ENC_UTF16BE, ID_ENC_ANSI, ID_EOL_CRLF, ID_EOL_LF,
    ID_ABOUT = 500, ID_RECENT0 = 900, ID_RECENTCLEAR = 950
};
static HMENU g_menu = nullptr, g_recentMenu = nullptr;

static bool saveAs();
static bool save() {
    if (g_path.empty()) return saveAs();
    std::wstring err;
    if (!saveFile(g_path, err)) { MessageBoxW(g_hwnd, (L"Couldn't save " + g_path + L"\n\n" + err).c_str(), APPNAME, MB_ICONERROR); return false; }
    return true;
}
static bool saveAs() {
    wchar_t buf[4096] = {};
    if (!g_path.empty()) wcsncpy(buf, g_path.c_str(), 4095); else wcscpy(buf, L"Untitled.txt");
    OPENFILENAMEW of = { sizeof(of) };
    of.hwndOwner = g_hwnd; of.lpstrFilter = L"Text files (*.txt)\0*.txt\0All files (*.*)\0*.*\0";
    of.lpstrFile = buf; of.nMaxFile = 4096; of.lpstrDefExt = L"txt";
    of.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOREADONLYRETURN | OFN_EXPLORER;
    auto pGetSaveFileNameW = LAZY(L"comdlg32.dll", GetSaveFileNameW);
    if (!pGetSaveFileNameW || !pGetSaveFileNameW(&of)) return false;
    std::wstring err;
    if (!saveFile(buf, err)) { MessageBoxW(g_hwnd, (std::wstring(L"Couldn't save ") + buf + L"\n\n" + err).c_str(), APPNAME, MB_ICONERROR); return false; }
    return true;
}
static bool confirmDiscard() {
    if (!modified()) return true;
    std::wstring q = L"Do you want to save changes to " + fileName() + L"?";
    int r = MessageBoxW(g_hwnd, q.c_str(), APPNAME, MB_YESNOCANCEL | MB_ICONWARNING);
    if (r == IDCANCEL) return false;
    if (r == IDYES) return save();
    return true;
}
static void openPath(const std::wstring& p) {
    std::wstring err;
    HCURSOR old = SetCursor(LoadCursor(nullptr, IDC_WAIT));
    bool ok = loadFile(fullPath(p), err);
    SetCursor(old);
    if (!ok) MessageBoxW(g_hwnd, (L"Couldn't open " + p + L"\n\n" + err).c_str(), APPNAME, MB_ICONERROR);
}
static void openDialog() {
    if (!confirmDiscard()) return;
    wchar_t buf[4096] = {};
    OPENFILENAMEW of = { sizeof(of) };
    of.hwndOwner = g_hwnd; of.lpstrFilter = L"All files (*.*)\0*.*\0Text files (*.txt)\0*.txt\0";
    of.lpstrFile = buf; of.nMaxFile = 4096;
    of.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_EXPLORER;
    auto pGetOpenFileNameW = LAZY(L"comdlg32.dll", GetOpenFileNameW);
    if (!pGetOpenFileNameW || !pGetOpenFileNameW(&of)) return;
    openPath(buf);
}
static void reloadFromDisk(bool ask) {
    if (g_path.empty()) return;
    if (ask && modified()) {
        if (MessageBoxW(g_hwnd, (fileName() + L" has unsaved changes. Reload it from disk and lose them?").c_str(), APPNAME, MB_YESNO | MB_ICONWARNING) != IDYES) return;
    }
    std::wstring err;
    if (!loadFile(g_path, err, true)) MessageBoxW(g_hwnd, (L"Couldn't reload " + g_path + L"\n\n" + err).c_str(), APPNAME, MB_ICONERROR);
}
static void checkExternalChange() {
    if (g_path.empty() || !g_fileKnown) return;
    FILETIME ft; u64 sz;
    if (!statFile(g_path, ft, sz)) return;
    if (CompareFileTime(&ft, &g_fileTime) == 0 && sz == g_fileSize) return;
    g_fileTime = ft; g_fileSize = sz;
    if (!modified()) { reloadFromDisk(false); setMsg(L"Reloaded, the file changed on disk"); return; }
    if (MessageBoxW(g_hwnd, (fileName() + L" was changed by another program.\n\nReload it and lose your changes?").c_str(), APPNAME, MB_YESNO | MB_ICONWARNING) == IDYES)
        reloadFromDisk(false);
}
static void gotoLine() {
    if (!D.known) { setMsg(L"Still counting lines, try again in a moment"); return; }
    u64 total = D.lineCount();
    std::wstring v = fmtNum(D.linesBefore(g_caret) + 1);
    v.erase(std::remove(v.begin(), v.end(), L','), v.end());
    if (!inputBox(L"Go To Line", L"Line number (1 - " + fmtNum(total) + L"):", v)) return;
    u64 L = 0; bool any = false;
    for (wchar_t c : v) if (c >= L'0' && c <= L'9') { L = L * 10 + (c - L'0'); any = true; if (L > total) break; }
    if (!any) return;
    L = std::max<u64>(1, std::min(L, total));
    g_caret = g_anchor = D.lineStart(L - 1); g_wantCol = -1; g_lastKind = K_NONE;
    VIter c; c.at(g_caret);
    ensureVisible(!caretVisible(c)); refresh();
}
static void insertTimeDate() {
    wchar_t t[64] = {}, d[64] = {};
    GetTimeFormatW(LOCALE_USER_DEFAULT, TIME_NOSECONDS, nullptr, nullptr, t, 64);
    GetDateFormatW(LOCALE_USER_DEFAULT, DATE_SHORTDATE, nullptr, nullptr, d, 64);
    std::wstring s = std::wstring(t) + L" " + d;
    replaceSel(u16to8(s.data(), s.size()), K_OTHER);
}
static void setZoom(int z) {
    z = std::max(30, std::min(500, z)); int d = z > g_zoom ? 10 : -10;
    if (z != 100) while (z + d >= 30 && z + d <= 500 && wantPx(z) == g_fontPx) z += d;      // pixel fonts grow in big steps: go on until something changes
    if (z == g_zoom) return;
    g_zoom = z; makeFonts(); clampTop(); ensureVisible(); refresh();
}
#include "picker.h"
#include "fx.h"
static void setEnc(Enc e) { if (g_enc != e) { g_enc = e; g_metaDirty = true; refresh(); } }
static void setEol(bool crlf) { if (g_crlf != crlf || !g_eolConvert) { g_crlf = crlf; g_eolConvert = true; g_metaDirty = true; refresh(); setMsg(crlf ? L"Line endings will be saved as Windows (CRLF)" : L"Line endings will be saved as Unix (LF)"); } }
static void toggleWrap() {
    g_set.wrap = !g_set.wrap; g_scrollX = 0;
    ShowScrollBar(g_hwnd, SB_HORZ, !g_set.wrap);
    clampTop(); ensureVisible(); refresh(); saveSettings();
}

static void about() {
    MessageBoxW(g_hwnd,
        L"ggtext - a plain text editor that opens huge files instantly.\n\n"
        L"Ctrl+N  New            Ctrl+O  Open           Ctrl+S  Save\n"
        L"Ctrl+Shift+S  Save As       Ctrl+Shift+N  New window\n"
        L"Ctrl+Z  Undo           Ctrl+Y  Redo           Ctrl+A  Select all\n"
        L"Ctrl+F  Find           F3 / Shift+F3  Find next / previous\n"
        L"Ctrl+H  Replace        Ctrl+G  Go to line     F5  Time/date\n"
        L"Ctrl+Plus / Minus / 0, or Ctrl+wheel: zoom\n"
        L"Alt+Z  Word wrap      Ctrl+Up/Down  scroll without moving\n\n"
        L"Double-click selects a word, triple-click a line.\n"
        L"Drop a file on the window to open it.\n\n"
        L"View > Font has every font from the other projects, and the Effects menu\n"
        L"has their effects. Effects only change how the page looks, never the file.",
        L"About ggtext", MB_ICONINFORMATION);
}

static void command(int id) {
    if (fxCommand(id)) return;
    switch (id) {
    case ID_NEW: if (confirmDiscard()) newDoc(); break;
    case ID_NEWWIN: {
        wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH);
        STARTUPINFOW si = { sizeof(si) }; PROCESS_INFORMATION pi;
        std::wstring cmd = L"\"" + std::wstring(exe) + L"\"";
        if (CreateProcessW(exe, &cmd[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) { CloseHandle(pi.hProcess); CloseHandle(pi.hThread); }
        break;
    }
    case ID_OPEN: openDialog(); break;
    case ID_SAVE: save(); break;
    case ID_SAVEAS: saveAs(); break;
    case ID_RELOAD: reloadFromDisk(true); break;
    case ID_EXIT: PostMessageW(g_hwnd, WM_CLOSE, 0, 0); break;
    case ID_UNDO: doUndo(); break;
    case ID_REDO: doRedo(); break;
    case ID_CUT: if (g_caret != g_anchor) { copySel(); replaceSel("", K_OTHER); } break;
    case ID_COPY: copySel(); break;
    case ID_PASTE: pasteClip(); break;
    case ID_DELETE: if (g_caret != g_anchor) replaceSel("", K_OTHER); else if (g_caret < D.size()) replaceRange(g_caret, nextPos(g_caret), "", K_DEL); break;
    case ID_SELALL: g_anchor = 0; g_caret = D.size(); g_lastKind = K_NONE; refresh(); break;
    case ID_FIND: openBar(1); break;
    case ID_REPLACE: openBar(2); break;
    case ID_FINDNEXT: case ID_FINDPREV:
        if (g_lastPat.empty()) openBar(1); else findNext(id == ID_FINDNEXT);
        break;
    case ID_GOTO: gotoLine(); break;
    case ID_TIMEDATE: insertTimeDate(); break;
    case ID_WRAP: toggleWrap(); break;
    case ID_LINENUMS: g_set.lineNums = !g_set.lineNums; ensureVisible(); refresh(); saveSettings(); break;
    case ID_STATUS: g_set.status = !g_set.status; clampTop(); ensureVisible(); refresh(); saveSettings(); break;
    case ID_DARK: g_set.dark = !g_set.dark; applyDark(); refresh(); saveSettings(); break;
    case ID_FONT: chooseFont(); break;
    case ID_ZOOMIN: setZoom(g_zoom + 10); break;
    case ID_ZOOMOUT: setZoom(g_zoom - 10); break;
    case ID_ZOOMRESET: setZoom(100); break;
    case ID_TAB2: case ID_TAB4: case ID_TAB8:
        g_set.tab = id == ID_TAB2 ? 2 : id == ID_TAB4 ? 4 : 8; g_tab = g_set.tab; clampTop(); ensureVisible(); refresh(); saveSettings(); break;
    case ID_ENC_UTF8: setEnc(E_UTF8); break;
    case ID_ENC_UTF8BOM: setEnc(E_UTF8BOM); break;
    case ID_ENC_UTF16LE: setEnc(E_UTF16LE); break;
    case ID_ENC_UTF16BE: setEnc(E_UTF16BE); break;
    case ID_ENC_ANSI: setEnc(E_ANSI); break;
    case ID_EOL_CRLF: setEol(true); break;
    case ID_EOL_LF: setEol(false); break;
    case ID_ABOUT: about(); break;
    case ID_RECENTCLEAR: g_set.recent.clear(); saveSettings(); break;
    default:
        if (id >= ID_RECENT0 && id < ID_RECENT0 + 10) {
            size_t i = id - ID_RECENT0;
            if (i < g_set.recent.size() && confirmDiscard()) { std::wstring p = g_set.recent[i]; openPath(p); }
        }
    }
}

static void buildMenu() {
    HMENU m = CreateMenu();
    HMENU f = CreatePopupMenu(), e = CreatePopupMenu(), v = CreatePopupMenu(), en = CreatePopupMenu(), h = CreatePopupMenu(), tabs = CreatePopupMenu();
    g_recentMenu = CreatePopupMenu();
    AppendMenuW(f, MF_STRING, ID_NEW, L"&New\tCtrl+N");
    AppendMenuW(f, MF_STRING, ID_NEWWIN, L"New &Window\tCtrl+Shift+N");
    AppendMenuW(f, MF_STRING, ID_OPEN, L"&Open...\tCtrl+O");
    AppendMenuW(f, MF_POPUP, (UINT_PTR)g_recentMenu, L"Open &Recent");
    AppendMenuW(f, MF_STRING, ID_RELOAD, L"Re&load from Disk");
    AppendMenuW(f, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(f, MF_STRING, ID_SAVE, L"&Save\tCtrl+S");
    AppendMenuW(f, MF_STRING, ID_SAVEAS, L"Save &As...\tCtrl+Shift+S");
    AppendMenuW(f, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(f, MF_STRING, ID_EXIT, L"E&xit");
    AppendMenuW(e, MF_STRING, ID_UNDO, L"&Undo\tCtrl+Z");
    AppendMenuW(e, MF_STRING, ID_REDO, L"&Redo\tCtrl+Y");
    AppendMenuW(e, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(e, MF_STRING, ID_CUT, L"Cu&t\tCtrl+X");
    AppendMenuW(e, MF_STRING, ID_COPY, L"&Copy\tCtrl+C");
    AppendMenuW(e, MF_STRING, ID_PASTE, L"&Paste\tCtrl+V");
    AppendMenuW(e, MF_STRING, ID_DELETE, L"De&lete\tDel");
    AppendMenuW(e, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(e, MF_STRING, ID_FIND, L"&Find...\tCtrl+F");
    AppendMenuW(e, MF_STRING, ID_FINDNEXT, L"Find &Next\tF3");
    AppendMenuW(e, MF_STRING, ID_FINDPREV, L"Find Pre&vious\tShift+F3");
    AppendMenuW(e, MF_STRING, ID_REPLACE, L"R&eplace...\tCtrl+H");
    AppendMenuW(e, MF_STRING, ID_GOTO, L"&Go To Line...\tCtrl+G");
    AppendMenuW(e, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(e, MF_STRING, ID_SELALL, L"Select &All\tCtrl+A");
    AppendMenuW(e, MF_STRING, ID_TIMEDATE, L"Time/&Date\tF5");
    AppendMenuW(tabs, MF_STRING, ID_TAB2, L"2"); AppendMenuW(tabs, MF_STRING, ID_TAB4, L"4"); AppendMenuW(tabs, MF_STRING, ID_TAB8, L"8");
    AppendMenuW(v, MF_STRING, ID_WRAP, L"&Word Wrap\tAlt+Z");
    AppendMenuW(v, MF_STRING, ID_LINENUMS, L"&Line Numbers");
    AppendMenuW(v, MF_STRING, ID_STATUS, L"&Status Bar");
    AppendMenuW(v, MF_STRING, ID_DARK, L"&Dark Mode");
    AppendMenuW(v, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(v, MF_STRING, ID_FONT, L"&Fonts...");
    AppendMenuW(v, MF_POPUP, (UINT_PTR)tabs, L"&Tab Width");
    AppendMenuW(v, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(v, MF_STRING, ID_ZOOMIN, L"Zoom &In\tCtrl+Plus");
    AppendMenuW(v, MF_STRING, ID_ZOOMOUT, L"Zoom &Out\tCtrl+Minus");
    AppendMenuW(v, MF_STRING, ID_ZOOMRESET, L"&Reset Zoom\tCtrl+0");
    AppendMenuW(en, MF_STRING, ID_ENC_UTF8, L"UTF-8");
    AppendMenuW(en, MF_STRING, ID_ENC_UTF8BOM, L"UTF-8 with BOM");
    AppendMenuW(en, MF_STRING, ID_ENC_UTF16LE, L"UTF-16 LE");
    AppendMenuW(en, MF_STRING, ID_ENC_UTF16BE, L"UTF-16 BE");
    AppendMenuW(en, MF_STRING, ID_ENC_ANSI, L"ANSI (system code page)");
    AppendMenuW(en, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(en, MF_STRING, ID_EOL_CRLF, L"Windows line endings (CRLF)");
    AppendMenuW(en, MF_STRING, ID_EOL_LF, L"Unix line endings (LF)");
    AppendMenuW(h, MF_STRING, ID_ABOUT, L"&Shortcuts and About");
    AppendMenuW(m, MF_POPUP, (UINT_PTR)f, L"&File");
    AppendMenuW(m, MF_POPUP, (UINT_PTR)e, L"&Edit");
    AppendMenuW(m, MF_POPUP, (UINT_PTR)v, L"&View");
    g_fxMenu = CreatePopupMenu(); AppendMenuW(g_fxMenu, MF_STRING, ID_FXOFF, L"&Off");      // the rest is added when it's first opened
    AppendMenuW(m, MF_POPUP, (UINT_PTR)g_fxMenu, L"Effec&ts");
    AppendMenuW(m, MF_POPUP, (UINT_PTR)en, L"E&ncoding");
    AppendMenuW(m, MF_POPUP, (UINT_PTR)h, L"&Help");
    g_menu = m;
}

static void initMenu(HMENU m) {
    if (m == g_fxMenu) { fxMenuOpen(); return; }
    if (m == g_recentMenu) {
        while (GetMenuItemCount(m) > 0) DeleteMenu(m, 0, MF_BYPOSITION);
        for (size_t i = 0; i < g_set.recent.size(); i++) {
            std::wstring s = (i < 9 ? L"&" : L"") + std::to_wstring(i + 1) + L"  " + g_set.recent[i];
            std::wstring esc; for (size_t k = 0; k < s.size(); k++) { if (s[k] == L'&' && k > 0) esc += L'&'; esc += s[k]; }
            AppendMenuW(m, MF_STRING, ID_RECENT0 + i, esc.c_str());
        }
        if (g_set.recent.empty()) AppendMenuW(m, MF_STRING | MF_GRAYED, 0, L"(none yet)");
        else { AppendMenuW(m, MF_SEPARATOR, 0, nullptr); AppendMenuW(m, MF_STRING, ID_RECENTCLEAR, L"Clear List"); }
        return;
    }
    auto chk = [&](int id, bool on) { CheckMenuItem(m, id, MF_BYCOMMAND | (on ? MF_CHECKED : MF_UNCHECKED)); };
    auto ena = [&](int id, bool on) { EnableMenuItem(m, id, MF_BYCOMMAND | (on ? MF_ENABLED : MF_GRAYED)); };
    bool sel = g_caret != g_anchor;
    chk(ID_WRAP, g_set.wrap); chk(ID_LINENUMS, g_set.lineNums); chk(ID_STATUS, g_set.status); chk(ID_DARK, g_set.dark);
    chk(ID_TAB2, g_set.tab == 2); chk(ID_TAB4, g_set.tab == 4); chk(ID_TAB8, g_set.tab == 8);
    chk(ID_ENC_UTF8, g_enc == E_UTF8); chk(ID_ENC_UTF8BOM, g_enc == E_UTF8BOM); chk(ID_ENC_UTF16LE, g_enc == E_UTF16LE);
    chk(ID_ENC_UTF16BE, g_enc == E_UTF16BE); chk(ID_ENC_ANSI, g_enc == E_ANSI);
    chk(ID_EOL_CRLF, g_crlf); chk(ID_EOL_LF, !g_crlf);
    ena(ID_UNDO, !g_undo.empty()); ena(ID_REDO, !g_redo.empty());
    ena(ID_CUT, sel); ena(ID_COPY, sel); ena(ID_DELETE, sel || g_caret < D.size());
    ena(ID_PASTE, IsClipboardFormatAvailable(CF_UNICODETEXT) != 0);
    ena(ID_RELOAD, !g_path.empty());
    ena(ID_GOTO, D.known);
}

// ============================================================================
// Keyboard
// ============================================================================
static void vmove(int n, bool shift) {
    VIter it; it.at(g_caret);
    if (g_wantCol < 0) g_wantCol = colOf(it, g_caret);
    u64 p = NPOS;
    for (int i = 0; i < std::abs(n); i++) {
        if (!(n > 0 ? it.next() : it.prev())) { p = n > 0 ? D.size() : 0; break; }
    }
    if (p == NPOS) p = posAtCol(it, g_wantCol);
    setCaret(p, shift, false);
}
static void typeEnter() {
    u64 a = std::min(g_caret, g_anchor);
    u64 ls = lineStartOf(a);
    std::string ind;
    if (a - ls < 4096) {
        std::string b; D.read(ls, a - ls, b);
        for (char c : b) { if (c == ' ' || c == '\t') ind += c; else break; }
    }
    replaceSel(std::string(g_crlf ? "\r\n" : "\n") + ind, K_OTHER);
}

static bool onKey(WPARAM vk) {
    bool ctrl = GetKeyState(VK_CONTROL) < 0, shift = GetKeyState(VK_SHIFT) < 0;
    u64 sa = std::min(g_caret, g_anchor), sb = std::max(g_caret, g_anchor);
    switch (vk) {
    case VK_LEFT:
        if (!shift && sa != sb && !ctrl) setCaret(sa, false);
        else setCaret(ctrl ? wordLeft(g_caret) : prevPos(g_caret), shift);
        return true;
    case VK_RIGHT:
        if (!shift && sa != sb && !ctrl) setCaret(sb, false);
        else setCaret(ctrl ? wordRight(g_caret) : nextPos(g_caret), shift);
        return true;
    case VK_UP: if (ctrl) { scrollBy(-1); refresh(); } else vmove(-1, shift); return true;
    case VK_DOWN: if (ctrl) { scrollBy(1); refresh(); } else vmove(1, shift); return true;
    case VK_PRIOR: case VK_NEXT: {
        int n = std::max(1, rows() - 1) * (vk == VK_NEXT ? 1 : -1);
        scrollBy(n); vmove(n, shift); return true;
    }
    case VK_HOME: {
        if (ctrl) { setCaret(0, shift); return true; }
        VIter it; it.at(g_caret); u64 a = it.a(), t = a;
        if (it.first()) {
            std::string b; D.read(a, std::min<u64>(it.b() - a, 4096), b);
            size_t k = 0; while (k < b.size() && (b[k] == ' ' || b[k] == '\t')) k++;
            u64 fnw = a + k; t = (g_caret == fnw) ? a : fnw;
        }
        setCaret(t, shift); return true;
    }
    case VK_END: setCaret(ctrl ? D.size() : lineEndOf(g_caret), shift); return true;
    case VK_BACK:
        if (sa != sb) replaceSel("", K_OTHER);
        else if (g_caret > 0) { u64 a = ctrl ? wordLeft(g_caret) : prevPos(g_caret); replaceRange(a, g_caret, "", ctrl ? K_OTHER : K_BACK); }
        return true;
    case VK_DELETE:
        if (shift && sa != sb) { command(ID_CUT); return true; }
        if (sa != sb) replaceSel("", K_OTHER);
        else if (g_caret < D.size()) { u64 b = ctrl ? wordRight(g_caret) : nextPos(g_caret); replaceRange(g_caret, b, "", ctrl ? K_OTHER : K_DEL); }
        return true;
    case VK_INSERT:
        if (ctrl) command(ID_COPY); else if (shift) command(ID_PASTE);
        return true;
    case VK_F3: command(shift ? ID_FINDPREV : ID_FINDNEXT); return true;
    case VK_F5: command(ID_TIMEDATE); return true;
    case VK_ESCAPE: if (g_bar) closeBar(); else if (sa != sb) setCaret(g_caret, false); return true;
    }
    if (!ctrl) return false;
    switch (vk) {
    case 'A': command(ID_SELALL); return true;
    case 'C': command(ID_COPY); return true;
    case 'X': command(ID_CUT); return true;
    case 'V': command(ID_PASTE); return true;
    case 'Z': command(shift ? ID_REDO : ID_UNDO); return true;
    case 'Y': command(ID_REDO); return true;
    case 'S': command(shift ? ID_SAVEAS : ID_SAVE); return true;
    case 'O': command(ID_OPEN); return true;
    case 'N': command(shift ? ID_NEWWIN : ID_NEW); return true;
    case 'F': command(ID_FIND); return true;
    case 'H': command(ID_REPLACE); return true;
    case 'G': command(ID_GOTO); return true;
    case VK_OEM_PLUS: case VK_ADD: command(ID_ZOOMIN); return true;
    case VK_OEM_MINUS: case VK_SUBTRACT: command(ID_ZOOMOUT); return true;
    case '0': case VK_NUMPAD0: command(ID_ZOOMRESET); return true;
    }
    return false;
}

// ============================================================================
// Window procedure
// ============================================================================
static bool g_drag = false; static int g_mouseX = 0, g_mouseY = 0;
static DWORD g_lastDblTime = 0; static POINT g_lastDblPt = {};
static wchar_t g_hiSur = 0; static int g_wheelAcc = 0;

static void caretPixel(POINT& pt) {
    VIter c; c.at(g_caret); u64 ca = c.a();
    VIter t; t.at(g_top); int r = 0, R = rows();
    while (r < R && t.a() < ca && t.next()) r++;
    pt.x = textX0() + colOf(c, g_caret) - g_scrollX; pt.y = r * g_lineH;
}

static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CREATE: g_hwnd = h; return 0;
    case WM_SIZE:
        if (w == SIZE_MINIMIZED) { fxTimer(); SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1); return 0; }
        g_clientW = LOWORD(l); g_clientH = HIWORD(l);
        layoutBar();
        if (D.size() || g_top) clampTop();
        refresh();
        return 0;
    case WM_CTLCOLOREDIT: {
        Theme T = theme(); HDC dc = (HDC)w;
        SetTextColor(dc, T.fg); SetBkColor(dc, T.editBg);
        return (LRESULT)brushOf(T.editBg);
    }
    case WM_CTLCOLORSTATIC: {
        Theme T = theme(); HDC dc = (HDC)w;
        SetTextColor(dc, ((HWND)l == g_count && g_countBad) ? T.bad : T.stFg); SetBkColor(dc, T.stBg);
        return (LRESULT)brushOf(T.stBg);
    }
    case WM_DRAWITEM: drawBarButton((DRAWITEMSTRUCT*)l); return TRUE;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
        if (fxOn()) fxPaint(dc); else paint(dc);
        EndPaint(h, &ps);
        static int lastMax = -1;
        if (!g_set.wrap && lastMax != g_maxCol) { lastMax = g_maxCol; updateScroll(); }
        return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_SETFOCUS: g_focus = true; g_caretOn = true; SetTimer(h, 1, GetCaretBlinkTime(), nullptr); InvalidateRect(h, nullptr, FALSE); return 0;
    case WM_KILLFOCUS: g_focus = false; KillTimer(h, 1); InvalidateRect(h, nullptr, FALSE); return 0;
    case WM_APP + 3: picFinished((PicJob*)l); return 0;
    case WM_TIMER:
        if (w == 1) { g_caretOn = !g_caretOn; InvalidateRect(h, nullptr, FALSE); }
        else if (w == 2) {
            if (g_drag && (g_mouseY < 0 || g_mouseY >= textH())) { setCaret(hitTest(g_mouseX, g_mouseY), true); }
        } else if (w == 4) {
            // startup is done (fonts, menus, first paint): give the one-off startup pages back to Windows
            KillTimer(h, 4);
            SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1);
        } else if (w == 5) fxTick();
        else if (w == 6) { if (!g_picBusy) { KillTimer(h, 6); picStart(); } }
        else if (w == 3) {
            if (D.th.joinable() && !D.idxDone) InvalidateRect(h, nullptr, FALSE); else KillTimer(h, 3);
        }
        return 0;
    case WM_APP_INDEX:
        if ((unsigned)w == D.gen) onIndexDone();
        return 0;
    case WM_ACTIVATEAPP:
        if (w) PostMessageW(h, WM_APP + 2, 0, 0);
        return 0;
    case WM_APP + 2: checkExternalChange(); return 0;
    case WM_KEYDOWN:
        if (onKey(w)) return 0;
        break;
    case WM_SYSKEYDOWN:
        if (w == 'Z' && (l & (1 << 29))) { command(ID_WRAP); return 0; }
        break;
    case WM_SYSCHAR:
        if (w == 'z' || w == 'Z') return 0;
        break;
    case WM_CHAR: {
        wchar_t c = (wchar_t)w;
        if (c == L'\r') { typeEnter(); return 0; }
        if (c < 0x20 && c != L'\t') return 0;
        if (c == 0x7F) return 0;
        if (c >= 0xD800 && c <= 0xDBFF) { g_hiSur = c; return 0; }
        wchar_t buf[2]; int n = 0;
        if (c >= 0xDC00 && c <= 0xDFFF) { if (!g_hiSur) return 0; buf[n++] = g_hiSur; g_hiSur = 0; }
        buf[n++] = c;
        replaceSel(u16to8(buf, n), K_TYPE);
        return 0;
    }
    case WM_IME_STARTCOMPOSITION: {
        HIMC imc = ImmGetContext(h);
        if (imc) {
            POINT pt; caretPixel(pt);
            COMPOSITIONFORM cf = {}; cf.dwStyle = CFS_POINT; cf.ptCurrentPos = pt;
            ImmSetCompositionWindow(imc, &cf);
            LOGFONTW lf; GetObjectW(g_font, sizeof(lf), &lf); ImmSetCompositionFontW(imc, &lf);
            ImmReleaseContext(h, imc);
        }
        break;
    }
    case WM_LBUTTONDOWN: {
        int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
        if (y >= textH()) return 0;
        SetFocus(h);
        u64 p = hitTest(x, y);
        DWORD t = GetMessageTime();
        if (t - g_lastDblTime <= GetDoubleClickTime() && std::abs(x - g_lastDblPt.x) < 6 && std::abs(y - g_lastDblPt.y) < 6) {
            selectLineAt(p); g_lastDblTime = 0; return 0;
        }
        if (g_set.lineNums && x < gutterW()) { selectLineAt(p); return 0; }
        setCaret(p, GetKeyState(VK_SHIFT) < 0);
        g_drag = true; g_mouseX = x; g_mouseY = y; SetCapture(h); SetTimer(h, 2, 40, nullptr);
        return 0;
    }
    case WM_LBUTTONDBLCLK: {
        int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
        if (y >= textH()) return 0;
        g_lastDblTime = GetMessageTime(); g_lastDblPt = { x, y };
        selectWordAt(hitTest(x, y));
        return 0;
    }
    case WM_MOUSEMOVE:
        if (g_drag) {
            g_mouseX = GET_X_LPARAM(l); g_mouseY = GET_Y_LPARAM(l);
            u64 p = hitTest(g_mouseX, g_mouseY);
            if (p != g_caret) setCaret(p, true);
        }
        return 0;
    case WM_LBUTTONUP:
        if (g_drag) { g_drag = false; ReleaseCapture(); KillTimer(h, 2); }
        return 0;
    case WM_CAPTURECHANGED: g_drag = false; KillTimer(h, 2); return 0;
    case WM_RBUTTONDOWN: {
        int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
        if (y < textH()) {
            u64 p = hitTest(x, y); u64 sa = std::min(g_caret, g_anchor), sb = std::max(g_caret, g_anchor);
            if (p < sa || p > sb || sa == sb) setCaret(p, false);
        }
        SetFocus(h);
        return 0;
    }
    case WM_CONTEXTMENU: {
        HMENU cm = CreatePopupMenu();
        AppendMenuW(cm, MF_STRING, ID_UNDO, L"&Undo"); AppendMenuW(cm, MF_STRING, ID_REDO, L"&Redo");
        AppendMenuW(cm, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(cm, MF_STRING, ID_CUT, L"Cu&t"); AppendMenuW(cm, MF_STRING, ID_COPY, L"&Copy");
        AppendMenuW(cm, MF_STRING, ID_PASTE, L"&Paste"); AppendMenuW(cm, MF_STRING, ID_DELETE, L"&Delete");
        AppendMenuW(cm, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(cm, MF_STRING, ID_SELALL, L"Select &All");
        initMenu(cm);
        int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
        if (x == -1 && y == -1) { POINT pt; caretPixel(pt); ClientToScreen(h, &pt); x = pt.x; y = pt.y + g_lineH; }
        int id = TrackPopupMenu(cm, TPM_RETURNCMD | TPM_RIGHTBUTTON, x, y, 0, h, nullptr);
        DestroyMenu(cm);
        if (id) command(id);
        return 0;
    }
    case WM_SETCURSOR:
        if (LOWORD(l) == HTCLIENT) {
            POINT pt; GetCursorPos(&pt); ScreenToClient(h, &pt);
            bool text = pt.y < textH() && pt.x >= gutterW();
            SetCursor(LoadCursor(nullptr, text ? IDC_IBEAM : IDC_ARROW));
            return TRUE;
        }
        break;
    case WM_MOUSEWHEEL: {
        int d = GET_WHEEL_DELTA_WPARAM(w);
        if (GET_KEYSTATE_WPARAM(w) & MK_CONTROL) { setZoom(g_zoom + (d > 0 ? 10 : -10)); return 0; }
        UINT lines = 3; SystemParametersInfoW(SPI_GETWHEELSCROLLLINES, 0, &lines, 0);
        if (lines == WHEEL_PAGESCROLL) lines = rows();
        g_wheelAcc += d;
        int steps = g_wheelAcc / WHEEL_DELTA; g_wheelAcc -= steps * WHEEL_DELTA;
        if (steps) {
            if ((GET_KEYSTATE_WPARAM(w) & MK_SHIFT) && !g_set.wrap) { g_scrollX = std::max(0, g_scrollX - steps * 6 * g_cellW); refresh(); }
            else { scrollBy(-steps * (int)lines); refresh(); }
        }
        return 0;
    }
    case WM_MOUSEHWHEEL:
        if (!g_set.wrap) { int d = GET_WHEEL_DELTA_WPARAM(w); g_scrollX = std::max(0, g_scrollX + (d > 0 ? 6 : -6) * g_cellW); refresh(); }
        return 0;
    case WM_VSCROLL: {
        int R = rows();
        switch (LOWORD(w)) {
        case SB_LINEUP: scrollBy(-1); break;
        case SB_LINEDOWN: scrollBy(1); break;
        case SB_PAGEUP: scrollBy(-std::max(1, R - 1)); break;
        case SB_PAGEDOWN: scrollBy(std::max(1, R - 1)); break;
        case SB_TOP: g_top = 0; break;
        case SB_BOTTOM: g_top = D.size(); clampTop(); break;
        case SB_THUMBTRACK: case SB_THUMBPOSITION: {
            SCROLLINFO si = { sizeof(si) }; si.fMask = SIF_TRACKPOS; GetScrollInfo(h, SB_VERT, &si);
            if (g_sbLines) g_top = D.lineStart((u64)std::max(0, si.nTrackPos));
            else { VIter t; t.at((u64)((double)si.nTrackPos / 1000000.0 * (double)D.size())); g_top = t.a(); }
            clampTop();
            break;
        }
        default: return 0;
        }
        refresh();
        return 0;
    }
    case WM_HSCROLL: {
        int vc = visW();
        switch (LOWORD(w)) {
        case SB_LINELEFT: g_scrollX -= 4 * g_cellW; break;
        case SB_LINERIGHT: g_scrollX += 4 * g_cellW; break;
        case SB_PAGELEFT: g_scrollX -= vc; break;
        case SB_PAGERIGHT: g_scrollX += vc; break;
        case SB_THUMBTRACK: case SB_THUMBPOSITION: {
            SCROLLINFO si = { sizeof(si) }; si.fMask = SIF_TRACKPOS; GetScrollInfo(h, SB_HORZ, &si); g_scrollX = si.nTrackPos; break;
        }
        default: return 0;
        }
        g_scrollX = std::max(0, g_scrollX);
        refresh();
        return 0;
    }
    case WM_DROPFILES: {
        HDROP d = (HDROP)w; wchar_t p[4096];
        auto pQuery = LAZY(L"shell32.dll", DragQueryFileW); auto pFinish = LAZY(L"shell32.dll", DragFinish);
        if (!pQuery || !pFinish) return 0;
        if (pQuery(d, 0, p, 4096)) { pFinish(d); SetForegroundWindow(h); if (confirmDiscard()) openPath(p); }
        else pFinish(d);
        return 0;
    }
    case WM_INITMENUPOPUP: initMenu((HMENU)w); return 0;
    case WM_COMMAND:
        if (l) barCommand(LOWORD(w), HIWORD(w)); else command(LOWORD(w));
        return 0;
    case WM_DPICHANGED: {
        g_dpi = HIWORD(w); makeFonts();
        RECT* r = (RECT*)l;
        SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        refresh();
        return 0;
    }
    case WM_QUERYENDSESSION: return confirmDiscard() ? TRUE : FALSE;
    case WM_CLOSE:
        if (!g_selftest && !confirmDiscard()) return 0;
        {
            WINDOWPLACEMENT wp = { sizeof(wp) };
            if (GetWindowPlacement(h, &wp) && !g_selftest) {
                RECT r = wp.rcNormalPosition;
                g_set.wx = r.left; g_set.wy = r.top; g_set.ww = r.right - r.left; g_set.wh = r.bottom - r.top;
                g_set.maxed = wp.showCmd == SW_SHOWMAXIMIZED;
                saveSettings();
            }
        }
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        closeDoc();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

// ============================================================================
// Self test (run by build.bat): piece table vs std::string, layout consistency, 1 GB timing
// ============================================================================
static FILE* g_log = nullptr;
static void tlog(const char* fmt, ...) {
    va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fflush(g_log);
}
static double nowMs() { LARGE_INTEGER f, c; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&c); return (double)c.QuadPart * 1000.0 / (double)f.QuadPart; }
static void pumpUntilIndexed() {
    MSG msg;
    while (!D.known) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
        Sleep(1);
    }
}
static bool checkLayout(const char* tag) {
    // walk all rows forward, check they tile the doc and prev() mirrors next()
    VIter it; it.at(0);
    if (it.a() != 0) { tlog("FAIL %s: first row starts at %llu\n", tag, (unsigned long long)it.a()); return false; }
    std::vector<u64> starts;
    u64 lastB = 0; int guard = 0;
    do {
        starts.push_back(it.a());
        if (it.a() < lastB) { tlog("FAIL %s: rows overlap\n", tag); return false; }
        lastB = it.b();
        if (++guard > 2000000) { tlog("FAIL %s: too many rows\n", tag); return false; }
    } while (it.next());
    for (size_t i = 0; i < starts.size(); i += 1 + starts.size() / 300) {
        VIter a; a.at(starts[i]);
        if (a.a() != starts[i]) { tlog("FAIL %s: at(row start %llu) gave %llu\n", tag, (unsigned long long)starts[i], (unsigned long long)a.a()); return false; }
        if (i > 0) { VIter b = a; b.prev(); if (b.a() != starts[i - 1]) { tlog("FAIL %s: prev of row %zu gave %llu want %llu\n", tag, i, (unsigned long long)b.a(), (unsigned long long)starts[i - 1]); return false; } }
    }
    return true;
}
// Private working set = what Task Manager's "Memory" column shows.
static void memReport(const char* tag, bool modules) {
    PROCESS_MEMORY_COUNTERS_EX pmc = {}; pmc.cb = sizeof(pmc);
    K32GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc));
    size_t cap = 1 << 18;
    ULONG_PTR* wsb = (ULONG_PTR*)VirtualAlloc(nullptr, cap * sizeof(ULONG_PTR), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    u64 priv = 0, entries = 0;
    if (wsb && K32QueryWorkingSet(GetCurrentProcess(), wsb, (DWORD)(cap * sizeof(ULONG_PTR)))) {
        entries = wsb[0];
        std::vector<std::pair<std::wstring, u64>> by;
        auto add = [&](const std::wstring& k) { for (auto& e : by) if (e.first == k) { e.second++; return; } by.push_back({ k, 1 }); };
        for (u64 i = 0; i < entries; i++) {
            if ((wsb[1 + i] >> 8) & 1) continue;
            void* va = (void*)(wsb[1 + i] & ~(ULONG_PTR)0xFFF);
            if ((ULONG_PTR)va >= (ULONG_PTR)wsb && (ULONG_PTR)va < (ULONG_PTR)wsb + cap * sizeof(ULONG_PTR)) continue;
            priv++;
            if (!modules) continue;
            MEMORY_BASIC_INFORMATION mbi; VirtualQuery(va, &mbi, sizeof(mbi));
            if (mbi.Type == MEM_IMAGE) {
                HMODULE hm = nullptr; wchar_t n[MAX_PATH] = L"?";
                if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)va, &hm)) K32GetModuleBaseNameW(GetCurrentProcess(), hm, n, MAX_PATH);
                add(std::wstring(L"dll ") + n);
            } else if (mbi.Type == MEM_MAPPED) add(L"mapped");
            else add(L"private (heap/stack/teb)");
        }
        if (modules) {
            HANDLE heaps[64]; DWORD nh = GetProcessHeaps(64, heaps);
            for (DWORD k = 0; k < nh && k < 64; k++) {
                PROCESS_HEAP_ENTRY e = {}; u64 busy = 0, blocks = 0, committed = 0;
                std::vector<std::pair<u64, const void*>> big;
                if (!HeapLock(heaps[k])) continue;
                while (HeapWalk(heaps[k], &e)) {
                    if (e.wFlags & PROCESS_HEAP_ENTRY_BUSY) { busy += e.cbData; blocks++; if (e.cbData >= 2048 && big.size() < 4096) big.push_back({ e.cbData, e.lpData }); }
                    if (e.wFlags & PROCESS_HEAP_REGION) committed += e.Region.dwCommittedSize;
                }
                HeapUnlock(heaps[k]);
                tlog("    heap %u%s: %llu KB in use (%llu blocks), %llu KB committed\n", (unsigned)k, heaps[k] == GetProcessHeap() ? " (process)" : "",
                     (unsigned long long)(busy / 1024), (unsigned long long)blocks, (unsigned long long)(committed / 1024));
                std::sort(big.begin(), big.end(), [](auto& a, auto& b) { return a.first > b.first; });
                for (size_t z = 0; z < big.size() && z < 12; z++) {
                    const unsigned char* q = (const unsigned char*)big[z].second; char hex[80] = {}; int o = 0;
                    for (int t = 0; t < 24; t++) { unsigned char c = q[t]; hex[o++] = (c >= 32 && c < 127) ? (char)c : '.'; }
                    tlog("      %7llu bytes  %s\n", (unsigned long long)big[z].first, hex);
                }
            }
            std::sort(by.begin(), by.end(), [](auto& a, auto& b) { return a.second > b.second; });
            for (auto& e : by) tlog("    %6llu KB  %ls\n", (unsigned long long)(e.second * 4), e.first.c_str());
        }
    }
    if (wsb) VirtualFree(wsb, 0, MEM_RELEASE);
    tlog("%s: private working set %llu KB, total working set %llu KB, commit %llu KB\n", tag,
         (unsigned long long)(priv * 4), (unsigned long long)(pmc.WorkingSetSize / 1024), (unsigned long long)(pmc.PrivateUsage / 1024));
    if (modules) {
        HMODULE mods[512]; DWORD need = 0;
        if (K32EnumProcessModules(GetCurrentProcess(), mods, sizeof(mods), &need)) {
            tlog("  %u DLLs:", (unsigned)(need / sizeof(HMODULE)));
            for (DWORD i = 0; i < need / sizeof(HMODULE); i++) { wchar_t n[MAX_PATH]; K32GetModuleBaseNameW(GetCurrentProcess(), mods[i], n, MAX_PATH); tlog(" %ls", n); }
            tlog("\n");
        }
    }
}
#include "tests.h"
static void selftest() {
    wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir = exe; dir = dir.substr(0, dir.find_last_of(L"\\/") + 1);
    CreateDirectoryW((dir + L"obj").c_str(), nullptr); const std::wstring pics = dir + L"obj\\";
    // --selftest core | fonts | text | paint | look | pic0..pic3: parts that don't depend on each other, so build.bat can run them side by side
    const wchar_t* part = wcsstr(GetCommandLineW(), L"--selftest"); part += 10; while (*part == L' ') part++; std::wstring name = *part ? part : L"core"; name = name.substr(0, name.find(L' '));
    g_log = _wfopen((pics + L"selftest_" + name + L".log").c_str(), L"w");
    if (!g_log) return;
    if (name == L"fonts") { testFonts(pics); testEditorFonts(pics); tlog("END\n"); fclose(g_log); return; }
    if (name != L"core") { testEffects(pics, name); tlog("END\n"); fclose(g_log); return; }
    {   // empty document, painted, the way it sits after launch
        newDoc();
        HDC dc = GetDC(g_hwnd); paint(dc); ReleaseDC(g_hwnd, dc);
        MSG msg; while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
        memReport("empty document", true);
        SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1);
        memReport("after startup trim", false);
        HDC dc2 = GetDC(g_hwnd); double t0 = nowMs(); paint(dc2); double t1 = nowMs(); paint(dc2); double t2 = nowMs(); ReleaseDC(g_hwnd, dc2);
        tlog("first paint after trim %.2f ms, next paint %.2f ms\n", t1 - t0, t2 - t1);
        memReport("after trim + paint", false);
    }
    wchar_t tmpd[MAX_PATH]; GetTempPathW(MAX_PATH, tmpd);
    std::wstring small = std::wstring(tmpd) + L"ggtext_small.txt", big = std::wstring(tmpd) + L"ggtext_big.txt";
    bool okAll = true;
    // ---- 1. random edits vs reference
    {
        srand(12345);
        std::string ref;
        for (int i = 0; i < 3000; i++) {
            int len = rand() % 90; if (rand() % 50 == 0) len = 20000 + rand() % 30000;
            for (int k = 0; k < len; k++) { int r = rand() % 40; ref += r == 0 ? ' ' : r == 1 ? '\t' : (char)('a' + r % 26); }
            if (rand() % 7 == 0) ref += "\xC3\xA9\xE4\xB8\xAD";
            ref += (rand() % 3 == 0) ? "\r\n" : "\n";
        }
        HANDLE f = CreateFileW(small.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        DWORD wr; WriteFile(f, ref.data(), (DWORD)ref.size(), &wr, nullptr); CloseHandle(f);
        std::wstring err;
        if (!loadFile(small, err)) { tlog("FAIL load small: %ls\n", err.c_str()); okAll = false; }
        for (int it = 0; it < 4000 && okAll; it++) {
            u64 n = ref.size();
            if (rand() % 3 && n > 0) { u64 p = (u64)rand() * rand() % n; u64 len = std::min<u64>(n - p, rand() % 300); D.erase(p, len); ref.erase((size_t)p, (size_t)len); }
            else { u64 p = n ? (u64)rand() * rand() % (n + 1) : 0; std::string t; int len = rand() % 40; for (int k = 0; k < len; k++) t += (rand() % 9 == 0) ? '\n' : (char)('A' + rand() % 26); D.insert(p, t.data(), t.size()); ref.insert((size_t)p, t); }
            if (it % 200 == 0 || it == 3999) {
                std::string got; D.read(0, D.size(), got);
                if (got != ref) { tlog("FAIL content mismatch at iter %d\n", it); okAll = false; break; }
                for (int q = 0; q < 50; q++) {
                    u64 p = ref.empty() ? 0 : (u64)rand() * rand() % (ref.size() + 1);
                    u64 want = (u64)std::count(ref.begin(), ref.begin() + (size_t)p, '\n');
                    if (D.linesBefore(p) != want) { tlog("FAIL linesBefore(%llu)=%llu want %llu\n", (unsigned long long)p, (unsigned long long)D.linesBefore(p), (unsigned long long)want); okAll = false; break; }
                    if (want > 0) {
                        size_t pos = 0; u64 c = 0; for (size_t z = 0; z < ref.size(); z++) if (ref[z] == '\n' && ++c == want) { pos = z; break; }
                        if (D.nthNL(want) != pos) { tlog("FAIL nthNL(%llu)\n", (unsigned long long)want); okAll = false; break; }
                    }
                    u64 pn = D.prevNL(p); size_t rp = p ? ref.rfind('\n', (size_t)p - 1) : std::string::npos;
                    if ((rp == std::string::npos ? NPOS : (u64)rp) != pn) { tlog("FAIL prevNL(%llu)\n", (unsigned long long)p); okAll = false; break; }
                }
            }
        }
        if (okAll) {
            g_set.wrap = 1; okAll = checkLayout("wrap on");
            g_set.wrap = 0; if (okAll) okAll = checkLayout("wrap off");
            g_set.wrap = 1;
        }
        // undo/redo round trip
        if (okAll) {
            std::string before; D.read(0, D.size(), before);
            g_caret = g_anchor = D.size() / 2;
            replaceSel("hello\r\nworld", K_OTHER);
            g_caret = 10; g_anchor = 500; replaceSel("", K_OTHER);
            doUndo(); doUndo();
            std::string after; D.read(0, D.size(), after);
            if (after != before) { tlog("FAIL undo round trip\n"); okAll = false; }
            doRedo(); doRedo(); doUndo(); doUndo();
            D.read(0, D.size(), after);
            if (after != before) { tlog("FAIL redo/undo round trip\n"); okAll = false; }
        }
        // search
        if (okAll) {
            std::string hay; D.read(0, D.size(), hay);
            std::string pat = "ab";
            u64 cnt = 0; scanMatches(pat, true, 0, D.size(), [&](u64) { cnt++; return true; });
            u64 want = 0; for (size_t z = hay.find(pat); z != std::string::npos; z = hay.find(pat, z + pat.size())) want++;
            if (cnt != want) { tlog("FAIL search count %llu want %llu\n", (unsigned long long)cnt, (unsigned long long)want); okAll = false; }
            u64 last = findLast(pat, true, D.size());
            if (last != (u64)hay.rfind(pat)) { tlog("FAIL findLast\n"); okAll = false; }
        }
        // the real find bar: type, Enter, count label, replace all, undo
        if (okAll) {
            std::string hay; D.read(0, D.size(), hay);
            std::string low = hay; lowerAscii(low);
            g_caret = g_anchor = 0;
            command(ID_FIND);
            if (!g_bar) { tlog("FAIL find bar didn't open\n"); okAll = false; }
            SetWindowTextW(g_fEdit, L"ab");
            size_t f1 = low.find("ab");
            if (std::min(g_caret, g_anchor) != f1 || std::max(g_caret, g_anchor) != f1 + 2) { tlog("FAIL live search: sel %llu want %zu\n", (unsigned long long)std::min(g_caret, g_anchor), f1); okAll = false; }
            { HDC pdc = GetDC(g_hwnd); g_set.wrap = 0; paint(pdc); g_set.wrap = 1; paint(pdc); ReleaseDC(g_hwnd, pdc); }
            SendMessageW(g_fEdit, WM_KEYDOWN, VK_RETURN, 0);
            size_t f2 = low.find("ab", f1 + 2);
            if (std::min(g_caret, g_anchor) != f2) { tlog("FAIL Enter -> next match\n"); okAll = false; }
            size_t total = 0; for (size_t z = low.find("ab"); z != std::string::npos; z = low.find("ab", z + 2)) total++;
            std::wstring cnt = editText(g_count), want = L"2 of " + fmtNum(total);
            if (cnt != want) { tlog("FAIL count label \"%ls\" want \"%ls\"\n", cnt.c_str(), want.c_str()); okAll = false; }
            SetWindowTextW(g_fEdit, L"zzzzzzzzzzzzzzzzzzzz");
            if (editText(g_count) != L"No results") { tlog("FAIL no-results label\n"); okAll = false; }
            SetWindowTextW(g_fEdit, L"ab");
            command(ID_REPLACE);
            SetWindowTextW(g_rEdit, L"XY");
            SendMessageW(g_hwnd, WM_COMMAND, MAKEWPARAM(IDB_REPLALL, BN_CLICKED), (LPARAM)g_bReplAll);
            std::string exp = hay;
            for (size_t z = low.find("ab"); z != std::string::npos; z = low.find("ab", z + 2)) { exp[z] = 'X'; exp[z + 1] = 'Y'; }
            std::string got; D.read(0, D.size(), got);
            if (got != exp) { tlog("FAIL replace all via bar\n"); okAll = false; }
            doUndo(); D.read(0, D.size(), got);
            if (got != hay) { tlog("FAIL undo replace all\n"); okAll = false; }
            SendMessageW(g_fEdit, WM_KEYDOWN, VK_ESCAPE, 0);
            if (g_bar) { tlog("FAIL Esc didn't close the bar\n"); okAll = false; }
        }
        // save round trip (LF conversion)
        if (okAll) {
            std::string before; D.read(0, D.size(), before);
            std::wstring out = std::wstring(tmpd) + L"ggtext_out.txt", err;
            g_eolConvert = true; g_crlf = false;
            if (!saveFile(out, err)) { tlog("FAIL save: %ls\n", err.c_str()); okAll = false; }
            else {
                std::string want; for (size_t z = 0; z < before.size(); z++) { if (before[z] == '\r') { if (!(z + 1 < before.size() && before[z + 1] == '\n')) want += '\n'; continue; } want += before[z]; }
                std::string got; D.read(0, D.size(), got);
                if (got != want) {
                    size_t z = 0; while (z < got.size() && z < want.size() && got[z] == want[z]) z++;
                    tlog("FAIL save LF conversion: enc=%d got %zu want %zu, first diff at %zu\n", (int)g_enc, got.size(), want.size(), z);
                    okAll = false;
                }
            }
            DeleteFileW(out.c_str());
        }
        tlog("%s small-file tests (piece table, line index, layout, undo, search, save)\n", okAll ? "PASS" : "FAIL");
        newDoc();
        DeleteFileW(small.c_str());
    }
    // ---- 2. 1 GB timing
    {
        double t0 = nowMs();
        HANDLE f = CreateFileW(big.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        std::string chunk; chunk.reserve(4 << 20);
        srand(7); u64 lines = 0;
        while (chunk.size() < (4u << 20) - 200) {
            int len = 20 + rand() % 100;
            char b[32]; int k = sprintf(b, "%llu ", (unsigned long long)lines);
            chunk.append(b, k);
            for (int z = 0; z < len; z++) chunk += (char)('a' + rand() % 26);
            chunk += "\r\n"; lines++;
        }
        u64 total = 0, totalLines = 0; DWORD wr;
        while (total < (1ull << 30)) { WriteFile(f, chunk.data(), (DWORD)chunk.size(), &wr, nullptr); total += chunk.size(); totalLines += lines; }
        CloseHandle(f);
        tlog("made test file: %.2f GB, %llu lines (%.0f ms)\n", total / 1073741824.0, (unsigned long long)totalLines, nowMs() - t0);
        std::wstring err;
        double a = nowMs();
        bool ok = loadFile(big, err);
        HDC dc = GetDC(g_hwnd); paint(dc); GdiFlush();
        double b = nowMs();
        tlog("%s open 1 GB + first paint: %.1f ms\n", ok && b - a < 1000 ? "PASS" : "FAIL", b - a);
        a = nowMs(); g_caret = g_anchor = D.size(); ensureVisible(); paint(dc); b = nowMs();
        tlog("jump to end + paint (before line count): %.1f ms\n", b - a);
        a = nowMs(); pumpUntilIndexed(); b = nowMs();
        tlog("line count finished %.1f ms after open (%u ms total in index)\n", b - a + 0.0, D.idxMs);
        tlog("%s line count = %llu (want %llu)\n", D.lineCount() == totalLines + 1 ? "PASS" : "FAIL", (unsigned long long)D.lineCount(), (unsigned long long)(totalLines + 1));
        a = nowMs(); g_caret = g_anchor = D.lineStart(totalLines / 2); ensureVisible(true); paint(dc); b = nowMs();
        tlog("go to middle line + paint: %.2f ms\n", b - a);
        a = nowMs(); g_caret = g_anchor = 100; replaceSel("EDIT", K_TYPE); paint(dc); b = nowMs();
        tlog("type in 1 GB file + paint: %.2f ms\n", b - a);
        a = nowMs(); u64 hit = findFirst("zzzzzzzzzzzzzz", true, 0, D.size()); b = nowMs();
        tlog("search whole 1 GB (%s): %.0f ms\n", hit == NPOS ? "no match" : "match", b - a);
        g_set.wrap = 0; a = nowMs(); paint(dc); b = nowMs(); tlog("paint wrap off: %.2f ms\n", b - a); g_set.wrap = 1;
        {
            std::string head; D.read(0, 300, head); u64 sz = D.size();
            a = nowMs(); std::wstring e2; bool sv = saveFile(big, e2); b = nowMs();
            std::string head2; D.read(0, 300, head2);
            bool good = sv && D.src.mapped && head == head2 && D.size() == sz && !modified();
            tlog("%s save 1 GB in place (mapped): %.0f ms %ls\n", good ? "PASS" : "FAIL", b - a, sv ? L"" : e2.c_str());
        }
        ReleaseDC(g_hwnd, dc);
        g_state = g_savedState;
        newDoc();
        DeleteFileW(big.c_str());
    }
    fclose(g_log);
}

// ============================================================================
// Entry
// ============================================================================
int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int show) {
    {
        HMODULE u = GetModuleHandleW(L"user32.dll");
        typedef BOOL(WINAPI* SPDAC)(HANDLE);
        SPDAC f = u ? (SPDAC)GetProcAddress(u, "SetProcessDpiAwarenessContext") : nullptr;
        if (!f || !f((HANDLE)-4)) SetProcessDPIAware();
    }
    initCp1252();
    // Windows command line rules (quotes, 2N backslashes before a quote), without loading shell32
    std::vector<std::wstring> argv;
    {
        const wchar_t* c = GetCommandLineW(); std::wstring cur; bool inq = false, any = false;
        for (;; c++) {
            if (*c == 0 || ((*c == L' ' || *c == L'\t') && !inq)) {
                if (any) { argv.push_back(cur); cur.clear(); any = false; }
                if (*c == 0) break;
                continue;
            }
            any = true;
            if (*c == L'\\') {
                size_t n = 0; while (c[n] == L'\\') n++;
                if (c[n] == L'"') { cur.append(n / 2, L'\\'); c += n; if (n % 2) cur += L'"'; else inq = !inq; }
                else { cur.append(n, L'\\'); c += n - 1; }
            } else if (*c == L'"') {
                if (argv.empty()) inq = !inq;                       // program name: quotes just toggle
                else if (inq && c[1] == L'"') { cur += L'"'; c++; } // "" inside quotes
                else inq = !inq;
            } else cur += *c;
        }
    }
    int argc = (int)argv.size();
    for (int i = 1; i < argc; i++) if (argv[i] == L"--selftest") g_selftest = true;
    loadSettings();
    if (g_selftest) { g_ini.clear(); g_set.gen.clear(); g_set.genFace.clear(); g_set.fx.clear(); g_set.look.clear(); g_set.dark = 0; g_set.wrap = 1; g_set.lineNums = 1; g_set.status = 1; g_set.fontPt = 11; g_set.face = L"Consolas"; g_tab = 4; }

    WNDCLASSEXW wc = { sizeof(wc) };
    wc.style = CS_DBLCLKS; wc.lpfnWndProc = WndProc; wc.hInstance = hi;
    wc.hCursor = LoadCursor(nullptr, IDC_IBEAM);
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wc.lpszClassName = L"ggtext";
    RegisterClassExW(&wc);
    buildMenu();

    int x = CW_USEDEFAULT, y = CW_USEDEFAULT, w = CW_USEDEFAULT, hgt = CW_USEDEFAULT;
    if (g_set.ww > 200 && g_set.wh > 150) {
        RECT r = { g_set.wx, g_set.wy, g_set.wx + g_set.ww, g_set.wy + g_set.wh };
        if (MonitorFromRect(&r, MONITOR_DEFAULTTONULL)) { x = g_set.wx; y = g_set.wy; w = g_set.ww; hgt = g_set.wh; }
    }
    if (g_selftest) { x = 50; y = 50; w = 1200; hgt = 800; }
    DWORD style = WS_OVERLAPPEDWINDOW | WS_VSCROLL | WS_CLIPCHILDREN | (g_set.wrap ? 0 : WS_HSCROLL);
    HWND hwnd = CreateWindowExW(WS_EX_ACCEPTFILES, L"ggtext", APPNAME, style, x, y, w, hgt, nullptr, g_menu, hi, nullptr);
    g_hwnd = hwnd;
    {
        HMODULE u = GetModuleHandleW(L"user32.dll");
        typedef UINT(WINAPI* GDFW)(HWND);
        GDFW f = u ? (GDFW)GetProcAddress(u, "GetDpiForWindow") : nullptr;
        if (f) g_dpi = f(hwnd); else { HDC dc = GetDC(hwnd); g_dpi = GetDeviceCaps(dc, LOGPIXELSY); ReleaseDC(hwnd, dc); }
        if (g_dpi <= 0) g_dpi = 96;
    }
    loadGenFont(); makeFonts();
    if (isDark()) applyDark();
    if (!g_set.wrap) ShowScrollBar(hwnd, SB_HORZ, TRUE);
    { RECT rc; GetClientRect(hwnd, &rc); g_clientW = rc.right; g_clientH = rc.bottom; }

    if (g_selftest) { selftest(); DestroyWindow(hwnd); return 0; }

    newDoc();
    std::wstring openArg;
    for (int i = 1; i < argc; i++) if (argv[i].compare(0, 2, L"--") != 0) { openArg = argv[i]; break; }
    argv.clear(); argv.shrink_to_fit();

    ShowWindow(hwnd, g_set.maxed ? SW_SHOWMAXIMIZED : show);
    UpdateWindow(hwnd);
    if (!openArg.empty()) {
        std::wstring fp = fullPath(openArg);
        if (GetFileAttributesW(fp.c_str()) == INVALID_FILE_ATTRIBUTES) { g_path = fp; refresh(); setMsg(L"New file, it will be created when you save"); }
        else openPath(fp);
    }
    SetTimer(hwnd, 3, 150, nullptr);
    SetTimer(hwnd, 4, 2000, nullptr);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    if (g_picBusy) ExitProcess(0);                 // a picture effect is still running: don't pull its memory away, just leave
    return 0;
}

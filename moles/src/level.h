#pragma once
// A painted level of the archipelago: its size, its soil, its sky, and which pixels are ground. The same bytes are the file in
// levels\ and what a host sends to the guests. Everything else (texture, grass, graves, where one starts) is made from them
// by genIsles, in the same way on every PC.
//   A row of ground is the list of x where it changes between air and soil. If it has as many changes as the row above it and
//   none moved far, only the moves are kept, one byte each: a big map is about 30 KB.
typedef std::vector<u8> Bytes;
static const int ISLE_W = 4096, ISLE_H = 2560;   // the built-in maps
static int LAKE = ISLE_H - 130;                  // where the water starts
static const int LV_MINW = 1024, LV_MAXW = 4096, LV_MINH = 640, LV_MAXH = 3840, LV_STEP = 128;   // positions go over the network as 16 bits of 1/16 pixel, so 4096 is the limit
static const int SKIES = 3, TINTS = 6;
static const char* const SKY_NAME[SKIES] = { "Blood moon", "Green vortex", "Ice cavern" };
static const char* const TINT_NAME[TINTS] = { "Blood", "Poison", "Glacier", "Bruise", "Sulfur", "Ash" };   // SKYCOL in sky.h. Every sky starts in the color with its own number
static int g_isleTint = 0;
static const int OWNMAP = 200;   // the number of a painted level where the built-in maps have 0, 1, ...

struct Level { char name[16] = ""; int w = 0, h = 0, soil = 0, sky = 0, tint = 0, graves = 1; u32 seed = 1; Bytes rows; };
static Level g_level;   // the one that is being played

static void putVar(Bytes& b, u32 v) { while (v > 127) { b.push_back((u8)(v | 128)); v >>= 7; } b.push_back((u8)v); }
static bool getVar(const Bytes& b, size_t& at, u32& v) { v = 0; for (int s = 0; s < 28; s += 7) { if (at >= b.size()) return false; u8 c = b[at++]; v |= (u32)(c & 127) << s; if (c < 128) return true; } return false; }
static Bytes packRows(const Mask& m) {   // the map that is in memory
    Bytes out; std::vector<int> was, now; for (int y = 0; y < WH; y++) {
        now.clear(); u64 carry = 0; for (int w = 1; w <= WW / 64; w++) { u64 v = m.r[y][w], t = v ^ (v << 1 | carry); carry = v >> 63; for (; t; t &= t - 1) now.push_back((w - 1) * 64 + ctz(t)); }
        bool near_ = now.size() == was.size() && !now.empty(); for (size_t i = 0; near_ && i < now.size(); i++) near_ = abs(now[i] - was[i]) < 127;
        putVar(out, (u32)now.size() * 2 + near_); int at = 0; for (size_t i = 0; i < now.size(); i++) { if (near_) out.push_back((u8)(now[i] - was[i] + 128)); else { putVar(out, (u32)(now[i] - at)); at = now[i]; } } was.swap(now);
    }
    return out;
}
// Calls f(y, x0, x1) for every stretch of soil. false if the bytes make no sense, which can be since they also come from other PCs
template <class F> static bool readRows(const Bytes& b, int w, int h, F f) {
    std::vector<int> was, now; size_t at = 0; for (int y = 0; y < h; y++) {
        u32 n; if (!getVar(b, at, n)) return false; bool near_ = n & 1; n >>= 1; if (n > (u32)w || (near_ && n != was.size())) return false; now.clear(); int x = 0;
        for (u32 i = 0; i < n; i++) { if (near_) { if (at >= b.size()) return false; x = was[i] + b[at++] - 128; } else { u32 d; if (!getVar(b, at, d) || d > (u32)w) return false; x += (int)d; } if (x < 0 || x >= w || (i && x <= now[i - 1])) return false; now.push_back(x); }
        for (u32 i = 0; i < n; i += 2) f(y, now[i], i + 1 < n ? now[i + 1] - 1 : w - 1); was.swap(now);
    }
    return at == b.size();
}
// into a mask of the size the map has right now: what is outside of it is cut off
static void unpackRows(const Level& l, Mask& m) { m.clear(); readRows(l.rows, l.w, l.h, [&](int y, int a, int b) { if (y >= LAKE - 6 || a >= WW) return; spanWords(a, tmin(b, WW - 1), [&](int w, u64 k) { m.r[y][w] |= k; }); }); }

static Bytes packLevel(const Level& l) {
    Bytes b = { 'M', 'O', 'L', 'V', 1 }; auto u16_ = [&](int v) { b.push_back((u8)v); b.push_back((u8)(v >> 8)); }; u16_(l.w); u16_(l.h); for (int v : { l.soil, l.sky, l.tint, l.graves }) b.push_back((u8)v); u16_(l.seed & 0xFFFF); u16_(l.seed >> 16);
    for (int i = 0; i < 16; i++) b.push_back((u8)l.name[i]); b.insert(b.end(), l.rows.begin(), l.rows.end()); return b;
}
static bool levelSize(int w, int h) { return w >= LV_MINW && w <= LV_MAXW && h >= LV_MINH && h <= LV_MAXH && w % LV_STEP == 0 && h % LV_STEP == 0; }
static bool parseLevel(const Bytes& b, Level& l) {
    if (b.size() < 33 || memcmp(&b[0], "MOLV\1", 5)) return false; l.w = b[5] | b[6] << 8; l.h = b[7] | b[8] << 8; l.soil = b[9]; l.sky = b[10]; l.tint = b[11]; l.graves = b[12] != 0; l.seed = b[13] | b[14] << 8 | b[15] << 16 | (u32)b[16] << 24;
    for (int i = 0; i < 16; i++) { char c = (char)b[17 + i]; l.name[i] = c && (c < 32 || c > 126) ? '?' : c; } l.name[15] = 0; if (!levelSize(l.w, l.h) || l.soil >= ZONES || l.sky >= SKIES || l.tint >= TINTS) return false;
    l.rows.assign(b.begin() + 33, b.end()); return readRows(l.rows, l.w, l.h, [](int, int, int) {});
}
static u32 levelHash(const Level& l) { u32 h = 2166136261u; for (u8 v : packLevel(l)) h = (h ^ v) * 16777619u; return h; }
// The textures of the soil repeat after 4096 pixels. In a narrower map the last ones before the line where it starts over already
// belong to the other side, up to a ragged edge, so that there is no seam
static inline int texX(int x, int y) { if (WW == LV_MAXW || x < WW - 90) return x; return WW - x < 10 + g_cloud[(y * 2) & DM][(x * 2) & DM] / 4 ? x - WW : x; }

// ---- the files ----
static std::string g_levelDir; static std::vector<Level> g_levels;   // the folder next to the exe (empty: no files), and what is in it
static std::string levelPath(const char* name) { std::string s; for (const char* p = name; *p; p++) s += strchr("\\/:*?\"<>|.", *p) ? '_' : *p; while (s.size() && s.back() == ' ') s.pop_back(); return g_levelDir + (s.empty() ? "level" : s) + ".mole"; }
static bool readFile(const std::string& path, Bytes& b) { FILE* f = fopen(path.c_str(), "rb"); if (!f) return false; b.clear(); u8 buf[4096]; size_t n; while ((n = fread(buf, 1, sizeof buf, f)) > 0 && b.size() < (4u << 20)) b.insert(b.end(), buf, buf + n); fclose(f); return true; }
static bool saveLevel(const Level& l) {   // first beside the old file and then over it, so that a full disk doesn't cost a level
    if (g_levelDir.empty()) return false; CreateDirectoryA(g_levelDir.substr(0, g_levelDir.size() - 1).c_str(), 0); std::string p = levelPath(l.name), t = p + ".tmp"; Bytes b = packLevel(l); FILE* f = fopen(t.c_str(), "wb"); if (!f) return false;
    bool ok = fwrite(b.data(), 1, b.size(), f) == b.size(); ok &= fclose(f) == 0; if (ok) ok = MoveFileExA(t.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING) != 0; if (!ok) DeleteFileA(t.c_str()); return ok;
}
static void scanLevels() {
    g_levels.clear(); if (g_levelDir.empty()) return; WIN32_FIND_DATAA d; HANDLE h = FindFirstFileA((g_levelDir + "*.mole").c_str(), &d); if (h == INVALID_HANDLE_VALUE) return;
    do { Bytes b; Level l; if (readFile(g_levelDir + d.cFileName, b) && parseLevel(b, l)) g_levels.push_back(l); } while (FindNextFileA(h, &d)); FindClose(h); std::sort(g_levels.begin(), g_levels.end(), [](const Level& a, const Level& b) { return _stricmp(a.name, b.name) < 0; });
}

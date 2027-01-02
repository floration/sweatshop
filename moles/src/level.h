#pragma once
// A painted level of the archipelago: its size, its soil, its sky, and which pixels are ground. The same bytes are the file in
// levels\ and what a host sends to the guests. Everything else (texture, grass, graves, where one starts) is made from them
// by genIsles, in the same way on every PC.
//   The ground is a list of ranges for every column, each from where soil starts to where it ends. If a column has as many of them as
//   the one before it and no end moved far, only the moves are kept, one byte each. Up to version 1 of the format it was rows
//   instead of columns; those files can still be read.
typedef std::vector<u8> Bytes;
static const int ISLE_W = 4096, ISLE_H = 2560;   // the built-in maps
static int LAKE = ISLE_H - 130;                  // where the water starts
static const int LV_MINW = 1024, LV_MAXW = 4096, LV_MINH = 640, LV_MAXH = 3840, LV_STEP = 128;   // positions go over the network as 16 bits of 1/16 pixel, so 4096 is the limit
static const int SKIES = 6, TINTS = 16;
static const char* const SKY_NAME[SKIES] = { "Blood moon", "Vortex", "Ice cavern", "Cathedral", "Gut", "Drowned city" };
static const int SKY_TINT[SKIES] = { 0, 1, 2, 3, 0, 7 };   // the color every sky starts in: TINT_NAME
static const char* const TINT_NAME[TINTS] = { "Blood", "Poison", "Glacier", "Bruise", "Sulfur", "Ash", "Ember", "Trench", "Midnight", "Plague", "Nerve", "Bone", "Eclipse", "Gangrene", "Hellmouth", "Last light" };   // SKYCOL in vortex.h
static int g_isleTint = 0;
static void nextSky(int d) { bool own = g_isleTint == SKY_TINT[g_isleSky]; g_isleSky = (g_isleSky + d + SKIES) % SKIES; if (own) g_isleTint = SKY_TINT[g_isleSky]; }   // a color that was picked stays
static void nextTint(int d) { g_isleTint = (g_isleTint + d + TINTS) % TINTS; }
static const int OWNMAP = 200;   // the number of a painted level where the built-in maps have 0, 1, ...

struct Level { char name[16] = ""; int w = 0, h = 0, soil = 0, sky = 0, tint = 0, graves = 1, deco = 0; u32 seed = 1; Bytes ground; };
static Level g_level;   // the one that is being played

static void putVar(Bytes& b, u32 v) { while (v > 127) { b.push_back((u8)(v | 128)); v >>= 7; } b.push_back((u8)v); }
static bool getVar(const Bytes& b, size_t& at, u32& v) { v = 0; for (int s = 0; s < 28; s += 7) { if (at >= b.size()) return false; u8 c = b[at++]; v |= (u32)(c & 127) << s; if (c < 128) return true; } return false; }
static Bytes packColumns(const u64* p, int stride, int w, int h) {   // p: the first word of a bitmap, stride: words from row to row
    Bytes out; std::vector<int> was, now[64]; for (int k = 0; k < w / 64; k++) {
        for (auto& n : now) n.clear(); columnRuns(p + k, stride, h, ~0ull, [&](int b, int a, int e) { now[b].push_back(a); now[b].push_back(e + 1); });
        for (auto& n : now) {
            bool near_ = n.size() == was.size() && !n.empty(); for (size_t i = 0; near_ && i < n.size(); i++) near_ = abs(n[i] - was[i]) < 127;
            putVar(out, (u32)n.size() * 2 + near_); int at = 0; for (size_t i = 0; i < n.size(); i++) { if (near_) out.push_back((u8)(n[i] - was[i] + 128)); else { putVar(out, (u32)(n[i] - at)); at = n[i]; } } was.swap(n);
        }
    }
    return out;
}
static Bytes packGround(const Mask& m) { return packColumns(&m.r[0][1], RW, WW, WH); }   // the map that is in memory
// Calls f(line, from, to) for every range of soil in so many lines. false if the bytes make no sense, which can be since they also come
// from other PCs. len: where a line ends
template <class F> static bool readLines(const Bytes& b, int lines, int len, F f) {
    std::vector<int> was, now; size_t at = 0; for (int l = 0; l < lines; l++) {
        u32 n; if (!getVar(b, at, n)) return false; bool near_ = n & 1; n >>= 1; if (n > (u32)len || (near_ && n != was.size())) return false; now.clear(); int v = 0;
        for (u32 i = 0; i < n; i++) { if (near_) { if (at >= b.size()) return false; v = was[i] + b[at++] - 128; } else { u32 d; if (!getVar(b, at, d) || d > (u32)len) return false; v += (int)d; } if (v < 0 || v > len || (i && v <= now[i - 1])) return false; now.push_back(v); }
        for (u32 i = 0; i < n; i += 2) { int e = i + 1 < n ? now[i + 1] - 1 : len - 1; if (now[i] <= e) f(l, now[i], e); } was.swap(now);
    }
    return at == b.size();
}
// into a mask of the size the map has right now: what is outside of it is cut off
static void unpackGround(const Level& l, Mask& m) {
    m.clear(); const int low = LAKE - 6; std::vector<u64> flip(low + 1, 0); int word = 0;   // flip: where a range starts or ends, for 64 columns at a time
    auto flush = [&] { u64 v = 0; for (int y = 0; y < low; y++) { v ^= flip[y]; m.r[y][word + 1] = v; flip[y] = 0; } };
    readLines(l.ground, l.w, l.h, [&](int x, int a, int b) { if (x >= WW || a >= low) return; if (x >> 6 != word) { flush(); word = x >> 6; } u64 bit = 1ull << (x & 63); flip[a] ^= bit; if (b + 1 < low) flip[b + 1] ^= bit; }); flush();
}
static bool fromRows(Level& l) {   // l.ground as version 1 had it
    const int words = l.w / 64; std::vector<u64> p((size_t)words * l.h, 0); if (!readLines(l.ground, l.h, l.w, [&](int y, int a, int b) { for (int x = a; x <= b; x++) p[(size_t)y * words + (x >> 6)] |= 1ull << (x & 63); })) return false; l.ground = packColumns(p.data(), words, l.w, l.h); return true;
}

static Bytes packLevel(const Level& l) {
    Bytes b = { 'M', 'O', 'L', 'V', 2 }; auto u16_ = [&](int v) { b.push_back((u8)v); b.push_back((u8)(v >> 8)); }; u16_(l.w); u16_(l.h); for (int v : { l.soil, l.sky, l.tint, l.graves }) b.push_back((u8)v); u16_(l.seed & 0xFFFF); u16_(l.seed >> 16);
    for (int i = 0; i < 15; i++) b.push_back((u8)l.name[i]); b.push_back((u8)l.deco); b.insert(   // the 16th byte of the name was always 0, so files from before there was a choice have bones in them
b.end(), l.ground.begin(), l.ground.end()); return b;
}
static bool levelSize(int w, int h) { return w >= LV_MINW && w <= LV_MAXW && h >= LV_MINH && h <= LV_MAXH && w % LV_STEP == 0 && h % LV_STEP == 0; }
static bool parseLevel(const Bytes& b, Level& l) {
    if (b.size() < 33 || memcmp(&b[0], "MOLV", 4) || b[4] < 1 || b[4] > 2) return false; l.w = b[5] | b[6] << 8; l.h = b[7] | b[8] << 8; l.soil = b[9]; l.sky = b[10]; l.tint = b[11]; l.graves = b[12] != 0; l.seed = b[13] | b[14] << 8 | b[15] << 16 | (u32)b[16] << 24;
    for (int i = 0; i < 16; i++) { char c = (char)b[17 + i]; l.name[i] = c && (c < 32 || c > 126) ? '?' : c; } l.name[15] = 0; l.deco = b[32]; if (l.deco > 1 || !levelSize(l.w, l.h) || l.soil >= ZONES || l.sky >= SKIES || l.tint >= TINTS) return false;
    l.ground.assign(b.begin() + 33, b.end()); return b[4] == 1 ? fromRows(l) : readLines(l.ground, l.w, l.h, [](int, int, int) {});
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

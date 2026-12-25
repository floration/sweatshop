// vfs.h - the files of the picked game: loose ones and those inside .pk3, .pk4, .pak and .vpk archives, all under one name each.
// Names are lower case with forward slashes. "game:" in front of a path means it is one of these.
#pragma once

static std::string extOf(const std::string& p) { size_t k = p.find_last_of('.'), s = p.find_last_of("\\/"); return k == std::string::npos || (s != std::string::npos && k < s) ? "" : lower(p.substr(k + 1)); }
static std::string noExt(const std::string& p) { size_t k = p.find_last_of('.'), s = p.find_last_of("\\/"); return k == std::string::npos || (s != std::string::npos && k < s) ? p : p.substr(0, k); }
static std::string slashes(std::string p) { std::string o; for (char c : p) { if (c == '\\') c = '/'; if (c == '/' && !o.empty() && o.back() == '/') continue; o += c; } if (o.compare(0, 2, "./") == 0) o = o.substr(2); return o; }

// ---- inflate, the packing used in .pk3 ----
struct Huf {
    u16 fast[512], cnt[16], sym[288];   // fast: codes of up to 9 bits looked up at once, length << 9 | symbol
    bool make(const u8* len, int n) {
        memset(fast, 0, sizeof fast); memset(cnt, 0, sizeof cnt); for (int i = 0; i < n; i++) cnt[len[i]]++; cnt[0] = 0; int left = 1; u16 off[16] = {}, next[16] = {}; for (int l = 1; l < 16; l++) { left = left * 2 - cnt[l]; if (left < 0) return false; }
        for (int l = 1, code = 0; l < 16; l++) { code = (code + cnt[l - 1]) << 1; next[l] = (u16)code; off[l] = off[l - 1] + cnt[l - 1]; }
        for (int i = 0; i < n; i++) if (int l = len[i]) { sym[off[l]++] = (u16)i; int c = next[l]++; if (l > 9) continue; int r = 0; for (int k = 0; k < l; k++) r |= (c >> k & 1) << (l - 1 - k); for (; r < 512; r += 1 << l) fast[r] = (u16)(l << 9 | i); } return true;
    }
};
static bool inflate(const u8* p, size_t n, std::vector<u8>& out, size_t want) {
    static const u16 LB[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 }, DB[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 };
    static const u8 LE[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 }, DE[30] = { 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 }, ORD[19] = { 16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15 };
    const u8* e = p + n; u64 b = 0; int k = 0, past = 0; out.clear(); out.reserve(want); auto fill = [&]() { while (k <= 48) { if (p < e) b |= (u64)*p++ << k; else past++; k += 8; } }; auto bits = [&](int c) { fill(); u32 v = (u32)(b & ((1ull << c) - 1)); b >>= c; k -= c; return v; };
    auto code = [&](const Huf& h) { fill(); if (int f = h.fast[b & 511]) { b >>= f >> 9; k -= f >> 9; return f & 511; } int c = 0, first = 0, at = 0; for (int l = 1; l < 16; l++) { c |= (int)(b >> (l - 1) & 1); int m = h.cnt[l]; if (c - first < m) { b >>= l; k -= l; return (int)h.sym[at + c - first]; } at += m; first = (first + m) << 1; c <<= 1; } return -1; };
    for (bool last = false; !last;) {
        if (past > 8) return false; last = bits(1) != 0; u32 kind = bits(2); if (kind == 3) return false;
        if (kind == 0) { bits(k & 7); u32 l = bits(16), m = bits(16); if ((l ^ 0xFFFF) != m || out.size() + l > want) return false; while (l--) out.push_back((u8)bits(8)); if (past > 8) return false; continue; }
        Huf L, D; u8 len[320] = {}; if (kind == 1) { for (int i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8; L.make(len, 288); u8 d[30]; memset(d, 5, 30); D.make(d, 30); }
        else { int nl = bits(5) + 257, nd = bits(5) + 1, nc = bits(4) + 4; u8 c[19] = {}; for (int i = 0; i < nc; i++) c[ORD[i]] = (u8)bits(3); Huf C; if (nl > 286 || !C.make(c, 19)) return false; for (int i = 0; i < nl + nd;) { int s = code(C); if (s < 0 || past > 8) return false; if (s < 16) { len[i++] = (u8)s; continue; } int v = 0, r; if (s == 16) { if (!i) return false; v = len[i - 1]; r = 3 + bits(2); } else r = s == 17 ? 3 + bits(3) : 11 + bits(7); if (i + r > nl + nd) return false; while (r--) len[i++] = (u8)v; } if (!L.make(len, nl) || !D.make(len + nl, nd)) return false; }
        for (;;) { int s = code(L); if (s < 0 || past > 8) return false; if (s < 256) { if (out.size() >= want) return false; out.push_back((u8)s); continue; } if (s == 256) break; s -= 257; if (s >= 29) return false; size_t l = LB[s] + bits(LE[s]); int d = code(D); if (d < 0 || d >= 30) return false; size_t back = DB[d] + bits(DE[d]); if (back > out.size() || out.size() + l > want) return false; size_t at = out.size() - back; while (l--) out.push_back(out[at++]); }
    } return out.size() == want;
}

#include "zst.h"

// ---- words out of a script: shaders, entity lists, text models ----
struct Tok {
    const char* p; const char* e; const char* punct; std::string s; bool quoted = false, nl = false;   // nl: the word starts a new line
    Tok(const std::string& t, const char* pu) : p(t.c_str()), e(t.c_str() + t.size()), punct(pu) {}
    bool next() {
        nl = false; quoted = false; s.clear(); for (;;) { while (p < e && (u8)*p <= 32) { if (*p == '\n') nl = true; p++; } if (p + 1 < e && p[0] == '/' && p[1] == '/') { while (p < e && *p != '\n') p++; continue; } if (p + 1 < e && p[0] == '/' && p[1] == '*') { p += 2; while (p + 1 < e && !(p[0] == '*' && p[1] == '/')) p++; p = std::min(e, p + 2); continue; } break; }
        if (p >= e) return false; if (*p == '"') { quoted = true; p++; while (p < e && *p != '"') s += *p++; if (p < e) p++; return true; } if (strchr(punct, *p)) { s = *p++; return true; } while (p < e && (u8)*p > 32 && *p != '"' && !strchr(punct, *p)) s += *p++; return true;
    }
    bool is(const char* w) const { return !quoted && s == w; }
    void skipBlock() { int d = 1; while (d && next()) { if (is("{")) d++; else if (is("}")) d--; } }   // after its opening brace
};

// ---- the table of files ----
struct VFile { std::string name; int arch = -1; u64 off = 0; u32 packed = 0, size = 0; u8 how = 0; std::vector<u8> pre; };   // how: 0 as it is, 8 deflated, 1 a .pk3 entry stored plain, 9 a loose .zst, listed without that ending. pre: first bytes kept in the .vpk directory
static struct { std::map<std::string, VFile> f; std::vector<std::string> arch; std::string dir; int archives = 0, broken = 0, loose = 0; } VF;

static bool seekTo(FILE* f, u64 at) { return _fseeki64(f, (long long)at, SEEK_SET) == 0; }
static u32 le32(const u8* p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; } static u32 le16(const u8* p) { return p[0] | p[1] << 8; }
static void vPut(const std::string& name, VFile f) { std::string n = slashes(name); if (n.empty() || n.back() == '/') return; f.name = n; VF.f[lower(n)] = std::move(f); }
static bool vFrom(const std::string& name, std::vector<u8>& out, u64 from = 0, u64 most = ~0ull) {   // the whole file, or a part of one that is not packed
    auto it = VF.f.find(lower(name)); if (it == VF.f.end()) return false; const VFile& v = it->second; if (v.how == 9) { std::vector<u8> z, all; if (v.arch < 0 || !readFile(VF.arch[v.arch], z) || !unzstd(z.data(), z.size(), all) || from > all.size()) return false; out.assign(all.begin() + (size_t)from, all.begin() + (size_t)(from + std::min<u64>(all.size() - from, most))); return true; } if (from && v.how == 8) { std::vector<u8> all; if (!vFrom(name, all) || from > all.size()) return false; out.assign(all.begin() + (size_t)from, all.begin() + (size_t)std::min<u64>(all.size(), from + most)); return true; }
    u64 pre = v.pre.size(), n = pre + v.size; if (from > n) return false; n = std::min(n - from, most); if (n > 1u << 30) return false; if (v.arch < 0) return false; FILE* f = _wfopen(widen(VF.arch[v.arch]).c_str(), L"rb"); if (!f) return false; u64 at = v.off; bool ok = true;
    if (v.how) { u8 h[30]; ok = seekTo(f, at) && fread(h, 1, 30, f) == 30 && le32(h) == 0x04034b50; at += 30 + (u64)le16(h + 26) + le16(h + 28); }
    if (ok && v.how == 8) { std::vector<u8> z(v.packed); ok = seekTo(f, at) && fread(z.data(), 1, z.size(), f) == z.size() && inflate(z.data(), z.size(), out, v.size); if (ok && most < out.size()) out.resize((size_t)most); }
    else if (ok) { out.resize((size_t)n); size_t k = 0; while (k < n && from + k < pre) { out[k] = v.pre[(size_t)from + k]; k++; } if (k < n) ok = seekTo(f, at + from + k - pre) && fread(out.data() + k, 1, (size_t)n - k, f) == n - k; } fclose(f); return ok;
}
static bool vHas(const std::string& n) { return VF.f.count(lower(n)) != 0; }
static bool isGame(const std::string& p) { return p.compare(0, 5, "game:") == 0; }
static bool fileData(const std::string& p, std::vector<u8>& out) { return isGame(p) ? vFrom(p.substr(5), out) : readFile(p, out); }
static std::string vText(const std::string& n) { std::vector<u8> d; vFrom(n, d); return std::string((const char*)d.data(), d.size()); }
static std::vector<std::string> vList(const std::string& start, const char* ext) { std::vector<std::string> r; for (auto it = VF.f.lower_bound(start); it != VF.f.end() && it->first.compare(0, start.size(), start) == 0; ++it) if (!ext || extOf(it->first) == ext) r.push_back(it->first); return r; }

// ---- archives ----
static bool mountZip(const std::string& path) {
    FILE* f = _wfopen(widen(path).c_str(), L"rb"); if (!f) return false; _fseeki64(f, 0, SEEK_END); u64 total = (u64)_ftelli64(f); size_t tail = (size_t)std::min<u64>(total, 65557); std::vector<u8> d(tail); bool ok = tail >= 22 && seekTo(f, total - tail) && fread(d.data(), 1, tail, f) == tail; size_t e = ok ? tail - 22 : 0; if (ok) { while (e && le32(&d[e]) != 0x06054b50) e--; ok = le32(&d[e]) == 0x06054b50; }
    u32 n = ok ? le16(&d[e + 10]) : 0, size = ok ? le32(&d[e + 12]) : 0, off = ok ? le32(&d[e + 16]) : 0; const u64 end = total - tail + e; if (ok && (u64)off + size <= end && size < 1u << 29) { u64 shift = end - size - off; /* something was put in front of the archive */ std::vector<u8> c(size); ok = seekTo(f, off + shift) && fread(c.data(), 1, size, f) == size; if (ok) { const int a = (int)VF.arch.size(); VF.arch.push_back(path); size_t p = 0; for (u32 i = 0; i < n && p + 46 <= c.size() && le32(&c[p]) == 0x02014b50; i++) { u32 nl = le16(&c[p + 28]), xl = le16(&c[p + 30]), cl = le16(&c[p + 32]), how = le16(&c[p + 10]); if (p + 46 + nl > c.size()) break; VFile v; v.arch = a; v.packed = le32(&c[p + 20]); v.size = le32(&c[p + 24]); v.off = le32(&c[p + 42]) + shift; v.how = how == 8 ? 8 : 1; if ((how == 0 || how == 8) && !(c[p + 8] & 1)) vPut(std::string((const char*)&c[p + 46], nl), v); p += 46 + nl + xl + cl; } } } else ok = false; fclose(f); return ok;
}
static bool mountPak(const std::string& path) {
    FILE* f = _wfopen(widen(path).c_str(), L"rb"); if (!f) return false; u8 h[12]; bool ok = fread(h, 1, 12, f) == 12; if (ok && !memcmp(h, "PK\3\4", 4)) { fclose(f); return mountZip(path); } ok = ok && !memcmp(h, "PACK", 4); u32 off = ok ? le32(h + 4) : 0, n = ok ? le32(h + 8) / 64 : 0; std::vector<u8> d; if (ok && n < 1u << 20) { d.resize((size_t)n * 64); ok = seekTo(f, off) && fread(d.data(), 1, d.size(), f) == d.size(); } fclose(f); if (!ok) return false;
    const int a = (int)VF.arch.size(); VF.arch.push_back(path); for (u32 i = 0; i < n; i++) { const char* s = (const char*)&d[i * 64]; VFile v; v.arch = a; v.off = le32(&d[i * 64 + 56]); v.size = v.packed = le32(&d[i * 64 + 60]); vPut(std::string(s, strnlen(s, 56)), v); } return true;
}
static bool mountVpk(const std::string& path) {   // <name>_dir.vpk lists what is in <name>_000.vpk and so on
    std::vector<u8> d; if (!readFile(path, d) || d.size() < 12 || le32(&d[0]) != 0x55AA1234) return false; u32 ver = le32(&d[4]), tree = le32(&d[8]); size_t p = ver == 2 ? 28 : 12, body = p + tree; if (body > d.size()) return false; const std::string base = path.substr(0, path.size() - 7); std::map<int, int> ar; auto arc = [&](int i) { auto it = ar.find(i); if (it != ar.end()) return it->second; char b[16]; snprintf(b, sizeof b, "%03d.vpk", i); VF.arch.push_back(i == 0x7FFF ? path : base + b); return ar[i] = (int)VF.arch.size() - 1; };
    auto str = [&]() { std::string s; while (p < body && d[p]) s += (char)d[p++]; p++; return s; }; for (;;) { std::string ext = str(); if (ext.empty() || p >= body) break; for (;;) { std::string dir = str(); if (dir.empty() || p >= body) break; for (;;) { std::string n = str(); if (n.empty() || p + 18 > body) break; u32 pre = le16(&d[p + 4]), ix = le16(&d[p + 6]); VFile v; v.off = le32(&d[p + 8]) + (ix == 0x7FFF ? body : 0); v.size = v.packed = le32(&d[p + 12]); p += 18; if (p + pre > d.size()) return false; v.pre.assign(d.begin() + p, d.begin() + p + pre); p += pre; v.arch = arc(ix); vPut((dir == " " ? "" : dir + "/") + n + (ext == " " ? "" : "." + ext), v); } } } return true;
}
static void mountLoose(const std::string& dir, const std::string& rel, int depth) {
    static const std::set<std::string> SKIP = { "sound", "sounds", "music", "screenshots", "save", "saves", "savegames", "demos", "logs", "levelshots", "video", "videos", "roq", "resource", "bin", "cfg" }; WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(widen(dir + "\\*").c_str(), &fd); if (h == INVALID_HANDLE_VALUE) return; std::vector<std::string> subs;
    do { std::string s = narrow(fd.cFileName); if (s.empty() || s[0] == '.') continue; if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { if (depth < 10 && !(depth == 0 && SKIP.count(lower(s))) && extOf(s) != "pk3dir" && extOf(s) != "pk4dir") subs.push_back(s); continue; } if (++VF.loose > 120000) break; /* surely not the folder of a game */ VFile v; v.arch = (int)VF.arch.size(); v.size = v.packed = fd.nFileSizeLow; VF.arch.push_back(dir + "\\" + s); if (extOf(s) == "zst") { v.how = 9; s = noExt(s); if (vHas(rel + s)) continue; } vPut(rel + s, v); } while (FindNextFileW(h, &fd)); FindClose(h); for (auto& s : subs) if (VF.loose <= 120000) mountLoose(dir + "\\" + s, rel + s + "/", depth + 1);
}
static void mountDir(const std::string& dir) {   // archives by name, later ones win, and loose files win over all of them: those are the ones being worked on
    std::vector<std::string> a; WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(widen(dir + "\\*").c_str(), &fd); if (h == INVALID_HANDLE_VALUE) return; do { std::string s = narrow(fd.cFileName), e = extOf(s); if (e == "pk3" || e == "pk2" || e == "pk4" || e == "pak" || e == "pk3dir" || e == "pk4dir" || (e == "vpk" && s.size() > 8 && lower(s.substr(s.size() - 8)) == "_dir.vpk")) a.push_back(s); } while (FindNextFileW(h, &fd)); FindClose(h); std::sort(a.begin(), a.end(), [](const std::string& x, const std::string& y) { return lower(x) < lower(y); });
    for (auto& s : a) { const std::string p = dir + "\\" + s, e = extOf(s); bool ok = true; if (e == "pk3dir" || e == "pk4dir") mountLoose(p, "", 1); else ok = e == "pak" ? mountPak(p) : e == "vpk" ? mountVpk(p) : mountZip(p); if (ok) VF.archives++; else { VF.broken++; LOG("could not read %s", p.c_str()); } } mountLoose(dir, "", 0);
}
static void vClear() { VF.f.clear(); VF.arch.clear(); VF.dir.clear(); VF.archives = VF.broken = VF.loose = 0; }

static std::string imgFind(const std::string& name) {   // the picture for a name out of a shader or model, whatever its ending really is
    std::string n = lower(slashes(name)); if (n.empty() || n[0] == '$' || n[0] == '*' || n[0] == '_') return ""; if (n[0] == '/') n = n.substr(1); std::string e = extOf(n); static const char* const EX[] = { "tga", "jpg", "png", "jpeg", "dds", "ktx", "wal", "pcx" }; bool known = false; for (const char* x : EX) known |= e == x; if (known && vHas(n)) return n; std::string b = known ? noExt(n) : n; for (const char* x : EX) if (vHas(b + "." + x)) return b + "." + x; if (vHas("dds/" + b + ".dds")) return "dds/" + b + ".dds"; return "";
}

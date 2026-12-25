// setexport.h - writes a texture set the way each game wants it. The names are the ones the exported map uses.
// Runs on the worker thread, so it touches nothing of the editor.
#pragma once
#include "formats.h"
#include <atomic>

struct ExSet { ggtex::Set set; std::string name, dir; int px = 512, game = G_Q1; std::vector<std::string> files, wads; };
struct GameDir { const char* subs; const char* ask; };   // subs: folders to look for when somebody picks the folder of the game itself
static const GameDir GAMEDIR[G_COUNT] = { { "id1", "Quake 1: the id1 folder, or the folder of your mod" }, { "baseq2", "Quake 2: the baseq2 folder, the one with pak0.pak" }, { "valve", "Half-Life: the valve folder, or the folder of your mod" }, { "baseq3", "Quake 3: the baseq3 folder" }, { "basewsw", "Warsow: the basewsw folder" }, { "base", "Doom 3: the base folder" }, { "q4base", "Quake 4: the q4base folder" }, { "hl2", "Source: the folder with gameinfo.txt" }, { "base", "Cocaine Diesel: the base folder" } };

static void makeDirs(const std::string& p) { for (size_t k = 0; (k = p.find('\\', k + 1)) != std::string::npos;) CreateDirectoryW(widen(p.substr(0, k)).c_str(), 0); CreateDirectoryW(widen(p).c_str(), 0); }
static std::string setWad(const std::string& dir, const std::string& set) { return dir + "\\" + set + ".wad"; }
static std::string wadName(const std::string& set, const std::string& tex) {   // at most 15 letters, always the same for the same texture
    std::string s = set + "_" + tex; if (s.size() <= 15) return s; u32 h = 2166136261u; for (char c : set + "/" + tex) h = (h ^ (u8)c) * 16777619u; std::string t; for (char c : tex) if (c != '_') t += c; if (t.size() > 6) t = t.substr(0, 3) + t.substr(t.size() - 3); std::string r = set.substr(0, 4) + "_" + t + "_"; for (int i = 0; i < 3; i++, h /= 36) r += "0123456789abcdefghijklmnopqrstuvwxyz"[h % 36]; return r;
}

// ---- pictures ----
typedef std::vector<u32> Pix;
static Pix halfPix(const Pix& p, int w, int h) { int W = std::max(1, w / 2), H = std::max(1, h / 2); Pix o((size_t)W * H); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { u32 s[4] = {}; for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) { u32 c = p[(size_t)std::min(h - 1, y * 2 + j) * w + std::min(w - 1, x * 2 + i)]; for (int k = 0; k < 4; k++) s[k] += c >> (8 * k) & 255; } o[(size_t)y * W + x] = (s[0] + 2) / 4 | (s[1] + 2) / 4 << 8 | (s[2] + 2) / 4 << 16 | (s[3] + 2) / 4 << 24; } return o; }
static bool writeTga(const std::string& f, int w, int h, const Pix& p) {   // 24 bits, bottom row first: some loaders ignore the flag for the other order
    std::vector<u8> o(18 + (size_t)w * h * 3, 0); o[2] = 2; o[12] = (u8)w; o[13] = (u8)(w >> 8); o[14] = (u8)h; o[15] = (u8)(h >> 8); o[16] = 24; u8* q = &o[18]; for (int y = h - 1; y >= 0; y--) for (int x = 0; x < w; x++) { u32 c = p[(size_t)y * w + x]; *q++ = (u8)(c >> 16); *q++ = (u8)(c >> 8); *q++ = (u8)c; } return writeFile(f, o.data(), o.size());
}
static bool writeRgbPng(const std::string& f, int w, int h, const Pix& p) { std::vector<u8> o((size_t)w * h * 3); for (size_t i = 0; i < p.size(); i++) { o[i * 3] = (u8)p[i]; o[i * 3 + 1] = (u8)(p[i] >> 8); o[i * 3 + 2] = (u8)(p[i] >> 16); } return writePng(f, w, h, 3, 8, o.data()); }

// ---- 256 colors ----
struct PalMap {   // nearest color of a palette, remembered per 18 bit color
    u32 pal[256]; std::vector<int16_t> memo[2]; int lo = 0, hi = 255, bright = 256;   // bright: from here on colors glow in the dark, only glowing pixels may use them
    void reset() { for (auto& m : memo) m.assign(1 << 18, -1); }
    int at(u32 c, bool glow) { int r = c & 255, g = c >> 8 & 255, b = c >> 16 & 255; int k = r >> 2 | (g >> 2) << 6 | (b >> 2) << 12; int16_t& m = memo[glow][k]; if (m < 0) { int best = 1 << 30, end = glow ? hi : std::min(hi, bright - 1); for (int i = lo; i <= end; i++) { int R = (int)(pal[i] & 255) - r, G = (int)(pal[i] >> 8 & 255) - g, B = (int)(pal[i] >> 16 & 255) - b, d = R * R * 3 + G * G * 5 + B * B * 2; if (d < best) { best = d; m = (int16_t)i; } } } return m; }
};
static void medianCut(const Pix& p, u32* pal) {   // the best 256 colors for one picture
    std::vector<u32> cnt(32768, 0); for (u32 c : p) cnt[(c >> 3 & 31) | (c >> 11 & 31) << 5 | (c >> 19 & 31) << 10]++; struct E { u8 c[3]; u32 n; }; std::vector<E> e; for (int i = 0; i < 32768; i++) if (cnt[i]) e.push_back({ { (u8)(i & 31), (u8)(i >> 5 & 31), (u8)(i >> 10) }, cnt[i] }); struct Box { int a, b, ax, span; u64 n; }; std::vector<Box> bx;
    auto fit = [&](int a, int b) { Box q = { a, b, 0, 0, 0 }; for (int k = 0; k < 3; k++) { int lo = 31, hi = 0; for (int i = a; i < b; i++) { lo = std::min<int>(lo, e[i].c[k]); hi = std::max<int>(hi, e[i].c[k]); } if (hi - lo > q.span) { q.span = hi - lo; q.ax = k; } } for (int i = a; i < b; i++) q.n += e[i].n; return q; }; bx.push_back(fit(0, (int)e.size()));
    while (bx.size() < 256) { int k = -1; double best = 0; for (size_t i = 0; i < bx.size(); i++) if (bx[i].span) { double s = bx[i].span * sqrt((double)bx[i].n); if (s > best) { best = s; k = (int)i; } } if (k < 0) break; Box q = bx[k]; std::sort(e.begin() + q.a, e.begin() + q.b, [&](const E& x, const E& y) { return x.c[q.ax] < y.c[q.ax]; }); u64 n = 0; int m = q.a; while (m < q.b - 1 && n + e[m].n <= q.n / 2) n += e[m++].n; m = std::max(q.a + 1, m); bx[k] = fit(q.a, m); bx.push_back(fit(m, q.b)); }
    std::vector<u16> of(32768, 0); for (size_t i = 0; i < bx.size(); i++) for (int j = bx[i].a; j < bx[i].b; j++) of[e[j].c[0] | e[j].c[1] << 5 | e[j].c[2] << 10] = (u16)i; std::vector<u64> s(bx.size() * 4, 0); for (u32 c : p) { u64* q = &s[of[(c >> 3 & 31) | (c >> 11 & 31) << 5 | (c >> 19 & 31) << 10] * 4]; q[0] += c & 255; q[1] += c >> 8 & 255; q[2] += c >> 16 & 255; q[3]++; }
    for (int i = 0; i < 256; i++) { pal[i] = 0xFF000000u; if (i < (int)bx.size() && s[i * 4 + 3]) for (int k = 0; k < 3; k++) pal[i] |= (u32)(s[i * 4 + k] / s[i * 4 + 3]) << (8 * k); }
}
static bool glows(u32 c) { return std::max(std::max(c & 255, c >> 8 & 255), c >> 16 & 255) > 90; }
static std::vector<u8> toIndex(const Pix& p, const Pix& glow, int w, PalMap& m, bool dither) {   // a small ordered pattern hides the steps between few colors, and still tiles
    static const int B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; std::vector<u8> o(p.size()); for (size_t i = 0; i < p.size(); i++) { u32 c = p[i]; if (dither) { int x = (int)(i % w), y = (int)(i / w), d = B[(y & 3) * 4 + (x & 3)] - 7; auto q = [&](int s) { return (u32)std::max(0, std::min(255, (int)(c >> s & 255) + d / 2)); }; c = q(0) | q(8) << 8 | q(16) << 16; } o[i] = (u8)m.at(c, glows(glow[i])); } return o;
}
static void fourMips(const ggtex::Shot& s, PalMap& m, bool dither, std::vector<u8>& out, u32* at) { Pix p = s.lit, g = s.glow; int w = s.w, h = s.h; for (int k = 0; k < 4; k++) { if (k) { p = halfPix(p, w, h); g = halfPix(g, w, h); w /= 2; h /= 2; } at[k] = (u32)out.size(); auto ix = toIndex(p, g, w, m, dither); out.insert(out.end(), ix.begin(), ix.end()); } }
static bool pakFile(const std::string& pak, const char* name, std::vector<u8>& out) {
    FILE* f = _wfopen(widen(pak).c_str(), L"rb"); if (!f) return false; char id[4] = {}; int off = 0, n = 0; bool ok = false; if (fread(id, 1, 4, f) == 4 && !memcmp(id, "PACK", 4) && fread(&off, 4, 1, f) == 1 && fread(&n, 4, 1, f) == 1 && n > 0 && n < 64 * 65536 && !fseek(f, off, SEEK_SET)) { struct E { char name[56]; int pos, len; }; std::vector<E> e(n / 64); if (fread(e.data(), 64, e.size(), f) == e.size()) for (auto& q : e) if (!_strnicmp(q.name, name, 56) && q.len > 0 && q.len < 1 << 24 && !fseek(f, q.pos, SEEK_SET)) { out.resize(q.len); ok = fread(out.data(), 1, out.size(), f) == out.size(); break; } } fclose(f); return ok;
}
static bool gamePal(const std::string& dir, bool q2, u32* pal) {   // from the game's own files. Quake 1 has a built-in one to fall back on
    const char* n = q2 ? "pics/colormap.pcx" : "gfx/palette.lmp"; std::string p = n; for (char& c : p) if (c == '/') c = '\\'; std::vector<u8> d; bool ok = readFile(dir + "\\" + p, d) && d.size() >= 768; if (!ok) ok = readFile(dir + "\\" + p.substr(p.find('\\') + 1), d) && d.size() >= 768; for (int i = 0; i < 10 && !ok; i++) ok = pakFile(dir + "\\pak" + std::to_string(i) + ".pak", n, d) && d.size() >= 768;
    if (!ok && q2) return false; for (int i = 0; i < 256; i++) if (ok) { const u8* q = d.data() + (q2 ? d.size() - 768 : 0) + i * 3; pal[i] = q[0] | q[1] << 8 | q[2] << 16 | 0xFF000000u; } else pal[i] = (QPAL[i] >> 16 & 255) | (QPAL[i] & 0xFF00) | (QPAL[i] & 255) << 16 | 0xFF000000u; return true;
}

// ---- Source ----
static u16 to565(int r, int g, int b) { return (u16)((r * 31 + 127) / 255 << 11 | (g * 63 + 127) / 255 << 5 | (b * 31 + 127) / 255); }
static void dxt1(const Pix& p, int w, int h, std::vector<u8>& o) {
    for (int by = 0; by < h; by += 4) for (int bx = 0; bx < w; bx += 4) {
        int c[16][3], mn[3] = { 255, 255, 255 }, mx[3] = {}, av[3] = {}; for (int i = 0; i < 16; i++) { u32 q = p[(size_t)std::min(h - 1, by + i / 4) * w + std::min(w - 1, bx + i % 4)]; for (int k = 0; k < 3; k++) { c[i][k] = q >> (8 * k) & 255; mn[k] = std::min(mn[k], c[i][k]); mx[k] = std::max(mx[k], c[i][k]); av[k] += c[i][k]; } }
        int big = 0; for (int k = 1; k < 3; k++) if (mx[k] - mn[k] > mx[big] - mn[big]) big = k; for (int k = 0; k < 3; k++) { int in = (mx[k] - mn[k]) / 16; mx[k] -= in; mn[k] += in; long cv = 0; for (int i = 0; i < 16; i++) cv += (long)(c[i][k] * 16 - av[k]) * (c[i][big] * 16 - av[big]) / 256; if (cv < 0) std::swap(mx[k], mn[k]); }   // the diagonal of the box that the colors follow
        u16 a = to565(mx[0], mx[1], mx[2]), b = to565(mn[0], mn[1], mn[2]); if (a < b) std::swap(a, b); u8 s[4] = { (u8)a, (u8)(a >> 8), (u8)b, (u8)(b >> 8) }; u32 q[4], ix = 0; dxtColor(s, q, true); if (a > b) for (int i = 0; i < 16; i++) { int best = 1 << 30, k = 0; for (int j = 0; j < 4; j++) { int d = 0; for (int e = 0; e < 3; e++) { int v = (int)(q[j] >> (8 * e) & 255) - c[i][e]; d += v * v; } if (d < best) { best = d; k = j; } } ix |= (u32)k << (2 * i); }
        o.insert(o.end(), s, s + 4); for (int i = 0; i < 4; i++) o.push_back((u8)(ix >> (8 * i)));
    }
}
static bool writeVtf(const std::string& f, int w, int h, const Pix& px, int fmt, u32 flags) {   // version 7.2. fmt: 13 DXT1, 3 BGR888, 12 BGRA8888
    std::vector<Pix> m = { px }; std::vector<std::pair<int, int>> z = { { w, h } }; while (z.back().first > 1 || z.back().second > 1) { auto s = z.back(); m.push_back(halfPix(m.back(), s.first, s.second)); z.push_back({ std::max(1, s.first / 2), std::max(1, s.second / 2) }); }
    size_t lo = 0; while (z[lo].first > 16 || z[lo].second > 16) lo++; std::vector<u8> o(80, 0); auto u = [&](int at, u32 v, int n) { for (int i = 0; i < n; i++) o[at + i] = (u8)(v >> (8 * i)); }; auto fl = [&](int at, float v) { memcpy(&o[at], &v, 4); }; memcpy(&o[0], "VTF", 4); u(4, 7, 4); u(8, 2, 4); u(12, 80, 4); u(16, w, 2); u(18, h, 2); u(20, flags, 4); u(24, 1, 2); u32 last = m.back()[0]; for (int k = 0; k < 3; k++) fl(32 + 4 * k, (float)pow((last >> (8 * k) & 255) / 255., 2.2)); fl(48, 1); u(52, fmt, 4); u(56, (u32)m.size(), 1); u(57, 13, 4); u(61, z[lo].first, 1); u(62, z[lo].second, 1); u(63, 1, 2);
    dxt1(m[lo], z[lo].first, z[lo].second, o); for (size_t i = m.size(); i-- > 0;) if (fmt == 13) dxt1(m[i], z[i].first, z[i].second, o); else for (u32 c : m[i]) { o.push_back((u8)(c >> 16)); o.push_back((u8)(c >> 8)); o.push_back((u8)c); if (fmt == 12) o.push_back((u8)(c >> 24)); } return writeFile(f, o.data(), o.size());
}

// ---- the whole set. Returns what went wrong, or nothing
static bool setOwned(const std::string& dir) { return !exists(dir) || exists(dir + "\\set.ggt"); }
static std::string exportSet(const ExSet& e, const std::function<void(const std::string&)>& tell, const std::atomic<bool>& stop) {
    static std::set<std::string> ours; auto bak = [&](const std::string& f) { if (exists(f) && !ours.count(f)) CopyFileW(widen(f).c_str(), widen(f + ".bak").c_str(), TRUE); ours.insert(f); };
    const int g = e.game; const bool wad = g == G_Q1 || g == G_HL, id4 = g == G_D3 || g == G_Q4, src = g == G_HL2, q3 = g == G_Q3 || g == G_WSW; if (!exists(e.dir)) return "The folder " + e.dir + " is gone"; const std::string td = e.dir + (src ? "\\materials\\" : "\\textures\\") + e.name;
    PalMap pm; if (wad || g == G_Q2) { if (!gamePal(e.dir, g == G_Q2, pm.pal)) return "Quake 2 keeps its colors in pak0.pak, and there is none in " + e.dir + ". Pick the baseq2 folder"; if (g == G_Q1) { pm.bright = 224; pm.hi = 254; } if (g == G_Q2) pm.hi = 254; pm.reset(); }
    if (!wad) { if (!setOwned(td)) return "There already is a folder " + td + " with other textures. Save the set under another name"; makeDirs(td); std::string t = ggtex::text(e.set); if (!writeFile(td + "\\set.ggt", t.data(), t.size())) return "Could not write into " + td; }
    std::string script = "// " + e.name + ", made by ggmap\n", rad; std::vector<u8> w; std::vector<std::array<u32, 2>> lumps; if (wad) { w.resize(12); memcpy(w.data(), g == G_HL ? "WAD3" : "WAD2", 4); } const auto& li = ggtex::list(e.set); bool ok = true; int lights = 0;
    for (size_t i = 0; i < li.size() && ok; i++) {
        if (stop) return "Stopped"; tell("Writing " + e.name + " for " + GAME[g] + ": " + std::to_string(i + 1) + " of " + std::to_string(li.size())); ggtex::Shot s; if (!ggtex::render(e.set, (int)i, e.px / 1024.f, true, s)) return "Could not draw " + li[i].name;
        const std::string f = td + "\\" + e.files[i], path = e.name + "/" + e.files[i], tp = "textures/" + path; const size_t n = s.lit.size(); const bool glow = s.glowing > .004f, lamp = s.glowing > .1f; std::string wn = e.wads[i];
        if (lamp) { double r = 0, gr = 0, b = 0, k = 0; for (u32 c : s.glow) if (glows(c)) { r += c & 255; gr += c >> 8 & 255; b += c >> 16 & 255; k++; } double top = std::max(1., std::max(r, std::max(gr, b))); char t[160]; snprintf(t, sizeof t, "%s %d %d %d %d\n", g == G_HL ? wn.c_str() : path.c_str(), (int)(255 * r / top), (int)(255 * gr / top), (int)(255 * b / top), g == G_HL ? 3000 : 1500); rad += t; lights++; }
        if (wad) {
            if (g == G_HL) { medianCut(s.lit, pm.pal); pm.reset(); } while (w.size() % 4) w.push_back(0); u32 at = (u32)w.size(), mo[4]; std::vector<u8> d(40, 0); memcpy(d.data(), wn.c_str(), std::min<size_t>(15, wn.size())); memcpy(&d[16], &s.w, 4); memcpy(&d[20], &s.h, 4); fourMips(s, pm, g == G_Q1, d, mo); memcpy(&d[24], mo, 16); if (g == G_HL) { d.push_back(0); d.push_back(1); for (u32 c : pm.pal) { d.push_back((u8)c); d.push_back((u8)(c >> 8)); d.push_back((u8)(c >> 16)); } d.push_back(0); d.push_back(0); } w.insert(w.end(), d.begin(), d.end()); lumps.push_back({ at, (u32)d.size() });
        } else if (g == G_Q2) {
            std::vector<u8> d(100, 0); u32 mo[4]; memcpy(d.data(), path.c_str(), std::min<size_t>(31, path.size())); memcpy(&d[32], &s.w, 4); memcpy(&d[36], &s.h, 4); fourMips(s, pm, true, d, mo); memcpy(&d[40], mo, 16); if (lamp) { d[88] = 1; d[96] = 0x2C; d[97] = 1; } /* a surface light of 300 */ ok = writeFile(f + ".wal", d.data(), d.size()) && writeTga(f + ".tga", s.w, s.h, s.lit);
        } else if (q3) {
            ok = writeTga(f + ".tga", s.w, s.h, s.lit); if (glow) { ok = ok && writeTga(f + "_glow.tga", s.w, s.h, s.glow); script += "\n" + tp + "\n{\n\tqer_editorimage " + tp + ".tga\n" + (lamp ? "\tq3map_lightimage " + tp + "_glow.tga\n\tq3map_surfacelight 1500\n" : std::string()) + "\t{\n\t\tmap $lightmap\n\t\trgbGen identity\n\t}\n\t{\n\t\tmap " + tp + ".tga\n\t\tblendFunc GL_DST_COLOR GL_ZERO\n\t\trgbGen identity\n\t}\n\t{\n\t\tmap " + tp + "_glow.tga\n\t\tblendFunc GL_ONE GL_ONE\n\t}\n}\n"; }
        } else if (g == G_CD) ok = writeRgbPng(f + ".png", s.w, s.h, s.lit);
        else {   // real lighting: plain color, normals and gloss instead of baked light
            Pix d(n), nm(n), sp(n); for (size_t k = 0; k < n; k++) { u32 c = s.color[k], q = s.normal[k]; float ao = (c >> 24) / 255.f, me = (q >> 24) / 255.f, ro = (q >> 16 & 255) / 255.f, m = (.3f + .7f * ao) * (1 - .4f * me), gl = (1 - ro) * (1 - ro) * ao; float x = (q & 255) / 127.5f - 1, y = (q >> 8 & 255) / 127.5f - 1, z = sqrtf(std::max(0.f, 1 - x * x - y * y)); auto ch = [&](int b) { return (c >> b & 255) / 255.f; }; d[k] = packRGBA(ch(0) * m, ch(8) * m, ch(16) * m, 1); nm[k] = packRGBA((q & 255) / 255.f, src ? 1 - (q >> 8 & 255) / 255.f : (q >> 8 & 255) / 255.f, z * .5f + .5f, 1); auto spc = [&](int b) { return gl * lerpf(.45f, ch(b) * 1.6f, me); }; sp[k] = packRGBA(spc(0), spc(8), spc(16), 1); }
            if (id4) { ok = writeTga(f + ".tga", s.w, s.h, d) && writeTga(f + "_local.tga", s.w, s.h, nm) && writeTga(f + "_s.tga", s.w, s.h, sp) && (!glow || writeTga(f + "_glow.tga", s.w, s.h, s.glow)); script += "\n" + tp + "\n{\n\tqer_editorimage " + tp + ".tga\n\tbumpmap " + tp + "_local.tga\n\tdiffusemap " + tp + ".tga\n\tspecularmap " + tp + "_s.tga\n" + (glow ? "\t{\n\t\tblend add\n\t\tmap " + tp + "_glow.tga\n\t}\n" : "") + "}\n"; }
            else { if (glow) for (size_t k = 0; k < n; k++) { u32 c = s.glow[k], a = std::max(std::max(c & 255, c >> 8 & 255), c >> 16 & 255); if (a > 40) d[k] = (c & 0xFFFFFF) | a << 24; else d[k] &= 0xFFFFFF; } std::string v = "\"LightmappedGeneric\"\n{\n\t\"$basetexture\" \"" + path + "\"\n\t\"$bumpmap\" \"" + path + "_normal\"\n\t\"$surfaceprop\" \"metal\"\n" + (glow ? "\t\"$selfillum\" \"1\"\n" : "") + "}\n"; ok = writeVtf(f + ".vtf", s.w, s.h, d, glow ? 12 : 13, glow ? 0x2000 : 0) && writeVtf(f + "_normal.vtf", s.w, s.h, nm, 3, 0x80) && writeFile(f + ".vmt", v.data(), v.size()); }
        }
    }
    if (!ok) return "Could not write into " + td;
    if (wad) { while (w.size() % 4) w.push_back(0); u32 n = (u32)lumps.size(), at = (u32)w.size(); memcpy(&w[4], &n, 4); memcpy(&w[8], &at, 4); for (size_t i = 0; i < lumps.size(); i++) { u8 d[32] = {}; memcpy(d, &lumps[i][0], 4); memcpy(d + 4, &lumps[i][1], 4); memcpy(d + 8, &lumps[i][1], 4); d[12] = g == G_HL ? 0x43 : 0x44; memcpy(d + 16, e.wads[i].c_str(), std::min<size_t>(15, e.wads[i].size())); w.insert(w.end(), d, d + 32); } std::string f = setWad(e.dir, e.name); bak(f); if (!writeFile(f, w.data(), w.size())) return "Could not write " + f; }
    if (q3 || id4) { std::string sd = e.dir + (q3 ? "\\scripts" : "\\materials"), f = sd + "\\" + e.name + (q3 ? ".shader" : ".mtr"); makeDirs(sd); bak(f); if (!writeFile(f, script.data(), script.size())) return "Could not write " + f; }
    if (q3) { std::string f = e.dir + "\\scripts\\shaderlist.txt"; std::vector<u8> d; readFile(f, d); std::string t((char*)d.data(), d.size()), l = "\n" + lower(t) + "\n"; for (char& c : l) if (c == '\r') c = '\n'; if (l.find("\n" + e.name + "\n") == std::string::npos) { bak(f); if (!t.empty() && t.back() != '\n') t += "\n"; t += e.name + "\n"; if (!writeFile(f, t.data(), t.size())) return "Could not write " + f; } }   // q3map2 only reads the scripts on this list
    if ((g == G_HL || src) && lights) { std::string f = e.dir + "\\" + e.name + ".rad"; bak(f); if (!writeFile(f, rad.data(), rad.size())) return "Could not write " + f; }
    return "";
}

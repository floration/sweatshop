// TrueType writer: outlines, metrics, character map, kerning (GPOS for modern apps, kern for old ones), names.
#pragma once
#include <cstdio>
#include <cstring>
#include <ctime>
#include <map>
#include "geom.h"

struct KernPair { int l, r, v; };
struct Names { std::string fam, sub, full, ps, tfam, tsub; bool typo = false; };
struct FontInfo { Names names; int weight = 400, width = 5; bool bold = false; int xh = 500, asc = 900, desc = 250; float slant = 0; };

struct Bin {
    std::vector<uint8_t> b;
    void u8(int v) { b.push_back((uint8_t)(v & 255)); }
    void u16(int v) { u8(v >> 8); u8(v); }
    void u32(uint32_t v) { u16((int)(v >> 16)); u16((int)(v & 0xFFFF)); }
    void tag(const char* t) { for (int i = 0; i < 4; i++) u8(t[i]); }
    void pad() { while (b.size() & 3) b.push_back(0); }
    void put16(size_t at, int v) { b[at] = (uint8_t)(v >> 8); b[at + 1] = (uint8_t)v; }
};
static uint32_t csum(const std::vector<uint8_t>& d) {
    uint32_t s = 0;
    for (size_t i = 0; i < d.size(); i += 4) { uint32_t w = 0; for (int k = 0; k < 4; k++) { w <<= 8; if (i + k < d.size()) w |= d[i + k]; } s += w; }
    return s;
}
static int log2i(int v) { int r = 0; while (v > 1) { v >>= 1; r++; } return r; }

static Bin makeKern(const std::vector<KernPair>& K) {
    Bin k; int n = (int)K.size(), e = log2i(n), sr = 6 << e;
    k.u16(0); k.u16(1); k.u16(0); k.u16(14 + 6 * n); k.u16(1); k.u16(n); k.u16(sr); k.u16(e); k.u16(6 * n - sr);
    for (auto& p : K) { k.u16(p.l); k.u16(p.r); k.u16(p.v); }
    return k;
}
static Bin makeGpos(const std::vector<KernPair>& K) {
    std::map<int, std::vector<KernPair>> by; for (auto& p : K) by[p.l].push_back(p);
    Bin g; g.u16(1); g.u16(0); g.u16(10); g.u16(10 + 32); g.u16(10 + 32 + 14);
    g.u16(2); g.tag("DFLT"); g.u16(14); g.tag("latn"); g.u16(14 + 0);          // both scripts share one Script table
    g.u16(4); g.u16(0);                                                          // Script: default LangSys follows
    g.u16(0); g.u16(0xFFFF); g.u16(1); g.u16(0);
    while (g.b.size() < 42) g.u8(0);
    g.u16(1); g.tag("kern"); g.u16(8); g.u16(0); g.u16(1); g.u16(0);            // FeatureList
    g.u16(1); g.u16(4); g.u16(2); g.u16(0); g.u16(1); g.u16(8);                 // LookupList -> pair adjustment
    size_t st = g.b.size(); int ns = (int)by.size();
    g.u16(1); g.u16(0); g.u16(4); g.u16(0); g.u16(ns);
    size_t offs = g.b.size(); for (int i = 0; i < ns; i++) g.u16(0);
    g.put16(st + 2, (int)(g.b.size() - st)); g.u16(1); g.u16(ns); for (auto& e : by) g.u16(e.first);
    int i = 0;
    for (auto& e : by) { g.put16(offs + 2 * i++, (int)(g.b.size() - st)); g.u16((int)e.second.size()); for (auto& p : e.second) { g.u16(p.r); g.u16(p.v); } }
    return g;
}

static bool writeTTF(const std::string& path, const std::vector<TTGlyph>& G, const std::vector<int>& cps, const std::vector<KernPair>& K, const FontInfo& fi) {
    int ng = (int)G.size(), gx0 = 32767, gy0 = 32767, gx1 = -32768, gy1 = -32768, maxPts = 0, maxCont = 0;
    Bin glyf, loca, hmtx; int advMax = 0, minL = 32767, minR = 32767, xExt = -32768, advN = 0; long long advSum = 0;
    for (const TTGlyph& gl : G) {
        loca.u32((uint32_t)glyf.b.size()); int x0 = 32767, y0 = 32767, x1 = -32768, y1 = -32768, np = 0;
        for (auto& c : gl.c) for (auto& p : c) { x0 = std::min(x0, p.x); x1 = std::max(x1, p.x); y0 = std::min(y0, p.y); y1 = std::max(y1, p.y); np++; }
        hmtx.u16(gl.adv); hmtx.u16(np ? x0 : 0); advMax = std::max(advMax, gl.adv); if (gl.adv) { advSum += gl.adv; advN++; }
        if (!np) continue;
        minL = std::min(minL, x0); minR = std::min(minR, gl.adv - x1); xExt = std::max(xExt, x1);
        gx0 = std::min(gx0, x0); gy0 = std::min(gy0, y0); gx1 = std::max(gx1, x1); gy1 = std::max(gy1, y1); maxPts = std::max(maxPts, np); maxCont = std::max(maxCont, (int)gl.c.size());
        glyf.u16((int)gl.c.size()); glyf.u16(x0); glyf.u16(y0); glyf.u16(x1); glyf.u16(y1);
        int e = -1; for (auto& c : gl.c) { e += (int)c.size(); glyf.u16(e); }
        glyf.u16(0);
        std::vector<uint8_t> fl, xs, ys; int px = 0, py = 0;
        for (auto& c : gl.c) for (auto& p : c) {
            int dx = p.x - px, dy = p.y - py; px = p.x; py = p.y; uint8_t f = p.on ? 1 : 0;
            if (dx == 0) f |= 0x10; else if (std::abs(dx) < 256) { f |= 2; if (dx > 0) f |= 0x10; xs.push_back((uint8_t)std::abs(dx)); } else { xs.push_back((uint8_t)(dx >> 8)); xs.push_back((uint8_t)dx); }
            if (dy == 0) f |= 0x20; else if (std::abs(dy) < 256) { f |= 4; if (dy > 0) f |= 0x20; ys.push_back((uint8_t)std::abs(dy)); } else { ys.push_back((uint8_t)(dy >> 8)); ys.push_back((uint8_t)dy); }
            fl.push_back(f);
        }
        for (auto* v : { &fl, &xs, &ys }) glyf.b.insert(glyf.b.end(), v->begin(), v->end());
        glyf.pad();
    }
    loca.u32((uint32_t)glyf.b.size());
    if (!maxPts) return false;

    const uint32_t now = 3880656000u;       // fixed date (seconds since 1904), so rebuilding gives identical files
    Bin head; head.u32(0x00010000); head.u32(0x00020000); head.u32(0); head.u32(0x5F0F3CF5); head.u16(0x000B); head.u16(1000);
    head.u32(0); head.u32(now); head.u32(0); head.u32(now); head.u16(gx0); head.u16(gy0); head.u16(gx1); head.u16(gy1); head.u16(fi.bold ? 1 : 0); head.u16(8); head.u16(2); head.u16(1); head.u16(0);
    Bin hhea; hhea.u32(0x00010000); hhea.u16(fi.asc); hhea.u16(-fi.desc); hhea.u16(0); hhea.u16(advMax); hhea.u16(minL); hhea.u16(minR); hhea.u16(xExt);
    hhea.u16(fi.slant != 0 ? 1000 : 1); hhea.u16((int)std::lround(fi.slant * 1000)); for (int i = 0; i < 6; i++) hhea.u16(0); hhea.u16(ng);
    Bin maxp; maxp.u32(0x00010000); maxp.u16(ng); maxp.u16(maxPts); maxp.u16(maxCont); maxp.u16(0); maxp.u16(0); maxp.u16(2); for (int i = 0; i < 8; i++) maxp.u16(0);
    Bin os2; os2.u16(4); os2.u16(advN ? (int)(advSum / advN) : 500); os2.u16(fi.weight); os2.u16(fi.width); os2.u16(0);
    for (int v : { 650, 600, 0, 75, 650, 600, 0, 350, 50, 300, 0 }) os2.u16(v);
    for (int i = 0; i < 10; i++) os2.u8(0);
    os2.u32((1u << 0) | (1u << 1) | (1u << 2) | (1u << 3) | (1u << 5) | (1u << 31)); os2.u32((1u << 1) | (1u << 3)); os2.u32(0); os2.u32(0);
    os2.tag("SWSH"); os2.u16((fi.bold ? 0x20 : 0x40) | 0x80); os2.u16(32); os2.u16(cps.back());
    os2.u16(fi.asc); os2.u16(-fi.desc); os2.u16(0); os2.u16(fi.asc); os2.u16(fi.desc); os2.u32(1); os2.u32(0); os2.u16(fi.xh); os2.u16(700); os2.u16(0); os2.u16(32); os2.u16(2);

    struct Sg { int a, b, g; }; std::vector<Sg> sg;
    for (int i = 0; i < (int)cps.size(); i++) if (!sg.empty() && sg.back().b + 1 == cps[i]) sg.back().b++; else sg.push_back({ cps[i], cps[i], i + 1 });
    sg.push_back({ 0xFFFF, 0xFFFF, 0 }); int sc = (int)sg.size(), es = log2i(sc);
    Bin cmap; cmap.u16(0); cmap.u16(2); cmap.u16(0); cmap.u16(3); cmap.u32(20); cmap.u16(3); cmap.u16(1); cmap.u32(20);
    cmap.u16(4); cmap.u16(16 + 8 * sc); cmap.u16(0); cmap.u16(2 * sc); cmap.u16(2 << es); cmap.u16(es); cmap.u16(2 * sc - (2 << es));
    for (auto& q : sg) cmap.u16(q.b); cmap.u16(0); for (auto& q : sg) cmap.u16(q.a); for (auto& q : sg) cmap.u16(q.a == 0xFFFF ? 1 : (q.g - q.a) & 0xFFFF); for (int i = 0; i < sc; i++) cmap.u16(0);

    const Names& nm = fi.names;
    std::vector<std::pair<int, std::string>> rec = { {0, "Generated by sweatshop fontsmith"}, {1, nm.fam}, {2, nm.sub}, {3, "sweatshop 2.000: " + nm.ps}, {4, nm.full}, {5, "Version 2.000"}, {6, nm.ps} };
    if (nm.typo) { rec.push_back({ 16, nm.tfam }); rec.push_back({ 17, nm.tsub }); }
    Bin name, str; name.u16(0); name.u16((int)rec.size()); name.u16(6 + 12 * (int)rec.size());
    for (auto& r : rec) { name.u16(3); name.u16(1); name.u16(0x409); name.u16(r.first); name.u16((int)r.second.size() * 2); name.u16((int)str.b.size()); for (char ch : r.second) str.u16((uint8_t)ch); }
    name.b.insert(name.b.end(), str.b.begin(), str.b.end());
    Bin post; post.u32(0x00030000); post.u32((uint32_t)(int32_t)std::lround(-std::atan(fi.slant) * 180 / 3.14159265 * 65536)); post.u16(-100); post.u16(50); for (int i = 0; i < 5; i++) post.u32(0);
    Bin gasp; gasp.u16(1); gasp.u16(1); gasp.u16(0xFFFF); gasp.u16(0x000F);

    std::vector<std::pair<const char*, Bin>> tabs;
    if (!K.empty()) tabs.push_back({ "GPOS", makeGpos(K) });
    tabs.push_back({ "OS/2", os2 }); tabs.push_back({ "cmap", cmap }); tabs.push_back({ "gasp", gasp }); tabs.push_back({ "glyf", glyf }); tabs.push_back({ "head", head }); tabs.push_back({ "hhea", hhea }); tabs.push_back({ "hmtx", hmtx });
    if (!K.empty()) tabs.push_back({ "kern", makeKern(K) });
    tabs.push_back({ "loca", loca }); tabs.push_back({ "maxp", maxp }); tabs.push_back({ "name", name }); tabs.push_back({ "post", post });
    int nt = (int)tabs.size(), et = log2i(nt);
    Bin f; f.u32(0x00010000); f.u16(nt); f.u16(16 << et); f.u16(et); f.u16(16 * nt - (16 << et));
    uint32_t off = 12 + 16 * nt, headOff = 0;
    for (auto& t : tabs) { f.tag(t.first); f.u32(csum(t.second.b)); f.u32(off); f.u32((uint32_t)t.second.b.size()); if (!strcmp(t.first, "head")) headOff = off; off += (uint32_t)((t.second.b.size() + 3) & ~(size_t)3); }
    for (auto& t : tabs) { f.b.insert(f.b.end(), t.second.b.begin(), t.second.b.end()); f.pad(); }
    uint32_t adj = 0xB1B0AFBAu - csum(f.b); for (int i = 0; i < 4; i++) f.b[headOff + 8 + i] = (uint8_t)(adj >> (24 - 8 * i));
    FILE* fp = fopen(path.c_str(), "wb"); if (!fp) return false;
    bool ok = fwrite(f.b.data(), 1, f.b.size(), fp) == f.b.size();
    return fclose(fp) == 0 && ok;
}

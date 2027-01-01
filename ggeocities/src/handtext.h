// handtext.h - small handwriting on paper: how big a font has to be written to be read, its ink as shades instead of on or off, and who writes what. Included by draw.h after the fonts.
#pragma once

static const int HF = 1000;   // a face number from here on is not a Windows font but handwriting: HF + its place in g_fonts
struct HandSize { float cap = .7f, x = .5f, pen = .05f; };   // all in ems: a capital, a small letter, the width of the line
static std::mutex g_hm; static std::map<int, HandSize> g_hs;
static HandSize handSize(int font) {
    { std::lock_guard<std::mutex> lk(g_hm); auto it = g_hs.find(font); if (it != g_hs.end()) return it->second; }
    HandSize o; V2 a, b; auto high = [&](const char* s) { float h = 0; for (const char* c = s; *c; c++) { const Glyph g = glyph(font, (wchar_t)*c); h += g.p.bounds(a, b) ? b.y - a.y : .6f; } return h / strlen(s); };
    o.cap = clampv(high("HETN"), .2f, 1.6f); o.x = clampv(high("xnoe"), .1f, 1.6f); const Glyph l = glyph(font, 'I');
    if (l.p.bounds(a, b)) { const float S = 200; const Reg r = fillPath(l.p, { S, 0, 0, S, -a.x * S + 2, -a.y * S + 2 }, 900, 900, 0, false); size_t n = 0; for (u8 v : r.m) n += v; const float h = (b.y - a.y) * S; const bool bars = (b.x - a.x) > (b.y - a.y) * .3f; if (h > 1) o.pen = clampv(n / h / S / (bars ? 1.7f : 1.f), .01f, .4f); }
    std::lock_guard<std::mutex> lk(g_hm); g_hs[font] = o; return o;
}
// pixels per em so that it reads like a Windows font of px: the small letters may not get too small
static float handEm(int font, int px) { const HandSize z = handSize(font); const float a = px * .74f / z.cap, b = px * .53f / z.x; return std::max(a, std::min(b, a * 1.34f)); }
static bool handClear(int font, int px) {   // can it still be read that small?
    const HandSize z = handSize(font); const float k = handEm(font, px); if (px < 18 && g_fonts[font].name == "kristi") return false; return px >= 20 || (z.x * k >= (px < 13 ? 5.f : 5.6f) && z.pen * k > .32f && (px > 14 || z.pen < z.cap * .2f));
}
static float handWide(const std::string& s, int font, int px) { return shapeText(s, font).w * handEm(font, px); }
struct HandInk { int x = 0, y = 0, w = 0, h = 0; std::vector<u8> a; };   // shades around a point: the left end of the line the letters stand on
static HandInk handShade(const Path& p, float strokePx) {   // any path in pixels
    HandInk o; V2 a, b; if (!p.bounds(a, b) || b.x - a.x > 4000 || b.y - a.y > 4000) return o; const int S = 4; o.x = (int)floorf(a.x) - 1; o.y = (int)floorf(a.y) - 1; o.w = (int)ceilf(b.x) + 2 - o.x; o.h = (int)ceilf(b.y) + 2 - o.y;
    const Reg r = fillPath(p, { (float)S, 0, 0, (float)S, -o.x * (float)S, -o.y * (float)S }, o.w * S, o.h * S, 0, false); o.a.assign((size_t)o.w * o.h, 0); if (!r.ok()) return o;
    std::vector<u8> n((size_t)o.w * o.h, 0); for (int y = 0; y < r.h; y++) for (int x = 0; x < r.w; x++) if (r.m[(size_t)y * r.w + x]) n[(size_t)((y + r.y0) / S) * o.w + (x + r.x0) / S]++;
    const float gain = clampv(1.35f / std::max(.1f, strokePx), 1.f, 2.8f); for (size_t i = 0; i < n.size(); i++) o.a[i] = (u8)std::min(255.f, n[i] * 255 / 16.f * gain); return o;
}
static Path handLine(const std::string& s, int font, int px) { const float k = handEm(font, px); Path p; for (auto& g : shapeText(s, font).g) { Path q = g.p; p.add(q.xf({ k, 0, 0, k, g.x * k, 0 })); } return p; }
static bool isHand(int font) { return font >= 0 && font < (int)g_fonts.size() && g_fonts[font].who != 0; }
// somebody who writes with one of these pens and can be read at that size
static int writer(int who, u32 h, int px) {
    std::vector<int> v; for (int pass = 0; pass < 2 && v.empty(); pass++) for (int i = 0; i < (int)g_fonts.size(); i++) if ((g_fonts[i].who & who) && (pass || handClear(i, px))) v.push_back(i); return v.empty() ? std::max(0, fontId("arial")) : v[h % v.size()];
}

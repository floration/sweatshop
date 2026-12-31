// typeart.h - pictures made of typed characters: the drawings of ggeocities (geo\asciiart.h), big letters, and any gif turned into text.
#pragma once
#include "geo/asciiart.h"

typedef std::vector<str> TypeArt;
static TypeArt squared(TypeArt v) { size_t w = 0; for (auto& l : v) w = std::max(w, l.size()); for (auto& l : v) l.resize(w, ' '); return v; }   // all lines the same length, or centering would bend it
static bool typeArtKnown(const str& name) { for (auto& a : AS_ART) if (name == a.name) return true; return false; }
static TypeArt typeDrawing(const str& name) {
    for (auto& a : AS_ART) if (name == a.name) { auto v = cells(a.a, '\n'); v.erase(v.begin()); return squared(v); }
    return {};
}
// Letters out of a real font, two dots of it in every character
static const int NTYPEWORD = 5;
static TypeArt typeWord(const str& s, int style, int most = 78) {
    static const char* const INK[NTYPEWORD] = { " 'o8", " `.#", " \"_H", " ':|", " ^,@" };   // nothing, upper half, lower half, both
    static const int FONT[NTYPEWORD] = { TF_ARIAL, TF_TIMES, TF_IMPACT, TF_COMIC, TF_GEORGIA };
    style = clampv(style, 0, NTYPEWORD - 1); int px = 26; while (px > 10 && textW(face(FONT[style], px, true), s) > most) px--;
    Face& F = face(FONT[style], px, true); const int W = textW(F, s) + 2, H = F.h; std::vector<u32> b((size_t)W * H);
    { Surf q = { b.data(), W, H, { 0, 0, W, H } }; Surf* const was = SF; SF = &q; text(F, 1, 0, s, 1); SF = was; }
    TypeArt v; for (int y = 0; y + 1 < H; y += 2) { str l; for (int x = 0; x < W; x++) l += INK[style][(b[(size_t)y * W + x] ? 1 : 0) + (b[(size_t)(y + 1) * W + x] ? 2 : 0)]; v.push_back(l); }
    auto blank_ = [](const str& l) { return l.find_first_not_of(' ') == str::npos; }; while (!v.empty() && blank_(v.back())) v.pop_back(); while (!v.empty() && blank_(v[0])) v.erase(v.begin());
    return squared(v);
}
// A clipart in letters. paper: how bright the page is, because then the empty places are the bright ones
static TypeArt typePicture(const str& motif, int w, bool darkPaper) {
    static std::map<str, TypeArt> had; auto& v = had[motif + num(w) + (darkPaper ? "d" : "l")]; if (!v.empty()) return v;
    Recipe r = iconPic(motif.c_str(), 120, 8)->r; r[R_FRAMES] = 0; const Gif g = makeGif(r); if (g.fr.empty()) return v; static const char RAMP[] = " .:-=+*#%@"; const int h = w * 11 / 20;
    for (int y = 0; y < h; y++) { str l; for (int x = 0; x < w; x++) {
        float sum = 0; int n = 0, hit = 0; for (int j = y * g.h / h; j < std::max(y * g.h / h + 1, (y + 1) * g.h / h); j++) for (int i = x * g.w / w; i < std::max(x * g.w / w + 1, (x + 1) * g.w / w); i++) { const int k = g.fr[0][(size_t)j * g.w + i]; n++; if (k == g.trans || k >= (int)g.pal.size()) continue; hit++; const float u = lumu(g.pal[k]); sum += darkPaper ? .25f + .75f * u : 1 - .85f * u; }
        l += hit * 2 < n ? ' ' : RAMP[clampv((int)(sum / hit * 9.5f), 1, 9)];
    } v.push_back(l); }
    auto blank = [](const str& l) { return l.find_first_not_of(' ') == str::npos; };   // no empty lines above and below
    while (!v.empty() && blank(v.front())) v.erase(v.begin()); while (!v.empty() && blank(v.back())) v.pop_back();
    return v = squared(v);
}
static void typeOut(Pg& p, const TypeArt& v) { for (auto& l : v) p.code(l).br(); }
